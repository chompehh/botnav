#include "ai_combat_tuning.h"
#include "g_bot_learning.h"
#include "g_bot_counter_store.h"
#include <boost/test/unit_test.hpp>
#include <limits>

BOOST_AUTO_TEST_SUITE(bot_combat_trials)

BOOST_AUTO_TEST_CASE(counter_rating_tiers_and_soak_rotation)
{
	int samples[] = {2, 0, 1, 0}, total, net;
	BOOST_CHECK_EQUAL(BotLearn_CounterRatingSource(0, 1500), 0);
	BOOST_CHECK_EQUAL(BotLearn_CounterRatingSource(1, std::numeric_limits<float>::quiet_NaN()), 0);
	BOOST_CHECK_EQUAL(BotLearn_CounterRatingSource(1, 1100), 0);
	BOOST_CHECK_EQUAL(BotLearn_CounterRatingSource(1, 1101), BOTLEARN_COUNTER_RATING_HIGH);
	BOOST_CHECK_EQUAL(BotLearn_CounterRatingSource(1, 1200), BOTLEARN_COUNTER_RATING_HIGH);
	BOOST_CHECK_EQUAL(BotLearn_CounterRatingSource(1, 1201), BOTLEARN_COUNTER_RATING_ELITE);
	BOOST_CHECK_EQUAL(BotLearn_CounterRatingWeight(0), 2);
	BOOST_CHECK_EQUAL(BotLearn_CounterRatingWeight(1), 4);
	BOOST_CHECK_EQUAL(BotLearn_CounterRatingWeight(2), 6);
	BOOST_CHECK_EQUAL(BotLearn_CounterLeastSampled(samples, 4, 0), 1);
	BOOST_CHECK_EQUAL(BotLearn_CounterLeastSampled(samples, 4, 2), 3);
	BOOST_CHECK(BotLearn_CounterSoakExplore(BOTLEARN_COUNTER_SOAK_KEY, 0));
	BOOST_CHECK(!BotLearn_CounterSoakExplore(BOTLEARN_COUNTER_SOAK_KEY, 1));
	BOOST_CHECK(!BotLearn_CounterSoakExplore(0, 0));
	BOOST_CHECK(!BotLearn_CounterSoakExplore(-1, 0));
	BotLearn_CounterMergeWeighted(BotLearn_CounterRatingWeight(0), 20, 0, 0, 1, -10, &total, &net);
	BOOST_CHECK_EQUAL(total, 3);
	BOOST_CHECK_EQUAL(net, 10);
	BotLearn_CounterMergeWeighted(6, 60, 0, 0, 1, -100, &total, &net);
	BOOST_CHECK_EQUAL(total, 7);
	BOOST_CHECK_EQUAL(net, -40);
	BotLearn_CounterMergeWeighted(BotLearn_CounterRatingWeight(1), 40, 0, 0, 1, -10, &total, &net);
	BOOST_CHECK_EQUAL(total, 5);
	BOOST_CHECK_EQUAL(net, 30);
	BotLearn_CounterMergeWeighted(BotLearn_CounterRatingWeight(2), 60, 0, 0, 1, -10, &total, &net);
	BOOST_CHECK_EQUAL(total, 7);
	BOOST_CHECK_EQUAL(net, 50);
	BotLearn_CounterMergeWeighted(4, 40, 4, 40, 1, -10, &total, &net);
	BOOST_CHECK_EQUAL(total, 5);
	BOOST_CHECK_EQUAL(net, 30);
	BotLearn_CounterMergeWeighted(6, 60, 6, 60, 1, -10, &total, &net);
	BOOST_CHECK_EQUAL(total, 7);
	BOOST_CHECK_EQUAL(net, 50);
	BotLearn_CounterMergeWeighted(10, -100, 4, 40, 1, -10, &total, &net);
	BOOST_CHECK_EQUAL(total, 11);
	BOOST_CHECK_GT(net, -110);
	BotLearn_CounterMergeWeighted(4, 40, 0, 0, 1000000, -100000000, &total, &net);
	BOOST_CHECK_EQUAL(total, 8);
	BOOST_CHECK_EQUAL(net, -360);
	BotLearn_CounterMergeWeighted(6000000, 600000000, 0, 0, 1000000, -100000000, &total, &net);
	BOOST_CHECK_EQUAL(total, 1000000);
	BOOST_CHECK_GT(net, 99999000);
}

