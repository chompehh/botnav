#include "../codemp/qcommon/q_shared.h"
#include "bg_public.h"
#include "../codemp/game/g_arcade_rules.h"
#include "sqlite3.h"
#include <boost/test/unit_test.hpp>
#include <algorithm>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>

BOOST_AUTO_TEST_SUITE(jvm_rules)

BOOST_AUTO_TEST_CASE(arcade_resource_and_flawless_bonuses)
{
	BOOST_CHECK_EQUAL(G_ArcadeHealthBonus(99), 742);
	BOOST_CHECK_EQUAL(G_ArcadeHealthBonus(100), 750);
	BOOST_CHECK_EQUAL(G_ArcadeArmorBonus(100), 3000);
	BOOST_CHECK_EQUAL(G_ArcadeFlawlessBonus(3), 1800);
	BOOST_CHECK(G_ArcadeNewHighscore(1, 0, 101, 100));
	BOOST_CHECK(!G_ArcadeNewHighscore(1, 0, 100, 100));
	BOOST_CHECK(!G_ArcadeNewHighscore(0, 0, 101, 100));
	BOOST_CHECK(!G_ArcadeNewHighscore(1, 1, 101, 100));
}

static std::string ArcadeSQL(const std::string &marker)
{
	std::ifstream file(BOTNAV_SOURCE_DIR "/codemp/game/g_account.c");
	std::ostringstream contents;
	contents << file.rdbuf();
	const std::string source = contents.str();
	std::size_t pos = source.find("\"" + marker);
	BOOST_REQUIRE(pos != std::string::npos);
	std::string sql;
	do
	{
		++pos;
		while (pos < source.size() && source[pos] != '"')
		{
			if (source[pos] == '\\')
				++pos;
			sql += source[pos++];
		}
		pos = source.find_first_not_of(" \t\r\n", pos + 1);
	} while (pos != std::string::npos && source[pos] == '"');
	return sql;
}

BOOST_AUTO_TEST_CASE(arcade_team_schema_preserves_old_scores_and_full_team_records)
{
	sqlite3 *db = NULL;
	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, ArcadeSQL("CREATE TABLE IF NOT EXISTS LocalArcade(").c_str(),
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db,
		"INSERT INTO LocalArcade(username,mapname,score) VALUES('solo','mp/ffa3',12345)",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, ArcadeSQL("ALTER TABLE LocalArcade ADD COLUMN player_scores").c_str(),
		NULL, NULL, NULL), SQLITE_OK);
	sqlite3_stmt *stmt = NULL;
	const std::string insert = ArcadeSQL("INSERT INTO LocalArcade(username, mapname, score, level, kills, end_time, player_scores)");
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db, insert.c_str(), -1, &stmt, NULL), SQLITE_OK);
	const std::string names = "void-jundon-iceman";
	const std::string scores = "30000-25000-20000";
	BOOST_REQUIRE_EQUAL(sqlite3_bind_text(stmt, 1, names.c_str(), -1, SQLITE_TRANSIENT), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_bind_text(stmt, 2, "mp/ffa3", -1, SQLITE_STATIC), SQLITE_OK);
	for (int param = 3; param <= 6; ++param)
		BOOST_REQUIRE_EQUAL(sqlite3_bind_int(stmt, param, param == 3 ? 30000 : 10), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_bind_text(stmt, 7, scores.c_str(), -1, SQLITE_TRANSIENT), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_DONE);
	sqlite3_finalize(stmt);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT username,score,player_scores FROM LocalArcade ORDER BY score DESC", -1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0)), names);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 1), 30000);
	BOOST_CHECK_EQUAL(reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2)), scores);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0)), "solo");
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 1), 12345);
	BOOST_CHECK_EQUAL(reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2)), "");
	BOOST_CHECK_EQUAL(sqlite3_step(stmt), SQLITE_DONE);
	sqlite3_finalize(stmt);
	sqlite3_close(db);
}

BOOST_AUTO_TEST_CASE(arcade_team_records_keep_ranked_names_and_scores_together)
{
	const int scores[] = {200, 300, 100, 300};
	const char *names[] = {"jundon", "void", "iceman", "tied"};
	int indices[] = {0, 1, 2, 3};
	char teamNames[64] = {0};
	char teamScores[64] = {0};
	G_ArcadeRankPlayers(indices, 4, scores);
	for (int index : indices)
		BOOST_REQUIRE(G_ArcadeAppendTeamPlayer(teamNames, sizeof(teamNames),
			teamScores, sizeof(teamScores), names[index], scores[index]));
	BOOST_CHECK_EQUAL(teamNames, "void-tied-jundon-iceman");
	BOOST_CHECK_EQUAL(teamScores, "300-300-200-100");
	BOOST_CHECK_EQUAL(scores[0], 200);
	BOOST_CHECK_EQUAL(scores[1], 300);
	BOOST_CHECK(!G_ArcadeAppendTeamPlayer(teamNames, sizeof(teamNames),
		teamScores, 16, "overflow", 123456));
	BOOST_CHECK_EQUAL(teamNames, "void-tied-jundon-iceman");
	BOOST_CHECK_EQUAL(teamScores, "300-300-200-100");
}

BOOST_AUTO_TEST_CASE(arcade_solo_and_full_teams_fit_without_losing_scores)
{
	char names[G_ARCADE_TEAM_NAMES_SIZE] = {0};
	char scores[G_ARCADE_TEAM_SCORES_SIZE] = {0};
	BOOST_REQUIRE(G_ArcadeAppendTeamPlayer(names, sizeof(names), scores, sizeof(scores),
		"solo", 12345));
	BOOST_CHECK_EQUAL(names, "solo");
	BOOST_CHECK_EQUAL(scores, "12345");
	names[0] = scores[0] = '\0';
	for (int i = 0; i < MAX_CLIENTS; i++)
		BOOST_REQUIRE(G_ArcadeAppendTeamPlayer(names, sizeof(names), scores, sizeof(scores),
			"fifteencharname", std::numeric_limits<int>::max()));
	BOOST_CHECK_EQUAL(std::count(names, names + strlen(names), '-'), MAX_CLIENTS - 1);
	BOOST_CHECK_EQUAL(std::count(scores, scores + strlen(scores), '-'), MAX_CLIENTS - 1);
}

