#ifndef AI_STRAFEJUMP_H
#define AI_STRAFEJUMP_H

#include <math.h>
#include <stddef.h>
#include "g_strafe_route.h"

static inline int BotSFJ_RecordedEntryLaunch(int entryKind, int node,
	int wasGrounded, int grounded, int upmove, float verticalSpeed, int rolling)
{
	if (!wasGrounded || grounded)
		return 0;
	if (!node && entryKind == STRAFE_ROUTE_ENTRY_ROLL)
		return rolling;
	return upmove > 0 && verticalSpeed > 0.0f;
}

#define BOT_SFJ_INTENT_MAX_AGE_MS 250
#define BOT_SFJ_ABORT_COOLDOWN_MS 500
#define BOT_SFJ_TRACK_APPROACH_RADIUS 3072.0f
#define BOT_SFJ_TRACK_APPROACH_TOUCH 48.0f
#define BOT_SFJ_TRACK_APPROACH_TIMEOUT_MS 8000
#define BOT_SFJ_TRACK_RETRY_MS 5000
/* Wallrun escape routes have their own budget so they never displace normal routes. */
#define BOT_SFJ_MAX_PARENT_ROUTES 768
#define BOT_SFJ_MAX_ESCAPE_ROUTES 128
#define BOT_SFJ_MAX_TRACK_ROUTES (BOT_SFJ_MAX_PARENT_ROUTES + BOT_SFJ_MAX_ESCAPE_ROUTES)
#define BOT_SFJ_ROUTE_FILE_MAX (48 * 1024 * 1024)
#define BOT_SFJ_TRACK_MAX_NODES 32
#define BOT_SFJ_ROLL_PAUSE_MAX_MS 1500
#define BOT_SFJ_PURSUIT_START_DISTANCE 512.0f
#define BOT_SFJ_PURSUIT_STOP_DISTANCE 384.0f
#define BOT_SFJ_PURSUIT_START_RATE 80.0f
#define BOT_SFJ_PURSUIT_STOP_RATE 20.0f
#define BOT_SFJ_NAV_ENEMY_GUARD 384.0f
#define BOT_SFJ_JUMP_VELOCITY 225.0f
/* Held force jumps need a longer horizon than ordinary hops. */
#define BOT_SFJ_MAX_ARC_STEPS 4096
#define BOT_SFJ_MAX_CORRIDOR_POINTS 513
#define BOT_SFJ_WALK_PATH_MAX 16
#define BOT_SFJ_WALK_LINK_DISTANCE 1024.0f
#define BOT_SFJ_RECENT_ROUTES 16

static inline float BotSFJ_EditStartScore(const float *origin, const float *start,
	const float *landing, const float *forward)
{
	const float dx = origin[0] - start[0];
	const float dy = origin[1] - start[1];
	const float distanceSq = dx * dx + dy * dy;
	const float hx = landing[0] - start[0];
	const float hy = landing[1] - start[1];
	const float length = sqrtf(hx * hx + hy * hy);
	const float alignment = length > 0.0f ?
		(hx * forward[0] + hy * forward[1]) / length : 0.0f;

	if (distanceSq > 96.0f * 96.0f || fabsf(origin[2] - start[2]) > 64.0f)
		return -1.0f;
	/* Facing separates overlapping starts without preferring distant routes. */
	return distanceSq + (1.0f - alignment) * 64.0f;
}

static inline int BotSFJ_EditFlagDirection(float redProgress, float blueProgress)
{
	/* Leave cross-map routes with little or ambiguous progress uncolored. */
	if (redProgress >= 64.0f && redProgress - blueProgress >= 64.0f)
		return -1;
	if (blueProgress >= 64.0f && blueProgress - redProgress >= 64.0f)
		return 1;
	return 0;
}

typedef enum
{
	BOT_SFJ_GOAL_NONE,
	BOT_SFJ_GOAL_ROUTE,
	BOT_SFJ_GOAL_ENEMY,
	BOT_SFJ_GOAL_FLAG_ATTACK,
	BOT_SFJ_GOAL_FLAG_RECOVER,
	BOT_SFJ_GOAL_FLAG_SCORE,
	BOT_SFJ_GOAL_ESCORT,
	BOT_SFJ_GOAL_OBJECTIVE,
	BOT_SFJ_GOAL_FLAG_DEFEND,
	BOT_SFJ_GOAL_FLAG_WAIT
} bot_sfj_goal_t;

static inline const char *BotSFJ_GoalName(int goal)
{
	switch (goal)
	{
	case BOT_SFJ_GOAL_ROUTE: return "route-end";
	case BOT_SFJ_GOAL_ENEMY: return "enemy";
	case BOT_SFJ_GOAL_FLAG_ATTACK: return "enemy-flag";
	case BOT_SFJ_GOAL_FLAG_RECOVER: return "recover-own-flag";
	case BOT_SFJ_GOAL_FLAG_SCORE: return "score-flag";
	case BOT_SFJ_GOAL_ESCORT: return "escort";
	case BOT_SFJ_GOAL_OBJECTIVE: return "map-objective";
	case BOT_SFJ_GOAL_FLAG_DEFEND: return "defend-base";
	case BOT_SFJ_GOAL_FLAG_WAIT: return "wait-to-capture";
	default: return "free-run";
	}
}

static inline int BotSFJ_FlagGoal(int carrying, int ownUnsafe, float ownCost, float enemyCost)
{
	if (carrying)
		return BOT_SFJ_GOAL_FLAG_SCORE;
	if (ownUnsafe && ownCost >= 0.0f && (enemyCost < 0.0f || ownCost <= enemyCost))
		return BOT_SFJ_GOAL_FLAG_RECOVER;
	return BOT_SFJ_GOAL_FLAG_ATTACK;
}

static inline int BotSFJ_UrgentFlagCarrier(int carrying, int enemyCarrier,
	float carrierToBase, float botToBase)
{
	return !carrying && enemyCarrier && isfinite(carrierToBase) &&
		isfinite(botToBase) && carrierToBase >= 0.0f && botToBase >= 0.0f &&
		carrierToBase < botToBase;
}

static inline int BotSFJ_UrgentCarrierRouteYield(int urgent, int grounded,
	float currentDistance, float routeEndDistance)
{
	return urgent && grounded && isfinite(currentDistance) &&
		isfinite(routeEndDistance) && currentDistance >= 0.0f &&
		routeEndDistance >= currentDistance;
}

static inline int BotSFJ_FlagPickupPriority(int goal, int carrying, int grounded,
	float distance, float priorityDistance)
{
	return !carrying && grounded &&
		(goal == BOT_SFJ_GOAL_FLAG_ATTACK || goal == BOT_SFJ_GOAL_FLAG_RECOVER ||
		 goal == BOT_SFJ_GOAL_FLAG_SCORE) &&
		isfinite(distance) && isfinite(priorityDistance) &&
		priorityDistance > 0.0f && distance <= priorityDistance;
}

/* Close flag-goal directions are too noisy to use as a view heading. */
static inline int BotSFJ_FlagGoalNear(int goal, const float *origin, const float *target)
{
	float dx, dy, dz;

	if (goal != BOT_SFJ_GOAL_FLAG_ATTACK && goal != BOT_SFJ_GOAL_FLAG_RECOVER &&
		goal != BOT_SFJ_GOAL_FLAG_SCORE && goal != BOT_SFJ_GOAL_FLAG_DEFEND &&
		goal != BOT_SFJ_GOAL_FLAG_WAIT)
		return 0;
	dx = target[0] - origin[0];
	dy = target[1] - origin[1];
	dz = target[2] - origin[2];
	return dx * dx + dy * dy <= 16.0f * 16.0f && fabsf(dz) <= 32.0f;
}

/* Arrival at a flag post (defend, or a carrier waiting at home). Arrive within 40u,
 * stay arrived until 96u, so a small overshoot never restarts the walk. */
#define BOT_FLAG_POST_ARRIVE 40.0f
#define BOT_FLAG_POST_LEAVE 96.0f
#define BOT_FLAG_POST_CROUCH_MS 3000
static inline int BotSFJ_FlagPostSettled(int settled, float distance2D, float heightDelta)
{
	if (!isfinite(distance2D) || !isfinite(heightDelta) || fabsf(heightDelta) > 48.0f)
		return 0;
	return distance2D <= (settled ? BOT_FLAG_POST_LEAVE : BOT_FLAG_POST_ARRIVE);
}

static inline int BotSFJ_FlagTeamGoal(int goal, int hasSupport)
{
	return goal == BOT_SFJ_GOAL_FLAG_DEFEND && !hasSupport ?
		BOT_SFJ_GOAL_FLAG_ATTACK : goal;
}

static inline int BotNav_FlagDefenseSlots(int team, int threats, int otherDefenders, int bots)
{
	int slots;
	if (team <= 1 || bots <= 0)
		return 0;
	slots = threats > 1 ? threats : 1;
	if (slots > team - 1)
		slots = team - 1;
	slots -= otherDefenders;
	if (slots < 0)
		slots = 0;
	return slots < bots ? slots : bots;
}

static inline int BotSFJ_FlagPostArrived(int goal, int settled,
	float distance2D, float heightDelta)
{
	if (goal == BOT_SFJ_GOAL_ESCORT)
		return isfinite(distance2D) && isfinite(heightDelta) &&
			fabsf(heightDelta) <= 48.0f && distance2D <= (settled ? 192.0f : 128.0f);
	if (goal != BOT_SFJ_GOAL_FLAG_DEFEND && goal != BOT_SFJ_GOAL_FLAG_WAIT)
		return 0;
	return BotSFJ_FlagPostSettled(settled, distance2D, heightDelta);
}

static inline int BotSFJ_DefenderGoal(int ownUnsafe, float ownCost, float teammateCost)
{
	if (ownUnsafe && ownCost >= 0.0f && (teammateCost < 0.0f || ownCost <= teammateCost))
		return BOT_SFJ_GOAL_FLAG_RECOVER;
	return teammateCost >= 0.0f ? BOT_SFJ_GOAL_ESCORT : BOT_SFJ_GOAL_FLAG_DEFEND;
}

static inline int BotSFJ_DefensiveFlagGoal(float aggression, int carrying,
	int ownUnsafe, float ownCost, float teammateCost)
{
	int goal;

	if (aggression >= 0.0f || carrying)
		return BOT_SFJ_GOAL_NONE;
	goal = BotSFJ_DefenderGoal(ownUnsafe, ownCost, teammateCost);
	return goal == BOT_SFJ_GOAL_FLAG_ATTACK ? BOT_SFJ_GOAL_FLAG_DEFEND : goal;
}

static inline int BotNav_DefensiveFlagCombatHold(float aggression, int goal,
	int enemyVisible, float enemyDistance, float enemyGoalDistance,
	int enemyCarriesFlag, int hardHitRecent)
{
	if (aggression >= 0.0f || hardHitRecent)
		return 0;
	/* Leash defense to the base, not to the bot as it chases an opponent away. */
	if (goal == BOT_SFJ_GOAL_FLAG_DEFEND)
		return !enemyVisible || enemyDistance > 512.0f || enemyGoalDistance > 768.0f;
	if (goal != BOT_SFJ_GOAL_FLAG_SCORE && goal != BOT_SFJ_GOAL_FLAG_RECOVER &&
		goal != BOT_SFJ_GOAL_ESCORT)
		return 0;
	if (goal == BOT_SFJ_GOAL_FLAG_RECOVER && enemyCarriesFlag)
		return 0;
	return !enemyVisible || enemyDistance > 256.0f;
}

static inline int BotSFJ_WallRunAllows(int navigation, int grounded, int nearbyEnemy,
	int level, int forceAllowed, int force, int conflict, int retryReady)
{
	return navigation && grounded && !nearbyEnemy && level == 3 &&
		forceAllowed && force >= 5 && !conflict && retryReady;
}

static inline int BotSFJ_LedgeRecoveryAllows(int grounded, int exclusiveMovement, int trustedGroundInput)
{
	return grounded && !exclusiveMovement && !trustedGroundInput;
}

static inline int BotSFJ_DiscoverBeforeLedgeRecovery(int enabled, int trustHuman,
	int grounded, int route, int walking, int recovering, int hazard)
{
	return enabled && trustHuman && grounded && !route && !walking && !recovering && hazard;
}

/* Preserve sustained speed; a single exceptional sample must not dominate. */
static inline float BotSFJ_RouteSpeedRating(float average, float peak)
{
	if (!isfinite(average) || !isfinite(peak) || average < 0.0f || peak < 0.0f)
		return 0.0f;
	return average * 0.65f + peak * 0.35f;
}

static inline int BotSFJ_RouteSupersedes(int newer, float startGap, float endGap,
	int sameSpeedContext, int attempts, int completions, int oldAttempts,
	int oldCompletions, float speed, float oldSpeed, int jumps, int oldJumps)
{
	return newer && sameSpeedContext && startGap <= 96.0f && endGap <= 192.0f &&
		attempts >= 4 && oldAttempts >= 4 && completions >= 3 && jumps >= oldJumps &&
		speed > oldSpeed * 1.05f &&
		((float)completions + 1.0f) / (attempts + 2.0f) >=
			((float)oldCompletions + 1.0f) / (oldAttempts + 2.0f);
}

/*
 * Similar recorded routes (close start and end) compete. A route whose last
 * attempt failed, died, or lost momentum to a collision yields to any similar
 * route that ranks better: not failed, then fewer deaths, more completed hops,
 * higher completion rate, then faster. When every similar route failed the
 * best-ranked one stays available.
 */
#define BOT_SFJ_SIMILAR_ROUTE_START 160.0f
#define BOT_SFJ_SIMILAR_ROUTE_END 256.0f

static inline int BotSFJ_RoutesSimilar(float startGap, float endGap)
{
	return isfinite(startGap) && isfinite(endGap) &&
		startGap <= BOT_SFJ_SIMILAR_ROUTE_START && endGap <= BOT_SFJ_SIMILAR_ROUTE_END;
}

/* lastOutcome: 1 clean finish, -1 failed/died/collided, 0 unknown (older stats). */
static inline int BotSFJ_RouteOutcomeFailed(int lastOutcome, int deaths, int recentFailures)
{
	if (lastOutcome < 0)
		return 1;
	return lastOutcome == 0 && (deaths > 0 || recentFailures > 0);
}

static inline int BotSFJ_SimilarRouteBetter(int failed, int deaths, int hops, float rate, float speed,
	int otherFailed, int otherDeaths, int otherHops, float otherRate, float otherSpeed)
{
	if (!failed)
		return 0;
	if (!otherFailed)
		return 1;
	if (otherDeaths != deaths)
		return otherDeaths < deaths;
	if (otherHops != hops)
		return otherHops > hops;
	if (fabsf(otherRate - rate) > 0.01f)
		return otherRate > rate;
	return otherSpeed > speed * 1.02f;
}

static inline float BotSFJ_ClampSetting(float value, float minimum, float maximum)
{
	if (!isfinite(value))
		return minimum;
	return value < minimum ? minimum : (value > maximum ? maximum : value);
}

static inline int BotSFJ_HeightAllows(float delta, float maxRise, float maxDrop)
{
	return isfinite(delta) && delta <= maxRise && delta >= -maxDrop;
}

static inline int BotSFJ_TrackEntryAllows(float distance, float height,
	int circleStart, float pickupRadius)
{
	return isfinite(distance) && distance >= 0.0f && isfinite(height) &&
		fabsf(height) <= 256.0f &&
		distance <= (circleStart ? BOT_SFJ_TRACK_APPROACH_RADIUS : pickupRadius);
}

static inline int BotSFJ_TrackIgnoresNavigation(int route, int requiredInteraction)
{
	return route > 0 && !requiredInteraction;
}

static inline const char *BotSFJ_SkipStatsRecordWhitespace(const char *text)
{
	while (text && *text && (unsigned char)*text <= ' ')
		text++;
	return text;
}

static inline void BotSFJ_ClearTrackRetries(int *retryUntil)
{
	int i;

	for (i = 0; i < BOT_SFJ_MAX_TRACK_ROUTES; i++)
		retryUntil[i] = 0;
}

static inline void BotSFJ_DelayTrackRetry(int route, int *retryUntil, int now)
{
	if (route >= 0 && route < BOT_SFJ_MAX_TRACK_ROUTES)
		retryUntil[route] = now + BOT_SFJ_TRACK_RETRY_MS;
}

static inline int BotSFJ_TrackRetryAllows(int route, const int *retryUntil, int now)
{
	return route >= 0 && route < BOT_SFJ_MAX_TRACK_ROUTES && now >= retryUntil[route];
}

static inline int BotSFJ_TrackRecoveryAllows(int loosen, int route, int grounded,
	int nodeElapsedMs, int nodeTimeoutMs)
{
	return loosen && route > 0 && grounded &&
		nodeElapsedMs >= 0 && nodeElapsedMs < nodeTimeoutMs;
}

static inline int BotSFJ_TrackSampleAllows(int elapsedMs, float distance, float speed)
{
	return elapsedMs > 0 && elapsedMs <= 1000 && isfinite(distance) &&
		distance >= 0.0f && isfinite(speed) && speed >= 0.0f &&
		distance <= (speed + 400.0f) * (float)elapsedMs / 1000.0f + 64.0f;
}

static inline int BotSFJ_TrackMeasuredDuration(int approaching, int started, int now)
{
	return !approaching && now > started ? now - started : 0;
}

static inline int BotSFJ_TrackBlockedFailure(int arcSafe, int traceBlocked)
{
	return !arcSafe && traceBlocked;
}

static inline int BotSFJ_RollPauseAllows(int loosen, int rolling, int running,
	int hardConflict, int elapsedMs)
{
	return loosen && rolling && running && !hardConflict &&
		elapsedMs >= 0 && elapsedMs <= BOT_SFJ_ROLL_PAUSE_MAX_MS;
}

static inline int BotSFJ_TrackResolvedAttempts(int attempts, int completions, int interrupted)
{
	if (interrupted > 0)
		attempts -= interrupted;
	return attempts > completions ? attempts : completions;
}

static inline int BotSFJ_TrackForceJumpChargeAllows(int route, int forceJumpHop,
	int routeApproach)
{
	return route && forceJumpHop && !routeApproach;
}

static inline int BotSFJ_SpeedContext(int active, int level)
{
	return active ? (level < 1 ? 1 : (level > 3 ? 3 : level)) : 0;
}

static inline int BotSFJ_TrackSpeedGroup(int active, int level)
{
	return active == 0 ? 0 : (active == 1 && level >= 1 && level <= 3 ? level : 4);
}

static inline void BotSFJ_TrackCoverageQuotas(const int counts[5], int maximum,
	int quotas[5])
{
	int i, remaining = maximum;
	int changed;

	for (i = 0; i < 5; i++)
		quotas[i] = 0;
	do
	{
		changed = 0;
		for (i = 0; i < 5 && remaining > 0; i++)
			if (quotas[i] < counts[i])
			{
				quotas[i]++;
				remaining--;
				changed = 1;
			}
	} while (changed && remaining > 0);
}

static inline int BotSFJ_TrackSpeedAllows(int recordedActive, int recordedLevel,
	int active, int level)
{
	return recordedActive <= 0 ||
		(active && (recordedLevel < 0 || level >= recordedLevel));
}

/*
 * Force Speed for a recorded route comes only from a human recording that used
 * it. Unknown (-1) never authorizes Speed. The bot must be able to activate it
 * now at no less than the recorded level.
 */
static inline int BotSFJ_TrackSpeedActivatable(int recordedActive, int recordedLevel,
	int powersAllowed, int known, int level, int forcePower, int needed)
{
	if (recordedActive != 1 || !powersAllowed || !known || level < 1 || level > 3)
		return 0;
	if (recordedLevel > level)
		return 0;
	return forcePower >= needed;
}

/* A route hop that needs Speed is usable now, or once the bot activates Speed. */
static inline int BotSFJ_TrackSpeedUsable(int recordedActive, int recordedLevel,
	int active, int level, int activatable)
{
	return BotSFJ_TrackSpeedAllows(recordedActive, recordedLevel, active, level) ||
		(recordedActive == 1 && !active && activatable);
}

/*
 * Force Speed routes and normal routes are kept completely apart: a hop recorded
 * with Speed is followed only with Speed on (or switched on now), and a hop
 * recorded without Speed (or unknown) only with Speed off, or when the bot may
 * switch its Speed off first. Speed changes the physics too much to share routes.
 */
static inline int BotSFJ_TrackSpeedMatches(int recordedActive, int recordedLevel,
	int active, int level, int activatable, int droppable)
{
	if (recordedActive == 1)
		return active ? (recordedLevel < 0 || level >= recordedLevel) : activatable;
	return !active || droppable;
}

/* Look up evidence for the physics the hop will use, not the pre-toggle state. */
static inline int BotSFJ_TrackStatContext(int recordedActive, int level)
{
	return recordedActive == 1 && level >= 1 && level <= 3 ? level : 0;
}

static inline int BotSFJ_TrackSpeedReady(int recordedActive, int recordedLevel, int active, int level)
{
	return recordedActive == 1 ? active && (recordedLevel < 0 || level >= recordedLevel) : !active;
}

static inline int BotSFJ_RecordedForceAir(int route, int launched, int grounded, int forceHop)
{
	return route > 0 && launched && !grounded && forceHop;
}

/*
 * Bot-held Speed is turned off on a normal route. Speed kept from a Speed route
 * is always dropped; Speed the bot chose in a fight is kept while the enemy is visible.
 */
static inline int BotSFJ_TrackSpeedShouldDrop(int routeRecordedActive, int speedActive,
	int speedFromRoute, int enemyVisible)
{
	return routeRecordedActive != 1 && speedActive && (speedFromRoute || !enemyVisible);
}

/* Human recordings are split whenever Force Speed switches on or off mid-route. */
static inline int BotSFJ_TrackSpeedToggled(int startActive, int active)
{
	return (startActive ? 1 : 0) != (active ? 1 : 0);
}

/*
 * Human routes are trusted over the bot's own arc prediction (walls, ledges,
 * off-corridor landings). Trust is lost only after a death on the route, or
 * after repeated real failures at least 1.5 times its successful passes.
 * Recorded evidence decides: see
 * BotSFJ_TrustOverridesPrediction for predicted hazards.
 */
#define BOT_SFJ_TRACK_TRUST_FAILURES 5
#define BOT_SFJ_HOP_BLOCK_FAILURES 3

static inline int BotSFJ_HopFailuresDominate(int failures, int passes, int minimum)
{
	/* failures >= ceil(1.5 * passes), without multiplying the counters. */
	return failures >= minimum && failures - passes >= passes / 2 + passes % 2;
}

static inline int BotSFJ_TrackHopTrusted(int deaths, int failures, int passes)
{
	return deaths <= 0 && !BotSFJ_HopFailuresDominate(failures, passes, BOT_SFJ_TRACK_TRUST_FAILURES);
}

static inline int BotSFJ_TrackHopTrustedForSpeed(int deaths, int failures, int passes, int speed)
{
	if (speed)
		return deaths <= 0 && !BotSFJ_HopFailuresDominate(failures, passes, 2);
	return BotSFJ_TrackHopTrusted(deaths, failures, passes);
}

/*
 * bot_editmode highlights a route in purple when bots die on it, it is flagged unsafe,
 * any hop has lost trust, or failed/stalled runs outnumber clean finishes after a few tries.
 */
#define BOT_SFJ_EDIT_PROBLEM_MIN_RUNS 3

static inline int BotSFJ_RouteIsProblematic(int deaths, int unsafe, int successes,
	int failures, int untrustedHops)
{
	if (deaths > 0 || unsafe > 0 || untrustedHops > 0)
		return 1;
	return successes + failures >= BOT_SFJ_EDIT_PROBLEM_MIN_RUNS && failures > successes;
}

/*
 * Recorded takeoffs are within about 12u of the stored start and run along the
 * start->first-landing heading. The circle jump starts only once the bot is on
 * that line at the start, moving along it; a moving bot may trigger a little
 * early by the distance it covers before leaving the ground.
 */
#define BOT_SFJ_TRACK_START_TOUCH 16.0f
#define BOT_SFJ_TRACK_START_HEADING 25.0f
#define BOT_SFJ_TRACK_START_RUNUP 96.0f
#define BOT_SFJ_TRACK_START_CONE 20.0f

