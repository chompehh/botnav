/*
Unattended soak trials (bot_soakprogram). The inline helpers are engine free so they can be
unit tested; the runner lives in g_bot_soak.c.
*/

#ifndef G_BOT_SOAK_H
#define G_BOT_SOAK_H

#include <math.h>
#include <stddef.h>

static inline size_t BotSoak_ExportPartBytes(int mb)
{
	if (mb < 1 || mb > 2000)
		mb = 2000;
	return (size_t)mb * 1000000;
}

static inline int BotSoak_ExportNeedsPart(size_t bytes, size_t rowBytes, size_t limit)
{
	return bytes > limit || rowBytes > limit - bytes;
}

#define BOTSOAK_PROGRAM_ROUTE		1
#define BOTSOAK_PROGRAM_LOS			2
#define BOTSOAK_PROGRAM_THROW		4
#define BOTSOAK_PROGRAM_FLIPKICK	8
#define BOTSOAK_PROGRAM_SABER		16

#define BOTSOAK_SETTLE_AIRBORNE	1
#define BOTSOAK_SETTLE_MOVING	2
#define BOTSOAK_SETTLE_HAND		4
#define BOTSOAK_SETTLE_LEGS		8

static inline int BotSoak_SettleBlockers(int airborne, float speedSquared, int hand, int legsTimer)
{
	return (airborne ? BOTSOAK_SETTLE_AIRBORNE : 0) |
		(speedSquared > 100.0f ? BOTSOAK_SETTLE_MOVING : 0) |
		(hand ? BOTSOAK_SETTLE_HAND : 0) |
		(legsTimer > 100 ? BOTSOAK_SETTLE_LEGS : 0);
}

static inline int BotSoak_IgnoreCombatHandicaps(int labOwns, int routeTrial, int unattendedSaber)
{
	return labOwns || routeTrial || unattendedSaber;
}

/* Prefer the lab with fewer active pairs; alternate starts when they are tied. */
static inline int BotSoak_PreferSaber(int kickPairs, int saberPairs, int nextSaber)
{
	if (kickPairs != saberPairs)
		return saberPairs < kickPairs;
	return nextSaber;
}

#define BOTSOAK_ENTRY_BASE_OFFSETS	13	/* the exact start, then 4 distances x 3 sides */
#define BOTSOAK_ENTRY_OFFSETS		37	/* then a nearer and a farther, slightly turned neighbour of each side */
#define BOTSOAK_ENTRY_TRIALS		3	/* trials of an entry before its rate is trusted */
#define BOTSOAK_ENTRY_EXPLORE		0.2f

/* why an entry trial earned nothing; stored beside the entry results */
#define BOTSOAK_ENTRY_REACHED		0
#define BOTSOAK_ENTRY_DIED			1
#define BOTSOAK_ENTRY_TIMEOUT		2
#define BOTSOAK_ENTRY_STALLED		3	/* the route ended before its first landing */
#define BOTSOAK_ENTRY_NOSTART		4	/* the route never began from the entry point */
#define BOTSOAK_ENTRY_REASONS		5
#define BOTSOAK_LOS_CELL			128.0f

#define BOTSOAK_SABER_SWINGS		4
#define BOTSOAK_SABER_DELAYS		4
#define BOTSOAK_SABER_OPTIONS		((3 * BOTSOAK_SABER_SWINGS + 2) * BOTSOAK_SABER_DELAYS)
#define BOTSOAK_CONTROLLED_DELAYS	5
#define BOTSOAK_SABER_STYLES		8
#define BOTSOAK_SABER_CTX			(BOTSOAK_DIST_BINS * BOTSOAK_SABER_SWINGS * \
									BOTSOAK_SABER_STYLES * BOTSOAK_SABER_STYLES)
#define BOTSOAK_SABER_ATTACK_MS		400	/* when the attacker swings */
#define BOTSOAK_SABER_PRESS_MS		100
#define BOTSOAK_SABER_EVADE_MS		300
#define BOTSOAK_SABER_SWING_MS		500	/* wiggle and sweep while the blade is out */
#define BOTSOAK_SABER_TRIAL_MS		1800
#define BOTSOAK_SABER_ADAPTIVE_CYCLES 3
#define BOTSOAK_SABER_ADAPTIVE_PRESS_MS 800

static inline int BotSoak_AdaptiveSaberPress(int elapsed, int start, int observed, int blocked)
{
	return !observed && !blocked && elapsed >= start &&
		elapsed < start + BOTSOAK_SABER_ADAPTIVE_PRESS_MS &&
		(elapsed - start) % 200 < 100;
}

static inline int BotSoak_AdaptiveSaberSwing(int swing, int cycle)
{
	return (swing + cycle) % BOTSOAK_SABER_SWINGS;
}

#define BOTSOAK_THROW_PATTERNS		5
#define BOTSOAK_THROW_HOLDS			4
#define BOTSOAK_THROW_OFFSETS		6	/* from straight ahead round to straight behind */
#define BOTSOAK_THROW_BASE_PITCH	-5.0f	/* used where a learned raise has no headroom */
#define BOTSOAK_THROW_TURNS			3
#define BOTSOAK_THROW_GAITS			2	/* the walk gait is retired but keeps its stored indices */
#define BOTSOAK_THROW_BASE			(BOTSOAK_THROW_PATTERNS * BOTSOAK_THROW_HOLDS * \
									BOTSOAK_THROW_OFFSETS * BOTSOAK_THROW_TURNS * BOTSOAK_THROW_GAITS)
#define BOTSOAK_THROW_PITCHES		4	/* 5 degrees up, then 10, 20 and 30 */
#define BOTSOAK_CORNER_OPTIONS		4	/* how early the blade is pulled back before a turn */
#define BOTSOAK_CORNER_TURN			40.0f	/* a heading change this large is a corner */
#define BOTSOAK_THROW_FOOTINGS		3	/* steady, halting, reversing */
#define BOTSOAK_THROW_OPTIONS		(BOTSOAK_THROW_BASE * BOTSOAK_THROW_PITCHES * BOTSOAK_THROW_FOOTINGS)
#define BOTSOAK_PROVEN_TRIALS		3
#define BOTSOAK_PROVEN_SCORE		0.75f	/* mean throw score before refining an option */
#define BOTSOAK_PULSE_PERIOD_MS		1200	/* throw footing halts or reverses once per period */
#define BOTSOAK_PULSE_MS			250
#define BOTSOAK_THROW_WIDTHS		3
#define BOTSOAK_THROW_TARGET_MS		4000	/* saber alive time that earns full marks */

#define BOTSOAK_DIST_BINS			3
#define BOTSOAK_APPROACHES			4
#define BOTSOAK_DELAYS				5
#define BOTSOAK_LATERALS			3
#define BOTSOAK_KICK_BASE			(BOTSOAK_APPROACHES * BOTSOAK_DELAYS * BOTSOAK_LATERALS)
#define BOTSOAK_KICK_MODS			14	/* one footing change or response on top of a base option */
#define BOTSOAK_OPTIONS				(BOTSOAK_KICK_BASE * BOTSOAK_KICK_MODS)

#define BOTSOAK_PRE_MS				200	/* approach footing before a W/S switch */
#define BOTSOAK_DELAY_STEP_MS		100
#define BOTSOAK_KICK_WINDOW_MS		300
#define BOTSOAK_TRIAL_MS			1000

static inline int BotSoak_SaberContext(int bin, int swing, int attackerStyle, int defenderStyle)
{
	if (bin < 0 || bin >= BOTSOAK_DIST_BINS || swing < 0 || swing >= BOTSOAK_SABER_SWINGS ||
		attackerStyle < 0 || attackerStyle >= BOTSOAK_SABER_STYLES ||
		defenderStyle < 0 || defenderStyle >= BOTSOAK_SABER_STYLES)
		return -1;
	return ((bin * BOTSOAK_SABER_SWINGS + swing) * BOTSOAK_SABER_STYLES + attackerStyle) *
		BOTSOAK_SABER_STYLES + defenderStyle;
}
#define BOTSOAK_HALT_MS				100	/* footing released or reversed just before a kick */

typedef enum {
	BOTSOAK_KICK_PLAIN,
	BOTSOAK_KICK_SWITCH_100,
	BOTSOAK_KICK_SWITCH_300,
	BOTSOAK_KICK_SWITCH_450,
	BOTSOAK_KICK_HALT_BEFORE,
	BOTSOAK_KICK_REVERSE_BEFORE,
	BOTSOAK_KICK_RETREAT_AFTER,
	BOTSOAK_KICK_HALT_AFTER,
	BOTSOAK_KICK_STRAFE_REVERSE,
	BOTSOAK_KICK_PK,			/* pull, then kick */
	BOTSOAK_KICK_PTK,			/* pull, throw the saber, then kick */
	BOTSOAK_KICK_PPK,			/* two pulls, then kick */
	BOTSOAK_KICK_SABER,			/* swing instead of kicking */
	BOTSOAK_KICK_SABER_KICK,	/* swing, then kick */
} botSoakKickMod_t;

#define BOTSOAK_TRIAL_SETTLE_MS		200	/* after the last scripted input, so its damage lands */

#define BOTSOAK_PULL_MS				50	/* one pull cast per window */
#define BOTSOAK_RESPONSE_TRIALS		30	/* a base option is exhausted before responses open on it */
#define BOTSOAK_CAP_PULL			1
#define BOTSOAK_CAP_THROW			2
#define BOTSOAK_CAP_PUSH			4
#define BOTSOAK_CAP_STEER_THROW		8

typedef enum {
	BOTSOAK_APPROACH_W,
	BOTSOAK_APPROACH_S_THEN_W,
	BOTSOAK_APPROACH_W_THEN_S,
	BOTSOAK_APPROACH_STILL
} botSoakApproach_t;

typedef struct {
	int n;
	int wins;	/* dealt more damage than taken */
	int losses;
	int dealt;
	int taken;
} botSoakStat_t;

typedef struct {
	int forward;
	int right;
	int kicking;	/* caller pulses jump while set */
	int pull;		/* cast Force Pull once per window */
	int push;		/* cast Force Push once per window */
	int throwSaber;	/* hold alt attack */
	int swing;		/* hold attack */
	int jump;		/* hold jump (a knocked-down getup) */
	int enemyDown;	/* in: the opponent is knocked down, which opens the follow-up steps */
	int toss;		/* overhead throw while advancing for a kick */
	int tossMs;		/* elapsed time within the toss step */
} botSoakInput_t;