BOOST_AUTO_TEST_CASE(arcade_admission_respects_existing_reservations)
{
	BOOST_CHECK(!G_ArcadeJoinAtCapacity(1, 0, 0));
	BOOST_CHECK(G_ArcadeJoinAtCapacity(1, 1, 0));
	BOOST_CHECK(!G_ArcadeJoinAtCapacity(1, 1, 1));
	BOOST_CHECK(!G_ArcadeJoinAtCapacity(0, 10, 0));
}

BOOST_AUTO_TEST_CASE(arcade_abandoned_round_does_not_wait_for_bots)
{
	BOOST_CHECK(!G_ArcadeRoundAbandoned(0, 0));
	BOOST_CHECK(G_ArcadeRoundAbandoned(100, 0));
	BOOST_CHECK(!G_ArcadeRoundAbandoned(100, 1));
}

BOOST_AUTO_TEST_CASE(arcade_join_countdown_and_guest_names)
{
	BOOST_CHECK_EQUAL(G_ArcadeJoinCountdown(0, 12000), 0);
	BOOST_CHECK_EQUAL(G_ArcadeJoinCountdown(4000, 9000), 5);
	BOOST_CHECK_EQUAL(G_ArcadeJoinCountdown(8999, 9000), 1);
	BOOST_CHECK_EQUAL(G_ArcadeJoinCountdown(9000, 9000), 0);
	BOOST_CHECK_EQUAL(G_ArcadeJoinCountdown(0, 10000), 10);
	BOOST_CHECK_EQUAL(G_ArcadeJoinQueueDelayMs(2, 1), 7000);
	BOOST_CHECK_EQUAL(G_ArcadeJoinQueueDelayMs(3, 0), 10000);
	BOOST_CHECK_EQUAL(G_ArcadeJoinQueueDelayMs(4, 2), 14000);
	char guest[32];
	G_ArcadeGuestName("guest-\"\\;123456789012345", guest, sizeof(guest));
	BOOST_CHECK_EQUAL(guest, "guest____123456");
	G_ArcadeGuestName("", guest, sizeof(guest));
	BOOST_CHECK_EQUAL(guest, "Guest");
}

BOOST_AUTO_TEST_CASE(mode_ids_and_team_semantics)
{
	BOOST_CHECK_EQUAL(GT_CTF, 8);
	BOOST_CHECK_EQUAL(GT_CTY, 9);
	BOOST_CHECK_EQUAL(GT_ARCADE, 10);
	BOOST_CHECK_EQUAL(GT_JVM, 11);
	BOOST_CHECK_EQUAL(GT_JOM, 12);
	BOOST_CHECK_EQUAL(GT_CTFC, 13);
	for (int mode = 0; mode < GT_MAX_GAME_TYPE; ++mode) {
		BOOST_CHECK_EQUAL(JVM_IsMode(mode), mode == 11 || mode == 12 || mode == 13);
		BOOST_CHECK_EQUAL(JVM_IsTeamGame(mode), mode >= 6 && mode != 12);
	}
	BOOST_CHECK(JVM_IsTeamGame(8));
	BOOST_CHECK(JVM_IsTeamGame(9));
	BOOST_CHECK(JVM_IsTeamGame(10));
	BOOST_CHECK(!JVM_IsTeamGame(12));
}

BOOST_AUTO_TEST_CASE(classes_are_not_jom_teams)
{
	BOOST_CHECK_EQUAL(JVM_Class(11, 1, JVM_TANK), JVM_TANK);
	BOOST_CHECK_EQUAL(JVM_Class(11, 1, JVM_MERC), JVM_JEDI);
	BOOST_CHECK_EQUAL(JVM_Class(11, 2, JVM_TANK), JVM_MERC);
	BOOST_CHECK_EQUAL(JVM_Class(11, TEAM_SPECTATOR, JVM_TANK), JVM_JEDI);
	BOOST_CHECK_EQUAL(JVM_Class(11, 2, JVM_JEDI), JVM_MERC);
	for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
		BOOST_CHECK_EQUAL(JVM_Class(12, 0, playerClass), playerClass);
		BOOST_CHECK_EQUAL(JVM_ReplicatedClass(JVM_ACTIVE |
			(playerClass << JVM_CLASS_SHIFT) | 31 | JVM_FLIPKICK), playerClass);
	}
	BOOST_CHECK_EQUAL(JVM_Class(12, 0, -1), JVM_JEDI);
	BOOST_CHECK_EQUAL(JVM_Class(12, 0, 3), JVM_JEDI);
	BOOST_CHECK_EQUAL(JVM_CLASS_MASK & 31, 0);
	BOOST_CHECK_LT(JVM_ACTIVE | JVM_CLASS_MASK | JVM_FLIPKICK | JVM_COUNTERGRIP | JVM_PUSHPULL, 32768);
}

BOOST_AUTO_TEST_CASE(class_modes_never_require_force_profile_to_join_or_respawn)
{
	for (int mode = GT_FFA; mode <= GT_JOM; ++mode) {
		for (int warned = 0; warned <= 1; ++warned) {
			for (int configured = 0; configured <= 1; ++configured) {
				BOOST_CHECK_EQUAL(JVM_ForceProfileRequired(mode, warned, configured),
					mode != GT_JVM && mode != GT_JOM && (warned || !configured));
			}
		}
	}
}

