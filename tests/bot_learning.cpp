#include <string>
#include <limits>
#include "g_bot_learning.h"
#include "g_account.h"
#include "g_duel_command_capture.h"
#include "g_duel_export.h"
#include "ai_combat_tuning.h"

#include <boost/test/unit_test.hpp>

namespace
{
	botlearn_event_t MakeEvent( int time, int actor, int token, int damage = 0 )
	{
		botlearn_event_t ev = {};
		ev.time = time;
		ev.actor = actor;
		ev.token = token;
		ev.damage = damage;
		ev.selfHealthArmor = 150;
		ev.enemyHealthArmor = 150;
		ev.selfForce = 100;
		ev.enemyForce = 100;
		ev.rangeBucket = 1;
		return ev;
	}

	struct LearningDatabase
	{
		sqlite3 *db = NULL;
		LearningDatabase(const char *path = ":memory:")
		{
			BOOST_REQUIRE_EQUAL(sqlite3_open_v2(path, &db,
				SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_URI, NULL), SQLITE_OK);
			Execute("CREATE TABLE LocalBotLearnedSequence(samples INTEGER);"
				"INSERT INTO LocalBotLearnedSequence VALUES(42);"
				"CREATE TABLE LocalBotLearnedEvidence(id INTEGER PRIMARY KEY, "
				"summary_id INTEGER, participant_key TEXT, session_id TEXT DEFAULT '');"
				"INSERT INTO LocalBotLearnedEvidence(summary_id,participant_key) VALUES(1,'human');"
				"CREATE TABLE LocalDuelTrackImport(source TEXT);"
				"INSERT INTO LocalDuelTrackImport VALUES('legacy');"
				"CREATE TABLE LocalAccount(id INTEGER PRIMARY KEY AUTOINCREMENT, value INTEGER);"
				"INSERT INTO LocalAccount VALUES(1,123);");
			for (const char *table : g_trackedDuelTableNames)
				Execute("CREATE TABLE " + std::string(table) +
					"(id INTEGER PRIMARY KEY, summary_id INTEGER, participant_key TEXT, session_id TEXT);"
					"INSERT INTO " + table + " VALUES(1,1,'human','old-session');");
		}
		~LearningDatabase()
		{
			BOOST_CHECK_EQUAL(sqlite3_close(db), SQLITE_OK);
		}
		void Execute(const std::string &sql)
		{
			BOOST_REQUIRE_EQUAL(sqlite3_exec(db, sql.c_str(), NULL, NULL, NULL), SQLITE_OK);
		}
		int Scalar(const char *sql)
		{
			sqlite3_stmt *stmt = NULL;
			BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db, sql, -1, &stmt, NULL), SQLITE_OK);
			BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
			const int value = sqlite3_column_int(stmt, 0);
			BOOST_REQUIRE_EQUAL(sqlite3_finalize(stmt), SQLITE_OK);
			return value;
		}
	};

	struct DrainJob
	{
		int stage = 0, cursor = 0, attempts = 0, completed = 0;
		sqlite3_int64 summaryId = 0;
		sqlite3 *db = NULL;
	};

	struct MotorDatabase : LearningDatabase
	{
		MotorDatabase()
		{
			Execute(g_botLearnMotorSchema);
			Execute("ALTER TABLE LocalDuelTrackSummary ADD capture_version INTEGER DEFAULT 14;"
				"ALTER TABLE LocalDuelTrackParticipant ADD participant_kind INTEGER DEFAULT 1;"
				"ALTER TABLE LocalDuelTrackParticipant ADD event_dropped INTEGER DEFAULT 0;"
				"ALTER TABLE LocalDuelTrackParticipant ADD motor_extracted INTEGER DEFAULT 0;"
				"DELETE FROM LocalDuelTrackEvent;"
				"ALTER TABLE LocalDuelTrackEvent ADD event_type TEXT;"
				"ALTER TABLE LocalDuelTrackEvent ADD command_time INTEGER;"
				"ALTER TABLE LocalDuelTrackEvent ADD command_msec INTEGER DEFAULT 33;"
				"ALTER TABLE LocalDuelTrackEvent ADD buttons INTEGER DEFAULT 0;"
				"ALTER TABLE LocalDuelTrackEvent ADD command_yaw REAL DEFAULT 0;"
				"ALTER TABLE LocalDuelTrackEvent ADD command_pitch REAL DEFAULT 0;"
				"ALTER TABLE LocalDuelTrackEvent ADD span_id INTEGER DEFAULT 1;"
				"ALTER TABLE LocalDuelTrackEvent ADD span_kind INTEGER DEFAULT 2;"
				"ALTER TABLE LocalDuelTrackEvent ADD learned_context INTEGER DEFAULT 123;"
				"ALTER TABLE LocalDuelTrackEvent ADD saber_stance INTEGER DEFAULT 2;"
				"ALTER TABLE LocalDuelTrackEvent ADD amount INTEGER DEFAULT 3;"
				"ALTER TABLE LocalDuelTrackEvent ADD damage_source INTEGER DEFAULT 0;"
				"ALTER TABLE LocalDuelTrackEvent ADD damage_attacker_key TEXT DEFAULT 'enemy';"
				"ALTER TABLE LocalDuelTrackEvent ADD opponent_key TEXT DEFAULT 'enemy';"
				"ALTER TABLE LocalDuelTrackEvent ADD span_outcome INTEGER DEFAULT 1;"
				"ALTER TABLE LocalDuelTrackEvent ADD duel_start_time INTEGER DEFAULT 10;"
				"ALTER TABLE LocalDuelTrackEvent ADD event_index INTEGER;"
				"ALTER TABLE LocalDuelTrackEvent ADD event_capture_version INTEGER DEFAULT 14;"
				"ALTER TABLE LocalDuelTrackEvent ADD command_source INTEGER DEFAULT 1;"
				"INSERT INTO LocalDuelTrackEvent(summary_id,participant_key,session_id,event_index,"
				"event_type,command_time,buttons,command_yaw,amount,damage_source) VALUES"
				"(1,'human','old-session',1,'command_sample',1000,0,358,3,0),"
				"(1,'human','old-session',2,'command_sample',1033,128,359,3,0),"
				"(1,'human','old-session',3,'command_sample',1066,128,0,3,0),"
				"(1,'human','old-session',4,'command_sample',1099,128,1,3,0),"
				"(1,'human','old-session',5,'command_sample',1132,0,2,3,0),"
				"(1,'human','old-session',6,'damage_dealt',1132,0,2,30,7),"
				"(1,'human','old-session',7,'damage',1132,0,2,10,7),"
				"(1,'human','old-session',8,'span_end',1132,0,2,20,7);");
		}
	};

	int ProgressDrainStep(void *data)
	{
		DrainJob *job = static_cast<DrainJob *>(data);
		job->attempts++;
		job->cursor++;
		return 1;
	}

	int SQLiteDrainStep(void *data)
	{
		DrainJob *job = static_cast<DrainJob *>(data);
		job->attempts++;
		const int status = G_BeginTrackedPersistTransaction(job->db);
		if (G_TrackedPersistRetryable(status))
			return 1;
		BOOST_REQUIRE_EQUAL(status, SQLITE_OK);
		BOOST_REQUIRE_EQUAL(sqlite3_exec(job->db, "INSERT INTO LocalDuelTrackSummary(id) VALUES(2)",
			NULL, NULL, NULL), SQLITE_OK);
		job->stage = 1;
		job->summaryId = 2;
		BOOST_REQUIRE_EQUAL(G_FinishTrackedPersistTransaction(job->db, SQLITE_OK,
			&job->stage, &job->cursor, &job->summaryId, 0, 0, 0), SQLITE_OK);
		job->completed = 1;
		return 0;
	}

	int drainTestClock;
	int DrainTestMilliseconds()
	{
		return drainTestClock++;
	}
}

BOOST_AUTO_TEST_SUITE( bot_learning )

BOOST_AUTO_TEST_CASE( opponent_patterns_are_bounded_recent_and_target_specific )
{
	botlearn_opponent_pattern_t pattern = {};
	BotLearn_PatternResetTarget(&pattern, 3, 100, 1, 2);
	BotLearn_PatternObserve(&pattern, BOTLEARN_TOK_THROW, 1000, 900);
	BotLearn_PatternObserve(&pattern, BOTLEARN_TOK_THROW, 1000, 900);
	BotLearn_PatternObserve(&pattern, BOTLEARN_TOK_THROW, 2000, 2000);
	BotLearn_PatternObserve(&pattern, BOTLEARN_TOK_THROW, 3000, 1700);
	BOOST_CHECK_EQUAL(BotLearn_PatternCount(&pattern, BOTLEARN_TOK_THROW, 3000, 0), 3);
	BOOST_CHECK_EQUAL(BotLearn_PatternCount(&pattern, BOTLEARN_TOK_THROW, 3000, 1), 1);
	BOOST_CHECK_EQUAL(BotLearn_PatternCount(&pattern, BOTLEARN_TOK_THROW, 9001, 0), 2);
	BOOST_CHECK_EQUAL(BotLearn_PatternCount(&pattern, BOTLEARN_TOK_THROW, 999, 0), 0);
	for (int i = 0; i < BOTLEARN_OPPONENT_PATTERN_SLOTS; ++i)
		BotLearn_PatternObserve(&pattern, BOTLEARN_TOK_SWING, 4000 + i * 100, 0);
	BOOST_CHECK_EQUAL(BotLearn_PatternCount(&pattern, BOTLEARN_TOK_THROW, 5000, 0), 0);
	BOOST_CHECK_EQUAL(BotLearn_PatternCount(&pattern, BOTLEARN_TOK_SWING, 5000, 0),
		BOTLEARN_OPPONENT_PATTERN_SLOTS);
	BotLearn_PatternResetTarget(&pattern, 3, 100, 1, 2);
	BOOST_CHECK_EQUAL(BotLearn_PatternCount(&pattern, BOTLEARN_TOK_SWING, 5000, 0),
		BOTLEARN_OPPONENT_PATTERN_SLOTS);
	BotLearn_PatternResetTarget(&pattern, 3, 100, 2, 2);
	BOOST_CHECK_EQUAL(BotLearn_PatternCount(&pattern, BOTLEARN_TOK_SWING, 5000, 0), 0);
}

