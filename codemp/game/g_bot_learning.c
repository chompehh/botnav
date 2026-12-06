// Bot sequence learning runtime.
//
// Two parts:
//  1. A per-client action observer that turns raw player state edges into the same
//     coarse action tokens the duel tracker records (push/pull/grip/drain/throw/swing/
//     kick/jump/knockdown). The bot AI uses it to recognise what an opponent just did
//     and to time its own combo follow-ups.
//  2. An in-memory cache of learned stimulus -> response (-> follow-up) outcomes loaded
//     from LocalBotLearnedSequence on map load (see g_account.c). The AI asks
//     G_BotLearnBonus for an additive, capped, skill-scaled weight bonus.

#include "g_local.h"
#include "g_bot_learning.h"
#include "ai_combat_tuning.h"
#include "g_bot_counter_store.h"

extern qboolean BG_InKnockDown(int anim);
extern qboolean PM_SaberInReturn(int move);
extern qboolean PM_SaberInParry(int move);
extern qboolean PM_SaberInReflect(int move);
extern qboolean PM_SaberInKnockaway(int move);
extern qboolean PM_SaberInBounce(int move);
extern qboolean PM_SaberInBrokenParry(int move);
extern void DownedSaberThink(gentity_t *saberent);

int G_BotLearnDefenseState(gentity_t *self)
{
	playerState_t *ps;
	int lost = 0;
	if (!self || !self->client || !self->inuse)
		return BOTLEARN_DEFENSE_UNKNOWN;
	ps = &self->client->ps;
	if (ps->weapon != WP_SABER && ps->weapon != WP_MELEE)
		return BOTLEARN_DEFENSE_UNKNOWN;
	/* Physical loss includes the cooldown before the saber becomes retrievable. */
	if (self->client->saberKnockedTime > level.time ||
		(self->client->saberKnockedTime > 0 && ps->saberEntityNum <= 0))
	{
		int blade = self->client->saberStoredIndex;
		gentity_t *saber;
		if (blade <= 0 || blade >= ENTITYNUM_WORLD || !g_entities[blade].inuse)
			return BOTLEARN_DEFENSE_UNKNOWN;
		saber = &g_entities[blade];
		if (!BotLearn_ValidatedDroppedBlade(self->client->saberKnockedTime > 0,
			saber->think == DownedSaberThink, saber->r.contents == CONTENTS_TRIGGER,
			saber->s.weapon == WP_SABER, saber->s.eType == ET_MISSILE,
			(ps->stats[STAT_WEAPONS] & (1 << WP_SABER)) &&
				(saber->r.ownerNum == self->s.number || saber->parent == self),
			saber->s.pos.trType == TR_GRAVITY || saber->s.pos.trType == TR_STATIONARY ||
				saber->s.pos.trType == TR_INTERPOLATE))
			return BOTLEARN_DEFENSE_UNKNOWN;
		lost = 1;
	}
	else if (ps->saberInFlight && (ps->saberEntityNum <= 0 || ps->saberEntityNum >= ENTITYNUM_WORLD ||
		!g_entities[ps->saberEntityNum].inuse || g_entities[ps->saberEntityNum].r.ownerNum != self->s.number ||
		g_entities[ps->saberEntityNum].s.weapon != WP_SABER))
		return BOTLEARN_DEFENSE_UNKNOWN;
	if (ps->weapon != WP_SABER && !lost)
		return BOTLEARN_DEFENSE_UNKNOWN;
	return NewBotAI_SaberDefenseState(
		ps->saberBlocked == BLOCKED_PARRY_BROKEN || PM_SaberInBrokenParry(ps->saberMove),
		ps->saberBlocked == BLOCKED_ATK_BOUNCE || PM_SaberInBounce(ps->saberMove),
		ps->saberBlocked != BLOCKED_NONE || PM_SaberInParry(ps->saberMove) ||
			PM_SaberInReflect(ps->saberMove) || PM_SaberInKnockaway(ps->saberMove),
		BG_InKnockDown(ps->legsAnim) ||
			(ps->forceHandExtend == HANDEXTEND_KNOCKDOWN && ps->forceHandExtendTime > level.time), lost);
}

typedef struct
{
	int lastTokenTime[BOTLEARN_TOK_COUNT];
	int lastToken;
	int lastTokenAt;
	int lastHandExtend;
	int lastPowersActive;
	int lastSaberMove;
	qboolean lastSaberInFlight;
	qboolean lastGrounded;
	qboolean lastKnockdown, lastCrouch;
	qboolean initialized;
} botlearn_observer_t;

static botlearn_observer_t g_botLearnObservers[MAX_CLIENTS];

#define BOTLEARN_SABER_CACHE_SIZE 2048
typedef struct
{
	int used, contextKey, sequence, stance, enemyStance;
	botlearn_saber_stats_t stats;
} botlearn_saber_entry_t;

typedef struct
{
	int active, complete, sequence, stage, enemyNum, contextKey;
	int startedAt, outcomeAt, netDamage, selfSpawn, enemySpawn, stance, enemyStance;
	int counterKey, counterTiming, counterMotor, counterSource, counterSkill;
} botlearn_saber_attempt_t;

static botlearn_saber_entry_t g_botLearnSaberCache[BOTLEARN_SABER_CACHE_SIZE];
static botlearn_saber_attempt_t g_botLearnSaberAttempts[MAX_CLIENTS];

typedef struct
{
	int active, accepted, enemy, key, choice, family, motor, source, skill, started, end, net, selfSpawn, enemySpawn;
} botlearn_counter_trial_t;
static botlearn_counter_cache_t g_counterCache;
static botlearn_counter_cache_t g_counterSkillCache;
static botlearn_counter_trial_t g_counterTrials[MAX_CLIENTS];
typedef struct
{
	int valid, enemy, selfSpawn, enemySpawn, enemyConnect, band, ratingSource;
} botlearn_counter_skill_t;
static botlearn_counter_skill_t g_counterSkill[MAX_CLIENTS];
static void G_BotLearnSaberOutcome(gentity_t *self);

void G_BotCounterCacheClear(void)
{
	memset(&g_counterCache, 0, sizeof(g_counterCache));
	memset(&g_counterSkillCache, 0, sizeof(g_counterSkillCache));
	memset(g_counterTrials, 0, sizeof(g_counterTrials));
	memset(g_counterSkill, 0, sizeof(g_counterSkill));
}

void G_BotCounterClearSoak(void)
{
	static botlearn_counter_cache_t retained;
	int i;

	BotCounter_ClearSoak(&g_counterCache, &retained);
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if (g_counterTrials[i].active && g_counterTrials[i].source == BOTLEARN_COUNTER_SOAK_KEY)
			g_counterTrials[i].active = 0;
		if (g_botLearnSaberAttempts[i].active &&
			g_botLearnSaberAttempts[i].counterSource == BOTLEARN_COUNTER_SOAK_KEY)
			g_botLearnSaberAttempts[i].active = 0;
	}
}

int G_BotCounterLoad(sqlite3 *db)
{
	static botlearn_counter_cache_t staging;
	if (!BotCounter_LoadTable(&g_counterCache, &staging, db, 1))
		return 0;
	return BotCounter_LoadTable(&g_counterSkillCache, &staging, db, 2);
}