static inline float BotSFJ_TrackStartLead(float speed, int frameMs)
{
	float seconds;

	if (!isfinite(speed) || speed <= 0.0f)
		return 0.0f;
	seconds = (float)(frameMs > 0 ? frameMs : 0) / 1000.0f;
	/* Slow starts spend up to 120 ms swinging the view before takeoff. */
	if (speed < 250.0f)
		seconds += 0.12f;
	return BotSFJ_ClampSetting(speed * seconds, 0.0f, 48.0f);
}

/* (hx, hy) is the unit start->first-landing heading. */
static inline int BotSFJ_TrackStartReady(float ox, float oy, float sx, float sy,
	float hx, float hy, float vx, float vy, int frameMs, int relaxedHeading)
{
	const float rx = ox - sx;
	const float ry = oy - sy;
	const float along = rx * hx + ry * hy;
	const float lateral = fabsf(rx * hy - ry * hx);
	const float speed = sqrtf(vx * vx + vy * vy);
	const float lead = BotSFJ_TrackStartLead(speed, frameMs);

	if (!isfinite(along) || !isfinite(lateral) || !isfinite(speed))
		return 0;
	if (relaxedHeading)
		return sqrtf(rx * rx + ry * ry) <= BOT_SFJ_TRACK_START_TOUCH + lead;
	if (lateral > BOT_SFJ_TRACK_START_TOUCH ||
		along > BOT_SFJ_TRACK_START_TOUCH ||
		along < -(BOT_SFJ_TRACK_START_TOUCH + lead))
		return 0;
	if (speed < 32.0f)
		return 1;
	return (vx * hx + vy * hy) / speed >=
		cosf(BOT_SFJ_TRACK_START_HEADING * 0.017453292519943295f);
}

/*
 * Where to walk while approaching a circle start: straight through the start
 * from behind it along the route heading, otherwise to a run-up point behind
 * the start first. Returns 1 when aiming at the start itself.
 */
static inline int BotSFJ_TrackStartAim(float ox, float oy, float sx, float sy,
	float hx, float hy, float runup, float *tx, float *ty)
{
	const float rx = ox - sx;
	const float ry = oy - sy;
	const float along = rx * hx + ry * hy;
	const float lateral = fabsf(rx * hy - ry * hx);
	const float cone = tanf(BOT_SFJ_TRACK_START_CONE * 0.017453292519943295f);

	if (runup <= 0.0f || (along <= 0.0f &&
		lateral <= (BOT_SFJ_TRACK_START_TOUCH > -along * cone ?
			BOT_SFJ_TRACK_START_TOUCH : -along * cone)))
	{
		*tx = sx;
		*ty = sy;
		return 1;
	}
	*tx = sx - hx * runup;
	*ty = sy - hy * runup;
	return 0;
}

/*
 * A nearby route that is more successful, longer or faster is worth a short
 * extra walk compared with the nearest start. The credit is bounded, so far
 * routes do not displace a close start by much.
 */
#define BOT_SFJ_TRACK_QUALITY_WALK 384.0f

static inline float BotSFJ_TrackQualityCredit(float remaining, float averageSpeed,
	int attempts, int completions, float reliability)
{
	float success, lengthFactor, speedFactor;

	if (!isfinite(remaining) || remaining <= 0.0f)
		return 0.0f;
	if (attempts < 0)
		attempts = 0;
	if (completions < 0)
		completions = 0;
	if (completions > attempts)
		completions = attempts;
	success = ((float)completions + 1.0f) / ((float)attempts + 2.0f);
	lengthFactor = BotSFJ_ClampSetting(remaining / 2048.0f, 0.0f, 1.0f);
	speedFactor = BotSFJ_ClampSetting((averageSpeed - 250.0f) / 350.0f, 0.0f, 1.0f);
	return BOT_SFJ_TRACK_QUALITY_WALK * success *
		(0.5f * lengthFactor + 0.5f * speedFactor) *
		BotSFJ_ClampSetting(reliability, 0.0f, 1.0f);
}

static inline int BotSFJ_HopRetryDelay(int failures, int lethal)
{
	int delay = lethal ? 60000 : 15000;
	int i;

	for (i = 1; i < failures && delay < 300000; i++)
		delay *= 2;
	return delay > 300000 ? 300000 : delay;
}

static inline int BotSFJ_HopRetryDelayForSpeed(int failures, int lethal, int speed)
{
	const int delay = BotSFJ_HopRetryDelay(failures, lethal);

	return speed ? (delay < 150000 ? delay * 2 : 300000) : delay;
}

static inline int BotSFJ_HopEvidenceRetryDelay(int failures, int passes, int lethal, int speed)
{
	int threshold;

	if (lethal)
		return BotSFJ_HopRetryDelayForSpeed(failures, 1, speed);
	if (!BotSFJ_HopFailuresDominate(failures, passes, BOT_SFJ_HOP_BLOCK_FAILURES))
		return 0;
	threshold = passes + passes / 2 + passes % 2;
	if (threshold < BOT_SFJ_HOP_BLOCK_FAILURES)
		threshold = BOT_SFJ_HOP_BLOCK_FAILURES;
	return BotSFJ_HopRetryDelayForSpeed(failures - threshold + 1, 0, speed);
}

static inline float BotSFJ_HopReliability(int failures, int passes)
{
	const float credit = 1.5f * passes + 1.0f;

	return 0.25f + 0.75f * credit / (credit + failures);
}

static inline void BotSFJ_HopEvidenceBound(int *failures, int *passes)
{
	while (*failures > 16 || *passes > 16 || *failures + *passes > 24)
	{
		*failures = *failures / 2 + *failures % 2;
		*passes = *passes / 2 + *passes % 2;
	}
}

static inline void BotSFJ_HopEvidenceNote(int *failures, int *passes, int success)
{
	BotSFJ_HopEvidenceBound(failures, passes);
	if (success)
		++*passes;
	else
		++*failures;
}

#define BOT_SFJ_ROUTE_STATS_VERSION 16

static inline void BotSFJ_MigrateHopEvidence(int version, int *deaths, int *recentFailures,
	int *recentPasses)
{
	if (version < 13)
	{
		*deaths = 0;
		*recentFailures = 0;
	}
	BotSFJ_HopEvidenceBound(recentFailures, recentPasses);
}

/* A failed suffix must not erase the value of the hops before it. */
static inline float BotSFJ_HopRangeEvidence(const int *failures, const int *passes,
	int entry, int end, int *attempts, int *successes)
{
	float reliability = 0.0f;
	int i;

	*attempts = *successes = 0;
	if (entry < 0 || end <= entry || end > BOT_SFJ_TRACK_MAX_NODES)
		return 1.0f;
	for (i = entry; i < end; i++)
	{
		*successes += passes[i];
		*attempts += passes[i] + failures[i];
		reliability += BotSFJ_HopReliability(failures[i], passes[i]);
	}
	return reliability / (float)(end - entry);
}

static inline float BotSFJ_SpeedReliability(float reliability, int speed)
{
	return speed ? reliability * reliability : reliability;
}

/* Keep the current takeoff, or the terminal landing until its momentum settles. */
static inline int BotSFJ_PendingFailureNode(int completed, int acquiring, int launched,
	int launchedNode, int currentNode, int count)
{
	const int node = launched ? launchedNode : (completed ? count - 1 : currentNode);

	return !acquiring && node >= 0 && node < count ? node : -1;
}

#define BOT_SFJ_PENDING_DEATH_MS 5000
#define BOT_SFJ_TERMINAL_DEATH_MS 1500

static inline int BotSFJ_PendingDeathAllows(int pendingTime, int now, int stat, int statCount,
	int completed)
{
	return pendingTime > 0 && now >= pendingTime &&
		now - pendingTime <= (completed ? BOT_SFJ_TERMINAL_DEATH_MS : BOT_SFJ_PENDING_DEATH_MS) &&
		stat >= 0 && stat < statCount;
}

static inline int BotSFJ_AvailablePrefixEnd(const int *available, int count, int entry)
{
	int end = entry;

	while (end < count && available[end])
		end++;
	return end;
}

static inline int BotSFJ_UsablePrefixFinished(int node, int count, int grounded,
	int launched, int nextAvailable)
{
	return count > 0 && (node >= count ||
		(node > 0 && grounded && !launched && !nextAvailable));
}

static inline int BotSFJ_MomentumCollision(float before, float after,
	int elapsed, int launched, int wallContact, int externallyForced)
{
	return launched && wallContact && !externallyForced &&
		elapsed > 0 && elapsed <= 150 && isfinite(before) && isfinite(after) &&
		before >= 300.0f && after >= 0.0f &&
		before - after >= 200.0f && after <= before * 0.45f;
}

static inline int BotSFJ_GroundRestart(int groundMs, float takeoffDistance)
{
	return groundMs >= 250 || takeoffDistance > 48.0f;
}

static inline int BotSFJ_HopNeedsApproach(int grounded, int launched,
	int groundMs, float takeoffDistance)
{
	return grounded && !launched && groundMs >= 0 &&
		BotSFJ_GroundRestart(groundMs, takeoffDistance);
}

/* -1 is the exported sentinel for an unmeasured ground interval. */
static inline int BotSFJ_TrackTakeoffValid(const float *position, int groundMs)
{
	return groundMs >= -1 && isfinite(position[0]) &&
		isfinite(position[1]) && isfinite(position[2]);
}

/*
 * Mid-route ground restarts re-jump where the bot is when it is already at or
 * past the human's takeoff (along the hop), or still running at least normal
 * speed: walking back to the takeoff and a run-up behind it is backtracking.
 */
#define BOT_SFJ_RESTART_IN_PLACE_RADIUS 48.0f
#define BOT_SFJ_RESTART_IN_PLACE_SPEED 250.0f

static inline int BotSFJ_RestartInPlace(int node, float takeoffDistance, float pastTakeoff, float speed)
{
	return node > 0 && (takeoffDistance <= BOT_SFJ_RESTART_IN_PLACE_RADIUS || pastTakeoff >= 0.0f ||
		speed >= BOT_SFJ_RESTART_IN_PLACE_SPEED);
}

static inline int BotSFJ_ApproachTimedOut(int started, int lastProgress, int now)
{
	return now - started > BOT_SFJ_TRACK_APPROACH_TIMEOUT_MS + 12000 ||
		now - lastProgress > 2000;
}

static inline float BotSFJ_GoalRouteScore(float before, float after, float cost)
{
	if (!isfinite(before) || !isfinite(after) || !isfinite(cost) ||
		before < 0.0f || after < 0.0f || cost < 0.0f)
		return -1.0f;
	return before - after - cost * 0.15f;
}

static inline float BotSFJ_ShortGoalBonus(int hops, int forceStart, float before,
	float after, float approachCost, float reliability)
{
	float gain;

	if (hops < 1 || hops > 2 || !isfinite(before) || !isfinite(after) ||
		!isfinite(approachCost) || before < 0.0f || after < 0.0f || approachCost < 0.0f)
		return 0.0f;
	gain = BotSFJ_ClampSetting(before - after, 0.0f, 128.0f);
	return gain * (forceStart ? 1.5f : 1.0f) *
		BotSFJ_ClampSetting(reliability, 0.0f, 1.0f) / (1.0f + approachCost / 128.0f);
}

#define BOT_SFJ_TRACK_FLEE_GAIN 128.0f

static inline float BotSFJ_EscapeRouteScore(float before, float after, float cost)
{
	if (!isfinite(before) || !isfinite(after) || !isfinite(cost) ||
		before < 0.0f || after < before + BOT_SFJ_TRACK_FLEE_GAIN || cost < 0.0f)
		return -1.0f;
	return after - before - cost * 0.15f;
}

static inline int BotSFJ_EscapeEntryAway(const float *position, const float *entry,
	const float *enemy)
{
	const float moveX = entry[0] - position[0], moveY = entry[1] - position[1];
	const float awayX = position[0] - enemy[0], awayY = position[1] - enemy[1];
	const float lengths = (moveX * moveX + moveY * moveY) * (awayX * awayX + awayY * awayY);

	return isfinite(lengths) && lengths > 0.0f &&
		moveX * awayX + moveY * awayY >= 0.25f * sqrtf(lengths);
}

static inline int BotSFJ_DefensiveRouteEscape(float aggression, int enemy,
	int carryingFlag, float distance, float startDistance)
{
	return enemy && !carryingFlag && isfinite(aggression) && aggression < 0.0f &&
		distance >= startDistance;
}

static inline int BotSFJ_BackwardRouteEscape(int retreat, int enabled)
{
	return retreat && enabled;
}

static inline int BotSFJ_LightRecoveryRoutePriority(int recoveryTargetMatches,
	int retreating, int objective, int danger)
{
	return recoveryTargetMatches && retreating && !objective && !danger;
}

/* Multi-source Dijkstra: seeds are safe approaches, edges are safe connectors.
 * A negative cost means unreachable; first[] keeps the acquisition route. */
static inline void BotSFJ_RoutePathsDirected(int count, const float *edges,
	const float *seed, float *cost, int *first, int *parent, const int *backtrack)
{
	int visited[BOT_SFJ_MAX_TRACK_ROUTES];
	int i, j, step, best;

	if (count < 0 || count > BOT_SFJ_MAX_TRACK_ROUTES)
		return;
	for (i = 0; i < count; i++)
	{
		visited[i] = 0;
		cost[i] = seed[i];
		first[i] = seed[i] >= 0.0f ? i : -1;
		if (parent)
			parent[i] = -1;
	}
	for (step = 0; step < count; step++)
	{
		best = -1;
		for (i = 0; i < count; i++)
			if (!visited[i] && cost[i] >= 0.0f &&
				(best < 0 ||
				 (backtrack && backtrack[first[i]] < backtrack[first[best]]) ||
				 ((!backtrack || backtrack[first[i]] == backtrack[first[best]]) &&
				  cost[i] < cost[best])))
				best = i;
		if (best < 0)
			break;
		visited[best] = 1;
		for (j = 0; j < count; j++)
		{
			const float edge = edges[best * count + j];
			const float next = cost[best] + edge;

			if (!visited[j] && edge >= 0.0f &&
				(cost[j] < 0.0f ||
				 (backtrack && backtrack[first[best]] < backtrack[first[j]]) ||
				 ((!backtrack || backtrack[first[best]] == backtrack[first[j]]) &&
				  next < cost[j])))
			{
				cost[j] = next;
				first[j] = first[best];
				if (parent)
					parent[j] = best;
			}
		}
	}
}

static inline void BotSFJ_RoutePathsWithParents(int count, const float *edges,
	const float *seed, float *cost, int *first, int *parent)
{
	BotSFJ_RoutePathsDirected(count, edges, seed, cost, first, parent, NULL);
}

static inline void BotSFJ_RoutePaths(int count, const float *edges,
	const float *seed, float *cost, int *first)
{
	BotSFJ_RoutePathsWithParents(count, edges, seed, cost, first, NULL);
}

/* Never return a truncated path: its last point would not be the destination. */
static inline int BotSFJ_WalkPath(int destination, const int *parent, int count,
	int *path, int maximum)
{
	int reversed[BOT_SFJ_MAX_TRACK_ROUTES];
	int used = 0, node = destination, i;

	while (node >= 0)
	{
		if (node >= count || used >= count || used >= maximum ||
			used >= BOT_SFJ_MAX_TRACK_ROUTES)
			return 0;
		reversed[used++] = node;
		node = parent[node];
	}
	for (i = 0; i < used; i++)
		path[i] = reversed[used - 1 - i];
	return used;
}

/* Interrupted attempts are not collision failures. Unknown measurements stay neutral. */
static inline float BotSFJ_TrackPerformance(float distance, float durationMs,
	float speedIntegral, float referenceIntegral)
{
	float speed, retention;

	if (!(distance > 0.0f) || !(durationMs > 0.0f) ||
		!isfinite(distance) || !isfinite(durationMs))
		return 1.0f;
	speed = BotSFJ_ClampSetting(distance * 1000.0f / durationMs / 400.0f, 0.25f, 2.5f);
	retention = referenceIntegral > 0.0f ?
		BotSFJ_ClampSetting(speedIntegral / referenceIntegral, 0.25f, 1.5f) : 1.0f;
	return sqrtf(speed * retention);
}

/* A landing node is a progress marker, not an exact touchdown requirement. */
static inline int BotSFJ_TrackNodePassed(const float *origin, const float *from,
	const float *node, int grounded, float tolerance, float heightTolerance)
{
	const float x = origin[0] - node[0];
	const float y = origin[1] - node[1];
	const float dx = node[0] - from[0];
	const float dy = node[1] - from[1];
	const float length = sqrtf(dx * dx + dy * dy);
	float lateral;

	if (grounded && fabsf(origin[2] - node[2]) > heightTolerance)
		return 0;
	if (x * x + y * y <= tolerance * tolerance)
		return 1;
	if (length <= 1.0f || x * dx + y * dy < 0.0f)
		return 0;
	lateral = (x * dy - y * dx) / length;
	return fabsf(lateral) <= tolerance;
}

/* Recorded routes come from humans at a different frame rate, so a bot rarely lands on
 * the recorded spot. Long hops get proportionally more slack (30% of the gap). */
#define BOT_SFJ_TRACK_LOOSE_MIN_TOLERANCE 80.0f
#define BOT_SFJ_TRACK_LOOSE_MAX_TOLERANCE 256.0f
#define BOT_SFJ_TRACK_LOOSE_GAP_FRACTION 0.3f
#define BOT_SFJ_TRACK_LOOSE_HEIGHT 96.0f
#define BOT_SFJ_TRACK_LOOSE_PICKUP_RADIUS 192.0f

static inline float BotSFJ_TrackNodeTolerance(float baseTolerance, float gapLength, int loosen)
{
	float t;

	if (!loosen)
		return baseTolerance;
	t = gapLength * BOT_SFJ_TRACK_LOOSE_GAP_FRACTION;
	if (t < baseTolerance)
		t = baseTolerance;
	if (t < BOT_SFJ_TRACK_LOOSE_MIN_TOLERANCE)
		t = BOT_SFJ_TRACK_LOOSE_MIN_TOLERANCE;
	if (t > BOT_SFJ_TRACK_LOOSE_MAX_TOLERANCE)
		t = BOT_SFJ_TRACK_LOOSE_MAX_TOLERANCE;
	return t;
}

/* Node timeout: the configured value, or longer for hops the human took long to fly. */
static inline int BotSFJ_TrackNodeTimeout(int configuredMs, int recordedAirMs, int loosen)
{
	int t = configuredMs;

	if (loosen && recordedAirMs > 0)
	{
		const int recordedTimeout = recordedAirMs >= 6750 ? 15000 : recordedAirMs * 2 + 1500;
		if (recordedTimeout > t)
			t = recordedTimeout;
	}
	return t > 15000 ? 15000 : t;
}

static inline int BotSFJ_TrackAirTimeout(int route, int configuredMs, int recordedAirMs, int loosen)
{
	const int timeout = route && loosen ?
		BotSFJ_TrackNodeTimeout(configuredMs, recordedAirMs, loosen) : 1500;

	return timeout < 1500 ? 1500 : timeout;
}

/* Horizontal distance squared from origin to node. */
static inline float BotSFJ_Dist2DSq(const float *a, const float *b)
{
	const float x = a[0] - b[0];
	const float y = a[1] - b[1];

	return x * x + y * y;
}

/* How many nodes to skip when the bot is already closer to a later landing. */
static inline int BotSFJ_TrackSkipAhead(const float *origin, const float *nodesXYZ, int current,
	int nodeCount, int maxSkip)
{
	int k, best = 0;
	float bestDist;

	if (current < 0 || current >= nodeCount)
		return 0;
	bestDist = BotSFJ_Dist2DSq(origin, &nodesXYZ[current * 3]);
	for (k = 1; k <= maxSkip && current + k < nodeCount; k++)
	{
		const float d = BotSFJ_Dist2DSq(origin, &nodesXYZ[(current + k) * 3]);

		if (d < bestDist)
		{
			bestDist = d;
			best = k;
		}
	}
	return best;
}

static inline int BotSFJ_ContinuitySlowedOut(float peakSpeed, float speed,
	float groundSpeed)
{
	return groundSpeed > 0.0f && peakSpeed > groundSpeed * 1.1f &&
		speed < groundSpeed * 0.8f;
}

static inline int BotSFJ_WaypointBudget(int budget)
{
	return budget < 1 ? 1 : (budget > 512 ? 512 : budget);
}

static inline int BotSFJ_WaypointVisible(int visibility)
{
	return visibility != 0 && visibility != 2;
}

static inline int BotSFJ_UseClippedForwardTarget(int passed, float endpointProgress,
	float firstTargetDistance)
{
	return passed && (endpointProgress < 0.0f || firstTargetDistance > 640.0f);
}

/* Horizontal progress only: a validated jump may be well above its trail. */
static inline int BotSFJ_WaypointPassed(const float *origin, const float *waypoint,
	const float *direction, float halfWidth)
{
	const float x = origin[0] - waypoint[0];
	const float y = origin[1] - waypoint[1];
	const float progress = x * direction[0] + y * direction[1];
	const float lateral = x * direction[1] - y * direction[0];

	return progress >= 0.0f && lateral * lateral <= halfWidth * halfWidth;
}

static inline int BotSFJ_AdvanceLinkAllows(int requiredFlags, int linked,
	int passable, float heightDelta, float baseHeightDelta, float alignment,
	float endpointProgress)
{
	return !requiredFlags && linked && passable &&
		fabsf(heightDelta) <= 32.0f && fabsf(baseHeightDelta) <= 64.0f &&
		alignment >= 0.9f && endpointProgress >= 0.0f;
}

static inline int BotSFJ_AdvanceDropLinkAllows(int requiredFlags, int linked,
	int passable, float heightDelta, float baseHeightDelta, float alignment,
	float endpointProgress, float maxDrop)
{
	return !requiredFlags && linked && passable &&
		BotSFJ_HeightAllows(heightDelta, 32.0f, maxDrop) &&
		BotSFJ_HeightAllows(baseHeightDelta, 64.0f, maxDrop) &&
		alignment >= 0.9f && endpointProgress >= 0.0f;
}

static inline int BotSFJ_StartIntervalMs(int frequency)
{
	if (frequency <= 0)
		return 0;
	if (frequency > 1000)
		frequency = 1000;
	return 100000 / frequency;
}

static inline int BotSFJ_CombatStartInterval(int frequency, int prior, int learned)
{
	const float bonus = BotSFJ_ClampSetting((float)prior + (float)learned, -30.0f, 30.0f);

	return (int)((float)BotSFJ_StartIntervalMs(frequency) * (1.0f - bonus * 0.01f));
}

static inline int BotSFJ_WaypointSkipAllows(int requiredFlags, float heightDelta,
	float alignment, int clearPath)
{
	return !requiredFlags && fabsf(heightDelta) <= 32.0f &&
		alignment >= 0.9f && clearPath;
}

typedef enum
{
	BOT_SFJ_PHASE_OFF = 0,
	BOT_SFJ_PHASE_PREPARE,
	BOT_SFJ_PHASE_TAKEOFF,
	BOT_SFJ_PHASE_AIR,
	BOT_SFJ_PHASE_LANDING,
	BOT_SFJ_PHASE_REJUMP,
	BOT_SFJ_PHASE_ABORT
} bot_sfj_phase_t;

typedef enum
{
	BOT_SFJ_INTENT_NONE = 0,
	BOT_SFJ_INTENT_NAVIGATION,
	BOT_SFJ_INTENT_RETREAT,
	BOT_SFJ_INTENT_PURSUIT
} bot_sfj_intent_t;

/*
 * Hard conflicts always block and abort a strafe jump. Soft conflicts (queued
 * attack/jump/crouch/walk, weapon cooldown, saber specials, navigation jump
 * timers) only block initiation; once the controller is mid-jump they are
 * ignored and the navigation jump/crouch/walk inputs are masked.
 */
typedef enum
{
	BOT_SFJ_CONFLICT_NONE = 0,
	BOT_SFJ_CONFLICT_SOFT,
	BOT_SFJ_CONFLICT_HARD
} bot_sfj_conflict_t;

static inline int BotSFJ_PhaseInProgress(bot_sfj_phase_t phase)
{
	return phase == BOT_SFJ_PHASE_TAKEOFF || phase == BOT_SFJ_PHASE_AIR ||
		phase == BOT_SFJ_PHASE_LANDING || phase == BOT_SFJ_PHASE_REJUMP;
}

