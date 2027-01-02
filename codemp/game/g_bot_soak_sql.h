#ifndef G_BOT_SOAK_SQL_H
#define G_BOT_SOAK_SQL_H

#include "sqlite3.h"

#define BOTSOAK_KICK_TABLE "flipkick_v3"
#define BOTSOAK_CHAIN_TABLE "flipkick_chain_v3"
#define BOTSOAK_RECOVERY_TABLE "flipkick_recovery_v3"
#define BOTSOAK_SABER_TABLE "saber_v3"
#define BOTSOAK_ATTACK_TABLE "attack_v3"

static inline int BotSoak_RecordArenaEventSql(sqlite3 *db, sqlite3_int64 runId, int time, int pairId,
	int state, const char *event, int detail, const int bots[2], int saber, int trialTime)
{
	sqlite3_stmt *stmt = NULL;
	int rc;

	rc = sqlite3_prepare_v2(db, "INSERT INTO arena_event VALUES (?,?,?,?,?,?,?,?,?,?)", -1, &stmt, NULL);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int64(stmt, 1, runId);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 2, time);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 3, pairId);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 4, state);
	if (rc == SQLITE_OK) rc = sqlite3_bind_text(stmt, 5, event, -1, SQLITE_TRANSIENT);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 6, detail);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 7, bots[0]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 8, bots[1]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 9, saber);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 10, trialTime);
	if (rc == SQLITE_OK) rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);
	return rc == SQLITE_DONE ? SQLITE_OK : rc;
}

static inline int BotSoak_RecordPlacementSql(sqlite3 *db, sqlite3_int64 runId, int time, int client,
	int lab, int detail, const float origin[3])
{
	sqlite3_stmt *stmt = NULL;
	int rc;

	rc = sqlite3_prepare_v2(db, "INSERT INTO soak_placement VALUES (?,?,?,?,?,?,?,?)", -1, &stmt, NULL);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int64(stmt, 1, runId);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 2, time);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 3, client);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 4, lab);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 5, detail);
	if (rc == SQLITE_OK) rc = sqlite3_bind_double(stmt, 6, origin[0]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_double(stmt, 7, origin[1]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_double(stmt, 8, origin[2]);
	if (rc == SQLITE_OK) rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);
	return rc == SQLITE_DONE ? SQLITE_OK : rc;
}

static inline int BotSoak_RecordConnectorSql(sqlite3 *db, sqlite3_int64 runId, int time,
	const int from[2], const int to[2], int success, int soakActive)
{
	sqlite3_stmt *stmt = NULL;
	int rc;

	rc = sqlite3_prepare_v2(db, "INSERT INTO route_connector VALUES (?,?,?,?,?,?,?,?)", -1, &stmt, NULL);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int64(stmt, 1, runId);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 2, time);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 3, from[0]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 4, from[1]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 5, to[0]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 6, to[1]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 7, success);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 8, soakActive);
	if (rc == SQLITE_OK) rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);
	return rc == SQLITE_DONE ? SQLITE_OK : rc;
}

static inline int BotSoak_RecordSettleSql(sqlite3 *db, sqlite3_int64 runId, int time,
	int saber, const int bots[2], const int blockers[2], const float speeds[2], const int legs[2])
{
	sqlite3_stmt *stmt = NULL;
	int rc;

	rc = sqlite3_prepare_v2(db, "INSERT INTO arena_settle_timeout VALUES (?,?,?,?,?,?,?,?,?,?,?)",
		-1, &stmt, NULL);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int64(stmt, 1, runId);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 2, time);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 3, saber);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 4, bots[0]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 5, bots[1]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 6, blockers[0]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 7, blockers[1]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_double(stmt, 8, speeds[0]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_double(stmt, 9, speeds[1]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 10, legs[0]);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 11, legs[1]);
	if (rc == SQLITE_OK) rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);
	return rc == SQLITE_DONE ? SQLITE_OK : rc;
}