static int G_BotCounterSkillBand(gentity_t *self, gentity_t *enemy)
{
	botlearn_counter_skill_t *cached;
	if (!self || !self->client || !enemy || !enemy->client ||
		self->s.number < 0 || self->s.number >= MAX_CLIENTS ||
		(enemy->r.svFlags & SVF_BOT) || !self->client->ps.duelInProgress ||
		self->client->ps.duelIndex != enemy->s.number)
		return -1;
	cached = &g_counterSkill[self->s.number];
	if (!cached->valid || cached->enemy != enemy->s.number ||
		cached->selfSpawn != self->client->ps.persistant[PERS_SPAWN_COUNT] ||
		cached->enemySpawn != enemy->client->ps.persistant[PERS_SPAWN_COUNT] ||
		cached->enemyConnect != enemy->client->pers.connectTime)
	{
		cached->valid = 1;
		cached->enemy = enemy->s.number;
		cached->selfSpawn = self->client->ps.persistant[PERS_SPAWN_COUNT];
		cached->enemySpawn = enemy->client->ps.persistant[PERS_SPAWN_COUNT];
		cached->enemyConnect = enemy->client->pers.connectTime;
		cached->band = G_GetBotCounterOpponentSkill(self, enemy, &cached->ratingSource);
	}
	return cached->band;
}

static int G_BotCounterSource(gentity_t *self, gentity_t *enemy)
{
	if (!self || !self->client || !enemy || !enemy->client ||
		!(self->r.svFlags & SVF_BOT))
		return -1;
	return BotLearn_CounterSource(self->client->ps.duelInProgress &&
		self->client->ps.duelIndex == enemy->s.number, G_BotLearnDuelMode(self) == 0,
		(enemy->r.svFlags & SVF_BOT) != 0, bot_soakmode.integer, g_newBotAITarget.integer);
}

static int G_BotCounterUnattendedSoak(gentity_t *self, gentity_t *enemy)
{
	int i, source = G_BotCounterSource(self, enemy);
	if (source != BOTLEARN_COUNTER_SOAK_KEY)
		return 0;
	for (i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].pers.connected != CON_DISCONNECTED &&
			!(g_entities[i].r.svFlags & SVF_BOT))
			return BotLearn_CounterSoakExplore(source, 1);
	}
	return BotLearn_CounterSoakExplore(source, 0);
}

int G_BotCounterCanPractice(gentity_t *self, gentity_t *enemy)
{
	return BotLearn_SaberTechniqueEnabled(bot_learning.integer, bot_learningstrength.value,
		bot_learninghumansonly.integer) && G_BotCounterSource(self, enemy) >= 0;
}

static void G_BotCounterRecord(int key, int source, int choice, int net, int skill)
{
	static int lastWarning;
	static qboolean warned;
	if (source >= 0 && BotCounter_Record(&g_counterCache, key | source, choice, net))
	{
		if (source == BOTLEARN_COUNTER_SOAK_KEY || skill < 0 ||
			BotCounter_Record(&g_counterSkillCache, key | ((skill + 1) << BOTLEARN_COUNTER_SKILL_SHIFT) |
				((source >> BOTLEARN_COUNTER_SOURCE_RATING_SHIFT) << BOTLEARN_COUNTER_RATING_SHIFT), choice, net))
			return;
	}
	if (!warned || level.time < lastWarning || level.time - lastWarning >= 5000)
	{
		trap->Print("Counter learning: failed to record trial (cache full or invalid key); evidence dropped.\n");
		lastWarning = level.time;
		warned = qtrue;
	}
}

static void G_BotCounterAddEvidence(int key, int choice, long long *humanSamples,
	long long *humanNet, long long *soakSamples, long long *soakNet)
{
	botlearn_counter_entry_t *human, *soak;
	int tier;
	for (tier = 0; tier < 3; tier++)
	{
		int weight = BotLearn_CounterRatingWeight(tier);
		human = BotCounter_Find(&g_counterCache, key | (tier << BOTLEARN_COUNTER_SOURCE_RATING_SHIFT), choice, 0);
		if (human) { *humanSamples += (long long)human->samples * weight; *humanNet += (long long)human->net * weight; }
	}
	soak = BotCounter_Find(&g_counterCache, key | BOTLEARN_COUNTER_SOAK_KEY, choice, 0);
	if (soak) { *soakSamples += soak->samples; *soakNet += soak->net; }
}

static void G_BotCounterAddRelevant(int key, int choice, int skill, long long *samples, long long *net)
{
	int tier;
	if (skill < 0) return;
	for (tier = 0; tier < 3; tier++)
	{
		int weight = BotLearn_CounterRatingWeight(tier);
		botlearn_counter_entry_t *entry = BotCounter_Find(&g_counterSkillCache,
			key | ((skill + 1) << BOTLEARN_COUNTER_SKILL_SHIFT) |
			(tier << BOTLEARN_COUNTER_RATING_SHIFT), choice, 0);
		if (entry) { *samples += (long long)entry->samples * weight; *net += (long long)entry->net * weight; }
	}
}

static void G_BotCounterEvidence(int key, int choice, int skill, int *samples, int *net)
{
	long long hs = 0, hn = 0, ss = 0, sn = 0, rs = 0, rn = 0;
	G_BotCounterAddEvidence(key, choice, &hs, &hn, &ss, &sn);
	G_BotCounterAddRelevant(key, choice, skill, &rs, &rn);
	BotLearn_CounterMergeWeighted(hs, hn, rs, rn, ss, sn, samples, net);
}

int G_BotCounterChoice(gentity_t *self, gentity_t *enemy, int key, int roll)
{
	int i, samples[BOTLEARN_COUNTER_CHOICES], net[BOTLEARN_COUNTER_CHOICES];
	const int skill = G_BotCounterSkillBand(self, enemy);
	if (G_BotCounterUnattendedSoak(self, enemy))
	{
		for (i = 0; i < BOTLEARN_COUNTER_CHOICES; i++)
		{
			botlearn_counter_entry_t *entry = BotCounter_Find(&g_counterCache, key | BOTLEARN_COUNTER_SOAK_KEY, i, 0);
			samples[i] = entry ? entry->samples : 0;
		}
		return BotLearn_CounterLeastSampled(samples, BOTLEARN_COUNTER_CHOICES, roll);
	}
	for (i = 0; i < BOTLEARN_COUNTER_CHOICES; i++)
	{
		G_BotCounterEvidence(key, i, skill, &samples[i], &net[i]);
	}
	if (enemy && !(enemy->r.svFlags & SVF_BOT))
		roll = roll < 20 ? roll * 2 : 40 + (roll - 20) * 60 / 80;
	return BotLearn_CounterSelect(samples, net, roll);
}

int G_BotCounterRecipeBonus(gentity_t *self, gentity_t *enemy, int key, int timing, int sequence)
{
	int motor, samples, net, familySamples, familyNet, bonus;
	long long hs = 0, hn = 0, ss = 0, sn = 0, fhs = 0, fhn = 0, fss = 0, fsn = 0;
	long long rs = 0, rn = 0, frs = 0, frn = 0;
	int skill = G_BotCounterSkillBand(self, enemy);
	if (sequence < 0 || sequence >= BOTLEARN_SABER_SEQUENCE_COUNT)
		return 0;
	for (motor = 0; motor < BOTLEARN_COUNTER_MOTORS; motor++)
	{
		G_BotCounterAddEvidence(key, BotLearn_CounterComboChoice(timing, sequence, motor),
			&hs, &hn, &ss, &sn);
		G_BotCounterAddEvidence(key, BotLearn_CounterFamilyChoice(timing, 6 + sequence, motor),
			&fhs, &fhn, &fss, &fsn);
		G_BotCounterAddRelevant(key, BotLearn_CounterComboChoice(timing, sequence, motor), skill, &rs, &rn);
		G_BotCounterAddRelevant(key, BotLearn_CounterFamilyChoice(timing, 6 + sequence, motor), skill, &frs, &frn);
	}
	BotLearn_CounterMergeWeighted(hs, hn, rs, rn, ss, sn, &samples, &net);
	BotLearn_CounterMergeWeighted(fhs, fhn, frs, frn, fss, fsn, &familySamples, &familyNet);
	bonus = BotLearn_CounterRecipeBonus(samples, net) +
		BotLearn_CounterRecipeBonus(familySamples, familyNet);
	return Com_Clampi(-15, 15, bonus);
}