static inline int BotSoak_DistanceBin(float distance)
{
	if (distance < 100.0f)
		return 0;
	return distance < 160.0f ? 1 : 2;
}

static inline int BotSoak_PickSingleStyle(int legalMask, float unit)
{
	static const int weights[] = { 0, 1, 4, 4 };
	int style, total = 0, pick;

	for (style = 1; style <= 3; style++)
		if (legalMask & (1 << style))
			total += weights[style];
	if (!total)
		return -1;
	pick = (int)(unit * total);
	if (pick < 0)
		pick = 0;
	if (pick >= total)
		pick = total - 1;
	for (style = 1; style <= 3; style++)
		if ((legalMask & (1 << style)) && (pick -= weights[style]) < 0)
			return style;
	return -1;
}

/* Start separation inside a bin; unit is in [0, 1]. */
static inline float BotSoak_BinDistance(int bin, float unit)
{
	static const float lo[BOTSOAK_DIST_BINS] = { 64.0f, 100.0f, 160.0f };
	static const float hi[BOTSOAK_DIST_BINS] = { 99.0f, 159.0f, 240.0f };

	if (bin < 0 || bin >= BOTSOAK_DIST_BINS)
		bin = 0;
	return lo[bin] + (hi[bin] - lo[bin]) * unit;
}

static inline int BotSoak_OptionMod(int option)
{
	return option / BOTSOAK_KICK_BASE;
}

static inline int BotSoak_OptionApproach(int option)
{
	return (option % BOTSOAK_KICK_BASE) / (BOTSOAK_DELAYS * BOTSOAK_LATERALS);
}

/* Milliseconds after the approach phase at which to kick, or -1 to never kick. */
static inline int BotSoak_OptionKickDelay(int option)
{
	const int index = (option / BOTSOAK_LATERALS) % BOTSOAK_DELAYS;

	return index == BOTSOAK_DELAYS - 1 ? -1 : index * BOTSOAK_DELAY_STEP_MS;
}

/* -1 left, 0 none, 1 right */
static inline int BotSoak_OptionLateral(int option)
{
	const int index = option % BOTSOAK_LATERALS;

	return index == 2 ? -1 : index;
}

/* W/S approaches switch footing here. */
static inline int BotSoak_OptionSwitchMs(int option)
{
	switch (BotSoak_OptionMod(option))
	{
	case BOTSOAK_KICK_SWITCH_100:
		return 100;
	case BOTSOAK_KICK_SWITCH_300:
		return 300;
	case BOTSOAK_KICK_SWITCH_450:
		return 450;
	default:
		return BOTSOAK_PRE_MS;
	}
}

/* Returns 0 for modifiers that would only repeat the base option. */
static inline int BotSoak_KickValid(int option)
{
	const int approach = BotSoak_OptionApproach(option);
	const int mod = BotSoak_OptionMod(option);

	if (mod >= BOTSOAK_KICK_SWITCH_100 && mod <= BOTSOAK_KICK_SWITCH_450)
		return approach == BOTSOAK_APPROACH_S_THEN_W || approach == BOTSOAK_APPROACH_W_THEN_S;
	if (mod == BOTSOAK_KICK_STRAFE_REVERSE)
		return BotSoak_OptionLateral(option) != 0;
	if (mod >= BOTSOAK_KICK_PK)
		return approach == BOTSOAK_APPROACH_W && BotSoak_OptionKickDelay(option) >= 0;
	return mod == BOTSOAK_KICK_PLAIN || BotSoak_OptionKickDelay(option) >= 0;
}

static inline int BotSoak_InWindow(int elapsed, int start, int length)
{
	return start >= 0 && elapsed >= start && elapsed < start + length;
}

/* Pulls, throws, swings and kicks of the response mods; times are in ms from the trial start. */
static inline void BotSoak_ResponseInput(int mod, int kickAt, int elapsed, botSoakInput_t *out)
{
	int pull[2] = { -1, -1 }, kick[2] = { -1, -1 }, throwAt = -1, swingAt = -1, i;

	kick[0] = kickAt;
	switch (mod)
	{
	case BOTSOAK_KICK_PK:
		pull[0] = kickAt - 100;
		break;
	case BOTSOAK_KICK_PTK:
		pull[0] = kickAt - 200;
		throwAt = kickAt - 100;
		break;
	case BOTSOAK_KICK_PPK:
		pull[0] = kickAt - 200;
		pull[1] = kickAt - 100;
		break;
	case BOTSOAK_KICK_SABER:
		kick[0] = -1;
		swingAt = kickAt;
		break;
	case BOTSOAK_KICK_SABER_KICK:
		swingAt = kickAt - 200;
		break;
	}
	for (i = 0; i < 2; i++)
	{
		if (BotSoak_InWindow(elapsed, pull[i], BOTSOAK_PULL_MS))
			out->pull = 1;
		if (BotSoak_InWindow(elapsed, kick[i], BOTSOAK_KICK_WINDOW_MS))
		{	/* a front flipkick needs forward held and no strafe */
			out->forward = 127;
			out->right = 0;
			out->kicking = 1;
		}
	}
	out->throwSaber = BotSoak_InWindow(elapsed, throwAt, 100);
	out->swing = BotSoak_InWindow(elapsed, swingAt, mod == BOTSOAK_KICK_SABER ? BOTSOAK_KICK_WINDOW_MS : 100);
}

/* Force powers a response mod needs. */
static inline int BotSoak_ResponseCaps(int mod)
{
	switch (mod)
	{
	case BOTSOAK_KICK_PK:
	case BOTSOAK_KICK_PPK:
		return BOTSOAK_CAP_PULL;
	case BOTSOAK_KICK_PTK:
		return BOTSOAK_CAP_PULL | BOTSOAK_CAP_THROW;
	default:
		return 0;
	}
}

/*
 * Reaction chains: up to 8 steps from the plain W approach. A chain option is
 * BOTSOAK_OPTIONS + its code (length-offset + base-13 digits,
 * first step most significant) so it never collides with the dense kick options.
 */
#define BOTSOAK_CHAIN_TOKENS		13
#define BOTSOAK_LEGACY_CHAIN_TOKENS	7	/* flipkick_chain codes of the first seven steps; see BotSoak_LegacyChainCode */
#define BOTSOAK_CHAIN_MAX			8
#define BOTSOAK_CHAIN_TRIALS		BOTSOAK_RESPONSE_TRIALS	/* a chain is exhausted at this many trials */
#define BOTSOAK_CHAIN_SLOTS			65536
#define BOTSOAK_CHAIN_SHARE			0.5f	/* picks spent on the chain lab once it is open */

typedef enum {
	BOTSOAK_STEP_FLIPKICK,
	BOTSOAK_STEP_PULLKICK,
	BOTSOAK_STEP_PUSHKICK,	/* push (stun), then kick */
	BOTSOAK_STEP_PTK,		/* pull, throw the saber, kick */
	BOTSOAK_STEP_THROW,		/* saber throw */
	BOTSOAK_STEP_SWING,		/* saber attack */
	BOTSOAK_STEP_SWING_KICK,	/* saber attack, then flipkick */
	BOTSOAK_STEP_PUSH,			/* push alone: a deliberate knockdown */
	/* the follow-ups act only while the opponent is knocked down and otherwise just keep closing in */
	/* a plain forward attack would be the slow, readable stab-down, so these swing with a strafe key */
	BOTSOAK_STEP_DOWN_SWING_L,	/* forward plus left, attack */
	BOTSOAK_STEP_DOWN_SWING_R,	/* forward plus right, attack */
	BOTSOAK_STEP_DOWN_KICK,		/* flipkick onto a downed opponent */
	BOTSOAK_STEP_DOWN_THROW,		/* saber throw at a downed opponent */
	BOTSOAK_STEP_TOSSKICK		/* guided throw while advancing for a kick */
} botSoakChainStep_t;

#define BOTSOAK_TOSS_DIRECT 27
#define BOTSOAK_TOSS_DIRECT_FALLBACK 10
#define BOTSOAK_TOSS_OPTIONS 28
#define BOTSOAK_TOSS_STEP_MS 2200
#define BOTSOAK_TOSS_EXPOSED_ATTACK 1
#define BOTSOAK_TOSS_EXPOSED_DOWN 2
#define BOTSOAK_TOSS_EXPOSED_INFLIGHT 4
#define BOTSOAK_TOSS_EXPOSED_UNARMED 8

static inline float BotSoak_TossPlanarDistance(const float *self, const float *target)
{
	const float x = target[0] - self[0], y = target[1] - self[1];

	return sqrtf(x * x + y * y);
}

static inline int BotSoak_TossKickWanted(int elapsed, int launched, int moveSafe, int observedFlip)
{
	return elapsed >= 300 && launched && moveSafe && !observedFlip;
}

static inline int BotSoak_TossExposure(int attacking, int down, int inFlight, int unarmed)
{
	return (attacking ? BOTSOAK_TOSS_EXPOSED_ATTACK : 0) |
		(down ? BOTSOAK_TOSS_EXPOSED_DOWN : 0) |
		(inFlight ? BOTSOAK_TOSS_EXPOSED_INFLIGHT : 0) |
		(unarmed ? BOTSOAK_TOSS_EXPOSED_UNARMED : 0);
}

static inline int BotSoak_TossDirect(int option, int exposure)
{
	return option == BOTSOAK_TOSS_DIRECT && exposure != 0;
}

static inline int BotSoak_TossCutThrough(int direct, int bypassTime, int now, int delay)
{
	return direct || (bypassTime >= 0 && now - bypassTime >= delay);
}

static inline float BotSoak_TossClearanceDistance(int direct, float distance)
{
	return direct && distance < 256.0f ? distance : 256.0f;
}

static inline void BotSoak_TossParameters(int option, float distance, float *pitch, int *delay, float *speed)
{
	static const float raise[] = { 5.0f, 15.0f, 25.0f };
	static const int delays[] = { 0, 100, 200 };
	static const float speeds[] = { 120.0f, 240.0f, 480.0f };
	float angle;

	if (option < 0 || option >= BOTSOAK_TOSS_OPTIONS)
		option = 0;
	if (option == BOTSOAK_TOSS_DIRECT)
		option = BOTSOAK_TOSS_DIRECT_FALLBACK;
	if (distance < 32.0f)
		distance = 32.0f;
	angle = atanf(32.0f / distance) * 57.2957795f + raise[option / 9];
	*pitch = -(angle < 60.0f ? angle : 60.0f);
	*delay = delays[(option / 3) % 3];
	*speed = speeds[option % 3];
}