static inline int BotSFJ_ConflictBlocks(bot_sfj_conflict_t conflict, bot_sfj_phase_t phase)
{
	if (conflict == BOT_SFJ_CONFLICT_HARD)
		return 1;
	if (conflict == BOT_SFJ_CONFLICT_SOFT)
		return !BotSFJ_PhaseInProgress(phase);
	return 0;
}

static inline int BotSFJ_IntentIsFresh(int now, int intentTime)
{
	return intentTime > 0 && now >= intentTime &&
		now - intentTime <= BOT_SFJ_INTENT_MAX_AGE_MS;
}

static inline int BotSFJ_UpdatePursuitLatchEx(int latched, float distance,
	float previousDistance, int elapsedMs, float startDistance, float stopDistance)
{
	float separationRate;

	if (elapsedMs <= 0 || elapsedMs > 1000 || previousDistance <= 0.0f)
		return distance >= stopDistance ? latched : 0;
	separationRate = (distance - previousDistance) * 1000.0f / (float)elapsedMs;
	if (latched)
		return distance > stopDistance &&
			separationRate > BOT_SFJ_PURSUIT_STOP_RATE;
	return distance >= startDistance &&
		separationRate >= BOT_SFJ_PURSUIT_START_RATE;
}

static inline int BotSFJ_UpdatePursuitLatch(int latched, float distance, float previousDistance,
	int elapsedMs)
{
	return BotSFJ_UpdatePursuitLatchEx(latched, distance, previousDistance, elapsedMs,
		BOT_SFJ_PURSUIT_START_DISTANCE, BOT_SFJ_PURSUIT_STOP_DISTANCE);
}

static inline int BotSFJ_HoldLostSightPursuit(int latched, int chasing, int visible,
	int observationAgeMs, float distance, float stopDistance)
{
	return latched && chasing && !visible && observationAgeMs >= 0 &&
		observationAgeMs <= 2000 && isfinite(distance) && isfinite(stopDistance) &&
		distance > stopDistance;
}

/* Pursuit start distance from bot_minstrafe and disposition. Positive
 * aggression shortens it; negative aggression lengthens it up to 1.5x. */
static inline float BotSFJ_PursuitStartDistance(float minStrafe, float aggression, int advantage)
{
	float start;

	(void)advantage;
	if (minStrafe <= 0.0f)
		return 0.0f;
	if (!isfinite(aggression))
		aggression = 0.0f;
	if (aggression > 1.0f) aggression = 1.0f;
	if (aggression < -1.0f) aggression = -1.0f;
	start = minStrafe * (1.0f - 0.5f * aggression);
	if (aggression > 0.0f && start < 160.0f)
		start = minStrafe < 160.0f ? minStrafe : 160.0f;
	return start;
}

/* Stop distance used with a configurable start distance (bot_minstrafe). */
static inline float BotSFJ_StopDistanceFor(float startDistance)
{
	if (startDistance <= 0.0f)
		return 0.0f;
	return startDistance * (BOT_SFJ_PURSUIT_STOP_DISTANCE / BOT_SFJ_PURSUIT_START_DISTANCE);
}

/*
 * Escape strafes may start once the bot is outside saber range instead of waiting for
 * the full bot_minstrafe gap: humans escaped at strafe speed almost as often as they
 * chased (396 vs 472 episodes), bots rarely (49 vs 122). bot_minstrafe below this
 * still wins, and 0 keeps "no minimum".
 */
#define BOT_SFJ_ESCAPE_MIN_DISTANCE 128.0f

static inline float BotSFJ_EscapeStartDistance(float minStrafe)
{
	if (minStrafe <= 0.0f)
		return 0.0f;
	return minStrafe < BOT_SFJ_ESCAPE_MIN_DISTANCE ? minStrafe : BOT_SFJ_ESCAPE_MIN_DISTANCE;
}

static inline float BotSFJ_EscapingPursuitStartDistance(float minStrafe,
	float aggression, int advantage)
{
	if (isfinite(aggression) && (aggression > 0.0f || (advantage && aggression >= 0.0f)))
		minStrafe = BotSFJ_EscapeStartDistance(minStrafe);
	return BotSFJ_PursuitStartDistance(minStrafe, aggression, advantage);
}

static inline int BotSFJ_CanOwnInput(int enabled, int freshIntent, int eligible,
	bot_sfj_phase_t phase)
{
	return enabled && freshIntent && eligible &&
		phase != BOT_SFJ_PHASE_OFF && phase != BOT_SFJ_PHASE_ABORT;
}

static inline bot_sfj_phase_t BotSFJ_NextPhase(bot_sfj_phase_t phase, int enabled,
	int freshIntent, int eligible, int grounded, int phaseAgeMs)
{
	if (!enabled)
		return BOT_SFJ_PHASE_OFF;
	if (!freshIntent || !eligible)
		return BOT_SFJ_PHASE_ABORT;

	switch (phase)
	{
	case BOT_SFJ_PHASE_PREPARE:
		return grounded && phaseAgeMs > 0 ? BOT_SFJ_PHASE_TAKEOFF : phase;
	case BOT_SFJ_PHASE_TAKEOFF:
	case BOT_SFJ_PHASE_REJUMP:
		return grounded ? phase : BOT_SFJ_PHASE_AIR;
	case BOT_SFJ_PHASE_AIR:
		return grounded ? BOT_SFJ_PHASE_LANDING : phase;
	case BOT_SFJ_PHASE_LANDING:
		return grounded && phaseAgeMs > 0 ? BOT_SFJ_PHASE_REJUMP : phase;
	default:
		return phase;
	}
}

static inline float BotSFJ_AngleDelta(float angle1, float angle2)
{
	float delta = fmodf(angle1 - angle2, 360.0f);
	if (delta > 180.0f)
		delta -= 360.0f;
	else if (delta < -180.0f)
		delta += 360.0f;
	return delta;
}

static inline float BotSFJ_SteerYaw(float previousYaw, float targetYaw, float maxDelta)
{
	float delta = BotSFJ_AngleDelta(targetYaw, previousYaw);

	if (delta > maxDelta)
		delta = maxDelta;
	else if (delta < -maxDelta)
		delta = -maxDelta;
	return previousYaw + delta;
}

/*
 * Human airborne wish-to-velocity angle by speed: median over WA/WD airborne
 * frames of strafetrack_inputs (2).csv (326 routes), where the wish yaw is
 * yaw + atan2(-rightmove, forwardmove) and the velocity heading comes from the
 * position change between frames.  See docs/bot-cvar-outline.md.
 */
static inline float BotSFJ_HumanWishOffset(float speed)
{
	static const float speeds[] = { 200.0f, 300.0f, 400.0f, 500.0f, 600.0f, 700.0f };
	static const float offsets[] = { 36.0f, 52.0f, 63.5f, 69.0f, 72.0f, 72.0f };
	int i;

	if (!(speed > speeds[0]))
		return offsets[0];
	for (i = 1; i < 6; i++)
	{
		if (speed <= speeds[i])
			return offsets[i - 1] + (offsets[i] - offsets[i - 1]) *
				(speed - speeds[i - 1]) / (speeds[i] - speeds[i - 1]);
	}
	return offsets[5];
}

/* PM_Accelerate's maximum-gain angle between velocity and wish direction. */
static inline float BotSFJ_OptimalWishOffset(float speed, float wishSpeed,
	float airAccelerate, float commandSeconds)
{
	float cosine;

	if (!(speed > 0.0f))
		return 0.0f;
	cosine = (wishSpeed - airAccelerate * commandSeconds * wishSpeed) / speed;
	if (cosine < -1.0f)
		cosine = -1.0f;
	else if (cosine > 1.0f)
		cosine = 1.0f;
	return acosf(cosine) * 57.29577951308232f;
}

#define BOT_SFJ_HUMAN_EXTRA_MAX 12.0f
#define BOT_SFJ_WISH_OFFSET_MAX 74.0f
#define BOT_SFJ_CORNER_OFFSET_MAX 90.0f
#define BOT_SFJ_ROUTE_CLAMP 74.0f
/* Frame time of the strafetrack sample the human offsets were measured at. */
#define BOT_SFJ_HUMAN_SAMPLE_SECONDS 0.033f

/*
 * PM_AirMove uses PM_Accelerate(wishdir, ps->speed, pm_airaccelerate). Aim the
 * world wish direction at that acceleration boundary, widened by the margin
 * humans keep beyond it at this speed (they trade a little gain for turning),
 * and clamp toward the route. side > 0 turns left (wish left of velocity).
 * Command axes get their own view-yaw compensation below.
 */
static inline float BotSFJ_CommandYawCapped(float routeYaw, float velocityX, float velocityY,
	float wishSpeed, float airAccelerate, float commandSeconds, int side, float wishCap)
{
	const float radiansToDegrees = 57.29577951308232f;
	float speed = sqrtf(velocityX * velocityX + velocityY * velocityY);
	float velocityYaw;
	float offset;
	float extra;
	float yaw;

	if (speed < 32.0f || wishSpeed <= 0.0f)
		return routeYaw;
	if (commandSeconds < 0.001f)
		commandSeconds = 0.001f;
	else if (commandSeconds > 0.1f)
		commandSeconds = 0.1f;
	offset = BotSFJ_OptimalWishOffset(speed, wishSpeed, airAccelerate, commandSeconds);
	extra = BotSFJ_HumanWishOffset(speed) - BotSFJ_OptimalWishOffset(speed, wishSpeed,
		airAccelerate, BOT_SFJ_HUMAN_SAMPLE_SECONDS);
	if (extra > BOT_SFJ_HUMAN_EXTRA_MAX)
		extra = BOT_SFJ_HUMAN_EXTRA_MAX;
	if (extra > 0.0f)
		offset += extra;
	wishCap = BotSFJ_ClampSetting(wishCap, BOT_SFJ_WISH_OFFSET_MAX, BOT_SFJ_CORNER_OFFSET_MAX);
	/*
	 * Recorded corners trade a little acceleration for turning, but never past
	 * 90 degrees (beyond that the wish only brakes, it does not turn faster)
	 * and never further than the remaining turn (that overshoots the corner).
	 */
	velocityYaw = atan2f(velocityY, velocityX) * radiansToDegrees;
	if (wishCap > BOT_SFJ_WISH_OFFSET_MAX)
	{
		float turn = BotSFJ_AngleDelta(routeYaw, velocityYaw) * (side < 0 ? -1.0f : 1.0f);
		if (turn > wishCap)
			turn = wishCap;
		if (turn > offset)
			offset = turn;
	}
	if (offset > wishCap)
		offset = wishCap;
	velocityYaw = atan2f(velocityY, velocityX) * radiansToDegrees;
	yaw = velocityYaw + (side < 0 ? -offset : offset);
	if (BotSFJ_AngleDelta(yaw, routeYaw) > BOT_SFJ_ROUTE_CLAMP)
		yaw = routeYaw + BOT_SFJ_ROUTE_CLAMP;
	else if (BotSFJ_AngleDelta(yaw, routeYaw) < -BOT_SFJ_ROUTE_CLAMP)
		yaw = routeYaw - BOT_SFJ_ROUTE_CLAMP;
	return yaw;
}

static inline float BotSFJ_CommandYaw(float routeYaw, float velocityX, float velocityY,
	float wishSpeed, float airAccelerate, float commandSeconds, int side)
{
	return BotSFJ_CommandYawCapped(routeYaw, velocityX, velocityY, wishSpeed,
		airAccelerate, commandSeconds, side, BOT_SFJ_WISH_OFFSET_MAX);
}

/*
 * Wish offset a corner actually needs. PM_Accelerate rotates the velocity at
 * airAccel * wishSpeed * sin(offset) / speed rad/s, so the offset that turns
 * `turn` degrees over `travel` units is asin(rate * speed / (airAccel * wishSpeed)).
 * Clamped to [74, 90]: more than 90 degrees brakes without turning faster.
 */
static inline float BotSFJ_CornerRequiredOffset(float turn, float travel, float speed,
	float wishSpeed, float airAccel)
{
	float rate;
	float sine;

	turn = fabsf(turn);
	if (turn < 1.0f)
		return BOT_SFJ_WISH_OFFSET_MAX;
	if (speed < 32.0f || wishSpeed <= 0.0f || airAccel <= 0.0f)
		return BOT_SFJ_CORNER_OFFSET_MAX;
	if (travel < 16.0f)
		travel = 16.0f;
	rate = turn * 0.017453292519943295f * speed / travel;
	sine = rate * speed / (airAccel * wishSpeed);
	if (sine >= 1.0f)
		return BOT_SFJ_CORNER_OFFSET_MAX;
	return BotSFJ_ClampSetting(asinf(sine) * 57.29577951308232f,
		BOT_SFJ_WISH_OFFSET_MAX, BOT_SFJ_CORNER_OFFSET_MAX);
}

static inline float BotSFJ_CornerWishCap(int trusted, float turn, float travel, float speed,
	float wishSpeed, float airAccel)
{
	if (!trusted)
		return BOT_SFJ_WISH_OFFSET_MAX;
	return BotSFJ_CornerRequiredOffset(turn, travel, speed, wishSpeed, airAccel);
}
static inline int BotSFJ_SelectSide(float routeYaw, float velocityX, float velocityY,
	int fallbackSide)
{
	const float radiansToDegrees = 57.29577951308232f;
	float speed = sqrtf(velocityX * velocityX + velocityY * velocityY);
	float velocityYaw;
	float routeDelta;

	if (speed < 32.0f)
		return fallbackSide < 0 ? -1 : 1;
	velocityYaw = atan2f(velocityY, velocityX) * radiansToDegrees;
	routeDelta = BotSFJ_AngleDelta(routeYaw, velocityYaw);
	if (routeDelta > 5.0f)
		return 1;
	if (routeDelta < -5.0f)
		return -1;
	return fallbackSide < 0 ? -1 : 1;
}

static inline int BotSFJ_JumpPressed(bot_sfj_phase_t phase, int grounded)
{
	return grounded &&
		(phase == BOT_SFJ_PHASE_TAKEOFF || phase == BOT_SFJ_PHASE_REJUMP);
}

/* A queued release is not evidence until pmove has consumed its usercmd. */
static inline int BotSFJ_JumpReleaseConfirmed(int releaseTime, int commandTime,
	int jumpHeld)
{
	return releaseTime > 0 && commandTime >= releaseTime && !jumpHeld;
}

static inline bot_sfj_phase_t BotSFJ_ReleasedNextPhase(bot_sfj_phase_t phase,
	int grounded, int phaseAgeMs, int releaseConfirmed)
{
	if (grounded && (phase == BOT_SFJ_PHASE_AIR || phase == BOT_SFJ_PHASE_LANDING))
		return releaseConfirmed ? BOT_SFJ_PHASE_REJUMP : BOT_SFJ_PHASE_LANDING;
	return BotSFJ_NextPhase(phase, 1, 1, 1, grounded, phaseAgeMs);
}

/*
 * Strafe keys for a turn side (side > 0 turns left, as in BotSFJ_CommandYaw):
 * a left turn holds A (W+A full beat, A alone side-only), a right turn D, as
 * humans do. With the wish direction at velocity +/- offset this keeps the view
 * within about 25 degrees of the velocity. Positive rightmove points clockwise
 * in JKA; BotSFJ_ViewYawForAxes compensates view yaw so the resulting world wish
 * direction is identical to the predictor's.
 */
static inline void BotSFJ_HalfBeatAxes(int side, int strafeOnly,
	int *forward, int *right)
{
	*forward = strafeOnly ? 0 : 127;
	*right = side < 0 ? 127 : -127;
}

static inline float BotSFJ_AxesYaw(int forward, int right)
{
	if (!forward && !right)
		return 0.0f;
	return atan2f((float)right, (float)forward) * 57.29577951308232f;
}

static inline float BotSFJ_WorldWishYaw(float viewYaw, int forward, int right)
{
	return viewYaw - BotSFJ_AxesYaw(forward, right);
}

static inline float BotSFJ_ViewYawForAxes(float wishYaw, int forward, int right)
{
	return wishYaw + BotSFJ_AxesYaw(forward, right);
}

/*
 * With a rate-limited view, pick the keys whose world wish direction is closest
 * to the wanted one: the hop's style, the other style on the same side, or the
 * forward key alone (the W-only frames humans pass through during a side
 * switch). Backward strafes mirror every candidate. Returns the remaining error.
 */
static inline float BotSFJ_PickAxesForView(float viewYaw, float wishYaw, int side,
	int strafeOnly, int backward, int *forward, int *right)
{
	int candidateForward[3], candidateRight[3];
	float best = 1000.0f;
	int i;

	BotSFJ_HalfBeatAxes(side, strafeOnly, &candidateForward[0], &candidateRight[0]);
	BotSFJ_HalfBeatAxes(side, !strafeOnly, &candidateForward[1], &candidateRight[1]);
	candidateForward[2] = 127;
	candidateRight[2] = 0;
	for (i = 0; i < 3; i++)
	{
		float error;

		if (backward)
		{
			candidateForward[i] = -candidateForward[i];
			candidateRight[i] = -candidateRight[i];
		}
		error = fabsf(BotSFJ_AngleDelta(viewYaw - BotSFJ_AxesYaw(candidateForward[i],
			candidateRight[i]), wishYaw));
		if (error < best - 0.01f)
		{
			best = error;
			*forward = candidateForward[i];
			*right = candidateRight[i];
		}
	}
	return best;
}

#define BOT_SFJ_ESCAPE_VIEW_CONE 60.0f

static inline float BotSFJ_CircleWishYaw(float routeYaw, int side, int ageMs, int backward)
{
	const float swing = (backward ? 15.0f : 30.0f) *
		(1.0f - BotSFJ_ClampSetting((float)ageMs, 0.0f, 120.0f) / 120.0f);

	return routeYaw - (side < 0 ? -swing : swing);
}

static inline int BotSFJ_EscapeTargetInView(float viewYaw, float targetYaw)
{
	return fabsf(BotSFJ_AngleDelta(viewYaw, targetYaw)) <= BOT_SFJ_ESCAPE_VIEW_CONE;
}

/* Change inverse key style, never the validated world-space wish direction. */
static inline int BotSFJ_BackwardTargetView(float wishYaw, float targetYaw, int side,
	int strafeOnly, int *forward, int *right, float *viewYaw)
{
	int candidateForward[3], candidateRight[3];
	int i, best = -1;
	float bestError = BOT_SFJ_ESCAPE_VIEW_CONE + 0.01f;

	BotSFJ_HalfBeatAxes(side, strafeOnly, &candidateForward[0], &candidateRight[0]);
	BotSFJ_HalfBeatAxes(side, !strafeOnly, &candidateForward[1], &candidateRight[1]);
	candidateForward[2] = 127;
	candidateRight[2] = 0;
	for (i = 0; i < 3; i++)
	{
		const float yaw = BotSFJ_ViewYawForAxes(wishYaw, -candidateForward[i], -candidateRight[i]);
		const float error = fabsf(BotSFJ_AngleDelta(yaw, targetYaw));

		if (BotSFJ_EscapeTargetInView(yaw, targetYaw) && error < bestError)
		{
			best = i;
			bestError = error;
			if (!i)
				break;
		}
	}
	if (best < 0)
		return 0;
	*forward = -candidateForward[best];
	*right = -candidateRight[best];
	*viewYaw = BotSFJ_ViewYawForAxes(wishYaw, *forward, *right);
	return 1;
}

/* Side-only input preserves the safe escape wish while looking across it.
 * Off-axis routes keep the normal inverse-key controller, not an unsafe detour. */
static inline int BotSFJ_RetreatCircleView(float wishYaw, float targetYaw, int side,
	int *forward, int *right, float *viewYaw)
{
	if (!isfinite(wishYaw) || !isfinite(targetYaw) ||
		fabsf(BotSFJ_AngleDelta(wishYaw, targetYaw)) < 160.0f)
		return 0;
	*forward = 0;
	*right = side < 0 ? -127 : 127;
	*viewYaw = BotSFJ_ViewYawForAxes(wishYaw, *forward, *right);
	return 1;
}

/*
 * Human-shaped strafe aim. On the ground (circle-jump preparation and the
 * takeoff command) the view flicks to the target. Early in the air it settles
 * quickly, later it tracks slowly: the humans' takeoff yaw rate has a median of
 * 80 and a 90th percentile of 200 deg/s, steady flight 40-60 and 100-120 deg/s.
 * Recorded per-hop rates raise the bot's limit; lower skill turns slower.
 * Returns the maximum yaw rate in deg/s, 0 for no limit.
 */
#define BOT_SFJ_TAKEOFF_SETTLE_MS 150

static inline float BotSFJ_ViewYawRate(float skill, int grounded, int airMs,
	float recordedTakeoffRate, float recordedAirRate)
{
	float rate;

	if (grounded)
		return 0.0f;
	if (!(skill >= 1.0f))
		skill = 1.0f;
	else if (skill > 10.0f)
		skill = 10.0f;
	if (airMs < BOT_SFJ_TAKEOFF_SETTLE_MS)
	{
		if (skill >= 10.0f)
			return 0.0f;
		rate = 200.0f + 20.0f * skill;
		if (recordedTakeoffRate > 0.0f && isfinite(recordedTakeoffRate))
		{
			const float recorded = BotSFJ_ClampSetting(recordedTakeoffRate * 1.25f, 0.0f, 720.0f);

			if (recorded > rate)
				rate = recorded;
		}
		return rate;
	}
	rate = 60.0f + 6.0f * skill;
	if (recordedAirRate > 0.0f && isfinite(recordedAirRate))
	{
		const float recorded = BotSFJ_ClampSetting(recordedAirRate * 2.0f, 0.0f, 240.0f);

		if (recorded > rate)
			rate = recorded;
	}
	return rate;
}

/*
 * Per-hop human style copied from a recorded route node (node_style in the
 * .botroute): side-only share of the airborne frames (-1 unknown), when the
 * strafe side switched as a percentage of the air time (0 none), the first
 * strafe key side (+1 D, -1 A, 0 unknown), and the takeoff/flight yaw rates.
 */
typedef struct
{
	int sideOnlyPct;
	int switchPct;
	int firstSide;
	float takeoffRate;
	float airRate;
	int airMs;
	int forceJump;		/* the human force jumped on this hop */
	float forceHeight;	/* peak height above the takeoff point */
} bot_sfj_hop_style_t;

static inline void BotSFJ_HopStyleClear(bot_sfj_hop_style_t *style)
{
	style->sideOnlyPct = -1;
	style->switchPct = 0;
	style->firstSide = 0;
	style->takeoffRate = 0.0f;
	style->airRate = 0.0f;
	style->airMs = 0;
	style->forceJump = 0;
	style->forceHeight = 0.0f;
}

/* Full beat (W+side) below 400 u/s, where humans rarely let go of forward;
 * above it a half beat alternates with side-only hops on the same side. */
#define BOT_SFJ_SIDE_ONLY_SPEED 400.0f

static inline int BotSFJ_HopStrafeOnly(float speed, int previousStrafeOnly, int recordedSideOnlyPct)
{
	if (recordedSideOnlyPct >= 0)
		return recordedSideOnlyPct >= 50 && speed >= 300.0f;
	if (speed < BOT_SFJ_SIDE_ONLY_SPEED)
		return 0;
	return !previousStrafeOnly;
}

/*
 * Turn side for the next hop: keep turning toward the route, which keeps the
 * side across landings unless the route bends the other way (humans kept it on
 * 85% of hops). Within 20 degrees the recorded human key side decides.
 */
#define BOT_SFJ_HOP_SIDE_ROUTE_DEG 20.0f

static inline int BotSFJ_HopSide(float routeYaw, float velocityX, float velocityY,
	int previousSide, int recordedFirstKeySide)
{
	const float speed = sqrtf(velocityX * velocityX + velocityY * velocityY);

	if (recordedFirstKeySide && (speed < 32.0f ||
		fabsf(BotSFJ_AngleDelta(routeYaw, atan2f(velocityY, velocityX) * 57.29577951308232f)) <=
			BOT_SFJ_HOP_SIDE_ROUTE_DEG))
		return recordedFirstKeySide > 0 ? -1 : 1;
	return BotSFJ_SelectSide(routeYaw, velocityX, velocityY, previousSide);
}

/*
 * Mid-air side switch: at the recorded point of the hop (once), or when the
 * route has drifted more than 10 degrees to the other side of the velocity.
 */
#define BOT_SFJ_AIR_SWITCH_DEG 10.0f

/*
 * velYawRate (deg/s) and leadSeconds predict where the velocity will point by
 * the time the switched keys take effect, so the side flips before the
 * velocity has already swung past the route (which reads as an over-turn).
 */
