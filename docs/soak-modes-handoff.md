# Handoff: new soak modes (route connectivity, saber-throw isolation navigation, flipkick reaction lab)

For the local Copilot that has the `.bsp`/`.nav` files and the dueltrack/strafetrack data
(`Desktop/dueltracks`). Do the analysis first, then implement in the order of section 6.
Check every name below against the repo before using it (see the verified list in section 0).

## 0. What already exists (verified)

- `bot_soakmode` (`g_xcvar.h`): 1 = unattended saber soak / trial weighting, 2 = cycle recorded
  route starts with no humans, 3 = also while humans only spectate. Route soak is
  `BotSFJ_RouteSoakThink` / `BotSFJ_RouteSoakEnabledNow` in `ai_main.c`; route weighting uses
  `bot_strafetrial`. Documented in `docs/bot-cvar-outline.md`. **Extend this; do not invent a parallel gate.**
  Add new modes as new values or a separate `bot_soakprogram` bitmask, and keep every mode
  behind the same "no humans playing" rule.
- Routes: `BotSFJ_*` in `ai_main.c`, helpers in `ai_strafejump.h`, route data in `g_strafe_route.h`.
  Hop trust: `BotSFJ_TrackHopTrustedForSpeed`. Intents: `BOT_SFJ_INTENT_NAVIGATION/RETREAT/PURSUIT`.
- Recording/export: `bot_strafetrack`, `exportStrafeTrack`, `G_StrafeTrack*` in `g_account.c`.
- Learning: `g_bot_learning.h/.c`, additive bonuses capped at `BOTLEARN_BONUS_CAP`.
- Saber throw: `NewBotAI_ApplySaberThrowInput`, `NewBotAI_HasSafeSaberThrowClearance`,
  `NewBotAI_SaberThrowTrace`, `NewBotAI_UpdateSaberThrowPass`, `NewBotAI_SaberThrowShouldHold`,
  `NewBotAI_AdjustSaberThrowLead`.
- Flipkick: `bs->flipkickInputTime`, `bs->flipkickJumpHeld`, `bot_fkduration`,
  `NEWBOTAI_FLIPKICK_PREFERRED_RANGE`, `NEWBOTAI_IMMEDIATE_FLIPKICK_RANGE`,
  `NewBotAI_ShouldForcePulledFlipkickOverride`, `NewBotAI_ShouldSkipPullForNaturalFlipkickPTK`.
- Databases: `dueltracks.db` (`LOCAL_DUELTRACK_DB_PATH`) and `data.db` in `g_account.c`.
- Route combat: `BotNav_ShouldHoldCombat(bs)` gates route-runner combat. Recorded routes yield to
  visible combat only while grounded.

## 1. Concept check: saber-throw isolation navigation

My understanding, to be confirmed against the throw code and recordings:

1. A thrown saber (`FP_SABERTHROW`) orbits/hovers and is steered by the thrower's view angles.
   It travels roughly along the view direction and returns when blocked or recalled.
2. "Isolation" means keeping the saber alive in open space while the *body* travels, by
   choosing the view direction so the saber never touches geometry that would end or deflect it.
3. Human pattern in corridors:
   - Yaw first to **far points** (long sight lines = most free space for the saber).
   - Hold each point about **100 ms**, cycling 2-3 points of a triangle or full circle in
     **under 300-400 ms**. The saber then mostly stays in place (the target keeps changing so it
     never commits to a wall).
   - Or hold the view **parallel to the corridor walls** (long axis) the longest, or flip
     180 degrees forward/back along the corridor or doorway axis.
4. **View and movement are decoupled.** Movement keys are chosen in the *goal* frame, then
   converted to the current view yaw. If the view points behind, the bot presses backward
   (S) so the body still progresses toward the goal. The wish direction toward the goal stays
   constant while view yaw changes.
5. Measure of success: saber alive time, distance the body travelled toward the goal during that
   time, number of saber wall hits/early returns, and time lost versus normal travel.