BOOST_AUTO_TEST_CASE( priority_export_preserves_unknown_and_human_duels )
{
	sqlite3 *db = NULL;
	sqlite3_stmt *stmt = NULL;
	BOOST_REQUIRE_EQUAL(sqlite3_open(":memory:", &db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db,
		"ATTACH ':memory:' AS priority_rating;"
		"CREATE TABLE priority_rating.LocalDuel(type INTEGER,winner TEXT,loser TEXT,"
		"winner_elo REAL,loser_elo REAL,end_time INTEGER);"
		"INSERT INTO priority_rating.LocalDuel VALUES"
		"(0,'low','bot',1050,1000,1),(0,'low','bot',1040,1000,2),(0,'low','bot',1030,1000,3),"
		"(0,'high','bot',1250,1000,1),(0,'high','bot',1260,1000,2),(0,'high','bot',1270,1000,3),"
		"(0,'new','bot',900,1000,1),(0,'new','bot',900,1000,2);"
		"CREATE TABLE LocalDuelTrackSummary(id INTEGER PRIMARY KEY,type INTEGER,source_context TEXT);"
		"INSERT INTO LocalDuelTrackSummary VALUES"
		"(1,0,'duel'),(2,0,'duel'),(3,0,'duel'),(4,0,'duel'),(5,0,'duel'),(6,0,'arcade');"
		"CREATE TABLE LocalDuelTrackParticipant(summary_id INTEGER,participant_key TEXT,participant_kind INTEGER,elo_key TEXT);"
		"INSERT INTO LocalDuelTrackParticipant VALUES"
		"(1,'user:low',1,'low'),(1,'bot:x',0,'bot'),"
		"(2,'user:high',1,'high'),(2,'bot:x',0,'bot'),"
		"(3,'user:new',1,'new'),(3,'bot:x',0,'bot'),"
		"(4,'user:low',1,'low'),(4,'user:high',1,'high'),"
		"(5,'user:iceman',1,''),(5,'bot:x',0,'bot'),"
		"(6,'user:low',1,'low'),(6,'bot:x',0,'bot');"
		"CREATE TABLE LocalDuelTrackEvent(summary_id INTEGER,participant_key TEXT,rel_time INTEGER,event_index INTEGER,event_type TEXT);"
		"INSERT INTO LocalDuelTrackEvent VALUES(2,'user:high',10,1,'command_sample'),"
		"(2,'user:high',10,2,'damage'),(1,'user:low',10,1,'command_sample');"
		"CREATE TABLE LocalDuelTrackGeometry(summary_id INTEGER,participant_key TEXT,rel_time INTEGER,event_index INTEGER);"
		"INSERT INTO LocalDuelTrackGeometry VALUES(2,'user:high',10,1),(2,'user:high',10,2),"
		"(1,'user:low',10,1);",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(G_DuelExportSelect(db, 0, 1100, "iceman"), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT group_concat(id,',') FROM (SELECT id FROM duel_export_selection ORDER BY id)",
		-1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0)), "2,3,4,6");
	BOOST_REQUIRE_EQUAL(sqlite3_finalize(stmt), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(G_DuelExportSelectCommands(db), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db, "SELECT count(*) FROM duel_export_commands", -1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 1);
	BOOST_REQUIRE_EQUAL(sqlite3_finalize(stmt), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db,
		"SELECT count(*) FROM LocalDuelTrackGeometry g WHERE summary_id IN "
		"(SELECT id FROM duel_export_selection) AND NOT EXISTS "
		"(SELECT 1 FROM duel_export_commands c WHERE c.summary_id=g.summary_id "
		"AND c.participant_key=g.participant_key AND c.rel_time=g.rel_time AND c.event_index=g.event_index)",
		-1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 1);
	BOOST_REQUIRE_EQUAL(sqlite3_finalize(stmt), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(db, "DROP TABLE duel_export_selection; DROP TABLE duel_export_commands;",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(G_DuelExportSelect(db, 3, 0, ""), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_prepare_v2(db, "SELECT count(*) FROM duel_export_selection", -1, &stmt, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_step(stmt), SQLITE_ROW);
	BOOST_CHECK_EQUAL(sqlite3_column_int(stmt, 0), 3);
	BOOST_REQUIRE_EQUAL(sqlite3_finalize(stmt), SQLITE_OK);
	BOOST_CHECK_EQUAL(sqlite3_close(db), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(resolved_motor_evidence_requires_complete_short_holds_and_repeated_examples)
{
	botlearn_motor_provenance_t aggregate = {
		BOTLEARN_MOTOR_ATTRIBUTION_AGGREGATE, BOTLEARN_COMMAND_SOURCE_HUMAN, 0, NULL, 12, 3
	};
	botlearn_motor_provenance_t namedParticipant = {
		BOTLEARN_MOTOR_ATTRIBUTION_PARTICIPANT, BOTLEARN_COMMAND_SOURCE_HUMAN, 42, "human-key", 4, 1
	};
	BOOST_CHECK_EQUAL(BotLearn_CommandSpanTransition(0, 0), 0);
	BOOST_CHECK_EQUAL(BotLearn_CommandSpanTransition(0, 1), BOTLEARN_SPAN_OPEN);
	BOOST_CHECK_EQUAL(BotLearn_CommandSpanTransition(1, 1), 0);
	BOOST_CHECK_EQUAL(BotLearn_CommandSpanTransition(1, 0), BOTLEARN_SPAN_CLOSE);
	BOOST_CHECK_EQUAL(BotLearn_CommandSpanTransition(1, 2),
		BOTLEARN_SPAN_CLOSE | BOTLEARN_SPAN_OPEN);
	BOOST_CHECK_EQUAL(BotLearn_MotorHoldEvidence(100, 180, 5, 1, 1,
		BOTLEARN_COMMAND_SOURCE_HUMAN), 80);
	BOOST_CHECK_EQUAL(BotLearn_ThrowHoldEvidence(100, 180, 5, 1, 1,
		BOTLEARN_COMMAND_SOURCE_HUMAN), 80);
	BOOST_CHECK_EQUAL(BotLearn_MotorHoldEvidence(100, 180, 2, 1, 1,
		BOTLEARN_COMMAND_SOURCE_HUMAN), 0);
	BOOST_CHECK_EQUAL(BotLearn_MotorHoldEvidence(100, 180, 5, 0, 1,
		BOTLEARN_COMMAND_SOURCE_HUMAN), 0);
	BOOST_CHECK_EQUAL(BotLearn_MotorHoldEvidence(100, 180, 5, 1, 0,
		BOTLEARN_COMMAND_SOURCE_HUMAN), 0);
	BOOST_CHECK_EQUAL(BotLearn_MotorHoldEvidence(100, 3101, 20, 1, 1,
		BOTLEARN_COMMAND_SOURCE_HUMAN), 0);
	BOOST_CHECK_EQUAL(BotLearn_MotorHoldEvidence(100, 180, 5, 1, 1,
		BOTLEARN_COMMAND_SOURCE_BOT), 0);
	BOOST_CHECK(BotLearn_MotorProvenanceValid(&aggregate));
	BOOST_CHECK_EQUAL(std::string(BotLearn_MotorAttributionName(aggregate.attribution)), "aggregate");
	BOOST_CHECK(BotLearn_MotorPreferenceSupported(&aggregate, 3, 5));
	BOOST_CHECK(BotLearn_ThrowAimPreferenceSupported(&aggregate, 3, 5));
	BOOST_CHECK(BotLearn_ThrowAimStepEvidence(30.0f, -10.0f, 20));
	BOOST_CHECK(!BotLearn_ThrowAimStepEvidence(46.0f, 0.0f, 20));
	BOOST_CHECK(!BotLearn_ThrowAimStepEvidence(0.0f, 31.0f, 20));
	BOOST_CHECK(!BotLearn_ThrowAimStepEvidence(0.0f, 0.0f, 101));
	BOOST_CHECK(!BotLearn_ThrowAimStepEvidence(std::numeric_limits<float>::quiet_NaN(), 0, 20));
	BOOST_CHECK(!BotLearn_MotorPreferenceSupported(&aggregate, 2, 5));
	BOOST_CHECK(!BotLearn_MotorPreferenceSupported(&aggregate, 3, 4));
	BOOST_CHECK(!BotLearn_MotorPreferenceSupported(&aggregate, 6, 5));
	BOOST_CHECK(!BotLearn_ThrowAimPreferenceSupported(&aggregate, 2, 5));
	BOOST_CHECK(BotLearn_MotorProvenanceValid(&namedParticipant));
	BOOST_CHECK(!BotLearn_MotorPreferenceSupported(&namedParticipant, 3, 5));
	aggregate.participantKey = "unknown";
	BOOST_CHECK(!BotLearn_MotorProvenanceValid(&aggregate));
	aggregate.participantKey = NULL;
	aggregate.commandSource = BOTLEARN_COMMAND_SOURCE_BOT;
	BOOST_CHECK(!BotLearn_MotorProvenanceValid(&aggregate));
}

BOOST_AUTO_TEST_CASE(command_motor_holds_preserve_launch_edges_release_and_yaw_wrap)
{
	botlearn_motor_hold_t hold = {};
	botlearn_command_sample_t previous = {1000, 33, 0, 0, 0, 123, 2, 3, 179, 0};
	botlearn_command_sample_t sample = previous;
	for (int i = 1; i <= 4; ++i)
	{
		sample.time = 1000 + i * 33;
		sample.buttons = 128;
		sample.kind = i > 1 ? BOTLEARN_SPAN_KIND_THROW : BOTLEARN_SPAN_KIND_SABER;
		sample.span = i > 1 ? 5 : 4;
		sample.yaw = i == 1 ? -179 : -179 + (i - 1) * 2;
		BotLearn_MotorCommand(&hold, &sample, &previous, 128, BOTLEARN_SPAN_KIND_THROW);
		previous = sample;
	}
	sample.time += 33;
	sample.buttons = 0;
	BotLearn_MotorCommand(&hold, &sample, &previous, 128, BOTLEARN_SPAN_KIND_THROW);
	BOOST_REQUIRE(hold.eligible && hold.released);
	BOOST_CHECK_EQUAL(hold.span, 5);
	BOOST_CHECK_EQUAL(hold.commands, 4);
	BOOST_CHECK_CLOSE(hold.yawSum, 8.0f, 0.001f);
	BOOST_CHECK_EQUAL(BotLearn_ThrowHoldEvidence(hold.start, hold.end, hold.commands,
		hold.eligible, hold.released, BOTLEARN_COMMAND_SOURCE_HUMAN), 132);
	BOOST_CHECK_EQUAL(BotLearn_ThrowHoldEvidence(0, 4500, 100, 1, 1,
		BOTLEARN_COMMAND_SOURCE_HUMAN), 4500);
	BOOST_CHECK_EQUAL(BotLearn_ThrowHoldEvidence(0, 6001, 100, 1, 1,
		BOTLEARN_COMMAND_SOURCE_HUMAN), 0);
	previous = sample;
	sample.time += 66;
	BotLearn_MotorCommand(&hold, &sample, &previous, 128, BOTLEARN_SPAN_KIND_THROW);
	BOOST_CHECK(!hold.eligible);
}

BOOST_AUTO_TEST_CASE(command_motor_holds_reject_unknown_press_edges_gaps_and_changed_spans)
{
	botlearn_motor_hold_t hold = {};
	botlearn_command_sample_t sample = {1033, 33, 128, 1,
		BOTLEARN_SPAN_KIND_THROW, 123, 2, 3, 0, 0};
	BotLearn_MotorCommand(&hold, &sample, NULL, 128, BOTLEARN_SPAN_KIND_THROW);
	BOOST_CHECK(!hold.eligible);
	botlearn_command_sample_t previous = sample;
	previous.time = 1000;
	previous.buttons = 0;
	BotLearn_MotorCommand(&hold, &sample, &previous, 128, BOTLEARN_SPAN_KIND_THROW);
	BOOST_REQUIRE(hold.eligible);
	previous = sample;
	sample.time += 66;
	BotLearn_MotorCommand(&hold, &sample, &previous, 128, BOTLEARN_SPAN_KIND_THROW);
	BOOST_CHECK(!hold.eligible);
	hold = {};
	previous.time = 1000;
	previous.buttons = 0;
	sample.time = 1033;
	BotLearn_MotorCommand(&hold, &sample, &previous, 128, BOTLEARN_SPAN_KIND_THROW);
	previous = sample;
	sample.time += 33;
	sample.span = 2;
	BotLearn_MotorCommand(&hold, &sample, &previous, 128, BOTLEARN_SPAN_KIND_THROW);
	BOOST_CHECK(!hold.eligible);
}

BOOST_AUTO_TEST_CASE(motor_preferences_require_success_diversity_and_bounded_influence)
{
	BOOST_CHECK(BotLearn_MotorPreferenceReliable(5, 3, 3));
	BOOST_CHECK(!BotLearn_MotorPreferenceReliable(10, 3, 3));
	BOOST_CHECK(!BotLearn_MotorPreferenceReliable(5, 3, 2));
	BOOST_CHECK(!BotLearn_MotorPreferenceReliable(0, 0, 3));
	BOOST_CHECK_EQUAL(BotLearn_MotorHoldExtension(1500, 6000, 1), 1750);
	BOOST_CHECK_EQUAL(BotLearn_MotorHoldExtension(1500, 1200, 1), 1500);
	BOOST_CHECK_EQUAL(BotLearn_MotorHoldExtension(1500, 6000, 0), 1500);
	BOOST_CHECK_CLOSE(BotLearn_MotorStrength(1, 0, 10), 0.5f, 0.001f);
	BOOST_CHECK_EQUAL(BotLearn_MotorStrength(0, 100, 10), 0.0f);
	BOOST_CHECK_EQUAL(BotLearn_MotorStrength(1, 100, 2), 0.0f);
	BOOST_CHECK_CLOSE(BotLearn_MotorRate(360, 1000, 1), 432.0f, 0.001f);
	BOOST_CHECK_CLOSE(BotLearn_MotorRate(360, 0, 1), 288.0f, 0.001f);
	BOOST_CHECK_EQUAL(BotLearn_MotorRate(360, 0, 0), 360.0f);
}

BOOST_AUTO_TEST_CASE(motor_evidence_survives_duel_cleanup_but_respects_learning_reset)
{
	LearningDatabase database;
	database.Execute(g_botLearnMotorSchema);
	database.Execute("ALTER TABLE LocalDuelTrackParticipant ADD motor_extracted INTEGER DEFAULT 0;"
		"INSERT INTO LocalBotLearnedMotor(session_id,duel_start,summary_id,participant_key,span_id,kind)"
		"VALUES('session',10,1,'human',1,2);");
	int rows = 0;
	BOOST_REQUIRE_EQUAL(G_ResetTrackingTables(database.db, 0, &rows), SQLITE_OK);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedMotor"), 1);
	database.Execute("INSERT OR IGNORE INTO LocalBotLearnedMotor(session_id,duel_start,summary_id,"
		"participant_key,span_id,kind) VALUES('session',10,1,'human',1,2);"
		"INSERT INTO LocalBotLearnedMotor(session_id,duel_start,summary_id,participant_key,span_id,kind)"
		"VALUES('session',11,1,'human',1,2);"
		"INSERT INTO LocalDuelTrackParticipant(id,motor_extracted) VALUES(1,0);");
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedMotor"), 2);
	BOOST_REQUIRE_EQUAL(G_ResetTrackingTables(database.db, 1, &rows), SQLITE_OK);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedMotor"), 0);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT motor_extracted FROM LocalDuelTrackParticipant"), 1);
}

BOOST_AUTO_TEST_CASE(duel_compaction_drops_old_raw_rows_and_keeps_learning)
{
	LearningDatabase database;
	database.Execute("INSERT INTO LocalDuelTrackSummary VALUES(2,2,'human','s2');"
		"INSERT INTO LocalDuelTrackEvent VALUES(2,2,'human','s2');"
		"INSERT INTO LocalDuelTrackEvent VALUES(3,2,'human','s2');"
		"INSERT INTO LocalDuelTrackGeometry VALUES(2,2,'human','s2');");
	int events = 0, geometry = 0;
	BOOST_REQUIRE_EQUAL(G_CompactDuelTrackTables(database.db, 1, 1, &events, &geometry), SQLITE_OK);
	BOOST_CHECK_EQUAL(events, 1);
	BOOST_CHECK_EQUAL(geometry, 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackEvent"), 3);
	BOOST_REQUIRE_EQUAL(G_CompactDuelTrackTables(database.db, 1, 0, &events, &geometry), SQLITE_OK);
	BOOST_CHECK_EQUAL(events, 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackEvent WHERE summary_id=2"), 2);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackGeometry"), 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackSummary"), 2);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackAggregate"), 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedSequence"), 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedEvidence WHERE session_id='old-session'"), 1);
	BOOST_REQUIRE_EQUAL(G_CompactDuelTrackTables(database.db, 0, 0, &events, &geometry), SQLITE_OK);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackEvent"), 0);
}

BOOST_AUTO_TEST_CASE(motor_extraction_reconstructs_real_sql_rows_and_is_idempotent)
{
	MotorDatabase database;
	int loaded = 0;
	BOOST_REQUIRE_EQUAL(G_ExtractLearnedMotor(database.db, 64, 1, 128, 7, &loaded), SQLITE_OK);
	BOOST_CHECK_EQUAL(loaded, 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT hold_ms FROM LocalBotLearnedMotor"), 99);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT net_damage FROM LocalBotLearnedMotor"), 20);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT CAST(yaw_rate AS INTEGER) FROM LocalBotLearnedMotor"), 30);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT motor_extracted FROM LocalDuelTrackParticipant"), 1);
	BOOST_REQUIRE_EQUAL(G_ExtractLearnedMotor(database.db, 64, 1, 128, 7, &loaded), SQLITE_OK);
	BOOST_CHECK_EQUAL(loaded, 0);
	int rows = 0;
	BOOST_REQUIRE_EQUAL(G_ResetTrackingTables(database.db, 1, &rows), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(G_ExtractLearnedMotor(database.db, 64, 1, 128, 7, &loaded), SQLITE_OK);
	BOOST_CHECK_EQUAL(loaded, 0);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedMotor"), 0);
}

