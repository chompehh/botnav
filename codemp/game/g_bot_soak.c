/*
Unattended flipkick lab (bot_soakprogram 8).

Two bots are reset on a marked flat arena, each runs one scripted footing/kick option, and the
damage result is learned into botsoak.db. No private duel is started, so Elo and dueltrack data
are not touched.
*/

#include "g_local.h"
#include "g_bot_soak.h"
#include "sqlite3.h"

#define BOTSOAK_SCHEMA				1
#define BOTSOAK_ARENA_RADIUS		256.0f
#define BOTSOAK_SETTLE_MS			400
#define BOTSOAK_SETTLE_TIMEOUT_MS	5000
#define BOTSOAK_FLUSH_TRIALS		50
#define BOTSOAK_HUMAN_CLEARANCE		768.0f
#define BOTSOAK_STATUS_MS			10000

typedef enum {
	BOTSOAK_IDLE,
	BOTSOAK_SETTLE,
	BOTSOAK_RUN
} botSoakState_t;

static struct {
	sqlite3 *db;
	qboolean loaded;
	qboolean arenaValid;
	vec3_t arena;			/* player origin standing at the centre */
	botSoakStat_t stats[BOTSOAK_DIST_BINS][BOTSOAK_OPTIONS];
	qboolean dirty[BOTSOAK_DIST_BINS][BOTSOAK_OPTIONS];

	botSoakState_t state;
	int flushRetryTime;
	qboolean warnedFlipkick;
	int lastPulseTime[2];
	int bot[2];
	int option[2];
	int frame[2];
	int bin;
	float distance;
	int stateTime;
	int stillTime;
	int trials;
	int unflushed;
	int statusTime;
} soak;

static void G_BotSoakPath(char *path, int size, const char *name)
{
	char fsGame[MAX_QPATH], fsHome[MAX_OSPATH];

	trap->Cvar_VariableStringBuffer("fs_game", fsGame, sizeof(fsGame));
	if (!fsGame[0])
		Q_strncpyz(fsGame, TAYSTJKGAME, sizeof(fsGame));
	trap->Cvar_VariableStringBuffer("fs_homepath", fsHome, sizeof(fsHome));
	if (fsHome[0])
		Com_sprintf(path, size, "%s/%s/%s", fsHome, fsGame, name);
	else
		Com_sprintf(path, size, "%s/%s", fsGame, name);
}

static qboolean G_BotSoakExec(const char *sql)
{
	if (sqlite3_exec(soak.db, sql, NULL, NULL, NULL) == SQLITE_OK)
		return qtrue;
	trap->Print("botsoak: %s\n", sqlite3_errmsg(soak.db));
	return qfalse;
}

static int G_BotSoakVersion(void)
{
	sqlite3_stmt *stmt = NULL;
	int result = -1;

	if (sqlite3_prepare_v2(soak.db, "PRAGMA user_version", -1, &stmt, NULL) == SQLITE_OK &&
		sqlite3_step(stmt) == SQLITE_ROW)
		result = sqlite3_column_int(stmt, 0);
	sqlite3_finalize(stmt);
	return result;
}

/* 1 healthy, 0 definitely corrupt, -1 unavailable (locked, I/O) and left alone */
static int G_BotSoakCheck(void)
{
	sqlite3_stmt *stmt = NULL;
	int rc, result = -1;

	rc = sqlite3_prepare_v2(soak.db, "PRAGMA quick_check", -1, &stmt, NULL);
	if (rc == SQLITE_OK)
	{
		rc = sqlite3_step(stmt);
		if (rc == SQLITE_ROW)
			result = !Q_stricmp((const char *)sqlite3_column_text(stmt, 0), "ok");
	}
	sqlite3_finalize(stmt);
	if (rc == SQLITE_CORRUPT || rc == SQLITE_NOTADB)
		result = 0;
	return result;
}