Do not claim this is confirmed until you have checked the throw lifecycle in `w_saber.c`
(throw, hold, return, wall collision) and a few recorded human throws.

## 2. Soak A: strafe-route connectivity and landing repair

For a map/.bsp/.nav baseline and implementation-oriented route-grid handoff, use
`docs/route-soak-navigation-handoff.md`.

### 2.1 Analysis (local data, report numbers together with the query)
- Per map: route start/end positions (`strafetrack_*.csv`, route nodes), waypoint graph from
  `.nav`/`.bsp`. Output a table of route starts, the distance to the nearest waypoint and to the
  nearest other route end, and which route endpoints are **islands** (no route or walk link).
- For each route: success/fail counts, failure types (short, long, sideways, hazard, stall) and landing
  error vector in the route frame (forward/lateral/vertical miss).
- Hop trust data: which routes are trusted but fail on drift.
- Out-of-sight spots: positions where a duel track loses enemy visibility. Cluster them
  (see Soak B/escape routes below) and mark those near route starts or ends.

### 2.2 Behaviour
- **Near-start entry.** When a route start is within a small radius `R` (start with 96-160 u,
  tunable, never through walls or hazards) and a straight walkable approach exists, a bot may
  join the route from an *offset entry point* instead of walking to the exact node. Offset
  entries are tried in soak, scored like routes, and promoted to the connectivity graph only
  after enough successes (suggest 5 resolved, success rate above 70%, no deaths).
- **Fast goal re-targeting.** Use the entry graph so a new goal (an escaping opponent) picks
  the route with the lowest *entry cost + route time*, including offset entries.
- **Failure repair.** After a failed hop (short, long, sideways) generate one variation per attempt
  of: start yaw offset, strafe key timing, jump-hold duration, forward-hold. Choose the variation
  from the failure direction (short -> hold jump longer or begin earlier; long -> shorter;
  sideways -> yaw correction opposite to the lateral error). Keep a per-route table of
  variation -> outcome and exploit the best after N trials with a small exploration rate.
- **Escape routes.** Tag route segments that break line of sight (see 2.1 out-of-sight clusters)
  as `escape` or `chase` capable. Do not change route legality; only add selection weight.

### 2.3 Safety (unchanged)
Never drop hazard, trigger_hurt, lava, slime, nodrop checks. Offset entries and variations are
*improvised* jumps and keep **every** hazard check, even when `bot_strafe_trusthuman 1`.
Learned weights are additive, capped bonuses and never override legal-action, movement-safety or
defense-recovery gates. Soak runs only with no humans playing (as `bot_soakmode`).

## 3. Soak B: out-of-sight (LOS-loss) spot learning

- Record, per map, a **LOS-loss event** when a bot loses sight of its opponent (position of both,
  velocity, who was chasing or fleeing, ms until sight regained, outcome of the next 5 s).
- Cluster positions into cells (for example 128 u grid, merge adjacent) and keep
  `cell -> {losses, chaser_wins, escapee_wins, avg_regain_ms, best_exit_dirs}`.
- Helpers (pure, `static inline` in a new header such as `g_bot_soak.h` so Boost tests can reach them):
  cell key, cell merge, score update, exit-direction selection.
- Use: a fleeing bot gets a small additive bonus for routes ending in a high-escape cell;
  a chasing bot gets a bonus for predicted-exit cells. Same cap and gates as section 2.3.

## 4. Soak C: saber-throw isolation navigation practice

A soak program where bots travel waypoint-to-waypoint while **sustaining a saber throw**.

Controller (bot input only; goal movement is chosen independent of view):
1. Each frame compute the goal wish direction `W` from the normal navigator.
2. Pick the **isolation view target** from a small candidate set: the far points (traced
   clear distance from the bot, e.g. 8-16 yaw samples, reuse `NewBotAI_SaberThrowTrace`),
   corridor axis forward, corridor axis backward. Rank by clear distance and by whether
   the point is safe for the saber (`NewBotAI_HasSafeSaberThrowClearance`).
