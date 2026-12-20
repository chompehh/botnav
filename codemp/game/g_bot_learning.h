#ifndef G_BOT_LEARNING_H
#define G_BOT_LEARNING_H
#include <math.h>
#include "anims.h"

/*
 * Pure (engine-free) helpers for the bot sequence-learning system.
 *
 * At the end of every tracked duel each participant's event stream is turned into short
 * sequences: an opponent stimulus (or IDLE when we acted on our own initiative), our
 * response, and up to two follow-ups. Each sequence is tagged with a context key built
 * from HP+armor / force / range / stance buckets for both sides at the moment we chose
 * the response, and scored by the net damage over the next two seconds plus the duel
 * result. The aggregated counts are reloaded on map start and feed a capped, skill-scaled
 * bonus into the bot's existing reaction/combo weights.
 */

typedef enum
{
	BOTLEARN_TOK_NONE = 0,
	BOTLEARN_TOK_IDLE,
	BOTLEARN_TOK_PUSH,
	BOTLEARN_TOK_PULL,
	BOTLEARN_TOK_GRIP,
	BOTLEARN_TOK_DRAIN,
	BOTLEARN_TOK_THROW,
	BOTLEARN_TOK_SWING,
	BOTLEARN_TOK_KICK,
	BOTLEARN_TOK_JUMP,
	BOTLEARN_TOK_KNOCKDOWN,
	/* Wall-escape responses (appended so stored token ids keep their meaning). */
	BOTLEARN_TOK_WALLRUN,
	BOTLEARN_TOK_ROLL,
	BOTLEARN_TOK_HOP,
	BOTLEARN_TOK_CROUCH,
	BOTLEARN_TOK_COUNT
} botlearn_token_t;

#define BOTLEARN_OPPONENT_PATTERN_SLOTS 8
#define BOTLEARN_OPPONENT_PATTERN_WINDOW_MS 8000

typedef struct
{
	int token, time, mirrored;
} botlearn_pattern_event_t;

typedef struct
{
	int target, connectTime, targetSpawn, selfSpawn, next;
	botlearn_pattern_event_t events[BOTLEARN_OPPONENT_PATTERN_SLOTS];
} botlearn_opponent_pattern_t;

static inline void BotLearn_PatternResetTarget(botlearn_opponent_pattern_t *pattern,
	int target, int connectTime, int targetSpawn, int selfSpawn)
{
	int i;
	if (pattern->target == target && pattern->connectTime == connectTime &&
		pattern->targetSpawn == targetSpawn && pattern->selfSpawn == selfSpawn)
		return;
	pattern->target = target;
	pattern->connectTime = connectTime;
	pattern->targetSpawn = targetSpawn;
	pattern->selfSpawn = selfSpawn;
	pattern->next = 0;
	for (i = 0; i < BOTLEARN_OPPONENT_PATTERN_SLOTS; i++)
	{
		pattern->events[i].token = BOTLEARN_TOK_NONE;
		pattern->events[i].time = 0;
		pattern->events[i].mirrored = 0;
	}
}

static inline void BotLearn_PatternObserve(botlearn_opponent_pattern_t *pattern,
	int token, int time, int ownTime)
{
	int i;
	if (token <= BOTLEARN_TOK_IDLE || token >= BOTLEARN_TOK_COUNT || time <= 0)
		return;
	for (i = 0; i < BOTLEARN_OPPONENT_PATTERN_SLOTS; i++)
		if (pattern->events[i].token == token && pattern->events[i].time == time)
			return;
	i = pattern->next;
	pattern->events[i].token = token;
	pattern->events[i].time = time;
	pattern->events[i].mirrored = ownTime > 0 && time > ownTime && time - ownTime <= 1200;
	pattern->next = (i + 1) % BOTLEARN_OPPONENT_PATTERN_SLOTS;
}

static inline int BotLearn_PatternCount(const botlearn_opponent_pattern_t *pattern,
	int token, int now, int mirroredOnly)
{
	int i, count = 0;
	for (i = 0; i < BOTLEARN_OPPONENT_PATTERN_SLOTS; i++)
	{
		const botlearn_pattern_event_t *event = &pattern->events[i];
		if (event->token == token && event->time > 0 && now >= event->time &&
			now - event->time <= BOTLEARN_OPPONENT_PATTERN_WINDOW_MS &&
			(!mirroredOnly || event->mirrored))
			count++;
	}
	return count;
}

/* SQL CASE arms mapping token ids to BotLearn_TokenName strings (keep in sync). */
#define BOTLEARN_SQL_TOKEN_CASES \
	"WHEN 1 THEN 'idle' WHEN 2 THEN 'push' WHEN 3 THEN 'pull' WHEN 4 THEN 'grip' WHEN 5 THEN 'drain' " \
	"WHEN 6 THEN 'throw' WHEN 7 THEN 'swing' WHEN 8 THEN 'kick' WHEN 9 THEN 'jump' WHEN 10 THEN 'knockdown' " \
	"WHEN 11 THEN 'wallrun' WHEN 12 THEN 'roll' WHEN 13 THEN 'hop' WHEN 14 THEN 'crouch' ELSE 'none'"

#define BOTLEARN_RESPONSE_WINDOW_MS 700
#define BOTLEARN_FOLLOWUP_WINDOW_MS 1000
#define BOTLEARN_OUTCOME_WINDOW_MS 2000
#define BOTLEARN_IDLE_GAP_MS 1000
#define BOTLEARN_REPEAT_COLLAPSE_MS 400
#define BOTLEARN_MAX_FOLLOWUPS 2
#define BOTLEARN_PRIOR_SAMPLES 8.0f
/* Weight of the (baseline-relative) win rate next to the mean net damage. */
#define BOTLEARN_WIN_WEIGHT 8.0f
/* Sample count at which the learned bonus reaches half its full strength. */
#define BOTLEARN_CONFIDENCE_SAMPLES 20.0f
/* Bot-performed rows count this much of a human row: poor bot execution of a good action
 * should not teach that the action itself loses. */
#define BOTLEARN_BOT_SAMPLE_WEIGHT 0.25f
#define BOTLEARN_DEFAULT_MIN_SAMPLES 4
#define BOTLEARN_BONUS_CAP 30
#define BOTLEARN_COARSE_KEY_FLAG 0x8000
#define BOTLEARN_CONTEXT_VERSION_FLAG (1 << 29)
#define BOTLEARN_FOOTING_CONTEXT_FLAG (1 << 30)
#define BOTLEARN_FOOTING_MASK ((1 << 14) | (1 << 28))
#define BOTLEARN_CONTEXT_SAFETY_MASK 0x7FFF4000

/* Separate technique namespace: never reinterpret the persisted action-token IDs.
 * Attack indices use the engine's seven ordinary attacks (TL2BR through T2B).
 * All twelve complete recipes are experimental, not demonstrated intentional or
 * effective human combos. Recorded horizontal alternation supports a frequency
 * prior only; the mixed recipes receive a lower exploratory prior. */
#define BOTLEARN_SABER_SEQUENCE_COUNT 12
#define BOTLEARN_SABER_SEQUENCE_LENGTH 3

/* Counter trials are separate from action-token and recorded motor evidence.
 * V2 stores opponent source and uses four motor choices; V1 is not reinterpreted. */
#define BOTLEARN_COUNTER_CHOICES 4
#define BOTLEARN_COUNTER_ESCAPE 3
#define BOTLEARN_COUNTER_SOAK_KEY (1 << 20)
#define BOTLEARN_COUNTER_SKILL_SHIFT 21
/* The source cache and skill cache are separate tables. In the source cache
 * bits 21-22 encode rating; in the skill cache they encode skill and rating
 * moves to bits 23-24. */
#define BOTLEARN_COUNTER_SOURCE_RATING_SHIFT 21
#define BOTLEARN_COUNTER_RATING_SHIFT 23
#define BOTLEARN_COUNTER_RATING_HIGH (1 << BOTLEARN_COUNTER_SOURCE_RATING_SHIFT)
#define BOTLEARN_COUNTER_RATING_ELITE (2 << BOTLEARN_COUNTER_SOURCE_RATING_SHIFT)

static inline int BotLearn_CounterRatingWeight(int tier)
{
	return tier == 2 ? 6 : tier == 1 ? 4 : 2;
}

static inline int BotLearn_CounterRatingSource(int rated, float elo)
{
	if (!rated || !isfinite(elo)) return 0;
	return elo > 1200.0f ? BOTLEARN_COUNTER_RATING_ELITE :
		elo > 1100.0f ? BOTLEARN_COUNTER_RATING_HIGH : 0;
}