BOOST_AUTO_TEST_CASE(counter_rating_source_persists_without_relabeling)
{
	sqlite3 *db = NULL;
	static botlearn_counter_cache_t cache, loaded, staging;
	const int key = BotLearn_CounterKeyV3(1, 2, 3, 2, 70, 30, 600, 2);
	const int rated = key | BOTLEARN_COUNTER_RATING_ELITE;
	const int skillRated = key | (2 << BOTLEARN_COUNTER_SKILL_SHIFT) |
		(2 << BOTLEARN_COUNTER_RATING_SHIFT);
	const int skillOther = key | (3 << BOTLEARN_COUNTER_SKILL_SHIFT) |
		(1 << BOTLEARN_COUNTER_RATING_SHIFT);
	BOOST_CHECK_NE(skillRated, skillOther);
	BOOST_CHECK_NE(key, rated);
	BOOST_CHECK_NE(rated, key | BOTLEARN_COUNTER_SOAK_KEY);
	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, "CREATE TABLE LocalBotCounterV2("
		"key INTEGER,choice INTEGER,samples INTEGER,net INTEGER,PRIMARY KEY(key,choice));"
		"CREATE TABLE LocalBotCounterSkillV1("
		"key INTEGER,choice INTEGER,samples INTEGER,net INTEGER,PRIMARY KEY(key,choice));",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE(BotCounter_Record(&cache, key, 1, -10));
	BOOST_REQUIRE(BotCounter_Record(&cache, rated, 1, 20));
	BOOST_REQUIRE(BotCounter_FlushTable(&cache, db, 1));
	BOOST_REQUIRE(BotCounter_LoadTable(&loaded, &staging, db, 1));
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, key, 1, 0)->net, -10);
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, rated, 1, 0)->net, 20);
	memset(&cache, 0, sizeof(cache));
	memset(&loaded, 0, sizeof(loaded));
	BOOST_REQUIRE(BotCounter_Record(&cache, skillRated, 1, 30));
	BOOST_REQUIRE(BotCounter_Record(&cache, skillOther, 1, -40));
	BOOST_REQUIRE(BotCounter_FlushTable(&cache, db, 2));
	BOOST_REQUIRE(BotCounter_LoadTable(&loaded, &staging, db, 2));
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, skillRated, 1, 0)->net, 30);
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, skillOther, 1, 0)->net, -40);
	sqlite3_close(db);
}

BOOST_AUTO_TEST_CASE(throw_live_cost_and_safety)
{
	BOOST_CHECK(!NewBotAI_ThrowLiveDrainThreat(1, 1, 0, 0, 60, 45, 10));
	BOOST_CHECK(NewBotAI_ThrowLiveDrainThreat(1, 1, 0, 0, 60, 19, 10));
	BOOST_CHECK(NewBotAI_ThrowLiveDrainThreat(1, 1, 0, 1, 60, 39, 10));
	BOOST_CHECK(!NewBotAI_ThrowLiveDrainThreat(1, 1, 1, 1, 60, 15, 10));
	BOOST_CHECK(!NewBotAI_ThrowLiveDrainThreat(1, 0, 0, 1, 60, 15, 10));
}

BOOST_AUTO_TEST_CASE(throw_progress_is_bounded_and_advantage_relative)
{
	BOOST_CHECK(NewBotAI_ThrowProgressHold(3, 3000, 0, 1, 1, -30, -30, 20, -5));
	BOOST_CHECK(!NewBotAI_ThrowProgressHold(3, 3000, 1, 1, 1, -30, -30, 20, -5));
	BOOST_CHECK(!NewBotAI_ThrowProgressHold(3, 3000, 0, 1, 0, -30, -30, 20, -5));
	BOOST_CHECK(!NewBotAI_ThrowProgressHold(3, 3000, 0, 1, 1, -30, -51, 20, -5));
	BOOST_CHECK(!NewBotAI_ThrowProgressHold(3, 3000, 0, 1, 1, -30, -30, 20, -11));
	BOOST_CHECK(!NewBotAI_ThrowProgressHold(3, 5200, 0, 1, 1, 0, 0, 0, 0));
	BOOST_CHECK(!NewBotAI_ThrowProgressHold(1, 1000, 0, 1, 1, 0, 0, 0, 0));
}