3. Hold each target `hold_ms` (start 80-130, jittered), cycle 2-3 targets within a
   `cycle_ms` of about 300-400, or alternate corridor axis +/- 180 degrees. Never snap faster than the
   existing yaw rate limits make plausible.
4. Convert `W` into forward/right move keys for the *current* view yaw each frame
   (this is what gives the S key when the view points backward).
5. Throw lifecycle: throw, hold while sustained, recall when objectives need it, with
   `NewBotAI_SaberThrowShouldHold` as the baseline. Isolation must not delay defense recovery or
   reaction to gripkick/pull.

Learning (same scoring idea as strafe routes: attempts, successes, running score):
- Context key: corridor width bucket, corridor-axis relative to goal, number of open far
  points, `hold_ms` bucket, `cycle_ms` bucket, pattern (`triangle`, `axis_flip`, `axis_hold`).
- Outcome per attempt: saber alive ms, saber wall hits, distance progressed, hit on opponents (if any), bot death.
- Table: `context -> {tries, saber_alive_ms_sum, progress_sum, wallhits, score}`; pick the pattern
  by epsilon-greedy with a cap. Tuned parameters only change `hold_ms`/`cycle_ms`/pattern.

Soak run: pick random waypoint pairs (or marked start/goal pairs) on a corridor/doorway map,
run throw-travel, log the outcome, repeat. Also vary the start point, throw timing and recall.
This is a separate program from the open-arena duel soaks. Once it works, isolation becomes an
action in duel chain tiers 3 and above.

## 5. Soak D: flipkick reaction lab (bot vs bot, overnight)

### 5.1 Ground rules
- **Moving trials: both bots move and learn.** Each trial draws the opponent from a pool: the
  current learner (mirrored), frozen earlier snapshots, scripted human input timelines taken from
  dueltracks, and the stock bot. Promote a change only if it does not regress against the whole
  pool (avoids A-beats-B-beats-C cycles). Live play mixes the top options so bots stay
  unpredictable.
- **Determinism.** Inputs are quantised to server frames (`sv_fps`, default 40 = 25 ms; check the
  real server value). Express timings in frames and log `sv_fps` and kick-related cvars per run.
- **Reaction latency** is a learned parameter with a floor cvar (can go to 0).
- Bots run at level 10 with mistake cvars off.

### 5.2 Evidence from the complete Dueltracks release
The full data has 177 event CSVs (5.82M rows), 802k geometry rows and 11 maps. It is mostly
`mp/ffa3`. The partial handoff sample therefore must not be used as the basis for the soak.
Record `sv_fps` and kick cvars in the soak, but they are not present in the current CSVs.

**Kick impact correction.** `decision/note=flipkick` is logged at kick impact, not at jump onset.
2,915/2,914 bot rows have melee `damage_source=2` 0-99 ms later. It must not detect attempts or
failed kicks. Use `upmove` onset instead: previous sample <=0, >=700 ms since the previous onset,
horizontal distance <200 u, and geometry age <=150 ms. Classify for 900 ms; count melee hits from
`damage_source=2`.

Across 9,343 reconstructed attempts (bot 4,023; named user 2,207; iphash human 3,113), bots
kicking humans had:

| Defender state | n | defender hit rate |
|---|---:|---:|
| Grounded advancing | 832 | 31.5% |
| Grounded other/airborne | 2,733 | 15.8-16.2% |
| Jumped -400..+100 ms | 1,925 | 26.0% |
| No matching jump | 2,098 | 13.7% |
| Closing >=250 u/s | 514 | 32.5% |

The result is evidence that an advancing defender or a counter-jump can increase the chance of
denial. The prior S/W-fake sample is underpowered: full data has 47 S→W attempts and 50 W→S
attempts, with defender-hit rates around 34% and 26%. Treat those timing patterns as hypotheses,
not proven causes. A W-only context is broader (n=2,899), but is not evidence for a single fake.