static qboolean G_BotSoakOpen(void)
{
	char path[MAX_OSPATH], bad[MAX_OSPATH];
	int attempt, version, health;

	if (soak.db)
		return qtrue;
	G_BotSoakPath(path, sizeof(path), "botsoak.db");
	for (attempt = 0; attempt < 2; attempt++)
	{
		health = -1;
		if (sqlite3_open(path, &soak.db) == SQLITE_OK)
		{
			sqlite3_busy_timeout(soak.db, 50);
			health = G_BotSoakCheck();
		}
		if (health == 1)
			break;
		sqlite3_close(soak.db);
		soak.db = NULL;
		if (attempt || health < 0)
			return qfalse;
		Com_sprintf(bad, sizeof(bad), "%s.corrupt", path);
		rename(path, bad);
		trap->Print("botsoak: database failed its check, moved to %s\n", bad);
	}
	G_BotSoakExec("PRAGMA journal_mode=WAL");
	G_BotSoakExec("PRAGMA synchronous=NORMAL");
	version = G_BotSoakVersion();
	if (version != 0 && version != BOTSOAK_SCHEMA)
	{
		trap->Print("botsoak: unsupported schema version %d\n", version);
		sqlite3_close(soak.db);
		soak.db = NULL;
		return qfalse;
	}
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS arena(map TEXT PRIMARY KEY, x REAL, y REAL, z REAL)");
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS flipkick(dist_bin INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(dist_bin, option))");
	G_BotSoakExec(va("PRAGMA user_version=%d", BOTSOAK_SCHEMA));
	return qtrue;
}