BOOST_AUTO_TEST_CASE(drain_threat_keeps_a_progressing_throw_but_not_an_unsafe_one)
{
	BOOST_CHECK(NewBotAI_ThrowDrainProgressHold(3, 3000, 0, 1, 1, 1));
	BOOST_CHECK(!NewBotAI_ThrowDrainProgressHold(3, 3000, 1, 1, 1, 1));
	BOOST_CHECK(!NewBotAI_ThrowDrainProgressHold(3, 3000, 0, 1, 1, 0));
	BOOST_CHECK(!NewBotAI_ThrowDrainProgressHold(3, 3000, 0, 0, 1, 1));
	BOOST_CHECK(!NewBotAI_ThrowDrainProgressHold(3, 5200, 0, 1, 1, 1));
	BOOST_CHECK(!NewBotAI_ThrowDrainProgressHold(1, 500, 0, 1, 1, 1));
}

BOOST_AUTO_TEST_CASE(pull_against_a_throw_requires_a_safe_high_skill_window)
{
	BOOST_CHECK(NewBotAI_SafePullAgainstThrow(8.0f, 1, 0, 0, 40, 70));
	BOOST_CHECK(!NewBotAI_SafePullAgainstThrow(7.0f, 1, 0, 0, 40, 70));
	BOOST_CHECK(!NewBotAI_SafePullAgainstThrow(10.0f, 1, 1, 0, 40, 70));
	BOOST_CHECK(!NewBotAI_SafePullAgainstThrow(10.0f, 1, 0, 1, 40, 70));
	BOOST_CHECK(!NewBotAI_SafePullAgainstThrow(10.0f, 1, 0, 0, 30, 70));
	BOOST_CHECK(!NewBotAI_SafePullAgainstThrow(10.0f, 1, 0, 0, 40, 50));
}

BOOST_AUTO_TEST_CASE(swing_throw_counter_depends_on_skill_range_and_reserves)
{
	const int neutral = NewBotAI_ExposedSwingThrowWeight(8.0f, 1, 200, 60, 60, 60);
	BOOST_CHECK_GT(neutral, 0);
	BOOST_CHECK_GT(NewBotAI_ExposedSwingThrowWeight(10.0f, 1, 200, 80, 60, 70), neutral);
	BOOST_CHECK_EQUAL(NewBotAI_ExposedSwingThrowWeight(7.0f, 1, 200, 60, 60, 60), 0);
	BOOST_CHECK_EQUAL(NewBotAI_ExposedSwingThrowWeight(10.0f, 0, 200, 60, 60, 60), 0);
	BOOST_CHECK_EQUAL(NewBotAI_ExposedSwingThrowWeight(10.0f, 1, 120, 60, 60, 60), 0);
	BOOST_CHECK_EQUAL(NewBotAI_ExposedSwingThrowWeight(10.0f, 1, 200, 49, 60, 60), 0);
	BOOST_CHECK_EQUAL(NewBotAI_ExposedSwingThrowWeight(10.0f, 1, 200, 60, 60, 35), 0);
}

