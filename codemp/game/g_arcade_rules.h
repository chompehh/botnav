#ifndef G_ARCADE_RULES_H
#define G_ARCADE_RULES_H

#include <stdio.h>
#include <string.h>

#define G_ARCADE_TEAM_NAMES_SIZE (MAX_CLIENTS * 16)
#define G_ARCADE_TEAM_SCORES_SIZE (MAX_CLIENTS * 12)

static inline int G_ArcadeHealthBonus(int health)
{
	return health * 15 / 2;
}

static inline int G_ArcadeArmorBonus(int armor)
{
	return armor * 30;
}

static inline int G_ArcadeFlawlessBonus(int level)
{
	return level * 600;
}

static inline int G_ArcadeNewHighscore(int saved, int queryFailed, int score, int previous)
{
	return saved && !queryFailed && score > previous;
}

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

static inline int G_ArcadeJoinCountdown(int now, int startTime)
{
	int remaining = startTime - now;
	return remaining > 0 && remaining <= 10000 ? (remaining + 999) / 1000 : 0;
}

static inline int G_ArcadeJoinQueueDelayMs(int connectedHumans, int humanSpectators)
{
	int delay = connectedHumans > 2 ? 10000 : 7000;

	if (connectedHumans > 2 && humanSpectators > 0)
		delay += humanSpectators * 2000;
	return delay;
}

static inline void G_ArcadeGuestName(const char *input, char *output, int size)
{
	int i = 0;
	if (!output || size <= 0)
		return;
	if (!input)
		input = "";
	while (*input && i < size - 1 && i < 15)
	{
		unsigned char c = (unsigned char)*input++;
		if (c >= 32 && c < 127)
			output[i++] = (c == '-' || c == '"' || c == '\\' || c == ';') ? '_' : c;
	}
	output[i] = '\0';
	if (!i && size > 1)
		snprintf(output, size, "Guest");
}

#endif