static inline int BotLearn_CounterLeastSampled(const int *samples, int count, int roll)
{
	int i, best, start;
	if (count <= 0) return -1;
	start = roll >= 0 ? roll % count : 0;
	best = start;
	for (i = 1; i < count; i++)
	{
		int candidate = (start + i) % count;
		if (samples[candidate] < samples[best]) best = candidate;
	}
	return best;
}

static inline int BotLearn_CounterSoakExplore(int source, int humanConnected)
{
	return source == BOTLEARN_COUNTER_SOAK_KEY && !humanConnected;
}

/* Command transitions are only evidence when both adjacent samples are observed. */
static inline int BotLearn_CrouchEdge(int previousValid, int previousUp, int up,
	int grounded, int elapsed)
{
	return previousValid && previousUp >= 0 && up < 0 && grounded &&
		elapsed >= 0 && elapsed <= 100;
}
#define BOTLEARN_COUNTER_RECIPE_BASE BOTLEARN_COUNTER_CHOICES
#define BOTLEARN_COUNTER_FAMILIES (6 + BOTLEARN_SABER_SEQUENCE_COUNT)
#define BOTLEARN_COUNTER_MOTORS 4
#define BOTLEARN_COUNTER_COMBO_BASE (BOTLEARN_COUNTER_RECIPE_BASE + \
	BOTLEARN_COUNTER_CHOICES * BOTLEARN_COUNTER_FAMILIES * BOTLEARN_COUNTER_MOTORS)
#define BOTLEARN_COUNTER_STORE_CHOICES (BOTLEARN_COUNTER_COMBO_BASE + \
	BOTLEARN_COUNTER_CHOICES * BOTLEARN_SABER_SEQUENCE_COUNT * BOTLEARN_COUNTER_MOTORS)

static inline int BotLearn_CounterSource(int ownDuel, int saberOnly, int enemyBot,
	int soak, int targetMode)
{
	if (!ownDuel || !saberOnly)
		return -1;
	if (!enemyBot)
		return 0;
	return soak && targetMode == -5 ? BOTLEARN_COUNTER_SOAK_KEY : -1;
}

/* BG_InRoll also requires a live legs timer, which the captured event lacks.
 * Conservatively exclude roll animations even if their timer may have expired. */
static inline int BotLearn_CrouchAnimationAllowed(int legs, int torso, int saberMoveKnown,
	int rollStab)
{
	if (legs < 0 || legs >= MAX_TOTALANIMATIONS || torso < 0 ||
		torso >= MAX_TOTALANIMATIONS || !saberMoveKnown || rollStab ||
		legs == BOTH_ROLL_STAB || torso == BOTH_ROLL_STAB)
		return 0;
	switch (legs)
	{
	case BOTH_GETUP_BROLL_B: case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L: case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B: case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L: case BOTH_GETUP_FROLL_R:
	case BOTH_ROLL_F: case BOTH_ROLL_B: case BOTH_ROLL_R: case BOTH_ROLL_L:
		return 0;
	default:
		return 1;
	}
}

/* Cap aggregate soak influence, rather than merely discounting each sample:
 * even unlimited self-play cannot overwhelm repeated human-opponent outcomes. */
static inline void BotLearn_CounterMerge(int humanSamples, int humanNet,
	int soakSamples, int soakNet, int *samples, int *net)
{
	int soakWeight = soakSamples < 4 ? soakSamples : 4;
	*samples = humanSamples * 4 + soakWeight;
	*net = humanNet * 4;
	if (soakSamples > 0)
		*net += (int)((double)soakNet * soakWeight / soakSamples);
}

static inline int BotLearn_CounterSkillBand(int rated, float elo, int sessionDuels, int sessionWins)
{
	int band;
	if (!rated && sessionDuels < 4)
		return -1;
	band = rated ? (elo < 900.0f ? 0 : elo >= 1100.0f ? 2 : 1) : 1;
	if (sessionDuels >= 4)
	{
		if (sessionWins * 100 >= sessionDuels * 70) band++;
		else if (sessionWins * 100 <= sessionDuels * 30) band--;
	}
	if (band < 0) band = 0;
	if (band > 2) band = 2;
	return band;
}

static inline void BotLearn_CounterMergeRelevant(int humanSamples, int humanNet,
	int skillSamples, int skillNet, int soakSamples, int soakNet, int *samples, int *net)
{
	int prior, relevant;
	if (skillSamples < 2)
	{
		BotLearn_CounterMerge(humanSamples, humanNet, soakSamples, soakNet, samples, net);
		return;
	}

	prior = humanSamples < 8 ? humanSamples : 8;
	relevant = skillSamples < 12 ? skillSamples : 12;
	*samples = (prior + relevant * 2) * 4 + (soakSamples < 4 ? soakSamples : 4);
	*net = 0;
	if (humanSamples > 0) *net += (int)((double)humanNet * prior * 4 / humanSamples);
	*net += (int)((double)skillNet * relevant * 8 / skillSamples);
	if (soakSamples > 0) *net += (int)((double)soakNet * (soakSamples < 4 ? soakSamples : 4) / soakSamples);
}

static inline void BotLearn_CounterMergeWeighted(long long humanSamples, long long humanNet,
	long long skillSamples, long long skillNet, long long soakSamples, long long soakNet,
	int *samples, int *net)
{
	long long prior, relevant, soak = soakSamples < 4 ? soakSamples : 4;
	double total, value;
	if (skillSamples < 2)
	{
		total = (double)humanSamples + soak;
		value = (double)humanNet;
	}
	else
	{
		prior = humanSamples < 8 ? humanSamples : 8;
		relevant = skillSamples < 12 ? skillSamples : 12;
		total = (double)humanSamples + soak;
		value = humanSamples > 0 ?
			((double)humanNet / humanSamples * prior +
			 (double)skillNet / skillSamples * relevant * 2) *
			humanSamples / (prior + relevant * 2) : 0;
	}
	if (soakSamples > 0) value += (double)soakNet * soak / soakSamples;
	if (total > 1000000.0)
	{
		value *= 1000000.0 / total;
		total = 1000000.0;
	}
	*samples = (int)total;
	*net = (int)value;
}

static inline int BotLearn_CounterKey(int move, int stance, int enemyStance,
	int chain, float distance, float closing)
{
	int band, speed;
	if (move < 0 || move >= 7 || stance < 0 || stance > 7 ||
		enemyStance < 0 || enemyStance > 7 || !isfinite(distance) ||
		!isfinite(closing) || distance < 0 || distance > 120)
		return -1;
	band = distance < 64.0f ? 0 : distance < 96.0f ? 1 : 2;
	speed = closing < -20.0f ? 0 : closing > 20.0f ? 2 : 1;
	return move | (stance << 3) | (enemyStance << 6) |
		((chain >= 3 ? 1 : 0) << 9) | (band << 10) | (speed << 12);
}

/* V2 has a separate key namespace: an observed animation length band is not
 * interchangeable with V1's absolute-time-only evidence. */
static inline int BotLearn_CounterKeyV2(int move, int stance, int enemyStance,
	int chain, float distance, float closing, int duration)
{
	int key = BotLearn_CounterKey(move, stance, enemyStance, chain, distance, closing);
	int band;
	if (key < 0 || duration < 100 || duration > 3000)
		return -1;
	band = duration < 400 ? 0 : duration < 800 ? 1 : 2;
	return key | (1 << 14) | (band << 15);
}

static inline int BotLearn_CounterKeyV3(int move, int stance, int enemyStance,
	int chain, float distance, float closing, int duration, int phase)
{
	int key = BotLearn_CounterKeyV2(move, stance, enemyStance, chain, distance, closing, duration);
	if (key < 0 || phase < 0 || phase > 3)
		return -1;
	return key | (1 << 17) | (phase << 18);
}

static inline int BotLearn_CounterDelay(int choice)
{
	return choice == 1 ? 75 : choice == 2 ? 150 : 0;
}

static inline int BotLearn_CounterSelect(const int *samples, const int *net, int roll)
{
	int i, best = -1, bestScore = -101;
	/* Bounded exploration compares legal entry timings with repositioning. */
	if (roll < 40)
		return roll / 10;
	for (i = 0; i < BOTLEARN_COUNTER_CHOICES; i++)
	{
		int score;
		if (samples[i] < 4)
			continue;
		score = net[i] / samples[i] + (i == 0 ? 2 : 0);
		if (score > bestScore)
		{
			bestScore = score;
			best = i;
		}
	}
	return best < 0 ? 0 : best;
}