BOOST_AUTO_TEST_CASE(counter_keys_timings_and_evidence)
{
	int samples[] = {4, 4, 4, 0}, net[] = {-40, 80, -20, 0};
	const int left = BotLearn_CounterKey(1, 2, 3, 2, 70, 30);
	const int right = BotLearn_CounterKey(4, 2, 3, 2, 70, 30);
	BOOST_CHECK_NE(left, right);
	BOOST_CHECK_NE(left, BotLearn_CounterKey(1, 2, 3, 2, 70, -30));
	BOOST_CHECK_NE(left, BotLearn_CounterKey(1, 2, 3, 3, 70, 30));
	BOOST_CHECK_EQUAL(BotLearn_CounterKey(-1, 2, 3, 2, 70, 30), -1);
	BOOST_CHECK_EQUAL(BotLearn_CounterSelect(samples, net, 5), 0);
	BOOST_CHECK_EQUAL(BotLearn_CounterSelect(samples, net, 15), 1);
	BOOST_CHECK_EQUAL(BotLearn_CounterSelect(samples, net, 25), 2);
	BOOST_CHECK_EQUAL(BotLearn_CounterSelect(samples, net, 35), BOTLEARN_COUNTER_ESCAPE);
	BOOST_CHECK_EQUAL(BotLearn_CounterSelect(samples, net, 50), 1);
	samples[1] = 3;
	BOOST_CHECK_EQUAL(BotLearn_CounterSelect(samples, net, 50), 2);
	samples[3] = 4;
	net[3] = 40;
	BOOST_CHECK_EQUAL(BotLearn_CounterSelect(samples, net, 50), BOTLEARN_COUNTER_ESCAPE);
	BOOST_CHECK_EQUAL(BotLearn_CounterPhaseDelay(BOTLEARN_COUNTER_ESCAPE, 900, 2), 0);
	BOOST_CHECK(BotLearn_CounterEscapeMovement(0.0f, 1));
	BOOST_CHECK(BotLearn_CounterEscapeMovement(-0.8f, 1));
	BOOST_CHECK(!BotLearn_CounterEscapeMovement(0.2f, 1));
	BOOST_CHECK(!BotLearn_CounterEscapeMovement(0.0f, 0));
	BOOST_CHECK(!BotLearn_CounterEscapeMovement(std::numeric_limits<float>::quiet_NaN(), 1));
	BOOST_CHECK(!BotLearn_CounterWindow(74, 1));
	BOOST_CHECK(BotLearn_CounterWindow(75, 1));
	BOOST_CHECK(BotLearn_CounterWindow(175, 1));
	BOOST_CHECK(!BotLearn_CounterWindow(176, 1));
	BOOST_CHECK_NE(BotLearn_CounterKeyV2(1, 2, 3, 2, 70, 30, 300),
		BotLearn_CounterKeyV2(1, 2, 3, 2, 70, 30, 900));
	BOOST_CHECK_EQUAL(BotLearn_CounterKeyV2(1, 2, 3, 2, 70, 30, 0), -1);
	BOOST_CHECK_EQUAL(BotLearn_CounterPhaseDelay(2, 300, 1), 75);
	BOOST_CHECK_EQUAL(BotLearn_CounterPhaseDelay(2, 900, 1), 225);
	BOOST_CHECK_EQUAL(BotLearn_CounterPhaseDelay(2, 900, 2), 630);
	BOOST_CHECK(!BotLearn_CounterPhaseWindow(629, 2, 900, 2));
	BOOST_CHECK(BotLearn_CounterPhaseWindow(630, 2, 900, 2));
	BOOST_CHECK_NE(BotLearn_CounterKeyV3(1, 2, 3, 2, 70, 30, 600, 0),
		BotLearn_CounterKeyV3(1, 2, 3, 2, 70, 30, 600, 2));
	BOOST_CHECK_EQUAL(BotLearn_CounterKey(1, 2, 3, 2,
		std::numeric_limits<float>::quiet_NaN(), 30), -1);
	BOOST_CHECK_EQUAL(BotLearn_CounterKey(1, 2, 3, 2, 70,
		std::numeric_limits<float>::infinity()), -1);
	{
		int motorSamples[] = {4, 4, 0, 0};
		int motorNet[] = {-40, -80, 0, 0};
		BOOST_CHECK_EQUAL(BotLearn_CounterMotorSelect(motorSamples, motorNet, 50), 0);
		BOOST_CHECK_EQUAL(BotLearn_CounterMotorSelect(motorSamples, motorNet, 15), 3);
		motorSamples[0] = motorSamples[1] = 0;
		BOOST_CHECK_EQUAL(BotLearn_CounterMotorSelect(motorSamples, motorNet, 50), 1);
		BOOST_CHECK_EQUAL(BotLearn_CounterFootingForward(2, 60.0f, 1), 0);
		BOOST_CHECK_EQUAL(BotLearn_CounterFootingForward(1, 60.0f, 1), 1);
		BOOST_CHECK_EQUAL(BotLearn_CounterFootingForward(2, 80.0f, 1), 1);
		BOOST_CHECK_EQUAL(BotLearn_CounterFootingForward(2, 60.0f, -1), -1);
		BOOST_CHECK_NE(BotLearn_CounterComboChoice(1, 0, 0),
			BotLearn_CounterComboChoice(2, 0, 0));
		BOOST_CHECK_NE(BotLearn_CounterComboChoice(1, 0, 0),
			BotLearn_CounterComboChoice(1, 0, 1));
		BOOST_CHECK_EQUAL(BotLearn_CounterRecipeBonus(4, -80), -15);
	}
}

