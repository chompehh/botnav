# Handoff: analysing and shrinking dueltrack data on a Linux machine

## 1. Why exports are so big, and what already exists

A full `exportDuelTrack` produced 177 event parts. Three things dominate the size:
frame-level `command_sample` rows (and their matching geometry rows), bot-versus-bot duels,
and duplicates across incremental exports. Existing export controls (`docs/bot-cvar-outline.md`,
"Tracking export commands") already cover much of what you want:

| Goal | Already available |
|---|---|
| Drop idle/frame-level movement | `-priority` omits `command_sample` rows and their geometry (use `-fullcommands` to keep them) |
| Drop low-skill humans | `-priority` excludes humans with 3+ rated duels in the mode and latest rating below 1100; `-minelo N` changes it, `0` disables |
| Drop one account | `-exclude identity` (only when playing a bot) |
| Only one mode | `exportDuelTrack saber` or `force` |
| Only new data | `-after ID` |
| Small first look | `exportDuelTrack summary`, `exportTrackSummary` |
| Fewer parts | `bot_trackexport_partmb` (1-2000; default 2000) |

Not available yet (proposals, not implemented): an idle-frame filter for
the *events* stream, and a Parquet/DuckDB export. Bot-vs-bot duels are already excluded at record time (`G_IsTrackedDuelEligible`), so no filter is needed.
Do not implement these without checking `g_account.c` (duel export code) for how filters are
applied; the learned/evidence aggregates must stay consistent with the selected sessions.

Quality rule: filter whole *duels* (sessions) rather than thinning rows inside a duel. A duel
with frames removed cannot be replayed or measured for timings; a whole duel dropped only
reduces sample size.

## 2. Recommended export recipe (no quality loss for the analyses we do)

1. Server: `exportTrackSummary`. Read it to see which mode/map has data.
2. Server: `exportDuelTrack force -priority -timestamped`. Humans-vs-bots with decent humans,
   no frame samples. This is what most behaviour questions need (reaction timings, token
   sequences, force reactions, HP swing).
3. Only if a question needs movement or aim: `exportDuelTrack force -priority -fullcommands
   -minelo 1300` (stricter humans) for that one question, not a standing export.
4. Keep `manifest.csv`; it lists every expected part and row count so you can detect missing
   parts.

Likely further savings (measure first, see section 4): skipping bot-versus-bot duels after
confirming their share; most of that data tells you about bots, not humans.

## 3. Local setup on a Linux laptop

```sh
sudo apt install python3-venv sqlite3
python3 -m venv ~/dt && . ~/dt/bin/activate
pip install duckdb pandas pyarrow
mkdir -p ~/dueltracks/raw ~/dueltracks/parquet && cd ~/dueltracks/raw
# Links are in the release body, not assets:
gh api repos/chompehh/botnav/releases/tags/Dueltracks --jq .body > ../links.md
grep -o 'https://[^) ]*' ../links.md | sort -u > ../urls.txt
xargs -n1 -P4 curl -fsSLOJ < ../urls.txt        # 4 parallel downloads
```

Some parts contain latin-1 bytes. The repo script re-encodes them; run it for every report:

```sh
python3 scripts/dueltrack_report.py ~/dueltracks/raw          # needs duckdb
python3 scripts/dueltrack_report.py ~/dueltracks/raw --saber-evidence --release-dir ~/dueltracks/raw
```

Convert once to Parquet (typically 5-10x smaller, 10-100x faster to query):

```python
import duckdb, glob
con = duckdb.connect()
for kind in ("events", "geometry"):
    files = sorted(glob.glob(f"raw/dueltrack_{kind}*.csv"))
    con.execute(f"""COPY (SELECT * FROM read_csv({files!r}, union_by_name=true, all_varchar=true,
                     encoding='latin-1', ignore_errors=true))
                    TO 'parquet/{kind}.parquet' (FORMAT PARQUET, COMPRESSION ZSTD)""")
```

Events and geometry have different columns; `all_varchar` plus `union_by_name` mirrors the
repo script's loading rules, so cast numbers explicitly. Remove exact duplicate rows in
general reports. Dueltrack_learned rows count only when `(ctx_key & 0x60000000) = 0x60000000`.
`participant_kind`: 0 bot, 1 account human, 2 guest human. `power` uses DUEL_TRACK_POWER
codes (0 push, 1 pull, 2 grip, 3 drain, 4 rage, 5 absorb, 6 protect, 7 heal, 8 speed,
9 seeing, 10 unknown), not FP_ enums.

## 4. First queries: measure where the size goes

Report these with the SQL that produced them.

```sql
-- rows by participant kind (how much is bot-vs-bot depends on the duel's opponent kinds)
SELECT participant_kind, count(*) FROM 'parquet/events.parquet' GROUP BY 1 ORDER BY 1;
-- rows by event type
SELECT event_type, count(*) n FROM 'parquet/events.parquet' GROUP BY 1 ORDER BY n DESC;
-- rows per duel (parent_id) distribution
SELECT quantile_cont(n, [0.5,0.9,0.99]) FROM
  (SELECT parent_id, count(*) n FROM 'parquet/events.parquet' GROUP BY 1);
```

If a column name differs, run `DESCRIBE SELECT * FROM 'parquet/events.parquet'` and adapt.
Then compute the human-human, human-bot and bot-bot split by joining participants per
`parent_id`, and the share of rows in `command_sample`. Decide filters from those numbers,
not from guesses.

## 5. Using other AI for free, safely

- Never upload the raw CSVs or any file that has account names, IPs or `user:` keys
  (`-exclude` and the manifest are not anonymisation). Share aggregates only.
- Run the SQL locally; give the AI the *schema, the question and the aggregated result*
  (tens to a few hundred rows). Free tiers cannot read gigabytes and will hallucinate if given
  truncated raw data.
- Prompt template:

  > Context: Jedi Academy full-force duel bot AI. Read `docs/ff-concepts-handoff.md`.
  > Question: <one measurable question>. Data: <schema and aggregated table>. Query used:
  > <SQL>. Return: the finding with confidence, 3 when/then rules for the bot, what must not
  > break, and an acceptance check I can run. State what the data cannot show.

- Handoff back to this repo: paste that response with the SQL. The repo maintainer (me)
  checks every function, field and cvar it names against the code first.
- Cheap helpers: Gemini (large context for the schema plus report output), a local model
  through Ollama for summarising query output, DuckDB's own CLI for fast exploring.

## 6. Mod and client improvements to make recording better

Proposed, in order of value; none are implemented:
1. Idle-frame option for `command_sample`: skip samples whose input, view change and
   position are unchanged since the previous sample, but store an explicit "gap" count so
   timing analysis stays exact.
2. Export per-duel rating snapshot at capture time (currently the filter uses current
   rating, not the rating at the time of the duel).
3. Parquet or zstd-compressed CSV parts (`.csv.zst`) to cut the upload size, if a compression
   library is acceptable in the build.
4. Client: a recording indicator and an optional "mark this duel" bind so the owner can
   flag good human duels for priority analysis.
5. `exportTrackSummary` additions: share of rows by participant kind and by event type, so
   section 4 can be answered in-game.

Each change needs a unit test in `tests/` using engine-free helpers, a manifest update, and
a doc entry in `docs/bot-cvar-outline.md`.