BOOST_AUTO_TEST_CASE(pickup_categories)
{
	/* categories: weapon, ammo, health, armor, other (holdable/powerup) */
	for (int category = 0; category < 5; ++category) {
		BOOST_CHECK(!JVM_PickupAllowed(JVM_JEDI, category == 0,
			category == 1, category == 2, category == 3, 0, 0));
		BOOST_CHECK(JVM_PickupAllowed(JVM_MERC, category == 0,
			category == 1, category == 2, category == 3, 0, 0));
		BOOST_CHECK_EQUAL(JVM_PickupAllowed(JVM_TANK, category == 0,
			category == 1, category == 2, category == 3, 0, 0), category == 2 || category == 3);
	}
	BOOST_CHECK(!JVM_PickupAllowed(JVM_MERC, 1, 0, 0, 0, 1, 0));
	for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass)
		BOOST_CHECK(JVM_PickupAllowed(playerClass, 0, 0, 0, 0, 0, 1));
}

BOOST_AUTO_TEST_CASE(merc_loadout_defaults_and_team_digits)
{
	const int melee = 1 << WP_MELEE;
	const int saber = 1 << WP_SABER;
	const int def = JVM_MERC_DEFAULT_WEAPONS;
	for (int w = WP_BRYAR_PISTOL; w <= WP_ROCKET_LAUNCHER; ++w)
		BOOST_CHECK(def & (1 << w));
	BOOST_CHECK(def & (1 << WP_CONCUSSION));
	BOOST_CHECK(def & (1 << WP_BRYAR_OLD));
	for (int w : {WP_NONE, WP_STUN_BATON, WP_MELEE, WP_SABER, WP_THERMAL, WP_TRIP_MINE, WP_DET_PACK})
		BOOST_CHECK_EQUAL(def & (1 << w), 0);
	BOOST_CHECK_EQUAL(JVM_MercStartingWeapons(def, 0, melee, saber), def | melee);
	BOOST_CHECK_EQUAL(JVM_MercStartingWeapons(saber, 0, melee, saber), melee);
	BOOST_CHECK_EQUAL(JVM_MercStartingWeapons(def, 1 << WP_BLASTER, melee, saber) & (1 << WP_BLASTER), 0);
	BOOST_CHECK_EQUAL(JVM_MercStartingWeapons(0, melee, melee, saber), melee);
	BOOST_CHECK_EQUAL(JVM_TeamArgClass("1"), JVM_JEDI);
	BOOST_CHECK_EQUAL(JVM_TeamArgClass("2"), JVM_MERC);
	BOOST_CHECK_EQUAL(JVM_TeamArgClass("3"), JVM_TANK);
	BOOST_CHECK_EQUAL(JVM_TeamArgClass("0"), -1);
	BOOST_CHECK_EQUAL(JVM_TeamArgClass("12"), -1);
	BOOST_CHECK_EQUAL(JVM_TeamArgClass("free"), -1);
	BOOST_CHECK_EQUAL(JVM_TeamArgClass(""), -1);
}

BOOST_AUTO_TEST_CASE(force_exceptions_and_shared_jump)
{
	for (int rank = -2; rank <= 5; ++rank) {
		const int expected = rank < 0 ? 0 : rank > 3 ? 3 : rank;
		BOOST_CHECK_EQUAL(JVM_ForceRank(JVM_MERC, 3, 1, 0, rank), expected);
		BOOST_CHECK_EQUAL(JVM_ForceRank(JVM_TANK, 3, 1, 0, rank), expected);
	}
	BOOST_CHECK_EQUAL(JVM_ForceRank(JVM_MERC, 3, 0, 1, 1), 0);
	BOOST_CHECK_EQUAL(JVM_ForceRank(JVM_TANK, 0, 0, 1, 1), 3);
	BOOST_CHECK_EQUAL(JVM_ForceRank(JVM_TANK, 3, 0, 0, 1), 0);
	BOOST_CHECK_EQUAL(JVM_ForceRank(JVM_MERC, 3, 0, 0, 1), 0);
	BOOST_CHECK_EQUAL(JVM_ForceRank(JVM_JEDI, 2, 0, 0, 1), 2);
}

BOOST_AUTO_TEST_CASE(legacy_force_cannot_regrant_disabled_class_jump)
{
	for (int mode = GT_FFA; mode <= GT_JOM; ++mode) {
		for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
			const bool restricted = JVM_IsMode(mode) && playerClass != JVM_JEDI;
			BOOST_CHECK_EQUAL(JVM_AllowsLegacyForce(mode, playerClass), !restricted);
			if (!restricted)
				continue;
			for (int jumpRank = 0; jumpRank <= 3; ++jumpRank) {
				int known = 0;
				for (int power = 0; power < NUM_FORCE_POWERS; ++power) {
					const bool saber = power == FP_SABER_OFFENSE ||
						power == FP_SABER_DEFENSE || power == FP_SABERTHROW;
					int rank = JVM_ForceRank(playerClass, 3, power == FP_LEVITATION,
						saber, jumpRank);
					if (power == FP_LEVITATION && JVM_AllowsLegacyForce(mode, playerClass))
						rank = rank < 1 ? 1 : rank;
					const int expected = power == FP_LEVITATION ? jumpRank :
						playerClass == JVM_TANK && saber ? 3 : 0;
					BOOST_CHECK_EQUAL(rank, expected);
					if (rank)
						known |= 1 << power;
				}
				const int saberMask = (1 << FP_SABER_OFFENSE) |
					(1 << FP_SABER_DEFENSE) | (1 << FP_SABERTHROW);
				BOOST_CHECK_EQUAL(known, (jumpRank ? 1 << FP_LEVITATION : 0) |
					(playerClass == JVM_TANK ? saberMask : 0));
			}
		}
	}
}

