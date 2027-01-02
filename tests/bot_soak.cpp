#include <boost/test/unit_test.hpp>

#include "g_bot_soak.h"
#include "g_bot_soak_sql.h"

BOOST_AUTO_TEST_SUITE(bot_soak)

BOOST_AUTO_TEST_CASE(saber_context_distinguishes_both_exact_styles)
{
	bool seen[BOTSOAK_SABER_CTX] = {};
	for (int bin = 0; bin < BOTSOAK_DIST_BINS; bin++)
		for (int swing = 0; swing < BOTSOAK_SABER_SWINGS; swing++)
			for (int attacker = 0; attacker < BOTSOAK_SABER_STYLES; attacker++)
				for (int defender = 0; defender < BOTSOAK_SABER_STYLES; defender++)
				{
					const int ctx = BotSoak_SaberContext(bin, swing, attacker, defender);
					BOOST_REQUIRE(ctx >= 0 && ctx < BOTSOAK_SABER_CTX);
					BOOST_CHECK(!seen[ctx]);
					seen[ctx] = true;
					BOOST_CHECK_EQUAL(ctx % BOTSOAK_SABER_STYLES, defender);
					BOOST_CHECK_EQUAL((ctx / BOTSOAK_SABER_STYLES) % BOTSOAK_SABER_STYLES, attacker);
				}
	BOOST_CHECK_EQUAL(BotSoak_SaberContext(0, 0, -1, 0), -1);
	BOOST_CHECK_EQUAL(BotSoak_SaberContext(0, 0, 0, BOTSOAK_SABER_STYLES), -1);
	BOOST_CHECK_EQUAL(BotSoak_SaberContext(BOTSOAK_DIST_BINS, 0, 0, 0), -1);
}

BOOST_AUTO_TEST_CASE(soak_style_priority_respects_legal_single_styles)
{
	const int all = (1 << 1) | (1 << 2) | (1 << 3);
	int count[4] = {};

	for (int i = 0; i < 900; i++)
		count[BotSoak_PickSingleStyle(all, (i + 0.5f) / 900.0f)]++;
	BOOST_CHECK_EQUAL(count[1], 100);
	BOOST_CHECK_EQUAL(count[2], 400);
	BOOST_CHECK_EQUAL(count[3], 400);
	BOOST_CHECK_EQUAL(BotSoak_PickSingleStyle(1 << 2, 0.0f), 2);
	BOOST_CHECK_EQUAL(BotSoak_PickSingleStyle(1 << 3, 1.0f), 3);
	BOOST_CHECK_EQUAL(BotSoak_PickSingleStyle(0, 0.5f), -1);
}

BOOST_AUTO_TEST_CASE(shorter_adaptive_option_repeats_during_long_chain_only)
{
	const int steps[] = { BOTSOAK_STEP_SWING, BOTSOAK_STEP_FLIPKICK, BOTSOAK_STEP_SWING };
	const int chain = BOTSOAK_OPTIONS + BotSoak_ChainCode(steps, 3);

	BOOST_REQUIRE_GT(BotSoak_ChainTrialMs(chain - BOTSOAK_OPTIONS), BOTSOAK_TRIAL_MS);
	BOOST_CHECK_EQUAL(BotSoak_AdaptiveElapsed(0, chain, 0, 1300), 300);
	BOOST_CHECK_EQUAL(BotSoak_AdaptiveElapsed(0, chain, 1, 1300), 1300);
	BOOST_CHECK_EQUAL(BotSoak_AdaptiveElapsed(chain, 0, 0, 1300), 1300);
	BOOST_CHECK_EQUAL(BotSoak_AdaptiveElapsed(0, 0, 0, 1300), 1300);
}

BOOST_AUTO_TEST_CASE(chain_trace_maps_elapsed_to_exact_selected_step)
{
	const int tokens[] = { BOTSOAK_STEP_SWING, BOTSOAK_STEP_TOSSKICK, BOTSOAK_STEP_DOWN_KICK };
	const int code = BotSoak_ChainCode(tokens, 3);
	int token = -1;

	BOOST_CHECK_EQUAL(BotSoak_ChainStepAt(code, BOTSOAK_PRE_MS - 1, &token), -1);
	BOOST_CHECK_EQUAL(BotSoak_ChainStepAt(code, BOTSOAK_PRE_MS, &token), 0);
	BOOST_CHECK_EQUAL(token, BOTSOAK_STEP_SWING);
	BOOST_CHECK_EQUAL(BotSoak_ChainStepAt(code, BOTSOAK_PRE_MS + BotSoak_StepMs(tokens[0]), &token), 1);
	BOOST_CHECK_EQUAL(token, BOTSOAK_STEP_TOSSKICK);
	BOOST_CHECK_EQUAL(BotSoak_ChainStepAt(code, BOTSOAK_PRE_MS + BotSoak_StepMs(tokens[0]) +
		BotSoak_StepMs(tokens[1]), &token), 2);
	BOOST_CHECK_EQUAL(token, BOTSOAK_STEP_DOWN_KICK);
	BOOST_CHECK_EQUAL(BotSoak_ChainStepAt(code, BOTSOAK_PRE_MS + BotSoak_StepMs(tokens[0]) +
		BotSoak_StepMs(tokens[1]) + BotSoak_StepMs(tokens[2]), &token), -1);
	BOOST_CHECK_EQUAL(BotSoak_ChainStepAt(-1, BOTSOAK_PRE_MS, &token), -1);
}

BOOST_AUTO_TEST_CASE(repeated_settle_timeouts_get_a_bounded_cooldown)
{
	BOOST_CHECK_EQUAL(BotSoak_SettleCooldown(0), 0);
	BOOST_CHECK_EQUAL(BotSoak_SettleCooldown(2), 0);
	BOOST_CHECK_EQUAL(BotSoak_SettleCooldown(3), 10000);
	BOOST_CHECK_EQUAL(BotSoak_SettleCooldown(8), 10000);
}

BOOST_AUTO_TEST_CASE(chain_clock_waits_for_observed_swing_or_times_out)
{
	const int tokens[] = { BOTSOAK_STEP_SWING, BOTSOAK_STEP_SWING_KICK };
	const int code = BotSoak_ChainCode(tokens, 2);
	botSoakChainClock_t clock = {};
	clock.waitingStep = clock.handledStep = -1;

	BOOST_CHECK_EQUAL(BotSoak_ChainClockTick(&clock, code, 200, 0, 0), 200);
	BOOST_CHECK_EQUAL(clock.waitingStep, 0);
	BOOST_CHECK_EQUAL(BotSoak_ChainClockTick(&clock, code, 300, 1, 0), 200);
	clock.observedAtStart = 1;
	clock.requested = 1;
	BOOST_CHECK_EQUAL(BotSoak_ChainClockTick(&clock, code, 350, 1, 0), 200);
	BOOST_CHECK_EQUAL(BotSoak_ChainClockTick(&clock, code, 400, 2, 0), 600);
	BOOST_CHECK_EQUAL(clock.waitingStep, -1);
	BOOST_CHECK(!clock.timedOut);
	BOOST_CHECK_EQUAL(BotSoak_ChainClockTick(&clock, code, 450, 2, 0), 600);
	BOOST_CHECK_EQUAL(clock.waitingStep, 1);
	BOOST_CHECK_EQUAL(BotSoak_ChainClockTick(&clock, code, 1650, 2, 0), 800);
	BOOST_CHECK(clock.timedOut);
	BOOST_CHECK_EQUAL(clock.waitingStep, -1);
}

BOOST_AUTO_TEST_CASE(downed_swing_waits_only_for_a_downed_target)
{
	const int tokens[] = { BOTSOAK_STEP_DOWN_SWING_L };
	const int code = BotSoak_ChainCode(tokens, 1);
	botSoakChainClock_t clock = {};
	clock.waitingStep = clock.handledStep = -1;

	BotSoak_ChainClockTick(&clock, code, 200, 0, 0);
	BOOST_CHECK_EQUAL(clock.waitingStep, -1);
	BotSoak_ChainClockTick(&clock, code, 250, 0, 1);
	BOOST_CHECK_EQUAL(clock.waitingStep, 0);
}