int G_BotCounterMotorChoice(gentity_t *self, gentity_t *enemy, int key, int timing, int family, int roll)
{
	int i, samples[BOTLEARN_COUNTER_MOTORS], net[BOTLEARN_COUNTER_MOTORS];
	const int skill = G_BotCounterSkillBand(self, enemy);
	if (G_BotCounterUnattendedSoak(self, enemy))
	{
		for (i = 0; i < BOTLEARN_COUNTER_MOTORS; i++)
		{
			botlearn_counter_entry_t *entry = BotCounter_Find(&g_counterCache, key | BOTLEARN_COUNTER_SOAK_KEY,
				BotLearn_CounterFamilyChoice(timing, family, i), 0);
			samples[i] = entry ? entry->samples : 0;
		}
		return BotLearn_CounterLeastSampled(samples, BOTLEARN_COUNTER_MOTORS, roll);
	}
	for (i = 0; i < BOTLEARN_COUNTER_MOTORS; i++)
	{
		G_BotCounterEvidence(key, BotLearn_CounterFamilyChoice(timing, family, i),
			skill, &samples[i], &net[i]);
	}
	return BotLearn_CounterMotorSelect(samples, net, roll);
}

int G_BotCounterFlush(sqlite3 *db)
{
	if (!BotCounter_FlushTable(&g_counterCache, db, 1))
		return 0;
	return BotCounter_FlushTable(&g_counterSkillCache, db, 2);
}

int G_BotCounterHasPending(void)
{
	int i;
	for (i = 0; i < BOTLEARN_COUNTER_CACHE_SIZE; i++)
		if (g_counterCache.entries[i].pendingSamples || g_counterSkillCache.entries[i].pendingSamples)
			return 1;
	return 0;
}

static void G_BotCounterOutcome(gentity_t *self)
{
	botlearn_counter_trial_t *t;
	gentity_t *enemy;
	int net;
	if (!self || !self->client || self->s.number < 0 || self->s.number >= MAX_CLIENTS) return;
	t = &g_counterTrials[self->s.number];
	if (!t->active) return;
	enemy = &g_entities[t->enemy];
	if (!BotLearn_SaberTechniqueEnabled(bot_learning.integer, bot_learningstrength.value,
			bot_learninghumansonly.integer) ||
		!enemy->inuse || !enemy->client ||
		self->client->ps.persistant[PERS_SPAWN_COUNT] != t->selfSpawn ||
		enemy->client->ps.persistant[PERS_SPAWN_COUNT] != t->enemySpawn ||
		self->client->sess.sessionTeam == TEAM_SPECTATOR ||
		enemy->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		t->active = 0;
		return;
	}
	if (level.time < t->end && self->health > 0 && enemy->health > 0) return;
	net = t->accepted ? Com_Clampi(-100, 100, t->net) : -10;
	G_BotCounterRecord(t->key, t->source, t->choice, net, t->skill);
	if (t->choice != BOTLEARN_COUNTER_ESCAPE)
		G_BotCounterRecord(t->key, t->source,
			BotLearn_CounterFamilyChoice(t->choice, t->family, t->motor), net, t->skill);
	if (bot_learning_debug.integer)
		trap->Print(va("Saber counter: %s vs %s source=%s swing=%d phase=%d range=%d closing=%d timing=%d family=%d motor=%d accepted=%d net=%d\n",
			self->client->pers.netname, enemy->client->pers.netname,
			t->source == BOTLEARN_COUNTER_SOAK_KEY ? "soak" : "human",
			t->key & 7, (t->key >> 18) & 3, (t->key >> 10) & 3,
			(t->key >> 12) & 3, t->choice, t->family, t->motor, t->accepted, net));
	t->active = 0;
}

void G_BotCounterFinishDuel(int clientA, int clientB)
{
	int clients[2], i;
	clients[0] = clientA; clients[1] = clientB;
	for (i = 0; i < 2; i++)
	{
		int client = clients[i];
		if (client >= 0 && client < MAX_CLIENTS && g_counterTrials[client].active &&
			g_counterTrials[client].enemy == clients[1 - i])
		{
			g_counterTrials[client].end = level.time;
			G_BotCounterOutcome(&g_entities[client]);
		}
		if (client >= 0 && client < MAX_CLIENTS && g_botLearnSaberAttempts[client].active &&
			g_botLearnSaberAttempts[client].complete &&
			g_botLearnSaberAttempts[client].enemyNum == clients[1 - i])
		{
			g_botLearnSaberAttempts[client].outcomeAt = level.time;
			G_BotLearnSaberOutcome(&g_entities[client]);
		}
		if (client >= 0 && client < MAX_CLIENTS)
			g_counterSkill[client].valid = 0;
	}
}

int G_BotCounterBegin(gentity_t *self, gentity_t *enemy, int key, int choice, int family, int motor)
{
	botlearn_counter_trial_t *t;
	int source;
	if (!self || !self->client || !enemy || !enemy->client ||
		self->s.number < 0 || self->s.number >= MAX_CLIENTS ||
		enemy->s.number < 0 || enemy->s.number >= MAX_CLIENTS ||
		key < 0 || !BotLearn_SaberTechniqueEnabled(bot_learning.integer,
			bot_learningstrength.value, bot_learninghumansonly.integer))
		return 0;
	source = G_BotCounterSource(self, enemy);
	if (source < 0)
		return 0;
	if (choice < 0 || choice >= BOTLEARN_COUNTER_CHOICES ||
		(choice != BOTLEARN_COUNTER_ESCAPE &&
		 BotLearn_CounterFamilyChoice(choice, family, motor) < 0))
		return 0;
	G_BotCounterOutcome(self);
	t = &g_counterTrials[self->s.number];
	if (t->active) return 0;
	memset(t, 0, sizeof(*t));
	t->active = 1; t->enemy = enemy->s.number; t->key = key; t->choice = choice;
	t->family = family; t->motor = motor;
	t->skill = source == 0 ? G_BotCounterSkillBand(self, enemy) : -1;
	t->source = source == 0 ? g_counterSkill[self->s.number].ratingSource : source;
	t->started = level.time;
	t->accepted = choice == BOTLEARN_COUNTER_ESCAPE;
	t->end = level.time + (t->accepted ? BOTLEARN_OUTCOME_WINDOW_MS : 400);
	t->selfSpawn = self->client->ps.persistant[PERS_SPAWN_COUNT];
	t->enemySpawn = enemy->client->ps.persistant[PERS_SPAWN_COUNT];
	return 1;
}

int G_BotCounterAccepted(gentity_t *self, gentity_t *enemy)
{
	botlearn_counter_trial_t *t;
	if (!self || !enemy || self->s.number < 0 || self->s.number >= MAX_CLIENTS) return -1;
	t = &g_counterTrials[self->s.number];
	if (t->active && !t->accepted && t->enemy == enemy->s.number && level.time <= t->end)
	{
		t->accepted = 1;
		t->end = level.time + BOTLEARN_OUTCOME_WINDOW_MS;
		return t->motor;
	}
	return -1;
}

#define BOTLEARN_MOTOR_CACHE_SIZE 512
typedef struct
{
	int used, context, kind, stance, throwLevel, samples, successes, humans;
	unsigned int human[3];
	float holdSum, yawSum, pitchSum;
} botlearn_motor_entry_t;

static botlearn_motor_entry_t g_botLearnMotorCache[BOTLEARN_MOTOR_CACHE_SIZE];

void G_BotLearnMotorCacheClear(void)
{
	memset(g_botLearnMotorCache, 0, sizeof(g_botLearnMotorCache));
}

