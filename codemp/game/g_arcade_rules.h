#ifndef G_ARCADE_RULES_H
#define G_ARCADE_RULES_H

#include <stdio.h>
#include <string.h>

#define G_ARCADE_TEAM_NAMES_SIZE (MAX_CLIENTS * 16)
#define G_ARCADE_TEAM_SCORES_SIZE (MAX_CLIENTS * 12)

static inline void G_ArcadeRankPlayers(int *indices, int count, const int *scores)
{
	int i;
	for (i = 1; i < count; i++)
	{
		int index = indices[i];
		int j = i;
		while (j > 0 && scores[indices[j - 1]] < scores[index])
		{
			indices[j] = indices[j - 1];
			j--;
		}
		indices[j] = index;
	}
}

static inline int G_ArcadeAppendTeamPlayer(char *names, int namesSize,
	char *scores, int scoresSize, const char *name, int score)
{
	char number[12];
	size_t namesLen = strlen(names);
	size_t scoresLen = strlen(scores);
	const char *separator = namesLen ? "-" : "";

	snprintf(number, sizeof(number), "%d", score);
	if (namesLen + strlen(separator) + strlen(name) >= (size_t)namesSize ||
		scoresLen + strlen(separator) + strlen(number) >= (size_t)scoresSize)
		return 0;
	strcat(names, separator);
	strcat(names, name);
	strcat(scores, separator);
	strcat(scores, number);
	return 1;
}

static inline int G_ArcadeJoinAtCapacity(int maxHumans, int humans, int alreadyReserved)
{
	return maxHumans > 0 && !alreadyReserved && humans >= maxHumans;
}

static inline int G_ArcadeRoundAbandoned(int roundStartTime, int participants)
{
	return roundStartTime > 0 && participants <= 0;
}

#endif
