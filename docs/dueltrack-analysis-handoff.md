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

## 7. Sequence-analysis status and method rules (Gemini rounds)

No bot AI change is approved from the telemetry yet. Every round so far (View C matched
control, 5-20 s spreads, FP-to-HP slopes, footing/yaw, H1/H2/H5 scripts) was reviewed and
found confounded, circular or buggy. Counter-PTK 750/1100 ms stays as is.

Verified facts:
- `Dueltracks` is a release tag; `type=21` is Arcade; geometry is sampled (use ASOF and cap
  the gap); dedupe key is `(parent_id, participant_key, event_index)`; join is
  `events.parent_id = sessions.record_id`.
- Data scale: 83 human-vs-human FF duels (4 humans), 524 human-vs-bot FF duels (13 humans,
  one has 203). Treat 3-player cells as weak; run leave-one-player-out.
- `force` rows log when FP drops; drain repeats each frame, so use rising edges (gap >= 300 ms
  or FP rise). Grip needs the same edge rule. There is no kick event type
  (`knockdown_followup` is the nearest). `saber_return_punish` fires on any saber flight.
- Labels (overcommit, punish_success, reset_success, pressure_success, counter_success,
  force_to_saber) are derived from FP/HP/range, so using them as evidence is circular.

Bugs to avoid (all seen in Gemini scripts):
1. Row-multiplying joins (`SUM(p_n)` over a join with per-player rows).
2. `COALESCE(hp, 0)` and `COALESCE(snapshot, current)` turn missing data or deaths into
   zeros or "no change". Keep NULL; report death/end-of-duel separately; cap snapshot lateness.
3. `A`/`B` labels from sorted keys. Use roles (starter `S`, responder `R`) plus kind.
4. n-gram outcomes taken from a different actor than the grouping actor.
5. Lateral "first response" joins that include NULL-token rows (regen, damage, range).
6. "none_able" used for "no logged action". Define `could_act` (e.g. FP >= 20 for pull).
7. Look-back windows that include the event itself (`t BETWEEN t-600 AND t`).
8. Outcomes measured from the opener instead of the response; drain heal not removed.
9. Guessed footing codes for crouch-jump/roll; verify against `g_account.c` first.
10. Comparing to a "no opener" baseline that is all-negative; compare reactions to each other
    within an opener and state bucket.

Counter reference (Shade's manual): saber throw -> block (best), evade, drain the thrower;
grip -> nine survivals; PK/PTK -> crouch-jump, counter-pull, push, rage, absorb, heal; kick ->
pull within ~250 ms and back off ~450 ms.

Next queries owed: ordered token stream with role labels; 3-5-grams with matched controls;
responder-perspective 20 s exchanges; HP-per-FP exchange rate with drain-heal separated;
throw outbound vs return; bot-personality APS; hand-check 10 raw chains.