BOOST_AUTO_TEST_CASE(global_force_disable_preserves_only_normal_freebies)
{
	for (int playerClass : {JVM_MERC, JVM_TANK}) {
		for (int jumpRank = 0; jumpRank <= 3; ++jumpRank) {
			for (int disabled : {0, (1 << NUM_FORCE_POWERS) - 1, 1 << FP_LEVITATION,
				1 << FP_SABERTHROW, 1 << FP_SABER_OFFENSE, 1 << FP_SABER_DEFENSE}) {
				int known = 0;
				for (int power = 0; power < NUM_FORCE_POWERS; ++power) {
					const bool jump = power == FP_LEVITATION;
					const bool freeSaber = power == FP_SABER_OFFENSE || power == FP_SABER_DEFENSE;
					const bool saber = freeSaber || power == FP_SABERTHROW;
					const int rank = JVM_ForceRankWithDisable(playerClass, 3, jump, saber,
						jumpRank, disabled & (1 << power), freeSaber);
					const int expected = jump ? ((disabled & (1 << power)) && jumpRank ? 1 : jumpRank) :
						playerClass == JVM_TANK && saber &&
						(freeSaber || !(disabled & (1 << power))) ? 3 : 0;
					BOOST_CHECK_EQUAL(rank, expected);
					if (rank)
						known |= 1 << power;
				}
				BOOST_CHECK_EQUAL(known & (1 << FP_HEAL), 0);
				BOOST_CHECK_EQUAL(known & (1 << FP_DRAIN), 0);
				if (disabled & (1 << FP_SABERTHROW))
					BOOST_CHECK_EQUAL(known & (1 << FP_SABERTHROW), 0);
			}
		}
	}
}

BOOST_AUTO_TEST_CASE(merc_bot_rate_gate_uses_final_gun_not_melee_or_saber)
{
	for (int mode = GT_FFA; mode <= GT_JOM; ++mode) {
		for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
			for (int commandWeapon = -1; commandWeapon <= WP_NUM_WEAPONS; ++commandWeapon) {
				for (int currentWeapon = WP_NONE; currentWeapon < WP_NUM_WEAPONS; ++currentWeapon) {
					const int weapon = commandWeapon > WP_NONE && commandWeapon < WP_NUM_WEAPONS ?
						commandWeapon : currentWeapon;
					const bool gun = weapon > WP_NONE && weapon != WP_MELEE && weapon != WP_SABER;
					BOOST_CHECK_EQUAL(JVM_BotGunAttack(mode, playerClass, commandWeapon, currentWeapon,
						WP_NUM_WEAPONS, WP_MELEE, WP_SABER), JVM_IsMode(mode) && playerClass == JVM_MERC && gun);
				}
			}
		}
	}
	BOOST_CHECK(!JVM_BotGunAttack(GT_JOM, JVM_MERC, WP_NONE, WP_NUM_WEAPONS,
		WP_NUM_WEAPONS, WP_MELEE, WP_SABER));
}

BOOST_AUTO_TEST_CASE(map_healing_only_blocks_medpacs_not_other_merc_holdables)
{
	playerState_t ps = {};
	for (int active : {0, JVM_ACTIVE}) {
		for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
			ps.stats[STAT_RESTRICTIONS] = active | (playerClass << JVM_CLASS_SHIFT);
			for (int item = HI_NONE; item < HI_NUM_HOLDABLE; ++item) {
				const bool medpac = item == HI_MEDPAC || item == HI_MEDPAC_BIG;
				BOOST_CHECK_EQUAL(BG_CanUseHoldable(&ps, item),
					!medpac || !active || playerClass == JVM_JEDI);
			}
			BOOST_CHECK(JVM_PickupAllowed(JVM_MERC, 0, 0, 0, 0, 0, 0));
		}
	}
}

BOOST_AUTO_TEST_CASE(merc_regeneration_overrides_live_interval_only_in_class_modes)
{
	for (int mode = GT_FFA; mode <= GT_JOM; ++mode) {
		for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
			for (int interval : {25, 40, 200, 500, 7000}) {
				for (int mercInterval : {-200, 0, 1, 200, 1000}) {
					const int selected = JVM_IsMode(mode) && playerClass == JVM_MERC ?
						mercInterval : interval;
					BOOST_CHECK_EQUAL(JVM_ForceRegenInterval(mode, playerClass, interval,
						mercInterval), selected < 1 ? 1 : selected);
				}
			}
		}
	}
	BOOST_CHECK_EQUAL(JVM_ForceRegenInterval(GT_FFA, JVM_MERC, 0, 200), 1);
}

BOOST_AUTO_TEST_CASE(damage_scales_only_intended_sources)
{
	BOOST_CHECK_CLOSE(JVM_DamageScale(JVM_TANK, JVM_JEDI, 0, 0, .5f, 2, 0), .5f, .001f);
	BOOST_CHECK_CLOSE(JVM_DamageScale(JVM_JEDI, JVM_TANK, 1, 0, .5f, 2, 0), 2.0f, .001f);
	BOOST_CHECK_CLOSE(JVM_DamageScale(JVM_TANK, JVM_TANK, 1, 0, .5f, 2, 0), 1.0f, .001f);
	BOOST_CHECK_CLOSE(JVM_DamageScale(JVM_MERC, JVM_JEDI, 0, 1, .5f, 2, .75f), .25f, .001f);
	/* Lightning and punches are not marked as grip/flipkick by production. */
	BOOST_CHECK_EQUAL(JVM_DamageScale(JVM_MERC, JVM_JEDI, 0, 0, .5f, 2, 1), 1);
	BOOST_CHECK_EQUAL(JVM_DamageScale(JVM_MERC, JVM_JEDI, 0, 1, .5f, 2, 5), 0);
	BOOST_CHECK_EQUAL(JVM_DamageScale(JVM_MERC, JVM_JEDI, 0, 1, .5f, 2, -2), 1);
	BOOST_CHECK_EQUAL(JVM_ClampScale(-1, 10), 0);
	BOOST_CHECK_EQUAL(JVM_ClampScale(1000, 10), 10);
	BOOST_CHECK_EQUAL(JVM_ClampScale(std::numeric_limits<float>::quiet_NaN(), 10), 0);
}