static inline int BotSoak_PickToss(const int *trials, float unit)
{
	int i, min = trials[0], count = 0, pick;

	for (i = 1; i < BOTSOAK_TOSS_OPTIONS; i++)
		if (trials[i] < min)
			min = trials[i];
	for (i = 0; i < BOTSOAK_TOSS_OPTIONS; i++)
		count += trials[i] == min;
	pick = (int)(unit * count);
	if (pick < 0)
		pick = 0;
	if (pick >= count)
		pick = count - 1;
	for (i = 0; i < BOTSOAK_TOSS_OPTIONS; i++)
		if (trials[i] == min && !pick--)
			return i;
	return 0;
}

static inline int BotSoak_TossBypassed(float pastTarget, float lateralDistance, float saberHeight, float targetHeadHeight)
{
	return pastTarget >= 0.0f && pastTarget <= 64.0f &&
		lateralDistance >= -24.0f && lateralDistance <= 24.0f &&
		saberHeight >= targetHeadHeight + 8.0f;
}

static inline int BotSoak_StepIsFollowup(int token)
{
	return token >= BOTSOAK_STEP_DOWN_SWING_L && token <= BOTSOAK_STEP_DOWN_THROW;
}

static inline int BotSoak_ChainPow(int length)
{
	int value = 1;

	while (length-- > 0)
		value *= BOTSOAK_CHAIN_TOKENS;
	return value;
}

static inline int BotSoak_ChainOffset(int length)
{
	int offset = 0, l;

	for (l = 1; l < length; l++)
		offset += BotSoak_ChainPow(l);
	return offset;
}

static inline int BotSoak_ChainCode(const int *tokens, int length)
{
	int value = 0, i;

	for (i = 0; i < length; i++)
		value = value * BOTSOAK_CHAIN_TOKENS + tokens[i];
	return BotSoak_ChainOffset(length) + value;
}

/* Fills tokens and returns the chain length, 0 for an invalid code. */
static inline int BotSoak_ChainTokens(int code, int *tokens)
{
	int length, value, i;

	if (code < 0)
		return 0;
	for (length = 1; length <= BOTSOAK_CHAIN_MAX; length++)
		if (code < BotSoak_ChainOffset(length + 1))
			break;
	if (length > BOTSOAK_CHAIN_MAX)
		return 0;
	value = code - BotSoak_ChainOffset(length);
	for (i = length - 1; i >= 0; i--)
	{
		tokens[i] = value % BOTSOAK_CHAIN_TOKENS;
		value /= BOTSOAK_CHAIN_TOKENS;
	}
	return length;
}

/* Force powers a step needs. */
static inline int BotSoak_StepCaps(int token)
{
	switch (token)
	{
	case BOTSOAK_STEP_PULLKICK:
		return BOTSOAK_CAP_PULL;
	case BOTSOAK_STEP_PUSHKICK:
	case BOTSOAK_STEP_PUSH:
		return BOTSOAK_CAP_PUSH;
	case BOTSOAK_STEP_PTK:
		return BOTSOAK_CAP_PULL | BOTSOAK_CAP_THROW;
	case BOTSOAK_STEP_THROW:
	case BOTSOAK_STEP_DOWN_THROW:
		return BOTSOAK_CAP_THROW;
	case BOTSOAK_STEP_TOSSKICK:
		return BOTSOAK_CAP_THROW | BOTSOAK_CAP_STEER_THROW;
	default:
		return 0;
	}
}

static inline int BotSoak_StepMs(int token)
{
	switch (token)
	{
	case BOTSOAK_STEP_THROW:
	case BOTSOAK_STEP_DOWN_THROW:
		return 300;
	case BOTSOAK_STEP_PTK:
	case BOTSOAK_STEP_SWING_KICK:
		return 500;
	case BOTSOAK_STEP_TOSSKICK:
		return BOTSOAK_TOSS_STEP_MS;
	default:
		return 400;
	}
}

static inline int BotSoak_ChainCaps(int code)
{
	int tokens[BOTSOAK_CHAIN_MAX], length = BotSoak_ChainTokens(code, tokens), caps = 0, i;

	for (i = 0; i < length; i++)
		caps |= BotSoak_StepCaps(tokens[i]);
	return caps;
}

static inline int BotSoak_ChainUsesSaber(int code)
{
	int tokens[BOTSOAK_CHAIN_MAX], length = BotSoak_ChainTokens(code, tokens), i;

	for (i = 0; i < length; i++)
		if (tokens[i] >= BOTSOAK_STEP_PTK && tokens[i] != BOTSOAK_STEP_PUSH && tokens[i] != BOTSOAK_STEP_DOWN_KICK)
			return 1;
	return 0;
}

static inline int BotSoak_ChainUsesToss(int code)
{
	int tokens[BOTSOAK_CHAIN_MAX], length = BotSoak_ChainTokens(code, tokens), i;

	for (i = 0; i < length; i++)
		if (tokens[i] == BOTSOAK_STEP_TOSSKICK)
			return 1;
	return 0;
}

/* The code of a chain saved when only the first seven steps (base 7) existed; -1 if invalid. */
static inline int BotSoak_LegacyChainCode(int code)
{
	int tokens[BOTSOAK_CHAIN_MAX], length, offset = 0, pow = BOTSOAK_LEGACY_CHAIN_TOKENS, value, i;

	if (code < 0)
		return -1;
	for (length = 1; length <= BOTSOAK_CHAIN_MAX; length++)
	{
		if (code < offset + pow)
			break;
		offset += pow;
		pow *= BOTSOAK_LEGACY_CHAIN_TOKENS;
	}
	if (length > BOTSOAK_CHAIN_MAX)
		return -1;
	value = code - offset;
	for (i = length - 1; i >= 0; i--)
	{
		tokens[i] = value % BOTSOAK_LEGACY_CHAIN_TOKENS;
		value /= BOTSOAK_LEGACY_CHAIN_TOKENS;
	}
	return BotSoak_ChainCode(tokens, length);
}

/* Long enough for the whole chain to play out, at least the usual trial. */
static inline int BotSoak_ChainTrialMs(int code)
{
	int tokens[BOTSOAK_CHAIN_MAX], length = BotSoak_ChainTokens(code, tokens);
	int ms = BOTSOAK_PRE_MS + BOTSOAK_TRIAL_SETTLE_MS, i;

	for (i = 0; i < length; i++)
		ms += BotSoak_StepMs(tokens[i]);
	return ms > BOTSOAK_TRIAL_MS ? ms : BOTSOAK_TRIAL_MS;
}

static inline int BotSoak_AdaptiveElapsed(int option, int opponentOption, int controlled, int elapsed)
{
	const int ownMs = option >= BOTSOAK_OPTIONS ?
		BotSoak_ChainTrialMs(option - BOTSOAK_OPTIONS) : BOTSOAK_TRIAL_MS;
	const int opponentMs = opponentOption >= BOTSOAK_OPTIONS ?
		BotSoak_ChainTrialMs(opponentOption - BOTSOAK_OPTIONS) : BOTSOAK_TRIAL_MS;

	if (!controlled && elapsed >= 0 && opponentMs > ownMs)
		return elapsed % ownMs;
	return elapsed;
}

static inline int BotSoak_ChainStepAt(int code, int elapsed, int *token)
{
	int tokens[BOTSOAK_CHAIN_MAX], length = BotSoak_ChainTokens(code, tokens), i;
	int at = BOTSOAK_PRE_MS;

	for (i = 0; i < length; i++)
	{
		const int end = at + BotSoak_StepMs(tokens[i]);

		if (elapsed >= at && elapsed < end)
		{
			*token = tokens[i];
			return i;
		}
		at = end;
	}
	return -1;
}

static inline int BotSoak_ChainStepStart(int code, int step)
{
	int tokens[BOTSOAK_CHAIN_MAX], length = BotSoak_ChainTokens(code, tokens), i;
	int at = BOTSOAK_PRE_MS;

	if (step < 0 || step >= length)
		return -1;
	for (i = 0; i < step; i++)
		at += BotSoak_StepMs(tokens[i]);
	return at;
}

#define BOTSOAK_CHAIN_SWING_WAIT_MS 1200
#define BOTSOAK_PLACEMENT_ROUTE 1
#define BOTSOAK_PLACEMENT_THROW 2
#define BOTSOAK_PLACEMENT_ARENA 3

typedef struct {
	int targetSlot, elapsed, damage, mod;
} botSoakFirstHit_t;

static inline void BotSoak_FirstHitRecord(botSoakFirstHit_t *hit, int targetSlot, int elapsed, int damage, int mod)
{
	if (hit->targetSlot >= 0 || targetSlot < 0 || targetSlot > 1 || damage <= 0)
		return;
	hit->targetSlot = targetSlot;
	hit->elapsed = elapsed;
	hit->damage = damage;
	hit->mod = mod;
}

typedef struct {
	int elapsed, lastTime, waitingStep, handledStep, waitStart, observedAtStart;
	int requested, completed, timedOut;
} botSoakChainClock_t;

static inline int BotSoak_ChainClockTick(botSoakChainClock_t *clock, int code, int now,
	int observed, int targetDown)
{
	int dt = now - clock->lastTime, token = -1, step;

	if (dt < 0)
		dt = 0;
	else if (dt > 250)
		dt = 250;
	clock->lastTime = now;
	clock->timedOut = 0;
	if (clock->waitingStep < 0)
		clock->elapsed += dt;
	step = BotSoak_ChainStepAt(code, clock->elapsed, &token);
	if (step >= 0 && step != clock->handledStep && clock->waitingStep < 0 &&
		(token == BOTSOAK_STEP_SWING || token == BOTSOAK_STEP_SWING_KICK ||
		((token == BOTSOAK_STEP_DOWN_SWING_L || token == BOTSOAK_STEP_DOWN_SWING_R) && targetDown)))
	{
		clock->waitingStep = step;
		clock->elapsed = BotSoak_ChainStepStart(code, step);
		clock->waitStart = now;
		clock->observedAtStart = observed;
		clock->requested = 0;
	}
	if (clock->waitingStep >= 0 &&
		((clock->requested && observed > clock->observedAtStart) ||
		now - clock->waitStart >= BOTSOAK_CHAIN_SWING_WAIT_MS))
	{
		const int start = BotSoak_ChainStepStart(code, clock->waitingStep);

		clock->timedOut = !(clock->requested && observed > clock->observedAtStart);
		clock->handledStep = clock->waitingStep;
		clock->elapsed = start + (token == BOTSOAK_STEP_SWING_KICK ? 200 : BotSoak_StepMs(token));
		clock->waitingStep = -1;
	}
	if (clock->elapsed >= BotSoak_ChainTrialMs(code))
		clock->completed = 1;
	return clock->elapsed;
}

