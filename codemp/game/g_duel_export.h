#ifndef G_DUEL_EXPORT_H
#define G_DUEL_EXPORT_H

#include "sqlite3.h"

/* The ratings database is attached as priority_rating when minElo is enabled.
 * Ratings are current, not a snapshot of skill at the time of the recording. */
static inline int G_DuelExportSelect(sqlite3 *db, sqlite3_int64 afterId,
	int minElo, const char *exclude)
{
	static const char *selection =
		"INSERT INTO temp.duel_export_selection "
		"SELECT s.id FROM LocalDuelTrackSummary s WHERE s.id>?1 AND NOT ("
		"COALESCE(s.source_context,'duel')='duel' AND EXISTS ("
		"SELECT 1 FROM LocalDuelTrackParticipant p "
		"WHERE p.summary_id=s.id AND p.participant_kind IN (1,2) "
		"AND EXISTS (SELECT 1 FROM LocalDuelTrackParticipant b "
		"WHERE b.summary_id=s.id AND b.participant_kind=0) "
		"AND (?2<>'' AND (p.elo_key=?2 COLLATE NOCASE OR p.participant_key=?2 COLLATE NOCASE "
		"OR p.participant_key=('user:'||?2) COLLATE NOCASE) OR "
		"(?3>=0 AND p.elo_key<>'' AND "
		"(SELECT COUNT(*) FROM priority_rating.LocalDuel d WHERE d.type=s.type "
		"AND ((d.winner=p.elo_key AND d.winner_elo>-998) OR "
		"(d.loser=p.elo_key AND d.loser_elo>-998)))>=3 AND "
		"(SELECT CASE WHEN d.winner=p.elo_key THEN d.winner_elo ELSE d.loser_elo END "
		"FROM priority_rating.LocalDuel d WHERE d.type=s.type "
		"AND ((d.winner=p.elo_key AND d.winner_elo>-998) OR "
		"(d.loser=p.elo_key AND d.loser_elo>-998)) "
		"ORDER BY d.end_time DESC,d.rowid DESC LIMIT 1)<?3))))";
	sqlite3_stmt *stmt = NULL;
	int rc;

	rc = sqlite3_exec(db, "CREATE TEMP TABLE duel_export_selection(id INTEGER PRIMARY KEY)", NULL, NULL, NULL);
	if (rc != SQLITE_OK)
		return rc;
	rc = sqlite3_prepare_v2(db, selection, -1, &stmt, NULL);
	if (rc == SQLITE_OK)
		rc = sqlite3_bind_int64(stmt, 1, afterId);
	if (rc == SQLITE_OK)
		rc = sqlite3_bind_text(stmt, 2, exclude ? exclude : "", -1, SQLITE_TRANSIENT);
	if (rc == SQLITE_OK)
		rc = sqlite3_bind_int(stmt, 3, minElo);
	if (rc == SQLITE_OK)
		rc = sqlite3_step(stmt);
	if (stmt)
		sqlite3_finalize(stmt);
	return rc == SQLITE_DONE ? SQLITE_OK : rc;
}

static inline int G_DuelExportSelectCommands(sqlite3 *db)
{
	return sqlite3_exec(db,
		"CREATE TEMP TABLE duel_export_commands("
		"summary_id INTEGER,participant_key TEXT,rel_time INTEGER,event_index INTEGER,"
		"PRIMARY KEY(summary_id,participant_key,rel_time,event_index)) WITHOUT ROWID;"
		"INSERT OR IGNORE INTO temp.duel_export_commands "
		"SELECT summary_id,participant_key,rel_time,event_index FROM LocalDuelTrackEvent "
		"WHERE event_type='command_sample' AND summary_id IN (SELECT id FROM temp.duel_export_selection) "
		"AND participant_key IS NOT NULL AND rel_time IS NOT NULL AND event_index IS NOT NULL",
		NULL, NULL, NULL);
}

#endif
