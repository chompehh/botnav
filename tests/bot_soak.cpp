#include <boost/test/unit_test.hpp>

#include "g_bot_soak.h"

BOOST_AUTO_TEST_SUITE(bot_soak)

static int OptionFor(int approach, int delayIndex, int lateralIndex)
{
	return (approach * BOTSOAK_DELAYS + delayIndex) * BOTSOAK_LATERALS + lateralIndex;
}

BOOST_AUTO_TEST_CASE(spawn_distance_stays_in_its_bin)
{
	for (int bin = 0; bin < BOTSOAK_DIST_BINS; bin++)
	{
		BOOST_CHECK_EQUAL(BotSoak_DistanceBin(BotSoak_BinDistance(bin, 0.0f)), bin);
		BOOST_CHECK_EQUAL(BotSoak_DistanceBin(BotSoak_BinDistance(bin, 1.0f)), bin);
	}
}

BOOST_AUTO_TEST_CASE(footing_switches_then_kicks_forward_without_strafe)
{
	const int option = OptionFor(BOTSOAK_APPROACH_S_THEN_W, 1, 1);	/* 100ms delay, strafing right */
	botSoakInput_t in;

	BotSoak_OptionInput(option, 0, &in);
	BOOST_CHECK_EQUAL(in.forward, -127);
	BOOST_CHECK_EQUAL(in.right, 127);
	BOOST_CHECK(!in.kicking);
	BotSoak_OptionInput(option, BOTSOAK_PRE_MS + 100, &in);
	BOOST_CHECK_EQUAL(in.forward, 127);
	BOOST_CHECK_EQUAL(in.right, 0);
	BOOST_CHECK(in.kicking);
	BotSoak_OptionInput(option, BOTSOAK_PRE_MS + 100 + BOTSOAK_KICK_WINDOW_MS, &in);
	BOOST_CHECK(!in.kicking);
}

BOOST_AUTO_TEST_CASE(never_kick_option_keeps_its_footing)
{
	const int option = OptionFor(BOTSOAK_APPROACH_W_THEN_S, BOTSOAK_DELAYS - 1, 2);
	botSoakInput_t in;

	BOOST_CHECK_EQUAL(BotSoak_OptionKickDelay(option), -1);
	for (int t = 0; t < BOTSOAK_TRIAL_MS; t += 25)
	{
		BotSoak_OptionInput(option, t, &in);
		BOOST_CHECK(!in.kicking);
		BOOST_CHECK_EQUAL(in.right, -127);
	}
	BOOST_CHECK_EQUAL(in.forward, -127);
}

BOOST_AUTO_TEST_CASE(picker_tries_everything_then_prefers_the_winner)
{
	botSoakStat_t stats[3] = {};
	int i;

	BotSoak_Record(&stats[0], 0, 20);
	BotSoak_Record(&stats[2], 0, 0);
	BOOST_CHECK_EQUAL(BotSoak_PickOption(stats, 3, 0.99f), 1);
	for (i = 0; i < 20; i++)
	{
		BotSoak_Record(&stats[0], 0, 20);
		BotSoak_Record(&stats[1], 20, 0);
		BotSoak_Record(&stats[2], 0, 0);
	}
	BOOST_CHECK_EQUAL(BotSoak_PickOption(stats, 3, 0.5f), 1);
}

BOOST_AUTO_TEST_CASE(wilson_bound_rewards_more_evidence)
{
	BOOST_CHECK_EQUAL(BotSoak_WilsonLower(0, 0), 0.0f);
	BOOST_CHECK_LT(BotSoak_WilsonLower(3, 3), BotSoak_WilsonLower(90, 100));
}

BOOST_AUTO_TEST_SUITE_END()