static void G_BotSoakLoad(void)
{
	sqlite3_stmt *stmt = NULL;
	char map[MAX_QPATH];

	if (soak.loaded)
		return;
	soak.loaded = qtrue;
	if (!G_BotSoakOpen())
		return;
	if (sqlite3_prepare_v2(soak.db, "SELECT dist_bin, option, n, wins, losses, dealt, taken FROM flipkick",
		-1, &stmt, NULL) == SQLITE_OK)
	{
		while (sqlite3_step(stmt) == SQLITE_ROW)
		{
			const int bin = sqlite3_column_int(stmt, 0);
			const int option = sqlite3_column_int(stmt, 1);
			botSoakStat_t *stat;

			if (bin < 0 || bin >= BOTSOAK_DIST_BINS || option < 0 || option >= BOTSOAK_OPTIONS)
				continue;
			stat = &soak.stats[bin][option];
			stat->n = sqlite3_column_int(stmt, 2);
			stat->wins = sqlite3_column_int(stmt, 3);
			stat->losses = sqlite3_column_int(stmt, 4);
			stat->dealt = sqlite3_column_int(stmt, 5);
			stat->taken = sqlite3_column_int(stmt, 6);
		}
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	if (sqlite3_prepare_v2(soak.db, "SELECT x, y, z FROM arena WHERE map = ?", -1, &stmt, NULL) == SQLITE_OK)
	{
		sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
		if (sqlite3_step(stmt) == SQLITE_ROW)
		{
			soak.arena[0] = (float)sqlite3_column_double(stmt, 0);
			soak.arena[1] = (float)sqlite3_column_double(stmt, 1);
			soak.arena[2] = (float)sqlite3_column_double(stmt, 2);
			soak.arenaValid = qtrue;
		}
	}
	sqlite3_finalize(stmt);
}

static void G_BotSoakFlush(void)
{
	sqlite3_stmt *stmt = NULL;
	int bin, option;

	soak.flushRetryTime = level.time + 5000;
	if (!soak.db || !G_BotSoakExec("BEGIN IMMEDIATE"))
		return;
	if (sqlite3_prepare_v2(soak.db, "INSERT OR REPLACE INTO flipkick VALUES (?, ?, ?, ?, ?, ?, ?)",
		-1, &stmt, NULL) != SQLITE_OK)
	{
		G_BotSoakExec("ROLLBACK");
		return;
	}
	for (bin = 0; bin < BOTSOAK_DIST_BINS; bin++)
	{
		for (option = 0; option < BOTSOAK_OPTIONS; option++)
		{
			const botSoakStat_t *stat = &soak.stats[bin][option];

			if (!soak.dirty[bin][option])
				continue;
			sqlite3_bind_int(stmt, 1, bin);
			sqlite3_bind_int(stmt, 2, option);
			sqlite3_bind_int(stmt, 3, stat->n);
			sqlite3_bind_int(stmt, 4, stat->wins);
			sqlite3_bind_int(stmt, 5, stat->losses);
			sqlite3_bind_int(stmt, 6, stat->dealt);
			sqlite3_bind_int(stmt, 7, stat->taken);
			sqlite3_step(stmt);
			sqlite3_reset(stmt);
		}
	}
	sqlite3_finalize(stmt);
	if (G_BotSoakExec("COMMIT"))
	{
		memset(soak.dirty, 0, sizeof(soak.dirty));
		soak.unflushed = 0;
	}
	else
		G_BotSoakExec("ROLLBACK");
}

void G_BotSoakShutdown(void)
{
	if (soak.db)
	{
		G_BotSoakFlush();
		sqlite3_close(soak.db);
	}
	memset(&soak, 0, sizeof(soak));
}

static void G_BotSoakStandMins(vec3_t mins, vec3_t maxs)
{
	VectorSet(mins, -15.0f, -15.0f, -24.0f);
	VectorSet(maxs, 15.0f, 15.0f, 40.0f);
}

/* Floor height (player origin) under point, or qfalse for a drop, hazard or blocked spot. */
static qboolean G_BotSoakStandable(const vec3_t point, vec3_t out)
{
	vec3_t mins, maxs, start, end, feet;
	trace_t tr;

	G_BotSoakStandMins(mins, maxs);
	VectorCopy(point, start);
	start[2] += 16.0f;
	VectorCopy(point, end);
	end[2] -= 128.0f;
	trap->Trace(&tr, start, mins, maxs, end, ENTITYNUM_NONE, MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
	if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f || tr.plane.normal[2] < 0.9f)
		return qfalse;
	VectorCopy(tr.endpos, out);
	VectorCopy(tr.endpos, feet);
	feet[2] -= 23.0f;
	return !(trap->PointContents(feet, ENTITYNUM_NONE) & (CONTENTS_LAVA | CONTENTS_SLIME | CONTENTS_NODROP));
}

static qboolean G_BotSoakArenaSafe(const vec3_t centre, vec3_t floorOrigin)
{
	gentity_t *hurt = NULL;
	vec3_t mins, maxs, point, spot;
	trace_t tr;
	int i, ring;

	if (!G_BotSoakStandable(centre, floorOrigin))
		return qfalse;
	G_BotSoakStandMins(mins, maxs);
	for (ring = 1; ring <= 2; ring++)
	{
		for (i = 0; i < 16; i++)
		{
			const float angle = i * (float)M_PI / 8.0f;
			const float radius = BOTSOAK_ARENA_RADIUS * ring / 2.0f;

			VectorCopy(floorOrigin, point);
			point[0] += cosf(angle) * radius;
			point[1] += sinf(angle) * radius;
			trap->Trace(&tr, floorOrigin, mins, maxs, point, ENTITYNUM_NONE,
				MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
			if (tr.startsolid || tr.fraction < 1.0f || !G_BotSoakStandable(point, spot) ||
				fabsf(spot[2] - floorOrigin[2]) > 2.0f)
				return qfalse;
		}
	}
	while ((hurt = G_Find(hurt, FOFS(classname), "trigger_hurt")) != NULL)
	{
		for (i = 0; i < 3; i++)
			if (floorOrigin[i] + BOTSOAK_ARENA_RADIUS < hurt->r.absmin[i] ||
				floorOrigin[i] - BOTSOAK_ARENA_RADIUS > hurt->r.absmax[i])
				break;
		if (i == 3)
			return qfalse;
	}
	return qtrue;
}

static qboolean G_BotSoakIsBot(const gentity_t *ent)
{
	return (ent->r.svFlags & SVF_BOT) ? qtrue : qfalse;
}

/* bot_soak_observe 0 runs only on an empty server; 1 lets humans watch from outside the arena. */
static qboolean G_BotSoakHumansAllow(void)
{
	int i;

	for (i = 0; i < level.maxclients; i++)
	{
		const gentity_t *ent = &g_entities[i];

		if (!ent->client || ent->client->pers.connected == CON_DISCONNECTED || G_BotSoakIsBot(ent))
			continue;
		if (!bot_soak_observe.integer || ent->client->pers.connected != CON_CONNECTED)
			return qfalse;
		if (ent->client->sess.sessionTeam != TEAM_SPECTATOR &&
			Distance(ent->client->ps.origin, soak.arena) < BOTSOAK_HUMAN_CLEARANCE)
			return qfalse;
	}
	return qtrue;
}

static qboolean G_BotSoakFit(int clientNum)
{
	const gentity_t *ent = &g_entities[clientNum];

	return (ent->inuse && ent->client && ent->client->pers.connected == CON_CONNECTED &&
		G_BotSoakIsBot(ent) && ent->health > 0 && ent->client->ps.stats[STAT_HEALTH] > 0 &&
		ent->client->sess.sessionTeam != TEAM_SPECTATOR && !ent->client->ps.duelInProgress &&
		ent->client->ps.fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 &&	/* front flipkick */
		ent->client->ps.stats[STAT_WEAPONS] & (1 << WP_SABER)) ? qtrue : qfalse;
}

qboolean G_BotSoakOwns(int clientNum)
{
	return (soak.state != BOTSOAK_IDLE &&
		(clientNum == soak.bot[0] || clientNum == soak.bot[1])) ? qtrue : qfalse;
}

static void G_BotSoakPlace(int slot, const vec3_t origin, float yaw)
{
	gentity_t *ent = &g_entities[soak.bot[slot]];
	playerState_t *ps = &ent->client->ps;
	vec3_t angles;

	/* moved directly: TeleportPlayer would draw effects and play sounds */
	trap->UnlinkEntity((sharedEntity_t *)ent);
	VectorCopy(origin, ps->origin);
	VectorClear(ps->velocity);
	ps->eFlags ^= EF_TELEPORT_BIT;
	ps->forceHandExtend = HANDEXTEND_NONE;
	ps->forceHandExtendTime = 0;
	ps->pm_time = 0;
	ps->pm_flags &= ~(PMF_TIME_KNOCKBACK | PMF_TIME_LAND);
	ps->fd.forcePower = ps->fd.forcePowerMax;
	ent->health = ps->stats[STAT_HEALTH] = 100;
	ps->stats[STAT_ARMOR] = 0;
	VectorSet(angles, 0.0f, yaw, 0.0f);
	SetClientViewAngle(ent, angles);
	BG_PlayerStateToEntityState(ps, &ent->s, qtrue);
	VectorCopy(ps->origin, ent->r.currentOrigin);
	trap->LinkEntity((sharedEntity_t *)ent);
}

static void G_BotSoakReset(void)
{
	const float angle = Q_flrand(0.0f, 2.0f * (float)M_PI);
	const float yaw = RAD2DEG(angle);
	vec3_t offset, origin;

	soak.bin = Q_irand(0, BOTSOAK_DIST_BINS - 1);
	soak.distance = BotSoak_BinDistance(soak.bin, Q_flrand(0.0f, 1.0f));
	VectorSet(offset, cosf(angle) * soak.distance * 0.5f, sinf(angle) * soak.distance * 0.5f, 0.0f);
	VectorSubtract(soak.arena, offset, origin);
	G_BotSoakPlace(0, origin, AngleNormalize180(yaw));
	VectorAdd(soak.arena, offset, origin);
	G_BotSoakPlace(1, origin, AngleNormalize180(yaw + 180.0f));
	soak.state = BOTSOAK_SETTLE;
	soak.stateTime = level.time;
	soak.stillTime = 0;
}

static qboolean G_BotSoakPair(void)
{
	int i, found = 0;

	if (soak.state != BOTSOAK_IDLE && G_BotSoakFit(soak.bot[0]) && G_BotSoakFit(soak.bot[1]))
		return qtrue;
	soak.state = BOTSOAK_IDLE;
	for (i = 0; i < level.maxclients && found < 2; i++)
		if (G_BotSoakFit(i))
			soak.bot[found++] = i;
	return found == 2 ? qtrue : qfalse;
}

static void G_BotSoakStatus(void)
{
	if (!bot_soak_observe.integer || level.time < soak.statusTime)
		return;
	soak.statusTime = level.time + BOTSOAK_STATUS_MS;
	trap->SendServerCommand(-1, va("print \"^5[soak]^7 flipkick lab: %d trials this map, range %.0f\n\"",
		soak.trials, soak.distance));
}

/* A third player in the arena could have caused the damage. */
static qboolean G_BotSoakIntruder(void)
{
	int i;

	for (i = 0; i < level.maxclients; i++)
	{
		const gentity_t *ent = &g_entities[i];

		if (i != soak.bot[0] && i != soak.bot[1] && ent->inuse && ent->client &&
			ent->client->pers.connected == CON_CONNECTED &&
			ent->client->sess.sessionTeam != TEAM_SPECTATOR && ent->health > 0 &&
			Distance(ent->client->ps.origin, soak.arena) < BOTSOAK_ARENA_RADIUS)
			return qtrue;
	}
	return qfalse;
}

static void G_BotSoakFinish(void)
{
	int slot, damage[2];

	if (G_BotSoakIntruder())
		return;
	for (slot = 0; slot < 2; slot++)
	{
		damage[slot] = 100 - g_entities[soak.bot[slot]].health;
		if (damage[slot] < 0)
			damage[slot] = 0;
		/* only the opponent's kicks count */
		if (damage[slot] && (g_entities[soak.bot[slot]].client->lasthurt_client != soak.bot[!slot] ||
			g_entities[soak.bot[slot]].client->lasthurt_mod != MOD_MELEE))
			return;
	}
	for (slot = 0; slot < 2; slot++)
	{
		BotSoak_Record(&soak.stats[soak.bin][soak.option[slot]], damage[!slot], damage[slot]);
		soak.dirty[soak.bin][soak.option[slot]] = qtrue;
	}
	soak.trials++;
	if (++soak.unflushed >= BOTSOAK_FLUSH_TRIALS)
		G_BotSoakFlush();
}

void G_BotSoakFrame(void)
{
	int slot;

	if (!(bot_soakprogram.integer & BOTSOAK_PROGRAM_FLIPKICK))
	{
		if (soak.unflushed && level.time >= soak.flushRetryTime)
			G_BotSoakFlush();
		soak.state = BOTSOAK_IDLE;
		return;
	}
	if (g_flipKick.integer <= 0)
	{
		if (!soak.warnedFlipkick)
			trap->Print("botsoak: flipkick lab paused, g_flipKick is 0\n");
		soak.warnedFlipkick = qtrue;
		soak.state = BOTSOAK_IDLE;
		return;
	}
	G_BotSoakLoad();
	if (!soak.db || !soak.arenaValid || level.intermissiontime || BG_IsTeamGame(level.gametype) ||
		(bot_soak_trials.integer > 0 && soak.trials >= bot_soak_trials.integer) ||
		!G_BotSoakHumansAllow() || !G_BotSoakPair())
	{
		if (soak.unflushed && level.time >= soak.flushRetryTime)
			G_BotSoakFlush();
		soak.state = BOTSOAK_IDLE;
		return;
	}
	G_BotSoakStatus();

	switch (soak.state)
	{
	case BOTSOAK_IDLE:
		G_BotSoakReset();
		break;
	case BOTSOAK_SETTLE:
		for (slot = 0; slot < 2; slot++)
		{
			const playerState_t *ps = &g_entities[soak.bot[slot]].client->ps;

			if (ps->groundEntityNum == ENTITYNUM_NONE || VectorLengthSquared(ps->velocity) > 100.0f ||
				ps->forceHandExtend != HANDEXTEND_NONE || ps->legsTimer > 100)
				break;
		}
		if (slot < 2)
			soak.stillTime = 0;
		else if (!soak.stillTime)	/* random wait so neither side can rely on a fixed start */
			soak.stillTime = level.time + BOTSOAK_SETTLE_MS + Q_irand(0, BOTSOAK_SETTLE_MS);
		else if (level.time >= soak.stillTime)
		{
			for (slot = 0; slot < 2; slot++)
			{
				/* sometimes random, so the opponent keeps moving */
				soak.option[slot] = Q_irand(0, 4) ? BotSoak_PickOption(soak.stats[soak.bin],
					BOTSOAK_OPTIONS, Q_flrand(0.0f, 1.0f)) : Q_irand(0, BOTSOAK_OPTIONS - 1);
				soak.frame[slot] = 0;
				g_entities[soak.bot[slot]].health =
					g_entities[soak.bot[slot]].client->ps.stats[STAT_HEALTH] = 100;
				g_entities[soak.bot[slot]].client->lasthurt_client = -1;
			}
			soak.state = BOTSOAK_RUN;
			soak.stateTime = level.time;
			break;
		}
		if (level.time - soak.stateTime > BOTSOAK_SETTLE_TIMEOUT_MS)
			G_BotSoakReset();
		break;
	case BOTSOAK_RUN:
		if (level.time - soak.stateTime >= BOTSOAK_TRIAL_MS)
		{
			G_BotSoakFinish();
			G_BotSoakReset();
		}
		break;
	}
}

qboolean G_BotSoakCommand(int clientNum, usercmd_t *cmd, int time)
{
	const int slot = clientNum == soak.bot[1];
	const playerState_t *self, *other;
	botSoakInput_t input;
	vec3_t toOther;

	if (!G_BotSoakOwns(clientNum))
		return qfalse;
	self = &g_entities[clientNum].client->ps;
	other = &g_entities[soak.bot[!slot]].client->ps;
	VectorSubtract(other->origin, self->origin, toOther);

	cmd->serverTime = time;
	cmd->buttons = 0;
	cmd->generic_cmd = 0;
	cmd->forwardmove = cmd->rightmove = cmd->upmove = 0;
	cmd->weapon = WP_SABER;
	/* live delta_angles: the bot AI's copy is stale right after a reset */
	cmd->angles[PITCH] = -self->delta_angles[PITCH];
	cmd->angles[YAW] = ANGLE2SHORT(vectoyaw(toOther)) - self->delta_angles[YAW];
	cmd->angles[ROLL] = -self->delta_angles[ROLL];
	if (soak.state == BOTSOAK_RUN)
	{
		BotSoak_OptionInput(soak.option[slot], time - soak.stateTime, &input);
		cmd->forwardmove = input.forward;
		cmd->rightmove = input.right;
		/* a flipkick needs fresh jump presses, so alternate once per server frame */
		if (input.kicking)
		{
			if (time != soak.lastPulseTime[slot])
			{
				soak.lastPulseTime[slot] = time;
				soak.frame[slot]++;
			}
			if (soak.frame[slot] & 1)
				cmd->upmove = 127;
		}
	}
	return qtrue;
}

/* soakMark [clientNum | x y z | clear] */
void Svcmd_SoakMark_f(void)
{
	char arg[MAX_TOKEN_CHARS], map[MAX_QPATH];
	vec3_t centre, floorOrigin;
	sqlite3_stmt *stmt = NULL;
	int i;

	G_BotSoakLoad();
	if (!soak.db)
	{
		trap->Print("soakMark: botsoak.db is unavailable\n");
		return;
	}
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	trap->Argv(1, arg, sizeof(arg));
	if (!Q_stricmp(arg, "clear"))
	{
		soak.arenaValid = qfalse;
		soak.state = BOTSOAK_IDLE;
		if (sqlite3_prepare_v2(soak.db, "DELETE FROM arena WHERE map = ?", -1, &stmt, NULL) == SQLITE_OK)
		{
			sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
			sqlite3_step(stmt);
		}
		sqlite3_finalize(stmt);
		trap->Print("soakMark: arena cleared for %s\n", map);
		return;
	}
	if (trap->Argc() == 4)
	{
		for (i = 0; i < 3; i++)
		{
			trap->Argv(i + 1, arg, sizeof(arg));
			centre[i] = atof(arg);
		}
	}
	else
	{
		i = trap->Argc() == 2 ? atoi(arg) : -1;
		if (trap->Argc() == 1)
			for (i = 0; i < level.maxclients; i++)
				if (g_entities[i].inuse && g_entities[i].client && !G_BotSoakIsBot(&g_entities[i]) &&
					g_entities[i].client->pers.connected == CON_CONNECTED)
					break;
		if (i < 0 || i >= level.maxclients || !g_entities[i].inuse || !g_entities[i].client)
		{
			trap->Print("usage: soakMark [clientNum | x y z | clear]\n");
			return;
		}
		VectorCopy(g_entities[i].client->ps.origin, centre);
	}
	if (!G_BotSoakArenaSafe(centre, floorOrigin))
	{
		trap->Print("soakMark: rejected, needs flat, open, hazard-free floor %.0f units around\n",
			BOTSOAK_ARENA_RADIUS);
		return;
	}
	if (sqlite3_prepare_v2(soak.db, "INSERT OR REPLACE INTO arena VALUES (?, ?, ?, ?)", -1, &stmt, NULL) == SQLITE_OK)
	{
		sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
		for (i = 0; i < 3; i++)
			sqlite3_bind_double(stmt, i + 2, floorOrigin[i]);
		sqlite3_step(stmt);
	}
	sqlite3_finalize(stmt);
	VectorCopy(floorOrigin, soak.arena);
	soak.arenaValid = qtrue;
	soak.state = BOTSOAK_IDLE;
	trap->Print("soakMark: arena set for %s at %.0f %.0f %.0f\n", map,
		floorOrigin[0], floorOrigin[1], floorOrigin[2]);
}

/* exportSoak: aggregate results only, one row per tried distance bin and option. */
void Svcmd_ExportSoak_f(void)
{
	static const char *approach[BOTSOAK_APPROACHES] = { "W", "S>W", "W>S", "still" };
	fileHandle_t file = 0;
	const char *line;
	int bin, option, rows = 0;

	G_BotSoakLoad();
	G_BotSoakFlush();
	trap->FS_Open("botsoak_flipkick.csv", &file, FS_WRITE);
	if (!file)
	{
		trap->Print("exportSoak: could not write botsoak_flipkick.csv\n");
		return;
	}
	line = "dist_bin,approach,kick_delay_ms,lateral,n,wins,losses,dealt,taken,wilson_win_lb\n";
	trap->FS_Write(line, strlen(line), file);
	for (bin = 0; bin < BOTSOAK_DIST_BINS; bin++)
	{
		for (option = 0; option < BOTSOAK_OPTIONS; option++)
		{
			const botSoakStat_t *stat = &soak.stats[bin][option];

			if (!stat->n)
				continue;
			line = va("%d,%s,%d,%d,%d,%d,%d,%d,%d,%.4f\n", bin, approach[BotSoak_OptionApproach(option)],
				BotSoak_OptionKickDelay(option), BotSoak_OptionLateral(option), stat->n, stat->wins,
				stat->losses, stat->dealt, stat->taken, BotSoak_WilsonLower(stat->wins, stat->n));
			trap->FS_Write(line, strlen(line), file);
			rows++;
		}
	}
	trap->FS_Close(file);
	trap->Print("exportSoak: %d rows written to botsoak_flipkick.csv\n", rows);
}