static botlearn_motor_entry_t *G_BotLearnMotorFind(int context, int kind,
	int stance, int throwLevel, qboolean create)
{
	unsigned int slot = ((unsigned int)context * 2654435761u +
		(unsigned int)kind * 31u + (unsigned int)stance * 131u +
		(unsigned int)throwLevel * 397u) & (BOTLEARN_MOTOR_CACHE_SIZE - 1);
	int i;

	for (i = 0; i < BOTLEARN_MOTOR_CACHE_SIZE; i++)
	{
		botlearn_motor_entry_t *entry = &g_botLearnMotorCache[slot];
		if (!entry->used)
		{
			if (!create)
				return NULL;
			entry->used = 1;
			entry->context = context;
			entry->kind = kind;
			entry->stance = stance;
			entry->throwLevel = throwLevel;
			return entry;
		}
		if (entry->context == context && entry->kind == kind &&
			entry->stance == stance && entry->throwLevel == throwLevel)
			return entry;
		slot = (slot + 1) & (BOTLEARN_MOTOR_CACHE_SIZE - 1);
	}
	return NULL;
}

void G_BotLearnMotorCacheAdd(int context, int kind, int stance, int throwLevel,
	unsigned int human, int holdMs, float yawRate, float pitchRate, int netDamage)
{
	int keys[2], k, i;

	if (!BotLearn_BaselineContextAllowed(context) || holdMs <= 0 ||
		!isfinite(yawRate) || !isfinite(pitchRate))
		return;
	keys[0] = context;
	keys[1] = BotLearn_CoarseKey(context);
	for (k = 0; k < 2; k++)
	{
		botlearn_motor_entry_t *entry = G_BotLearnMotorFind(keys[k], kind, stance, throwLevel, qtrue);
		if (!entry)
			continue;
		entry->samples++;
		if (netDamage <= 0)
			continue;
		entry->successes++;
		entry->holdSum += holdMs;
		entry->yawSum += yawRate;
		entry->pitchSum += pitchRate;
		for (i = 0; i < entry->humans; i++)
			if (entry->human[i] == human)
				break;
		if (i == entry->humans && entry->humans < 3)
			entry->human[entry->humans++] = human;
	}
}

qboolean G_BotLearnMotorProfile(gentity_t *self, gentity_t *enemy, int kind,
	float skill, botlearn_motor_profile_t *profile)
{
	botlearn_motor_entry_t *entry;
	int context, stance, throwLevel;

	memset(profile, 0, sizeof(*profile));
	if (!bot_learning.integer || bot_learningstrength.value <= 0.0f || skill <= 2 ||
		!self || !self->client || !enemy || !enemy->client)
		return qfalse;
	context = G_BotLearnLiveContextKey(self, enemy);
	if (!BotLearn_BaselineContextAllowed(context))
		return qfalse;
	stance = self->client->ps.fd.saberAnimLevel;
	throwLevel = kind == BOTLEARN_SPAN_KIND_THROW ?
		self->client->ps.fd.forcePowerLevel[FP_SABERTHROW] : 0;
	entry = G_BotLearnMotorFind(context, kind, stance, throwLevel, qfalse);
	if (!entry || !BotLearn_MotorPreferenceReliable(entry->samples, entry->successes, entry->humans))
		entry = G_BotLearnMotorFind(BotLearn_CoarseKey(context), kind, stance, throwLevel, qfalse);
	if (!entry)
		return qfalse;
	if (!BotLearn_MotorPreferenceReliable(entry->samples, entry->successes, entry->humans) ||
		entry->samples < (bot_learningminsamples.integer > 5 ? bot_learningminsamples.integer : 5))
		return qfalse;
	profile->holdMs = (int)(entry->holdSum / entry->successes);
	profile->yawRate = entry->yawSum / entry->successes;
	profile->pitchRate = entry->pitchSum / entry->successes;
	profile->samples = entry->samples;
	profile->successes = entry->successes;
	profile->humans = entry->humans;
	return qtrue;
}

void G_BotLearnSaberReset(void)
{
	/* Map lifecycle reset only. Reloading persistent action preferences between
	 * duels must not erase the map-local technique evidence or pending outcomes. */
	memset(g_botLearnSaberCache, 0, sizeof(g_botLearnSaberCache));
	memset(g_botLearnSaberAttempts, 0, sizeof(g_botLearnSaberAttempts));
}

static botlearn_saber_entry_t *G_BotLearnSaberFind(int contextKey, int sequence,
	int stance, int enemyStance, int create)
{
	unsigned int slot = ((unsigned int)contextKey * 2654435761u + (unsigned int)sequence * 31u +
		(unsigned int)stance * 131u + (unsigned int)enemyStance * 397u) &
		(BOTLEARN_SABER_CACHE_SIZE - 1);
	int i;
	for (i = 0; i < 64; i++)
	{
		botlearn_saber_entry_t *entry = &g_botLearnSaberCache[slot];
		if (!entry->used)
		{
			if (!create)
				return NULL;
			entry->used = 1;
			entry->contextKey = contextKey;
			entry->sequence = sequence;
			entry->stance = stance;
			entry->enemyStance = enemyStance;
			return entry;
		}
		if (entry->contextKey == contextKey && entry->sequence == sequence &&
			entry->stance == stance && entry->enemyStance == enemyStance)
			return entry;
		slot = (slot + 1) & (BOTLEARN_SABER_CACHE_SIZE - 1);
	}
	return NULL;
}

static void G_BotLearnSaberOutcome(gentity_t *self)
{
	botlearn_saber_attempt_t *attempt;
	gentity_t *enemy;
	botlearn_saber_entry_t *entry;
	if (!self || !self->client || self->s.number < 0 || self->s.number >= MAX_CLIENTS)
		return;
	attempt = &g_botLearnSaberAttempts[self->s.number];
	if (!attempt->active)
		return;
	enemy = &g_entities[attempt->enemyNum];
	if (!BotLearn_SaberTechniqueEnabled(bot_learning.integer, bot_learningstrength.value,
		bot_learninghumansonly.integer) ||
		!enemy->inuse || !enemy->client ||
		self->client->sess.sessionTeam == TEAM_SPECTATOR ||
		enemy->client->sess.sessionTeam == TEAM_SPECTATOR ||
		self->client->ps.persistant[PERS_SPAWN_COUNT] != attempt->selfSpawn ||
		enemy->client->ps.persistant[PERS_SPAWN_COUNT] != attempt->enemySpawn ||
		(G_BotLearnDuelMode(self) != ((attempt->contextKey >> 16) & 3) &&
			self->health > 0 && enemy->health > 0) ||
		(self->client->ps.duelInProgress && self->client->ps.duelIndex != attempt->enemyNum) ||
		self->client->ps.fd.saberAnimLevel != attempt->stance ||
		enemy->client->ps.fd.saberAnimLevel != attempt->enemyStance ||
		(!attempt->complete && (level.time - attempt->startedAt > 5000 || self->health <= 0 || enemy->health <= 0)))
	{
		attempt->active = 0;
		return;
	}
	if (!attempt->complete || (level.time < attempt->outcomeAt && self->health > 0 && enemy->health > 0))
		return;
	/* Attributed damage over the recipe/outcome window is observational, not
	 * proof that the recipe itself caused every hit. Healing adds no reward. */
	/* In saber duels, the generic map-local recipe cache may only contain
	 * human-opponent evidence. Soak examples belong in the resettable counter
	 * store and must not silently overwhelm or survive a soak reset here. */
	if (((attempt->contextKey >> 16) & 3) != 0 || !(enemy->r.svFlags & SVF_BOT))
	{
		entry = G_BotLearnSaberFind(attempt->contextKey, attempt->sequence,
			attempt->stance, attempt->enemyStance, 1);
		if (entry)
			BotLearn_SaberAccumulate(&entry->stats, attempt->netDamage);
	}
	if (attempt->counterKey >= 0)
		G_BotCounterRecord(attempt->counterKey, attempt->counterSource,
			BotLearn_CounterComboChoice(attempt->counterTiming, attempt->sequence,
				attempt->counterMotor), attempt->netDamage, attempt->counterSkill);
	attempt->active = 0;
}

