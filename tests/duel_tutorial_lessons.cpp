#include "g_duel_tutorial_lessons.h"
#include "g_duel_hud.h"
#include <boost/test/unit_test.hpp>
#include <algorithm>
#include <cctype>
#include <set>
#include <string>

BOOST_AUTO_TEST_SUITE(duel_tutorial_curriculum)

BOOST_AUTO_TEST_CASE(duel_hud_network_values_are_clamped_and_scaled)
{
	int value, maximum;
	G_DuelHudNetworkValue(45, 100, &value, &maximum);
	BOOST_CHECK_EQUAL(value, 45);
	BOOST_CHECK_EQUAL(maximum, 100);
	G_DuelHudNetworkValue(-2, 100, &value, &maximum);
	BOOST_CHECK_EQUAL(value, 0);
	G_DuelHudNetworkValue(200, 100, &value, &maximum);
	BOOST_CHECK_EQUAL(value, 100);
	G_DuelHudNetworkValue(1000, 2000, &value, &maximum);
	BOOST_CHECK_EQUAL(value, 511);
	BOOST_CHECK_EQUAL(maximum, 1023);
	G_DuelHudNetworkValue(0, 0, &value, &maximum);
	BOOST_CHECK_EQUAL(value, 0);
	BOOST_CHECK_EQUAL(maximum, 1);
	BOOST_CHECK_EQUAL(G_DuelHudOpponent(1, 1, 7, 0, 0, 0), 7);
	BOOST_CHECK_EQUAL(G_DuelHudOpponent(1, 0, 7, 1, 1, 2), 2);
	BOOST_CHECK_EQUAL(G_DuelHudOpponent(2, 0, 7, 1, 1, 2), 1);
	BOOST_CHECK_EQUAL(G_DuelHudOpponent(3, 0, 7, 1, 1, 2), -1);
	BOOST_CHECK_EQUAL(G_DuelHudOpponent(1, 0, 7, 0, 1, 2), -1);
	BOOST_CHECK(G_DuelHudDisplayValid(2, 2, 1100, 1000, 100, 4, 4, 32));
	BOOST_CHECK(G_DuelHudDisplayValid(3, 3, 1100, 1000, 100, 4, 4, 32));
	BOOST_CHECK(!G_DuelHudDisplayValid(1, 1, 1100, 1000, 100, 4, 4, 32));
	BOOST_CHECK(!G_DuelHudDisplayValid(3, 2, 1100, 1000, 100, 4, 4, 32));
	BOOST_CHECK(!G_DuelHudDisplayValid(2, 2, 2501, 1000, 100, 4, 4, 32));
	BOOST_CHECK(!G_DuelHudDisplayValid(2, 2, 1100, 1000, 0, 4, 4, 32));
	BOOST_CHECK(!G_DuelHudDisplayValid(2, 2, 1100, 1000, 100, 5, 4, 32));
	BOOST_CHECK(!G_DuelHudDisplayValid(2, 2, 1100, 1000, 100, -1, -1, 32));
}

static std::string withoutColors(const char *text)
{
	std::string result;
	for (size_t i = 0; text[i]; ++i)
	{
		if (text[i] == '^' && text[i + 1] >= '0' && text[i + 1] <= '9')
			++i;
		else
			result += text[i];
	}
	return result;
}