BOOST_AUTO_TEST_CASE(motor_extraction_rejects_lost_or_legacy_commands_and_rolls_back_errors)
{
	MotorDatabase database;
	int loaded = 0;
	database.Execute("UPDATE LocalDuelTrackParticipant SET event_dropped=1");
	BOOST_REQUIRE_EQUAL(G_ExtractLearnedMotor(database.db, 64, 1, 128, 7, &loaded), SQLITE_OK);
	BOOST_CHECK_EQUAL(loaded, 0);
	database.Execute("UPDATE LocalDuelTrackParticipant SET event_dropped=0;"
		"UPDATE LocalDuelTrackSummary SET capture_version=13");
	BOOST_REQUIRE_EQUAL(G_ExtractLearnedMotor(database.db, 64, 1, 128, 7, &loaded), SQLITE_OK);
	BOOST_CHECK_EQUAL(loaded, 0);
	database.Execute("UPDATE LocalDuelTrackSummary SET capture_version=14;"
		"CREATE TRIGGER deny_motor BEFORE INSERT ON LocalBotLearnedMotor "
		"BEGIN SELECT RAISE(ABORT,'test failure'); END");
	BOOST_CHECK_NE(G_ExtractLearnedMotor(database.db, 64, 1, 128, 7, &loaded), SQLITE_OK);
	BOOST_CHECK_EQUAL(loaded, 0);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT motor_extracted FROM LocalDuelTrackParticipant"), 0);
	BOOST_CHECK_EQUAL(sqlite3_get_autocommit(database.db), 1);
	database.Execute("DROP TRIGGER deny_motor");
	BOOST_REQUIRE_EQUAL(G_ExtractLearnedMotor(database.db, 64, 1, 128, 7, &loaded), SQLITE_OK);
	BOOST_CHECK_EQUAL(loaded, 1);
}

BOOST_AUTO_TEST_CASE(motor_extraction_failure_keeps_the_sqlite_cause_after_rollback)
{
	/* An older database without the motor columns (never migrated) must report why. */
	LearningDatabase database;
	int loaded = 0;
	database.Execute(g_botLearnMotorSchema);
	BOOST_CHECK_EQUAL(G_ExtractLearnedMotor(database.db, -1, 1, 128, 7, &loaded), SQLITE_ERROR);
	BOOST_CHECK_EQUAL(sqlite3_get_autocommit(database.db), 1);
	BOOST_CHECK(std::string(G_ExtractLearnedMotorError()).find("no such column") != std::string::npos);
	BOOST_CHECK_EQUAL(std::string(sqlite3_errmsg(database.db)), "not an error");
}

BOOST_AUTO_TEST_CASE(motor_extraction_advances_past_the_latest_batch)
{
	MotorDatabase database;
	database.Execute("WITH RECURSIVE n(x) AS (SELECT 2 UNION ALL SELECT x+1 FROM n WHERE x<65)"
		"INSERT INTO LocalDuelTrackSummary(id,capture_version) SELECT x,14 FROM n;"
		"INSERT INTO LocalDuelTrackParticipant(id,summary_id,participant_key)"
		"SELECT id,id,'human' FROM LocalDuelTrackSummary WHERE id>1;");
	int loaded = 0;
	BOOST_REQUIRE_EQUAL(G_ExtractLearnedMotor(database.db, 64, 1, 128, 7, &loaded), SQLITE_OK);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT SUM(motor_extracted) FROM LocalDuelTrackParticipant"), 64);
	BOOST_CHECK_EQUAL(loaded, 0);
	BOOST_REQUIRE_EQUAL(G_ExtractLearnedMotor(database.db, 64, 1, 128, 7, &loaded), SQLITE_OK);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT SUM(motor_extracted) FROM LocalDuelTrackParticipant"), 65);
	BOOST_CHECK_EQUAL(loaded, 1);
}

BOOST_AUTO_TEST_CASE(motor_extraction_retains_negative_outcomes_and_rejects_missing_release)
{
	MotorDatabase database;
	database.Execute("UPDATE LocalDuelTrackEvent SET amount=5 WHERE event_type='damage_dealt'");
	int loaded = 0;
	BOOST_REQUIRE_EQUAL(G_ExtractLearnedMotor(database.db, -1, 1, 128, 7, &loaded), SQLITE_OK);
	BOOST_CHECK_EQUAL(loaded, 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT net_damage FROM LocalBotLearnedMotor"), -5);
	database.Execute("DELETE FROM LocalBotLearnedMotor;"
		"UPDATE LocalDuelTrackParticipant SET motor_extracted=0;"
		"DELETE FROM LocalDuelTrackEvent WHERE event_index=5");
	BOOST_REQUIRE_EQUAL(G_ExtractLearnedMotor(database.db, -1, 1, 128, 7, &loaded), SQLITE_OK);
	BOOST_CHECK_EQUAL(loaded, 0);
}

BOOST_AUTO_TEST_CASE(duel_reset_preserves_learning_and_distinguishes_reused_summary_ids)
{
	LearningDatabase database;
	int rows = -1;
	BOOST_REQUIRE_EQUAL(G_ResetTrackingTables(database.db, 0, &rows), SQLITE_OK);
	database.Execute("VACUUM;");
	BOOST_CHECK_EQUAL(rows, 5);
	for (const char *table : g_trackedDuelTableNames)
		BOOST_CHECK_EQUAL(database.Scalar(("SELECT COUNT(*) FROM " + std::string(table)).c_str()), 0);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT samples FROM LocalBotLearnedSequence"), 42);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedEvidence WHERE id=1 "
		"AND summary_id=1 AND session_id='old-session'"), 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackImport"), 0);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT value FROM LocalAccount"), 123);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT seq FROM sqlite_sequence WHERE name='LocalAccount'"), 1);
	database.Execute("INSERT INTO LocalDuelTrackSummary VALUES(1,1,'human','new-session');"
		"INSERT INTO LocalDuelTrackEvent VALUES(1,1,'human','new-session');"
		"INSERT INTO LocalBotLearnedEvidence(summary_id,participant_key,session_id) "
		"VALUES(1,'human','new-session');");
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(DISTINCT id) FROM LocalBotLearnedEvidence"), 2);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(DISTINCT session_id) FROM LocalBotLearnedEvidence"), 2);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT id FROM LocalBotLearnedEvidence WHERE session_id='new-session'"), 2);
	BOOST_REQUIRE_EQUAL(G_ResetTrackingTables(database.db, 0, &rows), SQLITE_OK);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(DISTINCT session_id) FROM LocalBotLearnedEvidence"), 2);
}

BOOST_AUTO_TEST_CASE(legacy_learning_evidence_gets_stable_provenance_without_events)
{
	LearningDatabase database;
	database.Execute("DELETE FROM LocalDuelTrackEvent;"
		"INSERT INTO LocalBotLearnedEvidence(summary_id,participant_key) VALUES(2,'other');");
	int rows;
	BOOST_REQUIRE_EQUAL(G_ResetTrackingTables(database.db, 0, &rows), SQLITE_OK);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedEvidence "
		"WHERE session_id='legacy:' || summary_id"), 2);
	BOOST_REQUIRE_EQUAL(G_ResetTrackingTables(database.db, 0, &rows), SQLITE_OK);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(DISTINCT session_id) FROM LocalBotLearnedEvidence"), 2);
}

BOOST_AUTO_TEST_CASE(explicit_learning_reset_clears_only_learning_tables)
{
	LearningDatabase database;
	int rows = -1;
	BOOST_REQUIRE_EQUAL(G_ResetTrackingTables(database.db, 1, &rows), SQLITE_OK);
	BOOST_CHECK_EQUAL(rows, 2);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedSequence"), 0);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedEvidence"), 0);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT value FROM LocalAccount"), 123);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackImport"), 1);
	for (const char *table : g_trackedDuelTableNames)
		BOOST_CHECK_EQUAL(database.Scalar(("SELECT COUNT(*) FROM " + std::string(table)).c_str()), 1);
	BOOST_REQUIRE_EQUAL(G_ResetTrackingTables(database.db, 1, &rows), SQLITE_OK);
	BOOST_CHECK_EQUAL(rows, 0);
}

BOOST_AUTO_TEST_CASE(learning_reset_rolls_back_both_tables_on_failure)
{
	LearningDatabase database;
	database.Execute("CREATE TRIGGER deny_evidence_reset BEFORE DELETE ON LocalBotLearnedEvidence "
		"BEGIN SELECT RAISE(ABORT,'test failure'); END;");
	int rows = -1;
	BOOST_CHECK_NE(G_ResetTrackingTables(database.db, 1, &rows), SQLITE_OK);
	BOOST_CHECK_EQUAL(rows, 0);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT samples FROM LocalBotLearnedSequence"), 42);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedEvidence"), 1);
	BOOST_CHECK(sqlite3_get_autocommit(database.db));
}

BOOST_AUTO_TEST_CASE(duel_reset_rolls_back_tracking_and_provenance_on_failure)
{
	LearningDatabase database;
	database.Execute("CREATE TRIGGER deny_event_reset BEFORE DELETE ON LocalDuelTrackEvent "
		"BEGIN SELECT RAISE(ABORT,'test failure'); END;");
	int rows = -1;
	BOOST_CHECK_NE(G_ResetTrackingTables(database.db, 0, &rows), SQLITE_OK);
	BOOST_CHECK_EQUAL(rows, 0);
	for (const char *table : g_trackedDuelTableNames)
		BOOST_CHECK_EQUAL(database.Scalar(("SELECT COUNT(*) FROM " + std::string(table)).c_str()), 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedEvidence WHERE session_id=''"), 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT samples FROM LocalBotLearnedSequence"), 42);
}