BOOST_AUTO_TEST_CASE(counter_trials_commit_reload_and_retry)
{
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;
	botlearn_counter_cache_t cache = {}, loaded = {};
	const int key = BotLearn_CounterKeyV3(1, 2, 3, 2, 70, 30, 600, 2);
	const int family = BotLearn_CounterFamilyChoice(1, 6, 0);
	const int combo = BotLearn_CounterComboChoice(1, 0, 0);
	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, "CREATE TABLE LocalBotCounterV1("
		"key INTEGER,choice INTEGER,samples INTEGER,net INTEGER,PRIMARY KEY(key,choice))",
		NULL, NULL, NULL), SQLITE_OK);
	BotCounter_Record(&cache, key, 1, 35);
	BotCounter_Record(&cache, key, 1, -20);
	BotCounter_Record(&cache, key, family, 30);
	BotCounter_Record(&cache, key, combo, 45);
	BOOST_REQUIRE(BotCounter_Flush(&cache, db));
	BOOST_CHECK(BotCounter_Flush(&cache, db)); // no duplicate pending increments
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT key,choice,samples,net FROM LocalBotCounterV1 WHERE choice=1", -1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 2), 2);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 3), 15);
	BotCounter_AddLoaded(&loaded, sqlite3_column_int(stmt, 0), sqlite3_column_int(stmt, 1),
		sqlite3_column_int(stmt, 2), sqlite3_column_int(stmt, 3));
	sqlite3_finalize(stmt);
	BOOST_REQUIRE(BotCounter_Find(&loaded, key, 1, 0));
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, key, 1, 0)->samples, 2);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT key,choice,samples,net FROM LocalBotCounterV1 WHERE choice<>1", -1, &stmt, NULL), SQLITE_OK);
	while (sqlite3_step(stmt) == SQLITE_ROW)
		BotCounter_AddLoaded(&loaded, sqlite3_column_int(stmt, 0), sqlite3_column_int(stmt, 1),
			sqlite3_column_int(stmt, 2), sqlite3_column_int(stmt, 3));
	sqlite3_finalize(stmt);
	BOOST_REQUIRE(BotCounter_Find(&loaded, key, family, 0));
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, key, combo, 0)->net, 45);
	BotCounter_Record(&loaded, key, 1, -10);
	BOOST_REQUIRE(BotCounter_Load(&loaded, &cache, db));
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, key, 1, 0)->samples, 3);
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, key, 1, 0)->net, 5);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, "DROP TABLE LocalBotCounterV1", NULL, NULL, NULL), SQLITE_OK);
	BOOST_CHECK(!BotCounter_Load(&loaded, &cache, db));
	BOOST_CHECK(!BotCounter_Flush(&loaded, db));
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, key, 1, 0)->pendingSamples, 1);
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, key, 1, 0)->net, 5);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, "CREATE TABLE LocalBotCounterV1("
		"key INTEGER,choice INTEGER,samples INTEGER,net INTEGER,PRIMARY KEY(key,choice))",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_CHECK(BotCounter_Flush(&loaded, db));
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT samples,net FROM LocalBotCounterV1", -1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 1);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 1), -10);
	sqlite3_finalize(stmt);
	sqlite3_close(db);
}