static inline int BotLearn_CounterFamilyChoice(int timing, int family, int motor)
{
	if (timing < 0 || timing >= BOTLEARN_COUNTER_CHOICES || family < 0 ||
		family >= BOTLEARN_COUNTER_FAMILIES || motor < 0 || motor >= BOTLEARN_COUNTER_MOTORS)
		return -1;
	return BOTLEARN_COUNTER_RECIPE_BASE +
		(timing * BOTLEARN_COUNTER_FAMILIES + family) * BOTLEARN_COUNTER_MOTORS + motor;
}

static inline int BotLearn_CounterComboChoice(int timing, int sequence, int motor)
{
	if (timing < 0 || timing >= BOTLEARN_COUNTER_CHOICES || sequence < 0 ||
		sequence >= BOTLEARN_SABER_SEQUENCE_COUNT || motor < 0 || motor >= BOTLEARN_COUNTER_MOTORS)
		return -1;
	return BOTLEARN_COUNTER_COMBO_BASE +
		(timing * BOTLEARN_SABER_SEQUENCE_COUNT + sequence) * BOTLEARN_COUNTER_MOTORS + motor;
}

static inline int BotLearn_CounterRecipeBonus(int samples, int net)
{
	int score;
	if (samples < 4)
		return 0;
	score = net / samples;
	return score < -15 ? -15 : score > 15 ? 15 : score;
}

static inline int BotLearn_CounterMotorSelect(const int *samples, const int *net, int roll)
{
	int i, best = 1, bestScore = -101;
	if (roll < 20)
		return roll / 5;
	for (i = 0; i < BOTLEARN_COUNTER_MOTORS; i++)
	{
		int score;
		if (samples[i] < 4)
			continue;
		score = net[i] / samples[i];
		if (score > bestScore) { bestScore = score; best = i; }
	}
	return best;
}

static inline int BotLearn_CounterFootingForward(int motor, float range, int forward)
{
	return motor >= 2 && motor < BOTLEARN_COUNTER_MOTORS &&
		isfinite(range) && range < 72.0f && forward > 0 ? 0 : forward;
}

static inline int BotLearn_CounterEscapeMovement(float towardDot, int safe)
{
	return safe && isfinite(towardDot) && towardDot <= 0.1f;
}

static inline int BotLearn_CounterWindow(int elapsed, int choice)
{
	int delay = BotLearn_CounterDelay(choice);
	return elapsed >= delay && elapsed <= delay + 100;
}

static inline int BotLearn_CounterPhaseDelay(int choice, int duration, int phase)
{
	int percent, delay, cap;
	if (choice == BOTLEARN_COUNTER_ESCAPE)
		return 0;
	percent = choice <= 0 ? 0 : phase == 2 ? (choice == 1 ? 35 : 70) :
		phase == 0 || phase == 3 ? (choice == 1 ? 20 : 45) : (choice == 1 ? 125 : 250);
	delay = phase == 1 ? percent * duration / 1000 : percent * duration / 100;
	cap = phase == 1 ? 225 : 1500;
	return delay > cap ? cap : delay;
}

static inline int BotLearn_CounterPhaseWindow(int elapsed, int choice, int duration, int phase)
{
	int delay = BotLearn_CounterPhaseDelay(choice, duration, phase);
	return phase >= 0 && phase <= 3 && duration >= 100 && duration <= 3000 &&
		elapsed >= delay && elapsed <= delay + 100;
}

struct sqlite3;
struct gentity_s;
void G_BotCounterCacheClear(void);
void G_BotCounterClearSoak(void);
int G_BotCounterLoad(struct sqlite3 *db);
int G_BotCounterFlush(struct sqlite3 *db);
int G_BotCounterHasPending(void);
void G_BotCounterFinishDuel(int clientA, int clientB);
int G_BotCounterChoice(struct gentity_s *self, struct gentity_s *enemy, int key, int roll);
int G_BotCounterRecipeBonus(struct gentity_s *self, struct gentity_s *enemy, int key, int timing, int sequence);
int G_BotCounterMotorChoice(struct gentity_s *self, struct gentity_s *enemy, int key, int timing, int family, int roll);
int G_BotCounterCanPractice(struct gentity_s *self, struct gentity_s *enemy);
int G_BotCounterBegin(struct gentity_s *self, struct gentity_s *enemy,
	int key, int choice, int family, int motor);
int G_BotCounterAccepted(struct gentity_s *self, struct gentity_s *enemy);

static inline int BotLearn_SaberSequenceAttack(int sequence, int stage)
{
	static const int attacks[BOTLEARN_SABER_SEQUENCE_COUNT][BOTLEARN_SABER_SEQUENCE_LENGTH] = {
		{ 4, 1, 4 }, { 1, 4, 1 },
		{ 4, 1, 6 }, { 1, 4, 6 },
		{ 0, 4, 1 }, { 5, 1, 4 },
		{ 4, 0, 6 }, { 1, 5, 6 },
		{ 6, 4, 1 }, { 6, 1, 4 },
		{ 0, 6, 4 }, { 5, 6, 1 }
	};
	if (sequence < 0 || sequence >= BOTLEARN_SABER_SEQUENCE_COUNT || stage < 0)
		return -1;
	return attacks[sequence][stage % BOTLEARN_SABER_SEQUENCE_LENGTH];
}

static inline int BotLearn_SaberSequencePrior(int sequence)
{
	/* Frequency priors, not outcome scores. Keep unvalidated recipes rare. */
	if (sequence == 0)
		return 44;
	if (sequence == 1)
		return 36;
	return sequence >= 2 && sequence < BOTLEARN_SABER_SEQUENCE_COUNT ? 2 : 0;
}

static inline int BotLearn_SaberSequenceWeight(int sequence, int bonus)
{
	int weight = BotLearn_SaberSequencePrior(sequence);
	if (!weight)
		return 0;
	if (bonus > BOTLEARN_BONUS_CAP) bonus = BOTLEARN_BONUS_CAP;
	if (bonus < -BOTLEARN_BONUS_CAP) bonus = -BOTLEARN_BONUS_CAP;
	weight += bonus;
	return weight > 0 ? weight : 1;
}

static inline int BotLearn_SaberDirectionalPrior(int mode, int stance, int enemyStance, int attackIndex)
{
	/* Dueltracks release, not pooled with overlapping repository snapshots.
	 * scripts/dueltrack_report.py --saber-evidence --release-dir PATH prints
	 * "Released human directional priors": mode, stances, actual move, starts,
	 * confirmed-hit starts. Grounded, <128u, no self defense/recovery only.
	 * This is single-attack hit evidence, NOT successful three-attack recipes. */
	static const int evidence[][6] = {
		{ 0, 2, 3, 5, 20, 4 }, { 0, 2, 3, 8, 14, 4 },
		{ 0, 2, 7, 5, 36, 6 }, { 0, 2, 7, 8, 31, 6 },
		{ 0, 3, 6, 5, 13, 5 }, { 0, 3, 7, 10, 9, 2 },
		{ 0, 7, 7, 4, 10, 2 }, { 0, 7, 7, 5, 59, 24 }, { 0, 7, 7, 8, 70, 24 },
		{ 1, 2, 2, 5, 61, 13 }, { 1, 2, 2, 8, 59, 13 }, { 1, 2, 2, 9, 9, 1 },
		{ 1, 2, 6, 5, 12, 2 }, { 1, 2, 6, 8, 12, 2 }, { 1, 2, 7, 8, 16, 3 },
		{ 1, 7, 2, 10, 16, 6 }, { 1, 7, 2, 4, 16, 3 },
		{ 1, 7, 2, 5, 156, 30 }, { 1, 7, 2, 8, 184, 42 },
		{ 1, 7, 3, 5, 12, 4 }, { 1, 7, 3, 8, 16, 6 },
		{ 1, 7, 6, 5, 38, 6 }, { 1, 7, 6, 8, 50, 9 },
		{ 1, 7, 7, 5, 32, 6 }, { 1, 7, 7, 8, 28, 8 }
	};
	int i;
	if (attackIndex < 0 || attackIndex >= 7)
		return 0;
	for (i = 0; i < (int)(sizeof(evidence) / sizeof(evidence[0])); i++)
	{
		const int *row = evidence[i];
		if (row[0] == mode && row[1] == stance && row[2] == enemyStance &&
			row[3] == attackIndex + 4)
		{
			const int prior = 48 * row[5] / row[4];
			return prior > 12 ? 12 : prior;
		}
	}
	return 0;
}