**Countering incoming swings.** Across 13,758 incoming `swing_start` events, a bot defender
successfully counters in 27.7% of 0-150 ms responses and 31.7% of 150-300 ms responses, versus
16.0% at 300-800 ms and 8.6% with no swing. Bot defenders below 100 u have 16.7% counter success
and 34.3% attacker damage; at 100-150 u success falls to 6.1%. Grounded advancing gives 14.0%
counter success versus 8.2% while retreating. Holding S at swing start gives 8.5% counter success
and 25% hit-failure rate. These are the first S1/S2 context bins.

**Human chains.** The complete chain analysis has 102,450 overlapping token rows. Rank distinct
duel segments, not chain rows. Preserve the first 1.5 s chain gap and the 1 s post-last-token
outcome window.

| Priority | Sequence | Human segments | Wilson lower bound | Human net |
|---|---|---:|---:|---:|
| 1 | THROW>PULL | 280 | 64% | +16.4 |
| 2 | PULL>THROW>PULL | 113 | 65% | +16.8 |
| 3 | SW>THROW>PULL | 99 | 69% | +20.2 |
| 4 | PULL>KICK>PULL>THROW | 209 | 56% | +14.9 |
| 5 | PULL>KICK>PULL>THROW>PULL | 82 | 65% | +17.6 |
| 6 | THROW>PULL>KICK>PULL>THROW | 115 | 61% | +16.9 |

Bots are weaker on THROW>PULL (36% positive vs 68% for humans). De-prioritize PULL>PULL,
DRAIN>PULL and SW>SW. These figures are evidence of observed outcomes, not proof of mechanics.

### 5.3 Trial, reset and arena
- Private force duel. Before every trial teleport both bots and reset position, velocity, view,
  hp, armor, force, saber style/state, animation timers, debounces and active powers.
- **Arenas are marked by hand on wide open maps.** Add a `soakmark` command (new, does not exist
  yet): the user stands at the arena centre; the server validates it with radial traces (walls),
  a grid of down-traces (flat floor, ledges) and the existing hazard/trigger checks, then rejects
  it or reports the usable radius. Store anchors per map in `botsoak.db`. Spawns are generated
  inside the radius. Discard (and count) trials where a bot touches a wall or leaves it. Fully
  automatic arena search is a later option.

### 5.4 What varies, on every move and every response
Each chain step samples its own: distance at the start of the step, approach angle, closing speed,
response delay, deliberate wait, W/S/A/D onset, switches and release (before, during and after the
action), jump frame and hold, yaw offset and yaw motion, pitch, saber style, hp/force band.
Level 1 also covers retreat-hold length (0-300 ms) and the fake (retreat then last-moment forward
step before the kick).
Later-step distances: replay the prefix from reset and use movement in the gap, binning the actual
distance; or, where no mid-animation state matters, teleport straight to the chosen distance.

Outcome per trial: who hit first, damage dealt/taken, knockdowns, time to resolution.

### 5.5 Controlling variance
1. Harness proof: repeat one script about 200 times and measure the outcome spread first.
2. Paired trials: identical reset and seed, one variable changed.
3. Swap sides and roles, shuffle option order, run a control trial every N to detect drift.
4. Screen one factor at a time, then sample combinations of the factors that matter (Latin
   hypercube). A full grid is too large (5x3x4x4x5x3 is already 3,600 cells).
5. Successive halving: every option gets a minimum quota, weak ones are dropped.
6. Rank by Wilson lower bound; separating 50% from 60% takes about 400 trials per option.
7. Sparse deep contexts back off to the parent context's estimate.

### 5.6 Progression (each tier gated)
PK = pullkick, PPK = pull-pull-kick, PTK = pull-throw-kick.