BOOST_AUTO_TEST_CASE(counter_full_cache_reports_failure)
{
	botlearn_counter_cache_t cache = {}, staging = {};
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;
	const int first = 1 << 17;
	int i;
	for (i = 0; i < BOTLEARN_COUNTER_CACHE_SIZE; i++)
		if (!BotCounter_Record(&cache, first + i, 0, 1))
			break;
	BOOST_REQUIRE_EQUAL(i, BOTLEARN_COUNTER_CACHE_SIZE);
	BOOST_CHECK(!BotCounter_Record(&cache, first + BOTLEARN_COUNTER_CACHE_SIZE, 0, 1));
	BOOST_CHECK(BotCounter_Record(&cache, first, 0, -1));
	botlearn_counter_entry_t *entry = BotCounter_Find(&cache, first, 0, 0);
	BOOST_REQUIRE(entry);
	BOOST_CHECK_EQUAL(entry->pendingSamples, 2);
	entry->samples = 1000000;
	BOOST_CHECK(BotCounter_Record(&cache, first, 0, 10));
	BOOST_CHECK_EQUAL(entry->pendingSamples, 2);
	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, "CREATE TABLE LocalBotCounterV1("
		"key INTEGER,choice INTEGER,samples INTEGER,net INTEGER)", NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"INSERT INTO LocalBotCounterV1 VALUES(?,0,1,1)", -1, &stmt, NULL), SQLITE_OK);
	sqlite3_bind_int(stmt, 1, first + BOTLEARN_COUNTER_CACHE_SIZE);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_DONE);
	sqlite3_finalize(stmt);
	BOOST_CHECK(!BotCounter_Load(&cache, &staging, db));
	BOOST_CHECK_EQUAL(BotCounter_Find(&cache, first, 0, 0)->pendingSamples, 2);
	sqlite3_close(db);
}

BOOST_AUTO_TEST_CASE(counter_human_results_outweigh_unbounded_soak)
{
	int samples, net;
	BOOST_CHECK_EQUAL(BotLearn_CounterSource(1, 1, 0, 0, -1), 0);
	BOOST_CHECK_EQUAL(BotLearn_CounterSource(1, 1, 1, 1, -5), BOTLEARN_COUNTER_SOAK_KEY);
	BOOST_CHECK_EQUAL(BotLearn_CounterSource(1, 1, 1, 0, -5), -1);
	BOOST_CHECK_EQUAL(BotLearn_CounterSource(1, 1, 1, 1, -4), -1);
	BOOST_CHECK_EQUAL(BotLearn_CounterSource(0, 1, 0, 1, -5), -1);
	BOOST_CHECK_EQUAL(BotLearn_CounterSource(1, 0, 0, 1, -5), -1);
	BotLearn_CounterMerge(0, 0, 1000000, 100000000, &samples, &net);
	BOOST_CHECK_EQUAL(samples, 4);
	BOOST_CHECK_EQUAL(net, 400);
	BotLearn_CounterMerge(4, -160, 1000000, 100000000, &samples, &net);
	BOOST_CHECK_EQUAL(samples, 20);
	BOOST_CHECK_EQUAL(net, -240);
	BOOST_CHECK_LT(BotLearn_CounterRecipeBonus(samples, net), 0);
	BotLearn_CounterMerge(4, 160, 1000000, -100000000, &samples, &net);
	BOOST_CHECK_GT(BotLearn_CounterRecipeBonus(samples, net), 0);
}

