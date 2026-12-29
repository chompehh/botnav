/*
Unattended soak labs (bot_soakprogram).

8, flipkick: two bots are reset on a marked flat arena, each runs one scripted footing/kick option
and the damage result is learned.
4, throw isolation: one bot walks or runs a recorded route or waypoint chain while sustaining a
saber throw, varying how it moves its view; saber survival and travel are learned. Runs when the
flipkick lab is off.

Both learn into botsoak.db. No private duel is started, so Elo and dueltrack data are not touched.
*/

#include "g_local.h"
#include "botlib/botlib.h"
#include "ai_main.h"
#include "g_bot_soak.h"
#include "sqlite3.h"

#define BOTSOAK_SCHEMA				1
#define BOTSOAK_ARENA_RADIUS		256.0f
#define BOTSOAK_SETTLE_MS			400
#define BOTSOAK_SETTLE_TIMEOUT_MS	5000
#define BOTSOAK_FLUSH_TRIALS		50
#define BOTSOAK_HUMAN_CLEARANCE		768.0f
#define BOTSOAK_THROW_CLEARANCE		1536.0f
#define BOTSOAK_STATUS_MS			10000
#define BOTSOAK_PATH_POINTS			32
#define BOTSOAK_PATH_MIN			384.0f
#define BOTSOAK_PATH_MAX			1500.0f
#define BOTSOAK_PATH_REACH			40.0f
#define BOTSOAK_LAUNCH_MS			1500
#define BOTSOAK_RUN_MS				6000	/* the engine recalls a throw after this */
#define BOTSOAK_STUCK_MS			1000
#define BOTSOAK_RECOVER_MS			4000
#define BOTSOAK_FAR_MS				400

extern void saberBackToOwner(gentity_t *saberent);

typedef enum {
	BOTSOAK_IDLE,
	BOTSOAK_SETTLE,
	BOTSOAK_RUN,
	BOTSOAK_LAUNCH,
	BOTSOAK_RECOVER
} botSoakState_t;