void G_BotLearnSaberAccepted(gentity_t *self, gentity_t *enemy,
	int sequence, int stage, int attackIndex)
{
	botlearn_saber_attempt_t *attempt;
	int contextKey, nextStage;
	if (!self || !self->client || !(self->r.svFlags & SVF_BOT) || !enemy || !enemy->client ||
		self->s.number < 0 || self->s.number >= MAX_CLIENTS ||
		enemy->s.number < 0 || enemy->s.number >= MAX_CLIENTS)
		return;
	attempt = &g_botLearnSaberAttempts[self->s.number];
	if (!BotLearn_SaberTechniqueEnabled(bot_learning.integer, bot_learningstrength.value,
		bot_learninghumansonly.integer))
	{
		attempt->active = 0;
		return;
	}
	G_BotLearnSaberOutcome(self);
	/* Do not overlap outcome windows or relabel an unfinished/engine-changed recipe. */
	if (attempt->active && attempt->complete)
		return;
	if (stage < 0 || sequence < 0 || sequence >= BOTLEARN_SABER_SEQUENCE_COUNT)
	{
		attempt->active = 0;
		return;
	}
	stage %= BOTLEARN_SABER_SEQUENCE_LENGTH;
	if (stage == 0)
	{
		memset(attempt, 0, sizeof(*attempt));
		attempt->counterKey = -1;
		contextKey = G_BotLearnLiveContextKey(self, enemy);
		if (!BotLearn_SaberTechniqueContextAllowed(contextKey))
			return;
		attempt->active = 1;
		attempt->sequence = sequence;
		attempt->enemyNum = enemy->s.number;
		attempt->contextKey = contextKey;
		attempt->startedAt = level.time;
		attempt->selfSpawn = self->client->ps.persistant[PERS_SPAWN_COUNT];
		attempt->enemySpawn = enemy->client->ps.persistant[PERS_SPAWN_COUNT];
		attempt->stance = self->client->ps.fd.saberAnimLevel;
		attempt->enemyStance = enemy->client->ps.fd.saberAnimLevel;
		if (g_counterTrials[self->s.number].active &&
			g_counterTrials[self->s.number].enemy == enemy->s.number &&
			!g_counterTrials[self->s.number].accepted &&
			level.time <= g_counterTrials[self->s.number].end)
		{
			attempt->counterKey = g_counterTrials[self->s.number].key;
			attempt->counterTiming = g_counterTrials[self->s.number].choice;
			attempt->counterMotor = g_counterTrials[self->s.number].motor;
			attempt->counterSource = g_counterTrials[self->s.number].source;
			attempt->counterSkill = g_counterTrials[self->s.number].skill;
		}
	}
	if (!attempt->active)
		return;
	nextStage = BotLearn_SaberSequenceAdvance(sequence, attempt->stage, stage, attackIndex,
		G_BotLearnDefenseState(self));
	if (attempt->sequence != sequence || attempt->enemyNum != enemy->s.number || nextStage < 0)
	{
		attempt->active = 0;
		return;
	}
	attempt->stage = nextStage;
	if (attempt->stage == BOTLEARN_SABER_SEQUENCE_LENGTH)
	{
		attempt->complete = 1;
		attempt->outcomeAt = level.time + BOTLEARN_OUTCOME_WINDOW_MS;
	}
}

void G_BotLearnSaberDamage(gentity_t *target, gentity_t *attacker, int damage)
{
	int i, result;
	if (target && target->client && target->s.number >= 0 && target->s.number < MAX_CLIENTS)
	{
		for (i = 0; i < MAX_CLIENTS; i++)
		{
			botlearn_counter_trial_t *t = &g_counterTrials[i];
			if (!t->active) continue;
			if (level.time > t->end)
			{
				G_BotCounterOutcome(&g_entities[i]);
				continue;
			}
			result = BotLearn_SaberAttributedDamage(i, t->enemy, target->s.number,
				attacker && attacker->client ? attacker->s.number : ENTITYNUM_WORLD,
				damage, &t->net);
			if (result < 0) t->active = 0;
			else if (result > 0 && target->health <= 0)
				G_BotCounterOutcome(&g_entities[i]);
		}
	}
	if (!target || !target->client || target->s.number < 0 || target->s.number >= MAX_CLIENTS ||
		!BotLearn_SaberTechniqueEnabled(bot_learning.integer, bot_learningstrength.value,
			bot_learninghumansonly.integer))
		return;
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		botlearn_saber_attempt_t *attempt = &g_botLearnSaberAttempts[i];
		if (!attempt->active)
			continue;
		if (attempt->complete && level.time > attempt->outcomeAt)
		{
			G_BotLearnSaberOutcome(&g_entities[i]);
			continue;
		}
		result = BotLearn_SaberAttributedDamage(i, attempt->enemyNum, target->s.number,
			attacker && attacker->client ? attacker->s.number : ENTITYNUM_WORLD,
			damage, &attempt->netDamage);
		if (result < 0)
			attempt->active = 0;
		else if (result > 0 && target->health <= 0 && attempt->complete)
			G_BotLearnSaberOutcome(&g_entities[i]);
	}
}

static void G_BotLearnNoteToken(botlearn_observer_t *obs, int token)
{
	if (token <= BOTLEARN_TOK_NONE || token >= BOTLEARN_TOK_COUNT)
		return;
	obs->lastTokenTime[token] = level.time;
	obs->lastToken = token;
	obs->lastTokenAt = level.time;
}

static qboolean G_BotLearnIsKickMove(int saberMove)
{
	return (saberMove >= LS_KICK_F && saberMove <= LS_KICK_L_AIR) ? qtrue : qfalse;
}

void G_BotLearnResetClient(int clientNum)
{
	int i;
	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
		return;
	memset(&g_botLearnObservers[clientNum], 0, sizeof(g_botLearnObservers[clientNum]));
	memset(&g_botLearnSaberAttempts[clientNum], 0, sizeof(g_botLearnSaberAttempts[clientNum]));
	memset(&g_counterTrials[clientNum], 0, sizeof(g_counterTrials[clientNum]));
	for (i = 0; i < MAX_CLIENTS; i++)
	{
		if (g_botLearnSaberAttempts[i].active && g_botLearnSaberAttempts[i].enemyNum == clientNum)
			g_botLearnSaberAttempts[i].active = 0;
		if (g_counterTrials[i].active && g_counterTrials[i].enemy == clientNum)
			g_counterTrials[i].active = 0;
	}
}