static inline int BotSFJ_AirSideSwitchLead(int side, float routeYaw, float velocityX, float velocityY,
	int airMs, int recordedAirMs, int switchPct, int *switched, float velYawRate, float leadSeconds)
{
	const float speed = sqrtf(velocityX * velocityX + velocityY * velocityY);
	float delta;
	float lead;

	if (speed < 32.0f)
		return side;
	if (!*switched && switchPct > 0 && switchPct < 100 && recordedAirMs > 0 &&
		airMs * 100 >= recordedAirMs * switchPct)
	{
		*switched = 1;
		side = -side;
	}
	lead = BotSFJ_ClampSetting(velYawRate * leadSeconds, -30.0f, 30.0f);
	delta = BotSFJ_AngleDelta(routeYaw, atan2f(velocityY, velocityX) * 57.29577951308232f + lead);
	if (side > 0 && delta < -BOT_SFJ_AIR_SWITCH_DEG)
		return -1;
	if (side < 0 && delta > BOT_SFJ_AIR_SWITCH_DEG)
		return 1;
	return side;
}

static inline int BotSFJ_AirSideSwitch(int side, float routeYaw, float velocityX, float velocityY,
	int airMs, int recordedAirMs, int switchPct, int *switched)
{
	const float speed = sqrtf(velocityX * velocityX + velocityY * velocityY);
	float delta;

	if (speed < 32.0f)
		return side;
	if (!*switched && switchPct > 0 && switchPct < 100 && recordedAirMs > 0 &&
		airMs * 100 >= recordedAirMs * switchPct)
	{
		*switched = 1;
		side = -side;
	}
	delta = BotSFJ_AngleDelta(routeYaw, atan2f(velocityY, velocityX) * 57.29577951308232f);
	if (side > 0 && delta < -BOT_SFJ_AIR_SWITCH_DEG)
		return -1;
	if (side < 0 && delta > BOT_SFJ_AIR_SWITCH_DEG)
		return 1;
	return side;
}

/*
 * Escape strafes face along the escape route. Unless the bot strafes backwards
 * (view toward the enemy), it must not turn its back on a visible enemy inside
 * max(bot_minstrafe, 384) units.
 */
#define BOT_SFJ_ESCAPE_FACING_GUARD 384.0f

static inline int BotSFJ_EscapeFacingAllows(int backward, int enemyVisible,
	float enemyDistance, float minStrafe)
{
	const float guard = minStrafe > BOT_SFJ_ESCAPE_FACING_GUARD ? minStrafe : BOT_SFJ_ESCAPE_FACING_GUARD;

	return backward || !enemyVisible || enemyDistance >= guard;
}

/*
 * Incremental per-hop style measurement shared by the live recorder (one call
 * per usercmd) and the export backfill of older routes (one call per stored
 * input row). Feed airborne commands only; reset at liftoff.
 */
typedef struct
{
	int airMs;
	int keyed;
	int sideOnly;
	int firstSide;
	int lastSide;
	int switchMs;
	float takeoffRate;
	float airYawSum;
	int airYawMs;
	int forceJump;
	float riseMax;
} bot_sfj_style_accum_t;

static inline void BotSFJ_StyleAccumReset(bot_sfj_style_accum_t *acc)
{
	acc->airMs = 0;
	acc->keyed = 0;
	acc->sideOnly = 0;
	acc->firstSide = 0;
	acc->lastSide = 0;
	acc->switchMs = -1;
	acc->takeoffRate = 0.0f;
	acc->airYawSum = 0.0f;
	acc->airYawMs = 0;
	acc->forceJump = 0;
	acc->riseMax = 0.0f;
}

/* Force jump (levitation active) and the highest point above the takeoff, per airborne command. */
static inline void BotSFJ_StyleAccumForce(bot_sfj_style_accum_t *acc, int levitating, float riseHeight)
{
	if (levitating)
		acc->forceJump = 1;
	if (isfinite(riseHeight) && riseHeight > acc->riseMax)
		acc->riseMax = riseHeight;
}

static inline void BotSFJ_StyleAccumAdd(bot_sfj_style_accum_t *acc, int msec,
	int forwardmove, int rightmove, float yawDelta)
{
	const int side = rightmove > 0 ? 1 : (rightmove < 0 ? -1 : 0);

	if (msec <= 0 || msec > 200 || !isfinite(yawDelta))
		return;
	if (forwardmove || rightmove)
		acc->keyed++;
	if (!forwardmove && rightmove)
		acc->sideOnly++;
	if (side)
	{
		if (!acc->firstSide)
			acc->firstSide = side;
		else if (acc->switchMs < 0 && side != acc->firstSide)
			acc->switchMs = acc->airMs;
		acc->lastSide = side;
	}
	if (acc->airMs < BOT_SFJ_TAKEOFF_SETTLE_MS)
	{
		const float rate = fabsf(yawDelta) * 1000.0f / (float)msec;

		if (rate > acc->takeoffRate)
			acc->takeoffRate = rate;
	}
	else
	{
		acc->airYawSum += fabsf(yawDelta);
		acc->airYawMs += msec;
	}
	acc->airMs += msec;
}

static inline void BotSFJ_StyleAccumFinish(const bot_sfj_style_accum_t *acc, bot_sfj_hop_style_t *style)
{
	BotSFJ_HopStyleClear(style);
	if (acc->airMs <= 0)
		return;
	style->airMs = acc->airMs;
	style->sideOnlyPct = acc->keyed ? acc->sideOnly * 100 / acc->keyed : -1;
	style->switchPct = acc->switchMs > 0 ? acc->switchMs * 100 / acc->airMs : 0;
	style->firstSide = acc->firstSide;
	style->takeoffRate = acc->takeoffRate;
	style->airRate = acc->airYawMs > 0 ? acc->airYawSum * 1000.0f / (float)acc->airYawMs : 0.0f;
	style->forceJump = acc->forceJump;
	style->forceHeight = acc->forceJump ? acc->riseMax : 0.0f;
}

/*
 * Copy a recorded force jump: keep holding jump in the air while rising until
 * the bot is as high above its takeoff as the human got. Only with
 * levitation available; a hop the human did not force jump never holds.
 */
static inline int BotSFJ_ForceJumpHold(int recordedForce, float recordedHeight, int canLevitate,
	int grounded, float riseHeight, float velocityZ)
{
	if (!recordedForce || !canLevitate || grounded || !(velocityZ > 0.0f))
		return 0;
	if (recordedHeight > 0.0f && !(riseHeight < recordedHeight))
		return 0;
	return 1;
}

static inline float BotSFJ_ForceJumpRetryHeight(float recordedHeight, int failures,
	float maximumHeight)
{
	float height = recordedHeight + (float)(failures > 4 ? 4 : (failures < 0 ? 0 : failures)) * 32.0f;

	return BotSFJ_ClampSetting(height, 0.0f, maximumHeight);
}

/* Only use longitudinal misses; lateral misses and ambiguous landings have other causes. */
static inline int BotSFJ_ForceJumpLandingDirection(const float *start, const float *target,
	const float *landing, int flagTarget)
{
	float dx = target[0] - start[0], dy = target[1] - start[1];
	float length = sqrtf(dx * dx + dy * dy), along, lateral;
	float tolerance = flagTarget ? 32.0f : 48.0f;
	if (length < 32.0f)
		return 0;
	dx /= length;
	dy /= length;
	along = (landing[0] - target[0]) * dx + (landing[1] - target[1]) * dy;
	lateral = (landing[0] - target[0]) * -dy + (landing[1] - target[1]) * dx;
	if (!isfinite(along) || !isfinite(lateral) || fabsf(lateral) > 96.0f)
		return 0;
	if (along < -tolerance && landing[2] <= target[2] + 48.0f)
		return 1;
	if (along > tolerance && fabsf(landing[2] - target[2]) <= 64.0f)
		return -1;
	return 0;
}

static inline int BotSFJ_ForceJumpNextHoldAdjustment(int adjustment, int direction)
{
	int next = adjustment + direction * 40;
	return next < -200 ? -200 : next > 200 ? 200 : next;
}

static inline int BotSFJ_ForceJumpChooseTrial(int adjustment, int direction, int best, int bestValid)
{
	int next = BotSFJ_ForceJumpNextHoldAdjustment(adjustment, direction);
	return bestValid && (next - best > 120 || best - next > 120) ? best : next;
}

static inline int BotSFJ_ImprovisedForceTarget(const float *start, const float *target,
	float maximumHeight)
{
	float dx = target[0] - start[0], dy = target[1] - start[1];
	float rise = target[2] - start[2], distance = dx * dx + dy * dy;
	return isfinite(distance) && isfinite(rise) && isfinite(maximumHeight) &&
		distance >= 64.0f * 64.0f && distance <= 512.0f * 512.0f &&
		rise >= 24.0f && rise <= maximumHeight - 16.0f;
}

static inline int BotSFJ_ImprovisedStatMatches(const float *start, const float *target,
	int context, const float *savedStart, const float *savedTarget, int savedContext)
{
	float sx = start[0] - savedStart[0], sy = start[1] - savedStart[1];
	float sz = start[2] - savedStart[2], tx = target[0] - savedTarget[0];
	float ty = target[1] - savedTarget[1], tz = target[2] - savedTarget[2];
	float startDistance = sx * sx + sy * sy + sz * sz;
	float targetDistance = tx * tx + ty * ty + tz * tz;
	return context == savedContext && isfinite(startDistance) && isfinite(targetDistance) &&
		startDistance <= 64.0f * 64.0f && targetDistance <= 48.0f * 48.0f;
}

static inline int BotSFJ_RecordedLandingAllows(float targetX, float targetY,
	float targetZ, float landingX, float landingY, float landingZ, float tolerance)
{
	const float x = landingX - targetX;
	const float y = landingY - targetY;

	return isfinite(x) && isfinite(y) && isfinite(landingZ) &&
		tolerance >= 0.0f && x * x + y * y <= tolerance * tolerance &&
		fabsf(landingZ - targetZ) <= 64.0f;
}

/* Reject hairpins, but allow a gently curving, linked trail to be considered. */
static inline int BotSFJ_CurveSegmentAllows(float localAlignment, float totalAlignment)
{
	return isfinite(localAlignment) && isfinite(totalAlignment) &&
		localAlignment >= 0.70710678f && totalAlignment >= 0.5f;
}

static inline int BotSFJ_AdvanceCurveLinkAllows(int requiredFlags, int linked,
	int passable, float heightDelta, float baseHeightDelta, float alignment,
	float endpointProgress, float maxDrop)
{
	return !requiredFlags && linked && passable &&
		BotSFJ_HeightAllows(heightDelta, 32.0f, maxDrop) &&
		BotSFJ_HeightAllows(baseHeightDelta, 64.0f, maxDrop) &&
		alignment >= 0.5f && endpointProgress >= 0.0f;
}

/*
 * bot_strafe_loosen relaxes obstruction checks that rejected most strafe jumps
 * on stairs, ramps, dense waypoint triangles and brush entities.  Hazard,
 * fall-damage and route-endpoint checks are never relaxed.
 */
static inline float BotSFJ_CorridorLinkRise(int loosen)
{
	return loosen ? 64.0f : 32.0f;
}

static inline float BotSFJ_CorridorBaseRise(int loosen)
{
	return loosen ? 96.0f : 64.0f;
}

static inline float BotSFJ_CorridorMinLength(int loosen, int grounded)
{
	if (!grounded)
		return 64.0f;
	return loosen ? 96.0f : 160.0f;
}

/* Whether an arc contact with an entity may count as a landing or a wall slide. */
static inline int BotSFJ_ArcEntityAllows(int isWorld, int isClient, int landing, int loosen)
{
	if (isWorld)
		return 1;
	if (!loosen)
		return 0;
	/* Brush entities can be landed on; players are only bumped into. */
	return landing ? !isClient : 1;
}

static inline int BotSFJ_EndpointAllows(float startX, float startY,
	float endX, float endY, float landingX, float landingY, float endTolerance)
{
	const float dx = endX - startX;
	const float dy = endY - startY;
	const float length = sqrtf(dx * dx + dy * dy);
	const float progress = (landingX - startX) * dx + (landingY - startY) * dy;

	return length > 1.0f && progress >= 0.0f &&
		progress <= length * (length + endTolerance);
}

static inline int BotSFJ_EndpointPlaneAllows(float fromX, float fromY,
	float endX, float endY, float landingX, float landingY, float endTolerance)
{
	const float dx = endX - fromX;
	const float dy = endY - fromY;
	const float length = sqrtf(dx * dx + dy * dy);
	const float beyond = (landingX - endX) * dx + (landingY - endY) * dy;

	return length > 1.0f && beyond <= endTolerance * length;
}

static inline int BotSFJ_PolylineEndpointAllows(const float points[][3],
	int pointCount, float landingX, float landingY, float endTolerance)
{
	if (pointCount < 2 || pointCount > BOT_SFJ_MAX_CORRIDOR_POINTS)
		return 0;
	return BotSFJ_EndpointPlaneAllows(points[pointCount - 2][0], points[pointCount - 2][1],
		points[pointCount - 1][0], points[pointCount - 1][1], landingX, landingY, endTolerance);
}

/*
 * A grounded JKA jump calls PM_CheckJump once in PM_WalkMove and again from
 * PM_AirMove in the same slice.  The second call applies this levitation
 * launch velocity even when the next user command releases jump.
 */
static inline float BotSFJ_JKALaunchVelocity(int forceLevel, float height,
	int forceEligible)
{
	static const float jumpHeight[] = {32.0f, 96.0f, 192.0f, 384.0f};
	static const float jumpStrength[] = {225.0f, 420.0f, 590.0f, 840.0f};

	if (!forceEligible || forceLevel <= 0 || forceLevel > 3)
		return BOT_SFJ_JUMP_VELOCITY;
	if (height < 0.0f)
		height = 0.0f;
	return ((jumpHeight[forceLevel] - height) / jumpHeight[forceLevel]) *
		jumpStrength[forceLevel] / 10.0f + BOT_SFJ_JUMP_VELOCITY;
}

static inline float BotSFJ_HeldJumpVelocity(int forceLevel, int canLevitate,
	int hasForce, int initialHold, int recordedHold, float targetHeight,
	float height, float velocity)
{
	const int holding = initialHold ||
		(recordedHold && velocity > 0.0f && height < targetHeight);

	if (holding && canLevitate && (height <= 32.0f || hasForce))
		return BotSFJ_JKALaunchVelocity(forceLevel, height, 1);
	if ((holding || recordedHold) && velocity > BOT_SFJ_JUMP_VELOCITY)
		return BOT_SFJ_JUMP_VELOCITY;
	return velocity;
}

static inline void BotSFJ_PredictReleasedVertical(int forceLevel, int forceEligible,
	int hasForcePower, float gravity, int commandMsec, int sliceMsec,
	float *height, float *velocity)
{
	int remaining = commandMsec;
	float z = 0.0f;
	float vz = BOT_SFJ_JUMP_VELOCITY;

	if (sliceMsec < 1)
		sliceMsec = 1;
	while (remaining > 0)
	{
		const int msec = remaining < sliceMsec ? remaining : sliceMsec;
		const float seconds = (float)msec / 1000.0f;
		float nextVz;

		if (forceEligible && forceLevel > 0 && (z <= 32.0f || hasForcePower))
			vz = BotSFJ_JKALaunchVelocity(forceLevel, z, 1);
		else if (vz > BOT_SFJ_JUMP_VELOCITY)
			vz = BOT_SFJ_JUMP_VELOCITY;
		nextVz = vz - gravity * seconds;
		z += (vz + nextVz) * 0.5f * seconds;
		vz = nextVz;
		remaining -= msec;
	}
	if (height)
		*height = z;
	if (velocity)
		*velocity = vz;
}

static inline int BotSFJ_PmoveSliceMsec(int commandMsec, int fixed,
	int fixedMsec, int raceChopped)
{
	if (commandMsec < 1)
		commandMsec = 1;
	if (raceChopped && commandMsec > 8)
		return 8;
	if (fixed)
	{
		if (fixedMsec < 1)
			fixedMsec = 1;
		else if (fixedMsec > 66)
			fixedMsec = 66;
		return commandMsec < fixedMsec ? commandMsec : fixedMsec;
	}
	return commandMsec < 66 ? commandMsec : 66;
}

/*
 * Mirrors BotInputToUserCommand's horizontal projection and directional-bit
 * override order.  Override values are the resulting usercmd axis values.
 */
static inline float BotSFJ_EffectiveMovement(float dirX, float dirY,
	float inputSpeed, float viewYaw, int hasForwardOverride, int forwardOverride,
	int hasRightOverride, int rightOverride, float *worldX, float *worldY)
{
	const float radians = viewYaw * 0.017453292519943295f;
	const float c = cosf(radians);
	const float s = sinf(radians);
	const float scaledSpeed = inputSpeed * 127.0f / 400.0f;
	float forward = c * dirX + s * dirY;
	float right = s * dirX - c * dirY;
	float maximum = fabsf(forward) > fabsf(right) ? fabsf(forward) : fabsf(right);
	float length;

	if (maximum > 0.0f)
	{
		forward *= scaledSpeed / maximum;
		right *= scaledSpeed / maximum;
	}
	if (hasForwardOverride)
		forward = (float)forwardOverride;
	if (hasRightOverride)
		right = (float)rightOverride;
	*worldX = c * forward + s * right;
	*worldY = s * forward - c * right;
	length = sqrtf(*worldX * *worldX + *worldY * *worldY);
	if (length > 0.0f)
	{
		*worldX /= length;
		*worldY /= length;
	}
	return length;
}

static inline int BotSFJ_LandingWithinCorridor(float startX, float startY,
	float endX, float endY, float landingX, float landingY,
	float halfWidth, float endTolerance)
{
	const float routeX = endX - startX;
	const float routeY = endY - startY;
	const float routeLengthSquared = routeX * routeX + routeY * routeY;
	float progress;
	float lateralX;
	float lateralY;

	if (routeLengthSquared <= 1.0f)
		return 0;
	progress = ((landingX - startX) * routeX +
		(landingY - startY) * routeY) / routeLengthSquared;
	if (progress < 0.0f)
		return 0;
	if (progress > 1.0f + endTolerance / sqrtf(routeLengthSquared))
		return 0;
	lateralX = landingX - (startX + progress * routeX);
	lateralY = landingY - (startY + progress * routeY);
	return lateralX * lateralX + lateralY * lateralY <= halfWidth * halfWidth;
}

static inline int BotSFJ_UseIsConflict(int deliberateActionUse,
	int commandButtonUse, int previousUseWasRandom)
{
	return deliberateActionUse ||
		(commandButtonUse && !previousUseWasRandom);
}

/*
 * A steep wall the predicted path only grazes (horizontal motion at most ~20 degrees
 * into it) just slides the player along it in pmove, so it should not veto or abort
 * a strafe jump. Head-on walls, ceilings and floors are not glancing.
 */
#define BOT_SFJ_GLANCING_WALL_DOT 0.35f
#define BOT_SFJ_MAX_WALL_SLIDES 3

static inline int BotSFJ_IsGlancingWall(float normalX, float normalY, float normalZ,
	float velocityX, float velocityY)
{
	const float normalLength = sqrtf(normalX * normalX + normalY * normalY);
	const float speed = sqrtf(velocityX * velocityX + velocityY * velocityY);
	float into;

	if (normalZ >= 0.7f || normalZ < -0.1f || normalLength <= 0.001f || speed <= 1.0f)
		return 0;
	into = -(normalX * velocityX + normalY * velocityY) / (normalLength * speed);
	return into <= BOT_SFJ_GLANCING_WALL_DOT;
}

static inline int BotSFJ_RouteSafetyAllows(int arcClear, int hazardFree,
	int staticLanding, float landingNormalZ, float routeContinuity)
{
	return arcClear && hazardFree && staticLanding &&
		landingNormalZ >= 0.7f && routeContinuity >= 0.8f;
}

/*
 * Re-jumps inside a running chain: a landing that is safe (hazard, trigger, floor
 * slope, drop and fall-speed checks all passed) is accepted outside the corridor
 * tolerance as long as it still heads roughly along the route. Bunny hopping past
 * a ledge or along a wall beats cancelling the next hop. First takeoffs keep the
 * strict corridor rule.
 */
#define BOT_SFJ_CHAIN_MIN_CONTINUITY 0.5f

static inline int BotSFJ_ChainLandingAllows(int chainRunning, int strictAllows,
	float landingNormalZ, float routeContinuity)
{
	if (strictAllows)
		return 1;
	return chainRunning && landingNormalZ >= 0.7f &&
		routeContinuity >= BOT_SFJ_CHAIN_MIN_CONTINUITY;
}

/*
 * Give recoverable speed losses a full second before releasing ownership.
 * Speed telemetry alone does not establish that the loss came from a wall.
 */
#define BOT_SFJ_WALL_SCRAPE_GRACE_MS 1000

static inline int BotSFJ_SlowedOutShouldRelease(int slowedOut, int slowedSince, int now)
{
	if (!slowedOut || slowedSince <= 0)
		return 0;
	return now - slowedSince >= BOT_SFJ_WALL_SCRAPE_GRACE_MS;
}

/*
 * Crouching on the ground at strafe speed starts a roll and ends the hop chain
 * (strafe-track humans crouched airborne 789 frames vs 8 grounded). Navigation and
 * combat-hop crouches are skipped while grounded above ground speed; deliberate
 * roll escapes pass allowRoll.
 */
/* Navigation crouch is held off this long after strafe input while still fast. */
#define BOT_SFJ_POST_LAND_NO_CROUCH_MS 300

static inline int BotSFJ_GroundCrouchAllowed(int grounded, float horizontalSpeed,
	float groundSpeed, int allowRoll)
{
	if (allowRoll || !grounded || groundSpeed <= 0.0f)
		return 1;
	return horizontalSpeed <= groundSpeed;
}

/* Release recorded air crouches before a descending bot reaches the floor. */
static inline float BotSFJ_CrouchLandingProbe(float verticalSpeed, float gravity, int commandMsec)
{
	float seconds;

	if (verticalSpeed > 0.0f)
		return 0.0f;
	seconds = BotSFJ_ClampSetting((float)commandMsec + 50.0f, 50.0f, 250.0f) / 1000.0f;
	if (gravity < 0.0f)
		gravity = 0.0f;
	return 8.0f - verticalSpeed * seconds + 0.5f * gravity * seconds * seconds;
}

/*
 * Wall contact: bots may hit walls directly. The arc keeps going (velocity is
 * clipped like PM_ClipVelocity) while horizontal speed after the contact stays
 * above normal ground speed; at or below it the strafe is over and the bot
 * resumes normal navigation.
 */
/* Sustained sliding can touch the same wall on every 50 ms prediction slice. */
#define BOT_SFJ_MAX_WALL_CONTACTS 64
/* A jump a wall slows out sooner than this is not worth starting. */
#define BOT_SFJ_MIN_USEFUL_FLIGHT_S 0.3f

/* Called only after hazard, lethal-fall, walkable-landing and endpoint checks. */
static inline int BotSFJ_WallSlowdownLandingAllows(int loosen, float slowedAt)
{
	return loosen || slowedAt >= BOT_SFJ_MIN_USEFUL_FLIGHT_S;
}

static inline int BotSFJ_WallContactKeepsStrafe(float speedAfterContact, float groundSpeed)
{
	return groundSpeed > 0.0f && speedAfterContact > groundSpeed;
}

/* In flight: a strafe that has been faster than ground speed and has now
 * dropped to ground speed or below (usually a wall) hands control back. */
static inline int BotSFJ_SlowedOut(float peakSpeed, float horizontalSpeed, float groundSpeed)
{
	return groundSpeed > 0.0f && peakSpeed > groundSpeed && horizontalSpeed <= groundSpeed;
}

/*
 * Human strafe-route recording (bot_strafetrack).
 * A route starts on a circle jump: grounded, forward + strafe held, view
 * turning at least BOT_SFJ_TRACK_MIN_YAW_RATE deg/s, faster than ground speed,
 * jump pressed. Each landing is a node. The route ends once the player has
 * been on the ground at or below ground speed for BOT_SFJ_TRACK_END_MS.
 */
#define BOT_SFJ_TRACK_MIN_YAW_RATE 90.0f
#define BOT_SFJ_TRACK_END_MS 150
#define BOT_SFJ_TRACK_MIN_NODES 1
#define BOT_SFJ_TRACK_MIN_DISTANCE 128.0f
#define BOT_SFJ_TRACK_CONNECTOR_DISTANCE 768.0f

