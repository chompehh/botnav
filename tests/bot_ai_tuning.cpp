#include <cstring>
#include <string>
#include <math.h>
#include <limits>
#include <cstdlib>
#include <algorithm>
#include <vector>

#include "ai_combat_tuning.h"
#include "bg_backstab.h"
#include "g_hit_detection.h"
#include "g_input_buffer.h"
#include "g_spawnpoint.h"
#include "ai_strafejump.h"
#include "ai_traversal.h"
#include "../codemp/qcommon/vstr_shortcut.h"

#include <boost/test/unit_test.hpp>

BOOST_AUTO_TEST_SUITE( bot_ai )

BOOST_AUTO_TEST_CASE(severe_disadvantage_requires_low_resource_and_enemy_lead)
{
	BOOST_CHECK(NewBotAI_SevereRecoveryDisadvantage(39, 0, 79, 0, 50, 50));
	BOOST_CHECK(!NewBotAI_SevereRecoveryDisadvantage(40, 0, 100, 0, 50, 50));
	BOOST_CHECK(!NewBotAI_SevereRecoveryDisadvantage(39, 20, 98, 0, 50, 50));
	BOOST_CHECK(NewBotAI_SevereRecoveryDisadvantage(39, 20, 99, 0, 50, 50));
	BOOST_CHECK(NewBotAI_SevereRecoveryDisadvantage(100, 0, 100, 0, 29, 30));
	BOOST_CHECK(!NewBotAI_SevereRecoveryDisadvantage(100, 0, 100, 0, 30, 31));
	BOOST_CHECK(!NewBotAI_SevereRecoveryDisadvantage(100, 0, 100, 0, 29, 29));
}

BOOST_AUTO_TEST_CASE(grip_choke_rage_requires_late_grip_and_recovery_reserve)
{
	BOOST_CHECK(NewBotAI_GripChokeRageWindow(8.0f, 40, 75, 3, 2200));
	BOOST_CHECK(!NewBotAI_GripChokeRageWindow(7.0f, 40, 75, 3, 2200));
	BOOST_CHECK(!NewBotAI_GripChokeRageWindow(8.0f, 9, 75, 3, 2200));
	BOOST_CHECK(!NewBotAI_GripChokeRageWindow(8.0f, 41, 75, 3, 2200));
	BOOST_CHECK(!NewBotAI_GripChokeRageWindow(8.0f, 40, 74, 3, 2200));
	BOOST_CHECK(!NewBotAI_GripChokeRageWindow(8.0f, 40, 75, 2, 2200));
	BOOST_CHECK(!NewBotAI_GripChokeRageWindow(8.0f, 40, 75, 3, 2199));
	BOOST_CHECK(!NewBotAI_GripChokeRageWindow(8.0f, 40, 75, 3, 3000));
}

BOOST_AUTO_TEST_CASE(rage_recovery_runs_through_cooldown_but_not_saber_duels)
{
	BOOST_CHECK(NewBotAI_RageRecoveryWanted(1, 0, 1000, 0));
	BOOST_CHECK(NewBotAI_RageRecoveryWanted(0, 1001, 1000, 0));
	BOOST_CHECK(!NewBotAI_RageRecoveryWanted(0, 1000, 1000, 0));
	BOOST_CHECK(!NewBotAI_RageRecoveryWanted(1, 1001, 1000, 1));
}

BOOST_AUTO_TEST_CASE(defense_reserve_and_dark_combo_budget)
{
	BOOST_CHECK(!NewBotAI_DefenseCanStart(99, 50, 50, 0.0f));
	BOOST_CHECK(NewBotAI_DefenseCanStart(100, 50, 50, 0.0f));
	BOOST_CHECK(!NewBotAI_DefenseCanStart(74, 25, 50, 0.0f));
	BOOST_CHECK(NewBotAI_DefenseCanStart(75, 25, 50, 0.0f));
	BOOST_CHECK(!NewBotAI_DefenseCanStart(59, 10, 50, 0.0f));
	BOOST_CHECK(NewBotAI_DefenseCanStart(60, 10, 50, 0.0f));
	BOOST_CHECK(NewBotAI_DefenseCanStart(60, 20, 50, 1.0f));
	BOOST_CHECK(!NewBotAI_DefenseCanStart(79, 20, 50, -1.0f));
	BOOST_CHECK(NewBotAI_DefenseCanStart(20, 20, 20, -1.0f));
	BOOST_CHECK(!NewBotAI_DefenseCanStart(19, 20, 20, -1.0f));
	BOOST_CHECK(NewBotAI_AbsorbCanStart(49, 20));
	BOOST_CHECK(NewBotAI_AbsorbCanStart(20, 20));
	BOOST_CHECK(!NewBotAI_AbsorbCanStart(19, 20));
	BOOST_CHECK(NewBotAI_ShouldStopProtect(49, 21, 0.0f, 1));
	BOOST_CHECK(!NewBotAI_ShouldStopProtect(50, 21, 0.0f, 1));
	BOOST_CHECK(!NewBotAI_ShouldStopProtect(10, 20, 0.0f, 1));
	BOOST_CHECK(NewBotAI_ShouldStopProtect(100, 20, 0.0f, 0));
	BOOST_CHECK(!NewBotAI_ProtectCanPair(1, 0, 0, 1, 100, 20, 10));
	BOOST_CHECK(!NewBotAI_ProtectCanPair(1, 0, 1, 1, 100, 20, 10));
	BOOST_CHECK(!NewBotAI_ProtectCanPair(1, 1, 0, 0, 100, 20, 10));
	BOOST_CHECK(!NewBotAI_ProtectCanPair(1, 1, 0, 1, 29, 20, 10));
	BOOST_CHECK(NewBotAI_ProtectCanPair(1, 1, 0, 1, 30, 20, 10));
	BOOST_CHECK(NewBotAI_ProtectCanPair(1, 1, 1, 0, 20, 20, 10));
	BOOST_CHECK(NewBotAI_ProtectCanPair(0, 0, 0, 0, 20, 20, 10));
}

BOOST_AUTO_TEST_CASE(absorb_recovery_starts_before_depletion_and_waits_for_reentry_budget)
{
	BOOST_CHECK(NewBotAI_LightHealthNeedsRecovery(60, 100, 1));
	BOOST_CHECK(NewBotAI_LightHealthNeedsRecovery(61, 100, 1));
	BOOST_CHECK(NewBotAI_LightHealthNeedsRecovery(120, 200, 1));
	BOOST_CHECK(NewBotAI_LightHealthNeedsRecovery(80, 100, 1));
	BOOST_CHECK(!NewBotAI_LightHealthNeedsRecovery(81, 100, 1));
	BOOST_CHECK(!NewBotAI_LightHealthNeedsRecovery(60, 100, 0));
	BOOST_CHECK(!NewBotAI_LightHealthNeedsRecovery(0, 100, 1));
	BOOST_CHECK_EQUAL(NewBotAI_AbsorbRetreatForce(20, 0.0f), 35);
	BOOST_CHECK_EQUAL(NewBotAI_AbsorbRetreatForce(20, -1.0f), 40);
	BOOST_CHECK_EQUAL(NewBotAI_AbsorbRetreatForce(20, 1.0f), 30);
	BOOST_CHECK_EQUAL(NewBotAI_AbsorbRetreatForce(-20, 0.0f), 25);
	BOOST_CHECK_EQUAL(NewBotAI_AbsorbRetreatForce(200, 0.0f), 75);
	BOOST_CHECK(NewBotAI_AbsorbDrainThreat(512.0f, 512.0f, 1, 1));
	BOOST_CHECK(!NewBotAI_AbsorbDrainThreat(512.1f, 512.0f, 1, 1));
	BOOST_CHECK(!NewBotAI_AbsorbDrainThreat(400.0f, 512.0f, 0, 1));
	BOOST_CHECK(!NewBotAI_AbsorbDrainThreat(400.0f, 512.0f, 1, 0));
	BOOST_CHECK(NewBotAI_AbsorbNeedsRecovery(35, 1, 5000, 0, 1, 35));
	BOOST_CHECK(!NewBotAI_AbsorbNeedsRecovery(36, 1, 5000, 0, 1, 35));
	BOOST_CHECK(NewBotAI_AbsorbNeedsRecovery(80, 1, 1000, 0, 1, 35));
	BOOST_CHECK(!NewBotAI_AbsorbNeedsRecovery(80, 1, 1001, 0, 1, 35));
	BOOST_CHECK(NewBotAI_AbsorbNeedsRecovery(39, 0, 0, 1, 1, 35));
	BOOST_CHECK(!NewBotAI_AbsorbNeedsRecovery(40, 0, 0, 1, 1, 35));
	BOOST_CHECK(!NewBotAI_AbsorbNeedsRecovery(35, 1, 100, 1, 0, 35));
	BOOST_CHECK(!NewBotAI_ForceRecoveryReady(80, 10, 100, 1, 100, 100, 1, 9999));
	BOOST_CHECK(!NewBotAI_ForceRecoveryReady(100, 10, 99, 1, 100, 100, 1, 9999));
	BOOST_CHECK(NewBotAI_ForceRecoveryReady(100, 10, 100, 1, 100, 100, 1, 9999));
	BOOST_CHECK(!NewBotAI_ForceRecoveryReady(49, 10, 100, 1, 100, 100, 0, 1000));
	BOOST_CHECK(NewBotAI_ForceRecoveryReady(50, 10, 90, 1, 100, 100, 0, 1000));
	BOOST_CHECK(!NewBotAI_ForceRecoveryReady(80, 10, 89, 1, 100, 100, 0, 1000));
	BOOST_CHECK(NewBotAI_ForceRecoveryReady(50, 10, 30, 0, 100, 100, 0, 1000));
	BOOST_CHECK(!NewBotAI_ForceRecoveryReady(50, 10, 30, 1, 100, 100, 1, 10000));
	BOOST_CHECK(!NewBotAI_ForceRecoveryReady(50, 10, 75, 1, 100, 100, 1, 10000));
	BOOST_CHECK(NewBotAI_ForceRecoveryReady(50, 10, 50, 1, 100, 50, 0, 10000));
	BOOST_CHECK(!NewBotAI_ForceRecoveryReady(50, 10, 120, 1, 100, 200, 0, 10000));
	BOOST_CHECK(NewBotAI_ForceRecoveryReady(50, 10, 180, 1, 100, 200, 0, 10000));
	BOOST_CHECK(!NewBotAI_ForceRecoveryReady(49, 10, 100, 1, 100, 100, 1, 10000));
	BOOST_CHECK(!NewBotAI_ForceRecoveryReady(100, -1, 100, 1, 100, 100, 1, 1000));
	BOOST_CHECK(NewBotAI_DenyRecoveryEscape(74, 100, 0, 300.0f, 101.0f));
	BOOST_CHECK(NewBotAI_DenyRecoveryEscape(100, 39, 0, 300.0f, 101.0f));
	BOOST_CHECK(!NewBotAI_DenyRecoveryEscape(100, 40, 0, 300.0f, 101.0f));
	BOOST_CHECK(NewBotAI_DenyRecoveryEscape(100, 100, 1, 321.0f, 101.0f));
	BOOST_CHECK(!NewBotAI_DenyRecoveryEscape(100, 100, 1, 320.0f, 101.0f));
	BOOST_CHECK(!NewBotAI_DenyRecoveryEscape(30, 10, 0, 300.0f, -101.0f));
	BOOST_CHECK(!NewBotAI_DenyRecoveryEscape(30, 10, 0, 900.0f, 101.0f));
}

BOOST_AUTO_TEST_CASE(absorb_releases_for_health_or_force_only_when_threat_has_passed)
{
	BOOST_CHECK(NewBotAI_AbsorbRecoveryRelease(1, 1, 0, 60, 100, 100, 100, 1));
	BOOST_CHECK(NewBotAI_AbsorbRecoveryRelease(1, 1, 0, 90, 100, 80, 100, 1));
	BOOST_CHECK(!NewBotAI_AbsorbRecoveryRelease(1, 1, 1, 20, 100, 40, 100, 1));
	BOOST_CHECK(!NewBotAI_AbsorbRecoveryRelease(1, 0, 0, 20, 100, 40, 100, 1));
	BOOST_CHECK(!NewBotAI_AbsorbRecoveryRelease(0, 1, 0, 20, 100, 40, 100, 1));
	BOOST_CHECK(!NewBotAI_AbsorbRecoveryRelease(1, 1, 0, 75, 100, 81, 100, 1));
	BOOST_CHECK(!NewBotAI_AbsorbRecoveryRelease(1, 1, 0, 90, 100, 40, 100, 0));
	BOOST_CHECK(NewBotAI_LightRecoveryFinished(1, 0, 1, 0, 0));
	BOOST_CHECK(!NewBotAI_LightRecoveryFinished(0, 0, 1, 0, 0));
	BOOST_CHECK(!NewBotAI_LightRecoveryFinished(1, 1, 1, 0, 0));
	BOOST_CHECK(NewBotAI_LightRecoveryFinished(1, 1, 1, 1, 2000));
	BOOST_CHECK(!NewBotAI_LightRecoveryFinished(1, 1, 1, 1, 1000));
}

BOOST_AUTO_TEST_CASE(light_recovery_and_dark_bide_rules)
{
	BOOST_CHECK(NewBotAI_LightKnockdownProtect(1, 1, 1, 0));
	BOOST_CHECK(NewBotAI_LightKnockdownProtect(1, 1, 0, 1));
	BOOST_CHECK(!NewBotAI_LightKnockdownProtect(1, 0, 1, 1));
	BOOST_CHECK(!NewBotAI_LightKnockdownProtect(0, 1, 1, 1));

	BOOST_CHECK(NewBotAI_LightHealWhileTrapped(1, 60, 100, 50, 1, 0, 0, 0));
	BOOST_CHECK(NewBotAI_LightHealWhileTrapped(1, 80, 100, 20, 1, -10, -10, 0));
	BOOST_CHECK(!NewBotAI_LightHealWhileTrapped(1, 81, 100, 50, 1, 0, 0, 0));
	BOOST_CHECK(NewBotAI_LightHealWhileTrapped(1, 60, 100, 19, 1, 0, 0, 0));
	BOOST_CHECK(!NewBotAI_LightHealWhileTrapped(1, 60, 100, 50, 1, 0, 0, 1));
	BOOST_CHECK(!NewBotAI_LightHealWhileTrapped(1, 60, 100, 50, 1, 20, 30, 1));

	BOOST_CHECK(NewBotAI_DarkVsLightBide(1, 1, 180.0f, 60, 1, 0, 40, 60, 100));
	BOOST_CHECK(NewBotAI_DarkVsLightBide(1, 1, 220.0f, 20, 1, 0, 20, 80, 80));
	BOOST_CHECK(!NewBotAI_DarkVsLightBide(1, 1, 89.0f, 60, 1, 0, 40, 60, 100));
	BOOST_CHECK(!NewBotAI_DarkVsLightBide(1, 1, 221.0f, 60, 1, 0, 40, 60, 100));
	BOOST_CHECK(NewBotAI_DarkVsLightBide(1, 1, 180.0f, 60, 1, 1, 40, 60, 100));
	BOOST_CHECK(!NewBotAI_DarkVsLightBide(1, 1, 180.0f, 60, 1, 0, 100, 100, 60));
}

BOOST_AUTO_TEST_CASE(kick_arrival_accounts_for_relative_motion)
{
	BOOST_CHECK_CLOSE(NewBotAI_KickArrivalMs(200, 0, -200, 0, 0, 135), 325.0f, 0.01f);
	BOOST_CHECK_CLOSE(NewBotAI_KickArrivalMs(200, 0, -100, 0, 0, 135), 650.0f, 0.01f);
	BOOST_CHECK(NewBotAI_KickArrivalMs(200, 0, 0, 100, 0, 135) < 0);
	BOOST_CHECK(NewBotAI_KickArrivalMs(200, 0, -100, 200, 0, 135) < 0);
	BOOST_CHECK_CLOSE(NewBotAI_KickArrivalMs(200, 0, 0, 0, 200, 135), 325.0f, 0.01f);
	BOOST_CHECK_EQUAL(NewBotAI_KickArrivalMs(100, 0, 100, 0, 0, 135), 0.0f);
}

BOOST_AUTO_TEST_CASE(backstab_requires_a_target_behind_and_in_range)
{
	BOOST_CHECK(BG_BackstabTargetBehind(-50, 0, 0, 1, 0, 128));
	BOOST_CHECK(!BG_BackstabTargetBehind(10, 0, 0, 1, 0, 128));
	BOOST_CHECK(!BG_BackstabTargetBehind(0, 50, 0, 1, 0, 128));
	BOOST_CHECK(!BG_BackstabTargetBehind(-129, 0, 0, 1, 0, 128));
	BOOST_CHECK(!BG_BackstabTargetBehind(-40, 0, 33, 1, 0, 128));
}

BOOST_AUTO_TEST_CASE(productive_saber_pressure_requires_damage_without_catastrophic_return)
{
	newbotai_saber_tactic_context_t context = {};
	BOOST_CHECK(!NewBotAI_ProductiveSaberPressure(30, 0, 100));
	BOOST_CHECK(NewBotAI_ProductiveSaberPressure(31, 59, 1800));
	BOOST_CHECK(!NewBotAI_ProductiveSaberPressure(31, 60, 100));
	BOOST_CHECK(!NewBotAI_ProductiveSaberPressure(31, 0, 1801));
	context.saberOnlyDuel = 1;
	context.selfAttacking = 1;
	context.enemyAttacking = 1;
	context.chainLength = 2;
	context.productivePressure = 1;
	BOOST_CHECK(!NewBotAI_SaberNeedsSafetyExit(context));
	context.selfBlocked = 1;
	BOOST_CHECK(NewBotAI_SaberNeedsSafetyExit(context));
	context.selfBlocked = 0;
	context.productivePressure = 0;
	BOOST_CHECK(NewBotAI_SaberNeedsSafetyExit(context));
}

BOOST_AUTO_TEST_CASE(duel_preparation_waits_until_aim_is_settled)
{
	BOOST_CHECK(!NewBotAI_DuelPreparationReady(99, 0.0f, 0.0f));
	BOOST_CHECK(!NewBotAI_DuelPreparationReady(100, 5.0f, 0.0f));
	BOOST_CHECK(!NewBotAI_DuelPreparationReady(100, 0.0f, -5.0f));
	BOOST_CHECK(NewBotAI_DuelPreparationReady(100, -4.9f, 4.9f));
}

BOOST_AUTO_TEST_CASE(duel_offer_hold_ends_on_expiry_retarget_or_damage)
{
	BOOST_CHECK(NewBotAI_DuelOfferHoldValid(3000, 4000, 2, 2, 1000, 71, 100, 30));
	BOOST_CHECK(NewBotAI_DuelOfferHoldValid(3000, 4000, 2, 2, 1000, 100, 100, 30));
	BOOST_CHECK(!NewBotAI_DuelOfferHoldValid(4000, 4000, 2, 2, 3000, 100, 100, 30));
	BOOST_CHECK(!NewBotAI_DuelOfferHoldValid(3001, 4000, 2, 2, 1000, 100, 100, 30));
	BOOST_CHECK(!NewBotAI_DuelOfferHoldValid(3000, 4000, 3, 2, 1000, 100, 100, 30));
	BOOST_CHECK(!NewBotAI_DuelOfferHoldValid(3000, 4000, 2, 2, 1000, 70, 100, 30));
}

BOOST_AUTO_TEST_CASE(passive_saber_defense_requires_real_player_damage)
{
	BOOST_CHECK(!NewBotAI_PassiveSaberDefense(9, 1));
	BOOST_CHECK(NewBotAI_PassiveSaberDefense(10, 1));
	BOOST_CHECK(!NewBotAI_PassiveSaberDefense(100, 0));
}

BOOST_AUTO_TEST_CASE(input_buffer_expires_and_new_commands_replace_pending)
{
	g_input_buffer_t buffer = {};
	G_InputBufferQueue(&buffer, 3, 1000, 150, 0);
	BOOST_CHECK_EQUAL(G_InputBufferNext(&buffer, 0, 1150, 1), 3);
	BOOST_CHECK_EQUAL(G_InputBufferNext(&buffer, 0, 1151, 1), 0);
	G_InputBufferQueue(&buffer, 3, 2000, 150, 0);
	BOOST_CHECK_EQUAL(G_InputBufferNext(&buffer, 4, 2010, 1), 4);
	BOOST_CHECK_EQUAL(G_InputBufferNext(&buffer, 0, 2011, 1), 0);
	G_InputBufferQueue(&buffer, 3, 3000, 150, 0);
	BOOST_CHECK_EQUAL(G_InputBufferNext(&buffer, 0, 3001, 0), 0);
	G_InputBufferQueue(&buffer, 3, 4000, 1000, 1);
	BOOST_CHECK_EQUAL(G_InputBufferNext(&buffer, 0, 4250, 1), 3);
	BOOST_CHECK_EQUAL(G_InputBufferNext(&buffer, 0, 4251, 1), 0);
}

BOOST_AUTO_TEST_CASE(force_press_only_latches_after_a_cast_starts)
{
	BOOST_CHECK(!G_ForceThrowStarted(1200, 1200, 1000));
	BOOST_CHECK(!G_ForceThrowStarted(0, 0, 1000));
	BOOST_CHECK(G_ForceThrowStarted(1000, 1600, 1000));
}

BOOST_AUTO_TEST_CASE(approach_kicks_without_overriding_defense)
{
	newbotai_saber_tactic_context_t context = {};
	BOOST_CHECK(NewBotAI_ShouldStepIntoKick(1, 0, 0, 0, 86.0f));
	BOOST_CHECK(!NewBotAI_ShouldStepIntoKick(1, 0, 0, 0, 85.0f));
	BOOST_CHECK(!NewBotAI_ShouldStepIntoKick(1, 1, 0, 0, 100.0f));
	BOOST_CHECK(!NewBotAI_ShouldStepIntoKick(1, 0, 1, 0, 100.0f));
	BOOST_CHECK(!NewBotAI_ShouldStepIntoKick(1, 0, 0, 1, 100.0f));
	context.saberOnlyDuel = context.selfAttacking = context.enemyAttacking = context.enemyKicking = 1;
	context.chainLength = 2;
	context.enemyDistance = 100.0f;
	BOOST_CHECK(!NewBotAI_SaberNeedsSafetyExit(context));
	context.recentlyHurt = 1;
	BOOST_CHECK(NewBotAI_SaberNeedsSafetyExit(context));
}

BOOST_AUTO_TEST_CASE(red_left_opener_is_deweighted_without_changing_combo_links)
{
	BOOST_CHECK_EQUAL(NewBotAI_RedOpeningWeight(100, 1, 1, 4), 25);
	BOOST_CHECK_EQUAL(NewBotAI_RedOpeningWeight(100, 1, 0, 4), 100);
	BOOST_CHECK_EQUAL(NewBotAI_RedOpeningWeight(100, 1, 1, 1), 100);
	BOOST_CHECK_EQUAL(NewBotAI_RedOpeningWeight(100, 0, 1, 4), 100);
}

BOOST_AUTO_TEST_SUITE( tuning )

BOOST_AUTO_TEST_CASE( vstr_shortcut_list_requires_exact_safe_names )
{
	BOOST_CHECK(VstrShortcut_ListContains("ffa +lvl10 duelmode", "FFA"));
	BOOST_CHECK(VstrShortcut_ListContains("ffa +lvl10 duelmode", "+lvl10"));
	BOOST_CHECK(!VstrShortcut_ListContains("ffa +lvl10 duelmode", "lvl10"));
	BOOST_CHECK(!VstrShortcut_ListContains("ffa +lvl10 duelmode", "ffa;quit"));
	BOOST_CHECK(!VstrShortcut_ListContains("ffa +lvl10 duelmode", "ffa extra"));
	BOOST_CHECK(!VstrShortcut_ListContains(NULL, "ffa"));
}

BOOST_AUTO_TEST_CASE( soak_prioritizes_untested_and_recent_nonlethal_failures )
{
	const float normal = BotSFJ_ContextSelectionScore(100.0f, 1, 0,
		BOT_SFJ_TRIAL_UNTRIED, 0.5f, 0, 100.0f, 0, 0, 0);
	const float soak = BotSFJ_ContextSelectionScore(100.0f, 1, 0,
		BOT_SFJ_TRIAL_UNTRIED, 0.5f, 0, 100.0f, 0, 1, 0);
	BOOST_CHECK_GT(soak, normal);
	BOOST_CHECK_LT(BotSFJ_ContextSelectionScore(100.0f, 1, 0,
		BOT_SFJ_TRIAL_UNTRIED, 0.5f, 0, 100.0f, 0, 1, 1), soak);
	BOOST_CHECK_GT(BotSFJ_ContextSelectionScore(100.0f, 1, 0,
		BOT_SFJ_TRIAL_FAILING, 0.1f, 3, 100.0f, 0, 1, 0),
		BotSFJ_ContextSelectionScore(100.0f, 1, 0,
			BOT_SFJ_TRIAL_FAILING, 0.1f, 3, 100.0f, 1, 1, 0));
	BOOST_CHECK_EQUAL(BotSFJ_ContextSelectionScore(100.0f, 1, 1,
		BOT_SFJ_TRIAL_UNTRIED, 0.5f, 0, 100.0f, 0, 1, 0),
		BotSFJ_ContextSelectionScore(100.0f, 1, 1,
			BOT_SFJ_TRIAL_UNTRIED, 0.5f, 0, 100.0f, 0, 0, 0));
}

BOOST_AUTO_TEST_CASE( human_duel_crowding_counts_only_recent_matching_attempts )
{
	BOOST_CHECK(NewBotAI_RecentDuelAttempt(1, 1, 3000, 0));
	BOOST_CHECK(NewBotAI_RecentDuelAttempt(1, 1, 5000, 0));
	BOOST_CHECK(!NewBotAI_RecentDuelAttempt(1, 1, 5001, 0));
	BOOST_CHECK(!NewBotAI_RecentDuelAttempt(1, 2, 3000, 0));
	BOOST_CHECK(!NewBotAI_RecentDuelAttempt(0, 0, 1, 0));
	BOOST_CHECK(!NewBotAI_RecentDuelAttempt(1, 1, 10, 11));
}

BOOST_AUTO_TEST_CASE( mutual_duel_offers_release_only_the_matching_own_offer )
{
	BOOST_CHECK(NewBotAI_MutualOfferBlocksAcceptance(3, 3, 1000, 1000));
	BOOST_CHECK(!NewBotAI_MutualOfferBlocksAcceptance(3, 2, 1000, 1000));
	BOOST_CHECK(!NewBotAI_MutualOfferBlocksAcceptance(3, 3, 999, 1000));
}

BOOST_AUTO_TEST_CASE( incoming_duel_offer_window_and_mode_gates )
{
	BOOST_CHECK(NewBotAI_IncomingDuelOfferValid(3, 3, 1000, 3000, 0, 1, 1, 0, 0));
	BOOST_CHECK(!NewBotAI_IncomingDuelOfferValid(3, 3, 1000, 3001, 0, 1, 1, 0, 0));
	BOOST_CHECK(!NewBotAI_IncomingDuelOfferValid(2, 3, 1000, 2000, 0, 1, 1, 0, 0));
	BOOST_CHECK(!NewBotAI_IncomingDuelOfferValid(3, 3, 1000, 2000, 1, 1, 1, 0, 0));
	BOOST_CHECK(!NewBotAI_IncomingDuelOfferValid(3, 3, 1000, 2000, 0, 1, 0, 0, 0));
	BOOST_CHECK(!NewBotAI_IncomingDuelOfferValid(3, 3, 1000, 2000, 0, 1, 1, 1, 0));
	BOOST_CHECK(NewBotAI_IncomingDuelOfferValid(3, 3, 1000, 2000, 0, 0, 0, 1, 0));
}

BOOST_AUTO_TEST_CASE( combat_debug_requires_current_bot_follow )
{
	BOOST_CHECK(NewBotAI_CombatDebugFollower(1, 1, 1, 1, 3, 3));
	BOOST_CHECK(!NewBotAI_CombatDebugFollower(0, 1, 1, 1, 3, 3));
	BOOST_CHECK(!NewBotAI_CombatDebugFollower(1, 0, 1, 1, 3, 3));
	BOOST_CHECK(!NewBotAI_CombatDebugFollower(1, 1, 0, 1, 3, 3));
	BOOST_CHECK(!NewBotAI_CombatDebugFollower(1, 1, 1, 0, 3, 3));
	BOOST_CHECK(!NewBotAI_CombatDebugFollower(1, 1, 1, 1, 2, 3));
}

BOOST_AUTO_TEST_CASE( combat_debug_summarizes_contiguous_hazard_repeats )
{
	int active = 0, start = 0, last = 0, repeats = 0;
	BOOST_CHECK_EQUAL(NewBotAI_CombatDebugHazard(1, 100, &active, &start, &last, &repeats), 0);
	BOOST_CHECK_EQUAL(NewBotAI_CombatDebugHazard(1, 110, &active, &start, &last, &repeats), 0);
	BOOST_CHECK_EQUAL(NewBotAI_CombatDebugHazard(1, 200, &active, &start, &last, &repeats), 0);
	BOOST_CHECK_EQUAL(NewBotAI_CombatDebugHazard(0, 400, &active, &start, &last, &repeats), 2);
	BOOST_CHECK_EQUAL(repeats, 3);
	BOOST_CHECK_EQUAL(start, 100);
	BOOST_CHECK_EQUAL(last, 200);
	BOOST_CHECK_EQUAL(NewBotAI_CombatDebugHazard(0, 500, &active, &start, &last, &repeats), 1);
	BOOST_CHECK_EQUAL(NewBotAI_CombatDebugHazard(1, 600, &active, &start, &last, &repeats), 0);
	BOOST_CHECK_EQUAL(NewBotAI_CombatDebugHazard(0, 700, &active, &start, &last, &repeats), 2);
	BOOST_CHECK_EQUAL(repeats, 1);
	BOOST_CHECK_EQUAL(NewBotAI_CombatDebugHazard(1, 800, &active, &start, &last, &repeats), 0);
	BOOST_CHECK_EQUAL(NewBotAI_CombatDebugHazard(1, 10, &active, &start, &last, &repeats), 0);
	BOOST_CHECK_EQUAL(repeats, 1);
	BOOST_CHECK_EQUAL(start, 10);
}

BOOST_AUTO_TEST_CASE( ppk_requires_confirmed_casts_and_weights_context )
{
	BOOST_CHECK(!NewBotAI_PPKCastConfirmed(1000, 1000, 1000, 1));
	BOOST_CHECK(!NewBotAI_PPKCastConfirmed(1000, 1600, 0, 1));
	BOOST_CHECK(NewBotAI_PPKCastConfirmed(1000, 1600, 1600, 1));
	BOOST_CHECK(NewBotAI_PPKCastConfirmed(1000, 2100, 0, 0));
	BOOST_CHECK(!NewBotAI_PPKCastConfirmed(1000, 2100, 1600, 0));
	BOOST_CHECK(NewBotAI_PPKContinueAntiDrain(1, 2, 400.0f, 20, 20));
	BOOST_CHECK(!NewBotAI_PPKContinueAntiDrain(0, 2, 400.0f, 20, 20));
	BOOST_CHECK(!NewBotAI_PPKContinueAntiDrain(1, 6, 400.0f, 100, 20));
	BOOST_CHECK(!NewBotAI_PPKContinueAntiDrain(1, 2, 220.0f, 100, 20));
	BOOST_CHECK(!NewBotAI_PPKContinueAntiDrain(1, 2, 400.0f, 19, 20));
	BOOST_CHECK(NewBotAI_PPKFinishForKick(1, 135.0f, 0.0f, 135.0f, 220.0f));
	BOOST_CHECK(!NewBotAI_PPKFinishForKick(1, 200.0f, 100.0f, 135.0f, 220.0f));
	BOOST_CHECK(NewBotAI_PPKFinishForKick(2, 200.0f, 100.0f, 135.0f, 220.0f));
	BOOST_CHECK(!NewBotAI_PPKFinishForKick(2, 200.0f, 0.0f, 135.0f, 220.0f));
	BOOST_CHECK(NewBotAI_PPKFinalPush(1, 2, 200.0f, 1, 1, 3, 3));
	BOOST_CHECK(!NewBotAI_PPKFinalPush(1, 2, 221.0f, 1, 1, 3, 3));
	BOOST_CHECK(!NewBotAI_PPKFinalPush(1, 2, 200.0f, 0, 1, 3, 3));
	BOOST_CHECK(!NewBotAI_PPKFinalPush(1, 2, 200.0f, 1, 0, 3, 3));
	BOOST_CHECK(!NewBotAI_PPKFinalPush(1, 2, 200.0f, 1, 1, 2, 3));
	BOOST_CHECK(NewBotAI_PPKThrownKickAllowed(5, 1, 2000, 2000));
	BOOST_CHECK(!NewBotAI_PPKThrownKickAllowed(4, 1, 2000, 1000));
	BOOST_CHECK(!NewBotAI_PPKThrownKickAllowed(5, 0, 2000, 1000));
	BOOST_CHECK(!NewBotAI_PPKThrownKickAllowed(5, 1, 1999, 2000));
	BOOST_CHECK_EQUAL(NewBotAI_PPKChance(100, 0, 0), 0);
	BOOST_CHECK_GT(NewBotAI_PPKChance(50, 1, 0), NewBotAI_PPKChance(0, 1, 0));
	BOOST_CHECK_GT(NewBotAI_PPKChance(0, 0, 1), NewBotAI_PPKChance(0, 0, 0));
	BOOST_CHECK_EQUAL(NewBotAI_PPKChance(100, 1, 1), 40);
	BOOST_CHECK_EQUAL(NewBotAI_PPKChance(200, 1, 1), 40);
}

BOOST_AUTO_TEST_CASE( light_pullkick_priority_preserves_unavailable_actions )
{
	int scores[] = {50, 20, 75, 65, 0, 25};

	BOOST_CHECK_EQUAL(NewBotAI_LightPullkickPriority(0, 1, 0), 0);
	BOOST_CHECK_EQUAL(NewBotAI_LightPullkickPriority(20, 0, 0), 20);
	BOOST_CHECK_EQUAL(NewBotAI_LightPullkickPriority(20, 1, -100), 20);
	BOOST_CHECK_EQUAL(NewBotAI_LightPullkickPriority(20, 1, 0), 100);
	BOOST_CHECK_EQUAL(NewBotAI_LightPullkickPriority(20, 1, 100), 180);
	scores[1] = NewBotAI_LightPullkickPriority(scores[1], 1, 0);
	scores[5] = NewBotAI_LightPullkickPriority(scores[5], 1, 0);
	for (int roll = 0; roll < 1000000; roll += 1000)
	{
		const int choice = NewBotAI_WeightedChoice(scores, 6, 10, roll);
		BOOST_CHECK(choice == 1 || choice == 5);
	}
}

BOOST_AUTO_TEST_CASE( preferred_ptk_requires_a_legal_throw_and_pull_not_other_biases )
{
	BOOST_CHECK(NewBotAI_PreferredPTKReady(40, 80, 100, 100, 1));
	BOOST_CHECK(NewBotAI_PreferredPTKReady(1, 1, 1, 50, 1));
	BOOST_CHECK(!NewBotAI_PreferredPTKReady(40, 80, 100, 0, 1));
	BOOST_CHECK(!NewBotAI_PreferredPTKReady(0, 80, 100, 100, 1));
	BOOST_CHECK(!NewBotAI_PreferredPTKReady(40, 0, 100, 100, 1));
	BOOST_CHECK(!NewBotAI_PreferredPTKReady(40, 80, 0, 100, 1));
	BOOST_CHECK(!NewBotAI_PreferredPTKReady(40, 80, 100, 100, 0));
	BOOST_CHECK(NewBotAI_ClosePullBlocked(100, 135, 1, 0, 0));
	BOOST_CHECK(!NewBotAI_ClosePullBlocked(100, 135, 1, 1, 0));
	BOOST_CHECK(!NewBotAI_ClosePullBlocked(100, 135, 1, 0, 1));
	BOOST_CHECK(NewBotAI_ClosePullBlocked(49, 135, 1, 0, 0));
	BOOST_CHECK(!NewBotAI_ClosePullBlocked(49, 135, 1, 1, 0));
	BOOST_CHECK(!NewBotAI_ClosePullBlocked(49, 135, 1, 0, 1));
	BOOST_CHECK(!NewBotAI_ClosePullBlocked(136, 135, 1, 0, 0));
}

BOOST_AUTO_TEST_CASE( duel_opening_randomness_tracks_aggression )
{
	BOOST_CHECK_EQUAL(NewBotAI_DuelOpeningChoice(15, 1.0f), 0);
	BOOST_CHECK_EQUAL(NewBotAI_DuelOpeningChoice(15, -1.0f), 1);
	BOOST_CHECK_EQUAL(NewBotAI_DuelOpeningChoice(70, 0.0f), 2);
	BOOST_CHECK_EQUAL(NewBotAI_DuelOpeningChoice(95, 0.0f), 3);
}

BOOST_AUTO_TEST_CASE( carrying_a_flag_replaces_aggression_base_but_preserves_modifiers )
{
	const float normal = NewBotAI_AggressionBias(0.4f, -0.6f, 0, 0.2f, -0.1f, 0.05f);
	const float carrier = NewBotAI_AggressionBias(0.4f, -0.6f, 1, 0.2f, -0.1f, 0.05f);

	BOOST_CHECK_CLOSE(normal, 0.55f, 0.001f);
	BOOST_CHECK_CLOSE(carrier, -0.45f, 0.001f);
	BOOST_CHECK_CLOSE(NewBotAI_AggressionBias(2.0f, -2.0f, 0, -0.25f, 0.0f, 0.0f),
		0.75f, 0.001f);
	BOOST_CHECK_CLOSE(NewBotAI_AggressionBias(2.0f, -2.0f, 1, 0.25f, 0.0f, 0.0f),
		-0.75f, 0.001f);
	BOOST_CHECK_EQUAL(NewBotAI_AggressionBias(0.8f, -0.8f, 0, 0.4f, 0.3f, 0.2f), 1.0f);
	BOOST_CHECK_EQUAL(NewBotAI_AggressionBias(0.8f, -0.8f, 1, -0.4f, -0.3f, -0.2f), -1.0f);
}

BOOST_AUTO_TEST_CASE( direct_combat_aim_and_technique_precision_follow_skill_and_aimspeed )
{
	BOOST_CHECK_LT(NewBotAI_CombatAimScale(1.0f, 4.0f),
		NewBotAI_CombatAimScale(5.0f, 4.0f));
	BOOST_CHECK_LT(NewBotAI_CombatAimScale(5.0f, 4.0f),
		NewBotAI_CombatAimScale(10.0f, 4.0f));
	BOOST_CHECK_LE(NewBotAI_CombatAimScale(10.0f, 4.0f),
		NewBotAI_CombatAimScale(10.0f, 10.0f));
	BOOST_CHECK_EQUAL(NewBotAI_CombatAimScale(10.0f, 0.0f), 1.0f);
}

BOOST_AUTO_TEST_CASE( ptk_readiness_and_confirmed_hit_followups_scale_with_bias )
{
	BOOST_CHECK_EQUAL(NewBotAI_PTKReadinessBonus(39, 100, -1), 0);
	BOOST_CHECK_EQUAL(NewBotAI_PTKReadinessBonus(40, 0, -1), 20);
	BOOST_CHECK_GT(NewBotAI_PTKReadinessBonus(40, 100, -1),
		NewBotAI_PTKReadinessBonus(40, 0, -1));
	BOOST_CHECK_GT(NewBotAI_PTKReadinessBonus(40, 0, 100),
		NewBotAI_PTKReadinessBonus(40, 0, 801));
}

BOOST_AUTO_TEST_CASE( ptk_exposure_and_difference_thresholds )
{
	BOOST_CHECK_EQUAL(NewBotAI_PTKDifferenceBonus(15, 15, 10, 10, 100), 75);
	BOOST_CHECK_EQUAL(NewBotAI_PTKDifferenceBonus(15, 15, 20, 20, 100), 0);
	BOOST_CHECK_EQUAL(NewBotAI_PTKDifferenceBonus(10, 9, 10, 10, 50), 20);
	BOOST_CHECK_EQUAL(NewBotAI_PTKDifferenceBonus(100, 100, 10, 10, 0), 0);
	BOOST_CHECK(NewBotAI_PTKExposedOpportunity(89, 0, 0, 0, 0, 0, 0));
	BOOST_CHECK(!NewBotAI_PTKExposedOpportunity(90, 0, 0, 0, 0, 0, 49));
	BOOST_CHECK(NewBotAI_PTKExposedOpportunity(100, 0, 0, 0, 0, 0, 50));
	BOOST_CHECK(NewBotAI_PTKExposedOpportunity(100, 1, 0, 0, 0, 0, 0));
	BOOST_CHECK(NewBotAI_PTKExposedOpportunity(100, 0, 1, 0, 0, 0, 0));
	BOOST_CHECK(NewBotAI_PTKExposedOpportunity(100, 0, 0, 1, 0, 0, 0));
	BOOST_CHECK(NewBotAI_PTKExposedOpportunity(100, 0, 0, 0, 1, 0, 0));
	BOOST_CHECK(NewBotAI_PTKExposedOpportunity(100, 0, 0, 0, 0, 1, 0));
	BOOST_CHECK_EQUAL(NewBotAI_PTKExposureBonus(89, 1, 1, 1, 1, 1), 135);
}

BOOST_AUTO_TEST_CASE( ptk_bias_opens_guarded_windows_and_extends_stun_kick_timing )
{
	BOOST_CHECK(NewBotAI_PTKAllowsGuardedOpportunity(300.0f, 1));
	BOOST_CHECK(NewBotAI_PTKAllowsGuardedOpportunity(150.0f, 1));
	BOOST_CHECK(!NewBotAI_PTKAllowsGuardedOpportunity(-1.0f, 1));
	BOOST_CHECK(!NewBotAI_PTKAllowsGuardedOpportunity(300.0f, 0));
	BOOST_CHECK(!NewBotAI_PTKAllowsGuardedOpportunity(384.1f, 1));
	BOOST_CHECK_CLOSE(NewBotAI_PTKStunKickRange(220.0f, 0, 120.0f, 400.0f), 220.0f, 0.001f);
	BOOST_CHECK_CLOSE(NewBotAI_PTKStunKickRange(220.0f, 48, 120.0f, 400.0f), 236.0f, 0.001f);
	BOOST_CHECK_CLOSE(NewBotAI_PTKStunKickRange(220.0f, 200, 120.0f, 400.0f), 252.0f, 0.001f);
	BOOST_CHECK_CLOSE(NewBotAI_PTKStunKickRange(220.0f, -1, 120.0f, 400.0f), 220.0f, 0.001f);
	BOOST_CHECK_CLOSE(NewBotAI_PTKStunKickRange(220.0f, 100, 120.0f, 100.0f), 160.0f, 0.001f);
	BOOST_CHECK_CLOSE(NewBotAI_PTKStunKickRange(220.0f, 100, 120.0f, 0.0f), 120.0f, 0.001f);
	BOOST_CHECK(NewBotAI_StunKickScheduleAllowed(1000, 1300, 1400));
	BOOST_CHECK(NewBotAI_StunKickScheduleAllowed(1000, 1400, 1400));
	BOOST_CHECK(!NewBotAI_StunKickScheduleAllowed(1000, 1401, 1400));
	BOOST_CHECK(!NewBotAI_StunKickScheduleAllowed(1000, 999, 1400));
}

BOOST_AUTO_TEST_CASE( saber_throw_conserves_narrow_force_leads_without_an_opening )
{
	BOOST_CHECK(NewBotAI_ConserveThrowForce(55, 50, 0, 0, 0, 0, 1, 0));
	BOOST_CHECK(!NewBotAI_ConserveThrowForce(50, 55, 0, 0, 0, 1, 1, 0));
	BOOST_CHECK(!NewBotAI_ConserveThrowForce(61, 50, 0, 0, 0, 79, 1, 0));
	BOOST_CHECK(!NewBotAI_ConserveThrowForce(55, 50, 20, 0, 0, 79, 1, 0));
	BOOST_CHECK(!NewBotAI_ConserveThrowForce(55, 50, 0, 1, 0, 79, 1, 0));
	BOOST_CHECK(!NewBotAI_ConserveThrowForce(55, 50, 0, 0, 1, 79, 1, 0));
	BOOST_CHECK(!NewBotAI_ConserveThrowForce(55, 50, 0, 0, 0, 80, 1, 0));
	BOOST_CHECK(NewBotAI_ConserveThrowForce(55, 50, 0, 0, 0, 80, 0, 0));
	BOOST_CHECK(!NewBotAI_ConserveThrowForce(55, 50, 0, 0, 0, 79, 1, 1));
}

BOOST_AUTO_TEST_CASE( throw_combo_waits_for_launch_and_saber_approach )
{
	BOOST_CHECK_EQUAL(NewBotAI_ThrowComboTiming(1050, 1000, 2400, 0, 900, 1, 350, 350),
		NEWBOTAI_THROW_COMBO_WAIT);
	BOOST_CHECK_EQUAL(NewBotAI_ThrowComboTiming(1100, 1000, 2400, 1, 1000, 1, 350, 300),
		NEWBOTAI_THROW_COMBO_WAIT);
	BOOST_CHECK_EQUAL(NewBotAI_ThrowComboTiming(1200, 1000, 2400, 1, 1000, 1, 350, 220),
		NEWBOTAI_THROW_COMBO_FIRE);
	BOOST_CHECK_EQUAL(NewBotAI_ThrowComboTiming(1050, 1000, 2400, 1, 1000, 1, 200, 300),
		NEWBOTAI_THROW_COMBO_FIRE);
	BOOST_CHECK_EQUAL(NewBotAI_ThrowComboTiming(1050, 1000, 2400, 1, 1000, 1, 80, 300),
		NEWBOTAI_THROW_COMBO_FIRE);
	BOOST_CHECK_EQUAL(NewBotAI_ThrowComboTiming(1200, 1000, 2400, 0, 1000, 1, 200, 200),
		NEWBOTAI_THROW_COMBO_CANCEL);
	BOOST_CHECK_EQUAL(NewBotAI_ThrowComboTiming(2401, 1000, 2400, 1, 1000, 1, 200, 200),
		NEWBOTAI_THROW_COMBO_CANCEL);
	BOOST_CHECK_EQUAL(NewBotAI_ThrowComboTiming(1100, 1000, 2400, 1, 900, 1, 200, 200),
		NEWBOTAI_THROW_COMBO_WAIT);
	BOOST_CHECK_EQUAL(NewBotAI_ThrowComboTiming(1100, 1000, 2400, 1, 1000, 0, 200, 200),
		NEWBOTAI_THROW_COMBO_WAIT);
	BOOST_CHECK_EQUAL(NewBotAI_ThrowComboTiming(999, 1000, 2400, 1, 1000, 1, 200, 200),
		NEWBOTAI_THROW_COMBO_CANCEL);
}

BOOST_AUTO_TEST_CASE( dark_drain_pressure_respects_absorb_and_force_reserve )
{
	BOOST_CHECK(NewBotAI_DarkDrainLightRecovery(1, 1, 0, 80, 60));
	BOOST_CHECK(!NewBotAI_DarkDrainLightRecovery(1, 1, 1, 80, 60));
	BOOST_CHECK(!NewBotAI_DarkDrainLightRecovery(1, 1, 0, 34, 20));
	BOOST_CHECK(!NewBotAI_DarkDrainLightRecovery(1, 1, 0, 50, 51));
	BOOST_CHECK(!NewBotAI_DarkDrainLightRecovery(1, 1, 0, 80, 19));
	BOOST_CHECK(!NewBotAI_DarkDrainLightRecovery(0, 1, 0, 80, 60));
	BOOST_CHECK(!NewBotAI_DarkDrainLightRecovery(1, 0, 0, 80, 60));
}

BOOST_AUTO_TEST_CASE( ptk_throw_priority_does_not_turn_plain_pk_into_ptk )
{
	BOOST_CHECK_EQUAL(NewBotAI_PTKThrowPriority(0, 100, 80, 0, 1), 0);
	BOOST_CHECK_EQUAL(NewBotAI_PTKThrowPriority(0, 0, 80, 1, 0), 0);
	BOOST_CHECK_EQUAL(NewBotAI_PTKThrowPriority(0, 100, 80, 1, 0), 220);
	BOOST_CHECK_EQUAL(NewBotAI_PTKThrowPriority(0, 100, 80, 1, 1), 245);
	BOOST_CHECK_EQUAL(NewBotAI_PTKThrowPriority(250, 100, 80, 1, 0), 250);
	BOOST_CHECK(NewBotAI_ThrowBreakPreferPull(50, -100.0f, 1, -1.0f));
	BOOST_CHECK(!NewBotAI_ThrowBreakPreferPull(51, -100.0f, 1, -1.0f));
	BOOST_CHECK(NewBotAI_ThrowBreakPreferPull(100, 41.0f, 1, -1.0f));
}

BOOST_AUTO_TEST_CASE( exchange_projection_prefers_close_openings_without_inventing_damage )
{
	const int ptk = NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_PTK, 50, 70, 0, 200, 1, 1);
	BOOST_CHECK_EQUAL(ptk, 45);
	BOOST_CHECK_EQUAL(NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_PTK, 50, 70, 0, 200, 0, 1), 0);
	BOOST_CHECK_EQUAL(NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_PTK, 50, 70, 0, 200, 1, 0), 0);
	BOOST_CHECK_EQUAL(NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_PTK, 50, 70, 0, 385, 1, 1), 0);
	BOOST_CHECK_GT(ptk, NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_PTK, 50, 70, 0, 300, 1, 1));
	BOOST_CHECK_GT(NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_PK, 50, 70, 0, 100, 1, 1),
		NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_SWING, 50, 70, 0, 100, 1, 1));
	BOOST_CHECK_GT(NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_FLIPKICK, 50, 70, 0, 100, 1, 1),
		NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_THROW, 50, 70, 0, 100, 1, 1));
	BOOST_CHECK_GT(NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_THROW, 50, 70, 0, 200, 1, 1),
		NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_THROW, 50, 70, 0, 500, 1, 1));
	BOOST_CHECK_LT(NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_PTK, 50, 70, 100, 200, 1, 1), ptk);
	BOOST_CHECK_EQUAL(NewBotAI_ExchangeProjectionBonus(NEWBOTAI_EXCHANGE_FLIPKICK, 50, 70, 0, 121, 1, 1), 0);
}

BOOST_AUTO_TEST_CASE( urgent_pullkick_requires_opening_and_finisher_or_drain_threat )
{
	BOOST_CHECK(NewBotAI_PTKUrgentSpend(26, 50, 0, 0, 1, 1));
	BOOST_CHECK(!NewBotAI_PTKUrgentSpend(25, 50, 1, 100, 1, 1));
	BOOST_CHECK(!NewBotAI_PTKUrgentSpend(40, 51, 0, 100, 1, 1));
	BOOST_CHECK(NewBotAI_PTKUrgentSpend(40, 70, 1, 100, 1, 1));
	BOOST_CHECK(!NewBotAI_PTKUrgentSpend(40, 70, 1, 0, 1, 1));
	BOOST_CHECK(!NewBotAI_PTKUrgentSpend(40, 50, 1, 100, 0, 1));
	BOOST_CHECK(!NewBotAI_PTKUrgentSpend(40, 50, 1, 100, 1, 0));
	BOOST_CHECK(!NewBotAI_PTKUrgentSpend(40, 0, 1, 100, 1, 1));
	BOOST_CHECK_EQUAL(NewBotAI_PTKUrgentThrowWeight(80, 60, 39, 40, 1), 0);
	BOOST_CHECK_EQUAL(NewBotAI_PTKUrgentThrowWeight(80, 60, 40, 40, 1), 80);
	BOOST_CHECK_EQUAL(NewBotAI_PTKUrgentThrowWeight(80, 0, 39, 40, 1), 80);
	BOOST_CHECK_EQUAL(NewBotAI_PTKUrgentThrowWeight(80, 60, 39, 40, 0), 80);
}

BOOST_AUTO_TEST_CASE( late_jump_flipkick_window_requires_descending_approach )
{
	BOOST_CHECK(NewBotAI_LateJumpFlipkickWindow(1, 0, 1, 110, 48));
	BOOST_CHECK(!NewBotAI_LateJumpFlipkickWindow(0, -1, 1, 100, 0));
	BOOST_CHECK(!NewBotAI_LateJumpFlipkickWindow(1, 1, 1, 100, 0));
	BOOST_CHECK(!NewBotAI_LateJumpFlipkickWindow(1, -1, 0, 100, 0));
	BOOST_CHECK(!NewBotAI_LateJumpFlipkickWindow(1, -1, 1, 111, 0));
	BOOST_CHECK(!NewBotAI_LateJumpFlipkickWindow(1, -1, 1, 100, -49));
}

BOOST_AUTO_TEST_CASE( late_jump_flipkick_preserves_committed_attacks_and_legal_throw )
{
	BOOST_CHECK(NewBotAI_LateJumpAttackCompatible(0, 0, 0, 0, 0, 0, 300, 50));
	BOOST_CHECK(NewBotAI_LateJumpAttackCompatible(0, 1, 0, 0, 0, 0, 300, 50));
	BOOST_CHECK(!NewBotAI_LateJumpAttackCompatible(0, 1, 1, 0, 0, 0, 300, 50));
	BOOST_CHECK(!NewBotAI_LateJumpAttackCompatible(1, 0, 0, 0, 500, 0, 300, 50));
	BOOST_CHECK(!NewBotAI_LateJumpAttackCompatible(1, 0, 0, 1, 350, 0, 300, 50));
	BOOST_CHECK(NewBotAI_LateJumpAttackCompatible(1, 0, 0, 1, 351, 0, 300, 50));
	BOOST_CHECK(!NewBotAI_LateJumpAttackCompatible(1, 0, 0, 1, 50, 1, 300, 50));
	BOOST_CHECK(NewBotAI_LateJumpAttackCompatible(1, 0, 0, 1, 51, 1, 300, 50));
}

BOOST_AUTO_TEST_CASE( health_recovery_priority_is_bounded_and_yields_to_aggression )
{
	BOOST_CHECK_EQUAL(NewBotAI_RecoveryPriorityBonus(0, -1.0f), 0);
	BOOST_CHECK_GT(NewBotAI_RecoveryPriorityBonus(50, -1.0f),
		NewBotAI_RecoveryPriorityBonus(50, 1.0f));
	BOOST_CHECK_EQUAL(NewBotAI_RecoveryPriorityBonus(100, -1.0f), 30);
	BOOST_CHECK_EQUAL(NewBotAI_RecoveryPriorityBonus(50, 1.0f), 0);
}

BOOST_AUTO_TEST_CASE( push_pull_exposure_suppresses_offense_except_an_immediate_no_exit_threat )
{
	BOOST_CHECK(!BotNav_LedgeOffenseAllowed(1, 200.0f, 1, 1));
	BOOST_CHECK(!BotNav_LedgeOffenseAllowed(1, 80.0f, 0, 0));
	BOOST_CHECK(BotNav_LedgeOffenseAllowed(1, 80.0f, 0, 1));
	BOOST_CHECK(BotNav_LedgeOffenseAllowed(0, 80.0f, 1, 1));
	BOOST_CHECK(BotNav_ExposedStranded(1, 0, 0));
	BOOST_CHECK(!BotNav_ExposedStranded(1, 1, 0));
	BOOST_CHECK(!BotNav_ExposedStranded(1, 0, 1));
	BOOST_CHECK(!BotNav_ExposedStranded(0, 0, 0));
}

BOOST_AUTO_TEST_CASE( passive_duel_mode_walks_near_target_and_mirrors_meditation )
{
	int present = 0, start = 0, linger = 0;
	NewBotAI_PassiveMeditateReaction(1, 0, 1, 100, 1200, &present, &start, &linger);
	BOOST_CHECK_EQUAL(start, 1300);
	NewBotAI_PassiveMeditateReaction(1, 0, 1, 500, 3000, &present, &start, &linger);
	BOOST_CHECK_EQUAL(start, 1300);
	NewBotAI_PassiveMeditateReaction(1, 0, 0, 2000, 3300, &present, &start, &linger);
	BOOST_CHECK_EQUAL(linger, 5300);
	NewBotAI_PassiveMeditateReaction(1, 1, 0, 2100, 0, &present, &start, &linger);
	BOOST_CHECK_EQUAL(linger, 0);
	BOOST_CHECK_EQUAL(NewBotAI_WalkMove(127), 64);
	BOOST_CHECK_EQUAL(NewBotAI_WalkMove(-127), -64);
	BOOST_CHECK_EQUAL(NewBotAI_WalkMove(32), 32);
	BOOST_CHECK(NewBotAI_PassiveWalk(1, 1, 500.0f, 0, 1, 550.0f));
	BOOST_CHECK(!NewBotAI_PassiveWalk(1, 1, 600.0f, 0, 1, 550.0f));
	BOOST_CHECK(!NewBotAI_PassiveWalk(1, 1, 300.0f, 0, 0, 550.0f));
	BOOST_CHECK(!NewBotAI_PassiveWalk(0, 1, 300.0f, 0, 1, 550.0f));
	BOOST_CHECK(!NewBotAI_PassiveWalk(1, 0, 300.0f, 0, 1, 550.0f));
	BOOST_CHECK(!NewBotAI_PassiveWalk(1, 1, 300.0f, 1, 1, 550.0f));

	BOOST_CHECK_EQUAL(NewBotAI_PassiveMeditateAction(1, 1, 200.0f, 0, 0, 0), NEWBOTAI_MEDITATE_START);
	BOOST_CHECK_EQUAL(NewBotAI_PassiveMeditateAction(1, 1, 200.0f, 1, 1, 0), NEWBOTAI_MEDITATE_HOLD);
	BOOST_CHECK_EQUAL(NewBotAI_PassiveMeditateAction(1, 0, -1.0f, 1, 1, 0), NEWBOTAI_MEDITATE_HOLD);
	BOOST_CHECK_EQUAL(NewBotAI_PassiveMeditateAction(1, 0, -1.0f, 1, 0, 0), NEWBOTAI_MEDITATE_STOP);
	BOOST_CHECK_EQUAL(NewBotAI_PassiveMeditateAction(1, 1, 800.0f, 0, 0, 0), NEWBOTAI_MEDITATE_NONE);
	BOOST_CHECK_EQUAL(NewBotAI_PassiveMeditateAction(1, 1, 200.0f, 1, 1, 1), NEWBOTAI_MEDITATE_STOP);
	BOOST_CHECK_EQUAL(NewBotAI_PassiveMeditateAction(0, 1, 200.0f, 1, 1, 0), NEWBOTAI_MEDITATE_STOP);
}

BOOST_AUTO_TEST_CASE( horizontal_pressure_footing_keeps_momentum_and_prepares_links )
{
	int forward = -1, right = 0;
	BOOST_CHECK(NewBotAI_SaberRecipeStance(1, 2));
	BOOST_CHECK(NewBotAI_SaberRecipeStance(0, 3));
	BOOST_CHECK(!NewBotAI_SaberRecipeStance(0, 1));
	BOOST_CHECK_EQUAL(NewBotAI_SaberStartYawOffset(2, 1), 12.0f);
	BOOST_CHECK_EQUAL(NewBotAI_SaberStartYawOffset(2, -1), -8.0f);
	BOOST_CHECK_EQUAL(NewBotAI_SaberStartYawOffset(3, 1), 15.0f);
	NewBotAI_SaberHorizontalPressureFooting(2, 1, 0.1f, 200, &forward, &right);
	BOOST_CHECK_EQUAL(forward, 1);
	BOOST_CHECK_EQUAL(right, 0);
	NewBotAI_SaberHorizontalPressureFooting(2, 1, 0.5f, 120, &forward, &right);
	BOOST_CHECK_EQUAL(forward, 1);
	BOOST_CHECK_EQUAL(right, -1);
	NewBotAI_SaberHorizontalPressureFooting(3, -1, 0.1f, 300, &forward, &right);
	BOOST_CHECK_EQUAL(forward, 1);
	BOOST_CHECK_EQUAL(right, 1);
	NewBotAI_SaberHorizontalPressureFooting(3, -1, 0.9f, 40, &forward, &right);
	BOOST_CHECK_EQUAL(forward, 0);
	BOOST_CHECK_EQUAL(right, 1);
	NewBotAI_SaberHorizontalPressureFooting(1, -1, 0.5f, 100, &forward, &right);
	BOOST_CHECK_EQUAL(forward, 0);
	BOOST_CHECK_EQUAL(right, 1);
}

BOOST_AUTO_TEST_CASE( force_jump_landing_adjustment_ignores_ambiguous_misses )
{
	const float start[] = {0, 0, 0}, target[] = {200, 0, 80};
	const float shortLanding[] = {100, 0, 0}, longLanding[] = {270, 0, 80};
	const float lateralLanding[] = {100, 150, 0}, closeLanding[] = {180, 0, 80};
	const float nearFlag[] = {240, 0, 80};
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpLandingDirection(start, target, shortLanding, 0), 1);
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpLandingDirection(start, target, longLanding, 0), -1);
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpLandingDirection(start, target, lateralLanding, 0), 0);
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpLandingDirection(start, target, closeLanding, 0), 0);
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpLandingDirection(start, target, nearFlag, 0), 0);
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpLandingDirection(start, target, nearFlag, 1), -1);
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpNextHoldAdjustment(0, 1), 40);
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpNextHoldAdjustment(0, -1), -40);
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpNextHoldAdjustment(200, 1), 200);
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpNextHoldAdjustment(-200, -1), -200);
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpChooseTrial(120, 1, 0, 1), 0);
	BOOST_CHECK_EQUAL(BotSFJ_ForceJumpChooseTrial(120, 1, 0, 0), 160);
	BOOST_CHECK(BotSFJ_ImprovisedForceTarget(start, target, 192.0f));
	BOOST_CHECK(!BotSFJ_ImprovisedForceTarget(start, shortLanding, 192.0f));
	BOOST_CHECK(!BotSFJ_ImprovisedForceTarget(start, target, 80.0f));
	BOOST_CHECK(BotSFJ_ImprovisedStatMatches(start, target, 4, start, target, 4));
	BOOST_CHECK(!BotSFJ_ImprovisedStatMatches(start, target, 4, start, target, 5));
	BOOST_CHECK(!BotSFJ_ImprovisedStatMatches(start, target, 4, lateralLanding, target, 4));
}

BOOST_AUTO_TEST_CASE( route_drain_is_grounded_noncritical_recovery_only )
{
	BOOST_CHECK(BotNav_RouteDrainAllowed(1, 1, 0, 1, 1, 1, 1, 1, 1));
	BOOST_CHECK(!BotNav_RouteDrainAllowed(1, 0, 0, 1, 1, 1, 1, 1, 1));
	BOOST_CHECK(!BotNav_RouteDrainAllowed(1, 1, 1, 1, 1, 1, 1, 1, 1));
	BOOST_CHECK(!BotNav_RouteDrainAllowed(1, 1, 0, 1, 0, 1, 1, 1, 1));
	BOOST_CHECK(!BotNav_RouteDrainAllowed(1, 1, 0, 1, 1, 0, 1, 1, 1));
}

BOOST_AUTO_TEST_CASE( defensive_flag_personalities_guard_recover_and_escort_instead_of_hunting )
{
	BOOST_CHECK_EQUAL(BotSFJ_DefensiveFlagGoal(-0.5f, 0, 0, -1.0f, -1.0f),
		BOT_SFJ_GOAL_FLAG_DEFEND);
	BOOST_CHECK_EQUAL(BotSFJ_DefensiveFlagGoal(-0.5f, 0, 1, 200.0f, 1000.0f),
		BOT_SFJ_GOAL_FLAG_RECOVER);
	BOOST_CHECK_EQUAL(BotSFJ_DefensiveFlagGoal(-0.5f, 0, 1, 1000.0f, 200.0f),
		BOT_SFJ_GOAL_ESCORT);
	BOOST_CHECK_EQUAL(BotSFJ_DefensiveFlagGoal(-0.5f, 0, 0, -1.0f, 200.0f),
		BOT_SFJ_GOAL_ESCORT);
	BOOST_CHECK_EQUAL(BotSFJ_DefensiveFlagGoal(-0.5f, 1, 1, 200.0f, -1.0f),
		BOT_SFJ_GOAL_NONE);
	BOOST_CHECK_EQUAL(BotSFJ_DefensiveFlagGoal(0.0f, 0, 0, -1.0f, -1.0f),
		BOT_SFJ_GOAL_NONE);
	BOOST_CHECK_EQUAL(BotSFJ_DefensiveFlagGoal(0.5f, 0, 1, 200.0f, -1.0f),
		BOT_SFJ_GOAL_NONE);
}

BOOST_AUTO_TEST_CASE( defensive_flag_focus_allows_threats_without_leaving_the_base_to_chase )
{
	BOOST_CHECK(BotNav_DefensiveFlagCombatHold(-0.5f, BOT_SFJ_GOAL_FLAG_SCORE,
		1, 600.0f, 600.0f, 0, 0));
	BOOST_CHECK(!BotNav_DefensiveFlagCombatHold(-0.5f, BOT_SFJ_GOAL_FLAG_SCORE,
		1, 256.0f, 600.0f, 0, 0));
	BOOST_CHECK(!BotNav_DefensiveFlagCombatHold(-0.5f, BOT_SFJ_GOAL_FLAG_SCORE,
		1, 600.0f, 600.0f, 0, 1));
	BOOST_CHECK(!BotNav_DefensiveFlagCombatHold(-0.5f, BOT_SFJ_GOAL_FLAG_RECOVER,
		1, 600.0f, 600.0f, 1, 0));
	BOOST_CHECK(BotNav_DefensiveFlagCombatHold(-0.5f, BOT_SFJ_GOAL_ESCORT,
		0, 100.0f, 100.0f, 0, 0));
	BOOST_CHECK(!BotNav_DefensiveFlagCombatHold(-0.5f, BOT_SFJ_GOAL_FLAG_DEFEND,
		1, 512.0f, 768.0f, 0, 0));
	BOOST_CHECK(BotNav_DefensiveFlagCombatHold(-0.5f, BOT_SFJ_GOAL_FLAG_DEFEND,
		1, 512.0f, 769.0f, 0, 0));
	BOOST_CHECK(BotNav_DefensiveFlagCombatHold(-0.5f, BOT_SFJ_GOAL_FLAG_DEFEND,
		1, 513.0f, 768.0f, 0, 0));
	BOOST_CHECK(!BotNav_DefensiveFlagCombatHold(0.0f, BOT_SFJ_GOAL_FLAG_DEFEND,
		1, 1000.0f, 1000.0f, 0, 0));
	BOOST_CHECK(!BotNav_DefensiveFlagCombatHold(-0.5f, BOT_SFJ_GOAL_ENEMY,
		1, 1000.0f, 1000.0f, 0, 0));
}

BOOST_AUTO_TEST_CASE( spawnpoint_team_arguments_reject_partial_numbers_and_unknown_teams )
{
	BOOST_CHECK_EQUAL(G_SpawnPointTeam(""), 0);
	BOOST_CHECK_EQUAL(G_SpawnPointTeam("free"), G_SpawnPointTeam("0"));
	BOOST_CHECK_EQUAL(G_SpawnPointTeam("red"), G_SpawnPointTeam("1"));
	BOOST_CHECK_EQUAL(G_SpawnPointTeam("blue"), G_SpawnPointTeam("2"));
	BOOST_CHECK_EQUAL(G_SpawnPointTeam("red"), 1);
	BOOST_CHECK_EQUAL(G_SpawnPointTeam("blue"), 2);
	const char *invalid[] = { "3", "-1", "1red", "redteam", "spectator", "01", " 1" };
	for (const char *arg : invalid)
		BOOST_CHECK_LT(G_SpawnPointTeam(arg), 0);
}

BOOST_AUTO_TEST_CASE( spawnpoint_pose_matches_telemark_after_spawn_height_adjustment )
{
	const float origin[] = { 12.5f, -72.0f, 24.0f };
	const float viewangles[] = { 20.0f, 135.0f, 15.0f };
	float spawnOrigin[3], spawnAngles[3];

	G_SpawnPointPose(origin, viewangles, 0, spawnOrigin, spawnAngles);
	BOOST_CHECK_EQUAL(spawnOrigin[0], origin[0]);
	BOOST_CHECK_EQUAL(spawnOrigin[1], origin[1]);
	BOOST_CHECK_EQUAL(spawnOrigin[2] + 9.0f, origin[2]);
	BOOST_CHECK_EQUAL(spawnAngles[0], viewangles[0]);
	BOOST_CHECK_EQUAL(spawnAngles[1], viewangles[1]);
	BOOST_CHECK_EQUAL(spawnAngles[2], 0.0f);

	G_SpawnPointPose(origin, viewangles, 1, spawnOrigin, spawnAngles);
	BOOST_CHECK_EQUAL(spawnOrigin[2] + 9.0f, origin[2] + 58.0f);
}

BOOST_AUTO_TEST_CASE( route_edit_selection_separates_overlapping_starts_and_floors )
{
	const float origin[] = { 0.0f, 0.0f, 0.0f };
	const float forward[] = { 1.0f, 0.0f, 0.0f };
	const float east[] = { 400.0f, 0.0f, 0.0f };
	const float west[] = { -400.0f, 0.0f, 0.0f };
	const float upstairs[] = { 0.0f, 0.0f, 65.0f };
	const float distant[] = { 97.0f, 0.0f, 0.0f };
	const float nearby[] = { 20.0f, 0.0f, 0.0f };
	const float boundary[] = { 96.0f, 0.0f, -64.0f };

	BOOST_CHECK_LT(BotSFJ_EditStartScore(origin, origin, east, forward),
		BotSFJ_EditStartScore(origin, origin, west, forward));
	BOOST_CHECK_LT(BotSFJ_EditStartScore(origin, origin, west, forward),
		BotSFJ_EditStartScore(origin, nearby, east, forward));
	BOOST_CHECK_LT(BotSFJ_EditStartScore(origin, upstairs, east, forward), 0.0f);
	BOOST_CHECK_LT(BotSFJ_EditStartScore(origin, distant, east, forward), 0.0f);
	BOOST_CHECK_GE(BotSFJ_EditStartScore(origin, boundary, east, forward), 0.0f);
	BOOST_CHECK(std::isfinite(BotSFJ_EditStartScore(origin, origin, origin, forward)));
}

BOOST_AUTO_TEST_CASE( hit_detection_substeps_are_bounded_and_interpolate_short_angles )
{
	BOOST_CHECK_EQUAL(G_HitDetectionSubsteps(-1), 1);
	BOOST_CHECK_EQUAL(G_HitDetectionSubsteps(0), 1);
	BOOST_CHECK_EQUAL(G_HitDetectionSubsteps(1), 1);
	BOOST_CHECK_EQUAL(G_HitDetectionSubsteps(3), 3);
	BOOST_CHECK_EQUAL(G_HitDetectionSubsteps(99), G_HIT_DETECTION_MAX_SUBSTEPS);
	BOOST_CHECK_CLOSE(G_HitDetectionInterpolateAngle(359.0f, 1.0f, 0.5f), 360.0f, 0.001f);
	BOOST_CHECK_CLOSE(G_HitDetectionInterpolateAngle(1.0f, 359.0f, 0.5f), 0.0f, 0.001f);
}

BOOST_AUTO_TEST_CASE( force_grip_sweep_uses_fresh_contiguous_commands_not_server_frames )
{
	/* Several usercmds can resolve during one server frame. */
	BOOST_CHECK(G_ForceGripSweepContinuous(1, 1000, 1008, 1000, 1000, 0.0f, 1));
	BOOST_CHECK(G_ForceGripSweepContinuous(1, 1000, 1100, 1000, 1100, 4096.0f, 1));
	BOOST_CHECK(!G_ForceGripSweepContinuous(0, 1000, 1008, 1000, 1000, 0.0f, 1));
	BOOST_CHECK(!G_ForceGripSweepContinuous(1, 1000, 1000, 1000, 1050, 0.0f, 1));
	BOOST_CHECK(!G_ForceGripSweepContinuous(1, 1000, 999, 1000, 1050, 0.0f, 1));
	BOOST_CHECK(!G_ForceGripSweepContinuous(1, 1000, 1101, 1000, 1050, 0.0f, 1));
	BOOST_CHECK(!G_ForceGripSweepContinuous(1, 1000, 1008, 1000, 1101, 0.0f, 1));
	BOOST_CHECK(!G_ForceGripSweepContinuous(1, 1000, 1008, 1000, 999, 0.0f, 1));
	/* Teleports, forced view changes and discontinuous origins cannot reuse aim. */
	BOOST_CHECK(!G_ForceGripSweepContinuous(1, 1000, 1008, 1000, 1000, 0.0f, 0));
	BOOST_CHECK(!G_ForceGripSweepContinuous(1, 1000, 1008, 1000, 1000, 4097.0f, 1));
	BOOST_CHECK(!G_ForceGripSweepContinuous(1, 1000, 1008, 1000, 1000, NAN, 1));
}

BOOST_AUTO_TEST_CASE( force_grip_fast_yaw_sweep_samples_crossed_target_in_both_directions )
{
	const float starts[] = { -65.0f, 65.0f, 330.0f, 30.0f };
	const float ends[] = { 65.0f, -65.0f, 30.0f, 330.0f };
	for (int direction = 0; direction < 4; direction++)
	{
		const int samples = G_ForceGripSweepSamples(0.0f, starts[direction],
			0.0f, ends[direction]);
		bool crossedTarget = false;
		/* A target at yaw 2 degrees is not under either endpoint ray. */
		for (int sample = 1; sample <= samples; sample++)
		{
			const float yaw = G_HitDetectionInterpolateAngle(starts[direction],
				ends[direction], (float)sample / samples);
			if (fabsf(G_HitDetectionAngleDelta(yaw, 2.0f)) < 3.0f)
				crossedTarget = true;
		}
		BOOST_CHECK(crossedTarget);
		BOOST_CHECK_LE(samples, G_FORCE_GRIP_SWEEP_MAX_SAMPLES);
	}
	BOOST_CHECK_EQUAL(G_ForceGripSweepSamples(0.0f, 359.0f, 0.0f, 1.0f), 1);
	BOOST_CHECK_EQUAL(G_ForceGripSweepSamples(-89.0f, 0.0f, 89.0f, 180.0f),
		G_FORCE_GRIP_SWEEP_MAX_SAMPLES);
}

BOOST_AUTO_TEST_CASE( strafe_forward_acquisition_beats_higher_rated_backtracking )
{
	BOOST_CHECK( BotSFJ_StartIsBacktrack(200, -0.5f) );
	BOOST_CHECK( !BotSFJ_StartIsBacktrack(20, -1.0f) );
	BOOST_CHECK( !BotSFJ_StartIsBacktrack(200, 0.1f) );
	BOOST_CHECK( BotSFJ_ForwardRouteBetter(10, 0, 1000, 1) );
	BOOST_CHECK( !BotSFJ_ForwardRouteBetter(1000, 1, 10, 0) );
	BOOST_CHECK( !BotSFJ_ForwardRouteBetter(-1, 0, 10, 1) );
	BOOST_CHECK( BotSFJ_ForwardRouteBetter(20, 0, 10, 0) );

	const float edges[16] = { -1, -1, 300, -1, -1, -1, 1, -1,
		-1, -1, -1, 10, -1, -1, -1, -1 };
	const float seeds[4] = { 100, 1, -1, -1 };
	const int backtrack[4] = { 0, 1, 1, 1 };
	float costs[4];
	int first[4], parent[4], path[4];
	BotSFJ_RoutePathsDirected(4, edges, seeds, costs, first, parent, backtrack);
	BOOST_CHECK_EQUAL( first[3], 0 );
	BOOST_CHECK_EQUAL( costs[3], 410.0f );
	BOOST_REQUIRE_EQUAL( BotSFJ_WalkPath(3, parent, 4, path, 4), 3 );
	BOOST_CHECK_EQUAL( path[0], 0 );
	BOOST_CHECK_EQUAL( path[1], 2 );
	BOOST_CHECK_EQUAL( path[2], 3 );
}

BOOST_AUTO_TEST_CASE( strafe_ffa_hunt_skips_private_duel_participants )
{
	BOOST_CHECK( BotNav_HuntTargetAvailable(1, 1, 0, 0, 0, 3, 0, -1, 0, -1, 2) );
	BOOST_CHECK( BotNav_HuntTargetAvailable(1, 1, 0, 0, 0, 3, 1, 2, 0, -1, 2) );
	BOOST_CHECK( !BotNav_HuntTargetAvailable(1, 1, 0, 0, 0, 3, 1, 4, 0, -1, 2) );
	BOOST_CHECK( BotNav_HuntTargetAvailable(1, 1, 0, 0, 0, 3, 1, 2, 1, 3, 2) );
	BOOST_CHECK( !BotNav_HuntTargetAvailable(1, 1, 0, 0, 0, 4, 1, 2, 1, 3, 2) );
	BOOST_CHECK( !BotNav_HuntTargetAvailable(1, 1, 0, 0, 1, 3, 0, -1, 0, -1, 2) );
	BOOST_CHECK( !BotNav_HuntTargetAvailable(1, 1, 0, 1, 0, 3, 0, -1, 0, -1, 2) );
	BOOST_CHECK( !BotNav_HuntTargetAvailable(1, 0, 0, 0, 0, 3, 0, -1, 0, -1, 2) );
}

BOOST_AUTO_TEST_CASE( strafe_hazard_force_prefers_safe_lethal_displacement )
{
	BOOST_CHECK_EQUAL( BotNav_HazardForceChoice(1, 1, 1, 1, 0, 1), 1 );
	BOOST_CHECK_EQUAL( BotNav_HazardForceChoice(1, 1, 0, 1, 0, 1), 2 );
	BOOST_CHECK_EQUAL( BotNav_HazardForceChoice(1, 1, 0, 0, 1, 0), 0 );
	BOOST_CHECK_EQUAL( BotNav_HazardForceChoice(1, 1, 0, 1, 1, 0), 1 );
	BOOST_CHECK_EQUAL( BotNav_HazardForceChoice(1, 1, 0, 0, 1, 1), 0 );
	BOOST_CHECK_EQUAL( BotNav_HazardForceChoice(0, 1, 1, 1, 0, 1), 2 );
	BOOST_CHECK_EQUAL( BotNav_HazardForceChoice(0, 0, 1, 1, 0, 1), 0 );
}

BOOST_AUTO_TEST_CASE( strafe_hazard_force_uses_enemy_relative_direction_and_priority )
{
	const float enemyX = 120.0f, enemyY = 160.0f;
	const float pushX = enemyX + 64.0f * BotNav_HazardDisplacementAxis(0.6f, 0);
	const float pushY = enemyY + 64.0f * BotNav_HazardDisplacementAxis(0.8f, 0);
	const float pullX = enemyX + 64.0f * BotNav_HazardDisplacementAxis(0.6f, 1);
	const float pullY = enemyY + 64.0f * BotNav_HazardDisplacementAxis(0.8f, 1);
	BOOST_CHECK( pushX * pushX + pushY * pushY > enemyX * enemyX + enemyY * enemyY );
	BOOST_CHECK( pullX * pullX + pullY * pullY < enemyX * enemyX + enemyY * enemyY );
	BOOST_CHECK( BotNav_HazardMayOverride(0, 0, 0) );
	BOOST_CHECK( !BotNav_HazardMayOverride(0, 1, 0) );
	BOOST_CHECK( BotNav_HazardMayOverride(1, 1, 0) );
	BOOST_CHECK( !BotNav_HazardMayOverride(1, 1, 1) );
}

BOOST_AUTO_TEST_CASE( strafe_routes_hold_combat_through_air_and_ground )
{
	BOOST_CHECK( BotNav_RouteCombatHold(1, 1, 1, 0, 0, 0) );
	BOOST_CHECK( BotNav_RouteCombatHold(1, 1, 0, 1, 0, 0) );
	BOOST_CHECK( BotNav_RouteCombatHold(1, 0, 1, 0, 0, 0) );
	BOOST_CHECK( BotNav_RouteCombatHold(1, 0, 0, 1, 0, 0) );
	BOOST_CHECK( !BotNav_RouteCombatHold(1, 0, 1, 0, 1, 0) );
	BOOST_CHECK( BotSFJ_RouteInputCommitted(1, 0, BOT_SFJ_PHASE_AIR) );
}

BOOST_AUTO_TEST_CASE( strafe_wall_grab_recovery_requires_legal_safe_unowned_jump )
{
	BOOST_CHECK( BotNav_WallGrabRecoveryAllows(1, 1, 1, 0) );
	BOOST_CHECK( !BotNav_WallGrabRecoveryAllows(0, 1, 1, 0) );
	BOOST_CHECK( !BotNav_WallGrabRecoveryAllows(1, 0, 1, 0) );
	BOOST_CHECK( !BotNav_WallGrabRecoveryAllows(1, 1, 0, 0) );
	BOOST_CHECK( !BotNav_WallGrabRecoveryAllows(1, 1, 1, 1) );
}

BOOST_AUTO_TEST_CASE( strafe_force_cast_requires_target_in_engine_aim_arc )
{
	BOOST_CHECK( BotNav_ForceAimArcAllows(30.0f, 0.0f, 60.0f, 0.866f) );
	BOOST_CHECK( !BotNav_ForceAimArcAllows(31.0f, 0.0f, 60.0f, 0.857f) );
	BOOST_CHECK( BotNav_ForceAimArcAllows(-53.0f, 0.0f, 180.0f, 0.602f) );
	BOOST_CHECK( !BotNav_ForceAimArcAllows(-54.0f, 0.0f, 180.0f, 0.588f) );
	BOOST_CHECK( !BotNav_ForceAimArcAllows(179.0f, 0.0f, 180.0f, -0.999f) );
	BOOST_CHECK( !BotNav_ForceAimArcAllows(0.0f, NAN, 180.0f, 1.0f) );
}

BOOST_AUTO_TEST_CASE( strafe_wall_recovery_needs_reachable_clearance_above_the_lip )
{
	BOOST_CHECK( BotNav_WallLedgeReachable(0.0f, 120.0f, 144.0f, 176.0f) );
	BOOST_CHECK( !BotNav_WallLedgeReachable(0.0f, 120.0f, 192.0f, 176.0f) );
	BOOST_CHECK( !BotNav_WallLedgeReachable(0.0f, 120.0f, 120.0f, 176.0f) );
	BOOST_CHECK( !BotNav_WallLedgeReachable(0.0f, -32.0f, 144.0f, 176.0f) );
	BOOST_CHECK( !BotNav_WallLedgeReachable(0.0f, 120.0f, NAN, 176.0f) );
	BOOST_CHECK( !BotNav_WallRecoveryHoldJump(1, 1, 1, 144.0f, 0.0f, 336.0f) );
	BOOST_CHECK( BotNav_WallRecoveryHoldJump(0, 1, 1, 144.0f, 40.0f, 336.0f) );
	BOOST_CHECK( !BotNav_WallRecoveryHoldJump(0, 0, 1, 144.0f, 40.0f, 336.0f) );
	BOOST_CHECK( !BotNav_WallRecoveryHoldJump(0, 1, 0, 144.0f, 40.0f, 336.0f) );
	BOOST_CHECK( !BotNav_WallRecoveryHoldJump(0, 1, 1, 144.0f, 144.0f, 336.0f) );
	BOOST_CHECK( !BotNav_WallRecoveryHoldJump(0, 1, 1, 144.0f, 40.0f, -20.0f) );
}

BOOST_AUTO_TEST_CASE( strafe_available_prefix_keeps_its_own_evidence_and_endpoint )
{
	const int available[5] = { 1, 1, 0, 1, 1 };
	int failures[BOT_SFJ_TRACK_MAX_NODES] = {};
	int passes[BOT_SFJ_TRACK_MAX_NODES] = {};
	failures[2] = 100;
	passes[0] = passes[1] = 10;
	const int end = BotSFJ_AvailablePrefixEnd(available, 5, 0);
	int attempts, successes;
	BOOST_CHECK_EQUAL( end, 2 );
	BOOST_CHECK_EQUAL( BotSFJ_AvailablePrefixEnd(available, 5, 2), 2 );
	BOOST_CHECK_EQUAL( BotSFJ_AvailablePrefixEnd(available, 5, 3), 5 );
	BOOST_CHECK_EQUAL( BotSFJ_HopRangeEvidence(failures, passes, 0, end,
		&attempts, &successes), 1.0f );
	BOOST_CHECK_EQUAL( attempts, 20 );
	BOOST_CHECK_EQUAL( successes, 20 );
	BOOST_CHECK( BotSFJ_HopRangeEvidence(failures, passes, 0, 5,
		&attempts, &successes) > 0.8f );
}

BOOST_AUTO_TEST_CASE( strafe_forward_priority_still_allows_a_necessary_detour )
{
	const float edges[9] = { -1, -1, 20000, -1, -1, 100, -1, -1, -1 };
	const float seeds[3] = { 10, 10, -1 };
	const int backtrack[3] = { 0, 1, 1 };
	float costs[3];
	int first[3], parent[3];
	BotSFJ_RoutePathsDirected(3, edges, seeds, costs, first, parent, backtrack);
	BOOST_CHECK_EQUAL( first[2], 0 );
	BOOST_CHECK_LT( BotSFJ_GoalRouteScore(1000, 100, costs[2]), 0 );
	BotSFJ_RoutePathsWithParents(3, edges, seeds, costs, first, parent);
	BOOST_CHECK_EQUAL( first[2], 1 );
	BOOST_CHECK_GT( BotSFJ_GoalRouteScore(1000, 100, costs[2]), 0 );
}

BOOST_AUTO_TEST_CASE( strafe_recent_hop_evidence_recovers_without_losing_death_gates )
{
	int failures = std::numeric_limits<int>::max(), passes = 0;
	BotSFJ_HopEvidenceBound(&failures, &passes);
	BOOST_CHECK_LE( failures, 16 );
	const float before = BotSFJ_HopReliability(failures, passes);
	for (int i = 0; i < 1000; ++i)
		BotSFJ_HopEvidenceNote(&failures, &passes, 1);
	BOOST_CHECK_GT( BotSFJ_HopReliability(failures, passes), before );
	BOOST_CHECK_GT( BotSFJ_HopReliability(failures, passes), 0.8f );
	BOOST_CHECK( BotSFJ_TrackHopTrusted(0, failures, passes) );
	BOOST_CHECK( !BotSFJ_TrackHopTrusted(1, failures, passes) );
	for (int i = 0; i < 100000; ++i)
	{
		BotSFJ_HopEvidenceNote(&failures, &passes, i % 10 != 0);
		BOOST_REQUIRE_LE( failures + passes, 25 );
	}
	BOOST_CHECK_GT( BotSFJ_HopReliability(failures, passes), 0.6f );
	BOOST_CHECK_GE( BotSFJ_HopReliability(10000, 0), 0.25f );
}

BOOST_AUTO_TEST_CASE( strafe_late_ground_restart_gets_a_fresh_approach_window )
{
	BOOST_CHECK( BotSFJ_HopNeedsApproach(1, 0, 300, 10) );
	BOOST_CHECK( !BotSFJ_HopNeedsApproach(1, 1, 300, 10) );
	BOOST_CHECK( !BotSFJ_HopNeedsApproach(0, 0, 300, 10) );
	BOOST_CHECK( !BotSFJ_HopNeedsApproach(1, 0, 8, 10) );
	BOOST_CHECK( !BotSFJ_HopNeedsApproach(1, 0, -1, 100) );
	BOOST_CHECK( !BotSFJ_ApproachTimedOut(30000, 31000, 32000) );
	BOOST_CHECK( BotSFJ_ApproachTimedOut(30000, 31000, 33001) );
	BOOST_CHECK( BotSFJ_ApproachTimedOut(30000, 50000, 50001) );
}

BOOST_AUTO_TEST_CASE( strafe_connections_cover_eight_travel_directions )
{
	for (int i = 0; i < 8; ++i)
	{
		const float yaw = i * 0.7853981633974483f;
		BOOST_CHECK_EQUAL( BotSFJ_DirectionSector(cosf(yaw), sinf(yaw)), i );
	}
}

BOOST_AUTO_TEST_CASE( strafe_flag_goals_prioritize_scoring_and_closer_recovery )
{
	BOOST_CHECK_EQUAL( BotSFJ_FlagGoal(1, 1, 100, 50), BOT_SFJ_GOAL_FLAG_SCORE );
	BOOST_CHECK_EQUAL( BotSFJ_FlagGoal(0, 0, 100, 50), BOT_SFJ_GOAL_FLAG_ATTACK );
	BOOST_CHECK_EQUAL( BotSFJ_FlagGoal(0, 1, 100, 200), BOT_SFJ_GOAL_FLAG_RECOVER );
	BOOST_CHECK_EQUAL( BotSFJ_FlagGoal(0, 1, 200, 100), BOT_SFJ_GOAL_FLAG_ATTACK );
	BOOST_CHECK_EQUAL( BotSFJ_FlagGoal(0, 1, 100, -1), BOT_SFJ_GOAL_FLAG_RECOVER );
	BOOST_CHECK_EQUAL( BotSFJ_FlagGoal(0, 1, -1, 100), BOT_SFJ_GOAL_FLAG_ATTACK );
}

BOOST_AUTO_TEST_CASE( strafe_speed_rating_rewards_sustained_speed_not_circle_start )
{
	BOOST_CHECK( BotSFJ_RouteSpeedRating(600, 800) > BotSFJ_RouteSpeedRating(300, 900) );
	BOOST_CHECK( BotSFJ_RouteSpeedRating(600, 900) > BotSFJ_RouteSpeedRating(600, 800) );
	BOOST_CHECK_EQUAL( BotSFJ_RouteSpeedRating(-1, 800), 0.0f );
	BOOST_CHECK_EQUAL( BotSFJ_RouteSpeedRating(std::numeric_limits<float>::quiet_NaN(), 800), 0.0f );
}

BOOST_AUTO_TEST_CASE( strafe_replacements_require_newer_proven_speed_and_completions )
{
	BOOST_CHECK( BotSFJ_RouteSupersedes(1, 20, 40, 1, 10, 9, 10, 8, 600, 500, 5, 4) );
	BOOST_CHECK( !BotSFJ_RouteSupersedes(0, 20, 40, 1, 10, 9, 10, 8, 600, 500, 5, 4) );
	BOOST_CHECK( !BotSFJ_RouteSupersedes(1, 20, 40, 0, 10, 9, 10, 8, 600, 500, 5, 4) );
	BOOST_CHECK( !BotSFJ_RouteSupersedes(1, 20, 40, 1, 3, 3, 10, 8, 600, 500, 5, 4) );
	BOOST_CHECK( !BotSFJ_RouteSupersedes(1, 20, 40, 1, 10, 7, 10, 8, 600, 500, 5, 4) );
	BOOST_CHECK( !BotSFJ_RouteSupersedes(1, 20, 40, 1, 10, 9, 10, 8, 525, 500, 5, 4) );
	BOOST_CHECK( !BotSFJ_RouteSupersedes(1, 20, 40, 1, 10, 9, 10, 8, 600, 500, 3, 4) );
	BOOST_CHECK( !BotSFJ_RouteSupersedes(1, 97, 40, 1, 10, 9, 10, 8, 600, 500, 5, 4) );
	BOOST_CHECK( !BotSFJ_RouteSupersedes(1, 20, 193, 1, 10, 9, 10, 8, 600, 500, 5, 4) );
}

BOOST_AUTO_TEST_CASE( strafe_walk_graph_keeps_the_complete_goal_path )
{
	const float edges[16] = { -1, 100, -1, -1, -1, -1, 100, -1,
		-1, -1, -1, 100, -1, -1, -1, -1 };
	const float seed[4] = { 20, -1, -1, -1 };
	float cost[4];
	int first[4], parent[4], path[4];
	BotSFJ_RoutePathsWithParents(4, edges, seed, cost, first, parent);
	BOOST_CHECK_EQUAL( cost[3], 320.0f );
	BOOST_CHECK_EQUAL( first[3], 0 );
	BOOST_REQUIRE_EQUAL( BotSFJ_WalkPath(3, parent, 4, path, 4), 4 );
	for (int i = 0; i < 4; ++i)
		BOOST_CHECK_EQUAL( path[i], i );
	BOOST_CHECK_EQUAL( BotSFJ_WalkPath(3, parent, 4, path, 3), 0 );
	parent[0] = 3;
	BOOST_CHECK_EQUAL( BotSFJ_WalkPath(3, parent, 4, path, 4), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_WalkPath(4, parent, 4, path, 4), 0 );
}

BOOST_AUTO_TEST_CASE( strafe_recorded_corners_turn_without_overshoot )
{
	/* A sharp corner at speed needs the full 90 degrees, never more (more only brakes). */
	const float cap = BotSFJ_CornerWishCap(1, 100, 200, 600, 250, 1);
	BOOST_CHECK_EQUAL( cap, BOT_SFJ_CORNER_OFFSET_MAX );
	BOOST_CHECK_EQUAL( BotSFJ_CornerWishCap(0, 100, 200, 600, 250, 1), BOT_SFJ_WISH_OFFSET_MAX );
	BOOST_CHECK_EQUAL( BotSFJ_CornerWishCap(1, 0, 200, 600, 250, 1), BOT_SFJ_WISH_OFFSET_MAX );
	/* A gentle turn over a long way needs only part of the extra offset. */
	{
		const float gentle = BotSFJ_CornerRequiredOffset(3, 2000, 400, 250, 1);
		BOOST_CHECK( gentle >= BOT_SFJ_WISH_OFFSET_MAX && gentle < BOT_SFJ_CORNER_OFFSET_MAX );
		BOOST_CHECK( BotSFJ_CornerRequiredOffset(6, 2000, 400, 250, 1) >= gentle );
	}
	const float left = BotSFJ_CommandYawCapped(100, 600, 0, 250, 1, 0.033f, 1, cap);
	const float right = BotSFJ_CommandYawCapped(-100, 600, 0, 250, 1, 0.033f, -1, cap);
	BOOST_CHECK_CLOSE( left, 90.0f, 0.001f );
	BOOST_CHECK_CLOSE( right, -90.0f, 0.001f );
	/* A small remaining turn is not overshot: the wish stays at the gain angle. */
	BOOST_CHECK_CLOSE( BotSFJ_CommandYawCapped(20, 600, 0, 250, 1, 0.033f, 1, cap),
		BotSFJ_CommandYaw(20, 600, 0, 250, 1, 0.033f, 1), 0.001f );
	BOOST_CHECK_EQUAL( BotSFJ_CommandYawCapped(20, 600, 0, 250, 1, 0.033f, 1, 74),
		BotSFJ_CommandYaw(20, 600, 0, 250, 1, 0.033f, 1) );
}

BOOST_AUTO_TEST_CASE( strafe_wall_runs_preserve_legality_combat_and_retry_gates )
{
	BOOST_CHECK( BotSFJ_WallRunAllows(1, 1, 0, 3, 1, 5, 0, 1) );
	BOOST_CHECK( !BotSFJ_WallRunAllows(0, 1, 0, 3, 1, 5, 0, 1) );
	BOOST_CHECK( !BotSFJ_WallRunAllows(1, 0, 0, 3, 1, 5, 0, 1) );
	BOOST_CHECK( !BotSFJ_WallRunAllows(1, 1, 1, 3, 1, 5, 0, 1) );
	BOOST_CHECK( !BotSFJ_WallRunAllows(1, 1, 0, 2, 1, 5, 0, 1) );
	BOOST_CHECK( !BotSFJ_WallRunAllows(1, 1, 0, 4, 1, 5, 0, 1) );
	BOOST_CHECK( !BotSFJ_WallRunAllows(1, 1, 0, 3, 0, 5, 0, 1) );
	BOOST_CHECK( !BotSFJ_WallRunAllows(1, 1, 0, 3, 1, 4, 0, 1) );
	BOOST_CHECK( !BotSFJ_WallRunAllows(1, 1, 0, 3, 1, 5, 1, 1) );
	BOOST_CHECK( !BotSFJ_WallRunAllows(1, 1, 0, 3, 1, 5, 0, 0) );
}

BOOST_AUTO_TEST_CASE( strafe_ledge_escape_never_overrides_airborne_or_exclusive_inputs )
{
	BOOST_CHECK( BotSFJ_LedgeRecoveryAllows(1, 0, 0) );
	BOOST_CHECK( !BotSFJ_LedgeRecoveryAllows(0, 0, 0) );
	BOOST_CHECK( !BotSFJ_LedgeRecoveryAllows(1, 1, 0) );
	BOOST_CHECK( !BotSFJ_LedgeRecoveryAllows(1, 0, 1) );
}

BOOST_AUTO_TEST_CASE( merc_ranged_modes_respect_ammo_and_forced_fire )
{
	BOOST_CHECK( BotCombat_ModeUsable( 1, 5, 5, 0, 0 ) );
	BOOST_CHECK( !BotCombat_ModeUsable( 1, 4, 5, 0, 0 ) );
	BOOST_CHECK( !BotCombat_ModeUsable( 0, 100, 5, 0, 0 ) );
	BOOST_CHECK( !BotCombat_ModeUsable( 1, 5, 5, 1, 1 ) );
	BOOST_CHECK( !BotCombat_ModeUsable( 1, 5, 5, 2, 0 ) );
	BOOST_CHECK( BotCombat_ModeUsable( 1, 5, 5, 2, 1 ) );
}

BOOST_AUTO_TEST_CASE( merc_weapon_preferences_are_soft_and_distance_aware )
{
	for (int skill = 1; skill <= 2; ++skill)
		BOOST_CHECK_EQUAL( BotCombat_WeaponScore( skill, 200, 1, 7, 0, 0 ), 7 );
	for (int skill = 3; skill <= 6; ++skill)
	{
		BOOST_CHECK( BotCombat_WeaponScore( skill, 75, 1, 1, 0, 0 ) >
			BotCombat_WeaponScore( skill, 200, 1, 10, 0, 0 ) );
		BOOST_CHECK( BotCombat_WeaponScore( skill, 200, 1, 10, 0, 0 ) > -10000 );
	}
	for (int skill = 7; skill <= 10; ++skill)
	{
		BOOST_CHECK( BotCombat_WeaponScore( skill, 200, 1, 1, 0, 0 ) >
			BotCombat_WeaponScore( skill, 75, 1, 10, 0, 0 ) );
		BOOST_CHECK( BotCombat_WeaponScore( skill, 200, 0.1f, 1, 0, 0 ) <
			BotCombat_WeaponScore( skill, 75, 1, 10, 0, 0 ) );
	}
}

BOOST_AUTO_TEST_CASE( merc_close_range_safety_beats_dps_without_banning_fallback )
{
	for (int skill = 1; skill <= 10; ++skill)
		BOOST_CHECK( BotCombat_WeaponScore( skill, 25, 1, 1, 1, 0 ) >
			BotCombat_WeaponScore( skill, 200, 1, 10, 1, 1 ) );
	BOOST_CHECK( BotCombat_WeaponScore( 10, 200, 1, 10, 1, 1 ) > -1.0e20f );
}

BOOST_AUTO_TEST_CASE( merc_splash_probe_keeps_firing_pitch_and_muzzle_offset )
{
	const float muzzle[] = { 12, 8, 64 };
	const float downward[] = { 0.6f, 0, -0.8f };
	const float upward[] = { 0.6f, 0, 0.8f };
	float end[3];
	BotCombat_SplashTraceEnd( muzzle, downward, 208, end );
	BOOST_CHECK_CLOSE( end[0], 136.8f, 0.001f );
	BOOST_CHECK_EQUAL( end[1], 8 );
	BOOST_CHECK_CLOSE( end[2], -102.4f, 0.001f );
	BotCombat_SplashTraceEnd( muzzle, upward, 208, end );
	BOOST_CHECK_CLOSE( end[2], 230.4f, 0.001f );
}

BOOST_AUTO_TEST_CASE( merc_resupply_prioritizes_ammo_that_restores_owned_ranged_weapon )
{
	BOOST_CHECK_EQUAL( BotCombat_PickupPriority( 0, 1, 0, 0 ), 0 );
	BOOST_CHECK_EQUAL( BotCombat_PickupPriority( 1, 0, 1, 0 ), 0 );
	BOOST_CHECK( BotCombat_PickupPriority( 1, 0, 1, 1 ) >
		BotCombat_PickupPriority( 1, 1, 0, 0 ) );
	BOOST_CHECK( BotCombat_PickupPriority( 1, 1, 0, 0 ) > 0 );
}

BOOST_AUTO_TEST_CASE( long_range_ranged_weapons_outrank_lightning_but_not_pistols )
{
	BOOST_CHECK( BotCombat_LongRangeWeaponPreferred( 1, 0, 600.0f ) );
	BOOST_CHECK( !BotCombat_LongRangeWeaponPreferred( 1, 0, 599.0f ) );
	BOOST_CHECK( !BotCombat_LongRangeWeaponPreferred( 1, 1, 1000.0f ) );
	BOOST_CHECK( !BotCombat_LongRangeWeaponPreferred( 0, 0, 1000.0f ) );
}

BOOST_AUTO_TEST_CASE( opportunistic_pickups_favor_survival_and_useful_supplies )
{
	BOOST_CHECK( BotCombat_UsefulPickupPriority( 1, 0, 0, 0, 0, 0 ) >
		BotCombat_UsefulPickupPriority( 0, 1, 0, 0, 0, 0 ) );
	BOOST_CHECK( BotCombat_UsefulPickupPriority( 0, 1, 0, 0, 0, 0 ) >
		BotCombat_UsefulPickupPriority( 0, 0, 1, 0, 0, 0 ) );
	BOOST_CHECK( BotCombat_UsefulPickupPriority( 0, 0, 1, 0, 0, 0 ) >
		BotCombat_UsefulPickupPriority( 0, 0, 0, 1, 0, 0 ) );
	BOOST_CHECK_EQUAL( BotCombat_UsefulPickupPriority( 0, 0, 0, 0, 0, 0 ), 0 );
}

BOOST_AUTO_TEST_CASE( saber_idle_approach_releases_cached_zero_footing_not_defense )
{
	BOOST_CHECK( BotCombat_RefreshIdleFooting( 1, 0, 0, 200, 1, 0 ) );
	BOOST_CHECK( BotCombat_RefreshIdleFooting( 1, 0, 0, 150, 1, -1 ) );
	BOOST_CHECK( !BotCombat_RefreshIdleFooting( 0, 0, 0, 200, 1, 0 ) );
	BOOST_CHECK( !BotCombat_RefreshIdleFooting( 1, 1, 0, 200, 1, 0 ) );
	BOOST_CHECK( !BotCombat_RefreshIdleFooting( 1, 0, 1, 200, 1, 0 ) );
	BOOST_CHECK( !BotCombat_RefreshIdleFooting( 1, 0, 0, 80, 1, 0 ) );
	BOOST_CHECK( !BotCombat_RefreshIdleFooting( 1, 0, 0, 200, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( saber_blocked_approach_tries_forward_lanes_before_safe_exits )
{
	BOOST_CHECK_EQUAL( BotCombat_FootingFallbackForward( 1, 0, 0 ), 1 );
	BOOST_CHECK_EQUAL( BotCombat_FootingFallbackForward( 1, 0, 1 ), 1 );
	BOOST_CHECK_EQUAL( BotCombat_FootingFallbackForward( 1, 0, 2 ), 0 );
	BOOST_CHECK_EQUAL( BotCombat_FootingFallbackForward( 1, 0, 4 ), -1 );
	BOOST_CHECK_EQUAL( BotCombat_FootingFallbackForward( 1, 1, 0 ), -1 );
	BOOST_CHECK_EQUAL( BotCombat_FootingFallbackForward( 0, 0, 0 ), -1 );
}

BOOST_AUTO_TEST_CASE( saber_and_force_duels_approach_from_safe_distance_without_empty_swings )
{
	for (int saberOnly = 0; saberOnly <= 1; ++saberOnly)
	{
		for (int distance = 150; distance <= 250; distance += 50)
		{
			newbotai_saber_tactic_context_t context = {};
			context.saberOnlyDuel = saberOnly;
			context.saberCombat = 1;
			context.skill = 7;
			context.ourTotalHealth = context.enemyTotalHealth = 100;
			context.enemyDistance = (float)distance;
			const auto tactic = NewBotAI_GetCorrectSaberTactic( context );
			const auto command = NewBotAI_PlanSaberCommand( context, tactic,
				NEWBOTAI_SABER_BASIC, 0, 1, 1, 1, 1, 0 );
			BOOST_CHECK_EQUAL( command.forward, 1 );
			BOOST_CHECK_EQUAL( command.attack, 0 );
		}
	}
}

BOOST_AUTO_TEST_CASE( strafejump_frequency_and_waypoint_skip_safety )
{
	BOOST_CHECK_EQUAL( BotSFJ_StartIntervalMs( 0 ), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_StartIntervalMs( -1 ), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_StartIntervalMs( 100 ), 1000 );
	BOOST_CHECK_EQUAL( BotSFJ_StartIntervalMs( 200 ), 500 );
	BOOST_CHECK_EQUAL( BotSFJ_StartIntervalMs( 2000 ), 100 );
	BOOST_CHECK_EQUAL( BotSFJ_CombatStartInterval(100, 0, 0), 1000 );
	BOOST_CHECK_EQUAL( BotSFJ_CombatStartInterval(100, 10, 10), 800 );
	BOOST_CHECK_EQUAL( BotSFJ_CombatStartInterval(100, 30, 30), 700 );
	BOOST_CHECK_EQUAL( BotSFJ_CombatStartInterval(100, -30, -30), 1300 );
	BOOST_CHECK_EQUAL( BotSFJ_CombatStartInterval(0, 30, 30), 0 );
	BOOST_CHECK( BotSFJ_WaypointSkipAllows( 0, 0.0f, 1.0f, 1 ) );
	BOOST_CHECK( !BotSFJ_WaypointSkipAllows( 1, 0.0f, 1.0f, 1 ) );
	BOOST_CHECK( !BotSFJ_WaypointSkipAllows( 0, 33.0f, 1.0f, 1 ) );
	BOOST_CHECK( !BotSFJ_WaypointSkipAllows( 0, 0.0f, 0.8f, 1 ) );
	BOOST_CHECK( !BotSFJ_WaypointSkipAllows( 0, 0.0f, 1.0f, 0 ) );
}

BOOST_AUTO_TEST_CASE( strafejump_settings_and_drop_limits_are_finite_and_bounded )
{
	BOOST_CHECK_EQUAL( BotSFJ_ClampSetting( -1, 0, 200 ), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_ClampSetting( 80, 0, 200 ), 80 );
	BOOST_CHECK_EQUAL( BotSFJ_ClampSetting( 201, 0, 200 ), 200 );
	BOOST_CHECK_EQUAL( BotSFJ_ClampSetting( std::numeric_limits<float>::quiet_NaN(), 32, 200 ), 32 );
	BOOST_CHECK_EQUAL( BotSFJ_ClampSetting( std::numeric_limits<float>::infinity(), 32, 200 ), 32 );
	BOOST_CHECK( BotSFJ_HeightAllows( -200, 32, 200 ) );
	BOOST_CHECK( BotSFJ_HeightAllows( 32, 32, 200 ) );
	BOOST_CHECK( !BotSFJ_HeightAllows( -201, 32, 200 ) );
	BOOST_CHECK( !BotSFJ_HeightAllows( 33, 32, 200 ) );
	BOOST_CHECK( !BotSFJ_HeightAllows( std::numeric_limits<float>::quiet_NaN(), 32, 200 ) );
}

BOOST_AUTO_TEST_CASE( strafejump_track_nodes_measure_progress_not_exact_touchdown )
{
	const float from[] = { 0, 0, 0 };
	const float node[] = { 100, 0, 0 };
	const float beyond[] = { 200, 80, 200 };
	const float offRoute[] = { 200, 81, 200 };
	const float wrongHeight[] = { 100, 0, 65 };
	const float near[] = { 20, 0, 0 };
	BOOST_CHECK( BotSFJ_TrackNodePassed( beyond, from, node, 0, 80, 64 ) );
	BOOST_CHECK( !BotSFJ_TrackNodePassed( offRoute, from, node, 0, 80, 64 ) );
	BOOST_CHECK( !BotSFJ_TrackNodePassed( wrongHeight, from, node, 1, 80, 64 ) );
	BOOST_CHECK( BotSFJ_TrackNodePassed( wrongHeight, from, node, 0, 80, 64 ) );
	BOOST_CHECK( BotSFJ_TrackNodePassed( near, from, node, 1, 80, 64 ) );
	BOOST_CHECK( !BotSFJ_TrackNodePassed( beyond, node, node, 0, 80, 64 ) );
}

BOOST_AUTO_TEST_CASE( strafejump_continuity_uses_speed_hysteresis )
{
	BOOST_CHECK( !BotSFJ_ContinuitySlowedOut( 420, 250, 250 ) );
	BOOST_CHECK( BotSFJ_ContinuitySlowedOut( 420, 180, 250 ) );
	BOOST_CHECK( !BotSFJ_ContinuitySlowedOut( 260, 180, 250 ) );
	BOOST_CHECK( !BotSFJ_ContinuitySlowedOut( 420, 200, 250 ) );
	BOOST_CHECK( !BotSFJ_ContinuitySlowedOut( 420, 180, 0 ) );
}

BOOST_AUTO_TEST_CASE( strafejump_drop_links_keep_all_existing_route_gates )
{
	BOOST_CHECK( BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, -200, -200, 0.9f, 0, 200 ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, 33, 0, 1, 0, 200 ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, -201, 0, 1, 0, 200 ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, 0, -201, 1, 0, 200 ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 1, 1, 1, 0, 0, 1, 0, 200 ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 0, 1, 0, 0, 1, 0, 200 ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 0, 0, 0, 1, 0, 200 ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, 0, 0, 0.89f, 0, 200 ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, 0, 0, 1, -1, 200 ) );
}

BOOST_AUTO_TEST_CASE( navigation_soft_overrides_require_live_validated_strafe_ownership )
{
	BOOST_CHECK( BotNav_PreserveValidatedStrafe( 1, 1, 1, 1, 1, 1, 0, 0 ) );
	BOOST_CHECK( !BotNav_PreserveValidatedStrafe( 0, 1, 1, 1, 1, 1, 0, 0 ) );
	BOOST_CHECK( !BotNav_PreserveValidatedStrafe( 1, 0, 1, 1, 1, 1, 0, 0 ) );
	BOOST_CHECK( !BotNav_PreserveValidatedStrafe( 1, 1, 0, 1, 1, 1, 0, 0 ) );
	BOOST_CHECK( !BotNav_PreserveValidatedStrafe( 1, 1, 1, 0, 1, 1, 0, 0 ) );
	BOOST_CHECK( !BotNav_PreserveValidatedStrafe( 1, 1, 1, 1, 0, 1, 0, 0 ) );
	BOOST_CHECK( !BotNav_PreserveValidatedStrafe( 1, 1, 1, 1, 1, 0, 0, 0 ) );
	BOOST_CHECK( !BotNav_PreserveValidatedStrafe( 1, 1, 1, 1, 1, 1, 1, 0 ) );
	BOOST_CHECK( !BotNav_PreserveValidatedStrafe( 1, 1, 1, 1, 1, 1, 0, 1 ) );
}

BOOST_AUTO_TEST_CASE( navigation_floor_safety_only_waives_ordinary_gaps_for_validated_jumps )
{
	BOOST_CHECK( BotNav_FloorAllows( 1, 0, 1, 200, 200, 0, 0 ) );
	BOOST_CHECK( !BotNav_FloorAllows( 1, 0, 1, 201, 200, 0, 0 ) );
	BOOST_CHECK( !BotNav_FloorAllows( 0, 0, 1, 0, 200, 0, 0 ) );
	BOOST_CHECK( !BotNav_FloorAllows( 1, 1, 1, 0, 200, 0, 0 ) );
	BOOST_CHECK( !BotNav_FloorAllows( 1, 0, 0.69f, 0, 200, 0, 0 ) );
	BOOST_CHECK( BotNav_FloorAllows( 0, 0, 0, 500, 200, 1, 0 ) );
	BOOST_CHECK( !BotNav_FloorAllows( 0, 0, 0, 500, 200, 1, 1 ) );
	BOOST_CHECK( !BotNav_FloorAllows( 1, 0, 1, 0, 200, 1, 1 ) );
	BOOST_CHECK( BotNav_FloorAllows( 0, 1, 0, 500, 200, 1, 0 ) );
	BOOST_CHECK( !BotNav_FloorAllows( 0, 1, 0, 500, 200, 1, 1 ) );
}

BOOST_AUTO_TEST_CASE( traversal_fall_prediction_matches_event_thresholds_and_damage_cap )
{
	botnav_fall_context_t context = {};
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 650, &context ), 0 );
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 700, &context ), 7 );
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 1000, &context ), 16 );
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 10000, &context ), 96 );
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( sqrtf( 449000.0f ), &context ), 0 );
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( sqrtf( 451000.0f ), &context ), 7 );
	context.maxDamage = 10;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 1000, &context ), 10 );
	context.siege = 1;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 1000, &context ), 100 );
	context.knockdown = 1;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 1000, &context ), 10 );
	context.maxDamage = 0;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 400, &context ), 16 );
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 370, &context ), 0 );
}

BOOST_AUTO_TEST_CASE( traversal_fall_prediction_accounts_for_crouch_water_and_force_jump )
{
	botnav_fall_context_t context = {};
	context.ducked = 1;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 700, &context ), 15 );
	context.waterLevel = 1;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 700, &context ), 7 );
	context.waterLevel = 2;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 700, &context ), 0 );
	context.waterLevel = 3;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 10000, &context ), 0 );
	context = {};
	context.forceJumpStart = 256;
	context.forceJumpHeight = 384;
	context.landingHeight = 256;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 1000, &context ), 0 );
	context.landingHeight = 128;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 1000, &context ), 0 );
	context.landingHeight = -128;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 1000, &context ), 16 );
	context.noFallingDamage = 1;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 10000, &context ), 0 );
	context.noFallingDamage = 0;
	context.noDamageSurface = 1;
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( 10000, &context ), 0 );
}

BOOST_AUTO_TEST_CASE( traversal_accepts_only_confirmed_nonlethal_landings_at_current_health )
{
	botnav_fall_context_t context = {};
	const float impact = BotNav_ImpactSpeed( 0, 800, 400 );
	const int damage = BotNav_PredictFallDamage( impact, &context );
	BOOST_CHECK_CLOSE( impact, 800.0f, 0.001f );
	BOOST_CHECK_EQUAL( damage, 10 );
	BOOST_CHECK( BotNav_LandingAllows( 1, 0, 0.7f, 0, damage, 11 ) );
	BOOST_CHECK( !BotNav_LandingAllows( 1, 0, 1, 0, damage, 10 ) );
	BOOST_CHECK( !BotNav_LandingAllows( 1, 0, 1, 0, damage, 1 ) );
	BOOST_CHECK( !BotNav_LandingAllows( 0, 0, 1, 0, 0, 100 ) );
	BOOST_CHECK( !BotNav_LandingAllows( 1, 1, 1, 0, 0, 100 ) );
	BOOST_CHECK( !BotNav_LandingAllows( 1, 0, 0.69f, 0, 0, 100 ) );
	BOOST_CHECK( !BotNav_LandingAllows( 1, 0, 1, 1, 0, 100 ) );
	BOOST_CHECK( !BotNav_LandingAllows( 1, 0, 1, 0, 0, 0 ) );
	BOOST_CHECK( !BotNav_LandingAllows( 1, 0, std::numeric_limits<float>::quiet_NaN(), 0, 0, 100 ) );
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( -1, &context ), INT_MAX );
	BOOST_CHECK_EQUAL( BotNav_PredictFallDamage( std::numeric_limits<float>::infinity(), &context ), INT_MAX );
	BOOST_CHECK_EQUAL( BotNav_ImpactSpeed( 0, 0, 400 ), -1 );
	BOOST_CHECK_EQUAL( BotNav_ImpactSpeed( 0, 800, -1 ), -1 );
}

BOOST_AUTO_TEST_CASE( traversal_stairs_use_ground_steps_not_legacy_jump_restarts )
{
	BOOST_CHECK( BotNav_StepAllows( 1, 1, 1, 1, 0, 0.7f, 18, 18, 0 ) );
	BOOST_CHECK( BotNav_StepAllows( 1, 1, 1, 1, 0, 1, 8, 18, 0 ) );
	BOOST_CHECK( !BotNav_StepAllows( 0, 1, 1, 1, 0, 1, 8, 18, 0 ) );
	BOOST_CHECK( !BotNav_StepAllows( 1, 0, 1, 1, 0, 1, 8, 18, 0 ) );
	BOOST_CHECK( !BotNav_StepAllows( 1, 1, 0, 1, 0, 1, 8, 18, 0 ) );
	BOOST_CHECK( !BotNav_StepAllows( 1, 1, 1, 0, 0, 1, 8, 18, 0 ) );
	BOOST_CHECK( !BotNav_StepAllows( 1, 1, 1, 1, 1, 1, 8, 18, 0 ) );
	BOOST_CHECK( !BotNav_StepAllows( 1, 1, 1, 1, 0, 0.69f, 8, 18, 0 ) );
	BOOST_CHECK( !BotNav_StepAllows( 1, 1, 1, 1, 0, 1, 19, 18, 0 ) );
	BOOST_CHECK( BotNav_StepAllows( 1, 1, 1, 1, 0, 1, -8, 18, 0 ) );
	BOOST_CHECK( !BotNav_StepAllows( 1, 1, 1, 1, 0, 1, -19, 18, 0 ) );
	BOOST_CHECK( !BotNav_StepAllows( 1, 1, 1, 1, 0, 1, 8, 18, 1 ) );
	BOOST_CHECK( !BotNav_StepAllows( 1, 1, 1, 1, 0, 1,
		std::numeric_limits<float>::quiet_NaN(), 18, 0 ) );
}

BOOST_AUTO_TEST_CASE( traversal_step_corridors_are_bounded_and_sample_every_eight_units )
{
	BOOST_CHECK_EQUAL( BotNav_StepSegmentSamples( 4, 1024 ), 1 );
	BOOST_CHECK_EQUAL( BotNav_StepSegmentSamples( 48, 1024 ), 6 );
	BOOST_CHECK_EQUAL( BotNav_StepSegmentSamples( 49, 1024 ), 7 );
	BOOST_CHECK_EQUAL( BotNav_StepSegmentSamples( 1024, 1024 ), 128 );
	BOOST_CHECK_EQUAL( BotNav_StepSegmentSamples( 1025, 2048 ), 0 );
	BOOST_CHECK_EQUAL( BotNav_StepSegmentSamples( 49, 48 ), 0 );
	BOOST_CHECK_EQUAL( BotNav_StepSegmentSamples( 0, 1024 ), 0 );
	BOOST_CHECK_EQUAL( BotNav_StepSegmentSamples( -1, 1024 ), 0 );
	BOOST_CHECK_EQUAL( BotNav_StepSegmentSamples( std::numeric_limits<float>::infinity(), 1024 ), 0 );
	BOOST_CHECK( BotNav_StepEndpointAllows( 64, 64, 18 ) );
	BOOST_CHECK( BotNav_StepEndpointAllows( 64, 82, 18 ) );
	BOOST_CHECK( !BotNav_StepEndpointAllows( 64, 83, 18 ) );
	BOOST_CHECK( !BotNav_StepEndpointAllows( 64, 45, 18 ) );
	BOOST_CHECK( !BotNav_StepEndpointAllows( 64, std::numeric_limits<float>::quiet_NaN(), 18 ) );
}

BOOST_AUTO_TEST_CASE( navigation_gap_dispatch_never_falls_back_to_unsafe_grounded_walking )
{
	BOOST_CHECK( BotNav_GapDispatchAllows( 1, 1, 1, 1, 1, 1 ) );
	BOOST_CHECK( BotNav_GapDispatchAllows( 0, 0, 0, 0, 0, 0 ) );
	BOOST_CHECK( !BotNav_GapDispatchAllows( 1, 0, 1, 1, 1, 1 ) );
	BOOST_CHECK( !BotNav_GapDispatchAllows( 1, 1, 0, 1, 1, 1 ) );
	BOOST_CHECK( !BotNav_GapDispatchAllows( 1, 1, 1, 0, 1, 1 ) );
	BOOST_CHECK( !BotNav_GapDispatchAllows( 1, 1, 1, 1, 0, 1 ) );
	BOOST_CHECK( !BotNav_GapDispatchAllows( 1, 1, 1, 1, 1, 0 ) );
}

BOOST_AUTO_TEST_CASE( strafejump_steering_caps_shortest_wrapped_yaw_change )
{
	BOOST_CHECK_EQUAL( BotSFJ_SteerYaw( 350, 10, 12 ), 362 );
	BOOST_CHECK_EQUAL( BotSFJ_SteerYaw( 10, 350, 12 ), -2 );
	BOOST_CHECK_EQUAL( BotSFJ_SteerYaw( 350, 355, 12 ), 355 );
}

BOOST_AUTO_TEST_CASE( strafejump_dense_waypoint_budget_is_independent_and_bounded )
{
	BOOST_CHECK_EQUAL( BotSFJ_WaypointBudget( -1 ), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_WaypointBudget( 0 ), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_WaypointBudget( 128 ), 128 );
	BOOST_CHECK_EQUAL( BotSFJ_WaypointBudget( 1024 ), 512 );
	// Eight-unit trails need more than the old 16-point limit even to start.
	BOOST_CHECK( 16 * 8 < 160 );
	BOOST_CHECK_EQUAL( BotSFJ_WaypointBudget( 128 ) * 8, 1024 );
}

BOOST_AUTO_TEST_CASE( strafejump_soft_conflicts_only_block_initiation )
{
	const bot_sfj_phase_t startPhases[] = { BOT_SFJ_PHASE_OFF, BOT_SFJ_PHASE_PREPARE,
		BOT_SFJ_PHASE_ABORT };
	const bot_sfj_phase_t activePhases[] = { BOT_SFJ_PHASE_TAKEOFF, BOT_SFJ_PHASE_AIR,
		BOT_SFJ_PHASE_LANDING, BOT_SFJ_PHASE_REJUMP };

	for (bot_sfj_phase_t phase : startPhases)
	{
		BOOST_CHECK( !BotSFJ_PhaseInProgress( phase ) );
		BOOST_CHECK( !BotSFJ_ConflictBlocks( BOT_SFJ_CONFLICT_NONE, phase ) );
		BOOST_CHECK( BotSFJ_ConflictBlocks( BOT_SFJ_CONFLICT_SOFT, phase ) );
		BOOST_CHECK( BotSFJ_ConflictBlocks( BOT_SFJ_CONFLICT_HARD, phase ) );
	}
	for (bot_sfj_phase_t phase : activePhases)
	{
		BOOST_CHECK( BotSFJ_PhaseInProgress( phase ) );
		BOOST_CHECK( !BotSFJ_ConflictBlocks( BOT_SFJ_CONFLICT_NONE, phase ) );
		BOOST_CHECK( !BotSFJ_ConflictBlocks( BOT_SFJ_CONFLICT_SOFT, phase ) );
		BOOST_CHECK( BotSFJ_ConflictBlocks( BOT_SFJ_CONFLICT_HARD, phase ) );
		// Ignoring a soft conflict keeps ownership through the air phase.
		BOOST_CHECK( BotSFJ_CanOwnInput( 1, 1,
			!BotSFJ_ConflictBlocks( BOT_SFJ_CONFLICT_SOFT, phase ), phase ) );
		BOOST_CHECK( !BotSFJ_CanOwnInput( 1, 1,
			!BotSFJ_ConflictBlocks( BOT_SFJ_CONFLICT_HARD, phase ), phase ) );
	}
}

BOOST_AUTO_TEST_CASE( strafejump_passed_waypoints_ignore_valid_flight_height_not_lateral_error )
{
	const float waypoint[3] = { 80.0f, 0.0f, 0.0f };
	const float direction[3] = { 1.0f, 0.0f, 0.0f };
	const float reverse[3] = { -1.0f, 0.0f, 0.0f };
	const float airborne[3] = { 96.0f, 20.0f, 140.0f };
	const float ahead[3] = { 72.0f, 0.0f, 0.0f };
	const float outside[3] = { 96.0f, 65.0f, 140.0f };

	BOOST_CHECK( BotSFJ_WaypointPassed( airborne, waypoint, direction, 64.0f ) );
	BOOST_CHECK( !BotSFJ_WaypointPassed( ahead, waypoint, direction, 64.0f ) );
	BOOST_CHECK( !BotSFJ_WaypointPassed( outside, waypoint, direction, 64.0f ) );
	BOOST_CHECK( BotSFJ_WaypointPassed( ahead, waypoint, reverse, 64.0f ) );
	BOOST_CHECK( !BotSFJ_WaypointPassed( airborne, waypoint, reverse, 64.0f ) );
}

BOOST_AUTO_TEST_CASE( strafejump_dense_advancement_preserves_every_link_constraint )
{
	BOOST_CHECK( BotSFJ_AdvanceLinkAllows( 0, 1, 1, 0.0f, 0.0f, 1.0f, 8.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceLinkAllows( 1, 1, 1, 0.0f, 0.0f, 1.0f, 8.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceLinkAllows( 0, 0, 1, 0.0f, 0.0f, 1.0f, 8.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceLinkAllows( 0, 1, 0, 0.0f, 0.0f, 1.0f, 8.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceLinkAllows( 0, 1, 1, 33.0f, 0.0f, 1.0f, 8.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceLinkAllows( 0, 1, 1, 0.0f, 65.0f, 1.0f, 8.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceLinkAllows( 0, 1, 1, 0.0f, 0.0f, -1.0f, 8.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceLinkAllows( 0, 1, 1, 0.0f, 0.0f, 0.8f, 8.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceLinkAllows( 0, 1, 1, 0.0f, 0.0f, 1.0f, -1.0f ) );

	const float origin[3] = { 600.0f, 0.0f, 100.0f };
	const float direction[3] = { 1.0f, 0.0f, 0.0f };
	int advanced = 0;
	for (int i = 1; i < BotSFJ_WaypointBudget( 128 ); i++)
	{
		const float point[3] = { i * 8.0f, 0.0f, 0.0f };
		if (!BotSFJ_WaypointPassed( origin, point, direction, 64.0f ))
			break;
		advanced++;
	}
	BOOST_CHECK_EQUAL( advanced, 75 );
}

BOOST_AUTO_TEST_CASE( strafejump_passed_source_keeps_forward_target_inside_clipped_corridor )
{
	const float origin[3] = { 24.0f, 0.0f, 100.0f };
	const float passed[3] = { 8.0f, 0.0f, 0.0f };
	const float direction[3] = { 1.0f, 0.0f, 0.0f };
	const int isPassed = BotSFJ_WaypointPassed( origin, passed, direction, 64.0f );

	BOOST_CHECK( BotSFJ_UseClippedForwardTarget( isPassed, 1024.0f - 1200.0f, 1176.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceLinkAllows( 0, 1, 1, 0.0f, 0.0f, 1.0f, -176.0f ) );
	BOOST_CHECK( BotSFJ_LandingWithinCorridor( 0.0f, 0.0f, 1024.0f, 0.0f,
		origin[0], origin[1], 64.0f, 0.0f ) );
	BOOST_CHECK( !BotSFJ_UseClippedForwardTarget( 0, -176.0f, 1176.0f ) );
	BOOST_CHECK( !BotSFJ_UseClippedForwardTarget( isPassed, 0.0f, 640.0f ) );
	BOOST_CHECK( !BotSFJ_UseClippedForwardTarget( isPassed, 176.0f, 640.0f ) );
	BOOST_CHECK( BotSFJ_UseClippedForwardTarget( isPassed, 176.0f, 641.0f ) );
}

BOOST_AUTO_TEST_CASE( strafejump_advanced_waypoint_preserves_hostile_field_visibility )
{
	BOOST_CHECK( !BotSFJ_WaypointVisible( 0 ) );
	BOOST_CHECK( BotSFJ_WaypointVisible( 1 ) );
	BOOST_CHECK( !BotSFJ_WaypointVisible( 2 ) );
}

BOOST_AUTO_TEST_CASE( strafejump_state_machine_has_release_edges )
{
	BOOST_CHECK_EQUAL( BotSFJ_NextPhase( BOT_SFJ_PHASE_PREPARE, 1, 1, 1, 1, 0 ),
		BOT_SFJ_PHASE_PREPARE );
	BOOST_CHECK_EQUAL( BotSFJ_NextPhase( BOT_SFJ_PHASE_PREPARE, 1, 1, 1, 1, 16 ),
		BOT_SFJ_PHASE_TAKEOFF );
	BOOST_CHECK( BotSFJ_JumpPressed( BOT_SFJ_PHASE_TAKEOFF, 1 ) );
	BOOST_CHECK_EQUAL( BotSFJ_NextPhase( BOT_SFJ_PHASE_TAKEOFF, 1, 1, 1, 0, 16 ),
		BOT_SFJ_PHASE_AIR );
	BOOST_CHECK( !BotSFJ_JumpPressed( BOT_SFJ_PHASE_AIR, 0 ) );
	BOOST_CHECK_EQUAL( BotSFJ_NextPhase( BOT_SFJ_PHASE_AIR, 1, 1, 1, 1, 300 ),
		BOT_SFJ_PHASE_LANDING );
	BOOST_CHECK( !BotSFJ_JumpPressed( BOT_SFJ_PHASE_LANDING, 1 ) );
	BOOST_CHECK_EQUAL( BotSFJ_NextPhase( BOT_SFJ_PHASE_LANDING, 1, 1, 1, 1, 16 ),
		BOT_SFJ_PHASE_REJUMP );
}

BOOST_AUTO_TEST_CASE( strafejump_disable_and_conflict_drop_ownership )
{
	BOOST_CHECK( BotSFJ_CanOwnInput( 1, 1, 1, BOT_SFJ_PHASE_AIR ) );
	BOOST_CHECK( !BotSFJ_CanOwnInput( 0, 1, 1, BOT_SFJ_PHASE_AIR ) );
	BOOST_CHECK( !BotSFJ_CanOwnInput( 1, 1, 0, BOT_SFJ_PHASE_AIR ) );
	BOOST_CHECK_EQUAL( BotSFJ_NextPhase( BOT_SFJ_PHASE_AIR, 0, 1, 1, 0, 30 ),
		BOT_SFJ_PHASE_OFF );
	BOOST_CHECK_EQUAL( BotSFJ_NextPhase( BOT_SFJ_PHASE_AIR, 1, 0, 1, 0, 30 ),
		BOT_SFJ_PHASE_ABORT );
}

BOOST_AUTO_TEST_CASE( strafejump_intent_freshness_is_bounded )
{
	BOOST_CHECK( BotSFJ_IntentIsFresh( 1200, 1000 ) );
	BOOST_CHECK( !BotSFJ_IntentIsFresh( 1251, 1000 ) );
	BOOST_CHECK( !BotSFJ_IntentIsFresh( 999, 1000 ) );
}

BOOST_AUTO_TEST_CASE( strafejump_pursuit_uses_start_stop_hysteresis )
{
	BOOST_CHECK( BotSFJ_UpdatePursuitLatch( 0, 540.0f, 500.0f, 200 ) );
	BOOST_CHECK( BotSFJ_UpdatePursuitLatch( 1, 548.0f, 540.0f, 200 ) );
	BOOST_CHECK( !BotSFJ_UpdatePursuitLatch( 1, 550.0f, 548.0f, 200 ) );
	BOOST_CHECK( !BotSFJ_UpdatePursuitLatch( 1, 380.0f, 360.0f, 200 ) );
	BOOST_CHECK( BotSFJ_HoldLostSightPursuit(1, 1, 0, 2000, 300.0f, 100.0f) );
	BOOST_CHECK( !BotSFJ_HoldLostSightPursuit(1, 1, 0, 2001, 300.0f, 100.0f) );
	BOOST_CHECK( !BotSFJ_HoldLostSightPursuit(1, 1, 1, 100, 300.0f, 100.0f) );
	BOOST_CHECK( !BotSFJ_HoldLostSightPursuit(1, 1, 0, 100, 100.0f, 100.0f) );
}

BOOST_AUTO_TEST_CASE( strafejump_pursuit_start_distance_is_configurable )
{
	// bot_minstrafe 0: chase as soon as the enemy pulls away, no distance floor.
	BOOST_CHECK( BotSFJ_UpdatePursuitLatchEx( 0, 60.0f, 40.0f, 200, 0.0f, BotSFJ_StopDistanceFor( 0.0f ) ) );
	BOOST_CHECK( !BotSFJ_UpdatePursuitLatchEx( 0, 60.0f, 58.0f, 200, 0.0f, 0.0f ) );
	BOOST_CHECK( !BotSFJ_UpdatePursuitLatchEx( 0, 300.0f, 260.0f, 200, 320.0f, BotSFJ_StopDistanceFor( 320.0f ) ) );
	BOOST_CHECK( BotSFJ_UpdatePursuitLatchEx( 0, 340.0f, 300.0f, 200, 320.0f, BotSFJ_StopDistanceFor( 320.0f ) ) );
	BOOST_CHECK_CLOSE( BotSFJ_StopDistanceFor( 512.0f ), BOT_SFJ_PURSUIT_STOP_DISTANCE, 0.01f );
	BOOST_CHECK_EQUAL( BotSFJ_StopDistanceFor( -5.0f ), 0.0f );
}

BOOST_AUTO_TEST_CASE( strafejump_yaw_uses_command_dt_and_speed )
{
	const float lowSpeedYaw = BotSFJ_CommandYaw( 0.0f, 20.0f, 0.0f, 250.0f, 1.0f, 0.016f, 1 );
	const float highSpeedShort = BotSFJ_CommandYaw( 0.0f, 600.0f, 0.0f, 250.0f, 1.0f, 0.008f, 1 );
	const float highSpeedLong = BotSFJ_CommandYaw( 0.0f, 600.0f, 0.0f, 250.0f, 1.0f, 0.05f, 1 );

	BOOST_CHECK_SMALL( lowSpeedYaw, 0.001f );
	BOOST_CHECK( highSpeedShort < highSpeedLong );
	BOOST_CHECK( isfinite( BotSFJ_CommandYaw( 90.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.016f, -1 ) ) );
	BOOST_CHECK_EQUAL( BotSFJ_SelectSide( 30.0f, 500.0f, 0.0f, -1 ), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_SelectSide( 330.0f, 500.0f, 0.0f, 1 ), -1 );
}

BOOST_AUTO_TEST_CASE( strafejump_launch_matches_jka_force_jump_substep )
{
	BOOST_CHECK_EQUAL( BotSFJ_JKALaunchVelocity( 0, 0.0f, 1 ), 225.0f );
	BOOST_CHECK_EQUAL( BotSFJ_JKALaunchVelocity( 1, 0.0f, 1 ), 267.0f );
	BOOST_CHECK_EQUAL( BotSFJ_JKALaunchVelocity( 2, 0.0f, 1 ), 284.0f );
	BOOST_CHECK_EQUAL( BotSFJ_JKALaunchVelocity( 3, 0.0f, 1 ), 309.0f );
	BOOST_CHECK_EQUAL( BotSFJ_JKALaunchVelocity( 3, 0.0f, 0 ), 225.0f );
	BOOST_CHECK_EQUAL( BotSFJ_JKALaunchVelocity( 4, 0.0f, 1 ), 225.0f );
}

BOOST_AUTO_TEST_CASE( strafejump_launch_prediction_accounts_for_command_slices )
{
	float shortHeight, shortVelocity, longHeight, longVelocity;

	BotSFJ_PredictReleasedVertical( 3, 1, 1, 800.0f, 8, 8,
		&shortHeight, &shortVelocity );
	BotSFJ_PredictReleasedVertical( 3, 1, 1, 800.0f, 32, 8,
		&longHeight, &longVelocity );
	BOOST_CHECK( longHeight > shortHeight );
	BOOST_CHECK( longVelocity < shortVelocity );
	BOOST_CHECK_EQUAL( BotSFJ_PmoveSliceMsec( 50, 1, 8, 0 ), 8 );
	BOOST_CHECK_EQUAL( BotSFJ_PmoveSliceMsec( 50, 0, 8, 0 ), 50 );
	BOOST_CHECK_EQUAL( BotSFJ_PmoveSliceMsec( 80, 0, 8, 0 ), 66 );
	BOOST_CHECK_EQUAL( BotSFJ_PmoveSliceMsec( 50, 0, 8, 1 ), 8 );
}

BOOST_AUTO_TEST_CASE( strafejump_effective_movement_honors_direction_overrides )
{
	float x, y;

	BOOST_CHECK( BotSFJ_EffectiveMovement( 1.0f, 0.0f, 400.0f, 90.0f,
		0, 0, 0, 0, &x, &y ) > 0.0f );
	BOOST_CHECK_CLOSE_FRACTION( x, 1.0f, 0.0001f );
	BOOST_CHECK_SMALL( y, 0.0001f );
	BOOST_CHECK( BotSFJ_EffectiveMovement( 0.0f, 0.0f, 0.0f, 90.0f,
		1, 127, 0, 0, &x, &y ) > 0.0f );
	BOOST_CHECK_SMALL( x, 0.0001f );
	BOOST_CHECK_CLOSE_FRACTION( y, 1.0f, 0.0001f );
	BOOST_CHECK_SMALL( BotSFJ_EffectiveMovement( 1.0f, 0.0f, 0.0f, 0.0f,
		0, 0, 0, 0, &x, &y ), 0.0001f );
}

BOOST_AUTO_TEST_CASE( strafejump_landing_cannot_bypass_route_endpoint )
{
	BOOST_CHECK( BotSFJ_LandingWithinCorridor( 0.0f, 0.0f, 100.0f, 0.0f,
		80.0f, 20.0f, 24.0f, 0.0f ) );
	BOOST_CHECK( !BotSFJ_LandingWithinCorridor( 0.0f, 0.0f, 100.0f, 0.0f,
		101.0f, 0.0f, 24.0f, 0.0f ) );
	BOOST_CHECK( !BotSFJ_LandingWithinCorridor( 0.0f, 0.0f, 100.0f, 0.0f,
		80.0f, 25.0f, 24.0f, 0.0f ) );
}

BOOST_AUTO_TEST_CASE( strafejump_random_use_does_not_mask_deliberate_use )
{
	BOOST_CHECK( !BotSFJ_UseIsConflict( 0, 1, 1 ) );
	BOOST_CHECK( BotSFJ_UseIsConflict( 0, 1, 0 ) );
	BOOST_CHECK( BotSFJ_UseIsConflict( 1, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( strafejump_route_safety_rejects_each_hazard_class )
{
	BOOST_CHECK( BotSFJ_RouteSafetyAllows( 1, 1, 1, 0.8f, 0.9f ) );
	BOOST_CHECK( !BotSFJ_RouteSafetyAllows( 0, 1, 1, 0.8f, 0.9f ) );
	BOOST_CHECK( !BotSFJ_RouteSafetyAllows( 1, 0, 1, 0.8f, 0.9f ) );
	BOOST_CHECK( !BotSFJ_RouteSafetyAllows( 1, 1, 0, 0.8f, 0.9f ) );
	BOOST_CHECK( !BotSFJ_RouteSafetyAllows( 1, 1, 1, 0.6f, 0.9f ) );
	BOOST_CHECK( !BotSFJ_RouteSafetyAllows( 1, 1, 1, 0.8f, 0.7f ) );
}

BOOST_AUTO_TEST_CASE( strafejump_route_hint_matches_start_and_route_body )
{
	const float start[3] = { 0.0f, 0.0f, 0.0f };
	const float end[3] = { 1000.0f, 0.0f, 0.0f };
	float progress = -1.0f;
	const float nearStart[3] = { -50.0f, 30.0f, 10.0f };
	const float alongside[3] = { 400.0f, 80.0f, 0.0f };
	const float tooWide[3] = { 400.0f, 120.0f, 0.0f };
	const float pastEnd[3] = { 900.0f, 0.0f, 0.0f };
	const float farBehind[3] = { -200.0f, 0.0f, 0.0f };
	const float tooHigh[3] = { 400.0f, 0.0f, 100.0f };

	BOOST_CHECK( BotSFJ_RouteHintProgress( nearStart, start, end, 96.0f, 96.0f, 64.0f, 0.85f, &progress ) );
	BOOST_CHECK( progress < 0.0f );
	BOOST_CHECK( BotSFJ_RouteHintProgress( alongside, start, end, 96.0f, 96.0f, 64.0f, 0.85f, &progress ) );
	BOOST_CHECK_CLOSE( progress, 0.4f, 0.01f );
	BOOST_CHECK( !BotSFJ_RouteHintProgress( tooWide, start, end, 96.0f, 96.0f, 64.0f, 0.85f, &progress ) );
	BOOST_CHECK( !BotSFJ_RouteHintProgress( pastEnd, start, end, 96.0f, 96.0f, 64.0f, 0.85f, &progress ) );
	BOOST_CHECK( !BotSFJ_RouteHintProgress( farBehind, start, end, 96.0f, 96.0f, 64.0f, 0.85f, &progress ) );
	BOOST_CHECK( !BotSFJ_RouteHintProgress( tooHigh, start, end, 96.0f, 96.0f, 64.0f, 0.85f, &progress ) );
}

BOOST_AUTO_TEST_CASE( strafejump_route_hint_min_speed_gates_late_takeoff )
{
	BOOST_CHECK( BotSFJ_RouteHintSpeedAllows( 0.2f, 1, 300.0f, 450.0f ) );
	BOOST_CHECK( !BotSFJ_RouteHintSpeedAllows( 0.6f, 1, 300.0f, 450.0f ) );
	BOOST_CHECK( BotSFJ_RouteHintSpeedAllows( 0.6f, 1, 460.0f, 450.0f ) );
	BOOST_CHECK( BotSFJ_RouteHintSpeedAllows( 0.6f, 0, 300.0f, 450.0f ) );
	BOOST_CHECK( BotSFJ_RouteHintSpeedAllows( 0.6f, 1, 300.0f, 0.0f ) );
}

BOOST_AUTO_TEST_CASE( ptk_armor_penalty_tracks_force_lead )
{
	BOOST_CHECK_EQUAL( NewBotAI_AdjustPTKWeightForArmor( 50, 0, 0 ), 50 );
	BOOST_CHECK_EQUAL( NewBotAI_AdjustPTKWeightForArmor( 50, 25, -5 ), -10 );
	BOOST_CHECK_EQUAL( NewBotAI_AdjustPTKWeightForArmor( 50, 25, 10 ), 15 );
	BOOST_CHECK_EQUAL( NewBotAI_AdjustPTKWeightForArmor( 50, 25, 25 ), 60 );
}

BOOST_AUTO_TEST_CASE( drainlock_force_choice_prefers_pull_when_it_matches_or_beats_drain )
{
	BOOST_CHECK_EQUAL(
		NewBotAI_GetDrainlockForceChoice( { 0, 1, 0, 70, 70, 40 } ),
		NEWBOTAI_DRAINLOCK_FORCE_PULL );
	BOOST_CHECK_EQUAL(
		NewBotAI_GetDrainlockForceChoice( { 0, 0, 1, 80, 80, 10 } ),
		NEWBOTAI_DRAINLOCK_FORCE_PULL );
}

BOOST_AUTO_TEST_CASE( drainlock_force_choice_falls_back_to_drain_when_pull_loses )
{
	BOOST_CHECK_EQUAL(
		NewBotAI_GetDrainlockForceChoice( { 0, 1, 0, 90, 60, 40 } ),
		NEWBOTAI_DRAINLOCK_FORCE_DRAIN );
	BOOST_CHECK_EQUAL(
		NewBotAI_GetDrainlockForceChoice( { 0, 0, 1, 90, 60, 40 } ),
		NEWBOTAI_DRAINLOCK_FORCE_DRAIN );
	BOOST_CHECK_EQUAL(
		NewBotAI_GetDrainlockForceChoice( { 0, 0, 1, 90, 80, 10 } ),
		NEWBOTAI_DRAINLOCK_FORCE_DRAIN );
}

BOOST_AUTO_TEST_CASE( saber_throw_immediate_hop_thresholds_match_tuning )
{
	BOOST_CHECK( NewBotAI_ShouldForceImmediateSaberThrowHop( 55.0f, 40.0f, 0, 3.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldForceImmediateSaberThrowHop( 75.0f, 20.0f, 1, 3.0f ) );
	BOOST_CHECK( NewBotAI_ShouldForceImmediateSaberThrowHop( 75.0f, 20.0f, 1, 6.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldForceImmediateSaberThrowHop( 95.0f, 30.0f, 0, 8.0f ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_ptk_bonus_stays_low_until_free_pull_window )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberThrowPTKBonus( 0, 0, 100, 50, 40 ), 10 );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberThrowPTKBonus( 0, 1, 100, 50, 40 ), 20 );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberThrowPTKBonus( 1, 0, 100, 60, 20 ), 80 );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberThrowPTKBonus( 1, 1, 100, 60, 20 ), 120 );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberThrowPTKBonus( 1, 1, 20, 20, 40 ), 75 );
	BOOST_CHECK_EQUAL( NewBotAI_ReturnSaberCounterBonus( 6.0f, 1 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_ReturnSaberCounterBonus( 10.0f, 0 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_ReturnSaberCounterBonus( 7.0f, 1 ), 40 );
	BOOST_CHECK_EQUAL( NewBotAI_ReturnSaberCounterBonus( 10.0f, 1 ), 100 );
}

BOOST_AUTO_TEST_CASE( being_pulled_ptk_bonus_stays_heavy_only_in_exposed_window )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetPulledTowardEnemyPTKBonus( 0, 180.0f ), 90 );
	BOOST_CHECK_EQUAL( NewBotAI_GetPulledTowardEnemyPTKBonus( 1, 180.0f ), 140 );
	BOOST_CHECK_EQUAL( NewBotAI_GetPulledTowardEnemyPTKBonus( 1, 240.0f ), 0 );
}

BOOST_AUTO_TEST_CASE( absorb_bait_window_uses_pullkick_spacing_not_immediate_flipkick_spacing )
{
	BOOST_CHECK( NewBotAI_IsAbsorbBaitWindow( 1, 0, 180.0f, 135.0f, 220.0f ) );
	BOOST_CHECK( NewBotAI_IsAbsorbBaitWindow( 0, 1, 200.0f, 135.0f, 220.0f ) );
	BOOST_CHECK( !NewBotAI_IsAbsorbBaitWindow( 1, 0, 120.0f, 135.0f, 220.0f ) );
	BOOST_CHECK( !NewBotAI_IsAbsorbBaitWindow( 0, 0, 180.0f, 135.0f, 220.0f ) );
}

BOOST_AUTO_TEST_CASE( absorb_bias_bonus_scales_with_bias_and_window_state )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetAbsorbBiasBonus( 0, 1, 0, 180.0f, 135.0f, 220.0f ), 30 );
	BOOST_CHECK_EQUAL( NewBotAI_GetAbsorbBiasBonus( 100, 1, 1, 180.0f, 135.0f, 220.0f ), 80 );
	BOOST_CHECK_EQUAL( NewBotAI_GetAbsorbBiasBonus( 50, 0, 0, 180.0f, 135.0f, 220.0f ), 0 );
}

BOOST_AUTO_TEST_CASE( anti_dark_push_and_drain_bonuses_require_advantage_windows )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetAntiDarkPushBonus( 1, 1, 20, 150.0f, 220.0f ), 95 );
	BOOST_CHECK_EQUAL( NewBotAI_GetAntiDarkPushBonus( 1, 0, 20, 150.0f, 220.0f ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_GetAntiDarkDrainBonus( 1, 1, 15, 1 ), 90 );
	BOOST_CHECK_EQUAL( NewBotAI_GetAntiDarkDrainBonus( 1, 0, 15, 1 ), 0 );
}

BOOST_AUTO_TEST_CASE( login_reminder_cadence_starts_and_repeats_on_interval )
{
	BOOST_CHECK( !NewBotAI_ShouldQueueLoginReminder( 2, 3, 3, 0 ) );
	BOOST_CHECK( NewBotAI_ShouldQueueLoginReminder( 3, 3, 3, 0 ) );
	BOOST_CHECK( !NewBotAI_ShouldQueueLoginReminder( 3, 3, 3, 3 ) );
	BOOST_CHECK( !NewBotAI_ShouldQueueLoginReminder( 4, 3, 3, 0 ) );
	BOOST_CHECK( NewBotAI_ShouldQueueLoginReminder( 6, 3, 3, 3 ) );
	BOOST_CHECK( !NewBotAI_ShouldQueueLoginReminder( 5, 3, 3, 6 ) );
}

BOOST_AUTO_TEST_CASE( login_reminder_state_updates_prevent_repeat_until_next_interval )
{
	int lastPromptDuel = 0;

	BOOST_CHECK( NewBotAI_ShouldQueueLoginReminder( 3, 3, 3, lastPromptDuel ) );
	lastPromptDuel = 3;
	BOOST_CHECK( !NewBotAI_ShouldQueueLoginReminder( 4, 3, 3, lastPromptDuel ) );
	BOOST_CHECK( !NewBotAI_ShouldQueueLoginReminder( 5, 3, 3, lastPromptDuel ) );
	BOOST_CHECK( NewBotAI_ShouldQueueLoginReminder( 6, 3, 3, lastPromptDuel ) );
	lastPromptDuel = 6;
	BOOST_CHECK( !NewBotAI_ShouldQueueLoginReminder( 6, 3, 3, lastPromptDuel ) );
}

BOOST_AUTO_TEST_CASE( immediate_flipkick_contact_widens_yaw_tolerance )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetImmediateFlipkickYawTolerance( 0 ), 35.0f );
	BOOST_CHECK_EQUAL( NewBotAI_GetImmediateFlipkickYawTolerance( 1 ), 60.0f );
}

BOOST_AUTO_TEST_CASE( speed_attack_abort_respects_grip_and_drain_traps )
{
	BOOST_CHECK( NewBotAI_ShouldAbortSpeedAttack( 1, 0, 0, 80, 20, 200.0f, 256.0f ) );
	BOOST_CHECK( NewBotAI_ShouldAbortSpeedAttack( 0, 1, 0, 80, 20, 200.0f, 256.0f ) );
	BOOST_CHECK( NewBotAI_ShouldAbortSpeedAttack( 0, 0, 1, 35, 0, 200.0f, 256.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldAbortSpeedAttack( 0, 0, 1, 60, 20, 300.0f, 256.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldAbortSpeedAttack( 0, 0, 0, 80, 20, 200.0f, 256.0f ) );
}

BOOST_AUTO_TEST_CASE( speed_finisher_window_requires_true_kill_pressure )
{
	BOOST_CHECK( NewBotAI_IsSpeedFinisherWindow( 30, 0 ) );
	BOOST_CHECK( NewBotAI_IsSpeedFinisherWindow( 34, 15 ) );
	BOOST_CHECK( !NewBotAI_IsSpeedFinisherWindow( 45, 4 ) );
	BOOST_CHECK( !NewBotAI_IsSpeedFinisherWindow( 40, 10 ) );
	BOOST_CHECK( !NewBotAI_IsSpeedFinisherWindow( 30, 20 ) );
}

BOOST_AUTO_TEST_CASE( speed_resource_gate_uses_total_health_lead_with_armor )
{
	BOOST_CHECK( NewBotAI_PassesSpeedAttackResourceLeadGate( 80, 30, 35, 40, 0.5f, 90, 60 ) );
	BOOST_CHECK( NewBotAI_PassesSpeedAttackResourceLeadGate( 65, 35, 35, 40, 0.5f, 90, 60 ) );
	BOOST_CHECK( NewBotAI_PassesSpeedAttackResourceLeadGate( 70, 1, 35, 11, 0.5f, 85, 70 ) ); // total 71, lead 25, force lead 15
	BOOST_CHECK( !NewBotAI_PassesSpeedAttackResourceLeadGate( 80, 0, 35, 40, 0.5f, 90, 60 ) );
	BOOST_CHECK( !NewBotAI_PassesSpeedAttackResourceLeadGate( 80, 30, 35, 40, 0.2f, 90, 60 ) );
	BOOST_CHECK( !NewBotAI_PassesSpeedAttackResourceLeadGate( 80, 30, 35, 40, 0.5f, 60, 50 ) );
	BOOST_CHECK( !NewBotAI_PassesSpeedAttackResourceLeadGate( 65, 5, 35, 40, 0.5f, 90, 60 ) );
	BOOST_CHECK( !NewBotAI_PassesSpeedAttackResourceLeadGate( 70, 0, 35, 10, 0.5f, 85, 70 ) ); // total 70 cutoff
	BOOST_CHECK( !NewBotAI_PassesSpeedAttackResourceLeadGate( 70, 1, 35, 12, 0.5f, 85, 70 ) ); // lead 24 cutoff
	BOOST_CHECK( !NewBotAI_PassesSpeedAttackResourceLeadGate( 70, 1, 35, 11, 0.5f, 84, 70 ) ); // force lead 14 cutoff
}

BOOST_AUTO_TEST_CASE( escape_yaw_override_forces_fixed_turn_rate )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetViewAngleAxisFactor( 0.35f, 1, 1 ), 1.0f );
	BOOST_CHECK_EQUAL( NewBotAI_GetViewAngleAxisFactor( 0.35f, 0, 1 ), 0.35f );
	BOOST_CHECK_EQUAL( NewBotAI_GetViewAngleAxisMaxChange( 90.0f, 0.05f, 1, 1 ), NEWBOTAI_TUNING_ESCAPE_YAW_SPEED * 0.05f );
	BOOST_CHECK_EQUAL( NewBotAI_GetViewAngleAxisMaxChange( 90.0f, 0.05f, 1, 0 ), 90.0f );
}

BOOST_AUTO_TEST_CASE( accidental_special_guard_uses_effective_inputs )
{
	BOOST_CHECK( NewBotAI_ShouldBlockOrthogonalSaberSpecialInput( 1, -1, 0, 1, 0, 1 ) );
	BOOST_CHECK_EQUAL( NewBotAI_GetEffectiveMoveInput( 0, -1 ), -1 );
	BOOST_CHECK( !NewBotAI_ShouldBlockOrthogonalSaberSpecialInput( 1, -1, 1, 1, 0, 1 ) );
	BOOST_CHECK( !NewBotAI_ShouldBlockOrthogonalSaberSpecialInput( 1, 0, 0, 1, 0, 1 ) );
}

BOOST_AUTO_TEST_CASE( jump_attack_gate_covers_post_jump_window )
{
	BOOST_CHECK( NewBotAI_IsJumpAttackSuppressionWindowActive( 1000, 1000, 40 ) );
	BOOST_CHECK( !NewBotAI_IsJumpAttackSuppressionWindowActive( 960, 1000, 40 ) );
	BOOST_CHECK( NewBotAI_IsJumpAttackSuppressionWindowActive( 1040, 1000, 40 ) );
	BOOST_CHECK( !NewBotAI_IsJumpAttackSuppressionWindowActive( 959, 1000, 40 ) );
	BOOST_CHECK( !NewBotAI_IsJumpAttackSuppressionWindowActive( 1041, 1000, 40 ) );
}

BOOST_AUTO_TEST_CASE( jump_attack_gate_clears_primary_and_alt_flags )
{
	int doAttack = 1;
	int doAltAttack = 1;
	NewBotAI_ApplyJumpAttackSuppression( 1, &doAttack, &doAltAttack );
	BOOST_CHECK_EQUAL( doAttack, 0 );
	BOOST_CHECK_EQUAL( doAltAttack, 0 );
}

BOOST_AUTO_TEST_CASE( contextual_strafe_frequency_applies_modifiers_and_clamps )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetContextualStrafeFrequency( 60, 1, 1, 0, 0 ), 100 );
	BOOST_CHECK_EQUAL( NewBotAI_GetContextualStrafeFrequency( 60, 0, 0, 1, 1 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_GetContextualStrafeFrequency( 40, 0, 1, 1, 0 ), 35 );
	BOOST_CHECK( NewBotAI_FreeStrafeInputAllowed(1, 0, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_FreeStrafeInputAllowed(1, 0, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_FreeStrafeInputAllowed(1, 0, 0, 1, 0) );
	BOOST_CHECK( !NewBotAI_FreeStrafeInputAllowed(1, 0, 0, 0, 1) );
	BOOST_CHECK( !NewBotAI_FreeStrafeInputAllowed(1, 1, 0, 0, 0) );
	BOOST_CHECK_GT( NewBotAI_FreeStrafeYawOffset(1, 1, 1.0f), NewBotAI_FreeStrafeYawOffset(1, 1, -1.0f) );
	BOOST_CHECK_LT( NewBotAI_FreeStrafeYawOffset(1, -1, 0.0f), 0.0f );
	BOOST_CHECK_GT( NewBotAI_FreeStrafeYawOffset(-1, -1, 0.0f), 0.0f );
	BOOST_CHECK_EQUAL( NewBotAI_FreeStrafeYawOffset(0, -1, 0.0f), 0.0f );
	BOOST_CHECK( NewBotAI_RouteRetreatPushInRange(383.0f, 1) );
	BOOST_CHECK( !NewBotAI_RouteRetreatPushInRange(384.0f, 1) );
	BOOST_CHECK( NewBotAI_RouteRetreatPushInRange(500.0f, 3) );
	BOOST_CHECK( !NewBotAI_RouteRetreatPushInRange(512.0f, 3) );
	BOOST_CHECK( !NewBotAI_RouteRetreatPushInRange(200.0f, 0) );
	BOOST_CHECK( NewBotAI_RetreatPushTakeoff(1, 1000, 1500, 19, 0) );
	BOOST_CHECK( !NewBotAI_RetreatPushTakeoff(1, 1000, 1501, 19, 0) );
	BOOST_CHECK( !NewBotAI_RetreatPushTakeoff(0, 1000, 1100, 0, 0) );
	BOOST_CHECK( !NewBotAI_RetreatPushTakeoff(1, 1000, 1100, 20, 0) );
	BOOST_CHECK( NewBotAI_RetreatPushTakeoff(1, 1000, 1100, 20, -1) );
}

BOOST_AUTO_TEST_CASE( pull_skip_for_natural_flipkick_respects_range_and_readiness )
{
	BOOST_CHECK( NewBotAI_ShouldSkipPullForNaturalFlipkick( 1, 1, 1, 1, 260.0f, -1.0f ) );
	BOOST_CHECK( NewBotAI_ShouldSkipPullForNaturalFlipkick( 1, 1, 1, 0, 200.0f, 250.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldSkipPullForNaturalFlipkick( 0, 1, 1, 1, 120.0f, 100.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldSkipPullForNaturalFlipkick( 1, 1, 1, 0, 260.0f, 250.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldSkipPullForNaturalFlipkick( 1, 1, 1, 0, 200.0f, 500.0f ) );
}

BOOST_AUTO_TEST_CASE( duel_request_cooldown_is_mode_and_participant_specific )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetDuelRequestCooldownMs( 7000, 120000, 1, 1, 1 ), 120000 );
	BOOST_CHECK_EQUAL( NewBotAI_GetDuelRequestCooldownMs( 7000, 120000, 0, 1, 1 ), 7000 );
	BOOST_CHECK_EQUAL( NewBotAI_GetDuelRequestCooldownMs( 7000, 120000, 1, 0, 1 ), 7000 );
}

BOOST_AUTO_TEST_CASE( bot_saber_loss_guard_respects_cvar )
{
	BOOST_CHECK( NewBotAI_ShouldIgnoreBotSaberLoss( 1, 1 ) );
	BOOST_CHECK( !NewBotAI_ShouldIgnoreBotSaberLoss( 1, 0 ) );
	BOOST_CHECK( !NewBotAI_ShouldIgnoreBotSaberLoss( 0, 1 ) );
}

BOOST_AUTO_TEST_CASE( fan_wobble_activation_respects_fan_attack_delay_and_axes )
{
	BOOST_CHECK( !NewBotAI_ShouldApplyFanWobble( 0, 1, 200, 120, 6.0f, 2.0f, 2.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldApplyFanWobble( 1, 0, 200, 120, 6.0f, 2.0f, 2.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldApplyFanWobble( 1, 1, 100, 120, 6.0f, 2.0f, 2.0f ) );
	BOOST_CHECK( NewBotAI_ShouldApplyFanWobble( 1, 1, 120, 120, 6.0f, 2.0f, 2.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldApplyFanWobble( 1, 1, 200, 120, 0.0f, 0.0f, 2.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldApplyFanWobble( 1, 1, 200, 120, 6.0f, 2.0f, 0.0f ) );
	BOOST_CHECK( NewBotAI_ShouldApplyFanWobble( 1, 1, 200, 120, 6.0f, 0.0f, 2.0f ) );
	BOOST_CHECK( NewBotAI_ShouldApplyFanWobble( 1, 1, 200, 120, 0.0f, 2.0f, 2.0f ) );
}

BOOST_AUTO_TEST_CASE( fan_wobble_offsets_match_phase_and_axis_amplitudes )
{
	float yawOffset = 0.0f;
	float pitchOffset = 0.0f;

	NewBotAI_GetFanWobbleOffsets( 0.0f, 6.0f, 2.0f, 2.0f, &yawOffset, &pitchOffset );
	BOOST_CHECK_CLOSE_FRACTION( yawOffset, 6.0f, 0.0001f );
	BOOST_CHECK_SMALL( pitchOffset, 0.0001f );

	NewBotAI_GetFanWobbleOffsets( 125.0f, 6.0f, 2.0f, 2.0f, &yawOffset, &pitchOffset );
	BOOST_CHECK_SMALL( yawOffset, 0.0001f );
	BOOST_CHECK_CLOSE_FRACTION( pitchOffset, -2.0f, 0.0001f );

	NewBotAI_GetFanWobbleOffsets( 125.0f, 6.0f, 0.0f, 2.0f, &yawOffset, &pitchOffset );
	BOOST_CHECK_SMALL( yawOffset, 0.0001f );
	BOOST_CHECK_SMALL( pitchOffset, 0.0001f );

	NewBotAI_GetFanWobbleOffsets( 300.0f, 6.0f, 2.0f, 2.0f, &yawOffset, &pitchOffset );
	BOOST_CHECK( yawOffset < 0.0f );
}

BOOST_AUTO_TEST_CASE( saber_tactic_mistakes_scale_down_to_zero_at_level_ten )
{
	BOOST_CHECK( NewBotAI_GetSaberTacticMistakeChance( 2, 70 ) >
		NewBotAI_GetSaberTacticMistakeChance( 8, 70 ) );
	BOOST_CHECK_GT( NewBotAI_GetSaberTacticMistakeChance( 6, 70 ), 80 );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberTacticMistakeChance( 10, 100 ), 0 );
}

static newbotai_saber_tactic_context_t MakeSaberDuelContext( float distance )
{
	newbotai_saber_tactic_context_t context = {};
	context.saberOnlyDuel = 1;
	context.skill = 10;
	context.ourTotalHealth = 150;
	context.enemyTotalHealth = 150;
	context.enemyDistance = distance;
	return context;
}

BOOST_AUTO_TEST_CASE( saber_duels_always_use_saber_duel_path )
{
	BOOST_CHECK( NewBotAI_UsesSaberDuelPath( 1, 0, 1, 1 ) );
	BOOST_CHECK( NewBotAI_UsesSaberDuelPath( 1, 0, 0, 1 ) );
	BOOST_CHECK( NewBotAI_UsesSaberDuelPath( 0, 163837, 0, 1 ) );
	BOOST_CHECK( NewBotAI_UsesSaberDuelPath( 0, 163839, 0, 1 ) );
	BOOST_CHECK( !NewBotAI_UsesSaberDuelPath( 0, 163837, 1, 1 ) );
	BOOST_CHECK( !NewBotAI_UsesSaberDuelPath( 0, 163837, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_UsesSaberDuelPath( 0, 0, 0, 1 ) );
}

BOOST_AUTO_TEST_CASE( saber_tactic_ranges_match_winner_spacing )
{
	newbotai_saber_tactic_context_t context = MakeSaberDuelContext( 220.0f );
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_ADVANCE );

	context.enemyDistance = 140.0f;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_STEP_IN );

	context.enemyDistance = 80.0f;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_ATTACK );

	context.enemyDistance = 90.0f;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_STEP_IN );

	context = MakeSaberDuelContext( 0.0f );
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_ATTACK );
	context.saberOnlyDuel = 0;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_HOLD );
}

BOOST_AUTO_TEST_CASE( saber_tactic_swing_starts_are_limited_to_reach )
{
	BOOST_CHECK( NewBotAI_SaberTacticAllowsSwingStart( NEWBOTAI_SABER_TACTIC_STEP_IN, 80.0f ) );
	// No 85-100u dead zone: step in and swing together.
	BOOST_CHECK( NewBotAI_SaberTacticAllowsSwingStart( NEWBOTAI_SABER_TACTIC_STEP_IN, 90.0f ) );
	BOOST_CHECK( NewBotAI_SaberTacticAllowsSwingStart( NEWBOTAI_SABER_TACTIC_STEP_IN, 100.0f ) );
	BOOST_CHECK( !NewBotAI_SaberTacticAllowsSwingStart( NEWBOTAI_SABER_TACTIC_STEP_IN, 105.0f ) );
	BOOST_CHECK( !NewBotAI_SaberTacticAllowsSwingStart( NEWBOTAI_SABER_TACTIC_ATTACK, 129.0f ) );
	BOOST_CHECK( !NewBotAI_SaberTacticAllowsSwingStart( NEWBOTAI_SABER_TACTIC_ADVANCE, 60.0f ) );
	BOOST_CHECK( !NewBotAI_SaberTacticAllowsSwingStart( NEWBOTAI_SABER_TACTIC_RESET, 60.0f ) );
	BOOST_CHECK( NewBotAI_SaberTacticAllowsSwingStart( NEWBOTAI_SABER_TACTIC_LONG_SWING, 200.0f ) );
	BOOST_CHECK( NewBotAI_SaberTacticHoldsChain( NEWBOTAI_SABER_TACTIC_CHAIN ) );
	BOOST_CHECK( !NewBotAI_SaberTacticHoldsChain( NEWBOTAI_SABER_TACTIC_REPOSITION ) );
}

BOOST_AUTO_TEST_CASE( saber_tactic_continues_safe_hits_but_bounds_exposed_pressure )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	context.selfAttacking = 1;
	context.landedHit = 1;
	context.chainLength = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_CHAIN );
	context.chainLength = 12;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_CHAIN );
	context.landedHit = 0;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_RESET );
	context.landedHit = 1;
	context.chainLength = 2;
	context.enemyAttacking = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_RESET );

	context.enemyAttacking = 0;
	context.chainLength = 0;
	context.selfAttacking = 0;
	context.enemyDistance = 140.0f;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_STEP_IN );
}

BOOST_AUTO_TEST_CASE( saber_tactic_counters_recovery_not_every_incoming_swing )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	context.enemyVulnerable = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_COUNTER );

	context.enemyVulnerable = 0;
	context.recentlyHurt = 1;
	context.ourTotalHealth = 60;
	context.counterReady = 1;
	context.enemyRecovering = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_COUNTER );

	context.recentlyHurt = 0;
	context.enemyRecovering = 0;
	context.enemyAttacking = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_REPOSITION );

	// Swinging at nothing just outside reach is whiff bait: hold position, don't walk in.
	context.enemyDistance = 150.0f;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_REPOSITION );

	context.enemyDistance = 80.0f;
	context.recentlyHurt = 1;
	context.ourTotalHealth = 25;
	// Saber-only cannot heal: low health alone does not send the bot away.
	BOOST_CHECK( NewBotAI_SelectSaberTactic( context ) != NEWBOTAI_SABER_TACTIC_RESET );
	context.chainLength = 2;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_RESET );
	context.chainLength = 0;
	context.saberOnlyDuel = 0;
	context.saberCombat = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_RESET );
}

BOOST_AUTO_TEST_CASE( saber_choice_grade_is_always_correct_at_level_ten )
{
	for ( int roll = 1; roll <= 100; roll++ )
	{
		BOOST_CHECK_EQUAL( NewBotAI_GetSaberChoiceGrade( 10, 100, roll ), NEWBOTAI_SABER_GRADE_CORRECT );
	}
}

BOOST_AUTO_TEST_CASE( saber_choice_grade_tiers_scale_with_skill_and_bias )
{
	int lowErrors = 0, highErrors = 0, lowDeep = 0, highDeep = 0;

	for ( int roll = 1; roll <= 100; roll++ )
	{
		const newbotai_saber_grade_t low = NewBotAI_GetSaberChoiceGrade( 2, 80, roll );
		const newbotai_saber_grade_t high = NewBotAI_GetSaberChoiceGrade( 8, 80, roll );
		lowErrors += ( low != NEWBOTAI_SABER_GRADE_CORRECT );
		highErrors += ( high != NEWBOTAI_SABER_GRADE_CORRECT );
		lowDeep += ( low == NEWBOTAI_SABER_GRADE_BAD || low == NEWBOTAI_SABER_GRADE_MISTAKE );
		highDeep += ( high == NEWBOTAI_SABER_GRADE_BAD || high == NEWBOTAI_SABER_GRADE_MISTAKE );
	}
	BOOST_CHECK( lowErrors > highErrors );
	BOOST_CHECK( lowDeep > highDeep );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberChoiceGrade( 2, 80, 1 ), NEWBOTAI_SABER_GRADE_MISTAKE );
	BOOST_CHECK( NewBotAI_GetSaberChoiceGrade( 5, 0, 100 ) == NEWBOTAI_SABER_GRADE_CORRECT );
}

BOOST_AUTO_TEST_CASE( saber_choice_grades_map_to_human_outcomes )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );

	context.chainLength = 3;
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_CHAIN, NEWBOTAI_SABER_GRADE_GOOD ),
		NEWBOTAI_SABER_TACTIC_REPOSITION );
	context.chainLength = 1;
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_CHAIN, NEWBOTAI_SABER_GRADE_GOOD ),
		NEWBOTAI_SABER_TACTIC_CHAIN );
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_STEP_IN, NEWBOTAI_SABER_GRADE_MEDIOCRE ),
		NEWBOTAI_SABER_TACTIC_STAND_SWING );
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_CHAIN, NEWBOTAI_SABER_GRADE_BAD ),
		NEWBOTAI_SABER_TACTIC_RESET );
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_COUNTER, NEWBOTAI_SABER_GRADE_BAD ),
		NEWBOTAI_SABER_TACTIC_REPOSITION );
	// Backpedal swings are a low-skill mistake only (humans: 0% of swing starts).
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_ATTACK, NEWBOTAI_SABER_GRADE_MISTAKE ),
		NEWBOTAI_SABER_TACTIC_STAND_SWING );
	context.skill = 4;
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_ATTACK, NEWBOTAI_SABER_GRADE_MISTAKE ),
		NEWBOTAI_SABER_TACTIC_BACK_SWING );
	context.skill = 10;
	context.enemyDistance = 200.0f;
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_ADVANCE, NEWBOTAI_SABER_GRADE_MISTAKE ),
		NEWBOTAI_SABER_TACTIC_LONG_SWING );
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_ADVANCE, NEWBOTAI_SABER_GRADE_CORRECT ),
		NEWBOTAI_SABER_TACTIC_ADVANCE );
}

BOOST_AUTO_TEST_CASE( red_stance_swing_start_and_attack_suppression )
{
	BOOST_CHECK( NewBotAI_ShouldStartRedStanceSwing( 80.0f, 300, 100 ) );
	BOOST_CHECK( NewBotAI_ShouldStartRedStanceSwing( 150.0f, 200, 100 ) );
	BOOST_CHECK( !NewBotAI_ShouldStartRedStanceSwing( 150.0f, 300, 100 ) );
	BOOST_CHECK( !NewBotAI_ShouldStartRedStanceSwing( 80.0f, 0, 20 ) );

	BOOST_CHECK( !NewBotAI_ShouldSuppressSaberAttackForDeficit( -1, 1 ) );
	BOOST_CHECK( NewBotAI_ShouldSuppressSaberAttackForDeficit( -30, 1 ) );
	BOOST_CHECK( !NewBotAI_ShouldSuppressSaberAttackForDeficit( -30, 10 ) );
	BOOST_CHECK( NewBotAI_ShouldSuppressSaberAttackForDeficit( -70, 10 ) );
}

BOOST_AUTO_TEST_CASE( fan_footwork_follows_human_spacing )
{
	BOOST_CHECK( !NewBotAI_IsFanEntrySpacing( 40.0f ) );
	BOOST_CHECK( NewBotAI_IsFanEntrySpacing( 48.0f ) );
	BOOST_CHECK( NewBotAI_IsFanEntrySpacing( 110.0f ) );
	BOOST_CHECK( !NewBotAI_IsFanEntrySpacing( 160.0f ) );

	BOOST_CHECK( !NewBotAI_FanHoldUsesForward( 0, 90.0f ) );
	BOOST_CHECK( NewBotAI_FanHoldUsesForward( 1, 90.0f ) );
	BOOST_CHECK( !NewBotAI_FanHoldUsesForward( 1, 40.0f ) );

	BOOST_CHECK_EQUAL( NewBotAI_ScaleSaberDuelFanBias( 0.0f, 50 ), 0.0f );
	BOOST_CHECK_CLOSE( NewBotAI_ScaleSaberDuelFanBias( 60.0f, 0 ), 60.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_ScaleSaberDuelFanBias( 60.0f, -40 ), 45.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_ScaleSaberDuelFanBias( 60.0f, -200 ), 45.0f, 0.001f );
	BOOST_CHECK( NewBotAI_ScaleSaberDuelFanBias( 60.0f, -60 ) > 0.0f );
}

BOOST_AUTO_TEST_CASE( human_technique_bias_weights_families_not_primary_attack_permission )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	int simple = 0, complex = 0;
	for ( int roll = 1; roll <= 100; roll++ )
	{
		BOOST_CHECK_EQUAL( NewBotAI_SelectSaberFamily( context, 0, roll ), NEWBOTAI_SABER_BASIC );
		simple += NewBotAI_SelectSaberFamily( context, 25, roll ) != NEWBOTAI_SABER_BASIC;
		complex += NewBotAI_SelectSaberFamily( context, 75, roll ) != NEWBOTAI_SABER_BASIC;
		const newbotai_saber_command_t command = NewBotAI_PlanSaberCommand( context,
			NEWBOTAI_SABER_TACTIC_ATTACK, NewBotAI_SelectSaberFamily( context, 0, roll ),
			0, 1, 1, 1, 1, 0 );
		BOOST_CHECK_EQUAL( command.attack, 1 );
	}
	BOOST_CHECK_EQUAL( simple, 25 );
	BOOST_CHECK_EQUAL( complex, 75 );
	context.enemyTotalHealth = 30;
	context.landedHit = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberFamily( context, 100, 100 ), NEWBOTAI_SABER_FINISH );
	context.enemyTotalHealth = 150;
	context.recentlyHurt = 1;
	context.counterReady = 1;
	context.enemyRecovering = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberFamily( context, 100, 1 ), NEWBOTAI_SABER_COUNTER_ENTRY );
	context.enemyRecovering = 0;
	context.enemyAttacking = 1;
	context.ourTotalHealth = 100;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberFamily( context, 100, 1 ), NEWBOTAI_SABER_BURST );
}

BOOST_AUTO_TEST_CASE( human_saber_sequence_uses_engine_accepted_attacks_only )
{
	BOOST_CHECK( NewBotAI_SaberMoveAccepted( 10, 9, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberMoveAccepted( 10, 10, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberMoveAccepted( 11, 10, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberBurstComplete( NEWBOTAI_SABER_BURST, 1, 1 ) );
	BOOST_CHECK( NewBotAI_SaberBurstComplete( NEWBOTAI_SABER_BURST, 2, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberBurstComplete( NEWBOTAI_SABER_BURST, 12, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberBurstComplete( NEWBOTAI_SABER_HORIZONTAL, 12, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberBurstComplete( NEWBOTAI_SABER_FINISH, 12, 1 ) );
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	const newbotai_saber_command_t first = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_ATTACK, NEWBOTAI_SABER_DIAGONAL_VERTICAL, 0, -1, 1, 1, 1, 0 );
	const newbotai_saber_command_t second = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_CHAIN, NEWBOTAI_SABER_DIAGONAL_VERTICAL, 1, 1, 1, 1, 1, 0 );
	const newbotai_saber_command_t finisher = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_CHAIN, NEWBOTAI_SABER_DIAGONAL_VERTICAL, 2, -1, 1, 1, 1, 0 );
	BOOST_CHECK_EQUAL( first.forward, 1 );
	BOOST_CHECK_EQUAL( first.right, -1 );
	BOOST_CHECK_EQUAL( second.forward, 1 );
	BOOST_CHECK_EQUAL( second.right, 0 );
	BOOST_CHECK_EQUAL( finisher.forward, 0 );
	BOOST_CHECK_EQUAL( finisher.right, -1 );
	BOOST_CHECK_EQUAL( finisher.attack, 1 );
	const newbotai_saber_command_t running = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_CHAIN, NEWBOTAI_SABER_HORIZONTAL, 1, 1, 1, 0, 1, 0 );
	BOOST_CHECK_EQUAL( running.forward, 1 );
	BOOST_CHECK_EQUAL( NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_ATTACK,
		NEWBOTAI_SABER_HORIZONTAL, 0, 1, 1, 1, 1, 0 ).forward, 0 );
}

BOOST_AUTO_TEST_CASE( experimental_recipes_preserve_finish_counter_burst_and_zero_bias )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	BOOST_CHECK( NewBotAI_SaberFamilyMaySelectRecipe( NEWBOTAI_SABER_HORIZONTAL ) );
	BOOST_CHECK( NewBotAI_SaberFamilyMaySelectRecipe( NEWBOTAI_SABER_DIAGONAL_VERTICAL ) );
	for (auto family : { NEWBOTAI_SABER_BASIC, NEWBOTAI_SABER_FINISH,
		NEWBOTAI_SABER_COUNTER_ENTRY, NEWBOTAI_SABER_BURST })
		BOOST_CHECK( !NewBotAI_SaberFamilyMaySelectRecipe( family ) );
	for (int roll = 1; roll <= 100; ++roll)
	{
		const auto family = NewBotAI_SelectSaberFamily( context, 0, roll );
		BOOST_CHECK_EQUAL( family, NEWBOTAI_SABER_BASIC );
		BOOST_CHECK( !NewBotAI_SaberFamilyMaySelectRecipe( family ) );
		BOOST_CHECK_EQUAL( NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_ATTACK,
			family, 0, 1, 1, 1, 1, 0 ).attack, 1 );
	}
	context.fanStance = 1;
	context.enemyTotalHealth = 30;
	context.landedHit = 1;
	auto family = NewBotAI_SelectSaberFamily( context, 100, 1 );
	BOOST_CHECK_EQUAL( family, NEWBOTAI_SABER_FINISH );
	BOOST_CHECK( !NewBotAI_SaberFamilyMaySelectRecipe( family ) );
	const auto finish = NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_CHAIN,
		family, NEWBOTAI_SABER_FAN_FINISH_STAGE, 1, 1, 1, 1, 0 );
	BOOST_CHECK_EQUAL( finish.attack, 1 );
	BOOST_CHECK_EQUAL( finish.forward, 1 );
	BOOST_CHECK_EQUAL( finish.right, 0 );
	context.enemyTotalHealth = 150;
	context.landedHit = 0;
	context.recentlyHurt = 1;
	context.counterReady = 1;
	context.enemyRecovering = 1;
	family = NewBotAI_SelectSaberFamily( context, 100, 1 );
	BOOST_CHECK_EQUAL( family, NEWBOTAI_SABER_COUNTER_ENTRY );
	BOOST_CHECK( !NewBotAI_SaberFamilyMaySelectRecipe( family ) );
	BOOST_CHECK_EQUAL( NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_COUNTER,
		family, 0, 1, 1, 1, 1, 0 ).attack, 1 );
}

BOOST_AUTO_TEST_CASE( human_saber_mix_is_deliberate_and_horizontal_sweeps_remain_primary )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	int horizontal = 0, mixed = 0;
	for ( int roll = 1; roll <= 100; roll++ )
		BOOST_CHECK_EQUAL( NewBotAI_SelectSaberFamily( context, 100, roll ), NEWBOTAI_SABER_HORIZONTAL );
	context.enemyRecovering = 1;
	for ( int roll = 1; roll <= 100; roll++ )
	{
		const newbotai_saber_family_t family = NewBotAI_SelectSaberFamily( context, 100, roll );
		horizontal += family == NEWBOTAI_SABER_HORIZONTAL;
		mixed += family == NEWBOTAI_SABER_DIAGONAL_VERTICAL;
	}
	BOOST_CHECK_EQUAL( horizontal, 90 );
	BOOST_CHECK_EQUAL( mixed, 10 );
	for ( int family : { NEWBOTAI_SABER_BASIC, NEWBOTAI_SABER_DIAGONAL_VERTICAL } )
	{
		int horizontalStarts = 0, diagonalStarts = 0, verticalStarts = 0;
		for ( int stage = 0; stage < 3; stage++ )
		{
			// Stage is an accepted-attack count, never a timer/held-input counter.
			for ( int preparationFrame = 0; preparationFrame < 5; preparationFrame++ )
			{
				const newbotai_saber_command_t command = NewBotAI_PlanSaberCommand( context,
					NEWBOTAI_SABER_TACTIC_ATTACK, (newbotai_saber_family_t)family,
					stage, -1, 1, 1, 1, 0 );
				BOOST_CHECK_EQUAL( command.attack, 1 );
				if (!preparationFrame)
				{
					horizontalStarts += command.forward == 0 && command.right == -1;
					diagonalStarts += command.forward == 1 && command.right == -1;
					verticalStarts += command.forward == 1 && command.right == 0;
				}
				int forward, right;
				NewBotAI_SaberSelectionInputs((newbotai_saber_family_t)family, stage, -1, &forward, &right);
				BOOST_CHECK_EQUAL( command.forward, forward );
				BOOST_CHECK_EQUAL( command.right, right );
			}
		}
		BOOST_CHECK_EQUAL( horizontalStarts, 1 );
		BOOST_CHECK_EQUAL( diagonalStarts, 1 );
		BOOST_CHECK_EQUAL( verticalStarts, 1 );
	}
	newbotai_saber_command_t vertical = { 1, 0, 0, 1 };
	NewBotAI_SaberGuardSelection( &vertical, 1, 1, 0 );
	BOOST_CHECK_EQUAL( vertical.attack, 1 );
	BOOST_CHECK_EQUAL( vertical.forward, 1 );
	newbotai_saber_command_t suppressedDiagonal = { 1, 0, 0, 1 };
	NewBotAI_SaberGuardSelection( &suppressedDiagonal, 1, 1, -1 );
	BOOST_CHECK_EQUAL( suppressedDiagonal.attack, 0 );
}

BOOST_AUTO_TEST_CASE( slow_red_start_and_transition_keep_lateral_selection_until_active )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	context.selfAttacking = 1; // Also true during engine starts and transitions.
	for ( int remaining : { 1200, 800, 300, 99, 0 } )
	{
		const newbotai_saber_yaw_phase_t phase =
			NewBotAI_SaberYawPhase( 0, 1, remaining, 1200 );
		BOOST_CHECK_EQUAL( phase, NEWBOTAI_SABER_YAW_PREPARE );
		for ( int family : { NEWBOTAI_SABER_HORIZONTAL, NEWBOTAI_SABER_COUNTER_ENTRY,
			NEWBOTAI_SABER_FINISH, NEWBOTAI_SABER_BURST } )
		{
			const newbotai_saber_command_t command = NewBotAI_PlanSaberCommand( context,
				NEWBOTAI_SABER_TACTIC_CHAIN, (newbotai_saber_family_t)family, 1, -1,
				1, phase != NEWBOTAI_SABER_YAW_ACTIVE, 1, 0 );
			BOOST_CHECK_EQUAL( command.forward, 0 );
			BOOST_CHECK_EQUAL( command.right, -1 );
			BOOST_CHECK_EQUAL( command.attack, 1 );
		}
	}
	BOOST_CHECK_EQUAL( NewBotAI_SaberYawPhase( 1, 0, 1000, 1000 ), NEWBOTAI_SABER_YAW_PREPARE );
	BOOST_CHECK_EQUAL( NewBotAI_SaberYawPhase( 1, 0, 600, 1000 ), NEWBOTAI_SABER_YAW_ACTIVE );
	BOOST_CHECK_EQUAL( NewBotAI_SaberYawPhase( 1, 0, 150, 1000 ), NEWBOTAI_SABER_YAW_NEXT );
	BOOST_CHECK_EQUAL( NewBotAI_SaberYawPhase( 1, 0, 0, 1000 ), NEWBOTAI_SABER_YAW_NEXT );
	BOOST_CHECK_EQUAL( NewBotAI_SaberYawPhase( 0, 0, 500, 800 ), NEWBOTAI_SABER_YAW_RECOVER );
	// A held expired animation never retains forward pressure at selection.
	const newbotai_saber_command_t next = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_CHAIN, NEWBOTAI_SABER_HORIZONTAL, 1, -1, 1,
		NewBotAI_SaberYawPhase( 1, 0, 0, 1000 ) != NEWBOTAI_SABER_YAW_ACTIVE, 1, 0 );
	BOOST_CHECK_EQUAL( next.forward, 0 );
	BOOST_CHECK( NewBotAI_SaberCanApplyPressure( NEWBOTAI_SABER_YAW_ACTIVE, 1, 400 ) );
	BOOST_CHECK( !NewBotAI_SaberCanApplyPressure( NEWBOTAI_SABER_YAW_ACTIVE, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCanApplyPressure( NEWBOTAI_SABER_YAW_ACTIVE, 0, 400 ) );
	BOOST_CHECK( !NewBotAI_SaberCanApplyPressure( NEWBOTAI_SABER_YAW_PREPARE, 1, 400 ) );
	BOOST_CHECK( !NewBotAI_SaberCanApplyPressure( NEWBOTAI_SABER_YAW_NEXT, -1, 50 ) );
}

BOOST_AUTO_TEST_CASE( actual_horizontal_move_drives_sweep_sign_and_next_preparation )
{
	// Model the engine accepting L2R even if the request was R2L.
	const int accepted = NewBotAI_SaberHorizontalDirection( 5, 5, 8 );
	BOOST_CHECK_EQUAL( accepted, 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberNextHorizontalDirection( accepted, -1 ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberNextHorizontalDirection( -1, -1 ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberNextHorizontalDirection( 0, -1 ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberHorizontalDirection( 8, 5, 8 ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberHorizontalDirection( 4, 5, 8 ), 0 );
	for ( int direction : { -1, 1 } )
	{
		const float amplitude = NEWBOTAI_SABER_SWEEP_DEGREES;
		BOOST_CHECK_CLOSE( NewBotAI_SaberYawOffset( NEWBOTAI_SABER_YAW_PREPARE,
			0.0f, direction, -direction, 1 ), direction * amplitude, 0.001f );
		BOOST_CHECK_CLOSE( NewBotAI_SaberYawOffset( NEWBOTAI_SABER_YAW_ACTIVE,
			0.15f, direction, -direction, 1 ), direction * amplitude, 0.001f );
		BOOST_CHECK_CLOSE( NewBotAI_SaberYawOffset( NEWBOTAI_SABER_YAW_ACTIVE,
			0.8f, direction, -direction, 1 ), -direction * amplitude, 0.001f );
		BOOST_CHECK_CLOSE( NewBotAI_SaberYawOffset( NEWBOTAI_SABER_YAW_NEXT,
			1.0f, direction, -direction, 1 ), -direction * amplitude, 0.001f );
		BOOST_CHECK_EQUAL( NewBotAI_SaberYawOffset( NEWBOTAI_SABER_YAW_RECOVER,
			1.0f, direction, -direction, 1 ), 0.0f );
		BOOST_CHECK_EQUAL( NewBotAI_SaberYawOffset( NEWBOTAI_SABER_YAW_ACTIVE,
			0.5f, direction, -direction, 0 ), 0.0f );
	}
}

BOOST_AUTO_TEST_CASE( coordinated_saber_yaw_wraps_and_bounds_final_command_rate )
{
	BOOST_CHECK_CLOSE( NewBotAI_SaberApplyYawOffset( 359.0f, 2.0f ), 1.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberApplyYawOffset( 1.0f, -2.0f ), 359.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberStepYawOffset( 0.0f, 18.0f, 10 ), 2.4f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberStepYawOffset( 18.0f, -18.0f, 1000 ), -6.0f, 0.001f );
	BOOST_CHECK_EQUAL( NewBotAI_SaberStepYawOffset( 10.0f, 18.0f, -1 ), 10.0f );
	BOOST_CHECK_EQUAL( NewBotAI_SaberStepYawOffset( 0.0f, 180.0f, 100 ), 18.0f );
	// Detach last command's offset before normal base aim, then reapply exactly once.
	float yaw = 359.0f;
	for ( int frame = 0; frame < 20; frame++ )
	{
		yaw = NewBotAI_SaberApplyYawOffset( yaw, 18.0f );
		BOOST_CHECK_CLOSE( yaw, 17.0f, 0.001f );
		yaw = NewBotAI_SaberApplyYawOffset( yaw, -18.0f );
		BOOST_CHECK_CLOSE( yaw, 359.0f, 0.001f );
	}
	// Moving the base aim still tracks a moving enemy throughout a held sweep.
	BOOST_CHECK_CLOSE( NewBotAI_SaberApplyYawOffset( 10.0f, 18.0f ), 28.0f, 0.001f );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAnimationProgress( 500, 0 ), 0.0f );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAnimationProgress( 1500, 1000 ), 0.0f );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAnimationProgress( -20, 1000 ), 1.0f );
}

BOOST_AUTO_TEST_CASE( saber_command_ownership_replaces_conflicts_and_preserves_force_actions )
{
	const int movement = 1 | 2 | 4 | 8;
	const int attack = 16;
	const int altAttack = 32;
	const int force = 64;
	const int use = 128;
	BOOST_CHECK_EQUAL( NewBotAI_SaberOwnedActionFlags( movement | altAttack | force | use,
		movement | attack | altAttack, 4 | attack ), force | use | 4 | attack );
	BOOST_CHECK_EQUAL( NewBotAI_SaberOwnedActionFlags( movement | attack | force | use,
		movement | attack | altAttack, 0 ), force | use );
	// Losing ownership removes only our queued primary attack, not a legal
	// force/navigation owner's movement, alternate attack, force or use command.
	BOOST_CHECK_EQUAL( NewBotAI_SaberOwnedActionFlags( movement | attack | altAttack | force | use,
		attack, 0 ), movement | altAttack | force | use );
	BOOST_CHECK_EQUAL( NewBotAI_SaberDuelActionFlags( altAttack | attack | force, altAttack, 1 ), attack | force );
	BOOST_CHECK_EQUAL( NewBotAI_SaberDuelActionFlags( altAttack | force, altAttack, 0 ), altAttack | force );
	BOOST_CHECK( NewBotAI_SaberCanOwnInputs( 1, 1, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCanOwnInputs( 0, 1, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCanOwnInputs( 1, 0, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCanOwnInputs( 1, 1, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCanOwnInputs( 1, 1, 0, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCanOwnInputs( 1, 1, 0, 0, 1 ) );
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	newbotai_saber_command_t command = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_ATTACK, NEWBOTAI_SABER_HORIZONTAL, 0, 1, 1, 1, 1, 0 );
	NewBotAI_SaberSuppressStrafe( &command, 1 );
	BOOST_CHECK_EQUAL( command.right, 0 );
	BOOST_CHECK_EQUAL( command.attack, 1 );
	// If navigation or strafe suppression removes lateral input, do not silently
	// turn the horizontal request into an engine-selected vertical/diagonal.
	NewBotAI_SaberGuardSelection( &command, 1, 0, 1 );
	BOOST_CHECK_EQUAL( command.attack, 0 );
	command = { 0, -1, 0, 1 };
	NewBotAI_SaberGuardSelection( &command, 1, 0, -1 );
	BOOST_CHECK_EQUAL( command.forward, 0 );
	BOOST_CHECK_EQUAL( command.right, -1 );
	BOOST_CHECK_EQUAL( command.attack, 1 );
	command.forward = 1;
	NewBotAI_SaberGuardSelection( &command, 0, 0, -1 );
	BOOST_CHECK_EQUAL( command.forward, 1 );
}

BOOST_AUTO_TEST_CASE( saber_no_strafe_gate_keeps_deliberate_basic_fallback_without_changing_committed_start )
{
	for ( int family : { NEWBOTAI_SABER_BASIC, NEWBOTAI_SABER_HORIZONTAL, NEWBOTAI_SABER_DIAGONAL_VERTICAL } )
	{
		int forward, right;
		NewBotAI_SaberSelectionInputs((newbotai_saber_family_t)family, 0, -1, &forward, &right);
		NewBotAI_SaberNoStrafeFallback( 1, 0, &forward, &right );
		BOOST_CHECK_EQUAL( forward, 1 );
		BOOST_CHECK_EQUAL( right, 0 );
		newbotai_saber_command_t command = { forward, right, 0, 1 };
		NewBotAI_SaberGuardSelection( &command, 1, forward, right );
		BOOST_CHECK_EQUAL( command.attack, 1 );
	}
	int forward = 0, right = 1;
	NewBotAI_SaberNoStrafeFallback( 1, 1, &forward, &right );
	BOOST_CHECK_EQUAL( forward, 0 );
	BOOST_CHECK_EQUAL( right, 1 );
	// The engine's committed start/transition takes precedence over a requested
	// family stage, without counting it as an accepted attack.
	BOOST_CHECK( NewBotAI_SaberPreparationInputs( 6, &forward, &right ) );
	BOOST_CHECK_EQUAL( forward, 1 );
	BOOST_CHECK_EQUAL( right, 0 );
	BOOST_CHECK( NewBotAI_SaberPreparationInputs( 1, &forward, &right ) );
	BOOST_CHECK_EQUAL( forward, 0 );
	BOOST_CHECK_EQUAL( right, 1 );
	BOOST_CHECK( NewBotAI_SaberPreparationInputs( 4, &forward, &right ) );
	BOOST_CHECK_EQUAL( forward, 0 );
	BOOST_CHECK_EQUAL( right, -1 );
	BOOST_CHECK( !NewBotAI_SaberPreparationInputs( 7, &forward, &right ) );
	BOOST_CHECK( !NewBotAI_SaberPreparationInputs( -1, &forward, &right ) );
	BOOST_CHECK( !NewBotAI_SaberMoveAccepted( 6, 5, 0 ) );
	BOOST_CHECK( NewBotAI_SaberOrdinaryAttackSafe( 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberOrdinaryAttackSafe( 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberOrdinaryAttackSafe( 0, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberOrdinaryAttackSafe( 0, 0, 1 ) );
}

BOOST_AUTO_TEST_CASE( saber_final_command_boundary_replaces_stale_pressure_through_engine_phases )
{
	newbotai_saber_final_context_t finalContext = { 1, 0, 1, 1, 1, 0, 1 };
	newbotai_saber_command_t queued = { 1, -1, 0, 1 };
	for ( int remaining : { 1500, 800, 99 } )
	{
		const newbotai_saber_yaw_phase_t phase = NewBotAI_SaberYawPhase( 0, 1, remaining, 1500 );
		finalContext.selecting = !NewBotAI_SaberCanApplyPressure( phase, 0, remaining );
		BOOST_REQUIRE( NewBotAI_SaberPreparationInputs( 1,
			&finalContext.selectedForward, &finalContext.selectedRight ) );
		const newbotai_saber_command_t command = NewBotAI_FinalizeSaberCommand( queued, finalContext );
		BOOST_CHECK_EQUAL( command.forward, 0 );
		BOOST_CHECK_EQUAL( command.right, 1 );
		BOOST_CHECK_EQUAL( command.attack, 1 );
		BOOST_CHECK( !NewBotAI_SaberMoveAccepted( 63, 1, 0 ) );
	}
	// The actual L2R acceptance, not its requested direction or start timer, advances us.
	BOOST_REQUIRE( NewBotAI_SaberMoveAccepted( 5, 63, 1 ) );
	const int actual = NewBotAI_SaberHorizontalDirection( 5, 5, 8 );
	const int next = NewBotAI_SaberNextHorizontalDirection( actual, 1 );
	finalContext.pressureRight = next;
	finalContext.selecting = !NewBotAI_SaberCanApplyPressure(
		NewBotAI_SaberYawPhase( 1, 0, 600, 1200 ), 1, 600 );
	newbotai_saber_command_t active = NewBotAI_FinalizeSaberCommand( queued, finalContext );
	BOOST_CHECK_EQUAL( active.forward, 1 );
	BOOST_CHECK_EQUAL( active.right, -1 );
	BOOST_CHECK_EQUAL( active.attack, 1 );
	float offset = NEWBOTAI_SABER_SWEEP_DEGREES;
	const float targetOffset = NewBotAI_SaberYawOffset( NEWBOTAI_SABER_YAW_ACTIVE,
		0.5f, actual, next, 1 );
	const float nextOffset = NewBotAI_SaberStepYawOffset( offset, targetOffset, 16 );
	BOOST_CHECK_LE( fabs(nextOffset - offset), NEWBOTAI_SABER_SWEEP_RATE * 0.016f + 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberApplyYawOffset( 355.0f, nextOffset ),
		NewBotAI_SaberApplyYawOffset( 350.0f, nextOffset ) + 5.0f, 0.001f );
	finalContext.selecting = !NewBotAI_SaberCanApplyPressure(
		NewBotAI_SaberYawPhase( 1, 0, 0, 1200 ), 1, 0 );
	NewBotAI_SaberSelectionInputs( NEWBOTAI_SABER_HORIZONTAL, 1, next,
		&finalContext.selectedForward, &finalContext.selectedRight );
	const newbotai_saber_command_t boundary = NewBotAI_FinalizeSaberCommand( active, finalContext );
	BOOST_CHECK_EQUAL( boundary.forward, 0 );
	BOOST_CHECK_EQUAL( boundary.right, -1 );
	BOOST_CHECK_EQUAL( boundary.attack, 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberYawOffset( NEWBOTAI_SABER_YAW_NEXT, 1.0f, actual, next, 1 ),
		-NEWBOTAI_SABER_SWEEP_DEGREES );
	BOOST_REQUIRE( NewBotAI_SaberPreparationInputs( 4,
		&finalContext.selectedForward, &finalContext.selectedRight ) );
	const newbotai_saber_command_t transition = NewBotAI_FinalizeSaberCommand( active, finalContext );
	BOOST_CHECK_EQUAL( transition.forward, 0 );
	BOOST_CHECK_EQUAL( transition.right, -1 );
	BOOST_CHECK( !NewBotAI_SaberMoveAccepted( 80, 5, 0 ) );
	BOOST_CHECK_EQUAL( NewBotAI_SaberYawOffset( NEWBOTAI_SABER_YAW_RECOVER, 1.0f, actual, next, 1 ), 0.0f );
}

BOOST_AUTO_TEST_CASE( saber_final_command_boundary_preserves_mix_and_gated_fallback_but_not_unsafe_attacks )
{
	newbotai_saber_final_context_t finalContext = { 1, 0, 1, 1, -1, 0, 1 };
	for ( int family : { NEWBOTAI_SABER_BASIC, NEWBOTAI_SABER_DIAGONAL_VERTICAL } )
		for ( int stage = 0; stage < 3; stage++ )
		{
			NewBotAI_SaberSelectionInputs((newbotai_saber_family_t)family, stage, -1,
				&finalContext.selectedForward, &finalContext.selectedRight );
			const newbotai_saber_command_t command = NewBotAI_FinalizeSaberCommand(
				{ 1, 1, 0, 1 }, finalContext );
			BOOST_CHECK_EQUAL( command.forward, finalContext.selectedForward );
			BOOST_CHECK_EQUAL( command.right, finalContext.selectedRight );
			BOOST_CHECK_EQUAL( command.attack, 1 );
		}
	finalContext.selectedForward = 0;
	finalContext.selectedRight = 1;
	finalContext.strafeSuppressed = 1;
	NewBotAI_SaberNoStrafeFallback( 1, 0,
		&finalContext.selectedForward, &finalContext.selectedRight );
	const newbotai_saber_command_t fallback = NewBotAI_FinalizeSaberCommand( { 0, 1, 0, 1 }, finalContext );
	BOOST_CHECK_EQUAL( fallback.forward, 1 );
	BOOST_CHECK_EQUAL( fallback.right, 0 );
	BOOST_CHECK_EQUAL( fallback.attack, 1 );
	finalContext.attackSafe = 0; // jump/knockdown/duck/rising/DFA guard at the live boundary
	const newbotai_saber_command_t unsafe = NewBotAI_FinalizeSaberCommand( fallback, finalContext );
	BOOST_CHECK_EQUAL( unsafe.attack, 0 );
	finalContext.attackSafe = 1;
	const newbotai_saber_command_t vetoed = NewBotAI_FinalizeSaberCommand( { 0, 0, 0, 1 }, finalContext );
	BOOST_CHECK_EQUAL( vetoed.attack, 0 ); // a collision veto is not a fallback permission
	const int primary = 16, force = 64, use = 128, movement = 1 | 2 | 4 | 8;
	BOOST_CHECK_EQUAL( NewBotAI_SaberOwnedActionFlags( primary | force | use | movement,
		primary | movement, unsafe.attack ? primary : 0 ), force | use );
	BOOST_CHECK_EQUAL( NewBotAI_SaberOwnedActionFlags( primary | force | use | movement,
		primary, 0 ), force | use | movement );
}

BOOST_AUTO_TEST_CASE( saber_final_live_movement_veto_runs_after_pressure_refresh_and_preserves_safe_escape )
{
	newbotai_saber_final_context_t finalContext = { 0, 0, 1, 1, -1, 0, 1 };
	// The think-time lateral plan was safe; the final active phase adds forward
	// pressure and flips side. A live trace of that new command can veto it.
	newbotai_saber_command_t command = NewBotAI_FinalizeSaberCommand( { 0, 1, 0, 1 }, finalContext );
	BOOST_CHECK_EQUAL( command.forward, 1 );
	BOOST_CHECK_EQUAL( command.right, -1 );
	NewBotAI_SaberApplyMovementSafety( &command, 0 );
	BOOST_CHECK_EQUAL( command.forward, 0 );
	BOOST_CHECK_EQUAL( command.right, 0 );
	BOOST_CHECK_EQUAL( command.attack, 0 );
	BOOST_CHECK_EQUAL( command.jump, 0 );
	// No fallback attack may be selected from the now-stationary input.
	const int attack = 16, movement = 1 | 2 | 4 | 8, force = 64;
	BOOST_CHECK_EQUAL( NewBotAI_SaberOwnedActionFlags( attack | movement | force,
		attack | movement, command.attack ? attack : 0 ), force );
	for ( int side : { -1, 1 } )
	{
		command = { -1, side, 1, 0 };
		NewBotAI_SaberApplyMovementSafety( &command, 1 );
		BOOST_CHECK_EQUAL( command.forward, -1 );
		BOOST_CHECK_EQUAL( command.right, side );
		BOOST_CHECK_EQUAL( command.jump, 1 );
		NewBotAI_SaberApplyMovementSafety( &command, 0 );
		BOOST_CHECK_EQUAL( command.forward, 0 );
		BOOST_CHECK_EQUAL( command.right, 0 );
		BOOST_CHECK_EQUAL( command.jump, 0 );
		BOOST_CHECK_EQUAL( command.attack, 0 );
	}
	// Deliberate vertical fallback survives only a safe final path, never a veto.
	command = { 1, 0, 0, 1 };
	NewBotAI_SaberApplyMovementSafety( &command, 1 );
	BOOST_CHECK_EQUAL( command.attack, 1 );
	NewBotAI_SaberApplyMovementSafety( &command, 0 );
	BOOST_CHECK_EQUAL( command.attack, 0 );
}

BOOST_AUTO_TEST_CASE( saber_airborne_footwork_and_bounded_escape_have_deliberate_reentry )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	const newbotai_saber_command_t airborne = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_ATTACK, NEWBOTAI_SABER_HORIZONTAL, 0, -1, 0, 1, 1, 0 );
	BOOST_CHECK_EQUAL( airborne.attack, 0 );
	BOOST_CHECK_EQUAL( airborne.forward, -1 );
	BOOST_CHECK_EQUAL( airborne.right, -1 );
	const int exitUntil = 1000 + NEWBOTAI_SABER_EXIT_MS;
	const int reentryUntil = exitUntil + NEWBOTAI_SABER_REENTRY_MS;
	BOOST_CHECK_EQUAL( NewBotAI_SaberEscapePhase( 1000, exitUntil, reentryUntil, 0, 0 ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberEscapePhase( exitUntil, exitUntil, reentryUntil, 0, 0 ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberEscapePhase( reentryUntil, exitUntil, reentryUntil, 0, 0 ), 0 );
	const int airExitUntil = 1000 + NEWBOTAI_SABER_AIR_EXIT_MAX_MS;
	BOOST_CHECK_EQUAL( NewBotAI_SaberEscapePhase( exitUntil + 100, exitUntil, reentryUntil, 1, airExitUntil ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberEscapePhase( airExitUntil, exitUntil, airExitUntil + 650, 1, airExitUntil ), 1 );
	const newbotai_saber_command_t airborneExit = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_RESET, NEWBOTAI_SABER_BURST, 2, 1, 0, 1, 1,
		NewBotAI_SaberEscapePhase( exitUntil + 100, exitUntil, reentryUntil, 1, airExitUntil ) );
	BOOST_CHECK_EQUAL( airborneExit.forward, -1 );
	BOOST_CHECK_EQUAL( airborneExit.right, 1 );
	BOOST_CHECK_EQUAL( airborneExit.attack, 0 );
	context.enemyDistance = 220.0f;
	BOOST_CHECK_EQUAL( NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_RESET,
		NEWBOTAI_SABER_BURST, 2, 1, 0, 1, 1, -1 ).forward, -1 );
	context.enemyDistance = 80.0f;
	const newbotai_saber_command_t retreat = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_RESET, NEWBOTAI_SABER_BURST, 2, 1, 0, 1, 1, -1 );
	BOOST_CHECK_EQUAL( retreat.forward, -1 );
	BOOST_CHECK_EQUAL( retreat.right, 1 );
	BOOST_CHECK_EQUAL( retreat.attack, 0 );
	context.ourTotalHealth = 25; // Re-entry does not wait for healing.
	context.enemyDistance = 140.0f;
	const newbotai_saber_command_t reentry = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_RESET, NEWBOTAI_SABER_BURST, 0, 1, 1, 1, 1, 1 );
	BOOST_CHECK_EQUAL( reentry.forward, 1 );
	BOOST_CHECK_EQUAL( reentry.attack, 0 );
	context.enemyDistance = 80.0f;
	BOOST_CHECK_EQUAL( NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_RESET,
		NEWBOTAI_SABER_BASIC, 0, 1, 1, 1, 1, 1 ).attack, 1 );
	const newbotai_saber_command_t airborneReentry = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_RESET, NEWBOTAI_SABER_BASIC, 0, 1, 0, 1, 1, 1 );
	BOOST_CHECK_EQUAL( airborneReentry.forward, 1 );
	BOOST_CHECK_EQUAL( airborneReentry.attack, 0 );
	context.recentlyHurt = 1;
	// Saber-only: low health does not make re-entry unsafe.
	BOOST_CHECK( NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_RESET,
		NEWBOTAI_SABER_BASIC, 0, 1, 1, 1, 1, 1 ).forward != -1 );
	context.saberOnlyDuel = 0;
	context.saberCombat = 1;
	const newbotai_saber_command_t unsafeReentry = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_RESET, NEWBOTAI_SABER_BASIC, 0, 1, 1, 1, 1, 1 );
	BOOST_CHECK_EQUAL( unsafeReentry.forward, -1 );
	BOOST_CHECK_EQUAL( unsafeReentry.attack, 0 );
	context.saberOnlyDuel = 1;
	context.saberCombat = 0;
	BOOST_CHECK( NewBotAI_SaberCanEscapeJump( 1, 1, 1, 1, 1, 1 ) );
	for ( int guard = 0; guard < 6; guard++ )
	{
		int ready[6] = { 1, 1, 1, 1, 1, 1 };
		ready[guard] = 0;
		BOOST_CHECK( !NewBotAI_SaberCanEscapeJump( ready[0], ready[1], ready[2],
			ready[3], ready[4], ready[5] ) );
	}
}

BOOST_AUTO_TEST_CASE( saber_grades_do_not_freeze_approach_or_override_necessary_escape )
{
	newbotai_saber_tactic_context_t context = MakeSaberDuelContext( 140.0f );
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_STEP_IN,
		NEWBOTAI_SABER_GRADE_MEDIOCRE ), NEWBOTAI_SABER_TACTIC_STEP_IN );
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_ADVANCE,
		NEWBOTAI_SABER_GRADE_BAD ), NEWBOTAI_SABER_TACTIC_STEP_IN );
	context.enemyDistance = 80.0f;
	context.selfBlocked = 1;
	context.skill = 2;
	context.mistakeBias = 100;
	context.mistakeRoll = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_RESET );
	BOOST_CHECK_EQUAL( NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_ATTACK,
		NEWBOTAI_SABER_BASIC, 0, 1, 1, 1, 0, 0 ).attack, 0 );
}

BOOST_AUTO_TEST_CASE( general_saber_combat_shares_policy_and_respects_counter_reaction )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	context.saberOnlyDuel = 0;
	context.saberCombat = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_ATTACK );
	context.recentlyHurt = 1;
	context.enemyRecovering = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_REPOSITION );
	context.counterReady = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_COUNTER );
	context.enemyAttacking = 1;
	context.enemyRecovering = 0;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_REPOSITION );
	context.chainLength = 2;
	context.landedHit = 1;
	BOOST_CHECK_EQUAL( NewBotAI_SelectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_RESET );
}

BOOST_AUTO_TEST_CASE( saber_throw_anticipation_excludes_impossible_duel_throws_and_basic_starts )
{
	BOOST_CHECK( NewBotAI_ShouldAnticipateSaberThrow( 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_ShouldAnticipateSaberThrow( 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_ShouldAnticipateSaberThrow( 1, 0, 1 ) );
	BOOST_CHECK( !NewBotAI_ShouldAnticipateSaberThrow( 0, 0, 1 ) );
	// In-flight sabers bypass anticipation and still use the actual trajectory threat test.
	BOOST_CHECK( !NewBotAI_ShouldAnticipateSaberThrow( 1, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_ShouldAnticipateSaberThrow( 0, 1, 0 ) );
}

BOOST_AUTO_TEST_CASE( saber_primary_legality_accepts_partial_staff_dual_holster )
{
	BOOST_CHECK( NewBotAI_SaberPrimaryBladeAvailable( 0 ) );
	BOOST_CHECK( NewBotAI_SaberPrimaryBladeAvailable( 1 ) );
	BOOST_CHECK( !NewBotAI_SaberPrimaryBladeAvailable( 2 ) );
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	const newbotai_saber_command_t partial = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_ATTACK, NEWBOTAI_SABER_BASIC, 0, 1, 1, 1,
		NewBotAI_SaberPrimaryBladeAvailable( 1 ), 0 );
	const newbotai_saber_command_t full = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_ATTACK, NEWBOTAI_SABER_BASIC, 0, 1, 1, 1,
		NewBotAI_SaberPrimaryBladeAvailable( 2 ), 0 );
	BOOST_CHECK_EQUAL( partial.attack, 1 );
	BOOST_CHECK_EQUAL( full.attack, 0 );
}

BOOST_AUTO_TEST_CASE( fan_dwell_links_immediately_at_high_skill )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetFanDwellMs( 250, 7.0f, 0.0f ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_GetFanDwellMs( 250, 10.0f, 50.0f ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_GetFanDwellMs( 250, 1.0f, 0.0f ), 250 );
	BOOST_CHECK( NewBotAI_GetFanDwellMs( 250, 4.0f, 0.0f ) < 250 );
	BOOST_CHECK( NewBotAI_GetFanDwellMs( 250, 4.0f, 100.0f ) < NewBotAI_GetFanDwellMs( 250, 4.0f, 0.0f ) );
}

BOOST_AUTO_TEST_CASE( fan_sweep_tracks_human_arc_and_crosses_target_mid_swing )
{
	const float highArc = NewBotAI_GetFanSweepHalfArc( 7.0f, 100.0f, 60.0f );
	const float lowArc = NewBotAI_GetFanSweepHalfArc( 2.0f, 0.0f, 60.0f );

	BOOST_CHECK( highArc >= 55.0f && highArc <= NEWBOTAI_FAN_SWEEP_MAX_HALF_ARC );
	BOOST_CHECK( lowArc < highArc );
	BOOST_CHECK( NewBotAI_GetFanSweepHalfArc( 7.0f, 100.0f, 200.0f ) < highArc );
	BOOST_CHECK( NewBotAI_GetFanSweepHalfArc( 10.0f, 100.0f, 0.0f ) <= NEWBOTAI_FAN_SWEEP_MAX_HALF_ARC );

	// L2R (+1) starts on the left (+yaw), crosses the target at 150ms and ends on the right.
	BOOST_CHECK_CLOSE( NewBotAI_GetFanSweepOffset( 60.0f, 1, 0, 300 ), 60.0f, 0.01f );
	BOOST_CHECK_SMALL( NewBotAI_GetFanSweepOffset( 60.0f, 1, 150, 300 ), 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_GetFanSweepOffset( 60.0f, 1, 300, 300 ), -60.0f, 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_GetFanSweepOffset( 60.0f, -1, 0, 300 ), -60.0f, 0.01f );
	BOOST_CHECK_SMALL( NewBotAI_GetFanSweepOffset( 60.0f, 0, 0, 300 ), 0.01f );
}

BOOST_AUTO_TEST_CASE( fan_chain_runs_past_three_seconds_only_while_hitting )
{
	BOOST_CHECK( NewBotAI_FanChainMayContinue( 2500, -1 ) );
	BOOST_CHECK( !NewBotAI_FanChainMayContinue( 3500, -1 ) );
	BOOST_CHECK( !NewBotAI_FanChainMayContinue( 3500, 900 ) );
	BOOST_CHECK( NewBotAI_FanChainMayContinue( 3500, 300 ) );
	BOOST_CHECK( !NewBotAI_FanChainMayContinue( 6500, 100 ) );
}

BOOST_AUTO_TEST_CASE( saber_planner_sweep_scales_from_conservative_envelope )
{
	const float amp = NewBotAI_GetSaberSweepAmplitude( 8.0f, 50.0f );

	BOOST_CHECK( amp > NEWBOTAI_SABER_SWEEP_DEGREES );
	// Human envelope: ~60-70 degrees swept per swing at 200-450 deg/s.
	BOOST_CHECK( 2.0f * NewBotAI_GetSaberSweepAmplitude( 10.0f, 100.0f ) <= 70.0f );
	BOOST_CHECK( 2.0f * NewBotAI_GetSaberSweepAmplitude( 7.0f, 100.0f ) >= 60.0f );
	BOOST_CHECK( NewBotAI_GetSaberSweepAmplitude( 2.0f, 0.0f ) < amp );
	BOOST_CHECK( NewBotAI_GetSaberSweepRate( amp ) >= NEWBOTAI_SABER_SWEEP_MIN_RATE );
	BOOST_CHECK( NewBotAI_GetSaberSweepRate( amp ) <= NEWBOTAI_SABER_SWEEP_MAX_RATE );
	BOOST_CHECK_CLOSE( NewBotAI_GetSaberSweepRateScaled( 1.0f, 0.0f ), NEWBOTAI_SABER_SWEEP_MIN_RATE, 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_GetSaberSweepRateScaled( 10.0f, 100.0f ), NEWBOTAI_SABER_SWEEP_MAX_RATE, 0.01f );
	// Each swing starts ~20 degrees off the target on its starting side...
	BOOST_CHECK_CLOSE( NewBotAI_SaberYawOffsetScaled( NEWBOTAI_SABER_YAW_PREPARE, 0.0f, 1, 1, 1, amp ),
		NEWBOTAI_SABER_SWING_START_OFFSET, 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberYawOffsetScaled( NEWBOTAI_SABER_YAW_PREPARE, 0.0f, 0, -1, 1, amp ),
		-NEWBOTAI_SABER_SWING_START_OFFSET, 0.01f );
	// ...and sweeps the full 2*amp arc across the target.
	BOOST_CHECK_CLOSE( NewBotAI_SaberYawOffsetScaled( NEWBOTAI_SABER_YAW_ACTIVE, 0.8f, 1, 1, 1, amp ),
		NEWBOTAI_SABER_SWING_START_OFFSET - 2.0f * amp, 0.01f );
	BOOST_CHECK_SMALL( NewBotAI_SaberYawOffsetScaled( NEWBOTAI_SABER_YAW_PREPARE, 0.0f, 1, 1, 0, amp ), 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberStepYawOffsetScaled( 0.0f, 100.0f, 1000, amp, 1000.0f ), 2.0f * amp, 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberStepYawOffsetScaled( 0.0f, 50.0f, 10, amp, 1000.0f ), 10.0f, 0.01f );
}

BOOST_AUTO_TEST_CASE( swing_footing_uses_predicted_peak_range )
{
	// 90u away closing at 300u/s -> 45u at the swing peak.
	const float predicted = NewBotAI_PredictRange2D( 90.0f, 0.0f, -300.0f, 0.0f, NEWBOTAI_SWING_PEAK_LEAD_MS );

	BOOST_CHECK_CLOSE( predicted, 45.0f, 0.01f );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingFooting( 90.0f, predicted, 300.0f, 0, 0 ), NEWBOTAI_SWING_FOOTING_START );
	// 70-100u only starts while closing faster than ~150u/s; otherwise keep stepping in.
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingFooting( 90.0f, 90.0f, 0.0f, 0, 0 ), NEWBOTAI_SWING_FOOTING_STEP_IN );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingFooting( 110.0f, 90.0f, 200.0f, 0, 0 ), NEWBOTAI_SWING_FOOTING_START );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingFooting( 68.0f, 68.0f, 0.0f, 0, 0 ), NEWBOTAI_SWING_FOOTING_START );
	// Beyond ~130u: bait/step in even when the fast close predicts reach.
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingFooting( 140.0f, 60.0f, 500.0f, 0, 0 ), NEWBOTAI_SWING_FOOTING_STEP_IN );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingFooting( 90.0f, 90.0f, -120.0f, 0, 0 ), NEWBOTAI_SWING_FOOTING_STEP_IN );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingFooting( 120.0f, 120.0f, 0.0f, 0, 0 ), NEWBOTAI_SWING_FOOTING_STEP_IN );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingFooting( 66.0f, 66.0f, 0.0f, 0, 1 ), NEWBOTAI_SWING_FOOTING_START );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingFooting( 80.0f, 80.0f, 0.0f, 1, 0 ), NEWBOTAI_SWING_FOOTING_START );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingFooting( 110.0f, 50.0f, -120.0f, 0, 0 ), NEWBOTAI_SWING_FOOTING_HOLD );
}

BOOST_AUTO_TEST_CASE( saber_planner_fresh_swing_follows_start_window )
{
	newbotai_saber_tactic_context_t context = MakeSaberDuelContext( 90.0f );

	// Unknown closing speed keeps the old range-only behaviour.
	BOOST_CHECK( NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_STEP_IN ) );
	context.closingKnown = 1;
	context.currentDistance = 105.0f;
	context.closingSpeed = 40.0f;
	BOOST_CHECK( !NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_STEP_IN ) );
	BOOST_CHECK( !NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_ATTACK ) );
	// Chains and counters are not fresh starts.
	BOOST_CHECK( NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_CHAIN ) );
	BOOST_CHECK( NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_COUNTER ) );
	context.closingSpeed = 200.0f;
	BOOST_CHECK( NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_STEP_IN ) );
	context.currentDistance = 140.0f;
	BOOST_CHECK( !NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_STEP_IN ) );
	context.currentDistance = 80.0f;
	context.enemyDistance = 60.0f;
	context.closingSpeed = 0.0f;
	BOOST_CHECK( NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_ATTACK ) );
}

BOOST_AUTO_TEST_CASE( fan_stances_alternate_horizontals_and_keep_t2b_for_finisher )
{
	for ( int family : { NEWBOTAI_SABER_BASIC, NEWBOTAI_SABER_DIAGONAL_VERTICAL, NEWBOTAI_SABER_HORIZONTAL } )
		for ( int stage = 0; stage < 6; stage++ )
		{
			int forward, right;
			NewBotAI_SaberSelectionInputs( (newbotai_saber_family_t)family, stage, -1, &forward, &right );
			NewBotAI_SaberFanStanceInputs( 1, (newbotai_saber_family_t)family, stage, -1, &forward, &right );
			// Never a T2B (forward only) outside the finisher.
			BOOST_CHECK( !(forward > 0 && right == 0) );
		}
	int forward = 0, right = -1;
	NewBotAI_SaberFanStanceInputs( 1, NEWBOTAI_SABER_FINISH, 0, -1, &forward, &right );
	BOOST_CHECK_EQUAL( forward, 0 );
	BOOST_CHECK_EQUAL( right, -1 );
	NewBotAI_SaberFanStanceInputs( 1, NEWBOTAI_SABER_FINISH, NEWBOTAI_SABER_FAN_FINISH_STAGE, -1, &forward, &right );
	BOOST_CHECK_EQUAL( forward, 1 );
	BOOST_CHECK_EQUAL( right, 0 );
	// Other stances are unchanged.
	forward = 1; right = 0;
	NewBotAI_SaberFanStanceInputs( 0, NEWBOTAI_SABER_BASIC, 1, -1, &forward, &right );
	BOOST_CHECK_EQUAL( forward, 1 );
	BOOST_CHECK_EQUAL( right, 0 );
	// jundon: R2L opens ~54%, L2R->R2L links ~2/3 as often as R2L->L2R.
	BOOST_CHECK_EQUAL( NewBotAI_FanStartDirection( 54 ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_FanStartDirection( 55 ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_FanLinkChance( -1 ), 100 );
	BOOST_CHECK_EQUAL( NewBotAI_FanLinkChance( 1 ), 66 );
}

BOOST_AUTO_TEST_CASE( swing_end_sidestep_and_enemy_swing_reactions )
{
	// Unproductive, unchained swing return: sidestep back.
	BOOST_CHECK( NewBotAI_ShouldSidestepAfterSwing( 1, 0, -1, 0 ) );
	BOOST_CHECK( NewBotAI_ShouldSidestepAfterSwing( 1, 0, 900, 0 ) );
	// Landing hits, chaining, escaping or not in a return: keep the current footwork.
	BOOST_CHECK( !NewBotAI_ShouldSidestepAfterSwing( 1, 0, 300, 0 ) );
	BOOST_CHECK( !NewBotAI_ShouldSidestepAfterSwing( 1, 1, -1, 0 ) );
	BOOST_CHECK( !NewBotAI_ShouldSidestepAfterSwing( 1, 0, -1, 1 ) );
	BOOST_CHECK( !NewBotAI_ShouldSidestepAfterSwing( 0, 0, -1, 0 ) );

	int advances = 0;
	for ( int roll = 1; roll <= 100; roll++ )
		advances += NewBotAI_EnemySwingAdvances( roll );
	BOOST_CHECK_EQUAL( advances, NEWBOTAI_ENEMY_SWING_ADVANCE_PERCENT );

	BOOST_CHECK( !NewBotAI_CounterSwingReady( 50, 80.0f, 0 ) );
	BOOST_CHECK( NewBotAI_CounterSwingReady( 100, 80.0f, 0 ) );
	BOOST_CHECK( NewBotAI_CounterSwingReady( 300, 90.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_CounterSwingReady( 400, 80.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_CounterSwingReady( 120, 95.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_CounterSwingReady( 120, 80.0f, 1 ) );
}

BOOST_AUTO_TEST_CASE( swing_dodge_prefers_lateral_or_jump_over_backpedal )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingDodgeChoice( 200.0f, 1, 1, 0, 50, 50 ), NEWBOTAI_SWING_DODGE_NONE );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingDodgeChoice( 100.0f, 1, 1, 0, 50, 50 ), NEWBOTAI_SWING_DODGE_LATERAL );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingDodgeChoice( 100.0f, 1, 1, 0, 50, 10 ), NEWBOTAI_SWING_DODGE_JUMP );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingDodgeChoice( 100.0f, 0, 1, 0, 50, 10 ), NEWBOTAI_SWING_DODGE_LATERAL );
	BOOST_CHECK_EQUAL( NewBotAI_GetSwingDodgeChoice( 100.0f, 1, 1, 30, 20, 50 ), NEWBOTAI_SWING_DODGE_BACKPEDAL );
	BOOST_CHECK( NewBotAI_AllowAirborneSwingStart( 1, 0, 50 ) );
	BOOST_CHECK( !NewBotAI_AllowAirborneSwingStart( 0, 0, 1 ) );
	BOOST_CHECK( NewBotAI_AllowAirborneSwingStart( 0, 30, 10 ) );
}

BOOST_AUTO_TEST_CASE( combo_gaps_match_jundon_at_high_skill )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetComboGapMs( NEWBOTAI_COMBO_PULL_KICK, 7.0f, 90, 20 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_GetComboGapMs( NEWBOTAI_COMBO_THROW_PULL, 8.0f, 0, 0 ), 66 );
	BOOST_CHECK_EQUAL( NewBotAI_GetComboGapMs( NEWBOTAI_COMBO_GRIP_THROW, 10.0f, 0, 0 ), 100 );
	BOOST_CHECK_EQUAL( NewBotAI_GetComboGapMs( NEWBOTAI_COMBO_DRAIN_FOLLOWUP, 7.0f, 0, 0 ), 66 );
	BOOST_CHECK_EQUAL( NewBotAI_GetComboGapMs( NEWBOTAI_COMBO_PULL_KICK, 6.0f, 0, 0 ), 100 );
	BOOST_CHECK_EQUAL( NewBotAI_GetComboGapMs( NEWBOTAI_COMBO_PULL_KICK, 1.0f, 0, 0 ), 250 );
	BOOST_CHECK( NewBotAI_GetComboGapMs( NEWBOTAI_COMBO_PULL_KICK, 3.0f, 90, 20 ) >
		NewBotAI_GetComboGapMs( NEWBOTAI_COMBO_PULL_KICK, 3.0f, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( reaction_bonuses_follow_observed_counters )
{
	BOOST_CHECK( NewBotAI_GetReactionBonus( BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_PULL ) >
		NewBotAI_GetReactionBonus( BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_THROW ) );
	BOOST_CHECK( NewBotAI_GetReactionBonus( BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_PUSH ) < 0 );
	BOOST_CHECK( NewBotAI_GetReactionBonus( BOTLEARN_TOK_GRIP, BOTLEARN_TOK_PUSH ) < 0 );
	BOOST_CHECK( NewBotAI_GetReactionBonus( BOTLEARN_TOK_THROW, BOTLEARN_TOK_THROW ) > 0 );
	BOOST_CHECK( NewBotAI_GetReactionBonus( BOTLEARN_TOK_THROW, BOTLEARN_TOK_JUMP ) < 0 );
	// Latest dueltracks: humans' drain after a pull is mildly positive, so no penalty.
	BOOST_CHECK_EQUAL( NewBotAI_GetReactionBonus( BOTLEARN_TOK_PULL, BOTLEARN_TOK_DRAIN ), 0 );
	BOOST_CHECK( NewBotAI_GetReactionBonus( BOTLEARN_TOK_THROW, BOTLEARN_TOK_GRIP ) < 0 );
	BOOST_CHECK( NewBotAI_GetReactionBonus( BOTLEARN_TOK_DRAIN, BOTLEARN_TOK_GRIP ) < 0 );
	BOOST_CHECK( NewBotAI_GetReactionBonus( BOTLEARN_TOK_PULL, BOTLEARN_TOK_GRIP ) < 0 );
	BOOST_CHECK( NewBotAI_GetReactionBonus( BOTLEARN_TOK_PUSH, BOTLEARN_TOK_PUSH ) < 0 );
	BOOST_CHECK( NewBotAI_GetReactionBonus( BOTLEARN_TOK_THROW, BOTLEARN_TOK_PULL ) > 0 );
	BOOST_CHECK( NewBotAI_GetReactionBonus( BOTLEARN_TOK_PUSH, BOTLEARN_TOK_DRAIN ) > 0 );
	BOOST_CHECK_EQUAL( NewBotAI_GetReactionBonus( BOTLEARN_TOK_IDLE, BOTLEARN_TOK_PULL ), 0 );
	BOOST_CHECK( NewBotAI_GetForceEconomyBonus( BOTLEARN_TOK_PULL, 65 ) > 0 );
	BOOST_CHECK( NewBotAI_GetForceEconomyBonus( BOTLEARN_TOK_DRAIN, 18 ) > 0 );
	BOOST_CHECK( NewBotAI_GetForceEconomyBonus( BOTLEARN_TOK_DRAIN, 80 ) < 0 );
}

BOOST_AUTO_TEST_CASE( saber_throw_situation_matches_human_hit_rates )
{
	BOOST_CHECK( NewBotAI_GetSaberThrowSituationBonus( 40, 200.0f, 0, 0, 0, 1 ) > 0 );
	BOOST_CHECK( NewBotAI_GetSaberThrowSituationBonus( 90, 200.0f, 1, 0, 0, 0 ) < 0 );
	BOOST_CHECK( NewBotAI_GetSaberThrowSituationBonus( 60, 200.0f, 1, 1, 0, 0 ) >= 0 );
	BOOST_CHECK( NewBotAI_GetSaberThrowSituationBonus( 60, 300.0f, 0, 0, 1, 0 ) < 0 );
	BOOST_CHECK( NewBotAI_GetSaberThrowSituationBonus( 90, 200.0f, 0, 0, 0, 0 ) <
		NewBotAI_GetSaberThrowSituationBonus( 40, 200.0f, 0, 0, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( saber_range_buffer_holds_reach_decision )
{
	const float threshold = NEWBOTAI_SABER_STEP_IN_SWING_RANGE;
	const float band = NEWBOTAI_SABER_RANGE_HYSTERESIS;

	// Outside: the range is used as is.
	BOOST_CHECK_CLOSE( NewBotAI_SaberRangeWithHysteresis( threshold + 5.0f, threshold, band, 0 ),
		threshold + 5.0f, 0.001f );
	// Already inside: small drifts past the threshold stay inside.
	BOOST_CHECK_CLOSE( NewBotAI_SaberRangeWithHysteresis( threshold + 5.0f, threshold, band, 1 ),
		threshold, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberRangeWithHysteresis( threshold + band + 1.0f, threshold, band, 1 ),
		threshold + band + 1.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberRangeWithHysteresis( 60.0f, threshold, band, 1 ), 60.0f, 0.001f );
	BOOST_CHECK( NewBotAI_SaberTacticAllowsSwingStart( NEWBOTAI_SABER_TACTIC_STEP_IN,
		NewBotAI_SaberRangeWithHysteresis( threshold + 8.0f, threshold, band, 1 ) ) );
}

BOOST_AUTO_TEST_CASE( saber_grade_is_held_through_the_swing )
{
	BOOST_CHECK( NewBotAI_SaberGradeShouldReroll( 1000, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberGradeShouldReroll( 1300, 1000, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberGradeShouldReroll( 1550, 1000, 1 ) );
	BOOST_CHECK( NewBotAI_SaberGradeShouldReroll( 1550, 1000, 0 ) );
	BOOST_CHECK( NewBotAI_SaberGradeShouldReroll( 1000 + NEWBOTAI_SABER_GRADE_HOLD_MAX_MS, 1000, 1 ) );
}

BOOST_AUTO_TEST_CASE( saber_attacks_commit_forward_and_handover_keeps_intent )
{
	BOOST_CHECK_EQUAL( NewBotAI_SaberAttackForward( NEWBOTAI_SABER_TACTIC_ATTACK, 70.0f ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAttackForward( NEWBOTAI_SABER_TACTIC_ATTACK, 40.0f ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAttackForward( NEWBOTAI_SABER_TACTIC_STAND_SWING, 70.0f ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAttackForward( NEWBOTAI_SABER_TACTIC_STAND_SWING, 50.0f ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAttackForward( NEWBOTAI_SABER_TACTIC_BACK_SWING, 70.0f ), -1 );
	newbotai_saber_tactic_context_t context = MakeSaberDuelContext( 95.0f );
	const newbotai_saber_command_t stepIn = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_STEP_IN, NEWBOTAI_SABER_HORIZONTAL, 1, 1, 1, 0, 1, 0 );
	BOOST_CHECK_EQUAL( stepIn.attack, 1 );
	BOOST_CHECK_EQUAL( stepIn.forward, 1 );

	BOOST_CHECK_EQUAL( NewBotAI_SaberHandoverForward( 1, -1, 100, 0 ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberHandoverForward( 1, 0, 100, 0 ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberHandoverForward( 1, -1, 100, 1 ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberHandoverForward( 1, -1, NEWBOTAI_SABER_HANDOVER_MS + 1, 0 ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberHandoverForward( -1, 1, 100, 0 ), 1 );

	BOOST_CHECK_EQUAL( NewBotAI_SaberSwingStartForward( 8, 1, -1, 0 ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberSwingStartForward( 8, 1, -1, 1 ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberSwingStartForward( 8, 0, -1, 0 ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberSwingStartForward( 4, 1, -1, 0 ), -1 );
}

BOOST_AUTO_TEST_CASE( saber_advance_through_swing_phases )
{
	// Walk in through windup / apex / cooldown when out of reach.
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_WINDUP, 90.0f, 0, 0, 300, 0, 0, 0 ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_APEX, 80.0f, -1, 0, 200, 0, 0, 0 ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_COOLDOWN, 75.0f, 0, 0, 200, 0, 0, 0 ), 1 );
	// Already on top of the target: keep the planned input.
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_APEX, 44.0f, 0, 0, 200, 0, 0, 0 ), 1 );
	// Hand the stick back before the chained swing direction is read.
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_COOLDOWN, 90.0f, 0, 1, NEWBOTAI_SABER_ADVANCE_RELINK_MS, 0, 0, 0 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_COOLDOWN, 90.0f, 0, 1, NEWBOTAI_SABER_ADVANCE_RELINK_MS + 1, 0, 0, 0 ), 1 );
	// Swing-start frame and deliberate escapes are never overridden.
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_IDLE, 120.0f, 0, 0, 0, 1, 0, 0 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_WINDUP, 120.0f, -1, 0, 300, 0, 0, 1 ), -1 );
	// Between swings: close to swing range, but keep a dodge back from an incoming swing.
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_IDLE, 150.0f, 0, 0, 0, 0, 0, 0 ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_IDLE, 150.0f, -1, 0, 0, 0, 1, 0 ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_IDLE, 60.0f, 0, 0, 0, 0, 0, 0 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberAdvanceForward( NEWBOTAI_SABER_PHASE_IDLE, NEWBOTAI_SABER_ADVANCE_MAX_RANGE + 1.0f, 0, 0, 0, 0, 0, 0 ), 0 );
}

BOOST_AUTO_TEST_CASE( fan_chain_drives_on_while_landing_hits )
{
	BOOST_CHECK_EQUAL( NewBotAI_GetFanLinkDwellMs( 200, 300 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_GetFanLinkDwellMs( 200, NEWBOTAI_FAN_CHAIN_HIT_WINDOW_MS + 1 ), 200 );
	BOOST_CHECK_EQUAL( NewBotAI_GetFanLinkDwellMs( 200, -1 ), 200 );
	BOOST_CHECK( NewBotAI_FanChainIsLanding( 0 ) );
	BOOST_CHECK( !NewBotAI_FanChainIsLanding( -1 ) );
}

BOOST_AUTO_TEST_CASE( approach_aim_is_held_off_centre )
{
	BOOST_CHECK_CLOSE( NewBotAI_GetApproachAimOffset( 1.0f, 150.0f, 1 ), NEWBOTAI_APPROACH_AIM_MIN_OFFSET, 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_GetApproachAimOffset( 10.0f, 150.0f, -1 ), -NEWBOTAI_APPROACH_AIM_MAX_OFFSET, 0.01f );
	BOOST_CHECK_SMALL( NewBotAI_GetApproachAimOffset( 10.0f, 40.0f, 1 ), 0.01f );
	BOOST_CHECK_SMALL( NewBotAI_GetApproachAimOffset( 10.0f, 600.0f, 1 ), 0.01f );
	BOOST_CHECK_SMALL( NewBotAI_GetDuelApproachAimOffset( 0, 10.0f, 150.0f, 1 ), 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_GetDuelApproachAimOffset( 1, 10.0f, 150.0f, 1 ),
		NEWBOTAI_APPROACH_AIM_MAX_OFFSET, 0.01f );
}

BOOST_AUTO_TEST_CASE( saber_throw_is_held_through_first_pass )
{
	// Always held for the minimum hold.
	BOOST_CHECK( NewBotAI_SaberThrowHoldProtected( 300, 1, 0 ) );
	// Held past the minimum while still flying toward the target...
	BOOST_CHECK( NewBotAI_SaberThrowHoldProtected( 900, 0, 1 ) );
	// ...but not once it passed, not when heading elsewhere, and never past the cap.
	BOOST_CHECK( !NewBotAI_SaberThrowHoldProtected( 900, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowHoldProtected( 900, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowHoldProtected( NEWBOTAI_THROW_MAX_PASS_HOLD_MS, 0, 1 ) );
	// Early-release rules wait for the pass; drain-lock and lethal danger do not.
	BOOST_CHECK( !NewBotAI_SaberThrowMayRelease( 400, 0, 1, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowMayRelease( 400, 0, 1, 1, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowMayRelease( 400, 0, 1, 0, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowMayRelease( 800, 1, 0, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_trails_then_switches_side_after_pass )
{
	const float farTrail = NewBotAI_GetSaberThrowAimOffset( 1, 0, 500.0f );
	const float nearTrail = NewBotAI_GetSaberThrowAimOffset( 1, 0, 0.0f );

	// Trails behind the target's motion by 5-10 degrees...
	BOOST_CHECK_CLOSE( farTrail, -NEWBOTAI_THROW_TRAIL_MIN_DEG, 0.01f );
	BOOST_CHECK_CLOSE( nearTrail, -NEWBOTAI_THROW_TRAIL_MAX_DEG, 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_GetSaberThrowAimOffset( -1, 0, 500.0f ), NEWBOTAI_THROW_TRAIL_MIN_DEG, 0.01f );
	// ...then switches ~9 degrees to the other side once the saber passed.
	BOOST_CHECK_CLOSE( NewBotAI_GetSaberThrowAimOffset( 1, 1, 200.0f ), NEWBOTAI_THROW_PASS_SWITCH_DEG, 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_GetSaberThrowAimOffset( -1, 1, 200.0f ), -NEWBOTAI_THROW_PASS_SWITCH_DEG, 0.01f );
	BOOST_CHECK_SMALL( NewBotAI_GetSaberThrowAimOffset( 0, 1, 200.0f ), 0.01f );
}

BOOST_AUTO_TEST_CASE( learning_score_is_net_damage_first_relative_to_source )
{
	// Humans win ~80% of tracked duels: a human row at that rate is neutral, not positive.
	BOOST_CHECK_SMALL( BotLearn_ScoreRelative( 50.0f, BotLearn_ExcessWins( 50.0f, 40.0f, 0.8f ), 0.0f ), 0.001f );
	BOOST_CHECK( BotLearn_ScoreRelative( 50.0f, BotLearn_ExcessWins( 50.0f, 40.0f, 0.8f ), 300.0f ) > 0.0f );
	// A bot row is down-weighted, so the same raw outcome moves the score less.
	const float w = BotLearn_SourceWeight( BOTLEARN_SOURCE_BOT );
	BOOST_CHECK( BotLearn_ScoreRelative( 20.0f * w, 0.0f, -200.0f * w ) >
		BotLearn_ScoreRelative( 20.0f, 0.0f, -200.0f ) );
}

BOOST_AUTO_TEST_CASE( high_skill_mistakes_are_small_and_vanish_at_ten )
{
	BOOST_CHECK( NewBotAI_GetSaberTacticMistakeChance( 7, 30 ) <= 3 );
	BOOST_CHECK( NewBotAI_GetSaberTacticMistakeChance( 7, 100 ) <= 10 );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberTacticMistakeChance( 10, 100 ), 0 );
	BOOST_CHECK( NewBotAI_GetSaberTacticMistakeChance( 5, 30 ) > NewBotAI_GetSaberTacticMistakeChance( 7, 30 ) );
}

BOOST_AUTO_TEST_CASE( broken_parry_reentry_waits_for_engine_and_enemy_followup )
{
	BOOST_CHECK( !NewBotAI_SaberDefenseReady( 1200, 1250, 1180, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberDefenseReady( 1250, 1250, 1180, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberDefenseReady( 1250, 1250, 1180, 0, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberDefenseReady( 1300, 1250, 1380, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberDefenseReady( 1380, 1250, 1380, 0, 0 ) );
	// Ordinary parry/bounce does not create a broken-parry recovery deadline.
	BOOST_CHECK( NewBotAI_SaberDefenseReady( 1000, 0, 0, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( saber_defense_categories_do_not_conflate_bounce_or_normal_recovery )
{
	BOOST_CHECK_EQUAL( NewBotAI_SaberDefenseCategory( 0, 0, 0 ), NEWBOTAI_SABER_DEFENSE_NONE );
	BOOST_CHECK_EQUAL( NewBotAI_SaberDefenseCategory( 0, 0, 1 ), NEWBOTAI_SABER_DEFENSE_PARRY );
	BOOST_CHECK_EQUAL( NewBotAI_SaberDefenseCategory( 0, 1, 1 ), NEWBOTAI_SABER_DEFENSE_BOUNCE );
	BOOST_CHECK_EQUAL( NewBotAI_SaberDefenseCategory( 1, 1, 1 ), NEWBOTAI_SABER_DEFENSE_BROKEN );
	BOOST_CHECK_EQUAL( NewBotAI_SaberDefenseState( 1, 1, 1, 1, 0 ), NEWBOTAI_SABER_DEFENSE_KNOCKDOWN );
	BOOST_CHECK_EQUAL( NewBotAI_SaberDefenseState( 1, 1, 1, 1, 1 ), NEWBOTAI_SABER_DEFENSE_LOST );
	BOOST_CHECK_EQUAL( NewBotAI_SaberDefenseState( 0, 0, 0, 0, 1 ), NEWBOTAI_SABER_DEFENSE_LOST );
	// A normal saber return is tracked separately; it is not a defensive block.
	BOOST_CHECK_EQUAL( NewBotAI_SaberDefenseCategory( 0, 0, 0 ), NEWBOTAI_SABER_DEFENSE_NONE );
}

BOOST_AUTO_TEST_CASE( broken_defense_followup_ends_after_leaving_reach_not_distant_swings )
{
	BOOST_CHECK( NewBotAI_SaberDefenseFollowupThreat( 1, 90.0f, 200.0f ) );
	BOOST_CHECK( NewBotAI_SaberDefenseFollowupThreat( 1, 240.0f, 100.0f ) );
	BOOST_CHECK( NewBotAI_SaberDefenseFollowupThreat( 1, 150.0f, 200.0f ) );
	BOOST_CHECK( !NewBotAI_SaberDefenseFollowupThreat( 1, 240.0f, 200.0f ) );
	BOOST_CHECK( !NewBotAI_SaberDefenseFollowupThreat( 0, 90.0f, 50.0f ) );
	int followupUntil = 1180;
	for (int now = 1000; now <= 1500; now += 50)
	{
		if (NewBotAI_SaberDefenseFollowupThreat( 1, 400.0f, 400.0f ))
			followupUntil = now + NEWBOTAI_SABER_FOLLOWUP_CLEAR_MS;
	}
	BOOST_CHECK( NewBotAI_SaberDefenseReady( 1500, 1250, followupUntil, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberDefenseReady( 1500, 1250, followupUntil, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberDefenseReady( 1500, 1250, followupUntil, 0, 100 ) );
}

BOOST_AUTO_TEST_CASE( saber_footing_world_direction_survives_final_aim_rotation )
{
	float x, y;
	NewBotAI_SaberWorldDirection( 0.0f, -1, 1, &x, &y );
	BOOST_CHECK_CLOSE( x, -sqrtf( 0.5f ), 0.001f );
	BOOST_CHECK_CLOSE( y, -sqrtf( 0.5f ), 0.001f );
	// With the view turned 90 degrees, the same world lane becomes back-left.
	float forward, right;
	NewBotAI_ProjectWorldMovement( x, y, 90.0f, &forward, &right );
	BOOST_CHECK_CLOSE( forward, -sqrtf( 0.5f ), 0.001f );
	BOOST_CHECK_CLOSE( right, -sqrtf( 0.5f ), 0.001f );
	float oppositeX, oppositeY;
	NewBotAI_SaberWorldDirection( 90.0f, -1, -1, &oppositeX, &oppositeY );
	BOOST_CHECK_CLOSE( oppositeX, x, 0.001f );
	BOOST_CHECK_CLOSE( oppositeY, y, 0.001f );
	// Projection retains analog proportions, not just the signs of movement keys.
	NewBotAI_ProjectWorldMovement( 1.0f, 0.0f, 20.0f, &forward, &right );
	BOOST_CHECK_CLOSE( forward, cosf( 20.0f * 0.017453292519943295f ), 0.001f );
	BOOST_CHECK_CLOSE( right, sinf( 20.0f * 0.017453292519943295f ), 0.001f );
	BOOST_CHECK_LT( right, forward * 0.5f );
	NewBotAI_SaberWorldDirection( 359.0f, 0, 0, &x, &y );
	BOOST_CHECK_SMALL( x, 0.001f );
	BOOST_CHECK_SMALL( y, 0.001f );
}

BOOST_AUTO_TEST_CASE( saber_throw_walk_steers_after_navigation_only_when_safe )
{
	BOOST_CHECK( NewBotAI_ThrowWalkSteering(1, 1, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_ThrowWalkSteering(0, 1, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_ThrowWalkSteering(1, 0, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_ThrowWalkSteering(1, 1, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_ThrowWalkSteering(1, 1, 0, 1, 0) );
	BOOST_CHECK( !NewBotAI_ThrowWalkSteering(1, 1, 0, 0, 1) );
}

BOOST_AUTO_TEST_CASE( saber_throw_preserves_mixed_waypoint_and_key_movement )
{
	float x, y, speed, forward, right;

	NewBotAI_ThrowMovementWorld(0.0f, -1.0f, 200.0f, 0.0f, 1, 0,
		&x, &y, &speed);
	BOOST_CHECK_CLOSE(x, 1.0f, 0.001f);
	BOOST_CHECK_CLOSE(y, -0.5f, 0.001f);
	BOOST_CHECK_CLOSE(speed, 400.0f, 0.001f);
	NewBotAI_ProjectWorldMovement(x, y, 180.0f, &forward, &right);
	BOOST_CHECK_CLOSE(forward, -1.0f, 0.001f);
	BOOST_CHECK_CLOSE(right, -0.5f, 0.001f);

	NewBotAI_ThrowMovementWorld(0.0f, 0.0f, 0.0f, 90.0f, -1, 0,
		&x, &y, &speed);
	BOOST_CHECK_SMALL(x, 0.0001f);
	BOOST_CHECK_CLOSE(y, -1.0f, 0.001f);
	BOOST_CHECK_CLOSE(speed, 400.0f, 0.001f);
}

BOOST_AUTO_TEST_CASE( poke_yaw_preserves_the_traced_world_footing )
{
	const float baseYaw = 350.0f;
	const float sweep = 25.0f, wiggle = 2.0f, scale = 1.0f;
	const float footingYaw = NewBotAI_SaberFootingYaw(baseYaw, sweep, wiggle, scale);
	int forward, right;
	float x, y;
	NewBotAI_SaberAimAlignedFooting(17.0f, 90.0f, 1, &forward, &right);
	NewBotAI_SaberWorldDirection(footingYaw, forward, right, &x, &y);
	for (int poke = -9; poke <= 9; poke += 9)
	{
		const float finalYaw = NewBotAI_SaberApplyYawOffset(baseYaw, sweep + wiggle + poke);
		const float radians = finalYaw * 0.017453292519943295f;
		float f, r;
		NewBotAI_ProjectWorldMovement(x, y, finalYaw, &f, &r);
		BOOST_CHECK_SMALL(cosf(radians) * f + sinf(radians) * r - x, 0.0001f);
		BOOST_CHECK_SMALL(sinf(radians) * f - cosf(radians) * r - y, 0.0001f);
	}
	BOOST_CHECK_CLOSE(NewBotAI_SaberFootingYaw(350.0f, 80.0f, 0.0f, 1.0f), 50.0f, 0.001f);
	BOOST_CHECK_CLOSE(NewBotAI_SaberFootingYaw(10.0f, -80.0f, 0.0f, 1.0f), 310.0f, 0.001f);
}

BOOST_AUTO_TEST_CASE( saber_footing_is_held_until_a_phase_or_safety_boundary )
{
	BOOST_CHECK( !NewBotAI_SaberFootingNeedsUpdate( 1, 1, 1, 10, 10, 2, 2 ) );
	BOOST_CHECK( NewBotAI_SaberFootingNeedsUpdate( 1, 1, 2, 10, 10, 2, 2 ) );
	BOOST_CHECK( NewBotAI_SaberFootingNeedsUpdate( 1, 1, 1, 10, 11, 2, 2 ) );
	BOOST_CHECK( NewBotAI_SaberFootingNeedsUpdate( 1, 1, 1, 10, 10, 2, 3 ) );
	BOOST_CHECK( NewBotAI_SaberFootingNeedsUpdate( 0, 1, 1, 10, 10, 2, 2 ) );
}

BOOST_AUTO_TEST_CASE( saber_learning_records_only_committed_accepted_attacks )
{
	BOOST_CHECK( NewBotAI_SaberCommittedLearningDecision( 1, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCommittedLearningDecision( 0, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCommittedLearningDecision( 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCommittedLearningDecision( 1, 1, 1 ) );
}

BOOST_AUTO_TEST_CASE( saber_poke_counteryaw_is_phase_aware_and_bounded )
{
	BOOST_CHECK_SMALL( NewBotAI_SaberPokeCounterYaw( NEWBOTAI_SABER_YAW_PREPARE, 0.475f, 1 ), 0.001f );
	BOOST_CHECK_SMALL( NewBotAI_SaberPokeCounterYaw( NEWBOTAI_SABER_YAW_RECOVER, 0.475f, 1 ), 0.001f );
	BOOST_CHECK_SMALL( NewBotAI_SaberPokeCounterYaw( NEWBOTAI_SABER_YAW_NEXT, 0.9f, 1 ), 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberPokeCounterYaw( NEWBOTAI_SABER_YAW_ACTIVE, 0.475f, 1 ), 6.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberPokeCounterYaw( NEWBOTAI_SABER_YAW_ACTIVE, 0.475f, -1 ), -6.0f, 0.001f );
	BOOST_CHECK_SMALL( NewBotAI_SaberPokeCounterYaw( NEWBOTAI_SABER_YAW_ACTIVE, 0.475f, 0 ), 0.001f );
	for (int direction : { -1, 1 })
	{
		BOOST_CHECK_LT(
			NewBotAI_SaberPokeCounterYaw( NEWBOTAI_SABER_YAW_ACTIVE, 0.7f, direction ) *
			NewBotAI_SaberYawOffset( NEWBOTAI_SABER_YAW_ACTIVE, 0.7f, direction, direction, 1 ), 0.0f );
	}
	BOOST_CHECK_SMALL( NewBotAI_SaberPokeCounterYaw( NEWBOTAI_SABER_YAW_ACTIVE, 1.0f, 1 ), 0.001f );
}

BOOST_AUTO_TEST_CASE( saber_active_wiggle_obeys_delay_axes_and_caps )
{
	float yaw, pitch;
	for (int phase = NEWBOTAI_SABER_YAW_PREPARE; phase <= NEWBOTAI_SABER_YAW_NEXT; ++phase)
	{
		if (phase == NEWBOTAI_SABER_YAW_ACTIVE) continue;
		NewBotAI_GetSaberActiveWiggle( (newbotai_saber_yaw_phase_t)phase, 500, 0, 45.0f, 20.0f, 20.0f, &yaw, &pitch );
		BOOST_CHECK_SMALL( yaw, 0.001f );
		BOOST_CHECK_SMALL( pitch, 0.001f );
	}
	NewBotAI_GetSaberActiveWiggle( NEWBOTAI_SABER_YAW_ACTIVE, 119, 120, 45.0f, 20.0f, 2.0f, &yaw, &pitch );
	BOOST_CHECK_SMALL( yaw, 0.001f );
	BOOST_CHECK_SMALL( pitch, 0.001f );
	for (int elapsed = 120; elapsed <= 1000; elapsed += 17)
	{
		NewBotAI_GetSaberActiveWiggle( NEWBOTAI_SABER_YAW_ACTIVE, elapsed, 120, 45.0f, 20.0f, 25.0f, &yaw, &pitch );
		BOOST_CHECK_LE( fabsf( yaw ), 8.0f );
		BOOST_CHECK_LE( fabsf( pitch ), 4.0f );
	}
	NewBotAI_GetSaberActiveWiggle( NEWBOTAI_SABER_YAW_ACTIVE, 200, 0, 8.0f, 4.0f, 0.0f, &yaw, &pitch );
	BOOST_CHECK_SMALL( yaw, 0.001f );
	BOOST_CHECK_SMALL( pitch, 0.001f );
	NewBotAI_GetSaberActiveWiggle( NEWBOTAI_SABER_YAW_ACTIVE, 200, 0, -8.0f, -4.0f, 2.0f, &yaw, &pitch );
	BOOST_CHECK_SMALL( yaw, 0.001f );
	BOOST_CHECK_SMALL( pitch, 0.001f );
}

BOOST_AUTO_TEST_CASE( saber_catalog_has_twelve_distinct_ordinary_grounded_recipes )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	int signatures[BOTLEARN_SABER_SEQUENCE_COUNT] = {};
	for (int sequence = 0; sequence < BOTLEARN_SABER_SEQUENCE_COUNT; ++sequence)
	{
		const auto family = (newbotai_saber_family_t)(NEWBOTAI_SABER_SEQUENCE_FIRST + sequence);
		BOOST_CHECK_EQUAL( NewBotAI_SaberSequenceId( family ), sequence );
		for (int stage = 0; stage < BOTLEARN_SABER_SEQUENCE_LENGTH; ++stage)
		{
			int forward = 0, right = 0, expectedForward = 0, expectedRight = 0;
			const int attack = BotLearn_SaberSequenceAttack( sequence, stage );
			signatures[sequence] = signatures[sequence] * 7 + attack;
			BOOST_REQUIRE( NewBotAI_SaberPreparationInputs( attack, &expectedForward, &expectedRight ) );
			NewBotAI_SaberSelectionInputs( family, stage, -1, &forward, &right );
			NewBotAI_SaberFanStanceInputs( 1, family, stage, -1, &forward, &right );
			BOOST_CHECK_EQUAL( forward, expectedForward );
			BOOST_CHECK_EQUAL( right, expectedRight );
			BOOST_CHECK_GE( forward, 0 ); // Never selects a backward stab or aerial special.
			auto command = NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_ATTACK,
				family, stage, -1, 1, 1, 1, 0 );
			BOOST_CHECK_EQUAL( command.attack, 1 );
			BOOST_CHECK_EQUAL( command.jump, 0 );
			BOOST_CHECK_EQUAL( command.forward, forward );
			BOOST_CHECK_EQUAL( command.right, right );
			NewBotAI_SaberApplyMovementSafety( &command, 0 );
			BOOST_CHECK_EQUAL( command.attack, 0 );
			command = NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_RESET,
				family, stage, -1, 1, 1, 1, -1 );
			BOOST_CHECK_EQUAL( command.attack, 0 );
			command = NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_ATTACK,
				family, stage, -1, 0, 1, 1, 0 );
			BOOST_CHECK_EQUAL( command.attack, 0 );
		}
		for (int previous = 0; previous < sequence; ++previous)
			BOOST_CHECK_NE( signatures[sequence], signatures[previous] );
		BOOST_CHECK_EQUAL( NewBotAI_SaberSequenceAllowed( context, sequence ), sequence < 2 );
	}
	context.enemyRecovering = 1;
	for (int sequence = 0; sequence < BOTLEARN_SABER_SEQUENCE_COUNT; ++sequence)
		BOOST_CHECK( NewBotAI_SaberSequenceAllowed( context, sequence ) );
	context.enemyAttacking = 1;
	for (int sequence = 2; sequence < BOTLEARN_SABER_SEQUENCE_COUNT; ++sequence)
		BOOST_CHECK( !NewBotAI_SaberSequenceAllowed( context, sequence ) );
	BOOST_CHECK( NewBotAI_SaberSequenceBoundary( 0 ) );
	BOOST_CHECK( !NewBotAI_SaberSequenceBoundary( 1 ) );
	BOOST_CHECK( !NewBotAI_SaberSequenceBoundary( 2 ) );
	BOOST_CHECK( NewBotAI_SaberSequenceBoundary( 3 ) );
	BOOST_CHECK_EQUAL( NewBotAI_SaberSequenceId( NEWBOTAI_SABER_BURST ), -1 );
}

BOOST_AUTO_TEST_CASE( saber_contact_counteryaw_scales_skill_and_actual_contact_range )
{
	BOOST_CHECK_CLOSE( NewBotAI_SaberContactCounterYaw( NEWBOTAI_SABER_YAW_ACTIVE,
		0.475f, 1, 40.0f, 10.0f ), 9.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberContactCounterYaw( NEWBOTAI_SABER_YAW_ACTIVE,
		0.475f, -1, 40.0f, 1.0f ), -2.25f, 0.001f );
	BOOST_CHECK_SMALL( NewBotAI_SaberContactCounterYaw( NEWBOTAI_SABER_YAW_RECOVER,
		0.475f, 1, 40.0f, 10.0f ), 0.001f );
	BOOST_CHECK_SMALL( NewBotAI_SaberContactCounterYaw( NEWBOTAI_SABER_YAW_ACTIVE,
		0.475f, 0, 40.0f, 10.0f ), 0.001f );
	BOOST_CHECK_SMALL( NewBotAI_SaberContactCounterYaw( NEWBOTAI_SABER_YAW_ACTIVE,
		0.475f, 1, NEWBOTAI_SABER_LONG_SWING_RANGE, 10.0f ), 0.001f );
	BOOST_CHECK_SMALL( NewBotAI_SaberContactCounterYaw( NEWBOTAI_SABER_YAW_ACTIVE,
		0.475f, 1, -1.0f, 10.0f ), 0.001f );
}

BOOST_AUTO_TEST_CASE( confirmed_saber_hit_reverses_yaw_without_unbounded_rotation )
{
	BOOST_CHECK_CLOSE( NewBotAI_ConfirmedPokeYaw( -20.0f, 1, 0, 10.0f ), -20.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_ConfirmedPokeYaw( -20.0f, 1, 75, 10.0f ), -26.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_ConfirmedPokeYaw( -20.0f, 1, 300, 10.0f ), -32.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_ConfirmedPokeYaw( 20.0f, -1, 150, 10.0f ), 32.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_ConfirmedPokeYaw( 20.0f, -1, 150, 1.0f ), 23.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_ConfirmedPokeYaw( 20.0f, 0, 150, 10.0f ), 20.0f, 0.001f );
}

BOOST_AUTO_TEST_CASE( saber_animation_wiggle_fades_at_active_and_delay_boundaries )
{
	float yaw = 0, pitch = 0;
	for (float progress : { 0.0f, 0.15f, 0.8f, 1.0f })
	{
		NewBotAI_GetSaberAnimationWiggle( NEWBOTAI_SABER_YAW_ACTIVE, progress,
			1, 250, 120, 80.0f, 40.0f, 2.0f, &yaw, &pitch );
		BOOST_CHECK_SMALL( yaw, 0.001f );
		BOOST_CHECK_SMALL( pitch, 0.001f );
	}
	for (int phase : { NEWBOTAI_SABER_YAW_PREPARE, NEWBOTAI_SABER_YAW_RECOVER, NEWBOTAI_SABER_YAW_NEXT })
	{
		NewBotAI_GetSaberAnimationWiggle( (newbotai_saber_yaw_phase_t)phase, 0.475f,
			1, 250, 120, 80.0f, 40.0f, 2.0f, &yaw, &pitch );
		BOOST_CHECK_SMALL( yaw, 0.001f );
		BOOST_CHECK_SMALL( pitch, 0.001f );
	}
	for (int elapsed = 0; elapsed < 1000; ++elapsed)
	{
		NewBotAI_GetSaberAnimationWiggle( NEWBOTAI_SABER_YAW_ACTIVE, 0.475f,
			1, elapsed, 120, 80.0f, 40.0f, 2.0f, &yaw, &pitch );
		BOOST_CHECK_LE( fabsf( yaw ), 8.0f );
		BOOST_CHECK_LE( fabsf( pitch ), 2.0f );
		if (elapsed <= 120)
		{
			BOOST_CHECK_SMALL( yaw, 0.001f );
			BOOST_CHECK_SMALL( pitch, 0.001f );
		}
	}
	NewBotAI_GetSaberAnimationWiggle( NEWBOTAI_SABER_YAW_ACTIVE, 0.475f,
		6, 245, 120, 8.0f, 4.0f, 2.0f, &yaw, &pitch );
	BOOST_CHECK_CLOSE( yaw, 2.8f, 0.001f );
	BOOST_CHECK_CLOSE( pitch, -4.0f, 0.001f );
	NewBotAI_GetSaberAnimationWiggle( NEWBOTAI_SABER_YAW_ACTIVE, 0.475f,
		7, 245, 120, 8.0f, 4.0f, 2.0f, &yaw, &pitch );
	BOOST_CHECK_SMALL( yaw, 0.001f );
	BOOST_CHECK_SMALL( pitch, 0.001f );
}

BOOST_AUTO_TEST_CASE( saber_throw_phase_uses_target_facing_and_engine_cadence )
{
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowSteerCadence( 1 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowSteerCadence( 2 ), 400 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowSteerCadence( 3 ), 100 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowNextPhase( NEWBOTAI_THROW_LAUNCH, 399, 400, 100.0f ), NEWBOTAI_THROW_LAUNCH );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowNextPhase( NEWBOTAI_THROW_LAUNCH, 400, 400, 100.0f ), NEWBOTAI_THROW_BYPASS );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowNextPhase( NEWBOTAI_THROW_BYPASS, 500, 100, 24.0f ), NEWBOTAI_THROW_BYPASS );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowNextPhase( NEWBOTAI_THROW_BYPASS, 500, 100, 0.0f ), NEWBOTAI_THROW_REAR );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowNextPhase( NEWBOTAI_THROW_REAR, 500, 100, -49.0f ), NEWBOTAI_THROW_REAR );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowNextPhase( NEWBOTAI_THROW_REAR, 500, 100, -72.0f ), NEWBOTAI_THROW_REAR );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowNextPhase( NEWBOTAI_THROW_REAR, 500, 100, -73.0f ), NEWBOTAI_THROW_CUT_THROUGH );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowNextPhase( NEWBOTAI_THROW_REAR, NEWBOTAI_THROW_REAR_MAX_MS, 100, 0.0f ), NEWBOTAI_THROW_CUT_THROUGH );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowNextPhase( NEWBOTAI_THROW_RECALL, 500, 100, -100.0f ), NEWBOTAI_THROW_RECALL );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowNextPhase( NEWBOTAI_THROW_LAUNCH, 500, 0, -100.0f ), NEWBOTAI_THROW_LAUNCH );
}

BOOST_AUTO_TEST_CASE( saber_throw_bypasses_ready_defense_but_intercepts_exposed_targets )
{
	BOOST_CHECK( NewBotAI_SaberThrowTargetGuarded( 1, 1, 0, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTargetGuarded( 0, 1, 0, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTargetGuarded( 1, 0, 0, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTargetGuarded( 1, 1, 1, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTargetGuarded( 1, 1, 0, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTargetGuarded( 1, 1, 0, 0, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTargetGuarded( 1, 1, 0, 0, 0, 1 ) );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowTargetPhase( NEWBOTAI_THROW_LAUNCH, 1, 1 ), NEWBOTAI_THROW_BYPASS );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowTargetPhase( NEWBOTAI_THROW_LAUNCH, 0, 1 ), NEWBOTAI_THROW_CUT_THROUGH );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowTargetPhase( NEWBOTAI_THROW_REAR, 0, 1 ), NEWBOTAI_THROW_CUT_THROUGH );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowTargetPhase( NEWBOTAI_THROW_REAR, 1, 1 ), NEWBOTAI_THROW_REAR );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowTargetPhase( NEWBOTAI_THROW_RECALL, 0, 1 ), NEWBOTAI_THROW_RECALL );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowTargetPhase( NEWBOTAI_THROW_LAUNCH, 1, 0 ), NEWBOTAI_THROW_LAUNCH );
}

BOOST_AUTO_TEST_CASE( saber_throw_overhead_fallback_preserves_rear_placement_and_cut_through )
{
	float rear, side, height;
	for (int lane : { -1, 1 })
	{
		NewBotAI_SaberThrowLaneOffsets( NEWBOTAI_THROW_BYPASS, lane, 0, &rear, &side, &height );
		BOOST_CHECK_EQUAL( rear, -48.0f );
		BOOST_CHECK_EQUAL( side, lane * 112.0f );
		BOOST_CHECK_SMALL( height, 0.001f );
		NewBotAI_SaberThrowLaneOffsets( NEWBOTAI_THROW_BYPASS, lane, 1, &rear, &side, &height );
		BOOST_CHECK_EQUAL( rear, -48.0f );
		BOOST_CHECK_EQUAL( side, lane * 32.0f );
		BOOST_CHECK_EQUAL( height, 12.0f );
		NewBotAI_SaberThrowLaneOffsets( NEWBOTAI_THROW_REAR, lane, 1, &rear, &side, &height );
		BOOST_CHECK_EQUAL( rear, -128.0f );
		BOOST_CHECK_EQUAL( side, lane * 32.0f );
		BOOST_CHECK_EQUAL( height, 8.0f );
		// Once behind, redirect through the opponent instead of steering farther away.
		NewBotAI_SaberThrowLaneOffsets( NEWBOTAI_THROW_CUT_THROUGH, lane, 1, &rear, &side, &height );
		BOOST_CHECK_SMALL( rear, 0.001f );
		BOOST_CHECK_SMALL( side, 0.001f );
		BOOST_CHECK_SMALL( height, 0.001f );
	}
	// Overhead candidates still obey the same solid/obstruction checks as side lanes.
	BOOST_CHECK( !NewBotAI_SaberThrowTraceSafe( 1, 0, 0, 0, NEWBOTAI_THROW_BYPASS ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTraceSafe( 0, 0, 1, 0, NEWBOTAI_THROW_REAR ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_routing_hold_survives_lateral_motion_but_is_bounded )
{
	// A planned detour can point away from the target after the legacy first-pass hold.
	BOOST_CHECK( !NewBotAI_SaberThrowHoldProtected( 800, 1, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowRoutingHold( 2, NEWBOTAI_THROW_BYPASS, 800 ) );
	BOOST_CHECK( NewBotAI_SaberThrowRoutingHold( 3, NEWBOTAI_THROW_REAR, 800 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowRoutingHold( 1, NEWBOTAI_THROW_BYPASS, 600 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowRoutingHold( 2, NEWBOTAI_THROW_BYPASS, 2200 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowRoutingHold( 3, NEWBOTAI_THROW_REAR, 2200 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowRoutingHold( 3, NEWBOTAI_THROW_REAR, -1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowRoutingHold( 3, NEWBOTAI_THROW_LAUNCH, 800 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowRoutingHold( 3, NEWBOTAI_THROW_CUT_THROUGH, 800 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowRoutingHold( 3, NEWBOTAI_THROW_RECALL, 800 ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_traces_reject_obstructions_and_front_bypass )
{
	BOOST_CHECK( NewBotAI_SaberThrowTraceSafe( 0, 0, 0, 0, NEWBOTAI_THROW_BYPASS ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTraceSafe( 1, 0, 0, 0, NEWBOTAI_THROW_BYPASS ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTraceSafe( 0, 1, 0, 0, NEWBOTAI_THROW_REAR ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTraceSafe( 0, 0, 1, 0, NEWBOTAI_THROW_CUT_THROUGH ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTraceSafe( 0, 0, 1, 1, NEWBOTAI_THROW_BYPASS ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTraceSafe( 0, 0, 1, 1, NEWBOTAI_THROW_REAR ) );
	BOOST_CHECK( NewBotAI_SaberThrowTraceSafe( 0, 0, 1, 1, NEWBOTAI_THROW_CUT_THROUGH ) );
	BOOST_CHECK( NewBotAI_SaberThrowTraceSafe( 0, 0, 1, 1, NEWBOTAI_THROW_LAUNCH ) );
	BOOST_CHECK( !NewBotAI_SaberThrowTraceSafe( 0, 0, 0, 0, NEWBOTAI_THROW_RECALL ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_recall_request_is_level_bounded_and_safety_sensitive )
{
	BOOST_CHECK( !NewBotAI_SaberThrowRecallDue( 1, 749, 0, 0, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowRecallDue( 1, 750, 0, 0, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowRecallDue( 2, 2199, 0, 0, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowRecallDue( 2, 2200, 0, 0, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowRecallDue( 3, 2199, 0, 0, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowRecallDue( 3, 2200, 0, 0, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowRecallDue( 3, 50, 1, 0, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowRecallDue( 3, 50, 0, 1, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowRecallDue( 3, 50, 0, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_final_hold_keeps_minimum_and_drainlock_polarity )
{
	BOOST_CHECK( NewBotAI_SaberThrowFinalHoldProtected( 50, 1, 0, 0, 0, 0, 1, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowFinalHoldProtected( 599, 1, 0, 0, 0, 0, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinalHoldProtected( 50, 0, 1, 1, 0, 0, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinalHoldProtected( 50, 0, 1, 0, 1, 0, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinalHoldProtected( 50, 0, 1, 0, 0, 1, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinalHoldProtected( 50, 0, 1, 0, 0, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowFinalHoldProtected( 600, 0, 1, 0, 0, 0, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinalHoldProtected( 600, 1, 1, 0, 0, 0, 1, 0 ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_hard_recall_overrides_protected_hold )
{
	const int levelOneDeadline = NewBotAI_SaberThrowRecallDue( 1, 800, 0, 0, 1 );
	BOOST_CHECK( NewBotAI_SaberThrowHoldProtected( 800, 0, 1 ) );
	BOOST_CHECK( levelOneDeadline );
	BOOST_CHECK( !NewBotAI_SaberThrowFinalHoldProtected( 800, 0, 1, 0, 0, 0, 1, levelOneDeadline ) );
	// The minimum hold still protects policy recalls, never an unsafe traced route.
	BOOST_CHECK( NewBotAI_SaberThrowHoldProtected( 550, 0, 1 ) );
	const int unsafeRoute = !NewBotAI_SaberThrowTraceSafe( 0, 0, 1, 0, NEWBOTAI_THROW_BYPASS );
	BOOST_CHECK( !NewBotAI_SaberThrowFinalHoldProtected( 550, 0, 1, 0, 0, 0, 1, unsafeRoute ) );
	// Lost/invalid targets are hard recalls even while the old heading is positive.
	BOOST_CHECK( !NewBotAI_SaberThrowFinalHoldProtected( 550, 0, 1, 0, 0, 0, 1, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowFinalHoldProtected( 550, 0, 1, 0, 0, 0, 1, 0 ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_skill_levels_preserve_restrictions )
{
	for (int configured = 0; configured <= 3; ++configured)
	{
		BOOST_CHECK_EQUAL( NewBotAI_SaberThrowConfiguredLevel( 1.0f, configured, 0, 1 ), 2 );
		BOOST_CHECK_EQUAL( NewBotAI_SaberThrowConfiguredLevel( 3.0f, configured, 0, 1 ), 2 );
		BOOST_CHECK_EQUAL( NewBotAI_SaberThrowConfiguredLevel( 4.0f, configured, 0, 1 ), 3 );
		BOOST_CHECK_EQUAL( NewBotAI_SaberThrowConfiguredLevel( 10.0f, configured, 0, 1 ), 3 );
		BOOST_CHECK_EQUAL( NewBotAI_SaberThrowConfiguredLevel( 10.0f, configured, 1, 1 ), configured );
		BOOST_CHECK_EQUAL( NewBotAI_SaberThrowConfiguredLevel( 10.0f, configured, 0, 0 ), configured );
	}
}

BOOST_AUTO_TEST_CASE( saber_throw_waits_for_clearance_and_bounds_reacquisition )
{
	BOOST_CHECK( !NewBotAI_SaberThrowLaunchReady( 1000, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowLaunchReady( 1149, 1000 ) );
	BOOST_CHECK( NewBotAI_SaberThrowLaunchReady( 1150, 1000 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowLaunchReady( 999, 1000 ) );
	BOOST_CHECK( NewBotAI_SaberThrowCanReacquire( 1, 2000, 0, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowCanReacquire( 0, 1600, 1000, 3 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowCanReacquire( 0, 1601, 1000, 3 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowCanReacquire( 0, 1100, 0, 3 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowCanReacquire( 0, 1100, 1000, 1 ) );
}

BOOST_AUTO_TEST_CASE( wall_throw_and_corner_reacquisition_are_bounded )
{
	BOOST_CHECK( NewBotAI_SaberThrowParallelWall( 32.0f, 0.1f ) );
	BOOST_CHECK( NewBotAI_SaberThrowParallelWall( 96.0f, 0.1f ) );
	BOOST_CHECK( !NewBotAI_SaberThrowParallelWall( 96.1f, 0.1f ) );
	BOOST_CHECK( !NewBotAI_SaberThrowParallelWall( 32.0f, 0.5f ) );
	BOOST_CHECK( NewBotAI_SaberThrowCornerReacquire( 0, 3000, 1000, 3, 0, 0, 40 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowCornerReacquire( 0, 3001, 1000, 3, 0, 0, 40 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowCornerReacquire( 0, 2000, 1000, 3, -1, 0, 40 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowCornerReacquire( 0, 2000, 1000, 3, 0, -1, 40 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowCornerReacquire( 0, 2000, 1000, 3, 0, 0, 39 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowCornerReacquire( 0, 2000, 1000, 1, 10, 10, 100 ) );
	BOOST_CHECK( NewBotAI_SaberThrowCornerHold( 3, 1500, 0, 40, 0, 0, -1.0f ) );
	BOOST_CHECK( NewBotAI_SaberThrowCornerHold( 3, 1500, 0, 35, -1, -1, 900.0f ) );
	BOOST_CHECK( !NewBotAI_SaberThrowCornerHold( 3, 1500, 0, 35, -1, -1, 901.0f ) );
	BOOST_CHECK( !NewBotAI_SaberThrowCornerHold( 3, 1500, 1, 100, 10, 10, 0.0f ) );
	BOOST_CHECK( !NewBotAI_SaberThrowCornerHold( 3, 3200, 0, 100, 10, 10, 0.0f ) );
}

BOOST_AUTO_TEST_CASE( corner_throw_clearance_corridor_and_finish )
{
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowCornerRiseMs(199.9f), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowCornerRiseMs(200.0f), 400 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowCornerRiseMs(399.9f), 400 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowCornerRiseMs(400.0f), 600 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowCornerRiseMs(NAN), 0 );
	const float corridor[8] = { 256, 100, 35, 100, 256, 100, 35, 100 };
	const float open[8] = { 256, 256, 256, 256, 256, 256, 256, 256 };
	const float deadEnd[8] = { 256, 50, 30, 50, 20, 50, 30, 50 };
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowCorridorAxis(corridor), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowCorridorAxis(open), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowCorridorAxis(deadEnd), -1 );
	BOOST_CHECK( NewBotAI_SaberThrowFinishHold(3, 1800, 0, 31, 1, 0, 0) );
	BOOST_CHECK( NewBotAI_SaberThrowFinishHold(2, 1800, 0, 50, 0, 1, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinishHold(3, 1800, 1, 50, 1, 1, 1) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinishHold(3, 2200, 0, 50, 1, 1, 1) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinishHold(3, 1800, 0, 51, 1, 1, 1) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinishHold(3, 1800, 0, 50, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinishHold(1, 500, 0, 50, 1, 1, 1) );
	BOOST_CHECK( NewBotAI_SaberThrowFinishAdvance(50, 50, 2199, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinishAdvance(51, 50, 1000, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinishAdvance(50, 49, 1000, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinishAdvance(50, 50, 2200, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFinishAdvance(50, 50, 1000, 1) );
	BOOST_CHECK( NewBotAI_SaberThrowFreshObservation(4, 4, 20, 20, 1600, 1000, 600) );
	BOOST_CHECK( !NewBotAI_SaberThrowFreshObservation(5, 4, 20, 20, 1600, 1000, 600) );
	BOOST_CHECK( !NewBotAI_SaberThrowFreshObservation(4, 4, 21, 20, 1600, 1000, 600) );
	BOOST_CHECK( !NewBotAI_SaberThrowFreshObservation(4, 4, 20, 20, 1601, 1000, 600) );
	BOOST_CHECK( !NewBotAI_SaberThrowFreshObservation(4, 4, 20, 20, 999, 1000, 600) );
	BOOST_CHECK( !NewBotAI_SaberThrowHiddenResources(19, 20, 0, 0, 0, 1, 0, 1) );
	BOOST_CHECK( !NewBotAI_SaberThrowHiddenResources(29, 20, 0, 0, 0, 1, 0, 0) );
	BOOST_CHECK( NewBotAI_SaberThrowHiddenResources(29, 20, 0, 0, 0, 1, 0, 1) );
	BOOST_CHECK( !NewBotAI_SaberThrowHiddenResources(49, 20, 25, 1, 0, 1, 0, 0) );
	BOOST_CHECK( NewBotAI_SaberThrowHiddenResources(50, 20, 25, 1, 0, 1, 0, 0) );
	BOOST_CHECK( NewBotAI_SaberThrowHiddenResources(40, 20, 25, 1, 0, 1, 1, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowHiddenResources(39, 20, 0, 1, 1, 1, 0, 0) );
	BOOST_CHECK( NewBotAI_SaberThrowHiddenContext(50, 100, 90, 50, 0, 20, 0) );
	BOOST_CHECK( NewBotAI_SaberThrowHiddenContext(51, 90, 40, 70, 20, 40, 1) );
	BOOST_CHECK( !NewBotAI_SaberThrowHiddenContext(51, 91, 40, 70, 20, 40, 1) );
	BOOST_CHECK( !NewBotAI_SaberThrowHiddenContext(51, 90, 41, 70, 20, 40, 1) );
	BOOST_CHECK( !NewBotAI_SaberThrowHiddenContext(51, 90, 40, 70, 20, 40, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowHiddenContext(50, 50, 0, 49, 0, 40, 1) );
}

BOOST_AUTO_TEST_CASE( moving_throw_isolation_and_yaw_relative_controls )
{
	const float pi = 3.14159265358979323846f;
	float eye[3] = { -100.0f, 0.0f, 0.0f };
	float saber[3] = { 0.0f, 0.0f, 0.0f };
	const float center[3] = { 0.0f, 0.0f, 0.0f };
	float worstEight = 1.0f, worstForwardBack = 1.0f;
	float moveX = 0.0f, moveY = 0.0f;
	for (int step = 0; step < 32; ++step)
	{
		float waypoint[3], ray[3], endpoint[3], velocity[3], length, f, r, yaw;
		NewBotAI_SaberThrowIsolationWaypoint( center, saber, eye, 1, waypoint );
		BOOST_REQUIRE( NewBotAI_SaberThrowSteeringRay( eye, saber, waypoint, ray ) );
		length = sqrtf( ray[0] * ray[0] + ray[1] * ray[1] + ray[2] * ray[2] );
		for (int axis = 0; axis < 3; ++axis)
			endpoint[axis] = eye[axis] + 4096.0f * ray[axis] / length;
		length = 0.0f;
		for (int axis = 0; axis < 3; ++axis)
		{
			velocity[axis] = endpoint[axis] - saber[axis];
			length += velocity[axis] * velocity[axis];
		}
		length = sqrtf(length);
		for (int axis = 0; axis < 3; ++axis)
			saber[axis] += velocity[axis] / length * 50.0f;
		BOOST_CHECK_LE( sqrtf(saber[0] * saber[0] + saber[1] * saber[1]), 80.1f );
		yaw = atan2f(ray[1], ray[0]);
		NewBotAI_ProjectWorldMovement( 1.0f, 0.0f, yaw * 180.0f / pi, &f, &r );
		for (int slice = 0; slice < 2; ++slice)
		{
			const float wishX = cosf(yaw) * f + sinf(yaw) * r;
			const float wishY = sinf(yaw) * f - cosf(yaw) * r;
			const float speed = sqrtf(moveX * moveX + moveY * moveY);
			const float remain = std::max(0.0f, speed - std::max(100.0f, speed) * 6.0f * 0.05f);
			if (speed > 0.0f)
			{
				moveX *= remain / speed;
				moveY *= remain / speed;
			}
			const float add = std::max(0.0f, 200.0f - moveX * wishX - moveY * wishY);
			const float accel = std::min(add, 10.0f * 0.05f * 200.0f);
			moveX += accel * wishX;
			moveY += accel * wishY;
			eye[0] += moveX * 0.05f;
			eye[1] += moveY * 0.05f;
		}
	}
	BOOST_CHECK_GT( eye[0], 500.0f );
	BOOST_CHECK_SMALL( eye[1], 0.001f );
	for (int i = 0; i < 16; ++i)
	{
		const float desiredYaw = i * 22.5f;
		const float x = cosf(desiredYaw * pi / 180.0f);
		const float y = sinf(desiredYaw * pi / 180.0f);
		float best = -1.0f, f, r;
		for (int forward = -1; forward <= 1; ++forward)
			for (int right = -1; right <= 1; ++right)
				if (forward || right)
				{
					float wx, wy;
					NewBotAI_SaberWorldDirection( 0.0f, forward, right, &wx, &wy );
					best = std::max(best, wx * x + wy * y);
				}
		worstEight = std::min(worstEight, best);
		worstForwardBack = std::min(worstForwardBack, fabsf(x));
		NewBotAI_ProjectWorldMovement( x, y, 137.0f, &f, &r );
		BOOST_CHECK_SMALL( cosf(137.0f*pi/180.0f)*f + sinf(137.0f*pi/180.0f)*r - x, 0.0001f );
		BOOST_CHECK_SMALL( sinf(137.0f*pi/180.0f)*f - cosf(137.0f*pi/180.0f)*r - y, 0.0001f );
	}
	BOOST_CHECK_GE( worstEight, 0.9238f );
	BOOST_CHECK_SMALL( worstForwardBack, 0.001f );
}

BOOST_AUTO_TEST_CASE( level_two_throw_isolation_accounts_for_slower_steering )
{
	const float center[3] = { 0.0f, 0.0f, 0.0f };
	const float eye[3] = { -100.0f, 0.0f, 0.0f };
	float saber[3] = { 0.0f, 0.0f, 0.0f };
	for (int step = 0; step < 8; ++step)
	{
		float waypoint[3], ray[3], direction[3], length = 0.0f;
		NewBotAI_SaberThrowIsolationWaypoint(center, saber, eye, 1, waypoint);
		BOOST_REQUIRE( NewBotAI_SaberThrowSteeringRay(eye, saber, waypoint, ray) );
		for (int axis = 0; axis < 3; ++axis)
		{
			direction[axis] = eye[axis] + ray[axis] - saber[axis];
			length += direction[axis] * direction[axis];
		}
		length = sqrtf(length);
		for (int axis = 0; axis < 3; ++axis)
			saber[axis] += direction[axis] / length * 200.0f;
		BOOST_CHECK_LE( sqrtf(saber[0] * saber[0] + saber[1] * saber[1]), 200.1f );
	}
}

BOOST_AUTO_TEST_CASE( moving_throw_line_follows_advance_then_settles )
{
	const float initial[3] = { 300.0f, 0.0f, 0.0f };
	const float start[3] = { 0.0f, 0.0f, 0.0f };
	const float direction[3] = { 1.0f, 0.0f, 0.0f };
	float owner[3] = { 0.0f, 0.0f, 0.0f };
	float saber[3] = { 300.0f, 0.0f, 0.0f };
	float center[3], waypoint[3], ray[3], progress = 0.0f;
	for (int step = 0; step < 8; ++step)
	{
		owner[0] += 20.0f;
		progress = NewBotAI_SaberThrowTravelCenter(initial, start, owner, direction,
			progress, 160.0f, 1, center);
		NewBotAI_SaberThrowLineWaypoint(center, saber, direction, waypoint);
		BOOST_REQUIRE( NewBotAI_SaberThrowSteeringRay(owner, saber, waypoint, ray) );
		const float dx = owner[0] + ray[0] - saber[0];
		const float dy = owner[1] + ray[1] - saber[1];
		const float length = sqrtf(dx * dx + dy * dy);
		saber[0] += dx / length * 50.0f;
		saber[1] += dy / length * 50.0f;
		BOOST_CHECK_LE( fabsf(saber[0] - center[0]), 80.1f );
		BOOST_CHECK_SMALL( saber[1], 0.001f );
	}
	BOOST_CHECK_CLOSE( progress, 160.0f, 0.001f );
	owner[0] = 300.0f;
	progress = NewBotAI_SaberThrowTravelCenter(initial, start, owner, direction,
		progress, 160.0f, 1, center);
	BOOST_CHECK_CLOSE( center[0], 460.0f, 0.001f );
	owner[0] = 0.0f;
	progress = NewBotAI_SaberThrowTravelCenter(initial, start, owner, direction,
		progress, 160.0f, 0, center);
	BOOST_CHECK_CLOSE( center[0], 460.0f, 0.001f );
	NewBotAI_SaberThrowIsolationWaypoint(center, saber, owner, 1, waypoint);
	BOOST_CHECK_NE( waypoint[1], 0.0f );
}

BOOST_AUTO_TEST_CASE( throw_isolation_learning_explores_and_uses_local_outcomes )
{
	BOOST_CHECK( NewBotAI_SaberThrowIsolationAccepted(1, 1, 1, 0.01f, -0.01f) );
	BOOST_CHECK( !NewBotAI_SaberThrowIsolationAccepted(1, 0, 1, 0.0f, 0.0f) );
	BOOST_CHECK( !NewBotAI_SaberThrowIsolationAccepted(1, 1, 0, 0.0f, 0.0f) );
	BOOST_CHECK( !NewBotAI_SaberThrowIsolationAccepted(1, 1, 1, 0.2f, 0.0f) );
	BOOST_CHECK( !NewBotAI_SaberThrowIsolationAccepted(1, 1, 1, 0.0f, -0.2f) );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowIsolationChoice(0, 0, 0, 0, 0), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowIsolationChoice(1, 1, 0, 0, 99), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowIsolationChoice(2, 2, 2, 0, 80), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowIsolationChoice(2, 2, 2, 0, 10), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowIsolationChoice(4, 0, 4, 4, 80), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowIsolationChoice(4, 0, 4, 4, 10), 0 );
	BOOST_CHECK( NewBotAI_SaberThrowIsolationSuccess(1, 30, 20) );
	BOOST_CHECK( !NewBotAI_SaberThrowIsolationSuccess(1, 20, 30) );
	BOOST_CHECK( !NewBotAI_SaberThrowIsolationSuccess(0, 0, 0) );
}

BOOST_AUTO_TEST_CASE( flag_defense_slots_preserve_attackers_and_react_to_threat )
{
	BOOST_CHECK_EQUAL( BotNav_FlagDefenseSlots( 1, 4, 0, 1 ), 0 );
	BOOST_CHECK_EQUAL( BotNav_FlagDefenseSlots( 4, 0, 0, 4 ), 1 );
	BOOST_CHECK_EQUAL( BotNav_FlagDefenseSlots( 4, 2, 0, 4 ), 2 );
	BOOST_CHECK_EQUAL( BotNav_FlagDefenseSlots( 4, 5, 0, 4 ), 3 );
	BOOST_CHECK_EQUAL( BotNav_FlagDefenseSlots( 4, 2, 1, 3 ), 1 );
	BOOST_CHECK_EQUAL( BotNav_FlagDefenseSlots( 4, 0, 2, 2 ), 0 );
}

BOOST_AUTO_TEST_CASE( saber_throw_leads_from_saber_travel_not_only_control_cadence )
{
	BOOST_CHECK_CLOSE( NewBotAI_SaberThrowLeadSeconds( 150.0f, 100 ), 0.3f, 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberThrowLeadSeconds( 10.0f, 100 ), 0.1f, 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberThrowLeadSeconds( 10.0f, 400 ), 0.4f, 0.01f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberThrowLeadSeconds( 1000.0f, 100 ), 0.45f, 0.01f );
}

BOOST_AUTO_TEST_CASE( saber_throw_preserves_safe_learned_completion_extension )
{
	BOOST_CHECK( NewBotAI_SaberThrowContextHoldCommitted( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1600, 1, 0, 0, 1, 100.0f, 35, 0, 0, 0, 1650 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHoldCommitted( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1650, 1, 0, 0, 1, 100.0f, 35, 0, 0, 0, 1650 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHoldCommitted( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1600, 1, 0, 1, 1, 100.0f, 35, 0, 0, 0, 1650 ) );
	BOOST_CHECK( NewBotAI_SaberThrowContextHoldCommitted( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1300, 1, 1, 0, 1, 100.0f, 35, 0, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowContextHoldCommitted( 3, NEWBOTAI_THROW_CUT_THROUGH,
		2000, 1, 1, 0, 1, 450.0f, 35, 0, 0, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_bypass_compensates_off_axis_saber_at_engine_endpoint )
{
	const float eye[3] = { 0, 0, 32 };
	const float saber[3] = { 240, 150, 100 };
	const float waypoint[3] = { 320, -40, 160 };
	float ray[3];
	BOOST_REQUIRE( NewBotAI_SaberThrowSteeringRay( eye, saber, waypoint, ray ) );
	const float rayLength = sqrtf( ray[0] * ray[0] + ray[1] * ray[1] + ray[2] * ray[2] );
	BOOST_CHECK_CLOSE( rayLength, 4096.0f, 0.001f );
	// With the engine's full view ray, flight must still follow saber -> waypoint.
	const float scale = ( eye[0] + ray[0] - saber[0] ) / ( waypoint[0] - saber[0] );
	for (int axis = 1; axis < 3; ++axis)
		BOOST_CHECK_SMALL( eye[axis] + ray[axis] - saber[axis] -
			scale * ( waypoint[axis] - saber[axis] ), 0.001f );
	BOOST_CHECK( !NewBotAI_SaberThrowSteeringRay( eye, saber, saber, ray ) );
	const float rearSaber[3] = { 420, 0, 32 };
	const float movingTarget[3] = { 300, 30, 32 };
	BOOST_REQUIRE( NewBotAI_SaberThrowSteeringRay( eye, rearSaber, movingTarget, ray ) );
	BOOST_CHECK_LT( ray[0], 0.0f );
	BOOST_CHECK_GT( ray[1], 0.0f );
}

BOOST_AUTO_TEST_CASE( saber_idle_footing_responds_to_strafe_controls_without_changing_attacks )
{
	const int original = NewBotAI_SaberIdleStrafeFlipMs( 10, 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberFootingStrafeMs( 10, 0, 900, 0 ), original );
	BOOST_CHECK_LT( NewBotAI_SaberFootingStrafeMs( 10, 100, 80, 0 ), original );
	BOOST_CHECK_GT( NewBotAI_SaberFootingStrafeMs( 10, 100, 900, 0 ),
		NewBotAI_SaberFootingStrafeMs( 10, 100, 80, 0 ) );
	BOOST_CHECK_EQUAL( NewBotAI_SaberFootingStrafeMs( 10, 200, 2000, 0 ),
		NewBotAI_SaberFootingStrafeMs( 10, 100, 900, 0 ) );
	BOOST_CHECK_EQUAL( NewBotAI_SaberRandomStrafeSide(0, 1, 0), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberRandomStrafeSide(40, 40, 0), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberRandomStrafeSide(40, 40, 1), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberRandomStrafeSide(40, 41, 1), 0 );
}

BOOST_AUTO_TEST_CASE( high_skill_aim_and_grip_mistake_scaling )
{
	BOOST_CHECK_LT(NewBotAI_AimSpeedCurve(7.0f), NewBotAI_AimSpeedCurve(8.0f));
	BOOST_CHECK_LT(NewBotAI_AimSpeedCurve(8.0f), NewBotAI_AimSpeedCurve(10.0f));
	BOOST_CHECK_EQUAL(NewBotAI_CombatAimScale(8.0f, 1.0f), 1.0f);
	BOOST_CHECK_EQUAL(NewBotAI_CombatAimScale(9.0f, 0.0f), 1.0f);
	BOOST_CHECK_LT(NewBotAI_GripMistakeScale(7.0f), NewBotAI_GripMistakeScale(8.0f));
	BOOST_CHECK_LT(NewBotAI_GripMistakeScale(8.0f), NewBotAI_GripMistakeScale(9.0f));
	BOOST_CHECK_EQUAL(NewBotAI_GripMistakeScale(10.0f), 0.0f);
}

BOOST_AUTO_TEST_CASE( strafe_routes_yield_at_landing_and_rejoin_outnumbered_tffa )
{
	BOOST_CHECK(BotSFJ_TeamFightOutnumbered(1, 2));
	BOOST_CHECK(BotSFJ_TeamFightOutnumbered(2, 3));
	BOOST_CHECK(!BotSFJ_TeamFightOutnumbered(2, 2));
	BOOST_CHECK(BotSFJ_LandingCombatHandoff(1, 1, 200.0f, 256.0f, 0));
	BOOST_CHECK(!BotSFJ_LandingCombatHandoff(0, 1, 200.0f, 256.0f, 0));
	BOOST_CHECK(!BotSFJ_LandingCombatHandoff(1, 1, 200.0f, 256.0f, 1));
	BOOST_CHECK(!BotSFJ_LandingCombatHandoff(1, 0, 200.0f, 256.0f, 0));
}

BOOST_AUTO_TEST_CASE( descending_movers_threaten_only_players_beneath_them )
{
	const float mins[3] = { 0.0f, 0.0f, 200.0f };
	const float maxs[3] = { 128.0f, 128.0f, 216.0f };
	const float under[3] = { 64.0f, 64.0f, 0.0f };
	const float beside[3] = { 200.0f, 64.0f, 0.0f };
	const float above[3] = { 64.0f, 64.0f, 216.0f };

	// Travelling 200u down brings the underside to z=0, below the 40u-tall hull.
	BOOST_CHECK( BotNav_CrusherThreatensPoint( under, 15.0f, 40.0f, mins, maxs, 200.0f ) );
	// Stopping 64u down leaves a 136u gap: no crush.
	BOOST_CHECK( !BotNav_CrusherThreatensPoint( under, 15.0f, 40.0f, mins, maxs, 64.0f ) );
	// Not activated (no travel), outside the footprint, or standing on top: no threat.
	BOOST_CHECK( !BotNav_CrusherThreatensPoint( under, 15.0f, 40.0f, mins, maxs, 0.0f ) );
	BOOST_CHECK( !BotNav_CrusherThreatensPoint( beside, 15.0f, 40.0f, mins, maxs, 200.0f ) );
	BOOST_CHECK( !BotNav_CrusherThreatensPoint( above, 15.0f, 40.0f, mins, maxs, 200.0f ) );
	BOOST_CHECK( BotNav_CrusherLethal( 2, 1 ) );
	BOOST_CHECK( !BotNav_CrusherLethal( 2, 0 ) );
	BOOST_CHECK( BotNav_CrusherLethal( 50, 0 ) );
}

BOOST_AUTO_TEST_CASE( stationary_elevator_avoidance_does_not_change_crush_targeting )
{
	const float mins[3] = { 0.0f, 0.0f, 200.0f };
	const float maxs[3] = { 128.0f, 128.0f, 216.0f };
	const float under[3] = { 64.0f, 64.0f, 0.0f };
	const float beside[3] = { 150.0f, 64.0f, 0.0f };
	const float onTop[3] = { 64.0f, 64.0f, 216.0f };
	BOOST_CHECK( BotNav_ElevatorMover( 1, 0, 0, 0 ) );
	BOOST_CHECK( BotNav_ElevatorMover( 0, 1, 0, 0 ) );
	BOOST_CHECK( BotNav_ElevatorMover( 0, 0, 1, 1 ) );
	BOOST_CHECK( !BotNav_ElevatorMover( 0, 0, 1, 0 ) );
	BOOST_CHECK( !BotNav_ElevatorMover( 0, 0, 0, 0 ) );
	BOOST_CHECK_EQUAL( BotNav_RemainingDownTravel( 200.0f, 50.0f ), 150.0f );
	BOOST_CHECK_EQUAL( BotNav_RemainingDownTravel( 50.0f, 200.0f ), 0.0f );
	BOOST_CHECK( BotNav_BeneathElevator( under, 15.0f, 40.0f, mins, maxs ) );
	BOOST_CHECK( !BotNav_CrusherThreatensPoint( under, 15.0f, 40.0f, mins, maxs, 0.0f ) );
	BOOST_CHECK( !BotNav_BeneathElevator( beside, 15.0f, 40.0f, mins, maxs ) );
	BOOST_CHECK( !BotNav_BeneathElevator( onTop, 15.0f, 40.0f, mins, maxs ) );
	BOOST_CHECK_EQUAL( BotNav_ElevatorExitDistance( under, 15.0f, mins, maxs ), 79.0f );
	BOOST_CHECK_LT( BotNav_ElevatorExitDistance( beside, 15.0f, mins, maxs ), 0.0f );
	const float lowMins[3] = { 0.0f, 0.0f, 20.0f };
	BOOST_CHECK( BotNav_CrusherThreatensPoint( under, 15.0f, 40.0f, lowMins, maxs, 1.0f ) );
}

BOOST_AUTO_TEST_CASE( saber_duel_mode_preserves_force_mode_behavior_and_preferences )
{
	BOOST_CHECK_EQUAL( NewBotAI_TargetMode(-5), -5 );
	BOOST_CHECK_EQUAL( NewBotAI_TargetMode(-6), -2 );
	BOOST_CHECK( NewBotAI_TargetModeDuelOnly(-5) );
	BOOST_CHECK( NewBotAI_TargetModeDuelOnly(-4) );
	BOOST_CHECK( !NewBotAI_TargetModeDuelOnly(-3) );
	for (int bot = 0; bot <= 1; ++bot) {
		BOOST_CHECK_EQUAL( NewBotAI_DuelOfferType(-5, bot, 0), 0 );
		BOOST_CHECK_EQUAL( NewBotAI_DuelOfferType(-4, bot, 0), 1 );
	}
	BOOST_CHECK_EQUAL( NewBotAI_DuelOfferType(-5, 0, 2), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_DuelOfferType(-4, 0, 1), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_DuelOfferType(-5, 1, 2), 0 );
}

BOOST_AUTO_TEST_CASE( duel_style_selection_respects_matchup_and_combo_phase )
{
	BOOST_CHECK_EQUAL(NewBotAI_DuelStyleTarget(1, 2, 0), 3);
	BOOST_CHECK_EQUAL(NewBotAI_DuelStyleTarget(2, 2, 1), 1);
	BOOST_CHECK_EQUAL(NewBotAI_DuelStyleTarget(1, 3, 0), 2);
	BOOST_CHECK_EQUAL(NewBotAI_DuelStyleTarget(3, 3, 1), 1);
	BOOST_CHECK_EQUAL(NewBotAI_DuelStyleTarget(3, 1, 0), 2);
}

BOOST_AUTO_TEST_CASE( stuck_bot_recovery_waits_a_minute_alone_and_fifteen_with_humans )
{
	BOOST_CHECK(!BotNav_StuckBotRecoveryDue(60000, 0, 0.0f, 0));
	BOOST_CHECK(!BotNav_StuckBotRecoveryDue(60999, 1000, 0.0f, 0));
	BOOST_CHECK(BotNav_StuckBotRecoveryDue(61000, 1000, 0.0f, 0));
	BOOST_CHECK(!BotNav_StuckBotRecoveryDue(61000, 1000, 33.0f, 0));
	BOOST_CHECK(!BotNav_StuckBotRecoveryDue(999, 1000, 0.0f, 0));
	BOOST_CHECK(!BotNav_StuckBotRecoveryDue(61000, 1000, 0.0f, 1));
	BOOST_CHECK(!BotNav_StuckBotRecoveryDue(900999, 1000, 0.0f, 1));
	BOOST_CHECK(BotNav_StuckBotRecoveryDue(901000, 1000, 0.0f, 1));
}

BOOST_AUTO_TEST_CASE( discarded_usercmd_inputs_carry_to_the_next_command )
{
	const int force = 1, grip = 2;
	g_input_carry_t carry;
	int buttons, generic, released;

	memset(&carry, 0, sizeof(carry));
	carry.lastButtons = force;
	/* Release and re-press while the release command was discarded. */
	G_InputCarryDrop(&carry, 0, 0, 1000, force | grip);
	buttons = force;
	generic = 0;
	released = G_InputCarryApply(&carry, &buttons, &generic, 1004, force | grip);
	BOOST_CHECK_EQUAL(released, force);
	BOOST_CHECK_EQUAL(buttons, force);

	/* A tap seen only in a discarded command still reaches the server once. */
	G_InputCarryDrop(&carry, force | grip, 7, 2000, force | grip);
	buttons = force;
	generic = 0;
	released = G_InputCarryApply(&carry, &buttons, &generic, 2004, force | grip);
	BOOST_CHECK_EQUAL(buttons, force | grip);
	BOOST_CHECK_EQUAL(generic, 7);
	BOOST_CHECK_EQUAL(released, 0);
	buttons = force;
	generic = 0;
	G_InputCarryApply(&carry, &buttons, &generic, 2008, force | grip);
	BOOST_CHECK_EQUAL(buttons, force);
	BOOST_CHECK_EQUAL(generic, 0);

	/* The same generic command is not dispatched twice, and stale ones expire. */
	G_InputCarryDrop(&carry, force, 7, 3000, force | grip);
	generic = 7;
	G_InputCarryApply(&carry, &buttons, &generic, 3004, force | grip);
	BOOST_CHECK_EQUAL(carry.genericCmd, 0);
	G_InputCarryDrop(&carry, force, 8, 4000, force | grip);
	generic = 0;
	G_InputCarryApply(&carry, &buttons, &generic, 4000 + G_INPUT_CARRY_GENERIC_MS + 1, force | grip);
	BOOST_CHECK_EQUAL(generic, 0);
}

BOOST_AUTO_TEST_CASE( input_debug_line_budget_resets_each_second )
{
	int window = 0, lines = 0, suppressed = 0, i;

	for (i = 0; i < 3; i++)
		BOOST_CHECK(G_InputDebugAllow(&window, &lines, &suppressed, 1000, 3));
	BOOST_CHECK(!G_InputDebugAllow(&window, &lines, &suppressed, 1500, 3));
	BOOST_CHECK_EQUAL(suppressed, 1);
	BOOST_CHECK(G_InputDebugAllow(&window, &lines, &suppressed, 2000, 3));
}

BOOST_AUTO_TEST_CASE( unattended_saber_soak_relaxes_only_bot_duel_gates )
{
	BOOST_CHECK( NewBotAI_UnattendedSaberSoak(1, -5, 0) );
	BOOST_CHECK( !NewBotAI_UnattendedSaberSoak(0, -5, 0) );
	BOOST_CHECK( !NewBotAI_UnattendedSaberSoak(1, -4, 0) );
	BOOST_CHECK( !NewBotAI_UnattendedSaberSoak(1, -3, 0) );
	BOOST_CHECK( !NewBotAI_UnattendedSaberSoak(1, -2, 0) );
	BOOST_CHECK( !NewBotAI_UnattendedSaberSoak(1, -5, 1) );

	BOOST_CHECK( !NewBotAI_DuelRequestCooldownBlocked(1000, 121000, 1, 1, 7000) );
	BOOST_CHECK( NewBotAI_DuelRequestCooldownBlocked(1000, 8000, 1, 1, 7000) );
	BOOST_CHECK( !NewBotAI_DuelRequestCooldownBlocked(1000, 1000, 1, 1, 7000) );
	BOOST_CHECK( NewBotAI_DuelRequestCooldownBlocked(1000, 121000, 0, 1, 7000) );
	BOOST_CHECK( NewBotAI_DuelRequestCooldownBlocked(1000, 121000, 1, 0, 7000) );
	BOOST_CHECK( !NewBotAI_DuelBlacklistBlocks(1, 1, 1) );
	BOOST_CHECK( NewBotAI_DuelBlacklistBlocks(1, 1, 0) );
	BOOST_CHECK( NewBotAI_DuelBlacklistBlocks(1, 0, 1) );
	BOOST_CHECK( !NewBotAI_DuelBlacklistBlocks(0, 0, 1) );
}

BOOST_AUTO_TEST_CASE( airborne_sniping_starts_at_apex_and_preserves_safety )
{
	BOOST_CHECK( BotCombat_AirSnipeAllowed( 0, 20.0f, 0, 1, 1, 0 ) );
	BOOST_CHECK( BotCombat_AirSnipeAllowed( 0, -200.0f, 1, 1, 1, 0 ) );
	BOOST_CHECK( BotCombat_AirSnipeAllowed( 1, 0.0f, 1, 1, 1, 0 ) );
	BOOST_CHECK( !BotCombat_AirSnipeAllowed( 0, 100.0f, 0, 1, 1, 0 ) );
	BOOST_CHECK( !BotCombat_AirSnipeAllowed( 0, -100.0f, 0, 1, 1, 0 ) );
	BOOST_CHECK( !BotCombat_AirSnipeAllowed( 0, 0.0f, 0, 0, 1, 0 ) );
	BOOST_CHECK( !BotCombat_AirSnipeAllowed( 0, 0.0f, 0, 1, 0, 0 ) );
	BOOST_CHECK( !BotCombat_AirSnipeAllowed( 0, -200.0f, 1, 1, 0, 0 ) );
	BOOST_CHECK( !BotCombat_AirSnipeAllowed( 0, 0.0f, 0, 1, 1, 1 ) );
}

BOOST_AUTO_TEST_CASE( gun_bots_fire_on_the_move_and_kite_melee_threats )
{
	BOOST_CHECK( BotCombat_GunMoveFireAllowed( 1, 1, 1, 1, 1, 900.0f ) );
	BOOST_CHECK( !BotCombat_GunMoveFireAllowed( 0, 1, 1, 1, 1, 900.0f ) );
	BOOST_CHECK( !BotCombat_GunMoveFireAllowed( 1, 1, 0, 1, 1, 900.0f ) );
	BOOST_CHECK( !BotCombat_GunMoveFireAllowed( 1, 1, 1, 0, 1, 900.0f ) );
	BOOST_CHECK( BotCombat_GunKiteWanted( 600.0f, 1, 1, 400.0f ) );
	BOOST_CHECK( !BotCombat_GunKiteWanted( 600.0f, 1, 0, 400.0f ) );
	BOOST_CHECK( !BotCombat_GunKiteWanted( 600.0f, 1, 1, 700.0f ) );
	BOOST_CHECK( !BotCombat_GunKiteWanted( 0.0f, 1, 1, 100.0f ) );
}

BOOST_AUTO_TEST_CASE( merc_fire_stops_on_target_loss_or_route_view_turn )
{
	BOOST_CHECK( BotCombat_RangedFireAllowed( 1, 1, 1, 10.0f, -5.0f ) );
	BOOST_CHECK( !BotCombat_RangedFireAllowed( 1, 1, 0, 10.0f, -5.0f ) );
	BOOST_CHECK( !BotCombat_RangedFireAllowed( 0, 1, 1, 10.0f, -5.0f ) );
	BOOST_CHECK( !BotCombat_RangedFireAllowed( 1, 0, 1, 10.0f, -5.0f ) );
	BOOST_CHECK( !BotCombat_RangedFireAllowed( 1, 1, 1, 90.0f, 0.0f ) );
	BOOST_CHECK( !BotCombat_RangedFireAllowed( 1, 1, 1, 0.0f, -90.0f ) );
	BOOST_CHECK( BotCombat_RangedFireAllowed( 1, 1, 1, -45.0f, 45.0f ) );
	BOOST_CHECK( !BotCombat_RangedFireAllowed( 1, 1, 1, 45.1f, 0.0f ) );
}

BOOST_AUTO_TEST_CASE( disruptor_snipes_only_still_at_range_and_waits_for_the_head )
{
	BOOST_CHECK( BotCombat_SnipeWanted( 512.0f, 1, 1, 1, 1, 0, 900.0f ) );
	BOOST_CHECK( !BotCombat_SnipeWanted( 512.0f, 1, 1, 1, 1, 0, 300.0f ) );
	BOOST_CHECK( !BotCombat_SnipeWanted( 512.0f, 1, 1, 1, 0, 0, 900.0f ) );
	BOOST_CHECK( !BotCombat_SnipeWanted( 512.0f, 1, 1, 1, 1, 1, 900.0f ) );
	BOOST_CHECK_EQUAL( BotCombat_DisruptorFullChargeMs( 0, 0 ), 1500 );
	BOOST_CHECK_EQUAL( BotCombat_DisruptorFullChargeMs( 0, 1 ), 1000 );
	// Charged and on the head: fire. Charged on the body: keep holding until the timeout.
	BOOST_CHECK( BotCombat_SnipeRelease( 1, 1, 60.0f, 64.0f, 2000 ) );
	BOOST_CHECK( !BotCombat_SnipeRelease( 1, 1, 30.0f, 64.0f, 2000 ) );
	BOOST_CHECK( !BotCombat_SnipeRelease( 0, 1, 60.0f, 64.0f, 900 ) );
	BOOST_CHECK( BotCombat_SnipeRelease( 1, 0, 0.0f, 64.0f, BOTCOMBAT_SNIPE_TIMEOUT_MS ) );
}

BOOST_AUTO_TEST_CASE( jump_swings_never_use_dfa_input )
{
	// Strong stance, forward, no strafe, attack while airborne is the DFA trigger.
	BOOST_CHECK( NewBotAI_InputCouldStartDFA( 1, 127, 0, 1, 1 ) );
	// Strafe-only jump swings and grounded presses cannot start one.
	BOOST_CHECK( !NewBotAI_InputCouldStartDFA( 1, 0, 127, 1, 1 ) );
	BOOST_CHECK( !NewBotAI_InputCouldStartDFA( 1, 127, 0, 1, 0 ) );
	// Late air attack waits for the rise to slow below the DFA speed.
	BOOST_CHECK( !NewBotAI_JumpSwingAirAttackReady( 1, 225.0f ) );
	BOOST_CHECK( NewBotAI_JumpSwingAirAttackReady( 1, 80.0f ) );
	BOOST_CHECK( !NewBotAI_JumpSwingAirAttackReady( 0, 0.0f ) );
	BOOST_CHECK( NewBotAI_JumpSwingEligible( 150.0f, 1, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingEligible( 40.0f, 1, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingEligible( 260.0f, 1, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingEligible( 150.0f, 1, 1, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingAirPressReady( 1, 80.0f, 1 ) );
	BOOST_CHECK( NewBotAI_JumpSwingAirPressReady( 1, 80.0f, 0 ) );
}

BOOST_AUTO_TEST_CASE( jump_swing_offsets_move_toward_or_away_from_the_target )
{
	for (int side = -1; side <= 1; side += 2)
	{
		int forward, right;
		float x, y;
		float yaw;
		NewBotAI_JumpSwingArc(NEWBOTAI_JUMP_SWING_ATTACK_FIRST, side, 0, 0,
			0, &forward, &right, &yaw);
		NewBotAI_SaberWorldDirection(yaw, forward, right, &x, &y);
		BOOST_CHECK_CLOSE(x, 1.0f, 0.001f);
		BOOST_CHECK_SMALL(y, 0.0001f);
		NewBotAI_JumpSwingArc(NEWBOTAI_JUMP_SWING_JUMP_AFTER, side, 1, 0,
			0, &forward, &right, &yaw);
		NewBotAI_SaberWorldDirection(yaw, forward, right, &x, &y);
		BOOST_CHECK_LT(x, 0.0f);
		BOOST_CHECK_EQUAL(y < 0.0f, side > 0);
	}
}

BOOST_AUTO_TEST_CASE( attack_first_jump_sweeps_across_target_without_slowing_commands )
{
	for (int side : { -1, 1 })
	{
		for (int vertical : { 0, 1 })
		{
			int forward, right;
			float yaw, x, y;
			NewBotAI_JumpSwingArc(NEWBOTAI_JUMP_SWING_ATTACK_FIRST, side, 0, vertical,
				0, &forward, &right, &yaw);
			BOOST_CHECK_EQUAL(forward, vertical ? 127 : 0);
			BOOST_CHECK_EQUAL(right, vertical ? 0 : side * 127);
			BOOST_CHECK_EQUAL(yaw, side * (vertical ? 45.0f : 90.0f));
			for (int elapsed = 0; elapsed <= NEWBOTAI_JUMP_SWING_JUMP_MS; elapsed += 10)
			{
				NewBotAI_JumpSwingArc(NEWBOTAI_JUMP_SWING_JUMP_AFTER, side, 0, vertical,
					elapsed, &forward, &right, &yaw);
				BOOST_CHECK_EQUAL(std::max(std::abs(forward), std::abs(right)), 127);
				NewBotAI_SaberWorldDirection(yaw, forward, right, &x, &y);
				BOOST_CHECK_GT(x, 0.999f);
				BOOST_CHECK_SMALL(y, 0.012f);
			}
			BOOST_CHECK_EQUAL(yaw, -45.0f * side);
			BOOST_CHECK_EQUAL(right, -127 * side);
		}
	}
}

BOOST_AUTO_TEST_CASE( grounded_horizontal_sweeps_accelerate_through_target )
{
	for (int side : { -1, 1 })
	{
		const float start = NewBotAI_GroundedSweepOffset(side, 0.0f);
		const float quarter = NewBotAI_GroundedSweepOffset(side, 0.25f);
		const float middle = NewBotAI_GroundedSweepOffset(side, 0.5f);
		const float end = NewBotAI_GroundedSweepOffset(side, 1.0f);
		BOOST_CHECK_EQUAL(start, 90.0f * side);
		BOOST_CHECK_EQUAL(end, -45.0f * side);
		BOOST_CHECK_GT(std::fabs(end - middle), std::fabs(middle - quarter));
		BOOST_CHECK_GT(std::fabs(middle - quarter), std::fabs(quarter - start));
		BOOST_CHECK_EQUAL(NewBotAI_GroundedSweepOffset(side, -1.0f), start);
		BOOST_CHECK_EQUAL(NewBotAI_GroundedSweepOffset(side, 2.0f), end);
		for (float angle : { 90.0f, 45.0f, 0.0f, -45.0f })
		{
			int forward, right;
			float x, y;
			NewBotAI_SaberAimAlignedFooting(side * angle,
				NEWBOTAI_SABER_COMMIT_PEAK_RANGE + 1.0f, side, &forward, &right);
			BOOST_CHECK(forward || right);
			NewBotAI_SaberWorldDirection(side * angle, forward, right, &x, &y);
			BOOST_CHECK_GT(x, 0.99f);
			BOOST_CHECK_SMALL(y, 0.001f);
		}
	}
}

BOOST_AUTO_TEST_CASE( jump_swing_pursuit_recognizes_an_escaping_takeoff_once )
{
	BOOST_CHECK( NewBotAI_JumpSwingPursuit( 1, 1, 200.0f, 150.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuit( 0, 1, 200.0f, 150.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuit( 1, 0, 200.0f, 150.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuit( 1, 1, 80.0f, 150.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuit( 1, 1, 200.0f, 100.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuit( 1, 1, 200.0f, -150.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuit( 1, 1, 200.0f, 150.0f, 1 ) );
	BOOST_CHECK( NewBotAI_JumpSwingPursuitEligible( 260.0f, 96.0f, 1, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuitEligible( 261.0f, 0.0f, 1, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuitEligible( 150.0f, 97.0f, 1, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuitEligible( 150.0f, 0.0f, 0, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuitEligible( 150.0f, 0.0f, 1, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuitEligible( 150.0f, 0.0f, 1, 1, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_JumpSwingPursuitEligible( 150.0f, 0.0f, 1, 1, 0, 1 ) );
}

BOOST_AUTO_TEST_CASE( crouch_augments_only_a_nearby_committed_swing_without_rolling )
{
	BOOST_CHECK( NewBotAI_CrouchDuringSwing( 1, 1, 0, 0, 0, 75.0f, 29999.0f, 150 ) );
	BOOST_CHECK( !NewBotAI_CrouchDuringSwing( 0, 1, 0, 0, 0, 60.0f, 0, 50 ) );
	BOOST_CHECK( !NewBotAI_CrouchDuringSwing( 1, 1, 0, 0, 0, 76.0f, 0, 50 ) );
	BOOST_CHECK( !NewBotAI_CrouchDuringSwing( 1, 1, 0, 0, 0, 60.0f, 30000.0f, 50 ) );
	BOOST_CHECK( !NewBotAI_CrouchDuringSwing( 1, 0, 0, 0, 0, 60.0f, 0, 50 ) );
	BOOST_CHECK( !NewBotAI_CrouchDuringSwing( 1, 1, 1, 0, 0, 60.0f, 0, 50 ) );
	BOOST_CHECK( !NewBotAI_CrouchDuringSwing( 1, 1, 0, 1, 0, 60.0f, 0, 50 ) );
	BOOST_CHECK( !NewBotAI_CrouchDuringSwing( 1, 1, 0, 0, 1, 60.0f, 0, 50 ) );
	BOOST_CHECK( !NewBotAI_CrouchDuringSwing( 1, 1, 0, 0, 0, 60.0f, 0, 151 ) );
	BOOST_CHECK( !NewBotAI_CrouchSwingChoice( 0, 12 ) );
	BOOST_CHECK( NewBotAI_CrouchSwingChoice( 5, 12 ) );
	BOOST_CHECK( !NewBotAI_CrouchSwingChoice( 100, 15 ) );
	BOOST_CHECK( !NewBotAI_CrouchSwingChoice( -100, 5 ) );
}

BOOST_AUTO_TEST_CASE( chained_sweep_openings_end_retreat_only_when_safe_and_in_reach )
{
	newbotai_saber_tactic_context_t c = {};
	c.saberOnlyDuel = c.closingKnown = c.counterReady = 1;
	c.enemySwingChain = 2;
	c.currentDistance = 100.0f;
	c.enemyDistance = 65.0f;
	c.closingSpeed = 100.0f;
	BOOST_CHECK( NewBotAI_SweepOpeningCounterReady( c, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SweepOpeningCounterReady( c, 2, 150 ) );
	c.saberOnlyDuel = 0;
	c.saberCombat = 1;
	BOOST_CHECK( NewBotAI_SweepOpeningCounterReady( c, 0, 50 ) );
	c.ourTotalHealth = 20;
	c.enemyTotalHealth = 100;
	c.enemyAttacking = 1;
	c.chainLength = 2;
	BOOST_CHECK( !NewBotAI_SweepOpeningCounterReady( c, 0, 50 ) );
	c.ourTotalHealth = 100;
	c.enemyAttacking = c.chainLength = 0;
	BOOST_CHECK( !NewBotAI_SweepOpeningCounterReady( c, 1, 50 ) );
	BOOST_CHECK( !NewBotAI_SweepOpeningCounterReady( c, 0, 151 ) );
	c.selfBlocked = 1;
	BOOST_CHECK( !NewBotAI_SweepOpeningCounterReady( c, 0, 50 ) );
	c.selfBlocked = 0;
	c.recentlyHurt = 1;
	BOOST_CHECK( !NewBotAI_SweepOpeningCounterReady( c, 0, 50 ) );
	c.recentlyHurt = 0;
	c.enemyDistance = 200.0f;
	BOOST_CHECK( !NewBotAI_SweepOpeningCounterReady( c, 0, 50 ) );
}

BOOST_AUTO_TEST_CASE( charging_swing_gets_a_legal_counter_or_escape )
{
	newbotai_saber_tactic_context_t c = {};
	c.saberOnlyDuel = c.closingKnown = c.counterReady = c.enemyAttacking = 1;
	c.enemySwingTimingKnown = 1;
	c.skill = 10;
	c.currentDistance = 90.0f;
	c.enemyDistance = 65.0f;
	c.msSinceEnemySwingStart = 100;
	BOOST_CHECK( NewBotAI_RushCounterReady( c, 150.0f ) );
	BOOST_CHECK( !NewBotAI_RushCounterReady( c, 149.0f ) );
	c.selfBlocked = 1;
	BOOST_CHECK( !NewBotAI_RushCounterReady( c, 200.0f ) );
	c.selfBlocked = 0;
	c.recentlyHurt = 1;
	BOOST_CHECK( !NewBotAI_RushCounterReady( c, 200.0f ) );
	c.recentlyHurt = 0;
	c.msSinceEnemySwingStart = 151;
	BOOST_CHECK( !NewBotAI_RushCounterReady( c, 200.0f ) );
	BOOST_CHECK( NewBotAI_RushEscapeWanted( 10, 1, 160.0f, 150.0f ) );
	BOOST_CHECK( !NewBotAI_RushEscapeWanted( 10, 1, 161.0f, 150.0f ) );
	BOOST_CHECK( !NewBotAI_RushEscapeWanted( 10, 0, 100.0f, 200.0f ) );
	BOOST_CHECK( !NewBotAI_RushEscapeWanted( 6, 1, 100.0f, 200.0f ) );
}

BOOST_AUTO_TEST_CASE( continuous_sweeps_are_countered_early_instead_of_retreating )
{
	newbotai_saber_tactic_context_t context = {};
	context.saberOnlyDuel = 1;
	context.enemyAttacking = 1;
	context.counterReady = 1;
	context.enemySwingTimingKnown = 1;
	context.closingKnown = 1;
	context.currentDistance = 100.0f;
	context.enemyDistance = 65.0f;
	context.closingSpeed = 180.0f;
	context.msSinceEnemySwingStart = 80;
	context.enemySwingChain = 1;
	// A single swing keeps the existing wait-for-the-gap answer.
	BOOST_CHECK_EQUAL( NewBotAI_GetCorrectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_REPOSITION );
	context.enemySwingChain = 2;
	BOOST_CHECK_EQUAL( NewBotAI_GetCorrectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_COUNTER );
	context.msSinceEnemySwingStart = 151;
	BOOST_CHECK( !NewBotAI_SweepChainCounterReady( context ) );
	context.msSinceEnemySwingStart = 80;
	context.currentDistance = 130.0f;
	BOOST_CHECK( !NewBotAI_SweepChainCounterReady( context ) );
	context.currentDistance = 100.0f;
	context.selfBlocked = 1;
	BOOST_CHECK( !NewBotAI_SweepChainCounterReady( context ) );
	BOOST_CHECK( !NewBotAI_SweepChainStepsIn( 2, 100.0f ) );
	BOOST_CHECK( NewBotAI_SweepChainStepsIn( 3, 100.0f ) );
	BOOST_CHECK( !NewBotAI_SweepChainStepsIn( 3, 140.0f ) );
}

BOOST_AUTO_TEST_CASE( saber_only_counterpressure_waits_out_early_sweep_but_does_not_retreat_forever )
{
	newbotai_saber_tactic_context_t context = {};
	context.saberOnlyDuel = 1;
	context.enemyAttacking = 1;
	context.counterReady = 1;
	context.enemySwingTimingKnown = 1;
	context.closingKnown = 1;
	context.currentDistance = 100.0f;
	context.enemyDistance = 65.0f;
	context.closingSpeed = 180.0f;
	context.msSinceEnemySwingStart = 200;
	BOOST_CHECK_EQUAL( NewBotAI_GetCorrectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_REPOSITION );
	context.msSinceEnemySwingStart = 399;
	BOOST_CHECK( !NewBotAI_SaberPressureCounterReady( context ) );
	context.msSinceEnemySwingStart = 400;
	BOOST_CHECK( NewBotAI_SaberPressureCounterReady( context ) );
	context.msSinceEnemySwingStart = 701;
	BOOST_CHECK( !NewBotAI_SaberPressureCounterReady( context ) );
	context.msSinceEnemySwingStart = 450;
	BOOST_CHECK_EQUAL( NewBotAI_GetCorrectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_COUNTER );
	BOOST_CHECK( NewBotAI_PlanSaberCommand( context, NewBotAI_GetCorrectSaberTactic( context ),
		NEWBOTAI_SABER_HORIZONTAL, 0, 1, 1, 1, 1, 0 ).attack );
	context.enemyAttacking = 0;
	context.enemyRecovering = 1;
	BOOST_CHECK_EQUAL( NewBotAI_GetCorrectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_COUNTER );
	context.enemyAttacking = 1;
	context.enemyRecovering = 0;
	context.selfBlocked = 1;
	BOOST_CHECK_EQUAL( NewBotAI_GetCorrectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_RESET );
	context.selfBlocked = 0;
	context.closingSpeed = -100.0f;
	BOOST_CHECK( !NewBotAI_SaberPressureCounterReady( context ) );
	context.closingSpeed = 180.0f;
	context.currentDistance = 180.0f;
	BOOST_CHECK( !NewBotAI_SaberPressureCounterReady( context ) );
	context.currentDistance = 100.0f;
	context.saberOnlyDuel = 0;
	BOOST_CHECK( !NewBotAI_SaberPressureCounterReady( context ) );
	context.saberOnlyDuel = 1;
	context.currentDistance = 49.4f;
	context.enemyDistance = 49.4f;
	context.closingSpeed = -35.5f;
	context.msSinceEnemySwingStart = 150;
	BOOST_CHECK_EQUAL( NewBotAI_GetCorrectSaberTactic( context ), NEWBOTAI_SABER_TACTIC_COUNTER );
	context.currentDistance = 43.7f;
	context.msSinceEnemySwingStart = 25;
	BOOST_CHECK( NewBotAI_SaberPressureCounterReady( context ) );
	context.selfBlocked = 1;
	BOOST_CHECK( !NewBotAI_SaberPressureCounterReady( context ) );
	context.selfBlocked = 0;
	context.counterReady = 0;
	BOOST_CHECK( !NewBotAI_SaberPressureCounterReady( context ) );
	context.counterReady = 1;
	context.currentDistance = 64.01f;
	BOOST_CHECK( !NewBotAI_SaberPressureCounterReady( context ) );
}

BOOST_AUTO_TEST_CASE( lightning_holds_until_force_runs_out_and_aims_above_head )
{
	BOOST_CHECK( !NewBotAI_LightningForceAllows( 0, 25 ) );
	BOOST_CHECK( NewBotAI_LightningForceAllows( 0, 26 ) );
	BOOST_CHECK( NewBotAI_LightningForceAllows( 1, 5 ) );
	BOOST_CHECK( !NewBotAI_LightningForceAllows( 1, 0 ) );
	BOOST_CHECK_GT( NewBotAI_LightningAimHeight( 36.0f ), 36.0f );
}

BOOST_AUTO_TEST_CASE( holstered_saber_is_ignited_for_visible_close_enemies )
{
	BOOST_CHECK( NewBotAI_ShouldIgniteSaberForCombat( 1, 2, 0, 1, 200.0f, 0, 0, 1000 ) );
	BOOST_CHECK( !NewBotAI_ShouldIgniteSaberForCombat( 1, 1, 0, 1, 200.0f, 0, 0, 1000 ) );
	BOOST_CHECK( !NewBotAI_ShouldIgniteSaberForCombat( 1, 2, 1, 1, 200.0f, 0, 0, 1000 ) );
	BOOST_CHECK( !NewBotAI_ShouldIgniteSaberForCombat( 1, 2, 0, 0, 200.0f, 0, 0, 1000 ) );
	BOOST_CHECK( !NewBotAI_ShouldIgniteSaberForCombat( 1, 2, 0, 1, 900.0f, 0, 0, 1000 ) );
	BOOST_CHECK( !NewBotAI_ShouldIgniteSaberForCombat( 1, 2, 0, 1, 200.0f, 0, 1, 1000 ) );
	BOOST_CHECK( !NewBotAI_ShouldIgniteSaberForCombat( 1, 2, 0, 1, 200.0f, 0, 0, 100 ) );
	BOOST_CHECK( !NewBotAI_ShouldIgniteSaberForCombat( 0, 2, 0, 1, 200.0f, 0, 0, 1000 ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_shared_policy_keeps_soft_recall_out_of_protected_routes )
{
	BOOST_CHECK( NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_CUT_THROUGH, 599, 1, 0, 0, 1, -30, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_CUT_THROUGH, 1000, 0, 1, 0, 1, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_BYPASS, 1000, 1, 0, 0, 1, -30, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowWantsHold( 2, NEWBOTAI_THROW_REAR, 1799, 1, 0, 0, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowWantsHold( 2, NEWBOTAI_THROW_REAR, 2200, 1, 0, 0, 0, 30, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_BYPASS, 2200, 0, 1, 0, 0, 30, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowWantsHold( 1, NEWBOTAI_THROW_LAUNCH, 750, 0, 1, 0, 0, 30, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_RECALL, 50, 0, 1, 0, 0, 30, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_BYPASS, -1, 0, 1, 0, 0, 30, 1 ) );
	// Lethal danger, disallowed force, return and route obstruction override holds.
	BOOST_CHECK( !NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_BYPASS, 50, 0, 1, 1, 0, 30, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_REAR, 800, 1, 0, 1, 0, 30, 1 ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_learned_preference_is_context_gated_and_not_duration_learning )
{
	BOOST_CHECK( !NewBotAI_SaberThrowLearnedHold( 599, 30, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowLearnedHold( 600, 8, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowLearnedHold( 899, 30, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowLearnedHold( 900, 30, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowLearnedHold( 800, 7, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowLearnedHold( 800, -30, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowLearnedHold( 800, 30, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_CUT_THROUGH, 800, 1, 0, 0, 1, 0, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_CUT_THROUGH, 800, 1, 0, 0, 1, 8, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_CUT_THROUGH, 900, 1, 0, 0, 1, 30, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_CUT_THROUGH, 800, 1, 0, 0, 1, 30, 0 ) );
}

BOOST_AUTO_TEST_CASE( contextual_throw_completes_close_knockdown_despite_soft_recall )
{
	for (int soft = 0; soft <= 1; ++soft)
	{
		BOOST_CHECK( NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_CUT_THROUGH,
			1000, 1, 0, 0, soft, 100, 35, 1, 1, -30 ) );
		BOOST_CHECK( NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_CUT_THROUGH,
			1100, 1, 0, 0, soft, 120, 35, 0, 1, -30 ) );
	}
	BOOST_CHECK( !NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1400, 1, 0, 0, 1, 100, 35, 1, 1, 30 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1000, 1, 0, 0, 1, 100, 20, 1, 1, 30 ) );
	const int completion = NewBotAI_SaberThrowCompletionMs( 100, 35, 1, 1 );
	BOOST_CHECK_EQUAL( completion, 1400 );
	BOOST_CHECK( NewBotAI_SaberThrowContextHoldCommitted( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1300, 1, 0, 0, 1, 100, 35, 0, 0, -30, completion ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHoldCommitted( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1300, 1, 0, 1, 1, 100, 35, 0, 0, 30, completion ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHoldCommitted( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1300, 1, 0, 0, 1, 100, 20, 0, 0, 30, completion ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHoldCommitted( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1650, 1, 0, 0, 1, 100, 35, 0, 0, 30, 999999 ) );
}

BOOST_AUTO_TEST_CASE( contextual_throw_budgets_follow_range_progress_and_force )
{
	BOOST_CHECK( NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1600, 0, 1, 0, 1, 320, 40, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1600, 0, 1, 0, 1, 180, 40, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_REAR,
		2200, 0, 0, 0, 1, 300, 60, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_REAR,
		2400, 0, 0, 0, 0, 300, 60, 0, 0, 30 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_REAR,
		2200, 0, 0, 0, 0, 300, 35, 0, 0, 30 ) );
	BOOST_CHECK( NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1800, 1, 0, 0, 1, 160, 60, 0, 1, 8 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1800, 1, 0, 0, 1, 160, 60, 0, 0, 30 ) );
}

BOOST_AUTO_TEST_CASE( contextual_throw_extensions_never_shorten_legacy_protection )
{
	for (int level = 1; level <= 3; ++level)
		for (int phase = NEWBOTAI_THROW_LAUNCH; phase <= NEWBOTAI_THROW_RECALL; ++phase)
			for (int elapsed = 0; elapsed <= 2800; elapsed += 149)
				for (int passed = 0; passed <= 1; ++passed)
					for (int heading = 0; heading <= 1; ++heading)
						for (int soft = 0; soft <= 1; ++soft)
						{
							const newbotai_throw_phase_t p = (newbotai_throw_phase_t)phase;
							if (NewBotAI_SaberThrowWantsHold( level, p, elapsed, passed, heading,
								0, soft, 0, 0 ))
								BOOST_CHECK( NewBotAI_SaberThrowContextHold( level, p, elapsed, passed,
									heading, 0, soft, 800, 10, 0, 0, -30 ) );
						}
	BOOST_CHECK( NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_LAUNCH,
		1400, 0, 1, 0, 1, 800, 10, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_LAUNCH,
		1000, 0, 1, 0, 1, 600, 10, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_BYPASS,
		1000, 1, 0, 0, 1, 600, 10, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_CUT_THROUGH,
		1600, 0, 1, 0, 1, 600, 40, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowContextHold( 2, NEWBOTAI_THROW_REAR,
		2199, 1, 0, 0, 1, 800, 10, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHold( 2, NEWBOTAI_THROW_REAR,
		2200, 1, 0, 0, 1, 800, 10, 0, 0, 30 ) );
	BOOST_CHECK( NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_REAR,
		2200, 1, 0, 0, 1, 800, 60, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowRecallDue( 3, 2200, 0, 0, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowExtensionRecallDue( 3, 2200 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowExtensionRecallDue( 3, 3199 ) );
	BOOST_CHECK( NewBotAI_SaberThrowExtensionRecallDue( 3, 3200 ) );
	BOOST_CHECK( NewBotAI_SaberThrowExtensionRecallDue( 2, 2800 ) );
	// A start stamped by an earlier throw is replaced by the engine's new throw time.
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowSyncedStart( 1, 1000, 5000, 5200 ), 5000 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowSyncedStart( 1, 1000, 0, 5200 ), 1000 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowSyncedStart( 1, 0, 0, 5200 ), 5200 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowSyncedStart( 0, 1000, 5000, 5200 ), 0 );
}

BOOST_AUTO_TEST_CASE( throw_launch_does_not_charge_previous_flight_time )
{
	int start = NewBotAI_SaberThrowSyncedStart( 0, 1000, 1000, 9000 );
	start = NewBotAI_SaberThrowSyncedStart( 1, start, 1000, 9033 );
	BOOST_CHECK_EQUAL( start, 9033 );
	BOOST_CHECK( NewBotAI_SaberThrowWantsHold( 3, NEWBOTAI_THROW_LAUNCH,
		9033 - start, 0, 1, 0, 1, 0, 0 ) );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowSyncedStart( 1, start, 1000, 9066 ), start );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowSyncedStart( 1, start, 9050, 9066 ), 9050 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowSyncedStart( 1, start, 9100, 9066 ), start );
}

BOOST_AUTO_TEST_CASE( throw_pitch_stays_near_torso_with_a_small_overhead_lane )
{
	float rear, side, height;
	for (float range : { 100.0f, 200.0f, 400.0f })
	{
		float drop = NewBotAI_SaberThrowAimDrop( range );
		BOOST_CHECK_GE( drop, 8.0f );
		BOOST_CHECK_LE( drop, 32.0f );
		NewBotAI_SaberThrowLaneOffsets( NEWBOTAI_THROW_BYPASS, 1, 1, &rear, &side, &height );
		BOOST_CHECK_LT( fabsf( atan2f( height - drop, range ) * 180.0f / 3.14159265f ), 7.0f );
	}
}

BOOST_AUTO_TEST_CASE( throw_launch_pitch_corrects_airborne_and_recent_kick_downward_aim )
{
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowLaunchPitch( 20.0f ), 5.0f );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowLaunchPitch( -80.0f ), -89.0f );
}

BOOST_AUTO_TEST_CASE( counter_throw_avoids_low_health_trades_except_mistakes )
{
	BOOST_CHECK( !NewBotAI_CounterThrowAllowed( 7.0f, 60, 0 ) );
	BOOST_CHECK( NewBotAI_CounterThrowAllowed( 7.0f, 60, 1 ) );
	BOOST_CHECK( NewBotAI_CounterThrowAllowed( 7.0f, 61, 0 ) );
	BOOST_CHECK( !NewBotAI_CounterThrowAllowed( 7.0f, 61, 1 ) );
	BOOST_CHECK( NewBotAI_CounterThrowAllowed( 6.0f, 30, 0 ) );
}

BOOST_AUTO_TEST_CASE( throw_push_avoids_displacing_vulnerable_airborne_target )
{
	BOOST_CHECK( !NewBotAI_ThrowPushAllowed( 1, 19, 0, 0, 100 ) );
	BOOST_CHECK( NewBotAI_ThrowPushAllowed( 1, 20, 0, 0, 100 ) );
	BOOST_CHECK( NewBotAI_ThrowPushAllowed( 0, 19, 0, 0, 100 ) );
	BOOST_CHECK( NewBotAI_ThrowPushAllowed( 1, 19, 1, 0, 100 ) );
	BOOST_CHECK( !NewBotAI_ThrowPushAllowed( 1, 19, 0, 1, 59 ) );
	BOOST_CHECK( NewBotAI_ThrowPushAllowed( 1, 19, 0, 1, 60 ) );
}

BOOST_AUTO_TEST_CASE( throw_survival_credits_only_affordable_healing_before_impact )
{
	newbotai_throw_survival_t c = { 15, 100, 0, 30, 0, 60, 80, 4, 4, 350, 100, 1, 1 };
	BOOST_CHECK_EQUAL( NewBotAI_ThrowDrainHealth( c ), 35 );
	BOOST_CHECK_EQUAL( NewBotAI_ThrowSurvivalDefense( c ), NEWBOTAI_THROW_DEFENSE_BLOCK );
	c.impactMs = 400;
	BOOST_CHECK_EQUAL( NewBotAI_ThrowDrainHealth( c ), 39 );
	BOOST_CHECK_EQUAL( NewBotAI_ThrowSurvivalDefense( c ), NEWBOTAI_THROW_DEFENSE_DRAIN );
	c.followupDamage = 20;
	BOOST_CHECK_EQUAL( NewBotAI_ThrowSurvivalDefense( c ), NEWBOTAI_THROW_DEFENSE_BLOCK );
	c.canBlock = 0;
	BOOST_CHECK_EQUAL( NewBotAI_ThrowSurvivalDefense( c ), NEWBOTAI_THROW_DEFENSE_EVADE );
	c.followupDamage = 0;
	c.force = 25;
	BOOST_CHECK_EQUAL( NewBotAI_ThrowDrainHealth( c ), 19 );
	c.force = 60;
	c.enemyForce = 3;
	BOOST_CHECK_EQUAL( NewBotAI_ThrowDrainHealth( c ), 15 );
	c.enemyForce = 80;
	c.canDrain = 0;
	BOOST_CHECK_EQUAL( NewBotAI_ThrowDrainHealth( c ), 15 );
	c.canDrain = c.canBlock = 1;
	c.impactMs = 100;
	BOOST_CHECK_EQUAL( NewBotAI_ThrowDrainHealth( c ), 15 );
	BOOST_CHECK_EQUAL( NewBotAI_ThrowSurvivalDefense( c ), NEWBOTAI_THROW_DEFENSE_BLOCK );
	c.armor = 100;
	c.followupDamage = 20;
	c.canBlock = 0;
	BOOST_CHECK_EQUAL( NewBotAI_ThrowSurvivalDefense( c ), NEWBOTAI_THROW_DEFENSE_EVADE );
	BOOST_CHECK_EQUAL( NewBotAI_FlipkickThreatDamage( 2, 2.0f, 500 ), 40 );
	BOOST_CHECK_EQUAL( NewBotAI_FlipkickThreatDamage( 1, 1.0f, 1000 ), 50 );
	BOOST_CHECK_EQUAL( NewBotAI_FlipkickThreatDamage( 3, 2.0f, 500 ), 20 );
}

BOOST_AUTO_TEST_CASE( passive_duels_filter_route_and_stale_combat_input )
{
	const int attack = 1, alt = 2, force = 4, move = 8;
	for (int mode : { -4, -5 })
	{
		int passive = NewBotAI_PassiveDuelMode( mode, 0 );
		BOOST_CHECK_EQUAL( NewBotAI_DuelOnlyInputFlags( attack | alt | force | move,
			attack | alt, force, passive, 0, 0, 0 ), move );
		BOOST_CHECK_EQUAL( NewBotAI_DuelOnlyInputFlags( attack | force | move,
			attack | alt, force, passive, 0, 1, 0 ), force | move );
		BOOST_CHECK_EQUAL( NewBotAI_DuelOnlyInputFlags( attack | force | move,
			attack | alt, force, NewBotAI_PassiveDuelMode( mode, 1 ), 0, 0, 0 ), attack | force | move );
	}
	BOOST_CHECK_EQUAL( NewBotAI_DuelOnlyInputFlags( attack | alt | force | move,
		attack | alt, force, 0, 1, 0, 0 ), attack | alt | move );
}

BOOST_AUTO_TEST_CASE( fan_footing_tracks_the_target_through_wide_yaw_without_backpedal )
{
	int forward, right;
	const float yaw[] = { 90, 45, 0, -45, -90 };
	const int expectedForward[] = { 0, 1, 1, 1, 0 };
	const int expectedRight[] = { 1, 1, 0, -1, -1 };
	for (int i = 0; i < 5; i++)
	{
		float x, y;
		NewBotAI_SaberAimAlignedFooting( yaw[i], 90, 1, &forward, &right );
		BOOST_CHECK_EQUAL( forward, expectedForward[i] );
		BOOST_CHECK_EQUAL( right, expectedRight[i] );
		NewBotAI_SaberWorldDirection( yaw[i], forward, right, &x, &y );
		BOOST_CHECK_GT( x, 0.6f );
	}
	NewBotAI_SaberAimAlignedFooting( 8, 90, 1, &forward, &right );
	BOOST_CHECK_EQUAL( forward, 1 );
	NewBotAI_SaberAimAlignedFooting( 0, 20, -1, &forward, &right );
	BOOST_CHECK_EQUAL( forward, 0 );
	BOOST_CHECK_EQUAL( right, -1 );
}

BOOST_AUTO_TEST_CASE( fan_counter_can_complete_four_links_but_never_broken_defense )
{
	newbotai_saber_tactic_context_t c = {};
	c.saberOnlyDuel = c.fanStance = c.enemyHorizontalFan = c.enemyAttacking = c.selfAttacking = 1;
	c.enemySwingChain = 3;
	c.enemyDistance = 80;
	c.skill = 10;
	for (int links = 1; links < 4; links++)
	{
		c.chainLength = links;
		BOOST_CHECK( NewBotAI_SaberFanCounterChain( c ) );
		BOOST_CHECK_EQUAL( NewBotAI_GetCorrectSaberTactic( c ), NEWBOTAI_SABER_TACTIC_CHAIN );
		BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( c, NEWBOTAI_SABER_TACTIC_CHAIN,
			NEWBOTAI_SABER_GRADE_GOOD ), NEWBOTAI_SABER_TACTIC_CHAIN );
	}
	c.chainLength = 4;
	BOOST_CHECK( !NewBotAI_SaberFanCounterChain( c ) );
	BOOST_CHECK_EQUAL( NewBotAI_GetCorrectSaberTactic( c ), NEWBOTAI_SABER_TACTIC_RESET );
	c.chainLength = 2;
	c.selfBlocked = 1;
	BOOST_CHECK_EQUAL( NewBotAI_GetCorrectSaberTactic( c ), NEWBOTAI_SABER_TACTIC_RESET );
	c.selfBlocked = 0;
	c.recentlyHurt = 1;
	BOOST_CHECK( !NewBotAI_SaberFanCounterChain( c ) );
	c.recentlyHurt = 0;
	c.enemyHorizontalFan = 0;
	BOOST_CHECK( !NewBotAI_SaberFanCounterChain( c ) );
}

BOOST_AUTO_TEST_CASE( parry_counter_waits_for_engine_readiness_and_keeps_top_vertical_ban )
{
	BOOST_CHECK( NewBotAI_SaberParryCounterReady( 0, 0, 10, 100, 1, 0 ) );
	BOOST_CHECK( NewBotAI_SaberParryCounterReady( 200, 100, 10, 65, 65, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberParryCounterReady( 0, 100, 10, 65, 66, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberParryCounterReady( 0, 100, 10, 0, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberParryCounterReady( 201, 100, 10, 100, 100, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberParryCounterReady( 0, 100, 10, 100, 100, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberParryCounterReady( 0, 10, 5, 100, 100, 0 ) );
	BOOST_CHECK( NewBotAI_SaberParryCounterReady( 0, 40, 5, 100, 100, 0 ) );
}

BOOST_AUTO_TEST_CASE( contextual_throw_never_overrides_hard_recalls )
{
	for (int level = 1; level <= 3; ++level)
		for (int phase = NEWBOTAI_THROW_LAUNCH; phase <= NEWBOTAI_THROW_RECALL; ++phase)
		{
			const newbotai_throw_phase_t p = (newbotai_throw_phase_t)phase;
			BOOST_CHECK( !NewBotAI_SaberThrowContextHold( level, p,
				50, 0, 1, 1, 0, 100, 100, 1, 1, 30 ) );
			BOOST_CHECK( !NewBotAI_SaberThrowContextHold( level, p,
				-1, 0, 1, 0, 0, 100, 100, 1, 1, 30 ) );
			BOOST_CHECK( !NewBotAI_SaberThrowContextHold( level, p,
				2800, 0, 1, 0, 0, 100, 100, 1, 1, 30 ) );
		}
	BOOST_CHECK( !NewBotAI_SaberThrowContextHold( 3, NEWBOTAI_THROW_RECALL,
		50, 0, 1, 0, 0, 100, 100, 1, 1, 30 ) );
}

BOOST_AUTO_TEST_CASE( category_preferences_bound_learning_preserve_basics_and_direct_aggression )
{
	BOOST_CHECK( NewBotAI_PreferenceBonus( 20, 30, 0, 1, 0 ) > 0 );
	BOOST_CHECK( NewBotAI_PreferenceBonus( 20, 30, 0, 1, 0 ) <
		NewBotAI_PreferenceBonus( 20, 30, 100, 1, 0 ) );
	BOOST_CHECK( NewBotAI_PreferenceBonus( 0, 20, 0, 0, 0 ) > 0 );
	BOOST_CHECK( NewBotAI_PreferenceBonus( 20, 0, 0, 0, 0 ) > 0 );
	BOOST_CHECK_EQUAL( NewBotAI_PreferenceBonus( 20, 3000, 100, 0, 0 ),
		NewBotAI_PreferenceBonus( 20, BOTLEARN_BONUS_CAP, 100, 0, 0 ) );
	BOOST_CHECK_EQUAL( NewBotAI_PreferenceBonus( 0, -3000, 0, 0, 0 ), -BOTLEARN_BONUS_CAP / 2 );
	BOOST_CHECK_EQUAL( NewBotAI_PreferenceBonus( 0, 3000, 100, 1, 0 ), BOTLEARN_BONUS_CAP );
	/* A high category bias shrinks learned dislike instead of amplifying it. */
	BOOST_CHECK( NewBotAI_PreferenceBonus( 0, -30, 100, 0, 0 ) > NewBotAI_PreferenceBonus( 0, -30, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_PreferenceBonus( 0, -30, 100, 0, 0 ) > -BOTLEARN_BONUS_CAP / 4 );
	BOOST_CHECK( NewBotAI_PreferenceBonus( 0, -30, 100, 1, 0 ) >= NewBotAI_PreferenceBonus( 0, -30, 100, 0, 0 ) );
	BOOST_CHECK( NewBotAI_PreferenceBonus( 20, -30, 100, 1, 0 ) > 0 );
	BOOST_CHECK( NewBotAI_PreferenceBonus( 20, -30, 0, 0, 0 ) < 0 );
	BOOST_CHECK_EQUAL( NewBotAI_DiscretionaryWeight( 0, 100, 100, 1, 0 ), 0 );
	BOOST_CHECK( NewBotAI_DiscretionaryWeight( 50, 0, 0, -1, 0 ) > 0 );
	BOOST_CHECK( NewBotAI_DiscretionaryWeight( 50, 0, 100, 0, 0 ) >
		NewBotAI_DiscretionaryWeight( 50, 0, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_DiscretionaryWeight( 50, 0, 100, -1, 0 ) <
		NewBotAI_DiscretionaryWeight( 50, 0, 100, 1, 0 ) );
	BOOST_CHECK( NewBotAI_DiscretionaryWeight( 50, 0, 100, -1, 1 ) >
		NewBotAI_DiscretionaryWeight( 50, 0, 100, 1, 1 ) );
	BOOST_CHECK( NewBotAI_PreferenceBonus( 20, 20, 100, -1, 1 ) >
		NewBotAI_PreferenceBonus( 20, 20, 100, -1, 0 ) );
}

BOOST_AUTO_TEST_CASE( credible_choices_favor_best_but_vary_even_at_ten_without_mistakes )
{
	const int scores[] = { 100, 90, 20, 0, -10 };
	for (int skill = 1; skill <= 10; ++skill)
	{
		int counts[5] = { 0, 0, 0, 0, 0 };
		for (int roll = 0; roll < 1000000; roll += 100)
		{
			const int selected = NewBotAI_WeightedChoice( scores, 5, skill, roll );
			BOOST_REQUIRE( selected >= 0 && selected < 5 );
			counts[selected]++;
		}
		BOOST_CHECK( counts[0] > counts[1] );
		BOOST_CHECK( counts[1] > 0 );
		BOOST_CHECK_EQUAL( counts[2] + counts[3] + counts[4], 0 );
		if (skill >= 7)
			BOOST_CHECK( counts[0] > 8500 );
	}
	const int none[] = { 0, -10 };
	BOOST_CHECK_EQUAL( NewBotAI_WeightedChoice( none, 2, 10, 999999 ), -1 );
	const int ties[] = { 100, 100 };
	BOOST_CHECK_EQUAL( NewBotAI_WeightedChoice( ties, 2, 10, 0 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_WeightedChoice( ties, 2, 10, 999999 ), 1 );
}

BOOST_AUTO_TEST_CASE( high_skill_resource_trade_weights_preserve_gates_and_prefer_recovery )
{
	BOOST_CHECK_EQUAL(NewBotAI_ResourceTradeWeight(0, NEWBOTAI_TRADE_DRAIN,
		10, 30, 0, 40, 100, 0, 80), 0);
	BOOST_CHECK_EQUAL(NewBotAI_ResourceTradeWeight(100, NEWBOTAI_TRADE_THROW,
		7, 30, 0, 40, 100, 0, 80), 100);
	BOOST_CHECK_EQUAL(NewBotAI_ResourceTradeWeight(100, NEWBOTAI_TRADE_THROW,
		8, 30, 0, 40, 100, 0, 80), 85);
	BOOST_CHECK_EQUAL(NewBotAI_ResourceTradeWeight(100, NEWBOTAI_TRADE_THROW,
		10, 30, 0, 40, 100, 0, 80), 55);
	BOOST_CHECK_EQUAL(NewBotAI_ResourceTradeWeight(100, NEWBOTAI_TRADE_PULL,
		10, 80, 0, 40, 100, 0, 80), 90);
	BOOST_CHECK_EQUAL(NewBotAI_ResourceTradeWeight(100, NEWBOTAI_TRADE_THROW,
		10, 80, 0, 40, 30, 0, 80), 85);
	BOOST_CHECK_EQUAL(NewBotAI_ResourceTradeWeight(100, NEWBOTAI_TRADE_DRAIN,
		10, 40, 0, 40, 100, 0, 80), 130);
	BOOST_CHECK_EQUAL(NewBotAI_ResourceTradeWeight(100, NEWBOTAI_TRADE_DRAIN,
		10, 40, 0, 40, 100, 0, 0), 100);
	BOOST_CHECK_EQUAL(NewBotAI_ResourceTradeWeight(100, NEWBOTAI_TRADE_THROW,
		10, 40, 60, 65, 100, 0, 79), 100);
	BOOST_CHECK_CLOSE(NewBotAI_ForceChoiceBiasScale(7), 1.0f, 0.01f);
	BOOST_CHECK_CLOSE(NewBotAI_ForceChoiceBiasScale(8), 0.8f, 0.01f);
	BOOST_CHECK_CLOSE(NewBotAI_ForceChoiceBiasScale(10), 0.4f, 0.01f);
}

BOOST_AUTO_TEST_CASE( saber_preferences_respect_zero_and_full_bias_at_every_skill )
{
	BOOST_CHECK_EQUAL(NewBotAI_SaberSkillFanBias(7, 0), 0);
	BOOST_CHECK_EQUAL(NewBotAI_SaberSkillFanBias(7, 100), 100);
	BOOST_CHECK_EQUAL(NewBotAI_SaberSkillFanBias(8, 0), 0);
	BOOST_CHECK_EQUAL(NewBotAI_SaberSkillFanBias(9, 0), 0);
	BOOST_CHECK_EQUAL(NewBotAI_SaberSkillFanBias(10, 0), 0);
	BOOST_CHECK_EQUAL(NewBotAI_SaberSkillFanBias(10, 100), 100);
	BOOST_CHECK_CLOSE(NewBotAI_SaberDuelAggressionScale(7), 1.0f, 0.01f);
	BOOST_CHECK_CLOSE(NewBotAI_SaberDuelAggressionScale(8), 0.75f, 0.01f);
	BOOST_CHECK_CLOSE(NewBotAI_SaberDuelAggressionScale(10), 0.25f, 0.01f);
}

BOOST_AUTO_TEST_CASE( displacement_counter_requires_a_fresh_actionable_enemy_push_or_pull )
{
	BOOST_CHECK(NewBotAI_DisplacementCounterWindow(8, 41, 40, 200, 600, 1, 1, 1, 0));
	BOOST_CHECK(NewBotAI_DisplacementCounterWindow(10, 80, 60, 400, 250, 1, 1, 1, 0));
	BOOST_CHECK(!NewBotAI_DisplacementCounterWindow(7, 80, 60, 200, 500, 1, 1, 1, 0));
	BOOST_CHECK(!NewBotAI_DisplacementCounterWindow(10, 40, 60, 200, 500, 1, 1, 1, 0));
	BOOST_CHECK(!NewBotAI_DisplacementCounterWindow(10, 80, 39, 200, 500, 1, 1, 1, 0));
	BOOST_CHECK(!NewBotAI_DisplacementCounterWindow(10, 80, 60, 401, 500, 1, 1, 1, 0));
	BOOST_CHECK(!NewBotAI_DisplacementCounterWindow(10, 80, 60, 200, 249, 1, 1, 1, 0));
	BOOST_CHECK(!NewBotAI_DisplacementCounterWindow(10, 80, 60, 200, 500, 0, 1, 1, 0));
	BOOST_CHECK(!NewBotAI_DisplacementCounterWindow(10, 80, 60, 200, 500, 1, 0, 1, 0));
	BOOST_CHECK(!NewBotAI_DisplacementCounterWindow(10, 80, 60, 200, 500, 1, 1, 0, 0));
	BOOST_CHECK(!NewBotAI_DisplacementCounterWindow(10, 80, 60, 200, 500, 1, 1, 1, 1));
}

BOOST_AUTO_TEST_CASE( high_skill_counter_weights_track_individual_enemy_actions )
{
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(0, NEWBOTAI_TRADE_THROW,
		10, BOTLEARN_TOK_SWING, 0, 0, 80, 80, 80, 200, 0), 0);
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(100, NEWBOTAI_TRADE_THROW,
		10, BOTLEARN_TOK_SWING, 0, 0, 80, 80, 80, 200, 0), 135);
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(100, NEWBOTAI_TRADE_THROW,
		10, BOTLEARN_TOK_SWING, 0, 0, 40, 80, 80, 200, 0), 100);
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(100, NEWBOTAI_TRADE_THROW,
		10, BOTLEARN_TOK_SWING, 0, 0, 80, 80, 80, 200, 1), 100);
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(100, NEWBOTAI_TRADE_PULL,
		10, BOTLEARN_TOK_THROW, 0, 0, 80, 80, 80, 200, 0), 135);
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(100, NEWBOTAI_TRADE_DRAIN,
		10, BOTLEARN_TOK_THROW, 0, 0, 60, 80, 80, 200, 0), 130);
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(100, NEWBOTAI_TRADE_GRIP,
		10, BOTLEARN_TOK_THROW, 0, 0, 80, 80, 80, 200, 0), 70);
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(100, NEWBOTAI_TRADE_PULL,
		10, BOTLEARN_TOK_DRAIN, 0, 0, 80, 80, 80, 200, 0), 135);
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(100, NEWBOTAI_TRADE_PULL,
		10, BOTLEARN_TOK_GRIP, 0, 0, 80, 80, 80, 200, 0), 125);
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(100, NEWBOTAI_TRADE_PUSH,
		10, BOTLEARN_TOK_IDLE, 1, 0, 80, 80, 80, 200, 0), 60);
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(100, NEWBOTAI_TRADE_PULL,
		10, BOTLEARN_TOK_IDLE, 0, 1, 80, 80, 80, 200, 0), 125);
	BOOST_CHECK_EQUAL(NewBotAI_SituationalCounterWeight(100, NEWBOTAI_TRADE_PULL,
		7, BOTLEARN_TOK_DRAIN, 0, 0, 80, 80, 80, 200, 0), 100);
}

BOOST_AUTO_TEST_CASE( opponent_pattern_bonus_preserves_eligibility_and_learning_controls )
{
	BOOST_CHECK_EQUAL(NewBotAI_PatternCounterWeight(0, 10, 4, 3, 1), 0);
	BOOST_CHECK_EQUAL(NewBotAI_PatternCounterWeight(100, 7, 4, 3, 1), 100);
	BOOST_CHECK_EQUAL(NewBotAI_PatternCounterWeight(100, 10, 2, 2, 1), 100);
	BOOST_CHECK_EQUAL(NewBotAI_PatternCounterWeight(100, 10, 3, 1, 1), 110);
	BOOST_CHECK_EQUAL(NewBotAI_PatternCounterWeight(100, 10, 3, 2, 1), 120);
	BOOST_CHECK_EQUAL(NewBotAI_PatternCounterWeight(100, 8, 3, 2, 1), 106);
	BOOST_CHECK_EQUAL(NewBotAI_PatternCounterWeight(100, 10, 3, 2, 0.5f), 110);
	BOOST_CHECK_EQUAL(NewBotAI_PatternCounterWeight(100, 10, 3, 2, 0), 100);
	BOOST_CHECK_EQUAL(NewBotAI_PatternCounterWeight(100, 10, 3, 2, 4), 120);
}

BOOST_AUTO_TEST_CASE( pull_throw_saber_trade_requires_health_range_and_safety )
{
	BOOST_CHECK(NewBotAI_PreferSaberVsPullThrow(10, 75, 0, 100, 10, 35, 112, 1, 1));
	BOOST_CHECK(!NewBotAI_PreferSaberVsPullThrow(7, 100, 0, 100, 0, 35, 100, 1, 1));
	BOOST_CHECK(!NewBotAI_PreferSaberVsPullThrow(10, 74, 0, 100, 0, 35, 100, 1, 1));
	BOOST_CHECK(!NewBotAI_PreferSaberVsPullThrow(10, 75, 0, 100, 11, 35, 100, 1, 1));
	BOOST_CHECK(!NewBotAI_PreferSaberVsPullThrow(10, 100, 0, 100, 0, 36, 100, 1, 1));
	BOOST_CHECK(!NewBotAI_PreferSaberVsPullThrow(10, 100, 0, 100, 0, 35, 59, 1, 1));
	BOOST_CHECK(!NewBotAI_PreferSaberVsPullThrow(10, 100, 0, 100, 0, 35, 113, 1, 1));
	BOOST_CHECK(!NewBotAI_PreferSaberVsPullThrow(10, 100, 0, 100, 0, 35, 100, 0, 1));
	BOOST_CHECK(!NewBotAI_PreferSaberVsPullThrow(10, 100, 0, 100, 0, 35, 100, 1, 0));
}

BOOST_AUTO_TEST_CASE( raw_swing_counter_does_not_spend_on_a_pull_combo )
{
	BOOST_CHECK(NewBotAI_RawSwingThrowCounter(8, 1, 200, 50, 80, 60, 0, 0));
	BOOST_CHECK(!NewBotAI_RawSwingThrowCounter(7, 1, 200, 50, 80, 60, 0, 0));
	BOOST_CHECK(!NewBotAI_RawSwingThrowCounter(10, 0, 200, 50, 80, 60, 0, 0));
	BOOST_CHECK(!NewBotAI_RawSwingThrowCounter(10, 1, 200, 49, 80, 60, 0, 0));
	BOOST_CHECK(!NewBotAI_RawSwingThrowCounter(10, 1, 200, 50, 80, 60, 1, 0));
	BOOST_CHECK(!NewBotAI_RawSwingThrowCounter(10, 1, 200, 50, 80, 60, 0, 1));
}

BOOST_AUTO_TEST_CASE( anti_drain_throw_requires_evasive_footwork_only_for_nearby_visible_drain )
{
	BOOST_CHECK(NewBotAI_AntiDrainThrowNeedsFootwork(8, 1, 1, 288, 256));
	BOOST_CHECK(!NewBotAI_AntiDrainThrowNeedsFootwork(7, 1, 1, 200, 256));
	BOOST_CHECK(!NewBotAI_AntiDrainThrowNeedsFootwork(10, 0, 1, 200, 256));
	BOOST_CHECK(!NewBotAI_AntiDrainThrowNeedsFootwork(10, 1, 0, 200, 256));
	BOOST_CHECK(!NewBotAI_AntiDrainThrowNeedsFootwork(10, 1, 1, 289, 256));
}

BOOST_AUTO_TEST_CASE( force_commitment_reuses_choice_but_invalidates_illegal_or_uncredible_actions )
{
	int scores[] = { 100, 90, 0 };
	BOOST_CHECK( NewBotAI_ChoiceCommitted( 200, 750, 1, 1, scores, 3, 10 ) );
	BOOST_CHECK( NewBotAI_ChoiceCommitted( 749, 750, 1, 1, scores, 3, 10 ) );
	BOOST_CHECK( !NewBotAI_ChoiceCommitted( 750, 750, 1, 1, scores, 3, 10 ) );
	BOOST_CHECK( !NewBotAI_ChoiceCommitted( 200, 750, 0, 1, scores, 3, 10 ) );
	BOOST_CHECK( !NewBotAI_ChoiceCommitted( 200, 750, 1, -1, scores, 3, 10 ) );
	BOOST_CHECK( !NewBotAI_ChoiceCommitted( 200, 750, 1, 2, scores, 3, 10 ) );
	BOOST_CHECK( !NewBotAI_ChoiceCommitted( 100, 1750, 1, 1, scores, 3, 10 ) );
	scores[1] = 10;
	BOOST_CHECK( !NewBotAI_ChoiceCommitted( 200, 750, 1, 1, scores, 3, 10 ) );
}

BOOST_AUTO_TEST_CASE( saber_family_variation_preserves_safety_and_zero_bias_basic )
{
	newbotai_saber_tactic_context_t context = {};
	context.skill = 10;
	context.saberCombat = 1;
	context.ourTotalHealth = context.enemyTotalHealth = 100;
	int horizontal = 0, basic = 0;
	for (int roll = 0; roll < 1000000; roll += 100)
	{
		BOOST_CHECK_EQUAL( NewBotAI_WeightedSaberFamily( context, 0, 1, 30, roll ), NEWBOTAI_SABER_BASIC );
		const int family = NewBotAI_WeightedSaberFamily( context, 50, 0, 0, roll );
		horizontal += family == NEWBOTAI_SABER_HORIZONTAL;
		basic += family == NEWBOTAI_SABER_BASIC;
	}
	BOOST_CHECK( horizontal > basic );
	BOOST_CHECK( basic > 0 );
	context.chainLength = 2;
	BOOST_CHECK( NewBotAI_SaberDefensiveReset( context, -1 ) );
	BOOST_CHECK( !NewBotAI_SaberDefensiveReset( context, 1 ) );
	context.enemyVulnerable = 1;
	BOOST_CHECK( !NewBotAI_SaberDefensiveReset( context, -1 ) );
	context.enemyVulnerable = 0;
	context.selfBlocked = 1;
	BOOST_CHECK_EQUAL( NewBotAI_WeightedSaberFamily( context, 100, 1, 30, 999999 ), NEWBOTAI_SABER_BASIC );
}

BOOST_AUTO_TEST_CASE( saber_throw_detours_do_not_count_as_target_passes )
{
	BOOST_CHECK( !NewBotAI_SaberThrowMayMarkPass( NEWBOTAI_THROW_LAUNCH, 149, 149, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowMayMarkPass( NEWBOTAI_THROW_LAUNCH, 150, 150, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowMayMarkPass( NEWBOTAI_THROW_BYPASS, 800, 400, 100 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowMayMarkPass( NEWBOTAI_THROW_REAR, 800, 400, 100 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowMayMarkPass( NEWBOTAI_THROW_RECALL, 800, 400, 100 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowMayMarkPass( NEWBOTAI_THROW_CUT_THROUGH, 800, 99, 100 ) );
	BOOST_CHECK( NewBotAI_SaberThrowMayMarkPass( NEWBOTAI_THROW_CUT_THROUGH, 800, 100, 100 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowMayMarkPass( NEWBOTAI_THROW_CUT_THROUGH, 800, 399, 400 ) );
	BOOST_CHECK( NewBotAI_SaberThrowMayMarkPass( NEWBOTAI_THROW_CUT_THROUGH, 800, 400, 400 ) );
}

BOOST_AUTO_TEST_CASE( saber_throw_hold_telemetry_records_transitions_and_bounded_samples )
{
	BOOST_CHECK( NewBotAI_SaberThrowDecisionSampleDue( 0, 1, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowDecisionSampleDue( 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowDecisionSampleDue( 1, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowDecisionSampleDue( 1, 1, 249 ) );
	BOOST_CHECK( NewBotAI_SaberThrowDecisionSampleDue( 1, 1, 250 ) );
	BOOST_CHECK( NewBotAI_SaberThrowDecisionSampleDue( 1, 1, -1 ) );
}

BOOST_AUTO_TEST_CASE( recorded_roll_entries_require_actual_airborne_rolls_not_jump_input )
{
	BOOST_CHECK(BotSFJ_RecordedEntryLaunch(STRAFE_ROUTE_ENTRY_ROLL, 0, 1, 0, -127, -80, 1));
	BOOST_CHECK(!BotSFJ_RecordedEntryLaunch(STRAFE_ROUTE_ENTRY_ROLL, 0, 1, 1, -127, 0, 1));
	BOOST_CHECK(!BotSFJ_RecordedEntryLaunch(STRAFE_ROUTE_ENTRY_ROLL, 0, 0, 0, -127, -80, 1));
	BOOST_CHECK(!BotSFJ_RecordedEntryLaunch(STRAFE_ROUTE_ENTRY_ROLL, 0, 1, 0, 0, -80, 0));
	BOOST_CHECK(!BotSFJ_RecordedEntryLaunch(STRAFE_ROUTE_ENTRY_NORMAL, 0, 1, 0, 0, -80, 1));
	BOOST_CHECK(BotSFJ_RecordedEntryLaunch(STRAFE_ROUTE_ENTRY_WALLRUN, 0, 1, 0, 127, 225, 0));
	BOOST_CHECK(BotSFJ_RecordedEntryLaunch(STRAFE_ROUTE_ENTRY_ROLL, 1, 1, 0, 127, 225, 0));
	BOOST_CHECK(!BotSFJ_RecordedEntryLaunch(STRAFE_ROUTE_ENTRY_ROLL, 1, 1, 0, 0, -80, 1));
}

BOOST_AUTO_TEST_CASE( strafejump_glancing_walls_slide_instead_of_rejecting )
{
	// Wall facing -X; moving mostly along +Y with a slight push into it: a graze.
	BOOST_CHECK( BotSFJ_IsGlancingWall( -1.0f, 0.0f, 0.0f, 100.0f, 400.0f ) );
	// Moving away from or parallel to the wall is fine too.
	BOOST_CHECK( BotSFJ_IsGlancingWall( -1.0f, 0.0f, 0.0f, -50.0f, 400.0f ) );
	BOOST_CHECK( BotSFJ_IsGlancingWall( -1.0f, 0.0f, 0.0f, 0.0f, 400.0f ) );
	// Head-on and steep-angle impacts still reject the arc.
	BOOST_CHECK( !BotSFJ_IsGlancingWall( -1.0f, 0.0f, 0.0f, 400.0f, 0.0f ) );
	BOOST_CHECK( !BotSFJ_IsGlancingWall( -1.0f, 0.0f, 0.0f, 300.0f, 300.0f ) );
	// Floors, ceilings and a standing start are never treated as a graze.
	BOOST_CHECK( !BotSFJ_IsGlancingWall( 0.0f, 0.0f, 1.0f, 0.0f, 400.0f ) );
	BOOST_CHECK( !BotSFJ_IsGlancingWall( 0.0f, 0.3f, -0.95f, 0.0f, 400.0f ) );
	BOOST_CHECK( !BotSFJ_IsGlancingWall( -1.0f, 0.0f, 0.0f, 0.0f, 0.0f ) );
}

BOOST_AUTO_TEST_CASE( sfj_wall_contact_keeps_strafe_above_ground_speed )
{
	BOOST_CHECK( BotSFJ_WallContactKeepsStrafe( 300.0f, 250.0f ) );
	BOOST_CHECK( !BotSFJ_WallContactKeepsStrafe( 250.0f, 250.0f ) );
	BOOST_CHECK( !BotSFJ_WallContactKeepsStrafe( 200.0f, 250.0f ) );
	BOOST_CHECK( !BotSFJ_WallContactKeepsStrafe( 400.0f, 0.0f ) );
}

BOOST_AUTO_TEST_CASE( sfj_slowed_out_releases_at_ground_speed )
{
	BOOST_CHECK( BotSFJ_SlowedOut( 420.0f, 250.0f, 250.0f ) );
	BOOST_CHECK( BotSFJ_SlowedOut( 420.0f, 180.0f, 250.0f ) );
	BOOST_CHECK( !BotSFJ_SlowedOut( 420.0f, 260.0f, 250.0f ) );
	/* Never got going: not a slow-out, the take-off logic handles it. */
	BOOST_CHECK( !BotSFJ_SlowedOut( 240.0f, 200.0f, 250.0f ) );
}

BOOST_AUTO_TEST_CASE( sfj_track_circle_jump_start )
{
	BOOST_CHECK( BotSFJ_TrackCircleJumpStart( 1, 127, -127, 180.0f, 300.0f, 250.0f, 1 ) );
	BOOST_CHECK( BotSFJ_TrackCircleJumpStart( 1, 127, 127, -120.0f, 300.0f, 250.0f, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackCircleJumpStart( 0, 127, 127, 180.0f, 300.0f, 250.0f, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackCircleJumpStart( 1, 0, 127, 180.0f, 300.0f, 250.0f, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackCircleJumpStart( 1, 127, 0, 180.0f, 300.0f, 250.0f, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackCircleJumpStart( 1, 127, 127, 30.0f, 300.0f, 250.0f, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackCircleJumpStart( 1, 127, 127, 180.0f, 250.0f, 250.0f, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackCircleJumpStart( 1, 127, 127, 180.0f, 300.0f, 250.0f, 0 ) );
}

BOOST_AUTO_TEST_CASE( sfj_track_landing_and_end )
{
	int slow;
	int previousGrounded = 1;
	int commandLandings = 0;
	const int commandGrounded[] = { 0, 1, 0, 1 };
	int i;

	BOOST_CHECK( BotSFJ_TrackLanded( 0, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackLanded( 1, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackLanded( 0, 0 ) );
	BOOST_CHECK_EQUAL( BotSFJ_AvoidWallrunSide( 1, 1, 0 ), -1 );
	BOOST_CHECK_EQUAL( BotSFJ_AvoidWallrunSide( -1, 1, 1 ), -1 );
	/* Two hops between server frames must still produce two command landings. */
	for ( i = 0; i < (int)( sizeof( commandGrounded ) / sizeof( commandGrounded[0] ) ); i++ )
	{
		commandLandings += BotSFJ_TrackLanded( previousGrounded, commandGrounded[i] );
		previousGrounded = commandGrounded[i];
	}
	BOOST_CHECK_EQUAL( commandLandings, 2 );

	/* Slow only counts on the ground at or below ground speed. */
	BOOST_CHECK_EQUAL( BotSFJ_TrackSlowSince( 0, 1000, 0, 100.0f, 250.0f ), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackSlowSince( 0, 1000, 1, 400.0f, 250.0f ), 0 );
	slow = BotSFJ_TrackSlowSince( 0, 1000, 1, 250.0f, 250.0f );
	BOOST_CHECK_EQUAL( slow, 1000 );
	slow = BotSFJ_TrackSlowSince( slow, 1100, 1, 200.0f, 250.0f );
	BOOST_CHECK_EQUAL( slow, 1000 );
	BOOST_CHECK( !BotSFJ_TrackShouldEnd( slow, 1100 ) );
	BOOST_CHECK( BotSFJ_TrackShouldEnd( slow, 1000 + BOT_SFJ_TRACK_END_MS ) );
	/* A landing hop that is still fast resets the timer. */
	BOOST_CHECK_EQUAL( BotSFJ_TrackSlowSince( slow, 1120, 1, 380.0f, 250.0f ), 0 );
	BOOST_CHECK( !BotSFJ_TrackShouldEnd( 0, 5000 ) );
}

BOOST_AUTO_TEST_CASE( sfj_track_keep_rules )
{
	BOOST_CHECK( BotSFJ_TrackKeep( 2, 300.0f, 0 ) );
	BOOST_CHECK( BotSFJ_TrackKeep( 1, 900.0f, 0 ) );
	BOOST_CHECK( BotSFJ_TrackKeep( 1, 128.0f, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackKeep( 1, 127.9f, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackKeep( 0, 900.0f, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackKeep( 4, 100.0f, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackKeep( 4, 900.0f, 1 ) );
}

BOOST_AUTO_TEST_CASE( sfj_continuity_settings_and_drop_limits_are_bounded )
{
	BOOST_CHECK_EQUAL( BotSFJ_ClampSetting( 80.0f, 16.0f, 256.0f ), 80.0f );
	BOOST_CHECK_EQUAL( BotSFJ_ClampSetting( -1.0f, 16.0f, 256.0f ), 16.0f );
	BOOST_CHECK_EQUAL( BotSFJ_ClampSetting( 999.0f, 0.0f, 200.0f ), 200.0f );
	BOOST_CHECK_EQUAL( BotSFJ_ClampSetting( NAN, 16.0f, 256.0f ), 16.0f );
	BOOST_CHECK_EQUAL( BotSFJ_ClampSetting( INFINITY, 0.0f, 200.0f ), 0.0f );
	BOOST_CHECK( BotSFJ_HeightAllows( -200.0f, 32.0f, 200.0f ) );
	BOOST_CHECK( BotSFJ_HeightAllows( 32.0f, 32.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_HeightAllows( -201.0f, 32.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_HeightAllows( 33.0f, 32.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_HeightAllows( -1.0f, 32.0f, 0.0f ) );
	BOOST_CHECK( !BotSFJ_HeightAllows( NAN, 32.0f, 200.0f ) );
}

BOOST_AUTO_TEST_CASE( sfj_drop_advancement_keeps_legal_link_and_direction_gates )
{
	BOOST_CHECK( BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, -200.0f, -200.0f, 1.0f, 8.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, -201.0f, -200.0f, 1.0f, 8.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, -200.0f, -201.0f, 1.0f, 8.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, 33.0f, 0.0f, 1.0f, 8.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, 0.0f, 65.0f, 1.0f, 8.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 1, 1, 1, -100.0f, -100.0f, 1.0f, 8.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 0, 1, -100.0f, -100.0f, 1.0f, 8.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 0, -100.0f, -100.0f, 1.0f, 8.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, -100.0f, -100.0f, 0.8f, 8.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_AdvanceDropLinkAllows( 0, 1, 1, -100.0f, -100.0f, 1.0f, -1.0f, 200.0f ) );
}

BOOST_AUTO_TEST_CASE( sfj_recorded_nodes_are_progress_markers_not_exact_landings )
{
	const float from[3] = { 0.0f, 0.0f, 0.0f };
	const float node[3] = { 300.0f, 0.0f, 0.0f };
	const float passed[3] = { 500.0f, 80.0f, 200.0f };
	const float outside[3] = { 500.0f, 81.0f, 0.0f };
	const float wrongFloor[3] = { 500.0f, 0.0f, 65.0f };
	const float near[3] = { 220.0f, 0.0f, 0.0f };
	const float behind[3] = { 219.0f, 0.0f, 0.0f };

	BOOST_CHECK( BotSFJ_TrackNodePassed( passed, from, node, 0, 80.0f, 64.0f ) );
	BOOST_CHECK( !BotSFJ_TrackNodePassed( outside, from, node, 0, 80.0f, 64.0f ) );
	BOOST_CHECK( !BotSFJ_TrackNodePassed( wrongFloor, from, node, 1, 80.0f, 64.0f ) );
	BOOST_CHECK( BotSFJ_TrackNodePassed( wrongFloor, from, node, 0, 80.0f, 64.0f ) );
	BOOST_CHECK( BotSFJ_TrackNodePassed( near, from, node, 1, 80.0f, 64.0f ) );
	BOOST_CHECK( !BotSFJ_TrackNodePassed( behind, from, node, 1, 80.0f, 64.0f ) );
	BOOST_CHECK( !BotSFJ_TrackNodePassed( passed, node, node, 0, 80.0f, 64.0f ) );
}

BOOST_AUTO_TEST_CASE( sfj_continuity_ignores_small_speed_losses_and_smooths_wraparound )
{
	BOOST_CHECK( !BotSFJ_ContinuitySlowedOut( 420.0f, 250.0f, 250.0f ) );
	BOOST_CHECK( !BotSFJ_ContinuitySlowedOut( 420.0f, 200.0f, 250.0f ) );
	BOOST_CHECK( BotSFJ_ContinuitySlowedOut( 420.0f, 180.0f, 250.0f ) );
	BOOST_CHECK( !BotSFJ_ContinuitySlowedOut( 260.0f, 180.0f, 250.0f ) );
	BOOST_CHECK( !BotSFJ_ContinuitySlowedOut( 420.0f, 0.0f, 0.0f ) );
	BOOST_CHECK_EQUAL( BotSFJ_SteerYaw( 350.0f, 10.0f, 12.0f ), 362.0f );
	BOOST_CHECK_EQUAL( BotSFJ_SteerYaw( 10.0f, 350.0f, 12.0f ), -2.0f );
	BOOST_CHECK_EQUAL( BotSFJ_SteerYaw( 350.0f, 355.0f, 12.0f ), 355.0f );
}

BOOST_AUTO_TEST_CASE( nav_recent_waypoint_ring )
{
	int ring[BOT_NAV_RECENT_WAYPOINTS] = { 0 };
	int head = 0;
	int i;

	BOOST_CHECK( !BotNav_RecentContains( ring, BOT_NAV_RECENT_WAYPOINTS, 0 ) );
	head = BotNav_RecentPush( ring, BOT_NAV_RECENT_WAYPOINTS, head, 0 );
	BOOST_CHECK( BotNav_RecentContains( ring, BOT_NAV_RECENT_WAYPOINTS, 0 ) );
	/* Duplicates do not advance the ring. */
	BOOST_CHECK_EQUAL( BotNav_RecentPush( ring, BOT_NAV_RECENT_WAYPOINTS, head, 0 ), head );
	for (i = 1; i <= BOT_NAV_RECENT_WAYPOINTS; i++)
		head = BotNav_RecentPush( ring, BOT_NAV_RECENT_WAYPOINTS, head, i );
	/* Oldest entry (0) has been overwritten. */
	BOOST_CHECK( !BotNav_RecentContains( ring, BOT_NAV_RECENT_WAYPOINTS, 0 ) );
	BOOST_CHECK( BotNav_RecentContains( ring, BOT_NAV_RECENT_WAYPOINTS, BOT_NAV_RECENT_WAYPOINTS ) );
	BOOST_CHECK( !BotNav_RecentContains( ring, BOT_NAV_RECENT_WAYPOINTS, -1 ) );
}

BOOST_AUTO_TEST_CASE( nav_progress_stall )
{
	BOOST_CHECK( BotNav_ProgressImproved( 0.0f, 900.0f ) );
	BOOST_CHECK( BotNav_ProgressImproved( 900.0f, 800.0f ) );
	BOOST_CHECK( !BotNav_ProgressImproved( 900.0f, 890.0f ) );
	BOOST_CHECK( !BotNav_ProgressStalled( 0, 10000 ) );
	BOOST_CHECK( !BotNav_ProgressStalled( 1000, 1000 + BOT_NAV_PROGRESS_STALL_MS - 1 ) );
	BOOST_CHECK( BotNav_ProgressStalled( 1000, 1000 + BOT_NAV_PROGRESS_STALL_MS ) );
}


BOOST_AUTO_TEST_CASE( saber_good_grade_keeps_a_chain_that_is_landing_hits )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );

	context.chainLength = 3;
	context.landedHit = 1;
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_CHAIN, NEWBOTAI_SABER_GRADE_GOOD ),
		NEWBOTAI_SABER_TACTIC_CHAIN );
	context.landedHit = 0;
	BOOST_CHECK_EQUAL( NewBotAI_ApplySaberChoiceGrade( context, NEWBOTAI_SABER_TACTIC_CHAIN, NEWBOTAI_SABER_GRADE_GOOD ),
		NEWBOTAI_SABER_TACTIC_REPOSITION );
}

BOOST_AUTO_TEST_CASE( saber_attack_tactics_never_freeze_while_the_swing_window_is_closed )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	const newbotai_saber_tactic_t attacking[] = { NEWBOTAI_SABER_TACTIC_ATTACK,
		NEWBOTAI_SABER_TACTIC_CHAIN, NEWBOTAI_SABER_TACTIC_COUNTER };

	for (const auto tactic : attacking)
	{
		// attackLegal = 0: own swing still recovering.
		const newbotai_saber_command_t waiting = NewBotAI_PlanSaberCommand( context, tactic,
			NEWBOTAI_SABER_HORIZONTAL, 0, -1, 1, 1, 0, 0 );
		BOOST_CHECK_EQUAL( waiting.attack, 0 );
		BOOST_CHECK_EQUAL( waiting.forward, 1 );
		BOOST_CHECK_EQUAL( waiting.right, -1 );
	}
	// Inside the swing-peak range: circle, do not walk through the opponent.
	context.enemyDistance = 40.0f;
	const newbotai_saber_command_t close = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_ATTACK, NEWBOTAI_SABER_HORIZONTAL, 0, 1, 1, 1, 0, 0 );
	BOOST_CHECK_EQUAL( close.forward, 0 );
	BOOST_CHECK_EQUAL( close.right, 1 );
	// STAND_SWING is the mediocre "swing in place" grade and keeps its standstill.
	const newbotai_saber_command_t stand = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_STAND_SWING, NEWBOTAI_SABER_HORIZONTAL, 0, 1, 1, 1, 0, 0 );
	BOOST_CHECK_EQUAL( stand.forward, 0 );
	BOOST_CHECK_EQUAL( stand.right, 0 );
	// Airborne footwork is unchanged.
	const newbotai_saber_command_t air = NewBotAI_PlanSaberCommand( context,
		NEWBOTAI_SABER_TACTIC_ATTACK, NEWBOTAI_SABER_HORIZONTAL, 0, 1, 0, 1, 0, 0 );
	BOOST_CHECK_EQUAL( air.forward, -1 );
}

BOOST_AUTO_TEST_CASE( committed_swings_drop_backpedal_above_low_skill )
{
	BOOST_CHECK( NewBotAI_SaberCommittedSwingDropsBackpedal( 7, 1, 0 ) );
	BOOST_CHECK( NewBotAI_SaberCommittedSwingDropsBackpedal( 10, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCommittedSwingDropsBackpedal( 6, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCommittedSwingDropsBackpedal( 10, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberCommittedSwingDropsBackpedal( 10, 1, 1 ) );

	// Back-left diagonal while the enemy is ahead on +x: only the lateral part survives.
	float x = -0.7071f, y = 0.7071f;
	BOOST_CHECK( NewBotAI_StripBackwardComponent( &x, &y, 1.0f, 0.0f ) );
	BOOST_CHECK_SMALL( x, 0.0001f );
	BOOST_CHECK_CLOSE( y, 0.7071f, 0.01f );
	// Forward or lateral input is untouched.
	x = 0.5f; y = 0.5f;
	BOOST_CHECK( !NewBotAI_StripBackwardComponent( &x, &y, 1.0f, 0.0f ) );
	BOOST_CHECK_EQUAL( x, 0.5f );
	// Pure backpedal becomes no movement.
	x = -1.0f; y = 0.0f;
	BOOST_CHECK( NewBotAI_StripBackwardComponent( &x, &y, 1.0f, 0.0f ) );
	BOOST_CHECK_SMALL( x * x + y * y, 0.0001f );
}

BOOST_AUTO_TEST_CASE( strafe_chain_rejumps_accept_safe_landings_off_corridor )
{
	// Strict rule still accepts everything it accepted before.
	BOOST_CHECK( BotSFJ_ChainLandingAllows( 0, 1, 1.0f, 1.0f ) );
	// First takeoff outside the corridor is still rejected.
	BOOST_CHECK( !BotSFJ_ChainLandingAllows( 0, 0, 1.0f, 0.9f ) );
	// Running chain: off-corridor but safe and heading along the route.
	BOOST_CHECK( BotSFJ_ChainLandingAllows( 1, 0, 1.0f, 0.6f ) );
	// Never steep floors or landings that turn back.
	BOOST_CHECK( !BotSFJ_ChainLandingAllows( 1, 0, 0.6f, 0.9f ) );
	BOOST_CHECK( !BotSFJ_ChainLandingAllows( 1, 0, 1.0f, 0.4f ) );
}

BOOST_AUTO_TEST_CASE( strafe_chain_survives_brief_wall_scrapes )
{
	BOOST_CHECK( !BotSFJ_SlowedOutShouldRelease( 0, 1000, 5000 ) );
	BOOST_CHECK( !BotSFJ_SlowedOutShouldRelease( 1, 0, 5000 ) );
	BOOST_CHECK( !BotSFJ_SlowedOutShouldRelease( 1, 1000, 1000 + BOT_SFJ_WALL_SCRAPE_GRACE_MS - 1 ) );
	BOOST_CHECK( BotSFJ_SlowedOutShouldRelease( 1, 1000, 1000 + BOT_SFJ_WALL_SCRAPE_GRACE_MS ) );
	BOOST_CHECK( !BotSFJ_SlowedOutShouldRelease( 1, 2805, 2805 + 999 ) );
	/* A recovered speed resets the slowdown condition even at the grace boundary. */
	BOOST_CHECK( !BotSFJ_SlowedOutShouldRelease( 0, 1782, 1782 + 1000 ) );
	BOOST_CHECK_GE( BOT_SFJ_WALL_SCRAPE_GRACE_MS, 1000 );
	BOOST_CHECK( BotSFJ_WallSlowdownLandingAllows( 1, 0.1f ) );
	BOOST_CHECK( !BotSFJ_WallSlowdownLandingAllows( 0, 0.1f ) );
	BOOST_CHECK( BotSFJ_WallSlowdownLandingAllows( 0, 0.4f ) );
}

BOOST_AUTO_TEST_CASE( no_grounded_crouch_roll_at_strafe_speed )
{
	BOOST_CHECK( !BotSFJ_GroundCrouchAllowed( 1, 450.0f, 250.0f, 0 ) );
	BOOST_CHECK( BotSFJ_GroundCrouchAllowed( 1, 250.0f, 250.0f, 0 ) );
	BOOST_CHECK( BotSFJ_GroundCrouchAllowed( 0, 600.0f, 250.0f, 0 ) );	// air crouch is fine
	BOOST_CHECK( BotSFJ_GroundCrouchAllowed( 1, 450.0f, 250.0f, 1 ) );	// deliberate roll
	BOOST_CHECK( BotSFJ_GroundCrouchAllowed( 1, 450.0f, 0.0f, 0 ) );
}

BOOST_AUTO_TEST_CASE( recorded_air_crouch_landing_probe )
{
	BOOST_CHECK_EQUAL( BotSFJ_CrouchLandingProbe( 100.0f, 800.0f, 50 ), 0.0f );
	BOOST_CHECK_CLOSE( BotSFJ_CrouchLandingProbe( 0.0f, 800.0f, 50 ), 12.0f, 0.01f );
	BOOST_CHECK_CLOSE( BotSFJ_CrouchLandingProbe( -200.0f, 800.0f, 50 ), 32.0f, 0.01f );
	BOOST_CHECK_GT( BotSFJ_CrouchLandingProbe( -400.0f, 800.0f, 50 ),
		BotSFJ_CrouchLandingProbe( -200.0f, 800.0f, 50 ) );
	BOOST_CHECK_GT( BotSFJ_CrouchLandingProbe( -200.0f, 800.0f, 100 ),
		BotSFJ_CrouchLandingProbe( -200.0f, 800.0f, 50 ) );
}

BOOST_AUTO_TEST_CASE( escape_strafes_start_outside_saber_range )
{
	BOOST_CHECK_EQUAL( BotSFJ_EscapeStartDistance( 320.0f ), BOT_SFJ_ESCAPE_MIN_DISTANCE );
	BOOST_CHECK_EQUAL( BotSFJ_EscapeStartDistance( 64.0f ), 64.0f );
	BOOST_CHECK_EQUAL( BotSFJ_EscapeStartDistance( 0.0f ), 0.0f );
	BOOST_CHECK_EQUAL( BotSFJ_EscapeStartDistance( -5.0f ), 0.0f );
}

BOOST_AUTO_TEST_CASE( route_network_connects_detours_without_crossing_unsafe_gaps )
{
	const float edges[25] = {
		-1, 200, -1, -1, -1,
		-1, -1, 300, -1, -1,
		-1, 100, -1, -1, -1,
		-1, -1, 50, -1, -1,
		-1, -1, -1, -1, -1
	};
	const float seed[5] = {100, -1, -1, 500, -1};
	float cost[5];
	int first[5];
	BotSFJ_RoutePaths( 5, edges, seed, cost, first );
	BOOST_CHECK_EQUAL( first[1], 0 );
	BOOST_CHECK_EQUAL( cost[1], 300 );
	BOOST_CHECK_EQUAL( first[2], 3 );
	BOOST_CHECK_EQUAL( cost[2], 550 );
	BOOST_CHECK_EQUAL( first[4], -1 );
	BOOST_CHECK_EQUAL( cost[4], -1 );

	const float none[5] = {-1, -1, -1, -1, -1};
	BotSFJ_RoutePaths( 5, edges, none, cost, first );
	for (int i = 0; i < 5; i++)
		BOOST_CHECK_EQUAL( first[i], -1 );
}

BOOST_AUTO_TEST_CASE( route_network_retains_successors_across_multiple_unseeded_routes )
{
	const float edges[16] = {
		-1, 120, -1, -1,
		-1, -1, 140, -1,
		-1, -1, -1, 160,
		-1, -1, -1, -1
	};
	const float seed[4] = {40, -1, -1, -1};
	float cost[4];
	int first[4], parent[4];
	BotSFJ_RoutePathsWithParents( 4, edges, seed, cost, first, parent );
	BOOST_CHECK_EQUAL( first[3], 0 );
	BOOST_CHECK_EQUAL( parent[0], -1 );
	BOOST_CHECK_EQUAL( parent[1], 0 );
	BOOST_CHECK_EQUAL( parent[2], 1 );
	BOOST_CHECK_EQUAL( parent[3], 2 );
	BOOST_CHECK_EQUAL( cost[3], 460 );
	BOOST_CHECK( BotSFJ_GoalRouteScore( 1000, 100, cost[3] ) > 0 );
	BOOST_CHECK( BotSFJ_GoalRouteScore( 1000, 1100, 20 ) < 0 );
	BOOST_CHECK( BotSFJ_GoalRouteScore( 100, 90, 1000 ) < 0 );
	BOOST_CHECK( BotSFJ_GoalRouteScore( 100, std::numeric_limits<float>::quiet_NaN(), 10 ) < 0 );
}

BOOST_AUTO_TEST_CASE( momentum_loss_requires_a_real_wall_and_launched_hop )
{
	BOOST_CHECK( BotSFJ_MomentumCollision( 600, 200, 50, 1, 1, 0 ) );
	BOOST_CHECK( BotSFJ_MomentumCollision( 400, 180, 150, 1, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_MomentumCollision( 400, 181, 50, 1, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_MomentumCollision( 600, 200, 151, 1, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_MomentumCollision( 600, 200, 0, 1, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_MomentumCollision( 600, 200, 50, 0, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_MomentumCollision( 600, 200, 50, 1, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_MomentumCollision( 600, 200, 50, 1, 1, 1 ) );
	BOOST_CHECK( !BotSFJ_MomentumCollision( 290, 40, 50, 1, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_MomentumCollision( 600, -1, 50, 1, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_MomentumCollision(
		std::numeric_limits<float>::infinity(), 200, 50, 1, 1, 0 ) );
}

BOOST_AUTO_TEST_CASE( human_ground_segments_restart_without_forcing_every_landing_to_pause )
{
	BOOST_CHECK( BotSFJ_GroundRestart( 250, 0 ) );
	BOOST_CHECK( BotSFJ_GroundRestart( 50, 49 ) );
	BOOST_CHECK( !BotSFJ_GroundRestart( 249, 48 ) );
	BOOST_CHECK( !BotSFJ_GroundRestart( -1, 0 ) );
}

BOOST_AUTO_TEST_CASE( defensive_routes_escape_backwards_without_overriding_flag_goals )
{
	BOOST_CHECK( BotSFJ_DefensiveRouteEscape( -0.01f, 1, 0, 500, 300 ) );
	BOOST_CHECK( !BotSFJ_DefensiveRouteEscape( 0, 1, 0, 500, 300 ) );
	BOOST_CHECK( !BotSFJ_DefensiveRouteEscape( -1, 0, 0, 500, 300 ) );
	BOOST_CHECK( !BotSFJ_DefensiveRouteEscape( -1, 1, 1, 500, 300 ) );
	BOOST_CHECK( !BotSFJ_DefensiveRouteEscape( -1, 1, 0, 200, 300 ) );
	BOOST_CHECK( BotSFJ_BackwardRouteEscape( 1, 1 ) );
	BOOST_CHECK( !BotSFJ_BackwardRouteEscape( 0, 1 ) );
	BOOST_CHECK( !BotSFJ_BackwardRouteEscape( 1, 0 ) );
}

BOOST_AUTO_TEST_CASE( route_failures_are_contextual_and_retries_are_bounded )
{
	const int counts[5] = {200, 0, 0, 100, 4};
	int quotas[5];
	BotSFJ_TrackCoverageQuotas( counts, 128, quotas );
	BOOST_CHECK_EQUAL( quotas[0], 62 );
	BOOST_CHECK_EQUAL( quotas[3], 62 );
	BOOST_CHECK_EQUAL( quotas[4], 4 );
	BOOST_CHECK_EQUAL( quotas[1] + quotas[2], 0 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackSpeedGroup( -1, -1 ), 4 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackSpeedGroup( 0, 3 ), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackSpeedGroup( 1, 3 ), 3 );
	BOOST_CHECK_EQUAL( BotSFJ_SpeedContext( 0, 3 ), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_SpeedContext( 1, 1 ), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_SpeedContext( 1, 3 ), 3 );
	BOOST_CHECK_GT( BotSFJ_HopRetryDelay( 1, 1 ), BotSFJ_HopRetryDelay( 1, 0 ) );
	BOOST_CHECK_GT( BotSFJ_HopRetryDelay( 3, 0 ), BotSFJ_HopRetryDelay( 1, 0 ) );
	BOOST_CHECK_EQUAL( BotSFJ_HopRetryDelay( 100, 1 ), 300000 );
	BOOST_CHECK_EQUAL( BotSFJ_HopEvidenceRetryDelay(8, 12, 0, 0), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_HopEvidenceRetryDelay(8, 12, 0, 1), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_HopEvidenceRetryDelay(5, 4, 0, 0), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_HopEvidenceRetryDelay(6, 4, 0, 0), 15000 );
	BOOST_CHECK_EQUAL( BotSFJ_HopEvidenceRetryDelay(6, 4, 0, 1), 30000 );
	BOOST_CHECK_EQUAL( BotSFJ_HopEvidenceRetryDelay(7, 5, 0, 0), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_HopEvidenceRetryDelay(8, 5, 0, 0), 15000 );
	BOOST_CHECK_EQUAL( BotSFJ_HopEvidenceRetryDelay(2, 0, 0, 0), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_HopEvidenceRetryDelay(3, 0, 0, 0), 15000 );
	BOOST_CHECK_GT( BotSFJ_HopEvidenceRetryDelay(8, 0, 0, 0), 15000 );
	BOOST_CHECK_EQUAL( BotSFJ_HopEvidenceRetryDelay(8, 12, 1, 0),
		BotSFJ_HopRetryDelay(8, 1) );
	BOOST_CHECK_LT( BotSFJ_HopReliability( 2, 0 ), BotSFJ_HopReliability( 1, 0 ) );
	BOOST_CHECK_GT( BotSFJ_HopReliability( 1, 5 ), BotSFJ_HopReliability( 1, 0 ) );
}

BOOST_AUTO_TEST_CASE( held_force_jump_predicts_more_airtime_and_validates_the_landing )
{
	BOOST_CHECK_EQUAL( BotSFJ_ForceJumpRetryHeight( 100, 0, 384 ), 100 );
	BOOST_CHECK_EQUAL( BotSFJ_ForceJumpRetryHeight( 100, 2, 384 ), 164 );
	BOOST_CHECK_EQUAL( BotSFJ_ForceJumpRetryHeight( 350, 4, 384 ), 384 );
	BOOST_CHECK( BotSFJ_ForceJumpHold( 1, 164, 1, 0, 120, 200 ) );
	BOOST_CHECK( !BotSFJ_ForceJumpHold( 1, 100, 1, 0, 120, 200 ) );
	BOOST_CHECK( BotSFJ_RecordedLandingAllows( 600, 0, 128, 610, 10, 128, 96 ) );
	BOOST_CHECK( !BotSFJ_RecordedLandingAllows( 600, 0, 128, 300, 0, 128, 96 ) );
	BOOST_CHECK( !BotSFJ_RecordedLandingAllows( 600, 0, 128, 600, 0, -1000, 96 ) );
	BOOST_CHECK_EQUAL( BotSFJ_HeldJumpVelocity( 3, 0, 1, 0, 1, 200, 80, 250 ), 225 );
	BOOST_CHECK_EQUAL( BotSFJ_HeldJumpVelocity( 3, 1, 0, 0, 1, 200, 80, 250 ), 225 );
	BOOST_CHECK_EQUAL( BotSFJ_HeldJumpVelocity( 3, 1, 1, 0, 1, 100, 120, 250 ), 225 );
	float flight[2] = {0, 0};
	for (int hold = 0; hold < 2; hold++)
	{
		float z = 0, velocity = 225;
		for (int step = 0; step < 4000; step++)
		{
			velocity = BotSFJ_HeldJumpVelocity( 3, 1, 1, step < 25,
				hold, 160, z, velocity );
			const float previous = velocity;
			velocity -= 0.8f;
			z += (previous + velocity) * 0.0005f;
			flight[hold] += 0.001f;
			if (z <= 0)
				break;
		}
	}
	BOOST_CHECK_GT( flight[1], flight[0] + 0.25f );
	BOOST_CHECK_LT( flight[1], 4.0f );
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_CASE( recorded_route_tolerance )
{
	const float nodes[] = {
		400, 0, 0,
		800, 0, 0,
		1200, 0, 0,
	};
	const float nearSecond[] = { 760, 30, 0 };
	const float nearFirst[] = { 300, 0, 0 };

	BOOST_CHECK_EQUAL( BotSFJ_TrackNodeTolerance( 80.0f, 416.0f, 0 ), 80.0f );
	BOOST_CHECK_CLOSE( BotSFJ_TrackNodeTolerance( 80.0f, 416.0f, 1 ), 124.8f, 0.01 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackNodeTolerance( 80.0f, 100.0f, 1 ), 80.0f );
	BOOST_CHECK_EQUAL( BotSFJ_TrackNodeTolerance( 80.0f, 2000.0f, 1 ), BOT_SFJ_TRACK_LOOSE_MAX_TOLERANCE );
	BOOST_CHECK_EQUAL( BotSFJ_TrackNodeTolerance( 16.0f, 50.0f, 1 ), BOT_SFJ_TRACK_LOOSE_MIN_TOLERANCE );

	BOOST_CHECK_EQUAL( BotSFJ_TrackNodeTimeout( 3000, 957, 0 ), 3000 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackNodeTimeout( 3000, 957, 1 ), 3414 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackNodeTimeout( 3000, 100, 1 ), 3000 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackNodeTimeout( 3000, 20000, 1 ), 15000 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackNodeTimeout( 3000, 8811, 1 ), 15000 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackNodeTimeout( 3000, 2147483647, 1 ), 15000 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackAirTimeout( 1, 3000, 8811, 1 ), 15000 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackAirTimeout( 1, 3000, 3500, 1 ), 8500 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackAirTimeout( 1, 3000, 8811, 0 ), 1500 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackAirTimeout( 0, 3000, 8811, 1 ), 1500 );

	BOOST_CHECK_EQUAL( BotSFJ_TrackSkipAhead( nearSecond, nodes, 0, 3, 2 ), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackSkipAhead( nearFirst, nodes, 0, 3, 2 ), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackSkipAhead( nearSecond, nodes, 2, 3, 2 ), 0 );

	// a 124-unit tolerance passes a landing 110 units wide of a 416-unit hop
	{
		const float from[] = { 0, 0, 0 };
		const float node[] = { 416, 0, 0 };
		const float landed[] = { 430, 110, 0 };
		BOOST_CHECK( !BotSFJ_TrackNodePassed( landed, from, node, 1, 80.0f, 64.0f ) );
		BOOST_CHECK( BotSFJ_TrackNodePassed( landed, from, node, 1,
			BotSFJ_TrackNodeTolerance( 80.0f, 416.0f, 1 ), BOT_SFJ_TRACK_LOOSE_HEIGHT ) );
	}
}

BOOST_AUTO_TEST_CASE( strafetrack_export_coverage )
{
	// fastest first: three routes from the same spot, then two elsewhere
	const float starts[] = {
		0, 0, 0,
		10, 0, 0,
		20, 0, 0,
		1000, 0, 0,
		0, 1000, 0,
	};
	unsigned char picked[5];

	BOOST_CHECK_EQUAL( BotSFJ_TrackSelectCoverage( starts, 5, 3, 192.0f, picked ), 3 );
	BOOST_CHECK( picked[0] );
	BOOST_CHECK( !picked[1] );
	BOOST_CHECK( !picked[2] );
	BOOST_CHECK( picked[3] );
	BOOST_CHECK( picked[4] );

	// remaining slots fill in speed order
	BOOST_CHECK_EQUAL( BotSFJ_TrackSelectCoverage( starts, 5, 4, 192.0f, picked ), 4 );
	BOOST_CHECK( picked[1] );
	BOOST_CHECK( !picked[2] );

	BOOST_CHECK_EQUAL( BotSFJ_TrackSelectCoverage( starts, 5, 10, 192.0f, picked ), 5 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackSelectCoverage( starts, 0, 10, 192.0f, picked ), 0 );
}

BOOST_AUTO_TEST_CASE( saber_pursuit_escape_stall )
{
	int still = 0;

	BOOST_CHECK_EQUAL( NewBotAI_PursuitJumpChance( 1, 0 ), NEWBOTAI_PURSUIT_SABER_CHANCE );
	BOOST_CHECK_EQUAL( NewBotAI_PursuitJumpChance( 0, 0 ), NEWBOTAI_PURSUIT_FORCE_CHANCE );
	BOOST_CHECK_LE( NewBotAI_PursuitJumpChance( 1, 1000 ), 35 );
	BOOST_CHECK_GE( NewBotAI_PursuitJumpChance( 0, -1000 ), 0 );

	BOOST_CHECK( NewBotAI_ShouldPursuitJump( -150.0f, 180.0f, 1, 0, 0, 1, 20, 10 ) );
	BOOST_CHECK( !NewBotAI_ShouldPursuitJump( -150.0f, 180.0f, 1, 0, 0, 1, 20, 30 ) );
	BOOST_CHECK( !NewBotAI_ShouldPursuitJump( -50.0f, 180.0f, 1, 0, 0, 1, 20, 1 ) );
	BOOST_CHECK( !NewBotAI_ShouldPursuitJump( -150.0f, 60.0f, 1, 0, 0, 1, 20, 1 ) );
	BOOST_CHECK( !NewBotAI_ShouldPursuitJump( -150.0f, 400.0f, 1, 0, 0, 1, 20, 1 ) );
	BOOST_CHECK( !NewBotAI_ShouldPursuitJump( -150.0f, 180.0f, 0, 0, 0, 1, 20, 1 ) );
	BOOST_CHECK( !NewBotAI_ShouldPursuitJump( -150.0f, 180.0f, 1, 1, 0, 1, 20, 1 ) );
	BOOST_CHECK( !NewBotAI_ShouldPursuitJump( -150.0f, 180.0f, 1, 0, 0, 0, 20, 1 ) );

	BOOST_CHECK( NewBotAI_PursuitLandingSwing( 1500, 1000, 1, 80.0f, 100.0f ) );
	BOOST_CHECK( !NewBotAI_PursuitLandingSwing( 2000, 1000, 1, 80.0f, 100.0f ) );
	BOOST_CHECK( !NewBotAI_PursuitLandingSwing( 1500, 1000, 0, 80.0f, 100.0f ) );
	BOOST_CHECK( !NewBotAI_PursuitLandingSwing( 1500, 1000, 1, 150.0f, 100.0f ) );

	BOOST_CHECK_EQUAL( NewBotAI_SaberBurstLimit( 3, 0 ), 2 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberBurstLimit( 8, 10 ), 4 );
	BOOST_CHECK( NewBotAI_SaberBurstCompleteScaled( NEWBOTAI_SABER_BURST, 2, 1, 0, 4 ) );
	BOOST_CHECK( !NewBotAI_SaberBurstCompleteScaled( NEWBOTAI_SABER_BURST, 2, 0, 1, 4 ) );
	BOOST_CHECK( NewBotAI_SaberBurstCompleteScaled( NEWBOTAI_SABER_BURST, 4, 0, 1, 4 ) );
	BOOST_CHECK( !NewBotAI_SaberBurstCompleteScaled( NEWBOTAI_SABER_BASIC, 4, 1, 1, 2 ) );

	// healthy bots back off diagonally instead of straight back...
	BOOST_CHECK_EQUAL( NewBotAI_ChooseEscapeStyle( 80, 1, 1, 0, 50 ), NEWBOTAI_ESCAPE_DIAGONAL );
	BOOST_CHECK_EQUAL( NewBotAI_ChooseEscapeStyle( 80, 1, 0, 0, 0 ), NEWBOTAI_ESCAPE_DIAGONAL );
	// ...or circle jump (35%); straight back only when no side step is allowed
	BOOST_CHECK_EQUAL( NewBotAI_ChooseEscapeStyle( 80, 1, 1, 0, 34 ), NEWBOTAI_ESCAPE_CIRCLE_JUMP );
	BOOST_CHECK_EQUAL( NewBotAI_ChooseEscapeStyle( 80, 0, 1, 0, 0 ), NEWBOTAI_ESCAPE_BACKPEDAL );
	{
		int counts[4] = { 0, 0, 0, 0 };
		int r;
		for ( r = 0; r < 100; r++ )
			counts[NewBotAI_ChooseEscapeStyle( 30, 1, 1, 0, r )]++;
		BOOST_CHECK_LE( counts[NEWBOTAI_ESCAPE_BACKPEDAL], 30 );
		BOOST_CHECK_GT( counts[NEWBOTAI_ESCAPE_DIAGONAL], 0 );
		BOOST_CHECK_GT( counts[NEWBOTAI_ESCAPE_JUMP], 0 );
		BOOST_CHECK_GT( counts[NEWBOTAI_ESCAPE_CIRCLE_JUMP], 0 );
	}
	BOOST_CHECK_EQUAL( NewBotAI_ChooseEscapeStyle( 30, 0, 0, 0, 7 ), NEWBOTAI_ESCAPE_BACKPEDAL );

	BOOST_CHECK( !NewBotAI_StallBreakDue( 1000, &still, 10.0f, 100.0f, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_StallBreakDue( 1400, &still, 10.0f, 100.0f, 1, 0 ) );
	BOOST_CHECK( NewBotAI_StallBreakDue( 1700, &still, 10.0f, 100.0f, 1, 0 ) );
	BOOST_CHECK_EQUAL( still, 0 );
	BOOST_CHECK( !NewBotAI_StallBreakDue( 1800, &still, 10.0f, 100.0f, 1, 1 ) );
	BOOST_CHECK( !NewBotAI_StallBreakDue( 2600, &still, 10.0f, 100.0f, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_StallBreakDue( 3400, &still, 200.0f, 100.0f, 1, 0 ) );
}

BOOST_AUTO_TEST_CASE( footing_smoother )
{
	int sign = 0, since = 0, active = 0, rev = 0;
	int held = 0, released = 0;

	BOOST_CHECK_EQUAL( BotFooting_HoldMs( 1 ), BOT_FOOTING_HOLD_MAX_MS );
	BOOST_CHECK_EQUAL( BotFooting_HoldMs( 5 ), BOT_FOOTING_HOLD_MIN_MS );
	BOOST_CHECK_EQUAL( BotFooting_HoldMs( 99 ), BOT_FOOTING_HOLD_MIN_MS );

	BOOST_CHECK_EQUAL( BotFooting_FilterAxis( 127, &sign, &since, &active, 1000, 200, &rev ), 127 );
	BOOST_CHECK( !rev );
	// quick reversal becomes a stop
	BOOST_CHECK_EQUAL( BotFooting_FilterAxis( -127, &sign, &since, &active, 1050, 200, &rev ), 0 );
	BOOST_CHECK( rev );
	// reversal through a zero frame is still deferred
	BOOST_CHECK_EQUAL( BotFooting_FilterAxis( 0, &sign, &since, &active, 1080, 200, &rev ), 0 );
	BOOST_CHECK_EQUAL( BotFooting_FilterAxis( -127, &sign, &since, &active, 1100, 200, &rev ), 0 );
	// same direction keeps going
	BOOST_CHECK_EQUAL( BotFooting_FilterAxis( 100, &sign, &since, &active, 1120, 200, &rev ), 100 );
	// after the hold, reversal is allowed
	BOOST_CHECK_EQUAL( BotFooting_FilterAxis( -127, &sign, &since, &active, 1210, 200, &rev ), -127 );
	BOOST_CHECK( !rev );
	// long idle forgets the direction
	BOOST_CHECK_EQUAL( BotFooting_FilterAxis( 0, &sign, &since, &active, 1500, 200, &rev ), 0 );
	BOOST_CHECK_EQUAL( BotFooting_FilterAxis( 127, &sign, &since, &active, 1510, 200, &rev ), 127 );

	BOOST_CHECK( BotFooting_FilterButton( 1, &held, &released, 0, 200 ) );
	BOOST_CHECK( !BotFooting_FilterButton( 0, &held, &released, 50, 200 ) );
	BOOST_CHECK( !BotFooting_FilterButton( 1, &held, &released, 100, 200 ) );
	BOOST_CHECK( BotFooting_FilterButton( 1, &held, &released, 260, 200 ) );
}

BOOST_AUTO_TEST_CASE( strafe_loosen_limits )
{
	BOOST_CHECK_EQUAL( BotSFJ_CorridorLinkRise( 0 ), 32.0f );
	BOOST_CHECK_EQUAL( BotSFJ_CorridorLinkRise( 1 ), 64.0f );
	BOOST_CHECK_EQUAL( BotSFJ_CorridorBaseRise( 0 ), 64.0f );
	BOOST_CHECK_EQUAL( BotSFJ_CorridorBaseRise( 1 ), 96.0f );
	BOOST_CHECK_EQUAL( BotSFJ_CorridorMinLength( 0, 1 ), 160.0f );
	BOOST_CHECK_LT( BotSFJ_CorridorMinLength( 1, 1 ), 160.0f );
	BOOST_CHECK_EQUAL( BotSFJ_CorridorMinLength( 1, 0 ), BotSFJ_CorridorMinLength( 0, 0 ) );

	// world is always acceptable
	BOOST_CHECK( BotSFJ_ArcEntityAllows( 1, 0, 1, 0 ) );
	// legacy: any non-world contact fails
	BOOST_CHECK( !BotSFJ_ArcEntityAllows( 0, 0, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_ArcEntityAllows( 0, 1, 0, 0 ) );
	// loosened: brush entities can be landed on, players only bumped
	BOOST_CHECK( BotSFJ_ArcEntityAllows( 0, 0, 1, 1 ) );
	BOOST_CHECK( !BotSFJ_ArcEntityAllows( 0, 1, 1, 1 ) );
	BOOST_CHECK( BotSFJ_ArcEntityAllows( 0, 1, 0, 1 ) );

	// endpoint stays strict even when loosened
	BOOST_CHECK( !BotSFJ_EndpointAllows( 0, 0, 100, 0, 130, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( waypoint_skip_goal_helpers )
{
	BOOST_CHECK_EQUAL( BotNav_WaypointSkipCap( -3 ), 0 );
	BOOST_CHECK_EQUAL( BotNav_WaypointSkipCap( 100 ), 100 );
	BOOST_CHECK_EQUAL( BotNav_WaypointSkipCap( 9999 ), BOT_NAV_MAX_WAYPOINT_SKIP );

	BOOST_CHECK_EQUAL( BotNav_StepsToGoal( 10, 110, 1 ), 100 );
	BOOST_CHECK_EQUAL( BotNav_StepsToGoal( 110, 10, -1 ), 100 );
	BOOST_CHECK_EQUAL( BotNav_StepsToGoal( 10, 5, 1 ), -1 );
	BOOST_CHECK_EQUAL( BotNav_StepsToGoal( 7, 7, 1 ), 0 );

	/* Recently left points, sideways points and points with no real gain are refused. */
	BOOST_CHECK( BotNav_GoalNeighborScore( 500.0f, 400.0f, 0.9f, 0 ) > 0.0f );
	BOOST_CHECK( BotNav_GoalNeighborScore( 500.0f, 400.0f, 0.9f, 1 ) < 0.0f );
	BOOST_CHECK( BotNav_GoalNeighborScore( 500.0f, 400.0f, 0.2f, 0 ) < 0.0f );
	BOOST_CHECK( BotNav_GoalNeighborScore( 500.0f, 495.0f, 1.0f, 0 ) < 0.0f );
	BOOST_CHECK( BotNav_GoalNeighborScore( 500.0f, 300.0f, 0.6f, 0 ) >
		BotNav_GoalNeighborScore( 500.0f, 450.0f, 1.0f, 0 ) );

	/* A single failed step does not reverse the trail direction. */
	BOOST_CHECK( !BotNav_SkipShouldFlip( 0, 5000 ) );
	BOOST_CHECK( !BotNav_SkipShouldFlip( 5000, 5000 + BOT_NAV_SKIP_FLIP_DELAY_MS - 1 ) );
	BOOST_CHECK( BotNav_SkipShouldFlip( 5000, 5000 + BOT_NAV_SKIP_FLIP_DELAY_MS ) );
}

BOOST_AUTO_TEST_CASE( recorded_route_preference_and_backward_strafe )
{
	/* Longer and faster routes outrank short or slow ones. */
	BOOST_CHECK( BotSFJ_TrackRouteScore( 3000.0f, 600.0f, 0, 0, 0.0f, 192.0f ) >
		BotSFJ_TrackRouteScore( 800.0f, 600.0f, 0, 0, 0.0f, 192.0f ) );
	BOOST_CHECK( BotSFJ_TrackRouteScore( 2000.0f, 800.0f, 0, 0, 0.0f, 192.0f ) >
		BotSFJ_TrackRouteScore( 2000.0f, 400.0f, 0, 0, 0.0f, 192.0f ) );
	/* Bot successes count; failures sink a route below an untried one of equal shape. */
	BOOST_CHECK( BotSFJ_TrackRouteScore( 2000.0f, 600.0f, 10, 9, 0.0f, 192.0f ) >
		BotSFJ_TrackRouteScore( 2000.0f, 600.0f, 0, 0, 0.0f, 192.0f ) );
	BOOST_CHECK( BotSFJ_TrackRouteScore( 2000.0f, 600.0f, 10, 0, 0.0f, 192.0f ) <
		BotSFJ_TrackRouteScore( 2000.0f, 600.0f, 0, 0, 0.0f, 192.0f ) );
	/* A proven long route still beats a nearer short one. */
	BOOST_CHECK( BotSFJ_TrackRouteScore( 3000.0f, 600.0f, 4, 3, 180.0f, 192.0f ) >
		BotSFJ_TrackRouteScore( 600.0f, 600.0f, 0, 0, 0.0f, 192.0f ) );
	BOOST_CHECK_EQUAL( BotSFJ_TrackRouteScore( 0.0f, 600.0f, 0, 0, 0.0f, 192.0f ), 0.0f );
	BOOST_CHECK_CLOSE( BotSFJ_TrackRouteSuccess( 0, 0 ), 0.5f, 0.001f );
	BOOST_CHECK_CLOSE( BotSFJ_TrackRouteSuccess( 2, 5 ), 0.75f, 0.001f );
	BOOST_CHECK( BotSFJ_TrackForceJumpChargeAllows( 1, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackForceJumpChargeAllows( 0, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackForceJumpChargeAllows( 1, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackForceJumpChargeAllows( 1, 1, 1 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedAllows( -1, -1, 1, 3 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedAllows( 0, 0, 1, 3 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedAllows( 1, 3, 0, 3 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedAllows( 1, 3, 1, 1 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedAllows( 1, 2, 1, 3 ) );
	BOOST_CHECK( BotSFJ_TrackEntryAllows( 1400.0f, 0.0f, 1,
		BOT_SFJ_TRACK_APPROACH_RADIUS ) );
	BOOST_CHECK( BotSFJ_TrackEntryAllows( 3000.0f, 0.0f, 1, 96.0f ) );

	/* Mirrored keys with the view turned around keep the same wish direction. */
	for ( int side = -1; side <= 1; side += 2 )
	{
		for ( int strafeOnly = 0; strafeOnly <= 1; strafeOnly++ )
		{
			int forward, right, backForward, backRight;
			BotSFJ_HalfBeatAxes( side, strafeOnly, &forward, &right );
			backForward = forward;
			backRight = right;
			BotSFJ_BackwardAxes( &backForward, &backRight );
			const float wishYaw = 30.0f;
			const float yaw = BotSFJ_ViewYawForAxes( wishYaw, forward, right ) * 0.017453292f;
			const float backYaw = BotSFJ_ViewYawForAxes( wishYaw, backForward, backRight ) * 0.017453292f;
			/* forward axis (cos, sin), right axis (sin, -cos) in Quake yaw */
			const float wx = cosf( yaw ) * forward + sinf( yaw ) * right;
			const float wy = sinf( yaw ) * forward - cosf( yaw ) * right;
			const float bx = cosf( backYaw ) * backForward + sinf( backYaw ) * backRight;
			const float by = sinf( backYaw ) * backForward - cosf( backYaw ) * backRight;
			BOOST_CHECK_SMALL( wx - bx, 0.01f );
			BOOST_CHECK_SMALL( wy - by, 0.01f );
			BOOST_CHECK( backForward <= 0 );
		}
	}
}

BOOST_AUTO_TEST_CASE( recorded_circle_start_has_bounded_reachable_approach )
{
	/* A nearer waypoint or opposite input does not constrain circle-start eligibility. */
	BOOST_CHECK( BotSFJ_TrackEntryAllows( 600.0f, 32.0f, 1, 96.0f ) );
	BOOST_CHECK( BotSFJ_TrackEntryAllows( 768.0f, 64.0f, 1, 96.0f ) );
	BOOST_CHECK( BotSFJ_TrackEntryAllows( BOT_SFJ_TRACK_APPROACH_RADIUS, 0.0f, 1, 96.0f ) );
	BOOST_CHECK( !BotSFJ_TrackEntryAllows( BOT_SFJ_TRACK_APPROACH_RADIUS + 1.0f, 0.0f, 1, 96.0f ) );
	BOOST_CHECK( BotSFJ_TrackEntryAllows( 100.0f, 256.0f, 1, 96.0f ) );
	BOOST_CHECK( BotSFJ_TrackEntryAllows( 100.0f, -256.0f, 1, 96.0f ) );
	BOOST_CHECK( !BotSFJ_TrackEntryAllows( 100.0f, 257.0f, 1, 96.0f ) );
	/* Mid-route joins retain their smaller pickup bound. */
	BOOST_CHECK( BotSFJ_TrackEntryAllows( 192.0f, 96.0f, 0, 192.0f ) );
	BOOST_CHECK( !BotSFJ_TrackEntryAllows( 193.0f, 0.0f, 0, 192.0f ) );
	BOOST_CHECK( !BotSFJ_TrackEntryAllows( -1.0f, 0.0f, 1, 96.0f ) );
	BOOST_CHECK( !BotSFJ_TrackEntryAllows( INFINITY, 0.0f, 1, 96.0f ) );
	BOOST_CHECK( !BotSFJ_TrackEntryAllows( 10.0f, NAN, 1, 96.0f ) );
}

BOOST_AUTO_TEST_CASE( recorded_route_owns_incidental_navigation_not_required_interactions )
{
	BOOST_CHECK( BotSFJ_TrackIgnoresNavigation( 1, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackIgnoresNavigation( 0, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackIgnoresNavigation( 1, 1 ) );
	/* Ownership never suppresses hard engine/use conflicts. */
	BOOST_CHECK( BotSFJ_ConflictBlocks( BOT_SFJ_CONFLICT_HARD, BOT_SFJ_PHASE_PREPARE ) );
	BOOST_CHECK( BotSFJ_ConflictBlocks( BOT_SFJ_CONFLICT_HARD, BOT_SFJ_PHASE_AIR ) );
	BOOST_CHECK( BotSFJ_UseIsConflict( 1, 0, 0 ) );
	BOOST_CHECK( BotSFJ_UseIsConflict( 0, 1, 0 ) );
}

BOOST_AUTO_TEST_CASE( loosened_roll_pauses_only_running_chain_without_input_ownership )
{
	BOOST_CHECK( BotSFJ_RollPauseAllows( 1, 1, 1, 0, 500 ) );
	BOOST_CHECK( !BotSFJ_RollPauseAllows( 0, 1, 1, 0, 500 ) );
	BOOST_CHECK( !BotSFJ_RollPauseAllows( 1, 0, 1, 0, 500 ) );
	BOOST_CHECK( !BotSFJ_RollPauseAllows( 1, 1, 0, 0, 500 ) );
	BOOST_CHECK( !BotSFJ_RollPauseAllows( 1, 1, 1, 1, 500 ) );
	BOOST_CHECK( BotSFJ_RollPauseAllows( 1, 1, 1, 0, 1500 ) );
	BOOST_CHECK( !BotSFJ_RollPauseAllows( 1, 1, 1, 0, 1501 ) );
	BOOST_CHECK( !BotSFJ_RollPauseAllows( 1, 1, 1, 0, -1 ) );
}

BOOST_AUTO_TEST_CASE( recorded_route_wall_recovery_and_retry_are_bounded )
{
	int retryUntil[BOT_SFJ_MAX_TRACK_ROUTES] = { 0 };

	BOOST_CHECK( BotSFJ_TrackRecoveryAllows( 1, 2, 1, 200, 3000 ) );
	BOOST_CHECK( !BotSFJ_TrackRecoveryAllows( 0, 2, 1, 200, 3000 ) );
	BOOST_CHECK( !BotSFJ_TrackRecoveryAllows( 1, 0, 1, 200, 3000 ) );
	BOOST_CHECK( !BotSFJ_TrackRecoveryAllows( 1, 2, 0, 200, 3000 ) );
	BOOST_CHECK( !BotSFJ_TrackRecoveryAllows( 1, 2, 1, 3000, 3000 ) );
	BOOST_CHECK( !BotSFJ_TrackRecoveryAllows( 1, 2, 1, -1, 3000 ) );
	BotSFJ_DelayTrackRetry( 1, retryUntil, 1000 );
	BOOST_CHECK( !BotSFJ_TrackRetryAllows( 1, retryUntil, 5999 ) );
	BOOST_CHECK( BotSFJ_TrackRetryAllows( 1, retryUntil, 6000 ) );
	BOOST_CHECK( BotSFJ_TrackRetryAllows( 2, retryUntil, 5999 ) );
	/* Loosened landing recovery does not relax terminal endpoint or landing slope. */
	BOOST_CHECK( !BotSFJ_EndpointAllows( 0, 0, 100, 0, 250, 0, 96 ) );
	BOOST_CHECK( !BotSFJ_ChainLandingAllows( 1, 0, 0.6f, 1.0f ) );
}

BOOST_AUTO_TEST_CASE( recorded_route_cooldowns_survive_alternating_failures_and_reset_on_reload )
{
	int retryUntil[BOT_SFJ_MAX_TRACK_ROUTES] = { 0 };
	BotSFJ_DelayTrackRetry( 0, retryUntil, 1000 );
	BotSFJ_DelayTrackRetry( 1, retryUntil, 1500 );
	BOOST_CHECK( !BotSFJ_TrackRetryAllows( 0, retryUntil, 1600 ) );
	BOOST_CHECK( !BotSFJ_TrackRetryAllows( 1, retryUntil, 1600 ) );
	BOOST_CHECK( BotSFJ_TrackRetryAllows( 2, retryUntil, 1600 ) );
	BOOST_CHECK( BotSFJ_TrackRetryAllows( 0, retryUntil, 6000 ) );
	BOOST_CHECK( !BotSFJ_TrackRetryAllows( 1, retryUntil, 6000 ) );
	BOOST_CHECK( BotSFJ_TrackRetryAllows( 1, retryUntil, 6500 ) );
	BotSFJ_DelayTrackRetry( BOT_SFJ_MAX_TRACK_ROUTES - 1, retryUntil, 2000 );
	BOOST_CHECK( !BotSFJ_TrackRetryAllows( BOT_SFJ_MAX_TRACK_ROUTES - 1, retryUntil, 2001 ) );
	BOOST_CHECK( !BotSFJ_TrackRetryAllows( -1, retryUntil, 2001 ) );
	BOOST_CHECK( !BotSFJ_TrackRetryAllows( BOT_SFJ_MAX_TRACK_ROUTES, retryUntil, 2001 ) );
	BotSFJ_ClearTrackRetries( retryUntil );
	for ( int i = 0; i < BOT_SFJ_MAX_TRACK_ROUTES; i++ )
		BOOST_CHECK( BotSFJ_TrackRetryAllows( i, retryUntil, 2001 ) );
}

BOOST_AUTO_TEST_CASE( recorded_route_stats_skip_header_and_inter_record_newlines )
{
	const char *text = "botroute_stats 2\n"
		"1 2 3 4 5 6 10 7 2 1 3000.0 5000 3000000.0 3500000.0\n"
		"\r\n \t7 8 9 10 11 12 4 2 1 1 1200.0 3000 1200000.0 1500000.0\n";
	const char header[] = "botroute_stats 2";
	text += sizeof( header ) - 1;
	for ( int row = 0; row < 2; row++ )
	{
		text = BotSFJ_SkipStatsRecordWhitespace( text );
		double values[14];
		for ( int column = 0; column < 14; column++ )
		{
			/* Model the engine parser's refusal to cross a newline inside a row. */
			while ( *text == ' ' || *text == '\t' )
				text++;
			BOOST_REQUIRE( *text && *text != '\n' && *text != '\r' );
			char *end;
			values[column] = std::strtod( text, &end );
			BOOST_REQUIRE( end != text );
			text = end;
		}
		BOOST_CHECK_EQUAL( values[0], row ? 7 : 1 );
		BOOST_CHECK_EQUAL( values[6], row ? 4 : 10 );
		BOOST_CHECK_EQUAL( values[10], row ? 1200 : 3000 );
	}
	BOOST_CHECK_EQUAL( *BotSFJ_SkipStatsRecordWhitespace( text ), '\0' );
	const char *legacy = BotSFJ_SkipStatsRecordWhitespace( "\n\r\t 1 2 3 4 5 6 10 7\n" );
	BOOST_CHECK_EQUAL( *legacy, '1' );
	BOOST_CHECK( !BotSFJ_SkipStatsRecordWhitespace( NULL ) );
}

BOOST_AUTO_TEST_CASE( recorded_route_actual_performance_beats_recorded_speed_alone )
{
	const float fast = BotSFJ_TrackPerformance( 3000.0f, 5000.0f, 3000000.0f, 3000000.0f );
	const float stalled = BotSFJ_TrackPerformance( 300.0f, 5000.0f, 300000.0f, 3000000.0f );
	const float lostSpeed = BotSFJ_TrackPerformance( 3000.0f, 5000.0f, 1000000.0f, 3000000.0f );
	BOOST_CHECK( fast > stalled );
	BOOST_CHECK( fast > lostSpeed );
	BOOST_CHECK_EQUAL( BotSFJ_TrackPerformance( 0, 0, 0, 0 ), 1.0f );
	BOOST_CHECK_EQUAL( BotSFJ_TrackPerformance( NAN, 100, 0, 0 ), 1.0f );
	BOOST_CHECK_EQUAL( BotSFJ_TrackPerformance( 100, INFINITY, 0, 0 ), 1.0f );
	BOOST_CHECK( BotSFJ_TrackSampleAllows( 100, 60, 600 ) );
	BOOST_CHECK( !BotSFJ_TrackSampleAllows( 100, 2000, 600 ) );
	BOOST_CHECK( !BotSFJ_TrackSampleAllows( 1001, 60, 600 ) );
	BOOST_CHECK( !BotSFJ_TrackSampleAllows( 0, 0, 600 ) );
	BOOST_CHECK( !BotSFJ_TrackSampleAllows( 100, NAN, 600 ) );
	BOOST_CHECK( !BotSFJ_TrackSampleAllows( 100, 60, INFINITY ) );
	BOOST_CHECK_EQUAL( BotSFJ_TrackMeasuredDuration( 1, 1000, 5000 ), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackMeasuredDuration( 0, 5000, 6000 ), 1000 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackMeasuredDuration( 0, 6000, 6000 ), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackMeasuredDuration( 0, 6000, 5000 ), 0 );
	/* A rejected, trace-blocked takeoff teaches a failure before real contact. */
	BOOST_CHECK( BotSFJ_TrackBlockedFailure( 0, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackBlockedFailure( 1, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackBlockedFailure( 0, 0 ) );
	/* Three interrupted runs leave one completion and one actual failed attempt. */
	BOOST_CHECK_EQUAL( BotSFJ_TrackResolvedAttempts( 5, 1, 3 ), 2 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackResolvedAttempts( 5, 1, 0 ), 5 );
	BOOST_CHECK_EQUAL( BotSFJ_TrackResolvedAttempts( 5, 1, 8 ), 1 );
	/* Untried routes retain a positive score, instead of being permanently excluded. */
	BOOST_CHECK( BotSFJ_TrackRouteScore( 1000, 600, 0, 0, 600, 768 ) > 0.0f );
}

BOOST_AUTO_TEST_CASE( backward_boolean_always_applies_to_eligible_retreats )
{
	BOOST_CHECK( !BotSFJ_BackwardRouteEscape( 1, 0 ) );
	for (int attempt = 0; attempt < 100; ++attempt)
		BOOST_CHECK( BotSFJ_BackwardRouteEscape( 1, 1 ) );
}

BOOST_AUTO_TEST_CASE( retreat_routes_prioritize_enemy_separation_over_route_length )
{
	const float position[3] = {0, 0, 0}, enemy[3] = {100, 0, 0};
	const float away[3] = {-100, 0, 0}, toward[3] = {100, 0, 0};
	const float lateral[3] = {0, 100, 0}, diagonal[3] = {-100, 100, 100};
	BOOST_CHECK( BotSFJ_EscapeEntryAway( position, away, enemy ) );
	BOOST_CHECK( BotSFJ_EscapeEntryAway( position, diagonal, enemy ) );
	BOOST_CHECK( !BotSFJ_EscapeEntryAway( position, toward, enemy ) );
	BOOST_CHECK( !BotSFJ_EscapeEntryAway( position, lateral, enemy ) );
	BOOST_CHECK( !BotSFJ_EscapeEntryAway( position, position, enemy ) );
	BOOST_CHECK( !BotSFJ_EscapeEntryAway( position, away, position ) );
	const float directEscape = BotSFJ_EscapeRouteScore( 500, 1100, 700 );
	const float longDetour = BotSFJ_EscapeRouteScore( 500, 750, 2000 );
	BOOST_CHECK_GT( directEscape, 0 );
	BOOST_CHECK_GT( directEscape, longDetour );
	BOOST_CHECK_GT( BotSFJ_EscapeRouteScore( 500, 1500, 700 ), directEscape );
	BOOST_CHECK_LT( BotSFJ_EscapeRouteScore( 500, 400, 0 ), 0 );
	BOOST_CHECK_LT( BotSFJ_EscapeRouteScore( 500, 500, 0 ), 0 );
	BOOST_CHECK_LT( BotSFJ_EscapeRouteScore( 500, 627, 0 ), 0 );
	BOOST_CHECK_GT( BotSFJ_EscapeRouteScore( 500, 628, 0 ), 0 );
	/* A cached successor stops qualifying when the enemy moves closer to its end. */
	BOOST_CHECK_LT( BotSFJ_EscapeRouteScore( 900, 800, 0 ), 0 );
	BOOST_CHECK_LT( BotSFJ_EscapeRouteScore( 500, INFINITY, 0 ), 0 );
	BOOST_CHECK_LT( BotSFJ_EscapeRouteScore( NAN, 800, 0 ), 0 );
	BOOST_CHECK_LT( BotSFJ_EscapeRouteScore( 500, 800, -1 ), 0 );
}

BOOST_AUTO_TEST_CASE( saber_only_sweeps_and_low_health )
{
	/* Yellow 2-4 and staff 3-6 planned sweeps; other stances keep the link roll. */
	BOOST_CHECK_EQUAL( NewBotAI_SweepChainTarget( NEWBOTAI_STANCE_MEDIUM, 1 ), 2 );
	BOOST_CHECK_EQUAL( NewBotAI_SweepChainTarget( NEWBOTAI_STANCE_MEDIUM, 100 ), 4 );
	BOOST_CHECK_EQUAL( NewBotAI_SweepChainTarget( NEWBOTAI_STANCE_STAFF, 1 ), 3 );
	BOOST_CHECK_EQUAL( NewBotAI_SweepChainTarget( NEWBOTAI_STANCE_STAFF, 100 ), 6 );
	BOOST_CHECK_EQUAL( NewBotAI_SweepChainTarget( 3, 50 ), 0 );
	BOOST_CHECK( NewBotAI_SweepChainForceLink( 1, 3, 90.0f ) );
	BOOST_CHECK( !NewBotAI_SweepChainForceLink( 3, 3, 90.0f ) );
	BOOST_CHECK( !NewBotAI_SweepChainForceLink( 1, 3, 130.0f ) );
	BOOST_CHECK( !NewBotAI_SweepChainForceLink( 1, 0, 90.0f ) );
	BOOST_CHECK_CLOSE( NewBotAI_SweepStanceFanBias( 50.0f, NEWBOTAI_STANCE_STAFF ), 70.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SweepStanceFanBias( 90.0f, NEWBOTAI_STANCE_MEDIUM ), 100.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SweepStanceFanBias( 50.0f, 3 ), 50.0f, 0.001f );
	BOOST_CHECK_EQUAL( NewBotAI_SweepStanceFanBias( 0.0f, NEWBOTAI_STANCE_STAFF ), 0.0f );

	/* Back off only from 90-120u; closer, step in or hold; never retreat beyond reach. */
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberOnlySweepResponse( 130.0f, 0, 0, 1 ), NEWBOTAI_SWING_DODGE_NONE );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberOnlySweepResponse( 100.0f, 0, 0, 1 ), NEWBOTAI_SWING_DODGE_LATERAL );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberOnlySweepResponse( 75.0f, 0, 0, 1 ), NEWBOTAI_SWING_DODGE_ADVANCE );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberOnlySweepResponse( 75.0f, 0, 0, 100 ), NEWBOTAI_SWING_DODGE_NONE );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberOnlySweepResponse( 40.0f, 0, 0, 70 ), NEWBOTAI_SWING_DODGE_ADVANCE );
	BOOST_CHECK_EQUAL( NewBotAI_GetSaberOnlySweepResponse( 40.0f, 20, 5, 1 ), NEWBOTAI_SWING_DODGE_BACKPEDAL );
	for ( int roll = 1; roll <= 100; roll++ )
		BOOST_CHECK( NewBotAI_GetSaberOnlySweepResponse( 80.0f, 0, 0, roll ) != NEWBOTAI_SWING_DODGE_BACKPEDAL );

	/* Punish in the gap after the swing, once. */
	BOOST_CHECK( NewBotAI_SweepPunishReady( 100, 90.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_SweepPunishReady( 100, 90.0f, 1 ) );
	BOOST_CHECK( !NewBotAI_SweepPunishReady( 400, 90.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_SweepPunishReady( 100, 140.0f, 0 ) );

	/* Enemy chain tracking and holding off a sweeper just outside reach. */
	BOOST_CHECK_EQUAL( NewBotAI_EnemySweepChainCount( 1, 100 ), 2 );
	BOOST_CHECK_EQUAL( NewBotAI_EnemySweepChainCount( 3, 900 ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_EnemySweepChainCount( 3, -1 ), 1 );
	BOOST_CHECK( NewBotAI_ShouldHoldOffSweeper( 2, 1, 150.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldHoldOffSweeper( 1, 1, 150.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldHoldOffSweeper( 2, 1, 100.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldHoldOffSweeper( 2, 0, 150.0f ) );

	/* Low health changes escape style only outside saber-only play. */
	BOOST_CHECK_EQUAL( NewBotAI_ChooseEscapeStyle( NewBotAI_EscapeHealthFor( 20, 1 ), 1, 1, 0, 60 ),
		NEWBOTAI_ESCAPE_DIAGONAL );
	BOOST_CHECK_EQUAL( NewBotAI_EscapeHealthFor( 20, 0 ), 20 );
}

BOOST_AUTO_TEST_CASE( saber_footing_whiff_bait_and_reset_backoff )
{
	newbotai_saber_tactic_context_t context = tuning::MakeSaberDuelContext( 120.0f );
	int ms;

	context.enemyAttacking = 1;
	BOOST_CHECK( NewBotAI_SaberIsWhiffBait( context ) );
	context.enemyDistance = 80.0f;
	BOOST_CHECK( !NewBotAI_SaberIsWhiffBait( context ) );
	context.enemyDistance = 170.0f;
	BOOST_CHECK( !NewBotAI_SaberIsWhiffBait( context ) );
	context.enemyDistance = 120.0f;
	context.enemyVulnerable = 1;
	BOOST_CHECK( !NewBotAI_SaberIsWhiffBait( context ) );

	// airborne keeps the old rule
	BOOST_CHECK( NewBotAI_SaberResetBacksOff( 0, 0, 150.0f, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberResetBacksOff( 0, 1, 300.0f, 0, 0, 0 ) );
	// grounded: only inside real reach or against a live swing
	BOOST_CHECK( NewBotAI_SaberResetBacksOff( 1, 0, 90.0f, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberResetBacksOff( 1, 0, 120.0f, 0, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberResetBacksOff( 1, 0, 120.0f, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberResetBacksOff( 1, 0, 150.0f, 1, 1, 0 ) );
	BOOST_CHECK( NewBotAI_SaberResetBacksOff( 1, 0, 150.0f, 0, 0, 1 ) );

	ms = NewBotAI_SaberIdleStrafeFlipMs( 10, 0 );
	BOOST_CHECK_EQUAL( ms, 280 );
	BOOST_CHECK_GT( NewBotAI_SaberIdleStrafeFlipMs( 1, 0 ), ms );
	BOOST_CHECK_LT( NewBotAI_SaberIdleStrafeFlipMs( 10, 359 ), 640 );
	BOOST_CHECK( NewBotAI_SaberIdleStrafeFlipDue( 1000, 900, 1, 0, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberIdleStrafeFlipDue( 1000, 900, 0, 0, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberIdleStrafeFlipDue( 1000, 900, 1, 1, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberIdleStrafeFlipDue( 1000, 900, 1, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberIdleStrafeFlipDue( 800, 900, 1, 0, 1 ) );
}

BOOST_AUTO_TEST_CASE( fresh_swing_waits_for_the_enemy_swing_punish_window )
{
	newbotai_saber_tactic_context_t context = bot_ai::tuning::MakeSaberDuelContext( 80.0f );
	context.enemySwingTimingKnown = 1;
	context.msSinceEnemySwingStart = 150;
	BOOST_CHECK( NewBotAI_SaberEnemySwingTimingBlocksStart( 150, 80.0f ) );
	BOOST_CHECK( !NewBotAI_SaberEnemySwingTimingBlocksStart( 150, 40.0f ) );
	BOOST_CHECK( !NewBotAI_SaberEnemySwingTimingBlocksStart( NEWBOTAI_SABER_ENEMY_SWING_HOLD_MS, 80.0f ) );
	BOOST_CHECK( !NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_ATTACK ) );
	BOOST_CHECK( !NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_STEP_IN ) );
	BOOST_CHECK( NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_ADVANCE ) );
	context.msSinceEnemySwingStart = 500;
	BOOST_CHECK( NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_ATTACK ) );
	context.msSinceEnemySwingStart = 150;
	context.enemyVulnerable = 1;
	BOOST_CHECK( NewBotAI_SaberFreshSwingWindowAllows( context, NEWBOTAI_SABER_TACTIC_ATTACK ) );
	BOOST_CHECK_EQUAL( NewBotAI_SaberRecoveryForward( 1 ), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberRecoveryForward( 0 ), 1 );
}

BOOST_AUTO_TEST_CASE( single_saber_horizontal_yaw_follows_the_human_profile )
{
	// R2L (direction -1) turns with the blade; L2R stays near the target; red R2L is damped.
	BOOST_CHECK_EQUAL( NewBotAI_SaberHumanYawProfile( -1, 2, 0 ), 0.0f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberHumanYawProfile( -1, 2, 198 ), 20.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberHumanYawProfile( -1, 2, 99 ), 13.5f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberHumanYawProfile( -1, 2, 5000 ), 15.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberHumanYawProfile( -1, 3, 198 ), 6.0f, 0.001f );
	BOOST_CHECK( fabsf( NewBotAI_SaberHumanYawProfile( 1, 2, 132 ) ) <= 8.0f );
	BOOST_CHECK_GT( NewBotAI_SaberHumanYawProfile( 1, 2, 300 ), 0.0f );
	BOOST_CHECK_EQUAL( NewBotAI_SaberHumanYawProfile( -1, 7, 198 ), 0.0f );
	BOOST_CHECK_EQUAL( NewBotAI_SaberHumanYawProfile( 0, 2, 198 ), 0.0f );
	// A view lagging 25 degrees behind the enemy is pulled back before the profile applies.
	BOOST_CHECK_CLOSE( NewBotAI_SaberLagCorrectedOffset( 10.0f, 25.0f ), -15.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberLagCorrectedOffset( 0.0f, -90.0f ), NEWBOTAI_SABER_LAG_CORRECTION_MAX, 0.001f );
}

BOOST_AUTO_TEST_CASE( force_reactions_follow_human_timings )
{
	BOOST_CHECK( !NewBotAI_CounterPTKPullReady( 500, 1, 200.0f, 0 ) );
	BOOST_CHECK( NewBotAI_CounterPTKPullReady( 900, 1, 200.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_CounterPTKPullReady( 900, 0, 200.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_CounterPTKPullReady( 900, 1, 500.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_CounterPTKPullReady( 900, 1, 200.0f, 1 ) );
	BOOST_CHECK( !NewBotAI_CounterPTKPullReady( 1200, 1, 200.0f, 0 ) );
	BOOST_CHECK( NewBotAI_PostKickEscapeApplies( 600, 25, 150.0f ) );
	BOOST_CHECK( !NewBotAI_PostKickEscapeApplies( 600, 10, 150.0f ) );
	BOOST_CHECK( !NewBotAI_PostKickEscapeApplies( 2000, 25, 150.0f ) );
	BOOST_CHECK( !NewBotAI_PostKickEscapeApplies( 600, 25, 400.0f ) );
	BOOST_CHECK( NewBotAI_PreferPullVsSaberThrow( 1, 1, 300.0f ) );
	BOOST_CHECK( !NewBotAI_PreferPullVsSaberThrow( 0, 1, 300.0f ) );
	BOOST_CHECK( !NewBotAI_PreferPullVsSaberThrow( 1, 0, 300.0f ) );
}

BOOST_AUTO_TEST_CASE( failed_routes_yield_to_better_similar_routes )
{
	BOOST_CHECK( BotSFJ_RoutesSimilar( 100.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_RoutesSimilar( 200.0f, 100.0f ) );
	BOOST_CHECK( !BotSFJ_RoutesSimilar( 100.0f, 300.0f ) );
	// One failure, death or collision on the last attempt marks a route failed.
	BOOST_CHECK( BotSFJ_RouteOutcomeFailed( -1, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_RouteOutcomeFailed( 1, 1, 3 ) );
	BOOST_CHECK( BotSFJ_RouteOutcomeFailed( 0, 1, 0 ) );
	BOOST_CHECK( BotSFJ_RouteOutcomeFailed( 0, 0, 1 ) );
	BOOST_CHECK( !BotSFJ_RouteOutcomeFailed( 0, 0, 0 ) );
	// A clean route is never displaced; a failed one yields to an untried or clean one.
	BOOST_CHECK( !BotSFJ_SimilarRouteBetter( 0, 0, 5, 0.8f, 500.0f, 1, 0, 9, 0.9f, 600.0f ) );
	BOOST_CHECK( BotSFJ_SimilarRouteBetter( 1, 0, 9, 0.9f, 600.0f, 0, 0, 0, 0.5f, 300.0f ) );
	// Both failed: fewer deaths, then more completed hops, then completion rate, then speed.
	BOOST_CHECK( BotSFJ_SimilarRouteBetter( 1, 1, 9, 0.9f, 600.0f, 1, 0, 1, 0.1f, 100.0f ) );
	BOOST_CHECK( BotSFJ_SimilarRouteBetter( 1, 0, 3, 0.9f, 600.0f, 1, 0, 6, 0.1f, 100.0f ) );
	BOOST_CHECK( BotSFJ_SimilarRouteBetter( 1, 0, 3, 0.4f, 600.0f, 1, 0, 3, 0.6f, 100.0f ) );
	BOOST_CHECK( BotSFJ_SimilarRouteBetter( 1, 0, 3, 0.5f, 400.0f, 1, 0, 3, 0.5f, 500.0f ) );
	BOOST_CHECK( !BotSFJ_SimilarRouteBetter( 1, 0, 3, 0.5f, 500.0f, 1, 0, 3, 0.5f, 500.0f ) );
}

BOOST_AUTO_TEST_CASE( weak_stance_guard_covers_every_t2b_press )
{
	int forward, right;
	// W-only, S-only (no backstab) and neutral presses all get a side
	forward = 1; right = 0;
	BOOST_CHECK( NewBotAI_SaberWeakVerticalGuard( 1, 0, -1, &forward, &right ) );
	BOOST_CHECK_EQUAL( right, -1 );
	forward = -1; right = 0;
	BOOST_CHECK( NewBotAI_SaberWeakVerticalGuard( 1, 0, 1, &forward, &right ) );
	BOOST_CHECK_EQUAL( right, 1 );
	forward = 0; right = 0;
	BOOST_CHECK( NewBotAI_SaberWeakVerticalGuard( 1, 0, 1, &forward, &right ) );
	BOOST_CHECK_EQUAL( right, 1 );
	// backstab, red stance and existing side input are left alone
	forward = -1; right = 0;
	BOOST_CHECK( !NewBotAI_SaberWeakVerticalGuard( 1, 1, 1, &forward, &right ) );
	BOOST_CHECK_EQUAL( right, 0 );
	forward = 1; right = 0;
	BOOST_CHECK( !NewBotAI_SaberWeakVerticalGuard( 0, 0, 1, &forward, &right ) );
	forward = 1; right = -1;
	BOOST_CHECK( !NewBotAI_SaberWeakVerticalGuard( 1, 0, 1, &forward, &right ) );
	BOOST_CHECK_EQUAL( right, -1 );
	// no-strafe fallback then weak-vertical avoidance (controller order) never leaves W-only
	forward = 0; right = 1;
	NewBotAI_SaberNoStrafeFallback( 1, 0, &forward, &right );
	NewBotAI_SaberAvoidWeakVertical( 1, -1, &forward, &right );
	BOOST_CHECK_EQUAL( forward, 1 );
	BOOST_CHECK_EQUAL( right, -1 );
}

BOOST_AUTO_TEST_CASE( weak_stances_never_select_vertical )
{
	int forward = 1, right = 0;
	BOOST_CHECK( NewBotAI_SaberAvoidWeakVertical( 1, -1, &forward, &right ) );
	BOOST_CHECK_EQUAL( forward, 1 );
	BOOST_CHECK_EQUAL( right, -1 );

	forward = 1; right = 0;
	BOOST_CHECK( !NewBotAI_SaberAvoidWeakVertical( 0, 1, &forward, &right ) );
	BOOST_CHECK_EQUAL( right, 0 );

	forward = 0; right = 1;
	BOOST_CHECK( !NewBotAI_SaberAvoidWeakVertical( 1, -1, &forward, &right ) );
	BOOST_CHECK_EQUAL( right, 1 );

	{
		newbotai_saber_tactic_context_t context = tuning::MakeSaberDuelContext( 60.0f );
		context.enemyVulnerable = 1;
		context.weakVerticalStance = 1;
		BOOST_CHECK( NewBotAI_SaberSequenceAllowed( context, 0 ) );
		BOOST_CHECK( NewBotAI_SaberSequenceAllowed( context, 4 ) );
		BOOST_CHECK( !NewBotAI_SaberSequenceAllowed( context, 2 ) );
		BOOST_CHECK( !NewBotAI_SaberSequenceAllowed( context, 8 ) );
		context.weakVerticalStance = 0;
		BOOST_CHECK( NewBotAI_SaberSequenceAllowed( context, 8 ) );
	}

	// Every family/stage the planner can choose stays off T2B for blue/yellow.
	for (int family = 0; family <= NEWBOTAI_SABER_BURST; family++)
	{
		for (int stage = 0; stage < 6; stage++)
		{
			newbotai_saber_tactic_context_t context = tuning::MakeSaberDuelContext( 60.0f );
			newbotai_saber_command_t command;
			context.fanStance = 1;
			context.weakVerticalStance = 1;
			command = NewBotAI_PlanSaberCommand( context, NEWBOTAI_SABER_TACTIC_ATTACK,
				(newbotai_saber_family_t)family, stage, 1, 1, 1, 1, 0 );
			if (command.attack)
				BOOST_CHECK( !(command.forward > 0 && command.right == 0) );
		}
	}
}

BOOST_AUTO_TEST_CASE( circle_jump_escape )
{
	int f, r, j;

	// A/D start: pure strafe first, the view only turns after the sideways start
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeYawOffset( 50, 1, 0, 0 ), 0.0f );
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeYawOffset( 200, 1, 0, 0 ), -NEWBOTAI_CIRCLE_TURN_DEG );
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeYawOffset( 200, -1, 0, 0 ), NEWBOTAI_CIRCLE_TURN_DEG );
	// in the air the last hop turns back toward the opponent; a chain keeps the heading
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeYawOffset( 600, 1, 1, 0 ), -NEWBOTAI_CIRCLE_AIR_DEG );
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeYawOffset( 600, 1, 1, 1 ), -NEWBOTAI_CIRCLE_TURN_DEG );

	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeInputs( 50, 0.0f, 1, -1, 1, 0, 100, &f, &r, &j ), 1 );
	BOOST_CHECK( f == 0 && r == 1 && j == 0 );
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeInputs( 200, 25.0f, 1, -1, -1, 0, 100, &f, &r, &j ), 1 );
	BOOST_CHECK( f == 1 && r == -1 && j == 0 );
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeInputs( 250, 45.0f, 1, -1, 1, 0, 100, &f, &r, &j ), 1 );
	BOOST_CHECK( f == 1 && r == 1 && j == 1 );
	// never managed to take off: give up
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeInputs( 950, 10.0f, 1, -1, 1, 0, 100, &f, &r, &j ), 0 );
	// in the air without a chain: air-strafe only, no W into the opponent
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeInputs( 600, 30.0f, 0, 300, 1, 0, 150, &f, &r, &j ), 1 );
	BOOST_CHECK( f == 0 && r == 1 && j == 0 );
	// saber-only (no hops): landing ends the escape so the bot re-engages
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeInputs( 900, 30.0f, 1, 400, 1, 0, 150, &f, &r, &j ), 0 );
	// force duel chain hop while the enemy is still close
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeInputs( 900, 70.0f, 1, 400, 1, 2, 150, &f, &r, &j ), 2 );
	BOOST_CHECK( f == 1 && r == 1 && j == 1 );
	// already far enough: stop chaining
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeInputs( 900, 70.0f, 1, 400, 1, 2, 300, &f, &r, &j ), 0 );

	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeChainHops( 1, 100 ), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeChainHops( 1, 5 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeInputs( 900, 70.0f, 1, 400, 1,
		NewBotAI_CircleEscapeChainHops(1, 100), 150, &f, &r, &j ), 2 );
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeInputs( 1300, 30.0f, 1, 400, 1,
		0, 150, &f, &r, &j ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeChainHops( 0, 5 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_CircleEscapeChainHops( 0, 50 ), NEWBOTAI_CIRCLE_FORCE_CHAIN_HOPS );
}

BOOST_AUTO_TEST_CASE( route_soak_yields_to_humans_as_configured )
{
	BOOST_CHECK( !BotSFJ_RouteSoakEnabled( 1, 0, 0 ) );
	BOOST_CHECK( BotSFJ_RouteSoakEnabled( 2, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_RouteSoakEnabled( 2, 1, 0 ) );
	BOOST_CHECK( BotSFJ_RouteSoakEnabled( 3, 0, 0 ) );
	BOOST_CHECK( BotSFJ_RouteSoakEnabled( 3, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_RouteSoakEnabled( 3, 1, 1 ) );
	BOOST_CHECK( !BotSFJ_RouteSoakEnabled( 4, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( post_flipkick_route_window_requires_the_same_attacker_and_no_new_hit )
{
	BOOST_CHECK( BotSFJ_PostKickRetreatWindow( 0, 1, 0 ) );
	BOOST_CHECK( BotSFJ_PostKickRetreatWindow( 1200, 1, 0 ) );
	BOOST_CHECK( BotSFJ_PostKickRetreatWindow( 1600, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_PostKickRetreatWindow( 1601, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_PostKickRetreatWindow( -1, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_PostKickRetreatWindow( 100, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_PostKickRetreatWindow( 100, 1, 1 ) );
	BOOST_CHECK( BotSFJ_PostKickFallbackHopAllowed(1, 1, 0, 0, 0) );
	BOOST_CHECK( BotSFJ_PostKickFallbackHopAllowed(1, 1, 0, 1, 0) );
	BOOST_CHECK( !BotSFJ_PostKickFallbackHopAllowed(1, 1, 0, 2, 0) );
	BOOST_CHECK( !BotSFJ_PostKickFallbackHopAllowed(1, 1, 1, 0, 0) );
	BOOST_CHECK( !BotSFJ_PostKickFallbackHopAllowed(1, 1, 0, 0, 1) );
	BOOST_CHECK_GT(BotSFJ_VerticalWallRunPriority(1, 1, 0, 1),
		BotSFJ_VerticalWallRunPriority(0, 0, 1, 0));
}

BOOST_AUTO_TEST_CASE( saber_throw_range_antidrain_and_retreat )
{
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowMaxRange( 0.0f, 3 ), NEWBOTAI_THROW_BASE_MAX_RANGE );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowMaxRange( 100.0f, 1 ), NEWBOTAI_THROW_BASE_MAX_RANGE );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowMaxRange( 100.0f, 3 ), NEWBOTAI_THROW_LONG_MAX_RANGE );
	BOOST_CHECK_CLOSE( NewBotAI_SaberThrowMaxRange( 50.0f, 2 ), 520.0f, 0.01f );

	BOOST_CHECK_GT( NewBotAI_SaberThrowTargetMotionBonus( -50.0f, 40.0f ), 0 );
	BOOST_CHECK_LT( NewBotAI_SaberThrowTargetMotionBonus( 30.0f, 120.0f ), 0 );
	BOOST_CHECK_LT( NewBotAI_SaberThrowTargetMotionBonus( 0.0f, -120.0f ), 0 );

	// dump only when the throw leaves < 10 FP, aggression leads and nothing is on top of us
	BOOST_CHECK( NewBotAI_SaberThrowAntiDrainDump( 40, 40, 1, 1, 1, 0.3f, 0, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowAntiDrainDump( 20, 40, 1, 1, 1, 0.3f, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowAntiDrainDump( 60, 40, 1, 1, 1, 0.3f, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowAntiDrainDump( 15, 40, 1, 1, 1, 0.3f, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowAntiDrainDump( 40, 40, 1, 1, 1, 0.0f, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowAntiDrainDump( 40, 40, 1, 1, 1, 0.3f, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowAntiDrainDump( 40, 40, 0, 1, 1, 0.3f, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowAntiDrainDump( 40, 40, 1, 0, 1, 0.3f, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowAntiDrainDump( 40, 40, 1, 1, 0, 0.3f, 0, 0 ) );
	// Already 20+ HP+AP ahead: keep the force (bots dumping while ahead netted -20.5).
	BOOST_CHECK( !NewBotAI_SaberThrowAntiDrainDump( 40, 40, 1, 1, 1, 0.3f, 0, 20 ) );
	BOOST_CHECK( NewBotAI_SaberThrowAntiDrainDump( 40, 40, 1, 1, 1, 0.3f, 0, 19 ) );
	BOOST_CHECK( NewBotAI_ShouldUseAntiDrainPressure( 1, 30, 20, 80, 900.0f, 600.0f ) );
	BOOST_CHECK( NewBotAI_ShouldUseAntiDrainPressure( 1, 30, 40, 60, 400.0f, 600.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldUseAntiDrainPressure( 1, 29, 60, 90, 900.0f, 600.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldUseAntiDrainPressure( 1, 40, 20, 50, 400.0f, 600.0f ) );
	BOOST_CHECK( !NewBotAI_ShouldUseAntiDrainPressure( 0, 40, 60, 90, 900.0f, 600.0f ) );

	// PTK with a lead from 40 FP: strongest at a 20-39 lead, small at 40+.
	BOOST_CHECK_EQUAL( NewBotAI_PTKAdvantageBonus( 39, 30, 100 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_PTKAdvantageBonus( 60, 19, 100 ), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_PTKAdvantageBonus( 60, 30, 100 ), 75 );
	BOOST_CHECK_EQUAL( NewBotAI_PTKAdvantageBonus( 40, 30, 100 ), 50 );
	BOOST_CHECK_EQUAL( NewBotAI_PTKAdvantageBonus( 60, 50, 100 ), 30 );
	BOOST_CHECK_EQUAL( NewBotAI_PTKAdvantageBonus( 60, 30, 0 ), 25 );
	BOOST_CHECK( NewBotAI_PTKAdvantageBonus( 60, 30, 100 ) > NewBotAI_PTKAdvantageBonus( 60, 50, 100 ) );

	BOOST_CHECK( NewBotAI_SaberThrowShouldRetreat( 1, 250.0f, 1, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowShouldRetreat( 1, 120.0f, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowShouldRetreat( 1, 250.0f, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowShouldRetreat( 1, 120.0f, 1, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowShouldRetreat( 0, 120.0f, 1, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowShouldRetreat( 1, 400.0f, 1, 0 ) );

	// long throws are held longer before the saber comes home
	BOOST_CHECK( NewBotAI_SaberThrowContextHoldCommitted( 3, NEWBOTAI_THROW_CUT_THROUGH,
		2000, 0, 1, 0, 1, 450.0f, 60, 0, 0, 0, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowContextHoldCommitted( 3, NEWBOTAI_THROW_CUT_THROUGH,
		2000, 0, 1, 0, 1, 300.0f, 60, 0, 0, 0, 0 ) );
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE( bot_strafejump )

BOOST_AUTO_TEST_CASE( minimum_pmove_slice_still_has_full_prediction_horizon )
{
	BOOST_CHECK_GE( BOT_SFJ_MAX_ARC_STEPS, 2000 );
	BOOST_CHECK_EQUAL( BotSFJ_PmoveSliceMsec( 1, 1, 1, 0 ), 1 );
	float height = 0.0f, velocity = 225.0f;
	int steps = 0;
	do
	{
		const float nextVelocity = velocity - 800.0f * 0.001f;
		height += (velocity + nextVelocity) * 0.5f * 0.001f;
		velocity = nextVelocity;
		++steps;
	} while (height > 0.0f && steps < BOT_SFJ_MAX_ARC_STEPS);
	BOOST_CHECK_LT( steps, BOT_SFJ_MAX_ARC_STEPS );
	BOOST_CHECK_GT( steps, 256 );
}

BOOST_AUTO_TEST_CASE( release_requires_consumed_usercmd_and_cleared_engine_flag )
{
	BOOST_CHECK( !BotSFJ_JumpReleaseConfirmed( 0, 1000, 0 ) );
	BOOST_CHECK( !BotSFJ_JumpReleaseConfirmed( 1000, 999, 0 ) );
	BOOST_CHECK( !BotSFJ_JumpReleaseConfirmed( 1000, 1000, 1 ) );
	BOOST_CHECK( BotSFJ_JumpReleaseConfirmed( 1000, 1000, 0 ) );
	BOOST_CHECK( BotSFJ_JumpReleaseConfirmed( 1000, 1500, 0 ) );
}

BOOST_AUTO_TEST_CASE( confirmed_air_release_rejumps_on_first_grounded_command )
{
	bot_sfj_phase_t phase = BOT_SFJ_PHASE_TAKEOFF;
	for (int hop = 0; hop < 8; ++hop)
	{
		BOOST_CHECK( BotSFJ_JumpPressed( phase, 1 ) );
		phase = BotSFJ_ReleasedNextPhase( phase, 0, 25, 0 );
		BOOST_CHECK_EQUAL( phase, BOT_SFJ_PHASE_AIR );
		BOOST_CHECK( !BotSFJ_JumpPressed( phase, 0 ) );
		phase = BotSFJ_ReleasedNextPhase( phase, 0, 300, 1 );
		BOOST_CHECK_EQUAL( phase, BOT_SFJ_PHASE_AIR );
		phase = BotSFJ_ReleasedNextPhase( phase, 1, 525, 1 );
		BOOST_CHECK_EQUAL( phase, BOT_SFJ_PHASE_REJUMP );
	}
}

BOOST_AUTO_TEST_CASE( missing_release_keeps_releasing_until_engine_confirms )
{
	bot_sfj_phase_t phase = BotSFJ_ReleasedNextPhase( BOT_SFJ_PHASE_AIR, 1, 500, 0 );
	BOOST_CHECK_EQUAL( phase, BOT_SFJ_PHASE_LANDING );
	BOOST_CHECK( !BotSFJ_JumpPressed( phase, 1 ) );
	BOOST_CHECK_EQUAL( BotSFJ_ReleasedNextPhase( phase, 1, 100, 0 ), phase );
	BOOST_CHECK_EQUAL( BotSFJ_ReleasedNextPhase( phase, 1, 0, 1 ), BOT_SFJ_PHASE_REJUMP );
}

BOOST_AUTO_TEST_CASE( halfbeat_strafe_key_matches_turn_side_for_both_styles )
{
	for (int side = -1; side <= 1; side += 2)
	{
		for (int only = 0; only < 2; ++only)
		{
			int forward, right;
			BotSFJ_HalfBeatAxes( side, only, &forward, &right );
			BOOST_CHECK_EQUAL( forward, only ? 0 : 127 );
			/* Left turn (side > 0) holds A, right turn holds D, like humans. */
			BOOST_CHECK_EQUAL( right, side > 0 ? -127 : 127 );
		}
	}
}

BOOST_AUTO_TEST_CASE( strafe_view_stays_near_velocity_like_humans )
{
	/* Humans look within 10-25 degrees of their velocity; the old key mapping put
	 * the bot's view 105-150 degrees off it (the "random backwards strafe"). */
	for (int side = -1; side <= 1; side += 2)
	{
		for (int only = 0; only < 2; ++only)
		{
			for (int speed = only ? 400 : 300; speed <= 700; speed += 50)
			{
				int forward, right;
				const float wishYaw = BotSFJ_CommandYaw( 0.0f, (float)speed, 0.0f,
					250.0f, 1.0f, 0.008f, side );
				BotSFJ_HalfBeatAxes( side, only, &forward, &right );
				const float viewYaw = BotSFJ_ViewYawForAxes( wishYaw, forward, right );
				BOOST_CHECK_LT( fabsf( BotSFJ_AngleDelta( viewYaw, 0.0f ) ), 40.0f );
				/* A left turn (side > 0) puts the wish left of the velocity. */
				BOOST_CHECK( side > 0 ? BotSFJ_AngleDelta( wishYaw, 0.0f ) > 0.0f :
					BotSFJ_AngleDelta( wishYaw, 0.0f ) < 0.0f );
			}
		}
	}
}

BOOST_AUTO_TEST_CASE( backward_strafe_view_faces_back_along_route )
{
	for (int side = -1; side <= 1; side += 2)
	{
		int forward, right;
		const float wishYaw = BotSFJ_CommandYaw( 0.0f, 450.0f, 0.0f, 250.0f, 1.0f, 0.008f, side );
		BotSFJ_HalfBeatAxes( side, 0, &forward, &right );
		BotSFJ_BackwardAxes( &forward, &right );
		const float viewYaw = BotSFJ_ViewYawForAxes( wishYaw, forward, right );
		BOOST_CHECK_GT( fabsf( BotSFJ_AngleDelta( viewYaw, 0.0f ) ), 140.0f );
	}
}

BOOST_AUTO_TEST_CASE( backward_escape_keeps_target_in_view_without_changing_air_wish )
{
	for (int side = -1; side <= 1; side += 2)
	{
		for (int only = 0; only < 2; ++only)
		{
			for (int speed = 300; speed <= 700; speed += 50)
			{
				const float wishYaw = BotSFJ_CommandYaw( 350.0f,
					(float)speed * cosf( 350.0f * 0.017453292519943295f ),
					(float)speed * sinf( 350.0f * 0.017453292519943295f ),
					250.0f, 1.0f, 0.008f, side );
				for (int offset = -60; offset <= 60; offset += 15)
				{
					int forward = 0, right = 0;
					float viewYaw = 0.0f;
					const float targetYaw = 170.0f + (float)offset;
					BOOST_REQUIRE( BotSFJ_BackwardTargetView( wishYaw, targetYaw,
						side, only, &forward, &right, &viewYaw ) );
					BOOST_CHECK( BotSFJ_EscapeTargetInView( viewYaw, targetYaw ) );
					BOOST_CHECK_LE( forward, 0 );
					BOOST_CHECK( side > 0 ? right >= 0 : right <= 0 );
					BOOST_CHECK_SMALL( BotSFJ_AngleDelta( viewYaw -
						BotSFJ_AxesYaw( forward, right ), wishYaw ), 0.001f );
				}
			}
		}
	}
	int forward = -127, right = 127;
	float viewYaw = 135.0f;
	BOOST_CHECK( !BotSFJ_BackwardTargetView( 0.0f, 0.0f, 1, 0,
		&forward, &right, &viewYaw ) );
	BOOST_CHECK_EQUAL( forward, -127 );
	BOOST_CHECK_EQUAL( right, 127 );
	BOOST_CHECK_EQUAL( viewYaw, 135.0f );
	BOOST_CHECK( BotSFJ_EscapeTargetInView( 350.0f, 10.0f ) );
	BOOST_CHECK( !BotSFJ_EscapeTargetInView( 0.0f, 90.0f ) );
}

BOOST_AUTO_TEST_CASE( backward_circle_start_uses_inverse_diagonal_while_facing_target )
{
	for (int yaw = 0; yaw < 360; yaw += 30)
	{
		for (int side = -1; side <= 1; side += 2)
		{
			for (int age = 0; age <= 120; age += 10)
			{
				int forward = 0, right = 0;
				float viewYaw = 0.0f;
				const float wishYaw = BotSFJ_CircleWishYaw( (float)yaw, side, age, 1 );
				BOOST_REQUIRE( BotSFJ_BackwardTargetView( wishYaw,
					(float)yaw + 180.0f, side, 0, &forward, &right, &viewYaw ) );
				BOOST_CHECK_EQUAL( forward, -127 );
				BOOST_CHECK_EQUAL( right, side > 0 ? 127 : -127 );
				BOOST_CHECK( BotSFJ_EscapeTargetInView( viewYaw, (float)yaw + 180.0f ) );
				BOOST_CHECK_SMALL( BotSFJ_AngleDelta( viewYaw -
					BotSFJ_AxesYaw( forward, right ), wishYaw ), 0.001f );
			}
		}
	}
	BOOST_CHECK_EQUAL( BotSFJ_CircleWishYaw( 0.0f, 1, 0, 0 ), -30.0f );
	BOOST_CHECK_EQUAL( BotSFJ_CircleWishYaw( 0.0f, -1, 0, 0 ), 30.0f );
	BOOST_CHECK_EQUAL( BotSFJ_CircleWishYaw( 0.0f, 1, 120, 0 ), 0.0f );
}

BOOST_AUTO_TEST_CASE( retreat_circle_launch_uses_side_only_input_across_the_opponent )
{
	for (int yaw = 0; yaw < 360; yaw += 15)
	{
		for (int side = -1; side <= 1; side += 2)
		{
			for (int offset = -20; offset <= 20; offset += 5)
			{
				const float wish = (float)yaw + 180.0f + offset;
				int forward = -127, right = 0;
				float view = 0.0f;
				BOOST_REQUIRE( BotSFJ_RetreatCircleView(wish, (float)yaw, side,
					&forward, &right, &view) );
				BOOST_CHECK_EQUAL( forward, 0 );
				BOOST_CHECK_EQUAL( right, side < 0 ? -127 : 127 );
				BOOST_CHECK_SMALL( BotSFJ_AngleDelta(
					BotSFJ_WorldWishYaw(view, forward, right), wish), 0.001f );
				const float angle = fabsf(BotSFJ_AngleDelta(view, (float)yaw));
				BOOST_CHECK_GE( angle, 70.0f );
				BOOST_CHECK_LE( angle, 110.0f );
				if (!offset)
					BOOST_CHECK_CLOSE( angle, 90.0f, 0.001f );
			}
		}
	}
	/* An angled connector or an approach must not be redirected just to get the pose. */
	int forward = -127, right = 127;
	float view = 45.0f;
	BOOST_CHECK( !BotSFJ_RetreatCircleView(0.0f, 0.0f, 1, &forward, &right, &view) );
	BOOST_CHECK( !BotSFJ_RetreatCircleView(130.0f, 0.0f, 1, &forward, &right, &view) );
	BOOST_CHECK_EQUAL( forward, -127 );
	BOOST_CHECK_EQUAL( right, 127 );
	BOOST_CHECK_EQUAL( view, 45.0f );
}

BOOST_AUTO_TEST_CASE( human_wish_offset_is_wider_than_optimum_and_capped )
{
	BOOST_CHECK_CLOSE( BotSFJ_HumanWishOffset( 400.0f ), 63.5f, 0.1f );
	BOOST_CHECK_CLOSE( BotSFJ_HumanWishOffset( 5000.0f ), 72.0f, 0.1f );
	BOOST_CHECK( BotSFJ_HumanWishOffset( 300.0f ) < BotSFJ_HumanWishOffset( 500.0f ) );
	for (int speed = 300; speed <= 700; speed += 100)
	{
		const float optimum = BotSFJ_OptimalWishOffset( (float)speed, 250.0f, 1.0f, 0.033f );
		const float yaw = BotSFJ_CommandYaw( 0.0f, (float)speed, 0.0f, 250.0f, 1.0f, 0.033f, 1 );
		BOOST_CHECK_GE( yaw, optimum - 0.01f );
		BOOST_CHECK_LE( yaw, BOT_SFJ_WISH_OFFSET_MAX + 0.01f );
	}
	/* Always inside the controller's 0.25 input/intent alignment gate. */
	BOOST_CHECK_GT( cosf( BOT_SFJ_ROUTE_CLAMP * 0.017453292519943295f ), 0.25f );
}

BOOST_AUTO_TEST_CASE( rate_limited_view_picks_keys_closest_to_wish )
{
	int forward = 0, right = 0;
	/* View already at the target: the hop's own style is chosen. */
	const float wishYaw = 60.0f;
	int f0, r0;
	BotSFJ_HalfBeatAxes( 1, 0, &f0, &r0 );
	const float target = BotSFJ_ViewYawForAxes( wishYaw, f0, r0 );
	BOOST_CHECK_SMALL( BotSFJ_PickAxesForView( target, wishYaw, 1, 0, 0, &forward, &right ), 0.01f );
	BOOST_CHECK_EQUAL( forward, f0 );
	BOOST_CHECK_EQUAL( right, r0 );
	/* View lagging toward the wish: forward only (the human W-only frame). */
	BotSFJ_PickAxesForView( wishYaw, wishYaw, 1, 0, 0, &forward, &right );
	BOOST_CHECK_EQUAL( forward, 127 );
	BOOST_CHECK_EQUAL( right, 0 );
	/* View lagging the other way: side-only on the same side. */
	BotSFJ_PickAxesForView( wishYaw - 90.0f, wishYaw, 1, 0, 0, &forward, &right );
	BOOST_CHECK_EQUAL( forward, 0 );
	BOOST_CHECK_EQUAL( right, -127 );
	/* Backward mirrors every candidate. */
	BotSFJ_PickAxesForView( wishYaw + 180.0f, wishYaw, 1, 0, 1, &forward, &right );
	BOOST_CHECK_EQUAL( forward, -127 );
	BOOST_CHECK_EQUAL( right, 0 );
}

BOOST_AUTO_TEST_CASE( strafe_view_yaw_rate_follows_human_profile_and_skill )
{
	BOOST_CHECK_EQUAL( BotSFJ_ViewYawRate( 3.0f, 1, 0, 0.0f, 0.0f ), 0.0f );
	BOOST_CHECK_EQUAL( BotSFJ_ViewYawRate( 10.0f, 0, 50, 0.0f, 0.0f ), 0.0f );
	BOOST_CHECK( BotSFJ_ViewYawRate( 2.0f, 0, 50, 0.0f, 0.0f ) <
		BotSFJ_ViewYawRate( 8.0f, 0, 50, 0.0f, 0.0f ) );
	BOOST_CHECK( BotSFJ_ViewYawRate( 5.0f, 0, 400, 0.0f, 0.0f ) <
		BotSFJ_ViewYawRate( 5.0f, 0, 50, 0.0f, 0.0f ) );
	BOOST_CHECK_CLOSE( BotSFJ_ViewYawRate( 5.0f, 0, 400, 0.0f, 0.0f ), 90.0f, 0.1f );
	BOOST_CHECK_CLOSE( BotSFJ_ViewYawRate( 5.0f, 0, 400, 0.0f, 100.0f ), 200.0f, 0.1f );
	BOOST_CHECK_CLOSE( BotSFJ_ViewYawRate( 5.0f, 0, 400, 0.0f, 900.0f ), 240.0f, 0.1f );
	BOOST_CHECK_CLOSE( BotSFJ_ViewYawRate( 5.0f, 0, 50, 2000.0f, 0.0f ), 720.0f, 0.1f );
	BOOST_CHECK( BotSFJ_ViewYawRate( std::numeric_limits<float>::quiet_NaN(), 0, 400, 0.0f,
		std::numeric_limits<float>::quiet_NaN() ) > 0.0f );
}

BOOST_AUTO_TEST_CASE( hop_style_keeps_side_and_uses_full_beat_when_slow )
{
	BOOST_CHECK( !BotSFJ_HopStrafeOnly( 350.0f, 0, -1 ) );
	BOOST_CHECK( BotSFJ_HopStrafeOnly( 500.0f, 0, -1 ) );
	BOOST_CHECK( !BotSFJ_HopStrafeOnly( 500.0f, 1, -1 ) );
	BOOST_CHECK( BotSFJ_HopStrafeOnly( 450.0f, 1, 80 ) );
	BOOST_CHECK( !BotSFJ_HopStrafeOnly( 450.0f, 0, 10 ) );
	BOOST_CHECK( !BotSFJ_HopStrafeOnly( 250.0f, 0, 80 ) );
	/* Route left of the velocity: keep turning left across the landing. */
	BOOST_CHECK_EQUAL( BotSFJ_HopSide( 40.0f, 500.0f, 0.0f, 1, 0 ), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_HopSide( 40.0f, 500.0f, 0.0f, 1, 1 ), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_HopSide( -40.0f, 500.0f, 0.0f, 1, 0 ), -1 );
	/* Near the route the human's key side decides: D (+1) turns right (-1). */
	BOOST_CHECK_EQUAL( BotSFJ_HopSide( 5.0f, 500.0f, 0.0f, 1, 1 ), -1 );
	BOOST_CHECK_EQUAL( BotSFJ_HopSide( 5.0f, 500.0f, 0.0f, -1, -1 ), 1 );
}

BOOST_AUTO_TEST_CASE( air_side_switch_follows_recorded_fraction_once )
{
	int switched = 0;
	BOOST_CHECK_EQUAL( BotSFJ_AirSideSwitch( 1, 0.0f, 500.0f, 0.0f, 200, 1000, 45, &switched ), 1 );
	BOOST_CHECK_EQUAL( switched, 0 );
	BOOST_CHECK_EQUAL( BotSFJ_AirSideSwitch( 1, 0.0f, 500.0f, 0.0f, 460, 1000, 45, &switched ), -1 );
	BOOST_CHECK_EQUAL( switched, 1 );
	BOOST_CHECK_EQUAL( BotSFJ_AirSideSwitch( -1, 0.0f, 500.0f, 0.0f, 600, 1000, 45, &switched ), -1 );
	switched = 0;
	/* The route bending the other way switches regardless of the recording. */
	BOOST_CHECK_EQUAL( BotSFJ_AirSideSwitch( 1, -20.0f, 500.0f, 0.0f, 100, 0, 0, &switched ), -1 );
	BOOST_CHECK_EQUAL( BotSFJ_AirSideSwitch( -1, 20.0f, 500.0f, 0.0f, 100, 0, 0, &switched ), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_AirSideSwitch( 1, -5.0f, 500.0f, 0.0f, 100, 0, 0, &switched ), 1 );
}

BOOST_AUTO_TEST_CASE( escape_never_turns_back_on_close_visible_enemy )
{
	BOOST_CHECK( !BotSFJ_EscapeFacingAllows( 0, 1, 300.0f, 0.0f ) );
	BOOST_CHECK( BotSFJ_EscapeFacingAllows( 1, 1, 300.0f, 0.0f ) );
	BOOST_CHECK( BotSFJ_EscapeFacingAllows( 0, 0, 300.0f, 0.0f ) );
	BOOST_CHECK( BotSFJ_EscapeFacingAllows( 0, 1, 400.0f, 0.0f ) );
	BOOST_CHECK( !BotSFJ_EscapeFacingAllows( 0, 1, 400.0f, 448.0f ) );
}

BOOST_AUTO_TEST_CASE( style_accumulator_measures_human_hop )
{
	bot_sfj_style_accum_t acc;
	bot_sfj_hop_style_t style;
	BotSFJ_StyleAccumReset( &acc );
	/* 1000 ms hop: WD flick at takeoff, D only, then W, then WA from 500 ms. */
	for (int t = 0; t < 1000; t += 8)
	{
		const int fwd = (t >= 200 && t < 480) ? 0 : 127;
		const int right = t < 480 ? 127 : (t < 500 ? 0 : -127);
		BotSFJ_StyleAccumAdd( &acc, 8, fwd, right, t < 16 ? 2.0f : 0.4f );
	}
	BotSFJ_StyleAccumFinish( &acc, &style );
	BOOST_CHECK_EQUAL( style.firstSide, 1 );
	BOOST_CHECK_EQUAL( style.switchPct, 50 );
	BOOST_CHECK( style.sideOnlyPct > 20 && style.sideOnlyPct < 35 );
	BOOST_CHECK_CLOSE( style.takeoffRate, 250.0f, 0.1f );
	BOOST_CHECK_CLOSE( style.airRate, 50.0f, 0.5f );
	BotSFJ_StyleAccumReset( &acc );
	BotSFJ_StyleAccumFinish( &acc, &style );
	BOOST_CHECK_EQUAL( style.sideOnlyPct, -1 );
	BOOST_CHECK_EQUAL( style.firstSide, 0 );
}

BOOST_AUTO_TEST_CASE( recorded_force_jump_is_measured_and_copied )
{
	bot_sfj_style_accum_t acc;
	bot_sfj_hop_style_t style;
	BotSFJ_StyleAccumReset( &acc );
	for (int t = 0; t < 800; t += 8)
	{
		BotSFJ_StyleAccumAdd( &acc, 8, 127, 127, 0.3f );
		BotSFJ_StyleAccumForce( &acc, t > 100 && t < 300, t < 400 ? t * 0.4f : 160.0f - (t - 400) * 0.4f );
	}
	BotSFJ_StyleAccumFinish( &acc, &style );
	BOOST_CHECK_EQUAL( style.forceJump, 1 );
	BOOST_CHECK_CLOSE( style.forceHeight, 160.0f, 0.5f );
	BotSFJ_StyleAccumReset( &acc );
	BotSFJ_StyleAccumAdd( &acc, 8, 127, 127, 0.3f );
	BotSFJ_StyleAccumForce( &acc, 0, 40.0f );
	BotSFJ_StyleAccumFinish( &acc, &style );
	BOOST_CHECK_EQUAL( style.forceJump, 0 );
	BOOST_CHECK_EQUAL( style.forceHeight, 0.0f );

	BOOST_CHECK( BotSFJ_ForceJumpHold( 1, 160.0f, 1, 0, 50.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_ForceJumpHold( 1, 160.0f, 1, 0, 160.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_ForceJumpHold( 1, 160.0f, 1, 0, 50.0f, -10.0f ) );
	BOOST_CHECK( !BotSFJ_ForceJumpHold( 1, 160.0f, 0, 0, 50.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_ForceJumpHold( 0, 160.0f, 1, 0, 50.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_ForceJumpHold( 1, 160.0f, 1, 1, 50.0f, 200.0f ) );
	BOOST_CHECK( !BotSFJ_ForceJumpHold( 1, 160.0f, 1, 0, std::numeric_limits<float>::quiet_NaN(), 200.0f ) );
}

BOOST_AUTO_TEST_CASE( failing_hops_have_bounded_export_rank )
{
	BOOST_CHECK_EQUAL( BotSFJ_TrackExportFactor( 2, 0, 1.0f ), 1.0f );
	BOOST_CHECK( BotSFJ_TrackExportFactor( 10, 9, 1.0f ) > BotSFJ_TrackExportFactor( 10, 2, 1.0f ) );
	BOOST_CHECK( BotSFJ_TrackExportFactor( 10, 0, 1.0f ) < BotSFJ_TrackExportFactor( 10, 1, 1.0f ) );
	BOOST_CHECK_GE( BotSFJ_TrackExportFactor( 500, 0, 0.1f ), 0.35f );
	BOOST_CHECK_LE( BotSFJ_TrackExportFactor( 500, 500, 99.0f ), 2.0f );
	/* A fast human route the bots never finish loses its pick score to a finished one. */
	BOOST_CHECK( BotSFJ_TrackRouteScore( 3000.0f, 800.0f, 12, 0, 0.0f, 256.0f ) <
		BotSFJ_TrackRouteScore( 1500.0f, 500.0f, 12, 10, 0.0f, 256.0f ) );
}

BOOST_AUTO_TEST_CASE( emitted_halfbeat_axes_match_predictor_world_wish_direction )
{
	for (int side = -1; side <= 1; side += 2)
	{
		for (int only = 0; only < 2; ++only)
		{
			for (int yaw = -180; yaw <= 180; yaw += 30)
			{
				int forward, right;
				float x, y;
				const float wishYaw = BotSFJ_CommandYaw( (float)yaw, 550.0f, 125.0f,
					250.0f, 1.0f, 0.008f, side );
				BotSFJ_HalfBeatAxes( side, only, &forward, &right );
				const float viewYaw = BotSFJ_ViewYawForAxes( wishYaw, forward, right );
				BotSFJ_EffectiveMovement( 0, 0, 400, viewYaw, 1, forward, 1, right, &x, &y );
				BOOST_CHECK_SMALL( x - cosf( wishYaw * 0.017453292519943295f ), 0.00001f );
				BOOST_CHECK_SMALL( y - sinf( wishYaw * 0.017453292519943295f ), 0.00001f );
			}
		}
	}
}

BOOST_AUTO_TEST_CASE( curved_lookahead_accepts_gentle_bends_not_hairpins )
{
	BOOST_CHECK( BotSFJ_CurveSegmentAllows( 0.95f, 0.85f ) );
	BOOST_CHECK( BotSFJ_CurveSegmentAllows( 0.8f, 0.6f ) );
	BOOST_CHECK( !BotSFJ_CurveSegmentAllows( 0.7f, 0.9f ) );
	BOOST_CHECK( !BotSFJ_CurveSegmentAllows( 1.0f, 0.49f ) );
	BOOST_CHECK( !BotSFJ_CurveSegmentAllows( std::numeric_limits<float>::quiet_NaN(), 1 ) );
}

BOOST_AUTO_TEST_CASE( curved_advancement_still_requires_links_heights_and_endpoint )
{
	BOOST_CHECK( BotSFJ_AdvanceCurveLinkAllows( 0, 1, 1, -60, -80, 0.75f, 10, 100 ) );
	BOOST_CHECK( !BotSFJ_AdvanceCurveLinkAllows( 1, 1, 1, 0, 0, 0.75f, 10, 100 ) );
	BOOST_CHECK( !BotSFJ_AdvanceCurveLinkAllows( 0, 0, 1, 0, 0, 0.75f, 10, 100 ) );
	BOOST_CHECK( !BotSFJ_AdvanceCurveLinkAllows( 0, 1, 0, 0, 0, 0.75f, 10, 100 ) );
	BOOST_CHECK( !BotSFJ_AdvanceCurveLinkAllows( 0, 1, 1, -101, 0, 0.75f, 10, 100 ) );
	BOOST_CHECK( !BotSFJ_AdvanceCurveLinkAllows( 0, 1, 1, 0, -101, 0.75f, 10, 100 ) );
	BOOST_CHECK( !BotSFJ_AdvanceCurveLinkAllows( 0, 1, 1, 33, 0, 0.75f, 10, 100 ) );
	BOOST_CHECK( !BotSFJ_AdvanceCurveLinkAllows( 0, 1, 1, 0, 65, 0.75f, 10, 100 ) );
	BOOST_CHECK( !BotSFJ_AdvanceCurveLinkAllows( 0, 1, 1, 0, 0, 0.49f, 10, 100 ) );
	BOOST_CHECK( !BotSFJ_AdvanceCurveLinkAllows( 0, 1, 1, 0, 0, 0.75f, -1, 100 ) );
}

BOOST_AUTO_TEST_CASE( chain_or_wall_slide_cannot_bypass_endpoint_bound )
{
	BOOST_CHECK( BotSFJ_EndpointAllows( 0, 0, 200, 0, 250, 80, 96 ) );
	BOOST_CHECK( !BotSFJ_EndpointAllows( 0, 0, 200, 0, 297, 0, 96 ) );
	BOOST_CHECK( !BotSFJ_EndpointAllows( 0, 0, 200, 0, -1, 0, 96 ) );
	BOOST_CHECK( !BotSFJ_EndpointAllows( 0, 0, 0, 0, 0, 0, 96 ) );
	BOOST_CHECK( !BotSFJ_EndpointAllows( 0, 0, 200, 0,
		std::numeric_limits<float>::quiet_NaN(), 0, 96 ) );
}

BOOST_AUTO_TEST_CASE( required_curve_endpoint_uses_terminal_plane_without_slack )
{
	BOOST_CHECK( BotSFJ_EndpointPlaneAllows( 100, 0, 200, 100, 50, 0, 0 ) );
	BOOST_CHECK( BotSFJ_EndpointPlaneAllows( 100, 0, 200, 100, 200, 100, 0 ) );
	BOOST_CHECK( !BotSFJ_EndpointPlaneAllows( 100, 0, 200, 100, 200, 101, 0 ) );
	BOOST_CHECK( BotSFJ_EndpointPlaneAllows( 100, 0, 200, 100, 200, 101, 96 ) );
	BOOST_CHECK( !BotSFJ_EndpointPlaneAllows( 100, 0, 100, 0, 100, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( curved_endpoint_counterexample_cannot_escape_terminal_segment )
{
	const float points[3][3] = {{0, 0, 0}, {200, 0, 0}, {300, 100, 0}};
	BOOST_CHECK( BotSFJ_EndpointAllows( 0, 0, 300, 100, 225, 375, 96 ) );
	BOOST_CHECK( !BotSFJ_PolylineEndpointAllows( points, 3, 225, 375, 96 ) );
	BOOST_CHECK( !BotSFJ_PolylineEndpointAllows( points, 3, 225, 375, 0 ) );
	BOOST_CHECK( !BotSFJ_PolylineEndpointAllows( points, 3, 301, 100, 0 ) );
	BOOST_CHECK( BotSFJ_PolylineEndpointAllows( points, 3, 250, 50, 0 ) );
	BOOST_CHECK( !BotSFJ_PolylineEndpointAllows( points, 1, 250, 50, 0 ) );
	BOOST_CHECK( !BotSFJ_PolylineEndpointAllows( points, BOT_SFJ_MAX_CORRIDOR_POINTS + 1, 250, 50, 0 ) );
	BOOST_CHECK( BotSFJ_EndpointAllows( 0, 0, 300, 100, 225, 250, 0 ) );
	BOOST_CHECK( !BotSFJ_PolylineEndpointAllows( points, 3, 225, 250, 0 ) );
}

BOOST_AUTO_TEST_CASE( human_route_hops_stay_trusted_until_repeated_failures_or_death )
{
	BOOST_CHECK( BotSFJ_TrackHopTrusted( 0, 0, 0 ) );
	BOOST_CHECK( BotSFJ_TrackHopTrusted( 0, BOT_SFJ_TRACK_TRUST_FAILURES - 1, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackHopTrusted( 0, BOT_SFJ_TRACK_TRUST_FAILURES, 0 ) );
	BOOST_CHECK( BotSFJ_TrackHopTrusted( 0, 5, 5 ) );
	BOOST_CHECK( BotSFJ_TrackHopTrusted( 0, 7, 5 ) );
	BOOST_CHECK( !BotSFJ_TrackHopTrusted( 0, 8, 5 ) );
	BOOST_CHECK( !BotSFJ_TrackHopTrusted( 1, 0, 10 ) );
}

BOOST_AUTO_TEST_CASE( circle_start_requires_position_and_heading_not_proximity )
{
	/* Start at origin, first landing along +x. */
	BOOST_CHECK( BotSFJ_TrackStartReady( 0, 0, 0, 0, 1, 0, 0, 0, 25, 0 ) );
	BOOST_CHECK( BotSFJ_TrackStartReady( -10, 8, 0, 0, 1, 0, 200, 0, 25, 0 ) );
	/* Nearby but off the line: the old 48u touch would have started here. */
	BOOST_CHECK( !BotSFJ_TrackStartReady( 0, 30, 0, 0, 1, 0, 0, 0, 25, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackStartReady( 30, 0, 0, 0, 1, 0, 0, 0, 25, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackStartReady( -40, 0, 0, 0, 1, 0, 0, 0, 25, 0 ) );
	/* Fast run-up may trigger a little early, but not from far behind. */
	BOOST_CHECK( BotSFJ_TrackStartReady( -28, 0, 0, 0, 1, 0, 300, 0, 50, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackStartReady( -40, 0, 0, 0, 1, 0, 300, 0, 50, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackStartReady( -80, 0, 0, 0, 1, 0, 300, 0, 50, 0 ) );
	/* Wrong movement heading at the spot. */
	BOOST_CHECK( !BotSFJ_TrackStartReady( 0, 0, 0, 0, 1, 0, 0, 250, 25, 0 ) );
	BOOST_CHECK( BotSFJ_TrackStartReady( 0, 0, 0, 0, 1, 0, 0, 250, 25, 1 ) );
	BOOST_CHECK_CLOSE( BotSFJ_TrackStartLead( 300, 50 ), 15.0f, 0.01f );
	BOOST_CHECK_CLOSE( BotSFJ_TrackStartLead( 2000, 100 ), 48.0f, 0.01f );
	BOOST_CHECK_EQUAL( BotSFJ_TrackStartLead( -5, 50 ), 0.0f );
}

BOOST_AUTO_TEST_CASE( circle_start_aim_uses_runup_unless_already_behind_start )
{
	float tx, ty;

	BOOST_CHECK( BotSFJ_TrackStartAim( -200, 10, 0, 0, 1, 0, 96, &tx, &ty ) );
	BOOST_CHECK_EQUAL( tx, 0.0f );
	BOOST_CHECK( !BotSFJ_TrackStartAim( 0, 200, 0, 0, 1, 0, 96, &tx, &ty ) );
	BOOST_CHECK_CLOSE( tx, -96.0f, 0.01f );
	BOOST_CHECK( !BotSFJ_TrackStartAim( 100, 0, 0, 0, 1, 0, 96, &tx, &ty ) );
	BOOST_CHECK( BotSFJ_TrackStartAim( 100, 0, 0, 0, 1, 0, 0, &tx, &ty ) );
}

BOOST_AUTO_TEST_CASE( better_nearby_routes_earn_a_bounded_extra_walk )
{
	const float weak = BotSFJ_TrackQualityCredit( 400, 260, 10, 1, 1.0f );
	const float strong = BotSFJ_TrackQualityCredit( 3000, 600, 10, 9, 1.0f );

	BOOST_CHECK( strong > weak );
	BOOST_CHECK( strong <= BOT_SFJ_TRACK_QUALITY_WALK );
	BOOST_CHECK( BotSFJ_TrackQualityCredit( 3000, 600, 10, 9, 0.1f ) < strong );
	BOOST_CHECK_EQUAL( BotSFJ_TrackQualityCredit( 0, 600, 10, 9, 1.0f ), 0.0f );
	BOOST_CHECK( BotSFJ_TrackQualityCredit( 3000, 600, 0, 0, 1.0f ) > 0.0f );
}

BOOST_AUTO_TEST_CASE( force_speed_comes_only_from_human_speed_routes )
{
	/* Unknown or no recorded Speed never authorizes activation. */
	BOOST_CHECK( !BotSFJ_TrackSpeedActivatable( -1, -1, 1, 1, 3, 100, 10 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedActivatable( 0, -1, 1, 1, 3, 100, 10 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedActivatable( 1, 2, 1, 1, 3, 100, 10 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedActivatable( 1, 3, 1, 1, 2, 100, 10 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedActivatable( 1, 1, 0, 1, 3, 100, 10 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedActivatable( 1, 1, 1, 0, 3, 100, 10 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedActivatable( 1, 1, 1, 1, 3, 5, 10 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedUsable( 1, 2, 0, 0, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedUsable( 1, 2, 0, 0, 0 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedUsable( 0, -1, 0, 0, 0 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedShouldDrop( 0, 1, 0, 0 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedShouldDrop( -1, 1, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedShouldDrop( 1, 1, 0, 0 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedShouldDrop( 0, 1, 1, 0 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedShouldDrop( 0, 1, 1, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedShouldDrop( 0, 1, 0, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedShouldDrop( 0, 0, 0, 0 ) );
}

BOOST_AUTO_TEST_CASE( speed_and_normal_routes_are_kept_apart )
{
	/* Speed route: only with Speed on at the recorded level, or switched on now. */
	BOOST_CHECK( BotSFJ_TrackSpeedMatches( 1, 2, 1, 2, 0, 0 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedMatches( 1, 2, 1, 3, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedMatches( 1, 3, 1, 2, 1, 1 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedMatches( 1, 2, 0, 0, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedMatches( 1, 2, 0, 0, 0, 1 ) );
	/* Normal (or unknown) route: never followed under Speed the bot cannot drop. */
	BOOST_CHECK( BotSFJ_TrackSpeedMatches( 0, 0, 0, 0, 0, 0 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedMatches( -1, -1, 0, 0, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedMatches( 0, 0, 1, 3, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedMatches( -1, -1, 1, 3, 1, 0 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedMatches( 0, 0, 1, 3, 0, 1 ) );
	/* Recording splits on either toggle. */
	BOOST_CHECK( BotSFJ_TrackSpeedToggled( 0, 1 ) );
	BOOST_CHECK( BotSFJ_TrackSpeedToggled( 1, 0 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedToggled( 1, 1 ) );
	BOOST_CHECK( !BotSFJ_TrackSpeedToggled( 0, 0 ) );
}

static bot_sfj_replay_sample_t ReplaySample(float x, float y, float z, float yaw, float velYaw,
	float speed, int timeMs, int forward, int right, int up, int flags)
{
	bot_sfj_replay_sample_t s;

	memset(&s, 0, sizeof(s));
	s.origin[0] = x;
	s.origin[1] = y;
	s.origin[2] = z;
	s.yaw = yaw;
	s.velYaw = velYaw;
	s.speed = speed;
	s.timeMs = timeMs;
	s.forward = forward;
	s.right = right;
	s.up = up;
	s.flags = flags;
	return s;
}

BOOST_AUTO_TEST_CASE( replay_view_yaw_copies_the_humans_corner_not_a_fixed_rule )
{
	/* Two corners at the same velocity: the human held 20 and 45 degrees of wish offset. */
	const float gentle = BotSFJ_ReplayViewYaw(110.0f, 90.0f, 600.0f, 90.0f, 90.0f, 600.0f, 0.0f, 0.0f);
	const float sharp = BotSFJ_ReplayViewYaw(135.0f, 90.0f, 600.0f, 90.0f, 90.0f, 600.0f, 0.0f, 0.0f);

	BOOST_CHECK_CLOSE( gentle, 110.0f, 0.01 );
	BOOST_CHECK_CLOSE( sharp, 135.0f, 0.01 );
	/* The offset follows the bot's own velocity, plus a correction onto the human's heading. */
	BOOST_CHECK_CLOSE( BotSFJ_ReplayViewYaw(110.0f, 90.0f, 600.0f, 90.0f, 80.0f, 600.0f, 0.0f, 0.0f),
		80.0f + 20.0f + 10.0f * BOT_SFJ_REPLAY_HEADING_GAIN, 0.01 );
	BOOST_CHECK_CLOSE( BotSFJ_ReplayViewYaw(110.0f, 90.0f, 600.0f, 150.0f, 80.0f, 600.0f, 0.0f, 0.0f),
		80.0f + 20.0f + BOT_SFJ_REPLAY_YAW_CORRECTION, 0.01 );
	BOOST_CHECK_CLOSE( BotSFJ_ReplayViewYaw(110.0f, 90.0f, 600.0f, 90.0f, 90.0f, 600.0f, 1000.0f, 0.0f),
		110.0f - BOT_SFJ_REPLAY_CROSS_MAX, 0.01 );
	/* Key axes shift the view, not the wish: A+W at 45 degrees keeps the human's wish. */
	BOOST_CHECK_CLOSE( BotSFJ_ReplayViewYaw(135.0f, 90.0f, 600.0f, 90.0f, 90.0f, 600.0f, 0.0f, 45.0f),
		135.0f, 0.01 );
	/* Slow (repositioning on the ground) copies the absolute human yaw. */
	BOOST_CHECK_CLOSE( BotSFJ_ReplayViewYaw(200.0f, 90.0f, 20.0f, 90.0f, 90.0f, 600.0f, 0.0f, 0.0f), 200.0f, 0.01 );
}

BOOST_AUTO_TEST_CASE( replay_view_yaw_turns_back_after_overturning_and_follows_late_corners )
{
	/* Overturned 60 degrees left of the human's travel: the wish crosses to the right of velocity. */
	const float overturn = BotSFJ_ReplayViewYaw(110.0f, 90.0f, 600.0f, 90.0f, 150.0f, 600.0f, 0.0f, 0.0f);
	/* Route 65: human turned to 314 while the bot kept flying at 10; the bot turns hard right. */
	const float late = BotSFJ_ReplayViewYaw(300.0f, 314.0f, 600.0f, 314.0f, 10.0f, 600.0f, 0.0f, 0.0f);

	BOOST_CHECK( BotSFJ_AngleDelta(overturn, 150.0f) < 0.0f );
	BOOST_CHECK( BotSFJ_AngleDelta(late, 10.0f) < -40.0f );
	/* The old bounded 10 degree correction would have kept the bot turning the wrong way. */
	BOOST_CHECK( BotSFJ_AngleDelta(late, 10.0f) < -14.0f - 10.0f );
	/* The wish never goes past 90 degrees off the bot's velocity, so the hop never brakes. */
	BOOST_CHECK_CLOSE( BotSFJ_ReplayViewYaw(170.0f, 90.0f, 600.0f, 150.0f, 90.0f, 600.0f, 0.0f, 0.0f),
		90.0f + BOT_SFJ_REPLAY_WISH_MAX, 0.01 );
	BOOST_CHECK_CLOSE( BotSFJ_ReplayViewYaw(170.0f, 90.0f, 600.0f, 150.0f, 90.0f, 600.0f, 0.0f, 45.0f),
		90.0f + 35.0f + BOT_SFJ_REPLAY_YAW_CORRECTION + 45.0f, 0.01 );
}

BOOST_AUTO_TEST_CASE( replay_drift_keeps_the_route_with_corner_steering )
{
	/* Off course or slow: corner steering, never an ended route or a hop failure. */
	BOOST_CHECK( BotSFJ_ReplayFallback(0, 1, 0, 100.0f, 1) );
	BOOST_CHECK( BotSFJ_ReplayFallback(0, 0, 1, 5.0f, 1) );
	/* Hysteresis: replay resumes only once well back on the line. */
	BOOST_CHECK( BotSFJ_ReplayFallback(1, 0, 0, 50.0f, 1) );
	BOOST_CHECK( !BotSFJ_ReplayFallback(1, 0, 0, 30.0f, 1) );
	BOOST_CHECK( !BotSFJ_ReplayFallback(0, 0, 0, 70.0f, 1) );
	/* Only a sustained, very large drift gives the route up. */
	BOOST_CHECK( !BotSFJ_ReplayAbandon(200.0f, 5000, 1) );
	BOOST_CHECK( !BotSFJ_ReplayAbandon(300.0f, 400, 1) );
	BOOST_CHECK( BotSFJ_ReplayAbandon(300.0f, 500, 1) );
	BOOST_CHECK( !BotSFJ_ReplayAbandon(300.0f, 600, 0) );
	BOOST_CHECK( BotSFJ_ReplayAbandon(400.0f, 600, 0) );
}

BOOST_AUTO_TEST_CASE( mid_route_ground_restart_rejumps_in_place )
{
	/* The route start still uses its exact approach. */
	BOOST_CHECK( !BotSFJ_RestartInPlace(0, 300.0f, 50.0f, 400.0f) );
	BOOST_CHECK( BotSFJ_RestartInPlace(1, 100.0f, 10.0f, 0.0f) );
	BOOST_CHECK( BotSFJ_RestartInPlace(1, 30.0f, -30.0f, 0.0f) );
	BOOST_CHECK( BotSFJ_RestartInPlace(1, 100.0f, -100.0f, 300.0f) );
	/* Short of the takeoff and slow: walk forward to it. */
	BOOST_CHECK( !BotSFJ_RestartInPlace(1, 100.0f, -100.0f, 100.0f) );
}

BOOST_AUTO_TEST_CASE( ledge_escapes_do_not_ping_pong_and_routes_pause_for_recovery )
{
	BOOST_CHECK( BotNav_EdgeEscapeReverses(1, -0.9f) );
	BOOST_CHECK( !BotNav_EdgeEscapeReverses(1, 0.0f) );
	BOOST_CHECK( !BotNav_EdgeEscapeReverses(0, -1.0f) );
	/* A reversed escape loses even to a poorly aligned one. */
	BOOST_CHECK( BotNav_EdgeEscapeScore(64.0f, 1.0f, 1) - BOT_NAV_EDGE_REVERSE_PENALTY <
		BotNav_EdgeEscapeScore(8.0f, -1.0f, 1) );
	BOOST_CHECK( BotNav_LedgeEscapeExtends(30.0f, 800) );
	BOOST_CHECK( !BotNav_LedgeEscapeExtends(70.0f, 800) );
	BOOST_CHECK( !BotNav_LedgeEscapeExtends(30.0f, 1500) );

	BOOST_CHECK( BotSFJ_RoutePauseAllows(1, 1, 0, 0) );
	BOOST_CHECK( BotSFJ_RoutePauseAllows(1, 1, 0, 1000) );
	BOOST_CHECK( !BotSFJ_RoutePauseAllows(0, 1, 0, 0) );
	BOOST_CHECK( !BotSFJ_RoutePauseAllows(1, 0, 0, 0) );
	BOOST_CHECK( !BotSFJ_RoutePauseAllows(1, 1, 1, 0) );
	BOOST_CHECK( !BotSFJ_RoutePauseAllows(1, 1, 0, 2000) );
}

BOOST_AUTO_TEST_CASE( replay_off_course_and_momentum_limits )
{
	BOOST_CHECK( !BotSFJ_ReplayOffCourse(60.0f, 5000, 1) );
	BOOST_CHECK( !BotSFJ_ReplayOffCourse(100.0f, 200, 1) );
	BOOST_CHECK( BotSFJ_ReplayOffCourse(100.0f, 300, 1) );
	BOOST_CHECK( BotSFJ_ReplayOffCourse(170.0f, 0, 1) );
	/* Routes without samples use the looser node corridor limits. */
	BOOST_CHECK( !BotSFJ_ReplayOffCourse(170.0f, 0, 0) );
	BOOST_CHECK( !BotSFJ_ReplayOffCourse(200.0f, 300, 0) );
	BOOST_CHECK( BotSFJ_ReplayOffCourse(200.0f, 400, 0) );
	BOOST_CHECK( BotSFJ_ReplayOffCourse(300.0f, 0, 0) );

	BOOST_CHECK( BotSFJ_ReplayMomentumLow(250.0f, 500.0f, 250.0f, 0) );
	BOOST_CHECK( BotSFJ_ReplayMomentumLow(280.0f, 600.0f, 250.0f, 0) );
	BOOST_CHECK( !BotSFJ_ReplayMomentumLow(450.0f, 600.0f, 250.0f, 0) );
	/* Human was not fast here, or was repositioning for a new circle jump. */
	BOOST_CHECK( !BotSFJ_ReplayMomentumLow(100.0f, 260.0f, 250.0f, 0) );
	BOOST_CHECK( !BotSFJ_ReplayMomentumLow(100.0f, 600.0f, 250.0f, 1) );

	{
		int since = 0;

		BOOST_CHECK_EQUAL( BotSFJ_ReplaySustain(1, &since, 1000), 0 );
		BOOST_CHECK_EQUAL( BotSFJ_ReplaySustain(1, &since, 1350), 350 );
		BOOST_CHECK_EQUAL( BotSFJ_ReplaySustain(0, &since, 1400), 0 );
		BOOST_CHECK_EQUAL( since, 0 );
	}
}

BOOST_AUTO_TEST_CASE( replay_match_is_monotonic_and_signed )
{
	bot_sfj_replay_sample_t samples[4];
	const float left[3] = {150.0f, 20.0f, 0.0f};
	const float right[3] = {150.0f, -20.0f, 0.0f};
	const float looped[3] = {10.0f, 0.0f, 0.0f};
	float deviation, cross, fraction;

	samples[0] = ReplaySample(0, 0, 0, 0, 0, 400, 0, 127, 0, 0, 0);
	samples[1] = ReplaySample(100, 0, 0, 0, 0, 400, 100, 127, 0, 0, 0);
	samples[2] = ReplaySample(200, 0, 0, 0, 0, 400, 200, 127, 0, 0, 0);
	samples[3] = ReplaySample(300, 0, 0, 0, 0, 400, 300, 127, 0, 0, 0);
	BOOST_CHECK_EQUAL( BotSFJ_ReplayMatch(samples, 4, 0, left, &deviation, &cross, &fraction), 1 );
	BOOST_CHECK_CLOSE( deviation, 20.0f, 0.01 );
	BOOST_CHECK( cross > 0.0f );
	BotSFJ_ReplayMatch(samples, 4, 0, right, &deviation, &cross, &fraction);
	BOOST_CHECK( cross < 0.0f );
	/* From a later cursor the bot cannot snap back to the route start. */
	BOOST_CHECK( BotSFJ_ReplayMatch(samples, 4, 3, looped, &deviation, &cross, &fraction) >= 1 );
}

BOOST_AUTO_TEST_CASE( replay_decimation_keeps_key_changes )
{
	bot_sfj_replay_sample_t a = ReplaySample(0, 0, 0, 0, 0, 400, 0, 127, 127, 0, 0);
	bot_sfj_replay_sample_t b = ReplaySample(5, 0, 0, 1, 0, 400, 20, 127, 127, 0, 0);

	BOOST_CHECK( BotSFJ_ReplayKeepSample(NULL, &a) );
	BOOST_CHECK( !BotSFJ_ReplayKeepSample(&a, &b) );
	b.right = -127;
	BOOST_CHECK( BotSFJ_ReplayKeepSample(&a, &b) );
	b.right = 127;
	b.origin[0] = 25.0f;
	BOOST_CHECK( BotSFJ_ReplayKeepSample(&a, &b) );
	b.origin[0] = 5.0f;
	b.yaw = 6.0f;
	BOOST_CHECK( BotSFJ_ReplayKeepSample(&a, &b) );
}

BOOST_AUTO_TEST_CASE( replay_recorded_vertical_wallrun_keeps_human_jump_off_time )
{
	bot_sfj_replay_sample_t samples[16];
	bot_sfj_replay_wallrun_t runs[2];
	const int known = BOT_SFJ_REPLAY_FLAG_WALLKNOWN;
	int i, n = 0;

	samples[n++] = ReplaySample(0, 0, 0, 0, 0, 400, 0, 127, 0, 0, known | BOT_SFJ_REPLAY_FLAG_GROUNDED);
	samples[n++] = ReplaySample(40, 0, 20, 0, 0, 400, 50, 127, 0, 127, known);
	samples[n++] = ReplaySample(80, 0, 40, 0, 0, 400, 100, 127, 0, 0, known);
	samples[n++] = ReplaySample(100, 0, 50, 0, 0, 0, 150, 127, 0, 127, known | BOT_SFJ_REPLAY_FLAG_WALLRUN);
	for (i = 1; i <= 9; i++)
		samples[n++] = ReplaySample(100, 0, 50.0f + 20.0f * i, 0, 0, 0, 150 + 50 * i, 127, 0, 0,
			known | BOT_SFJ_REPLAY_FLAG_WALLRUN);
	samples[n++] = ReplaySample(100, 0, 240, 0, 0, 0, 650, 127, 0, 127, known | BOT_SFJ_REPLAY_FLAG_WALLRUN);
	samples[n++] = ReplaySample(80, 0, 250, 180, 180, 200, 700, 0, 0, 0, known);
	BOOST_REQUIRE_EQUAL( BotSFJ_ReplayScanWallRuns(samples, n, runs, 2), 1 );
	BOOST_CHECK_EQUAL( runs[0].timeMs, 150 );
	BOOST_CHECK_EQUAL( runs[0].jumpOffMs, 500 );
	BOOST_CHECK_EQUAL( runs[0].exitKind, 1 );
	BOOST_CHECK_EQUAL( runs[0].inferred, 0 );
	BOOST_CHECK_EQUAL( runs[0].airMs, 150 );

	/* Same run without the recorded flag is inferred from the stop and climb. */
	for (i = 0; i < n; i++)
		samples[i].flags &= ~(known | BOT_SFJ_REPLAY_FLAG_WALLRUN);
	BOOST_REQUIRE_EQUAL( BotSFJ_ReplayScanWallRuns(samples, n, runs, 2), 1 );
	BOOST_CHECK_EQUAL( runs[0].inferred, 1 );
	BOOST_CHECK_EQUAL( runs[0].exitKind, 1 );
	BOOST_CHECK_EQUAL( runs[0].jumpOffMs, 500 );

	BOOST_CHECK( !BotSFJ_MaxWallRunJumpOffDue(419, 100) );
	BOOST_CHECK( !BotSFJ_MaxWallRunJumpOffDue(800, 151) );
	BOOST_CHECK( BotSFJ_MaxWallRunJumpOffDue(800, 150) );
	BOOST_CHECK( !BotSFJ_MaxWallRunJumpOffDue(800, 0) );
	{
		const float near[3] = {120.0f, 20.0f, 60.0f};
		const float far[3] = {200.0f, 0.0f, 50.0f};

		BOOST_CHECK( BotSFJ_RouteWallRunInReach(near, &runs[0]) );
		BOOST_CHECK( !BotSFJ_RouteWallRunInReach(far, &runs[0]) );
	}
}

BOOST_AUTO_TEST_CASE( anti_drain_push_requires_a_healing_threat_near_drain_edge )
{
	BOOST_CHECK(NewBotAI_AntiDrainPushWorthwhile(1, 25, 80, 100, 20, 10));
	BOOST_CHECK(!NewBotAI_AntiDrainPushWorthwhile(0, 25, 80, 100, 20, 10));
	BOOST_CHECK(!NewBotAI_AntiDrainPushWorthwhile(1, 24, 80, 100, 20, 10));
	BOOST_CHECK(!NewBotAI_AntiDrainPushWorthwhile(1, 25, 100, 100, 20, 10));
	BOOST_CHECK(!NewBotAI_AntiDrainPushWorthwhile(1, 25, 80, 100, 0, 10));
	BOOST_CHECK(!NewBotAI_AntiDrainPushWorthwhile(1, 25, 80, 100, 25, 20));
	BOOST_CHECK(NewBotAI_AntiDrainPushWorthwhile(1, 25, 80, 100, 24, 20));
	BOOST_CHECK(!NewBotAI_AntiDrainPushInRange(411.0f, 1));
	BOOST_CHECK(NewBotAI_AntiDrainPushInRange(412.0f, 1));
	BOOST_CHECK(!NewBotAI_AntiDrainPushInRange(512.0f, 1));
	BOOST_CHECK(NewBotAI_AntiDrainPushInRange(412.0f, 3));
	BOOST_CHECK(!NewBotAI_AntiDrainPushInRange(923.0f, 3));
	BOOST_CHECK(!NewBotAI_AntiDrainPushInRange(924.0f, 3));
	BOOST_CHECK(!NewBotAI_AntiDrainPushInRange(1024.0f, 3));
	BOOST_CHECK(!NewBotAI_AntiDrainPushInRange(950.0f, 0));
}

BOOST_AUTO_TEST_CASE( escaping_pull_uses_actual_force_range )
{
	BOOST_CHECK_EQUAL(NewBotAI_EscapingPullWeight(641.0f, 3, 80.0f), 60);
	BOOST_CHECK_EQUAL(NewBotAI_EscapingPullWeight(1023.0f, 2, 100.0f), 60);
	BOOST_CHECK_EQUAL(NewBotAI_EscapingPullWeight(640.0f, 3, 100.0f), 0);
	BOOST_CHECK_EQUAL(NewBotAI_EscapingPullWeight(1024.0f, 3, 100.0f), 0);
	BOOST_CHECK_EQUAL(NewBotAI_EscapingPullWeight(800.0f, 1, 100.0f), 0);
	BOOST_CHECK_EQUAL(NewBotAI_EscapingPullWeight(800.0f, 3, 79.0f), 0);
	BOOST_CHECK(NewBotAI_PPKPullInRange(511.0f, 1));
	BOOST_CHECK(!NewBotAI_PPKPullInRange(512.0f, 1));
	BOOST_CHECK(NewBotAI_PPKPullInRange(900.0f, 3));
	BOOST_CHECK(!NewBotAI_PPKPullInRange(1024.0f, 3));
	BOOST_CHECK(!NewBotAI_PPKPullInRange(100.0f, 0));
}

BOOST_AUTO_TEST_CASE( replay_finds_side_wallrun_and_times_its_flip_off )
{
	bot_sfj_replay_sample_t samples[20];
	bot_sfj_replay_wallrun_t run;
	int i, n = 0;

	samples[n++] = ReplaySample(0, 0, 0, 30, 30, 300, 0, 127, 127, 0, BOT_SFJ_REPLAY_FLAG_GROUNDED);
	for (i = 0; i < 10; i++)
		samples[n++] = ReplaySample(10.0f * i, 0, 20, 0, 0, 250, 50 + 50 * i, 127, 127, 0,
			BOT_SFJ_REPLAY_FLAG_SIDEWALL_RIGHT);
	samples[n++] = ReplaySample(110, 0, 20, 0, 0, 250, 550, 127, 127, 127, BOT_SFJ_REPLAY_FLAG_SIDEWALL_RIGHT);
	BOOST_REQUIRE_EQUAL( BotSFJ_ReplayScanSideRuns(samples, n, &run, 1), 1 );
	BOOST_CHECK_EQUAL( run.side, 1 );
	BOOST_CHECK_EQUAL( run.yaw, 30.0f );	/* takeoff yaw, not the engine's wall yaw */
	BOOST_CHECK_EQUAL( run.exitKind, 1 );
	BOOST_CHECK_EQUAL( run.jumpOffMs, 500 );

	BOOST_CHECK( !BotSFJ_SideRunJumpOffDue(300, 900, 200) );
	BOOST_CHECK( BotSFJ_SideRunJumpOffDue(500, 900, 500) );
	BOOST_CHECK( BotSFJ_SideRunJumpOffDue(450, 440, 900) );
	BOOST_CHECK( !BotSFJ_SideRunJumpOffDue(900, 400, 500) );

	BOOST_CHECK( BotSFJ_PreferredRouteBetter(1, 0, 1.0f, 1, 50.0f, 0) );
	BOOST_CHECK( !BotSFJ_PreferredRouteBetter(0, 1, 50.0f, 0, 1.0f, 1) );
	BOOST_CHECK( !BotSFJ_PreferredRouteBetter(1, 0, -1.0f, 0, 0.0f, 1) );
}

BOOST_AUTO_TEST_CASE( legacy_wallrun_keeps_late_jump_off )
{
	bot_sfj_replay_sample_t samples[20];
	bot_sfj_replay_wallrun_t run;
	int i, n = 0;

	samples[n++] = ReplaySample(0, 0, 0, 0, 0, 200, 0, 127, 0, 0, BOT_SFJ_REPLAY_FLAG_GROUNDED);
	samples[n++] = ReplaySample(10, 0, 10, 0, 0, 200, 50, 127, 0, 127, 0);
	samples[n++] = ReplaySample(12, 0, 20, 0, 0, 0, 100, 127, 0, 0, 0);
	for (i = 1; i <= 15; i++)
		samples[n++] = ReplaySample(12, 0, 20.0f + i * 20.0f, 0, 0, 0,
			100 + i * 100, 127, 0, i == 15 ? 127 : 0, 0);
	samples[n++] = ReplaySample(0, 0, 330, 180, 180, 200, 1700, 0, 0, 0, 0);
	BOOST_REQUIRE_EQUAL(BotSFJ_ReplayScanWallRuns(samples, n, &run, 1), 1);
	BOOST_CHECK_EQUAL(run.jumpOffMs, 1500);
	BOOST_CHECK_EQUAL(run.exitKind, 1);
}

BOOST_AUTO_TEST_CASE( combat_hazard_candidates_strafe_then_back_off_keeping_aim )
{
	float out[5];
	const int n = BotSFJ_CombatHazardCandidates(0.0f, 0.0f, out, 5);

	BOOST_REQUIRE_EQUAL( n, 5 );
	/* Running at the enemy over a pit: sidestep first, back off last. */
	BOOST_CHECK_CLOSE( fabsf(BotSFJ_AngleDelta(out[0], 0.0f)), 90.0f, 0.01 );
	BOOST_CHECK_CLOSE( fabsf(BotSFJ_AngleDelta(out[1], 0.0f)), 90.0f, 0.01 );
	BOOST_CHECK_CLOSE( fabsf(BotSFJ_AngleDelta(out[4], 0.0f)), 180.0f, 0.01 );
	/* Strafing left prefers the left-side detour. */
	BotSFJ_CombatHazardCandidates(80.0f, 0.0f, out, 5);
	BOOST_CHECK_CLOSE( BotSFJ_AngleDelta(out[0], 0.0f), 90.0f, 0.01 );
}

BOOST_AUTO_TEST_CASE( strafe_debug_levels_and_colours_are_separate )
{
	BOOST_CHECK( !BotSFJ_DebugShows(0, BOT_SFJ_DEBUG_DECISION) );
	BOOST_CHECK( BotSFJ_DebugShows(1, BOT_SFJ_DEBUG_DECISION) );
	BOOST_CHECK( BotSFJ_DebugShows(3, BOT_SFJ_DEBUG_DECISION) );
	BOOST_CHECK( !BotSFJ_DebugShows(1, BOT_SFJ_DEBUG_ROUTE) );
	BOOST_CHECK( BotSFJ_DebugShows(2, BOT_SFJ_DEBUG_ROUTE) );
	BOOST_CHECK( !BotSFJ_DebugShows(3, BOT_SFJ_DEBUG_ROUTE) );
	BOOST_CHECK( !BotSFJ_DebugShows(2, BOT_SFJ_DEBUG_MOTION) );
	BOOST_CHECK( BotSFJ_DebugShows(3, BOT_SFJ_DEBUG_MOTION) );

	BOOST_CHECK_EQUAL( BotSFJ_DebugTextTone("route crosses LAVA", BOT_SFJ_TONE_PLAN), BOT_SFJ_TONE_HAZARD );
	BOOST_CHECK_EQUAL( BotSFJ_DebugTextTone("near a ledge", BOT_SFJ_TONE_PLAN), BOT_SFJ_TONE_EDGE );
	BOOST_CHECK_EQUAL( BotSFJ_DebugTextTone("corner wish cap", BOT_SFJ_TONE_PLAN), BOT_SFJ_TONE_YAW );
	BOOST_CHECK_EQUAL( BotSFJ_DebugTextTone("approach blocked", BOT_SFJ_TONE_PLAN), BOT_SFJ_TONE_FAIL );
	BOOST_CHECK_EQUAL( BotSFJ_DebugTextTone("trusting the human hop", BOT_SFJ_TONE_PLAN), BOT_SFJ_TONE_GOOD );
	BOOST_CHECK_EQUAL( BotSFJ_DebugTextTone("planning", BOT_SFJ_TONE_PLAN), BOT_SFJ_TONE_PLAN );
	BOOST_CHECK_EQUAL( std::string(BotSFJ_DebugToneColor(BOT_SFJ_TONE_HAZARD)), "^1" );
	BOOST_CHECK_EQUAL( std::string(BotSFJ_DebugToneColor(BOT_SFJ_TONE_EDGE)), "^8" );
}

BOOST_AUTO_TEST_CASE( trusted_human_routes_survive_a_single_setback )
{
	BOOST_CHECK( BotSFJ_CollisionEndsRoute(0, 1) );
	BOOST_CHECK( !BotSFJ_CollisionEndsRoute(1, 1) );
	BOOST_CHECK( !BotSFJ_CollisionEndsRoute(1, 2) );
	BOOST_CHECK( BotSFJ_CollisionEndsRoute(1, BOT_SFJ_TRUSTED_COLLISIONS) );
	BOOST_CHECK( BotSFJ_SideWallRunFailsHop(1, 1, 0) );
	BOOST_CHECK( !BotSFJ_SideWallRunFailsHop(1, 0, 0) );
	BOOST_CHECK( !BotSFJ_SideWallRunFailsHop(1, 1, 1) );
	BOOST_CHECK( !BotSFJ_SideWallRunFailsHop(0, 1, 0) );

	BOOST_CHECK( !BotSFJ_ApproachBlockEnds(0, 0, 5000) );
	BOOST_CHECK( !BotSFJ_ApproachBlockEnds(0, 1000, 1200) );
	BOOST_CHECK( BotSFJ_ApproachBlockEnds(0, 1000, 1250) );
	BOOST_CHECK( !BotSFJ_ApproachBlockEnds(1, 1000, 1500) );
	BOOST_CHECK( BotSFJ_ApproachBlockEnds(1, 1000, 1600) );

	BOOST_CHECK_EQUAL( BotSFJ_ReplaySlowLimitMs(1), BotSFJ_ReplaySlowLimitMs(0) * 2 );
	/* Trust halves the time spent off course, so a brief wobble no longer aborts. */
	BOOST_CHECK( BotSFJ_ReplayOffCourseTrusted(1000.0f, 400, 1, 1) <=
		BotSFJ_ReplayOffCourseTrusted(1000.0f, 400, 1, 0) );
}

BOOST_AUTO_TEST_CASE( soak_wall_contacts_wait_for_landing_or_stall )
{
	const float from[3] = { 0.0f, 0.0f, 0.0f };
	const float node[3] = { 500.0f, 0.0f, 0.0f };
	const float landing[3] = { 490.0f, 10.0f, 0.0f };
	const int wallFailure = BotSFJ_WallContactFailsHop(2, 1, 1, 0, 3, 0);
	const int sideWallFailure = BotSFJ_WallContactFailsHop(2, 1, 1, 0, 0, 1);

	BOOST_CHECK(!wallFailure);
	BOOST_CHECK(!sideWallFailure);
	BOOST_CHECK(BotSFJ_SoakDefersHopFailure(2, 1, 1));
	BOOST_CHECK(!BotSFJ_SoakDefersHopFailure(0, 1, 1));
	BOOST_CHECK(!BotSFJ_SoakDefersHopFailure(2, 1, 0));
	BOOST_CHECK(BotSFJ_TrackNodePassed(landing, from, node, 1, 48.0f, 48.0f));
	BOOST_CHECK(!BotSFJ_RouteFailureCounts(0, 0, wallFailure, sideWallFailure));
	BOOST_CHECK(BotSFJ_RouteFailureCounts(0, 1, wallFailure, sideWallFailure));
	BOOST_CHECK(BotSFJ_WallContactFailsHop(0, 1, 1, 0, 1, 0));
	BOOST_CHECK(BotSFJ_WallContactFailsHop(0, 1, 1, 1, 0, 1));
	BOOST_CHECK(!BotSFJ_WallContactFailsHop(0, 1, 1, 1, 1, 0));
	BOOST_CHECK(BotSFJ_WallContactFailsHop(2, 0, 1, 0, 1, 0));
	BOOST_CHECK(BotSFJ_WallContactFailsHop(2, 1, 0, 0, 1, 0));
}

BOOST_AUTO_TEST_CASE( route_start_approach_settles_on_the_exact_spot )
{
	BOOST_CHECK_CLOSE( BotSFJ_ApproachArrivalSpeed(500.0f), 400.0f, 0.01 );
	BOOST_CHECK_CLOSE( BotSFJ_ApproachArrivalSpeed(48.0f), 200.0f, 0.01 );
	BOOST_CHECK_CLOSE( BotSFJ_ApproachArrivalSpeed(0.0f), 140.0f, 0.01 );
	BOOST_CHECK( BotSFJ_ApproachArrivalSpeed(96.0f) > BotSFJ_ApproachArrivalSpeed(64.0f) );
}

BOOST_AUTO_TEST_CASE( forward_route_starts_beat_backtracking )
{
	BOOST_CHECK_EQUAL( BotSFJ_BacktrackCost(400.0f, 0.5f, 300.0f), 0.0f );
	BOOST_CHECK_EQUAL( BotSFJ_BacktrackCost(400.0f, 0.0f, 300.0f), 0.0f );
	BOOST_CHECK_EQUAL( BotSFJ_BacktrackCost(20.0f, -1.0f, 300.0f), 0.0f );
	BOOST_CHECK( BotSFJ_BacktrackCost(400.0f, -1.0f, 300.0f) >
		BotSFJ_BacktrackCost(400.0f, -0.5f, 300.0f) );
	BOOST_CHECK( BotSFJ_BacktrackCost(400.0f, -1.0f, 600.0f) >
		BotSFJ_BacktrackCost(400.0f, -1.0f, 0.0f) );
	/* A start right behind costs more than walking the same distance ahead. */
	BOOST_CHECK( BotSFJ_BacktrackCost(200.0f, -1.0f, 0.0f) > 200.0f );
}

BOOST_AUTO_TEST_CASE( edge_dancing_is_detected_and_escapes_follow_the_target )
{
	BOOST_CHECK_EQUAL( BotNav_EdgeStallCount(0, 0, 0.0f, 1000), 1 );
	BOOST_CHECK_EQUAL( BotNav_EdgeStallCount(1, 1000, 40.0f, 2000), 2 );
	BOOST_CHECK_EQUAL( BotNav_EdgeStallCount(2, 2000, 40.0f, 3000), BOT_NAV_EDGE_STALL_ESCAPES );
	BOOST_CHECK_EQUAL( BotNav_EdgeStallCount(2, 1000, 40.0f, 6000), 1 );
	BOOST_CHECK_EQUAL( BotNav_EdgeStallCount(2, 2000, 200.0f, 2500), 1 );
	BOOST_CHECK( BotNav_EdgeEscapeScore(48.0f, 1.0f, 1) > BotNav_EdgeEscapeScore(64.0f, -1.0f, 1) );
	BOOST_CHECK( BotNav_EdgeEscapeScore(64.0f, -1.0f, 0) > BotNav_EdgeEscapeScore(48.0f, 1.0f, 0) );
}

BOOST_AUTO_TEST_CASE( combat_respects_lethal_edges_more_than_routes )
{
	BOOST_CHECK_CLOSE( BotNav_CombatLookahead(0.0f), 96.0f, 0.01 );
	BOOST_CHECK_CLOSE( BotNav_CombatLookahead(400.0f), 160.0f, 0.01 );
	BOOST_CHECK_CLOSE( BotNav_CombatLookahead(2000.0f), 256.0f, 0.01 );
	BOOST_CHECK_CLOSE( BotNav_JumpLandingDistance(300.0f, 225.0f, 800.0f), 168.75f, 0.01 );
	BOOST_CHECK_EQUAL( BotNav_JumpLandingDistance(300.0f, 225.0f, 0.0f), 0.0f );
	BOOST_CHECK( !BotNav_CombatFallTooCostly(0, 100) );
	BOOST_CHECK( !BotNav_CombatFallTooCostly(60, 100) );
	BOOST_CHECK( BotNav_CombatFallTooCostly(70, 100) );
	BOOST_CHECK( BotNav_CombatFallTooCostly(20, 40) );
}

BOOST_AUTO_TEST_CASE( air_side_switch_leads_the_velocity_turn )
{
	const float vx = cosf(-5.0f / 57.29577951308232f) * 600.0f;
	const float vy = sinf(-5.0f / 57.29577951308232f) * 600.0f;
	int switched = 1;

	/* Without lead the velocity is still short of the route: keep turning. */
	BOOST_CHECK_EQUAL( BotSFJ_AirSideSwitchLead(1, 0.0f, vx, vy, 0, 0, 0, &switched, 0.0f, 0.1f), 1 );
	/* Turning fast toward the route: flip early instead of swinging past it. */
	BOOST_CHECK_EQUAL( BotSFJ_AirSideSwitchLead(1, 0.0f, vx, vy, 0, 0, 0, &switched, 200.0f, 0.1f), -1 );
	/* The lead is capped so a noisy rate cannot flip a correct side wildly. */
	BOOST_CHECK_EQUAL( BotSFJ_AirSideSwitchLead(1, 0.0f, vx, vy, 0, 0, 0, &switched, -5000.0f, 0.1f), 1 );
}

BOOST_AUTO_TEST_CASE( defenders_recover_stolen_flags_or_escort_a_closer_carrier )
{
	BOOST_CHECK_EQUAL( BotSFJ_DefenderGoal(0, -1.0f, -1.0f), BOT_SFJ_GOAL_FLAG_DEFEND );
	BOOST_CHECK_EQUAL( BotSFJ_DefenderGoal(0, 0.0f, -1.0f), BOT_SFJ_GOAL_FLAG_DEFEND );
	BOOST_CHECK_EQUAL( BotSFJ_DefenderGoal(1, 1000.0f, -1.0f), BOT_SFJ_GOAL_FLAG_RECOVER );
	BOOST_CHECK_EQUAL( BotSFJ_DefenderGoal(1, 200.0f, 1000.0f), BOT_SFJ_GOAL_FLAG_RECOVER );
	BOOST_CHECK_EQUAL( BotSFJ_DefenderGoal(1, 1000.0f, 200.0f), BOT_SFJ_GOAL_ESCORT );
	BOOST_CHECK_EQUAL( BotSFJ_DefenderGoal(1, 200.0f, 200.0f), BOT_SFJ_GOAL_FLAG_RECOVER );
	BOOST_CHECK_EQUAL( BotSFJ_DefenderGoal(0, -1.0f, 200.0f), BOT_SFJ_GOAL_ESCORT );
	BOOST_CHECK_EQUAL( BotSFJ_DefenderGoal(1, -1.0f, 200.0f), BOT_SFJ_GOAL_ESCORT );
	/* Carriers always score, even if their own flag is stolen and closer. */
	BOOST_CHECK_EQUAL( BotSFJ_FlagGoal(1, 1, 50.0f, 1000.0f), BOT_SFJ_GOAL_FLAG_SCORE );
}

BOOST_AUTO_TEST_CASE( routes_can_make_progress_inside_flag_capture_approaches )
{
	BOOST_CHECK_GT( BotSFJ_GoalRouteScore(512.0f, 100.0f, 450.0f), 0.0f );
	BOOST_CHECK_GT( BotSFJ_GoalRouteScore(320.0f, 0.0f, 320.0f), 0.0f );
	BOOST_CHECK_GT( BotSFJ_GoalRouteScore(100.0f, 0.0f, 100.0f), 0.0f );
	BOOST_CHECK_LT( BotSFJ_GoalRouteScore(100.0f, 200.0f, 100.0f), 0.0f );
	BOOST_CHECK_LE( BotSFJ_GoalRouteScore(0.0f, 0.0f, 0.0f), 0.0f );
	BOOST_CHECK_GT( BotSFJ_GoalRouteScore(1000.0f, 200.0f, 100.0f), 0.0f );
}

BOOST_AUTO_TEST_CASE( trusted_replay_never_abandons_for_drift_alone )
{
	const float dev = BOT_SFJ_REPLAY_ABANDON_DEVIATION * 1.2f;

	BOOST_CHECK( BotSFJ_ReplayAbandonTrusted(dev, BOT_SFJ_REPLAY_ABANDON_MS, 1, 0) );
	BOOST_CHECK( !BotSFJ_ReplayAbandonTrusted(dev, BOT_SFJ_REPLAY_ABANDON_MS, 1, 1) );
	BOOST_CHECK( !BotSFJ_ReplayAbandonTrusted(BOT_SFJ_REPLAY_ABANDON_DEVIATION * 2.0f,
		BOT_SFJ_REPLAY_ABANDON_MS, 1, 1) );
	BOOST_CHECK( !BotSFJ_ReplayAbandonTrusted(BOT_SFJ_REPLAY_ABANDON_DEVIATION * 2.0f,
		BOT_SFJ_REPLAY_ABANDON_MS * 2, 1, 1) );
	BOOST_CHECK( !BotSFJ_ReplayAbandonTrusted(2000.0f, 4000, 0, 1) );
	BOOST_CHECK( BotSFJ_ReplayAbandonTrusted(2000.0f, 4000, 0, 0) );
}

BOOST_AUTO_TEST_CASE( replay_jump_release_uses_raw_input_and_each_hops_own_takeoff )
{
	bot_sfj_replay_sample_t samples[8] = {};
	const int times[] = {100, 110, 120, 450, 480, 500, 510, 520};

	for (int i = 0; i < 8; ++i)
	{
		samples[i].timeMs = times[i];
		samples[i].node = i >= 5;
		samples[i].up = 127;
		samples[i].flags = BOT_SFJ_REPLAY_FLAG_JUMP;
	}
	samples[0].flags |= BOT_SFJ_REPLAY_FLAG_GROUNDED;
	samples[4].up = 0; // Raw release wins even if pmove still reports jump held.
	samples[5].flags |= BOT_SFJ_REPLAY_FLAG_GROUNDED;
	samples[7].up = 0;
	BOOST_CHECK_EQUAL( BotSFJ_ReplayJumpReleaseMs(samples, 8, 0), 370 );
	BOOST_CHECK_EQUAL( BotSFJ_ReplayJumpReleaseMs(samples, 8, 1), 10 );
	BOOST_CHECK_EQUAL( BotSFJ_ReplayJumpReleaseMs(samples, 7, 1), -1 );
	BOOST_CHECK_EQUAL( BotSFJ_ReplayJumpReleaseMs(nullptr, 0, 0), -1 );
	samples[3].flags |= BOT_SFJ_REPLAY_FLAG_WALLRUN;
	BOOST_CHECK_EQUAL( BotSFJ_ReplayJumpReleaseMs(samples, 8, 0), -1 );
}

BOOST_AUTO_TEST_CASE( edit_route_direction_requires_clear_progress_toward_one_base )
{
	BOOST_CHECK_EQUAL( BotSFJ_EditFlagDirection(140.0f, -70.0f), -1 );
	BOOST_CHECK_EQUAL( BotSFJ_EditFlagDirection(-70.0f, 140.0f), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_EditFlagDirection(140.0f, 100.0f), 0 );
	BOOST_CHECK_EQUAL( BotSFJ_EditFlagDirection(20.0f, -100.0f), 0 );
}

BOOST_AUTO_TEST_CASE( human_yaw_is_copied_only_for_turns_or_trouble )
{
	bot_sfj_replay_sample_t samples[4];
	int i;

	memset(samples, 0, sizeof(samples));
	for (i = 0; i < 4; i++)
	{
		samples[i].timeMs = i * 150;
		samples[i].speed = 600.0f;
		samples[i].velYaw = 90.0f;
	}
	BOOST_CHECK( !BotSFJ_ReplayTurnAhead(samples, 4, 0, BOT_SFJ_REPLAY_TURN_MS, BOT_SFJ_REPLAY_TURN_DEG) );
	samples[2].velYaw = 130.0f;
	BOOST_CHECK( BotSFJ_ReplayTurnAhead(samples, 4, 0, BOT_SFJ_REPLAY_TURN_MS, BOT_SFJ_REPLAY_TURN_DEG) );
	/* A turn beyond the look-ahead window is not yet a reason to steer. */
	samples[2].velYaw = 90.0f;
	samples[3].velYaw = 130.0f;
	BOOST_CHECK( !BotSFJ_ReplayTurnAhead(samples, 4, 0, BOT_SFJ_REPLAY_TURN_MS, BOT_SFJ_REPLAY_TURN_DEG) );
	/* Wrapping across 180 is a small turn. */
	samples[3].velYaw = 90.0f;
	samples[0].velYaw = 175.0f;
	samples[1].velYaw = samples[2].velYaw = -175.0f;
	BOOST_CHECK( !BotSFJ_ReplayTurnAhead(samples, 4, 0, BOT_SFJ_REPLAY_TURN_MS, BOT_SFJ_REPLAY_TURN_DEG) );
	BOOST_CHECK( !BotSFJ_ReplayTurnAhead(NULL, 4, 0, BOT_SFJ_REPLAY_TURN_MS, BOT_SFJ_REPLAY_TURN_DEG) );

	BOOST_CHECK( !BotSFJ_ReplaySteers(0, 0, 0, 0) );
	BOOST_CHECK( BotSFJ_ReplaySteers(1, 0, 0, 0) );
	BOOST_CHECK( BotSFJ_ReplaySteers(0, 1, 0, 0) );
	BOOST_CHECK( BotSFJ_ReplaySteers(0, 0, 1, 0) );
	BOOST_CHECK( BotSFJ_ReplaySteers(0, 0, 0, 1) );
}

BOOST_AUTO_TEST_CASE( recorded_evidence_overrides_predicted_hazards )
{
	BOOST_CHECK( BotSFJ_TrustOverridesPrediction(1, 0, 0) );
	BOOST_CHECK( !BotSFJ_TrustOverridesPrediction(1, 1, 0) );
	BOOST_CHECK( BotSFJ_TrustOverridesPrediction(1, 1, 1) );
	BOOST_CHECK( !BotSFJ_TrustOverridesPrediction(0, 1, 1) );
	BOOST_CHECK( !BotSFJ_TrustOverridesPrediction(0, 0, 1) );

	BOOST_CHECK( BotSFJ_FlightHazardVetoes(1, 0, 1) );
	BOOST_CHECK( BotSFJ_FlightHazardVetoes(1, 1, 0) );
	BOOST_CHECK( !BotSFJ_FlightHazardVetoes(1, 1, 1) );
	BOOST_CHECK( !BotSFJ_FlightHazardVetoes(0, 0, 0) );
}

BOOST_AUTO_TEST_CASE( bots_ride_rising_elevators )
{
	BOOST_CHECK( !BotNav_ElevatorRideHolds(0, 200.0f, 0, 0, 1, -1, 0) );
	BOOST_CHECK( BotNav_ElevatorRideHolds(1, 200.0f, 0, 0, 0, -1, 1000) );
	BOOST_CHECK( !BotNav_ElevatorRideHolds(1, 0.0f, 0, 0, 1, -1, 1000) );
	BOOST_CHECK( !BotNav_ElevatorRideHolds(1, -200.0f, 0, 0, 1, -1, 1000) );
	BOOST_CHECK( BotNav_ElevatorRideHolds(1, 0.0f, 0, 1, 1, 200, 200) );
	BOOST_CHECK( !BotNav_ElevatorRideHolds(1, 0.0f, 0, 1, 0, 200, 200) );
	BOOST_CHECK( !BotNav_ElevatorRideHolds(1, 0.0f, 0, 1, 1, BOT_NAV_ELEVATOR_START_MS, 2000) );
	/* Waiting for a lift to start lasts seconds, not a moment. */
	BOOST_CHECK( BotNav_ElevatorRideHolds(1, 0.0f, 0, 1, 1, 3000, 3000) );
	/* A lift travelling up holds the bot even on its slow first frames. */
	BOOST_CHECK( BotNav_ElevatorRideHolds(1, 2.0f, 1, 0, 0, -1, 1000) );
	BOOST_CHECK( !BotNav_ElevatorRideHolds(1, -200.0f, 1, 0, 0, -1, 1000) );
	/* A stuck lift never holds the bot forever. */
	BOOST_CHECK( !BotNav_ElevatorRideHolds(1, 200.0f, 0, 0, 1, -1, BOT_NAV_ELEVATOR_MAX_MS + 1) );
	/* An enemy only pulls the bot off a lift that is not rising. */
	BOOST_CHECK( BotNav_ElevatorEnemyBreaksHold(1, 0) );
	BOOST_CHECK( !BotNav_ElevatorEnemyBreaksHold(1, 1) );
	BOOST_CHECK( !BotNav_ElevatorEnemyBreaksHold(0, 0) );

	BOOST_CHECK( BotSFJ_ElevatorPauseAllows(1, 1, 0, 5000) );
	BOOST_CHECK( !BotSFJ_ElevatorPauseAllows(1, 0, 0, 0) );
	BOOST_CHECK( !BotSFJ_ElevatorPauseAllows(0, 1, 0, 0) );
	BOOST_CHECK( !BotSFJ_ElevatorPauseAllows(1, 1, 1, 0) );
	BOOST_CHECK( !BotSFJ_ElevatorPauseAllows(1, 1, 0, BOT_NAV_ELEVATOR_MAX_MS + 1) );
}

BOOST_AUTO_TEST_CASE( bots_commit_to_route_walks_and_learn_loops )
{
	BOOST_CHECK( !BotSFJ_BacktrackPaysOff(300.0f, 0.0f) );
	BOOST_CHECK( BotSFJ_BacktrackPaysOff(400.0f, 0.0f) );
	BOOST_CHECK( !BotSFJ_BacktrackPaysOff(600.0f, 600.0f) );
	BOOST_CHECK( BotSFJ_BacktrackPaysOff(800.0f, 600.0f) );

	BOOST_CHECK_EQUAL( BotSFJ_WalkCommitMs(0.0f), BOT_SFJ_WALK_COMMIT_MIN_MS );
	BOOST_CHECK_EQUAL( BotSFJ_WalkCommitMs(400.0f), 3500 );
	BOOST_CHECK_EQUAL( BotSFJ_WalkCommitMs(5000.0f), BOT_SFJ_WALK_COMMIT_MAX_MS );
	BOOST_CHECK_EQUAL( BotSFJ_WalkCommitMs(-5.0f), BOT_SFJ_WALK_COMMIT_MIN_MS );
	BOOST_CHECK( BotSFJ_WalkCommitted(2000, 1000) );
	BOOST_CHECK( !BotSFJ_WalkCommitted(2000, 2000) );
	BOOST_CHECK( !BotSFJ_WalkCommitted(0, 1000) );

	BOOST_CHECK_EQUAL( BotSFJ_LoopReplanCount(2, 1000, 2000, 1, 0), 3 );
	BOOST_CHECK_EQUAL( BotSFJ_LoopReplanCount(2, 1000, 2000, 0, 0), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_LoopReplanCount(2, 1000, 2000, 1, 1), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_LoopReplanCount(2, 1000, 1000 + BOT_SFJ_LOOP_WINDOW_MS + 1, 1, 0), 1 );
	BOOST_CHECK( !BotSFJ_LoopDetected(2, 0) );
	BOOST_CHECK( BotSFJ_LoopDetected(BOT_SFJ_LOOP_REPLANS, 0) );
	BOOST_CHECK( BotSFJ_LoopDetected(0, BOT_SFJ_GOAL_STALL_MS) );

	BOOST_CHECK_EQUAL( BotSFJ_LoopPenalty(0), 1.0f );
	BOOST_CHECK( BotSFJ_LoopPenalty(1) < 1.0f );
	BOOST_CHECK( BotSFJ_LoopPenalty(2) < BotSFJ_LoopPenalty(1) );
	BOOST_CHECK_EQUAL( BotSFJ_LoopPenalty(100), 0.15f );
}

BOOST_AUTO_TEST_CASE( route_runners_hold_combat )
{
	/* disabled */
	BOOST_CHECK( !BotNav_RouteCombatHold(0, 1, 1, 1, 0, 0) );
	/* Damage does not turn a recorded hop or its next takeoff into combat movement. */
	BOOST_CHECK( BotNav_RouteCombatHold(1, 1, 0, 0, 1, 1) );
	/* carriers ignore lightning/projectiles, not saber/push/grip */
	BOOST_CHECK( BotNav_RouteCombatHold(1, 0, 1, 0, 0, 1) );
	BOOST_CHECK( !BotNav_RouteCombatHold(1, 0, 1, 0, 1, 1) );
	/* enemy-flag runners fight once hit at all */
	BOOST_CHECK( BotNav_RouteCombatHold(1, 0, 0, 1, 0, 0) );
	BOOST_CHECK( !BotNav_RouteCombatHold(1, 0, 0, 1, 0, 1) );
	/* grounded, no flag business: normal combat */
	BOOST_CHECK( !BotNav_RouteCombatHold(1, 0, 0, 0, 0, 0) );
}

BOOST_AUTO_TEST_CASE( route_input_commitment_survives_enemy_and_landing_transitions )
{
	for (int phase = BOT_SFJ_PHASE_OFF; phase <= BOT_SFJ_PHASE_ABORT; ++phase)
	{
		BOOST_CHECK( BotSFJ_RouteInputCommitted(1, 0, phase) );
		BOOST_CHECK( !BotSFJ_RouteInputCommitted(0, 0, phase) );
		BOOST_CHECK( BotSFJ_RouteInputCommitted(1, 1, phase) );
		BOOST_CHECK( !BotSFJ_RouteConflictBlocks(BOT_SFJ_CONFLICT_SOFT,
			(bot_sfj_phase_t)phase, 1) );
		BOOST_CHECK( BotSFJ_RouteConflictBlocks(BOT_SFJ_CONFLICT_HARD,
			(bot_sfj_phase_t)phase, 1) );
		for (int hardHit = 0; hardHit < 2; ++hardHit)
			for (int hurt = 0; hurt < 2; ++hurt)
				BOOST_CHECK( BotNav_RouteCombatHold(1,
					BotSFJ_RouteInputCommitted(1, 0, phase), 0, 0, hardHit, hurt) );
	}
}

BOOST_AUTO_TEST_CASE( route_combat_facing_preserves_world_wish )
{
	for (int view = 0; view < 360; view += 15)
		for (int forward = -127; forward <= 127; forward += 127)
			for (int right = -127; right <= 127; right += 127)
			{
				const float wish = BotSFJ_WorldWishYaw((float)view, forward, right);
				const float compensatedView = wish + BotSFJ_AxesYaw(forward, right);
				BOOST_CHECK_SMALL(BotSFJ_AngleDelta(
					compensatedView - BotSFJ_AxesYaw(forward, right), wish), 0.001f);
			}
}

BOOST_AUTO_TEST_CASE( trusted_ground_and_flight_predictions_use_the_same_policy )
{
	for (int unsafe = 0; unsafe < 2; ++unsafe)
		for (int trusted = 0; trusted < 2; ++trusted)
			for (int enabled = 0; enabled < 2; ++enabled)
			{
				const int veto = unsafe && !(trusted && enabled);
				BOOST_CHECK_EQUAL( BotSFJ_GroundPredictionVetoes(unsafe, trusted, enabled), veto );
				BOOST_CHECK_EQUAL( BotSFJ_FlightHazardVetoes(unsafe, trusted, enabled), veto );
			}
	BOOST_CHECK( BotSFJ_GroundPredictionVetoes(1, BotSFJ_TrackHopTrusted(1, 0, 10), 1) );
	BOOST_CHECK( BotSFJ_GroundPredictionVetoes(1, BotSFJ_TrackHopTrusted(0, 5, 0), 1) );
}

BOOST_AUTO_TEST_CASE( circle_start_discovery_precedes_legacy_ledge_recovery )
{
	BOOST_CHECK( BotSFJ_DiscoverBeforeLedgeRecovery(1, 1, 1, 0, 0, 0, 1) );
	BOOST_CHECK( !BotSFJ_DiscoverBeforeLedgeRecovery(0, 1, 1, 0, 0, 0, 1) );
	BOOST_CHECK( !BotSFJ_DiscoverBeforeLedgeRecovery(1, 0, 1, 0, 0, 0, 1) );
	BOOST_CHECK( !BotSFJ_DiscoverBeforeLedgeRecovery(1, 1, 0, 0, 0, 0, 1) );
	BOOST_CHECK( !BotSFJ_DiscoverBeforeLedgeRecovery(1, 1, 1, 1, 0, 0, 1) );
	BOOST_CHECK( !BotSFJ_DiscoverBeforeLedgeRecovery(1, 1, 1, 0, 1, 0, 1) );
	BOOST_CHECK( !BotSFJ_DiscoverBeforeLedgeRecovery(1, 1, 1, 0, 0, 1, 1) );
	BOOST_CHECK( !BotSFJ_DiscoverBeforeLedgeRecovery(1, 1, 1, 0, 0, 0, 0) );
}

BOOST_AUTO_TEST_CASE( route_failure_attribution_covers_unlaunched_and_interrupted_hops )
{
	BOOST_CHECK_EQUAL( BotSFJ_PendingFailureNode(0, 0, 0, 1, 2, 4), 2 );
	BOOST_CHECK_EQUAL( BotSFJ_PendingFailureNode(0, 0, 1, 1, 2, 4), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_PendingFailureNode(1, 0, 1, 1, 2, 4), 1 );
	BOOST_CHECK_EQUAL( BotSFJ_PendingFailureNode(1, 0, 0, 1, 4, 4), 3 );
	BOOST_CHECK_EQUAL( BotSFJ_PendingFailureNode(1, 0, 0, 0, 0, 0), -1 );
	BOOST_CHECK_EQUAL( BotSFJ_PendingFailureNode(0, 1, 0, 1, 2, 4), -1 );
	BOOST_CHECK_EQUAL( BotSFJ_PendingFailureNode(0, 0, 0, 1, 4, 4), -1 );
	BOOST_CHECK_EQUAL( BotSFJ_PendingFailureNode(0, 0, 1, -1, 2, 4), -1 );
	BOOST_CHECK( BotSFJ_PendingDeathAllows(1000, 6000, 0, 1, 0) );
	BOOST_CHECK( !BotSFJ_PendingDeathAllows(1000, 6001, 0, 1, 0) );
	BOOST_CHECK( !BotSFJ_PendingDeathAllows(0, 1000, 0, 1, 0) );
	BOOST_CHECK( !BotSFJ_PendingDeathAllows(1000, 999, 0, 1, 0) );
	BOOST_CHECK( !BotSFJ_PendingDeathAllows(1000, 2000, -1, 1, 0) );
	BOOST_CHECK( !BotSFJ_PendingDeathAllows(1000, 2000, 1, 1, 0) );
	BOOST_CHECK( BotSFJ_PendingDeathAllows(1000, 2500, 0, 1, 1) );
	BOOST_CHECK( !BotSFJ_PendingDeathAllows(1000, 2501, 0, 1, 1) );
	BOOST_CHECK( BotSFJ_PendingDeathAllows(1000, 2501, 0, 1, 0) );
}

BOOST_AUTO_TEST_CASE( editmode_flags_problem_routes )
{
	BOOST_CHECK( !BotSFJ_RouteIsProblematic(0, 0, 0, 0, 0) );
	BOOST_CHECK( !BotSFJ_RouteIsProblematic(0, 0, 0, 2, 0) );
	BOOST_CHECK( BotSFJ_RouteIsProblematic(0, 0, 1, 2, 0) );
	BOOST_CHECK( !BotSFJ_RouteIsProblematic(0, 0, 2, 2, 0) );
	BOOST_CHECK( BotSFJ_RouteIsProblematic(1, 0, 10, 0, 0) );
	BOOST_CHECK( BotSFJ_RouteIsProblematic(0, 1, 10, 0, 0) );
	BOOST_CHECK( BotSFJ_RouteIsProblematic(0, 0, 10, 0, 1) );
}

BOOST_AUTO_TEST_CASE( speed_hops_lose_trust_sooner_and_recover_with_success )
{
	BOOST_CHECK( BotSFJ_TrackHopTrustedForSpeed(0, 1, 0, 1) );
	BOOST_CHECK( !BotSFJ_TrackHopTrustedForSpeed(0, 2, 0, 1) );
	BOOST_CHECK( BotSFJ_TrackHopTrustedForSpeed(0, 2, 0, 0) );
	BOOST_CHECK( BotSFJ_TrackHopTrustedForSpeed(0, 2, 3, 1) );
	BOOST_CHECK( BotSFJ_TrackHopTrustedForSpeed(0, 2, 4, 1) );
	BOOST_CHECK( !BotSFJ_TrackHopTrustedForSpeed(1, 0, 16, 1) );
	BOOST_CHECK( !BotSFJ_TrackHopTrustedForSpeed(1, 0, 16, 0) );
	for (int failures = 0; failures < 20; ++failures)
		for (int lethal = 0; lethal < 2; ++lethal)
		{
			const int normal = BotSFJ_HopRetryDelayForSpeed(failures, lethal, 0);
			BOOST_CHECK_EQUAL( normal, BotSFJ_HopRetryDelay(failures, lethal) );
			BOOST_CHECK_EQUAL( BotSFJ_HopRetryDelayForSpeed(failures, lethal, 1),
				std::min(300000, normal * 2) );
		}
	const float reliability = BotSFJ_HopReliability(2, 1);
	BOOST_CHECK_LT( BotSFJ_SpeedReliability(reliability, 1), reliability );
	BOOST_CHECK_EQUAL( BotSFJ_SpeedReliability(reliability, 0), reliability );
	BOOST_CHECK_EQUAL( BotSFJ_SpeedReliability(1.0f, 1), 1.0f );
}

BOOST_AUTO_TEST_CASE( short_connector_quality_rewards_speed_and_observed_success )
{
	const float quick = BotSFJ_TrackConnectorScore(256.0f, 600, 1.0f);
	BOOST_CHECK_GT( quick, BotSFJ_TrackConnectorScore(256.0f, 1200, 1.0f) );
	BOOST_CHECK_GT( BotSFJ_TrackConnectorScore(256.0f, 600, 1.5f), quick );
	BOOST_CHECK_LT( BotSFJ_TrackConnectorScore(256.0f, 600, 0.35f), quick );
	BOOST_CHECK_EQUAL( BotSFJ_TrackConnectorScore(127.0f, 600, 1.0f), 0.0f );
	BOOST_CHECK_EQUAL( BotSFJ_TrackConnectorScore(769.0f, 600, 1.0f), 0.0f );
	BOOST_CHECK_EQUAL( BotSFJ_TrackConnectorScore(256.0f, 0, 1.0f), 0.0f );
	BOOST_CHECK_EQUAL( BotSFJ_TrackConnectorScore(256.0f, 600, 0.0f), 0.0f );
}

BOOST_AUTO_TEST_CASE( short_goal_connectors_reward_force_starts_without_rewarding_detours )
{
	const float flat = BotSFJ_ShortGoalBonus(1, 0, 500, 300, 0, 1);
	BOOST_CHECK_GT(BotSFJ_ShortGoalBonus(1, 1, 500, 300, 0, 1), flat);
	BOOST_CHECK_LE(BotSFJ_ShortGoalBonus(2, 1, 2000, 0, 0, 1), 192.0f);
	BOOST_CHECK_LT(BotSFJ_ShortGoalBonus(1, 1, 500, 300, 512, 1), flat);
	BOOST_CHECK_LT(BotSFJ_ShortGoalBonus(1, 0, 500, 300, 0, 0.25f), flat);
	BOOST_CHECK_EQUAL(BotSFJ_ShortGoalBonus(1, 1, 300, 500, 0, 1), 0);
	BOOST_CHECK_EQUAL(BotSFJ_ShortGoalBonus(3, 1, 500, 300, 0, 1), 0);
	BOOST_CHECK_EQUAL(BotSFJ_ShortGoalBonus(1, 1, 500, 300, 0, 0), 0);
}

BOOST_AUTO_TEST_CASE( route_evidence_uses_post_toggle_speed_context )
{
	/* Activating Speed 3 must consult its cooldown before spending force. */
	const int retryUntil[] = {0, 0, 0, 5000};
	BOOST_CHECK_GT(retryUntil[BotSFJ_TrackStatContext(1, 3)], 1000);
	/* Turning Speed off must consult normal-hop evidence instead. */
	BOOST_CHECK_EQUAL(retryUntil[BotSFJ_TrackStatContext(0, 3)], 0);
	BOOST_CHECK_EQUAL(BotSFJ_TrackStatContext(-1, 3), 0);
	BOOST_CHECK_EQUAL(BotSFJ_TrackStatContext(1, 0), 0);
	BOOST_CHECK(!BotSFJ_TrackSpeedReady(1, 3, 0, 3));
	BOOST_CHECK(!BotSFJ_TrackSpeedReady(1, 3, 1, 2));
	BOOST_CHECK(BotSFJ_TrackSpeedReady(1, 3, 1, 3));
	BOOST_CHECK(!BotSFJ_TrackSpeedReady(0, 0, 1, 3));
	BOOST_CHECK(BotSFJ_TrackSpeedReady(0, 0, 0, 3));
	BOOST_CHECK(!BotSFJ_TrackSpeedReady(-1, -1, 1, 3));
	BOOST_CHECK(BotSFJ_RecordedForceAir(1, 1, 0, 1));
	BOOST_CHECK(!BotSFJ_RecordedForceAir(1, 0, 0, 1));
	BOOST_CHECK(!BotSFJ_RecordedForceAir(1, 1, 1, 1));
	BOOST_CHECK(!BotSFJ_RecordedForceAir(0, 1, 0, 1));
	BOOST_CHECK(!BotSFJ_RecordedForceAir(1, 1, 0, 0));
}

BOOST_AUTO_TEST_CASE( expanded_route_graph_retains_short_link_to_primary_route )
{
	const int count = BOT_SFJ_MAX_TRACK_ROUTES;
	std::vector<float> edges(count * count, -1.0f), seed(count, -1.0f), cost(count);
	std::vector<int> first(count), parent(count);
	seed[0] = 2.0f;
	seed[1] = 500.0f;
	edges[count - 1] = 5.0f;
	edges[(count - 1) * count + 1] = 20.0f;
	BotSFJ_RoutePathsWithParents(count, edges.data(), seed.data(), cost.data(), first.data(), parent.data());
	BOOST_CHECK_EQUAL( first[1], 0 );
	BOOST_CHECK_EQUAL( cost[1], 27.0f );
	BOOST_CHECK_EQUAL( parent[1], count - 1 );
	BOOST_CHECK_EQUAL( parent[count - 1], 0 );
	BOOST_CHECK_GE( BOT_SFJ_REPLAY_TOTAL_SAMPLES / count, 512 );
}

BOOST_AUTO_TEST_CASE( route_approach_pauses_and_goals )
{
	BOOST_CHECK( BotSFJ_ApproachPauseAllows(1, 0, 0, 0) );
	BOOST_CHECK( BotSFJ_ApproachPauseAllows(1, 0, 0, BOT_SFJ_APPROACH_PAUSE_MAX_MS) );
	BOOST_CHECK( !BotSFJ_ApproachPauseAllows(1, 0, 0, BOT_SFJ_APPROACH_PAUSE_MAX_MS + 1) );
	BOOST_CHECK( !BotSFJ_ApproachPauseAllows(1, 1, 0, 0) );
	BOOST_CHECK( !BotSFJ_ApproachPauseAllows(1, 0, 1, 0) );
	BOOST_CHECK( !BotSFJ_ApproachPauseAllows(0, 0, 0, 0) );

	BOOST_CHECK( BotSFJ_CarrierRecovers(1, 1, 200.0f, 1000.0f) );
	BOOST_CHECK( !BotSFJ_CarrierRecovers(1, 1, 900.0f, 1000.0f) );
	BOOST_CHECK( !BotSFJ_CarrierRecovers(1, 0, 200.0f, 1000.0f) );
	BOOST_CHECK( !BotSFJ_CarrierRecovers(0, 1, 200.0f, 1000.0f) );
	BOOST_CHECK( !BotSFJ_CarrierRecovers(1, 1, 200.0f, -1.0f) );

	BOOST_CHECK( BotNav_HuntRefreshDue(3000, 0, 5000, 1) );
	BOOST_CHECK( !BotNav_HuntRefreshDue(3000, 4000, 5000, 1) );
	BOOST_CHECK( BotNav_HuntRefreshDue(3000, 2000, 5000, 1) );
	BOOST_CHECK( BotNav_HuntRefreshDue(3000, 4000, 5000, 0) );
	BOOST_CHECK( BotNav_HuntRefreshDue(3000, 6000, 5000, 1) );
	BOOST_CHECK( !BotNav_HuntRefreshDue(0, 0, 5000, 0) );
}

BOOST_AUTO_TEST_CASE( human_yaw_is_for_problem_solving )
{
	BOOST_CHECK( !BotSFJ_HumanYawUseful(0, 0, 0, 0) );
	BOOST_CHECK( !BotSFJ_HumanYawUseful(0, 0, 0, 1) );
	BOOST_CHECK( !BotSFJ_HumanYawUseful(0, 0, 1, 1) );
	BOOST_CHECK( !BotSFJ_HumanYawUseful(0, 0, BOT_SFJ_HUMAN_YAW_COLLISIONS, 0) );
	BOOST_CHECK( BotSFJ_HumanYawUseful(0, 0, BOT_SFJ_HUMAN_YAW_COLLISIONS, 1) );
	BOOST_CHECK( BotSFJ_HumanYawUseful(1, 0, 0, 0) );
	BOOST_CHECK( BotSFJ_HumanYawUseful(0, 1, 0, 0) );
}

BOOST_AUTO_TEST_CASE( lethal_or_recently_failing_hops_trim_despite_old_passes )
{
	BOOST_CHECK( !BotSFJ_HopBlocked(0, 0, 0) );
	BOOST_CHECK( BotSFJ_HopBlocked(1, 1, 0) );
	BOOST_CHECK( BotSFJ_HopBlocked(1, 1, 1) );
	BOOST_CHECK( !BotSFJ_HopBlocked(0, BOT_SFJ_HOP_BLOCK_FAILURES - 1, 0) );
	BOOST_CHECK( BotSFJ_HopBlocked(0, BOT_SFJ_HOP_BLOCK_FAILURES, 0) );
	BOOST_CHECK( BotSFJ_HopBlocked(0, 10, 2) );
	BOOST_CHECK( !BotSFJ_HopBlocked(0, 3, 5) );
	BOOST_CHECK( !BotSFJ_HopBlocked(0, 5, 4) );
	BOOST_CHECK( BotSFJ_HopBlocked(0, 6, 4) );
}

BOOST_AUTO_TEST_CASE( nonlethal_terminals_recover_but_observed_deaths_still_trim )
{
	int deaths[4] = {}, failures[4] = {}, passes[4] = {2, 2, 1, 0};
	failures[2] = 3;
	const int end = BotSFJ_LearnedEnd(4, 0, deaths, failures, passes);
	BOOST_CHECK_EQUAL(end, 4);
	const int savedMarker = 3;
	std::memset(failures, 0, sizeof(failures));
	BOOST_CHECK_EQUAL(BotSFJ_LearnedEnd(4, savedMarker, deaths, failures, passes), 4);
	deaths[1] = 1;
	BOOST_CHECK_EQUAL(BotSFJ_LearnedEnd(4, savedMarker, deaths, failures, passes), 1);
	BOOST_CHECK_EQUAL(BotSFJ_LearnedEnd(4, 1, deaths, failures, passes), 1);
}

BOOST_AUTO_TEST_CASE( old_route_blocks_expire_once_on_upgrade )
{
	int deaths = 1, failures = 12, passes = 2;
	BotSFJ_MigrateHopEvidence(12, &deaths, &failures, &passes);
	BOOST_CHECK_EQUAL(deaths, 0);
	BOOST_CHECK_EQUAL(failures, 0);
	BOOST_CHECK_EQUAL(passes, 2);
	BOOST_CHECK(BotSFJ_TrackHopTrustedForSpeed(0, failures, passes, 1));
	deaths = 1;
	failures = 12;
	BotSFJ_MigrateHopEvidence(13, &deaths, &failures, &passes);
	BOOST_CHECK_EQUAL(deaths, 1);
	BOOST_CHECK_EQUAL(failures, 12);
	BotSFJ_MigrateHopEvidence(BOT_SFJ_ROUTE_STATS_VERSION, &deaths, &failures, &passes);
	BOOST_CHECK_EQUAL(deaths, 1);
	BOOST_CHECK_EQUAL(failures, 12);
	BOOST_CHECK_EQUAL(passes, 2);
}

BOOST_AUTO_TEST_CASE( lethal_unproven_routes_lose_to_clean_and_proven_alternatives )
{
	const float clean = 600 * BotSFJ_RouteDeathPreference(0, 0);
	const float proven = 900 * BotSFJ_RouteDeathPreference(1, 1);
	const float unproven = 1000 * BotSFJ_RouteDeathPreference(1, 0);
	BOOST_CHECK_GT(clean, unproven);
	BOOST_CHECK_GT(proven, unproven);
}

BOOST_AUTO_TEST_CASE( continuous_highway_beats_a_comparable_transfer_plan )
{
	const float transfer = BotSFJ_RouteTransferCost(64, 500);
	const float edges[9] = {-1, -1, -1, -1, -1, 850 + transfer, -1, -1, -1};
	const float seeds[3] = {1000, 100, -1};
	float cost[3];
	int first[3];
	BotSFJ_RoutePaths(3, edges, seeds, cost, first);
	BOOST_CHECK_GT(cost[2], cost[0]);
	BOOST_CHECK_EQUAL(first[2], 1);
	const float highwayScore = 950 + BotSFJ_ContinuousRouteBonus(950, 6, 2400, 550, 0.9f);
	const float shortChainScore = 1100 + BotSFJ_ContinuousRouteBonus(1100, 2, 800, 550, 1.0f);
	BOOST_CHECK_GT(highwayScore, shortChainScore);
	BOOST_CHECK_LT(950 + BotSFJ_ContinuousRouteBonus(950, 6, 2400, 360, 0.9f), shortChainScore);
	BOOST_CHECK_EQUAL(BotSFJ_ContinuousRouteBonus(950, 6, -100, 550, 1.0f), 0.0f);
	BOOST_CHECK_CLOSE(BotSFJ_FlagLandingBonus(8, 0, 64, 4000, 1, 1),
		BotSFJ_FlagLandingBonus(2, 0, 64, 4000, 1, 1), 0.001f);
	BOOST_CHECK_GT(BotSFJ_RouteTransferCost(500, 500), transfer);
	BOOST_CHECK_LT(BotSFJ_RouteTransferCost(0, 250), transfer);
}

BOOST_AUTO_TEST_CASE( patch_priority_is_bounded_to_unresolved_trial_work )
{
	BOOST_CHECK_GT(BotSFJ_PriorityScore(1000, 1, 1, 0), 1000);
	BOOST_CHECK_GT(BotSFJ_PriorityScore(1000, 1, 1, 3), 1000);
	BOOST_CHECK_EQUAL(BotSFJ_PriorityScore(1000, 1, 1, 4), 1000);
	BOOST_CHECK_EQUAL(BotSFJ_PriorityScore(1000, 1, 0, 0), 1000);
	BOOST_CHECK_EQUAL(BotSFJ_PriorityScore(1000, 0, 1, 0), 1000);
	BOOST_CHECK_EQUAL(BotSFJ_PriorityScore(-20, 1, 1, 0), -20);
}

BOOST_AUTO_TEST_CASE( interference_never_earns_either_outcome_and_soak_preserves_target_mode )
{
	BOOST_CHECK(BotSFJ_RouteEvidenceAllows(0, 0));
	BOOST_CHECK(!BotSFJ_RouteEvidenceAllows(1, 0));
	BOOST_CHECK(!BotSFJ_RouteEvidenceAllows(1, 1));
	BOOST_CHECK(!BotSFJ_RouteEvidenceAllows(0, 1));
	BOOST_CHECK(!BotSFJ_NavigationAwake(0, 1, 0));
	BOOST_CHECK(BotSFJ_NavigationAwake(0, 1, 1));
	BOOST_CHECK(BotSFJ_NavigationAwake(1, 1, 0));
	BOOST_CHECK(BotSFJ_NavigationAwake(0, 0, 0));
}

BOOST_AUTO_TEST_CASE( combat_travel_requires_a_fast_separating_opponent )
{
	BOOST_CHECK(BotSFJ_OpponentEscaping(500, 320, 500, 300));
	BOOST_CHECK(!BotSFJ_OpponentEscaping(500, 320, 500, -300));
	BOOST_CHECK(!BotSFJ_OpponentEscaping(100, 320, 500, 300));
	BOOST_CHECK(!BotSFJ_OpponentEscaping(500, 320, 300, 200));
}

BOOST_AUTO_TEST_CASE( nearby_combat_prevents_route_restarts_but_finishes_airborne_hops )
{
	const unsigned int attacks = (1u << 1) | (1u << 2) | (1u << 3);

	BOOST_CHECK(BotNav_SaberOnlyFallbackEnabled(1, 1, 0, attacks, attacks, attacks));
	BOOST_CHECK(!BotNav_SaberOnlyFallbackEnabled(0, 1, 0, attacks, attacks, attacks));
	BOOST_CHECK(!BotNav_SaberOnlyFallbackEnabled(1, 0, 0, attacks, attacks, attacks));
	BOOST_CHECK(!BotNav_SaberOnlyFallbackEnabled(1, 1, 1, attacks, attacks, attacks));
	BOOST_CHECK(!BotNav_SaberOnlyFallbackEnabled(1, 1, 0, attacks, 0, attacks));

	BOOST_CHECK(BotNav_RouteCombatPriority(1, 1, 1024, 4096, 0, 0, 0));
	BOOST_CHECK(BotNav_RouteCombatPriority(1, 1, 2048, 4096, 0, 0, 0));
	BOOST_CHECK(!BotNav_RouteCombatPriority(1, 1, 2049, 4096, 0, 0, 0));
	BOOST_CHECK(!BotNav_RouteCombatPriority(0, 1, 64, 4096, 0, 0, 0));
	BOOST_CHECK(!BotNav_RouteCombatPriority(1, 0, 64, 4096, 0, 0, 0));
	BOOST_CHECK(!BotNav_RouteCombatPriority(1, 1, 64, 4096, 1, 0, 0));
	BOOST_CHECK(!BotNav_RouteCombatPriority(1, 1, 64, 4096, 0, 1, 0));
	BOOST_CHECK(BotNav_RouteCombatPriority(1, 1, 64, 4096, 1, 1, 1));
	BOOST_CHECK(!BotNav_RouteCombatPriority(1, 1, NAN, 4096, 0, 0, 0));
	BOOST_CHECK(!BotNav_RouteCombatPriority(1, 1, 100, NAN, 0, 0, 0));
	BOOST_CHECK(BotNav_RouteCombatPriority(1, 1, 512, 0, 0, 0, 0));
	BOOST_CHECK(!BotNav_RouteCombatPriority(1, 1, 513, 0, 0, 0, 0));
	BOOST_CHECK(!BotNav_RouteCombatPriority(1, 1, 256, 128, 0, 0, 0));
	BOOST_CHECK(BotNav_RouteCombatPriority(1, 1, 256, 4096,
		BotNav_DuelRouteCombatTravel(1, 1), 0, 0));
	BOOST_CHECK(!BotNav_RouteCombatPriority(0, 1, 256, 4096,
		BotNav_DuelRouteCombatTravel(1, 1), 0, 0));
	BOOST_CHECK(!BotNav_RouteCombatPriority(1, 1, 256, 4096,
		BotNav_DuelRouteCombatTravel(0, 1), 0, 0));
	BOOST_CHECK(BotSFJ_LightRecoveryRoutePriority(1, 1, 0, 0));
	BOOST_CHECK(!BotSFJ_LightRecoveryRoutePriority(0, 1, 0, 0));
	BOOST_CHECK(!BotSFJ_LightRecoveryRoutePriority(1, 0, 0, 0));
	BOOST_CHECK(!BotSFJ_LightRecoveryRoutePriority(1, 1, 1, 0));
	BOOST_CHECK(!BotSFJ_LightRecoveryRoutePriority(1, 1, 0, 1));
}

BOOST_AUTO_TEST_CASE( flag_threats_override_carrier_travel_only_near_the_flag )
{
	BOOST_CHECK(BotNav_FlagThreat(1, 512, 768));
	BOOST_CHECK(!BotNav_FlagThreat(1, 513, 768));
	BOOST_CHECK(!BotNav_FlagThreat(1, 512, 769));
	BOOST_CHECK(!BotNav_FlagThreat(0, 100, 100));
	BOOST_CHECK(!BotNav_FlagThreat(1, -1, 100));
	BOOST_CHECK(!BotNav_FlagThreat(1, 100, NAN));
}

BOOST_AUTO_TEST_CASE( carrier_ahead_of_bot_takes_recovery_priority )
{
	BOOST_CHECK(BotSFJ_UrgentFlagCarrier(0, 1, 200, 300));
	BOOST_CHECK(!BotSFJ_UrgentFlagCarrier(0, 1, 300, 300));
	BOOST_CHECK(!BotSFJ_UrgentFlagCarrier(0, 1, 301, 300));
	BOOST_CHECK(!BotSFJ_UrgentFlagCarrier(1, 1, 200, 300));
	BOOST_CHECK(!BotSFJ_UrgentFlagCarrier(0, 0, 200, 300));
	BOOST_CHECK(!BotSFJ_UrgentFlagCarrier(0, 1, NAN, 300));
	BOOST_CHECK(BotSFJ_UrgentCarrierRouteYield(1, 1, 500, 600));
	BOOST_CHECK(BotSFJ_UrgentCarrierRouteYield(1, 1, 500, 500));
	BOOST_CHECK(!BotSFJ_UrgentCarrierRouteYield(1, 1, 500, 499));
	BOOST_CHECK(!BotSFJ_UrgentCarrierRouteYield(1, 0, 500, 600));
	BOOST_CHECK(!BotSFJ_UrgentCarrierRouteYield(0, 1, 500, 600));
}

BOOST_AUTO_TEST_CASE( carriers_wait_for_return_support_and_retrieve_when_alone )
{
	BOOST_CHECK(BotSFJ_CarrierWaits(1, 1, 256, 1));
	BOOST_CHECK(!BotSFJ_CarrierWaits(1, 1, 256, 0));
	BOOST_CHECK(!BotSFJ_CarrierWaits(1, 0, 256, 1));
	BOOST_CHECK(!BotSFJ_CarrierWaits(0, 1, 256, 1));
	BOOST_CHECK(!BotSFJ_CarrierWaits(1, 1, 512, 1));
	BOOST_CHECK(!BotSFJ_CarrierWaits(1, 1, NAN, 1));
	BOOST_CHECK(BotSFJ_ReturnForWaitingCarrier(0, 1, 1));
	BOOST_CHECK(!BotSFJ_ReturnForWaitingCarrier(1, 1, 1));
	BOOST_CHECK(!BotSFJ_ReturnForWaitingCarrier(0, 0, 1));
	BOOST_CHECK(!BotSFJ_ReturnForWaitingCarrier(0, 1, 0));
}

BOOST_AUTO_TEST_CASE( flag_force_moves_opponents_away_not_toward_the_flag )
{
	const float self[3] = {0, 0, 0};
	const float enemy[3] = {200, 0, 0};
	const float between[3] = {100, 0, 0};
	const float beyond[3] = {300, 0, 0};
	const float behind[3] = {-100, 0, 0};
	const float offAxis[3] = {100, 129, 0};
	const float high[3] = {100, 0, 97};
	const float invalid[3] = {NAN, 0, 0};
	const float diagonalEnemy[3] = {200, 200, 0};
	const float diagonalBetween[3] = {100, 100, 0};
	const float diagonalBeyond[3] = {300, 300, 0};
	BOOST_CHECK_EQUAL(BotNav_FlagForceChoice(self, enemy, between), 1);
	BOOST_CHECK_EQUAL(BotNav_FlagForceChoice(self, enemy, beyond), 2);
	BOOST_CHECK_EQUAL(BotNav_FlagForceChoice(self, enemy, enemy), 1);
	BOOST_CHECK_EQUAL(BotNav_FlagForceChoice(self, enemy, behind), 0);
	BOOST_CHECK_EQUAL(BotNav_FlagForceChoice(self, enemy, offAxis), 0);
	BOOST_CHECK_EQUAL(BotNav_FlagForceChoice(self, enemy, high), 0);
	BOOST_CHECK_EQUAL(BotNav_FlagForceChoice(self, enemy, invalid), 0);
	BOOST_CHECK_EQUAL(BotNav_FlagForceChoice(self, self, between), 0);
	BOOST_CHECK_EQUAL(BotNav_FlagForceChoice(self, diagonalEnemy, diagonalBetween), 1);
	BOOST_CHECK_EQUAL(BotNav_FlagForceChoice(self, diagonalEnemy, diagonalBeyond), 2);
}

BOOST_AUTO_TEST_CASE( route_diversity_prefers_underused_exits_without_inventing_goal_gain )
{
	const float used = BotSFJ_DiversityScore(1000, 1, 0, 12, 12);
	BOOST_CHECK_GT(BotSFJ_DiversityScore(1000, 1, 0, 0, 12), used);
	BOOST_CHECK_LT(BotSFJ_DiversityScore(600, 1, 0, 0, 12), used);
	/* bot_strafetrial 0 still gives an untried cluster alternative a turn, more gently. */
	BOOST_CHECK_GT(BotSFJ_DiversityScore(1000, 0, 0, 0, 12), used);
	BOOST_CHECK_LT(BotSFJ_DiversityScore(1000, 0, 0, 0, 12), BotSFJ_DiversityScore(1000, 1, 0, 0, 12));
	BOOST_CHECK_EQUAL(BotSFJ_DiversityScore(1000, 1, 1, 0, 12), used);
	BOOST_CHECK_EQUAL(BotSFJ_DiversityScore(-20, 1, 0, 0, 12), -20);
	BOOST_CHECK_LE(BotSFJ_DiversityScore(1000, 1, 0, 0, 100000), 1350 + 256);
}

BOOST_AUTO_TEST_CASE( short_feeders_value_flag_proximity_and_safe_goal_progress )
{
	const float away = BotSFJ_FeederBonus(2, 60, 1000, 2000, 1);
	BOOST_CHECK_GT(BotSFJ_FeederBonus(2, 60, 1000, 100, 1), away);
	BOOST_CHECK_GT(BotSFJ_FeederBonus(2, 60, 1000, 100, 1),
		BotSFJ_FeederBonus(2, 60, 1000, 100, 0.3f));
	BOOST_CHECK_GT(BotSFJ_FeederBonus(3, 60, 1000, 100, 1), 0);
	BOOST_CHECK_EQUAL(BotSFJ_FeederBonus(4, 60, 1000, 100, 1), 0);
	BOOST_CHECK_EQUAL(BotSFJ_FeederBonus(2, 60, -100, 100, 1), 0);
	BOOST_CHECK_EQUAL(BotSFJ_FeederBonus(2, 1200, 1000, 100, 1), 0);
	BOOST_CHECK(BotSFJ_Highway(13, 4200, 564, 810));
	BOOST_CHECK(!BotSFJ_Highway(2, 4200, 564, 810));
	BOOST_CHECK_GT(BotSFJ_HighwayTrialBonus(1000, 1, 0, BOT_SFJ_TRIAL_UNTRIED), 0);
	BOOST_CHECK_EQUAL(BotSFJ_HighwayTrialBonus(1000, 0, 0, BOT_SFJ_TRIAL_UNTRIED), 0);
	BOOST_CHECK_EQUAL(BotSFJ_HighwayTrialBonus(1000, 1, 1, BOT_SFJ_TRIAL_UNTRIED), 0);
	BOOST_CHECK_EQUAL(BotSFJ_HighwayTrialBonus(1000, 1, 0, BOT_SFJ_TRIAL_PROVEN), 0);
}

BOOST_AUTO_TEST_CASE( grounded_flag_priority_uses_on_foot_pickup )
{
	BOOST_CHECK(BotSFJ_FlagPickupPriority(BOT_SFJ_GOAL_FLAG_ATTACK, 0, 1, 200, 512));
	BOOST_CHECK(BotSFJ_FlagPickupPriority(BOT_SFJ_GOAL_FLAG_RECOVER, 0, 1, 512, 512));
	BOOST_CHECK(BotSFJ_FlagPickupPriority(BOT_SFJ_GOAL_FLAG_SCORE, 0, 1, 200, 512));
	BOOST_CHECK(!BotSFJ_FlagPickupPriority(BOT_SFJ_GOAL_FLAG_ATTACK, 1, 1, 200, 512));
	BOOST_CHECK(!BotSFJ_FlagPickupPriority(BOT_SFJ_GOAL_FLAG_ATTACK, 0, 0, 200, 512));
	BOOST_CHECK(!BotSFJ_FlagPickupPriority(BOT_SFJ_GOAL_FLAG_ATTACK, 0, 1, 513, 512));
	BOOST_CHECK(!BotSFJ_FlagPickupPriority(BOT_SFJ_GOAL_ENEMY, 0, 1, 200, 512));
	BOOST_CHECK(!BotSFJ_FlagPickupPriority(BOT_SFJ_GOAL_FLAG_ATTACK, 0, 1, 200, 0));
}

BOOST_AUTO_TEST_CASE( close_flag_goal_does_not_supply_a_noisy_heading )
{
	const float origin[3] = { 100, 200, 24 };
	const float same[3] = { 100, 200, 24 };
	const float edge[3] = { 116, 200, 56 };
	const float outside[3] = { 116.1f, 200, 24 };
	const float upstairs[3] = { 100, 200, 57 };

	BOOST_CHECK(BotSFJ_FlagGoalNear(BOT_SFJ_GOAL_FLAG_ATTACK, origin, same));
	BOOST_CHECK(BotSFJ_FlagGoalNear(BOT_SFJ_GOAL_FLAG_SCORE, origin, edge));
	BOOST_CHECK(BotSFJ_FlagGoalNear(BOT_SFJ_GOAL_FLAG_DEFEND, origin, same));
	BOOST_CHECK(BotSFJ_FlagGoalNear(BOT_SFJ_GOAL_FLAG_WAIT, origin, same));
	BOOST_CHECK(BotSFJ_FlagGoalNear(BOT_SFJ_GOAL_FLAG_RECOVER, origin, same));
	BOOST_CHECK(!BotSFJ_FlagGoalNear(BOT_SFJ_GOAL_FLAG_ATTACK, origin, outside));
	BOOST_CHECK(!BotSFJ_FlagGoalNear(BOT_SFJ_GOAL_FLAG_ATTACK, origin, upstairs));
	BOOST_CHECK(!BotSFJ_FlagGoalNear(BOT_SFJ_GOAL_ENEMY, origin, same));
}

BOOST_AUTO_TEST_CASE( interrupted_route_flaws_do_not_count_as_route_failures )
{
	BOOST_CHECK(!BotSFJ_RouteFailureCounts(1, 0, 1, 1));
	BOOST_CHECK(!BotSFJ_RouteFailureCounts(1, 0, 0, 0));
	BOOST_CHECK(BotSFJ_RouteFailureCounts(0, 1, 0, 0));
	BOOST_CHECK(BotSFJ_RouteFailureCounts(0, 0, 1, 0));
	BOOST_CHECK(BotSFJ_RouteFailureCounts(0, 0, 0, 1));
}

BOOST_AUTO_TEST_CASE( strafe_trial_classifies_and_ranks_routes )
{
	BOOST_CHECK_EQUAL( BotSFJ_RouteTrialClass(0, 0, 0), BOT_SFJ_TRIAL_UNTRIED );
	BOOST_CHECK_EQUAL( BotSFJ_RouteTrialClass(5, 4, 0), BOT_SFJ_TRIAL_UNTRIED );
	BOOST_CHECK_EQUAL( BotSFJ_RouteTrialClass(2, 0, 0), BOT_SFJ_TRIAL_FAILING );
	BOOST_CHECK_EQUAL( BotSFJ_RouteTrialClass(1, 0, 1), BOT_SFJ_TRIAL_PROVEN );

	/* Trial mode: nearby untried beats a barely tested proven route; far untried is neutral. */
	BOOST_CHECK_GT( BotSFJ_SelectionScore(100.0f, 1, 0, BOT_SFJ_TRIAL_UNTRIED, 0.5f, 0, 500.0f),
		BotSFJ_SelectionScore(100.0f, 1, 0, BOT_SFJ_TRIAL_PROVEN, 0.67f, 1, 500.0f) );
	BOOST_CHECK_EQUAL( BotSFJ_SelectionScore(100.0f, 1, 0, BOT_SFJ_TRIAL_UNTRIED, 0.5f, 0, 2000.0f), 100.0f );
	/* ...but a route that keeps working gathers weight and overtakes exploration. */
	BOOST_CHECK_GT( BotSFJ_SelectionScore(100.0f, 1, 0, BOT_SFJ_TRIAL_PROVEN, 0.95f, 40, 500.0f),
		BotSFJ_SelectionScore(100.0f, 1, 0, BOT_SFJ_TRIAL_UNTRIED, 0.5f, 0, 500.0f) );
	/* Mode 0 and carriers exploit: proven wins, and the more reliable proven route wins. */
	BOOST_CHECK_GT( BotSFJ_SelectionScore(100.0f, 0, 0, BOT_SFJ_TRIAL_PROVEN, 0.5f, 2, 500.0f),
		BotSFJ_SelectionScore(100.0f, 0, 0, BOT_SFJ_TRIAL_UNTRIED, 0.5f, 0, 500.0f) );
	BOOST_CHECK_GT( BotSFJ_SelectionScore(100.0f, 0, 0, BOT_SFJ_TRIAL_PROVEN, 0.9f, 10, 500.0f),
		BotSFJ_SelectionScore(100.0f, 0, 0, BOT_SFJ_TRIAL_PROVEN, 0.4f, 10, 500.0f) );
	BOOST_CHECK_LT( BotSFJ_SelectionScore(100.0f, 1, 1, BOT_SFJ_TRIAL_UNTRIED, 0.5f, 0, 500.0f), 100.0f );
	BOOST_CHECK_GT( BotSFJ_SelectionScore(100.0f, 1, 1, BOT_SFJ_TRIAL_PROVEN, 0.5f, 2, 500.0f), 100.0f );
	/* Failed trials rank lower in both modes (more so for carriers); no gain is never made attractive. */
	BOOST_CHECK_LT( BotSFJ_SelectionScore(100.0f, 1, 0, BOT_SFJ_TRIAL_FAILING, 0.2f, 3, 100.0f), 100.0f );
	BOOST_CHECK_LT( BotSFJ_SelectionScore(100.0f, 0, 1, BOT_SFJ_TRIAL_FAILING, 0.2f, 3, 100.0f),
		BotSFJ_SelectionScore(100.0f, 0, 0, BOT_SFJ_TRIAL_FAILING, 0.2f, 3, 100.0f) );
	BOOST_CHECK_EQUAL( BotSFJ_SelectionScore(-5.0f, 1, 0, BOT_SFJ_TRIAL_UNTRIED, 0.5f, 0, 0.0f), -5.0f );
	BOOST_CHECK_EQUAL( BotSFJ_SelectionScore(0.0f, 0, 0, BOT_SFJ_TRIAL_PROVEN, 1.0f, 9, 0.0f), 0.0f );
	/* Deaths count against the success rate; interruptions do not. */
	BOOST_CHECK_LT( BotSFJ_RouteSuccessRate(4, 0, 3, 2), BotSFJ_RouteSuccessRate(4, 0, 3, 0) );
	BOOST_CHECK_CLOSE( BotSFJ_RouteSuccessRate(10, 6, 3, 0), BotSFJ_RouteSuccessRate(4, 0, 3, 0), 0.001f );
	BOOST_CHECK_CLOSE( BotSFJ_RouteSuccessRate(0, 0, 0, 0), 0.5f, 0.001f );
}

BOOST_AUTO_TEST_CASE( goal_links_onto_the_flag_outrank_and_may_backtrack )
{
	/* A two-hop Force jump landing beside the flag is a final link; a long route is not. */
	BOOST_CHECK( BotSFJ_GoalLinkRoute(2, 120.0f, 900.0f) );
	BOOST_CHECK( !BotSFJ_GoalLinkRoute(4, 120.0f, 900.0f) );
	BOOST_CHECK( !BotSFJ_GoalLinkRoute(2, 500.0f, 900.0f) );
	/* Already at the goal: nothing to link. */
	BOOST_CHECK( !BotSFJ_GoalLinkRoute(1, 120.0f, 150.0f) );
	BOOST_CHECK( BotSFJ_GoalLinkBacktrackExempt(1, 600.0f) );
	BOOST_CHECK( !BotSFJ_GoalLinkBacktrackExempt(1, 1200.0f) );
	BOOST_CHECK( !BotSFJ_GoalLinkBacktrackExempt(0, 100.0f) );
	BOOST_CHECK_GT( BotSFJ_GoalLinkBonus(1, 1, 64.0f, 900.0f, 1.0f, 1.0f),
		BotSFJ_GoalLinkBonus(1, 0, 64.0f, 900.0f, 1.0f, 1.0f) );
	BOOST_CHECK_GT( BotSFJ_GoalLinkBonus(1, 0, 64.0f, 900.0f, 1.0f, 1.0f),
		BotSFJ_GoalLinkBonus(1, 0, 300.0f, 900.0f, 1.0f, 1.0f) );
	BOOST_CHECK_GT( BotSFJ_GoalLinkBonus(1, 0, 64.0f, 900.0f, 1.0f, 1.0f),
		BotSFJ_GoalLinkBonus(1, 0, 64.0f, 900.0f, 0.1f, 1.0f) );
	BOOST_CHECK_GT( BotSFJ_GoalLinkBonus(1, 0, 64.0f, 900.0f, 0.0f, 1.0f), 0.0f );
	BOOST_CHECK_EQUAL( BotSFJ_GoalLinkBonus(5, 1, 64.0f, 900.0f, 1.0f, 1.0f), 0.0f );
}

BOOST_AUTO_TEST_CASE( momentum_under_walking_speed_counts_as_a_failed_hop )
{
	BOOST_CHECK( BotSFJ_MomentumLost(1, 1, 480.0f, 150.0f, 450.0f, 300, 0) );
	BOOST_CHECK( !BotSFJ_MomentumLost(1, 0, 480.0f, 150.0f, 450.0f, 300, 0) );
	/* Not launched yet, knocked back, just took off, or already slow: not the hop's fault. */
	BOOST_CHECK( !BotSFJ_MomentumLost(0, 1, 480.0f, 150.0f, 450.0f, 300, 0) );
	BOOST_CHECK( !BotSFJ_MomentumLost(1, 1, 480.0f, 150.0f, 450.0f, 300, 1) );
	BOOST_CHECK( !BotSFJ_MomentumLost(1, 1, 480.0f, 150.0f, 450.0f, BOT_SFJ_MOMENTUM_GRACE_MS - 1, 0) );
	BOOST_CHECK( !BotSFJ_MomentumLost(1, 1, 200.0f, 150.0f, 450.0f, 300, 0) );
	BOOST_CHECK( !BotSFJ_MomentumLost(1, 1, 480.0f, 230.0f, 450.0f, 300, 0) );
	/* A slow human hop (a careful Force jump) is not held to the floor. */
	BOOST_CHECK( !BotSFJ_MomentumLost(1, 1, 280.0f, 150.0f, 250.0f, 300, 0) );
}

BOOST_AUTO_TEST_CASE( recent_combat_hit_does_not_invalidate_a_recorded_hop )
{
	BOOST_CHECK(BotSFJ_CombatHitInterruptedHop(1000, 1200, 1500, 2000));
	BOOST_CHECK(!BotSFJ_CombatHitInterruptedHop(1000, 900, 1100, 2000));
	BOOST_CHECK(!BotSFJ_CombatHitInterruptedHop(1000, 1200, 3301, 2000));
	BOOST_CHECK(!BotSFJ_CombatHitInterruptedHop(1000, 1500, 1400, 2000));
	BOOST_CHECK(!BotSFJ_CombatHitInterruptedHop(0, 1200, 1500, 2000));
}

BOOST_AUTO_TEST_CASE( flag_landings_reward_long_routes_but_prefer_short_final_links )
{
	const float longBonus = BotSFJ_FlagLandingBonus(8, 0, 80, 1200, 1, 1);
	BOOST_CHECK_GT(longBonus, 0);
	BOOST_CHECK_GT(BotSFJ_FlagLandingBonus(2, 1, 80, 1200, 1, 1), longBonus);
	BOOST_CHECK_GT(BotSFJ_FlagLandingBonus(8, 0, 20, 1200, 1, 1), longBonus);
	BOOST_CHECK_EQUAL(BotSFJ_FlagLandingBonus(8, 0, 600, 1200, 1, 1), 0);
	BOOST_CHECK_EQUAL(BotSFJ_FlagLandingBonus(8, 0, 80, 70, 1, 1), 0);
}

BOOST_AUTO_TEST_CASE( chain_results_weight_edges_without_vetoing_them )
{
	BOOST_CHECK_EQUAL( BotSFJ_ChainEdgeFactor(0, 0, 0), 1.0f );
	BOOST_CHECK_LT( BotSFJ_ChainEdgeFactor(0, 0, 1), 1.0f );
	BOOST_CHECK_LT( BotSFJ_ChainEdgeFactor(8, 0, 0), BotSFJ_ChainEdgeFactor(2, 0, 0) );
	BOOST_CHECK_GT( BotSFJ_ChainEdgeFactor(0, 6, 0), 1.0f );
	/* Bot failures outweigh the human prior over time. */
	BOOST_CHECK_GT( BotSFJ_ChainEdgeFactor(0, 8, 1), 1.0f );
	BOOST_CHECK_GE( BotSFJ_ChainEdgeFactor(1000, 0, 1), 0.5f );
	BOOST_CHECK_LE( BotSFJ_ChainEdgeFactor(0, 1000, 0), 1.5f );
}

BOOST_AUTO_TEST_CASE( recent_plans_stick_unless_clearly_beaten )
{
	BOOST_CHECK( BotSFJ_PlanSticks(100.0f, 110.0f, 0) );
	BOOST_CHECK( !BotSFJ_PlanSticks(100.0f, 120.0f, 0) );
	BOOST_CHECK( BotSFJ_PlanSticks(100.0f, 130.0f, 1) );
	BOOST_CHECK( !BotSFJ_PlanSticks(0.0f, 10.0f, 1) );
}

BOOST_AUTO_TEST_CASE( visible_goal_keeps_bots_moving_forward )
{
	BOOST_CHECK( BotSFJ_BacktrackAllowed(0, 1, 2000.0f) );
	BOOST_CHECK( BotSFJ_BacktrackAllowed(1, 0, 2000.0f) );
	BOOST_CHECK( BotSFJ_BacktrackAllowed(1, 1, BOT_SFJ_BACKTRACK_NEAR) );
	BOOST_CHECK( !BotSFJ_BacktrackAllowed(1, 1, BOT_SFJ_BACKTRACK_NEAR + 1.0f) );
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_CASE( rerunning_a_route_without_goal_progress_is_a_loop )
{
	const int routes[BOT_SFJ_PROGRESS_MEMORY] = { 4, 7 };
	const float distances[BOT_SFJ_PROGRESS_MEMORY] = { 2000.0f, 1500.0f };
	const int times[BOT_SFJ_PROGRESS_MEMORY] = { 10000, 14000 };

	/* Route 3 (stored as 4) started at 2000u; back at 1950u is no progress. */
	BOOST_CHECK( BotSFJ_RouteRepeatsWithoutProgress(routes, distances, times,
		BOT_SFJ_PROGRESS_MEMORY, 3, 1950.0f, 20000) );
	/* Real progress since, a route never run, or an old start: not a loop. */
	BOOST_CHECK( !BotSFJ_RouteRepeatsWithoutProgress(routes, distances, times,
		BOT_SFJ_PROGRESS_MEMORY, 3, 1700.0f, 20000) );
	BOOST_CHECK( !BotSFJ_RouteRepeatsWithoutProgress(routes, distances, times,
		BOT_SFJ_PROGRESS_MEMORY, 5, 1950.0f, 20000) );
	BOOST_CHECK( !BotSFJ_RouteRepeatsWithoutProgress(routes, distances, times,
		BOT_SFJ_PROGRESS_MEMORY, 3, 1950.0f, 10000 + BOT_SFJ_PROGRESS_WINDOW_MS + 1) );
}

BOOST_AUTO_TEST_CASE( backtracking_needs_the_whole_chain_to_pay_for_the_walk )
{
	/* Two or three hops forward after walking 300u back: keep going on foot. */
	BOOST_CHECK( !BotSFJ_BacktrackChainPaysOff(600.0f, 300.0f) );
	BOOST_CHECK( BotSFJ_BacktrackChainPaysOff(1200.0f, 300.0f) );
	BOOST_CHECK( !BotSFJ_BacktrackChainPaysOff(NAN, 0.0f) );
	/* Shuffles between neighbouring routes do not count as progress. */
	BOOST_CHECK( !BotSFJ_ChainGainEnough(60.0f, 0) );
	BOOST_CHECK( BotSFJ_ChainGainEnough(60.0f, 1) );
	BOOST_CHECK( BotSFJ_ChainGainEnough(400.0f, 0) );
}

BOOST_AUTO_TEST_CASE( landing_by_the_flag_ends_a_route_that_leads_away )
{
	/* 200u from the flag; the remaining landings are no closer. */
	BOOST_CHECK( BotSFJ_RemainingRouteLeadsAway(200.0f, 180.0f, 0) );
	/* The route's next landing is on the flag platform: keep hopping. */
	BOOST_CHECK( !BotSFJ_RemainingRouteLeadsAway(400.0f, 40.0f, 0) );
	/* Far from the flag, a route may swing away before closing in. */
	BOOST_CHECK( !BotSFJ_RemainingRouteLeadsAway(2000.0f, 2100.0f, 0) );
	/* A route begun under another goal is cut anywhere it leads away. */
	BOOST_CHECK( BotSFJ_RemainingRouteLeadsAway(2000.0f, 2100.0f, 1) );
}

BOOST_AUTO_TEST_CASE( flag_landing_priority_grows_exponentially_with_capture_evidence )
{
	const float at32 = BotSFJ_GoalLinkBonus(1, 0, 32.0f, 1200.0f, 1.0f, 1.0f);
	const float at128 = BotSFJ_GoalLinkBonus(1, 0, 128.0f, 1200.0f, 1.0f, 1.0f);
	const float at224 = BotSFJ_GoalLinkBonus(1, 0, 224.0f, 1200.0f, 1.0f, 1.0f);

	/* Closing in gains more for each step than the step before. */
	BOOST_CHECK_GT( at32 - at128, at128 - at224 );
	/* Fast captures weigh more than slow ones; any capture beats none. */
	BOOST_CHECK_GT( BotSFJ_CaptureEvidence(1, 20000.0f, 0, 0.0f),
		BotSFJ_CaptureEvidence(1, 90000.0f, 0, 0.0f) );
	BOOST_CHECK_GT( BotSFJ_CaptureEvidence(1, 90000.0f, 0, 0.0f), 1.0f );
	BOOST_CHECK_EQUAL( BotSFJ_CaptureEvidence(0, 0.0f, 0, 0.0f), 1.0f );
	BOOST_CHECK_GT( BotSFJ_CaptureEvidence(0, 0.0f, 4, 4 * 30000.0f),
		BotSFJ_CaptureEvidence(0, 0.0f, 4, 4 * 120000.0f) );
	BOOST_CHECK_LE( BotSFJ_CaptureEvidence(1, 1.0f, 100000, 100000.0f), 3.0f );
	BOOST_CHECK_GT( BotSFJ_GoalLinkBonus(1, 0, 64.0f, 1200.0f, 1.0f,
		BotSFJ_CaptureEvidence(1, 20000.0f, 0, 0.0f)), BotSFJ_GoalLinkBonus(1, 0, 64.0f, 1200.0f, 1.0f, 1.0f) );
	BOOST_CHECK_LT( BotSFJ_CaptureEdgeFactor(BotSFJ_CaptureEvidence(1, 20000.0f, 0, 0.0f)), 1.0f );
	BOOST_CHECK_EQUAL( BotSFJ_CaptureEdgeFactor(1.0f), 1.0f );
}

BOOST_AUTO_TEST_CASE( cluster_alternatives_get_a_turn_over_a_repeated_pick )
{
	BOOST_CHECK_LT( BotSFJ_RepeatPenalty(1, 2, 0), 1.0f );
	/* No alternative nearby, or carrying the flag: repeating is fine. */
	BOOST_CHECK_EQUAL( BotSFJ_RepeatPenalty(1, 0, 0), 1.0f );
	BOOST_CHECK_EQUAL( BotSFJ_RepeatPenalty(1, 2, 1), 1.0f );
	BOOST_CHECK_EQUAL( BotSFJ_RepeatPenalty(0, 2, 0), 1.0f );
	/* An untried alternative beside a route run 12 times gets a real try bonus. */
	BOOST_CHECK_GT( BotSFJ_DiversityScore(800.0f, 0, 0, 0, 12) - 800.0f, 256.0f * 0.5f );
	/* Once tried a few times, only the gentle novelty term remains. */
	BOOST_CHECK_LT( BotSFJ_DiversityScore(800.0f, 0, 0, BOT_SFJ_CLUSTER_TRY_RUNS, 12), 1000.0f );
}

BOOST_AUTO_TEST_CASE( negative_aggression_kites_and_neutral_keeps_old_logic )
{
	/* At and above the threshold nothing changes. */
	BOOST_CHECK_EQUAL( NewBotAI_DispositionKiteRange(0.0f), 0.0f );
	BOOST_CHECK_EQUAL( NewBotAI_DispositionKiteRange(-0.1f), 0.0f );
	BOOST_CHECK( !NewBotAI_DispositionShouldDisengage(0.0f, 50.0f, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_DispositionShouldHoldRange(0.5f, 300.0f, 0, 0) );
	BOOST_CHECK_EQUAL( NewBotAI_DispositionEngageChance(0.0f), 100 );

	/* -1 keeps about 600u and rarely commits; the range shrinks with the bias. */
	BOOST_CHECK_CLOSE( NewBotAI_DispositionKiteRange(-1.0f), 600.0f, 0.1 );
	BOOST_CHECK_CLOSE( NewBotAI_DispositionKiteRange(-5.0f), 600.0f, 0.1 );
	BOOST_CHECK_LT( NewBotAI_DispositionKiteRange(-0.5f), NewBotAI_DispositionKiteRange(-1.0f) );
	BOOST_CHECK_GT( NewBotAI_DispositionKiteRange(-0.5f), NewBotAI_DispositionKiteRange(-0.25f) );
	BOOST_CHECK_EQUAL( NewBotAI_DispositionEngageChance(-1.0f), 10 );
	BOOST_CHECK_GT( NewBotAI_DispositionEngageChance(-0.5f), 10 );

	BOOST_CHECK( NewBotAI_DispositionShouldDisengage(-1.0f, 400.0f, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_DispositionShouldDisengage(-1.0f, 650.0f, 0, 0, 0) );
	BOOST_CHECK( NewBotAI_DispositionShouldHoldRange(-1.0f, 650.0f, 0, 0) );
	BOOST_CHECK( !NewBotAI_DispositionShouldHoldRange(-1.0f, 900.0f, 0, 0) );
	/* Openings, corners and engagement windows still fight. */
	BOOST_CHECK( !NewBotAI_DispositionShouldDisengage(-1.0f, 100.0f, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_DispositionShouldDisengage(-1.0f, 100.0f, 0, 1, 0) );
	BOOST_CHECK( !NewBotAI_DispositionShouldDisengage(-1.0f, 100.0f, 0, 0, 1) );
	BOOST_CHECK( !NewBotAI_DispositionShouldDisengage(std::numeric_limits<float>::quiet_NaN(), 100.0f, 0, 0, 0) );

	BOOST_CHECK_EQUAL( NewBotAI_DispositionSaberTactic(NEWBOTAI_SABER_TACTIC_ATTACK, 1, 0),
		NEWBOTAI_SABER_TACTIC_RESET );
	BOOST_CHECK_EQUAL( NewBotAI_DispositionSaberTactic(NEWBOTAI_SABER_TACTIC_COUNTER, 1, 0),
		NEWBOTAI_SABER_TACTIC_COUNTER );
	BOOST_CHECK_EQUAL( NewBotAI_DispositionSaberTactic(NEWBOTAI_SABER_TACTIC_ADVANCE, 0, 1),
		NEWBOTAI_SABER_TACTIC_REPOSITION );
	BOOST_CHECK_EQUAL( NewBotAI_DispositionSaberTactic(NEWBOTAI_SABER_TACTIC_ATTACK, 0, 0),
		NEWBOTAI_SABER_TACTIC_ATTACK );
}

BOOST_AUTO_TEST_CASE( negative_percent_biases_reduce_below_the_old_floor )
{
	/* 0 keeps the historical weight; negative values now go lower. */
	BOOST_CHECK_LT( NewBotAI_DiscretionaryWeight(100, 0, -100.0f, 0.0f, 0),
		NewBotAI_DiscretionaryWeight(100, 0, 0.0f, 0.0f, 0) );
	BOOST_CHECK_EQUAL( NewBotAI_DiscretionaryWeight(100, 0, 0.0f, 0.0f, 0), 75 );
	BOOST_CHECK_EQUAL( NewBotAI_PreferenceBonus(40, 0, -100.0f, 0.0f, 0), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_PreferenceBonus(40, 0, 0.0f, 0.0f, 0), 20 );
	BOOST_CHECK_EQUAL( NewBotAI_PreferenceBonus(40, 0, -500.0f, 0.0f, 0), 0 );
}

BOOST_AUTO_TEST_CASE( flipkick_recoil_prepares_a_landing_escape_not_a_getup_escape )
{
	BOOST_CHECK( BotSFJ_PostKickRecoilObserved( 100, 1, 0, 250.0f ) );
	BOOST_CHECK( !BotSFJ_PostKickRecoilObserved( 100, 0, 0, 250.0f ) );
	BOOST_CHECK( !BotSFJ_PostKickRecoilObserved( 100, 1, 1, 250.0f ) );
	BOOST_CHECK( !BotSFJ_PostKickRecoilObserved( 100, 1, 0, -250.0f ) );
	BOOST_CHECK( !BotSFJ_PostKickRecoilObserved( 401, 1, 0, 250.0f ) );
	BOOST_CHECK( !BotSFJ_PostKickRecoilObserved( -1, 1, 0, 250.0f ) );

	BOOST_CHECK( BotSFJ_PostKickRecoilEscape( 800, 0, 1, 0, 0 ) );
	BOOST_CHECK( BotSFJ_PostKickRecoilEscape( 850, 50, 1, 0, 0 ) );
	BOOST_CHECK( BotSFJ_PostKickRecoilEscape( 1100, 300, 1, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_PostKickRecoilEscape( 1101, 301, 1, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_PostKickRecoilEscape( 2500, 50, 1, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_PostKickRecoilEscape( 850, -1, 1, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_PostKickRecoilEscape( 850, 50, 0, 0, 0 ) );
	BOOST_CHECK( !BotSFJ_PostKickRecoilEscape( 850, 50, 1, 1, 0 ) );
	BOOST_CHECK( !BotSFJ_PostKickRecoilEscape( 850, 50, 1, 0, 1 ) );
}

BOOST_AUTO_TEST_CASE( duel_pursuit_starts_sooner_with_aggression_and_advantage )
{
	/* Positive aggression also encourages pursuit without an advantage. */
	BOOST_CHECK_CLOSE( BotSFJ_PursuitStartDistance( 320.0f, 0.0f, 1 ), 320.0f, 0.01f );
	BOOST_CHECK_CLOSE( BotSFJ_PursuitStartDistance( 320.0f, 0.5f, 1 ), 240.0f, 0.01f );
	BOOST_CHECK_CLOSE( BotSFJ_PursuitStartDistance( 320.0f, 1.0f, 1 ), 160.0f, 0.01f );
	BOOST_CHECK_CLOSE( BotSFJ_PursuitStartDistance( 320.0f, 1.0f, 0 ), 160.0f, 0.01f );
	BOOST_CHECK_CLOSE( BotSFJ_PursuitStartDistance( 320.0f, -1.0f, 0 ), 480.0f, 0.01f );
	BOOST_CHECK_CLOSE( BotSFJ_PursuitStartDistance( 120.0f, 1.0f, 1 ), 120.0f, 0.01f );
	BOOST_CHECK_EQUAL( BotSFJ_PursuitStartDistance( 0.0f, 1.0f, 1 ), 0.0f );
	BOOST_CHECK_CLOSE( BotSFJ_EscapingPursuitStartDistance( 320.0f, 0.0f, 1 ), 128.0f, 0.01f );
	BOOST_CHECK_CLOSE( BotSFJ_EscapingPursuitStartDistance( 320.0f, 0.5f, 1 ), 128.0f, 0.01f );
	BOOST_CHECK_CLOSE( BotSFJ_EscapingPursuitStartDistance( 320.0f, 0.5f, 0 ), 128.0f, 0.01f );
	BOOST_CHECK_CLOSE( BotSFJ_EscapingPursuitStartDistance( 320.0f, -1.0f, 1 ), 480.0f, 0.01f );

	/* Recognize a run without requiring both aggression and an advantage. */
	BOOST_CHECK_EQUAL( BotSFJ_EscapingOpponentSpeed( 0.5f, 1 ), 250.0f );
	BOOST_CHECK_EQUAL( BotSFJ_EscapingOpponentSpeed( 0.5f, 0 ), 250.0f );
	BOOST_CHECK_EQUAL( BotSFJ_EscapingOpponentSpeed( 0.0f, 1 ), 250.0f );
	BOOST_CHECK_EQUAL( BotSFJ_EscapingOpponentSpeed( 0.0f, 0 ), 300.0f );
	BOOST_CHECK( BotSFJ_OpponentEscapingEx( 300.0f, 240.0f, 300.0f, 200.0f, 250.0f ) );
	BOOST_CHECK( !BotSFJ_OpponentEscaping( 300.0f, 240.0f, 300.0f, 200.0f ) );
}

BOOST_AUTO_TEST_CASE( airborne_navigation_can_fight_without_releasing_route_movement )
{
	BOOST_CHECK( BotSFJ_RememberRouteEnemy(1, 1, 400, 0) );
	BOOST_CHECK( !BotSFJ_RememberRouteEnemy(1, 1, 513, 0) );
	BOOST_CHECK( !BotSFJ_RememberRouteEnemy(0, 1, 400, 0) );
	BOOST_CHECK( !BotSFJ_RememberRouteEnemy(1, 0, 400, 0) );
	BOOST_CHECK( BotSFJ_AirborneCombatAllowed(1, 0, 1, BOT_SFJ_INTENT_NAVIGATION, 0) );
	BOOST_CHECK( !BotSFJ_AirborneCombatAllowed(0, 0, 1, BOT_SFJ_INTENT_NAVIGATION, 0) );
	BOOST_CHECK( !BotSFJ_AirborneCombatAllowed(1, 1, 1, BOT_SFJ_INTENT_NAVIGATION, 0) );
	BOOST_CHECK( !BotSFJ_AirborneCombatAllowed(1, 0, 0, BOT_SFJ_INTENT_NAVIGATION, 0) );
	BOOST_CHECK( !BotSFJ_AirborneCombatAllowed(1, 0, 1, BOT_SFJ_INTENT_NAVIGATION, 1) );
	BOOST_CHECK( !BotSFJ_AirborneCombatAllowed(1, 0, 1, BOT_SFJ_INTENT_RETREAT, 0) );
	BOOST_CHECK( !BotSFJ_AirborneCombatAllowed(1, 0, 1, BOT_SFJ_INTENT_PURSUIT, 0) );
}

BOOST_AUTO_TEST_CASE( corner_cover_only_hides_against_a_capable_drainer_when_low )
{
	BOOST_CHECK( NewBotAI_CornerShouldHide(35, 100, 1, 1) );
	BOOST_CHECK( !NewBotAI_CornerShouldHide(36, 100, 1, 1) );
	BOOST_CHECK( !NewBotAI_CornerShouldHide(35, 100, 0, 1) );
	BOOST_CHECK( !NewBotAI_CornerShouldHide(35, 100, 1, 0) );
	BOOST_CHECK( !NewBotAI_CornerShouldHide(0, 100, 1, 1) );
}

BOOST_AUTO_TEST_CASE( recovery_drain_closes_only_when_a_source_is_available )
{
	BOOST_CHECK_EQUAL( NewBotAI_RecoveryDrainMovement(1, 1, 500.0f, 500.0f), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_RecoveryDrainMovement(1, 1, 350.0f, 500.0f), 2 );
	BOOST_CHECK_EQUAL( NewBotAI_RecoveryDrainMovement(1, 1, 100.0f, 500.0f), -1 );
	BOOST_CHECK_EQUAL( NewBotAI_RecoveryDrainMovement(1, 0, 500.0f, 500.0f), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_RecoveryDrainMovement(0, 1, 500.0f, 500.0f), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_RecoveryDrainMovement(1, 1, -1.0f, 500.0f), 0 );
}

BOOST_AUTO_TEST_CASE( route_awareness_respects_nearby_and_target_limits )
{
	BOOST_CHECK( NewBotAI_RouteAwareEnemy(512.0f, 0.0f) );
	BOOST_CHECK( NewBotAI_RouteAwareEnemy(200.0f, 200.0f) );
	BOOST_CHECK( !NewBotAI_RouteAwareEnemy(512.1f, 4096.0f) );
	BOOST_CHECK( !NewBotAI_RouteAwareEnemy(201.0f, 200.0f) );
	BOOST_CHECK( !NewBotAI_RouteAwareEnemy(-1.0f, 0.0f) );
}

BOOST_AUTO_TEST_CASE( recovery_flee_yields_only_when_ready_and_safe )
{
	BOOST_CHECK( NewBotAI_RecoveryFleeMayYield(1, 0, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_RecoveryFleeMayYield(0, 0, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_RecoveryFleeMayYield(1, 1, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_RecoveryFleeMayYield(1, 0, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_RecoveryFleeMayYield(1, 0, 0, 1, 0) );
	BOOST_CHECK( !NewBotAI_RecoveryFleeMayYield(1, 0, 0, 0, 1) );
}

BOOST_AUTO_TEST_CASE( corner_peek_transitions_are_bounded )
{
	BOOST_CHECK_EQUAL( NewBotAI_CornerCoverPhase(0, 0, 0, NEWBOTAI_CORNER_APPROACH), NEWBOTAI_CORNER_TAKE_COVER );
	BOOST_CHECK_EQUAL( NewBotAI_CornerCoverPhase(0, 0, 1, NEWBOTAI_CORNER_APPROACH), NEWBOTAI_CORNER_APPROACH );
	BOOST_CHECK_EQUAL( NewBotAI_CornerCoverPhase(0, 0, 1, NEWBOTAI_CORNER_HIDE), NEWBOTAI_CORNER_HIDE );
	BOOST_CHECK_EQUAL( NewBotAI_CornerCoverPhase(1, 0, 1, NEWBOTAI_CORNER_HIDE), NEWBOTAI_CORNER_NONE );
	BOOST_CHECK_EQUAL( NewBotAI_CornerCoverPhase(0, 1, 0, NEWBOTAI_CORNER_APPROACH), NEWBOTAI_CORNER_NONE );
	BOOST_CHECK_EQUAL( NewBotAI_CornerNextPhase(NEWBOTAI_CORNER_APPROACH, 0, 0), NEWBOTAI_CORNER_APPROACH );
	BOOST_CHECK_EQUAL( NewBotAI_CornerNextPhase(NEWBOTAI_CORNER_APPROACH, 1, 0), NEWBOTAI_CORNER_DRAIN );
	BOOST_CHECK_EQUAL( NewBotAI_CornerNextPhase(NEWBOTAI_CORNER_APPROACH, 0, 1), NEWBOTAI_CORNER_RETURN );
	BOOST_CHECK_EQUAL( NewBotAI_CornerNextPhase(NEWBOTAI_CORNER_DRAIN, 1, 1), NEWBOTAI_CORNER_RETURN );
	BOOST_CHECK_EQUAL( NewBotAI_CornerNextPhase(NEWBOTAI_CORNER_RETURN, 0, 1), NEWBOTAI_CORNER_NONE );
	BOOST_CHECK_EQUAL( NewBotAI_CornerNextPhase(NEWBOTAI_CORNER_HIDE, 1, 0), NEWBOTAI_CORNER_NONE );
}

BOOST_AUTO_TEST_CASE( corner_offense_chance_requires_positive_aggression )
{
	BOOST_CHECK_EQUAL( NewBotAI_CornerOffenseChance(-1.0f), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_CornerOffenseChance(0.0f), 0 );
	BOOST_CHECK_GT( NewBotAI_CornerOffenseChance(0.5f), 0 );
	BOOST_CHECK_GT( NewBotAI_CornerOffenseChance(1.0f), NewBotAI_CornerOffenseChance(0.5f) );
	BOOST_CHECK_EQUAL( NewBotAI_CornerOffenseChance(2.0f), NewBotAI_CornerOffenseChance(1.0f) );
	BOOST_CHECK_EQUAL( NewBotAI_CornerOffenseChoice(1, 1, 0), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_CornerOffenseChoice(1, 1, 50), 2 );
	BOOST_CHECK_EQUAL( NewBotAI_CornerOffenseChoice(1, 0, 99), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_CornerOffenseChoice(0, 1, 0), 2 );
	BOOST_CHECK_EQUAL( NewBotAI_CornerOffenseChoice(0, 0, 0), 0 );
}

BOOST_AUTO_TEST_CASE( long_range_corner_lightning_reassesses_on_closing )
{
	BOOST_CHECK( NewBotAI_CornerLightningHold(1, 800.0f, 2048.0f, 1, 1, 0) );
	BOOST_CHECK( NewBotAI_CornerLightningHold(1, 2048.0f, 2048.0f, 0, 26, 0) );
	BOOST_CHECK( !NewBotAI_CornerLightningHold(1, 799.9f, 2048.0f, 1, 100, 0) );
	BOOST_CHECK( !NewBotAI_CornerLightningHold(1, 2048.1f, 2048.0f, 1, 100, 0) );
	BOOST_CHECK( !NewBotAI_CornerLightningHold(0, 1000.0f, 2048.0f, 1, 100, 0) );
	BOOST_CHECK( !NewBotAI_CornerLightningHold(1, 1000.0f, 2048.0f, 1, 100, 1) );
	BOOST_CHECK( !NewBotAI_CornerLightningHold(1, 1000.0f, 2048.0f, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_CornerLightningHold(1, 1000.0f, 2048.0f, 0, 25, 0) );
}

BOOST_AUTO_TEST_CASE( high_skill_counter_has_no_extra_post_hit_delay )
{
	BOOST_CHECK_EQUAL( NewBotAI_SaberCounterDelay(0, 10), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberCounterDelay(40, 10), 40 );
	BOOST_CHECK_EQUAL( NewBotAI_SaberCounterDelay(0, 1), 300 );
	BOOST_CHECK_GT( NewBotAI_SaberCounterDelay(0, 9), 0 );
	BOOST_CHECK( NewBotAI_SaberBufferReady(10, 25, 25, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_SaberBufferReady(9, 25, 25, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_SaberBufferReady(10, 26, 25, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_SaberBufferReady(10, 25, 25, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_SaberBufferReady(10, 25, 25, 1, 1, 0) );
	BOOST_CHECK( !NewBotAI_SaberBufferReady(10, 25, 25, 1, 0, 1) );
}

BOOST_AUTO_TEST_CASE( pursuit_kick_presses_only_during_safe_released_ascent )
{
	BOOST_CHECK( BotSFJ_PursuitKickPress(1, 1, 0, 1, 0, 0, 250.0f, 0) );
	BOOST_CHECK( !BotSFJ_PursuitKickPress(1, 1, 0, 1, 0, 0, 250.0f, 1) );
	BOOST_CHECK( !BotSFJ_PursuitKickPress(1, 1, 1, 1, 0, 0, 250.0f, 0) );
	BOOST_CHECK( !BotSFJ_PursuitKickPress(1, 1, 0, 1, 1, 0, 250.0f, 0) );
	BOOST_CHECK( !BotSFJ_PursuitKickPress(1, 1, 0, 1, 0, 1, 250.0f, 0) );
	BOOST_CHECK( !BotSFJ_PursuitKickPress(1, 1, 0, 1, 0, 0, 200.0f, 0) );
	BOOST_CHECK( !BotSFJ_PursuitKickPress(0, 1, 0, 1, 0, 0, 250.0f, 0) );
}

BOOST_AUTO_TEST_CASE( drain_cone_prioritizes_enemies_and_urgent_recovery )
{
	BOOST_CHECK_GT( NewBotAI_DrainConeScore(1, 0, 0, 0), NewBotAI_DrainConeScore(1, 1, 0, 0) );
	BOOST_CHECK_GT( NewBotAI_DrainConeScore(2, 0, 0, 0), NewBotAI_DrainConeScore(1, 0, 0, 0) );
	BOOST_CHECK_GT( NewBotAI_DrainConeScore(1, 1, 1, 0), NewBotAI_DrainConeScore(1, 0, 1, 0) );
	BOOST_CHECK_LT( NewBotAI_DrainConeScore(0, 1, 0, 0), 0 );
	BOOST_CHECK_GT( NewBotAI_DrainConeScore(0, 1, 1, 1), 0 );
}

BOOST_AUTO_TEST_CASE( lost_sight_chase_is_weighted_by_aggression_and_advantage )
{
	BOOST_CHECK( NewBotAI_ImmediateLostSightChase(0.1f, 1, 1, 0, 500) );
	BOOST_CHECK( NewBotAI_ImmediateLostSightChase(0.1f, 1, 0, 1, 0) );
	BOOST_CHECK( !NewBotAI_ImmediateLostSightChase(0.0f, 1, 1, 1, 0) );
	BOOST_CHECK( !NewBotAI_ImmediateLostSightChase(0.1f, 0, 1, 1, 0) );
	BOOST_CHECK( !NewBotAI_ImmediateLostSightChase(0.1f, 1, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_ImmediateLostSightChase(0.1f, 1, 1, 0, 501) );
	BOOST_CHECK_EQUAL( NewBotAI_LostSightChoice(0.0f, 0, 1, 39), NEWBOTAI_LOST_SIGHT_CHASE );
	BOOST_CHECK_EQUAL( NewBotAI_LostSightChoice(0.0f, 0, 1, 40), NEWBOTAI_LOST_SIGHT_WAIT );
	BOOST_CHECK_EQUAL( NewBotAI_LostSightChoice(0.0f, 0, 1, 99), NEWBOTAI_LOST_SIGHT_ROAM );
	BOOST_CHECK_EQUAL( NewBotAI_LostSightChoice(0.0f, 0, 0, 40), NEWBOTAI_LOST_SIGHT_ROAM );
	BOOST_CHECK_EQUAL( NewBotAI_LostSightChoice(1.0f, 1, 1, 79), NEWBOTAI_LOST_SIGHT_CHASE );
	BOOST_CHECK_EQUAL( NewBotAI_LostSightChoice(-1.0f, 0, 1, 20), NEWBOTAI_LOST_SIGHT_WAIT );
}

BOOST_AUTO_TEST_CASE( lightning_response_requires_damage_and_a_viable_charge )
{
	BOOST_CHECK( NewBotAI_LightningDamageCharge(0.1f, 51, 899.0f, 1) );
	BOOST_CHECK( !NewBotAI_LightningDamageCharge(0.1f, 51, 900.0f, 1) );
	BOOST_CHECK( !NewBotAI_LightningDamageCharge(0.1f, 50, 899.0f, 1) );
	BOOST_CHECK( !NewBotAI_LightningDamageCharge(0.0f, 51, 899.0f, 1) );
	BOOST_CHECK( !NewBotAI_LightningDamageCharge(0.1f, 51, 899.0f, 0) );
	BOOST_CHECK( NewBotAI_AvoidLightningTrade(1, 1, 80, 100, 50, 50) );
	BOOST_CHECK( NewBotAI_AvoidLightningTrade(1, 1, 100, 100, 49, 50) );
	BOOST_CHECK( !NewBotAI_AvoidLightningTrade(0, 1, 80, 100, 50, 50) );
	BOOST_CHECK( !NewBotAI_AvoidLightningTrade(1, 0, 80, 100, 50, 50) );
	BOOST_CHECK( !NewBotAI_AvoidLightningTrade(1, 1, 100, 100, 50, 50) );
}

BOOST_AUTO_TEST_CASE( anti_drain_throw_hold_requires_safe_advance )
{
	BOOST_CHECK( NewBotAI_SaberThrowAdvanceToLastSeen(33.0f) );
	BOOST_CHECK( NewBotAI_SaberThrowAdvanceToLastSeen(500.0f) );
	BOOST_CHECK( !NewBotAI_SaberThrowAdvanceToLastSeen(32.0f) );
	BOOST_CHECK( NewBotAI_ThrowAntiDrainAdvanceHold(3, 3000, 0, 1, 1, 300.0f, 100.0f) );
	BOOST_CHECK( !NewBotAI_ThrowAntiDrainAdvanceHold(3, 3000, 1, 1, 1, 300.0f, 100.0f) );
	BOOST_CHECK( !NewBotAI_ThrowAntiDrainAdvanceHold(3, 3000, 0, 0, 1, 300.0f, 100.0f) );
	BOOST_CHECK( !NewBotAI_ThrowAntiDrainAdvanceHold(3, 3000, 0, 1, 1, 300.0f, 40.0f) );
	BOOST_CHECK( !NewBotAI_ThrowAntiDrainAdvanceHold(3, 5200, 0, 1, 1, 300.0f, 100.0f) );
}

BOOST_AUTO_TEST_CASE( lightning_drain_transition_keeps_approach_while_releasing_lightning )
{
	BOOST_CHECK_EQUAL( NewBotAI_LightningDrainMovement(0, 1, 1, 0, 800.0f, 512.0f), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_LightningDrainMovement(0, 1, 0, 1, 800.0f, 512.0f), 1 );
	BOOST_CHECK_EQUAL( NewBotAI_LightningDrainMovement(0, 1, 0, 0, 800.0f, 512.0f), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_LightningDrainMovement(0, 0, 1, 0, 800.0f, 512.0f), 0 );
	BOOST_CHECK_EQUAL( NewBotAI_LightningDrainMovement(0, 1, 1, 0, 300.0f, 512.0f), 2 );
	BOOST_CHECK_EQUAL( NewBotAI_LightningDrainMovement(1, 0, 0, 1, 800.0f, 512.0f), 1 );
}

BOOST_AUTO_TEST_CASE( saber_throw_guard_break_leads_contact_by_at_least_100ms )
{
	const float position[3] = {200.0f, 0.0f, 0.0f};
	const float approaching[3] = {-1000.0f, 0.0f, 0.0f};
	const float fast[3] = {-2000.0f, 0.0f, 0.0f};
	const float separating[3] = {1000.0f, 0.0f, 0.0f};
	const float still[3] = {0.0f, 0.0f, 0.0f};
	const float missing[3] = {200.0f, 60.0f, 0.0f};
	const float grazing[3] = {200.0f, 40.0f, 0.0f};
	const float inside[3] = {40.0f, 0.0f, 0.0f};
	const float movingTarget[3] = {-800.0f, 0.0f, 0.0f};
	const float contact = NewBotAI_SaberThrowContactMs(position, approaching);

	BOOST_CHECK_CLOSE( contact, 150.0f, 0.01f );
	BOOST_CHECK( NewBotAI_SaberThrowBreakDue( contact, 49, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowBreakDue( 150.0f, 50, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakDue( 149.9f, 50, 1 ) );
	BOOST_CHECK( NewBotAI_SaberThrowBreakDue( 100.0f, 0, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakDue( 99.9f, 0, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakDue( contact, 51, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakDue( contact, -1, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakDue( 500.0f, 50, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakDue( contact, 50, 0 ) );
	BOOST_CHECK( NewBotAI_SaberThrowBreakRange( 900.0f, 3 ) );
	BOOST_CHECK( NewBotAI_SaberThrowBreakRange( 1023.0f, 2 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakRange( 1024.0f, 3 ) );
	BOOST_CHECK( NewBotAI_SaberThrowBreakRange( 511.0f, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakRange( 512.0f, 1 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakRange( 900.0f, 0 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakRange( 900.0f, 4 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakRange( 95.0f, 3 ) );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakRange( NAN, 3 ) );

	BOOST_CHECK_CLOSE( NewBotAI_SaberThrowContactMs(position, fast), 75.0f, 0.01f );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakDue(
		NewBotAI_SaberThrowContactMs(position, fast), 0, 1 ) );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowContactMs(position, separating), -1.0f );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowContactMs(position, still), -1.0f );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowContactMs(missing, approaching), -1.0f );
	BOOST_CHECK_CLOSE( NewBotAI_SaberThrowContactMs(grazing, approaching), 170.0f, 0.01f );
	BOOST_CHECK_EQUAL( NewBotAI_SaberThrowContactMs(inside, approaching), 0.0f );
	BOOST_CHECK( !NewBotAI_SaberThrowBreakDue(
		NewBotAI_SaberThrowContactMs(missing, approaching), 50, 1 ) );
	BOOST_CHECK_CLOSE( NewBotAI_SaberThrowContactMs(position, movingTarget), 187.5f, 0.01f );
}

BOOST_AUTO_TEST_CASE( saber_throw_guard_break_protects_contact_follow_through )
{
	/* A late guard break needs its own hold, beyond the ordinary soft-recall budget. */
	BOOST_CHECK( !NewBotAI_SaberThrowContextHoldCommitted(3, NEWBOTAI_THROW_CUT_THROUGH,
		3250, 1, 0, 0, 1, 200.0f, 25, 0, 0, 0, 0) );
	BOOST_CHECK( NewBotAI_SaberThrowFollowThroughHold(3, 3250, 450, 0) );
	BOOST_CHECK( NewBotAI_SaberThrowFollowThroughHold(3, 3650, 50, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFollowThroughHold(3, 3700, 0, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFollowThroughHold(3, 3701, -1, 0) );
	/* Hard recalls still win, and a combo is not started without time to finish. */
	BOOST_CHECK( !NewBotAI_SaberThrowFollowThroughHold(3, 3250, 450, 1) );
	BOOST_CHECK( !NewBotAI_SaberThrowFollowThroughHold(3, 5000, 450, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFollowThroughHold(3, 3250, 901, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFollowThroughHold(3, -1, 450, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFollowThroughHold(0, 100, 450, 0) );
	BOOST_CHECK( NewBotAI_SaberThrowFollowThroughHold(1, 200, 450, 0) );
	BOOST_CHECK( !NewBotAI_SaberThrowFollowThroughHold(1, 400, 450, 0) );
}

BOOST_AUTO_TEST_CASE( flag_post_arrival_holds_through_small_overshoot )
{
	BOOST_CHECK( !BotSFJ_FlagPostSettled( 0, 60.0f, 0.0f ) );
	BOOST_CHECK( BotSFJ_FlagPostSettled( 0, 40.0f, 0.0f ) );
	/* Once settled, drifting to 60u or 96u does not restart the walk. */
	BOOST_CHECK( BotSFJ_FlagPostSettled( 1, 60.0f, 0.0f ) );
	BOOST_CHECK( BotSFJ_FlagPostSettled( 1, 96.0f, 0.0f ) );
	BOOST_CHECK( !BotSFJ_FlagPostSettled( 1, 97.0f, 0.0f ) );
	BOOST_CHECK( !BotSFJ_FlagPostSettled( 1, 10.0f, 64.0f ) );
}

BOOST_AUTO_TEST_CASE( flag_posts_only_hold_defense_wait_and_nearby_escorts )
{
	BOOST_CHECK( BotSFJ_FlagPostArrived(BOT_SFJ_GOAL_FLAG_DEFEND, 0, 40.0f, 0.0f) );
	BOOST_CHECK( BotSFJ_FlagPostArrived(BOT_SFJ_GOAL_FLAG_WAIT, 1, 96.0f, 0.0f) );
	for (int goal : {BOT_SFJ_GOAL_FLAG_ATTACK, BOT_SFJ_GOAL_FLAG_RECOVER,
		BOT_SFJ_GOAL_FLAG_SCORE, BOT_SFJ_GOAL_ENEMY, BOT_SFJ_GOAL_NONE})
		BOOST_CHECK( !BotSFJ_FlagPostArrived(goal, 1, 0.0f, 0.0f) );
	BOOST_CHECK( BotSFJ_FlagPostArrived(BOT_SFJ_GOAL_ESCORT, 0, 128.0f, 0.0f) );
	BOOST_CHECK( !BotSFJ_FlagPostArrived(BOT_SFJ_GOAL_ESCORT, 0, 129.0f, 0.0f) );
	BOOST_CHECK( BotSFJ_FlagPostArrived(BOT_SFJ_GOAL_ESCORT, 1, 192.0f, 0.0f) );
	BOOST_CHECK( !BotSFJ_FlagPostArrived(BOT_SFJ_GOAL_ESCORT, 1, 193.0f, 0.0f) );
	BOOST_CHECK( !BotSFJ_FlagPostArrived(BOT_SFJ_GOAL_ESCORT, 1, 64.0f, 64.0f) );
	BOOST_CHECK( !BotSFJ_FlagPostArrived(BOT_SFJ_GOAL_ESCORT, 1, NAN, 0.0f) );
}

BOOST_AUTO_TEST_CASE( solo_flag_defenders_attack_without_overriding_recovery_or_escort )
{
	BOOST_CHECK_EQUAL( BotSFJ_FlagTeamGoal(BOT_SFJ_GOAL_FLAG_DEFEND, 0), BOT_SFJ_GOAL_FLAG_ATTACK );
	BOOST_CHECK_EQUAL( BotSFJ_FlagTeamGoal(BOT_SFJ_GOAL_FLAG_DEFEND, 1), BOT_SFJ_GOAL_FLAG_DEFEND );
	for (int goal : {BOT_SFJ_GOAL_FLAG_RECOVER, BOT_SFJ_GOAL_ESCORT,
		BOT_SFJ_GOAL_FLAG_SCORE, BOT_SFJ_GOAL_FLAG_WAIT, BOT_SFJ_GOAL_NONE})
		BOOST_CHECK_EQUAL( BotSFJ_FlagTeamGoal(goal, 0), goal );
}

BOOST_AUTO_TEST_CASE( light_burst_economy_tiers_and_absorb_reset )
{
	BOOST_CHECK_EQUAL( NewBotAI_LightBurstAggression(0, 95), 0.0f );
	BOOST_CHECK_EQUAL( NewBotAI_LightBurstAggression(1, 39), 0.0f );
	BOOST_CHECK_EQUAL( NewBotAI_LightBurstAggression(1, 40), 0.15f );
	BOOST_CHECK_EQUAL( NewBotAI_LightBurstAggression(1, 60), 0.3f );
	BOOST_CHECK_EQUAL( NewBotAI_LightBurstAggression(1, 80), 0.45f );
	BOOST_CHECK_EQUAL( NewBotAI_LightBurstAggression(1, 90), 0.6f );
	BOOST_CHECK( NewBotAI_LightBurstSpent(24, 50, 50) );
	BOOST_CHECK( NewBotAI_LightBurstSpent(35, -1, 10) );
	BOOST_CHECK( NewBotAI_LightBurstSpent(35, 10, 10) );
	BOOST_CHECK( !NewBotAI_LightBurstSpent(40, -10, -10) );
	BOOST_CHECK( NewBotAI_LightBurstCommitted(15, 3, 0, 0) );
	BOOST_CHECK( NewBotAI_LightBurstCommitted(20, 0, 1, 0) );
	BOOST_CHECK( NewBotAI_LightBurstCommitted(10, 0, 0, 1) );
	BOOST_CHECK( !NewBotAI_LightBurstCommitted(9, 3, 0, 0) );
	BOOST_CHECK( !NewBotAI_LightBurstCommitted(35, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_LightHealthRetreat(1, 70, 100, 0) );
	BOOST_CHECK( NewBotAI_LightHealthRetreat(1, 70, 100, 1) );
	BOOST_CHECK( NewBotAI_LightHealthRetreat(1, 40, 100, 0) );
	BOOST_CHECK( NewBotAI_AbsorbResetWanted(1, 2000, 30) );
	BOOST_CHECK( !NewBotAI_AbsorbResetWanted(1, 2000, 19) );
	BOOST_CHECK( !NewBotAI_AbsorbResetWanted(1, 9000, 60) );
	BOOST_CHECK_EQUAL( NewBotAI_LightRecoveryReserve(1), 40 );
	BOOST_CHECK( !NewBotAI_AbsorbResetReenterReady(50, 10) );
	BOOST_CHECK( NewBotAI_AbsorbResetReenterReady(90, 10) );
	BOOST_CHECK( NewBotAI_RetreatPushSpam(1, 1, 1000, 300, 30, 1) );
	BOOST_CHECK( !NewBotAI_RetreatPushSpam(1, 1, 1000, 500, 30, 1) );
}

BOOST_AUTO_TEST_CASE( finish_pressure_requires_a_reachable_legal_hit_and_keeps_defense )
{
	BOOST_CHECK( NewBotAI_FinishingPressure(20, 100, 250.0f, 1, 20, 1, 30, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_FinishingPressure(21, 100, 250.0f, 1, 20, 1, 30, 0, 0, 0) );
	BOOST_CHECK( NewBotAI_FinishingPressure(20, 10, 400.0f, 1, 20, 0, 30, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_FinishingPressure(20, 11, 400.0f, 1, 20, 0, 30, 1, 0, 0) );
	BOOST_CHECK( NewBotAI_FinishingPressure(20, 0, 100.0f, 1, 0, 0, 0, 0, 1, 0) );
	BOOST_CHECK( !NewBotAI_FinishingPressure(20, 0, 121.0f, 1, 0, 0, 0, 0, 1, 0) );
	BOOST_CHECK( !NewBotAI_FinishingPressure(10, 0, 100.0f, 1, 20, 0, 30, 0, 0, 0) );
	BOOST_CHECK( !NewBotAI_FinishingPressure(10, 0, 100.0f, 1, 20, 1, 30, 1, 1, 1) );
	BOOST_CHECK( !NewBotAI_FinishingPressure(10, 0, 100.0f, 0, 20, 1, 30, 1, 1, 0) );
	BOOST_CHECK( !NewBotAI_FinishingPressure(10, 0, NAN, 1, 20, 1, 30, 1, 1, 0) );
	BOOST_CHECK( !NewBotAI_FinishingPressure(10, 0, 641.0f, 1, 20, 1, 30, 1, 1, 0) );
}

BOOST_AUTO_TEST_CASE( light_ppk_baits_in_the_air_and_with_absorb_without_antidrain_bias )
{
	const int ordinary = NewBotAI_PPKChance(0, 0, 0);
	const int ground = NewBotAI_LightPPKChance(ordinary, 1, 0, 0, 0);
	BOOST_CHECK_GT( ground, ordinary );
	BOOST_CHECK_GT( NewBotAI_LightPPKChance(ordinary, 1, 1, 0, 0), ground );
	BOOST_CHECK_GT( NewBotAI_LightPPKChance(ordinary, 1, 0, 1, 0), ground );
	BOOST_CHECK_GT( NewBotAI_LightPPKChance(ordinary, 1, 1, 1, 0),
		NewBotAI_LightPPKChance(ordinary, 1, 1, 0, 0) );
	BOOST_CHECK_EQUAL( NewBotAI_LightPPKChance(ordinary, 0, 1, 1, 100), ordinary );
	BOOST_CHECK( NewBotAI_PPKAirborneAllowed(1, 1, 300.0f, 1200.0f) );
	BOOST_CHECK( !NewBotAI_PPKAirborneAllowed(0, 1, 300.0f, 1200.0f) );
	BOOST_CHECK( NewBotAI_PPKAirborneAllowed(0, 1, -100.0f, 400.0f) );
	BOOST_CHECK( !NewBotAI_PPKAirborneAllowed(0, 1, -100.0f, -1.0f) );
}

BOOST_AUTO_TEST_CASE( light_burst_reentry_banks_force_and_healing_before_absorb )
{
	BOOST_CHECK( !NewBotAI_LightBurstRecoveryReady(50, 100, 10, 100, 100, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_LightBurstRecoveryReady(89, 100, 10, 100, 100, 1, 0, 0) );
	BOOST_CHECK( NewBotAI_LightBurstRecoveryReady(90, 100, 10, 90, 100, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_LightBurstRecoveryReady(90, 100, 10, 89, 100, 1, 0, 0) );
	BOOST_CHECK( NewBotAI_LightBurstRecoveryReady(90, 100, 10, 20, 100, 0, 0, 0) );
	BOOST_CHECK( NewBotAI_LightBurstRecoveryReady(80, 100, 10, 90, 100, 1, 1, 1) );
	BOOST_CHECK( !NewBotAI_LightBurstRecoveryReady(79, 100, 10, 90, 100, 1, 1, 1) );
	BOOST_CHECK( !NewBotAI_LightBurstRecoveryReady(80, 100, 10, 90, 100, 1, 1, 0) );
	BOOST_CHECK( NewBotAI_LightBurstRecoveryReady(180, 200, 10, 180, 200, 1, 0, 0) );
	BOOST_CHECK( !NewBotAI_LightBurstRecoveryReady(100, 100, -1, 100, 100, 1, 0, 0) );
}

BOOST_AUTO_TEST_CASE( retreat_sight_grace_and_awareness )
{
	BOOST_CHECK( NewBotAI_RetreatSightGrace(1, 300, 500.0f, 1000.0f) );
	BOOST_CHECK( !NewBotAI_RetreatSightGrace(1, 900, 500.0f, 1000.0f) );
	BOOST_CHECK( !NewBotAI_RetreatSightGrace(0, 100, 500.0f, 1000.0f) );
	BOOST_CHECK( !NewBotAI_RetreatSightGrace(1, 100, 1500.0f, 1000.0f) );
	BOOST_CHECK( NewBotAI_EnemyAwareRange(0, 1, 0, 800.0f, 1000.0f) );
	BOOST_CHECK( !NewBotAI_EnemyAwareRange(0, 0, 0, 800.0f, 1000.0f) );
	BOOST_CHECK( !NewBotAI_EnemyAwareRange(0, 1, 0, 1200.0f, 1000.0f) );
}

BOOST_AUTO_TEST_CASE( wallrun_feasibility_and_ptk_lane_and_throw_intent )
{
	BOOST_CHECK( NewBotAI_WallrunFeasible(1, 1, 200.0f, 1, -1) );
	BOOST_CHECK( !NewBotAI_WallrunFeasible(1, 1, 200.0f, 0, -1) );
	BOOST_CHECK( !NewBotAI_WallrunFeasible(1, 1, 50.0f, 1, -1) );
	BOOST_CHECK( !NewBotAI_WallrunFeasible(1, 1, 200.0f, 1, 1000) );
	BOOST_CHECK( NewBotAI_WallrunFeasible(1, 1, 200.0f, 1, 5000) );

	BOOST_CHECK( NewBotAI_PTKLaneOpen(0, 1, 400.0f, 50.0f) );
	BOOST_CHECK( !NewBotAI_PTKLaneOpen(0, 1, 600.0f, 10.0f) );
	BOOST_CHECK( !NewBotAI_PTKLaneOpen(0, 0, 100.0f, 10.0f) );
	BOOST_CHECK( NewBotAI_PTKLaneOpen(1, 0, 900.0f, 90.0f) );
	BOOST_CHECK( NewBotAI_PTKBaselineBonus(40, 40, 0) > NewBotAI_PTKBaselineBonus(30, 40, 0) );
	BOOST_CHECK_EQUAL( NewBotAI_PTKUnstableScale(100, 0), 70 );
	BOOST_CHECK( NewBotAI_PTKReserveBlocksThrow(50, 30, 40, 1, 0) );
	BOOST_CHECK( !NewBotAI_PTKReserveBlocksThrow(50, 40, 40, 1, 0) );
	BOOST_CHECK( !NewBotAI_PTKReserveBlocksThrow(50, 30, 40, 1, 1) );

	BOOST_CHECK( NewBotAI_SaberThrowDirectIntent(1, 0, 0.0f) );
	BOOST_CHECK( NewBotAI_SaberThrowDirectIntent(0, 1, 0.0f) );
	BOOST_CHECK( NewBotAI_SaberThrowDirectIntent(0, 0, 400.0f) );
	BOOST_CHECK( !NewBotAI_SaberThrowDirectIntent(0, 0, 100.0f) );
}

BOOST_AUTO_TEST_CASE( landing_error_misses_and_trims_after_the_bad_hop )
{
	const float from[3] = { 0, 0, 0 }, node[3] = { 100, 0, 0 };
	const float origin[3] = { 130, -40, 8 }, velocity[3] = { 0, 200, 0 };
	const int good[4] = { 5, 1, 0, 0 }, misses[4] = { 1, 3, 4, 0 };
	bot_sfj_landing_error_t error;

	BotSFJ_LandingError(from, node, origin, velocity, 300.0f, 90.0f, &error);
	BOOST_CHECK_CLOSE( error.forward, 30.0f, 0.1f );
	BOOST_CHECK_CLOSE( error.lateral, 40.0f, 0.1f );
	BOOST_CHECK_CLOSE( error.speed, -100.0f, 0.1f );
	BOOST_CHECK_SMALL( error.heading, 0.1f );
	BOOST_CHECK( !BotSFJ_LandingMissed(&error, 300.0f, 64.0f, 25.0f, 0.5f) );
	BOOST_CHECK( BotSFJ_LandingMissed(&error, 300.0f, 40.0f, 25.0f, 0.5f) );
	BOOST_CHECK( BotSFJ_LandingMissed(&error, 300.0f, 64.0f, 25.0f, 0.8f) );
	BOOST_CHECK( !BotSFJ_LandingMissed(&error, 300.0f, 0.0f, 25.0f, 0.8f) );
	/* hop 1 mostly misses: keep it, drop what follows */
	BOOST_CHECK_EQUAL( BotSFJ_LandingEnd(4, misses, good), 2 );
	{
		int deaths[4] = { 0, 0, 0, 0 };

		BOOST_CHECK_EQUAL( BotSFJ_UsableEnd(4, deaths, misses, good, 0), 2 );
		BOOST_CHECK_EQUAL( BotSFJ_UsableEnd(4, deaths, misses, good, 1), 4 );
		deaths[3] = 1;
		BOOST_CHECK_EQUAL( BotSFJ_UsableEnd(4, deaths, misses, good, 1), 3 );
	}
}

BOOST_AUTO_TEST_CASE( throw_soak_flips_wide_corridors_and_holds_narrow_ones )
{
	BOOST_CHECK_CLOSE( NewBotAI_ThrowSoakAimYaw(300.0f, 0, 90.0f), 90.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_ThrowSoakAimYaw(300.0f, 399, 90.0f), 90.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_ThrowSoakAimYaw(300.0f, 400, 90.0f), 270.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_ThrowSoakAimYaw(300.0f, 800, 90.0f), 90.0f, 0.001f );
	BOOST_CHECK_CLOSE( NewBotAI_ThrowSoakAimYaw(150.0f, 450, 90.0f), 90.0f, 0.001f );
}

BOOST_AUTO_TEST_CASE( flipkick_soak_regains_approach_only_when_backing_off_alone )
{
	BOOST_CHECK( NewBotAI_FlipkickShouldRegainApproach(-200.0f, -100.0f, 0) );
	BOOST_CHECK( !NewBotAI_FlipkickShouldRegainApproach(-200.0f, -100.0f, 1) );
	BOOST_CHECK( !NewBotAI_FlipkickShouldRegainApproach(-200.0f, 150.0f, 0) );
	BOOST_CHECK( !NewBotAI_FlipkickShouldRegainApproach(250.0f, 250.0f, 0) );
	BOOST_CHECK( !NewBotAI_FlipkickShouldRegainApproach(0.0f, 0.0f, 0) );
}
