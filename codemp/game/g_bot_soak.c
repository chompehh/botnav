/*
Unattended soak labs (bot_soakprogram).

1, route entry: the route soak in ai_main.c also tries recorded routes from around their start.
2, line of sight: passively records where duellers and bot targets drop out of sight.
4, throw isolation: one bot walks or runs a recorded route or waypoint chain while sustaining a
saber throw, varying how it moves its view; saber survival and travel are learned. Runs when the
arena labs are off.
8, flipkick: two bots are reset on a marked flat arena, each runs one scripted footing/kick option
and the damage result is learned.
16, saber: on the same arenas one bot swings, varying footing, aim and wiggle, and the other tries
a learned reply.

Every lab bot is put in a private duel (a thrower duels itself), so other players pass through it
and cannot hurt it. Those duels are never tracked or rated. Any number of arena pairs and throwers
run side by side; other bots stay free, e.g. for the route soak. When a player joins, running
pairs get full health and finish their duel as a normal fight.

All learn into botsoak.db.
*/

#include "g_local.h"
#include "w_saber.h"
#include "botlib/botlib.h"
#include "ai_main.h"
#include "ai_combat_tuning.h"
#include "g_bot_soak.h"
#include "sqlite3.h"
#include "g_bot_soak_sql.h"
#include <errno.h>
#include <stdlib.h>

#define BOTSOAK_SCHEMA				1
#define BOTSOAK_ARENA_RADIUS		256.0f
#define BOTSOAK_SETTLE_MS			400
#define BOTSOAK_SETTLE_TIMEOUT_MS	5000
#define BOTSOAK_FLUSH_TRIALS		50
#define BOTSOAK_MAX_ARENAS			8
#define BOTSOAK_MAX_PAIRS			8
#define BOTSOAK_MAX_THROWERS		4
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
#define BOTSOAK_CORNER_SIGHT		768.0f	/* how far ahead a turn is planned for */
#define BOTSOAK_CORNER_HOME			128.0f	/* the blade is safe to redirect this close */
#define BOTSOAK_CORNER_STOP			96.0f	/* wait here for a late blade */
#define BOTSOAK_CORNER_WAIT_MS		600
#define BOTSOAK_CORNER_CLEAR_MS		700		/* still out this long after the turn is a success */
#define BOTSOAK_SABER_HEALTH		500		/* a trial never kills */
#define BOTSOAK_LOS_SAMPLE_MS		100
#define BOTSOAK_LOS_SEEN_MS			500		/* sight shorter than this is noise */
#define BOTSOAK_LOS_REGAIN_MS		5000	/* hidden longer than this is an escape */
#define BOTSOAK_LOS_RANGE			2048.0f
#define BOTSOAK_ARENA_LABS			(BOTSOAK_PROGRAM_FLIPKICK | BOTSOAK_PROGRAM_SABER)
#define BOTSOAK_MATCH_QUEUE			128

extern void saberBackToOwner(gentity_t *saberent);
extern bot_state_t *botstates[MAX_CLIENTS];
extern qboolean BG_InKnockDown(int anim);
extern qboolean PM_SaberInStart(int move);
extern qboolean WP_SaberStyleValidForSaber(saberInfo_t *saber1, saberInfo_t *saber2,
	int saberHolstered, int saberAnimLevel);

typedef enum {
	BOTSOAK_IDLE,
	BOTSOAK_SETTLE,
	BOTSOAK_RUN,
	BOTSOAK_LAUNCH,
	BOTSOAK_RECOVER,
	BOTSOAK_FIGHT		/* a player joined: the pair finishes its duel unscripted */
} botSoakState_t;

typedef struct {
	int samples, requested, observed, blocked;
} botSoakStepTrace_t;

typedef struct {
	sqlite3_int64 runId;
	int time, saber, controlled, bin, ctx, attacker;
	int option[2], style[2], damage[2];
	float distance;
	int fps, flipKick, duelFlipKick, saberDuelDamage, settingsChanged;
	int bot[2], gametype;
	int recipe[2], requestedSwing[2], requestedKick[2], observedSwing[2], observedFlip[2];
	int tossOption[2], tossLaunched[2], tossBypassed[2], tossBlocked[2];
	float tossRange[2], tossLaunchPitch[2];
	int tossDirect[2], tossExposure[2];
	botSoakFirstHit_t firstHit;
	botSoakStepTrace_t steps[2][BOTSOAK_CHAIN_MAX];
	vec3_t arena;
	char flipScale[32], saberScale[32];
} botSoakMatch_t;

typedef enum {
	BOTSOAK_CORNER_NONE,
	BOTSOAK_CORNER_APPROACH,
	BOTSOAK_CORNER_PULL,	/* blade coming back to the body */
	BOTSOAK_CORNER_CLEAR	/* redirected down the new line */
} botSoakCornerState_t;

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
	botSoakCornerState_t cornerState;
	vec3_t corner;
	int cornerKey[4];	/* position cell and in/out octants */
	int cornerOption;
	int cornerPassed;	/* when the body reached it */
	int cornerWait;		/* halting for the blade until then */
	float viewYaw;
	int ctx;
	int option;
	botSoakThrow_t params;
} botSoakThrowRun_t;

typedef struct {
	botSoakState_t state;
	int bot[2];
	int option[2];
	int frame[2];
	int lastPulseTime[2];
	qboolean pullFired[2];
	int recovery[2];		/* how each slot gets up if it is knocked down */
	int recoveryCtx[2];
	qboolean downed[2];		/* was knocked down during this trial */
	qboolean recoveryFired[2];
	int recipe[2], lastMove[2];
	int saberCycle[2], saberCycleObserved[2];
	botSoakChainClock_t chainClock[2];
	qboolean lastSwingInput[2], lastKickInput[2], lastFlip[2];
	qboolean lastSaberFlight[2];
	int tossOption[2], tossLastMs[2], tossLastTime[2], tossBypassTime[2], tossFlipStart[2];
	float tossPitch[2];
	vec3_t tossAxis[2];
	qboolean tossArmed[2], tossCurrentLaunched[2];
	qboolean tossDirect[2];
	int bin;
	float distance;
	vec3_t arena;
	int stateTime;
	int stillTime;
	int settleFailures, settleRetryUntil;
	qboolean saberMode;
	int attacker;		/* slot */
	int swing;
	int side;
	int saberCtx;
	int saberOption;
	int attack;			/* attacker footing/aim code */
	botSoakSaber_t reply;
	botSoakMatch_t match;
} botSoakPair_t;

typedef struct {
	int target;			/* opponent number + 1 */
	int seenSince;
	int hiddenSince;
	vec3_t seenOrigin;	/* the opponent's last visible position */
	float seenYaw;		/* and the way they were heading */
} botSoakSight_t;

typedef struct {
	botSoakStat_t saberStats[BOTSOAK_SABER_OPTIONS];
	qboolean saberDirty[BOTSOAK_SABER_OPTIONS];
	botSoakStat_t attackStats[BOTSOAK_ATTACKS];
	qboolean attackDirty[BOTSOAK_ATTACKS];
} botSoakSaberContext_t;

typedef struct {
	botSoakStat_t result;
	int launched, bypassed, blocked;
} botSoakTossStat_t;

static struct {
	sqlite3 *db;
	qboolean loaded;
	int arenaCount;
	vec3_t arenas[BOTSOAK_MAX_ARENAS];	/* player origin standing at each centre */
	botSoakStat_t stats[BOTSOAK_DIST_BINS][BOTSOAK_OPTIONS];
	qboolean dirty[BOTSOAK_DIST_BINS][BOTSOAK_OPTIONS];
	botSoakChain_t chains[BOTSOAK_CHAIN_SLOTS];	/* reaction chains tried so far */
	unsigned char chainDirty[BOTSOAK_CHAIN_SLOTS];
	botSoakStat_t recoverStats[BOTSOAK_RECOVERY_CTX][BOTSOAK_RECOVERIES];
	qboolean recoverDirty[BOTSOAK_RECOVERY_CTX][BOTSOAK_RECOVERIES];

	botSoakPair_t pairs[BOTSOAK_MAX_PAIRS];
	int partner[MAX_CLIENTS];	/* opponent + 1 while a soak duel is on; a thrower has itself */
	int flushRetryTime;
	qboolean warnedFlipkick;
	int kickTrials;
	int saberTrials;
	int throwTrials;
	int arenaPlacements;
	int arenaStarts;
	int arenaRejected;
	int settleTimeouts;
	int settleAirborne;
	int settleMoving;
	int settleHand;
	int settleLegs;
	int observedThreeSwings;
	int observedBothThreeSwings;
	int observedThirdStep;
	qboolean nextSaber;
	int unflushed;
	int statusTime;
	sqlite3_int64 runId;
	int matchCount;
	qboolean matchQueueWarned;
	botSoakMatch_t matches[BOTSOAK_MATCH_QUEUE];
	botSoakThrowStat_t throwStats[BOTSOAK_THROW_WIDTHS][BOTSOAK_THROW_OPTIONS];
	qboolean throwDirty[BOTSOAK_THROW_WIDTHS][BOTSOAK_THROW_OPTIONS];
	botSoakThrowRun_t throwers[BOTSOAK_MAX_THROWERS];
	botSoakThrowRun_t thr;	/* working copy of the thrower being processed */
	botSoakSaberContext_t *saberContexts[BOTSOAK_SABER_CTX];
	botSoakTossStat_t tossStats[BOTSOAK_DIST_BINS][BOTSOAK_TOSS_OPTIONS];
	qboolean tossDirty[BOTSOAK_DIST_BINS][BOTSOAK_TOSS_OPTIONS];
	botSoakSight_t sight[MAX_CLIENTS];
	int sightTime;
} soak;

static botSoakSaberContext_t *G_BotSoakSaberContext(int ctx)
{
	if (!soak.saberContexts[ctx])
	{
		soak.saberContexts[ctx] = calloc(1, sizeof(*soak.saberContexts[ctx]));
		if (!soak.saberContexts[ctx])
			trap->Error(ERR_DROP, "botsoak: failed to allocate saber context %d\n", ctx);
	}
	return soak.saberContexts[ctx];
}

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
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS arenas(map TEXT, x REAL, y REAL, z REAL, PRIMARY KEY(map, x, y, z))");
	/* the single mark of older files becomes the first of many */
	if (G_BotSoakExec("INSERT OR IGNORE INTO arenas SELECT map, x, y, z FROM arena"))
		G_BotSoakExec("DELETE FROM arena");
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS attack(ctx INTEGER, code INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, code))");
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS flipkick(dist_bin INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(dist_bin, option))");
	/* flipkick_chain codes are base 7; the knockdown steps made them base 11, so they live in flipkick_chain2 */
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS flipkick_chain(dist_bin INTEGER, code INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(dist_bin, code))");
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS flipkick_chain2(dist_bin INTEGER, code INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(dist_bin, code))");
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS flipkick_recovery(ctx INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, option))");
	if (!G_BotSoakExec("CREATE TABLE IF NOT EXISTS flipkick_v2(dist_bin INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(dist_bin, option))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS flipkick_chain_v2(dist_bin INTEGER, code INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(dist_bin, code))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS flipkick_recovery_v2(ctx INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, option))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS saber_v2(ctx INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, option))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS attack_v2(ctx INTEGER, code INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, code))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS tosskick_v2(dist_bin INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, launched INTEGER, bypassed INTEGER, "
		"blocked INTEGER, PRIMARY KEY(dist_bin, option))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS flipkick_v3(dist_bin INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(dist_bin, option))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS flipkick_chain_v3(dist_bin INTEGER, code INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(dist_bin, code))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS flipkick_recovery_v3(ctx INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, option))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS saber_v3(ctx INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, option))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS attack_v3(ctx INTEGER, code INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, code))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS tosskick_v3(dist_bin INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, launched INTEGER, bypassed INTEGER, "
		"blocked INTEGER, PRIMARY KEY(dist_bin, option))"))
	{
		sqlite3_close(soak.db);
		soak.db = NULL;
		return qfalse;
	}
	if (!G_BotSoakExec("CREATE TABLE IF NOT EXISTS " BOTSOAK_KICK_TABLE "(dist_bin INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(dist_bin, option))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS " BOTSOAK_CHAIN_TABLE "(dist_bin INTEGER, code INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(dist_bin, code))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS " BOTSOAK_RECOVERY_TABLE "(ctx INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, option))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS tosskick_v4(dist_bin INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, launched INTEGER, bypassed INTEGER, "
		"blocked INTEGER, PRIMARY KEY(dist_bin, option))"))
	{
		sqlite3_close(soak.db);
		soak.db = NULL;
		return qfalse;
	}
	/* throwiso2: the new offsets and pitch steps renumber the options of the older throwiso */
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS throwiso2(width_bin INTEGER, option INTEGER, n INTEGER, "
		"score REAL, alive_ms INTEGER, progress INTEGER, early INTEGER, PRIMARY KEY(width_bin, option))");
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS throwcorner(map TEXT, cx INTEGER, cy INTEGER, cz INTEGER, "
		"dir INTEGER, option INTEGER, n INTEGER, ok INTEGER, PRIMARY KEY(map, cx, cy, cz, dir, option))");
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS saber(ctx INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, option))");
	if (!G_BotSoakExec("CREATE TABLE IF NOT EXISTS " BOTSOAK_SABER_TABLE "(ctx INTEGER, option INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, option))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS " BOTSOAK_ATTACK_TABLE "(ctx INTEGER, code INTEGER, n INTEGER, "
		"wins INTEGER, losses INTEGER, dealt INTEGER, taken INTEGER, PRIMARY KEY(ctx, code))"))
	{
		sqlite3_close(soak.db);
		soak.db = NULL;
		return qfalse;
	}
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS route_entry(map TEXT, sx INTEGER, sy INTEGER, sz INTEGER, "
		"nx INTEGER, ny INTEGER, option INTEGER, n INTEGER, ok INTEGER, ms INTEGER, nodes INTEGER, "
		"PRIMARY KEY(map, sx, sy, sz, nx, ny, option))");
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS route_entry_fail(map TEXT, sx INTEGER, sy INTEGER, sz INTEGER, "
		"nx INTEGER, ny INTEGER, option INTEGER, reason INTEGER, n INTEGER, "
		"PRIMARY KEY(map, sx, sy, sz, nx, ny, option, reason))");
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS route_landing(map TEXT, sx INTEGER, sy INTEGER, sz INTEGER, "
		"hop INTEGER, ctx INTEGER, n INTEGER, misses INTEGER, forward REAL, lateral REAL, vertical REAL, "
		"speed REAL, heading REAL, PRIMARY KEY(map, sx, sy, sz, hop, ctx))");
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS route_variant(map TEXT, sx INTEGER, sy INTEGER, sz INTEGER, "
		"hop INTEGER, ctx INTEGER, option INTEGER, n INTEGER, ok INTEGER, "
		"PRIMARY KEY(map, sx, sy, sz, hop, ctx, option))");
	G_BotSoakExec("CREATE TABLE IF NOT EXISTS los(map TEXT, cx INTEGER, cy INTEGER, cz INTEGER, "
		"octant INTEGER, n INTEGER, regained INTEGER, regain_ms INTEGER, PRIMARY KEY(map, cx, cy, cz, octant))");
	if (!G_BotSoakExec("CREATE TABLE IF NOT EXISTS matchup_run("
		"id INTEGER PRIMARY KEY, map TEXT NOT NULL, started_utc TEXT NOT NULL)") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS matchup_provenance("
		"run_id INTEGER PRIMARY KEY, build TEXT NOT NULL, compiled TEXT NOT NULL, "
		"chain_base INTEGER NOT NULL, saber_context INTEGER NOT NULL, cohort TEXT NOT NULL)") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS arena_settle_timeout("
		"run_id INTEGER NOT NULL, time_ms INTEGER, saber INTEGER, bot0 INTEGER, bot1 INTEGER, "
		"blockers0 INTEGER, blockers1 INTEGER, speed_sq0 REAL, speed_sq1 REAL, legs0 INTEGER, legs1 INTEGER)") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS route_connector("
		"run_id INTEGER NOT NULL, time_ms INTEGER, from_id INTEGER, from_at INTEGER, "
		"to_id INTEGER, to_at INTEGER, success INTEGER, soak_active INTEGER)") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS arena_event("
		"run_id INTEGER NOT NULL,time_ms INTEGER,pair_id INTEGER,state INTEGER,event TEXT,detail INTEGER,"
		"bot0 INTEGER,bot1 INTEGER,saber INTEGER,trial_time INTEGER)") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS soak_placement("
		"run_id INTEGER NOT NULL,time_ms INTEGER,client INTEGER,lab INTEGER,detail INTEGER,"
		"x REAL,y REAL,z REAL)") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS matchup_step("
		"run_id INTEGER,time_ms INTEGER,bot0 INTEGER,bot1 INTEGER,slot INTEGER,step INTEGER,token INTEGER,"
		"samples INTEGER,requested INTEGER,observed INTEGER,blocked INTEGER,"
		"PRIMARY KEY(run_id,time_ms,bot0,bot1,slot,step))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS matchup_first_hit("
		"run_id INTEGER,time_ms INTEGER,bot0 INTEGER,bot1 INTEGER,target_slot INTEGER,"
		"elapsed INTEGER,damage INTEGER,mod INTEGER,PRIMARY KEY(run_id,time_ms,bot0,bot1))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS matchup_toss_setup("
		"run_id INTEGER,time_ms INTEGER,bot0 INTEGER,bot1 INTEGER,"
		"range0 REAL,pitch0 REAL,direct0 INTEGER,exposure0 INTEGER,"
		"range1 REAL,pitch1 REAL,direct1 INTEGER,exposure1 INTEGER,"
		"PRIMARY KEY(run_id,time_ms,bot0,bot1))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS matchup_actions("
		"run_id INTEGER, time_ms INTEGER, bot0 INTEGER, bot1 INTEGER, recipe0 INTEGER, recipe1 INTEGER, "
		"requested_swing0 INTEGER, requested_swing1 INTEGER, requested_kick0 INTEGER, requested_kick1 INTEGER, "
		"observed_swing0 INTEGER, observed_swing1 INTEGER, observed_flip0 INTEGER, observed_flip1 INTEGER, "
		"toss_option0 INTEGER,toss_option1 INTEGER,toss_launched0 INTEGER,toss_launched1 INTEGER,"
		"toss_bypassed0 INTEGER,toss_bypassed1 INTEGER,toss_blocked0 INTEGER,toss_blocked1 INTEGER, "
		"PRIMARY KEY(run_id,time_ms,bot0,bot1))") ||
		!G_BotSoakExec("CREATE TABLE IF NOT EXISTS matchup("
		"run_id INTEGER NOT NULL, time_ms INTEGER, saber INTEGER, controlled INTEGER, "
		"bin INTEGER, distance REAL, ctx INTEGER, attacker INTEGER, option0 INTEGER, option1 INTEGER, "
		"style0 INTEGER, style1 INTEGER, damage0 INTEGER, damage1 INTEGER, fps INTEGER, "
		"flipkick INTEGER, duel_flipkick INTEGER, flip_scale TEXT, saber_scale TEXT, "
		"saber_duel_damage INTEGER, settings_changed INTEGER, bot0 INTEGER, bot1 INTEGER, "
		"arena_x REAL, arena_y REAL, arena_z REAL, gametype INTEGER)"))
	{
		sqlite3_close(soak.db);
		soak.db = NULL;
		return qfalse;
	}
	G_BotSoakExec(va("PRAGMA user_version=%d", BOTSOAK_SCHEMA));
	return qtrue;
}

