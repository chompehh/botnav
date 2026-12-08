#ifndef G_ARCADE_RULES_H
#define G_ARCADE_RULES_H

static inline int G_ArcadeJoinAtCapacity(int maxHumans, int humans, int alreadyReserved)
{
	return maxHumans > 0 && !alreadyReserved && humans >= maxHumans;
}

static inline int G_ArcadeRoundAbandoned(int roundStartTime, int participants)
{
	return roundStartTime > 0 && participants <= 0;
}

#endif