#define BOTSOAK_STEP_ACTION_SWING 1
#define BOTSOAK_STEP_ACTION_KICK 2
#define BOTSOAK_STEP_ACTION_THROW 4
#define BOTSOAK_STEP_ACTION_FORCE 8
#define BOTSOAK_STEP_BLOCK_SELF_DOWN 1
#define BOTSOAK_STEP_BLOCK_TARGET_UP 2
#define BOTSOAK_STEP_BLOCK_MOVEMENT 4
#define BOTSOAK_STEP_BLOCK_SWING_TIMEOUT 8

static inline int BotSoak_SettleCooldown(int failures)
{
	return failures >= 3 ? 10000 : 0;
}

/* The scripted input of a chain; times are in ms from the trial start. */
static inline void BotSoak_ChainInput(int code, int elapsed, botSoakInput_t *out)
{
	int tokens[BOTSOAK_CHAIN_MAX], length = BotSoak_ChainTokens(code, tokens);
	int at = BOTSOAK_PRE_MS, kickAt, i;

	out->forward = 127;
	out->right = 0;
	for (i = 0; i < length; i++)
	{
		kickAt = -1;
		switch (tokens[i])
		{
		case BOTSOAK_STEP_FLIPKICK:
			kickAt = at + 100;
			break;
		case BOTSOAK_STEP_PULLKICK:
			if (BotSoak_InWindow(elapsed, at, BOTSOAK_PULL_MS))
				out->pull = 1;
			kickAt = at + 100;
			break;
		case BOTSOAK_STEP_PUSHKICK:
			if (BotSoak_InWindow(elapsed, at, BOTSOAK_PULL_MS))
				out->push = 1;
			kickAt = at + 100;
			break;
		case BOTSOAK_STEP_PTK:
			if (BotSoak_InWindow(elapsed, at, BOTSOAK_PULL_MS))
				out->pull = 1;
			if (BotSoak_InWindow(elapsed, at + 100, 100))
				out->throwSaber = 1;
			kickAt = at + 200;
			break;
		case BOTSOAK_STEP_THROW:
			if (BotSoak_InWindow(elapsed, at, 100))
				out->throwSaber = 1;
			break;
		case BOTSOAK_STEP_SWING:
			if (BotSoak_InWindow(elapsed, at, BOTSOAK_KICK_WINDOW_MS))
				out->swing = 1;
			break;
		case BOTSOAK_STEP_SWING_KICK:
			if (BotSoak_InWindow(elapsed, at, 100))
				out->swing = 1;
			kickAt = at + 200;
			break;
		case BOTSOAK_STEP_PUSH:
			if (BotSoak_InWindow(elapsed, at, BOTSOAK_PULL_MS))
				out->push = 1;
			break;
		case BOTSOAK_STEP_DOWN_SWING_L:
		case BOTSOAK_STEP_DOWN_SWING_R:
			if (out->enemyDown && BotSoak_InWindow(elapsed, at, BOTSOAK_KICK_WINDOW_MS))
			{
				out->swing = 1;
				out->right = tokens[i] == BOTSOAK_STEP_DOWN_SWING_L ? -127 : 127;
			}
			break;
		case BOTSOAK_STEP_DOWN_KICK:
			if (out->enemyDown)
				kickAt = at + 100;
			break;
		case BOTSOAK_STEP_DOWN_THROW:
			if (out->enemyDown && BotSoak_InWindow(elapsed, at, 100))
				out->throwSaber = 1;
			break;
		case BOTSOAK_STEP_TOSSKICK:
			if (BotSoak_InWindow(elapsed, at, BOTSOAK_TOSS_STEP_MS))
			{
				out->toss = 1;
				out->tossMs = elapsed - at;
				out->throwSaber = 1;
				kickAt = at + 300;
			}
			break;
		}
		if (BotSoak_InWindow(elapsed, kickAt, BOTSOAK_KICK_WINDOW_MS))
			out->kicking = 1;
		at += BotSoak_StepMs(tokens[i]);
	}
}

typedef struct {
	int used;
	int bin;
	int code;
	botSoakStat_t stat;
} botSoakChain_t;

/* Open-addressing lookup; NULL when absent (and not created) or the table is too crowded. */
static inline botSoakChain_t *BotSoak_ChainFind(botSoakChain_t *table, int bin, int code, int create)
{
	unsigned int slot = ((unsigned int)code * 2654435761u + (unsigned int)bin * 40503u) &
		(BOTSOAK_CHAIN_SLOTS - 1);
	int probe;

	for (probe = 0; probe < 64; probe++, slot = (slot + 1) & (BOTSOAK_CHAIN_SLOTS - 1))
	{
		botSoakChain_t *entry = &table[slot];

		if (!entry->used)
		{
			if (!create)
				return NULL;
			entry->used = 1;
			entry->bin = bin;
			entry->code = code;
			return entry;
		}
		if (entry->bin == bin && entry->code == code)
			return entry;
	}
	return NULL;
}

/* A chain worth building on: exhausted, and it did damage without losing the exchange. */
static inline int BotSoak_ChainViable(const botSoakStat_t *stat)
{
	return stat->n >= BOTSOAK_CHAIN_TRIALS && stat->dealt > 0 && stat->dealt >= stat->taken;
}

/*
 * Counts (want < 0) or returns the want'th chain to test next. Stage 0 finishes chains that have
 * fewer than BOTSOAK_CHAIN_TRIALS trials. Stage 1 starts new ones: every single step, then each
 * viable chain extended by one more step, so longer chains only follow exhausted shorter ones.
 */
static inline int BotSoak_ChainWalk(botSoakChain_t *table, int bin, int caps, int stage, int want)
{
	int total = 0, i, t;

	if (stage == 0)
	{
		for (i = 0; i < BOTSOAK_CHAIN_SLOTS; i++)
		{
			const botSoakChain_t *entry = &table[i];

			if (entry->used && entry->bin == bin && entry->stat.n < BOTSOAK_CHAIN_TRIALS &&
				!(BotSoak_ChainCaps(entry->code) & ~caps) && total++ == want)
				return entry->code;
		}
		return want < 0 ? total : -1;
	}
	/* a follow-up does nothing until something has knocked the opponent down, so it never opens a chain */
	for (t = 0; t < BOTSOAK_CHAIN_TOKENS; t++)
		if (!BotSoak_StepIsFollowup(t) && !(BotSoak_StepCaps(t) & ~caps) &&
			!BotSoak_ChainFind(table, bin, t, 0) && total++ == want)
			return t;
	for (i = 0; i < BOTSOAK_CHAIN_SLOTS; i++)
	{
		const botSoakChain_t *entry = &table[i];
		int tokens[BOTSOAK_CHAIN_MAX], length;

		if (!entry->used || entry->bin != bin || !BotSoak_ChainViable(&entry->stat))
			continue;
		length = BotSoak_ChainTokens(entry->code, tokens);
		if (length < 1 || length >= BOTSOAK_CHAIN_MAX)
			continue;
		for (t = 0; t < BOTSOAK_CHAIN_TOKENS; t++)
		{
			int code;

			if (BotSoak_StepCaps(t) & ~caps)
				continue;
			tokens[length] = t;
			code = BotSoak_ChainCode(tokens, length + 1);
			if (!BotSoak_ChainFind(table, bin, code, 0) && total++ == want)
				return code;
		}
	}
	return want < 0 ? total : -1;
}

/*
 * The next chain to test, or -1 while the plain W kick has fewer than BOTSOAK_RESPONSE_TRIALS
 * trials or nothing is left to try. unit is in [0, 1].
 */
static inline int BotSoak_PickChain(botSoakChain_t *table, const botSoakStat_t *kickStats, int bin,
	int caps, float unit)
{
	int stage, count, want;

	if (kickStats[0].n < BOTSOAK_RESPONSE_TRIALS)
		return -1;
	for (stage = 0; stage < 2; stage++)
	{
		count = BotSoak_ChainWalk(table, bin, caps, stage, -1);
		if (count > 0)
		{
			want = (int)(unit * count);
			return BotSoak_ChainWalk(table, bin, caps, stage, want >= count ? count - 1 : want);
		}
	}
	return -1;
}

static inline void BotSoak_OptionInput(int option, int elapsed, botSoakInput_t *out)
{
	const int approach = BotSoak_OptionApproach(option);
	const int delay = BotSoak_OptionKickDelay(option);
	const int mod = BotSoak_OptionMod(option);
	const int late = elapsed >= BotSoak_OptionSwitchMs(option);
	const int kickAt = BOTSOAK_PRE_MS + delay;

	if (option >= BOTSOAK_OPTIONS)
	{
		out->kicking = out->pull = out->push = out->throwSaber = out->swing = out->jump = out->toss = 0;
		out->tossMs = 0;
		BotSoak_ChainInput(option - BOTSOAK_OPTIONS, elapsed, out);
		return;
	}
	out->right = BotSoak_OptionLateral(option) * 127;
	out->kicking = out->pull = out->push = out->throwSaber = out->swing = out->jump = out->toss = 0;
	out->tossMs = 0;
	if (mod == BOTSOAK_KICK_STRAFE_REVERSE && elapsed >= BOTSOAK_PRE_MS)
		out->right = -out->right;
	switch (approach)
	{
	case BOTSOAK_APPROACH_W:
		out->forward = 127;
		break;
	case BOTSOAK_APPROACH_S_THEN_W:
		out->forward = late ? 127 : -127;
		break;
	case BOTSOAK_APPROACH_W_THEN_S:
		out->forward = late ? -127 : 127;
		break;
	default:
		out->forward = 0;
		break;
	}
	if (delay < 0)
		return;
	if (mod >= BOTSOAK_KICK_PK)
	{
		BotSoak_ResponseInput(mod, kickAt, elapsed, out);
		return;
	}
	if (elapsed >= kickAt && elapsed < kickAt + BOTSOAK_KICK_WINDOW_MS)
	{	/* a front flipkick needs forward held and no strafe */
		out->forward = 127;
		out->right = 0;
		out->kicking = 1;
	}
	else if (elapsed >= kickAt - BOTSOAK_HALT_MS && elapsed < kickAt)
	{
		if (mod == BOTSOAK_KICK_HALT_BEFORE)
			out->forward = out->right = 0;
		else if (mod == BOTSOAK_KICK_REVERSE_BEFORE)
			out->forward = -127;
	}
	else if (elapsed >= kickAt + BOTSOAK_KICK_WINDOW_MS)
	{
		if (mod == BOTSOAK_KICK_RETREAT_AFTER)
			out->forward = -127;
		else if (mod == BOTSOAK_KICK_HALT_AFTER)
			out->forward = out->right = 0;
	}
}