static inline int BotSFJ_TrackCircleJumpStart(int grounded, int forwardMove, int rightMove,
	float yawRate, float horizontalSpeed, float groundSpeed, int jumpPressed)
{
	return grounded && jumpPressed && forwardMove > 0 && rightMove != 0 &&
		fabsf(yawRate) >= BOT_SFJ_TRACK_MIN_YAW_RATE &&
		groundSpeed > 0.0f && horizontalSpeed > groundSpeed;
}

static inline int BotSFJ_TrackLanded(int wasGrounded, int grounded)
{
	return !wasGrounded && grounded;
}

static inline int BotSFJ_AvoidWallrunSide(int side, int selectedBlocked, int otherBlocked)
{
	return selectedBlocked && !otherBlocked ? -side : side;
}

/* Returns the updated "slow on ground since" time (0 = not slow). */
static inline int BotSFJ_TrackSlowSince(int slowSince, int now, int grounded,
	float horizontalSpeed, float groundSpeed)
{
	if (!grounded || horizontalSpeed > groundSpeed)
		return 0;
	return slowSince ? slowSince : (now ? now : 1);
}

static inline int BotSFJ_TrackShouldEnd(int slowSince, int now)
{
	return slowSince && now - slowSince >= BOT_SFJ_TRACK_END_MS;
}

/* Export selection: candidates arrive fastest first. Keep the fastest route near each
 * start area first (starts at least `spacing` apart), then fill the remaining slots in
 * speed order, so the per-map limit covers the whole map instead of one fast corridor. */
static inline int BotSFJ_TrackSelectCoverage(const float *startsXYZ, int count, int maxPick, float spacing,
	unsigned char *picked)
{
	int i, j, n = 0;
	const float spacingSq = spacing * spacing;

	for (i = 0; i < count; i++)
		picked[i] = 0;
	for (i = 0; i < count && n < maxPick; i++)
	{
		int clear = 1;

		for (j = 0; j < i && clear; j++)
		{
			float dx, dy, dz;

			if (!picked[j])
				continue;
			dx = startsXYZ[i * 3] - startsXYZ[j * 3];
			dy = startsXYZ[i * 3 + 1] - startsXYZ[j * 3 + 1];
			dz = startsXYZ[i * 3 + 2] - startsXYZ[j * 3 + 2];
			if (dx * dx + dy * dy + dz * dz < spacingSq)
				clear = 0;
		}
		if (clear)
		{
			picked[i] = 1;
			n++;
		}
	}
	for (i = 0; i < count && n < maxPick; i++)
	{
		if (!picked[i])
		{
			picked[i] = 1;
			n++;
		}
	}
	return n;
}

static inline int BotSFJ_TrackKeep(int nodes, float pathDistance, int touchedHazard)
{
	return !touchedHazard && nodes >= BOT_SFJ_TRACK_MIN_NODES &&
		pathDistance >= BOT_SFJ_TRACK_MIN_DISTANCE;
}

static inline float BotSFJ_TrackConnectorScore(float distance, int durationMs, float evidence)
{
	float seconds;

	if (!isfinite(distance) || distance < BOT_SFJ_TRACK_MIN_DISTANCE ||
		distance > BOT_SFJ_TRACK_CONNECTOR_DISTANCE || durationMs <= 0 ||
		!isfinite(evidence) || evidence <= 0.0f)
		return 0.0f;
	seconds = (float)durationMs / 1000.0f;
	return evidence * distance / (seconds * (seconds + 0.25f));
}

/* Hop count, not path length, identifies short platform/flag connectors. */
static inline float BotSFJ_ShortConnectorScore(int hops, float distance, int durationMs,
	float evidence, float flagDistance)
{
	float seconds, proximity;

	if (hops < 1 || hops > 2 || !isfinite(distance) || distance < BOT_SFJ_TRACK_MIN_DISTANCE ||
		durationMs <= 0 || !isfinite(evidence) || evidence <= 0.0f)
		return 0.0f;
	seconds = (float)durationMs / 1000.0f;
	proximity = isfinite(flagDistance) && flagDistance >= 0.0f ?
		BotSFJ_ClampSetting(1.0f - flagDistance / 1536.0f, 0.0f, 1.0f) : 0.0f;
	return evidence * distance / (seconds * (seconds + 0.25f)) * (1.0f + proximity);
}

/*
 * Hand-authored .botroute strafe-jump hints (start -> end).  A bot is "on" a
 * hint when it is within startRadius of the start, or alongside the route
 * (within halfWidth laterally, heightTolerance of the interpolated route
 * height) before maxProgress of its length.  *progress receives the fraction
 * travelled (0 at the start, negative just behind it).
 */
#define BOT_SFJ_ROUTE_HINT_START_RADIUS 96.0f
#define BOT_SFJ_ROUTE_HINT_HALF_WIDTH 96.0f
#define BOT_SFJ_ROUTE_HINT_HEIGHT_TOLERANCE 64.0f
#define BOT_SFJ_ROUTE_HINT_MAX_PROGRESS 0.85f
#define BOT_SFJ_ROUTE_HINT_SPEED_GATE_PROGRESS 0.5f

static inline int BotSFJ_RouteHintProgress(const float *origin, const float *start,
	const float *end, float startRadius, float halfWidth, float heightTolerance,
	float maxProgress, float *progress)
{
	const float routeX = end[0] - start[0];
	const float routeY = end[1] - start[1];
	const float routeLengthSquared = routeX * routeX + routeY * routeY;
	float routeLength;
	float t;
	float lateralX;
	float lateralY;
	float routeZ;

	if (routeLengthSquared <= 1.0f)
		return 0;
	routeLength = sqrtf(routeLengthSquared);
	t = ((origin[0] - start[0]) * routeX + (origin[1] - start[1]) * routeY) /
		routeLengthSquared;
	if (t < -startRadius / routeLength || t > maxProgress)
		return 0;
	if (t < 0.0f)
	{
		const float dx = origin[0] - start[0];
		const float dy = origin[1] - start[1];

		if (dx * dx + dy * dy > startRadius * startRadius ||
			fabsf(origin[2] - start[2]) > heightTolerance)
			return 0;
	}
	else
	{
		lateralX = origin[0] - (start[0] + t * routeX);
		lateralY = origin[1] - (start[1] + t * routeY);
		routeZ = start[2] + t * (end[2] - start[2]);
		if (lateralX * lateralX + lateralY * lateralY > halfWidth * halfWidth ||
			fabsf(origin[2] - routeZ) > heightTolerance)
			return 0;
	}
	if (progress)
		*progress = t;
	return 1;
}

/*
 * min_speed from a route hint: the first part of the route is for building
 * speed, but past the gate a grounded bot slower than min_speed must not take
 * off on the hint (it would come up short of the gap).
 */
static inline int BotSFJ_RouteHintSpeedAllows(float progress, int grounded,
	float horizontalSpeed, float minSpeed)
{
	if (minSpeed <= 0.0f || !grounded ||
		progress < BOT_SFJ_ROUTE_HINT_SPEED_GATE_PROGRESS)
		return 1;
	return horizontalSpeed >= minSpeed;
}

/*
 * Waypoint navigation anti-backtracking.  Bots keep a small ring of recently
 * reached waypoints (stored as index + 1, 0 = empty) and avoid re-picking them
 * when they re-path.  A bot whose distance to its waypoint destination has not
 * improved by BOT_NAV_PROGRESS_MIN_GAIN for BOT_NAV_PROGRESS_STALL_MS is stuck.
 */
#define BOT_NAV_RECENT_WAYPOINTS 8
#define BOT_NAV_PROGRESS_STALL_MS 3000
#define BOT_NAV_PROGRESS_MIN_GAIN 32.0f

static inline int BotNav_RecentContains(const int *ring, int count, int index)
{
	int i;

	if (!ring || index < 0)
		return 0;
	for (i = 0; i < count; i++)
	{
		if (ring[i] == index + 1)
			return 1;
	}
	return 0;
}

/*
 * Waypoint skip goals.  bot_waypointskip picks a goal that many trail points
 * ahead; the bot follows the points in between and chains a new goal when it
 * arrives.  A single failed step must not reverse the bot along its trail.
 */
#define BOT_NAV_MAX_WAYPOINT_SKIP 256
#define BOT_NAV_SKIP_SHORTCUT_STEPS 8
#define BOT_NAV_SKIP_FLIP_DELAY_MS 750
#define BOT_NAV_SKIP_MIN_PROGRESS 16.0f

static inline int BotNav_WaypointSkipCap(int skip)
{
	return skip < 0 ? 0 : (skip > BOT_NAV_MAX_WAYPOINT_SKIP ? BOT_NAV_MAX_WAYPOINT_SKIP : skip);
}

/* Trail steps still separating index from goal when walking with step (+1/-1); -1 when goal is behind. */
static inline int BotNav_StepsToGoal(int index, int goal, int step)
{
	const int steps = (goal - index) * (step < 0 ? -1 : 1);

	return steps < 0 ? -1 : steps;
}

/*
 * Score for an off-trail linked neighbour.  It must not be a point the bot just
 * left, must head roughly toward the goal and must get meaningfully closer.
 * Returns a negative value when the neighbour is not acceptable.
 */
static inline float BotNav_GoalNeighborScore(float distanceBefore, float distanceAfter,
	float alignment, int recent)
{
	const float gain = distanceBefore - distanceAfter;

	if (recent || !isfinite(gain) || !isfinite(alignment) || alignment < 0.5f ||
		gain < BOT_NAV_SKIP_MIN_PROGRESS)
		return -1.0f;
	return gain + alignment * 32.0f;
}

/* Reverse the trail direction only after failing to advance for a while. */
static inline int BotNav_SkipShouldFlip(int failSince, int now)
{
	return failSince > 0 && now - failSince >= BOT_NAV_SKIP_FLIP_DELAY_MS;
}

/* Adds index to the ring (no duplicates); returns the new head. */
static inline int BotNav_RecentPush(int *ring, int count, int head, int index)
{
	if (!ring || count <= 0 || index < 0 || BotNav_RecentContains(ring, count, index))
		return head;
	if (head < 0 || head >= count)
		head = 0;
	ring[head] = index + 1;
	return (head + 1) % count;
}

/* True when progress has improved enough to reset the stall timer. */
static inline int BotNav_ProgressImproved(float best, float distance)
{
	return best <= 0.0f || distance < best - BOT_NAV_PROGRESS_MIN_GAIN;
}

static inline int BotNav_ProgressStalled(int lastImproveTime, int now)
{
	return lastImproveTime > 0 && now - lastImproveTime >= BOT_NAV_PROGRESS_STALL_MS;
}

/*
 * Recorded-route preference.  Long, fast routes the bots have finished before
 * win over short or failing ones; nearer entries win ties.  Untried routes
 * score as an even success rate, so new recordings still get attempts.
 */
static inline float BotSFJ_TrackRouteSuccess(int attempts, int completions)
{
	if (attempts < 0)
		attempts = 0;
	if (completions < 0)
		completions = 0;
	if (completions > attempts)
		completions = attempts;
	return ((float)completions + 1.0f) / ((float)attempts + 2.0f);
}

#define BOT_SFJ_TRACK_FAIL_GRACE 4

static inline float BotSFJ_TrackRouteScore(float remainingLength, float averageSpeed,
	int attempts, int completions, float entryDistance, float pickupRadius)
{
	float speedFactor, nearFactor;

	if (!(remainingLength > 0.0f))
		return 0.0f;
	speedFactor = averageSpeed / 400.0f;
	if (!(speedFactor >= 0.5f))
		speedFactor = 0.5f;
	if (speedFactor > 2.5f)
		speedFactor = 2.5f;
	nearFactor = pickupRadius > 0.0f ? 1.0f - 0.5f * entryDistance / pickupRadius : 1.0f;
	if (nearFactor < 0.5f)
		nearFactor = 0.5f;
	if (nearFactor > 1.0f)
		nearFactor = 1.0f;
	return remainingLength * speedFactor *
		(0.25f + 1.5f * BotSFJ_TrackRouteSuccess(attempts, completions)) * nearFactor;
}

/*
 * Export ranking multiplier applied to the human value (length x speed) of a
 * recorded route: neutral until the bots have tried it a few times, then the
 * hop success rate and measured speed retention, without lifetime penalties.
 */
static inline float BotSFJ_TrackExportFactor(int attempts, int completions, float performance)
{
	float factor;

	if (attempts < BOT_SFJ_TRACK_FAIL_GRACE)
		return 1.0f;
	if (!(performance > 0.0f) || !isfinite(performance))
		performance = 1.0f;
	factor = (0.5f + BotSFJ_TrackRouteSuccess(attempts, completions)) *
		BotSFJ_ClampSetting(performance, 0.5f, 1.5f);
	return BotSFJ_ClampSetting(factor, 0.35f, 2.0f);
}

/*
 * Mirror strafe keys without changing the world-space wish direction.
 * BackwardTargetView additionally keeps the retreat target in the view cone.
 */
static inline void BotSFJ_BackwardAxes(int *forward, int *right)
{
	*forward = -*forward;
	*right = -*right;
}

/*
 * Human route replay. Exported routes carry decimated per-command samples
 * (position, view yaw, velocity yaw, speed, keys) and recorded vertical
 * wallruns, so bots copy the human's yaw and keys at each point of the route
 * instead of one universal corner rule. replay_samples declares the exact
 * input count; both sides of key/node/flag transitions survive decimation.
 * Readers share a dynamically allocated budget and reject an unrepresentable
 * route, never silently truncate it to the legacy fixed-slot limit.
 */
/* Legacy fixed slots; new readers allocate only samples actually recorded. */
#define BOT_SFJ_REPLAY_MAX_SAMPLES 256
#define BOT_SFJ_REPLAY_ROUTE_SAMPLES 4096
#define BOT_SFJ_REPLAY_TOTAL_SAMPLES 458752
#define BOT_SFJ_REPLAY_MAX_SOURCE_SAMPLES 65536
#define BOT_SFJ_REPLAY_MAX_WALLRUNS 8
#define BOT_SFJ_REPLAY_FLAG_GROUNDED 1
#define BOT_SFJ_REPLAY_FLAG_JUMP 2
#define BOT_SFJ_REPLAY_FLAG_WALLRUN 4
#define BOT_SFJ_REPLAY_FLAG_FORCEJUMP 8
#define BOT_SFJ_REPLAY_FLAG_WALLKNOWN 16	/* wall_run was recorded (not NULL) */
#define BOT_SFJ_REPLAY_FLAG_CROUCH STRAFE_ROUTE_REPLAY_FLAG_CROUCH
#define BOT_SFJ_REPLAY_FLAG_ROLL STRAFE_ROUTE_REPLAY_FLAG_ROLL
#define BOT_SFJ_REPLAY_FLAG_SIDEWALL_LEFT 128
#define BOT_SFJ_REPLAY_FLAG_SIDEWALL_RIGHT 256
#define BOT_SFJ_REPLAY_FLAG_SIDEWALL (BOT_SFJ_REPLAY_FLAG_SIDEWALL_LEFT | BOT_SFJ_REPLAY_FLAG_SIDEWALL_RIGHT)
#define BOT_SFJ_REPLAY_FLAG_ANYWALL (BOT_SFJ_REPLAY_FLAG_WALLRUN | BOT_SFJ_REPLAY_FLAG_SIDEWALL)
#define BOT_SFJ_REPLAY_FLAG_MAX 511
#define BOT_SFJ_REPLAY_KEEP_DISTANCE 20.0f
#define BOT_SFJ_REPLAY_KEEP_YAW 4.0f
#define BOT_SFJ_REPLAY_KEEP_MS 100
#define BOT_SFJ_REPLAY_MATCH_WINDOW 32
#define BOT_SFJ_REPLAY_MATCH_HEIGHT 128.0f
#define BOT_SFJ_REPLAY_STATIC_DISTANCE 1.0f
#define BOT_SFJ_REPLAY_LOOKAHEAD_MS 50
#define BOT_SFJ_REPLAY_HEADING_GAIN 0.75f
#define BOT_SFJ_REPLAY_YAW_CORRECTION 45.0f
#define BOT_SFJ_REPLAY_YAW_DEADBAND 3.0f
#define BOT_SFJ_REPLAY_CROSS_GAIN 0.12f
#define BOT_SFJ_REPLAY_CROSS_MAX 15.0f
#define BOT_SFJ_REPLAY_WISH_MAX 90.0f
#define BOT_SFJ_REPLAY_ABANDON_DEVIATION 256.0f
#define BOT_SFJ_REPLAY_LOOSE_ABANDON_DEVIATION 384.0f
#define BOT_SFJ_REPLAY_ABANDON_MS 500
#define BOT_SFJ_REPLAY_HARD_DEVIATION 160.0f
#define BOT_SFJ_REPLAY_SOFT_DEVIATION 80.0f
#define BOT_SFJ_REPLAY_SOFT_MS 300
#define BOT_SFJ_REPLAY_LOOSE_HARD_DEVIATION 256.0f
#define BOT_SFJ_REPLAY_LOOSE_SOFT_DEVIATION 192.0f
#define BOT_SFJ_REPLAY_LOOSE_SOFT_MS 400
#define BOT_SFJ_REPLAY_SLOW_MS 350
#define BOT_SFJ_REPLAY_HUMAN_FAST 1.15f
#define BOT_SFJ_REPLAY_BOT_FAST 1.05f
#define BOT_SFJ_REPLAY_SPEED_RATIO 0.6f
#define BOT_SFJ_WALLRUN_MIN_ON_WALL_MS 420	/* engine needs 400 ms on the wall before a jump-off */
#define BOT_SFJ_WALLRUN_REACH_2D 48.0f
#define BOT_SFJ_WALLRUN_REACH_Z 40.0f

typedef struct
{
	float origin[3];
	float yaw;		/* human view yaw */
	float velYaw;	/* human horizontal velocity yaw */
	float speed;	/* human horizontal speed */
	int timeMs;		/* ms since the route started */
	int node;		/* next landing node when the sample was taken */
	int forward, right, up;
	int flags;
} bot_sfj_replay_sample_t;

/* Samples describe the command that produced each post-move position. */
static inline int BotSFJ_ReplayJumpReleaseMs(const bot_sfj_replay_sample_t *samples,
	int count, int node)
{
	int i, takeoff = -1;

	for (i = 0; samples && i < count && samples[i].node <= node; i++)
	{
		if (samples[i].node < node)
			continue;
		if (takeoff < 0)
		{
			if (samples[i].flags & BOT_SFJ_REPLAY_FLAG_GROUNDED)
				continue;
			if (samples[i].up < 10 || (samples[i].flags & BOT_SFJ_REPLAY_FLAG_ANYWALL))
				return -1;
			takeoff = samples[i].timeMs;
		}
		else if (samples[i].flags & BOT_SFJ_REPLAY_FLAG_ANYWALL)
			return -1;
		else if (samples[i].up < 10 || (samples[i].flags & BOT_SFJ_REPLAY_FLAG_GROUNDED))
			return samples[i].timeMs > takeoff ? samples[i].timeMs - takeoff : -1;
	}
	return -1;
}

typedef struct
{
	float origin[3];	/* where the human first touched the wall */
	float yaw;			/* human view yaw at wall onset */
	int node;
	int timeMs;
	int airMs;			/* airborne time before the wall */
	int jumpOffMs;		/* wall onset to the second jump press (0 = none) */
	int exitKind;		/* 1 jumped off, 2 ledge flip, 0 dropped off */
	int inferred;		/* 1 = inferred from movement, wall_run was not recorded */
	int side;			/* 0 vertical, -1 side run with the wall on the left, 1 on the right */
} bot_sfj_replay_wallrun_t;

static inline int BotSFJ_ReplaySign(int value)
{
	return value > 0 ? 1 : (value < 0 ? -1 : 0);
}

static inline int BotSFJ_ReplayStateChanged(const bot_sfj_replay_sample_t *a,
	const bot_sfj_replay_sample_t *b)
{
	return a->forward != b->forward || a->right != b->right || a->up != b->up ||
		a->flags != b->flags || a->node != b->node;
}

/* Preserve both edges of an interval, including one-command ground contacts. */
static inline int BotSFJ_ReplayEssential(const bot_sfj_replay_sample_t *samples, int count, int i)
{
	if (i <= 0 || i >= count - 1)
		return 1;
	return BotSFJ_ReplayStateChanged(&samples[i - 1], &samples[i]) ||
		BotSFJ_ReplayStateChanged(&samples[i], &samples[i + 1]);
}

/* Decimation for export: keep key/flag changes and every 20 units, 4 degrees or 100 ms. */
static inline int BotSFJ_ReplayKeepSample(const bot_sfj_replay_sample_t *kept,
	const bot_sfj_replay_sample_t *sample)
{
	float dx, dy;

	if (!kept)
		return 1;
	if (BotSFJ_ReplayStateChanged(kept, sample))
		return 1;
	dx = sample->origin[0] - kept->origin[0];
	dy = sample->origin[1] - kept->origin[1];
	if (dx * dx + dy * dy >= BOT_SFJ_REPLAY_KEEP_DISTANCE * BOT_SFJ_REPLAY_KEEP_DISTANCE)
		return 1;
	if (fabsf(BotSFJ_AngleDelta(sample->yaw, kept->yaw)) >= BOT_SFJ_REPLAY_KEEP_YAW)
		return 1;
	return sample->timeMs - kept->timeMs >= BOT_SFJ_REPLAY_KEEP_MS;
}

/*
 * Return the complete required count. A NULL or undersized output is a sizing
 * query, never a partial replay. Input and output must not overlap.
 */
static inline int BotSFJ_ReplayDecimate(const bot_sfj_replay_sample_t *samples, int count,
	bot_sfj_replay_sample_t *output, int capacity)
{
	const bot_sfj_replay_sample_t *last = NULL;
	int i, needed = 0, pass;

	if (!samples || count <= 0)
		return 0;
	for (pass = 0; pass < 2; pass++)
	{
		last = NULL;
		needed = 0;
		for (i = 0; i < count; i++)
		{
			if (!BotSFJ_ReplayEssential(samples, count, i) &&
				!BotSFJ_ReplayKeepSample(last, &samples[i]))
				continue;
			if (pass)
				output[needed] = samples[i];
			needed++;
			last = &samples[i];
		}
		if (!output || needed > capacity)
			break;
	}
	return needed;
}

static inline int BotSFJ_ReplayFitsBudget(int used, int count)
{
	return used >= 0 && used <= BOT_SFJ_REPLAY_TOTAL_SAMPLES && count >= 2 &&
		count <= BOT_SFJ_REPLAY_ROUTE_SAMPLES && count <= BOT_SFJ_REPLAY_TOTAL_SAMPLES - used;
}

/*
 * Signed distance of p from segment a->b (positive = left of the travel
 * direction) and the clamped projection fraction along the segment.
 */
static inline float BotSFJ_ReplaySegmentOffset(const float *a, const float *b, const float *p,
	float *fraction, float *distance)
{
	float sx = b[0] - a[0], sy = b[1] - a[1];
	float px = p[0] - a[0], py = p[1] - a[1];
	float lenSq = sx * sx + sy * sy, t = 0.0f, cx, cy, cross;

	if (lenSq > 0.0001f)
	{
		t = (px * sx + py * sy) / lenSq;
		t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
	}
	cx = p[0] - (a[0] + sx * t);
	cy = p[1] - (a[1] + sy * t);
	if (fraction)
		*fraction = t;
	if (distance)
		*distance = sqrtf(cx * cx + cy * cy);
	cross = lenSq > 0.0001f ? (sx * py - sy * px) / sqrtf(lenSq) : 0.0f;
	return cross;
}

/*
 * Nearest replay segment to origin, searched monotonically from cursor so a
 * looping route cannot snap back to an earlier pass. Returns the segment start
 * index (-1 when nothing is within the height band).
 */