void G_BotLearnObserveClient(gentity_t *ent)
{
	botlearn_observer_t *obs;
	playerState_t *ps;
	qboolean grounded, knockedDown, inAttack, crouch;
	int handExtend;

	if (!ent || !ent->client || ent->s.number < 0 || ent->s.number >= MAX_CLIENTS)
		return;

	obs = &g_botLearnObservers[ent->s.number];
	ps = &ent->client->ps;
	G_BotLearnSaberOutcome(ent);
	G_BotCounterOutcome(ent);
	if (ent->health <= 0 || ent->client->sess.sessionTeam == TEAM_SPECTATOR)
	{
		obs->initialized = qfalse;
		return;
	}

	grounded = (ps->groundEntityNum != ENTITYNUM_NONE) ? qtrue : qfalse;
	knockedDown = BG_InKnockDown(ps->legsAnim) ? qtrue : qfalse;
	crouch = grounded && (ps->pm_flags & PMF_DUCKED) && ent->client->pers.cmd.upmove < 0 &&
		BotLearn_CrouchAnimationAllowed(ps->legsAnim, ps->torsoAnim,
			ps->saberMove >= 0 && ps->saberMove < LS_MOVE_MAX,
			ps->saberMove == LS_ROLL_STAB);
	handExtend = (ps->forceHandExtendTime > level.time) ? ps->forceHandExtend : HANDEXTEND_NONE;

	if (!obs->initialized)
	{
		memset(obs, 0, sizeof(*obs));
		obs->initialized = qtrue;
		obs->lastHandExtend = handExtend;
		obs->lastPowersActive = ps->fd.forcePowersActive;
		obs->lastSaberMove = ps->saberMove;
		obs->lastSaberInFlight = ps->saberInFlight ? qtrue : qfalse;
		obs->lastGrounded = grounded;
		obs->lastKnockdown = knockedDown;
		obs->lastCrouch = crouch;
		return;
	}

	if (handExtend != obs->lastHandExtend)
	{
		if (handExtend == HANDEXTEND_FORCEPUSH)
			G_BotLearnNoteToken(obs, BOTLEARN_TOK_PUSH);
		else if (handExtend == HANDEXTEND_FORCEPULL)
			G_BotLearnNoteToken(obs, BOTLEARN_TOK_PULL);
	}
	if ((ps->fd.forcePowersActive & (1 << FP_GRIP)) && !(obs->lastPowersActive & (1 << FP_GRIP)))
		G_BotLearnNoteToken(obs, BOTLEARN_TOK_GRIP);
	if ((ps->fd.forcePowersActive & (1 << FP_DRAIN)) && !(obs->lastPowersActive & (1 << FP_DRAIN)))
		G_BotLearnNoteToken(obs, BOTLEARN_TOK_DRAIN);
	if (ps->saberInFlight && !obs->lastSaberInFlight)
		G_BotLearnNoteToken(obs, BOTLEARN_TOK_THROW);

	inAttack = BG_SaberInAttack(ps->saberMove) ? qtrue : qfalse;
	if (ps->saberMove != obs->lastSaberMove)
	{
		if (G_BotLearnIsKickMove(ps->saberMove))
			G_BotLearnNoteToken(obs, BOTLEARN_TOK_KICK);
		else if (inAttack)
			G_BotLearnNoteToken(obs, BOTLEARN_TOK_SWING);
	}
	if (!grounded && obs->lastGrounded && ps->velocity[2] > 0.0f)
		G_BotLearnNoteToken(obs, BOTLEARN_TOK_JUMP);
	if (knockedDown && !obs->lastKnockdown)
		G_BotLearnNoteToken(obs, BOTLEARN_TOK_KNOCKDOWN);
	if (crouch && !obs->lastCrouch)
		G_BotLearnNoteToken(obs, BOTLEARN_TOK_CROUCH);

	obs->lastHandExtend = handExtend;
	obs->lastPowersActive = ps->fd.forcePowersActive;
	obs->lastSaberMove = ps->saberMove;
	obs->lastSaberInFlight = ps->saberInFlight ? qtrue : qfalse;
	obs->lastGrounded = grounded;
	obs->lastKnockdown = knockedDown;
	obs->lastCrouch = crouch;
}

int G_BotLearnLastTokenTime(int clientNum, int token)
{
	if (clientNum < 0 || clientNum >= MAX_CLIENTS || token <= BOTLEARN_TOK_NONE || token >= BOTLEARN_TOK_COUNT)
		return 0;
	if (!g_botLearnObservers[clientNum].initialized)
		return 0;
	return g_botLearnObservers[clientNum].lastTokenTime[token];
}

qboolean G_BotLearnRecentToken(int clientNum, int token, int maxAgeMs)
{
	const int t = G_BotLearnLastTokenTime(clientNum, token);
	return (t > 0 && level.time - t <= maxAgeMs) ? qtrue : qfalse;
}

int G_BotLearnLatestToken(int clientNum, int maxAgeMs)
{
	const botlearn_observer_t *obs;

	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
		return BOTLEARN_TOK_NONE;
	obs = &g_botLearnObservers[clientNum];
	if (!obs->initialized || obs->lastTokenAt <= 0 || level.time - obs->lastTokenAt > maxAgeMs)
		return BOTLEARN_TOK_NONE;
	return obs->lastToken;
}

// ---------------------------------------------------------------------------------------
// Learned outcome cache
// ---------------------------------------------------------------------------------------

#define BOTLEARN_CACHE_SIZE 32768	// power of two
#define BOTLEARN_FOLLOW_ANY BOTLEARN_TOK_COUNT
#define BOTLEARN_PPK_STIMULUS (BOTLEARN_TOK_COUNT + 1)

typedef struct
{
	int used;
	int contextKey;
	int stimulus;
	int response;
	int follow1;
	float samples;		// source-weighted sample count
	float humanSamples;
	float botSamples;
	float excessWins;	// wins above the source's baseline win rate (weighted)
	float netDamage;	// weighted
} botlearn_cache_entry_t;

static botlearn_cache_entry_t g_botLearnCache[BOTLEARN_CACHE_SIZE];
static int g_botLearnCacheCount;

static unsigned int G_BotLearnHash(int contextKey, int stimulus, int response, int follow1)
{
	unsigned int h = (unsigned int)contextKey * 2654435761u;
	h ^= (unsigned int)(stimulus * 31 + response) * 2246822519u;
	h ^= (unsigned int)follow1 * 3266489917u;
	h ^= h >> 15;
	return h & (BOTLEARN_CACHE_SIZE - 1);
}

static botlearn_cache_entry_t *G_BotLearnCacheFind(int contextKey, int stimulus, int response, int follow1,
	qboolean create)
{
	unsigned int idx = G_BotLearnHash(contextKey, stimulus, response, follow1);
	int probes;

	for (probes = 0; probes < BOTLEARN_CACHE_SIZE; probes++)
	{
		botlearn_cache_entry_t *e = &g_botLearnCache[idx];
		if (!e->used)
		{
			//Keep the table at most 3/4 full so probing stays short.
			if (!create || g_botLearnCacheCount >= (BOTLEARN_CACHE_SIZE * 3) / 4)
				return NULL;
			e->used = 1;
			e->contextKey = contextKey;
			e->stimulus = stimulus;
			e->response = response;
			e->follow1 = follow1;
			g_botLearnCacheCount++;
			return e;
		}
		if (e->contextKey == contextKey && e->stimulus == stimulus &&
			e->response == response && e->follow1 == follow1)
			return e;
		idx = (idx + 1) & (BOTLEARN_CACHE_SIZE - 1);
	}
	return NULL;
}

void G_BotLearnCacheClear(void)
{
	G_BotLearnMotorCacheClear();
	memset(g_botLearnCache, 0, sizeof(g_botLearnCache));
	g_botLearnCacheCount = 0;
}

int G_BotLearnCacheCount(void)
{
	return g_botLearnCacheCount;
}

static void G_BotLearnCacheAccumulate(int sourceKind, int contextKey, int stimulus,
	int response, int follow1, float samples, float excessWins, float netDamage)
{
	botlearn_cache_entry_t *e = G_BotLearnCacheFind(contextKey, stimulus, response, follow1, qtrue);

	if (!e)
		return;
	e->samples += samples;
	if (sourceKind == BOTLEARN_SOURCE_BOT)
		e->botSamples += samples;
	else
		e->humanSamples += samples;
	e->excessWins += excessWins;
	e->netDamage += netDamage;
}