BOOST_AUTO_TEST_CASE(counter_skill_relevance_is_bounded_and_survives_reload)
{
	int samples, net, priorSamples, priorNet;
	sqlite3 *db = NULL;
	static botlearn_counter_cache_t cache, loaded, staging;
	const int base = BotLearn_CounterKeyV3(1, 2, 3, 2, 70, 30, 600, 2);
	const int key = base | (2 << BOTLEARN_COUNTER_SKILL_SHIFT);
	BOOST_CHECK_EQUAL(BotLearn_CounterSkillBand(0, 1000, 3, 3), -1);
	BOOST_CHECK_EQUAL(BotLearn_CounterSkillBand(1, 850, 0, 0), 0);
	BOOST_CHECK_EQUAL(BotLearn_CounterSkillBand(1, 1000, 4, 4), 2);
	BOOST_CHECK_EQUAL(BotLearn_CounterSkillBand(1, 1150, 4, 0), 1);
	BotLearn_CounterMerge(100, -5000, 1000000, 100000000, &priorSamples, &priorNet);
	BotLearn_CounterMergeRelevant(100, -5000, 1, 100, 1000000, 100000000, &samples, &net);
	BOOST_CHECK_EQUAL(samples, priorSamples);
	BOOST_CHECK_EQUAL(net, priorNet);
	BotLearn_CounterMergeRelevant(100, -5000, 12, 1200, 1000000, 100000000, &samples, &net);
	BOOST_CHECK_GT(net, 0);
	BOOST_CHECK_EQUAL(samples, 132);

	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, "CREATE TABLE LocalBotCounterSkillV1("
		"key INTEGER,choice INTEGER,samples INTEGER,net INTEGER,PRIMARY KEY(key,choice))",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE(BotCounter_Record(&cache, key, 1, 40));
	BOOST_REQUIRE(BotCounter_FlushTable(&cache, db, 2));
	BOOST_REQUIRE(BotCounter_Record(&cache, key, 1, -10));
	BOOST_REQUIRE(BotCounter_LoadTable(&loaded, &staging, db, 2));
	BOOST_REQUIRE(BotCounter_Find(&loaded, key, 1, 0));
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, key, 1, 0)->samples, 1);
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, key, 1, 0)->net, 40);
	BOOST_REQUIRE(BotCounter_LoadTable(&cache, &staging, db, 2));
	BOOST_CHECK_EQUAL(BotCounter_Find(&cache, key, 1, 0)->samples, 2);
	BOOST_CHECK_EQUAL(BotCounter_Find(&cache, key, 1, 0)->net, 30);
	sqlite3_close(db);
}

BOOST_AUTO_TEST_CASE(counter_soak_reset_preserves_human_and_pending_evidence)
{
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;
	botlearn_counter_cache_t cache = {}, staging = {}, loaded = {};
	const int key = BotLearn_CounterKeyV3(1, 2, 3, 2, 70, 30, 600, 2);
	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, "CREATE TABLE LocalBotCounterV2("
		"key INTEGER,choice INTEGER,samples INTEGER,net INTEGER,PRIMARY KEY(key,choice))",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE(BotCounter_Record(&cache, key, 1, 20));
	BOOST_REQUIRE(BotCounter_Record(&cache, key | BOTLEARN_COUNTER_SOAK_KEY, 1, 30));
	BOOST_REQUIRE(BotCounter_FlushTable(&cache, db, 1));
	BOOST_REQUIRE(BotCounter_Record(&cache, key, 1, -10));
	BOOST_REQUIRE(BotCounter_Record(&cache, key | BOTLEARN_COUNTER_SOAK_KEY, 1, 40));
	BOOST_REQUIRE_EQUAL(BotCounter_DeleteSoak(db), SQLITE_OK);
	BotCounter_ClearSoak(&cache, &staging);
	BOOST_CHECK(!BotCounter_Find(&cache, key | BOTLEARN_COUNTER_SOAK_KEY, 1, 0));
	BOOST_REQUIRE(BotCounter_Find(&cache, key, 1, 0));
	BOOST_CHECK_EQUAL(BotCounter_Find(&cache, key, 1, 0)->pendingSamples, 1);
	BOOST_REQUIRE(BotCounter_FlushTable(&cache, db, 1));
	BOOST_REQUIRE(BotCounter_LoadTable(&loaded, &staging, db, 1));
	BOOST_REQUIRE(BotCounter_Find(&loaded, key, 1, 0));
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, key, 1, 0)->samples, 2);
	BOOST_CHECK_EQUAL(BotCounter_Find(&loaded, key, 1, 0)->net, 10);
	BOOST_CHECK(!BotCounter_Find(&loaded, key | BOTLEARN_COUNTER_SOAK_KEY, 1, 0));
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db, "SELECT count(*) FROM LocalBotCounterV2",
		-1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 1);
	sqlite3_finalize(stmt);
	sqlite3_close(db);
}

BOOST_AUTO_TEST_SUITE_END()