static inline int BotSFJ_ReplayMatch(const bot_sfj_replay_sample_t *samples, int count, int cursor,
	const float *origin, float *deviation, float *cross, float *fraction)
{
	int i, best = -1, first, last;
	float bestDistance = 0.0f, bestCross = 0.0f, bestFraction = 0.0f;

	if (!samples || count <= 0)
		return -1;
	if (cursor < 0)
		cursor = 0;
	if (cursor >= count)
		cursor = count - 1;
	first = cursor > 2 ? cursor - 2 : 0;
	last = cursor + BOT_SFJ_REPLAY_MATCH_WINDOW;
	if (last > count - 1)
		last = count - 1;
	for (i = first; i <= last; i++)
	{
		const bot_sfj_replay_sample_t *a = &samples[i];
		const bot_sfj_replay_sample_t *b = &samples[i + 1 < count ? i + 1 : i];
		float distance, offset, t, z;

		offset = BotSFJ_ReplaySegmentOffset(a->origin, b->origin, origin, &t, &distance);
		z = a->origin[2] + (b->origin[2] - a->origin[2]) * t;
		if (fabsf(origin[2] - z) > BOT_SFJ_REPLAY_MATCH_HEIGHT)
			continue;
		if (best < 0 || distance < bestDistance - 0.01f)
		{
			best = i;
			bestDistance = distance;
			bestCross = offset;
			bestFraction = t;
		}
	}
	if (deviation)
		*deviation = bestDistance;
	if (cross)
		*cross = bestCross;
	if (fraction)
		*fraction = bestFraction;
	return best;
}

/*
 * Timed match for one hop. node is the upcoming landing index stored in each
 * sample. The cursor never moves backward or into another hop. Samples at the
 * same position are skipped only once their recorded time is due
 * (recordedTimeMs >= sample time; negative disables timing). Distinct
 * geometry may still match ahead of the clock, inside the usual window.
 */
static inline int BotSFJ_ReplayMatchTimed(const bot_sfj_replay_sample_t *samples, int count, int cursor,
	const float *origin, int node, int recordedTimeMs, float *deviation, float *cross, float *fraction)
{
	int i, best = -1, last;
	float bestDistance = 0.0f, bestCross = 0.0f, bestFraction = 0.0f;

	if (!samples || count <= 0 || !origin)
		return -1;
	if (cursor < 0)
		cursor = 0;
	if (cursor >= count)
		cursor = count - 1;
	while (cursor < count && samples[cursor].node < node)
		cursor++;
	if (cursor >= count || samples[cursor].node != node)
		return -1;
	while (recordedTimeMs >= 0 && cursor + 1 < count && samples[cursor + 1].node == node &&
		samples[cursor + 1].timeMs <= recordedTimeMs)
	{
		const float dx = samples[cursor + 1].origin[0] - samples[cursor].origin[0];
		const float dy = samples[cursor + 1].origin[1] - samples[cursor].origin[1];
		const float dz = samples[cursor + 1].origin[2] - samples[cursor].origin[2];

		if (dx * dx + dy * dy + dz * dz >
			BOT_SFJ_REPLAY_STATIC_DISTANCE * BOT_SFJ_REPLAY_STATIC_DISTANCE)
			break;
		cursor++;
	}
	last = cursor + BOT_SFJ_REPLAY_MATCH_WINDOW;
	if (last > count - 1)
		last = count - 1;
	for (i = cursor; i <= last && samples[i].node == node; i++)
	{
		const bot_sfj_replay_sample_t *a = &samples[i];
		const bot_sfj_replay_sample_t *b = &samples[i + 1 < count ? i + 1 : i];
		float distance, offset, t, z;

		offset = BotSFJ_ReplaySegmentOffset(a->origin, b->origin, origin, &t, &distance);
		z = a->origin[2] + (b->origin[2] - a->origin[2]) * t;
		if (fabsf(origin[2] - z) > BOT_SFJ_REPLAY_MATCH_HEIGHT)
			continue;
		if (best < 0 || distance < bestDistance - 0.01f)
		{
			best = i;
			bestDistance = distance;
			bestCross = offset;
			bestFraction = t;
		}
	}
	if (deviation)
		*deviation = bestDistance;
	if (cross)
		*cross = bestCross;
	if (fraction)
		*fraction = bestFraction;
	return best;
}

/* Up to aheadMs later, stopping before any key, flag or node change; may return index. */
static inline int BotSFJ_ReplayLookAhead(const bot_sfj_replay_sample_t *samples, int count, int index,
	int aheadMs)
{
	int i;

	if (!samples || index < 0 || index >= count)
		return -1;
	for (i = index + 1; i < count && samples[i].timeMs - samples[index].timeMs <= aheadMs &&
		!BotSFJ_ReplayStateChanged(&samples[i - 1], &samples[i]); i++)
		;
	return i - 1;
}

static inline float BotSFJ_ReplayClamp(float value, float limit)
{
	return value > limit ? limit : (value < -limit ? -limit : value);
}

/*
 * View yaw that reproduces the human's wish angle relative to velocity at this
 * point of the route, plus a correction that steers the bot's velocity onto the
 * human's travel direction and path. The correction is large enough to turn
 * back after over-turning and to follow a corner the bot is late into, but the
 * resulting wish (view minus the key axes) always stays within 90 degrees of
 * the bot's own velocity so the hop never brakes. crossTrack is positive when
 * the bot is left of the human path. Slow players use the human's absolute yaw.
 */
static inline float BotSFJ_ReplayViewYaw(float humanYaw, float humanVelYaw, float humanSpeed,
	float targetVelYaw, float botVelYaw, float botSpeed, float crossTrack, float axesYaw)
{
	float correction, wish;

	if (humanSpeed < 50.0f || botSpeed < 50.0f)
		return humanYaw;
	correction = BOT_SFJ_REPLAY_HEADING_GAIN * BotSFJ_AngleDelta(targetVelYaw, botVelYaw) -
		BotSFJ_ReplayClamp(crossTrack * BOT_SFJ_REPLAY_CROSS_GAIN, BOT_SFJ_REPLAY_CROSS_MAX);
	/* Small heading errors fix themselves; chasing them every frame over-turns. */
	if (fabsf(correction) < BOT_SFJ_REPLAY_YAW_DEADBAND)
		correction = 0.0f;
	correction = BotSFJ_ReplayClamp(correction, BOT_SFJ_REPLAY_YAW_CORRECTION);
	wish = BotSFJ_ReplayClamp(BotSFJ_AngleDelta(humanYaw - axesYaw, humanVelYaw) + correction,
		BOT_SFJ_REPLAY_WISH_MAX);
	return botVelYaw + wish + axesYaw;
}

/*
 * Off the human line or short of the human's momentum, the route is kept and
 * the hop falls back to the corner controller; replay resumes once the bot is
 * back within half the soft deviation and has its speed again.
 */
static inline int BotSFJ_ReplayFallback(int falling, int offCourse, int slow, float deviation,
	int haveSamples)
{
	const float soft = haveSamples ? BOT_SFJ_REPLAY_SOFT_DEVIATION : BOT_SFJ_REPLAY_LOOSE_SOFT_DEVIATION;

	if (offCourse || slow)
		return 1;
	return falling && deviation > soft * 0.5f;
}

/* Only a sustained, very large drift gives the route up (and never counts against the hop). */
static inline int BotSFJ_ReplayAbandon(float deviation, int deviatingMs, int haveSamples)
{
	return deviation > (haveSamples ? BOT_SFJ_REPLAY_ABANDON_DEVIATION :
		BOT_SFJ_REPLAY_LOOSE_ABANDON_DEVIATION) && deviatingMs >= BOT_SFJ_REPLAY_ABANDON_MS;
}

/*
 * Drift alone is not a failed landing. Keep steering trusted hops until
 * resolved movement or the progress watchdog can decide the outcome.
 */
static inline int BotSFJ_ReplayAbandonTrusted(float deviation, int deviatingMs, int haveSamples,
	int trusted)
{
	return !trusted && BotSFJ_ReplayAbandon(deviation, deviatingMs, haveSamples);
}

/*
 * Human yaw is copied only where it solves a problem: the recorded travel
 * direction turns by at least BOT_SFJ_REPLAY_TURN_DEG within the next
 * BOT_SFJ_REPLAY_TURN_MS (an obvious corner in the data), the human wallran, or
 * the bot is in trouble here (a momentum-killing collision or lost speed).
 * Elsewhere the bot's own strafe controller follows the human line.
 */
#define BOT_SFJ_REPLAY_TURN_DEG 25.0f
#define BOT_SFJ_REPLAY_TURN_MS 400

static inline int BotSFJ_ReplayTurnAhead(const bot_sfj_replay_sample_t *samples, int count,
	int index, int aheadMs, float minDegrees)
{
	int i;

	if (!samples || index < 0 || index >= count || samples[index].speed < 50.0f)
		return 0;
	for (i = index + 1; i < count && samples[i].timeMs - samples[index].timeMs <= aheadMs; i++)
	{
		if (samples[i].speed >= 50.0f &&
			fabsf(BotSFJ_AngleDelta(samples[i].velYaw, samples[index].velYaw)) >= minDegrees)
			return 1;
	}
	return 0;
}

static inline int BotSFJ_ReplaySteers(int turnAhead, int wallrun, int collisions, int slow)
{
	return turnAhead || wallrun || collisions > 0 || slow;
}

/* Off-course test; haveSamples selects the tight replay limits. */
static inline int BotSFJ_ReplayOffCourse(float deviation, int deviatingMs, int haveSamples)
{
	const float hard = haveSamples ? BOT_SFJ_REPLAY_HARD_DEVIATION : BOT_SFJ_REPLAY_LOOSE_HARD_DEVIATION;
	const float soft = haveSamples ? BOT_SFJ_REPLAY_SOFT_DEVIATION : BOT_SFJ_REPLAY_LOOSE_SOFT_DEVIATION;
	const int softMs = haveSamples ? BOT_SFJ_REPLAY_SOFT_MS : BOT_SFJ_REPLAY_LOOSE_SOFT_MS;

	if (deviation > hard)
		return 1;
	return deviation > soft && deviatingMs >= softMs;
}

/*
 * Trusted human hops get twice the soft deviation / slow-momentum time before
 * the attempt ends; the hard deviation still ends it at once.
 */
static inline int BotSFJ_ReplayOffCourseTrusted(float deviation, int deviatingMs, int haveSamples,
	int trusted)
{
	return BotSFJ_ReplayOffCourse(deviation, trusted ? deviatingMs / 2 : deviatingMs, haveSamples);
}

static inline int BotSFJ_ReplaySlowLimitMs(int trusted)
{
	return trusted ? BOT_SFJ_REPLAY_SLOW_MS * 2 : BOT_SFJ_REPLAY_SLOW_MS;
}

/*
 * Instantaneous momentum loss: the human was above normal running speed here
 * (and not repositioning on the ground) while the bot is not.
 */
static inline int BotSFJ_ReplayMomentumLow(float botSpeed, float humanSpeed, float normalSpeed,
	int humanRepositioning)
{
	if (normalSpeed <= 0.0f)
		normalSpeed = 250.0f;
	if (humanRepositioning || humanSpeed <= normalSpeed * BOT_SFJ_REPLAY_HUMAN_FAST)
		return 0;
	return botSpeed < normalSpeed * BOT_SFJ_REPLAY_BOT_FAST ||
		botSpeed < humanSpeed * BOT_SFJ_REPLAY_SPEED_RATIO;
}

/* Track how long a condition has held; returns elapsed ms (0 when false). */
static inline int BotSFJ_ReplaySustain(int condition, int *since, int now)
{
	if (!condition)
	{
		*since = 0;
		return 0;
	}
	if (*since <= 0)
		*since = now;
	return now - *since;
}

/* A recorded wallrun is reachable from the bot's position. */
static inline int BotSFJ_RouteWallRunInReach(const float *botOrigin, const bot_sfj_replay_wallrun_t *run)
{
	const float dx = botOrigin[0] - run->origin[0], dy = botOrigin[1] - run->origin[1];

	return dx * dx + dy * dy <= BOT_SFJ_WALLRUN_REACH_2D * BOT_SFJ_WALLRUN_REACH_2D &&
		fabsf(botOrigin[2] - run->origin[2]) <= BOT_SFJ_WALLRUN_REACH_Z;
}

static inline int BotSFJ_MaxWallRunJumpOffDue(int onWallMs, int legsTimer)
{
	return onWallMs >= BOT_SFJ_WALLRUN_MIN_ON_WALL_MS &&
		legsTimer > 0 && legsTimer <= 150;
}

static inline int BotSFJ_ReplayRisingJump(const bot_sfj_replay_sample_t *samples, int i)
{
	return i > 0 && samples[i].up > 0 && samples[i - 1].up <= 0;
}

/*
 * Find vertical wallruns in full-resolution samples. Uses the recorded wall
 * flag when present; otherwise infers them from a forward-held airborne stop
 * against a wall followed by a climb.
 */
static inline int BotSFJ_ReplayScanWallRuns(const bot_sfj_replay_sample_t *samples, int count,
	bot_sfj_replay_wallrun_t *out, int maxOut)
{
	int i, j, found = 0, known = 0, lastGround = 0;

	for (i = 0; i < count; i++)
		if (samples[i].flags & BOT_SFJ_REPLAY_FLAG_WALLKNOWN)
			known = 1;
	for (i = 1; i < count && found < maxOut; i++)
	{
		const bot_sfj_replay_sample_t *s = &samples[i];
		int onset = 0, end = i, jumpOff = 0, exitKind = 0;

		if (s->flags & BOT_SFJ_REPLAY_FLAG_GROUNDED)
		{
			lastGround = s->timeMs;
			continue;
		}
		if (known)
		{
			if ((s->flags & BOT_SFJ_REPLAY_FLAG_WALLRUN) &&
				!(samples[i - 1].flags & BOT_SFJ_REPLAY_FLAG_WALLRUN))
			{
				onset = 1;
				for (end = i; end + 1 < count && (samples[end + 1].flags & BOT_SFJ_REPLAY_FLAG_WALLRUN); end++)
					;
			}
		}
		else if (samples[i - 1].speed >= 150.0f && s->speed <= 40.0f && s->forward > 0)
		{
			int risen = 0, pressed = 0;

			for (j = i; j > 0 && samples[i].timeMs - samples[j].timeMs <= 100; j--)
				if (BotSFJ_ReplayRisingJump(samples, j))
					pressed = 1;
			for (j = i; j < count && samples[j].timeMs - s->timeMs <= 400; j++)
			{
				if ((samples[j].flags & BOT_SFJ_REPLAY_FLAG_GROUNDED) || samples[j].speed > 80.0f)
					break;
				if (samples[j].origin[2] - s->origin[2] >= 40.0f)
					risen = 1;
			}
			if (pressed && risen)
			{
				onset = 1;
				for (end = i; end + 1 < count && !(samples[end + 1].flags & BOT_SFJ_REPLAY_FLAG_GROUNDED) &&
					samples[end + 1].speed <= 120.0f &&
					samples[end + 1].origin[2] >= s->origin[2] - 16.0f; end++)
					;
			}
		}
		if (!onset)
			continue;
		/* The jump-off press may land on the first command after the wall anim ends. */
		for (j = i + 1; j <= end + 1 && j < count; j++)
			if (BotSFJ_ReplayRisingJump(samples, j))
			{
				jumpOff = samples[j].timeMs - s->timeMs;
				exitKind = 1;
				break;
			}
		if (!exitKind)
			for (j = end + 1; j < count && samples[j].timeMs - samples[end].timeMs <= 600; j++)
				if (samples[j].flags & BOT_SFJ_REPLAY_FLAG_GROUNDED)
				{
					if (samples[j].origin[2] >= s->origin[2] + 32.0f)
						exitKind = 2;
					break;
				}
		out[found].origin[0] = s->origin[0];
		out[found].origin[1] = s->origin[1];
		out[found].origin[2] = s->origin[2];
		out[found].yaw = s->yaw;
		out[found].node = s->node;
		out[found].timeMs = s->timeMs;
		out[found].airMs = s->timeMs - lastGround > 0 ? s->timeMs - lastGround : 0;
		out[found].jumpOffMs = jumpOff;
		out[found].exitKind = exitKind;
		out[found].inferred = !known;
		out[found].side = 0;
		found++;
		i = end;
	}
	return found;
}

/*
 * Find recorded side (diagonal) wallruns. The engine starts them straight from
 * a ground jump, so the takeoff point and view yaw are the last grounded ones.
 */
static inline int BotSFJ_ReplayScanSideRuns(const bot_sfj_replay_sample_t *samples, int count,
	bot_sfj_replay_wallrun_t *out, int maxOut)
{
	int i, j, end, found = 0, ground = -1;

	for (i = 0; i < count && found < maxOut; i++)
	{
		const int side = samples[i].flags & BOT_SFJ_REPLAY_FLAG_SIDEWALL;
		bot_sfj_replay_wallrun_t *run;

		if (!side)
		{
			if (samples[i].flags & BOT_SFJ_REPLAY_FLAG_GROUNDED)
				ground = i;
			continue;
		}
		for (end = i; end + 1 < count && (samples[end + 1].flags & BOT_SFJ_REPLAY_FLAG_SIDEWALL) == side; end++)
			;
		/* A run without a nearby ground takeoff cannot be started by a bot. */
		if (ground < 0 || samples[i].timeMs - samples[ground].timeMs > 200)
		{
			i = end;
			continue;
		}
		run = &out[found++];
		run->origin[0] = samples[ground].origin[0];
		run->origin[1] = samples[ground].origin[1];
		run->origin[2] = samples[ground].origin[2];
		run->yaw = samples[ground].yaw;
		run->node = samples[i].node;
		run->timeMs = samples[i].timeMs;
		run->airMs = 0;
		run->jumpOffMs = 0;
		run->exitKind = 0;
		run->inferred = 0;
		run->side = (side & BOT_SFJ_REPLAY_FLAG_SIDEWALL_LEFT) ? -1 : 1;
		for (j = i + 1; j <= end + 1 && j < count; j++)
			if (BotSFJ_ReplayRisingJump(samples, j))
			{
				run->jumpOffMs = samples[j].timeMs - samples[i].timeMs;
				run->exitKind = 1;
				break;
			}
		i = end;
	}
	return found;
}

/* The engine only allows the side run's flip-off after 400 ms and before the last 400 ms. */
static inline int BotSFJ_SideRunJumpOffDue(int onWallMs, int legsTimer, int humanMs)
{
	if (onWallMs < BOT_SFJ_WALLRUN_MIN_ON_WALL_MS || legsTimer <= 400)
		return 0;
	return onWallMs >= humanMs || legsTimer <= 450;
}

/*
 * Combat hazard detours: candidate move yaws relative to the enemy (strafe
 * left/right, back diagonals, straight back) ordered by how close they stay to
 * the original move yaw, so the bot goes around a hazard before backing off.
 */
static inline int BotSFJ_CombatHazardCandidates(float moveYaw, float enemyYaw, float *out, int maxOut)
{
	const float offsets[5] = {90.0f, -90.0f, 135.0f, -135.0f, 180.0f};
	float cost[5];
	int i, j, n = 0;

	for (i = 0; i < 5 && n < maxOut; i++)
	{
		float yaw = enemyYaw + offsets[i], c = fabsf(BotSFJ_AngleDelta(yaw, moveYaw));

		for (j = n; j > 0 && cost[j - 1] > c + 0.01f; j--)
		{
			cost[j] = cost[j - 1];
			out[j] = out[j - 1];
		}
		cost[j] = c;
		out[j] = yaw;
		n++;
	}
	return n;
}

/* ---- Strafe-jump debug levels and colours (bot_strafejumps_debug) ---- */
#define BOT_SFJ_DEBUG_DECISION 1	/* decisions, rejections, route ends: every level */
#define BOT_SFJ_DEBUG_ROUTE 2		/* route planning/following: level 2 only */
#define BOT_SFJ_DEBUG_MOTION 3		/* yaw, arc, hazard and edge execution: level 3 */

static inline int BotSFJ_DebugShows(int level, int category)
{
	if (level <= 0)
		return 0;
	if (category <= BOT_SFJ_DEBUG_DECISION)
		return 1;
	if (category == BOT_SFJ_DEBUG_ROUTE)
		return level == 2;
	return level >= 3;
}

/* Separate limiters per kind, so one busy kind never hides another. */
#define BOT_SFJ_DEBUG_KIND_YAW 0
#define BOT_SFJ_DEBUG_KIND_EDGE 1
#define BOT_SFJ_DEBUG_KIND_HAZARD 2
#define BOT_SFJ_DEBUG_KIND_GOAL 3
#define BOT_SFJ_DEBUG_KIND_APPROACH 4
#define BOT_SFJ_DEBUG_KIND_TRUST 5
#define BOT_SFJ_DEBUG_KIND_SPEED 6
#define BOT_SFJ_DEBUG_KIND_MISC 7

#define BOT_SFJ_TONE_PLAN 0		/* ^5 cyan: goals and plans */
#define BOT_SFJ_TONE_GOOD 1		/* ^2 green: start, success, trust */
#define BOT_SFJ_TONE_FAIL 2		/* ^3 yellow: route end, failure, reject */
#define BOT_SFJ_TONE_HAZARD 3	/* ^1 red: hazard veto, death */
#define BOT_SFJ_TONE_YAW 4		/* ^6 magenta: yaw and corners */
#define BOT_SFJ_TONE_EDGE 5		/* ^8 orange: ledges and edges */

static inline const char *BotSFJ_DebugToneColor(int tone)
{
	switch (tone)
	{
	case BOT_SFJ_TONE_GOOD:
		return "^2";
	case BOT_SFJ_TONE_FAIL:
		return "^3";
	case BOT_SFJ_TONE_HAZARD:
		return "^1";
	case BOT_SFJ_TONE_YAW:
		return "^6";
	case BOT_SFJ_TONE_EDGE:
		return "^8";
	default:
		return "^5";
	}
}

static inline int BotSFJ_DebugTextHas(const char *text, const char *word)
{
	int i, j;

	if (!text || !word || !word[0])
		return 0;
	for (i = 0; text[i]; i++)
	{
		for (j = 0; word[j]; j++)
		{
			char a = text[i + j];

			if (a >= 'A' && a <= 'Z')
				a = (char)(a - 'A' + 'a');
			if (a != word[j])
				break;
		}
		if (!word[j])
			return 1;
	}
	return 0;
}

/* Colour class of a free-text strafe debug message. */
static inline int BotSFJ_DebugTextTone(const char *text, int fallback)
{
	static const char *const hazard[] = {"hazard", "lava", "slime", "nodrop", "hurt", "lethal",
		"death", "deadly", "fatal", "died", "fall"};
	static const char *const edge[] = {"ledge", "edge"};
	static const char *const yaw[] = {"yaw", "corner"};
	static const char *const fail[] = {"ending", "off the", "lost", "reject", "blocked", "stalled",
		"collision", "expired", "unsafe", "waiting", "ran out", "disabled", "unsupported", "no pick",
		"missing", "exhausted", "resuming", "without"};
	static const char *const good[] = {"trust", "start", "began", "replaying", "switching on",
		"second jump", "recorded route"};
	unsigned i;

	for (i = 0; i < sizeof(hazard) / sizeof(hazard[0]); i++)
		if (BotSFJ_DebugTextHas(text, hazard[i]))
			return BOT_SFJ_TONE_HAZARD;
	for (i = 0; i < sizeof(edge) / sizeof(edge[0]); i++)
		if (BotSFJ_DebugTextHas(text, edge[i]))
			return BOT_SFJ_TONE_EDGE;
	for (i = 0; i < sizeof(yaw) / sizeof(yaw[0]); i++)
		if (BotSFJ_DebugTextHas(text, yaw[i]))
			return BOT_SFJ_TONE_YAW;
	for (i = 0; i < sizeof(fail) / sizeof(fail[0]); i++)
		if (BotSFJ_DebugTextHas(text, fail[i]))
			return BOT_SFJ_TONE_FAIL;
	for (i = 0; i < sizeof(good) / sizeof(good[0]); i++)
		if (BotSFJ_DebugTextHas(text, good[i]))
			return BOT_SFJ_TONE_GOOD;
	return fallback;
}

/* ---- Trusting human routes ---- */
/*
 * A trusted human hop survives two momentum collisions (the bot switches to the
 * human's yaw after the first); the third ends it.
 */
#define BOT_SFJ_TRUSTED_COLLISIONS 3

/* A soak measures the actual landing or timeout instead of guessing from motion. */
static inline int BotSFJ_SoakDefersHopFailure(int soakState, int route, int launched)
{
	return soakState == 2 && route > 0 && launched;
}

static inline int BotSFJ_CollisionEndsRoute(int trusted, int collisions)
{
	return collisions >= (trusted ? BOT_SFJ_TRUSTED_COLLISIONS : 1);
}