static inline int BotLearn_SaberSequenceDirectionalPrior(int sequence, int mode,
	int stance, int enemyStance, int eligible)
{
	int stage, total = 0;
	if (!eligible || sequence < 0 || sequence >= BOTLEARN_SABER_SEQUENCE_COUNT)
		return 0;
	for (stage = 0; stage < BOTLEARN_SABER_SEQUENCE_LENGTH; stage++)
		total += BotLearn_SaberDirectionalPrior(mode, stance, enemyStance,
			BotLearn_SaberSequenceAttack(sequence, stage));
	/* Small compositional prior; exact complete-recipe learning remains separate. */
	return total / BOTLEARN_SABER_SEQUENCE_LENGTH;
}

static inline int BotLearn_SaberSequenceMatches(int sequence, int stage, int attackIndex)
{
	return attackIndex >= 0 && attackIndex < 7 &&
		BotLearn_SaberSequenceAttack(sequence, stage) == attackIndex;
}

static inline int BotLearn_SaberSequenceAdvance(int sequence, int expectedStage,
	int acceptedStage, int attackIndex, int defenseState)
{
	if (expectedStage < 0 || expectedStage >= BOTLEARN_SABER_SEQUENCE_LENGTH ||
		acceptedStage != expectedStage || defenseState != 0 ||
		!BotLearn_SaberSequenceMatches(sequence, acceptedStage, attackIndex))
		return -1;
	return expectedStage + 1;
}

static inline int BotLearn_SaberTechniqueEnabled(int learning, float strength, int humansOnly)
{
	/* This map-local cache observes controlled bot recipes, not human recipes. */
	return learning && strength > 0.0f && !humansOnly;
}

typedef struct
{
	float samples, netDamage;
} botlearn_saber_stats_t;

static inline void BotLearn_SaberAccumulate(botlearn_saber_stats_t *stats, int netDamage)
{
	if (netDamage > 100) netDamage = 100;
	if (netDamage < -100) netDamage = -100;
	stats->samples += BOTLEARN_BOT_SAMPLE_WEIGHT;
	stats->netDamage += netDamage * BOTLEARN_BOT_SAMPLE_WEIGHT;
}

/* Return -1 for damage from outside the observed pair, 1 for attributed pair
 * damage, 0 for an unrelated target. Environmental/self/third-party damage
 * invalidates the sample instead of being credited to a saber recipe. */
static inline int BotLearn_SaberAttributedDamage(int selfNum, int enemyNum,
	int targetNum, int attackerNum, int damage, int *netDamage)
{
	if (damage <= 0)
		return 0;
	if (targetNum == selfNum)
	{
		if (attackerNum != enemyNum)
			return -1;
		*netDamage -= damage;
		return 1;
	}
	if (targetNum == enemyNum)
	{
		if (attackerNum != selfNum)
			return -1;
		*netDamage += damage;
		return 1;
	}
	return 0;
}

typedef enum {
	BOTLEARN_FOOTING_STILL = 0,
	BOTLEARN_FOOTING_ADVANCE,
	BOTLEARN_FOOTING_RETREAT,
	BOTLEARN_FOOTING_LATERAL
} botlearn_footing_t;

static inline int BotLearn_FootingCategory(float vx, float vy, float towardX, float towardY, int grounded)
{
	const float distance = sqrtf(towardX * towardX + towardY * towardY);
	const float ownTowardSpeed = distance > 1.0f ? (vx * towardX + vy * towardY) / distance : 0.0f;
	if (!grounded) return BOTLEARN_FOOTING_STILL;
	if (ownTowardSpeed >= 40.0f) return BOTLEARN_FOOTING_ADVANCE;
	if (ownTowardSpeed <= -40.0f) return BOTLEARN_FOOTING_RETREAT;
	return vx * vx + vy * vy >= 1600.0f ? BOTLEARN_FOOTING_LATERAL : BOTLEARN_FOOTING_STILL;
}

static inline int BotLearn_ContextFooting(int key, int footing)
{
	if (key < 0 || footing < BOTLEARN_FOOTING_STILL || footing > BOTLEARN_FOOTING_LATERAL)
		return -1;
	return (key & ~BOTLEARN_FOOTING_MASK) | BOTLEARN_FOOTING_CONTEXT_FLAG |
		((footing & 1) << 14) | ((footing & 2) << 27);
}

static inline int BotLearn_FootingFromKey(int key)
{
	if (key < 0 || !(key & BOTLEARN_FOOTING_CONTEXT_FLAG))
		return -1;
	return ((key >> 14) & 1) | (((key >> 28) & 1) << 1);
}

typedef enum {
	BOTLEARN_DEFENSE_NONE = 0,
	BOTLEARN_DEFENSE_PARRY,
	BOTLEARN_DEFENSE_BOUNCE,
	BOTLEARN_DEFENSE_BROKEN,
	BOTLEARN_DEFENSE_KNOCKDOWN,
	BOTLEARN_DEFENSE_LOST,
	BOTLEARN_DEFENSE_UNKNOWN = 7
} botlearn_defense_t;

static inline int BotLearn_DefenseState(int lost, int knockedDown, int broken, int bounce, int parry)
{
	if (lost) return BOTLEARN_DEFENSE_LOST;
	if (knockedDown) return BOTLEARN_DEFENSE_KNOCKDOWN;
	if (broken) return BOTLEARN_DEFENSE_BROKEN;
	if (bounce) return BOTLEARN_DEFENSE_BOUNCE;
	return parry ? BOTLEARN_DEFENSE_PARRY : BOTLEARN_DEFENSE_NONE;
}

static inline int BotLearn_ValidatedDroppedBlade(int positiveKnockTime, int downedThink, int triggerOnly,
	int saberWeapon, int missile, int owned, int downedTrajectory)
{
	return positiveKnockTime && downedThink && triggerOnly && saberWeapon && missile && owned && downedTrajectory;
}

static inline int BotLearn_IsBrokenOrBouncedDefense(int state)
{
	return state == BOTLEARN_DEFENSE_BROKEN || state == BOTLEARN_DEFENSE_BOUNCE;
}

/* Safety dimensions survive exact, neighbor and coarse lookup. Mode 0 is saber,
 * 1 is full force, 2 is arcade, 3 is unclassified (never pooled with duels). */
static inline int BotLearn_ContextSafety(int key, int mode, int selfDefense,
	int enemyDefense, int selfRecovery, int enemyRecovery, int selfAir, int enemyAir)
{
	return key | BOTLEARN_CONTEXT_VERSION_FLAG | ((mode & 3) << 16) |
		((selfDefense & 7) << 18) | ((enemyDefense & 7) << 21) |
		((selfRecovery != 0) << 24) | ((enemyRecovery != 0) << 25) |
		((selfAir != 0) << 26) | ((enemyAir != 0) << 27);
}

typedef enum
{
	BOTLEARN_SOURCE_HUMAN = 0,
	BOTLEARN_SOURCE_BOT = 1
} botlearn_source_t;

typedef struct
{
	int time;
	int actor;		/* 0 = self, 1 = opponent */
	int token;		/* botlearn_token_t, NONE for pure damage rows */
	int damage;		/* damage dealt by actor in this row (0 for action rows) */
	int selfHealthArmor;
	int selfForce;
	int enemyHealthArmor;
	int enemyForce;
	int rangeBucket;	/* 0 = <128u, 1 = <384u, 2 = beyond */
	int selfStance;
	int enemyStance;
	int mode;
	int selfDefense, enemyDefense;
	int selfRecovery, enemyRecovery;
	int selfAir, enemyAir;
	int selfFooting;
	unsigned long long actionIndex;
} botlearn_event_t;

typedef struct
{
	int contextKey;
	int stimulus;
	int response;
	int follow1;
	int follow2;
	int responseDelayMs;
	int netDamage;
	int won;
	int startTime, endTime;
	int selfFooting;
	unsigned long long actionIndex;
} botlearn_sequence_t;

static inline const char *BotLearn_TokenName(int token)
{
	static const char *names[BOTLEARN_TOK_COUNT] = {
		"none", "idle", "push", "pull", "grip", "drain", "throw", "swing", "kick", "jump", "knockdown",
		"wallrun", "roll", "hop", "crouch"
	};
	if (token < 0 || token >= BOTLEARN_TOK_COUNT)
		return "none";
	return names[token];
}