BOOST_AUTO_TEST_CASE(catalog_is_complete_unique_and_fits_chat)
{
	std::set<std::string> messages;
	duel_curriculum_inputs_t inputs = {};
	char rendered[150];
	int tiers[2] = {};
	int armorBypass = 0;
	bool ptk = false, drainlock = false, antiDrain = false, rage = false, escape = false;
	inputs.validMinimums = (1u << DUEL_CURRICULUM_POWER_COUNT) - 1;
	inputs.validActionCosts = inputs.validMinimums;
	inputs.validValues = (1u << DUEL_CURRICULUM_VALUE_COUNT) - 1;
	for (int i = 0; i < DUEL_CURRICULUM_POWER_COUNT; ++i)
		inputs.minimumFP[i] = inputs.actionCost[i] = 999;
	for (int i = 0; i < DUEL_CURRICULUM_VALUE_COUNT; ++i)
		inputs.values[i] = 999;
	BOOST_REQUIRE_EQUAL(DUEL_CURRICULUM_COUNT, 223u);
	for (size_t i = 0; i < DUEL_CURRICULUM_COUNT; ++i)
	{
		const duel_curriculum_lesson_t &lesson = g_duelCurriculumLessons[i];
		BOOST_REQUIRE(lesson.advanced == 0 || lesson.advanced == 1);
		++tiers[lesson.advanced];
		BOOST_CHECK(messages.insert(lesson.text).second);
		BOOST_REQUIRE(G_DuelCurriculumRender(&lesson, &inputs, rendered, sizeof(rendered)));
		BOOST_CHECK_LT(std::string(rendered).size(), 150u);
		BOOST_CHECK(std::string(rendered).find("when safe") == std::string::npos);
		BOOST_CHECK(std::string(rendered).find("when possible") == std::string::npos);
		std::string text = withoutColors(rendered);
		std::transform(text.begin(), text.end(), text.begin(),
			[](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		for (const char *phrase : {"rules", "push then pull",
				"pull then push", "speed and push", "speed plus push", "safe jump",
				"face your opponent", "aim at the opponent", "adjust your aim",
				"adjust aim", "level 2 saber throw", "level 2 throw",
				"throw angle", "move a target into a flying saber", "current"})
			BOOST_CHECK_MESSAGE(text.find(phrase) == std::string::npos, text);
		if (text.find("bypass") != std::string::npos)
			++armorBypass;
		ptk |= text.find("ptk") != std::string::npos;
		drainlock |= text.find("drainlock") != std::string::npos;
		antiDrain |= text.find("anti-drain") != std::string::npos;
		rage |= text.find("rage") != std::string::npos;
		escape |= text.find("escape") != std::string::npos;
		BOOST_CHECK_EQUAL(lesson.level2Powers & ~lesson.requiredPowers, 0u);
		BOOST_CHECK_EQUAL(lesson.level3Powers & ~lesson.level2Powers, 0u);
	}
	BOOST_CHECK_EQUAL(tiers[0], 113);
	BOOST_CHECK_EQUAL(tiers[1], 110);
	BOOST_CHECK_EQUAL(armorBypass, 1);
	BOOST_CHECK(ptk && drainlock && antiDrain && rage && escape);
	BOOST_CHECK(withoutColors(g_duelCurriculumLessons[0].text).find("Bind Push, Pull") == 0);
	BOOST_CHECK(withoutColors(g_duelCurriculumLessons[5].text).find("Manage your HP lead") == 0);
	BOOST_CHECK(withoutColors(g_duelCurriculumLessons[6].text).find("Push spends") == 0);
	BOOST_CHECK(withoutColors(g_duelCurriculumLessons[17].text).find("Strafe jump") == 0);
	BOOST_CHECK(withoutColors(g_duelCurriculumLessons[21].text).find("Flipkick") == 0);
	BOOST_CHECK(withoutColors(g_duelCurriculumLessons[27].text).find("Sidekick") == 0);
	BOOST_CHECK(withoutColors(g_duelCurriculumLessons[109].text).find("no-force strafe jumps") != std::string::npos);
	BOOST_CHECK(withoutColors(g_duelCurriculumLessons[110].text).find("Strafe jumping works") == 0);
}

BOOST_AUTO_TEST_CASE(combo_examples_require_live_components_and_show_base_math)
{
	duel_curriculum_inputs_t inputs = {};
	char message[150];
	const duel_curriculum_lesson_t *pair = NULL, *flipkick = NULL, *drain = NULL;
	for (size_t i = 0; i < DUEL_CURRICULUM_COUNT; ++i)
	{
		if (g_duelCurriculumLessons[i].format == DUEL_CURRICULUM_PAIR_THROW_DAMAGE)
			pair = &g_duelCurriculumLessons[i];
		if (g_duelCurriculumLessons[i].format == DUEL_CURRICULUM_VALUE &&
			g_duelCurriculumLessons[i].formatPower == DUEL_VALUE_FLIPKICK_BASE_DAMAGE)
			flipkick = &g_duelCurriculumLessons[i];
		if (g_duelCurriculumLessons[i].format == DUEL_CURRICULUM_TWO_VALUES_REVERSED)
			drain = &g_duelCurriculumLessons[i];
	}
	BOOST_REQUIRE(pair && flipkick && drain);
	inputs.validActionCosts = (1u << DUEL_CURRICULUM_PULL) | (1u << DUEL_CURRICULUM_THROW);
	inputs.actionCost[DUEL_CURRICULUM_PULL] = 20;
	inputs.actionCost[DUEL_CURRICULUM_THROW] = 20;
	BOOST_CHECK(!G_DuelCurriculumRender(pair, &inputs, message, sizeof(message)));
	inputs.validValues = 1u << DUEL_VALUE_THROW_BASE_DAMAGE;
	inputs.values[DUEL_VALUE_THROW_BASE_DAMAGE] = 30;
	BOOST_REQUIRE(G_DuelCurriculumRender(pair, &inputs, message, sizeof(message)));
	BOOST_CHECK(withoutColors(message).find("40 FP") != std::string::npos);
	BOOST_CHECK(withoutColors(message).find("30 base") != std::string::npos);
	BOOST_CHECK(!G_DuelCurriculumRender(flipkick, &inputs, message, sizeof(message)));
	inputs.validValues |= 1u << DUEL_VALUE_FLIPKICK_BASE_DAMAGE;
	inputs.values[DUEL_VALUE_FLIPKICK_BASE_DAMAGE] = 20;
	BOOST_REQUIRE(G_DuelCurriculumRender(flipkick, &inputs, message, sizeof(message)));
	BOOST_CHECK(withoutColors(message).find("20 base damage") != std::string::npos);
	inputs.values[DUEL_VALUE_FLIPKICK_BASE_DAMAGE] = -1;
	BOOST_CHECK(!G_DuelCurriculumRender(flipkick, &inputs, message, sizeof(message)));
	inputs.values[DUEL_VALUE_DRAIN_SHOT_COST] = 5;
	inputs.values[DUEL_VALUE_DRAIN_SHOT_MS] = 50;
	inputs.validValues |= (1u << DUEL_VALUE_DRAIN_SHOT_COST) | (1u << DUEL_VALUE_DRAIN_SHOT_MS);
	BOOST_REQUIRE(G_DuelCurriculumRender(drain, &inputs, message, sizeof(message)));
	BOOST_CHECK(withoutColors(message).find("every 50 ms in 5-FP ticks") != std::string::npos);
	BOOST_CHECK(std::string(message).find("^7") == 0);
}

BOOST_AUTO_TEST_CASE(all_required_powers_and_levels_are_checked)
{
	duel_curriculum_lesson_t lesson = {
		"test", 1, 1, (1u << DUEL_CURRICULUM_PUSH) | (1u << DUEL_CURRICULUM_THROW),
		1u << DUEL_CURRICULUM_THROW, 0, DUEL_CURRICULUM_LITERAL, -1, -1
	};
	int levels[DUEL_CURRICULUM_POWER_COUNT] = {};
	unsigned int both = lesson.requiredPowers;
	levels[DUEL_CURRICULUM_PUSH] = 1;
	levels[DUEL_CURRICULUM_THROW] = 2;
	BOOST_CHECK(!G_DuelCurriculumAllowed(&lesson, 0, both, levels));
	BOOST_CHECK(!G_DuelCurriculumAllowed(&lesson, 1, 1u << DUEL_CURRICULUM_PUSH, levels));
	BOOST_CHECK(!G_DuelCurriculumAllowed(&lesson, 1, both, NULL));
	levels[DUEL_CURRICULUM_THROW] = 1;
	BOOST_CHECK(!G_DuelCurriculumAllowed(&lesson, 1, both, levels));
	levels[DUEL_CURRICULUM_THROW] = 2;
	BOOST_CHECK(G_DuelCurriculumAllowed(&lesson, 1, both, levels));
	lesson.level3Powers = 1u << DUEL_CURRICULUM_THROW;
	BOOST_CHECK(!G_DuelCurriculumAllowed(&lesson, 1, both, levels));
	levels[DUEL_CURRICULUM_THROW] = 3;
	BOOST_CHECK(G_DuelCurriculumAllowed(&lesson, 1, both, levels));
	lesson.requiredPowers = 0;
	BOOST_CHECK(!G_DuelCurriculumAllowed(&lesson, 1, both, NULL));
}

BOOST_AUTO_TEST_CASE(saber_only_batches_exclude_force_dependent_lessons)
{
	unsigned char seen[DUEL_CURRICULUM_COUNT] = {};
	int powerLevels[DUEL_CURRICULUM_POWER_COUNT] = {};
	char messages[1][150];
	int indices[1];
	int i, count, selected = 0, forceOnly = -1;
	duel_curriculum_inputs_t inputs = {};
	inputs.validMinimums = (1u << DUEL_CURRICULUM_POWER_COUNT) - 1;
	inputs.validActionCosts = inputs.validMinimums;
	inputs.validValues = (1u << DUEL_CURRICULUM_VALUE_COUNT) - 1;
	for (i = 0; i < DUEL_CURRICULUM_POWER_COUNT; ++i)
		inputs.minimumFP[i] = inputs.actionCost[i] = 999;
	for (i = 0; i < DUEL_CURRICULUM_VALUE_COUNT; ++i)
		inputs.values[i] = 999;

	for (i = 0; i < (int)DUEL_CURRICULUM_COUNT; ++i)
	{
		const duel_curriculum_lesson_t *lesson = &g_duelCurriculumLessons[i];
		count = G_DuelCurriculumUnheardBatchForMode(i, i + 1, lesson->advanced, 0,
			seen, 0, powerLevels, &inputs, messages, indices, 1);
		if (lesson->fullForce)
		{
			if (forceOnly < 0)
				forceOnly = i;
			BOOST_CHECK_EQUAL(count, 0);
			continue;
		}
		if (!count)
			continue;
		++selected;
		BOOST_CHECK_EQUAL(indices[0], i);
		BOOST_CHECK_EQUAL(lesson->requiredPowers, 0u);
		BOOST_CHECK(G_DuelCurriculumAllowed(lesson, 0, 0, powerLevels));
		BOOST_CHECK(messages[0][0] != '\0');
	}
	BOOST_CHECK_GT(selected, 0);
	BOOST_REQUIRE_GE(forceOnly, 0);
	BOOST_CHECK(!G_DuelCurriculumAllowed(&g_duelCurriculumLessons[forceOnly],
		0, 0, powerLevels));
}

BOOST_AUTO_TEST_CASE(live_minimum_rendering_requires_valid_input_and_buffer)
{
	const duel_curriculum_lesson_t minimum = {
		"Jump threshold %d FP.", 0, 1, 1u << DUEL_CURRICULUM_JUMP, 0, 0,
		DUEL_CURRICULUM_MINIMUM_FP, DUEL_CURRICULUM_JUMP, -1
	};
	const duel_curriculum_lesson_t *lesson = &minimum;
	duel_curriculum_inputs_t inputs = {};
	char message[150], small[10];
	BOOST_REQUIRE(lesson);
	BOOST_CHECK(!G_DuelCurriculumRender(lesson, NULL, message, sizeof(message)));
	BOOST_CHECK(!G_DuelCurriculumRender(lesson, &inputs, message, sizeof(message)));
	inputs.validMinimums = 1u << DUEL_CURRICULUM_JUMP;
	inputs.minimumFP[DUEL_CURRICULUM_JUMP] = 25;
	BOOST_REQUIRE(G_DuelCurriculumRender(lesson, &inputs, message, sizeof(message)));
	BOOST_CHECK(std::string(message).find("25 FP") != std::string::npos);
	BOOST_CHECK(!G_DuelCurriculumRender(lesson, &inputs, small, sizeof(small)));
	BOOST_CHECK_EQUAL(small[0], '\0');
	inputs.minimumFP[DUEL_CURRICULUM_JUMP] = -1;
	BOOST_CHECK(!G_DuelCurriculumRender(lesson, &inputs, message, sizeof(message)));
	inputs.minimumFP[DUEL_CURRICULUM_JUMP] = 1000000;
	BOOST_CHECK(!G_DuelCurriculumRender(lesson, &inputs, message, sizeof(message)));
}

BOOST_AUTO_TEST_CASE(costs_and_values_are_typed_and_independently_gated)
{
	duel_curriculum_inputs_t inputs = {};
	char message[150];
	duel_curriculum_lesson_t start = {
		"Need %d FP, spend %d FP.", 0, 1, 1u << DUEL_CURRICULUM_HEAL, 0, 0,
		DUEL_CURRICULUM_THRESHOLD_AND_COST, DUEL_CURRICULUM_HEAL, -1
	};
	duel_curriculum_lesson_t pair = {
		"Spend %d plus %d = %d.", 1, 1,
		(1u << DUEL_CURRICULUM_PUSH) | (1u << DUEL_CURRICULUM_PULL), 0, 0,
		DUEL_CURRICULUM_TWO_COSTS_SUM, DUEL_CURRICULUM_PUSH, DUEL_CURRICULUM_PULL
	};
	duel_curriculum_lesson_t heal = {
		"Spend %d FP for up to %d HP.", 0, 1, 1u << DUEL_CURRICULUM_HEAL, 0, 0,
		DUEL_CURRICULUM_COST_AND_VALUE, DUEL_CURRICULUM_HEAL, DUEL_VALUE_HEAL_GAIN
	};
	inputs.validMinimums = 1u << DUEL_CURRICULUM_HEAL;
	inputs.minimumFP[DUEL_CURRICULUM_HEAL] = 60;
	BOOST_CHECK(!G_DuelCurriculumRender(&start, &inputs, message, sizeof(message)));
	inputs.validActionCosts = 1u << DUEL_CURRICULUM_HEAL;
	inputs.actionCost[DUEL_CURRICULUM_HEAL] = 50;
	BOOST_REQUIRE(G_DuelCurriculumRender(&start, &inputs, message, sizeof(message)));
	BOOST_CHECK_EQUAL(std::string(message), "Need 60 FP, spend 50 FP.");
	BOOST_CHECK(!G_DuelCurriculumRender(&heal, &inputs, message, sizeof(message)));
	inputs.validValues = 1u << DUEL_VALUE_HEAL_GAIN;
	inputs.values[DUEL_VALUE_HEAL_GAIN] = 25;
	BOOST_REQUIRE(G_DuelCurriculumRender(&heal, &inputs, message, sizeof(message)));
	BOOST_CHECK_EQUAL(std::string(message), "Spend 50 FP for up to 25 HP.");
	inputs.validActionCosts |= 1u << DUEL_CURRICULUM_PUSH;
	inputs.actionCost[DUEL_CURRICULUM_PUSH] = 20;
	inputs.actionCost[DUEL_CURRICULUM_PULL] = 60;
	BOOST_CHECK(!G_DuelCurriculumRender(&pair, &inputs, message, sizeof(message)));
	inputs.validActionCosts |= 1u << DUEL_CURRICULUM_PULL;
	BOOST_REQUIRE(G_DuelCurriculumRender(&pair, &inputs, message, sizeof(message)));
	BOOST_CHECK_EQUAL(std::string(message), "Spend 20 plus 60 = 80.");
	inputs.values[DUEL_VALUE_HEAL_GAIN] = -1;
	BOOST_CHECK(!G_DuelCurriculumRender(&heal, &inputs, message, sizeof(message)));
}

BOOST_AUTO_TEST_CASE(selection_introduces_then_mixes_eligible_renderable_tiers)
{
	int levels[DUEL_CURRICULUM_POWER_COUNT];
	duel_curriculum_inputs_t inputs = {};
	char output[150];
	for (int i = 0; i < DUEL_CURRICULUM_POWER_COUNT; ++i)
		levels[i] = 3;
	inputs.validMinimums = inputs.validActionCosts = (1u << DUEL_CURRICULUM_POWER_COUNT) - 1;
	inputs.validValues = (1u << DUEL_CURRICULUM_VALUE_COUNT) - 1;
	for (int i = 0; i < DUEL_CURRICULUM_POWER_COUNT; ++i)
		inputs.minimumFP[i] = inputs.actionCost[i] = 20;
	for (int i = 0; i < DUEL_CURRICULUM_VALUE_COUNT; ++i)
		inputs.values[i] = 4;
	inputs.values[DUEL_VALUE_DRAIN_SHOT_COST] = 5;
	for (int rotation = 0; rotation < 40; ++rotation)
	{
		int selected = G_DuelCurriculumSelect(rotation, 1, ~0u, levels, &inputs, output, sizeof(output));
		BOOST_REQUIRE_GE(selected, 0);
		BOOST_CHECK_EQUAL(g_duelCurriculumLessons[selected].advanced,
			rotation < DUEL_CURRICULUM_INTRO_COUNT ? 0 : (rotation - DUEL_CURRICULUM_INTRO_COUNT) % 2);
		if (rotation < DUEL_CURRICULUM_INTRO_COUNT)
			BOOST_CHECK_EQUAL(selected, rotation);
		BOOST_CHECK(output[0]);
	}
	BOOST_REQUIRE_EQUAL(G_DuelCurriculumSelect(22, 1, ~0u, levels, &inputs, output, sizeof(output)), 22);
	BOOST_CHECK(withoutColors(output).find("Flipkick deals 4 base damage") == 0);
	BOOST_CHECK_EQUAL(G_DuelCurriculumSelect(3, 1, 0, levels, &inputs, output, sizeof(output)), 3);
	char shortOutput[2];
	BOOST_CHECK_EQUAL(G_DuelCurriculumSelect(0, 0, 0, NULL, NULL, shortOutput, sizeof(shortOutput)), -1);
	BOOST_CHECK_EQUAL(shortOutput[0], '\0');
	BOOST_CHECK_EQUAL(G_DuelCurriculumSelect(-1, 1, ~0u, levels, &inputs, output, sizeof(output)), -1);
}

BOOST_AUTO_TEST_CASE(beginner_selection_does_not_wrap_or_repeat)
{
	int levels[DUEL_CURRICULUM_POWER_COUNT] = {};
	duel_curriculum_inputs_t inputs = {};
	char output[150];
	int first = G_DuelCurriculumNextBasic(0, 0, levels, &inputs, output, sizeof(output));
	BOOST_REQUIRE_GE(first, DUEL_CURRICULUM_INTRO_COUNT);
	BOOST_CHECK_EQUAL(g_duelCurriculumLessons[first].advanced, 0);
	int next = G_DuelCurriculumNextBasic(first + 1, 0, levels, &inputs, output, sizeof(output));
	BOOST_CHECK_GT(next, first);
	BOOST_CHECK_EQUAL(G_DuelCurriculumNextBasic(DUEL_CURRICULUM_COUNT, 0, levels,
		&inputs, output, sizeof(output)), -1);
	BOOST_CHECK_EQUAL(G_DuelCurriculumSelect(DUEL_CURRICULUM_INTRO_COUNT - 1, 1, 0,
		levels, &inputs, output, sizeof(output)), 27);
}

BOOST_AUTO_TEST_CASE(introduction_batches_stay_within_a_topic_and_skip_unavailable_lessons)
{
	int levels[DUEL_CURRICULUM_POWER_COUNT];
	duel_curriculum_inputs_t inputs = {};
	char messages[3][150];
	int indices[3];
	std::fill(levels, levels + DUEL_CURRICULUM_POWER_COUNT, 3);
	inputs.validActionCosts = (1u << DUEL_CURRICULUM_POWER_COUNT) - 1;
	for (int i = 0; i < DUEL_CURRICULUM_POWER_COUNT; ++i)
		inputs.actionCost[i] = 20;
	int count = G_DuelCurriculumIntroBatch(0, ~0u, levels, &inputs, messages, indices, 3);
	BOOST_REQUIRE_EQUAL(count, 3);
	BOOST_CHECK_EQUAL(indices[count - 1], 2);
	BOOST_CHECK(messages[0][0]);
	BOOST_CHECK(messages[1][0]);
	count = G_DuelCurriculumIntroBatch(3, ~0u, levels, &inputs, messages, indices, 3);
	BOOST_REQUIRE_EQUAL(count, 3);
	BOOST_CHECK_EQUAL(indices[count - 1], 5);
	count = G_DuelCurriculumIntroBatch(6, ~0u, levels, &inputs, messages, indices, 3);
	BOOST_REQUIRE_EQUAL(count, 3);
	BOOST_CHECK_EQUAL(indices[0], 6);
	count = G_DuelCurriculumIntroBatch(27, ~0u, levels, &inputs, messages, indices, 3);
	BOOST_REQUIRE_EQUAL(count, 1);
	BOOST_CHECK_EQUAL(indices[count - 1], 27);
	BOOST_CHECK_EQUAL(G_DuelCurriculumIntroBatch(28, ~0u, levels, &inputs, messages, indices, 3), 0);
}

BOOST_AUTO_TEST_CASE(basic_batches_follow_adjacent_lessons_with_the_same_power)
{
	int levels[DUEL_CURRICULUM_POWER_COUNT] = {};
	duel_curriculum_inputs_t inputs = {};
	char messages[5][150];
	int indices[5];
	levels[DUEL_CURRICULUM_PULL] = 3;
	inputs.validActionCosts = 1u << DUEL_CURRICULUM_PULL;
	inputs.actionCost[DUEL_CURRICULUM_PULL] = 20;
	int count = G_DuelCurriculumBasicBatch(31, 1u << DUEL_CURRICULUM_PULL,
		levels, &inputs, messages, indices, 5);
	BOOST_REQUIRE_EQUAL(count, 5);
	BOOST_CHECK_EQUAL(indices[count - 1], 35);
	for (int i = 0; i < count; ++i)
		BOOST_CHECK(std::string(messages[i]).find("pull") != std::string::npos ||
			std::string(messages[i]).find("Pull") != std::string::npos);
}

BOOST_AUTO_TEST_CASE(unheard_lessons_resume_after_availability_changes_and_do_not_wrap)
{
	int levels[DUEL_CURRICULUM_POWER_COUNT] = {};
	duel_curriculum_inputs_t inputs = {};
	unsigned char seen[DUEL_CURRICULUM_COUNT] = {};
	char messages[5][150];
	int indices[5];
	BOOST_CHECK(!G_DuelCurriculumStartedBasics(seen));
	seen[110] = 1;
	BOOST_CHECK(!G_DuelCurriculumStartedBasics(seen));
	seen[110] = 0;
	for (int i = DUEL_CURRICULUM_RECOVERY_FIRST; i < (int)DUEL_CURRICULUM_COUNT; ++i)
		seen[i] = 1;
	int count = G_DuelCurriculumUnheardBatch(0, DUEL_CURRICULUM_INTRO_COUNT, 0,
		seen, 0, levels, &inputs, messages, indices, 5);
	BOOST_REQUIRE_EQUAL(count, 5);
	for (int i = 0; i < count; ++i) seen[indices[i]] = 1;
	BOOST_CHECK(G_DuelCurriculumStartedBasics(seen));
	count = G_DuelCurriculumUnheardBatch(0, DUEL_CURRICULUM_INTRO_COUNT, 0,
		seen, 0, levels, &inputs, messages, indices, 5);
	BOOST_REQUIRE_GT(count, 0);
	BOOST_CHECK_EQUAL(indices[0], 5);
	for (int i = 0; i < count; ++i) seen[indices[i]] = 1;
	levels[DUEL_CURRICULUM_PUSH] = levels[DUEL_CURRICULUM_PULL] = 3;
	inputs.validActionCosts = (1u << DUEL_CURRICULUM_PUSH) | (1u << DUEL_CURRICULUM_PULL);
	inputs.actionCost[DUEL_CURRICULUM_PUSH] = inputs.actionCost[DUEL_CURRICULUM_PULL] = 20;
	count = G_DuelCurriculumUnheardBatch(0, DUEL_CURRICULUM_INTRO_COUNT, 0,
		seen, ~0u, levels, &inputs, messages, indices, 5);
	BOOST_REQUIRE_GT(count, 0);
	BOOST_CHECK_EQUAL(indices[0], 6);
	memset(seen, 1, sizeof(seen));
	BOOST_CHECK_EQUAL(G_DuelCurriculumUnheardBatch(0, DUEL_CURRICULUM_COUNT, 1,
		seen, ~0u, levels, &inputs, messages, indices, 5), 0);
}

BOOST_AUTO_TEST_CASE(early_knockdown_lessons_preserve_ids_and_respect_power_availability)
{
	int levels[DUEL_CURRICULUM_POWER_COUNT] = {};
	duel_curriculum_inputs_t inputs = {};
	unsigned char seen[DUEL_CURRICULUM_COUNT] = {};
	char messages[5][150];
	int indices[5];
	inputs.validActionCosts = 1u << DUEL_CURRICULUM_PUSH;
	inputs.actionCost[DUEL_CURRICULUM_PUSH] = 20;
	for (int i = 0; i < 6; ++i) seen[i] = 1;
	int count = G_DuelCurriculumUnheardBatch(0, DUEL_CURRICULUM_INTRO_COUNT, 0,
		seen, 0, levels, &inputs, messages, indices, 5);
	BOOST_REQUIRE_EQUAL(count, 1);
	BOOST_CHECK_EQUAL(indices[0], DUEL_CURRICULUM_RECOVERY_FIRST + 1);
	seen[indices[0]] = 1;
	levels[DUEL_CURRICULUM_PUSH] = levels[DUEL_CURRICULUM_DRAIN] = 3;
	count = G_DuelCurriculumUnheardBatch(0, DUEL_CURRICULUM_INTRO_COUNT, 0,
		seen, (1u << DUEL_CURRICULUM_PUSH) | (1u << DUEL_CURRICULUM_DRAIN),
		levels, &inputs, messages, indices, 5);
	BOOST_REQUIRE_EQUAL(count, 2);
	BOOST_CHECK_EQUAL(indices[0], DUEL_CURRICULUM_RECOVERY_FIRST);
	BOOST_CHECK_EQUAL(indices[1], DUEL_CURRICULUM_RECOVERY_FIRST + 2);
	for (int i = 0; i < count; ++i) seen[indices[i]] = 1;
	count = G_DuelCurriculumUnheardBatch(0, DUEL_CURRICULUM_INTRO_COUNT, 0,
		seen, ~0u, levels, &inputs, messages, indices, 5);
	BOOST_REQUIRE_GT(count, 0);
	BOOST_CHECK_EQUAL(indices[0], 6);
	count = G_DuelCurriculumUnheardBatchForMode(0, DUEL_CURRICULUM_INTRO_COUNT, 0,
		0, seen, ~0u, levels, &inputs, messages, indices, 5);
	BOOST_REQUIRE_GT(count, 0);
	BOOST_CHECK_LT(indices[0], DUEL_CURRICULUM_INTRO_COUNT);
}

BOOST_AUTO_TEST_CASE(each_eligible_catalog_lesson_is_offered_once_in_order)
{
	int levels[DUEL_CURRICULUM_POWER_COUNT];
	duel_curriculum_inputs_t inputs = {};
	unsigned char seen[DUEL_CURRICULUM_COUNT] = {};
	char messages[5][150], output[150];
	int indices[5], expected = 0, delivered = 0;
	std::fill(levels, levels + DUEL_CURRICULUM_POWER_COUNT, 3);
	inputs.validMinimums = inputs.validActionCosts = (1u << DUEL_CURRICULUM_POWER_COUNT) - 1;
	inputs.validValues = (1u << DUEL_CURRICULUM_VALUE_COUNT) - 1;
	for (int i = 0; i < DUEL_CURRICULUM_POWER_COUNT; ++i)
		inputs.minimumFP[i] = inputs.actionCost[i] = 20;
	for (int i = 0; i < DUEL_CURRICULUM_VALUE_COUNT; ++i)
		inputs.values[i] = 4;
	for (int tier = 0; tier < 2; ++tier)
	{
		int previous = -1;
		for (int i = 0; i < (int)DUEL_CURRICULUM_COUNT; ++i)
			if (g_duelCurriculumLessons[i].advanced == tier &&
				G_DuelCurriculumAllowed(&g_duelCurriculumLessons[i], 1, ~0u, levels) &&
				G_DuelCurriculumRender(&g_duelCurriculumLessons[i], &inputs, output, sizeof(output)))
				++expected;
		for (;;)
		{
			int count = G_DuelCurriculumUnheardBatch(0, DUEL_CURRICULUM_COUNT, tier,
				seen, ~0u, levels, &inputs, messages, indices, 5);
			if (!count) break;
			for (int i = 0; i < count; ++i)
			{
				BOOST_REQUIRE_GT(indices[i], previous);
				BOOST_REQUIRE(!seen[indices[i]]);
				seen[indices[i]] = 1;
				previous = indices[i];
				++delivered;
			}
		}
	}
	BOOST_CHECK_EQUAL(delivered, expected);
}

BOOST_AUTO_TEST_SUITE_END()