#define BOTSOAK_BASELINE_TRIALS		10	/* per baseline kick before the next stage */
#define BOTSOAK_UCB_EXPLORE			0.2f	/* small, so results outweigh novelty */

/* UCB1 over win=1, draw=drawValue, loss=0. Untried options go first, chosen by unit.
eligible may be NULL. */
static inline int BotSoak_PickEligible(const botSoakStat_t *stats, int count,
	const unsigned char *eligible, float drawValue, float unit)
{
	int i, untried = 0, total = 0, best = 0;
	float bestScore = -1.0f;

	for (i = 0; i < count; i++)
	{
		if (eligible && !eligible[i])
			continue;
		if (!stats[i].n)
			untried++;
		total += stats[i].n;
	}
	if (untried)
	{
		int skip = (int)(unit * untried);

		if (skip >= untried)
			skip = untried - 1;
		for (i = 0; i < count; i++)
			if ((!eligible || eligible[i]) && !stats[i].n && !skip--)
				return i;
	}
	for (i = 0; i < count; i++)
	{
		if (eligible && !eligible[i])
			continue;
		{
		const float n = (float)stats[i].n;
		const float mean = (stats[i].wins + drawValue * (stats[i].n - stats[i].wins - stats[i].losses)) / n;
		const float score = mean + BOTSOAK_UCB_EXPLORE * sqrtf(logf((float)total) / n);

		if (score > bestScore)
		{
			bestScore = score;
			best = i;
		}
		}
	}
	return best;
}

/* For attacks: only coming out ahead scores, so never making contact earns nothing. */
static inline int BotSoak_PickOption(const botSoakStat_t *stats, int count, float unit)
{
	return BotSoak_PickEligible(stats, count, NULL, 0.0f, unit);
}

/* The unit'th of the set entries, or -1 when none are set. */
static inline int BotSoak_PickSet(const unsigned char *set, int count, float unit)
{
	int i, total = 0, skip;

	for (i = 0; i < count; i++)
		total += set[i] != 0;
	skip = (int)(unit * total);
	if (skip >= total)
		skip = total - 1;
	for (i = 0; i < count; i++)
		if (set[i] && !skip--)
			return i;
	return -1;
}

/*
 * After the baselines: mostly exploit what has been tried; explore (in [0, 1])
 * below 0.2 takes an untried option, or any eligible one once all are tried.
 */
static inline int BotSoak_PickStaged(const botSoakStat_t *stats, int count,
	const unsigned char *eligible, float drawValue, float explore, float unit)
{
	unsigned char set[BOTSOAK_OPTIONS];
	int i, tried = 0, untried = 0;

	for (i = 0; i < count; i++)
	{
		set[i] = eligible[i] && !stats[i].n;
		untried += set[i];
		tried += eligible[i] && stats[i].n;
	}
	if (explore < 0.2f || !tried)
		return BotSoak_PickSet(untried ? set : eligible, count, unit);
	for (i = 0; i < count; i++)
		set[i] = eligible[i] && stats[i].n;
	return BotSoak_PickEligible(stats, count, set, drawValue, unit);
}

/* 0: straight forward kick. 1: footing changes without strafe. 2: everything else. */
static inline int BotSoak_KickStage(int option)
{
	const int approach = BotSoak_OptionApproach(option);

	if (BotSoak_OptionLateral(option) || BotSoak_OptionKickDelay(option) < 0 ||
		approach == BOTSOAK_APPROACH_STILL)
		return 2;
	return approach == BOTSOAK_APPROACH_W && !BotSoak_OptionMod(option) ? 0 : 1;
}

/*
 * Each distance first fills the direct forward kicks, then the unstrafed footing
 * changes. Only then do strafing, standing, never-kick and modified kicks open;
 * a modifier also waits for its base to have trials.
 */
static inline int BotSoak_KickUnlocked(const botSoakStat_t *stats, int option, int caps)
{
	const int mod = BotSoak_OptionMod(option);
	const int base = option % BOTSOAK_KICK_BASE;

	if (mod < BOTSOAK_KICK_PK)
		return !mod || stats[base].n >= BOTSOAK_PROVEN_TRIALS;
	/* responses open once the plain kick is exhausted, chains once their single response is */
	if ((BotSoak_ResponseCaps(mod) & ~caps) || stats[base].n < BOTSOAK_RESPONSE_TRIALS)
		return 0;
	return 1;
}

static inline int BotSoak_PickKickCaps(const botSoakStat_t *stats, int caps, float explore, float unit)
{
	unsigned char set[BOTSOAK_OPTIONS];
	int i, stage;

	for (stage = 0; stage < 2; stage++)
	{
		int pick;

		for (i = 0; i < BOTSOAK_OPTIONS; i++)
			set[i] = i < BOTSOAK_KICK_BASE && BotSoak_KickValid(i) && BotSoak_KickStage(i) == stage &&
				stats[i].n < BOTSOAK_BASELINE_TRIALS;
		pick = BotSoak_PickSet(set, BOTSOAK_OPTIONS, unit);
		if (pick >= 0)
			return pick;
	}
	for (i = 0; i < BOTSOAK_OPTIONS; i++)
		set[i] = BotSoak_KickValid(i) && BotSoak_KickUnlocked(stats, i, caps);
	return BotSoak_PickStaged(stats, BOTSOAK_OPTIONS, set, 0.0f, explore, unit);
}

static inline int BotSoak_PickKick(const botSoakStat_t *stats, float explore, float unit)
{
	return BotSoak_PickKickCaps(stats, 0, explore, unit);
}

static inline void BotSoak_Record(botSoakStat_t *stat, int dealt, int taken)
{
	stat->n++;
	if (dealt > taken)
		stat->wins++;
	else if (taken > dealt)
		stat->losses++;
	stat->dealt += dealt;
	stat->taken += taken;
}

/*
 * Knockdown recovery, tried by the bot that was knocked down. The options follow the live getup
 * logic: a jump getup, the jump with a push (the default defense), and the sideways roll that the
 * bots keep for the last-ditch escape from an incoming attack. What is learned is which recovery
 * answers each kind of follow-up best.
 */
#define BOTSOAK_RECOVERIES			4
#define BOTSOAK_RECOVERY_CTX		4
#define BOTSOAK_RECOVERY_BAD_TRIALS	40	/* a recovery this far behind is dropped while others are open */

typedef enum {
	BOTSOAK_RECOVER_JUMP,
	BOTSOAK_RECOVER_JUMP_PUSH,
	BOTSOAK_RECOVER_ROLL_LEFT,
	BOTSOAK_RECOVER_ROLL_RIGHT
} botSoakRecovery_t;

/* What the opponent's script does to a knocked-down bot. */
typedef enum {
	BOTSOAK_RCTX_NONE,		/* nothing aimed at the ground */
	BOTSOAK_RCTX_KICK,
	BOTSOAK_RCTX_THROW,
	BOTSOAK_RCTX_SWING
} botSoakRecoveryCtx_t;

static inline int BotSoak_RecoveryContext(int option)
{
	int tokens[BOTSOAK_CHAIN_MAX], length, i;

	if (option < BOTSOAK_OPTIONS)
	{
		const int mod = BotSoak_OptionMod(option);

		return mod == BOTSOAK_KICK_SABER || mod == BOTSOAK_KICK_SABER_KICK ?
			BOTSOAK_RCTX_SWING : BOTSOAK_RCTX_NONE;
	}
	length = BotSoak_ChainTokens(option - BOTSOAK_OPTIONS, tokens);
	for (i = 0; i < length; i++)
	{
		switch (tokens[i])
		{
		case BOTSOAK_STEP_DOWN_KICK:
			return BOTSOAK_RCTX_KICK;
		case BOTSOAK_STEP_DOWN_THROW:
		case BOTSOAK_STEP_THROW:
		case BOTSOAK_STEP_PTK:
		case BOTSOAK_STEP_TOSSKICK:
			return BOTSOAK_RCTX_THROW;
		case BOTSOAK_STEP_SWING:
		case BOTSOAK_STEP_SWING_KICK:
		case BOTSOAK_STEP_DOWN_SWING_L:
		case BOTSOAK_STEP_DOWN_SWING_R:
			return BOTSOAK_RCTX_SWING;
		}
	}
	return BOTSOAK_RCTX_NONE;
}

static inline int BotSoak_RecoveryCaps(int recovery)
{
	return recovery == BOTSOAK_RECOVER_JUMP_PUSH ? BOTSOAK_CAP_PUSH : 0;
}

/* Rolls are only the escape from an attack that is coming, never the default. */
static inline int BotSoak_RecoveryEligible(int recovery, int ctx, int caps)
{
	if (BotSoak_RecoveryCaps(recovery) & ~caps)
		return 0;
	return recovery < BOTSOAK_RECOVER_ROLL_LEFT || ctx != BOTSOAK_RCTX_NONE;
}

/* Out: forward, right, jump and push for one recovery option. */
static inline void BotSoak_RecoveryInput(int recovery, botSoakInput_t *out)
{
	out->forward = out->right = out->jump = out->push = 0;
	switch (recovery)
	{
	case BOTSOAK_RECOVER_JUMP:
		out->jump = 1;
		break;
	case BOTSOAK_RECOVER_JUMP_PUSH:
		out->jump = out->push = 1;
		break;
	case BOTSOAK_RECOVER_ROLL_LEFT:
		out->right = -127;
		break;
	case BOTSOAK_RECOVER_ROLL_RIGHT:
		out->right = 127;
		break;
	}
}

static inline int BotSoak_RecoveryBad(const botSoakStat_t *stat)
{
	return stat->n >= BOTSOAK_RECOVERY_BAD_TRIALS && stat->losses > stat->wins && stat->taken > stat->dealt;
}

/* Untried recoveries go first, then UCB; ones that keep losing stay out while others remain. */
static inline int BotSoak_PickRecovery(const botSoakStat_t *stats, int ctx, int caps, float unit)
{
	unsigned char eligible[BOTSOAK_RECOVERIES], good[BOTSOAK_RECOVERIES];
	int i, open = 0;

	for (i = 0; i < BOTSOAK_RECOVERIES; i++)
	{
		eligible[i] = (unsigned char)BotSoak_RecoveryEligible(i, ctx, caps);
		good[i] = eligible[i] && !BotSoak_RecoveryBad(&stats[i]);
		open += good[i];
	}
	return BotSoak_PickEligible(stats, BOTSOAK_RECOVERIES, open ? good : eligible, 0.5f, unit);
}