BOOST_AUTO_TEST_CASE(chain_clock_makes_bounded_progress_after_a_long_frame)
{
	const int tokens[] = { BOTSOAK_STEP_SWING };
	const int code = BotSoak_ChainCode(tokens, 1);
	botSoakChainClock_t clock = {};
	clock.waitingStep = clock.handledStep = -1;

	BOOST_CHECK_EQUAL(BotSoak_ChainClockTick(&clock, code, 1000, 0, 0), BOTSOAK_PRE_MS);
	BOOST_CHECK_EQUAL(clock.waitingStep, 0);
}

BOOST_AUTO_TEST_CASE(both_chain_clocks_reach_three_sampled_swings)
{
	const int steps[] = { BOTSOAK_STEP_SWING, BOTSOAK_STEP_SWING, BOTSOAK_STEP_SWING };
	const int code = BotSoak_ChainCode(steps, 3);
	botSoakChainClock_t clocks[2] = {};
	int observed[2] = {}, due[2] = {}, requestedSteps[2] = {};

	for (int slot = 0; slot < 2; slot++)
		clocks[slot].waitingStep = clocks[slot].handledStep = -1;
	for (int now = 0; now <= 5000 && (!clocks[0].completed || !clocks[1].completed); now += 50)
	{
		for (int slot = 0; slot < 2; slot++)
		{
			BotSoak_ChainClockTick(&clocks[slot], code, now, observed[slot], 0);
			BOOST_REQUIRE(!clocks[slot].timedOut);
			if (clocks[slot].waitingStep >= 0 && !clocks[slot].requested)
			{
				clocks[slot].observedAtStart = observed[slot];
				clocks[slot].requested = 1;
				due[slot] = now + 200 + slot * 50;
				requestedSteps[slot]++;
			}
			if (due[slot] && now >= due[slot])
			{
				observed[slot]++;
				due[slot] = 0;
			}
		}
	}
	BOOST_CHECK(clocks[0].completed && clocks[1].completed);
	BOOST_CHECK_EQUAL(requestedSteps[0], 3);
	BOOST_CHECK_EQUAL(requestedSteps[1], 3);
	BOOST_CHECK_EQUAL(observed[0], 3);
	BOOST_CHECK_EQUAL(observed[1], 3);
}

BOOST_AUTO_TEST_CASE(adaptive_saber_retries_only_until_a_move_is_observed)
{
	BOOST_CHECK(!BotSoak_AdaptiveSaberPress(399, 400, 0, 0));
	BOOST_CHECK(BotSoak_AdaptiveSaberPress(400, 400, 0, 0));
	BOOST_CHECK(!BotSoak_AdaptiveSaberPress(500, 400, 0, 0));
	BOOST_CHECK(BotSoak_AdaptiveSaberPress(600, 400, 0, 0));
	BOOST_CHECK(!BotSoak_AdaptiveSaberPress(600, 400, 1, 0));
	BOOST_CHECK(!BotSoak_AdaptiveSaberPress(600, 400, 0, 1));
	BOOST_CHECK(!BotSoak_AdaptiveSaberPress(1200, 400, 0, 0));
	BOOST_CHECK_EQUAL(BotSoak_AdaptiveSaberSwing(3, 1), 0);
	BOOST_CHECK_EQUAL(BotSoak_AdaptiveSaberSwing(3, 2), 1);
}

BOOST_AUTO_TEST_CASE(tosskick_varies_pitch_by_range_and_waits_for_bypass)
{
	float nearPitch, farPitch, speed;
	const float self[] = { 0.0f, 0.0f, 10.0f }, nearOrigin[] = { 0.0f, 64.0f, -100.0f };
	const float farOrigin[] = { 0.0f, 220.0f, 100.0f };
	int delay, trials[BOTSOAK_TOSS_OPTIONS] = {};
	const int steps[] = { BOTSOAK_STEP_TOSSKICK, BOTSOAK_STEP_SWING, BOTSOAK_STEP_TOSSKICK };
	const int code = BotSoak_ChainCode(steps, 3);
	botSoakInput_t input = {};

	BotSoak_TossParameters(0, BotSoak_TossPlanarDistance(self, nearOrigin), &nearPitch, &delay, &speed);
	BotSoak_TossParameters(0, BotSoak_TossPlanarDistance(self, farOrigin), &farPitch, &delay, &speed);
	BOOST_CHECK_LT(nearPitch, farPitch);
	BOOST_CHECK_EQUAL(delay, 0);
	BOOST_CHECK_EQUAL(speed, 120.0f);
	BotSoak_TossParameters(26, 64.0f, &nearPitch, &delay, &speed);
	BOOST_CHECK_EQUAL(delay, 200);
	BOOST_CHECK_EQUAL(speed, 480.0f);
	BOOST_CHECK(!BotSoak_TossBypassed(-1.0f, 0.0f, 80.0f, 40.0f));
	BOOST_CHECK(!BotSoak_TossBypassed(65.0f, 0.0f, 80.0f, 40.0f));
	BOOST_CHECK(!BotSoak_TossBypassed(1.0f, 25.0f, 80.0f, 40.0f));
	BOOST_CHECK(!BotSoak_TossBypassed(1.0f, -25.0f, 80.0f, 40.0f));
	BOOST_CHECK(!BotSoak_TossBypassed(1.0f, 0.0f, 47.0f, 40.0f));
	BOOST_CHECK(BotSoak_TossBypassed(1.0f, 24.0f, 48.0f, 40.0f));
	BOOST_CHECK(!BotSoak_TossKickWanted(299, 1, 1, 0));
	BOOST_CHECK(!BotSoak_TossKickWanted(900, 0, 1, 0));
	BOOST_CHECK(!BotSoak_TossKickWanted(900, 1, 0, 0));
	BOOST_CHECK(!BotSoak_TossKickWanted(900, 1, 1, 1));
	BOOST_CHECK(BotSoak_TossKickWanted(900, 1, 1, 0));
	BOOST_CHECK_EQUAL(BotSoak_TossExposure(1, 0, 0, 0), BOTSOAK_TOSS_EXPOSED_ATTACK);
	BOOST_CHECK_EQUAL(BotSoak_TossExposure(0, 1, 1, 1),
		BOTSOAK_TOSS_EXPOSED_DOWN | BOTSOAK_TOSS_EXPOSED_INFLIGHT | BOTSOAK_TOSS_EXPOSED_UNARMED);
	BOOST_CHECK(BotSoak_TossDirect(BOTSOAK_TOSS_DIRECT, BOTSOAK_TOSS_EXPOSED_ATTACK));
	BOOST_CHECK(BotSoak_TossDirect(BOTSOAK_TOSS_DIRECT, BOTSOAK_TOSS_EXPOSED_DOWN));
	BOOST_CHECK(!BotSoak_TossDirect(BOTSOAK_TOSS_DIRECT, 0));
	BOOST_CHECK(!BotSoak_TossDirect(0, BOTSOAK_TOSS_EXPOSED_ATTACK));
	BOOST_CHECK(BotSoak_TossCutThrough(1, -1, 0, 200));
	BOOST_CHECK(!BotSoak_TossCutThrough(0, -1, 1000, 0));
	BOOST_CHECK(!BotSoak_TossCutThrough(0, 100, 299, 200));
	BOOST_CHECK(BotSoak_TossCutThrough(0, 100, 300, 200));
	BOOST_CHECK_EQUAL(BotSoak_TossClearanceDistance(1, 64.0f), 64.0f);
	BOOST_CHECK_EQUAL(BotSoak_TossClearanceDistance(1, 300.0f), 256.0f);
	BOOST_CHECK_EQUAL(BotSoak_TossClearanceDistance(0, 64.0f), 256.0f);
	BOOST_CHECK_EQUAL(BotSoak_ChainCaps(code), BOTSOAK_CAP_THROW | BOTSOAK_CAP_STEER_THROW);
	BOOST_CHECK(BotSoak_ChainUsesToss(code));
	BOOST_CHECK(BotSoak_ChainUsesSaber(code));
	BotSoak_OptionInput(BOTSOAK_OPTIONS + code, BOTSOAK_PRE_MS, &input);
	BOOST_CHECK(input.toss && input.throwSaber && !input.kicking);
	BotSoak_OptionInput(BOTSOAK_OPTIONS + code, BOTSOAK_PRE_MS + 300, &input);
	BOOST_CHECK(input.toss && input.throwSaber && input.kicking);
	BOOST_CHECK_EQUAL(input.tossMs, 300);
	BotSoak_OptionInput(BOTSOAK_OPTIONS + code, BOTSOAK_PRE_MS + BOTSOAK_TOSS_STEP_MS, &input);
	BOOST_CHECK(!input.toss && !input.throwSaber);
	trials[0] = 1;
	BOOST_CHECK_NE(BotSoak_PickToss(trials, 0.0f), 0);
	BOOST_CHECK_EQUAL(BotSoak_PickToss(trials, 1.0f), BOTSOAK_TOSS_DIRECT);
	BotSoak_TossParameters(BOTSOAK_TOSS_DIRECT, 64.0f, &nearPitch, &delay, &speed);
	BOOST_CHECK_EQUAL(delay, 0);
	BOOST_CHECK_EQUAL(speed, 240.0f);
}