static inline int BotLearn_IsResponseToken(int token)
{
	return ((token >= BOTLEARN_TOK_PUSH && token <= BOTLEARN_TOK_JUMP) ||
		(token >= BOTLEARN_TOK_WALLRUN && token <= BOTLEARN_TOK_CROUCH)) ? 1 : 0;
}

static inline int BotLearn_HealthArmorBucket(int healthArmor)
{
	if (healthArmor <= 40)
		return 0;
	if (healthArmor <= 80)
		return 1;
	if (healthArmor <= 125)
		return 2;
	return 3;
}

static inline int BotLearn_ForceBucket(int force)
{
	if (force < 25)
		return 0;
	if (force < 50)
		return 1;
	if (force < 75)
		return 2;
	return 3;
}

static inline int BotLearn_RangeBucket(float distance)
{
	if (distance < 128.0f)
		return 0;
	if (distance < 384.0f)
		return 1;
	return 2;
}

/* SS_FAST/SS_MEDIUM/SS_TAVION -> 0, SS_STRONG/SS_DESANN -> 1, SS_DUAL/SS_STAFF -> 2. */
static inline int BotLearn_StanceBucket(int saberAnimLevel)
{
	if (saberAnimLevel == 3 || saberAnimLevel == 4)
		return 1;
	if (saberAnimLevel == 6 || saberAnimLevel == 7)
		return 2;
	return 0;
}

static inline int BotLearn_ContextKey(int selfHealthArmor, int enemyHealthArmor, int selfForce,
	int enemyForce, int rangeBucket, int selfStance, int enemyStance)
{
	if (rangeBucket < 0)
		rangeBucket = 0;
	else if (rangeBucket > 2)
		rangeBucket = 2;
	return BotLearn_HealthArmorBucket(selfHealthArmor) |
		(BotLearn_HealthArmorBucket(enemyHealthArmor) << 2) |
		(BotLearn_ForceBucket(selfForce) << 4) |
		(BotLearn_ForceBucket(enemyForce) << 6) |
		(rangeBucket << 8) |
		(BotLearn_StanceBucket(selfStance) << 10) |
		(BotLearn_StanceBucket(enemyStance) << 12);
}

/* Coarse lookup drops health but retains force, range, stances and all safety dimensions. */
static inline int BotLearn_CoarseKey(int contextKey)
{
	return BOTLEARN_COARSE_KEY_FLAG | (contextKey & BOTLEARN_CONTEXT_SAFETY_MASK) |
		(contextKey & 0x3C00) | ((contextKey >> 4) & 0x3F);
}

/* Similar contexts: a context whose HP+armor / force buckets (both sides) differ from the
 * live one by at most BOTLEARN_NEIGHBOR_MAX_DISTANCE bucket steps in total (same range and
 * stances) is pooled with weight BotLearn_NeighborWeight(steps), so close HP/AP/FP values
 * share samples instead of needing an exact bucket match. */
#define BOTLEARN_NEIGHBOR_MAX_DISTANCE 2

static inline float BotLearn_NeighborWeight(int steps)
{
	if (steps <= 0)
		return 1.0f;
	if (steps > BOTLEARN_NEIGHBOR_MAX_DISTANCE)
		return 0.0f;
	return steps == 1 ? 0.5f : 0.25f;
}

/* contextKey with its self HP, enemy HP, self force and enemy force buckets shifted by the
 * given steps, or -1 when a bucket leaves its 0-3 range. */
static inline int BotLearn_NeighborKey(int contextKey, int dSelfHealth, int dEnemyHealth,
	int dSelfForce, int dEnemyForce)
{
	const int deltas[4] = { dSelfHealth, dEnemyHealth, dSelfForce, dEnemyForce };
	int field, key = contextKey;

	if (contextKey < 0 || (contextKey & BOTLEARN_COARSE_KEY_FLAG))
		return -1;
	for (field = 0; field < 4; field++)
	{
		const int shift = field * 2;
		const int value = ((contextKey >> shift) & 3) + deltas[field];
		if (value < 0 || value > 3)
			return -1;
		key = (key & ~(3 << shift)) | (value << shift);
	}
	return key;
}

static inline int BotLearn_SkillBand(int isBot, int skill)
{
	if (!isBot)
		return 0;
	if (skill <= 3)
		return 1;
	if (skill <= 5)
		return 2;
	if (skill <= 7)
		return 3;
	return 4;
}

/* Collapse continuous force spends (drain/grip tick every frame) and repeated tokens into
 * one action. Returns the new event count; events must already be sorted by time. */
static inline int BotLearn_CollapseRepeats(botlearn_event_t *events, int count)
{
	int lastToken[2] = { BOTLEARN_TOK_NONE, BOTLEARN_TOK_NONE };
	int lastTime[2] = { -100000, -100000 };
	int read, write = 0;

	for (read = 0; read < count; read++)
	{
		botlearn_event_t ev = events[read];
		const int actor = ev.actor ? 1 : 0;

		if (ev.token != BOTLEARN_TOK_NONE && ev.token != BOTLEARN_TOK_SWING &&
			ev.token == lastToken[actor] && ev.time - lastTime[actor] <= BOTLEARN_REPEAT_COLLAPSE_MS)
		{
			lastTime[actor] = ev.time;
			continue;
		}
		if (ev.token != BOTLEARN_TOK_NONE)
		{
			lastToken[actor] = ev.token;
			lastTime[actor] = ev.time;
		}
		events[write++] = ev;
	}
	return write;
}

static inline int BotLearn_NetDamage(const botlearn_event_t *events, int count, int fromTime, int windowMs)
{
	int i, net = 0;

	for (i = 0; i < count; i++)
	{
		if (events[i].token != BOTLEARN_TOK_NONE || events[i].damage <= 0)
			continue;
		if (events[i].time < fromTime || events[i].time > fromTime + windowMs)
			continue;
		net += events[i].actor ? -events[i].damage : events[i].damage;
	}
	return net;
}

/* Extract stimulus -> response -> follow-up sequences from a merged, time-sorted, collapsed
 * stream seen from "self". Returns the number of sequences written to out. */
static inline int BotLearn_ExtractSequences(const botlearn_event_t *events, int count, int won,
	botlearn_sequence_t *out, int maxOut)
{
	int i, produced = 0;

	for (i = 0; i < count && produced < maxOut; i++)
	{
		const botlearn_event_t *resp = &events[i];
		int stimulus = BOTLEARN_TOK_NONE;
		int stimulusTime = resp->time;
		int recentOwnAction = 0;
		int j, k, follows = 0, prevTime;
		botlearn_sequence_t seq;

		if (resp->actor != 0 || !BotLearn_IsResponseToken(resp->token))
			continue;

		for (j = i - 1; j >= 0; j--)
		{
			const botlearn_event_t *prev = &events[j];
			if (prev->token == BOTLEARN_TOK_NONE)
				continue;
			if (resp->time - prev->time > BOTLEARN_IDLE_GAP_MS)
				break;
			if (prev->actor == 0)
			{
				/* Our own action came first: this one is a follow-up, not a response. */
				if (BotLearn_IsResponseToken(prev->token))
				{
					recentOwnAction = 1;
					break;
				}
				continue;
			}
			if (resp->time - prev->time <= BOTLEARN_RESPONSE_WINDOW_MS)
			{
				stimulus = prev->token;
				stimulusTime = prev->time;
			}
			else
			{
				stimulus = BOTLEARN_TOK_NONE;
			}
			break;
		}
		if (recentOwnAction)
			continue;
		if (stimulus == BOTLEARN_TOK_NONE)
		{
			/* Nothing from the opponent recently (or only stale actions): our initiative. */
			stimulus = BOTLEARN_TOK_IDLE;
			stimulusTime = resp->time;
		}

		seq.contextKey = BotLearn_ContextKey(resp->selfHealthArmor, resp->enemyHealthArmor,
			resp->selfForce, resp->enemyForce, resp->rangeBucket, resp->selfStance, resp->enemyStance);
		seq.contextKey = BotLearn_ContextSafety(seq.contextKey, resp->mode,
			resp->selfDefense, resp->enemyDefense, resp->selfRecovery, resp->enemyRecovery,
			resp->selfAir, resp->enemyAir);
		seq.selfFooting = resp->selfFooting;
		seq.contextKey = BotLearn_ContextFooting(seq.contextKey, resp->selfFooting);
		if (seq.contextKey < 0)
			continue;
		seq.startTime = resp->time;
		seq.endTime = resp->time + BOTLEARN_OUTCOME_WINDOW_MS;
		seq.actionIndex = resp->actionIndex;
		seq.stimulus = stimulus;
		seq.response = resp->token;
		seq.follow1 = BOTLEARN_TOK_NONE;
		seq.follow2 = BOTLEARN_TOK_NONE;
		seq.responseDelayMs = resp->time - stimulusTime;
		seq.won = won ? 1 : 0;

		prevTime = resp->time;
		for (k = i + 1; k < count && follows < BOTLEARN_MAX_FOLLOWUPS; k++)
		{
			const botlearn_event_t *next = &events[k];
			if (next->token == BOTLEARN_TOK_NONE)
				continue;
			if (next->time - prevTime > BOTLEARN_FOLLOWUP_WINDOW_MS)
				break;
			if (next->actor != 0)
			{
				/* The opponent reacted; a knockdown we caused still counts as our follow-up. */
				if (next->token == BOTLEARN_TOK_KNOCKDOWN)
					continue;
				break;
			}
			if (follows == 0)
				seq.follow1 = next->token;
			else
				seq.follow2 = next->token;
			follows++;
			prevTime = next->time;
		}

		seq.netDamage = BotLearn_NetDamage(events, count, resp->time, BOTLEARN_OUTCOME_WINDOW_MS);
		out[produced++] = seq;
	}
	return produced;
}