static inline int BotSFJ_WallContactFailsHop(int soakState, int route, int launched,
	int trusted, int collisions, int sideWallRun)
{
	return !BotSFJ_SoakDefersHopFailure(soakState, route, launched) &&
		(sideWallRun || BotSFJ_CollisionEndsRoute(trusted, collisions));
}

/*
 * Routes only replay vertical wallruns. A side or diagonal wallrun
 * (BOTH_WALL_RUN_LEFT/RIGHT) during a launched route hop means the bot drifted
 * into the wall with strafe held: the takeoff failed, whatever its trust.
 */
static inline int BotSFJ_SideWallRunFailsHop(int sideWallRun, int hopLaunched, int replayingWallRun)
{
	return sideWallRun && hopLaunched && !replayingWallRun;
}

/*
 * Recorded evidence, not the bot's own scan, decides human hops. With
 * bot_strafe_trusthuman a trusted hop (no recorded death, failures within
 * bounds) is attempted even when the bot predicts a hazard, a mover or an open
 * drop; one recorded lethal fall makes the hop untrusted and every hazard check
 * applies again. Improvised and untrusted jumps always keep the hazard checks.
 */
static inline int BotSFJ_TrustOverridesPrediction(int trusted, int hazard, int trustHuman)
{
	return trusted && (!hazard || trustHuman);
}

/* Aborting a trusted human hop mid-air drops strafe control over the gap it crosses. */
static inline int BotSFJ_FlightHazardVetoes(int hazardAhead, int trustedHop, int trustHuman)
{
	return hazardAhead && !(trustedHop && trustHuman);
}

static inline int BotSFJ_GroundPredictionVetoes(int unsafe, int trustedHop, int trustHuman)
{
	return unsafe && !(trustedHop && trustHuman);
}

/* ---- Elevators ---- */
#define BOT_NAV_ELEVATOR_RISE_SPEED 8.0f
#define BOT_NAV_ELEVATOR_START_MS 4500
#define BOT_NAV_ELEVATOR_MAX_MS 20000
/* Riding a lift can lift the bot off the floor for a few frames; keep the hold that long. */
#define BOT_NAV_ELEVATOR_GROUND_GRACE_MS 400

/*
 * Ride a lift up: hold still while the mover underfoot rises or is travelling
 * up (accelerating frames included), and wait a few seconds on a lift resting
 * at its low end (standing on it starts it) when the goal is above.
 */
static inline int BotNav_ElevatorRideHolds(int onMover, float riseSpeed, int risingTransit, int atLowRest,
	int goalAbove, int restMs, int rideMs)
{
	if (!onMover || rideMs < 0 || rideMs > BOT_NAV_ELEVATOR_MAX_MS)
		return 0;
	if (riseSpeed > BOT_NAV_ELEVATOR_RISE_SPEED || (risingTransit && riseSpeed > -BOT_NAV_ELEVATOR_RISE_SPEED))
		return 1;
	return atLowRest && goalAbove && restMs >= 0 && restMs < BOT_NAV_ELEVATOR_START_MS;
}

/* A close enemy only breaks the wait on a lift that is not carrying the bot up. */
static inline int BotNav_ElevatorEnemyBreaksHold(int enemyClose, int liftRising)
{
	return enemyClose && !liftRising;
}

#define BOT_SFJ_APPROACH_BLOCK_MS 250
#define BOT_SFJ_APPROACH_BLOCK_TRUSTED_MS 600

/* A blocked walk to a route start ends only once the block has lasted. */
static inline int BotSFJ_ApproachBlockEnds(int trusted, int blockedSince, int now)
{
	return blockedSince > 0 && now - blockedSince >=
		(trusted ? BOT_SFJ_APPROACH_BLOCK_TRUSTED_MS : BOT_SFJ_APPROACH_BLOCK_MS);
}

/* ---- Precise route starts ---- */
#define BOT_SFJ_APPROACH_SLOW_RADIUS 96.0f
#define BOT_SFJ_APPROACH_FACE_RADIUS 48.0f

/* Walk speed toward the exact start: full speed until close, then settle on it. */
static inline float BotSFJ_ApproachArrivalSpeed(float distance)
{
	return 400.0f * BotSFJ_ClampSetting(distance / BOT_SFJ_APPROACH_SLOW_RADIUS, 0.35f, 1.0f);
}

/* ---- Forward progress over backtracking ---- */
/*
 * Extra seed cost for a route start that lies behind the bot's forward
 * heading (goal direction, else travel). Starts within ~100 degrees are free.
 */
static inline float BotSFJ_BacktrackCost(float startDistance, float alignment, float speed)
{
	float behind;

	if (alignment > -0.17f || startDistance <= 32.0f)
		return 0.0f;
	behind = -alignment;
	if (behind > 1.0f)
		behind = 1.0f;
	return startDistance * behind * 1.5f + (speed > 0.0f ? speed * 0.5f : 0.0f);
}

static inline int BotSFJ_StartIsBacktrack(float distance, float alignment)
{
	return distance > 32.0f && alignment < -0.17f;
}

static inline int BotSFJ_DirectionSector(float x, float y)
{
	int sector = (int)floorf(atan2f(y, x) * 1.2732395447351627f + 0.5f);

	return (sector + 8) % 8;
}

/* Direction is a priority, not a small cost that route quality can overwhelm. */
static inline int BotSFJ_ForwardRouteBetter(float score, int backtrack,
	float bestScore, int bestBacktrack)
{
	return score > 0.0f && (bestScore <= 0.0f || backtrack < bestBacktrack ||
		(backtrack == bestBacktrack && score > bestScore));
}

/* A retreating bot takes any viable escape route before an ordinary one. */
static inline int BotSFJ_PreferredRouteBetter(int preferred, int bestPreferred, float score,
	int backtrack, float bestScore, int bestBacktrack)
{
	if (score <= 0.0f)
		return 0;
	if (preferred != bestPreferred && bestScore > 0.0f)
		return preferred;
	return BotSFJ_ForwardRouteBetter(score, backtrack, bestScore, bestBacktrack);
}

/*
 * Walking back to a route start must pay off: the route's gain toward the goal
 * has to clearly beat the extra walk, otherwise the bot keeps going forward.
 */
#define BOT_SFJ_BACKTRACK_MIN_GAIN 384.0f

static inline int BotSFJ_BacktrackPaysOff(float goalGain, float walkCost)
{
	return goalGain >= walkCost * 0.5f + BOT_SFJ_BACKTRACK_MIN_GAIN;
}

/* With the goal in view the bot keeps going forward; only a start this close may be behind it. */
/* How far a live touchdown was from the recorded one. Lateral is positive to the right. */
typedef struct
{
	float forward, lateral, vertical;
	float speed;	/* live minus recorded horizontal speed; 0 without a reference */
	float heading;	/* degrees from the recorded travel direction; 0 without a reference */
} bot_sfj_landing_error_t;

static inline void BotSFJ_LandingError(const float *from, const float *node,
	const float *origin, const float *velocity, float refSpeed, float refYaw,
	bot_sfj_landing_error_t *error)
{
	float x = node[0] - from[0], y = node[1] - from[1];
	const float length = sqrtf(x * x + y * y);
	const float dx = origin[0] - node[0], dy = origin[1] - node[1];
	const float speed = sqrtf(velocity[0] * velocity[0] + velocity[1] * velocity[1]);

	x = length > 0.0f ? x / length : 1.0f;
	y = length > 0.0f ? y / length : 0.0f;
	error->forward = dx * x + dy * y;
	error->lateral = dx * y - dy * x;
	error->vertical = origin[2] - node[2];
	error->speed = refSpeed > 0.0f ? speed - refSpeed : 0.0f;
	error->heading = refSpeed >= 50.0f && speed >= 50.0f ?
		BotSFJ_AngleDelta(atan2f(velocity[1], velocity[0]) * 57.295779513f, refYaw) : 0.0f;
}

/* A tolerance of 0 disables that test. */
static inline int BotSFJ_LandingMissed(const bot_sfj_landing_error_t *error, float refSpeed,
	float tolerance, float headingTolerance, float speedFraction)
{
	if (tolerance <= 0.0f)
		return 0;
	if (sqrtf(error->forward * error->forward + error->lateral * error->lateral) > tolerance)
		return 1;
	if (headingTolerance > 0.0f && fabsf(error->heading) > headingTolerance)
		return 1;
	return speedFraction > 0.0f && refSpeed > 0.0f &&
		refSpeed + error->speed < refSpeed * speedFraction;
}

/* The recorded sample at the touchdown of hop `node`, or -1. */
static inline int BotSFJ_ReplayLandingSample(const bot_sfj_replay_sample_t *samples,
	int count, int node)
{
	int i;

	if (!samples || count <= 0 || samples[count - 1].node < node)
		return -1;
	for (i = 0; i < count; i++)
		if (samples[i].node > node)
			return i;
	return count - 1;
}

/*
 * Usable hop count after landing evidence: the route stops after the first hop that
 * mostly lands off its recording. That hop stays usable, so good landings can restore
 * the rest of the route.
 */
static inline int BotSFJ_LandingEnd(int count, const int *misses, const int *good)
{
	int node;

	for (node = 0; node < count; node++)
		if (misses[node] >= 2 && misses[node] > good[node])
			return node + 1;
	return count;
}

#define BOT_SFJ_BACKTRACK_NEAR 192.0f

static inline int BotSFJ_BacktrackAllowed(int backtrack, int goalVisible, float startDistance)
{
	return !backtrack || !goalVisible || startDistance <= BOT_SFJ_BACKTRACK_NEAR;
}

/*
 * Recent passes can outweigh ordinary failures, but never a recorded lethal
 * traversal. Old successes must not immunize a failing suffix forever.
 */
static inline int BotSFJ_HopBlocked(int deaths, int failures, int passes)
{
	return deaths > 0 || BotSFJ_HopFailuresDominate(failures, passes, BOT_SFJ_HOP_BLOCK_FAILURES);
}

/* Marker 0 means untrimmed; marker n+1 saves an exclusive usable hop count n. */
static inline int BotSFJ_LearnedEnd(int count, int marker, const int *deaths,
	const int *failures, const int *passes)
{
	int node;

	/* Nonlethal failures cool down and retry; old markers cannot make them permanent. */
	(void)marker;
	(void)failures;
	(void)passes;
	for (node = 0; node < count; node++)
		if (deaths[node] > 0)
			return node;
	return count;
}

/*
 * Hops of a recording to attempt. Soak research runs the full route, so landing
 * misses do not trim it; a recorded death still does.
 */
static inline int BotSFJ_UsableEnd(int count, const int *deaths, const int *misses,
	const int *good, int soak)
{
	int end = BotSFJ_LearnedEnd(count, 0, deaths, NULL, NULL);

	if (!soak && misses)
	{
		const int landed = BotSFJ_LandingEnd(count, misses, good);

		if (landed < end)
			end = landed;
	}
	return end;
}

static inline int BotSFJ_RouteEvidenceAllows(int interfered, int failureNoted)
{
	return !interfered && !failureNoted;
}

static inline int BotSFJ_NavigationAwake(int humansActive, int humansOnly, int soak)
{
	return humansActive || !humansOnly || soak;
}

static inline int BotSFJ_OpponentEscapingEx(float distance, float minStrafe,
	float enemySpeed, float outwardSpeed, float minSpeed)
{
	return isfinite(distance) && isfinite(enemySpeed) && isfinite(outwardSpeed) &&
		distance >= (minStrafe > 128.0f ? minStrafe : 128.0f) &&
		enemySpeed >= minSpeed && outwardSpeed >= 100.0f;
}

static inline int BotSFJ_OpponentEscaping(float distance, float minStrafe,
	float enemySpeed, float outwardSpeed)
{
	return BotSFJ_OpponentEscapingEx(distance, minStrafe, enemySpeed, outwardSpeed, 400.0f);
}

/* Recognize an ordinary run; aggression or an advantage encourages earlier pursuit. */
static inline float BotSFJ_EscapingOpponentSpeed(float aggression, int advantage)
{
	return (advantage || (isfinite(aggression) && aggression > 0.0f)) ? 250.0f : 300.0f;
}

/* Exploration favors a patch until it has four resolved, uncontaminated trials. */
static inline float BotSFJ_PriorityScore(float score, int high, int trial, int resolved)
{
	if (!(score > 0.0f) || !high || !trial || resolved >= 4)
		return score;
	return score * 1.5f + 256.0f;
}

/* Cost in walking-equivalent units: every transfer must justify lost momentum. */
static inline float BotSFJ_RouteTransferCost(float gap, float entrySpeed)
{
	const float stop = BotSFJ_ClampSetting((entrySpeed - 250.0f) / 350.0f, 0.0f, 1.0f);

	return 96.0f + BotSFJ_ClampSetting(gap / 256.0f, 0.0f, 1.0f) * 128.0f +
		stop * 64.0f;
}

static inline int BotSFJ_RouteConflictBlocks(bot_sfj_conflict_t conflict,
	bot_sfj_phase_t phase, int route)
{
	return conflict == BOT_SFJ_CONFLICT_HARD ||
		(!route && BotSFJ_ConflictBlocks(conflict, phase));
}

/* bot_strafetrial: untried human routes get a trial of two resolved attempts. */
#define BOT_SFJ_TRIAL_ATTEMPTS 2
#define BOT_SFJ_TRIAL_RADIUS 1024.0f
#define BOT_SFJ_PROVEN_RADIUS 768.0f
#define BOT_SFJ_TRIAL_EXPORT_BONUS 1.25f

enum
{
	BOT_SFJ_TRIAL_UNTRIED,
	BOT_SFJ_TRIAL_PROVEN,
	BOT_SFJ_TRIAL_FAILING
};

static inline int BotSFJ_RouteFailureCounts(int interrupted, int stalled,
	int attemptFlawed, int failureNoted)
{
	return stalled || (!interrupted && (attemptFlawed || failureNoted));
}

static inline int BotSFJ_RouteTrialClass(int attempts, int interrupted, int completions)
{
	const int resolved = attempts - interrupted;

	if (completions > 0)
		return BOT_SFJ_TRIAL_PROVEN;
	return resolved < BOT_SFJ_TRIAL_ATTEMPTS ? BOT_SFJ_TRIAL_UNTRIED : BOT_SFJ_TRIAL_FAILING;
}

/*
 * Bayesian completion rate of a route's resolved attempts (interruptions are
 * not evidence). Deaths count as extra failures. Untried routes rate 0.5.
 */
static inline float BotSFJ_RouteSuccessRate(int attempts, int interrupted, int completions, int deaths)
{
	int resolved = attempts - interrupted;

	if (resolved < completions)
		resolved = completions;
	if (resolved < 0)
		resolved = 0;
	if (completions < 0)
		completions = 0;
	if (deaths < 0)
		deaths = 0;
	return ((float)completions + 1.0f) / ((float)resolved + (float)deaths + 2.0f);
}

static inline float BotSFJ_RouteDeathPreference(int deaths, int cleanFinishes)
{
	return deaths <= 0 ? 1.0f : cleanFinishes > 0 ? 0.5f : 0.2f;
}

/*
 * Route selection bias from the bots' own tally. A flag carrier, or
 * bot_strafetrial 0, exploits: proven routes win by their success rate and a
 * carrier does not gamble on untried routes. With bot_strafetrial 1, untried
 * routes keep their trial bonus while proven routes gain weight as their
 * resolved attempts accumulate, so selection drifts toward the best routes.
 * Only positive (goal-gaining) scores change.
 */
static inline float BotSFJ_SelectionScore(float score, int trial, int carrying, int trialClass,
	float rate, int resolved, float startDistance)
{
	float weight;

	if (!(score > 0.0f) || !isfinite(startDistance) || !isfinite(rate))
		return score;
	rate = BotSFJ_ClampSetting(rate, 0.0f, 1.0f);
	if (resolved < 0)
		resolved = 0;
	if (trialClass == BOT_SFJ_TRIAL_FAILING)
		return score * (carrying ? 0.4f : 0.6f);
	if (!trial || carrying)
	{
		if (trialClass == BOT_SFJ_TRIAL_PROVEN && startDistance <= BOT_SFJ_PROVEN_RADIUS)
			return score * (1.0f + rate) + 256.0f * rate;
		if (carrying && trialClass == BOT_SFJ_TRIAL_UNTRIED)
			return score * 0.75f;
		return score;
	}
	if (trialClass == BOT_SFJ_TRIAL_UNTRIED && startDistance <= BOT_SFJ_TRIAL_RADIUS)
		return score * 1.5f + 256.0f;
	if (trialClass == BOT_SFJ_TRIAL_PROVEN && startDistance <= BOT_SFJ_PROVEN_RADIUS)
	{
		weight = rate * (float)resolved / ((float)resolved + 4.0f);
		return score * (1.0f + weight) + 384.0f * weight;
	}
	return score;
}

static inline float BotSFJ_ContextSelectionScore(float score, int trial, int carrying,
	int trialClass, float rate, int resolved, float startDistance, int deaths,
	int soak, int humanConnected)
{
	const int explore = trial && soak && !humanConnected && !carrying;
	float selected = BotSFJ_SelectionScore(score, trial && !humanConnected, carrying,
		trialClass, rate, resolved, startDistance);
	if (explore && score > 0.0f && deaths == 0 && resolved < 8 &&
		startDistance <= BOT_SFJ_TRIAL_RADIUS &&
		(trialClass == BOT_SFJ_TRIAL_UNTRIED || trialClass == BOT_SFJ_TRIAL_FAILING))
		selected += score * 1.5f + 256.0f;
	return selected;
}

/*
 * Explore destination families, not duplicate recordings of the same line.
 * A start cluster's alternatives each get a few tries even with
 * bot_strafetrial 0, so the most-used route is compared, not merely repeated.
 */
#define BOT_SFJ_CLUSTER_TRY_RUNS 3

static inline float BotSFJ_DiversityScore(float score, int trial, int carrying,
	int uses, int nearbyUses)
{
	float novelty, result;

	if (!(score > 0.0f) || carrying || nearbyUses <= uses || uses < 0)
		return score;
	novelty = (float)(nearbyUses - uses) / ((float)nearbyUses + 2.0f);
	result = score * (1.0f + (trial ? 0.35f : 0.2f) * novelty);
	if (uses < BOT_SFJ_CLUSTER_TRY_RUNS && nearbyUses >= 2 * BOT_SFJ_CLUSTER_TRY_RUNS)
		result += 256.0f * novelty;
	return result;
}

/* Picking the route this bot just ran again, while a nearby alternative is available. */
static inline float BotSFJ_RepeatPenalty(int recentlyRun, int alternatives, int carrying)
{
	return recentlyRun && alternatives > 0 && !carrying ? 0.8f : 1.0f;
}

/* Between-route shuffles that walking covers: a chain must gain this much unless it links onto the goal. */
#define BOT_SFJ_CHAIN_MIN_GAIN 128.0f

static inline int BotSFJ_ChainGainEnough(float goalGain, int goalLink)
{
	return goalLink || (isfinite(goalGain) && goalGain >= BOT_SFJ_CHAIN_MIN_GAIN);
}

static inline int BotSFJ_Highway(int hops, float displacement, float average, float peak)
{
	return hops >= 4 && displacement >= 3000.0f && average >= 450.0f && peak >= 600.0f;
}

/* Favor progress made in the first uninterrupted recording, not the length of the chain. */
static inline float BotSFJ_ContinuousRouteBonus(float score, int hops, float progress,
	float speed, float reliability)
{
	if (!(score > 0.0f) || hops < 4 || !(progress > 0.0f) || !(speed > 350.0f))
		return 0.0f;
	return 0.30f * BotSFJ_ClampSetting(progress, 0.0f, 2400.0f) *
		BotSFJ_ClampSetting((speed - 350.0f) / 250.0f, 0.0f, 1.0f) *
		BotSFJ_ClampSetting(reliability, 0.0f, 1.0f);
}

static inline float BotSFJ_HighwayTrialBonus(float score, int trial, int carrying,
	int trialClass)
{
	if (!(score > 0.0f) || !trial || carrying || trialClass != BOT_SFJ_TRIAL_UNTRIED)
		return 0.0f;
	return score * 0.25f + 128.0f;
}

static inline float BotSFJ_FeederBonus(int hops, float gap, float progress,
	float flagDistance, float reliability)
{
	float proximity;

	if (hops < 1 || hops > 3 || !isfinite(gap) || gap < 0.0f || gap > 1024.0f ||
		!isfinite(progress) || progress < 128.0f || !isfinite(reliability))
		return 0.0f;
	proximity = isfinite(flagDistance) && flagDistance >= 0.0f ?
		BotSFJ_ClampSetting(1.0f - flagDistance / 1536.0f, 0.0f, 1.0f) : 0.0f;
	return (128.0f + 256.0f * proximity) * (1.0f - gap / 2048.0f) *
		BotSFJ_ClampSetting(reliability, 0.0f, 1.0f);
}

/*
 * Final links: one to three recorded hops that land near the travel goal
 * (often a Force jump onto the flag platform, sometimes after a short walk
 * back). They outrank longer routes that pass the goal by and are not
 * vetoed for starting behind the bot.
 */
#define BOT_SFJ_GOAL_LINK_RADIUS 384.0f
#define BOT_SFJ_GOAL_LINK_MAX_HOPS 3
#define BOT_SFJ_GOAL_LINK_BACKTRACK 768.0f

static inline int BotSFJ_GoalLinkRoute(int hops, float endToGoal, float botToGoal)
{
	return hops >= 1 && hops <= BOT_SFJ_GOAL_LINK_MAX_HOPS &&
		isfinite(endToGoal) && isfinite(botToGoal) && endToGoal >= 0.0f &&
		endToGoal <= BOT_SFJ_GOAL_LINK_RADIUS && botToGoal > endToGoal + 64.0f;
}

static inline int BotSFJ_GoalLinkBacktrackExempt(int goalLink, float startDistance)
{
	return goalLink && isfinite(startDistance) && startDistance >= 0.0f &&
		startDistance <= BOT_SFJ_GOAL_LINK_BACKTRACK;
}

/*
 * Landing on the goal grows exponentially as the landing closes in (doubling
 * every 96u), on top of a linear term over the link radius. captureEvidence
 * (BotSFJ_CaptureEvidence, 1-3) scales links proven to lead to fast captures.
 */
#define BOT_SFJ_GOAL_LINK_HALVING 96.0f

static inline float BotSFJ_GoalLinkBonus(int hops, int forceJump, float endToGoal,
	float botToGoal, float reliability, float captureEvidence)
{
	if (!BotSFJ_GoalLinkRoute(hops, endToGoal, botToGoal) || !isfinite(reliability))
		return 0.0f;
	if (!isfinite(captureEvidence) || captureEvidence < 1.0f)
		captureEvidence = 1.0f;
	return (BOT_SFJ_GOAL_LINK_RADIUS - endToGoal +
		1536.0f * exp2f(-endToGoal / BOT_SFJ_GOAL_LINK_HALVING)) * (forceJump ? 1.25f : 1.0f) *
		BotSFJ_ClampSetting(reliability, 0.25f, 1.0f) * captureEvidence;
}

static inline float BotSFJ_FlagLandingBonus(int hops, int forceJump, float endToGoal,
	float botToGoal, float reliability, float captureEvidence)
{
	if (hops <= BOT_SFJ_GOAL_LINK_MAX_HOPS)
		return BotSFJ_GoalLinkBonus(hops, forceJump, endToGoal, botToGoal, reliability, captureEvidence);
	return BotSFJ_GoalLinkBonus(BOT_SFJ_GOAL_LINK_MAX_HOPS, 0,
		endToGoal, botToGoal, reliability, captureEvidence);
}

/*
 * A hop that lands slower than walking speed may have failed to carry momentum.
 * This is not a death, and never a reason to release steering in mid-air.
 */
#define BOT_SFJ_MOMENTUM_FLOOR 220.0f
#define BOT_SFJ_MOMENTUM_RECORDED_MIN 300.0f
#define BOT_SFJ_MOMENTUM_GRACE_MS 100

static inline int BotSFJ_MomentumLost(int launched, int grounded, float before, float after,
	float recorded, int sinceLaunchMs, int knocked)
{
	return launched && grounded && !knocked && isfinite(before) && isfinite(after) && isfinite(recorded) &&
		sinceLaunchMs >= BOT_SFJ_MOMENTUM_GRACE_MS && recorded >= BOT_SFJ_MOMENTUM_RECORDED_MIN &&
		before >= BOT_SFJ_MOMENTUM_FLOOR && after < BOT_SFJ_MOMENTUM_FLOOR;
}