BOOST_AUTO_TEST_CASE(fractional_grapple_is_frame_rate_independent)
{
	float fraction = 0;
	int total = 0;
	for (int i = 0; i < 125; ++i)
		total += JVM_GrappleDrain(&fraction, 8, 10);
	BOOST_CHECK_EQUAL(total, 10);
	BOOST_CHECK_SMALL(fraction, .0001f);
	BOOST_CHECK_EQUAL(JVM_GrappleDrain(&fraction, 1000, 10), 10);
	fraction = 0;
	for (int i = 0; i < 9; ++i)
		BOOST_CHECK_EQUAL(JVM_GrappleDrain(&fraction, 10, 10), 0);
	BOOST_CHECK_EQUAL(JVM_GrappleDrain(&fraction, 10, 10), 1);
	BOOST_CHECK_EQUAL(JVM_GrappleDrain(&fraction, -100, 10), 0);
	BOOST_CHECK_EQUAL(JVM_GrappleDrain(&fraction, 100, -1), 0);
	BOOST_CHECK_EQUAL(JVM_GrappleDrain(&fraction, 1000, 5000), 1000);
}

BOOST_AUTO_TEST_CASE(duels_preserve_only_owned_permitted_weapons)
{
	const int melee = 1 << WP_MELEE;
	const int saber = 1 << WP_SABER;
	const int pistol = 1 << WP_BRYAR_PISTOL;
	const int rocket = 1 << WP_ROCKET_LAUNCHER;
	const int owned = melee | saber | pistol;
	BOOST_CHECK(JVM_DuelAllowsGuns(GT_JOM, 1));
	BOOST_CHECK(JVM_DuelAllowsGuns(GT_CTFC, 1));
	BOOST_CHECK(!JVM_DuelAllowsGuns(GT_CTFC, 0));
	BOOST_CHECK(!JVM_DuelAllowsGuns(GT_JOM, 0));
	BOOST_CHECK(!JVM_DuelAllowsGuns(GT_JVM, 1));
	BOOST_CHECK(!JVM_DuelAllowsGuns(GT_FFA, 1));
	BOOST_CHECK_EQUAL(JVM_AllowedWeapons(JVM_MERC, owned, 0, melee, saber), melee | pistol);
	BOOST_CHECK_EQUAL(JVM_AllowedWeapons(JVM_MERC, owned, pistol | melee, melee, saber), melee);
	BOOST_CHECK_EQUAL(JVM_AllowedWeapons(JVM_MERC, 0, 0, melee, saber), 0);
	BOOST_CHECK_EQUAL(JVM_AllowedWeapons(JVM_TANK, owned, 0, melee, saber), saber);
	BOOST_CHECK_EQUAL(JVM_AllowedWeapons(JVM_JEDI, owned, 0, melee, saber), saber);
	BOOST_CHECK_EQUAL(JVM_AllowedWeapons(JVM_MERC, owned, 0, melee, saber) & rocket, 0);
}

BOOST_AUTO_TEST_CASE(flipkick_permission_is_replicated_and_mode_gated)
{
	const int merc = JVM_ACTIVE | (JVM_MERC << JVM_CLASS_SHIFT);
	BOOST_CHECK_EQUAL(JVM_FlipkickSetting(merc, 3), 0);
	BOOST_CHECK_EQUAL(JVM_FlipkickSetting(merc | JVM_FLIPKICK, 0), 2);
	BOOST_CHECK_EQUAL(JVM_FlipkickSetting(JVM_MERC << JVM_CLASS_SHIFT, 3), 3);
	BOOST_CHECK_EQUAL(JVM_FlipkickSetting(JVM_ACTIVE | JVM_FLIPKICK, 1), 1);
	BOOST_CHECK_EQUAL(JVM_FlipkickSetting(JVM_ACTIVE | (JVM_TANK << JVM_CLASS_SHIFT), 3), 3);
}

BOOST_AUTO_TEST_CASE(countergrip_and_tank_pushpull_are_replicated)
{
	for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
		for (int active : {0, JVM_ACTIVE}) {
			for (int enabled : {0, JVM_COUNTERGRIP | JVM_PUSHPULL}) {
				const int restrictions = active | enabled | (playerClass << JVM_CLASS_SHIFT);
				BOOST_CHECK_EQUAL(JVM_CounterGrip(restrictions),
					active && enabled && playerClass == JVM_MERC);
				BOOST_CHECK_EQUAL(JVM_TankPushPull(restrictions, 1),
					active && enabled && playerClass == JVM_TANK);
				BOOST_CHECK(!JVM_TankPushPull(restrictions, 0));
				BOOST_CHECK_EQUAL(JVM_ReplicatedClass(restrictions), playerClass);
			}
		}
	}
}

BOOST_AUTO_TEST_CASE(countergrip_only_bypasses_the_choke_weapon_fire_gate)
{
	for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
		for (int active : {0, JVM_ACTIVE}) {
			for (int enabled : {0, JVM_COUNTERGRIP}) {
				const int restrictions = active | enabled | (playerClass << JVM_CLASS_SHIFT);
				for (int extension : {HANDEXTEND_NONE, HANDEXTEND_CHOKE, HANDEXTEND_FORCEPUSH,
					HANDEXTEND_FORCEPULL, HANDEXTEND_FORCE_HOLD, HANDEXTEND_DODGE,
					HANDEXTEND_KNOCKDOWN, HANDEXTEND_TAUNT}) {
					BOOST_CHECK_EQUAL(JVM_CounterGripChoke(restrictions, extension == HANDEXTEND_CHOKE),
						active && enabled && playerClass == JVM_MERC && extension == HANDEXTEND_CHOKE);
				}
			}
		}
	}
}

BOOST_AUTO_TEST_CASE(world_weapon_pull_allows_jedi_and_enabled_tank)
{
	for (int mode = GT_FFA; mode <= GT_JOM; ++mode) {
		for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
			for (int flags : {0, JVM_ACTIVE, JVM_PUSHPULL, JVM_ACTIVE | JVM_PUSHPULL}) {
				const int restrictions = flags | (playerClass << JVM_CLASS_SHIFT);
				BOOST_CHECK_EQUAL(JVM_CanMoveWorldItems(mode, restrictions, 0),
					JVM_IsMode(mode) && (playerClass == JVM_JEDI ||
						(playerClass == JVM_TANK && flags == (JVM_ACTIVE | JVM_PUSHPULL))));
				BOOST_CHECK(JVM_CanMoveWorldItems(mode, restrictions, 1));
			}
		}
	}
}