/* A kick is required; jump preparation and opponent reactions do not end the
 * sequence. A throw between the second pull and the kick marks PPTK. */
static inline int BotLearn_ExtractPPK(const botlearn_event_t *events, int count, int won,
	botlearn_sequence_t *out, int maxOut)
{
	int i, produced = 0;
	for (i = 0; i < count && produced < maxOut; i++)
	{
		const botlearn_event_t *first = &events[i];
		int j, second = -1, throwing = 0, kick = -1;
		botlearn_sequence_t seq;
		if (first->actor || first->mode != 1 ||
			(first->token != BOTLEARN_TOK_PULL && first->token != BOTLEARN_TOK_PUSH))
			continue;
		for (j = i + 1; j < count; j++)
		{
			const botlearn_event_t *event = &events[j];
			if (event->time - first->time > 1500) break;
			if (event->actor || event->token == BOTLEARN_TOK_NONE) continue;
			if (event->token == BOTLEARN_TOK_JUMP) continue;
			if (event->token == BOTLEARN_TOK_PULL && event->time - first->time >= 400)
				second = j;
			break;
		}
		if (second < 0) continue;
		for (j = second + 1; j < count; j++)
		{
			const botlearn_event_t *event = &events[j];
			if (event->time - events[second].time > 1700) break;
			if (event->actor || event->token == BOTLEARN_TOK_NONE) continue;
			if (event->token == BOTLEARN_TOK_JUMP) continue;
			if (event->token == BOTLEARN_TOK_THROW && !throwing) { throwing = 1; continue; }
			if (event->token == BOTLEARN_TOK_KICK) kick = j;
			break;
		}
		if (kick < 0) continue;
		seq.contextKey = BotLearn_ContextFooting(BotLearn_ContextSafety(
			BotLearn_ContextKey(first->selfHealthArmor, first->enemyHealthArmor,
				first->selfForce, first->enemyForce, first->rangeBucket,
				first->selfStance, first->enemyStance),
			first->mode, first->selfDefense, first->enemyDefense,
			first->selfRecovery, first->enemyRecovery, first->selfAir, first->enemyAir),
			first->selfFooting);
		if (seq.contextKey < 0) continue;
		seq.startTime = first->time;
		seq.endTime = events[kick].time + 1200;
		seq.actionIndex = first->actionIndex;
		seq.stimulus = BOTLEARN_TOK_IDLE;
		seq.response = first->token;
		seq.follow1 = BOTLEARN_TOK_PULL;
		seq.follow2 = throwing ? BOTLEARN_TOK_THROW : BOTLEARN_TOK_KICK;
		seq.responseDelayMs = events[second].time - first->time;
		seq.won = won ? 1 : 0;
		seq.selfFooting = first->selfFooting;
		seq.netDamage = BotLearn_NetDamage(events, count, first->time, seq.endTime - first->time);
		out[produced++] = seq;
		i = second;
	}
	return produced;
}

/* Resource-aware outcome. Damage rows miss drain heals and force economy: in the latest
 * dueltracks, snapshot HP+AP edges matched damage events in saber-only duels (corr 0.995)
 * but not in force duels (corr 0.78, mean gap 11.7 = heals), and each FP of edge predicted
 * 0.11 HP+AP of edge over the next 4s. outcome = damage net + heal correction (snapshot
 * HP+AP edge minus damage net, clamped) + FP edge * 0.11 in force duels (mode 1).
 * events must be the raw, uncollapsed, time-sorted stream (snapshots from the last row at
 * or before each end of the window). */
#define BOTLEARN_HEAL_CORRECTION_CAP 40
#define BOTLEARN_FP_EDGE_WEIGHT_PCT 11

static inline int BotLearn_SnapshotAt(const botlearn_event_t *events, int count, int time)
{
	int i, found = -1;

	for (i = 0; i < count && events[i].time <= time; i++)
		found = i;
	return found;
}

static inline int BotLearn_ResourceOutcome(const botlearn_event_t *events, int count,
	int fromTime, int windowMs, int damageNet, int forceMode)
{
	const int start = BotLearn_SnapshotAt(events, count, fromTime);
	const int end = BotLearn_SnapshotAt(events, count, fromTime + windowMs);
	int haEdge, heal, fpEdge;

	if (start < 0 || end <= start)
		return damageNet;
	haEdge = (events[end].selfHealthArmor - events[start].selfHealthArmor) -
		(events[end].enemyHealthArmor - events[start].enemyHealthArmor);
	heal = haEdge - damageNet;
	if (heal > BOTLEARN_HEAL_CORRECTION_CAP) heal = BOTLEARN_HEAL_CORRECTION_CAP;
	if (heal < -BOTLEARN_HEAL_CORRECTION_CAP) heal = -BOTLEARN_HEAL_CORRECTION_CAP;
	if (!forceMode)
		return damageNet + heal;
	fpEdge = (events[end].selfForce - events[start].selfForce) -
		(events[end].enemyForce - events[start].enemyForce);
	return damageNet + heal + fpEdge * BOTLEARN_FP_EDGE_WEIGHT_PCT / 100;
}

static inline void BotLearn_ApplyResourceOutcome(botlearn_sequence_t *sequences, int sequenceCount,
	const botlearn_event_t *rawEvents, int rawCount, int forceMode)
{
	int i;

	for (i = 0; i < sequenceCount; i++)
		sequences[i].netDamage = BotLearn_ResourceOutcome(rawEvents, rawCount,
			sequences[i].startTime, BOTLEARN_OUTCOME_WINDOW_MS, sequences[i].netDamage, forceMode);
}

/* Wins above what the recording source usually wins (its baseline win rate). Humans win
 * ~80% of tracked duels, so a raw win rate would inflate every human row. */
static inline float BotLearn_ExcessWins(float samples, float wins, float baselineWinRate)
{
	return wins - samples * baselineWinRate;
}

/* Confidence-weighted success score, mainly on net damage: the mean net damage and the
 * baseline-relative win rate are both shrunk toward neutral by BOTLEARN_PRIOR_SAMPLES so
 * a handful of lucky rows cannot dominate a well-sampled alternative. Positive scores mean
 * the response tends to come out ahead. */
static inline float BotLearn_ScoreRelative(float samples, float excessWins, float netDamage)
{
	float denom;

	if (samples <= 0.0f)
		return 0.0f;
	denom = samples + BOTLEARN_PRIOR_SAMPLES;
	return netDamage / denom + (excessWins / denom) * BOTLEARN_WIN_WEIGHT;
}

/* Score against a neutral 50% baseline. */
static inline float BotLearn_Score(int samples, int wins, int netDamage)
{
	return BotLearn_ScoreRelative((float)samples,
		BotLearn_ExcessWins((float)samples, (float)wins, 0.5f), (float)netDamage);
}

static inline float BotLearn_SourceWeight(int sourceKind)
{
	return (sourceKind == BOTLEARN_SOURCE_BOT) ? BOTLEARN_BOT_SAMPLE_WEIGHT : 1.0f;
}

/* Skill scale for the learned bonus: skill 7+ follows the data fully, lower skills lean on
 * it less (and add sampling noise, see BotLearn_SampleNoise). */
