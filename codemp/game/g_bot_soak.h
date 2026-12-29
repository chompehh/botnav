/*
Unattended soak trials (bot_soakprogram). The inline helpers are engine free so they can be
unit tested; the runner lives in g_bot_soak.c.
*/

#ifndef G_BOT_SOAK_H
#define G_BOT_SOAK_H

#include <math.h>

#define BOTSOAK_PROGRAM_ROUTE		1
#define BOTSOAK_PROGRAM_LOS			2
#define BOTSOAK_PROGRAM_THROW		4
#define BOTSOAK_PROGRAM_FLIPKICK	8
#define BOTSOAK_PROGRAM_SABER		16

#define BOTSOAK_ENTRY_OFFSETS		13	/* the exact start, then 4 distances x 3 sides */
#define BOTSOAK_LOS_CELL			128.0f

#define BOTSOAK_SABER_SWINGS		4
#define BOTSOAK_SABER_DELAYS		4
#define BOTSOAK_SABER_OPTIONS		((3 * BOTSOAK_SABER_SWINGS + 2) * BOTSOAK_SABER_DELAYS)
#define BOTSOAK_SABER_STYLES		4
#define BOTSOAK_SABER_CTX			(BOTSOAK_DIST_BINS * BOTSOAK_SABER_SWINGS * BOTSOAK_SABER_STYLES)
#define BOTSOAK_SABER_ATTACK_MS		100	/* when the attacker swings */
#define BOTSOAK_SABER_PRESS_MS		100
#define BOTSOAK_SABER_EVADE_MS		300
#define BOTSOAK_SABER_TRIAL_MS		1600

#define BOTSOAK_THROW_PATTERNS		5
#define BOTSOAK_THROW_HOLDS			4
#define BOTSOAK_THROW_OFFSETS		3
#define BOTSOAK_THROW_TURNS			3
#define BOTSOAK_THROW_GAITS			2
#define BOTSOAK_THROW_OPTIONS		(BOTSOAK_THROW_PATTERNS * BOTSOAK_THROW_HOLDS * \
									BOTSOAK_THROW_OFFSETS * BOTSOAK_THROW_TURNS * BOTSOAK_THROW_GAITS)
#define BOTSOAK_THROW_WIDTHS		3
#define BOTSOAK_THROW_TARGET_MS		4000	/* saber alive time that earns full marks */

#define BOTSOAK_DIST_BINS			3
#define BOTSOAK_APPROACHES			4
#define BOTSOAK_DELAYS				5
#define BOTSOAK_LATERALS			3
#define BOTSOAK_OPTIONS				(BOTSOAK_APPROACHES * BOTSOAK_DELAYS * BOTSOAK_LATERALS)

#define BOTSOAK_PRE_MS				200	/* approach footing before a W/S switch */
#define BOTSOAK_DELAY_STEP_MS		100
#define BOTSOAK_KICK_WINDOW_MS		300
#define BOTSOAK_TRIAL_MS			1000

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
} botSoakInput_t;