// samples/excessWins/netDamage are already weighted by source (BotLearn_SourceWeight) and
// excessWins is relative to the source's baseline win rate (BotLearn_ExcessWins).
void G_BotLearnCacheAdd(int sourceKind, int contextKey, int stimulus, int response, int follow1,
	float samples, float excessWins, float netDamage)
{
	const int coarseKey = BotLearn_CoarseKey(contextKey);

	if (samples <= 0.0f || stimulus <= BOTLEARN_TOK_NONE || stimulus >= BOTLEARN_TOK_COUNT ||
		!BotLearn_IsResponseToken(response))
		return;
	if (sourceKind != BOTLEARN_SOURCE_BOT)
		sourceKind = BOTLEARN_SOURCE_HUMAN;
	if (follow1 < BOTLEARN_TOK_NONE || follow1 >= BOTLEARN_TOK_COUNT)
		follow1 = BOTLEARN_TOK_NONE;

	//Each row feeds the exact context and the coarse (force/range/stance-only) fallback,
	//both for its specific follow-up and for "any follow-up".
	G_BotLearnCacheAccumulate(sourceKind, contextKey, stimulus, response,
		BOTLEARN_FOLLOW_ANY, samples, excessWins, netDamage);
	G_BotLearnCacheAccumulate(sourceKind, coarseKey, stimulus, response,
		BOTLEARN_FOLLOW_ANY, samples, excessWins, netDamage);
	G_BotLearnCacheAccumulate(sourceKind, contextKey, stimulus, response, follow1,
		samples, excessWins, netDamage);
	G_BotLearnCacheAccumulate(sourceKind, coarseKey, stimulus, response, follow1,
		samples, excessWins, netDamage);
}

void G_BotLearnCacheAddPPK(int sourceKind, int contextKey, int first, int withThrow,
	float samples, float excessWins, float netDamage)
{
	if (samples <= 0.0f || (first != BOTLEARN_TOK_PULL && first != BOTLEARN_TOK_PUSH) ||
		(withThrow != 0 && withThrow != 1))
		return;
	G_BotLearnCacheAccumulate(sourceKind, contextKey, BOTLEARN_PPK_STIMULUS, first,
		withThrow, samples, excessWins, netDamage);
	G_BotLearnCacheAccumulate(sourceKind, BotLearn_CoarseKey(contextKey), BOTLEARN_PPK_STIMULUS,
		first, withThrow, samples, excessWins, netDamage);
}

static int G_BotLearnMinSamples(void)
{
	return (bot_learningminsamples.integer > 0) ? bot_learningminsamples.integer : BOTLEARN_DEFAULT_MIN_SAMPLES;
}

int G_BotLearnSaberBonus(gentity_t *self, gentity_t *enemy, int sequence, float skill)
{
	const botlearn_saber_entry_t *entry;
	int contextKey;
	if (!self || !self->client || !enemy || !enemy->client ||
		!BotLearn_SaberTechniqueEnabled(bot_learning.integer, bot_learningstrength.value,
			bot_learninghumansonly.integer) ||
		sequence < 0 || sequence >= BOTLEARN_SABER_SEQUENCE_COUNT)
		return 0;
	contextKey = G_BotLearnLiveContextKey(self, enemy);
	if (!BotLearn_SaberTechniqueContextAllowed(contextKey))
		return 0;
	entry = G_BotLearnSaberFind(contextKey, sequence,
		self->client->ps.fd.saberAnimLevel, enemy->client->ps.fd.saberAnimLevel, 0);
	if (!entry)
		return 0;
	/* Exact technique+context only: generic swing outcomes never fabricate
	 * technique evidence, and defense/mode/footing are not pooled away. */
	return BotLearn_WeightBonus(BotLearn_ScoreRelative(entry->stats.samples, 0.0f, entry->stats.netDamage),
		entry->stats.samples, G_BotLearnMinSamples(), bot_learningstrength.value, skill);
}

int G_BotLearnFooting(gentity_t *self, gentity_t *enemy)
{
	if (!self || !self->client || !enemy || !enemy->client)
		return -1;
	return BotLearn_FootingCategory(self->client->ps.velocity[0], self->client->ps.velocity[1],
		enemy->client->ps.origin[0] - self->client->ps.origin[0],
		enemy->client->ps.origin[1] - self->client->ps.origin[1],
		self->client->ps.groundEntityNum != ENTITYNUM_NONE);
}

int G_BotLearnLiveContextKey(gentity_t *self, gentity_t *enemy)
{
	vec3_t diff;

	if (!self || !self->client || !enemy || !enemy->client)
		return -1;
	VectorSubtract(enemy->client->ps.origin, self->client->ps.origin, diff);
	return BotLearn_ContextFooting(BotLearn_ContextSafety(BotLearn_ContextKey(self->health + self->client->ps.stats[STAT_ARMOR],
		enemy->health + enemy->client->ps.stats[STAT_ARMOR],
		self->client->ps.fd.forcePower, enemy->client->ps.fd.forcePower,
		BotLearn_RangeBucket(VectorLength(diff)),
		self->client->ps.fd.saberAnimLevel, enemy->client->ps.fd.saberAnimLevel),
		G_BotLearnDuelMode(self),
		G_BotLearnDefenseState(self), G_BotLearnDefenseState(enemy),
		PM_SaberInReturn(self->client->ps.saberMove), PM_SaberInReturn(enemy->client->ps.saberMove),
		self->client->ps.groundEntityNum == ENTITYNUM_NONE,
		enemy->client->ps.groundEntityNum == ENTITYNUM_NONE), G_BotLearnFooting(self, enemy));
}

// Pool the live context with similar contexts (BotLearn_NeighborKey/BotLearn_NeighborWeight)
// into *out. Returns qfalse when nothing similar has been recorded.
static qboolean G_BotLearnPoolSimilar(int contextKey, int stimulus, int response, int followKey,
	botlearn_cache_entry_t *out)
{
	int a, b, c, d;

	memset(out, 0, sizeof(*out));
	for (a = -BOTLEARN_NEIGHBOR_MAX_DISTANCE; a <= BOTLEARN_NEIGHBOR_MAX_DISTANCE; a++)
		for (b = -BOTLEARN_NEIGHBOR_MAX_DISTANCE; b <= BOTLEARN_NEIGHBOR_MAX_DISTANCE; b++)
			for (c = -BOTLEARN_NEIGHBOR_MAX_DISTANCE; c <= BOTLEARN_NEIGHBOR_MAX_DISTANCE; c++)
				for (d = -BOTLEARN_NEIGHBOR_MAX_DISTANCE; d <= BOTLEARN_NEIGHBOR_MAX_DISTANCE; d++)
				{
					const int steps = abs(a) + abs(b) + abs(c) + abs(d);
					const float weight = BotLearn_NeighborWeight(steps);
					const int key = BotLearn_NeighborKey(contextKey, a, b, c, d);
					const botlearn_cache_entry_t *e;

					if (weight <= 0.0f || key < 0)
						continue;
					e = G_BotLearnCacheFind(key, stimulus, response, followKey, qfalse);
					if (!e)
						continue;
					out->samples += e->samples * weight;
					out->humanSamples += e->humanSamples * weight;
					out->botSamples += e->botSamples * weight;
					out->excessWins += e->excessWins * weight;
					out->netDamage += e->netDamage * weight;
				}
	out->used = out->samples > 0.0f;
	return out->used ? qtrue : qfalse;
}

static const botlearn_cache_entry_t *G_BotLearnFindBonusEntry(int contextKey, int stimulus,
	int response, int followKey, int minSamples, qboolean live, botlearn_cache_entry_t *pooled)
{
	const botlearn_cache_entry_t *entry = NULL;

	if (!live)
		return NULL;
	entry = G_BotLearnCacheFind(contextKey, stimulus, response, followKey, qfalse);
	if ((!entry || entry->samples < minSamples) &&
		G_BotLearnPoolSimilar(contextKey, stimulus, response, followKey, pooled) &&
		pooled->samples >= minSamples)
		entry = pooled;
	if (!entry || entry->samples < minSamples)
		entry = G_BotLearnCacheFind(BotLearn_CoarseKey(contextKey), stimulus, response,
			followKey, qfalse);
	return entry && entry->samples >= minSamples ? entry : NULL;
}

