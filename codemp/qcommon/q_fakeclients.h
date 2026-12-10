#ifndef Q_FAKECLIENTS_H
#define Q_FAKECLIENTS_H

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

static inline int BotFakeClientSlotSelected(int limit, int eligibleIndex)
{
	return limit > 0 && eligibleIndex >= 0 && eligibleIndex < limit;
}

#endif