static void G_BotSoakLoad(void)
{
	sqlite3_stmt *stmt = NULL;
	char map[MAX_QPATH];
	int rc;

	if (soak.loaded)
		return;
	soak.loaded = qtrue;
	if (!G_BotSoakOpen())
		return;
	rc = sqlite3_prepare_v2(soak.db, "SELECT dist_bin, option, n, wins, losses, dealt, taken FROM " BOTSOAK_KICK_TABLE,
		-1, &stmt, NULL);
	if (rc != SQLITE_OK)
		goto load_failed;
	{
		while ((rc = sqlite3_step(stmt)) == SQLITE_ROW)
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
		if (rc != SQLITE_DONE)
			goto load_failed;
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	rc = sqlite3_prepare_v2(soak.db, "SELECT dist_bin, code, n, wins, losses, dealt, taken FROM " BOTSOAK_CHAIN_TABLE,
		-1, &stmt, NULL);
	if (rc != SQLITE_OK)
		goto load_failed;
	{
		while ((rc = sqlite3_step(stmt)) == SQLITE_ROW)
		{
			const int bin = sqlite3_column_int(stmt, 0);
			botSoakChain_t *chain;

			if (bin < 0 || bin >= BOTSOAK_DIST_BINS ||
				!(chain = BotSoak_ChainFind(soak.chains, bin, sqlite3_column_int(stmt, 1), 1)))
				continue;
			chain->stat.n = sqlite3_column_int(stmt, 2);
			chain->stat.wins = sqlite3_column_int(stmt, 3);
			chain->stat.losses = sqlite3_column_int(stmt, 4);
			chain->stat.dealt = sqlite3_column_int(stmt, 5);
			chain->stat.taken = sqlite3_column_int(stmt, 6);
		}
		if (rc != SQLITE_DONE)
			goto load_failed;
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	rc = sqlite3_prepare_v2(soak.db, "SELECT ctx, option, n, wins, losses, dealt, taken FROM " BOTSOAK_RECOVERY_TABLE,
		-1, &stmt, NULL);
	if (rc != SQLITE_OK)
		goto load_failed;
	{
		while ((rc = sqlite3_step(stmt)) == SQLITE_ROW)
		{
			const int ctx = sqlite3_column_int(stmt, 0);
			const int option = sqlite3_column_int(stmt, 1);
			botSoakStat_t *stat;

			if (ctx < 0 || ctx >= BOTSOAK_RECOVERY_CTX || option < 0 || option >= BOTSOAK_RECOVERIES)
				continue;
			stat = &soak.recoverStats[ctx][option];
			stat->n = sqlite3_column_int(stmt, 2);
			stat->wins = sqlite3_column_int(stmt, 3);
			stat->losses = sqlite3_column_int(stmt, 4);
			stat->dealt = sqlite3_column_int(stmt, 5);
			stat->taken = sqlite3_column_int(stmt, 6);
		}
		if (rc != SQLITE_DONE)
			goto load_failed;
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	rc = sqlite3_prepare_v2(soak.db,
		"SELECT dist_bin,option,n,wins,losses,dealt,taken,launched,bypassed,blocked FROM tosskick_v4",
		-1, &stmt, NULL);
	if (rc != SQLITE_OK)
		goto load_failed;
	while ((rc = sqlite3_step(stmt)) == SQLITE_ROW)
	{
		const int bin = sqlite3_column_int(stmt, 0), option = sqlite3_column_int(stmt, 1);
		botSoakTossStat_t *stat;

		if (bin < 0 || bin >= BOTSOAK_DIST_BINS || option < 0 || option >= BOTSOAK_TOSS_OPTIONS)
			continue;
		stat = &soak.tossStats[bin][option];
		stat->result.n = sqlite3_column_int(stmt, 2);
		stat->result.wins = sqlite3_column_int(stmt, 3);
		stat->result.losses = sqlite3_column_int(stmt, 4);
		stat->result.dealt = sqlite3_column_int(stmt, 5);
		stat->result.taken = sqlite3_column_int(stmt, 6);
		stat->launched = sqlite3_column_int(stmt, 7);
		stat->bypassed = sqlite3_column_int(stmt, 8);
		stat->blocked = sqlite3_column_int(stmt, 9);
	}
	if (rc != SQLITE_DONE)
		goto load_failed;
	sqlite3_finalize(stmt);
	stmt = NULL;
	if (sqlite3_prepare_v2(soak.db, "SELECT width_bin, option, n, score, alive_ms, progress, early FROM throwiso2",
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
	rc = sqlite3_prepare_v2(soak.db, "SELECT ctx, option, n, wins, losses, dealt, taken FROM " BOTSOAK_SABER_TABLE,
		-1, &stmt, NULL);
	if (rc != SQLITE_OK)
		goto load_failed;
	{
		while ((rc = sqlite3_step(stmt)) == SQLITE_ROW)
		{
			const int ctx = sqlite3_column_int(stmt, 0);
			const int option = sqlite3_column_int(stmt, 1);
			botSoakStat_t *stat;

			if (ctx < 0 || ctx >= BOTSOAK_SABER_CTX || option < 0 || option >= BOTSOAK_SABER_OPTIONS)
				continue;
			stat = &G_BotSoakSaberContext(ctx)->saberStats[option];
			stat->n = sqlite3_column_int(stmt, 2);
			stat->wins = sqlite3_column_int(stmt, 3);
			stat->losses = sqlite3_column_int(stmt, 4);
			stat->dealt = sqlite3_column_int(stmt, 5);
			stat->taken = sqlite3_column_int(stmt, 6);
		}
		if (rc != SQLITE_DONE)
			goto load_failed;
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	rc = sqlite3_prepare_v2(soak.db, "SELECT ctx, code, n, wins, losses, dealt, taken FROM " BOTSOAK_ATTACK_TABLE,
		-1, &stmt, NULL);
	if (rc != SQLITE_OK)
		goto load_failed;
	{
		while ((rc = sqlite3_step(stmt)) == SQLITE_ROW)
		{
			const int ctx = sqlite3_column_int(stmt, 0);
			const int code = sqlite3_column_int(stmt, 1);
			botSoakStat_t *stat;

			if (ctx < 0 || ctx >= BOTSOAK_SABER_CTX || code < 0 || code >= BOTSOAK_ATTACKS)
				continue;
			stat = &G_BotSoakSaberContext(ctx)->attackStats[code];
			stat->n = sqlite3_column_int(stmt, 2);
			stat->wins = sqlite3_column_int(stmt, 3);
			stat->losses = sqlite3_column_int(stmt, 4);
			stat->dealt = sqlite3_column_int(stmt, 5);
			stat->taken = sqlite3_column_int(stmt, 6);
		}
		if (rc != SQLITE_DONE)
			goto load_failed;
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	if (sqlite3_prepare_v2(soak.db, "INSERT INTO matchup_run(map, started_utc) VALUES (?, datetime('now'))",
		-1, &stmt, NULL) != SQLITE_OK ||
		sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT) != SQLITE_OK ||
		sqlite3_step(stmt) != SQLITE_DONE)
	{
		trap->Print("botsoak: could not start matchup recording: %s\n", sqlite3_errmsg(soak.db));
		sqlite3_finalize(stmt);
		sqlite3_close(soak.db);
		soak.db = NULL;
		return;
	}
	soak.runId = sqlite3_last_insert_rowid(soak.db);
	sqlite3_finalize(stmt);
	stmt = NULL;
	if (BotSoak_RecordProvenanceSql(soak.db, soak.runId, GIT_HASH, __DATE__ " " __TIME__,
		BOTSOAK_CHAIN_TOKENS, 2, "arena-v4-unverified") != SQLITE_OK)
	{
		trap->Print("botsoak: could not record matchup provenance: %s\n", sqlite3_errmsg(soak.db));
		sqlite3_close(soak.db);
		soak.db = NULL;
		return;
	}
	if (sqlite3_prepare_v2(soak.db, "SELECT x, y, z FROM arenas WHERE map = ? ORDER BY rowid",
		-1, &stmt, NULL) == SQLITE_OK)
	{
		int i;

		sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
		while (soak.arenaCount < BOTSOAK_MAX_ARENAS && sqlite3_step(stmt) == SQLITE_ROW)
		{
			for (i = 0; i < 3; i++)
				soak.arenas[soak.arenaCount][i] = (float)sqlite3_column_double(stmt, i);
			soak.arenaCount++;
		}
	}
	sqlite3_finalize(stmt);
	return;

load_failed:
	trap->Print("botsoak: failed to load arena cohort: %s\n", sqlite3_errmsg(soak.db));
	sqlite3_finalize(stmt);
	sqlite3_close(soak.db);
	soak.db = NULL;
}

static void G_BotSoakFlush(void)
{
	sqlite3_stmt *stmt = NULL;
	sqlite3_stmt *actions = NULL;
	sqlite3_stmt *steps = NULL;
	sqlite3_stmt *firstHit = NULL;
	sqlite3_stmt *tossSetup = NULL;
	int bin, option;

	soak.flushRetryTime = level.time + 5000;
	if (!soak.db || !G_BotSoakExec("BEGIN IMMEDIATE"))
		return;
	if (sqlite3_prepare_v2(soak.db, "INSERT OR REPLACE INTO " BOTSOAK_KICK_TABLE " VALUES (?, ?, ?, ?, ?, ?, ?)",
		-1, &stmt, NULL) != SQLITE_OK)
		goto failed;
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
			if (sqlite3_step(stmt) != SQLITE_DONE)
				goto failed;
			sqlite3_reset(stmt);
		}
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	if (sqlite3_prepare_v2(soak.db, "INSERT OR REPLACE INTO " BOTSOAK_CHAIN_TABLE " VALUES (?, ?, ?, ?, ?, ?, ?)",
		-1, &stmt, NULL) != SQLITE_OK)
		goto failed;
	for (option = 0; option < BOTSOAK_CHAIN_SLOTS; option++)
	{
		const botSoakChain_t *chain = &soak.chains[option];

		if (!soak.chainDirty[option])
			continue;
		sqlite3_bind_int(stmt, 1, chain->bin);
		sqlite3_bind_int(stmt, 2, chain->code);
		sqlite3_bind_int(stmt, 3, chain->stat.n);
		sqlite3_bind_int(stmt, 4, chain->stat.wins);
		sqlite3_bind_int(stmt, 5, chain->stat.losses);
		sqlite3_bind_int(stmt, 6, chain->stat.dealt);
		sqlite3_bind_int(stmt, 7, chain->stat.taken);
		if (sqlite3_step(stmt) != SQLITE_DONE)
			goto failed;
		sqlite3_reset(stmt);
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	if (sqlite3_prepare_v2(soak.db, "INSERT OR REPLACE INTO " BOTSOAK_RECOVERY_TABLE " VALUES (?, ?, ?, ?, ?, ?, ?)",
		-1, &stmt, NULL) != SQLITE_OK)
		goto failed;
	for (bin = 0; bin < BOTSOAK_RECOVERY_CTX; bin++)
	{
		for (option = 0; option < BOTSOAK_RECOVERIES; option++)
		{
			const botSoakStat_t *stat = &soak.recoverStats[bin][option];

			if (!soak.recoverDirty[bin][option])
				continue;
			sqlite3_bind_int(stmt, 1, bin);
			sqlite3_bind_int(stmt, 2, option);
			sqlite3_bind_int(stmt, 3, stat->n);
			sqlite3_bind_int(stmt, 4, stat->wins);
			sqlite3_bind_int(stmt, 5, stat->losses);
			sqlite3_bind_int(stmt, 6, stat->dealt);
			sqlite3_bind_int(stmt, 7, stat->taken);
			if (sqlite3_step(stmt) != SQLITE_DONE)
				goto failed;
			sqlite3_reset(stmt);
		}
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	if (sqlite3_prepare_v2(soak.db, "INSERT OR REPLACE INTO tosskick_v4 VALUES (?,?,?,?,?,?,?,?,?,?)",
		-1, &stmt, NULL) != SQLITE_OK)
		goto failed;
	for (bin = 0; bin < BOTSOAK_DIST_BINS; bin++)
		for (option = 0; option < BOTSOAK_TOSS_OPTIONS; option++)
		{
			const botSoakTossStat_t *stat = &soak.tossStats[bin][option];

			if (!soak.tossDirty[bin][option])
				continue;
			sqlite3_bind_int(stmt, 1, bin);
			sqlite3_bind_int(stmt, 2, option);
			sqlite3_bind_int(stmt, 3, stat->result.n);
			sqlite3_bind_int(stmt, 4, stat->result.wins);
			sqlite3_bind_int(stmt, 5, stat->result.losses);
			sqlite3_bind_int(stmt, 6, stat->result.dealt);
			sqlite3_bind_int(stmt, 7, stat->result.taken);
			sqlite3_bind_int(stmt, 8, stat->launched);
			sqlite3_bind_int(stmt, 9, stat->bypassed);
			sqlite3_bind_int(stmt, 10, stat->blocked);
			if (sqlite3_step(stmt) != SQLITE_DONE)
				goto failed;
			sqlite3_reset(stmt);
		}
	sqlite3_finalize(stmt);
	stmt = NULL;
	if (sqlite3_prepare_v2(soak.db, "INSERT OR REPLACE INTO throwiso2 VALUES (?, ?, ?, ?, ?, ?, ?)",
		-1, &stmt, NULL) != SQLITE_OK)
		goto failed;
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
			if (sqlite3_step(stmt) != SQLITE_DONE)
				goto failed;
			sqlite3_reset(stmt);
		}
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	if (sqlite3_prepare_v2(soak.db, "INSERT OR REPLACE INTO " BOTSOAK_SABER_TABLE " VALUES (?, ?, ?, ?, ?, ?, ?)",
		-1, &stmt, NULL) != SQLITE_OK)
		goto failed;
	for (bin = 0; bin < BOTSOAK_SABER_CTX; bin++)
	{
		botSoakSaberContext_t *context = soak.saberContexts[bin];

		if (!context)
			continue;
		for (option = 0; option < BOTSOAK_SABER_OPTIONS; option++)
		{
			const botSoakStat_t *stat = &context->saberStats[option];

			if (!context->saberDirty[option])
				continue;
			sqlite3_bind_int(stmt, 1, bin);
			sqlite3_bind_int(stmt, 2, option);
			sqlite3_bind_int(stmt, 3, stat->n);
			sqlite3_bind_int(stmt, 4, stat->wins);
			sqlite3_bind_int(stmt, 5, stat->losses);
			sqlite3_bind_int(stmt, 6, stat->dealt);
			sqlite3_bind_int(stmt, 7, stat->taken);
			if (sqlite3_step(stmt) != SQLITE_DONE)
				goto failed;
			sqlite3_reset(stmt);
		}
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	if (sqlite3_prepare_v2(soak.db, "INSERT OR REPLACE INTO " BOTSOAK_ATTACK_TABLE " VALUES (?, ?, ?, ?, ?, ?, ?)",
		-1, &stmt, NULL) != SQLITE_OK)
		goto failed;
	for (bin = 0; bin < BOTSOAK_SABER_CTX; bin++)
	{
		botSoakSaberContext_t *context = soak.saberContexts[bin];

		if (!context)
			continue;
		for (option = 0; option < BOTSOAK_ATTACKS; option++)
		{
			const botSoakStat_t *stat = &context->attackStats[option];

			if (!context->attackDirty[option])
				continue;
			sqlite3_bind_int(stmt, 1, bin);
			sqlite3_bind_int(stmt, 2, option);
			sqlite3_bind_int(stmt, 3, stat->n);
			sqlite3_bind_int(stmt, 4, stat->wins);
			sqlite3_bind_int(stmt, 5, stat->losses);
			sqlite3_bind_int(stmt, 6, stat->dealt);
			sqlite3_bind_int(stmt, 7, stat->taken);
			if (sqlite3_step(stmt) != SQLITE_DONE)
				goto failed;
			sqlite3_reset(stmt);
		}
	}
	sqlite3_finalize(stmt);
	stmt = NULL;
	if (sqlite3_prepare_v2(soak.db, "INSERT INTO matchup VALUES "
		"(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)", -1, &stmt, NULL) != SQLITE_OK)
		goto failed;
	if (sqlite3_prepare_v2(soak.db, "INSERT INTO matchup_actions VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)",
		-1, &actions, NULL) != SQLITE_OK)
		goto failed;
	if (sqlite3_prepare_v2(soak.db, "INSERT INTO matchup_step VALUES (?,?,?,?,?,?,?,?,?,?,?)",
		-1, &steps, NULL) != SQLITE_OK)
		goto failed;
	if (sqlite3_prepare_v2(soak.db, "INSERT INTO matchup_first_hit VALUES (?,?,?,?,?,?,?,?)",
		-1, &firstHit, NULL) != SQLITE_OK)
		goto failed;
	if (sqlite3_prepare_v2(soak.db, "INSERT INTO matchup_toss_setup VALUES (?,?,?,?,?,?,?,?,?,?,?,?)",
		-1, &tossSetup, NULL) != SQLITE_OK)
		goto failed;
	for (option = 0; option < soak.matchCount; option++)
	{
		const botSoakMatch_t *m = &soak.matches[option];
		int slot, i, tokens[BOTSOAK_CHAIN_MAX], length;

		sqlite3_bind_int64(stmt, 1, m->runId);
		sqlite3_bind_int(stmt, 2, m->time);
		sqlite3_bind_int(stmt, 3, m->saber);
		sqlite3_bind_int(stmt, 4, m->controlled);
		sqlite3_bind_int(stmt, 5, m->bin);
		sqlite3_bind_double(stmt, 6, m->distance);
		sqlite3_bind_int(stmt, 7, m->ctx);
		sqlite3_bind_int(stmt, 8, m->attacker);
		sqlite3_bind_int(stmt, 9, m->option[0]);
		sqlite3_bind_int(stmt, 10, m->option[1]);
		sqlite3_bind_int(stmt, 11, m->style[0]);
		sqlite3_bind_int(stmt, 12, m->style[1]);
		sqlite3_bind_int(stmt, 13, m->damage[0]);
		sqlite3_bind_int(stmt, 14, m->damage[1]);
		sqlite3_bind_int(stmt, 15, m->fps);
		sqlite3_bind_int(stmt, 16, m->flipKick);
		sqlite3_bind_int(stmt, 17, m->duelFlipKick);
		sqlite3_bind_text(stmt, 18, m->flipScale, -1, SQLITE_TRANSIENT);
		sqlite3_bind_text(stmt, 19, m->saberScale, -1, SQLITE_TRANSIENT);
		sqlite3_bind_int(stmt, 20, m->saberDuelDamage);
		sqlite3_bind_int(stmt, 21, m->settingsChanged);
		sqlite3_bind_int(stmt, 22, m->bot[0]);
		sqlite3_bind_int(stmt, 23, m->bot[1]);
		sqlite3_bind_double(stmt, 24, m->arena[0]);
		sqlite3_bind_double(stmt, 25, m->arena[1]);
		sqlite3_bind_double(stmt, 26, m->arena[2]);
		sqlite3_bind_int(stmt, 27, m->gametype);
		if (sqlite3_step(stmt) != SQLITE_DONE)
			goto failed;
		sqlite3_bind_int64(actions, 1, m->runId);
		sqlite3_bind_int(actions, 2, m->time);
		sqlite3_bind_int(actions, 3, m->bot[0]);
		sqlite3_bind_int(actions, 4, m->bot[1]);
		sqlite3_bind_int(actions, 5, m->recipe[0]);
		sqlite3_bind_int(actions, 6, m->recipe[1]);
		sqlite3_bind_int(actions, 7, m->requestedSwing[0]);
		sqlite3_bind_int(actions, 8, m->requestedSwing[1]);
		sqlite3_bind_int(actions, 9, m->requestedKick[0]);
		sqlite3_bind_int(actions, 10, m->requestedKick[1]);
		sqlite3_bind_int(actions, 11, m->observedSwing[0]);
		sqlite3_bind_int(actions, 12, m->observedSwing[1]);
		sqlite3_bind_int(actions, 13, m->observedFlip[0]);
		sqlite3_bind_int(actions, 14, m->observedFlip[1]);
		sqlite3_bind_int(actions, 15, m->tossOption[0]);
		sqlite3_bind_int(actions, 16, m->tossOption[1]);
		sqlite3_bind_int(actions, 17, m->tossLaunched[0]);
		sqlite3_bind_int(actions, 18, m->tossLaunched[1]);
		sqlite3_bind_int(actions, 19, m->tossBypassed[0]);
		sqlite3_bind_int(actions, 20, m->tossBypassed[1]);
		sqlite3_bind_int(actions, 21, m->tossBlocked[0]);
		sqlite3_bind_int(actions, 22, m->tossBlocked[1]);
		if (sqlite3_step(actions) != SQLITE_DONE)
			goto failed;
		sqlite3_bind_int64(firstHit, 1, m->runId);
		sqlite3_bind_int(firstHit, 2, m->time);
		sqlite3_bind_int(firstHit, 3, m->bot[0]);
		sqlite3_bind_int(firstHit, 4, m->bot[1]);
		sqlite3_bind_int(firstHit, 5, m->firstHit.targetSlot);
		sqlite3_bind_int(firstHit, 6, m->firstHit.elapsed);
		sqlite3_bind_int(firstHit, 7, m->firstHit.damage);
		sqlite3_bind_int(firstHit, 8, m->firstHit.mod);
		if (sqlite3_step(firstHit) != SQLITE_DONE)
			goto failed;
		sqlite3_reset(firstHit);
		if (m->tossOption[0] >= 0 || m->tossOption[1] >= 0)
		{
			sqlite3_bind_int64(tossSetup, 1, m->runId);
			sqlite3_bind_int(tossSetup, 2, m->time);
			sqlite3_bind_int(tossSetup, 3, m->bot[0]);
			sqlite3_bind_int(tossSetup, 4, m->bot[1]);
			sqlite3_bind_double(tossSetup, 5, m->tossRange[0]);
			sqlite3_bind_double(tossSetup, 6, m->tossLaunchPitch[0]);
			sqlite3_bind_int(tossSetup, 7, m->tossDirect[0]);
			sqlite3_bind_int(tossSetup, 8, m->tossExposure[0]);
			sqlite3_bind_double(tossSetup, 9, m->tossRange[1]);
			sqlite3_bind_double(tossSetup, 10, m->tossLaunchPitch[1]);
			sqlite3_bind_int(tossSetup, 11, m->tossDirect[1]);
			sqlite3_bind_int(tossSetup, 12, m->tossExposure[1]);
			if (sqlite3_step(tossSetup) != SQLITE_DONE)
				goto failed;
			sqlite3_reset(tossSetup);
		}
		for (slot = 0; slot < 2; slot++)
		{
			if (m->saber || m->option[slot] < BOTSOAK_OPTIONS)
				continue;
			length = BotSoak_ChainTokens(m->option[slot] - BOTSOAK_OPTIONS, tokens);
			for (i = 0; i < length; i++)
			{
				const botSoakStepTrace_t *trace = &m->steps[slot][i];

				sqlite3_bind_int64(steps, 1, m->runId);
				sqlite3_bind_int(steps, 2, m->time);
				sqlite3_bind_int(steps, 3, m->bot[0]);
				sqlite3_bind_int(steps, 4, m->bot[1]);
				sqlite3_bind_int(steps, 5, slot);
				sqlite3_bind_int(steps, 6, i);
				sqlite3_bind_int(steps, 7, tokens[i]);
				sqlite3_bind_int(steps, 8, trace->samples);
				sqlite3_bind_int(steps, 9, trace->requested);
				sqlite3_bind_int(steps, 10, trace->observed);
				sqlite3_bind_int(steps, 11, trace->blocked);
				if (sqlite3_step(steps) != SQLITE_DONE)
					goto failed;
				sqlite3_reset(steps);
			}
		}
		sqlite3_reset(actions);
		sqlite3_reset(stmt);
	}
	sqlite3_finalize(stmt);
	sqlite3_finalize(actions);
	sqlite3_finalize(steps);
	sqlite3_finalize(firstHit);
	sqlite3_finalize(tossSetup);
	if (G_BotSoakExec("COMMIT"))
	{
		memset(soak.dirty, 0, sizeof(soak.dirty));
		memset(soak.chainDirty, 0, sizeof(soak.chainDirty));
		memset(soak.recoverDirty, 0, sizeof(soak.recoverDirty));
		memset(soak.tossDirty, 0, sizeof(soak.tossDirty));
		for (bin = 0; bin < BOTSOAK_SABER_CTX; bin++)
			if (soak.saberContexts[bin])
			{
				memset(soak.saberContexts[bin]->saberDirty, 0, sizeof(soak.saberContexts[bin]->saberDirty));
				memset(soak.saberContexts[bin]->attackDirty, 0, sizeof(soak.saberContexts[bin]->attackDirty));
			}
		memset(soak.throwDirty, 0, sizeof(soak.throwDirty));
		soak.unflushed = 0;
		soak.matchCount = 0;
		soak.matchQueueWarned = qfalse;
	}
	else
		G_BotSoakExec("ROLLBACK");
	return;

failed:
	trap->Print("botsoak: failed to save trials: %s\n", sqlite3_errmsg(soak.db));
	sqlite3_finalize(stmt);
	sqlite3_finalize(actions);
	sqlite3_finalize(steps);
	sqlite3_finalize(firstHit);
	sqlite3_finalize(tossSetup);
	G_BotSoakExec("ROLLBACK");
}

void G_BotSoakShutdown(void)
{
	int i;

	if (soak.db)
	{
		G_BotSoakFlush();
		if (soak.matchCount)
			trap->Print("botsoak: %d matchup trials could not be saved before shutdown\n", soak.matchCount);
		sqlite3_close(soak.db);
	}
	for (i = 0; i < BOTSOAK_SABER_CTX; i++)
		free(soak.saberContexts[i]);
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

/* A player is in the game. bot_soak_observe 1 ignores spectators and joining clients. */
static qboolean G_BotSoakHumanPlaying(void)
{
	int i;

	for (i = 0; i < level.maxclients; i++)
	{
		const gentity_t *ent = &g_entities[i];

		if (!ent->client || ent->client->pers.connected == CON_DISCONNECTED || G_BotSoakIsBot(ent))
			continue;
		if (!bot_soak_observe.integer || (ent->client->pers.connected == CON_CONNECTED &&
			ent->client->sess.sessionTeam != TEAM_SPECTATOR))
			return qtrue;
	}
	return qfalse;
}

/* In a duel a soak lab started. Those are never tracked, rated or announced. */
qboolean G_BotSoakDuel(int clientNum)
{
	const gentity_t *ent;

	if (clientNum < 0 || clientNum >= MAX_CLIENTS || !soak.partner[clientNum])
		return qfalse;
	ent = &g_entities[clientNum];
	return (ent->inuse && ent->client && ent->client->pers.connected != CON_DISCONNECTED &&
		G_BotSoakIsBot(ent) && ent->client->ps.duelInProgress &&
		ent->client->ps.duelIndex == soak.partner[clientNum] - 1) ? qtrue : qfalse;
}

/* Private duel: other players pass through and cannot hurt. opponent may be clientNum itself. */
static void G_BotSoakStartDuel(int clientNum, int opponent, int type)
{
	playerState_t *ps = &g_entities[clientNum].client->ps;

	ps->duelInProgress = qtrue;
	ps->duelIndex = opponent;
	ps->duelTime = 0;
	dueltypes[clientNum] = type;
	soak.partner[clientNum] = opponent + 1;
}

static void G_BotSoakEndDuel(int clientNum)
{
	if (G_BotSoakDuel(clientNum))
	{
		g_entities[clientNum].client->ps.duelInProgress = qfalse;
		g_entities[clientNum].client->pers.stats.duelDamageGiven = 0;
	}
	soak.partner[clientNum] = 0;
}

static void G_BotSoakHeal(int clientNum)
{
	gentity_t *ent = &g_entities[clientNum];

	if (ent->inuse && ent->client && ent->health > 0)
		ent->health = ent->client->ps.stats[STAT_HEALTH] = 100;
}

static qboolean G_BotSoakFit(int clientNum)
{
	gentity_t *ent = &g_entities[clientNum];

	return (ent->inuse && ent->client && ent->client->pers.connected == CON_CONNECTED &&
		G_BotSoakIsBot(ent) && !G_IsArcadeManagedBot(ent) && ent->health > 0 &&
		ent->client->ps.stats[STAT_HEALTH] > 0 && ent->client->sess.sessionTeam != TEAM_SPECTATOR &&
		(!ent->client->ps.duelInProgress || G_BotSoakDuel(clientNum)) &&
		ent->client->ps.stats[STAT_WEAPONS] & (1 << WP_SABER)) ? qtrue : qfalse;
}

/* Arena trials; only kicks need the Force Jump level for a front flipkick. */
static qboolean G_BotSoakArenaFit(int clientNum, qboolean saberMode)
{
	return (G_BotSoakFit(clientNum) && (saberMode ||
		g_entities[clientNum].client->ps.fd.forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1)) ? qtrue : qfalse;
}

/* Which kick responses this bot can actually perform. */
static int G_BotSoakResponseCaps(int clientNum)
{
	const playerState_t *ps = &g_entities[clientNum].client->ps;
	int caps = 0;

	if (!bot_forcepowers.integer)
		return 0;
	if (!(g_forcePowerDisable.integer & (1 << FP_PULL)) && (ps->fd.forcePowersKnown & (1 << FP_PULL)) &&
		ps->fd.forcePowerLevel[FP_PULL] > 0)
		caps |= BOTSOAK_CAP_PULL;
	if (!(g_forcePowerDisable.integer & (1 << FP_SABERTHROW)) &&
		(ps->fd.forcePowersKnown & (1 << FP_SABERTHROW)) && ps->fd.forcePowerLevel[FP_SABERTHROW] > 0 &&
		ps->fd.saberAnimLevel != SS_STAFF &&
		!(g_entities[clientNum].client->saber[0].saberFlags & SFL_NOT_THROWABLE))
	{
		caps |= BOTSOAK_CAP_THROW;
		if (ps->fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_2)
			caps |= BOTSOAK_CAP_STEER_THROW;
	}
	if (!(g_forcePowerDisable.integer & (1 << FP_PUSH)) && (ps->fd.forcePowersKnown & (1 << FP_PUSH)) &&
		ps->fd.forcePowerLevel[FP_PUSH] > 0)
		caps |= BOTSOAK_CAP_PUSH;
	return caps;
}

/* The longer of the two bots' scripted chains, at least the usual trial. */
static int G_BotSoakTrialMs(const botSoakPair_t *pair)
{
	int ms = BOTSOAK_TRIAL_MS, slot;

	for (slot = 0; slot < 2; slot++)
		if (pair->option[slot] >= BOTSOAK_OPTIONS &&
			BotSoak_ChainTrialMs(pair->option[slot] - BOTSOAK_OPTIONS) > ms)
			ms = BotSoak_ChainTrialMs(pair->option[slot] - BOTSOAK_OPTIONS);
	return ms;
}

static botSoakPair_t *G_BotSoakPairOf(int clientNum)
{
	int i;

	for (i = 0; i < BOTSOAK_MAX_PAIRS; i++)
		if (soak.pairs[i].state != BOTSOAK_IDLE &&
			(clientNum == soak.pairs[i].bot[0] || clientNum == soak.pairs[i].bot[1]))
			return &soak.pairs[i];
	return NULL;
}

static botSoakThrowRun_t *G_BotSoakThrowerOf(int clientNum)
{
	int i;

	for (i = 0; i < BOTSOAK_MAX_THROWERS; i++)
		if (soak.throwers[i].state != BOTSOAK_IDLE && clientNum == soak.throwers[i].bot)
			return &soak.throwers[i];
	return NULL;
}

/* A lab is driving this bot's usercmd. */
qboolean G_BotSoakOwns(int clientNum)
{
	const botSoakPair_t *pair = G_BotSoakPairOf(clientNum);

	return ((pair && pair->state != BOTSOAK_FIGHT) || G_BotSoakThrowerOf(clientNum)) ? qtrue : qfalse;
}

void G_BotSoakDamage(gentity_t *target, gentity_t *attacker, int damage, int mod)
{
	botSoakPair_t *pair;
	int slot;

	if (!target || !attacker || !target->client || !attacker->client || damage <= 0 ||
		target->s.number < 0 || target->s.number >= MAX_CLIENTS)
		return;
	pair = G_BotSoakPairOf(target->s.number);
	if (!pair || pair->state != BOTSOAK_RUN || pair->match.firstHit.targetSlot >= 0)
		return;
	slot = target->s.number == pair->bot[1];
	if (attacker->s.number != pair->bot[!slot])
		return;
	BotSoak_FirstHitRecord(&pair->match.firstHit, slot, level.time - pair->stateTime, damage, mod);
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

static void G_BotSoakArenaEvent(const botSoakPair_t *pair, const char *event, int detail)
{
	int rc;

	if (!soak.db)
		return;
	rc = BotSoak_RecordArenaEventSql(soak.db, soak.runId, level.time, (int)(pair - soak.pairs),
		pair->state, event, detail, pair->bot, pair->saberMode,
		pair->state == BOTSOAK_RUN ? pair->match.time : -1);
	if (rc != SQLITE_OK)
		trap->Print("botsoak: failed to record arena event %s (SQLite %d: %s)\n",
			event, rc, sqlite3_errstr(rc));
}

void G_BotSoakPlacement(int clientNum, int lab, const vec3_t origin, int detail)
{
	int rc;

	G_BotSoakLoad();
	if (!soak.db)
		return;
	rc = BotSoak_RecordPlacementSql(soak.db, soak.runId, level.time, clientNum, lab, detail, origin);
	if (rc != SQLITE_OK)
		trap->Print("botsoak: failed to record placement (SQLite %d: %s)\n", rc, sqlite3_errstr(rc));
}

/* End the pair's duel and free its bots, taking away a saber trial's padded health. */
static void G_BotSoakReleasePair(botSoakPair_t *pair, const char *reason, int detail)
{
	int slot;

	if (pair->state == BOTSOAK_IDLE)
		return;
	G_BotSoakArenaEvent(pair, reason, detail);
	for (slot = 0; slot < 2; slot++)
	{
		gentity_t *ent = &g_entities[pair->bot[slot]];

		if (pair->saberMode && ent->inuse && ent->client && ent->health > 100)
			G_BotSoakHeal(pair->bot[slot]);
		G_BotSoakEndDuel(pair->bot[slot]);
	}
	pair->state = BOTSOAK_IDLE;
	pair->settleFailures = pair->settleRetryUntil = 0;
}

static void G_BotSoakReset(botSoakPair_t *pair)
{
	const float angle = Q_flrand(0.0f, 2.0f * (float)M_PI);
	const float yaw = RAD2DEG(angle);
	vec3_t offset, origin;
	int slot;

	soak.arenaPlacements++;
	/* Swap clients as well as positions; engine update order still follows client number. */
	slot = pair->bot[0];
	pair->bot[0] = pair->bot[1];
	pair->bot[1] = slot;
	G_BotSoakArenaEvent(pair, "place", 0);
	pair->bin = Q_irand(0, BOTSOAK_DIST_BINS - 1);
	pair->distance = pair->saberMode ? BotSoak_SaberBinDistance(pair->bin, Q_flrand(0.0f, 1.0f)) :
		BotSoak_BinDistance(pair->bin, Q_flrand(0.0f, 1.0f));
	VectorSet(offset, cosf(angle) * pair->distance * 0.5f, sinf(angle) * pair->distance * 0.5f, 0.0f);
	VectorSubtract(pair->arena, offset, origin);
	G_BotSoakPlacement(pair->bot[0], BOTSOAK_PLACEMENT_ARENA, origin, (int)(pair - soak.pairs));
	G_BotSoakPlace(pair->bot[0], origin, AngleNormalize180(yaw));
	VectorAdd(pair->arena, offset, origin);
	G_BotSoakPlacement(pair->bot[1], BOTSOAK_PLACEMENT_ARENA, origin, (int)(pair - soak.pairs));
	G_BotSoakPlace(pair->bot[1], origin, AngleNormalize180(yaw + 180.0f));
	/* a saber duel would disable the flipkick */
	for (slot = 0; slot < 2; slot++)
		G_BotSoakStartDuel(pair->bot[slot], pair->bot[!slot], pair->saberMode ? 0 : 1);
	pair->state = BOTSOAK_SETTLE;
	pair->stateTime = level.time;
	pair->stillTime = 0;
}

/* Pick the pair's next lab and bots, keeping the current ones while they fit. */
static void G_BotSoakNextTrial(botSoakPair_t *pair, int index)
{
	const int program = bot_soakprogram.integer;
	qboolean kick = (program & BOTSOAK_PROGRAM_FLIPKICK) ? qtrue : qfalse;
	const qboolean saber = (program & BOTSOAK_PROGRAM_SABER) ? qtrue : qfalse;
	int i, attempt, found, bots[2], kickPairs = 0, saberPairs = 0;
	qboolean saberMode;

	if (kick && g_flipKick.integer <= 0)
	{
		if (!soak.warnedFlipkick)
			trap->Print("botsoak: flipkick lab paused, g_flipKick is 0\n");
		soak.warnedFlipkick = qtrue;
		kick = qfalse;
	}
	if ((!kick && !saber) ||
		(bot_soak_trials.integer > 0 && soak.kickTrials + soak.saberTrials >= bot_soak_trials.integer))
	{
		G_BotSoakReleasePair(pair, "release_limit_or_disabled", 0);
		return;
	}
	for (i = 0; i < BOTSOAK_MAX_PAIRS; i++)
	{
		const botSoakPair_t *other = &soak.pairs[i];

		if (other == pair || other->state == BOTSOAK_IDLE || other->state == BOTSOAK_FIGHT)
			continue;
		if (other->saberMode)
			saberPairs++;
		else
			kickPairs++;
	}
	saberMode = saber && (!kick || BotSoak_PreferSaber(kickPairs, saberPairs, soak.nextSaber));
	for (attempt = 0; attempt < 2; attempt++)
	{
		found = 0;
		/* Retain this pair where possible, including when switching labs. */
		if (pair->state != BOTSOAK_IDLE &&
			G_BotSoakArenaFit(pair->bot[0], saberMode) && G_BotSoakArenaFit(pair->bot[1], saberMode))
		{
			bots[0] = pair->bot[0];
			bots[1] = pair->bot[1];
			found = 2;
		}
		for (i = 0; i < level.maxclients && found < 2; i++)
		{
			const botSoakPair_t *owner = G_BotSoakPairOf(i);

			if (G_BotSoakArenaFit(i, saberMode) && (!owner || owner == pair) && !G_BotSoakThrowerOf(i))
				bots[found++] = i;
		}
		if (found == 2)
			break;
		if (!kick || !saber)
			break;
		saberMode = !saberMode;
	}
	if (found < 2)
	{
		G_BotSoakReleasePair(pair, "release_no_pair", 0);
		return;
	}
	if (pair->state != BOTSOAK_IDLE &&
		(pair->saberMode != saberMode || pair->bot[0] != bots[0] || pair->bot[1] != bots[1]))
		G_BotSoakReleasePair(pair, "release_reassign", 0);
	pair->bot[0] = bots[0];
	pair->bot[1] = bots[1];
	pair->saberMode = saberMode;
	soak.nextSaber = !saberMode;
	VectorCopy(soak.arenas[index % soak.arenaCount], pair->arena);
	G_BotSoakReset(pair);
}

static void G_BotSoakStatus(void)
{
	int i, j, pairs = 0, throwers = 0, kick30 = 0, kick100 = 0, saber30 = 0, saber100 = 0;

	if (!bot_soak_observe.integer || level.time < soak.statusTime)
		return;
	for (i = 0; i < BOTSOAK_MAX_PAIRS; i++)
		pairs += soak.pairs[i].state != BOTSOAK_IDLE;
	for (i = 0; i < BOTSOAK_MAX_THROWERS; i++)
		throwers += soak.throwers[i].state != BOTSOAK_IDLE;
	if (!pairs && !throwers)
		return;
	soak.statusTime = level.time + BOTSOAK_STATUS_MS;
	trap->SendServerCommand(-1, va("print \"^5[soak]^7 %d pairs, %d throwers; trials this map: "
		"%d flipkick, %d saber, %d throw; arena placements %d, starts %d, rejected %d, "
		"settle timeouts %d (air %d, moving %d, hand %d, legs %d)\n\"", pairs, throwers,
		soak.kickTrials, soak.saberTrials, soak.throwTrials, soak.arenaPlacements,
		soak.arenaStarts, soak.arenaRejected, soak.settleTimeouts, soak.settleAirborne,
		soak.settleMoving, soak.settleHand, soak.settleLegs));
	for (i = 0; i < BOTSOAK_DIST_BINS; i++)
		for (j = 0; j < BOTSOAK_OPTIONS; j++)
		{
			kick30 += soak.stats[i][j].n >= 30;
			kick100 += soak.stats[i][j].n >= 100;
		}
	for (i = 0; i < BOTSOAK_SABER_CTX; i++)
	{
		const botSoakSaberContext_t *context = soak.saberContexts[i];
		int n = 0;

		if (!context)
			continue;
		for (j = 0; j < BOTSOAK_SABER_OPTIONS; j++)
			n += context->saberStats[j].n;
		saber30 += n >= 30;
		saber100 += n >= 100;
	}
	trap->SendServerCommand(-1, va("print \"^5[soak]^7 adaptive kick cells >=30/100: %d/%d; "
		"saber style-pair contexts >=30/100: %d/%d; 3+ swings: %d bot trials, %d both; "
		"step-3 windows observed: %d\n\"",
		kick30, kick100, saber30, saber100, soak.observedThreeSwings,
		soak.observedBothThreeSwings, soak.observedThirdStep));
}

static void G_BotSoakCount(int *trials)
{
	(*trials)++;
	if (++soak.unflushed >= BOTSOAK_FLUSH_TRIALS)
		G_BotSoakFlush();
}

static void G_BotSoakMatchStart(botSoakPair_t *pair)
{
	botSoakMatch_t *m = &pair->match;
	int slot;

	m->runId = soak.runId;
	m->time = level.time;
	m->saber = pair->saberMode;
	m->bin = pair->bin;
	m->distance = pair->distance;
	m->ctx = pair->saberMode ? pair->saberCtx : -1;
	m->attacker = pair->saberMode || m->controlled ? pair->attacker : -1;
	m->firstHit.targetSlot = m->firstHit.elapsed = m->firstHit.mod = -1;
	m->firstHit.damage = 0;
	memset(m->steps, 0, sizeof(m->steps));
	for (slot = 0; slot < 2; slot++)
	{
		const playerState_t *ps = &g_entities[pair->bot[slot]].client->ps;

		m->option[slot] = pair->saberMode ?
			(slot == pair->attacker ? pair->attack : pair->saberOption) : pair->option[slot];
		m->style[slot] = ps->fd.saberAnimLevel;
		m->bot[slot] = pair->bot[slot];
		m->recipe[slot] = pair->saberMode ? -1 : pair->recipe[slot];
		m->requestedSwing[slot] = m->requestedKick[slot] = 0;
		m->observedSwing[slot] = m->observedFlip[slot] = 0;
		m->tossOption[slot] = pair->saberMode ? -1 : pair->tossOption[slot];
		m->tossLaunched[slot] = m->tossBypassed[slot] = m->tossBlocked[slot] = 0;
		m->tossRange[slot] = -1.0f;
		m->tossLaunchPitch[slot] = 0.0f;
		m->tossDirect[slot] = m->tossExposure[slot] = -1;
		pair->tossLastMs[slot] = pair->tossBypassTime[slot] = -1;
		pair->tossLastTime[slot] = 0;
		pair->lastMove[slot] = ps->saberMove;
		pair->saberCycle[slot] = -1;
		pair->saberCycleObserved[slot] = 0;
		memset(&pair->chainClock[slot], 0, sizeof(pair->chainClock[slot]));
		pair->chainClock[slot].waitingStep = pair->chainClock[slot].handledStep = -1;
		pair->lastFlip[slot] = ps->legsAnim == BOTH_FLIP_F;
		pair->lastSaberFlight[slot] = ps->saberInFlight;
		pair->lastSwingInput[slot] = pair->lastKickInput[slot] = qfalse;
	}
	VectorCopy(pair->arena, m->arena);
	m->gametype = level.gametype;
	m->fps = sv_fps.integer;
	m->flipKick = g_flipKick.integer;
	m->duelFlipKick = g_saberduelflipkick.integer;
	m->saberDuelDamage = g_saberDuelSPDamage.integer;
	Q_strncpyz(m->flipScale, g_flipKickDamageScale.string, sizeof(m->flipScale));
	Q_strncpyz(m->saberScale, g_saberDamageScale.string, sizeof(m->saberScale));
	m->settingsChanged = 0;
}

static void G_BotSoakMatchCheckSettings(botSoakMatch_t *m)
{
	if (m->fps != sv_fps.integer || m->flipKick != g_flipKick.integer ||
		m->duelFlipKick != g_saberduelflipkick.integer ||
		m->saberDuelDamage != g_saberDuelSPDamage.integer ||
		Q_stricmp(m->flipScale, g_flipKickDamageScale.string) ||
		Q_stricmp(m->saberScale, g_saberDamageScale.string))
		m->settingsChanged = 1;
}

static void G_BotSoakMatchFinish(botSoakPair_t *pair, const int damage[2])
{
	int slot;

	pair->match.damage[0] = damage[0];
	pair->match.damage[1] = damage[1];
	for (slot = 0; slot < 2; slot++)
	{
		soak.observedThreeSwings += pair->match.observedSwing[slot] >= 3;
		if (!pair->match.saber && pair->match.option[slot] >= BOTSOAK_OPTIONS &&
			pair->match.steps[slot][2].observed)
			soak.observedThirdStep++;
	}
	soak.observedBothThreeSwings += pair->match.observedSwing[0] >= 3 && pair->match.observedSwing[1] >= 3;
	soak.matches[soak.matchCount++] = pair->match;
}

static qboolean G_BotSoakFinish(botSoakPair_t *pair)
{
	int slot, damage[2];

	for (slot = 0; slot < 2; slot++)
	{
		damage[slot] = 100 - g_entities[pair->bot[slot]].health;
		if (damage[slot] < 0)
			damage[slot] = 0;
		/* only the opponent's kicks count, unless a chain also swings or throws the saber */
		if (damage[slot] && (g_entities[pair->bot[slot]].client->lasthurt_client != pair->bot[!slot] ||
			(g_entities[pair->bot[slot]].client->lasthurt_mod != MOD_MELEE &&
			pair->option[!slot] < BOTSOAK_OPTIONS && pair->option[slot] < BOTSOAK_OPTIONS)))
			return qfalse;
	}
	G_BotSoakMatchFinish(pair, damage);
	for (slot = 0; slot < 2 && !pair->match.controlled; slot++)
	{
		const int toss = pair->match.tossOption[slot];

		if (toss >= 0)
		{
			botSoakTossStat_t *stat = &soak.tossStats[pair->bin][toss];

			BotSoak_Record(&stat->result, damage[!slot], damage[slot]);
			stat->launched += pair->match.tossLaunched[slot];
			stat->bypassed += pair->match.tossBypassed[slot];
			stat->blocked += pair->match.tossBlocked[slot];
			soak.tossDirty[pair->bin][toss] = qtrue;
		}
		if (pair->option[slot] >= BOTSOAK_OPTIONS)
		{
			botSoakChain_t *chain = BotSoak_ChainFind(soak.chains, pair->bin,
				pair->option[slot] - BOTSOAK_OPTIONS, 1);

			if (chain)
			{
				BotSoak_Record(&chain->stat, damage[!slot], damage[slot]);
				soak.chainDirty[chain - soak.chains] = 1;
			}
			continue;
		}
		BotSoak_Record(&soak.stats[pair->bin][pair->option[slot]], damage[!slot], damage[slot]);
		soak.dirty[pair->bin][pair->option[slot]] = qtrue;
	}
	for (slot = 0; slot < 2 && !pair->match.controlled; slot++)
	{
		if (pair->downed[slot])
		{
			BotSoak_Record(&soak.recoverStats[pair->recoveryCtx[slot]][pair->recovery[slot]],
				damage[!slot], damage[slot]);
			soak.recoverDirty[pair->recoveryCtx[slot]][pair->recovery[slot]] = qtrue;
		}
	}
	G_BotSoakCount(&soak.kickTrials);
	return qtrue;
}

/* Give the attacker one of the single-saber styles it is allowed to use. */
static int G_BotSoakStyle(int clientNum)
{
	gclient_t *client = g_entities[clientNum].client;
	playerState_t *ps = &client->ps;
	int style = ps->fd.saberAnimLevel;

	if (style >= SS_FAST && style <= SS_STRONG)
	{
		int candidate, legal = 0, chosen;

		for (candidate = SS_FAST; candidate <= SS_STRONG; candidate++)
			if (candidate <= ps->fd.forcePowerLevel[FP_SABER_OFFENSE] &&
				WP_SaberStyleValidForSaber(&client->saber[0], &client->saber[1], 0, candidate))
				legal |= 1 << candidate;
		chosen = BotSoak_PickSingleStyle(legal, Q_flrand(0.0f, 1.0f));
		if (chosen >= 0)
		{
			style = chosen;
			ps->fd.saberAnimLevel = ps->fd.saberDrawAnimLevel = style;
		}
		return style;
	}
	return style;
}

static int G_BotSoakRecipe(const botSoakPair_t *pair, int slot)
{
	gentity_t *self = &g_entities[pair->bot[slot]];
	gentity_t *enemy = &g_entities[pair->bot[!slot]];
	const bot_state_t *bs = botstates[pair->bot[slot]];
	const float skill = bs ? bs->settings.skill : 0.0f;
	int weights[2], total, roll, i;

	for (i = 0; i < 2; i++)
		weights[i] = BotLearn_SaberSequenceWeight(i, G_BotLearnSaberBonus(self, enemy, i, skill));
	total = weights[0] + weights[1];
	roll = Q_irand(0, total - 1);
	return roll < weights[0] ? 0 : 1;
}

static qboolean G_BotSoakSaberStart(botSoakPair_t *pair)
{
	float unit[2 * BOTSOAK_ATK_FACTORS];
	int slot, style, defenderStyle;
	botSoakSaberContext_t *context;

	pair->attacker = Q_irand(0, 1);
	pair->swing = Q_irand(0, BOTSOAK_SABER_SWINGS - 1);
	pair->side = Q_irand(0, 1) ? 1 : -1;
	style = G_BotSoakStyle(pair->bot[pair->attacker]);
	defenderStyle = G_BotSoakStyle(pair->bot[!pair->attacker]);
	pair->saberCtx = BotSoak_SaberContext(BotSoak_SaberDistanceBin(pair->distance), pair->swing,
		style, defenderStyle);
	if (pair->saberCtx < 0)
	{
		trap->Print("botsoak: invalid saber styles %d/%d; stopping pair\n", style, defenderStyle);
		return qfalse;
	}
	context = G_BotSoakSaberContext(pair->saberCtx);
	if (pair->match.controlled)
	{
		pair->saberOption = BotSoak_ControlledReply(Q_irand(0, BOTSOAK_CONTROLLED_DELAYS - 1),
			pair->swing);
	}
	else
	{
		const float explore = Q_flrand(0.0f, 1.0f);

		pair->saberOption = BotSoak_PickReply(context->saberStats, explore,
			Q_flrand(0.0f, 1.0f));
	}
	BotSoak_SaberOption(pair->saberOption, &pair->reply);
	for (slot = 0; slot < 2 * BOTSOAK_ATK_FACTORS; slot++)
		unit[slot] = Q_flrand(0.0f, 1.0f);
	pair->attack = pair->match.controlled ? 1 : BotSoak_PickAttack(context->attackStats, unit);
	for (slot = 0; slot < 2; slot++)
	{
		gentity_t *ent = &g_entities[pair->bot[slot]];

		ent->client->ps.saberHolstered = 0;
		ent->health = ent->client->ps.stats[STAT_HEALTH] = BOTSOAK_SABER_HEALTH;
	}
	return qtrue;
}

static qboolean G_BotSoakSaberFinish(botSoakPair_t *pair)
{
	int slot, damage[2];

	for (slot = 0; slot < 2; slot++)
	{
		const gentity_t *ent = &g_entities[pair->bot[slot]];

		damage[slot] = BOTSOAK_SABER_HEALTH - ent->health;
		if (damage[slot] <= 2)	/* overheal ticks down by itself */
			damage[slot] = 0;
		if (damage[slot] && (ent->client->lasthurt_client != pair->bot[!slot] ||
			ent->client->lasthurt_mod != MOD_SABER))
			return qfalse;
	}
	/* the reply is scored for the defender, the footing and aim for the attacker */
	G_BotSoakMatchFinish(pair, damage);
	if (!pair->match.controlled)
	{
		botSoakSaberContext_t *context = G_BotSoakSaberContext(pair->saberCtx);

		BotSoak_Record(&context->saberStats[pair->saberOption],
			damage[pair->attacker], damage[!pair->attacker]);
		context->saberDirty[pair->saberOption] = qtrue;
		BotSoak_Record(&context->attackStats[pair->attack],
			damage[!pair->attacker], damage[pair->attacker]);
		context->attackDirty[pair->attack] = qtrue;
	}
	G_BotSoakCount(&soak.saberTrials);
	return qtrue;
}

/* One server frame of one arena pair. */
static void G_BotSoakPairFrame(botSoakPair_t *pair, int index, qboolean humans)
{
	int slot;

	if (pair->state == BOTSOAK_FIGHT)
	{
		for (slot = 0; slot < 2; slot++)
			if (!G_BotSoakDuel(pair->bot[slot]) || g_entities[pair->bot[slot]].health <= 0)
			{
				G_BotSoakHeal(pair->bot[!slot]);
				G_BotSoakReleasePair(pair, "release_fight_ended", slot);
				break;
			}
		return;
	}
	if (pair->state != BOTSOAK_IDLE)
		for (slot = 0; slot < 2; slot++)
			if (!G_BotSoakDuel(pair->bot[slot]) || !G_BotSoakArenaFit(pair->bot[slot], pair->saberMode))
			{
				G_BotSoakReleasePair(pair, g_entities[pair->bot[slot]].health <= 0 ?
					"abort_death" : "abort_unfit_or_duel_lost", slot);
				break;
			}
	if (humans)
	{	/* stop scripting: both get full health and finish this duel as a normal fight */
		if (pair->state != BOTSOAK_IDLE)
		{
			G_BotSoakArenaEvent(pair, "handoff_human", 0);
			for (slot = 0; slot < 2; slot++)
			{
				G_BotSoakHeal(pair->bot[slot]);
				g_entities[pair->bot[slot]].client->ps.fd.forcePower =
					g_entities[pair->bot[slot]].client->ps.fd.forcePowerMax;
			}
			pair->state = BOTSOAK_FIGHT;
		}
		return;
	}

	switch (pair->state)
	{
	case BOTSOAK_IDLE:
		G_BotSoakNextTrial(pair, index);
		break;
	case BOTSOAK_SETTLE:
		if ((pair->saberMode && !(bot_soakprogram.integer & BOTSOAK_PROGRAM_SABER)) ||
			(!pair->saberMode && (!(bot_soakprogram.integer & BOTSOAK_PROGRAM_FLIPKICK) ||
				g_flipKick.integer <= 0)) ||
			(bot_soak_trials.integer > 0 && soak.kickTrials + soak.saberTrials >= bot_soak_trials.integer))
		{
			G_BotSoakNextTrial(pair, index);
			break;
		}
		if (!BotSoak_MatchQueueCanStart(soak.matchCount, BOTSOAK_MATCH_QUEUE, BOTSOAK_MAX_PAIRS))
		{
			if (!soak.matchQueueWarned)
			{
				trap->Print("botsoak: arena trials paused until matchup records can be saved\n");
				soak.matchQueueWarned = qtrue;
			}
			pair->stateTime = level.time;
			break;
		}
		for (slot = 0; slot < 2; slot++)
		{
			const playerState_t *ps = &g_entities[pair->bot[slot]].client->ps;

			if (BotSoak_SettleBlockers(ps->groundEntityNum == ENTITYNUM_NONE,
				VectorLengthSquared(ps->velocity), ps->forceHandExtend != HANDEXTEND_NONE, ps->legsTimer))
				break;
		}
		if (slot < 2)
			pair->stillTime = 0;
		else if (!pair->stillTime)	/* random wait so neither side can rely on a fixed start */
			pair->stillTime = level.time + BOTSOAK_SETTLE_MS + Q_irand(0, BOTSOAK_SETTLE_MS);
		else if (level.time >= pair->stillTime)
		{
			pair->match.controlled = Q_irand(0, 4) == 0;
			if (!pair->saberMode && pair->match.controlled)
				pair->attacker = Q_irand(0, 1);
			for (slot = 0; slot < 2; slot++)
			{
				gentity_t *ent = &g_entities[pair->bot[slot]];

				if (!pair->saberMode)
				{
					const float explore = Q_flrand(0.0f, 1.0f);
					const int caps = G_BotSoakResponseCaps(pair->bot[slot]);
					const int chain = pair->match.controlled || Q_flrand(0.0f, 1.0f) >= BOTSOAK_CHAIN_SHARE ? -1 :
						BotSoak_PickChain(soak.chains, soak.stats[pair->bin], pair->bin, caps,
							Q_flrand(0.0f, 1.0f));

					G_BotSoakStyle(pair->bot[slot]);
					pair->option[slot] = pair->match.controlled ?
						BotSoak_ControlledKick(slot == pair->attacker ? Q_irand(0, 3) : 0) :
						chain >= 0 ? BOTSOAK_OPTIONS + chain :
						BotSoak_PickKickCaps(soak.stats[pair->bin], caps, explore, Q_flrand(0.0f, 1.0f));
					if ((chain >= 0 && BotSoak_ChainUsesSaber(chain)) ||
						(pair->option[slot] < BOTSOAK_OPTIONS &&
						(BotSoak_OptionMod(pair->option[slot]) == BOTSOAK_KICK_SABER ||
						BotSoak_OptionMod(pair->option[slot]) == BOTSOAK_KICK_SABER_KICK)))
						ent->client->ps.saberHolstered = 0;
				}
				pair->frame[slot] = 0;
				pair->downed[slot] = pair->recoveryFired[slot] = qfalse;
				ent->health = ent->client->ps.stats[STAT_HEALTH] = 100;
				ent->client->lasthurt_client = -1;
			}
			for (slot = 0; slot < 2 && !pair->saberMode; slot++)
			{
				int i, trials[BOTSOAK_TOSS_OPTIONS];

				pair->recipe[slot] = G_BotSoakRecipe(pair, slot);
				pair->tossOption[slot] = -1;
				if (pair->option[slot] >= BOTSOAK_OPTIONS &&
					BotSoak_ChainUsesToss(pair->option[slot] - BOTSOAK_OPTIONS))
				{
					for (i = 0; i < BOTSOAK_TOSS_OPTIONS; i++)
						trials[i] = soak.tossStats[pair->bin][i].result.n;
					pair->tossOption[slot] = BotSoak_PickToss(trials, Q_flrand(0.0f, 1.0f));
				}
				pair->recoveryCtx[slot] = BotSoak_RecoveryContext(pair->option[!slot]);
				pair->recovery[slot] = pair->match.controlled ? BOTSOAK_RECOVER_JUMP :
					BotSoak_PickRecovery(soak.recoverStats[pair->recoveryCtx[slot]], pair->recoveryCtx[slot],
						G_BotSoakResponseCaps(pair->bot[slot]), Q_flrand(0.0f, 1.0f));
			}
			if (pair->saberMode && !G_BotSoakSaberStart(pair))
			{
				G_BotSoakReleasePair(pair, "abort_saber_context", 0);
				break;
			}
			G_BotSoakMatchStart(pair);
			soak.arenaStarts++;
			pair->settleFailures = pair->settleRetryUntil = 0;
			pair->state = BOTSOAK_RUN;
			pair->stateTime = level.time;
			G_BotSoakArenaEvent(pair, "start", 0);
			break;
		}
		if (pair->settleRetryUntil)
		{
			if (level.time >= pair->settleRetryUntil)
			{
				pair->settleRetryUntil = 0;
				G_BotSoakArenaEvent(pair, "settle_retry", pair->settleFailures);
				G_BotSoakReset(pair);
			}
			break;
		}
		if (level.time - pair->stateTime > BOTSOAK_SETTLE_TIMEOUT_MS)
		{
			int blockers[2], legs[2], combined, rc;
			float speeds[2];

			for (slot = 0; slot < 2; slot++)
			{
				const playerState_t *ps = &g_entities[pair->bot[slot]].client->ps;

				speeds[slot] = VectorLengthSquared(ps->velocity);
				legs[slot] = ps->legsTimer;
				blockers[slot] = BotSoak_SettleBlockers(ps->groundEntityNum == ENTITYNUM_NONE,
					speeds[slot], ps->forceHandExtend != HANDEXTEND_NONE, legs[slot]);
			}
			combined = blockers[0] | blockers[1];
			G_BotSoakArenaEvent(pair, "settle_timeout", combined);
			soak.settleTimeouts++;
			soak.settleAirborne += !!(combined & BOTSOAK_SETTLE_AIRBORNE);
			soak.settleMoving += !!(combined & BOTSOAK_SETTLE_MOVING);
			soak.settleHand += !!(combined & BOTSOAK_SETTLE_HAND);
			soak.settleLegs += !!(combined & BOTSOAK_SETTLE_LEGS);
			rc = BotSoak_RecordSettleSql(soak.db, soak.runId, level.time, pair->saberMode,
				pair->bot, blockers, speeds, legs);
			if (rc != SQLITE_OK)
				trap->Print("botsoak: failed to record settle timeout (SQLite %d: %s)\n",
					rc, sqlite3_errstr(rc));
			pair->settleFailures++;
			if (BotSoak_SettleCooldown(pair->settleFailures))
			{
				pair->settleRetryUntil = level.time + BotSoak_SettleCooldown(pair->settleFailures);
				G_BotSoakArenaEvent(pair, "settle_cooldown", pair->settleFailures);
			}
			else
				G_BotSoakReset(pair);
		}
		break;
	case BOTSOAK_RUN:
		G_BotSoakMatchCheckSettings(&pair->match);
		if (level.time - pair->stateTime >= (pair->saberMode ? BOTSOAK_SABER_TRIAL_MS *
			(pair->match.controlled ? 1 : BOTSOAK_SABER_ADAPTIVE_CYCLES) :
			G_BotSoakTrialMs(pair)) &&
			(pair->saberMode || level.time - pair->stateTime >= G_BotSoakTrialMs(pair) +
				BOTSOAK_CHAIN_MAX * BOTSOAK_CHAIN_SWING_WAIT_MS + 1000 ||
			((pair->option[0] < BOTSOAK_OPTIONS || pair->chainClock[0].completed) &&
			 (pair->option[1] < BOTSOAK_OPTIONS || pair->chainClock[1].completed))))
		{
			const qboolean accepted = pair->saberMode ? G_BotSoakSaberFinish(pair) : G_BotSoakFinish(pair);

			G_BotSoakArenaEvent(pair, accepted ? "finish" : "reject_damage", 0);
			if (!accepted)
				soak.arenaRejected++;
			G_BotSoakNextTrial(pair, index);
		}
		break;
	default:
		break;
	}
}

static void G_BotSoakArenaFrame(qboolean humans)
{
	int i, wanted = 0;

	if ((bot_soakprogram.integer & BOTSOAK_ARENA_LABS) && soak.db && soak.arenaCount &&
		!level.intermissiontime && !BG_IsTeamGame(level.gametype))
	{
		/* pairs may share a mark: their duels keep them apart */
		wanted = bot_soak_pairs.integer > 0 ? bot_soak_pairs.integer : soak.arenaCount;
		if (wanted > BOTSOAK_MAX_PAIRS)
			wanted = BOTSOAK_MAX_PAIRS;
	}
	for (i = 0; i < BOTSOAK_MAX_PAIRS; i++)
	{
		if (i < wanted)
			G_BotSoakPairFrame(&soak.pairs[i], i, humans);
		else
			G_BotSoakReleasePair(&soak.pairs[i], "release_arena_disabled", 0);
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
static qboolean G_BotSoakFloorDepth(const vec3_t point, float z, float depth, vec3_t out)
{
	vec3_t mins, maxs, start, end, feet;
	trace_t tr;

	G_BotSoakStandMins(mins, maxs);
	VectorSet(start, point[0], point[1], z + 20.0f);
	VectorSet(end, point[0], point[1], z - depth);
	trap->Trace(&tr, start, mins, maxs, end, ENTITYNUM_NONE, MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
	if (tr.startsolid || tr.allsolid || tr.fraction >= 1.0f || tr.plane.normal[2] < 0.7f)
		return qfalse;
	VectorCopy(tr.endpos, out);
	VectorCopy(tr.endpos, feet);
	feet[2] -= 23.0f;
	return !(trap->PointContents(feet, ENTITYNUM_NONE) & (CONTENTS_LAVA | CONTENTS_SLIME | CONTENTS_NODROP)) &&
		!G_BotSoakHurtAt(out);
}

static qboolean G_BotSoakFloor(const vec3_t point, float z, vec3_t out)
{
	return G_BotSoakFloorDepth(point, z, 48.0f, out);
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
		BotSoak_ThrowLevelAllowed(
			g_entities[clientNum].client->ps.fd.forcePowerLevel[FP_SABERTHROW], FORCE_LEVEL_3) &&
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

static void G_BotSoakCornerBind(sqlite3_stmt *stmt, const char *map)
{
	int i;

	sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
	for (i = 0; i < 4; i++)
		sqlite3_bind_int(stmt, 2 + i, soak.thr.cornerKey[i]);
}

static int G_BotSoakCornerPick(void)
{
	sqlite3_stmt *stmt = NULL;
	char map[MAX_QPATH];
	int n[BOTSOAK_CORNER_OPTIONS] = { 0 }, ok[BOTSOAK_CORNER_OPTIONS] = { 0 };

	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	if (sqlite3_prepare_v2(soak.db, "SELECT option, n, ok FROM throwcorner WHERE map = ?1 AND cx = ?2 "
		"AND cy = ?3 AND cz = ?4 AND dir = ?5", -1, &stmt, NULL) == SQLITE_OK)
	{
		G_BotSoakCornerBind(stmt, map);
		while (sqlite3_step(stmt) == SQLITE_ROW)
		{
			const int option = sqlite3_column_int(stmt, 0);

			if (option >= 0 && option < BOTSOAK_CORNER_OPTIONS)
			{
				n[option] = sqlite3_column_int(stmt, 1);
				ok[option] = sqlite3_column_int(stmt, 2);
			}
		}
	}
	sqlite3_finalize(stmt);
	return BotSoak_PickCorner(n, ok, Q_flrand(0.0f, 1.0f));
}

/* Did the blade survive this turn with the chosen timing? */
static void G_BotSoakCornerRecord(qboolean ok)
{
	sqlite3_stmt *stmt = NULL;
	char map[MAX_QPATH];
	const char *sql[2] = {
		"INSERT OR IGNORE INTO throwcorner VALUES (?1, ?2, ?3, ?4, ?5, ?6, 0, 0)",
		"UPDATE throwcorner SET n = n + 1, ok = ok + ?7 "
			"WHERE map = ?1 AND cx = ?2 AND cy = ?3 AND cz = ?4 AND dir = ?5 AND option = ?6"
	};
	int i;

	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	for (i = 0; i < 2; i++)
	{
		if (sqlite3_prepare_v2(soak.db, sql[i], -1, &stmt, NULL) != SQLITE_OK)
			return;
		G_BotSoakCornerBind(stmt, map);
		sqlite3_bind_int(stmt, 6, soak.thr.cornerOption);
		if (i)
			sqlite3_bind_int(stmt, 7, ok);
		sqlite3_step(stmt);
		sqlite3_finalize(stmt);
		stmt = NULL;
	}
}

/* The next turn on the path, including the turn back at its end; returns the distance to it. */
static float G_BotSoakNextCorner(const vec3_t origin, vec3_t corner, float *inYaw, float *outYaw)
{
	vec3_t delta;
	float length;
	int i;

	if (soak.thr.next >= soak.thr.count)
		return -1.0f;
	*inYaw = G_BotSoakSegmentYaw();
	length = G_BotSoakToNext(origin, delta);
	for (i = soak.thr.next; i < soak.thr.count && length < BOTSOAK_CORNER_SIGHT; i++)
	{
		if (i == soak.thr.count - 1)
			*outYaw = *inYaw + 180.0f;
		else
		{
			VectorSubtract(soak.thr.path[i + 1], soak.thr.path[i], delta);
			*outYaw = vectoyaw(delta);
		}
		if (fabsf(AngleNormalize180(*outYaw - *inYaw)) >= BOTSOAK_CORNER_TURN)
		{
			VectorCopy(soak.thr.path[i], corner);
			return length;
		}
		if (i < soak.thr.count - 1)
			length += sqrtf(delta[0] * delta[0] + delta[1] * delta[1]);
	}
	return -1.0f;
}

static float G_BotSoakBladeDistance(const playerState_t *ps)
{
	vec3_t eye;

	VectorCopy(ps->origin, eye);
	eye[2] += ps->viewheight;
	return Distance(eye, g_entities[ps->saberEntityNum].r.currentOrigin);
}

/* Bring the blade home before a turn, then send it down the new line. */
static void G_BotSoakCornerStep(const playerState_t *ps)
{
	const float blade = G_BotSoakBladeDistance(ps);
	vec3_t corner, delta;
	float distance, inYaw, outYaw;
	int i;

	if (soak.thr.cornerState == BOTSOAK_CORNER_NONE || soak.thr.cornerState == BOTSOAK_CORNER_CLEAR)
	{
		distance = G_BotSoakNextCorner(ps->origin, corner, &inYaw, &outYaw);
		if (soak.thr.cornerState == BOTSOAK_CORNER_CLEAR)
		{
			/* a close following turn ends this one early */
			if (level.time - soak.thr.cornerPassed < BOTSOAK_CORNER_CLEAR_MS &&
				(distance < 0.0f || distance > 256.0f))
				return;
			G_BotSoakCornerRecord(qtrue);
			soak.thr.cornerState = BOTSOAK_CORNER_NONE;
		}
		if (distance < 0.0f)
			return;
		VectorCopy(corner, soak.thr.corner);
		for (i = 0; i < 3; i++)
			soak.thr.cornerKey[i] = (int)floorf(corner[i] / 64.0f);
		soak.thr.cornerKey[3] = BotSoak_Octant(inYaw) * 8 + BotSoak_Octant(outYaw);
		soak.thr.cornerOption = G_BotSoakCornerPick();
		soak.thr.cornerPassed = soak.thr.cornerWait = 0;
		soak.thr.cornerState = BOTSOAK_CORNER_APPROACH;
	}

	if (!soak.thr.cornerPassed && VectorCompare(soak.thr.path[soak.thr.next - 1], soak.thr.corner))
		soak.thr.cornerPassed = level.time;
	VectorSubtract(soak.thr.corner, ps->origin, delta);
	delta[2] = 0.0f;
	distance = VectorLength(delta);
	if (soak.thr.cornerState == BOTSOAK_CORNER_APPROACH)
	{
		if (!soak.thr.cornerPassed && !BotSoak_CornerRecall(distance, blade,
			BotSoak_CornerMargin(soak.thr.cornerOption)))
			return;
		soak.thr.cornerState = BOTSOAK_CORNER_PULL;
	}
	if (soak.thr.cornerPassed)
	{
		if (blade <= BOTSOAK_CORNER_HOME || level.time - soak.thr.cornerPassed >= BOTSOAK_CORNER_WAIT_MS)
			soak.thr.cornerState = BOTSOAK_CORNER_CLEAR;
	}
	else if (!soak.thr.cornerWait && distance < BOTSOAK_CORNER_STOP && blade > BOTSOAK_CORNER_HOME)
	{
		soak.thr.cornerWait = level.time + BOTSOAK_CORNER_WAIT_MS;
		soak.thr.stuckTime += BOTSOAK_CORNER_WAIT_MS;
	}
}

static void G_BotSoakThrowStart(void)
{
	int i, pass, candidate = -1;
	botSoakPair_t *owner = NULL;

	soak.thr.retryTime = level.time + 1000;
	/* Prefer a free bot; if necessary reclaim one from a scripted pair, never a normal fight. */
	for (pass = 0; pass < 2 && candidate < 0; pass++)
	{
		for (i = 0; i < level.maxclients; i++)
		{
			const int n = (soak.thr.bot + i) % level.maxclients;
			botSoakPair_t *pair = G_BotSoakPairOf(n);

			if (!G_BotSoakThrowFit(n) || G_BotSoakThrowerOf(n) ||
				g_entities[n].client->ps.saberInFlight ||
				(!pass && pair) || (pass && (!pair || pair->state == BOTSOAK_FIGHT)))
				continue;
			candidate = n;
			owner = pair;
			break;
		}
	}
	if (candidate < 0 || !G_BotSoakBuildPath())
		return;
	if (owner)
		G_BotSoakReleasePair(owner, "abort_throw_reclaim", candidate);
	soak.thr.bot = candidate;
	soak.thr.next = 1;
	soak.thr.done = 0.0f;
	soak.thr.viewYaw = G_BotSoakSegmentYaw();
	G_BotSoakPlacement(soak.thr.bot, BOTSOAK_PLACEMENT_THROW, soak.thr.path[0], 0);
	G_BotSoakPlace(soak.thr.bot, soak.thr.path[0], soak.thr.viewYaw);
	/* a self duel: nobody else can touch it; force type so the saber can be thrown */
	G_BotSoakStartDuel(soak.thr.bot, soak.thr.bot, 1);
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
	/* aim offsets cover every side of the line; the learned scores pick what keeps the blade out */
	soak.thr.cornerState = BOTSOAK_CORNER_NONE;
	soak.thr.option = Q_irand(0, 4) ? BotSoak_PickThrow(soak.throwStats[soak.thr.ctx], Q_flrand(0.0f, 1.0f)) :
		Q_irand(0, BOTSOAK_THROW_OPTIONS - 1);
	while (!BotSoak_ThrowEligible(soak.throwStats[soak.thr.ctx], soak.thr.option))
		soak.thr.option = Q_irand(0, BOTSOAK_THROW_OPTIONS - 1);
	BotSoak_ThrowOption(soak.thr.option, &soak.thr.params);
	G_BotSoakFarPoints(ent->client->ps.origin);
	ent->client->ps.fd.forcePower = ent->client->ps.fd.forcePowerMax;
	ent->client->ps.saberHolstered = 0;
	soak.thr.state = BOTSOAK_LAUNCH;
	soak.thr.stateTime = level.time;
}

static void G_BotSoakThrowFinish(int aliveMs, qboolean completed, qboolean early)
{
	botSoakThrowStat_t *stat = &soak.throwStats[soak.thr.ctx][soak.thr.option];
	float progress = G_BotSoakProgress(g_entities[soak.thr.bot].client->ps.origin) - soak.thr.launchProgress;

	soak.thr.state = BOTSOAK_RECOVER;
	soak.thr.stateTime = level.time;
	if (progress < 0.0f)
		progress = 0.0f;
	stat->n++;
	stat->score += BotSoak_ThrowScore(aliveMs, completed, progress);
	stat->aliveMs += aliveMs;
	stat->progress += (int)progress;
	stat->early += early ? 1 : 0;
	soak.throwDirty[soak.thr.ctx][soak.thr.option] = qtrue;
	G_BotSoakCount(&soak.throwTrials);
}

static void G_BotSoakThrowStop(void)
{
	if (soak.thr.state != BOTSOAK_IDLE)
		G_BotSoakEndDuel(soak.thr.bot);
	soak.thr.state = BOTSOAK_IDLE;
}

static void G_BotSoakThrowStep(void)
{
	const gentity_t *ent;
	const playerState_t *ps;
	vec3_t delta;
	float progress;
	int elapsed;

	if (soak.thr.state == BOTSOAK_IDLE)
	{
		if (level.time >= soak.thr.retryTime)
			G_BotSoakThrowStart();
		return;
	}
	ent = &g_entities[soak.thr.bot];
	if (!ent->inuse || !ent->client || !G_BotSoakDuel(soak.thr.bot))
	{
		G_BotSoakThrowStop();
		return;
	}
	ps = &ent->client->ps;
	elapsed = level.time - soak.thr.stateTime;
	if (ent->health <= 0)
	{
		if (soak.thr.state == BOTSOAK_RUN)
			G_BotSoakThrowFinish(elapsed, qfalse, qtrue);
		G_BotSoakThrowStop();
		return;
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
			G_BotSoakThrowStop();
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
			G_BotSoakThrowStop();
			soak.thr.bot = (soak.thr.bot + 1) % level.maxclients;
		}
		break;
	case BOTSOAK_RUN:
		if (!ps->saberInFlight || ps->saberEntityNum <= 0 ||
			g_entities[ps->saberEntityNum].think == saberBackToOwner)
		{
			const qboolean completed = elapsed >= BOTSOAK_RUN_MS - 100 ? qtrue : qfalse;

			if (!completed && soak.thr.cornerState >= BOTSOAK_CORNER_PULL)
				G_BotSoakCornerRecord(qfalse);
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
		G_BotSoakCornerStep(ps);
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
		{
			G_BotSoakThrowStop();
			soak.thr.retryTime = level.time;
		}
		break;
	default:
		break;
	}
}

static void G_BotSoakThrowFrame(qboolean humans)
{
	int i, wanted = 0;

	if ((bot_soakprogram.integer & BOTSOAK_PROGRAM_THROW) && soak.db && !level.intermissiontime && !humans &&
		!(bot_soak_trials.integer > 0 && soak.throwTrials >= bot_soak_trials.integer))
	{
		wanted = bot_soak_throwers.integer;
		if (wanted > BOTSOAK_MAX_THROWERS)
			wanted = BOTSOAK_MAX_THROWERS;
	}
	for (i = 0; i < BOTSOAK_MAX_THROWERS; i++)
	{
		const botSoakState_t previous = soak.throwers[i].state;

		soak.thr = soak.throwers[i];
		if (i < wanted)
		{
			G_BotSoakThrowStep();
			/* Restart a completed throw before arena pairs can claim its bot. */
			if (previous == BOTSOAK_RECOVER && soak.thr.state == BOTSOAK_IDLE)
			{
				soak.throwers[i] = soak.thr;
				G_BotSoakThrowStep();
			}
		}
		else
			G_BotSoakThrowStop();
		soak.throwers[i] = soak.thr;
	}
}

/* Trials and successes of every entry tried so far from this route start. */
void G_BotSoakEntryStats(const vec3_t start, const vec3_t node, int *n, int *ok)
{
	sqlite3_stmt *stmt = NULL;
	char map[MAX_QPATH];

	memset(n, 0, sizeof(int) * BOTSOAK_ENTRY_OFFSETS);
	memset(ok, 0, sizeof(int) * BOTSOAK_ENTRY_OFFSETS);
	G_BotSoakLoad();
	if (!soak.db)
		return;
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	if (sqlite3_prepare_v2(soak.db, "SELECT option, n, ok FROM route_entry WHERE map = ?1 AND sx = ?2 "
		"AND sy = ?3 AND sz = ?4 AND nx = ?5 AND ny = ?6", -1, &stmt, NULL) != SQLITE_OK)
		return;
	sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(stmt, 2, (int)start[0]);
	sqlite3_bind_int(stmt, 3, (int)start[1]);
	sqlite3_bind_int(stmt, 4, (int)start[2]);
	sqlite3_bind_int(stmt, 5, (int)node[0]);
	sqlite3_bind_int(stmt, 6, (int)node[1]);
	while (sqlite3_step(stmt) == SQLITE_ROW)
	{
		const int option = sqlite3_column_int(stmt, 0);

		if (option >= 0 && option < BOTSOAK_ENTRY_OFFSETS)
		{
			n[option] = sqlite3_column_int(stmt, 1);
			ok[option] = sqlite3_column_int(stmt, 2);
		}
	}
	sqlite3_finalize(stmt);
}

/* Result of one route entry trial; reason says why it earned nothing. */
void G_BotSoakEntryRecord(const vec3_t start, const vec3_t node, int option, int nodes, int ms, int reason)
{
	char map[MAX_QPATH];
	int entryStart[3], entryNode[2], rc;

	G_BotSoakLoad();
	if (!soak.db)
		return;
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	entryStart[0] = (int)start[0];
	entryStart[1] = (int)start[1];
	entryStart[2] = (int)start[2];
	entryNode[0] = (int)node[0];
	entryNode[1] = (int)node[1];
	rc = BotSoak_RecordEntrySql(soak.db, map, entryStart, entryNode, option, nodes, ms, reason,
		BOTSOAK_ENTRY_REACHED, BOTSOAK_ENTRY_NOSTART);
	if (rc != SQLITE_OK)
		trap->Print("botsoak: failed to record route entry (SQLite %d: %s)\n", rc, sqlite3_errstr(rc));
}

void G_BotSoakConnectorRecord(int fromId, int fromAt, int toId, int toAt, qboolean success, qboolean soakActive)
{
	int from[2], to[2], rc;

	G_BotSoakLoad();
	if (!soak.db)
		return;
	from[0] = fromId;
	from[1] = fromAt;
	to[0] = toId;
	to[1] = toAt;
	rc = BotSoak_RecordConnectorSql(soak.db, soak.runId, level.time, from, to, success, soakActive);
	if (rc != SQLITE_OK)
		trap->Print("botsoak: failed to record route connector (SQLite %d: %s)\n", rc, sqlite3_errstr(rc));
}

/* One live hop touchdown; sums of forward, lateral, vertical, speed and heading error. */
void G_BotSoakLandingRecord(const vec3_t start, int hop, int speedContext, int missed, const float *error)
{
	sqlite3_stmt *stmt = NULL;
	char map[MAX_QPATH];
	const char *sql[2] = {
		"INSERT OR IGNORE INTO route_landing VALUES (?1, ?2, ?3, ?4, ?5, ?6, 0, 0, 0, 0, 0, 0, 0)",
		"UPDATE route_landing SET n = n + 1, misses = misses + ?7, forward = forward + ?8, "
			"lateral = lateral + ?9, vertical = vertical + ?10, speed = speed + ?11, heading = heading + ?12 "
			"WHERE map = ?1 AND sx = ?2 AND sy = ?3 AND sz = ?4 AND hop = ?5 AND ctx = ?6"
	};
	int i, j;

	G_BotSoakLoad();
	if (!soak.db)
		return;
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	for (i = 0; i < 2; i++)
	{
		if (sqlite3_prepare_v2(soak.db, sql[i], -1, &stmt, NULL) != SQLITE_OK)
			return;
		sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
		sqlite3_bind_int(stmt, 2, (int)start[0]);
		sqlite3_bind_int(stmt, 3, (int)start[1]);
		sqlite3_bind_int(stmt, 4, (int)start[2]);
		sqlite3_bind_int(stmt, 5, hop);
		sqlite3_bind_int(stmt, 6, speedContext);
		if (i)
		{
			sqlite3_bind_int(stmt, 7, missed != 0);
			for (j = 0; j < 5; j++)
				sqlite3_bind_double(stmt, 8 + j, error[j]);
		}
		sqlite3_step(stmt);
		sqlite3_finalize(stmt);
		stmt = NULL;
	}
}

static void G_BotSoakBindHop(sqlite3_stmt *stmt, const char *map, const vec3_t start,
	int hop, int speedContext)
{
	sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(stmt, 2, (int)start[0]);
	sqlite3_bind_int(stmt, 3, (int)start[1]);
	sqlite3_bind_int(stmt, 4, (int)start[2]);
	sqlite3_bind_int(stmt, 5, hop);
	sqlite3_bind_int(stmt, 6, speedContext);
}

/* One attempt of a hop variant; keyed by the parent route start, hop and speed context. */
void G_BotSoakVariantRecord(const vec3_t start, int hop, int speedContext, int option, int ok)
{
	sqlite3_stmt *stmt = NULL;
	char map[MAX_QPATH];
	const char *sql[2] = {
		"INSERT OR IGNORE INTO route_variant VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, 0, 0)",
		"UPDATE route_variant SET n = n + 1, ok = ok + ?8 "
			"WHERE map = ?1 AND sx = ?2 AND sy = ?3 AND sz = ?4 AND hop = ?5 AND ctx = ?6 AND option = ?7"
	};
	int i;

	G_BotSoakLoad();
	if (!soak.db)
		return;
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	for (i = 0; i < 2; i++)
	{
		if (sqlite3_prepare_v2(soak.db, sql[i], -1, &stmt, NULL) != SQLITE_OK)
			return;
		G_BotSoakBindHop(stmt, map, start, hop, speedContext);
		sqlite3_bind_int(stmt, 7, option);
		if (i)
			sqlite3_bind_int(stmt, 8, ok != 0);
		sqlite3_step(stmt);
		sqlite3_finalize(stmt);
		stmt = NULL;
	}
}

int G_BotSoakVariantPick(const vec3_t start, int hop, int speedContext, int trial)
{
	sqlite3_stmt *stmt = NULL;
	char map[MAX_QPATH];
	int n[BOTSOAK_VARIANTS] = { 0 }, ok[BOTSOAK_VARIANTS] = { 0 };

	G_BotSoakLoad();
	if (!soak.db || sqlite3_prepare_v2(soak.db, "SELECT option, n, ok FROM route_variant "
		"WHERE map = ?1 AND sx = ?2 AND sy = ?3 AND sz = ?4 AND hop = ?5 AND ctx = ?6",
		-1, &stmt, NULL) != SQLITE_OK)
		return 0;
	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	G_BotSoakBindHop(stmt, map, start, hop, speedContext);
	while (sqlite3_step(stmt) == SQLITE_ROW)
	{
		const int option = sqlite3_column_int(stmt, 0);

		if (option >= 0 && option < BOTSOAK_VARIANTS)
		{
			n[option] = sqlite3_column_int(stmt, 1);
			ok[option] = sqlite3_column_int(stmt, 2);
		}
	}
	sqlite3_finalize(stmt);
	return BotSoak_PickVariant(n, ok, trial);
}

static void G_BotSoakSightRecord(const botSoakSight_t *sight, qboolean regained, int ms)
{
	sqlite3_stmt *stmt = NULL;
	char map[MAX_QPATH];
	const char *sql[2] = {
		"INSERT OR IGNORE INTO los VALUES (?1, ?2, ?3, ?4, ?5, 0, 0, 0)",
		"UPDATE los SET n = n + 1, regained = regained + ?6, regain_ms = regain_ms + ?7 "
			"WHERE map = ?1 AND cx = ?2 AND cy = ?3 AND cz = ?4 AND octant = ?5"
	};
	int i;

	trap->Cvar_VariableStringBuffer("mapname", map, sizeof(map));
	for (i = 0; i < 2; i++)
	{
		if (sqlite3_prepare_v2(soak.db, sql[i], -1, &stmt, NULL) != SQLITE_OK)
			return;
		sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
		sqlite3_bind_int(stmt, 2, BotSoak_Cell(sight->seenOrigin[0]));
		sqlite3_bind_int(stmt, 3, BotSoak_Cell(sight->seenOrigin[1]));
		sqlite3_bind_int(stmt, 4, BotSoak_Cell(sight->seenOrigin[2]));
		sqlite3_bind_int(stmt, 5, BotSoak_Octant(sight->seenYaw));
		if (i)
		{
			sqlite3_bind_int(stmt, 6, regained);
			sqlite3_bind_int(stmt, 7, regained ? ms : 0);
		}
		sqlite3_step(stmt);
		sqlite3_finalize(stmt);
		stmt = NULL;
	}
}

static qboolean G_BotSoakSightAlive(int clientNum)
{
	const gentity_t *ent = &g_entities[clientNum];

	return (ent->inuse && ent->client && ent->client->pers.connected == CON_CONNECTED &&
		ent->client->sess.sessionTeam != TEAM_SPECTATOR && ent->health > 0 &&
		!G_BotSoakOwns(clientNum)) ? qtrue : qfalse;
}

/* The duel partner, or a bot's current enemy. */
static int G_BotSoakOpponent(int clientNum)
{
	const gentity_t *ent = &g_entities[clientNum];

	if (ent->client->ps.duelInProgress)
		return ent->client->ps.duelIndex;
	if (G_BotSoakIsBot(ent) && botstates[clientNum] && botstates[clientNum]->currentEnemy)
		return botstates[clientNum]->currentEnemy->s.number;
	return -1;
}

/* Passive: watches real play, so it runs whether or not humans are on. */
static void G_BotSoakSightFrame(void)
{
	int i;

	if (!(bot_soakprogram.integer & BOTSOAK_PROGRAM_LOS) || level.intermissiontime)
	{
		memset(soak.sight, 0, sizeof(soak.sight));
		return;
	}
	if (level.time < soak.sightTime)
		return;
	soak.sightTime = level.time + BOTSOAK_LOS_SAMPLE_MS;
	G_BotSoakLoad();
	if (!soak.db)
		return;
	for (i = 0; i < level.maxclients; i++)
	{
		botSoakSight_t *sight = &soak.sight[i];
		const gentity_t *other;
		int target;
		vec3_t eye;
		trace_t tr;

		target = G_BotSoakSightAlive(i) ? G_BotSoakOpponent(i) : -1;
		/* giving up on a hidden, living opponent is an escape too */
		if (sight->hiddenSince && sight->target != target + 1 && G_BotSoakSightAlive(i) &&
			G_BotSoakSightAlive(sight->target - 1))
			G_BotSoakSightRecord(sight, qfalse, 0);
		if (target < 0 || target >= level.maxclients || target == i || !G_BotSoakSightAlive(target))
		{
			memset(sight, 0, sizeof(*sight));
			continue;
		}
		if (sight->target != target + 1)
		{
			memset(sight, 0, sizeof(*sight));
			sight->target = target + 1;
		}
		other = &g_entities[target];
		VectorCopy(g_entities[i].client->ps.origin, eye);
		eye[2] += g_entities[i].client->ps.viewheight;
		trap->Trace(&tr, eye, NULL, NULL, other->client->ps.origin, i, MASK_SOLID, qfalse, 0, 0);
		if (tr.fraction >= 1.0f && Distance(eye, other->client->ps.origin) < BOTSOAK_LOS_RANGE)
		{
			if (sight->hiddenSince)
			{
				G_BotSoakSightRecord(sight, qtrue, level.time - sight->hiddenSince);
				sight->hiddenSince = 0;
				sight->seenSince = 0;
			}
			if (!sight->seenSince)
				sight->seenSince = level.time;
			VectorCopy(other->client->ps.origin, sight->seenOrigin);
			sight->seenYaw = vectoyaw(other->client->ps.velocity);
		}
		else if (sight->hiddenSince)
		{
			if (level.time - sight->hiddenSince >= BOTSOAK_LOS_REGAIN_MS)
			{
				G_BotSoakSightRecord(sight, qfalse, 0);
				sight->hiddenSince = sight->seenSince = 0;
			}
		}
		else if (sight->seenSince && level.time - sight->seenSince >= BOTSOAK_LOS_SEEN_MS)
			sight->hiddenSince = level.time;
		else
			sight->seenSince = 0;
	}
}

void G_BotSoakFrame(void)
{
	qboolean humans;

	if (bot_soakprogram.integer & (BOTSOAK_ARENA_LABS | BOTSOAK_PROGRAM_THROW))
		G_BotSoakLoad();
	humans = G_BotSoakHumanPlaying();
	/* Throwers claim bots first; arena pairs and route soak use the remainder. */
	G_BotSoakThrowFrame(humans);
	G_BotSoakArenaFrame(humans);
	G_BotSoakStatus();
	G_BotSoakSightFrame();
	/* every few seconds, even mid trial, so a crash loses little */
	if (soak.unflushed && level.time >= soak.flushRetryTime)
		G_BotSoakFlush();
}

static qboolean G_BotSoakThrowClearance(const playerState_t *ps, float yaw, float pitch, float distance)
{
	vec3_t start, end, angles, forward, mins, maxs;
	trace_t tr;

	VectorCopy(ps->origin, start);
	start[2] += ps->viewheight;
	if (ps->saberInFlight && ps->saberEntityNum > 0)
		VectorCopy(g_entities[ps->saberEntityNum].r.currentOrigin, start);
	VectorSet(mins, SABERMINS_X, SABERMINS_Y, SABERMINS_Z);
	VectorSet(maxs, SABERMAXS_X, SABERMAXS_Y, SABERMAXS_Z);
	VectorSet(angles, pitch, yaw, 0.0f);
	AngleVectors(angles, forward, NULL, NULL);
	VectorMA(start, distance, forward, end);
	trap->Trace(&tr, start, mins, maxs, end, ps->clientNum, MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
	return !tr.startsolid && tr.fraction >= 1.0f;
}

/* Whether the blade can rise along a raised view without meeting a ceiling or wall soon. */
static qboolean G_BotSoakThrowHeadroom(const playerState_t *ps, float yaw, float pitch)
{
	return G_BotSoakThrowClearance(ps, yaw, pitch, 256.0f);
}

static qboolean G_BotSoakArenaMoveSafe(const playerState_t *ps, float yaw, int forwardMove, int rightMove)
{
	vec3_t angles, forward, right, direction, middle, ahead, floor, mins, maxs;
	float groundZ;
	trace_t tr;

	if (!forwardMove && !rightMove)
		return qtrue;
	groundZ = ps->origin[2];
	if (ps->groundEntityNum == ENTITYNUM_NONE)
	{
		if (!G_BotSoakFloorDepth(ps->origin, ps->origin[2], 128.0f, floor))
			return qfalse;
		groundZ = floor[2];
	}
	VectorSet(angles, 0.0f, yaw, 0.0f);
	AngleVectors(angles, forward, right, NULL);
	VectorScale(forward, (float)forwardMove, direction);
	VectorMA(direction, (float)rightMove, right, direction);
	if (VectorNormalize(direction) < 1.0f)
		return qfalse;
	VectorMA(ps->origin, 24.0f, direction, middle);
	VectorMA(ps->origin, 48.0f, direction, ahead);
	G_BotSoakStandMins(mins, maxs);
	trap->Trace(&tr, ps->origin, mins, maxs, ahead, ps->clientNum,
		MASK_PLAYERSOLID & ~CONTENTS_BODY, qfalse, 0, 0);
	return !tr.startsolid && !tr.allsolid && tr.fraction >= 1.0f &&
		G_BotSoakFloor(middle, groundZ, floor) && fabsf(floor[2] - groundZ) <= 18.0f &&
		G_BotSoakFloor(ahead, groundZ, floor) && fabsf(floor[2] - groundZ) <= 18.0f;
}

static qboolean G_BotSoakTossSteerSafe(const playerState_t *ps, int enemy, float yaw, float pitch,
	qboolean cutThrough)
{
	vec3_t angles, eye, forward, farPoint, flightEnd, mins, maxs;
	float distance, horizon;
	trace_t viewTrace, flightTrace;
	const gentity_t *saber;

	if (ps->saberEntityNum <= 0 || ps->saberEntityNum >= ENTITYNUM_WORLD)
		return qfalse;
	saber = &g_entities[ps->saberEntityNum];
	if (!saber->inuse)
		return qfalse;
	VectorSet(angles, pitch, yaw, 0.0f);
	VectorCopy(ps->origin, eye);
	eye[2] += ps->viewheight;
	AngleVectors(angles, forward, NULL, NULL);
	VectorMA(eye, 4096.0f, forward, farPoint);
	trap->Trace(&viewTrace, eye, NULL, NULL, farPoint, ps->clientNum,
		ps->fd.forcePowerLevel[FP_SABERTHROW] >= FORCE_LEVEL_3 ? MASK_PLAYERSOLID : MASK_SOLID,
		qfalse, 0, 0);
	VectorSubtract(viewTrace.endpos, saber->r.currentOrigin, forward);
	distance = VectorNormalize(forward);
	horizon = 500.0f * NewBotAI_SaberThrowSteerCadence(ps->fd.forcePowerLevel[FP_SABERTHROW]) * 0.001f + 48.0f;
	if (distance > horizon)
		distance = horizon;
	VectorMA(saber->r.currentOrigin, distance, forward, flightEnd);
	VectorSet(mins, -24.0f, -24.0f, -8.0f);
	VectorSet(maxs, 24.0f, 24.0f, 8.0f);
	trap->Trace(&flightTrace, saber->r.currentOrigin, mins, maxs, flightEnd, ps->clientNum,
		MASK_PLAYERSOLID, qfalse, 0, 0);
	return NewBotAI_SaberThrowTraceSafe(viewTrace.startsolid || viewTrace.allsolid,
		flightTrace.startsolid || flightTrace.allsolid, flightTrace.fraction < 1.0f,
		flightTrace.entityNum == enemy, cutThrough ? NEWBOTAI_THROW_CUT_THROUGH : NEWBOTAI_THROW_BYPASS) ?
		qtrue : qfalse;
}

static void G_BotSoakTossCommand(botSoakPair_t *pair, int slot, const playerState_t *self,
	const playerState_t *other, int time, float yaw, botSoakInput_t *input, usercmd_t *cmd,
	botSoakStepTrace_t *stepTrace)
{
	float launchPitch, speed, targetPitch;
	int delay, dt;
	qboolean cutThrough = qfalse, moveSafe;

	BotSoak_TossParameters(pair->tossOption[slot], pair->distance, &launchPitch, &delay, &speed);
	if (pair->tossLastMs[slot] < 0 || input->tossMs < pair->tossLastMs[slot])
	{
		vec3_t angles;

		pair->tossPitch[slot] = launchPitch;
		pair->tossBypassTime[slot] = -1;
		pair->tossLastTime[slot] = time;
		pair->tossArmed[slot] = !self->saberInFlight;
		pair->tossCurrentLaunched[slot] = qfalse;
		pair->tossDirect[slot] = qfalse;
		pair->tossFlipStart[slot] = pair->match.observedFlip[slot];
		VectorSet(angles, 0.0f, yaw, 0.0f);
		AngleVectors(angles, pair->tossAxis[slot], NULL, NULL);
	}
	dt = time - pair->tossLastTime[slot];
	if (dt < 0 || dt > 250)
		dt = 0;
	pair->tossLastTime[slot] = time;
	pair->tossLastMs[slot] = input->tossMs;
	if (!bot_forcepowers.integer || (g_forcePowerDisable.integer & (1 << FP_SABERTHROW)) ||
		!(self->fd.forcePowersKnown & (1 << FP_SABERTHROW)) ||
		self->fd.forcePowerLevel[FP_SABERTHROW] < FORCE_LEVEL_2)
	{
		input->throwSaber = input->kicking = 0;
		pair->match.tossBlocked[slot] = 1;
		return;
	}
	moveSafe = G_BotSoakArenaMoveSafe(self, yaw, 127, 0);
	if (!moveSafe)
	{
		input->forward = input->right = input->kicking = 0;
		pair->match.tossBlocked[slot] = 1;
		if (stepTrace)
			stepTrace->blocked |= BOTSOAK_STEP_BLOCK_MOVEMENT;
	}
	if (!pair->tossArmed[slot])
	{
		if (self->saberInFlight)
		{
			input->throwSaber = input->kicking = 0;
			return;
		}
		pair->tossArmed[slot] = qtrue;
		pair->tossFlipStart[slot] = pair->match.observedFlip[slot];
	}
	if (!self->saberInFlight)
	{
		input->kicking = 0;
		if (pair->tossCurrentLaunched[slot])
			input->throwSaber = 0;
		else
		{
			const float distance = BotSoak_TossPlanarDistance(self->origin, other->origin);
			const int exposure = BotSoak_TossExposure(
				BG_SaberInAttack(other->saberMove) || PM_SaberInStart(other->saberMove),
				BG_InKnockDown(other->legsAnim) || other->forceHandExtend == HANDEXTEND_KNOCKDOWN,
				other->saberInFlight, other->weapon != WP_SABER || other->saberHolstered == 2);

			BotSoak_TossParameters(pair->tossOption[slot], distance, &launchPitch, &delay, &speed);
			pair->tossDirect[slot] = BotSoak_TossDirect(pair->tossOption[slot], exposure) ? qtrue : qfalse;
			if (pair->tossDirect[slot])
			{
				vec3_t direction, angles;

				VectorSubtract(other->origin, self->origin, direction);
				direction[2] += 8.0f - self->viewheight;
				vectoangles(direction, angles);
				launchPitch = AngleNormalize180(angles[PITCH]);
			}
			pair->tossPitch[slot] = launchPitch;
			if (!pair->match.tossLaunched[slot])
			{
				pair->match.tossRange[slot] = distance;
				pair->match.tossLaunchPitch[slot] = launchPitch;
				pair->match.tossDirect[slot] = pair->tossDirect[slot];
				pair->match.tossExposure[slot] = exposure;
			}
			if (!self->saberCanThrow)
				input->throwSaber = 0;
			else if (!G_BotSoakThrowClearance(self, yaw, launchPitch,
				BotSoak_TossClearanceDistance(pair->tossDirect[slot], distance)))
			{
				input->throwSaber = 0;
				pair->match.tossBlocked[slot] = 1;
			}
		}
	}
	else
	{
		const gentity_t *saber = self->saberEntityNum > 0 && self->saberEntityNum < ENTITYNUM_WORLD ?
			&g_entities[self->saberEntityNum] : NULL;

		pair->tossCurrentLaunched[slot] = qtrue;
		pair->match.tossLaunched[slot] = 1;
		input->kicking = BotSoak_TossKickWanted(input->tossMs, 1, moveSafe,
			pair->match.observedFlip[slot] > pair->tossFlipStart[slot]);
		if (saber && saber->inuse)
		{
			vec3_t fromTarget;
			float pastTarget, lateral;

			VectorSubtract(saber->r.currentOrigin, other->origin, fromTarget);
			pastTarget = DotProduct(pair->tossAxis[slot], fromTarget);
			lateral = pair->tossAxis[slot][0] * fromTarget[1] -
				pair->tossAxis[slot][1] * fromTarget[0];
			if (!pair->tossDirect[slot] && pair->tossBypassTime[slot] < 0 &&
				BotSoak_TossBypassed(pastTarget, lateral,
				saber->r.currentOrigin[2], g_entities[pair->bot[!slot]].r.absmax[2]))
			{
				pair->tossBypassTime[slot] = time;
				pair->match.tossBypassed[slot] = 1;
			}
		}
		cutThrough = BotSoak_TossCutThrough(pair->tossDirect[slot],
			pair->tossBypassTime[slot], time, delay) ? qtrue : qfalse;
		if (cutThrough)
		{
			vec3_t eye, target, direction, angles;

			VectorCopy(self->origin, eye);
			eye[2] += self->viewheight;
			VectorCopy(other->origin, target);
			target[2] += pair->tossDirect[slot] ? 8.0f : -18.0f;
			VectorSubtract(target, eye, direction);
			vectoangles(direction, angles);
			targetPitch = AngleNormalize180(angles[PITCH]);
			pair->tossPitch[slot] = BotSoak_TurnToward(pair->tossPitch[slot], targetPitch, speed * dt * 0.001f);
		}
		if (!G_BotSoakTossSteerSafe(self, pair->bot[!slot], yaw, pair->tossPitch[slot], cutThrough))
		{
			input->throwSaber = input->kicking = 0;
			pair->match.tossBlocked[slot] = 1;
		}
	}
	cmd->angles[PITCH] = ANGLE2SHORT(pair->tossPitch[slot]) - self->delta_angles[PITCH];
}

static void G_BotSoakThrowCommand(usercmd_t *cmd, int time)
{
	const playerState_t *self = &g_entities[soak.thr.bot].client->ps;
	int dt = time - soak.thr.commandTime, forward, right, elapsed, step;
	float desired;
	vec3_t delta, ahead, floor;

	soak.thr.commandTime = time;
	if (dt < 0 || dt > 100)
		dt = 0;
	if ((soak.thr.state == BOTSOAK_LAUNCH || soak.thr.state == BOTSOAK_RUN) && soak.thr.next < soak.thr.count)
	{
		const float travel = G_BotSoakSegmentYaw();
		float pitch = soak.thr.params.pitch, turnRate = soak.thr.params.turnRate;
		qboolean cornering;

		elapsed = soak.thr.state == BOTSOAK_RUN ? level.time - soak.thr.stateTime : 0;
		cornering = (soak.thr.state == BOTSOAK_RUN && soak.thr.cornerState >= BOTSOAK_CORNER_PULL) ?
			qtrue : qfalse;
		desired = BotSoak_ThrowAimYaw(&soak.thr.params, elapsed, travel, soak.thr.farYaw);
		if (cornering)
			turnRate = 3600.0f;
		if (cornering && soak.thr.cornerState == BOTSOAK_CORNER_PULL && self->saberInFlight)
		{
			/* the blade flies along the view ray, so looking directly away from it pulls it home */
			vec3_t eye, away, angles;

			VectorCopy(self->origin, eye);
			eye[2] += self->viewheight;
			VectorSubtract(eye, g_entities[self->saberEntityNum].r.currentOrigin, away);
			desired = soak.thr.viewYaw;
			if (VectorLengthSquared(away) > 32.0f * 32.0f)
			{
				vectoangles(away, angles);
				desired = angles[YAW];
				pitch = AngleNormalize180(angles[PITCH]);
			}
		}
		soak.thr.viewYaw = BotSoak_TurnToward(soak.thr.viewYaw, desired, turnRate * dt * 0.001f);
		/* a learned raise waits for headroom, e.g. until a low hallway opens into a room */
		if (!(cornering && soak.thr.cornerState == BOTSOAK_CORNER_PULL) &&
			pitch < BOTSOAK_THROW_BASE_PITCH && !G_BotSoakThrowHeadroom(self, soak.thr.viewYaw, pitch))
			pitch = BOTSOAK_THROW_BASE_PITCH;
		cmd->buttons |= BUTTON_ALT_ATTACK;
		cmd->angles[PITCH] = ANGLE2SHORT(pitch) - self->delta_angles[PITCH];
		step = BotSoak_ThrowStep(&soak.thr.params, elapsed);
		if (cornering)	/* never back away with the blade round a turn; wait for it instead */
			step = level.time < soak.thr.cornerWait && !soak.thr.cornerPassed &&
				soak.thr.cornerState == BOTSOAK_CORNER_PULL ? 0 : 1;
		if (step && G_BotSoakToNext(self->origin, delta) > 1.0f)
		{
			VectorNormalize(delta);
			VectorScale(delta, (float)step, delta);	/* -1 reverses momentum */
			VectorMA(self->origin, 40.0f, delta, ahead);
			/* never step off the checked path */
			if (G_BotSoakFloor(ahead, self->origin[2], floor))
			{
				/* bots always run: walking is only for accepting honorable duels */
				BotSoak_GoalMove(vectoyaw(delta), soak.thr.viewYaw, 127, &forward, &right);
				cmd->forwardmove = forward;
				cmd->rightmove = right;
			}
		}
	}
	cmd->angles[YAW] = ANGLE2SHORT(soak.thr.viewYaw) - self->delta_angles[YAW];
}

qboolean G_BotSoakCommand(int clientNum, usercmd_t *cmd, int time)
{
	botSoakPair_t *pair;
	botSoakThrowRun_t *thrower;
	const playerState_t *self, *other;
	botSoakInput_t input;
	vec3_t toOther;
	float yaw;
	int slot;
	int chainElapsed = -1;
	qboolean swingInput = qfalse, kickInput = qfalse;
	botSoakStepTrace_t *stepTrace = NULL;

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
	thrower = G_BotSoakThrowerOf(clientNum);
	if (thrower)
	{
		soak.thr = *thrower;
		G_BotSoakThrowCommand(cmd, time);
		*thrower = soak.thr;
		return qtrue;
	}
	pair = G_BotSoakPairOf(clientNum);
	if (!pair)
		return qfalse;
	slot = clientNum == pair->bot[1];
	/* the opponent can vanish for a frame (kicked, or a human joined and bots were rebalanced) */
	if (!g_entities[pair->bot[!slot]].client)
		return qfalse;
	other = &g_entities[pair->bot[!slot]].client->ps;
	if (pair->state == BOTSOAK_RUN && !pair->saberMode && pair->option[slot] >= BOTSOAK_OPTIONS)
	{
		int token = -1;
		const int elapsed = pair->chainClock[slot].elapsed;
		const int step = BotSoak_ChainStepAt(pair->option[slot] - BOTSOAK_OPTIONS, elapsed, &token);

		if (step >= 0)
			stepTrace = &pair->match.steps[slot][step];
	}
	if (pair->state == BOTSOAK_RUN)
	{
		const qboolean flip = self->legsAnim == BOTH_FLIP_F;

		if (NewBotAI_SaberMoveAccepted(self->saberMove, pair->lastMove[slot],
			BG_SaberInAttack(self->saberMove)))
		{
			pair->match.observedSwing[slot]++;
			if (stepTrace)
				stepTrace->observed |= BOTSOAK_STEP_ACTION_SWING;
		}
		if (flip && !pair->lastFlip[slot])
		{
			pair->match.observedFlip[slot]++;
			if (stepTrace)
				stepTrace->observed |= BOTSOAK_STEP_ACTION_KICK;
		}
		if (stepTrace && self->saberInFlight && !pair->lastSaberFlight[slot])
			stepTrace->observed |= BOTSOAK_STEP_ACTION_THROW;
		pair->lastMove[slot] = self->saberMove;
		pair->lastFlip[slot] = flip;
		pair->lastSaberFlight[slot] = self->saberInFlight;
	}
	if (pair->state == BOTSOAK_RUN && !pair->saberMode && pair->option[slot] >= BOTSOAK_OPTIONS)
	{
		botSoakChainClock_t *clock = &pair->chainClock[slot];
		const int previousStep = clock->waitingStep;
		const int enemyDown = BG_InKnockDown(other->legsAnim) ||
			other->forceHandExtend == HANDEXTEND_KNOCKDOWN;

		chainElapsed = BotSoak_ChainClockTick(clock, pair->option[slot] - BOTSOAK_OPTIONS,
			time - pair->stateTime, pair->match.observedSwing[slot], enemyDown);
		if (clock->timedOut && previousStep >= 0)
			pair->match.steps[slot][previousStep].blocked |= BOTSOAK_STEP_BLOCK_SWING_TIMEOUT;
		if (clock->elapsed >= BotSoak_ChainTrialMs(pair->option[slot] - BOTSOAK_OPTIONS) &&
			(time - pair->stateTime < G_BotSoakTrialMs(pair) ||
			(pair->option[!slot] >= BOTSOAK_OPTIONS && !pair->chainClock[!slot].completed)))
		{
			clock->elapsed = chainElapsed = 0;
			clock->handledStep = -1;
		}
		{
			int token = -1;
			const int step = BotSoak_ChainStepAt(pair->option[slot] - BOTSOAK_OPTIONS, chainElapsed, &token);

			stepTrace = step >= 0 ? &pair->match.steps[slot][step] : NULL;
			if (stepTrace)
			{
				stepTrace->samples++;
				if (BG_InKnockDown(self->legsAnim) || self->forceHandExtend == HANDEXTEND_KNOCKDOWN)
					stepTrace->blocked |= BOTSOAK_STEP_BLOCK_SELF_DOWN;
				if (BotSoak_StepIsFollowup(token) && !enemyDown)
					stepTrace->blocked |= BOTSOAK_STEP_BLOCK_TARGET_UP;
			}
		}
	}
	VectorSubtract(other->origin, self->origin, toOther);
	yaw = vectoyaw(toOther);
	if (pair->saberMode && pair->state == BOTSOAK_RUN)
	{
		const int trialElapsed = time - pair->stateTime;
		const int cycle = pair->match.controlled ? 0 : trialElapsed / BOTSOAK_SABER_TRIAL_MS;
		const int elapsed = pair->match.controlled ? trialElapsed : trialElapsed % BOTSOAK_SABER_TRIAL_MS;
		const int swing = BotSoak_AdaptiveSaberSwing(pair->swing, cycle);
		botSoakSaberInput_t saber;
		botSoakSaber_t reply = pair->reply;

		if (pair->saberCycle[slot] != cycle)
		{
			pair->saberCycle[slot] = cycle;
			pair->saberCycleObserved[slot] = pair->match.observedSwing[slot];
		}
		if (!pair->match.controlled)
			reply.swing = BotSoak_AdaptiveSaberSwing(reply.swing, cycle);

		if (slot == pair->attacker)
		{
			float aimYaw, aimPitch;

			BotSoak_AttackerInput(swing, pair->attack, elapsed, &saber);
			BotSoak_AttackerAim(swing, pair->attack, elapsed, &aimYaw, &aimPitch);
			yaw += aimYaw;
			cmd->angles[PITCH] = ANGLE2SHORT(aimPitch) - self->delta_angles[PITCH];
		}
		else
			BotSoak_DefenderInput(&reply, pair->side, elapsed, &saber);
		if (!pair->match.controlled)
		{
			const int counters = slot == pair->attacker ||
				(reply.response != BOTSOAK_SABER_BACK && reply.response != BOTSOAK_SABER_SIDE);
			const int start = slot == pair->attacker ? BOTSOAK_SABER_ATTACK_MS :
				BOTSOAK_SABER_ATTACK_MS + reply.delayMs +
				(reply.response == BOTSOAK_SABER_COUNTER ? 0 : BOTSOAK_SABER_EVADE_MS);

			if (counters && BotSoak_AdaptiveSaberPress(elapsed, start,
				pair->match.observedSwing[slot] > pair->saberCycleObserved[slot],
				BG_InKnockDown(self->legsAnim) || self->forceHandExtend != HANDEXTEND_NONE ||
				self->weaponTime > 50))
			{
				BotSoak_SwingKeys(slot == pair->attacker ? swing : reply.swing, &saber);
				saber.attack = 1;
			}
			else
				saber.attack = 0;
		}
		cmd->forwardmove = saber.forward;
		cmd->rightmove = saber.right;
		if (saber.attack && self->groundEntityNum != ENTITYNUM_NONE)
		{
			cmd->buttons |= BUTTON_ATTACK;
			swingInput = qtrue;
		}
	}
	else if (!pair->saberMode && pair->state == BOTSOAK_RUN)
	{
		memset(&input, 0, sizeof(input));
		input.enemyDown = BG_InKnockDown(other->legsAnim) || other->forceHandExtend == HANDEXTEND_KNOCKDOWN;
		if (chainElapsed < 0 && !pair->match.controlled && pair->option[!slot] >= BOTSOAK_OPTIONS &&
			time - pair->stateTime >= BOTSOAK_TRIAL_MS)
			chainElapsed = (time - pair->stateTime) % BOTSOAK_TRIAL_MS;
		BotSoak_OptionInput(pair->option[slot], chainElapsed >= 0 ? chainElapsed :
			BotSoak_AdaptiveElapsed(pair->option[slot], pair->option[!slot],
				pair->match.controlled, time - pair->stateTime), &input);
		if (pair->option[slot] >= BOTSOAK_OPTIONS && pair->chainClock[slot].waitingStep >= 0)
		{
			const botSoakChainClock_t *clock = &pair->chainClock[slot];
			const int wait = time - pair->stateTime - clock->waitStart;
			int token = -1;

			BotSoak_ChainStepAt(pair->option[slot] - BOTSOAK_OPTIONS, chainElapsed, &token);
			input.swing = !BG_InKnockDown(self->legsAnim) && self->forceHandExtend == HANDEXTEND_NONE &&
				self->groundEntityNum != ENTITYNUM_NONE && self->weaponTime <= 50 &&
				(!BotSoak_StepIsFollowup(token) || input.enemyDown) &&
				wait % 200 < 100;
		}
		if (input.toss && !BG_InKnockDown(self->legsAnim) &&
			self->forceHandExtend != HANDEXTEND_KNOCKDOWN)
			G_BotSoakTossCommand(pair, slot, self, other, time, yaw, &input, cmd, stepTrace);
		else if (!input.toss)
			pair->tossLastMs[slot] = -1;
		if (BG_InKnockDown(self->legsAnim) || self->forceHandExtend == HANDEXTEND_KNOCKDOWN)
		{
			/* the scripted attack gives way to the recovery under test */
			pair->downed[slot] = qtrue;
			BotSoak_RecoveryInput(pair->recovery[slot], &input);
			input.kicking = input.pull = input.throwSaber = input.swing = 0;
			if (input.push && !pair->recoveryFired[slot])
			{
				g_entities[clientNum].client->ps.fd.forcePower = self->fd.forcePowerMax;
				cmd->generic_cmd = GENCMD_FORCE_THROW;
				pair->recoveryFired[slot] = qtrue;
			}
			input.push = 0;
			pair->pullFired[slot] = qfalse;
			if (input.jump)
				cmd->upmove = 127;
		}
		else
			pair->recoveryFired[slot] = qfalse;
		cmd->forwardmove = input.forward;
		cmd->rightmove = input.right;
		if (input.pull || input.push)
		{
			if (!pair->pullFired[slot])
			{
				/* long chains would run out of force and stop being the combination under test */
				g_entities[clientNum].client->ps.fd.forcePower =
					g_entities[clientNum].client->ps.fd.forcePowerMax;
				cmd->generic_cmd = input.pull ? GENCMD_FORCE_PULL : GENCMD_FORCE_THROW;
			}
			pair->pullFired[slot] = qtrue;
		}
		else
			pair->pullFired[slot] = qfalse;
		if (input.throwSaber)
			cmd->buttons |= BUTTON_ALT_ATTACK;
		if (input.swing && self->groundEntityNum != ENTITYNUM_NONE && !input.kicking)
		{
			if (!input.right)
			{
				int forward, right;

				NewBotAI_SaberSelectionInputs((newbotai_saber_family_t)
					(NEWBOTAI_SABER_SEQUENCE_FIRST + pair->recipe[slot]),
					pair->match.observedSwing[slot], 1, &forward, &right);
				cmd->forwardmove = forward * 127;
				cmd->rightmove = right * 127;
			}
			cmd->buttons |= BUTTON_ATTACK;
			swingInput = qtrue;
			if (input.enemyDown)	/* a swing at the floor is aimed straight down */
				cmd->angles[PITCH] = ANGLE2SHORT(89.0f) - self->delta_angles[PITCH];
		}
		/* a flipkick needs fresh jump presses, so alternate once per server frame */
		if (input.kicking)
		{
			kickInput = qtrue;
			if (time != pair->lastPulseTime[slot])
			{
				pair->lastPulseTime[slot] = time;
				pair->frame[slot]++;
			}
			if (pair->frame[slot] & 1)
				cmd->upmove = 127;
		}
	}
	if (pair->state == BOTSOAK_RUN)
	{
		if (!G_BotSoakArenaMoveSafe(self, yaw, cmd->forwardmove, cmd->rightmove))
		{
			if (stepTrace)
				stepTrace->blocked |= BOTSOAK_STEP_BLOCK_MOVEMENT;
			cmd->forwardmove = cmd->rightmove = cmd->upmove = 0;
			cmd->buttons &= ~BUTTON_ATTACK;
			swingInput = kickInput = qfalse;
		}
		if (swingInput && !pair->lastSwingInput[slot])
			pair->match.requestedSwing[slot]++;
		if (kickInput && !pair->lastKickInput[slot])
			pair->match.requestedKick[slot]++;
		pair->lastSwingInput[slot] = swingInput;
		pair->lastKickInput[slot] = kickInput;
		if (stepTrace)
		{
			if (swingInput)
				stepTrace->requested |= BOTSOAK_STEP_ACTION_SWING;
			if (kickInput)
				stepTrace->requested |= BOTSOAK_STEP_ACTION_KICK;
			if (cmd->buttons & BUTTON_ALT_ATTACK)
				stepTrace->requested |= BOTSOAK_STEP_ACTION_THROW;
			if (cmd->generic_cmd == GENCMD_FORCE_PULL || cmd->generic_cmd == GENCMD_FORCE_THROW)
				stepTrace->requested |= BOTSOAK_STEP_ACTION_FORCE;
		}
		if (swingInput && pair->option[slot] >= BOTSOAK_OPTIONS &&
			pair->chainClock[slot].waitingStep >= 0 && !pair->chainClock[slot].requested)
		{
			pair->chainClock[slot].observedAtStart = pair->match.observedSwing[slot];
			pair->chainClock[slot].requested = 1;
		}
	}
	cmd->angles[YAW] = ANGLE2SHORT(yaw) - self->delta_angles[YAW];
	return qtrue;
}

#define BOTSOAK_EXPORT_MAX_PARTS 999

typedef struct {
	fileHandle_t file;
	const char *name;
	const char *header;
	size_t bytes;
	int part;
	int rows;
	qboolean failed;
} botSoakExport_t;

static void G_BotSoakExportName(const char *name, int part, char *out, int size)
{
	if (part == 1)
		Q_strncpyz(out, name, size);
	else
		Com_sprintf(out, size, "%.*s_part%d.csv", (int)strlen(name) - 4, name, part);
}

static qboolean G_BotSoakExportRemove(const char *name, int firstPart)
{
	char partName[MAX_QPATH], path[MAX_OSPATH];
	int part;
	qboolean ok = qtrue;

	for (part = firstPart; part <= BOTSOAK_EXPORT_MAX_PARTS; part++)
	{
		G_BotSoakExportName(name, part, partName, sizeof(partName));
		G_BotSoakPath(path, sizeof(path), partName);
		if (remove(path) != 0 && errno != ENOENT)
		{
			trap->Print("exportSoak: could not remove %s: %s\n", path, strerror(errno));
			ok = qfalse;
		}
	}
	return ok;
}

static qboolean G_BotSoakExportOpen(botSoakExport_t *out)
{
	char name[MAX_QPATH];

	G_BotSoakExportName(out->name, out->part, name, sizeof(name));
	trap->FS_Open(name, &out->file, FS_WRITE);
	if (!out->file)
	{
		trap->Print("exportSoak: could not write %s\n", name);
		out->failed = qtrue;
		return qfalse;
	}
	out->bytes = strlen(out->header);
	if (trap->FS_Write(out->header, out->bytes, out->file) != (int)out->bytes)
	{
		trap->Print("exportSoak: header write failed for %s\n", name);
		out->failed = qtrue;
		return qfalse;
	}
	return qtrue;
}

static void G_BotSoakExportBegin(botSoakExport_t *out, const char *name, const char *header)
{
	memset(out, 0, sizeof(*out));
	out->name = name;
	out->header = header;
	out->part = 1;
	G_BotSoakExportOpen(out);
}

static void G_BotSoakExportRow(botSoakExport_t *out, const char *line)
{
	size_t len = strlen(line);
	size_t limit = BotSoak_ExportPartBytes(bot_trackexport_partmb.integer);

	if (out->failed)
		return;
	if (BotSoak_ExportNeedsPart(strlen(out->header), len, limit))
	{
		trap->Print("exportSoak: row exceeds part limit for %s\n", out->name);
		out->failed = qtrue;
		return;
	}
	if (BotSoak_ExportNeedsPart(out->bytes, len, limit))
	{
		trap->FS_Close(out->file);
		out->file = 0;
		if (out->part == BOTSOAK_EXPORT_MAX_PARTS)
		{
			trap->Print("exportSoak: %s exceeds the %d-part limit\n", out->name, BOTSOAK_EXPORT_MAX_PARTS);
			out->failed = qtrue;
			return;
		}
		out->part++;
		if (!G_BotSoakExportOpen(out))
			return;
	}
	if (trap->FS_Write(line, len, out->file) != (int)len)
	{
		trap->Print("exportSoak: row write failed for %s (part %d)\n", out->name, out->part);
		out->failed = qtrue;
		return;
	}
	out->bytes += len;
	out->rows++;
}

static void G_BotSoakExportEnd(botSoakExport_t *out)
{
	if (out->file)
		trap->FS_Close(out->file);
	if (!G_BotSoakExportRemove(out->name, out->failed ? 1 : out->part + 1))
		out->failed = qtrue;
	if (!out->failed)
		trap->Print("exportSoak: %d rows written to %s (%d parts, up to %d MB each)\n",
			out->rows, out->name, out->part,
			(int)(BotSoak_ExportPartBytes(bot_trackexport_partmb.integer) / 1000000));
}

static void G_BotSoakExportAttacks(void)
{
	static const char *swing[BOTSOAK_SABER_SWINGS] = { "D", "A", "W+D", "W+A" };
	static const char *style[BOTSOAK_SABER_STYLES] = {
		"none", "blue", "yellow", "red", "desann", "tavion", "dual", "staff"
	};
	botSoakExport_t out;
	const char *line;
	int ctx, code;

	line = "dist_bin,attack,attacker_style,footing,strafe,aim_yaw,motion,aim_pitch,n,wins,losses,dealt,taken,wilson_win_lb,defender_style\n";
	G_BotSoakExportBegin(&out, "botsoak_saber_attack.csv", line);
	for (ctx = 0; ctx < BOTSOAK_SABER_CTX; ctx++)
	{
		const botSoakSaberContext_t *context = soak.saberContexts[ctx];

		if (!context)
			continue;
		for (code = 0; code < BOTSOAK_ATTACKS; code++)
		{
			const botSoakStat_t *stat = &context->attackStats[code];
			int level[BOTSOAK_ATK_FACTORS];

			if (!stat->n)
				continue;
			BotSoak_AttackDecode(code, level);
			line = va("%d,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%s\n",
				ctx / (BOTSOAK_SABER_SWINGS * BOTSOAK_SABER_STYLES * BOTSOAK_SABER_STYLES),
				swing[(ctx / (BOTSOAK_SABER_STYLES * BOTSOAK_SABER_STYLES)) % BOTSOAK_SABER_SWINGS],
				style[(ctx / BOTSOAK_SABER_STYLES) % BOTSOAK_SABER_STYLES],
				level[BOTSOAK_ATK_FOOTING], level[BOTSOAK_ATK_STRAFE], level[BOTSOAK_ATK_YAW],
				level[BOTSOAK_ATK_MOTION], level[BOTSOAK_ATK_PITCH], stat->n, stat->wins, stat->losses,
				stat->dealt, stat->taken, BotSoak_WilsonLower(stat->wins, stat->n),
				style[ctx % BOTSOAK_SABER_STYLES]);
			G_BotSoakExportRow(&out, line);
		}
	}
	G_BotSoakExportEnd(&out);
}

static void G_BotSoakExportSaber(void)
{
	static const char *response[BOTSOAK_SABER_RESPONSES] = { "counter", "back", "side", "back+counter", "side+counter" };
	static const char *swing[BOTSOAK_SABER_SWINGS] = { "D", "A", "W+D", "W+A" };
	static const char *style[BOTSOAK_SABER_STYLES] = {
		"none", "blue", "yellow", "red", "desann", "tavion", "dual", "staff"
	};
	botSoakExport_t out;
	const char *line;
	int ctx, option;

	line = "dist_bin,attack,attacker_style,response,delay_ms,counter_swing,n,wins,losses,dealt,taken,wilson_win_lb,defender_style\n";
	G_BotSoakExportBegin(&out, "botsoak_saber.csv", line);
	for (ctx = 0; ctx < BOTSOAK_SABER_CTX; ctx++)
	{
		const botSoakSaberContext_t *context = soak.saberContexts[ctx];

		if (!context)
			continue;
		for (option = 0; option < BOTSOAK_SABER_OPTIONS; option++)
		{
			const botSoakStat_t *stat = &context->saberStats[option];
			botSoakSaber_t s;

			if (!stat->n)
				continue;
			BotSoak_SaberOption(option, &s);
			line = va("%d,%s,%s,%s,%d,%s,%d,%d,%d,%d,%d,%.4f,%s\n",
				ctx / (BOTSOAK_SABER_SWINGS * BOTSOAK_SABER_STYLES * BOTSOAK_SABER_STYLES),
				swing[(ctx / (BOTSOAK_SABER_STYLES * BOTSOAK_SABER_STYLES)) % BOTSOAK_SABER_SWINGS],
				style[(ctx / BOTSOAK_SABER_STYLES) % BOTSOAK_SABER_STYLES],
				response[s.response], s.delayMs,
				s.response == BOTSOAK_SABER_BACK || s.response == BOTSOAK_SABER_SIDE ? "-" : swing[s.swing],
				stat->n, stat->wins, stat->losses, stat->dealt, stat->taken,
				BotSoak_WilsonLower(stat->wins, stat->n), style[ctx % BOTSOAK_SABER_STYLES]);
			G_BotSoakExportRow(&out, line);
		}
	}
	G_BotSoakExportEnd(&out);
}

/* Write a query that returns one preformatted line per row. */
static void G_BotSoakExportQuery(const char *name, const char *header, const char *sql)
{
	sqlite3_stmt *stmt = NULL;
	botSoakExport_t out;
	int rc;

	if (!soak.db)
		return;
	G_BotSoakExportBegin(&out, name, header);
	rc = sqlite3_prepare_v2(soak.db, sql, -1, &stmt, NULL);
	if (rc == SQLITE_OK)
	{
		while (!out.failed && (rc = sqlite3_step(stmt)) == SQLITE_ROW)
		{
			const char *line = va("%s\n", (const char *)sqlite3_column_text(stmt, 0));

			G_BotSoakExportRow(&out, line);
		}
	}
	sqlite3_finalize(stmt);
	if (!out.failed && rc != SQLITE_DONE)
	{
		trap->Print("exportSoak: query failed for %s: %s\n", name, sqlite3_errmsg(soak.db));
		out.failed = qtrue;
	}
	G_BotSoakExportEnd(&out);
}

/* soakMark [clientNum | x y z | list | clear]: each mark adds an arena */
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
		for (i = 0; i < BOTSOAK_MAX_PAIRS; i++)
			G_BotSoakReleasePair(&soak.pairs[i], "abort_arena_clear", 0);
		soak.arenaCount = 0;
		if (sqlite3_prepare_v2(soak.db, "DELETE FROM arenas WHERE map = ?", -1, &stmt, NULL) == SQLITE_OK)
		{
			sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
			sqlite3_step(stmt);
		}
		sqlite3_finalize(stmt);
		trap->Print("soakMark: arenas cleared for %s\n", map);
		return;
	}
	if (!Q_stricmp(arg, "list"))
	{
		for (i = 0; i < soak.arenaCount; i++)
			trap->Print("soakMark: arena %d at %.0f %.0f %.0f\n", i + 1,
				soak.arenas[i][0], soak.arenas[i][1], soak.arenas[i][2]);
		trap->Print("soakMark: %d arenas on %s\n", soak.arenaCount, map);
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
			trap->Print("usage: soakMark [clientNum | x y z | list | clear]\n");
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
	for (i = 0; i < soak.arenaCount; i++)
		if (Distance(soak.arenas[i], floorOrigin) < 64.0f)
		{
			trap->Print("soakMark: arena %d is already there\n", i + 1);
			return;
		}
	if (soak.arenaCount >= BOTSOAK_MAX_ARENAS)
	{
		trap->Print("soakMark: %s already has %d arenas, use soakMark clear\n", map, BOTSOAK_MAX_ARENAS);
		return;
	}
	if (sqlite3_prepare_v2(soak.db, "INSERT OR REPLACE INTO arenas VALUES (?, ?, ?, ?)", -1, &stmt, NULL) == SQLITE_OK)
	{
		sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
		for (i = 0; i < 3; i++)
			sqlite3_bind_double(stmt, i + 2, floorOrigin[i]);
		sqlite3_step(stmt);
	}
	sqlite3_finalize(stmt);
	VectorCopy(floorOrigin, soak.arenas[soak.arenaCount]);
	soak.arenaCount++;
	trap->Print("soakMark: arena %d set for %s at %.0f %.0f %.0f\n", soak.arenaCount, map,
		floorOrigin[0], floorOrigin[1], floorOrigin[2]);
}

/* exportSoak: aggregates and individual arena matchups. */
void Svcmd_ExportSoak_f(void)
{
	static const char *approach[BOTSOAK_APPROACHES] = { "W", "S>W", "W>S", "still" };
	static const char *pattern[BOTSOAK_THROW_PATTERNS] = { "hold", "flip", "sweep", "triangle", "circle" };
	static const char *mod[BOTSOAK_KICK_MODS] = { "none", "switch100", "switch300", "switch450",
		"halt_before", "reverse_before", "retreat_after", "halt_after", "strafe_reverse",
		"pk", "ptk", "ppk", "saber", "saber_kick" };
	static const char *footing[BOTSOAK_THROW_FOOTINGS] = { "steady", "halt", "reverse" };
	botSoakExport_t out;
	const char *line;
	int bin, option;

	G_BotSoakLoad();
	G_BotSoakFlush();
	if (soak.matchCount)
		trap->Print("exportSoak: %d matchup trials are pending and excluded from the export\n", soak.matchCount);
	line = "dist_bin,approach,kick_delay_ms,lateral,footing_change,n,wins,losses,dealt,taken,wilson_win_lb\n";
	G_BotSoakExportBegin(&out, "botsoak_flipkick.csv", line);
	for (bin = 0; bin < BOTSOAK_DIST_BINS; bin++)
	{
		for (option = 0; option < BOTSOAK_OPTIONS; option++)
		{
			const botSoakStat_t *stat = &soak.stats[bin][option];

			if (!stat->n)
				continue;
			line = va("%d,%s,%d,%d,%s,%d,%d,%d,%d,%d,%.4f\n", bin, approach[BotSoak_OptionApproach(option)],
				BotSoak_OptionKickDelay(option), BotSoak_OptionLateral(option),
				mod[BotSoak_OptionMod(option)], stat->n, stat->wins,
				stat->losses, stat->dealt, stat->taken, BotSoak_WilsonLower(stat->wins, stat->n));
			G_BotSoakExportRow(&out, line);
		}
	}
	G_BotSoakExportEnd(&out);

	{
		static const char *step[BOTSOAK_CHAIN_TOKENS] = { "flipkick", "pullkick", "pushkick", "ptk",
			"throw", "saber", "saber_flipkick", "push", "down_swing_left", "down_swing_right", "down_flipkick",
			"down_throw", "tosskick" };
		int i;

		line = "dist_bin,steps,chain,n,wins,losses,dealt,taken,wilson_win_lb\n";
		G_BotSoakExportBegin(&out, "botsoak_flipkick_chains.csv", line);
		for (i = 0; i < BOTSOAK_CHAIN_SLOTS; i++)
		{
			const botSoakChain_t *chain = &soak.chains[i];
			char text[256] = "";
			int tokens[BOTSOAK_CHAIN_MAX], length, j;

			if (!chain->used || !chain->stat.n || !(length = BotSoak_ChainTokens(chain->code, tokens)))
				continue;
			for (j = 0; j < length; j++)
				Q_strcat(text, sizeof(text), va(j ? ">%s" : "%s", step[tokens[j]]));
			line = va("%d,%d,%s,%d,%d,%d,%d,%d,%.4f\n", chain->bin, length, text, chain->stat.n,
				chain->stat.wins, chain->stat.losses, chain->stat.dealt, chain->stat.taken,
				BotSoak_WilsonLower(chain->stat.wins, chain->stat.n));
			G_BotSoakExportRow(&out, line);
		}
		G_BotSoakExportEnd(&out);
	}

	{
		static const char *followup[BOTSOAK_RECOVERY_CTX] = { "none", "kick", "throw", "swing" };
		static const char *recovery[BOTSOAK_RECOVERIES] = { "jump", "jump_push", "roll_left", "roll_right" };
		int ctx;

		line = "followup,recovery,n,wins,losses,dealt,taken,wilson_win_lb\n";
		G_BotSoakExportBegin(&out, "botsoak_flipkick_recovery.csv", line);
		for (ctx = 0; ctx < BOTSOAK_RECOVERY_CTX; ctx++)
		{
			for (option = 0; option < BOTSOAK_RECOVERIES; option++)
			{
				const botSoakStat_t *stat = &soak.recoverStats[ctx][option];

				if (!stat->n)
					continue;
				line = va("%s,%s,%d,%d,%d,%d,%d,%.4f\n", followup[ctx], recovery[option], stat->n, stat->wins,
					stat->losses, stat->dealt, stat->taken, BotSoak_WilsonLower(stat->wins, stat->n));
				G_BotSoakExportRow(&out, line);
			}
		}
		G_BotSoakExportEnd(&out);
	}

	line = "width_bin,pattern,hold_ms,offset_deg,turn_dps,pitch_deg,footing,n,mean_score,mean_alive_ms,mean_progress,early_returns\n";
	G_BotSoakExportBegin(&out, "botsoak_throw.csv", line);
	for (bin = 0; bin < BOTSOAK_THROW_WIDTHS; bin++)
	{
		for (option = 0; option < BOTSOAK_THROW_OPTIONS; option++)
		{
			const botSoakThrowStat_t *stat = &soak.throwStats[bin][option];
			botSoakThrow_t t;

			if (!stat->n || !BotSoak_ThrowOption(option, &t))
				continue;
			line = va("%d,%s,%d,%.0f,%.0f,%.0f,%s,%d,%.3f,%d,%d,%d\n", bin, pattern[t.pattern], t.holdMs,
				t.offset, t.turnRate, t.pitch, footing[t.footing], stat->n, stat->score / stat->n,
				stat->aliveMs / stat->n, stat->progress / stat->n, stat->early);
			G_BotSoakExportRow(&out, line);
		}
	}
	G_BotSoakExportEnd(&out);
	{
		static const int raise[] = { 5, 15, 25 };
		static const int delays[] = { 0, 100, 200 };
		static const int speeds[] = { 120, 240, 480 };

		line = "dist_bin,option,policy,raise_deg,delay_ms,pitch_speed_dps,n,launched,bypassed,blocked,wins,losses,dealt,taken\n";
		G_BotSoakExportBegin(&out, "botsoak_tosskick.csv", line);
		for (bin = 0; bin < BOTSOAK_DIST_BINS; bin++)
			for (option = 0; option < BOTSOAK_TOSS_OPTIONS; option++)
			{
				const botSoakTossStat_t *stat = &soak.tossStats[bin][option];
				const int params = option == BOTSOAK_TOSS_DIRECT ? BOTSOAK_TOSS_DIRECT_FALLBACK : option;

				if (!stat->result.n)
					continue;
				line = va("%d,%d,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", bin, option,
					option == BOTSOAK_TOSS_DIRECT ? "direct_if_exposed" : "overhead",
					raise[params / 9], delays[(params / 3) % 3], speeds[params % 3],
					stat->result.n, stat->launched, stat->bypassed, stat->blocked,
					stat->result.wins, stat->result.losses, stat->result.dealt, stat->result.taken);
				G_BotSoakExportRow(&out, line);
			}
		G_BotSoakExportEnd(&out);
	}
	G_BotSoakExportSaber();
	G_BotSoakExportAttacks();
	G_BotSoakExportQuery("botsoak_flipkick_v3_legacy.csv",
		"dist_bin,option,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',dist_bin,option,n,wins,losses,dealt,taken) "
		"FROM flipkick_v3 ORDER BY dist_bin,option");
	G_BotSoakExportQuery("botsoak_chains_v3_legacy.csv",
		"dist_bin,code,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',dist_bin,code,n,wins,losses,dealt,taken) "
		"FROM flipkick_chain_v3 ORDER BY dist_bin,code");
	G_BotSoakExportQuery("botsoak_recovery_v3_legacy.csv",
		"ctx,option,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',ctx,option,n,wins,losses,dealt,taken) "
		"FROM flipkick_recovery_v3 ORDER BY ctx,option");
	G_BotSoakExportQuery("botsoak_saber_v3_legacy.csv",
		"ctx,option,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',ctx,option,n,wins,losses,dealt,taken) "
		"FROM saber_v3 ORDER BY ctx,option");
	G_BotSoakExportQuery("botsoak_saber_attack_v3_legacy.csv",
		"ctx,code,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',ctx,code,n,wins,losses,dealt,taken) "
		"FROM attack_v3 ORDER BY ctx,code");
	G_BotSoakExportQuery("botsoak_tosskick_v3_legacy.csv",
		"dist_bin,option,n,wins,losses,dealt,taken,launched,bypassed,blocked\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d,%d,%d,%d',dist_bin,option,n,wins,losses,dealt,taken,"
		"launched,bypassed,blocked) FROM tosskick_v3 ORDER BY dist_bin,option");
	G_BotSoakExportQuery("botsoak_flipkick_v2_legacy.csv",
		"dist_bin,option,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',dist_bin,option,n,wins,losses,dealt,taken) "
		"FROM flipkick_v2 ORDER BY dist_bin,option");
	G_BotSoakExportQuery("botsoak_chains_v2_legacy.csv",
		"dist_bin,code,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',dist_bin,code,n,wins,losses,dealt,taken) "
		"FROM flipkick_chain_v2 ORDER BY dist_bin,code");
	G_BotSoakExportQuery("botsoak_recovery_v2_legacy.csv",
		"ctx,option,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',ctx,option,n,wins,losses,dealt,taken) "
		"FROM flipkick_recovery_v2 ORDER BY ctx,option");
	G_BotSoakExportQuery("botsoak_saber_v2_legacy.csv",
		"ctx,option,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',ctx,option,n,wins,losses,dealt,taken) "
		"FROM saber_v2 ORDER BY ctx,option");
	G_BotSoakExportQuery("botsoak_saber_attack_v2_legacy.csv",
		"ctx,code,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',ctx,code,n,wins,losses,dealt,taken) "
		"FROM attack_v2 ORDER BY ctx,code");
	G_BotSoakExportQuery("botsoak_tosskick_v2_legacy.csv",
		"dist_bin,option,n,wins,losses,dealt,taken,launched,bypassed,blocked\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d,%d,%d,%d',dist_bin,option,n,wins,losses,dealt,taken,"
		"launched,bypassed,blocked) FROM tosskick_v2 ORDER BY dist_bin,option");
	G_BotSoakExportQuery("botsoak_flipkick_legacy.csv",
		"dist_bin,option,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',dist_bin,option,n,wins,losses,dealt,taken) "
		"FROM flipkick ORDER BY dist_bin,option");
	G_BotSoakExportQuery("botsoak_chains_legacy.csv",
		"source,dist_bin,code,n,wins,losses,dealt,taken\n",
		"SELECT printf('%s,%d,%d,%d,%d,%d,%d,%d',source,dist_bin,code,n,wins,losses,dealt,taken) FROM "
		"(SELECT 'flipkick_chain' AS source,dist_bin,code,n,wins,losses,dealt,taken FROM flipkick_chain "
		"UNION ALL SELECT 'flipkick_chain2',dist_bin,code,n,wins,losses,dealt,taken FROM flipkick_chain2) "
		"ORDER BY source,dist_bin,code");
	G_BotSoakExportQuery("botsoak_recovery_legacy.csv",
		"ctx,option,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',ctx,option,n,wins,losses,dealt,taken) "
		"FROM flipkick_recovery ORDER BY ctx,option");
	G_BotSoakExportQuery("botsoak_saber_legacy.csv",
		"ctx,option,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',ctx,option,n,wins,losses,dealt,taken) "
		"FROM saber ORDER BY ctx,option");
	G_BotSoakExportQuery("botsoak_saber_attack_legacy.csv",
		"ctx,code,n,wins,losses,dealt,taken\n",
		"SELECT printf('%d,%d,%d,%d,%d,%d,%d',ctx,code,n,wins,losses,dealt,taken) "
		"FROM attack ORDER BY ctx,code");
	G_BotSoakExportQuery("botsoak_matchups.csv",
		"run_id,map,started_utc,time_ms,saber,controlled,dist_bin,distance,ctx,attacker,"
		"option0,option1,style0,style1,damage0,damage1,sv_fps,g_flipKick,g_saberduelflipkick,"
		"g_flipKickDamageScale,g_saberDamageScale,g_saberDuelSPDamage,settings_changed,"
		"bot0,bot1,arena_x,arena_y,arena_z,gametype,build,compiled,chain_base,saber_context,cohort\n",
		"SELECT printf('%lld,\"%s\",%s,%d,%d,%d,%d,%.3f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,"
		"\"%s\",\"%s\",%d,%d,%d,%d,%.3f,%.3f,%.3f,%d,\"%s\",\"%s\",%s,%s,\"%s\"', "
		"r.id, replace(r.map,'\"','\"\"'), r.started_utc, m.time_ms, "
		"m.saber, m.controlled, m.bin, m.distance, m.ctx, m.attacker, m.option0, m.option1, "
		"m.style0, m.style1, m.damage0, m.damage1, m.fps, m.flipkick, m.duel_flipkick, "
		"replace(m.flip_scale,'\"','\"\"'), replace(m.saber_scale,'\"','\"\"'), "
		"m.saber_duel_damage, m.settings_changed, m.bot0, m.bot1, m.arena_x, m.arena_y, "
		"m.arena_z, m.gametype, replace(coalesce(p.build,''),'\"','\"\"'), "
		"replace(coalesce(p.compiled,''),'\"','\"\"'), coalesce(p.chain_base,''), "
		"coalesce(p.saber_context,''), replace(coalesce(p.cohort,''),'\"','\"\"')) "
		"FROM matchup m JOIN matchup_run r ON r.id=m.run_id "
		"LEFT JOIN matchup_provenance p ON p.run_id=r.id "
		"ORDER BY m.rowid");
	G_BotSoakExportQuery("botsoak_actions.csv",
		"run_id,time_ms,saber,controlled,bot0,bot1,option0,option1,recipe0,recipe1,"
		"requested_swing0,requested_swing1,requested_kick0,requested_kick1,"
		"observed_swing0,observed_swing1,observed_flip0,observed_flip1,"
		"toss_option0,toss_option1,toss_launched0,toss_launched1,"
		"toss_bypassed0,toss_bypassed1,toss_blocked0,toss_blocked1\n",
		"SELECT printf('%lld,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d',"
		"m.run_id,m.time_ms,m.saber,m.controlled,m.bot0,m.bot1,m.option0,m.option1,"
		"a.recipe0,a.recipe1,a.requested_swing0,a.requested_swing1,a.requested_kick0,a.requested_kick1,"
		"a.observed_swing0,a.observed_swing1,a.observed_flip0,a.observed_flip1,"
		"a.toss_option0,a.toss_option1,a.toss_launched0,a.toss_launched1,"
		"a.toss_bypassed0,a.toss_bypassed1,a.toss_blocked0,a.toss_blocked1) "
		"FROM matchup_actions a JOIN matchup m ON m.run_id=a.run_id AND m.time_ms=a.time_ms "
		"AND m.bot0=a.bot0 AND m.bot1=a.bot1 ORDER BY m.rowid");
	G_BotSoakExportQuery("botsoak_steps.csv",
		"run_id,time_ms,bot0,bot1,slot,step,token,samples,requested,observed,blocked\n",
		"SELECT printf('%lld,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d',"
		"run_id,time_ms,bot0,bot1,slot,step,token,samples,requested,observed,blocked) "
		"FROM matchup_step ORDER BY rowid");
	G_BotSoakExportQuery("botsoak_first_hits.csv",
		"run_id,time_ms,bot0,bot1,target_slot,elapsed_ms,damage,mod\n",
		"SELECT printf('%lld,%d,%d,%d,%d,%d,%d,%d',"
		"run_id,time_ms,bot0,bot1,target_slot,elapsed,damage,mod) "
		"FROM matchup_first_hit ORDER BY rowid");
	G_BotSoakExportQuery("botsoak_toss_setups.csv",
		"run_id,time_ms,bot0,bot1,range0,pitch0,direct0,exposure0,range1,pitch1,direct1,exposure1\n",
		"SELECT printf('%lld,%d,%d,%d,%.3f,%.3f,%d,%d,%.3f,%.3f,%d,%d',"
		"run_id,time_ms,bot0,bot1,range0,pitch0,direct0,exposure0,range1,pitch1,direct1,exposure1) "
		"FROM matchup_toss_setup ORDER BY rowid");
	G_BotSoakExportQuery("botsoak_arena_events.csv",
		"run_id,map,time_ms,pair_id,state,event,detail,bot0,bot1,saber,trial_time\n",
		"SELECT printf('%lld,\"%s\",%d,%d,%d,%s,%d,%d,%d,%d,%d',"
		"r.id,replace(r.map,'\"','\"\"'),e.time_ms,e.pair_id,e.state,e.event,e.detail,"
		"e.bot0,e.bot1,e.saber,e.trial_time) "
		"FROM arena_event e JOIN matchup_run r ON r.id=e.run_id ORDER BY e.rowid");
	G_BotSoakExportQuery("botsoak_placements.csv",
		"run_id,map,time_ms,client,lab,detail,x,y,z\n",
		"SELECT printf('%lld,\"%s\",%d,%d,%d,%d,%.3f,%.3f,%.3f',"
		"r.id,replace(r.map,'\"','\"\"'),p.time_ms,p.client,p.lab,p.detail,p.x,p.y,p.z) "
		"FROM soak_placement p JOIN matchup_run r ON r.id=p.run_id ORDER BY p.rowid");
	G_BotSoakExportQuery("botsoak_routes.csv",
		"map,start_x,start_y,start_z,node_x,node_y,entry,n,ok,mean_ms,mean_nodes\n",
		"SELECT printf('%s,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.2f', map, sx, sy, sz, nx, ny, option, n, ok, "
		"CASE WHEN ok THEN ms / ok ELSE 0 END, nodes * 1.0 / n) FROM route_entry WHERE n > 0 ORDER BY map, sx, sy, sz, option");
	G_BotSoakExportQuery("botsoak_connectors.csv",
		"run_id,map,time_ms,from_id,from_recorded_at,to_id,to_recorded_at,success,soak_active\n",
		"SELECT printf('%lld,\"%s\",%d,%d,%d,%d,%d,%d,%d',"
		"r.id,replace(r.map,'\"','\"\"'),c.time_ms,c.from_id,c.from_at,c.to_id,c.to_at,c.success,c.soak_active) "
		"FROM route_connector c JOIN matchup_run r ON r.id=c.run_id ORDER BY c.rowid");
	G_BotSoakExportQuery("botsoak_arena_settle.csv",
		"run_id,map,time_ms,saber,bot0,bot1,blockers0,blockers1,speed_sq0,speed_sq1,legs0,legs1\n",
		"SELECT printf('%lld,\"%s\",%d,%d,%d,%d,%d,%d,%.3f,%.3f,%d,%d', "
		"r.id,replace(r.map,'\"','\"\"'),s.time_ms,s.saber,s.bot0,s.bot1,s.blockers0,s.blockers1,"
		"s.speed_sq0,s.speed_sq1,s.legs0,s.legs1) FROM arena_settle_timeout s "
		"JOIN matchup_run r ON r.id=s.run_id ORDER BY s.rowid");
	G_BotSoakExportQuery("botsoak_route_failures.csv",
		"map,start_x,start_y,start_z,node_x,node_y,entry,reason,n\n",
		/* reasons follow BOTSOAK_ENTRY_* */
		"SELECT printf('%s,%d,%d,%d,%d,%d,%d,%s,%d', map, sx, sy, sz, nx, ny, option, "
		"CASE reason WHEN 1 THEN 'died' WHEN 2 THEN 'timeout' WHEN 3 THEN 'stalled' ELSE 'not_started' END, n) "
		"FROM route_entry_fail ORDER BY map, sx, sy, sz, option, reason");
	G_BotSoakExportQuery("botsoak_landings.csv",
		"map,start_x,start_y,start_z,hop,speed_ctx,n,misses,mean_forward,mean_lateral,mean_vertical,mean_speed,mean_heading\n",
		"SELECT printf('%s,%d,%d,%d,%d,%d,%d,%d,%.1f,%.1f,%.1f,%.1f,%.1f', map, sx, sy, sz, hop, ctx, n, misses, "
		"forward / n, lateral / n, vertical / n, speed / n, heading / n) FROM route_landing WHERE n > 0 "
		"ORDER BY map, sx, sy, sz, hop, ctx");
	G_BotSoakExportQuery("botsoak_variants.csv",
		"map,start_x,start_y,start_z,hop,speed_ctx,option,n,ok\n",
		"SELECT printf('%s,%d,%d,%d,%d,%d,%d,%d,%d', map, sx, sy, sz, hop, ctx, option, n, ok) "
		"FROM route_variant WHERE n > 0 ORDER BY map, sx, sy, sz, hop, ctx, option");
	G_BotSoakExportQuery("botsoak_los.csv",
		"map,x,y,z,exit_octant,lost,regained,mean_regain_ms\n",
		"SELECT printf('%s,%d,%d,%d,%d,%d,%d,%d', map, cx * 128 + 64, cy * 128 + 64, cz * 128 + 64, "
		"octant, n, regained, CASE WHEN regained THEN regain_ms / regained ELSE 0 END) FROM los "
		"ORDER BY map, n DESC");
	G_BotSoakExportQuery("botsoak_corners.csv",
		"map,x,y,z,in_octant,out_octant,margin_ms,n,ok\n",
		/* margins follow BotSoak_CornerMargin */
		"SELECT printf('%s,%d,%d,%d,%d,%d,%d,%d,%d', map, cx * 64 + 32, cy * 64 + 32, cz * 64 + 32, "
		"dir / 8, dir % 8, CASE option WHEN 0 THEN 150 WHEN 1 THEN 350 WHEN 2 THEN 600 ELSE 900 END, n, ok) "
		"FROM throwcorner ORDER BY map, cx, cy, cz, dir, option");
}