BOOST_AUTO_TEST_CASE(toss_chain_codes_support_eight_steps_without_overflow)
{
	int steps[BOTSOAK_CHAIN_MAX], decoded[BOTSOAK_CHAIN_MAX];
	for (int i = 0; i < BOTSOAK_CHAIN_MAX; i++)
		steps[i] = BOTSOAK_STEP_TOSSKICK;
	const int code = BotSoak_ChainCode(steps, BOTSOAK_CHAIN_MAX);
	BOOST_REQUIRE_GE(code, 0);
	BOOST_REQUIRE_EQUAL(BotSoak_ChainTokens(code, decoded), BOTSOAK_CHAIN_MAX);
	for (int i = 0; i < BOTSOAK_CHAIN_MAX; i++)
		BOOST_CHECK_EQUAL(decoded[i], steps[i]);
}

BOOST_AUTO_TEST_CASE(settle_timeout_records_each_bots_blockers)
{
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;
	const int bots[] = { 2, 5 }, legs[] = { 100, 250 };
	const float speeds[] = { 100.0f, 101.0f };
	const int blockers[] = {
		BotSoak_SettleBlockers(1, speeds[0], 0, legs[0]),
		BotSoak_SettleBlockers(0, speeds[1], 1, legs[1])
	};

	BOOST_CHECK_EQUAL(BotSoak_SettleBlockers(0, 100.0f, 0, 100), 0);
	BOOST_CHECK_EQUAL(blockers[0], BOTSOAK_SETTLE_AIRBORNE);
	BOOST_CHECK_EQUAL(blockers[1], BOTSOAK_SETTLE_MOVING | BOTSOAK_SETTLE_HAND | BOTSOAK_SETTLE_LEGS);
	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db,
		"CREATE TABLE arena_settle_timeout(run_id INTEGER,time_ms INTEGER,saber INTEGER,"
		"bot0 INTEGER,bot1 INTEGER,blockers0 INTEGER,blockers1 INTEGER,"
		"speed_sq0 REAL,speed_sq1 REAL,legs0 INTEGER,legs1 INTEGER)",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(BotSoak_RecordSettleSql(db, 23, 4567, 1, bots, blockers, speeds, legs), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT run_id,time_ms,bot0,bot1,blockers0,blockers1,speed_sq1,legs1 FROM arena_settle_timeout",
		-1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 23);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 1), 4567);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 2), 2);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 3), 5);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 4), blockers[0]);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 5), blockers[1]);
	BOOST_CHECK_EQUAL(sqlite3_column_double(stmt, 6), 101.0);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 7), 250);
	sqlite3_finalize(stmt);
	BOOST_CHECK_EQUAL(sqlite3_close(db), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(arena_events_record_abort_reason_and_trial_identity)
{
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;
	const int bots[] = { 3, 5 };

	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db,
		"CREATE TABLE arena_event(run_id INTEGER,time_ms INTEGER,pair_id INTEGER,state INTEGER,"
		"event TEXT,detail INTEGER,bot0 INTEGER,bot1 INTEGER,saber INTEGER,trial_time INTEGER)",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(BotSoak_RecordArenaEventSql(db, 23, 500, 2, 2, "abort_death", 1, bots, 0, 100),
		SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT run_id,time_ms,pair_id,event,detail,bot0,bot1,trial_time FROM arena_event",
		-1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 23);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 1), 500);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 2), 2);
	BOOST_CHECK_EQUAL(reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3)), "abort_death");
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 4), 1);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 5), 3);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 6), 5);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 7), 100);
	sqlite3_finalize(stmt);
	BOOST_CHECK_EQUAL(sqlite3_close(db), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(placement_records_lab_and_origin)
{
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;
	const float origin[] = { 12.5f, -4.0f, 64.0f };

	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db,
		"CREATE TABLE soak_placement(run_id INTEGER,time_ms INTEGER,client INTEGER,lab INTEGER,"
		"detail INTEGER,x REAL,y REAL,z REAL)", NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(BotSoak_RecordPlacementSql(db, 23, 500, 3, BOTSOAK_PLACEMENT_ROUTE, 42, origin),
		SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT client,lab,detail,x,y,z FROM soak_placement", -1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 3);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 1), BOTSOAK_PLACEMENT_ROUTE);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 2), 42);
	BOOST_CHECK_EQUAL(sqlite3_column_double(stmt, 3), 12.5);
	BOOST_CHECK_EQUAL(sqlite3_column_double(stmt, 4), -4.0);
	BOOST_CHECK_EQUAL(sqlite3_column_double(stmt, 5), 64.0);
	sqlite3_finalize(stmt);
	BOOST_CHECK_EQUAL(sqlite3_close(db), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(first_positive_hit_preserves_engine_order)
{
	botSoakFirstHit_t hit = { -1, -1, 0, -1 };

	BotSoak_FirstHitRecord(&hit, 1, 50, 0, 3);
	BOOST_CHECK_EQUAL(hit.targetSlot, -1);
	BotSoak_FirstHitRecord(&hit, 1, 100, 25, 4);
	BotSoak_FirstHitRecord(&hit, 0, 100, 30, 5);
	BOOST_CHECK_EQUAL(hit.targetSlot, 1);
	BOOST_CHECK_EQUAL(hit.elapsed, 100);
	BOOST_CHECK_EQUAL(hit.damage, 25);
	BOOST_CHECK_EQUAL(hit.mod, 4);
}

BOOST_AUTO_TEST_CASE(connector_outcomes_keep_both_route_identities)
{
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;
	const int from[] = { 101, 2001 }, to[] = { 202, 3002 };

	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db,
		"CREATE TABLE route_connector(run_id INTEGER,time_ms INTEGER,from_id INTEGER,from_at INTEGER,"
		"to_id INTEGER,to_at INTEGER,success INTEGER,soak_active INTEGER)", NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(BotSoak_RecordConnectorSql(db, 3, 500, from, to, 1, 0), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(BotSoak_RecordConnectorSql(db, 3, 900, from, to, 0, 1), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT from_id,from_at,to_id,to_at,success,soak_active FROM route_connector ORDER BY time_ms",
		-1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 101);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 1), 2001);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 2), 202);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 3), 3002);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 4), 1);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 5), 0);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 4), 0);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 5), 1);
	sqlite3_finalize(stmt);
	BOOST_CHECK_EQUAL(sqlite3_close(db), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(matchup_provenance_preserves_unknown_legacy_runs)
{
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;

	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db,
		"CREATE TABLE matchup_run(id INTEGER PRIMARY KEY);"
		"INSERT INTO matchup_run VALUES(1); INSERT INTO matchup_run VALUES(2);"
		"CREATE TABLE matchup_provenance(run_id INTEGER PRIMARY KEY,build TEXT NOT NULL,"
		"compiled TEXT NOT NULL,chain_base INTEGER NOT NULL,saber_context INTEGER NOT NULL,"
		"cohort TEXT NOT NULL)", NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(BotSoak_RecordProvenanceSql(db, 2, "abc123", "build time",
		BOTSOAK_CHAIN_TOKENS, 2, "arena-v4-unverified"), SQLITE_OK);
	BOOST_CHECK_NE(BotSoak_RecordProvenanceSql(db, 2, "different", "build time",
		BOTSOAK_CHAIN_TOKENS, 2, "arena-v4-unverified"), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT r.id,p.build,p.chain_base,p.saber_context,p.cohort FROM matchup_run r "
		"LEFT JOIN matchup_provenance p ON p.run_id=r.id ORDER BY r.id", -1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_type(stmt, 1), SQLITE_NULL);
	BOOST_CHECK_EQUAL(sqlite3_column_type(stmt, 2), SQLITE_NULL);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL((const char *)sqlite3_column_text(stmt, 1), "abc123");
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 2), BOTSOAK_CHAIN_TOKENS);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 3), 2);
	BOOST_CHECK_EQUAL((const char *)sqlite3_column_text(stmt, 4), "arena-v4-unverified");
	BOOST_CHECK_EQUAL(sqlite3_step(stmt), SQLITE_DONE);
	sqlite3_finalize(stmt);
	BOOST_CHECK_EQUAL(sqlite3_close(db), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(arena_cohort_does_not_seed_from_legacy_rows)
{
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;

	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db,
		"CREATE TABLE flipkick(dist_bin INTEGER,option INTEGER,n INTEGER);"
		"CREATE TABLE flipkick_v2(dist_bin INTEGER,option INTEGER,n INTEGER);"
		"CREATE TABLE flipkick_v3(dist_bin INTEGER,option INTEGER,n INTEGER);"
		"CREATE TABLE " BOTSOAK_KICK_TABLE "(dist_bin INTEGER,option INTEGER,n INTEGER);"
		"INSERT INTO flipkick VALUES(0,0,500); INSERT INTO flipkick_v2 VALUES(0,0,300);"
		"INSERT INTO flipkick_v3 VALUES(0,0,200);",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT n FROM " BOTSOAK_KICK_TABLE " WHERE dist_bin=0 AND option=0",
		-1, &stmt, NULL), SQLITE_OK);
	BOOST_CHECK_EQUAL(sqlite3_step(stmt), SQLITE_DONE);
	sqlite3_finalize(stmt);
	stmt = NULL;
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, "INSERT INTO " BOTSOAK_KICK_TABLE " VALUES(0,0,7)",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db, "SELECT n FROM flipkick UNION ALL SELECT n FROM flipkick_v2 "
		"UNION ALL SELECT n FROM flipkick_v3 UNION ALL SELECT n FROM "
		BOTSOAK_KICK_TABLE, -1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 500);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 300);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 200);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 7);
	sqlite3_finalize(stmt);
	BOOST_CHECK_EQUAL(sqlite3_close(db), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(route_entry_failures_are_atomic_with_bundled_sqlite)
{
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;
	const int start[] = { 1, 2, 3 }, node[] = { 4, 5 };
	const char *schema =
		"CREATE TABLE route_entry(map TEXT,sx INTEGER,sy INTEGER,sz INTEGER,nx INTEGER,ny INTEGER,"
		"option INTEGER,n INTEGER,ok INTEGER,ms INTEGER,nodes INTEGER,"
		"PRIMARY KEY(map,sx,sy,sz,nx,ny,option));"
		"CREATE TABLE route_entry_fail(map TEXT,sx INTEGER,sy INTEGER,sz INTEGER,nx INTEGER,ny INTEGER,"
		"option INTEGER,reason INTEGER,n INTEGER,PRIMARY KEY(map,sx,sy,sz,nx,ny,option,reason));";

	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, schema, NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, "BEGIN", NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(BotSoak_RecordEntrySql(db, "map", start, node, 2, 1, 100,
		BOTSOAK_ENTRY_REACHED, BOTSOAK_ENTRY_REACHED, BOTSOAK_ENTRY_NOSTART), SQLITE_OK);
	for (int i = 0; i < 2; i++)
		BOOST_REQUIRE_EQUAL(BotSoak_RecordEntrySql(db, "map", start, node, 2, 0, 150,
			BOTSOAK_ENTRY_TIMEOUT, BOTSOAK_ENTRY_REACHED, BOTSOAK_ENTRY_NOSTART), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(BotSoak_RecordEntrySql(db, "map", start, node, 2, 0, 50,
		BOTSOAK_ENTRY_NOSTART, BOTSOAK_ENTRY_REACHED, BOTSOAK_ENTRY_NOSTART), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, "COMMIT", NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT n,ok,ms,nodes FROM route_entry", -1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 3);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 1), 1);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 2), 400);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 3), 1);
	sqlite3_finalize(stmt);
	stmt = NULL;
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT reason,n FROM route_entry_fail ORDER BY reason", -1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), BOTSOAK_ENTRY_TIMEOUT);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 1), 2);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), BOTSOAK_ENTRY_NOSTART);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 1), 1);
	BOOST_CHECK_EQUAL(sqlite3_step(stmt), SQLITE_DONE);
	sqlite3_finalize(stmt);
	stmt = NULL;

	BOOST_REQUIRE_EQUAL(sqlite3_exec(db,
		"CREATE TRIGGER reject_failure BEFORE UPDATE ON route_entry_fail "
		"BEGIN SELECT RAISE(ABORT,'test failure'); END", NULL, NULL, NULL), SQLITE_OK);
	BOOST_CHECK_NE(BotSoak_RecordEntrySql(db, "map", start, node, 2, 0, 150,
		BOTSOAK_ENTRY_TIMEOUT, BOTSOAK_ENTRY_REACHED, BOTSOAK_ENTRY_NOSTART), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT n,ms FROM route_entry", -1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 3);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 1), 400);
	sqlite3_finalize(stmt);
	BOOST_CHECK_EQUAL(sqlite3_close(db), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(export_part_limits_include_headers_and_preserve_exact_boundaries)
{
	const size_t limit = BotSoak_ExportPartBytes(1);

	BOOST_CHECK_EQUAL(limit, 1000000u);
	BOOST_CHECK_EQUAL(BotSoak_ExportPartBytes(24), 24000000u);
	BOOST_CHECK_EQUAL(BotSoak_ExportPartBytes(0), BotSoak_ExportPartBytes(2000));
	BOOST_CHECK_EQUAL(BotSoak_ExportPartBytes(-1), BotSoak_ExportPartBytes(2000));
	BOOST_CHECK_EQUAL(BotSoak_ExportPartBytes(2001), BotSoak_ExportPartBytes(2000));
	BOOST_CHECK(!BotSoak_ExportNeedsPart(100, limit - 100, limit));
	BOOST_CHECK(BotSoak_ExportNeedsPart(100, limit - 99, limit));
	BOOST_CHECK(BotSoak_ExportNeedsPart(limit, 1, limit));
	BOOST_CHECK(BotSoak_ExportNeedsPart(limit + 1, 0, limit));
	BOOST_CHECK(BotSoak_ExportNeedsPart(100, (size_t)-1, limit));
}

static int OptionFor(int approach, int delayIndex, int lateralIndex)
{
	return (approach * BOTSOAK_DELAYS + delayIndex) * BOTSOAK_LATERALS + lateralIndex;
}

BOOST_AUTO_TEST_CASE(arena_lab_scheduling_balances_active_pairs_and_alternates_ties)
{
	BOOST_CHECK_EQUAL(BotSoak_PreferSaber(0, 0, 0), 0);
	BOOST_CHECK_EQUAL(BotSoak_PreferSaber(0, 0, 1), 1);
	BOOST_CHECK_EQUAL(BotSoak_PreferSaber(1, 0, 0), 1);
	BOOST_CHECK_EQUAL(BotSoak_PreferSaber(0, 1, 1), 0);
	BOOST_CHECK_EQUAL(BotSoak_PreferSaber(2, 1, 0), 1);
	BOOST_CHECK_EQUAL(BotSoak_PreferSaber(1, 2, 1), 0);
}

BOOST_AUTO_TEST_CASE(soak_trials_ignore_combat_handicaps_only_while_active)
{
	BOOST_CHECK(BotSoak_IgnoreCombatHandicaps(1, 0, 0));
	BOOST_CHECK(BotSoak_IgnoreCombatHandicaps(0, 1, 0));
	BOOST_CHECK(BotSoak_IgnoreCombatHandicaps(0, 0, 1));
	BOOST_CHECK(!BotSoak_IgnoreCombatHandicaps(0, 0, 0));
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

BOOST_AUTO_TEST_CASE(kicks_fill_forward_baselines_before_variations)
{
	static botSoakStat_t stats[BOTSOAK_OPTIONS];
	const int direct = OptionFor(BOTSOAK_APPROACH_W, 0, 0);
	int i, trial;

	for (trial = 0; trial < 4 * BOTSOAK_BASELINE_TRIALS; trial++)
	{
		const int picked = BotSoak_PickKick(stats, 0.0f, (trial % 7) / 7.0f);

		BOOST_REQUIRE_EQUAL(BotSoak_KickStage(picked), 0);
		BotSoak_Record(&stats[picked], picked == direct ? 20 : 0, 0);
	}
	for (trial = 0; trial < 8 * BOTSOAK_BASELINE_TRIALS; trial++)
	{
		const int picked = BotSoak_PickKick(stats, 0.0f, (trial % 7) / 7.0f);

		BOOST_REQUIRE_EQUAL(BotSoak_KickStage(picked), 1);
		BotSoak_Record(&stats[picked], 0, 0);
	}
	/* past the baselines the proven kick wins over everything untried */
	BOOST_CHECK_EQUAL(BotSoak_PickKick(stats, 0.5f, 0.5f), direct);
	i = BotSoak_PickKick(stats, 0.0f, 0.99f);
	BOOST_CHECK_EQUAL(stats[i].n, 0);
}

BOOST_AUTO_TEST_CASE(saber_starts_with_forward_attacks_and_plain_counters)
{
	static botSoakStat_t attacks[BOTSOAK_ATTACKS], replies[BOTSOAK_SABER_OPTIONS];
	float unit[2 * BOTSOAK_ATK_FACTORS] = { 0.0f };	/* exploring */
	int level[BOTSOAK_ATK_FACTORS], trial;
	botSoakSaber_t reply;

	BotSoak_AttackDecode(BotSoak_PickAttack(attacks, unit), level);
	BOOST_CHECK_EQUAL(level[BOTSOAK_ATK_FOOTING], 0);
	BotSoak_Record(&attacks[0], 0, 0);
	BotSoak_AttackDecode(BotSoak_PickAttack(attacks, unit), level);
	BOOST_CHECK_EQUAL(level[BOTSOAK_ATK_FOOTING], 1);
	for (trial = 0; trial < BOTSOAK_SABER_BASELINE; trial++)
	{
		const int picked = BotSoak_PickReply(replies, 0.0f, 0.99f);

		BotSoak_SaberOption(picked, &reply);
		BOOST_REQUIRE_EQUAL(reply.response, BOTSOAK_SABER_COUNTER);
		BotSoak_Record(&replies[picked], 0, 0);
	}
	BotSoak_SaberOption(BotSoak_PickReply(replies, 0.0f, 0.99f), &reply);
	BOOST_CHECK_NE(reply.response, BOTSOAK_SABER_COUNTER);
}

BOOST_AUTO_TEST_CASE(controlled_comparisons_vary_only_the_requested_delay_and_swing)
{
	botSoakSaber_t reply;
	botSoakInput_t input;
	const int delays[] = { 0, 100, 200, 350, 50 };

	for (int delay = 0; delay < BOTSOAK_CONTROLLED_DELAYS; delay++)
	{
		if (delay < BOTSOAK_SABER_DELAYS)
		{
			const int kick = BotSoak_ControlledKick(delay);

			BOOST_CHECK(BotSoak_KickValid(kick));
			BOOST_CHECK_EQUAL(BotSoak_OptionApproach(kick), BOTSOAK_APPROACH_W);
			BOOST_CHECK_EQUAL(BotSoak_OptionLateral(kick), 0);
			BOOST_CHECK_EQUAL(BotSoak_OptionKickDelay(kick), delay * 100);
			BotSoak_OptionInput(kick, BOTSOAK_PRE_MS + delay * 100, &input);
			BOOST_CHECK(input.kicking);
		}
		for (int swing = 0; swing < BOTSOAK_SABER_SWINGS; swing++)
		{
			BotSoak_SaberOption(BotSoak_ControlledReply(delay, swing), &reply);
			BOOST_CHECK_EQUAL(reply.response, BOTSOAK_SABER_COUNTER);
			BOOST_CHECK_EQUAL(reply.delayMs, delays[delay]);
			BOOST_CHECK_EQUAL(reply.swing, swing);
		}
	}
}

BOOST_AUTO_TEST_CASE(match_queue_reserves_room_for_all_active_pairs)
{
	BOOST_CHECK(BotSoak_MatchQueueCanStart(119, 128, 8));
	BOOST_CHECK(!BotSoak_MatchQueueCanStart(120, 128, 8));
	BOOST_CHECK(!BotSoak_MatchQueueCanStart(128, 128, 8));
}

BOOST_AUTO_TEST_CASE(wilson_bound_rewards_more_evidence)
{
	BOOST_CHECK_EQUAL(BotSoak_WilsonLower(0, 0), 0.0f);
	BOOST_CHECK_LT(BotSoak_WilsonLower(3, 3), BotSoak_WilsonLower(90, 100));
}

BOOST_AUTO_TEST_CASE(throw_view_flips_along_the_line_and_keys_keep_heading_to_goal)
{
	const float far[3] = { 10.0f, 130.0f, 250.0f };
	botSoakThrow_t flip = { BOTSOAK_THROW_FLIP, 100, 0.0f, 3600.0f, 0 };
	int forward, right;

	BOOST_CHECK_EQUAL(BotSoak_ThrowAimYaw(&flip, 50, 90.0f, far), 90.0f);
	BOOST_CHECK_EQUAL(BotSoak_ThrowAimYaw(&flip, 150, 90.0f, far), 270.0f);

	BotSoak_GoalMove(90.0f, 270.0f, 127, &forward, &right);	/* looking behind */
	BOOST_CHECK_EQUAL(forward, -127);
	BOOST_CHECK_EQUAL(right, 0);
	BotSoak_GoalMove(90.0f, 0.0f, 127, &forward, &right);	/* goal on the left */
	BOOST_CHECK_EQUAL(forward, 0);
	BOOST_CHECK_EQUAL(right, -127);
}

BOOST_AUTO_TEST_CASE(throw_view_turns_the_short_way)
{
	BOOST_CHECK_EQUAL(BotSoak_TurnToward(170.0f, -170.0f, 5.0f), 175.0f);
	BOOST_CHECK_EQUAL(BotSoak_TurnToward(0.0f, 20.0f, 90.0f), 20.0f);
}

BOOST_AUTO_TEST_CASE(throw_picker_skips_duplicate_options_and_learns_survival)
{
	static botSoakThrowStat_t stats[BOTSOAK_THROW_OPTIONS];
	botSoakThrow_t t;
	int i, good = -1;

	for (i = 0; i < BOTSOAK_THROW_BASE; i++)
	{
		const int picked = BotSoak_PickThrow(stats, 0.0f);

		if (!BotSoak_ThrowOption(i, &t))
			continue;
		BOOST_REQUIRE(BotSoak_ThrowOption(picked, &t));
		BOOST_REQUIRE_EQUAL(stats[picked].n, 0);
		good = picked;
		stats[picked].n = 20;
		stats[picked].score = 20 * BotSoak_ThrowScore(500, 0, 0.0f);
	}
	/* best, but below the proven score that would unlock untried refinements */
	stats[good].score = 20 * BotSoak_ThrowScore(3000, 0, 0.0f);
	BOOST_CHECK_EQUAL(BotSoak_PickThrow(stats, 0.5f), good);
}

BOOST_AUTO_TEST_CASE(route_entry_offsets_sit_behind_or_beside_the_start)
{
	float x, y;

	BotSoak_EntryOffset(0, 0.0f, &x, &y);
	BOOST_CHECK_EQUAL(x, 0.0f);
	BotSoak_EntryOffset(1, 0.0f, &x, &y);	/* 48 behind a route heading +x */
	BOOST_CHECK_CLOSE(x, -48.0f, 0.01f);
	BOOST_CHECK_SMALL(y, 0.01f);
	BOOST_CHECK_EQUAL(BotSoak_Octant(-90.0f), 6);
	BOOST_CHECK_EQUAL(BotSoak_Cell(-1.0f), -1);
}

BOOST_AUTO_TEST_CASE(saber_options_are_dense_without_repeats)
{
	botSoakSaber_t a, b;

	for (int i = 0; i < BOTSOAK_SABER_OPTIONS; i++)
		for (int j = 0; j < i; j++)
		{
			BotSoak_SaberOption(i, &a);
			BotSoak_SaberOption(j, &b);
			BOOST_REQUIRE(a.response != b.response || a.delayMs != b.delayMs || a.swing != b.swing);
		}
	BotSoak_SaberOption(BOTSOAK_SABER_OPTIONS - 1, &a);
	BOOST_CHECK_EQUAL(a.response, BOTSOAK_SABER_SIDE_COUNTER);
	BOOST_CHECK_EQUAL(a.delayMs, 350);
}

BOOST_AUTO_TEST_CASE(saber_defender_evades_then_counters_without_vertical_or_jump)
{
	botSoakSaber_t s = { BOTSOAK_SABER_BACK_COUNTER, 100, 0 };
	botSoakSaberInput_t in;
	const int start = BOTSOAK_SABER_ATTACK_MS + 100;

	BotSoak_DefenderInput(&s, 1, start - 1, &in);
	BOOST_CHECK_EQUAL(in.forward, 0);
	BotSoak_DefenderInput(&s, 1, start, &in);
	BOOST_CHECK_EQUAL(in.forward, -127);
	BOOST_CHECK(!in.attack);
	BotSoak_DefenderInput(&s, 1, start + BOTSOAK_SABER_EVADE_MS, &in);
	BOOST_CHECK(in.attack);
	BOOST_CHECK_NE(in.right, 0);
	s.response = BOTSOAK_SABER_SIDE;
	BotSoak_DefenderInput(&s, -1, start + BOTSOAK_SABER_EVADE_MS, &in);
	BOOST_CHECK(!in.attack);
}

BOOST_AUTO_TEST_CASE(route_variants_explore_then_need_proof_over_the_recording)
{
	int n[BOTSOAK_VARIANTS] = { 0 };
	int ok[BOTSOAK_VARIANTS] = { 0 };
	int i;

	BOOST_CHECK(!BotSoak_HopSeeded(0, 300.0f, 0));
	BOOST_CHECK(BotSoak_HopSeeded(1, 300.0f, 0));
	BOOST_CHECK(BotSoak_HopSeeded(0, 100.0f, 0));
	BOOST_CHECK(BotSoak_HopSeeded(0, 300.0f, 100));

	n[0] = 1;
	BOOST_CHECK_EQUAL(BotSoak_PickVariant(n, ok, 1), 1);

	/* A perfect variant is ignored until the recording itself has enough tries. */
	n[0] = BOTSOAK_VARIANT_MIN_TRIALS - 1;
	n[3] = ok[3] = 10;
	BOOST_CHECK_EQUAL(BotSoak_PickVariant(n, ok, 0), 0);

	n[0] = 10;
	ok[0] = 5;
	BOOST_CHECK_EQUAL(BotSoak_PickVariant(n, ok, 0), 3);

	for (i = 0; i < BOTSOAK_VARIANTS; i++)
		ok[i] = 0;
	ok[0] = 10;
	BOOST_CHECK_EQUAL(BotSoak_PickVariant(n, ok, 0), 0);
}

BOOST_AUTO_TEST_CASE(throws_never_walk_and_raise_pitch_only_once_proven)
{
	static botSoakThrowStat_t stats[BOTSOAK_THROW_OPTIONS];
	botSoakThrow_t t;
	const int walkOption = 1;
	const int raised = BOTSOAK_THROW_BASE;	/* option 0 with the first pitch step */

	BOOST_CHECK(!BotSoak_ThrowOption(walkOption, &t));
	BOOST_CHECK(!BotSoak_ThrowEligible(stats, raised));
	stats[0].n = BOTSOAK_PROVEN_TRIALS;
	stats[0].score = BOTSOAK_PROVEN_TRIALS * 1.0f;
	BOOST_CHECK(BotSoak_ThrowEligible(stats, raised));
	BOOST_CHECK(!BotSoak_ThrowEligible(stats, raised + BOTSOAK_THROW_BASE));
	BOOST_REQUIRE(BotSoak_ThrowOption(raised, &t));
	BOOST_CHECK_LT(t.pitch, 0.0f);	/* negative pitch looks up */
}

BOOST_AUTO_TEST_CASE(throw_aim_offsets_reach_sideways_and_behind)
{
	botSoakThrow_t t;
	int behind = 0, side = 0, i;

	for (i = 0; i < BOTSOAK_THROW_BASE; i++)
		if (BotSoak_ThrowOption(i, &t) && t.pattern == BOTSOAK_THROW_HOLD)
		{
			behind += t.offset == 180.0f;
			side += t.offset == 90.0f;
		}
	BOOST_CHECK_GT(behind, 0);
	BOOST_CHECK_GT(side, 0);
}

BOOST_AUTO_TEST_CASE(throw_blade_is_pulled_home_before_corners)
{
	int n[BOTSOAK_CORNER_OPTIONS] = { 3, 3, 0, 3 };
	int ok[BOTSOAK_CORNER_OPTIONS] = { 1, 3, 0, 2 };

	BOOST_CHECK(!BotSoak_CornerRecall(600.0f, 300.0f, 350));
	BOOST_CHECK(BotSoak_CornerRecall(200.0f, 300.0f, 350));

	BOOST_CHECK_EQUAL(BotSoak_PickCorner(n, ok, 0.5f), 2);
	n[2] = 3;
	BOOST_CHECK_EQUAL(BotSoak_PickCorner(n, ok, 0.5f), 1);
}

BOOST_AUTO_TEST_CASE(throw_isolation_requires_exactly_the_requested_throw_level)
{
	BOOST_CHECK(!BotSoak_ThrowLevelAllowed(2, 3));
	BOOST_CHECK(BotSoak_ThrowLevelAllowed(3, 3));
	BOOST_CHECK(!BotSoak_ThrowLevelAllowed(4, 3));
}

BOOST_AUTO_TEST_CASE(run_keys_keep_full_speed_on_diagonals)
{
	int forward, right;

	BotSoak_GoalMove(45.0f, 0.0f, 127, &forward, &right);
	BOOST_CHECK_EQUAL(forward, 127);
	BOOST_CHECK_EQUAL(right, -127);
}

BOOST_AUTO_TEST_CASE(kick_footing_changes_halt_and_reverse_and_wait_for_base_results)
{
	const int base = OptionFor(BOTSOAK_APPROACH_W, 2, 0);	/* kick 200ms in */
	const int halt = BOTSOAK_KICK_HALT_BEFORE * BOTSOAK_KICK_BASE + base;
	const int reverse = BOTSOAK_KICK_REVERSE_BEFORE * BOTSOAK_KICK_BASE + base;
	const int before = BOTSOAK_PRE_MS + 200 - BOTSOAK_HALT_MS;
	static botSoakStat_t stats[BOTSOAK_OPTIONS];
	botSoakInput_t in;
	int i;

	BotSoak_OptionInput(halt, before, &in);
	BOOST_CHECK_EQUAL(in.forward, 0);
	BotSoak_OptionInput(reverse, before, &in);
	BOOST_CHECK_EQUAL(in.forward, -127);
	for (i = 0; i < 200; i++)
		BOOST_REQUIRE_EQUAL(BotSoak_OptionMod(BotSoak_PickKick(stats, 0.0f, i / 200.0f)), BOTSOAK_KICK_PLAIN);
}

BOOST_AUTO_TEST_CASE(attack_factors_unlock_with_experience)
{
	static botSoakStat_t stats[BOTSOAK_ATTACKS];
	float unit[2 * BOTSOAK_ATK_FACTORS];
	int level[BOTSOAK_ATK_FACTORS], i;

	for (i = 0; i < 2 * BOTSOAK_ATK_FACTORS; i++)
		unit[i] = 0.99f;
	BotSoak_AttackDecode(BotSoak_PickAttack(stats, unit), level);
	BOOST_CHECK_EQUAL(level[BOTSOAK_ATK_YAW], 0);
	BOOST_CHECK_EQUAL(level[BOTSOAK_ATK_MOTION], 0);
	for (i = 0; i < BOTSOAK_ATK_FACTORS; i++)
		unit[i * 2] = 0.0f;	/* explore */
	stats[0].n = 100;
	BotSoak_AttackDecode(BotSoak_PickAttack(stats, unit), level);
	for (i = 0; i < BOTSOAK_ATK_FACTORS; i++)
		BOOST_CHECK_EQUAL(level[i], BotSoak_AttackLevels(i) - 1);
	BOOST_CHECK_EQUAL(BotSoak_AttackEncode(level), BOTSOAK_ATTACKS - 1);
}

BOOST_AUTO_TEST_CASE(attacker_aim_mirrors_with_the_swing_and_footing_can_reverse)
{
	int level[BOTSOAK_ATK_FACTORS] = { 0 };
	float yawRight, yawLeft, pitch;
	int code;

	level[BOTSOAK_ATK_YAW] = 1;
	code = BotSoak_AttackEncode(level);
	BotSoak_AttackerAim(0, code, 0, &yawRight, &pitch);
	BotSoak_AttackerAim(1, code, 0, &yawLeft, &pitch);
	BOOST_CHECK_NE(yawRight, 0.0f);
	BOOST_CHECK_EQUAL(yawRight, -yawLeft);
	/* out and back in: footing 11 */
	BOOST_CHECK_EQUAL(BotSoak_AttackForward(11, 400), 127);
	BOOST_CHECK_EQUAL(BotSoak_AttackForward(11, 600), -127);
	BOOST_CHECK_EQUAL(BotSoak_AttackForward(11, 800), 127);
}

BOOST_AUTO_TEST_CASE(kick_responses_open_only_once_their_base_kick_is_exhausted)
{
	static botSoakStat_t stats[BOTSOAK_OPTIONS];
	const int base = OptionFor(BOTSOAK_APPROACH_W, 0, 0);
	const int pk = base + BOTSOAK_KICK_PK * BOTSOAK_KICK_BASE;
	const int ptk = base + BOTSOAK_KICK_PTK * BOTSOAK_KICK_BASE;

	BOOST_CHECK(BotSoak_KickValid(pk));
	stats[base].n = BOTSOAK_RESPONSE_TRIALS - 1;
	BOOST_CHECK(!BotSoak_KickUnlocked(stats, pk, BOTSOAK_CAP_PULL | BOTSOAK_CAP_THROW));
	stats[base].n = BOTSOAK_RESPONSE_TRIALS;
	BOOST_CHECK(BotSoak_KickUnlocked(stats, pk, BOTSOAK_CAP_PULL));
	BOOST_CHECK(!BotSoak_KickUnlocked(stats, pk, 0));
	BOOST_CHECK(!BotSoak_KickUnlocked(stats, ptk, BOTSOAK_CAP_PULL));
	BOOST_CHECK(BotSoak_KickUnlocked(stats, ptk, BOTSOAK_CAP_PULL | BOTSOAK_CAP_THROW));
}

BOOST_AUTO_TEST_CASE(pk_pulls_once_before_the_kick)
{
	const int base = OptionFor(BOTSOAK_APPROACH_W, 0, 0);
	botSoakInput_t in;

	BotSoak_OptionInput(base + BOTSOAK_KICK_PK * BOTSOAK_KICK_BASE, 100, &in);
	BOOST_CHECK(in.pull && !in.kicking);
	BotSoak_OptionInput(base + BOTSOAK_KICK_PK * BOTSOAK_KICK_BASE, 200, &in);
	BOOST_CHECK(!in.pull && in.kicking);
	BotSoak_OptionInput(base + BOTSOAK_KICK_SABER * BOTSOAK_KICK_BASE, 250, &in);
	BOOST_CHECK(in.swing && !in.kicking);
}

BOOST_AUTO_TEST_CASE(route_entries_try_the_exact_start_then_spread_from_working_offsets)
{
	int n[BOTSOAK_ENTRY_OFFSETS] = { 0 }, ok[BOTSOAK_ENTRY_OFFSETS] = { 0 };
	unsigned char blocked[BOTSOAK_ENTRY_OFFSETS] = { 0 };
	int i;

	BOOST_CHECK_EQUAL(BotSoak_PickEntry(n, ok, blocked, 0.9f, 0.2f, 0.9f), 0);
	n[0] = BOTSOAK_ENTRY_TRIALS;
	for (i = 0; i < 1000; i++)
		BOOST_REQUIRE(BotSoak_PickEntry(n, ok, blocked, (i % 97) / 97.0f, 0.2f, 0.9f) < BOTSOAK_ENTRY_BASE_OFFSETS);
	for (i = 0; i < BOTSOAK_ENTRY_BASE_OFFSETS; i++)
		n[i] = BOTSOAK_ENTRY_TRIALS;
	ok[4] = 2;
	ok[0] = 1;
	/* neighbours of option 4 (13 + 2 * 3, +1) open once it has worked */
	BOOST_CHECK_EQUAL(BotSoak_PickEntry(n, ok, blocked, 0.0f, 0.2f, 0.9f), 19);
	blocked[19] = 1;
	BOOST_CHECK_EQUAL(BotSoak_PickEntry(n, ok, blocked, 0.0f, 0.2f, 0.9f), 20);
	n[19] = n[20] = BOTSOAK_ENTRY_TRIALS;
	BOOST_CHECK_EQUAL(BotSoak_PickEntry(n, ok, blocked, 0.0f, 0.2f, 0.9f), 4);
}

static void FillChain(botSoakChain_t *table, int bin, const int *tokens, int length, int n, int dealt, int taken)
{
	botSoakChain_t *chain = BotSoak_ChainFind(table, bin, BotSoak_ChainCode(tokens, length), 1);

	BOOST_REQUIRE(chain);
	chain->stat.n = n;
	chain->stat.dealt = dealt;
	chain->stat.taken = taken;
}

BOOST_AUTO_TEST_CASE(chain_codes_round_trip_for_every_length_up_to_eight)
{
	int tokens[BOTSOAK_CHAIN_MAX], back[BOTSOAK_CHAIN_MAX], length, i, last = -1;

	for (length = 1; length <= BOTSOAK_CHAIN_MAX; length++)
	{
		for (i = 0; i < length; i++)
			tokens[i] = (i * 3 + length) % BOTSOAK_CHAIN_TOKENS;
		const int code = BotSoak_ChainCode(tokens, length);

		BOOST_CHECK(code > last);
		last = code;
		BOOST_REQUIRE_EQUAL(BotSoak_ChainTokens(code, back), length);
		for (i = 0; i < length; i++)
			BOOST_CHECK_EQUAL(back[i], tokens[i]);
	}
	BOOST_CHECK_EQUAL(BotSoak_ChainTokens(BotSoak_ChainOffset(BOTSOAK_CHAIN_MAX + 1), back), 0);
}

BOOST_AUTO_TEST_CASE(chain_inputs_play_each_step_in_order_and_the_trial_covers_them)
{
	const int tokens[8] = { BOTSOAK_STEP_PULLKICK, BOTSOAK_STEP_PUSHKICK, BOTSOAK_STEP_PTK,
		BOTSOAK_STEP_THROW, BOTSOAK_STEP_SWING, BOTSOAK_STEP_SWING_KICK, BOTSOAK_STEP_FLIPKICK,
		BOTSOAK_STEP_PULLKICK };
	const int code = BotSoak_ChainCode(tokens, 8);
	botSoakInput_t in;
	int pulls = 0, pushes = 0, throws = 0, swings = 0, kicks = 0, t;

	BOOST_CHECK_EQUAL(BotSoak_ChainCaps(code), BOTSOAK_CAP_PULL | BOTSOAK_CAP_PUSH | BOTSOAK_CAP_THROW);
	BOOST_CHECK(BotSoak_ChainUsesSaber(code));
	BOOST_CHECK(!BotSoak_ChainUsesSaber(BotSoak_ChainCode(tokens, 2)));
	BOOST_CHECK(BotSoak_ChainTrialMs(code) > 3 * BOTSOAK_TRIAL_MS);
	BOOST_CHECK_EQUAL(BotSoak_ChainTrialMs(BotSoak_ChainCode(tokens, 1)), BOTSOAK_TRIAL_MS);
	for (t = 0; t < BotSoak_ChainTrialMs(code); t += 10)
	{
		BotSoak_OptionInput(BOTSOAK_OPTIONS + code, t, &in);
		pulls += in.pull;
		pushes += in.push;
		throws += in.throwSaber;
		swings += in.swing;
		kicks += in.kicking;
	}
	BOOST_CHECK_EQUAL(pulls * 10, 3 * BOTSOAK_PULL_MS);	/* pullkick, ptk, pullkick */
	BOOST_CHECK_EQUAL(pushes * 10, BOTSOAK_PULL_MS);
	BOOST_CHECK_EQUAL(throws * 10, 2 * 100);			/* ptk, throw */
	BOOST_CHECK(swings > 0 && kicks > 0);
	/* the final step is still scripted inside the trial */
	BotSoak_OptionInput(BOTSOAK_OPTIONS + code, BotSoak_ChainTrialMs(code) - BOTSOAK_TRIAL_SETTLE_MS - 10, &in);
	BOOST_CHECK(in.pull || in.kicking);
}

BOOST_AUTO_TEST_CASE(chains_lengthen_only_from_exhausted_viable_chains_and_respect_caps)
{
	static botSoakChain_t table[BOTSOAK_CHAIN_SLOTS];
	static botSoakStat_t kick[BOTSOAK_OPTIONS];
	const int all = BOTSOAK_CAP_PULL | BOTSOAK_CAP_PUSH | BOTSOAK_CAP_THROW;
	const int pk[1] = { BOTSOAK_STEP_PULLKICK };
	const int pkpk[2] = { BOTSOAK_STEP_PULLKICK, BOTSOAK_STEP_PULLKICK };
	int tokens[BOTSOAK_CHAIN_MAX], i, code;

	BOOST_CHECK_EQUAL(BotSoak_PickChain(table, kick, 0, all, 0.0f), -1);
	kick[0].n = BOTSOAK_RESPONSE_TRIALS;
	/* with no pull, push or throw only flipkick, saber and saber+flipkick are open */
	for (i = 0; i < 20; i++)
	{
		code = BotSoak_PickChain(table, kick, 0, 0, i / 20.0f);
		BOOST_REQUIRE(code >= 0 && code < BOTSOAK_CHAIN_TOKENS);
		BOOST_CHECK(!BotSoak_StepCaps(code));
	}
	for (i = 0; i < BOTSOAK_CHAIN_TOKENS; i++)
		FillChain(table, 0, &i, 1, i == BOTSOAK_STEP_PULLKICK ? BOTSOAK_CHAIN_TRIALS : BOTSOAK_CHAIN_TRIALS - 1,
			10, 5);
	/* unfinished chains come first */
	code = BotSoak_PickChain(table, kick, 0, all, 0.0f);
	BOOST_REQUIRE_EQUAL(BotSoak_ChainTokens(code, tokens), 1);
	BOOST_CHECK(tokens[0] != BOTSOAK_STEP_PULLKICK);
	for (i = 0; i < BOTSOAK_CHAIN_TOKENS; i++)
		FillChain(table, 0, &i, 1, BOTSOAK_CHAIN_TRIALS, i == BOTSOAK_STEP_PULLKICK ? 10 : 0, 5);
	/* only the viable pullkick is extended, by every step */
	for (i = 0; i < 40; i++)
	{
		code = BotSoak_PickChain(table, kick, 0, all, i / 40.0f);
		BOOST_REQUIRE_EQUAL(BotSoak_ChainTokens(code, tokens), 2);
		BOOST_CHECK_EQUAL(tokens[0], BOTSOAK_STEP_PULLKICK);
	}
	FillChain(table, 0, pkpk, 2, BOTSOAK_CHAIN_TRIALS, 10, 5);
	BOOST_CHECK(BotSoak_ChainFind(table, 0, BotSoak_ChainCode(pk, 1), 0));
	BOOST_CHECK(!BotSoak_ChainFind(table, 1, BotSoak_ChainCode(pk, 1), 0));
}

BOOST_AUTO_TEST_CASE(knockdown_followups_act_only_on_a_downed_enemy)
{
	const int tokens[3] = { BOTSOAK_STEP_PUSH, BOTSOAK_STEP_DOWN_SWING_R, BOTSOAK_STEP_DOWN_KICK };
	const int code = BotSoak_ChainCode(tokens, 3);
	botSoakInput_t up, down;
	int upSwing = 0, downSwing = 0, upKick = 0, downKick = 0, pushes = 0, t;

	BOOST_CHECK_EQUAL(BotSoak_ChainCaps(code), BOTSOAK_CAP_PUSH);
	BOOST_CHECK(!BotSoak_ChainUsesSaber(BotSoak_ChainCode(tokens, 1)));
	BOOST_CHECK(BotSoak_ChainUsesSaber(code));
	for (t = 0; t < BotSoak_ChainTrialMs(code); t += 10)
	{
		memset(&up, 0, sizeof(up));
		memset(&down, 0, sizeof(down));
		down.enemyDown = 1;
		BotSoak_OptionInput(BOTSOAK_OPTIONS + code, t, &up);
		BotSoak_OptionInput(BOTSOAK_OPTIONS + code, t, &down);
		pushes += up.push;
		upSwing += up.swing;
		downSwing += down.swing;
		upKick += up.kicking;
		downKick += down.kicking;
	}
	BOOST_CHECK(pushes > 0);
	BOOST_CHECK_EQUAL(upSwing, 0);
	BOOST_CHECK_EQUAL(upKick, 0);
	BOOST_CHECK(downSwing > 0);
	BOOST_CHECK(downKick > 0);
}

BOOST_AUTO_TEST_CASE(follow_ups_never_open_a_chain_and_legacy_codes_recode)
{
	static botSoakChain_t table[BOTSOAK_CHAIN_SLOTS];
	static botSoakStat_t kick[BOTSOAK_OPTIONS];
	const int legacy[3] = { BOTSOAK_STEP_PULLKICK, BOTSOAK_STEP_SWING, BOTSOAK_STEP_SWING_KICK };
	int i, offset = 7 + 49, value = 0, back[BOTSOAK_CHAIN_MAX], code;

	kick[0].n = BOTSOAK_RESPONSE_TRIALS;
	for (i = 0; i < 200; i++)
	{
		code = BotSoak_PickChain(table, kick, 0, BOTSOAK_CAP_PULL | BOTSOAK_CAP_PUSH | BOTSOAK_CAP_THROW, i / 200.0f);
		BOOST_REQUIRE(code >= 0);
		if (code < BOTSOAK_CHAIN_TOKENS)
			BOOST_CHECK(!BotSoak_StepIsFollowup(code));
	}
	for (i = 0; i < 3; i++)
		value = value * 7 + legacy[i];
	code = BotSoak_LegacyChainCode(offset + value);
	BOOST_REQUIRE_EQUAL(BotSoak_ChainTokens(code, back), 3);
	for (i = 0; i < 3; i++)
		BOOST_CHECK_EQUAL(back[i], legacy[i]);
	BOOST_CHECK_EQUAL(BotSoak_LegacyChainCode(-1), -1);
}

BOOST_AUTO_TEST_CASE(recoveries_follow_the_followup_and_drop_losers)
{
	botSoakStat_t stats[BOTSOAK_RECOVERIES] = {};
	botSoakInput_t in;
	const int swing[1] = { BOTSOAK_STEP_DOWN_SWING_L };
	int i;

	BOOST_CHECK_EQUAL(BotSoak_RecoveryContext(BOTSOAK_OPTIONS + BotSoak_ChainCode(swing, 1)), BOTSOAK_RCTX_SWING);
	BOOST_CHECK_EQUAL(BotSoak_RecoveryContext(0), BOTSOAK_RCTX_NONE);
	/* rolls need something to roll away from, and push needs the power */
	BOOST_CHECK(!BotSoak_RecoveryEligible(BOTSOAK_RECOVER_ROLL_LEFT, BOTSOAK_RCTX_NONE, BOTSOAK_CAP_PUSH));
	BOOST_CHECK(BotSoak_RecoveryEligible(BOTSOAK_RECOVER_ROLL_LEFT, BOTSOAK_RCTX_SWING, 0));
	BOOST_CHECK(!BotSoak_RecoveryEligible(BOTSOAK_RECOVER_JUMP_PUSH, BOTSOAK_RCTX_SWING, 0));
	BotSoak_RecoveryInput(BOTSOAK_RECOVER_JUMP_PUSH, &in);
	BOOST_CHECK(in.jump && in.push);
	for (i = 0; i < BOTSOAK_RECOVERIES; i++)
		stats[i].n = 10;
	stats[BOTSOAK_RECOVER_JUMP].n = BOTSOAK_RECOVERY_BAD_TRIALS;
	stats[BOTSOAK_RECOVER_JUMP].losses = 30;
	stats[BOTSOAK_RECOVER_JUMP].taken = 100;
	for (i = 0; i < 50; i++)
		BOOST_CHECK(BotSoak_PickRecovery(stats, BOTSOAK_RCTX_SWING, BOTSOAK_CAP_PUSH, i / 50.0f) !=
			BOTSOAK_RECOVER_JUMP);
}

BOOST_AUTO_TEST_SUITE_END()