typedef enum {
	BOTSOAK_THROW_HOLD,		/* hold one line */
	BOTSOAK_THROW_FLIP,		/* 180 back and forth on the line */
	BOTSOAK_THROW_SWEEP,	/* either side of the line */
	BOTSOAK_THROW_TRIANGLE,	/* cycle three far points */
	BOTSOAK_THROW_CIRCLE
} botSoakThrowPattern_t;

typedef struct {
	int pattern;
	int holdMs;
	float offset;	/* degrees off the path axis */
	float turnRate;	/* view degrees per second */
	int walk;
	float pitch;	/* negative aims up */
	int footing;	/* 0 steady, 1 halting, 2 reversing */
} botSoakThrow_t;

typedef struct {
	int n;
	float score;	/* sum of 0..1 trial scores */
	int aliveMs;
	int progress;
	int early;		/* saber came back before the trial was over */
} botSoakThrowStat_t;

static inline int BotSoak_ThrowLevelAllowed(int level, int requiredLevel)
{
	return level == requiredLevel;
}

/* Returns 0 for options that would only repeat another one. */
static inline int BotSoak_ThrowOption(int option, botSoakThrow_t *out)
{
	static const int holds[BOTSOAK_THROW_HOLDS] = { 80, 130, 250, 400 };
	static const float offsets[BOTSOAK_THROW_OFFSETS] = { 0.0f, 25.0f, 50.0f, 90.0f, 135.0f, 180.0f };
	static const float turns[BOTSOAK_THROW_TURNS] = { 360.0f, 900.0f, 3600.0f };
	static const float pitches[BOTSOAK_THROW_PITCHES] = { BOTSOAK_THROW_BASE_PITCH, -10.0f, -20.0f, -30.0f };
	const int variant = option / BOTSOAK_THROW_BASE;
	const int base = option % BOTSOAK_THROW_BASE;
	int gait, turn, offset, hold, pattern;

	option = base;
	gait = option % BOTSOAK_THROW_GAITS;
	turn = (option /= BOTSOAK_THROW_GAITS) % BOTSOAK_THROW_TURNS;
	offset = (option /= BOTSOAK_THROW_TURNS) % BOTSOAK_THROW_OFFSETS;
	hold = (option /= BOTSOAK_THROW_OFFSETS) % BOTSOAK_THROW_HOLDS;
	pattern = option / BOTSOAK_THROW_HOLDS;
	out->pitch = pitches[variant % BOTSOAK_THROW_PITCHES];
	out->footing = variant / BOTSOAK_THROW_PITCHES;
	out->pattern = pattern;
	out->holdMs = holds[hold];
	out->offset = offsets[offset];
	out->turnRate = turns[turn];
	out->walk = gait;
	if (gait)	/* bots always run in combat */
		return 0;
	switch (pattern)
	{
	case BOTSOAK_THROW_HOLD:
		return hold == 0;
	case BOTSOAK_THROW_SWEEP:	/* at 90 it is a flip, at 180 a hold */
		return out->offset != 0.0f && out->offset != 90.0f && out->offset != 180.0f;
	case BOTSOAK_THROW_TRIANGLE:
		return offset == 0;
	case BOTSOAK_THROW_CIRCLE:
		return hold == 0 && offset == 0;
	default:	/* a flip from 180 is the flip from 0 out of phase */
		return out->offset != 180.0f;
	}
}

static inline float BotSoak_ThrowAimYaw(const botSoakThrow_t *t, int elapsed, float axisYaw,
	const float farYaw[3])
{
	const int step = elapsed / t->holdMs;

	switch (t->pattern)
	{
	case BOTSOAK_THROW_FLIP:
		return axisYaw + t->offset + ((step & 1) ? 180.0f : 0.0f);
	case BOTSOAK_THROW_SWEEP:
		return axisYaw + ((step & 1) ? -t->offset : t->offset);
	case BOTSOAK_THROW_TRIANGLE:
		return farYaw[step % 3];
	case BOTSOAK_THROW_CIRCLE:
		return axisYaw + t->turnRate * elapsed * 0.001f;
	default:
		return axisYaw + t->offset;
	}
}

static inline int BotSoak_CornerMargin(int option)
{
	static const int margins[BOTSOAK_CORNER_OPTIONS] = { 150, 350, 600, 900 };

	return option >= 0 && option < BOTSOAK_CORNER_OPTIONS ? margins[option] : margins[1];
}

/* The blade flies (500 u/s) about twice as fast as the body runs, so it can be home at the
corner if it turns back once twice the body's distance fits its own plus the margin. */
static inline int BotSoak_CornerRecall(float cornerDist, float saberDist, int marginMs)
{
	return cornerDist * 2.0f <= saberDist + 0.5f * marginMs;
}

/* Untried timings first, then the most reliable one with a little exploring. */
static inline int BotSoak_PickCorner(const int *n, const int *ok, float unit)
{
	int i, best = 0;

	for (i = 0; i < BOTSOAK_CORNER_OPTIONS; i++)
		if (!n[i])
			return i;
	if (unit < 0.1f)
		return (int)(unit * 10.0f * BOTSOAK_CORNER_OPTIONS) % BOTSOAK_CORNER_OPTIONS;
	for (i = 1; i < BOTSOAK_CORNER_OPTIONS; i++)
		if ((float)(ok[i] + 1) / (n[i] + 2) > (float)(ok[best] + 1) / (n[best] + 2))
			best = i;
	return best;
}

/* Direction along the path: 1 run on, 0 halt, -1 back off. */
static inline int BotSoak_ThrowStep(const botSoakThrow_t *t, int elapsed)
{
	if (!t->footing || elapsed % BOTSOAK_PULSE_PERIOD_MS < BOTSOAK_PULSE_PERIOD_MS - BOTSOAK_PULSE_MS)
		return 1;
	return t->footing == 1 ? 0 : -1;
}

/* Shortest way from current toward target, by at most step degrees. */
static inline float BotSoak_TurnToward(float current, float target, float step)
{
	float delta = fmodf(target - current, 360.0f);

	if (delta > 180.0f)
		delta -= 360.0f;
	else if (delta < -180.0f)
		delta += 360.0f;
	if (delta > step)
		delta = step;
	else if (delta < -step)
		delta = -step;
	return current + delta;
}

/* Movement keys that carry the body along goalYaw while the view faces viewYaw. The larger
key is always speed, as pmove scales velocity by it and diagonals would otherwise jog. */
static inline void BotSoak_GoalMove(float goalYaw, float viewYaw, int speed, int *forward, int *right)
{
	const float diff = (goalYaw - viewYaw) * (3.14159265f / 180.0f);

	const float c = cosf(diff), s = -sinf(diff);
	const float scale = speed / (fabsf(c) > fabsf(s) ? fabsf(c) : fabsf(s));

	*forward = (int)floorf(c * scale + 0.5f);
	*right = (int)floorf(s * scale + 0.5f);
}

static inline int BotSoak_WidthBin(float width)
{
	if (width < 192.0f)
		return 0;
	return width < 448.0f ? 1 : 2;
}

/* Mostly saber survival, then how quickly the body still moved along the path. */
static inline float BotSoak_ThrowScore(int aliveMs, int completed, float progress)
{
	float alive = completed ? 1.0f : (float)aliveMs / BOTSOAK_THROW_TARGET_MS;
	float travel = aliveMs > 0 ? progress / (aliveMs * 0.25f) : 0.0f;

	if (alive > 1.0f)
		alive = 1.0f;
	if (travel > 1.0f)
		travel = 1.0f;
	else if (travel < 0.0f)
		travel = 0.0f;
	return 0.75f * alive + 0.25f * travel;
}

static inline int BotSoak_ThrowProven(const botSoakThrowStat_t *stat)
{
	return stat->n >= BOTSOAK_PROVEN_TRIALS && stat->score >= BOTSOAK_PROVEN_SCORE * stat->n;
}

/* Raised pitch and pulsed footing are only tried once the level, steady route works;
each pitch step needs the one below it proven. */
static inline int BotSoak_ThrowEligible(const botSoakThrowStat_t *stats, int option)
{
	botSoakThrow_t t;
	const int pitch = (option / BOTSOAK_THROW_BASE) % BOTSOAK_THROW_PITCHES;

	if (!BotSoak_ThrowOption(option, &t))
		return 0;
	if (pitch && !BotSoak_ThrowProven(&stats[option - BOTSOAK_THROW_BASE]))
		return 0;
	return !t.footing || BotSoak_ThrowProven(&stats[option % BOTSOAK_THROW_BASE]);
}

/* UCB1 over the trial scores; untried options first, chosen by unit. */
static inline int BotSoak_PickThrow(const botSoakThrowStat_t *stats, float unit)
{
	int i, untried = 0, total = 0, best = 0;
	float bestScore = -1.0f;

	for (i = 0; i < BOTSOAK_THROW_OPTIONS; i++)
	{
		if (!BotSoak_ThrowEligible(stats, i))
			continue;
		if (!stats[i].n)
			untried++;
		total += stats[i].n;
	}
	if (untried)
	{
		int skip = (int)(unit * untried);

		if (skip >= untried)
			skip = untried - 1;
		for (i = 0; i < BOTSOAK_THROW_OPTIONS; i++)
			if (!stats[i].n && BotSoak_ThrowEligible(stats, i) && !skip--)
				return i;
	}
	for (i = 0; i < BOTSOAK_THROW_OPTIONS; i++)
	{
		float score;

		if (!BotSoak_ThrowEligible(stats, i))
			continue;
		score = stats[i].score / stats[i].n + 0.25f * sqrtf(logf((float)total) / stats[i].n);
		if (score > bestScore)
		{
			bestScore = score;
			best = i;
		}
	}
	return best;
}