| Tier | Content |
|---|---|
| T0 | Harness and reset reproducibility, measure trials per hour |
| T1 | Approach + flipkick vs flipkick: distance, W/S fakes, jump frame, strafe, latency |
| T2 | Every counter to one kick: counter-kick, backstep, sidestep, push, swing, drain, roll, throw. Test jump-counters and 100-160 u distance first |
| T3 | THROW>PULL, PULL>THROW>PULL and other pull/throw variants; then pull, push, drain (tap/hold), saber attacks by style and direction, and throw isolation |
| T4 | 2-move: KICK>PULL>THROW, SW>THROW>PULL, PK, swing -> kick, kick -> kick, throw -> pull, knockdown follow-ups |
| T5 | 3-move: PTK variants and counters, PULL>KICK>PULL>THROW, PPK, PK -> escape -> re-pull |
| T6 | 4-5 move chains with all counters |

Gate to the next tier: top options have enough trials, ranking is stable over two batches, no pool
regression. Re-run lower tiers after upstream changes.

Chain tree: node = state + action, children = every legal response. Each counter gets a minimum
quota; only promising or human-frequent branches go deeper. Reach a node by replaying its prefix
from reset, and discard trials whose arrival state is outside the node's bin.

Throughput is an assumption until T0: 8 parallel private duels at about 3 s per trial is about
9,600 trials per hour.

## 5A. Soak E: saber-only duel (extends soak mode 1)
**Main goal:** in live saber-only play bots counter incoming attacks more readily, evade better
when countering is poor, and press more aggressively.

**Today:** `bot_soakmode 1` wakes unattended bots, weights under-tried routes and, with
`g_newBotAITarget -5`, runs continuous saber duels. Saber counter trials record three entry delays
or a reposition in `LocalBotCounterV2`, scored by net damage over 2 s, least-sampled first. There
are no controlled resets and no technique-vs-technique comparison. Add this as a new program bit;
leave mode 1 behaviour and existing tables intact.

**Tiers**
- S0: inventory hard-coded and learned techniques (swings per style/direction, fans, wiggle, poke,
  parry counter, sweep yaw, recipes, learned sequences) and script each repeatably.
- S1: technique vs technique with roles swapped, same style first, then cross-style.
- S2: per matchup vary start distance, delay, wait, movement inputs, yaw speed (plausible rates
  only), yaw offset angle and pitch.
- S3: replay failed encounters (net damage lost or whiff) and add a follow-up swing or an escape
  (backstep, side strafe, circle escape, jump away, throw).
- S4: 3, then 4-5 move chains with every legal counter.

Reset, variance control, gates, `soakmark` arenas and `botsoak.db` are the same as in section 5.

**Responses and scoring**
- For each incoming attack sample: counter-attack, evade, evade then re-attack.
- Score net damage first, plus capped credit for a landed counter and for regaining initiative.
  Damage-free evasion counts; fleeing without re-engaging scores low.
- Prefer countering when it is at least as good as evading (Wilson bound). Evade when countering is
  clearly worse, health is low or the counter is out of reach.

**Live use**
- Consult results at the existing counter decision points (`G_BotCounterChoice`,
  `G_BotCounterRecipeBonus`). Soak counter evidence is currently capped at four effective samples,
  so give validated soak results their own larger but bounded weight. Human-opponent evidence still
  ranks higher.
- Blue/yellow never pick the weak vertical swing, never DFA, and nothing bypasses legality,
  recovery or movement safety.

**Acceptance** (learning on vs off, against replayed human inputs, the stock bot and real human
duels): counter attempts and hits per incoming attack up, attacks initiated up, damage taken per
exchange not worse, net damage up. Keep `bot_soak_learn 0` until a matchup passes.

## 5B. Learning and storage (all soaks)
- **New database file** (`botsoak.db`, in the same folder logic as `LOCAL_DUELTRACK_DB_PATH`;
  separate from `dueltracks.db`/`data.db`). Use `PRAGMA journal_mode=WAL`, a `schema_version`
  table, batched transactions and an integrity check on open; if it fails, rename to
  `botsoak.db.corrupt` and start fresh. No raw frame rows.