BOOST_AUTO_TEST_CASE(passive_absorb_is_limited_to_tank_push_pull_grip)
{
	for (int mode = GT_FFA; mode <= GT_JOM; ++mode) {
		for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
			for (int enabled : {0, 1}) {
				for (int power = 0; power < NUM_FORCE_POWERS; ++power) {
					for (int rank = 1; rank <= 3; ++rank) {
						const bool eligible = power == FP_PUSH || power == FP_PULL || power == FP_GRIP;
						BOOST_CHECK_EQUAL(JVM_PassiveAbsorb(mode, playerClass, enabled, eligible, rank),
							JVM_IsMode(mode) && playerClass == JVM_TANK && enabled && eligible ? 0 : -1);
					}
				}
			}
		}
	}
}

BOOST_AUTO_TEST_CASE(jedi_and_merc_gripkick_reductions_are_independent_inputs)
{
	BOOST_CHECK_EQUAL(JVM_GripkickReduction(JVM_TANK, .25f, .75f, .5f), .5f);
	BOOST_CHECK_EQUAL(JVM_GripkickReduction(JVM_JEDI, .25f, .75f, .5f), .25f);
	BOOST_CHECK_EQUAL(JVM_GripkickReduction(JVM_MERC, .25f, .75f, .5f), .75f);
	BOOST_CHECK_EQUAL(JVM_DrainHealthGain(JVM_MERC, 10, .5f), 5);
	BOOST_CHECK_EQUAL(JVM_DrainHealthGain(JVM_MERC, 10, 0.0f), 10);
	BOOST_CHECK_EQUAL(JVM_DrainHealthGain(JVM_MERC, 10, 2.0f), 0);
	BOOST_CHECK_EQUAL(JVM_DrainHealthGain(JVM_JEDI, 10, .5f), 10);
	BOOST_CHECK_EQUAL(JVM_DrainHealthGain(JVM_TANK, 10, 1.0f), 10);
	BOOST_CHECK_CLOSE(JVM_DamageScale(JVM_JEDI, JVM_MERC, 0, 1, .5f, 2, .25f), .75f, .001f);
	BOOST_CHECK_CLOSE(JVM_DamageScale(JVM_MERC, JVM_JEDI, 0, 1, .5f, 2, .75f), .25f, .001f);
	BOOST_CHECK_EQUAL(JVM_DamageScale(JVM_JEDI, JVM_MERC, 0, 0, .5f, 2, 1), 1);
	BOOST_CHECK_EQUAL(JVM_DamageScale(JVM_TANK, JVM_JEDI, 0, 1, .5f, 2, 1), 0);
	BOOST_CHECK_CLOSE(JVM_DamageScale(JVM_TANK, JVM_JEDI, 0, 1, .5f, 2, .25f), .375f, .001f);
}

BOOST_AUTO_TEST_CASE(tank_stun_and_merc_damage_scales_are_class_specific)
{
	BOOST_CHECK(JVM_TankAbsorbStun(GT_JOM, JVM_TANK, 1, 2, 0));
	BOOST_CHECK(!JVM_TankAbsorbStun(GT_JOM, JVM_TANK, 1, 1, 0));
	BOOST_CHECK(!JVM_TankAbsorbStun(GT_JOM, JVM_TANK, 0, 2, 0));
	BOOST_CHECK(!JVM_TankAbsorbStun(GT_JOM, JVM_MERC, 1, 2, 0));
	BOOST_CHECK(!JVM_TankAbsorbStun(GT_FFA, JVM_TANK, 1, 2, 0));
	BOOST_CHECK(!JVM_TankAbsorbStun(GT_JOM, JVM_TANK, 1, 2, 1));
	BOOST_CHECK_CLOSE(JVM_ClassDamageScale(JVM_MERC, JVM_TANK, .5f, 2), .5f, .001f);
	BOOST_CHECK_CLOSE(JVM_ClassDamageScale(JVM_TANK, JVM_MERC, .5f, 2), 2, .001f);
	BOOST_CHECK_CLOSE(JVM_ClassDamageScale(JVM_MERC, JVM_MERC, .5f, 2), 1, .001f);
	BOOST_CHECK_EQUAL(JVM_ClassDamageScale(JVM_MERC, JVM_JEDI, -1, 1), 0);
	BOOST_CHECK_EQUAL(JVM_TankSaberScale(1, 0, 2, 3), 1);
	BOOST_CHECK_EQUAL(JVM_TankSaberScale(1, 1, 2, 3), 1);
	BOOST_CHECK_EQUAL(JVM_TankSaberScale(0, 0, 2, 3), 2);
	BOOST_CHECK_EQUAL(JVM_TankSaberScale(0, 1, 2, 3), 3);
}

BOOST_AUTO_TEST_CASE(disarm_probability_is_inverse_distance_and_bounded)
{
	BOOST_CHECK_EQUAL(JVM_DisarmChance(50, 100), 50);
	BOOST_CHECK_EQUAL(JVM_DisarmChance(50, 200), 25);
	BOOST_CHECK_EQUAL(JVM_DisarmChance(50, 50), 100);
	BOOST_CHECK_EQUAL(JVM_DisarmChance(50, 0), 100);
	BOOST_CHECK_EQUAL(JVM_DisarmChance(0, 100), 0);
	BOOST_CHECK_EQUAL(JVM_DisarmChance(-1, 100), 0);
	BOOST_CHECK_EQUAL(JVM_DisarmChance(200, 100), 100);
	BOOST_CHECK_EQUAL(JVM_DisarmChance(std::numeric_limits<float>::quiet_NaN(), 100), 0);
}