int G_BotLearnPPKBonus(gentity_t *self, gentity_t *enemy, int first, int withThrow, float skill)
{
	botlearn_cache_entry_t pooled;
	const botlearn_cache_entry_t *entry;
	int key;
	if (!bot_learning.integer || bot_learningstrength.value <= 0.0f || !self || !enemy)
		return 0;
	key = G_BotLearnLiveContextKey(self, enemy);
	if (key < 0 || ((key >> 16) & 3) != 1)
		return 0;
	entry = G_BotLearnFindBonusEntry(key, BOTLEARN_PPK_STIMULUS, first, withThrow,
		G_BotLearnMinSamples(), qtrue, &pooled);
	if (!entry)
		return 0;
	return BotLearn_WeightBonus(BotLearn_ScoreRelative(entry->samples, entry->excessWins,
		entry->netDamage), entry->samples, G_BotLearnMinSamples(), bot_learningstrength.value, skill);
}

// Additive learned weight for choosing `response` (and optionally `follow1`, or
// BOTLEARN_TOK_NONE for any follow-up) after the opponent's `stimulus` in the live context.
// Without enough live data the built-in baseline (BotLearn_BaselineBonus, scaled by
// bot_learningbaseline) is used instead. Returns 0 when both are off or have no entry.
int G_BotLearnBonus(gentity_t *self, gentity_t *enemy, int stimulus, int response, int follow1, float skill)
{
	const botlearn_cache_entry_t *e = NULL;
	botlearn_cache_entry_t pooled;
	const int followKey = (follow1 > BOTLEARN_TOK_NONE && follow1 < BOTLEARN_TOK_COUNT) ? follow1 : BOTLEARN_FOLLOW_ANY;
	const int minSamples = G_BotLearnMinSamples();
	const qboolean live = (bot_learning.integer && bot_learningstrength.value > 0.0f && g_botLearnCacheCount) ?
		qtrue : qfalse;
	int contextKey;
	int bonus;
	int noise;

	if (!live && bot_learningbaseline.value <= 0.0f)
		return 0;
	if (stimulus <= BOTLEARN_TOK_NONE)
		stimulus = BOTLEARN_TOK_IDLE;
	contextKey = G_BotLearnLiveContextKey(self, enemy);
	if (contextKey < 0)
		return 0;
	if (((contextKey >> 16) & 3) >= 2)
		return 0;

	e = G_BotLearnFindBonusEntry(contextKey, stimulus, response, followKey,
		minSamples, live, &pooled);
	if (e && e->samples >= minSamples)
	{
		bonus = BotLearn_WeightBonus(BotLearn_ScoreRelative(e->samples, e->excessWins, e->netDamage), e->samples,
			minSamples, bot_learningstrength.value, skill);
	}
	else
	{
		bonus = BotLearn_BaselineBonus(contextKey, stimulus, response, followKey,
			bot_learningbaseline.value, skill);
		if (!bonus)
			return 0;
	}
	noise = BotLearn_SampleNoise(skill);
	if (noise > 0)
		bonus += Q_irand(-noise, noise);
	return Com_Clampi(-BOTLEARN_BONUS_CAP, BOTLEARN_BONUS_CAP, bonus);
}

void G_BotLearnBonusSources(gentity_t *self, gentity_t *enemy, int stimulus, int response,
	int follow1, float skill, float *humanSamples, float *botSamples, qboolean *baseline)
{
	const int followKey = (follow1 > BOTLEARN_TOK_NONE && follow1 < BOTLEARN_TOK_COUNT) ?
		follow1 : BOTLEARN_FOLLOW_ANY;
	const int minSamples = G_BotLearnMinSamples();
	const qboolean live = (bot_learning.integer && bot_learningstrength.value > 0.0f &&
		g_botLearnCacheCount) ? qtrue : qfalse;
	const botlearn_cache_entry_t *entry;
	botlearn_cache_entry_t pooled;
	int contextKey;

	if (humanSamples)
		*humanSamples = 0.0f;
	if (botSamples)
		*botSamples = 0.0f;
	if (baseline)
		*baseline = qfalse;
	if (stimulus <= BOTLEARN_TOK_NONE)
		stimulus = BOTLEARN_TOK_IDLE;
	contextKey = G_BotLearnLiveContextKey(self, enemy);
	if (contextKey < 0 || ((contextKey >> 16) & 3) >= 2)
		return;
	entry = G_BotLearnFindBonusEntry(contextKey, stimulus, response, followKey,
		minSamples, live, &pooled);
	if (entry)
	{
		if (humanSamples)
			*humanSamples = entry->humanSamples;
		if (botSamples)
			*botSamples = entry->botSamples;
	}
	else if (baseline && bot_learningbaseline.value > 0.0f &&
		BotLearn_BaselineBonus(contextKey, stimulus, response, followKey,
			bot_learningbaseline.value, skill))
		*baseline = qtrue;
}

// Debug: best scoring responses per (coarse context, stimulus) with enough samples.
#define BOTLEARN_DEBUG_MAX_ROWS 4096

static int QDECL G_BotLearnCompareDebugRows(const void *a, const void *b)
{
	const botlearn_cache_entry_t *ea = *(const botlearn_cache_entry_t * const *)a;
	const botlearn_cache_entry_t *eb = *(const botlearn_cache_entry_t * const *)b;
	float sa, sb;

	if (ea->contextKey != eb->contextKey)
		return ea->contextKey - eb->contextKey;
	if (ea->stimulus != eb->stimulus)
		return ea->stimulus - eb->stimulus;
	sa = BotLearn_ScoreRelative(ea->samples, ea->excessWins, ea->netDamage);
	sb = BotLearn_ScoreRelative(eb->samples, eb->excessWins, eb->netDamage);
	return (sa > sb) ? -1 : (sa < sb) ? 1 : 0;
}

void G_BotLearnDebugPrint(int maxLines)
{
	static const botlearn_cache_entry_t *rows[BOTLEARN_DEBUG_MAX_ROWS];
	const int minSamples = G_BotLearnMinSamples();
	int i, count = 0, lines = 0;

	Com_Printf("^5Bot learning: %i cached entries (min samples %i)\n", g_botLearnCacheCount, minSamples);
	for (i = 0; i < BOTLEARN_CACHE_SIZE && count < BOTLEARN_DEBUG_MAX_ROWS; i++)
	{
		const botlearn_cache_entry_t *e = &g_botLearnCache[i];
		if (e->used && (e->contextKey & BOTLEARN_COARSE_KEY_FLAG) && e->follow1 == BOTLEARN_FOLLOW_ANY &&
			e->samples >= minSamples)
			rows[count++] = e;
	}
	qsort(rows, count, sizeof(rows[0]), G_BotLearnCompareDebugRows);

	for (i = 0; i < count && lines < maxLines; )
	{
		const botlearn_cache_entry_t *best = rows[i];
		int j = i + 1;

		Com_Printf("selfF %i enemyF %i range %i | vs %-9s -> %-9s %6.1f (%.1f)",
			best->contextKey & 3, (best->contextKey >> 2) & 3, (best->contextKey >> 4) & 3,
			BotLearn_TokenName(best->stimulus), BotLearn_TokenName(best->response),
			BotLearn_ScoreRelative(best->samples, best->excessWins, best->netDamage), best->samples);
		while (j < count && rows[j]->contextKey == best->contextKey && rows[j]->stimulus == best->stimulus)
		{
			if (j - i < 3)
				Com_Printf(" | %s %.1f (%.1f)", BotLearn_TokenName(rows[j]->response),
					BotLearn_ScoreRelative(rows[j]->samples, rows[j]->excessWins, rows[j]->netDamage), rows[j]->samples);
			j++;
		}
		Com_Printf("\n");
		lines++;
		i = j;
	}
}