static inline float BotLearn_SkillScale(float skill)
{
	if (skill >= 7.0f)
		return 1.0f;
	if (skill <= 1.0f)
		return 0.4f;
	return 0.4f + 0.6f * (skill - 1.0f) / 6.0f;
}

/* The bonus grows with sample confidence, so reaching the cap needs a well-sampled context. */
static inline int BotLearn_WeightBonus(float score, float samples, int minSamples, float strength, float skill)
{
	float bonus;

	if (samples < (float)minSamples || strength <= 0.0f)
		return 0;
	bonus = score * 2.0f * strength * BotLearn_SkillScale(skill) *
		(samples / (samples + BOTLEARN_CONFIDENCE_SAMPLES));
	if (bonus > (float)BOTLEARN_BONUS_CAP)
		bonus = (float)BOTLEARN_BONUS_CAP;
	else if (bonus < -(float)BOTLEARN_BONUS_CAP)
		bonus = -(float)BOTLEARN_BONUS_CAP;
	return (int)bonus;
}

/* +/- range of random noise a bot adds to a learned bonus: 0 at skill 7+, up to 18 at skill 1,
 * so lower levels sample alternatives more widely instead of always taking the best move. */
static inline int BotLearn_SampleNoise(float skill)
{
	if (skill >= 7.0f)
		return 0;
	if (skill < 1.0f)
		skill = 1.0f;
	return (int)((7.0f - skill) * 3.0f);
}

/*
 * Built-in baseline baked from the last exported learning (dueltrack_learned.csv, context
 * version 3 rows only: 2,418 samples from 67 duels, 1,336 human / 1,082 bot). Rows are pooled
 * per duel mode (0 saber-only, 1 full force), stimulus, response and follow-up with the same
 * weighting as G_BotLearnLoadCache: bot rows x0.25, wins relative to each source's baseline win
 * rate (human 0.662, bot 0.383). Only entries whose skill-7 bonus reaches +/-2 are kept.
 * Used only when live learned data is too thin, so a learning reset keeps these preferences.
 */
#define BOTLEARN_BASELINE_FOLLOW_ANY BOTLEARN_TOK_COUNT

typedef struct
{
	int mode;
	int stimulus;
	int response;
	int follow1;		/* specific follow-up or BOTLEARN_BASELINE_FOLLOW_ANY */
	float samples;		/* source-weighted */
	float excessWins;	/* source-weighted, baseline-relative */
	float netDamage;	/* source-weighted */
} botlearn_baseline_t;

/* Human-only jump responses from the Dueltracks learned export.
 * Pooled outcomes bias timing only: they do not label a jump as chase or escape. */
static inline int BotLearn_StrafeJumpPrior(int mode, int stimulus, float strength, float skill)
{
	static const botlearn_baseline_t movement[] = {
		{0, BOTLEARN_TOK_IDLE, 0, 0, 306.0f, -30.92f, 731.0f},
		{0, BOTLEARN_TOK_SWING, 0, 0, 156.0f, -35.41f, -741.0f},
		{1, BOTLEARN_TOK_DRAIN, 0, 0, 1213.0f, -46.49f, 3859.0f},
		{1, BOTLEARN_TOK_GRIP, 0, 0, 29.0f, -1.23f, -93.0f},
		{1, BOTLEARN_TOK_IDLE, 0, 0, 3092.0f, -19.88f, 11692.0f},
		{1, BOTLEARN_TOK_JUMP, 0, 0, 506.0f, 47.11f, 2313.0f},
		{1, BOTLEARN_TOK_KICK, 0, 0, 96.0f, 4.20f, 642.0f},
		{1, BOTLEARN_TOK_KNOCKDOWN, 0, 0, 90.0f, 3.93f, 897.0f},
		{1, BOTLEARN_TOK_PULL, 0, 0, 581.0f, 1.89f, 3310.0f},
		{1, BOTLEARN_TOK_PUSH, 0, 0, 33.0f, 0.94f, -69.0f},
		{1, BOTLEARN_TOK_SWING, 0, 0, 689.0f, -16.39f, 751.0f},
		{1, BOTLEARN_TOK_THROW, 0, 0, 425.0f, -33.93f, -1655.0f}
	};
	int i;

	for (i = 0; i < (int)(sizeof(movement) / sizeof(movement[0])); i++)
	{
		const botlearn_baseline_t *row = &movement[i];

		if (row->mode == mode && row->stimulus == stimulus)
			return BotLearn_WeightBonus(BotLearn_ScoreRelative(row->samples,
				row->excessWins, row->netDamage), row->samples,
				BOTLEARN_DEFAULT_MIN_SAMPLES, strength, skill);
	}
	return 0;
}