/* Entry point for a near-start trial: behind, left or right of the recorded start. */
static inline void BotSoak_EntryOffset(int option, float headingYaw, float *x, float *y)
{
	static const float dist[4] = { 48.0f, 96.0f, 160.0f, 224.0f };
	static const float turn[3] = { 180.0f, 90.0f, -90.0f };
	float yaw, d;
	int base = option;

	*x = *y = 0.0f;
	if (option <= 0 || option >= BOTSOAK_ENTRY_OFFSETS)
		return;
	yaw = 0.0f;
	if (option >= BOTSOAK_ENTRY_BASE_OFFSETS)
	{
		/* neighbours of a working entry: nearer and turned one way, or farther and turned the other */
		base = (option - BOTSOAK_ENTRY_BASE_OFFSETS) / 2 + 1;
		d = dist[(base - 1) / 3];
		if ((option - BOTSOAK_ENTRY_BASE_OFFSETS) & 1)
		{
			d *= 1.35f;
			yaw = -20.0f;
		}
		else
		{
			d *= 0.65f;
			yaw = 20.0f;
		}
	}
	else
		d = dist[(option - 1) / 3];
	yaw = (headingYaw + turn[(base - 1) % 3] + yaw) * (3.14159265f / 180.0f);
	*x = cosf(yaw) * d;
	*y = sinf(yaw) * d;
}

/*
 * Which entry to try next on a route. The exact start and the first-ring offsets are tried
 * first; a neighbour of an offset opens once that offset has worked, so the search spreads
 * from entries that succeed. Then the best rate wins, with some picks spent trying others.
 * blocked entries (unsafe spots) are never chosen.
 */
static inline int BotSoak_PickEntry(const int *n, const int *ok, const unsigned char *blocked,
	float unit, float explore, float unitExplore)
{
	unsigned char set[BOTSOAK_ENTRY_OFFSETS];
	int i, best = -1, count = 0;
	float bestRate = -1.0f;

	for (i = 0; i < BOTSOAK_ENTRY_OFFSETS; i++)
	{
		set[i] = !blocked[i] && (i < BOTSOAK_ENTRY_BASE_OFFSETS ||
			ok[(i - BOTSOAK_ENTRY_BASE_OFFSETS) / 2 + 1] > 0);
		count += set[i];
	}
	if (!count)
		return 0;
	for (i = 0; i < BOTSOAK_ENTRY_OFFSETS; i++)
		if (set[i] && n[i] < BOTSOAK_ENTRY_TRIALS)
		{
			unsigned char fresh[BOTSOAK_ENTRY_OFFSETS];
			int j;

			for (j = 0; j < BOTSOAK_ENTRY_OFFSETS; j++)
				fresh[j] = set[j] && n[j] < BOTSOAK_ENTRY_TRIALS;
			/* the exact start is the baseline, so it always goes first */
			if (set[0] && n[0] < BOTSOAK_ENTRY_TRIALS)
				return 0;
			return BotSoak_PickSet(fresh, BOTSOAK_ENTRY_OFFSETS, unit);
		}
	if (unitExplore < explore)
		return BotSoak_PickSet(set, BOTSOAK_ENTRY_OFFSETS, unit);
	for (i = 0; i < BOTSOAK_ENTRY_OFFSETS; i++)
	{
		float rate;

		if (!set[i])
			continue;
		rate = (float)ok[i] / (float)n[i];
		if (rate > bestRate)
		{
			bestRate = rate;
			best = i;
		}
	}
	return best < 0 ? 0 : best;
}

static inline int BotSoak_Cell(float value)
{
	return (int)floorf(value / BOTSOAK_LOS_CELL);
}

/* Which of eight compass directions someone left by. */
static inline int BotSoak_Octant(float yaw)
{
	int octant = (int)floorf((yaw + 22.5f) / 45.0f) % 8;

	return octant < 0 ? octant + 8 : octant;
}

typedef enum {
	BOTSOAK_SABER_COUNTER,
	BOTSOAK_SABER_BACK,
	BOTSOAK_SABER_SIDE,
	BOTSOAK_SABER_BACK_COUNTER,
	BOTSOAK_SABER_SIDE_COUNTER,
	BOTSOAK_SABER_RESPONSES
} botSoakResponse_t;

typedef struct {
	int response;
	int delayMs;
	int swing;
} botSoakSaber_t;

typedef struct {
	int forward;
	int right;
	int attack;
} botSoakSaberInput_t;

/* Dense: plain evades have no counter swing, so they take one slot per delay. */
static inline void BotSoak_SaberOption(int option, botSoakSaber_t *out)
{
	static const int delays[BOTSOAK_SABER_DELAYS] = { 0, 100, 200, 350 };
	int response;

	if (option >= BOTSOAK_SABER_OPTIONS && option < BOTSOAK_SABER_OPTIONS + BOTSOAK_SABER_SWINGS)
	{
		out->response = BOTSOAK_SABER_COUNTER;
		out->delayMs = 50;
		out->swing = option - BOTSOAK_SABER_OPTIONS;
		return;
	}
	for (response = 0; response < BOTSOAK_SABER_RESPONSES; response++)
	{
		const int swings = response == BOTSOAK_SABER_BACK || response == BOTSOAK_SABER_SIDE ?
			1 : BOTSOAK_SABER_SWINGS;

		if (option < swings * BOTSOAK_SABER_DELAYS)
		{
			out->response = response;
			out->delayMs = delays[option / swings];
			out->swing = option % swings;
			return;
		}
		option -= swings * BOTSOAK_SABER_DELAYS;
	}
	out->response = BOTSOAK_SABER_COUNTER;
	out->delayMs = out->swing = 0;
}

/* Right, left, forward-right, forward-left: never a vertical and never a jump attack. */
static inline void BotSoak_SwingKeys(int swing, botSoakSaberInput_t *out)
{
	out->right = (swing & 1) ? -127 : 127;
	out->forward = (swing & 2) ? 127 : 0;
}

#define BOTSOAK_SABER_BASELINE		12	/* plain trials per context before evades or retreats */

/*
 * Replies start with plain counters. Dodging a swing is a real result for the
 * defender, so no contact still counts as a draw here.
 */
static inline int BotSoak_PickReply(const botSoakStat_t *stats, float explore, float unit)
{
	unsigned char counter[BOTSOAK_SABER_OPTIONS], all[BOTSOAK_SABER_OPTIONS];
	botSoakSaber_t s;
	int i, trials = 0;

	for (i = 0; i < BOTSOAK_SABER_OPTIONS; i++)
	{
		BotSoak_SaberOption(i, &s);
		counter[i] = s.response == BOTSOAK_SABER_COUNTER;
		all[i] = 1;
		if (counter[i])
			trials += stats[i].n;
	}
	return BotSoak_PickStaged(stats, BOTSOAK_SABER_OPTIONS,
		trials < BOTSOAK_SABER_BASELINE ? counter : all, 0.5f, explore, unit);
}

/* Controlled trials compare delays against an unchanged forward opponent. */
static inline int BotSoak_ControlledKick(int delay)
{
	return delay * BOTSOAK_LATERALS;
}

static inline int BotSoak_ControlledReply(int delay, int swing)
{
	return delay == BOTSOAK_SABER_DELAYS ? BOTSOAK_SABER_OPTIONS + swing :
		delay * BOTSOAK_SABER_SWINGS + swing;
}

static inline int BotSoak_MatchQueueCanStart(int queued, int capacity, int maxPairs)
{
	return queued < capacity - maxPairs;
}

/*
 * The attacker varies five factors, learned one marginal at a time so combinations
 * emerge without an exhaustive grid. Level 0 of each is the plain step-in swing.
 */
typedef enum {
	BOTSOAK_ATK_FOOTING,	/* advance, retreat, halt and reversal timing */
	BOTSOAK_ATK_STRAFE,		/* approach strafe: none, toward the swing, away, reversing */
	BOTSOAK_ATK_YAW,		/* aim offset, positive leads into the swing */
	BOTSOAK_ATK_MOTION,		/* static, sweeps and wiggles of rising intensity */
	BOTSOAK_ATK_PITCH,
	BOTSOAK_ATK_FACTORS
} botSoakAttackFactor_t;

#define BOTSOAK_ATK_FOOTINGS		14
#define BOTSOAK_ATK_STRAFES			4
#define BOTSOAK_ATK_YAWS			5
#define BOTSOAK_ATK_MOTIONS			6
#define BOTSOAK_ATK_PITCHES			3
#define BOTSOAK_ATK_MAX_LEVELS		BOTSOAK_ATK_FOOTINGS
#define BOTSOAK_ATTACKS				(BOTSOAK_ATK_FOOTINGS * BOTSOAK_ATK_STRAFES * \
									BOTSOAK_ATK_YAWS * BOTSOAK_ATK_MOTIONS * BOTSOAK_ATK_PITCHES)

static inline int BotSoak_AttackLevels(int factor)
{
	static const int levels[BOTSOAK_ATK_FACTORS] = { BOTSOAK_ATK_FOOTINGS, BOTSOAK_ATK_STRAFES,
		BOTSOAK_ATK_YAWS, BOTSOAK_ATK_MOTIONS, BOTSOAK_ATK_PITCHES };

	return levels[factor];
}

/* Trials in a context before a factor is varied: footing first, then aim and wiggle.
Until the footing unlock only the forward baselines are used. */
static inline int BotSoak_AttackUnlock(int factor)
{
	static const int trials[BOTSOAK_ATK_FACTORS] = { BOTSOAK_SABER_BASELINE, 24, 24, 36, 72 };

	return trials[factor];
}

static inline void BotSoak_AttackDecode(int code, int level[BOTSOAK_ATK_FACTORS])
{
	int f;

	for (f = 0; f < BOTSOAK_ATK_FACTORS; f++)
	{
		level[f] = code % BotSoak_AttackLevels(f);
		code /= BotSoak_AttackLevels(f);
	}
}

static inline int BotSoak_AttackEncode(const int level[BOTSOAK_ATK_FACTORS])
{
	int f, code = 0;

	for (f = BOTSOAK_ATK_FACTORS - 1; f >= 0; f--)
		code = code * BotSoak_AttackLevels(f) + level[f];
	return code;
}