BOOST_AUTO_TEST_CASE(health_regeneration_keeps_fractional_amounts_and_intervals)
{
	float fraction = 0;
	int residual = 0, health = 90;
	for (int i = 0; i < 500; ++i)
		health += JVM_HealthRegen(&fraction, &residual, 8, .25f, 1000, health, 100);
	BOOST_CHECK_EQUAL(health, 91);
	BOOST_CHECK_EQUAL(residual, 0);
	BOOST_CHECK_SMALL(fraction, .0001f);
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual, 10000, 100, 1000, 99, 100), 1);
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual, 1000, 1, 1000, 100, 100), 0);
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual, 1000, 1, 1000, 110, 100), 0);
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual, 1000, 1, 1000, 0, 100), 0);
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual, 1000, -1, 1000, 90, 100), 0);
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual, 1000, 0, 1000, 90, 100), 0);
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual, 1000,
		std::numeric_limits<float>::quiet_NaN(), 1000, 90, 100), 0);
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual, 1, 1, 0, 90, 100), 1);
	fraction = .5f;
	residual = 500;
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual, 1000, 1, 1000, 0, 100), 0);
	BOOST_CHECK_EQUAL(residual, 0);
	BOOST_CHECK_EQUAL(fraction, 0);
	fraction = .5f;
	residual = 500;
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual, 0, 1, 1000, 90, 100), 0);
	BOOST_CHECK_EQUAL(residual, 500);
	BOOST_CHECK_EQUAL(fraction, .5f);
	fraction = 0;
	residual = std::numeric_limits<int>::max() - 1;
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual, 20, 1,
		std::numeric_limits<int>::max(), 90, 100), 1);
	BOOST_CHECK_EQUAL(residual, 19);
	BOOST_CHECK_EQUAL(JVM_HealthRegen(&fraction, &residual,
		std::numeric_limits<int>::max(), 1, 1, 90, 100), 10);
}

BOOST_AUTO_TEST_CASE(health_regeneration_only_applies_to_alive_playing_tanks)
{
	for (int mode = GT_FFA; mode <= GT_JOM; ++mode) {
		for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
			for (int alive : {0, 1}) {
				for (int spectator : {0, 1})
					BOOST_CHECK_EQUAL(JVM_HealthRegenAllowed(mode, playerClass, alive, spectator),
						JVM_IsMode(mode) && playerClass == JVM_TANK && alive && !spectator);
			}
		}
	}
}

BOOST_AUTO_TEST_CASE(class_cycle_order)
{
	BOOST_CHECK_EQUAL(JVM_NextClass(JVM_JEDI), JVM_MERC);
	BOOST_CHECK_EQUAL(JVM_NextClass(JVM_MERC), JVM_TANK);
	BOOST_CHECK_EQUAL(JVM_NextClass(JVM_TANK), JVM_JEDI);
}

BOOST_AUTO_TEST_CASE(weapon_denial_preserves_nonweapon_and_protected_touches)
{
	for (int mode = GT_FFA; mode <= GT_JOM; ++mode) {
		for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
			for (int flags = 0; flags < 128; ++flags) {
				const bool weapon = flags & 1;
				const bool saber = flags & 2;
				const bool duel = flags & 4;
				const bool race = flags & 8;
				const bool spectator = flags & 16;
				const bool jediMaster = flags & 32;
				const bool ownerBlocked = flags & 64;
				BOOST_CHECK_EQUAL(JVM_WeaponDenialAllowed(mode, playerClass, weapon, saber,
					duel, race, spectator, jediMaster, ownerBlocked),
					JVM_IsMode(mode) && playerClass != JVM_MERC && flags == 1);
			}
		}
	}
}

BOOST_AUTO_TEST_CASE(cycle_only_schedules_an_actual_death_not_class_or_team_changes)
{
	for (int mode = GT_FFA; mode <= GT_CTFC; ++mode) {
		for (int playerClass = JVM_JEDI; playerClass <= JVM_TANK; ++playerClass) {
			for (int setting = 0; setting <= 2; ++setting) {
				for (int flags = 0; flags < 32; ++flags) {
					const bool dead = flags & 1;
					const bool spectator = flags & 2;
					const bool classChanging = flags & 4;
					const bool teamChanging = flags & 8;
					const bool bot = flags & 16;
					BOOST_CHECK_EQUAL(JVM_DeathNextClass(mode, playerClass, setting, bot, dead,
						spectator, classChanging, teamChanging),
						(mode == GT_JOM || mode == GT_CTFC) && setting &&
						(setting != 2 || bot) && (flags & 15) == 1 ?
						JVM_NextClass(playerClass) + 1 : 0);
				}
			}
		}
	}
}

BOOST_AUTO_TEST_CASE(initial_bot_classes_rotate_independently_of_explicit_choices)
{
	int next = JVM_JEDI;
	for (int i = 0; i < 6; ++i) {
		BOOST_CHECK_EQUAL(JVM_InitialBotClass(-1, next), i % 3);
		BOOST_CHECK_EQUAL(JVM_InitialBotClass(JVM_TANK, next), JVM_TANK);
		next = JVM_NextClass(next);
	}
}

BOOST_AUTO_TEST_CASE(cycled_classes_keep_joining_without_a_force_profile)
{
	int playerClass = JVM_JEDI;
	for (int death = 0; death < 6; ++death) {
		const int next = JVM_DeathNextClass(GT_JOM, playerClass, 1, 0, 1, 0, 0, 0);
		BOOST_REQUIRE_NE(next, 0);
		playerClass = JVM_Class(GT_JOM, TEAM_FREE, next - 1);
		BOOST_CHECK_EQUAL(playerClass, (death + 1) % 3);
		BOOST_CHECK(!JVM_ForceProfileRequired(GT_JOM, 1, 0));
		BOOST_CHECK(!JVM_ForceProfileRequired(GT_JOM, 0, 1));
	}
	BOOST_CHECK_EQUAL(JVM_Class(GT_JOM, TEAM_FREE, -1), JVM_JEDI);
	BOOST_CHECK_EQUAL(JVM_Class(GT_JOM, TEAM_FREE, 3), JVM_JEDI);
}