- Tables:
  - `soak_cell(category, level, ctx_key, option_key, tries, wins, losses, draws, dmg_sum, score, updated)`
  - `soak_run(run_id, started, sv_fps, cvars_json, trials, notes)`
  - `soak_losspot(map, cell, ...)` for Soak B, `soak_route_var(map, route, variation, tries, ok, ...)` for Soak A,
    `soak_isolation(...)` for Soak C.
- **Simplified export**: `exportSoak` writes one small CSV (a few thousand rows) of **aggregates only**:
  `category,level,ctx_key,option,tries,wins,losses,win_rate,wilson_lo,score`, plus a one-page summary
  (best option per context, contexts with too few tries). No per-trial rows by default
  (`-trials` for a capped sample).
- **Self-learning in the server**: at map/start load, read `soak_cell` into a cache (like
  `g_bot_learning.c`). `G_SoakBonus(category, ctx, option)` returns an additive capped bonus
  (reuse `BOTLEARN_BONUS_CAP`) used only to choose between *already legal* options or to
  shift timing within a small window (for example +/-1-3 frames). It must never override
  legal-action, movement-safety or defense-recovery gates. Only entries with enough tries and a
  positive Wilson lower bound can produce a bonus. Cache is read-only during live play with humans;
  updates are written by soak runs.
- Put testable math in a header (`g_bot_soak.h`): Wilson bound, score update, bucket keys, epsilon-greedy pick;
  tests in `tests/bot_soak.cpp`.

## 6. Suggested order
1. Confirm the complete-data findings against the local CSV rerun and the SQL scripts. Record
   map, distinct-session, distinct-segment and Wilson lower-bound sample sizes.
2. Shared trial harness: `g_bot_soak.h`, `botsoak.db`, reset, `soakmark`, `exportSoak`, tests.
3. Soak D tier 1 (flipkick).
4. Soak E S1 (saber-only).
5. Soak A near-start entry and failure repair on top of the existing route soak.
6. Soak B LOS-loss helpers (data collection can start passively with `bot_learninglog`-style logging).
7. Soak C isolation navigation practice.
8. Higher tiers of D and E.

## 7. Cvars and docs
Add via `XCVAR_DEF(name, "default", NULL, CVAR_ARCHIVE, qtrue)` in `g_xcvar.h`, never
`trap_Cvar_Register`. Suggested: `bot_soakprogram` (bitmask: 1 route connectivity, 2 LOS spots,
4 throw isolation, 8 flipkick lab, 16 saber-only duel), `bot_soak_trials` (per-run cap), `bot_soak_explore` (epsilon),
`bot_soak_learn` (read learned bonus in live play, default 0 until validated). Document
everything in `docs/bot-cvar-outline.md`.

### Observer mode (`bot_soak_observe`, proposed, default 0)
- `0`: soak stays unnoticed. It runs only with no humans connected; any connecting human pauses it.
- `1`: the owner can watch. Soak programs keep running while humans are connected, including
  others who are playing. This overrides the "no humans" rule used elsewhere in this document.
- Observers join as spectators and follow soak bots. Verify that spectators can see bots in private
  duels and hear/see their sabers; fix visibility for spectators if not.
- Humans are never targeted, teleported or challenged by soak bots, and soak arenas are not used
  while a human is inside them. Discard trials a human interferes with.
- Spectators following a soak bot see a short line: program, tier, matchup and trial number.
- Server-admin cvar only. It changes nothing about legality, hazard or learning gates.

## 8. Acceptance
- `bot_soak_observe 1`: a spectator can follow and watch every soak program; with `0`, soak pauses
  as soon as a human connects.
- With no humans: each program runs unattended for hours with no crashes; `botsoak.db` stays small
  and passes `PRAGMA integrity_check`.
- With `bot_soak_observe 0`, a human joining ends or pauses soak within a second and restores
  normal bot behaviour.
- `exportSoak` produces a CSV well under a few MB for hundreds of thousands of trials.
- Learned bonuses are capped, disabled when `bot_soak_learn 0`, and never bypass hazard checks.
- `make UnitTests && ./UnitTests` passes with new tests for the pure helpers.