/* unit holds two values in [0, 1] per factor; a first value below 0.05 explores
(low per factor, so most attacks keep the best known settings). */
static inline int BotSoak_PickAttack(const botSoakStat_t *stats, const float *unit)
{
	botSoakStat_t marginal[BOTSOAK_ATK_FACTORS][BOTSOAK_ATK_MAX_LEVELS];
	int level[BOTSOAK_ATK_FACTORS], code, f, total = 0;

	for (f = 0; f < BOTSOAK_ATK_FACTORS; f++)
		for (code = 0; code < BOTSOAK_ATK_MAX_LEVELS; code++)
		{
			botSoakStat_t empty = { 0, 0, 0, 0, 0 };

			marginal[f][code] = empty;
		}
	for (code = 0; code < BOTSOAK_ATTACKS; code++)
	{
		if (!stats[code].n)
			continue;
		total += stats[code].n;
		BotSoak_AttackDecode(code, level);
		for (f = 0; f < BOTSOAK_ATK_FACTORS; f++)
		{
			marginal[f][level[f]].n += stats[code].n;
			marginal[f][level[f]].wins += stats[code].wins;
			marginal[f][level[f]].losses += stats[code].losses;
		}
	}
	for (f = 0; f < BOTSOAK_ATK_FACTORS; f++)
	{
		const int count = BotSoak_AttackLevels(f);

		if (total < BotSoak_AttackUnlock(f))
		{
			level[f] = 0;
			if (f == BOTSOAK_ATK_FOOTING)	/* the less tried baseline */
				level[f] = marginal[f][1].n < marginal[f][0].n;
		}
		else if (unit[2 * f] < 0.05f)
		{
			level[f] = (int)(unit[2 * f + 1] * count);
			if (level[f] >= count)
				level[f] = count - 1;
		}
		else
			level[f] = BotSoak_PickOption(marginal[f], count, unit[2 * f + 1]);
	}
	return BotSoak_AttackEncode(level);
}

/* Forward keys over time: f[0] until t[0], f[1] until t[1], f[2] until t[2], then f[3]. */
static inline int BotSoak_AttackForward(int footing, int elapsed)
{
	static const struct { int f[4]; int t[3]; } table[BOTSOAK_ATK_FOOTINGS] = {
		{ { 0, 127, 0, 0 }, { 300, 500, 500 } },			/* step in */
		{ { 127, 127, 127, 127 }, { 0, 0, 0 } },			/* advance throughout */
		{ { 127, -127, -127, -127 }, { 500, 0, 0 } },		/* retreat after the swing */
		{ { 127, -127, -127, -127 }, { 700, 0, 0 } },		/* ...200ms later */
		{ { 127, -127, -127, -127 }, { 900, 0, 0 } },		/* ...400ms later */
		{ { -127, 127, 127, 127 }, { 300, 0, 0 } },		/* back, then in */
		{ { -127, 127, 127, 127 }, { 200, 0, 0 } },
		{ { -127, 127, 127, 127 }, { 100, 0, 0 } },
		{ { -127, -127, -127, -127 }, { 0, 0, 0 } },		/* retreat throughout */
		{ { 127, 0, 127, 127 }, { 200, 300, 0 } },		/* halt before the swing */
		{ { 127, 0, 127, 127 }, { 600, 800, 0 } },		/* halt after it */
		{ { 127, -127, 127, 127 }, { 500, 700, 0 } },		/* reverse out and back in */
		{ { 127, -127, 127, 127 }, { 200, 300, 0 } },		/* feint */
		{ { 0, 0, 0, 0 }, { 0, 0, 0 } }					/* stand */
	};
	int i = 0;

	if (footing < 0 || footing >= BOTSOAK_ATK_FOOTINGS)
		footing = 0;
	while (i < 3 && elapsed >= table[footing].t[i])
		i++;
	return table[footing].f[i];
}

static inline void BotSoak_AttackerInput(int swing, int code, int elapsed, botSoakSaberInput_t *out)
{
	int level[BOTSOAK_ATK_FACTORS], side, after;

	BotSoak_AttackDecode(code, level);
	out->forward = out->right = out->attack = 0;
	if (elapsed >= BOTSOAK_SABER_ATTACK_MS && elapsed < BOTSOAK_SABER_ATTACK_MS + BOTSOAK_SABER_PRESS_MS)
	{	/* the swing keys decide which attack comes out */
		BotSoak_SwingKeys(swing, out);
		out->attack = 1;
		return;
	}
	out->forward = BotSoak_AttackForward(level[BOTSOAK_ATK_FOOTING], elapsed);
	side = (swing & 1) ? -127 : 127;
	after = elapsed >= BOTSOAK_SABER_ATTACK_MS;
	if (level[BOTSOAK_ATK_STRAFE] == 1 && !after)
		out->right = side;
	else if (level[BOTSOAK_ATK_STRAFE] == 2 && !after)
		out->right = -side;
	else if (level[BOTSOAK_ATK_STRAFE] == 3)
		out->right = after ? -side : side;
}

/* Degrees added to facing the opponent. */
static inline void BotSoak_AttackerAim(int swing, int code, int elapsed, float *yaw, float *pitch)
{
	static const float offsets[BOTSOAK_ATK_YAWS] = { 0.0f, 20.0f, -20.0f, 45.0f, -45.0f };
	static const float pitches[BOTSOAK_ATK_PITCHES] = { 0.0f, -12.0f, 12.0f };
	static const float amplitude[BOTSOAK_ATK_MOTIONS] = { 0.0f, 35.0f, -35.0f, 8.0f, 20.0f, 40.0f };
	static const float period[BOTSOAK_ATK_MOTIONS] = { 0.0f, 0.0f, 0.0f, 100.0f, 150.0f, 200.0f };
	int level[BOTSOAK_ATK_FACTORS];
	/* a left swing (A) mirrors the aim; positive yaw turns left */
	const float side = (swing & 1) ? -1.0f : 1.0f;
	const int since = elapsed - BOTSOAK_SABER_ATTACK_MS;
	int motion;

	BotSoak_AttackDecode(code, level);
	motion = level[BOTSOAK_ATK_MOTION];
	*yaw = offsets[level[BOTSOAK_ATK_YAW]] * side;
	*pitch = pitches[level[BOTSOAK_ATK_PITCH]];
	if (!motion || since < 0 || since >= BOTSOAK_SABER_SWING_MS)
		return;
	if (period[motion] > 0.0f)
		*yaw += amplitude[motion] * sinf(since * 6.2831853f / period[motion]);
	else
		*yaw += amplitude[motion] * side * (2.0f * since / BOTSOAK_SABER_SWING_MS - 1.0f);
}

static inline void BotSoak_DefenderInput(const botSoakSaber_t *s, int side, int elapsed,
	botSoakSaberInput_t *out)
{
	const int since = elapsed - BOTSOAK_SABER_ATTACK_MS - s->delayMs;
	const int evades = s->response != BOTSOAK_SABER_COUNTER;
	const int counters = s->response != BOTSOAK_SABER_BACK && s->response != BOTSOAK_SABER_SIDE;
	const int counterAt = evades ? BOTSOAK_SABER_EVADE_MS : 0;

	out->forward = out->right = out->attack = 0;
	if (since < 0)
		return;
	if (evades && since < BOTSOAK_SABER_EVADE_MS)
	{
		if (s->response == BOTSOAK_SABER_BACK || s->response == BOTSOAK_SABER_BACK_COUNTER)
			out->forward = -127;
		else
			out->right = side * 127;
	}
	else if (counters && since >= counterAt && since < counterAt + BOTSOAK_SABER_PRESS_MS)
	{
		BotSoak_SwingKeys(s->swing, out);
		out->attack = 1;
	}
}

static inline int BotSoak_SaberDistanceBin(float distance)
{
	if (distance < 80.0f)
		return 0;
	return distance < 120.0f ? 1 : 2;
}

static inline float BotSoak_SaberBinDistance(int bin, float unit)
{
	static const float lo[BOTSOAK_DIST_BINS] = { 48.0f, 80.0f, 120.0f };
	static const float hi[BOTSOAK_DIST_BINS] = { 79.0f, 119.0f, 180.0f };

	if (bin < 0 || bin >= BOTSOAK_DIST_BINS)
		bin = 0;
	return lo[bin] + (hi[bin] - lo[bin]) * unit;
}

/* 95% Wilson lower bound of the win rate. */
static inline float BotSoak_WilsonLower(int wins, int n)
{
	const float z = 1.96f;
	float p, denom, centre, spread;

	if (n <= 0)
		return 0.0f;
	p = (float)wins / n;
	denom = 1.0f + z * z / n;
	centre = p + z * z / (2.0f * n);
	spread = z * sqrtf((p * (1.0f - p) + z * z / (4.0f * n)) / n);
	return (centre - spread) / denom;
}

/*
 * Recorded-route hop variations. Option 0 is the recording; every other option
 * changes one factor: takeoff offset (right positive), yaw, jump timing, Force
 * Jump hold or strafe timing.
 */
#define BOTSOAK_VARIANTS			15
#define BOTSOAK_VARIANT_MIN_TRIALS	5

typedef struct
{
	int lateral, yaw, jumpDelayMs, holdMs, timingMs;
} botSoakVariant_t;

static inline void BotSoak_Variant(int option, botSoakVariant_t *variant)
{
	static const botSoakVariant_t table[BOTSOAK_VARIANTS] = {
		{ 0, 0, 0, 0, 0 },
		{ -12, 0, 0, 0, 0 }, { 12, 0, 0, 0, 0 },
		{ -36, 0, 0, 0, 0 }, { 36, 0, 0, 0, 0 },
		{ -72, 0, 0, 0, 0 }, { 72, 0, 0, 0, 0 },
		{ 0, -6, 0, 0, 0 }, { 0, 6, 0, 0, 0 },
		{ 0, 0, 50, 0, 0 }, { 0, 0, 100, 0, 0 },
		{ 0, 0, 0, -80, 0 }, { 0, 0, 0, 80, 0 },
		{ 0, 0, 0, 0, -50 }, { 0, 0, 0, 0, 50 }
	};

	*variant = table[option > 0 && option < BOTSOAK_VARIANTS ? option : 0];
}

/* Hops worth varying: off their recording, very short, or with a tight ground restart. */
static inline int BotSoak_HopSeeded(int misses, float distance, int groundMs)
{
	return misses > 0 || distance < 150.0f || (groundMs >= 51 && groundMs <= 150);
}

/* Trials try the least tried option; otherwise the best one proven better than the recording. */
static inline int BotSoak_PickVariant(const int *n, const int *ok, int trial)
{
	int option, best = 0;
	float bound;

	if (trial)
	{
		for (option = 1; option < BOTSOAK_VARIANTS; option++)
			if (n[option] < n[best])
				best = option;
		return best;
	}
	if (n[0] < BOTSOAK_VARIANT_MIN_TRIALS)
		return 0;
	bound = BotSoak_WilsonLower(ok[0], n[0]);
	for (option = 1; option < BOTSOAK_VARIANTS; option++)
	{
		if (n[option] >= BOTSOAK_VARIANT_MIN_TRIALS && BotSoak_WilsonLower(ok[option], n[option]) > bound)
		{
			best = option;
			bound = BotSoak_WilsonLower(ok[option], n[option]);
		}
	}
	return best;
}

#endif