static inline int BotSoak_DistanceBin(float distance)
{
	if (distance < 100.0f)
		return 0;
	return distance < 160.0f ? 1 : 2;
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

static inline int BotSoak_OptionApproach(int option)
{
	return option / (BOTSOAK_DELAYS * BOTSOAK_LATERALS);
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

static inline void BotSoak_OptionInput(int option, int elapsed, botSoakInput_t *out)
{
	const int approach = BotSoak_OptionApproach(option);
	const int delay = BotSoak_OptionKickDelay(option);
	const int late = elapsed >= BOTSOAK_PRE_MS;

	out->right = BotSoak_OptionLateral(option) * 127;
	out->kicking = 0;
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
	if (delay >= 0 && elapsed >= BOTSOAK_PRE_MS + delay &&
		elapsed < BOTSOAK_PRE_MS + delay + BOTSOAK_KICK_WINDOW_MS)
	{	/* a front flipkick needs forward held and no strafe */
		out->forward = 127;
		out->right = 0;
		out->kicking = 1;
	}
}

/* UCB1 over win=1, draw=0.5, loss=0. Untried options go first, chosen by unit. */
static inline int BotSoak_PickOption(const botSoakStat_t *stats, int count, float unit)
{
	int i, untried = 0, total = 0, best = 0;
	float bestScore = -1.0f;

	for (i = 0; i < count; i++)
	{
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
			if (!stats[i].n && !skip--)
				return i;
	}
	for (i = 0; i < count; i++)
	{
		const float n = (float)stats[i].n;
		const float mean = (stats[i].wins + 0.5f * (stats[i].n - stats[i].wins - stats[i].losses)) / n;
		const float score = mean + 0.5f * sqrtf(logf((float)total) / n);

		if (score > bestScore)
		{
			bestScore = score;
			best = i;
		}
	}
	return best;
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
} botSoakThrow_t;

typedef struct {
	int n;
	float score;	/* sum of 0..1 trial scores */
	int aliveMs;
	int progress;
	int early;		/* saber came back before the trial was over */
} botSoakThrowStat_t;

/* Returns 0 for options that would only repeat another one. */
static inline int BotSoak_ThrowOption(int option, botSoakThrow_t *out)
{
	static const int holds[BOTSOAK_THROW_HOLDS] = { 80, 130, 250, 400 };
	static const float offsets[BOTSOAK_THROW_OFFSETS] = { 0.0f, 25.0f, 50.0f };
	static const float turns[BOTSOAK_THROW_TURNS] = { 360.0f, 900.0f, 3600.0f };
	const int gait = option % BOTSOAK_THROW_GAITS;
	const int turn = (option /= BOTSOAK_THROW_GAITS) % BOTSOAK_THROW_TURNS;
	const int offset = (option /= BOTSOAK_THROW_TURNS) % BOTSOAK_THROW_OFFSETS;
	const int hold = (option /= BOTSOAK_THROW_OFFSETS) % BOTSOAK_THROW_HOLDS;
	const int pattern = option / BOTSOAK_THROW_HOLDS;

	out->pattern = pattern;
	out->holdMs = holds[hold];
	out->offset = offsets[offset];
	out->turnRate = turns[turn];
	out->walk = gait;
	switch (pattern)
	{
	case BOTSOAK_THROW_HOLD:
		return hold == 0;
	case BOTSOAK_THROW_SWEEP:
		return offset != 0;
	case BOTSOAK_THROW_TRIANGLE:
		return offset == 0;
	case BOTSOAK_THROW_CIRCLE:
		return hold == 0 && offset == 0;
	default:
		return 1;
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

/* Movement keys that carry the body along goalYaw while the view faces viewYaw. */
static inline void BotSoak_GoalMove(float goalYaw, float viewYaw, int speed, int *forward, int *right)
{
	const float diff = (goalYaw - viewYaw) * (3.14159265f / 180.0f);

	*forward = (int)floorf(cosf(diff) * speed + 0.5f);
	*right = (int)floorf(-sinf(diff) * speed + 0.5f);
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

/* UCB1 over the trial scores; untried options first, chosen by unit. */
static inline int BotSoak_PickThrow(const botSoakThrowStat_t *stats, float unit)
{
	botSoakThrow_t t;
	int i, untried = 0, total = 0, best = 0;
	float bestScore = -1.0f;

	for (i = 0; i < BOTSOAK_THROW_OPTIONS; i++)
	{
		if (!BotSoak_ThrowOption(i, &t))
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
			if (BotSoak_ThrowOption(i, &t) && !stats[i].n && !skip--)
				return i;
	}
	for (i = 0; i < BOTSOAK_THROW_OPTIONS; i++)
	{
		float score;

		if (!BotSoak_ThrowOption(i, &t))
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

	*x = *y = 0.0f;
	if (option <= 0 || option >= BOTSOAK_ENTRY_OFFSETS)
		return;
	d = dist[(option - 1) / 3];
	yaw = (headingYaw + turn[(option - 1) % 3]) * (3.14159265f / 180.0f);
	*x = cosf(yaw) * d;
	*y = sinf(yaw) * d;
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

static inline void BotSoak_AttackerInput(int swing, int elapsed, botSoakSaberInput_t *out)
{
	out->forward = out->right = out->attack = 0;
	if (elapsed < BOTSOAK_SABER_ATTACK_MS)
		out->forward = 127;
	else if (elapsed < BOTSOAK_SABER_ATTACK_MS + BOTSOAK_SABER_PRESS_MS)
	{
		BotSoak_SwingKeys(swing, out);
		out->attack = 1;
	}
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