static inline int BotSoak_RecordProvenanceSql(sqlite3 *db, sqlite3_int64 runId,
	const char *build, const char *compiled, int chainBase, int saberContext, const char *cohort)
{
	sqlite3_stmt *stmt = NULL;
	int rc;

	rc = sqlite3_prepare_v2(db, "INSERT INTO matchup_provenance VALUES (?,?,?,?,?,?)", -1, &stmt, NULL);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int64(stmt, 1, runId);
	if (rc == SQLITE_OK) rc = sqlite3_bind_text(stmt, 2, build, -1, SQLITE_TRANSIENT);
	if (rc == SQLITE_OK) rc = sqlite3_bind_text(stmt, 3, compiled, -1, SQLITE_TRANSIENT);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 4, chainBase);
	if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 5, saberContext);
	if (rc == SQLITE_OK) rc = sqlite3_bind_text(stmt, 6, cohort, -1, SQLITE_TRANSIENT);
	if (rc == SQLITE_OK) rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);
	return rc == SQLITE_DONE ? SQLITE_OK : rc;
}

/* Record an entry and its failure reason together, including inside an outer transaction. */
static inline int BotSoak_RecordEntrySql(sqlite3 *db, const char *map, const int start[3],
	const int node[2], int option, int nodes, int ms, int reason, int reached, int noStart)
{
	static const char *sql[] = {
		"INSERT OR IGNORE INTO route_entry VALUES (?1,?2,?3,?4,?5,?6,?7,0,0,0,0)",
		"UPDATE route_entry SET n=n+1, ok=ok+(?8>0), ms=ms+?9, nodes=nodes+?8 "
			"WHERE map=?1 AND sx=?2 AND sy=?3 AND sz=?4 AND nx=?5 AND ny=?6 AND option=?7",
		"INSERT OR IGNORE INTO route_entry_fail VALUES (?1,?2,?3,?4,?5,?6,?7,?8,0)",
		"UPDATE route_entry_fail SET n=n+1 WHERE map=?1 AND sx=?2 AND sy=?3 AND sz=?4 "
			"AND nx=?5 AND ny=?6 AND option=?7 AND reason=?8"
	};
	sqlite3_stmt *stmt = NULL;
	int i, rc;

	rc = sqlite3_exec(db, "SAVEPOINT botsoak_entry", NULL, NULL, NULL);
	if (rc != SQLITE_OK)
		return rc;
	for (i = 0; i < 4; i++)
	{
		if ((i < 2 && reason == noStart) || (i >= 2 && reason == reached))
			continue;
		rc = sqlite3_prepare_v2(db, sql[i], -1, &stmt, NULL);
		if (rc == SQLITE_OK) rc = sqlite3_bind_text(stmt, 1, map, -1, SQLITE_TRANSIENT);
		if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 2, start[0]);
		if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 3, start[1]);
		if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 4, start[2]);
		if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 5, node[0]);
		if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 6, node[1]);
		if (rc == SQLITE_OK) rc = sqlite3_bind_int(stmt, 7, option);
		if (rc == SQLITE_OK && i == 1) rc = sqlite3_bind_int(stmt, 8, nodes);
		if (rc == SQLITE_OK && i == 1) rc = sqlite3_bind_int(stmt, 9, ms);
		if (rc == SQLITE_OK && i >= 2) rc = sqlite3_bind_int(stmt, 8, reason);
		if (rc == SQLITE_OK) rc = sqlite3_step(stmt);
		sqlite3_finalize(stmt);
		stmt = NULL;
		if (rc != SQLITE_DONE)
			goto failed;
	}
	rc = sqlite3_exec(db, "RELEASE botsoak_entry", NULL, NULL, NULL);
	if (rc == SQLITE_OK)
		return SQLITE_OK;
failed:
	sqlite3_exec(db, "ROLLBACK TO botsoak_entry", NULL, NULL, NULL);
	sqlite3_exec(db, "RELEASE botsoak_entry", NULL, NULL, NULL);
	return rc;
}

#endif
