#ifndef Q_FAKECLIENTS_H
#define Q_FAKECLIENTS_H

static inline float BotFakeClientResponseDelayScale(float skill)
{
	static const float scales[10] = {
		1.0f, 0.80f, 0.64f, 0.50f, 0.34f,
		0.20f, 0.09f, 0.06f, 0.03f, 0.0f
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

/* Highest delay (ms) a skill may reach: 60 for levels 7-8, falling to 30 at level 9
 * and to 0 at level 10. Returns -1 below level 7 (no cap). */
static inline int BotFakeClientDelayCap(float skill)
{
	if (skill < 7.0f)
		return -1;
	if (skill >= 10.0f)
		return 0;
	if (skill <= 8.0f)
		return 60;
	if (skill <= 9.0f)
		return (int)(60.0f - (skill - 8.0f) * 30.0f);
	return (int)(30.0f - (skill - 9.0f) * 30.0f);
}

static inline int BotFakeClientCapDelay(int delay, float skill)
{
	const int cap = BotFakeClientDelayCap(skill);

	if (cap >= 0 && delay > cap)
		delay = cap;
	return delay;
}

static inline int BotFakeClientEffectiveDelay(int delay, float skill)
{
	if (delay < 0)
		delay = 0;
	if (delay > 5000)
		delay = 5000;
	delay = (int)((float)delay * BotFakeClientResponseDelayScale(skill));
	return BotFakeClientCapDelay(delay, skill);
}

/* Aim speed handicap curve: the configured 1-10 bot_aimspeed applies fully at level 1
 * and fades toward 10 as the level rises, mirroring the delay curve. 0 stays disabled. */
static inline float BotFakeClientEffectiveAimSpeed(float skill, float aimSpeed)
{
	if (aimSpeed <= 0.0f)
		return 0.0f;
	if (aimSpeed > 10.0f)
		aimSpeed = 10.0f;
	return aimSpeed + (10.0f - aimSpeed) * (1.0f - BotFakeClientResponseDelayScale(skill));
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