static inline const botlearn_baseline_t *BotLearn_FindBaseline(int mode, int stimulus, int response, int followKey)
{
	static const botlearn_baseline_t baseline[] = {
	{ 0, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_SWING, BOTLEARN_TOK_SWING, 54.25f, 14.13f, 819.00f },
	{ 0, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_SWING, BOTLEARN_BASELINE_FOLLOW_ANY, 90.50f, 21.34f, 1123.50f },
	{ 0, BOTLEARN_TOK_SWING, BOTLEARN_TOK_SWING, BOTLEARN_TOK_SWING, 32.50f, 8.11f, 581.25f },
	{ 0, BOTLEARN_TOK_SWING, BOTLEARN_TOK_SWING, BOTLEARN_BASELINE_FOLLOW_ANY, 53.50f, 6.97f, 518.25f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_PULL, BOTLEARN_TOK_JUMP, 21.00f, 1.09f, 398.00f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_GRIP, BOTLEARN_TOK_JUMP, 6.00f, -1.97f, 88.00f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_PULL, 21.75f, 4.14f, 213.25f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_JUMP, 14.00f, 1.73f, 103.00f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_DRAIN, BOTLEARN_BASELINE_FOLLOW_ANY, 143.50f, 11.76f, 307.25f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_THROW, BOTLEARN_TOK_PULL, 38.00f, 3.57f, 617.75f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_THROW, BOTLEARN_TOK_JUMP, 7.00f, 1.36f, 141.00f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_THROW, BOTLEARN_BASELINE_FOLLOW_ANY, 117.25f, 7.26f, 1376.00f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_SWING, BOTLEARN_TOK_SWING, 60.50f, -1.69f, 449.00f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_SWING, BOTLEARN_BASELINE_FOLLOW_ANY, 123.75f, 1.53f, 917.50f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_JUMP, BOTLEARN_TOK_GRIP, 7.00f, -2.64f, 142.00f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_JUMP, BOTLEARN_TOK_DRAIN, 14.00f, 0.73f, 61.00f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_JUMP, BOTLEARN_TOK_THROW, 15.00f, -0.94f, 245.00f },
	{ 1, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_JUMP, BOTLEARN_BASELINE_FOLLOW_ANY, 142.00f, -12.06f, 855.00f },
	{ 1, BOTLEARN_TOK_PUSH, BOTLEARN_TOK_DRAIN, BOTLEARN_BASELINE_FOLLOW_ANY, 5.50f, -0.97f, -60.00f },
	{ 1, BOTLEARN_TOK_PUSH, BOTLEARN_TOK_THROW, BOTLEARN_BASELINE_FOLLOW_ANY, 4.00f, 1.38f, 67.00f },
	{ 1, BOTLEARN_TOK_PULL, BOTLEARN_TOK_PUSH, BOTLEARN_BASELINE_FOLLOW_ANY, 6.75f, -1.98f, -60.50f },
	{ 1, BOTLEARN_TOK_PULL, BOTLEARN_TOK_PULL, BOTLEARN_BASELINE_FOLLOW_ANY, 8.75f, -1.78f, 129.50f },
	{ 1, BOTLEARN_TOK_PULL, BOTLEARN_TOK_GRIP, BOTLEARN_BASELINE_FOLLOW_ANY, 23.75f, -2.24f, -83.75f },
	{ 1, BOTLEARN_TOK_PULL, BOTLEARN_TOK_DRAIN, BOTLEARN_BASELINE_FOLLOW_ANY, 41.25f, -1.84f, -447.75f },
	{ 1, BOTLEARN_TOK_PULL, BOTLEARN_TOK_THROW, BOTLEARN_TOK_PULL, 7.75f, -2.14f, 141.50f },
	{ 1, BOTLEARN_TOK_PULL, BOTLEARN_TOK_THROW, BOTLEARN_BASELINE_FOLLOW_ANY, 28.25f, -0.68f, 278.50f },
	{ 1, BOTLEARN_TOK_PULL, BOTLEARN_TOK_KICK, BOTLEARN_BASELINE_FOLLOW_ANY, 8.00f, 0.70f, -63.00f },
	{ 1, BOTLEARN_TOK_PULL, BOTLEARN_TOK_JUMP, BOTLEARN_BASELINE_FOLLOW_ANY, 14.75f, -3.44f, -66.75f },
	{ 1, BOTLEARN_TOK_GRIP, BOTLEARN_TOK_PULL, BOTLEARN_BASELINE_FOLLOW_ANY, 16.00f, -0.14f, 125.00f },
	{ 1, BOTLEARN_TOK_GRIP, BOTLEARN_TOK_DRAIN, BOTLEARN_BASELINE_FOLLOW_ANY, 9.25f, -1.81f, -200.00f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_PUSH, BOTLEARN_BASELINE_FOLLOW_ANY, 9.25f, -0.03f, 58.75f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_PULL, BOTLEARN_TOK_JUMP, 10.00f, 0.38f, 258.00f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_PULL, BOTLEARN_BASELINE_FOLLOW_ANY, 31.25f, -1.67f, 483.00f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_GRIP, BOTLEARN_BASELINE_FOLLOW_ANY, 4.75f, -2.44f, -47.00f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_PULL, 11.50f, 1.77f, 212.50f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_JUMP, 22.00f, 1.43f, 159.00f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_DRAIN, BOTLEARN_BASELINE_FOLLOW_ANY, 82.50f, 9.70f, 208.25f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_THROW, BOTLEARN_TOK_PULL, 13.25f, 1.29f, 414.25f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_THROW, BOTLEARN_BASELINE_FOLLOW_ANY, 35.75f, -3.32f, 674.75f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_KICK, BOTLEARN_BASELINE_FOLLOW_ANY, 8.00f, 0.70f, 93.00f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_JUMP, BOTLEARN_TOK_THROW, 9.00f, 1.04f, 196.00f },
	{ 1, BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_JUMP, BOTLEARN_BASELINE_FOLLOW_ANY, 41.25f, 1.74f, 517.00f },
	{ 1, BOTLEARN_TOK_THROW, BOTLEARN_TOK_PULL, BOTLEARN_TOK_JUMP, 13.00f, -0.61f, 111.00f },
	{ 1, BOTLEARN_TOK_THROW, BOTLEARN_TOK_PULL, BOTLEARN_BASELINE_FOLLOW_ANY, 22.25f, 0.61f, 132.50f },
	{ 1, BOTLEARN_TOK_THROW, BOTLEARN_TOK_GRIP, BOTLEARN_BASELINE_FOLLOW_ANY, 6.50f, 0.61f, -82.25f },
	{ 1, BOTLEARN_TOK_THROW, BOTLEARN_TOK_DRAIN, BOTLEARN_BASELINE_FOLLOW_ANY, 45.25f, 3.61f, -405.25f },
	{ 1, BOTLEARN_TOK_THROW, BOTLEARN_TOK_THROW, BOTLEARN_TOK_PULL, 10.00f, 0.38f, 86.00f },
	{ 1, BOTLEARN_TOK_THROW, BOTLEARN_TOK_THROW, BOTLEARN_BASELINE_FOLLOW_ANY, 20.00f, 1.43f, 45.75f },
	{ 1, BOTLEARN_TOK_THROW, BOTLEARN_TOK_SWING, BOTLEARN_TOK_SWING, 34.00f, -3.52f, -456.00f },
	{ 1, BOTLEARN_TOK_THROW, BOTLEARN_TOK_SWING, BOTLEARN_TOK_JUMP, 4.00f, 0.35f, 119.00f },
	{ 1, BOTLEARN_TOK_THROW, BOTLEARN_TOK_SWING, BOTLEARN_BASELINE_FOLLOW_ANY, 46.50f, -1.38f, -360.50f },
	{ 1, BOTLEARN_TOK_SWING, BOTLEARN_TOK_DRAIN, BOTLEARN_BASELINE_FOLLOW_ANY, 17.25f, -1.21f, -54.75f },
	{ 1, BOTLEARN_TOK_SWING, BOTLEARN_TOK_THROW, BOTLEARN_BASELINE_FOLLOW_ANY, 13.00f, -0.59f, 241.00f },
	{ 1, BOTLEARN_TOK_SWING, BOTLEARN_TOK_SWING, BOTLEARN_TOK_SWING, 11.00f, -1.29f, -135.00f },
	{ 1, BOTLEARN_TOK_SWING, BOTLEARN_TOK_SWING, BOTLEARN_BASELINE_FOLLOW_ANY, 24.25f, -1.12f, -186.50f },
	{ 1, BOTLEARN_TOK_SWING, BOTLEARN_TOK_JUMP, BOTLEARN_TOK_PULL, 4.00f, -2.65f, -64.00f },
	{ 1, BOTLEARN_TOK_SWING, BOTLEARN_TOK_JUMP, BOTLEARN_BASELINE_FOLLOW_ANY, 20.00f, -6.25f, -79.00f },
	{ 1, BOTLEARN_TOK_JUMP, BOTLEARN_TOK_PULL, BOTLEARN_BASELINE_FOLLOW_ANY, 11.00f, 1.54f, 83.25f },
	{ 1, BOTLEARN_TOK_JUMP, BOTLEARN_TOK_JUMP, BOTLEARN_BASELINE_FOLLOW_ANY, 6.25f, 1.46f, 116.00f },
	{ 1, BOTLEARN_TOK_KNOCKDOWN, BOTLEARN_TOK_THROW, BOTLEARN_BASELINE_FOLLOW_ANY, 4.00f, 0.35f, 120.00f },
	};
	int i;

	for (i = 0; i < (int)(sizeof(baseline) / sizeof(baseline[0])); i++)
	{
		const botlearn_baseline_t *b = &baseline[i];
		if (b->mode == mode && b->stimulus == stimulus && b->response == response && b->follow1 == followKey)
			return b;
	}
	return 0;
}

/* The baseline pools every context of a mode, so it is withheld while our own defense is
 * broken/knocked down/lost, during return recovery or while airborne. */
static inline int BotLearn_BaselineContextAllowed(int contextKey)
{
	const int selfDefense = (contextKey >> 18) & 7;

	if (contextKey < 0 || !(contextKey & BOTLEARN_CONTEXT_VERSION_FLAG))
		return 0;
	if (((contextKey >> 16) & 3) >= 2)
		return 0;
	if (selfDefense == BOTLEARN_DEFENSE_BROKEN || selfDefense == BOTLEARN_DEFENSE_KNOCKDOWN ||
		selfDefense == BOTLEARN_DEFENSE_LOST)
		return 0;
	return ((contextKey >> 24) & 1) || ((contextKey >> 26) & 1) ? 0 : 1;
}

static inline int BotLearn_SaberTechniqueContextAllowed(int contextKey)
{
	return BotLearn_BaselineContextAllowed(contextKey) &&
		(contextKey & BOTLEARN_FOOTING_CONTEXT_FLAG) &&
		((contextKey >> 18) & 7) == BOTLEARN_DEFENSE_NONE;
}

/* Bonus from the baked baseline for the live context, or 0 when it has no entry. */
static inline int BotLearn_BaselineBonus(int contextKey, int stimulus, int response, int followKey,
	float strength, float skill)
{
	const botlearn_baseline_t *b;

	if (strength <= 0.0f || !BotLearn_BaselineContextAllowed(contextKey))
		return 0;
	b = BotLearn_FindBaseline((contextKey >> 16) & 3, stimulus, response, followKey);
	if (!b)
		return 0;
	return BotLearn_WeightBonus(BotLearn_ScoreRelative(b->samples, b->excessWins, b->netDamage),
		b->samples, BOTLEARN_DEFAULT_MIN_SAMPLES, strength, skill);
}

/* Map-local technique outcomes augment, but do not change, persisted coarse tokens. */
struct gentity_s;
void G_BotLearnSaberReset(void);
void G_BotLearnSaberAccepted(struct gentity_s *self, struct gentity_s *enemy,
	int sequence, int stage, int attackIndex);
void G_BotLearnSaberDamage(struct gentity_s *target, struct gentity_s *attacker, int damage);
int G_BotLearnSaberBonus(struct gentity_s *self, struct gentity_s *enemy,
	int sequence, float skill);

#endif