static inline int BotSFJ_CombatHitInterruptedHop(int launchTime, int lastHurtTime,
	int now, int interruptionMs)
{
	return launchTime > 0 && lastHurtTime >= launchTime && lastHurtTime <= now &&
		interruptionMs >= 0 && now - lastHurtTime <= interruptionMs;
}

/*
 * Chain edge weight from bot results and the human capture-journey prior:
 * proven chains cost up to half, failing ones up to 1.5x. Additive evidence,
 * never a veto, so a better chain can still be found.
 */
static inline float BotSFJ_ChainEdgeFactor(int successes, int failures, int humanPrior)
{
	float s, f, rate, confidence;

	if (successes < 0)
		successes = 0;
	if (failures < 0)
		failures = 0;
	s = (float)successes + (humanPrior ? 2.0f : 0.0f);
	f = (float)failures;
	if (s + f <= 0.0f)
		return 1.0f;
	rate = (s + 1.0f) / (s + f + 2.0f);
	confidence = (s + f) / (s + f + 4.0f);
	return BotSFJ_ClampSetting(1.0f - confidence * (rate - 0.5f) * 2.0f * 0.5f, 0.5f, 1.5f);
}

/* A recent plan is kept unless a new one clearly beats it (carriers commit harder). */
#define BOT_SFJ_STICKY_MS 1500
#define BOT_SFJ_CARRIER_STICKY_MS 4000

static inline int BotSFJ_PlanSticks(float previousScore, float bestScore, int carrying)
{
	return previousScore > 0.0f && isfinite(previousScore) && isfinite(bestScore) &&
		previousScore * (carrying ? 1.35f : 1.15f) >= bestScore;
}

/*
 * A planned walk to a route start is kept long enough to reach it; it is not
 * wiped every second because the start lies behind the goal heading.
 */
#define BOT_SFJ_WALK_COMMIT_MIN_MS 2500
#define BOT_SFJ_WALK_COMMIT_MAX_MS 6000

static inline int BotSFJ_WalkCommitMs(float startDistance)
{
	int ms;

	if (!isfinite(startDistance) || startDistance < 0.0f)
		startDistance = 0.0f;
	ms = 1500 + (int)(startDistance * 5.0f);
	return ms < BOT_SFJ_WALK_COMMIT_MIN_MS ? BOT_SFJ_WALK_COMMIT_MIN_MS :
		(ms > BOT_SFJ_WALK_COMMIT_MAX_MS ? BOT_SFJ_WALK_COMMIT_MAX_MS : ms);
}

static inline int BotSFJ_WalkCommitted(int commitUntil, int now)
{
	return commitUntil > 0 && now < commitUntil;
}

/* ---- Backtrack loop learning ---- */
#define BOT_SFJ_LOOP_WINDOW_MS 12000
#define BOT_SFJ_LOOP_REPLANS 3
#define BOT_SFJ_LOOP_PROGRESS 64.0f
#define BOT_SFJ_GOAL_STALL_MS 10000
#define BOT_SFJ_GOAL_PROGRESS 128.0f
#define BOT_SFJ_LOOP_RETRY_MS 30000

/* Replans toward the same route without getting closer to its start count up. */
static inline int BotSFJ_LoopReplanCount(int count, int since, int now, int sameRoute, int closer)
{
	if (!sameRoute || since <= 0 || now - since > BOT_SFJ_LOOP_WINDOW_MS || closer)
		return 1;
	return count + 1;
}

/* A loop: the same route replanned again and again, or no goal progress for long. */
static inline int BotSFJ_LoopDetected(int replans, int goalStallMs)
{
	return replans >= BOT_SFJ_LOOP_REPLANS || goalStallMs >= BOT_SFJ_GOAL_STALL_MS;
}

/* Learned loops make a route's walk score fall off; a reached start earns trust back. */
static inline float BotSFJ_LoopPenalty(int loops)
{
	float factor;

	if (loops <= 0)
		return 1.0f;
	factor = 1.0f / (1.0f + 0.5f * (float)loops);
	return factor < 0.15f ? 0.15f : factor;
}

/*
 * Route starts the bot made toward its current goal, with the goal distance at
 * each start. Starting the same route again without having gained
 * BOT_SFJ_GOAL_PROGRESS since is a loop: the planner skips it for
 * BOT_SFJ_LOOP_RETRY_MS and the route learns a loop.
 */
#define BOT_SFJ_PROGRESS_MEMORY 8
#define BOT_SFJ_PROGRESS_WINDOW_MS 45000

static inline int BotSFJ_RouteRepeatsWithoutProgress(const int *routes, const float *distances,
	const int *times, int count, int route, float goalDistance, int now)
{
	int k;

	if (!routes || !distances || !times || route < 0 || !isfinite(goalDistance))
		return 0;
	for (k = 0; k < count; k++)
		if (routes[k] == route + 1 && times[k] > 0 && now - times[k] <= BOT_SFJ_PROGRESS_WINDOW_MS &&
			isfinite(distances[k]) && goalDistance > distances[k] - BOT_SFJ_GOAL_PROGRESS)
			return 1;
	return 0;
}

/*
 * A walk back to a route start must pay for itself across the whole planned
 * chain: the chain has to gain the walk twice (out and back) plus a margin over
 * simply continuing forward on foot. Short links onto the goal are exempt.
 */
static inline int BotSFJ_BacktrackChainPaysOff(float chainGoalGain, float walkDistance)
{
	if (!isfinite(chainGoalGain) || !isfinite(walkDistance))
		return 0;
	return BotSFJ_BacktrackPaysOff(chainGoalGain, (walkDistance > 0.0f ? walkDistance : 0.0f) * 2.0f);
}

/*
 * Landed near the goal and the rest of the route does not get closer: finish
 * on foot instead of hopping on and carrying momentum away. A route that began
 * under another goal (e.g. before a flag pickup) is cut anywhere it leads away.
 */
#define BOT_SFJ_GOAL_CUT_RADIUS 768.0f
#define BOT_SFJ_GOAL_CUT_SLACK 64.0f
#define BOT_SFJ_GOAL_CHANGED_SLACK 128.0f

static inline int BotSFJ_RemainingRouteLeadsAway(float botToGoal, float remainingBest, int goalChanged)
{
	if (!isfinite(botToGoal) || !isfinite(remainingBest) || botToGoal < 0.0f || remainingBest < 0.0f)
		return 0;
	if (goalChanged)
		return remainingBest > botToGoal - BOT_SFJ_GOAL_CHANGED_SLACK;
	return botToGoal <= BOT_SFJ_GOAL_CUT_RADIUS && remainingBest > botToGoal - BOT_SFJ_GOAL_CUT_SLACK;
}

/*
 * Capture evidence: japro's pickup-to-capture time for the human journey a
 * route came from, and the bots' own captures after running it. Faster
 * captures weigh more (0.5x-2x of a reference capture); the factor is 1 with
 * no evidence and approaches 3 with plenty of fast captures.
 */
#define BOT_SFJ_CAPTURE_REFERENCE_MS 40000.0f

static inline float BotSFJ_CaptureSpeed(float captureMs)
{
	if (!isfinite(captureMs) || captureMs <= 0.0f)
		return 1.0f;
	return BotSFJ_ClampSetting(BOT_SFJ_CAPTURE_REFERENCE_MS / captureMs, 0.5f, 2.0f);
}

static inline float BotSFJ_CaptureEvidence(int humanSuccess, float humanCaptureMs,
	int botCaptures, float botCaptureMsSum)
{
	float weight = 0.0f;

	if (humanSuccess > 0)
		weight += 2.0f * BotSFJ_CaptureSpeed(humanCaptureMs);
	if (botCaptures > 0)
		weight += (float)botCaptures * BotSFJ_CaptureSpeed(botCaptureMsSum / (float)botCaptures);
	if (!(weight > 0.0f))
		return 1.0f;
	return 1.0f + 2.0f * weight / (weight + 3.0f);
}

/* Chain cost multiplier for entering a route with capture evidence (1 down to 0.5). */
static inline float BotSFJ_CaptureEdgeFactor(float captureEvidence)
{
	if (!isfinite(captureEvidence) || captureEvidence < 1.0f)
		return 1.0f;
	return 2.0f / (1.0f + captureEvidence);
}

/* ---- Route combat hold ---- */
#define BOT_ROUTE_HARD_HIT_MS 2000

static inline int BotSFJ_RouteInputCommitted(int route, int grounded, int phase)
{
	(void)grounded;
	(void)phase;
	return route > 0;
}

static inline int BotSFJ_AirborneCombatAllowed(int route, int grounded, int visible,
	int intent, int objective)
{
	return route > 0 && !grounded && visible &&
		intent == BOT_SFJ_INTENT_NAVIGATION && !objective;
}

static inline int BotSFJ_PursuitKickPress(int pursuit, int enabled, int grounded,
	int visible, int forceJump, int wallNearby, float verticalSpeed, int previousJump)
{
	return pursuit && enabled && !grounded && visible && !forceJump && !wallNearby &&
		isfinite(verticalSpeed) && verticalSpeed > 200.0f && !previousJump;
}

/*
 * Who keeps running instead of fighting:
 *  - a selected recorded route keeps control through approaches and landings;
 *  - a flag carrier only fights after a push/pull/grip/knockdown or saber/melee hit
 *    (lightning and projectiles do not stop a capture run);
 *  - a bot heading to the enemy flag fights once it is hit at all.
 */
static inline int BotNav_RouteCombatHold(int enabled, int recordedRoute, int carrying,
	int attackingFlag, int hardHitRecent, int anyHurtRecent)
{
	if (!enabled)
		return 0;
	if (recordedRoute)
		return 1;
	if (carrying)
		return !hardHitRecent;
	if (attackingFlag)
		return !hardHitRecent && !anyHurtRecent;
	return 0;
}

static inline int BotSFJ_TeamFightOutnumbered(int nearbyAllies, int nearbyEnemies)
{
	return nearbyEnemies > nearbyAllies;
}

static inline int BotSFJ_LandingCombatHandoff(int grounded, int enemyVisible,
	float enemyDistance, float handoffDistance, int objectiveOverride)
{
	return grounded && enemyVisible && !objectiveOverride &&
		isfinite(enemyDistance) && isfinite(handoffDistance) &&
		enemyDistance >= 0.0f && handoffDistance >= 0.0f &&
		enemyDistance <= handoffDistance;
}

static inline int BotSFJ_RememberRouteEnemy(int route, int visible,
	float distance, float targetDistance)
{
	float limit = targetDistance > 0.0f && isfinite(targetDistance) ? targetDistance : 512.0f;
	if (limit > 512.0f)
		limit = 512.0f;
	return route > 0 && visible && isfinite(distance) &&
		distance >= 0.0f && distance <= limit;
}

/* ---- Approach pauses ---- */
/*
 * Before the first hop a transient conflict (a queued attack, a block, a short
 * stall) pauses the route instead of ending it; the bot picks it up again.
 */
#define BOT_SFJ_APPROACH_PAUSE_MAX_MS 1500

static inline int BotSFJ_ApproachPauseAllows(int route, int launched, int hardConflict, int pausedMs)
{
	return route > 0 && !launched && !hardConflict &&
		pausedMs >= 0 && pausedMs <= BOT_SFJ_APPROACH_PAUSE_MAX_MS;
}

/* ---- CTF goals ---- */
#define BOT_CTF_CARRIER_BASE_RADIUS 512.0f
#define BOT_CTF_FLAG_GUARD_RADIUS 512.0f
#define BOT_CTF_FLAG_THREAT_RADIUS 768.0f

static inline int BotNav_FlagThreat(int visible, float selfDistance, float enemyDistance)
{
	return visible && isfinite(selfDistance) && isfinite(enemyDistance) &&
		selfDistance >= 0.0f && enemyDistance >= 0.0f &&
		selfDistance <= BOT_CTF_FLAG_GUARD_RADIUS && enemyDistance <= BOT_CTF_FLAG_THREAT_RADIUS;
}

static inline int BotNav_RouteCombatPriority(int grounded, int visible, float distance,
	float targetDistance, int combatTravel, int carrying, int flagThreat)
{
	float radius;

	if (!grounded || !visible || !isfinite(distance) || distance < 0.0f)
		return 0;
	if (flagThreat)
		return 1;
	if (carrying || combatTravel || !isfinite(targetDistance))
		return 0;
	radius = targetDistance > 0.0f ? targetDistance : 512.0f;
	if (radius > 2048.0f)
		radius = 2048.0f;
	return distance <= radius;
}

static inline int BotSFJ_RouteSoakEnabled(int mode, int humanConnected, int humanPlaying)
{
	return (mode == 2 && !humanConnected) || (mode == 3 && !humanPlaying);
}

static inline int BotSFJ_PostKickRetreatWindow(int elapsedMs, int sameEnemy, int laterHit)
{
	return sameEnemy && !laterHit && elapsedMs >= 0 && elapsedMs <= 1600;
}

static inline int BotSFJ_PostKickRecoilObserved(int elapsedMs, int airborne,
	int knockedDown, float outwardSpeed)
{
	return elapsedMs >= 0 && elapsedMs <= 400 && airborne && !knockedDown &&
		isfinite(outwardSpeed) && outwardSpeed >= 80.0f;
}

/* Retain the airborne plan through the first landing commands, not a getup. */
static inline int BotSFJ_PostKickRecoilEscape(int elapsedMs, int sinceAirborneMs,
	int sameEnemy, int laterHit, int knockedDown)
{
	return BotSFJ_PostKickRetreatWindow(elapsedMs, sameEnemy, laterHit) &&
		!knockedDown && sinceAirborneMs >= 0 && sinceAirborneMs <= 300;
}

/* A post-kick escape may improvise two backward hops only when no route is available.
 * Ledge, liquid and nodrop hazards remain authoritative in the caller's arc checks. */
static inline int BotSFJ_PostKickFallbackHopAllowed(int postKick, int grounded,
	int hasRoute, int hopsUsed, int hasHazard)
{
	return postKick && grounded && !hasRoute && hopsUsed < 2 && !hasHazard;
}

/* Recorded vertical runs are worth more for escape and route connection than an
 * inferred side run. The caller still revalidates reach, wall and exit safety. */
static inline int BotSFJ_VerticalWallRunPriority(int retreat, int routeConnection,
	int inferred, int exitKind)
{
	int score = inferred ? 20 : 55;

	score += retreat ? 90 : 30;
	score += routeConnection ? 70 : 0;
	score += exitKind == 1 ? 15 : exitKind == 2 ? 10 : 0;
	return score;
}

static inline int BotNav_DuelRouteCombatTravel(int ffaDuelMode, int combatTravel)
{
	return ffaDuelMode ? 0 : combatTravel;
}

static inline int BotNav_SaberOnlyFallbackEnabled(int ffaDuelMode, int saberWeapon,
	int flipkickEnabled, unsigned int knownPowers, unsigned int disabledPowers,
	unsigned int offensivePowers)
{
	return ffaDuelMode && saberWeapon && !flipkickEnabled &&
		!(knownPowers & ~disabledPowers & offensivePowers);
}

static inline int BotSFJ_CarrierWaits(int carrying, int ownUnsafe, float baseDistance,
	int teammatesCanRecover)
{
	return carrying && ownUnsafe && teammatesCanRecover && isfinite(baseDistance) &&
		baseDistance >= 0.0f && baseDistance < BOT_CTF_CARRIER_BASE_RADIUS;
}

static inline int BotSFJ_ReturnForWaitingCarrier(int carrying, int ownUnsafe,
	int teammateCarrierAtHome)
{
	return !carrying && ownUnsafe && teammateCarrierAtHome;
}

/* 1 = push away from a flag between the players; 2 = pull away from a flag behind the enemy. */
static inline int BotNav_FlagForceChoice(const float *self, const float *enemy, const float *flag)
{
	float dx = enemy[0] - self[0], dy = enemy[1] - self[1];
	float fx = flag[0] - self[0], fy = flag[1] - self[1];
	float distance = sqrtf(dx * dx + dy * dy);
	float along, across;

	if (!isfinite(distance) || distance < 1.0f || distance > 512.0f ||
		!isfinite(self[2]) || !isfinite(enemy[2]) || !isfinite(flag[2]) ||
		fabsf(flag[2] - enemy[2]) > 96.0f)
		return 0;
	along = (fx * dx + fy * dy) / distance;
	across = (fx * dy - fy * dx) / distance;
	if (!isfinite(along) || !isfinite(across) || along <= 0.0f ||
		fabsf(across) > 128.0f || fabsf(along - distance) > BOT_CTF_FLAG_GUARD_RADIUS)
		return 0;
	return along <= distance ? 1 : 2;
}

/* A lone carrier at its base cannot score while its own flag is away: go and get it back. */
static inline int BotSFJ_CarrierRecovers(int carrying, int ownUnsafe, float baseDistance, float ownCost)
{
	return carrying && ownUnsafe && ownCost >= 0.0f && baseDistance >= 0.0f &&
		baseDistance < BOT_CTF_CARRIER_BASE_RADIUS;
}

/* ---- FFA hunting ---- */
/* A bot with no goal re-targets the nearest opponent's live position every interval. */
static inline int BotNav_HuntRefreshDue(int intervalMs, int lastRefresh, int now, int targetValid)
{
	if (intervalMs <= 0)
		return 0;
	return !targetValid || lastRefresh <= 0 || now - lastRefresh >= intervalMs || now < lastRefresh;
}

/* Private-duel participants are not FFA hunt targets unless they are our partner. */
static inline int BotNav_HuntTargetAvailable(int connected, int alive, int spectator,
	int following, int sameTeam, int targetClient, int targetDueling, int targetDuelIndex,
	int selfDueling, int selfDuelIndex, int selfClient)
{
	return connected && alive && !spectator && !following && !sameTeam &&
		(!targetDueling || targetDuelIndex == selfClient) &&
		(!selfDueling || targetClient == selfDuelIndex);
}

/* 1 selects Push, 2 selects Pull; legality and lethal-path probes are supplied by the caller. */
static inline int BotNav_HazardForceChoice(int pushLegal, int pullLegal,
	int pushBehindEnemy, int pullHazard, int groundedStun, int pullCanDisplace)
{
	if (!pushBehindEnemy && !pullHazard)
		return 0;
	if (pushLegal && groundedStun && !pullCanDisplace)
		return 1;
	if (pushLegal && pushBehindEnemy)
		return 1;
	if (pullLegal && pullHazard)
		return 2;
	return 0;
}

static inline float BotNav_HazardDisplacementAxis(float toEnemyAxis, int pull)
{
	return pull ? -toEnemyAxis : toEnemyAxis;
}

static inline int BotNav_HazardMayOverride(int bully, int queuedAction, int emergency)
{
	return !emergency && (!queuedAction || bully);
}

static inline int BotNav_WallGrabRecoveryAllows(int stuckToWall, int forceJumpLegal,
	int safeLanding, int exclusiveInput)
{
	return stuckToWall && forceJumpLegal && safeLanding && !exclusiveInput;
}

static inline int BotNav_WallLedgeReachable(float originZ, float landingZ,
	float clearanceZ, float maximumZ)
{
	return isfinite(originZ) && isfinite(landingZ) && isfinite(clearanceZ) &&
		isfinite(maximumZ) && landingZ > originZ + 8.0f &&
		landingZ < clearanceZ && clearanceZ <= maximumZ;
}

static inline int BotNav_WallRecoveryHoldJump(int stuck, int jumpHeld, int legal,
	float targetHeight, float height, float verticalSpeed)
{
	return !stuck && jumpHeld &&
		BotSFJ_ForceJumpHold(1, targetHeight, legal, 0, height, verticalSpeed);
}

static inline int BotNav_ForceAimArcAllows(float yawDelta, float pitchDelta,
	float visionArc, float forwardDot)
{
	return isfinite(yawDelta) && isfinite(pitchDelta) && isfinite(visionArc) &&
		isfinite(forwardDot) && forwardDot >= 0.6f &&
		visionArc >= 0.0f && fabsf(yawDelta) <= visionArc * 0.5f &&
		fabsf(pitchDelta) <= visionArc * 0.5f;
}

/* ---- Human yaw replay ---- */
#define BOT_SFJ_HUMAN_TURN_DEG 45.0f
#define BOT_SFJ_HUMAN_YAW_COLLISIONS 2

/*
 * Copying the human's view yaw is for problem solving: an obvious turn in the
 * recorded data, a recorded wallrun, or repeated collisions that cost speed.
 * Otherwise the bot's own strafe controller follows the human line.
 */
static inline int BotSFJ_HumanYawUseful(int clearTurn, int wallrun, int collisions, int speedLost)
{
	return clearTurn || wallrun || (collisions >= BOT_SFJ_HUMAN_YAW_COLLISIONS && speedLost);
}

/* ---- Edge dancing ---- */
#define BOT_NAV_EDGE_STALL_WINDOW_MS 4000
#define BOT_NAV_EDGE_STALL_RADIUS 96.0f
#define BOT_NAV_EDGE_STALL_ESCAPES 3

/* Count ledge escapes made close together in time and space. */
static inline int BotNav_EdgeStallCount(int count, int lastTime, float distanceFromLast, int now)
{
	if (lastTime <= 0 || now - lastTime > BOT_NAV_EDGE_STALL_WINDOW_MS ||
		distanceFromLast > BOT_NAV_EDGE_STALL_RADIUS)
		return 1;
	return count + 1;
}

/* Prefer the escape that also leads toward where the bot wants to go. */
static inline float BotNav_EdgeEscapeScore(float clearance, float targetAlignment, int haveTarget)
{
	return clearance + (haveTarget ? targetAlignment * 64.0f : 0.0f);
}

/*
 * A new escape at the same edge, soon after the last one, must not reverse it
 * (the 15/195 ping-pong); it remains only a last resort when nothing else is safe.
 */
#define BOT_NAV_EDGE_REVERSE_PENALTY 1000.0f

static inline int BotNav_EdgeEscapeReverses(int recentEscape, float previousAlignment)
{
	return recentEscape && previousAlignment < -0.5f;
}

/* Keep escaping past the commit time until the bot is this far from the edge (bounded). */
#define BOT_NAV_LEDGE_CLEAR_DISTANCE 64.0f
#define BOT_NAV_LEDGE_MAX_COMMIT_MS 1400

static inline int BotNav_LedgeEscapeExtends(float distanceFromEdge, int escapingMs)
{
	return distanceFromEdge < BOT_NAV_LEDGE_CLEAR_DISTANCE && escapingMs >= 0 &&
		escapingMs < BOT_NAV_LEDGE_MAX_COMMIT_MS;
}

/*
 * Ledge recovery, a wall recovery or a roll on the ground pauses a recorded
 * route instead of ending it; the route resumes when the recovery is over.
 * Mid-jump conflicts and long pauses still end the route.
 */
#define BOT_SFJ_ROUTE_PAUSE_MAX_MS 1500

static inline int BotSFJ_RoutePauseAllows(int route, int recovering, int airborneHop, int pausedMs)
{
	return route > 0 && recovering && !airborneHop &&
		pausedMs >= 0 && pausedMs <= BOT_SFJ_ROUTE_PAUSE_MAX_MS;
}

/* Riding a lift pauses a grounded route for as long as the ride may last. */
static inline int BotSFJ_ElevatorPauseAllows(int route, int riding, int airborneHop, int pausedMs)
{
	return route > 0 && riding && !airborneHop &&
		pausedMs >= 0 && pausedMs <= BOT_NAV_ELEVATOR_MAX_MS;
}

/* ---- Combat edges ---- */
#define BOT_NAV_COMBAT_FALL_MARGIN 30

/* How far ahead combat movement checks for a lethal drop at this speed. */
static inline float BotNav_CombatLookahead(float speed)
{
	return BotSFJ_ClampSetting(speed * 0.4f, 96.0f, 256.0f);
}

/* Horizontal distance covered by a normal jump before landing at the same height. */
static inline float BotNav_JumpLandingDistance(float horizontalSpeed, float jumpVelocity, float gravity)
{
	if (gravity <= 0.0f || jumpVelocity <= 0.0f)
		return 0.0f;
	return (horizontalSpeed > 0.0f ? horizontalSpeed : 0.0f) * 2.0f * jumpVelocity / gravity;
}

/* Combat keeps a margin of health over the fall damage it would take. */
static inline int BotNav_CombatFallTooCostly(int damage, int health)
{
	return damage > 0 && damage >= health - BOT_NAV_COMBAT_FALL_MARGIN;
}

#endif