BOOST_AUTO_TEST_CASE(disabled_passive_absorb_defers_every_power_to_ordinary_behavior)
{
	for (int power = 0; power < NUM_FORCE_POWERS; ++power) {
		const bool eligible = power == FP_PUSH || power == FP_PULL || power == FP_GRIP;
		BOOST_CHECK_EQUAL(JVM_PassiveAbsorb(GT_JOM, JVM_TANK, 0, eligible, 3), -1);
	}
}

BOOST_AUTO_TEST_CASE(ctf_classes_plays_as_ctf_with_selected_classes)
{
	BOOST_CHECK(JVM_IsTeamGame(GT_CTFC));
	BOOST_CHECK(JVM_IsCTFMode(GT_CTF));
	BOOST_CHECK(JVM_IsCTFMode(GT_CTFC));
	BOOST_CHECK(!JVM_IsCTFMode(GT_CTY));
	BOOST_CHECK(!JVM_IsCTFMode(GT_JVM));
	BOOST_CHECK(JVM_IsFlagMode(GT_CTFC));
	BOOST_CHECK(JVM_IsFlagMode(GT_CTY));
	BOOST_CHECK(!JVM_IsFlagMode(GT_JOM));
	BOOST_CHECK(!JVM_IsFragMode(GT_CTFC));
	BOOST_CHECK(!JVM_IsFragMode(GT_CTF));
	BOOST_CHECK(JVM_IsFragMode(GT_JVM));
	BOOST_CHECK(JVM_IsFragMode(GT_TEAM));
	/* Any class on either team, unlike JvM. */
	BOOST_CHECK_EQUAL(JVM_Class(GT_CTFC, 2, JVM_JEDI), JVM_JEDI);
	BOOST_CHECK_EQUAL(JVM_Class(GT_CTFC, 1, JVM_MERC), JVM_MERC);
	BOOST_CHECK_EQUAL(JVM_Class(GT_CTFC, 2, JVM_TANK), JVM_TANK);
	BOOST_CHECK_EQUAL(JVM_Class(GT_CTFC, TEAM_BLUE,
		JVM_DeathNextClass(GT_CTFC, JVM_JEDI, 1, 0, 1, 0, 0, 0) - 1), JVM_MERC);
}

BOOST_AUTO_TEST_CASE(ctf_classes_team_command_arguments)
{
	BOOST_CHECK_EQUAL(JVM_TeamArgTeam("blue"), 2);
	BOOST_CHECK_EQUAL(JVM_TeamArgTeam("B"), 2);
	BOOST_CHECK_EQUAL(JVM_TeamArgTeam("2"), 2);
	BOOST_CHECK_EQUAL(JVM_TeamArgTeam("Red"), 1);
	BOOST_CHECK_EQUAL(JVM_TeamArgTeam("1"), 1);
	BOOST_CHECK_EQUAL(JVM_TeamArgTeam("spectator"), 3);
	BOOST_CHECK_EQUAL(JVM_TeamArgTeam("merc"), 0);
	BOOST_CHECK_EQUAL(JVM_TeamArgTeam("blu"), 0);
	BOOST_CHECK_EQUAL(JVM_ClassArg("Merc"), JVM_MERC);
	BOOST_CHECK_EQUAL(JVM_ClassArg("tank"), JVM_TANK);
	BOOST_CHECK_EQUAL(JVM_ClassArg("1"), JVM_JEDI);
	BOOST_CHECK_EQUAL(JVM_ClassArg("3"), JVM_TANK);
	BOOST_CHECK_EQUAL(JVM_ClassArg("4"), -1);
	BOOST_CHECK_EQUAL(JVM_ClassArg("jedis"), -1);
	BOOST_CHECK(JVM_JoinHelp(GT_JVM) && JVM_JoinHelp(GT_JOM) && JVM_JoinHelp(GT_CTFC));
	BOOST_CHECK(std::string(JVM_JoinHelp(GT_CTFC)).find("/team <red|blue|1|2> <jedi|merc|tank|1|2|3>") != std::string::npos);
	BOOST_CHECK(!JVM_JoinHelp(GT_CTF));
}

BOOST_AUTO_TEST_CASE(legacy_clients_get_a_stock_gametype_with_profile)
{
	/* Stock ingame.menu shows Profile only for g_gametype 0-6 and 8. */
	for (int mode : {GT_ARCADE, GT_JVM, GT_JOM, GT_CTFC}) {
		const int legacy = JVM_LegacyClientGametype(mode);
		BOOST_CHECK_MESSAGE((legacy >= GT_FFA && legacy <= GT_TEAM) || legacy == GT_CTF, mode);
		BOOST_CHECK_EQUAL(JVM_IsTeamGame(legacy) != 0, JVM_IsTeamGame(mode) != 0 && mode != GT_ARCADE);
	}
	BOOST_CHECK_EQUAL(JVM_LegacyClientGametype(GT_CTFC), GT_CTF);
	for (int mode : {GT_FFA, GT_DUEL, GT_SIEGE, GT_CTF, GT_CTY})
		BOOST_CHECK_EQUAL(JVM_LegacyClientGametype(mode), mode);

	/* Plugin clients need the same menu compatibility as base clients. */
	for (int mode : {GT_ARCADE, GT_JVM, GT_JOM, GT_CTFC}) {
		for (int setting : {1, 2}) {
			BOOST_CHECK(JVM_LegacyGametypeInfoWanted(setting, mode, 0, 0));
			BOOST_CHECK(!JVM_LegacyGametypeInfoWanted(setting, mode, 0, 1));
			BOOST_CHECK(!JVM_LegacyGametypeInfoWanted(setting, mode, 1, 0));
		}
		BOOST_CHECK(!JVM_LegacyGametypeInfoWanted(0, mode, 0, 0));
	}
	BOOST_CHECK(!JVM_LegacyGametypeInfoWanted(2, GT_CTF, 0, 0));
}

BOOST_AUTO_TEST_SUITE_END()