BOOST_AUTO_TEST_CASE(reset_refuses_to_interfere_with_an_existing_transaction)
{
	LearningDatabase database;
	database.Execute("BEGIN IMMEDIATE; UPDATE LocalBotLearnedSequence SET samples=43;");
	int rows = -1;
	BOOST_CHECK_EQUAL(G_ResetTrackingTables(database.db, 1, &rows), SQLITE_BUSY);
	BOOST_CHECK_EQUAL(rows, 0);
	BOOST_CHECK(!sqlite3_get_autocommit(database.db));
	BOOST_CHECK_EQUAL(database.Scalar("SELECT samples FROM LocalBotLearnedSequence"), 43);
	database.Execute("ROLLBACK;");
	BOOST_CHECK_EQUAL(database.Scalar("SELECT samples FROM LocalBotLearnedSequence"), 42);
}

BOOST_AUTO_TEST_CASE(learning_reset_handles_a_writer_lock_without_changing_data)
{
	sqlite3 *writer = NULL, *reset = NULL;
	const int flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_URI;
	const char *uri = "file:learning-reset-lock?mode=memory&cache=shared";
	BOOST_REQUIRE_EQUAL(sqlite3_open_v2(uri, &writer, flags, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_open_v2(uri, &reset, flags, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(writer,
		"CREATE TABLE LocalBotLearnedSequence(samples INTEGER);"
		"CREATE TABLE LocalBotLearnedEvidence(id INTEGER PRIMARY KEY);"
		"INSERT INTO LocalBotLearnedSequence VALUES(42);"
		"INSERT INTO LocalBotLearnedEvidence VALUES(1); BEGIN IMMEDIATE;",
		NULL, NULL, NULL), SQLITE_OK);
	int rows = -1;
	const int result = G_ResetTrackingTables(reset, 1, &rows);
	BOOST_CHECK(result == SQLITE_BUSY || result == SQLITE_LOCKED);
	BOOST_CHECK_EQUAL(rows, 0);
	BOOST_CHECK(sqlite3_get_autocommit(reset));
	BOOST_REQUIRE_EQUAL(sqlite3_exec(writer, "COMMIT", NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(G_ResetTrackingTables(reset, 1, &rows), SQLITE_OK);
	BOOST_CHECK_EQUAL(rows, 2);
	BOOST_CHECK_EQUAL(sqlite3_close(reset), SQLITE_OK);
	BOOST_CHECK_EQUAL(sqlite3_close(writer), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(pending_save_acquires_writer_lock_before_advancing_progress)
{
	const char *uri = "file:pending-save-writer?mode=memory&cache=shared";
	LearningDatabase database(uri);
	sqlite3 *writer = NULL;
	BOOST_REQUIRE_EQUAL(sqlite3_open_v2(uri, &writer,
		SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_URI, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(writer, "BEGIN IMMEDIATE", NULL, NULL, NULL), SQLITE_OK);
	const int status = G_BeginTrackedPersistTransaction(database.db);
	BOOST_CHECK(G_TrackedPersistRetryable(status));
	BOOST_CHECK(sqlite3_get_autocommit(database.db));
	BOOST_REQUIRE_EQUAL(sqlite3_exec(writer, "COMMIT", NULL, NULL, NULL), SQLITE_OK);
	int stage = 1, cursor = 0;
	sqlite3_int64 summaryId = 2;
	BOOST_REQUIRE_EQUAL(G_BeginTrackedPersistTransaction(database.db), SQLITE_OK);
	database.Execute("INSERT INTO LocalDuelTrackSummary(id) VALUES(2);");
	BOOST_REQUIRE_EQUAL(G_FinishTrackedPersistTransaction(database.db, SQLITE_OK,
		&stage, &cursor, &summaryId, 0, 0, 0), SQLITE_OK);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackSummary WHERE id=2"), 1);
	BOOST_CHECK_EQUAL(stage, 1);
	BOOST_CHECK_EQUAL(sqlite3_close(writer), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(pending_save_later_lock_failure_rolls_back_and_restores_retry_progress)
{
	const char *uri = "file:pending-save-stage?mode=memory&cache=shared";
	LearningDatabase database(uri);
	sqlite3 *reader = NULL;
	BOOST_REQUIRE_EQUAL(sqlite3_open_v2(uri, &reader,
		SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_URI, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(reader, "BEGIN; SELECT * FROM LocalBotLearnedEvidence",
		NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(G_BeginTrackedPersistTransaction(database.db), SQLITE_OK);
	database.Execute("INSERT INTO LocalDuelTrackSummary(id) VALUES(2);");
	int stage = 2, cursor = 200;
	sqlite3_int64 summaryId = 2;
	const int status = sqlite3_exec(database.db,
		"INSERT INTO LocalBotLearnedEvidence(summary_id,participant_key,session_id) "
		"VALUES(2,'human','retry-session')", NULL, NULL, NULL);
	BOOST_REQUIRE(G_TrackedPersistRetryable(status));
	BOOST_CHECK(G_TrackedPersistRetryable(G_FinishTrackedPersistTransaction(database.db, status,
		&stage, &cursor, &summaryId, 0, 0, 0)));
	BOOST_CHECK_EQUAL(stage, 0);
	BOOST_CHECK_EQUAL(cursor, 0);
	BOOST_CHECK_EQUAL(summaryId, 0);
	BOOST_CHECK(sqlite3_get_autocommit(database.db));
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackSummary WHERE id=2"), 0);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(reader, "COMMIT", NULL, NULL, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(G_BeginTrackedPersistTransaction(database.db), SQLITE_OK);
	database.Execute("INSERT INTO LocalDuelTrackSummary(id) VALUES(2);"
		"INSERT INTO LocalBotLearnedEvidence(summary_id,participant_key,session_id) "
		"VALUES(2,'human','retry-session');");
	stage = 2;
	cursor = 200;
	summaryId = 2;
	BOOST_REQUIRE_EQUAL(G_FinishTrackedPersistTransaction(database.db, SQLITE_OK,
		&stage, &cursor, &summaryId, 0, 0, 0), SQLITE_OK);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackSummary WHERE id=2"), 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedEvidence WHERE summary_id=2"), 1);
	BOOST_CHECK_EQUAL(stage, 2);
	BOOST_CHECK_EQUAL(cursor, 200);
	BOOST_CHECK_EQUAL(summaryId, 2);
	BOOST_CHECK_EQUAL(sqlite3_close(reader), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(pending_save_recognizes_extended_retryable_status_codes)
{
	BOOST_CHECK(G_TrackedPersistRetryable(SQLITE_BUSY | (1 << 8)));
	BOOST_CHECK(G_TrackedPersistRetryable(SQLITE_LOCKED | (1 << 8)));
	BOOST_CHECK(!G_TrackedPersistRetryable(SQLITE_CONSTRAINT));
}

BOOST_AUTO_TEST_CASE(blocked_drain_yields_after_one_attempt_and_retains_job_for_retry)
{
	const char *uri = "file:pending-save-drain?mode=memory&cache=shared";
	LearningDatabase database(uri);
	sqlite3 *writer = NULL;
	BOOST_REQUIRE_EQUAL(sqlite3_open_v2(uri, &writer,
		SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_URI, NULL), SQLITE_OK);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(writer, "BEGIN IMMEDIATE", NULL, NULL, NULL), SQLITE_OK);
	DrainJob job;
	job.db = database.db;
	BOOST_CHECK_EQUAL(G_DrainTrackedPersistJob(&job, SQLiteDrainStep,
		&job.stage, &job.cursor, &job.summaryId, 128, NULL, 0), 0);
	BOOST_CHECK_EQUAL(job.attempts, 1);
	BOOST_CHECK_EQUAL(job.completed, 0);
	BOOST_CHECK_EQUAL(job.stage, 0);
	BOOST_CHECK_EQUAL(job.cursor, 0);
	BOOST_CHECK_EQUAL(job.summaryId, 0);
	BOOST_REQUIRE_EQUAL(sqlite3_exec(writer, "COMMIT", NULL, NULL, NULL), SQLITE_OK);
	BOOST_CHECK_EQUAL(G_DrainTrackedPersistJob(&job, SQLiteDrainStep,
		&job.stage, &job.cursor, &job.summaryId, 128, NULL, 0), 1);
	BOOST_CHECK_EQUAL(job.attempts, 2);
	BOOST_CHECK_EQUAL(job.completed, 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackSummary WHERE id=2"), 1);
	BOOST_CHECK_EQUAL(sqlite3_close(writer), SQLITE_OK);
}

BOOST_AUTO_TEST_CASE(drain_step_budget_is_bounded_even_when_job_keeps_progressing)
{
	DrainJob job;
	BOOST_CHECK_EQUAL(G_DrainTrackedPersistJob(&job, ProgressDrainStep,
		&job.stage, &job.cursor, &job.summaryId, 4, NULL, 0), 0);
	BOOST_CHECK_EQUAL(job.attempts, 4);
	BOOST_CHECK_EQUAL(job.cursor, 4);
	BOOST_CHECK_EQUAL(job.completed, 0);
}

BOOST_AUTO_TEST_CASE(drain_wall_clock_budget_retains_unfinished_work)
{
	DrainJob job;
	drainTestClock = 0;
	BOOST_CHECK_EQUAL(G_DrainTrackedPersistJob(&job, ProgressDrainStep,
		&job.stage, &job.cursor, &job.summaryId, 128, DrainTestMilliseconds, 3), 0);
	BOOST_CHECK_EQUAL(job.attempts, 2);
	BOOST_CHECK_EQUAL(job.cursor, 2);
	BOOST_CHECK_EQUAL(job.completed, 0);
}

BOOST_AUTO_TEST_CASE(full_queue_never_reuses_an_existing_job_slot)
{
	BOOST_CHECK_EQUAL(G_TrackedPersistQueueSlot(3, 8, 8), -1);
	BOOST_CHECK_EQUAL(G_TrackedPersistQueueSlot(3, 9, 8), -1);
	BOOST_CHECK_EQUAL(G_TrackedPersistQueueSlot(3, 7, 8), 2);
	BOOST_CHECK_EQUAL(G_TrackedPersistQueueSlot(3, 0, 8), 3);
	BOOST_CHECK_EQUAL(G_TrackedPersistQueueSlot(3, 0, 0), -1);
}

BOOST_AUTO_TEST_CASE(terminal_snapshot_cleanup_releases_both_buffers_without_changing_learning)
{
	LearningDatabase database;
	struct Snapshot {
		int stage;
		char *winnerEvents, *loserEvents;
	} job = { 5, static_cast<char *>(malloc(64)), static_cast<char *>(malloc(128)) };
	BOOST_REQUIRE(job.winnerEvents != NULL);
	BOOST_REQUIRE(job.loserEvents != NULL);
	memset(job.winnerEvents, 1, 64);
	memset(job.loserEvents, 2, 128);
	G_ReleaseTrackedPersistSnapshots(&job, sizeof(job), job.winnerEvents, job.loserEvents);
	BOOST_CHECK_EQUAL(job.stage, 0);
	BOOST_CHECK(job.winnerEvents == NULL);
	BOOST_CHECK(job.loserEvents == NULL);
	G_ReleaseTrackedPersistSnapshots(&job, sizeof(job), job.winnerEvents, job.loserEvents);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT samples FROM LocalBotLearnedSequence"), 42);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalBotLearnedEvidence"), 1);
	BOOST_CHECK_EQUAL(database.Scalar("SELECT COUNT(*) FROM LocalDuelTrackSummary"), 1);
}

BOOST_AUTO_TEST_CASE( wall_escape_tokens_are_appended_responses )
{
	BOOST_CHECK_EQUAL( (int)BOTLEARN_TOK_KNOCKDOWN, 10 );
	BOOST_CHECK_EQUAL( (int)BOTLEARN_TOK_WALLRUN, 11 );
	BOOST_CHECK_EQUAL( (int)BOTLEARN_TOK_HOP, 13 );
	BOOST_CHECK_EQUAL( std::string( BotLearn_TokenName( BOTLEARN_TOK_ROLL ) ), "roll" );
	BOOST_CHECK_EQUAL( std::string( BotLearn_TokenName( BOTLEARN_TOK_CROUCH ) ), "crouch" );
	BOOST_CHECK( BotLearn_IsResponseToken( BOTLEARN_TOK_CROUCH ) );
	BOOST_CHECK( BotLearn_CrouchEdge(1, 0, -127, 1, 50) );
	BOOST_CHECK( !BotLearn_CrouchEdge(0, 0, -127, 1, 50) );
	BOOST_CHECK( !BotLearn_CrouchEdge(1, -127, -127, 1, 50) );
	BOOST_CHECK( !BotLearn_CrouchEdge(1, 0, -127, 0, 50) );
	BOOST_CHECK( !BotLearn_CrouchEdge(1, 0, -127, 1, 101) );
	BOOST_CHECK( BotLearn_CrouchAnimationAllowed(BOTH_STAND1, BOTH_STAND1, 1, 0) );
	BOOST_CHECK( !BotLearn_CrouchAnimationAllowed(BOTH_ROLL_F, BOTH_STAND1, 1, 0) );
	BOOST_CHECK( !BotLearn_CrouchAnimationAllowed(BOTH_GETUP_BROLL_R, BOTH_STAND1, 1, 0) );
	BOOST_CHECK( !BotLearn_CrouchAnimationAllowed(BOTH_STAND1, BOTH_ROLL_STAB, 1, 0) );
	BOOST_CHECK( !BotLearn_CrouchAnimationAllowed(BOTH_STAND1, BOTH_STAND1, 1, 1) );
	BOOST_CHECK( !BotLearn_CrouchAnimationAllowed(-1, BOTH_STAND1, 1, 0) );
	BOOST_CHECK( !BotLearn_CrouchAnimationAllowed(BOTH_STAND1, -1, 1, 0) );
	BOOST_CHECK( !BotLearn_CrouchAnimationAllowed(BOTH_STAND1, BOTH_STAND1, 0, 0) );
	BOOST_CHECK( BotLearn_IsResponseToken( BOTLEARN_TOK_WALLRUN ) );
	BOOST_CHECK( BotLearn_IsResponseToken( BOTLEARN_TOK_HOP ) );
	BOOST_CHECK( BotLearn_IsResponseToken( BOTLEARN_TOK_JUMP ) );
	BOOST_CHECK( !BotLearn_IsResponseToken( BOTLEARN_TOK_KNOCKDOWN ) );
	BOOST_CHECK( !BotLearn_IsResponseToken( BOTLEARN_TOK_COUNT ) );
}

BOOST_AUTO_TEST_CASE( buckets_and_context_keys )
{
	BOOST_CHECK_EQUAL( BotLearn_HealthArmorBucket( 40 ), 0 );
	BOOST_CHECK_EQUAL( BotLearn_HealthArmorBucket( 200 ), 3 );
	BOOST_CHECK_EQUAL( BotLearn_ForceBucket( 10 ), 0 );
	BOOST_CHECK_EQUAL( BotLearn_ForceBucket( 100 ), 3 );
	BOOST_CHECK_EQUAL( BotLearn_RangeBucket( 100.0f ), 0 );
	BOOST_CHECK_EQUAL( BotLearn_RangeBucket( 200.0f ), 1 );
	BOOST_CHECK_EQUAL( BotLearn_RangeBucket( 500.0f ), 2 );

	const int key = BotLearn_ContextKey( 150, 30, 100, 10, 1, 4, 2 );
	BOOST_CHECK_EQUAL( key & 3, 3 );
	BOOST_CHECK_EQUAL( ( key >> 2 ) & 3, 0 );
	BOOST_CHECK_EQUAL( ( key >> 4 ) & 3, 3 );
	BOOST_CHECK_EQUAL( ( key >> 6 ) & 3, 0 );
	BOOST_CHECK_EQUAL( ( key >> 8 ) & 3, 1 );
	// The coarse key drops health but preserves force, range and stance.
	const int coarse = BotLearn_CoarseKey( key );
	BOOST_CHECK( coarse & BOTLEARN_COARSE_KEY_FLAG );
	BOOST_CHECK_EQUAL( coarse & 0x3F, ( key >> 4 ) & 0x3F );
	BOOST_CHECK_EQUAL( BotLearn_CoarseKey( BotLearn_ContextKey( 10, 10, 100, 10, 1, 4, 2 ) ), coarse );
	BOOST_CHECK_NE( BotLearn_CoarseKey( BotLearn_ContextKey( 10, 10, 100, 10, 1, 0, 0 ) ), coarse );
}

BOOST_AUTO_TEST_CASE( skill_bands_split_humans_and_bot_levels )
{
	BOOST_CHECK_EQUAL( BotLearn_SkillBand( 0, 9 ), 0 );
	BOOST_CHECK_EQUAL( BotLearn_SkillBand( 1, 2 ), 1 );
	BOOST_CHECK_EQUAL( BotLearn_SkillBand( 1, 5 ), 2 );
	BOOST_CHECK_EQUAL( BotLearn_SkillBand( 1, 7 ), 3 );
	BOOST_CHECK_EQUAL( BotLearn_SkillBand( 1, 10 ), 4 );
}

BOOST_AUTO_TEST_CASE( collapse_merges_held_powers_but_keeps_swings )
{
	botlearn_event_t events[] = {
		MakeEvent( 0, 1, BOTLEARN_TOK_DRAIN ),
		MakeEvent( 100, 1, BOTLEARN_TOK_DRAIN ),
		MakeEvent( 300, 1, BOTLEARN_TOK_DRAIN ),
		MakeEvent( 350, 0, BOTLEARN_TOK_SWING ),
		MakeEvent( 500, 0, BOTLEARN_TOK_SWING ),
		MakeEvent( 1200, 1, BOTLEARN_TOK_DRAIN ),
	};
	const int count = BotLearn_CollapseRepeats( events, 6 );
	BOOST_CHECK_EQUAL( count, 4 );
	BOOST_CHECK_EQUAL( events[0].token, BOTLEARN_TOK_DRAIN );
	BOOST_CHECK_EQUAL( events[1].token, BOTLEARN_TOK_SWING );
	BOOST_CHECK_EQUAL( events[2].token, BOTLEARN_TOK_SWING );
	BOOST_CHECK_EQUAL( events[3].time, 1200 );
}

BOOST_AUTO_TEST_CASE( extracts_response_followups_and_outcome )
{
	// Opponent drains, we pull 66ms later and kick, then deal 30 and take 10.
	botlearn_event_t events[] = {
		MakeEvent( 1000, 1, BOTLEARN_TOK_DRAIN ),
		MakeEvent( 1066, 0, BOTLEARN_TOK_PULL ),
		MakeEvent( 1300, 0, BOTLEARN_TOK_KICK ),
		MakeEvent( 1400, 1, BOTLEARN_TOK_KNOCKDOWN ),
		MakeEvent( 1500, 0, BOTLEARN_TOK_NONE, 30 ),
		MakeEvent( 1900, 1, BOTLEARN_TOK_NONE, 10 ),
		MakeEvent( 4000, 1, BOTLEARN_TOK_NONE, 50 ),
	};
	botlearn_sequence_t out[8];
	const int n = BotLearn_ExtractSequences( events, 7, 1, out, 8 );

	BOOST_REQUIRE_EQUAL( n, 1 );
	BOOST_CHECK_EQUAL( out[0].stimulus, BOTLEARN_TOK_DRAIN );
	BOOST_CHECK_EQUAL( out[0].response, BOTLEARN_TOK_PULL );
	BOOST_CHECK_EQUAL( out[0].follow1, BOTLEARN_TOK_KICK );
	BOOST_CHECK_EQUAL( out[0].follow2, BOTLEARN_TOK_NONE );
	BOOST_CHECK_EQUAL( out[0].responseDelayMs, 66 );
	// Only damage inside the 2s outcome window counts.
	BOOST_CHECK_EQUAL( out[0].netDamage, 20 );
	BOOST_CHECK_EQUAL( out[0].won, 1 );
}

BOOST_AUTO_TEST_CASE( learns_only_observed_ppk_and_pptk_with_a_kick )
{
	botlearn_event_t events[] = {
		MakeEvent(1000, 0, BOTLEARN_TOK_PUSH),
		MakeEvent(1500, 1, BOTLEARN_TOK_DRAIN),
		MakeEvent(2100, 0, BOTLEARN_TOK_PULL),
		MakeEvent(2200, 0, BOTLEARN_TOK_JUMP),
		MakeEvent(2300, 0, BOTLEARN_TOK_THROW),
		MakeEvent(2700, 0, BOTLEARN_TOK_KICK),
		MakeEvent(2800, 0, BOTLEARN_TOK_NONE, 30),
		MakeEvent(5000, 0, BOTLEARN_TOK_PULL),
		MakeEvent(5600, 0, BOTLEARN_TOK_PULL),
		MakeEvent(6000, 0, BOTLEARN_TOK_KICK),
		MakeEvent(8000, 0, BOTLEARN_TOK_PULL),
		MakeEvent(8600, 0, BOTLEARN_TOK_PULL),
		MakeEvent(8800, 0, BOTLEARN_TOK_THROW),
	};
	botlearn_sequence_t out[4] = {};
	for (auto &event : events) event.mode = 1;
	const int n = BotLearn_ExtractPPK(events, 13, 1, out, 4);
	BOOST_REQUIRE_EQUAL(n, 2);
	BOOST_CHECK_EQUAL(out[0].response, BOTLEARN_TOK_PUSH);
	BOOST_CHECK_EQUAL(out[0].follow2, BOTLEARN_TOK_THROW);
	BOOST_CHECK_EQUAL(out[0].responseDelayMs, 1100);
	BOOST_CHECK_EQUAL(out[0].netDamage, 30);
	BOOST_CHECK_EQUAL(out[1].response, BOTLEARN_TOK_PULL);
	BOOST_CHECK_EQUAL(out[1].follow2, BOTLEARN_TOK_KICK);
	events[2].time = 1300;
	BOOST_CHECK_EQUAL(BotLearn_ExtractPPK(events, 7, 1, out, 4), 0);
}

BOOST_AUTO_TEST_CASE( own_initiative_is_idle_stimulus )
{
	botlearn_event_t events[] = {
		MakeEvent( 0, 1, BOTLEARN_TOK_PUSH ),
		MakeEvent( 2000, 0, BOTLEARN_TOK_THROW ),
		MakeEvent( 2066, 0, BOTLEARN_TOK_PULL ),
	};
	botlearn_sequence_t out[4];
	const int n = BotLearn_ExtractSequences( events, 3, 0, out, 4 );

	// The pull is a follow-up of our own throw, not a separate response.
	BOOST_REQUIRE_EQUAL( n, 1 );
	BOOST_CHECK_EQUAL( out[0].stimulus, BOTLEARN_TOK_IDLE );
	BOOST_CHECK_EQUAL( out[0].response, BOTLEARN_TOK_THROW );
	BOOST_CHECK_EQUAL( out[0].follow1, BOTLEARN_TOK_PULL );
	BOOST_CHECK_EQUAL( out[0].won, 0 );
}

BOOST_AUTO_TEST_CASE( score_is_confidence_weighted )
{
	BOOST_CHECK_EQUAL( BotLearn_Score( 0, 0, 0 ), 0.0f );
	// Same average, more samples -> score closer to the raw average.
	const float few = BotLearn_Score( 2, 2, 40 );
	const float many = BotLearn_Score( 40, 40, 800 );
	BOOST_CHECK( many > few );
	BOOST_CHECK( BotLearn_Score( 40, 0, -800 ) < 0.0f );
}

BOOST_AUTO_TEST_CASE( score_is_net_damage_first_and_win_rate_relative_to_source )
{
	// A human row that won at the usual human rate scores on net damage alone.
	const float humanBaseline = BotLearn_ScoreRelative( 40.0f,
		BotLearn_ExcessWins( 40.0f, 32.0f, 0.8f ), 0.0f );
	BOOST_CHECK_SMALL( humanBaseline, 0.001f );
	// Winning 80% against a 50% baseline would have looked strongly positive.
	BOOST_CHECK( BotLearn_Score( 40, 32, 0 ) > 1.0f );
	// Net damage dominates the win term: losing damage with a slightly better win rate is negative.
	BOOST_CHECK( BotLearn_ScoreRelative( 40.0f, BotLearn_ExcessWins( 40.0f, 34.0f, 0.8f ), -400.0f ) < 0.0f );
	BOOST_CHECK_CLOSE( BotLearn_SourceWeight( BOTLEARN_SOURCE_HUMAN ), 1.0f, 0.001f );
	BOOST_CHECK( BotLearn_SourceWeight( BOTLEARN_SOURCE_BOT ) < 0.5f );
}

BOOST_AUTO_TEST_CASE( weight_bonus_needs_many_samples_to_reach_cap )
{
	// Same score: a thin context stays well under the cap a well-sampled one reaches.
	BOOST_CHECK( BotLearn_WeightBonus( 20.0f, 6, 6, 1.0f, 10.0f ) < BOTLEARN_BONUS_CAP / 2 );
	BOOST_CHECK_EQUAL( BotLearn_WeightBonus( 20.0f, 200, 6, 1.0f, 10.0f ), BOTLEARN_BONUS_CAP );
	BOOST_CHECK( BotLearn_WeightBonus( 20.0f, 60, 6, 1.0f, 10.0f ) >
		BotLearn_WeightBonus( 20.0f, 10, 6, 1.0f, 10.0f ) );
}

BOOST_AUTO_TEST_CASE( weight_bonus_needs_samples_and_is_capped )
{
	BOOST_CHECK_EQUAL( BotLearn_WeightBonus( 50.0f, 3, 6, 1.0f, 10.0f ), 0 );
	BOOST_CHECK_EQUAL( BotLearn_WeightBonus( 50.0f, 20, 6, 0.0f, 10.0f ), 0 );
	BOOST_CHECK_EQUAL( BotLearn_WeightBonus( 50.0f, 20, 6, 1.0f, 10.0f ), BOTLEARN_BONUS_CAP );
	BOOST_CHECK_EQUAL( BotLearn_WeightBonus( -50.0f, 20, 6, 1.0f, 10.0f ), -BOTLEARN_BONUS_CAP );
	// 20 samples is half confidence (BOTLEARN_CONFIDENCE_SAMPLES).
	BOOST_CHECK_EQUAL( BotLearn_WeightBonus( 5.0f, 20, 6, 1.0f, 7.0f ), 5 );
	// Lower skills lean on the data less and sample more widely.
	BOOST_CHECK( BotLearn_WeightBonus( 5.0f, 20, 6, 1.0f, 1.0f ) < 5 );
	BOOST_CHECK_EQUAL( BotLearn_SampleNoise( 7.0f ), 0 );
	BOOST_CHECK( BotLearn_SampleNoise( 2.0f ) > 0 );
}


BOOST_AUTO_TEST_CASE( similar_contexts_pool_neighbouring_buckets )
{
	const int key = BotLearn_ContextKey( 100, 60, 60, 30, 0, 2, 2 );

	BOOST_CHECK_EQUAL( BotLearn_NeighborKey( key, 0, 0, 0, 0 ), key );
	// One HP+armor step up for self lands on the 126+ bucket context.
	BOOST_CHECK_EQUAL( BotLearn_NeighborKey( key, 1, 0, 0, 0 ), BotLearn_ContextKey( 150, 60, 60, 30, 0, 2, 2 ) );
	// Leaving the bucket range is rejected; coarse keys are never neighbours.
	BOOST_CHECK_EQUAL( BotLearn_NeighborKey( BotLearn_ContextKey( 20, 60, 60, 30, 0, 2, 2 ), -1, 0, 0, 0 ), -1 );
	BOOST_CHECK_EQUAL( BotLearn_NeighborKey( BotLearn_CoarseKey( key ), 0, 0, 0, 0 ), -1 );
	// Range and stance bits are untouched.
	BOOST_CHECK_EQUAL( BotLearn_NeighborKey( key, 0, 1, -1, 1 ) & 0x3F00, key & 0x3F00 );
	BOOST_CHECK_CLOSE( BotLearn_NeighborWeight( 0 ), 1.0f, 0.001f );
	BOOST_CHECK_CLOSE( BotLearn_NeighborWeight( 1 ), 0.5f, 0.001f );
	BOOST_CHECK_CLOSE( BotLearn_NeighborWeight( 2 ), 0.25f, 0.001f );
	BOOST_CHECK_EQUAL( BotLearn_NeighborWeight( 3 ), 0.0f );
}

BOOST_AUTO_TEST_CASE( safety_dimensions_survive_all_cache_lookup_keys )
{
	const int base = BotLearn_ContextKey(100, 100, 60, 60, 1, 2, 2);
	const int saber = BotLearn_ContextSafety(base, 0, 0, 0, 0, 0, 0, 0);
	const int force = BotLearn_ContextSafety(base, 1, 0, 0, 0, 0, 0, 0);
	const int brokenEnemy = BotLearn_ContextSafety(base, 1, 0, BOTLEARN_DEFENSE_BROKEN, 0, 0, 0, 0);
	const int returningEnemy = BotLearn_ContextSafety(base, 1, 0, 0, 0, 1, 0, 0);
	const int airborne = BotLearn_ContextSafety(base, 1, 0, 0, 0, 0, 1, 0);
	BOOST_CHECK_NE(saber, force);
	BOOST_CHECK_NE(BotLearn_CoarseKey(saber), BotLearn_CoarseKey(force));
	BOOST_CHECK_NE(BotLearn_CoarseKey(force), BotLearn_CoarseKey(brokenEnemy));
	BOOST_CHECK_NE(BotLearn_CoarseKey(force), BotLearn_CoarseKey(returningEnemy));
	BOOST_CHECK_NE(BotLearn_CoarseKey(force), BotLearn_CoarseKey(airborne));
	BOOST_CHECK_EQUAL(BotLearn_NeighborKey(brokenEnemy, -1, 1, 0, 0) &
		BOTLEARN_CONTEXT_SAFETY_MASK, brokenEnemy & BOTLEARN_CONTEXT_SAFETY_MASK);
	BOOST_CHECK(saber & BOTLEARN_CONTEXT_VERSION_FLAG);
	BOOST_CHECK_NE(BotLearn_CoarseKey(base), BotLearn_CoarseKey(saber));
}

BOOST_AUTO_TEST_CASE( extracts_verified_context_and_action_window_provenance )
{
	botlearn_event_t events[] = {
		MakeEvent(1000, 1, BOTLEARN_TOK_THROW),
		MakeEvent(1200, 0, BOTLEARN_TOK_SWING),
		MakeEvent(1300, 0, BOTLEARN_TOK_NONE, 40),
	};
	events[1].mode = 1;
	events[1].enemyDefense = BOTLEARN_DEFENSE_LOST;
	events[1].enemyRecovery = 1;
	events[1].selfAir = 1;
	events[1].actionIndex = 70001;
	events[1].selfFooting = BOTLEARN_FOOTING_RETREAT;
	botlearn_sequence_t sequences[4] = {};
	BOOST_REQUIRE_EQUAL(BotLearn_ExtractSequences(events, 3, 1, sequences, 4), 1);
	BOOST_CHECK_EQUAL((sequences[0].contextKey >> 16) & 3, 1);
	BOOST_CHECK_EQUAL((sequences[0].contextKey >> 21) & 7, BOTLEARN_DEFENSE_LOST);
	BOOST_CHECK_EQUAL((sequences[0].contextKey >> 25) & 1, 1);
	BOOST_CHECK_EQUAL((sequences[0].contextKey >> 26) & 1, 1);
	BOOST_CHECK_EQUAL(sequences[0].actionIndex, 70001);
	BOOST_CHECK_EQUAL(sequences[0].startTime, 1200);
	BOOST_CHECK_EQUAL(sequences[0].endTime, 3200);
	BOOST_CHECK_EQUAL(sequences[0].netDamage, 40);
	BOOST_CHECK_EQUAL(sequences[0].selfFooting, BOTLEARN_FOOTING_RETREAT);
	BOOST_CHECK_EQUAL(BotLearn_FootingFromKey(sequences[0].contextKey), BOTLEARN_FOOTING_RETREAT);
}

BOOST_AUTO_TEST_CASE( commentary_and_decision_rows_are_not_combat_responses )
{
	botlearn_event_t events[] = {
		MakeEvent(1000, 0, BOTLEARN_TOK_NONE),
		MakeEvent(1100, 1, BOTLEARN_TOK_NONE),
	};
	botlearn_sequence_t sequences[4] = {};
	BOOST_CHECK_EQUAL(BotLearn_ExtractSequences(events, 2, 1, sequences, 4), 0);
	BOOST_CHECK_EQUAL(BotLearn_Score(0, 1, 100), 0.0f);
}

BOOST_AUTO_TEST_CASE(saber_defense_states_are_distinct_from_normal_swing_recovery)
{
	BOOST_CHECK_EQUAL(BotLearn_DefenseState(0, 0, 0, 0, 0), BOTLEARN_DEFENSE_NONE);
	BOOST_CHECK_EQUAL(BotLearn_DefenseState(0, 0, 0, 0, 1), BOTLEARN_DEFENSE_PARRY);
	BOOST_CHECK_EQUAL(BotLearn_DefenseState(0, 0, 0, 1, 1), BOTLEARN_DEFENSE_BOUNCE);
	BOOST_CHECK_EQUAL(BotLearn_DefenseState(0, 0, 1, 1, 1), BOTLEARN_DEFENSE_BROKEN);
	BOOST_CHECK_EQUAL(BotLearn_DefenseState(0, 1, 1, 1, 1), BOTLEARN_DEFENSE_KNOCKDOWN);
	BOOST_CHECK_EQUAL(BotLearn_DefenseState(1, 1, 1, 1, 1), BOTLEARN_DEFENSE_LOST);
	const int base = BotLearn_ContextKey(100, 100, 60, 60, 1, 2, 2);
	for (int self = 0; self <= BOTLEARN_DEFENSE_UNKNOWN; self++)
		for (int enemy = 0; enemy <= BOTLEARN_DEFENSE_UNKNOWN; enemy++)
		{
			const int key = BotLearn_ContextSafety(base, 0, self, enemy, 0, 0, 0, 0);
			BOOST_CHECK_EQUAL((BotLearn_CoarseKey(key) >> 18) & 7, self);
			BOOST_CHECK_EQUAL((BotLearn_CoarseKey(key) >> 21) & 7, enemy);
			BOOST_CHECK_EQUAL(BotLearn_NeighborKey(key, -1, 1, 0, 0) &
				BOTLEARN_CONTEXT_SAFETY_MASK, key & BOTLEARN_CONTEXT_SAFETY_MASK);
		}
	const int returning = BotLearn_ContextSafety(base, 0, 0, 0, 1, 0, 0, 0);
	const int broken = BotLearn_ContextSafety(base, 0, BOTLEARN_DEFENSE_BROKEN, 0, 0, 0, 0, 0);
	BOOST_CHECK_NE(BotLearn_CoarseKey(returning), BotLearn_CoarseKey(broken));
}

BOOST_AUTO_TEST_CASE(broken_defense_coaching_does_not_infer_break_from_ordinary_parry)
{
	BOOST_CHECK(BotLearn_IsBrokenOrBouncedDefense(BOTLEARN_DEFENSE_BROKEN));
	BOOST_CHECK(BotLearn_IsBrokenOrBouncedDefense(BOTLEARN_DEFENSE_BOUNCE));
	BOOST_CHECK(!BotLearn_IsBrokenOrBouncedDefense(BOTLEARN_DEFENSE_NONE));
	BOOST_CHECK(!BotLearn_IsBrokenOrBouncedDefense(BOTLEARN_DEFENSE_PARRY));
	BOOST_CHECK(!BotLearn_IsBrokenOrBouncedDefense(BOTLEARN_DEFENSE_KNOCKDOWN));
	BOOST_CHECK(!BotLearn_IsBrokenOrBouncedDefense(BOTLEARN_DEFENSE_LOST));
	BOOST_CHECK(!BotLearn_IsBrokenOrBouncedDefense(BOTLEARN_DEFENSE_UNKNOWN));
}

BOOST_AUTO_TEST_CASE(physical_saber_loss_requires_every_validated_drop_signal)
{
	BOOST_CHECK(BotLearn_ValidatedDroppedBlade(1, 1, 1, 1, 1, 1, 1));
	for (int absent = 0; absent < 7; absent++)
	{
		int signal[7] = { 1, 1, 1, 1, 1, 1, 1 };
		signal[absent] = 0;
		BOOST_CHECK(!BotLearn_ValidatedDroppedBlade(signal[0], signal[1], signal[2], signal[3],
			signal[4], signal[5], signal[6]));
	}
}

BOOST_AUTO_TEST_CASE(capture_defense_categories_match_the_combat_classifier)
{
	for (int flags = 0; flags < 32; flags++)
	{
		const int broken = flags & 1, bounce = flags & 2, parry = flags & 4;
		const int knockedDown = flags & 8, lost = flags & 16;
		BOOST_CHECK_EQUAL(BotLearn_DefenseState(lost, knockedDown, broken, bounce, parry),
			NewBotAI_SaberDefenseState(broken, bounce, parry, knockedDown, lost));
	}
}

BOOST_AUTO_TEST_CASE(grounded_footing_uses_own_horizontal_velocity_toward_the_enemy)
{
	BOOST_CHECK_EQUAL(BotLearn_FootingCategory(0, 0, 100, 0, 1), BOTLEARN_FOOTING_STILL);
	BOOST_CHECK_EQUAL(BotLearn_FootingCategory(39, 0, 100, 0, 1), BOTLEARN_FOOTING_STILL);
	BOOST_CHECK_EQUAL(BotLearn_FootingCategory(40, 0, 100, 0, 1), BOTLEARN_FOOTING_ADVANCE);
	BOOST_CHECK_EQUAL(BotLearn_FootingCategory(-40, 0, 100, 0, 1), BOTLEARN_FOOTING_RETREAT);
	BOOST_CHECK_EQUAL(BotLearn_FootingCategory(0, 100, 100, 0, 1), BOTLEARN_FOOTING_LATERAL);
	BOOST_CHECK_EQUAL(BotLearn_FootingCategory(100, 0, -100, 0, 1), BOTLEARN_FOOTING_RETREAT);
	BOOST_CHECK_EQUAL(BotLearn_FootingCategory(70, 70, 100, 100, 1), BOTLEARN_FOOTING_ADVANCE);
	BOOST_CHECK_EQUAL(BotLearn_FootingCategory(70, -70, 100, 100, 1), BOTLEARN_FOOTING_LATERAL);
	BOOST_CHECK_EQUAL(BotLearn_FootingCategory(100, 0, 100, 0, 0), BOTLEARN_FOOTING_STILL);
}

BOOST_AUTO_TEST_CASE(footing_never_mixes_across_exact_neighbor_or_coarse_contexts)
{
	const int base = BotLearn_ContextSafety(BotLearn_ContextKey(100, 100, 60, 60, 1, 2, 2),
		1, BOTLEARN_DEFENSE_PARRY, BOTLEARN_DEFENSE_BROKEN, 0, 1, 0, 0);
	int keys[4];
	for (int footing = 0; footing < 4; footing++)
	{
		keys[footing] = BotLearn_ContextFooting(base, footing);
		BOOST_CHECK(keys[footing] > 0);
		BOOST_CHECK_EQUAL(BotLearn_FootingFromKey(keys[footing]), footing);
		BOOST_CHECK_EQUAL(BotLearn_FootingFromKey(BotLearn_CoarseKey(keys[footing])), footing);
		BOOST_CHECK_EQUAL(BotLearn_FootingFromKey(BotLearn_NeighborKey(keys[footing], -1, 1, 0, 0)), footing);
		BOOST_CHECK_EQUAL(keys[footing] & 0x3C00, base & 0x3C00);
		BOOST_CHECK(keys[footing] & BOTLEARN_FOOTING_CONTEXT_FLAG);
		BOOST_CHECK_NE(BotLearn_CoarseKey(keys[footing]), BotLearn_CoarseKey(base));
		for (int previous = 0; previous < footing; previous++)
		{
			BOOST_CHECK_NE(keys[footing], keys[previous]);
			BOOST_CHECK_NE(BotLearn_CoarseKey(keys[footing]), BotLearn_CoarseKey(keys[previous]));
			BOOST_CHECK_NE(BotLearn_NeighborKey(keys[footing], -1, 1, 0, 0),
				BotLearn_NeighborKey(keys[previous], -1, 1, 0, 0));
		}
	}
	BOOST_CHECK_EQUAL(BotLearn_ContextFooting(base, -1), -1);
	BOOST_CHECK_EQUAL(BotLearn_ContextFooting(base, 4), -1);
	BOOST_CHECK_EQUAL(BotLearn_FootingFromKey(base), -1);
	botlearn_event_t unknown = MakeEvent(1000, 0, BOTLEARN_TOK_SWING);
	unknown.selfFooting = -1;
	botlearn_sequence_t sequence = {};
	BOOST_CHECK_EQUAL(BotLearn_ExtractSequences(&unknown, 1, 1, &sequence, 1), 0);
}

BOOST_AUTO_TEST_CASE(baked_baseline_keeps_last_learned_saber_and_force_preferences)
{
	const int base = BotLearn_ContextKey(150, 150, 100, 100, 0, 1, 1);
	const int saber = BotLearn_ContextFooting(BotLearn_ContextSafety(base, 0, 0, 0, 0, 0, 0, 0),
		BOTLEARN_FOOTING_ADVANCE);
	const int force = BotLearn_ContextFooting(BotLearn_ContextSafety(base, 1, 0, 0, 0, 0, 0, 0),
		BOTLEARN_FOOTING_ADVANCE);

	// Saber-only: opening fan chains (idle -> swing -> swing) were the strongest human result.
	BOOST_CHECK_GT(BotLearn_BaselineBonus(saber, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_SWING,
		BOTLEARN_BASELINE_FOLLOW_ANY, 1.0f, 7.0f), 10);
	BOOST_CHECK_GT(BotLearn_BaselineBonus(saber, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_SWING,
		BOTLEARN_TOK_SWING, 1.0f, 7.0f), 0);
	// Full force: throw -> pull pays off; draining after a pull or swinging into a throw does not.
	BOOST_CHECK_GT(BotLearn_BaselineBonus(force, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_THROW,
		BOTLEARN_TOK_PULL, 1.0f, 7.0f), 0);
	BOOST_CHECK_LT(BotLearn_BaselineBonus(force, BOTLEARN_TOK_PULL, BOTLEARN_TOK_DRAIN,
		BOTLEARN_BASELINE_FOLLOW_ANY, 1.0f, 7.0f), 0);
	BOOST_CHECK_LT(BotLearn_BaselineBonus(force, BOTLEARN_TOK_THROW, BOTLEARN_TOK_SWING,
		BOTLEARN_TOK_SWING, 1.0f, 7.0f), 0);
	// Modes never mix and unknown sequences stay neutral.
	BOOST_CHECK_EQUAL(BotLearn_BaselineBonus(saber, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_THROW,
		BOTLEARN_TOK_PULL, 1.0f, 7.0f), 0);
	BOOST_CHECK_EQUAL(BotLearn_BaselineBonus(force, BOTLEARN_TOK_KICK, BOTLEARN_TOK_ROLL,
		BOTLEARN_BASELINE_FOLLOW_ANY, 1.0f, 7.0f), 0);
	// Strength 0 disables it, lower skills lean on it less, and it never exceeds the cap.
	BOOST_CHECK_EQUAL(BotLearn_BaselineBonus(saber, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_SWING,
		BOTLEARN_BASELINE_FOLLOW_ANY, 0.0f, 7.0f), 0);
	BOOST_CHECK_LT(BotLearn_BaselineBonus(saber, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_SWING,
		BOTLEARN_BASELINE_FOLLOW_ANY, 1.0f, 1.0f),
		BotLearn_BaselineBonus(saber, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_SWING,
		BOTLEARN_BASELINE_FOLLOW_ANY, 1.0f, 7.0f));
	BOOST_CHECK_LE(BotLearn_BaselineBonus(saber, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_SWING,
		BOTLEARN_BASELINE_FOLLOW_ANY, 10.0f, 10.0f), BOTLEARN_BONUS_CAP);
}

BOOST_AUTO_TEST_CASE(human_jump_outcomes_bias_combat_travel_without_crossing_modes)
{
	BOOST_CHECK_GT(BotLearn_StrafeJumpPrior(1, BOTLEARN_TOK_JUMP, 1, 7), 0);
	BOOST_CHECK_LT(BotLearn_StrafeJumpPrior(0, BOTLEARN_TOK_SWING, 1, 7), 0);
	BOOST_CHECK_LT(BotLearn_StrafeJumpPrior(1, BOTLEARN_TOK_THROW, 1, 7), 0);
	BOOST_CHECK_EQUAL(BotLearn_StrafeJumpPrior(0, BOTLEARN_TOK_THROW, 1, 7), 0);
	BOOST_CHECK_EQUAL(BotLearn_StrafeJumpPrior(2, BOTLEARN_TOK_JUMP, 1, 7), 0);
	BOOST_CHECK_EQUAL(BotLearn_StrafeJumpPrior(1, BOTLEARN_TOK_JUMP, 0, 7), 0);
	BOOST_CHECK_LE(BotLearn_StrafeJumpPrior(1, BOTLEARN_TOK_JUMP, 100, 7), BOTLEARN_BONUS_CAP);
}

BOOST_AUTO_TEST_CASE(baked_baseline_respects_safety_dimensions)
{
	const int base = BotLearn_ContextKey(150, 150, 100, 100, 0, 1, 1);
	const int arcade = BotLearn_ContextSafety(base, 2, 0, 0, 0, 0, 0, 0);
	const int broken = BotLearn_ContextSafety(base, 0, BOTLEARN_DEFENSE_BROKEN, 0, 0, 0, 0, 0);
	const int knocked = BotLearn_ContextSafety(base, 0, BOTLEARN_DEFENSE_KNOCKDOWN, 0, 0, 0, 0, 0);
	const int recovering = BotLearn_ContextSafety(base, 0, 0, 0, 1, 0, 0, 0);
	const int airborne = BotLearn_ContextSafety(base, 0, 0, 0, 0, 0, 1, 0);
	const int parry = BotLearn_ContextSafety(base, 0, BOTLEARN_DEFENSE_PARRY, 0, 0, 0, 0, 1);

	BOOST_CHECK(!BotLearn_BaselineContextAllowed(base));
	BOOST_CHECK(!BotLearn_BaselineContextAllowed(arcade));
	BOOST_CHECK(!BotLearn_BaselineContextAllowed(broken));
	BOOST_CHECK(!BotLearn_BaselineContextAllowed(knocked));
	BOOST_CHECK(!BotLearn_BaselineContextAllowed(recovering));
	BOOST_CHECK(!BotLearn_BaselineContextAllowed(airborne));
	BOOST_CHECK(BotLearn_BaselineContextAllowed(parry));
	BOOST_CHECK_EQUAL(BotLearn_BaselineBonus(broken, BOTLEARN_TOK_IDLE, BOTLEARN_TOK_SWING,
		BOTLEARN_BASELINE_FOLLOW_ANY, 1.0f, 7.0f), 0);
}

BOOST_AUTO_TEST_CASE( saber_recipe_learning_preserves_tokens_and_requires_exact_acceptance )
{
	BOOST_CHECK_EQUAL( BOTLEARN_TOK_SWING, 7 );
	BOOST_CHECK_EQUAL( BOTLEARN_TOK_HOP, 13 );
	BOOST_CHECK_EQUAL( BOTLEARN_TOK_CROUCH, BOTLEARN_TOK_HOP + 1 );
	BOOST_CHECK_EQUAL( BOTLEARN_TOK_COUNT, BOTLEARN_TOK_CROUCH + 1 );
	BOOST_CHECK_EQUAL( BotLearn_SaberSequenceAttack( -1, 0 ), -1 );
	BOOST_CHECK_EQUAL( BotLearn_SaberSequenceAttack( BOTLEARN_SABER_SEQUENCE_COUNT, 0 ), -1 );
	BOOST_CHECK_EQUAL( BotLearn_SaberSequenceAttack( 0, -1 ), -1 );
	for (int sequence = 0; sequence < BOTLEARN_SABER_SEQUENCE_COUNT; ++sequence)
	{
		int accepted = 0;
		for (int stage = 0; stage < BOTLEARN_SABER_SEQUENCE_LENGTH; ++stage)
		{
			const int attack = BotLearn_SaberSequenceAttack( sequence, stage );
			BOOST_CHECK_EQUAL( BotLearn_SaberSequenceAdvance( sequence, accepted,
				stage, (attack + 1) % 7, BOTLEARN_DEFENSE_NONE ), -1 );
			BOOST_CHECK_EQUAL( BotLearn_SaberSequenceAdvance( sequence, accepted,
				stage + 1, attack, BOTLEARN_DEFENSE_NONE ), -1 );
			for (int defense = BOTLEARN_DEFENSE_PARRY; defense <= BOTLEARN_DEFENSE_LOST; ++defense)
				BOOST_CHECK_EQUAL( BotLearn_SaberSequenceAdvance( sequence, accepted,
					stage, attack, defense ), -1 );
			accepted = BotLearn_SaberSequenceAdvance( sequence, accepted, stage, attack, BOTLEARN_DEFENSE_NONE );
			BOOST_CHECK_EQUAL( accepted, stage + 1 );
		}
		BOOST_CHECK_EQUAL( accepted, BOTLEARN_SABER_SEQUENCE_LENGTH );
		BOOST_CHECK_EQUAL( BotLearn_SaberSequenceAdvance( sequence, accepted, 3, 0, 0 ), -1 );
		BOOST_CHECK_EQUAL( BotLearn_SaberSequenceWeight( sequence, 1000 ),
			BotLearn_SaberSequencePrior( sequence ) + BOTLEARN_BONUS_CAP );
		BOOST_CHECK_GE( BotLearn_SaberSequenceWeight( sequence, -1000 ), 1 );
	}
	BOOST_CHECK_GT( BotLearn_SaberSequencePrior( 0 ), BotLearn_SaberSequencePrior( 1 ) );
	BOOST_CHECK_GT( BotLearn_SaberSequencePrior( 1 ), BotLearn_SaberSequencePrior( 2 ) );
}

BOOST_AUTO_TEST_CASE( saber_technique_context_does_not_relax_defense_recovery_or_air_gates )
{
	const int base = BotLearn_ContextKey(100, 100, 100, 100, 0, 2, 2);
	const int context = BotLearn_ContextFooting(
		BotLearn_ContextSafety(base, 0, 0, 0, 0, 0, 0, 0), BOTLEARN_FOOTING_ADVANCE);
	BOOST_CHECK( BotLearn_SaberTechniqueContextAllowed( context ) );
	BOOST_CHECK( !BotLearn_SaberTechniqueContextAllowed( base ) );
	BOOST_CHECK( !BotLearn_SaberTechniqueContextAllowed( -1 ) );
	for (int defense = BOTLEARN_DEFENSE_PARRY; defense <= BOTLEARN_DEFENSE_UNKNOWN; ++defense)
		BOOST_CHECK( !BotLearn_SaberTechniqueContextAllowed( context | (defense << 18) ) );
	BOOST_CHECK( !BotLearn_SaberTechniqueContextAllowed( context | (1 << 24) ) );
	BOOST_CHECK( !BotLearn_SaberTechniqueContextAllowed( context | (1 << 26) ) );
	BOOST_CHECK( !BotLearn_SaberTechniqueContextAllowed( context | (2 << 16) ) );
	BOOST_CHECK( BotLearn_SaberTechniqueContextAllowed( context | (1 << 16) ) );
}

BOOST_AUTO_TEST_CASE( saber_technique_bot_evidence_obeys_humans_only_and_learning_switches )
{
	BOOST_CHECK( BotLearn_SaberTechniqueEnabled( 1, 1.0f, 0 ) );
	BOOST_CHECK( !BotLearn_SaberTechniqueEnabled( 1, 1.0f, 1 ) );
	BOOST_CHECK( !BotLearn_SaberTechniqueEnabled( 0, 1.0f, 0 ) );
	BOOST_CHECK( !BotLearn_SaberTechniqueEnabled( 1, 0.0f, 0 ) );
	BOOST_CHECK( !BotLearn_SaberTechniqueEnabled( 1, -1.0f, 0 ) );
}

BOOST_AUTO_TEST_CASE( saber_technique_samples_accumulate_across_short_batches_to_threshold )
{
	botlearn_saber_stats_t stats = {};
	for (int duel = 0; duel < 4; ++duel)
	{
		for (int execution = 0; execution < 4; ++execution)
		{
			BotLearn_SaberAccumulate( &stats, 1000 );
			if (duel < 3 || execution < 3)
				BOOST_CHECK_EQUAL( BotLearn_WeightBonus(
					BotLearn_ScoreRelative( stats.samples, 0.0f, stats.netDamage ),
					stats.samples, 4, 1.0f, 10.0f ), 0 );
		}
	}
	BOOST_CHECK_EQUAL( stats.samples, 4.0f );
	BOOST_CHECK_EQUAL( stats.netDamage, 400.0f );
	BOOST_CHECK_GT( BotLearn_WeightBonus(
		BotLearn_ScoreRelative( stats.samples, 0.0f, stats.netDamage ),
		stats.samples, 4, 1.0f, 10.0f ), 0 );
	BOOST_CHECK_LE( BotLearn_WeightBonus(
		BotLearn_ScoreRelative( stats.samples, 0.0f, stats.netDamage ),
		stats.samples, 4, 1000.0f, 10.0f ), BOTLEARN_BONUS_CAP );
	BotLearn_SaberAccumulate( &stats, -1000 );
	BOOST_CHECK_EQUAL( stats.netDamage, 375.0f );
}

BOOST_AUTO_TEST_CASE( saber_technique_damage_requires_pair_attribution_not_health_changes )
{
	int netDamage = 0;
	BOOST_CHECK_EQUAL( BotLearn_SaberAttributedDamage( 1, 2, 2, 1, 30, &netDamage ), 1 );
	BOOST_CHECK_EQUAL( netDamage, 30 );
	BOOST_CHECK_EQUAL( BotLearn_SaberAttributedDamage( 1, 2, 1, 2, 12, &netDamage ), 1 );
	BOOST_CHECK_EQUAL( netDamage, 18 );
	// Environmental, self and third-party damage all invalidate the observation.
	for (int target : { 1, 2 })
	{
		BOOST_CHECK_EQUAL( BotLearn_SaberAttributedDamage( 1, 2, target, 1022, 40, &netDamage ), -1 );
		BOOST_CHECK_EQUAL( BotLearn_SaberAttributedDamage( 1, 2, target, 3, 40, &netDamage ), -1 );
		BOOST_CHECK_EQUAL( BotLearn_SaberAttributedDamage( 1, 2, target, target, 40, &netDamage ), -1 );
		BOOST_CHECK_EQUAL( netDamage, 18 );
	}
	BOOST_CHECK_EQUAL( BotLearn_SaberAttributedDamage( 1, 2, 3, 1, 100, &netDamage ), 0 );
	BOOST_CHECK_EQUAL( BotLearn_SaberAttributedDamage( 1, 2, 2, 1, 0, &netDamage ), 0 );
	BOOST_CHECK_EQUAL( BotLearn_SaberAttributedDamage( 1, 2, 2, 1, -20, &netDamage ), 0 );
	BOOST_CHECK_EQUAL( netDamage, 18 );
}

BOOST_AUTO_TEST_CASE( saber_directional_priors_are_human_outcomes_not_generic_swing_tokens )
{
	// Released full-force staff versus yellow: vertical 6/16, TL2BR 3/16.
	BOOST_CHECK_EQUAL( BotLearn_SaberDirectionalPrior(1, 7, 2, 6), 12 );
	BOOST_CHECK_EQUAL( BotLearn_SaberDirectionalPrior(1, 7, 2, 0), 9 );
	BOOST_CHECK_EQUAL( BotLearn_SaberDirectionalPrior(0, 7, 2, 6), 0 );
	BOOST_CHECK_EQUAL( BotLearn_SaberDirectionalPrior(1, 2, 7, 6), 0 );
	BOOST_CHECK_EQUAL( BotLearn_SaberDirectionalPrior(1, 7, 3, 6), 0 ); // only four starts
	BOOST_CHECK_EQUAL( BotLearn_SaberDirectionalPrior(1, 7, 2, -1), 0 );
	BOOST_CHECK_EQUAL( BotLearn_SaberDirectionalPrior(1, 7, 2, BOTLEARN_TOK_SWING), 0 );
	for (int sequence = 0; sequence < BOTLEARN_SABER_SEQUENCE_COUNT; sequence++)
	{
		BOOST_CHECK_EQUAL( BotLearn_SaberSequenceDirectionalPrior(sequence, 1, 7, 2, 0), 0 );
		BOOST_CHECK_EQUAL( BotLearn_SaberSequenceDirectionalPrior(sequence, 3, 7, 2, 1), 0 );
		BOOST_CHECK_LE( BotLearn_SaberSequenceDirectionalPrior(sequence, 1, 7, 2, 1), 12 );
		BOOST_CHECK_GE( BotLearn_SaberSequenceDirectionalPrior(sequence, 1, 7, 2, 1), 0 );
	}
	BOOST_CHECK_GT( BotLearn_SaberSequenceDirectionalPrior(2, 1, 7, 2, 1), 0 );
	BOOST_CHECK_EQUAL( BotLearn_SaberSequenceDirectionalPrior(-1, 1, 7, 2, 1), 0 );
	// Directions supported individually do not relax complete-recipe acceptance.
	BOOST_CHECK_EQUAL( BotLearn_SaberSequenceAdvance(2, 2, 2, 4, BOTLEARN_DEFENSE_NONE), -1 );
}

BOOST_AUTO_TEST_CASE( saber_idle_footing_refreshes_close_range_without_rewriting_committed_selection )
{
	// Unlike the shared long-range approach helper, this also refreshes inside 100u.
	BOOST_CHECK( NewBotAI_SaberIdleFootingChanged(1, 0, 0, 1, 1, 0, 1) );
	BOOST_CHECK( NewBotAI_SaberIdleFootingChanged(1, 0, 0, 0, -1, 0, 1) );
	BOOST_CHECK( !NewBotAI_SaberIdleFootingChanged(1, 0, 0, 1, 1, 1, 1) );
	BOOST_CHECK( !NewBotAI_SaberIdleFootingChanged(0, 0, 0, 1, 1, 0, 1) );
	BOOST_CHECK( !NewBotAI_SaberIdleFootingChanged(1, 1, 0, 1, 1, 0, 1) );
	BOOST_CHECK( !NewBotAI_SaberIdleFootingChanged(1, 0, 1, 1, 1, 0, 1) );
	for (int attack = 0; attack < 7; attack++)
	{
		int forward = 0, right = 0;
		BOOST_REQUIRE( NewBotAI_SaberPreparationInputs(attack, &forward, &right) );
		newbotai_saber_final_context_t context = { 1, forward, right, 1, -1, 0, 1 };
		newbotai_saber_command_t command = { 1, 1, 0, 1 };
		command = NewBotAI_FinalizeSaberCommand(command, context);
		BOOST_CHECK_EQUAL( command.forward, forward );
		BOOST_CHECK_EQUAL( command.right, right );
		BOOST_CHECK_EQUAL( command.attack, 1 );
		// An obstructed start can move on a subsequently traced lane, never attack.
		NewBotAI_SaberApplyMovementSafety(&command, 0);
		NewBotAI_SaberBlockedSelectionFooting(&command, -1);
		BOOST_CHECK_EQUAL( command.attack, 0 );
		BOOST_CHECK_EQUAL( command.jump, 0 );
		BOOST_CHECK_EQUAL( command.forward, 1 );
		BOOST_CHECK_EQUAL( command.right, -1 );
		NewBotAI_SaberApplyMovementSafety(&command, 0);
		BOOST_CHECK_EQUAL( command.forward, 0 );
		BOOST_CHECK_EQUAL( command.right, 0 );
		BOOST_CHECK_EQUAL( command.attack, 0 );
	}
}

BOOST_AUTO_TEST_CASE( resource_outcome_counts_heals_and_force )
{
	botlearn_event_t events[3] = {};
	events[0].time = 1000; events[0].selfHealthArmor = 100; events[0].enemyHealthArmor = 100;
	events[0].selfForce = 100; events[0].enemyForce = 100;
	events[1].time = 1500; events[1].actor = 1; events[1].damage = 20;
	events[1].selfHealthArmor = 80; events[1].enemyHealthArmor = 100;
	events[1].selfForce = 100; events[1].enemyForce = 100;
	/* The opponent drained back 30 HP+AP and burned our force. */
	events[2].time = 2500; events[2].selfHealthArmor = 80; events[2].enemyHealthArmor = 130;
	events[2].selfForce = 40; events[2].enemyForce = 100;

	/* Damage-only net is -20; heal correction -30, FP edge -60 * 0.11 = -6. */
	BOOST_CHECK_EQUAL( BotLearn_ResourceOutcome( events, 3, 1000, 2000, -20, 1 ), -56 );
	/* Saber-only: no FP term. */
	BOOST_CHECK_EQUAL( BotLearn_ResourceOutcome( events, 3, 1000, 2000, -20, 0 ), -50 );
	/* No snapshot after the start: unchanged. */
	BOOST_CHECK_EQUAL( BotLearn_ResourceOutcome( events, 3, 2500, 2000, 7, 1 ), 7 );
	/* Heal correction is capped. */
	events[2].enemyHealthArmor = 300;
	BOOST_CHECK_EQUAL( BotLearn_ResourceOutcome( events, 3, 1000, 2000, -20, 0 ),
		-20 - BOTLEARN_HEAL_CORRECTION_CAP );

	botlearn_sequence_t seq = {};
	seq.startTime = 1000; seq.netDamage = -20;
	events[2].enemyHealthArmor = 130;
	BotLearn_ApplyResourceOutcome( &seq, 1, events, 3, 1 );
	BOOST_CHECK_EQUAL( seq.netDamage, BotLearn_ResourceOutcome( events, 3, 1000,
		BOTLEARN_OUTCOME_WINDOW_MS, -20, 1 ) );
}

BOOST_AUTO_TEST_SUITE_END()
