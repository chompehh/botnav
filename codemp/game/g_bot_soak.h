/*
Unattended soak trials (bot_soakprogram). The inline helpers are engine free so they can be
unit tested; the runner lives in g_bot_soak.c.
*/

#ifndef G_BOT_SOAK_H
#define G_BOT_SOAK_H

#include <math.h>

#define BOTSOAK_PROGRAM_FLIPKICK	8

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

#endif
