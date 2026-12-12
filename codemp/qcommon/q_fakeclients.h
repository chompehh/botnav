#ifndef Q_FAKECLIENTS_H
#define Q_FAKECLIENTS_H

static inline float BotFakeClientResponseDelayScale(float skill)
{
	static const float scales[10] = {
		1.0f, 0.50f, 0.34f, 0.26f, 0.21f,
		0.16f, 0.10f, 0.06f, 0.025f, 0.0f
	};
	int lower;
	float fraction;

	if (skill <= 1.0f)
		return scales[0];
	if (skill >= 10.0f)
		return scales[9];

	lower = (int)skill - 1;
	fraction = skill - (float)(lower + 1);
	return scales[lower] + (scales[lower + 1] - scales[lower]) * fraction;
}

static inline int BotFakeClientEffectiveDelay(int delay, float skill)
{
	if (delay < 0)
		delay = 0;
	if (delay > 5000)
		delay = 5000;
	delay = (int)((float)delay * BotFakeClientResponseDelayScale(skill));
	if (skill >= 7.0f && skill < 9.0f && delay > 50)
		delay = 50;
	else if (skill >= 9.0f && skill < 10.0f && delay >= 50)
		delay = 49;
	return delay;
}

static inline int BotFakeClientPing(int enabled, int delay)
{
	if (!enabled)
		return 0;
	if (delay < 1)
		return 1;
	if (delay > 999)
		return 999;
	return delay;
}

static inline int BotFakeClientPingForSkill(int enabled, int delay, float skill)
{
	return BotFakeClientPing(enabled, BotFakeClientEffectiveDelay(delay, skill));
}

static inline int BotFakeClientSlotSelected(int limit, int eligibleIndex)
{
	return limit > 0 && eligibleIndex >= 0 && eligibleIndex < limit;
}

static inline int BotFakeClientDelayJoin(int enabled, int managedOpponent, int delay)
{
	return enabled > 0 && !managedOpponent && delay <= 0;
}

#endif