typedef struct {
	botSoakState_t state;
	int bot;
	vec3_t path[BOTSOAK_PATH_POINTS];
	int count;
	int next;
	float done;			/* length of the segments already walked */
	float launchProgress;
	float bestProgress;
	int stuckTime;
	int stateTime;
	int stillTime;
	int retryTime;
	int commandTime;
	int farTime;
	float farYaw[3];
	float axisFlip;
	float viewYaw;
	int ctx;
	int option;
	botSoakThrow_t params;
	int trials;
} botSoakThrowRun_t;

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
	botSoakThrowStat_t throwStats[BOTSOAK_THROW_WIDTHS][BOTSOAK_THROW_OPTIONS];
	qboolean throwDirty[BOTSOAK_THROW_WIDTHS][BOTSOAK_THROW_OPTIONS];
	botSoakThrowRun_t thr;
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
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS throwiso(width_bin INTEGER, option INTEGER, n INTEGER, "
		"score REAL, alive_ms INTEGER, progress INTEGER, early INTEGER, PRIMARY KEY(width_bin, option))");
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
	if (sqlite3_prepare_v2(soak.db, "SELECT width_bin, option, n, score, alive_ms, progress, early FROM throwiso",
		-1, &stmt, NULL) == SQLITE_OK)
	{
		while (sqlite3_step(stmt) == SQLITE_ROW)
		{
			const int ctx = sqlite3_column_int(stmt, 0);
			const int option = sqlite3_column_int(stmt, 1);
			botSoakThrowStat_t *stat;

			if (ctx < 0 || ctx >= BOTSOAK_THROW_WIDTHS || option < 0 || option >= BOTSOAK_THROW_OPTIONS)
				continue;
			stat = &soak.throwStats[ctx][option];
			stat->n = sqlite3_column_int(stmt, 2);
			stat->score = (float)sqlite3_column_double(stmt, 3);
			stat->aliveMs = sqlite3_column_int(stmt, 4);
			stat->progress = sqlite3_column_int(stmt, 5);
			stat->early = sqlite3_column_int(stmt, 6);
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
	stmt = NULL;
	if (sqlite3_prepare_v2(soak.db, "INSERT OR REPLACE INTO throwiso VALUES (?, ?, ?, ?, ?, ?, ?)",
		-1, &stmt, NULL) != SQLITE_OK)
	{
		G_BotSoakExec("ROLLBACK");
		return;
	}
	for (bin = 0; bin < BOTSOAK_THROW_WIDTHS; bin++)
	{
		for (option = 0; option < BOTSOAK_THROW_OPTIONS; option++)
		{
			const botSoakThrowStat_t *stat = &soak.throwStats[bin][option];

			if (!soak.throwDirty[bin][option])
				continue;
			sqlite3_bind_int(stmt, 1, bin);
			sqlite3_bind_int(stmt, 2, option);
			sqlite3_bind_int(stmt, 3, stat->n);
			sqlite3_bind_double(stmt, 4, stat->score);
			sqlite3_bind_int(stmt, 5, stat->aliveMs);
			sqlite3_bind_int(stmt, 6, stat->progress);
			sqlite3_bind_int(stmt, 7, stat->early);
			sqlite3_step(stmt);
			sqlite3_reset(stmt);
		}
	}
	sqlite3_finalize(stmt);
	if (G_BotSoakExec("COMMIT"))
	{
		memset(soak.dirty, 0, sizeof(soak.dirty));
		memset(soak.throwDirty, 0, sizeof(soak.throwDirty));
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
static qboolean G_BotSoakHumansAllow(const vec3_t point, float clearance)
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
			Distance(ent->client->ps.origin, point) < clearance)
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

static qboolean G_BotSoakOwnsKick(int clientNum)
{
	return (soak.state != BOTSOAK_IDLE &&
		(clientNum == soak.bot[0] || clientNum == soak.bot[1])) ? qtrue : qfalse;
}

qboolean G_BotSoakOwns(int clientNum)
{
	return (G_BotSoakOwnsKick(clientNum) ||
		(soak.thr.state != BOTSOAK_IDLE && clientNum == soak.thr.bot)) ? qtrue : qfalse;
}

static void G_BotSoakPlace(int clientNum, const vec3_t origin, float yaw)
{
	gentity_t *ent = &g_entities[clientNum];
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
	G_BotSoakPlace(soak.bot[0], origin, AngleNormalize180(yaw));
	VectorAdd(soak.arena, offset, origin);
	G_BotSoakPlace(soak.bot[1], origin, AngleNormalize180(yaw + 180.0f));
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

static void G_BotSoakKickFrame(void)
{
	int slot;

	if (!(bot_soakprogram.integer & BOTSOAK_PROGRAM_FLIPKICK))
	{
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
		!G_BotSoakHumansAllow(soak.arena, BOTSOAK_HUMAN_CLEARANCE) || !G_BotSoakPair())
	{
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
	default:
		break;
	}
}

static qboolean G_BotSoakHurtAt(const vec3_t origin)
{
	gentity_t *hurt = NULL;
	int i;

	while ((hurt = G_Find(hurt, FOFS(classname), "trigger_hurt")) != NULL)
	{
		for (i = 0; i < 3; i++)
			if (origin[i] + 16.0f < hurt->r.absmin[i] || origin[i] - 16.0f > hurt->r.absmax[i])
				break;
		if (i == 3)
			return qtrue;
	}
	return qfalse;
}

/* Walkable floor (as a player origin) at point's x/y near height z. */
static qboolean G_BotSoakFloor(const vec3_t point, float z, vec3_t out)
{
	vec3_t mins, maxs, start, end, feet;
	trace_t tr;

	G_BotSoakStandMins(mins, maxs);
	VectorSet(start, point[0], point[1], z + 20.0f);
	VectorSet(end, point[0], point[1], z - 48.0f);
	trap->Trace(&tr, start, mins, maxs, end, ENTITYNUM_NONE, MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
	if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f || tr.plane.normal[2] < 0.7f)
		return qfalse;
	VectorCopy(tr.endpos, out);
	VectorCopy(tr.endpos, feet);
	feet[2] -= 23.0f;
	return !(trap->PointContents(feet, ENTITYNUM_NONE) & (CONTENTS_LAVA | CONTENTS_SLIME | CONTENTS_NODROP)) &&
		!G_BotSoakHurtAt(out);
}

/* The whole segment can be run without jumping. from is updated to the floor at to. */
static qboolean G_BotSoakWalkable(vec3_t from, const vec3_t to)
{
	vec3_t mins, maxs, point, floor, prev, delta, a, b;
	trace_t tr;
	int i, steps;
	float length;

	VectorSubtract(to, from, delta);
	length = sqrtf(delta[0] * delta[0] + delta[1] * delta[1]);
	if (length < 1.0f || length > 768.0f)
		return qfalse;
	steps = (int)(length / 32.0f) + 1;
	G_BotSoakStandMins(mins, maxs);
	VectorCopy(from, prev);
	for (i = 1; i <= steps; i++)
	{
		VectorMA(from, (float)i / steps, delta, point);
		if (!G_BotSoakFloor(point, prev[2], floor) || fabsf(floor[2] - prev[2]) > 32.0f)
			return qfalse;
		VectorSet(a, prev[0], prev[1], prev[2] + 18.0f);
		VectorSet(b, floor[0], floor[1], floor[2] + 18.0f);
		trap->Trace(&tr, a, mins, maxs, b, ENTITYNUM_NONE, MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
		if (tr.startsolid || tr.fraction < 1.0f)
			return qfalse;
		VectorCopy(floor, prev);
	}
	if (fabsf(prev[2] - to[2]) > 48.0f)
		return qfalse;
	VectorCopy(prev, from);
	return qtrue;
}

/* A run-only path: a recorded strafe route's landings, or a chain of waypoints without jumps. */
static qboolean G_BotSoakBuildPath(void)
{
	vec3_t raw[BOTSOAK_PATH_POINTS], at;
	int i, count = 0;
	float length = 0.0f;

	if (Q_irand(0, 1))
		count = BotSFJ_SoakRoutePath(Q_irand(0, 32767), raw, BOTSOAK_PATH_POINTS);
	if (!count && gWPNum > 1)
	{
		const int dir = Q_irand(0, 1) ? 1 : -1;

		for (i = Q_irand(0, gWPNum - 1); i >= 0 && i < gWPNum && count < BOTSOAK_PATH_POINTS; i += dir)
		{
			const wpobject_t *wp = gWPArray[i];

			if (!wp || !wp->inuse || wp->forceJumpTo ||
				(wp->flags & (WPFLAG_JUMP | WPFLAG_DUCK | WPFLAG_WAITFORFUNC | WPFLAG_NOMOVEFUNC)))
				break;
			VectorCopy(wp->origin, raw[count]);
			count++;
		}
	}
	if (count < 2 || !G_BotSoakFloor(raw[0], raw[0][2], at))
		return qfalse;
	VectorCopy(at, soak.thr.path[0]);
	soak.thr.count = 1;
	for (i = 1; i < count && length < BOTSOAK_PATH_MAX; i++)
	{
		vec3_t delta;

		if (!G_BotSoakWalkable(at, raw[i]))
			break;
		VectorSubtract(at, soak.thr.path[soak.thr.count - 1], delta);
		length += sqrtf(delta[0] * delta[0] + delta[1] * delta[1]);
		VectorCopy(at, soak.thr.path[soak.thr.count]);
		soak.thr.count++;
	}
	return length >= BOTSOAK_PATH_MIN ? qtrue : qfalse;
}

static qboolean G_BotSoakThrowFit(int clientNum)
{
	return (G_BotSoakFit(clientNum) &&
		g_entities[clientNum].client->ps.fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_2 &&
		g_entities[clientNum].client->ps.fd.saberAnimLevel != SS_STAFF &&	/* alt attack kicks */
		!(g_entities[clientNum].client->saber[0].saberFlags & SFL_NOT_THROWABLE) &&
		!(g_forcePowerDisable.integer & (1 << FP_SABERTHROW))) ? qtrue : qfalse;
}

static float G_BotSoakClearDistance(const vec3_t origin, float yaw)
{
	vec3_t eye, end, angles, forward;
	trace_t tr;

	VectorCopy(origin, eye);
	eye[2] += DEFAULT_VIEWHEIGHT;
	VectorSet(angles, 0.0f, yaw, 0.0f);
	AngleVectors(angles, forward, NULL, NULL);
	VectorMA(eye, 4096.0f, forward, end);
	trap->Trace(&tr, eye, NULL, NULL, end, ENTITYNUM_NONE, MASK_SOLID, qfalse, 0, 0);
	return tr.fraction * 4096.0f;
}

/* Up to three long sight lines, at least 80 degrees apart. */
static void G_BotSoakFarPoints(const vec3_t origin)
{
	float clear[16];
	int i, pick, chosen[3];

	for (i = 0; i < 16; i++)
		clear[i] = G_BotSoakClearDistance(origin, i * 22.5f);
	for (pick = 0; pick < 3; pick++)
	{
		int best = -1, j;

		for (i = 0; i < 16; i++)
		{
			for (j = 0; j < pick; j++)
			{
				const int gap = abs(i - chosen[j]);

				if (gap < 4 || gap > 12)
					break;
			}
			if (j == pick && (best < 0 || clear[i] > clear[best]))
				best = i;
		}
		chosen[pick] = best < 0 ? (chosen[0] + pick * 5) % 16 : best;
		soak.thr.farYaw[pick] = chosen[pick] * 22.5f;
	}
}

static float G_BotSoakSegmentYaw(void)
{
	const int next = soak.thr.next < soak.thr.count ? soak.thr.next : soak.thr.count - 1;
	vec3_t delta;

	VectorSubtract(soak.thr.path[next], soak.thr.path[next - 1], delta);
	return vectoyaw(delta);
}

static float G_BotSoakToNext(const vec3_t origin, vec3_t delta)
{
	VectorSubtract(soak.thr.path[soak.thr.next], origin, delta);
	delta[2] = 0.0f;
	return VectorLength(delta);
}

static float G_BotSoakProgress(const vec3_t origin)
{
	vec3_t delta, segment;
	float remaining;

	if (soak.thr.next >= soak.thr.count)
		return soak.thr.done;
	VectorSubtract(soak.thr.path[soak.thr.next], soak.thr.path[soak.thr.next - 1], segment);
	segment[2] = 0.0f;
	remaining = VectorLength(segment) - G_BotSoakToNext(origin, delta);
	return soak.thr.done + (remaining > 0.0f ? remaining : 0.0f);
}

/* Head back, so a short path cannot cut the trial off before the saber has been tested. */
static void G_BotSoakReversePath(void)
{
	int i;

	for (i = 0; i < soak.thr.count / 2; i++)
	{
		vec3_t swap;

		VectorCopy(soak.thr.path[i], swap);
		VectorCopy(soak.thr.path[soak.thr.count - 1 - i], soak.thr.path[i]);
		VectorCopy(swap, soak.thr.path[soak.thr.count - 1 - i]);
	}
	soak.thr.next = 1;
}

static void G_BotSoakThrowStart(void)
{
	int i;

	soak.thr.retryTime = level.time + 1000;
	if (!G_BotSoakThrowFit(soak.thr.bot))
	{
		for (i = 1; i < level.maxclients && !G_BotSoakThrowFit((soak.thr.bot + i) % level.maxclients); i++)
			;
		if (i == level.maxclients)
			return;
		soak.thr.bot = (soak.thr.bot + i) % level.maxclients;
	}
	if (g_entities[soak.thr.bot].client->ps.saberInFlight || !G_BotSoakBuildPath() ||
		!G_BotSoakHumansAllow(soak.thr.path[0], BOTSOAK_THROW_CLEARANCE))
		return;
	soak.thr.next = 1;
	soak.thr.done = 0.0f;
	soak.thr.viewYaw = G_BotSoakSegmentYaw();
	G_BotSoakPlace(soak.thr.bot, soak.thr.path[0], soak.thr.viewYaw);
	soak.thr.state = BOTSOAK_SETTLE;
	soak.thr.stateTime = level.time;
	soak.thr.stillTime = 0;
}

static void G_BotSoakThrowLaunch(void)
{
	gentity_t *ent = &g_entities[soak.thr.bot];
	const float yaw = G_BotSoakSegmentYaw();
	const float width = G_BotSoakClearDistance(ent->client->ps.origin, yaw + 90.0f) +
		G_BotSoakClearDistance(ent->client->ps.origin, yaw - 90.0f);

	soak.thr.ctx = BotSoak_WidthBin(width);
	/* aim down whichever end of the line has more room */
	soak.thr.axisFlip = G_BotSoakClearDistance(ent->client->ps.origin, yaw + 180.0f) >
		G_BotSoakClearDistance(ent->client->ps.origin, yaw) ? 180.0f : 0.0f;
	soak.thr.option = Q_irand(0, 4) ? BotSoak_PickThrow(soak.throwStats[soak.thr.ctx], Q_flrand(0.0f, 1.0f)) :
		Q_irand(0, BOTSOAK_THROW_OPTIONS - 1);
	while (!BotSoak_ThrowOption(soak.thr.option, &soak.thr.params))
		soak.thr.option = Q_irand(0, BOTSOAK_THROW_OPTIONS - 1);
	G_BotSoakFarPoints(ent->client->ps.origin);
	ent->client->ps.fd.forcePower = ent->client->ps.fd.forcePowerMax;
	ent->client->ps.saberHolstered = 0;
	soak.thr.state = BOTSOAK_LAUNCH;
	soak.thr.stateTime = level.time;
}

/* Another player close to the saber or the bot may be what ended the throw. */
static qboolean G_BotSoakThrowDisturbed(void)
{
	const gentity_t *self = &g_entities[soak.thr.bot];
	const int saberNum = self->client->ps.saberEntityNum;
	int i;

	for (i = 0; i < level.maxclients; i++)
	{
		const gentity_t *ent = &g_entities[i];

		if (i != soak.thr.bot && ent->inuse && ent->client && ent->health > 0 &&
			ent->client->pers.connected == CON_CONNECTED &&
			ent->client->sess.sessionTeam != TEAM_SPECTATOR &&
			(Distance(ent->client->ps.origin, self->client->ps.origin) < 128.0f ||
			(saberNum > 0 && Distance(ent->client->ps.origin, g_entities[saberNum].r.currentOrigin) < 128.0f)))
			return qtrue;
	}
	return qfalse;
}

static void G_BotSoakThrowFinish(int aliveMs, qboolean completed, qboolean early)
{
	botSoakThrowStat_t *stat = &soak.throwStats[soak.thr.ctx][soak.thr.option];
	float progress = G_BotSoakProgress(g_entities[soak.thr.bot].client->ps.origin) - soak.thr.launchProgress;

	soak.thr.state = BOTSOAK_RECOVER;
	soak.thr.stateTime = level.time;
	if (G_BotSoakThrowDisturbed())
		return;
	if (progress < 0.0f)
		progress = 0.0f;
	stat->n++;
	stat->score += BotSoak_ThrowScore(aliveMs, completed, progress);
	stat->aliveMs += aliveMs;
	stat->progress += (int)progress;
	stat->early += early ? 1 : 0;
	soak.throwDirty[soak.thr.ctx][soak.thr.option] = qtrue;
	soak.thr.trials++;
	if (++soak.unflushed >= BOTSOAK_FLUSH_TRIALS)
		G_BotSoakFlush();
}

static void G_BotSoakThrowFrame(void)
{
	const gentity_t *ent;
	const playerState_t *ps;
	vec3_t delta;
	float progress;
	int elapsed;

	if (!(bot_soakprogram.integer & BOTSOAK_PROGRAM_THROW) ||
		(bot_soakprogram.integer & BOTSOAK_PROGRAM_FLIPKICK) || level.intermissiontime)
	{
		soak.thr.state = BOTSOAK_IDLE;
		return;
	}
	G_BotSoakLoad();
	if (!soak.db || (bot_soak_trials.integer > 0 && soak.thr.trials >= bot_soak_trials.integer))
	{
		soak.thr.state = BOTSOAK_IDLE;
		return;
	}
	if (soak.thr.state == BOTSOAK_IDLE)
	{
		if (level.time >= soak.thr.retryTime)
			G_BotSoakThrowStart();
		return;
	}
	ent = &g_entities[soak.thr.bot];
	if (!ent->inuse || !ent->client || !G_BotSoakIsBot(ent) ||
		!G_BotSoakHumansAllow(ent->client->ps.origin, BOTSOAK_THROW_CLEARANCE))
	{
		soak.thr.state = BOTSOAK_IDLE;
		return;
	}
	ps = &ent->client->ps;
	elapsed = level.time - soak.thr.stateTime;
	if (ent->health <= 0)
	{
		if (soak.thr.state == BOTSOAK_RUN)
			G_BotSoakThrowFinish(elapsed, qfalse, qtrue);
		soak.thr.state = BOTSOAK_IDLE;
		return;
	}
	if (bot_soak_observe.integer && level.time >= soak.statusTime)
	{
		soak.statusTime = level.time + BOTSOAK_STATUS_MS;
		trap->SendServerCommand(-1, va("print \"^5[soak]^7 throw lab: %d trials this map, %s is throwing\n\"",
			soak.thr.trials, ent->client->pers.netname));
	}

	switch (soak.thr.state)
	{
	case BOTSOAK_SETTLE:
		if (ps->groundEntityNum == ENTITYNUM_NONE || VectorLengthSquared(ps->velocity) > 100.0f ||
			ps->saberInFlight || ps->weaponTime > 0)
			soak.thr.stillTime = 0;
		else if (!soak.thr.stillTime)
			soak.thr.stillTime = level.time + BOTSOAK_SETTLE_MS;
		else if (level.time >= soak.thr.stillTime)
		{
			G_BotSoakThrowLaunch();
			break;
		}
		if (elapsed > BOTSOAK_SETTLE_TIMEOUT_MS)
			soak.thr.state = BOTSOAK_IDLE;
		break;
	case BOTSOAK_LAUNCH:
		if (ps->saberInFlight)
		{
			soak.thr.state = BOTSOAK_RUN;
			soak.thr.stateTime = level.time;
			soak.thr.launchProgress = soak.thr.bestProgress = G_BotSoakProgress(ps->origin);
			soak.thr.stuckTime = level.time + BOTSOAK_STUCK_MS;
			soak.thr.farTime = level.time + BOTSOAK_FAR_MS;
		}
		else if (elapsed > BOTSOAK_LAUNCH_MS)
		{	/* could not throw: give another bot a turn */
			soak.thr.bot = (soak.thr.bot + 1) % level.maxclients;
			soak.thr.state = BOTSOAK_IDLE;
		}
		break;
	case BOTSOAK_RUN:
		if (!ps->saberInFlight || ps->saberEntityNum <= 0 ||
			g_entities[ps->saberEntityNum].think == saberBackToOwner)
		{
			const qboolean completed = elapsed >= BOTSOAK_RUN_MS - 100 ? qtrue : qfalse;

			G_BotSoakThrowFinish(elapsed, completed, !completed);
			break;
		}
		while (soak.thr.next < soak.thr.count && G_BotSoakToNext(ps->origin, delta) < BOTSOAK_PATH_REACH)
		{
			VectorSubtract(soak.thr.path[soak.thr.next], soak.thr.path[soak.thr.next - 1], delta);
			soak.thr.done += sqrtf(delta[0] * delta[0] + delta[1] * delta[1]);
			soak.thr.next++;
		}
		if (soak.thr.next >= soak.thr.count)
			G_BotSoakReversePath();
		if (elapsed >= BOTSOAK_RUN_MS)
		{
			G_BotSoakThrowFinish(elapsed, qtrue, qfalse);
			break;
		}
		progress = G_BotSoakProgress(ps->origin);
		if (progress > soak.thr.bestProgress + 16.0f)
		{
			soak.thr.bestProgress = progress;
			soak.thr.stuckTime = level.time + BOTSOAK_STUCK_MS;
		}
		else if (level.time >= soak.thr.stuckTime)
		{
			G_BotSoakThrowFinish(elapsed, qfalse, qfalse);
			break;
		}
		if (level.time >= soak.thr.farTime)
		{
			soak.thr.farTime = level.time + BOTSOAK_FAR_MS;
			G_BotSoakFarPoints(ps->origin);
		}
		break;
	case BOTSOAK_RECOVER:
		if (!ps->saberInFlight || elapsed > BOTSOAK_RECOVER_MS)
			soak.thr.state = BOTSOAK_IDLE;
		break;
	default:
		break;
	}
}

void G_BotSoakFrame(void)
{
	G_BotSoakKickFrame();
	G_BotSoakThrowFrame();
	if (soak.unflushed && soak.state == BOTSOAK_IDLE && soak.thr.state == BOTSOAK_IDLE &&
		level.time >= soak.flushRetryTime)
		G_BotSoakFlush();
}

static void G_BotSoakThrowCommand(usercmd_t *cmd, int time)
{
	const playerState_t *self = &g_entities[soak.thr.bot].client->ps;
	const int speed = soak.thr.params.walk ? 64 : 127;
	int dt = time - soak.thr.commandTime, forward, right;
	float desired;
	vec3_t delta, ahead, floor;

	soak.thr.commandTime = time;
	if (dt < 0 || dt > 100)
		dt = 0;
	if ((soak.thr.state == BOTSOAK_LAUNCH || soak.thr.state == BOTSOAK_RUN) && soak.thr.next < soak.thr.count)
	{
		desired = BotSoak_ThrowAimYaw(&soak.thr.params,
			soak.thr.state == BOTSOAK_RUN ? level.time - soak.thr.stateTime : 0,
			G_BotSoakSegmentYaw() + soak.thr.axisFlip, soak.thr.farYaw);
		soak.thr.viewYaw = BotSoak_TurnToward(soak.thr.viewYaw, desired, soak.thr.params.turnRate * dt * 0.001f);
		cmd->buttons |= BUTTON_ALT_ATTACK;
		if (G_BotSoakToNext(self->origin, delta) > 1.0f)
		{
			VectorNormalize(delta);
			VectorMA(self->origin, 40.0f, delta, ahead);
			/* never step off the checked path */
			if (G_BotSoakFloor(ahead, self->origin[2], floor))
			{
				BotSoak_GoalMove(vectoyaw(delta), soak.thr.viewYaw, speed, &forward, &right);
				cmd->forwardmove = forward;
				cmd->rightmove = right;
				if (soak.thr.params.walk)
					cmd->buttons |= BUTTON_WALKING;
			}
		}
	}
	cmd->angles[YAW] = ANGLE2SHORT(soak.thr.viewYaw) - self->delta_angles[YAW];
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

	cmd->serverTime = time;
	cmd->buttons = 0;
	cmd->generic_cmd = 0;
	cmd->forwardmove = cmd->rightmove = cmd->upmove = 0;
	cmd->weapon = WP_SABER;
	/* live delta_angles: the bot AI's copy is stale right after a reset */
	cmd->angles[PITCH] = -self->delta_angles[PITCH];
	cmd->angles[ROLL] = -self->delta_angles[ROLL];
	if (!G_BotSoakOwnsKick(clientNum))
	{
		G_BotSoakThrowCommand(cmd, time);
		return qtrue;
	}
	other = &g_entities[soak.bot[!slot]].client->ps;
	VectorSubtract(other->origin, self->origin, toOther);
	cmd->angles[YAW] = ANGLE2SHORT(vectoyaw(toOther)) - self->delta_angles[YAW];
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
	static const char *pattern[BOTSOAK_THROW_PATTERNS] = { "hold", "flip", "sweep", "triangle", "circle" };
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

	file = 0;
	trap->FS_Open("botsoak_throw.csv", &file, FS_WRITE);
	if (!file)
	{
		trap->Print("exportSoak: could not write botsoak_throw.csv\n");
		return;
	}
	line = "width_bin,pattern,hold_ms,offset_deg,turn_dps,gait,n,mean_score,mean_alive_ms,mean_progress,early_returns\n";
	trap->FS_Write(line, strlen(line), file);
	rows = 0;
	for (bin = 0; bin < BOTSOAK_THROW_WIDTHS; bin++)
	{
		for (option = 0; option < BOTSOAK_THROW_OPTIONS; option++)
		{
			const botSoakThrowStat_t *stat = &soak.throwStats[bin][option];
			botSoakThrow_t t;

			if (!stat->n || !BotSoak_ThrowOption(option, &t))
				continue;
			line = va("%d,%s,%d,%.0f,%.0f,%s,%d,%.3f,%d,%d,%d\n", bin, pattern[t.pattern], t.holdMs,
				t.offset, t.turnRate, t.walk ? "walk" : "run", stat->n, stat->score / stat->n,
				stat->aliveMs / stat->n, stat->progress / stat->n, stat->early);
			trap->FS_Write(line, strlen(line), file);
			rows++;
		}
	}
	trap->FS_Close(file);
	trap->Print("exportSoak: %d rows written to botsoak_throw.csv\n", rows);
}
