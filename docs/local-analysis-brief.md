# Brief for the local Copilot: what this analysis is for and how to do it

Read this first, then `ff-concepts-handoff.md`, `dueltrack-analysis-handoff.md` (sections 6-7), and
`~/ja_analysis/findings.md`. Standing rules (aggregates only, show SQL, "associated with", HP and FP
separate, n>=30, >=3 players, max_player_share, leave-one-player-out, no bot C changes) live in `AGENTS.md`.

## 1. Purpose
The owner wants evidence for how **Full Force (FF) bots should play**, because strong humans plan
several moves ahead (like chess) and our bots mostly react. The output is not a pile of tables. It is
a short list of **specific, testable bot behaviour rules** ("when X, at range R, with FP F, do Y")
that can be written as capped, additive learned preferences. Each rule needs the full situation
behind it, not a token count.

A token string like `pull>jump>flipkick>throw` is only a label. It is unreadable as strategy until each
step has its situation. Do not claim planning, reasoning or counters from token strings alone.

## 2. Concepts you must know before reading any number
- **Flipkick**: a back flip off a wall or surface that kicks. Export: `torso_anim` 1247
  (`BOTH_WALL_FLIP_BACK1`, `g_account.c:2017`). It is a mobility and knockdown tool, usually
  followed by a power. Anims 1153/1159/1162 are landings, not kicks.
- **PK / PTK**: pull-kick (pull a target, flip kick about 0.5 s later; valid when the enemy is airborne,
  knocked down, using a power or swinging) and pull-throw-kick (pull plus saber throw plus kick; about
  30 shield + 20 HP and about 40 FP, two in a row is about 100 damage). Pull and push cost 20 FP.
  See `ff-concepts-handoff.md` section 2.
- **PPK** (owner's definition): Pull-Pull-flipKick, or any push/pull combination followed by a flipkick
  (Push-Pull-Flipkick and so on). Used at longer range and for anti-drain: the stuns keep the opponent
  unable to act or drain long enough to regenerate FP for a PTK, a long-range saber throw or a toss kick.
- **Toss kick** (owner's definition): a saber throw that is held and maintained while the player moves in
  toward the opponent, so both the throw and a flipkick land. It deals about the damage of a PTK without
  spending FP on push or pull. It is highly effective and currently one of the easiest ways to beat our
  bots, so analyse it as a priority.
  - Detect: a `throw_start` whose throw is still active (before its `throw_end`) while the thrower closes
    distance (geometry closing speed above zero) and a flipkick rising edge occurs inside that window.
    Separate it from PTK (a pull within about 1 s before the throw) and from a plain throw.
  - Per toss kick record: release distance (`throw_start.amount`), `throw_yaw_offset`, approach speed and
    footing, thrower and victim FP and HP, time from release to flipkick, `throw_end` hit/miss and
    throw damage, kick damage (victim `damage` rows by `damage_source`), the victim's reaction in the
    window (block, evade, drain the thrower, absorb, counter-throw, back off) and whether it was
    available (FP, footing).
  - Compare humans against bots (kind 0) and against bot victims. Report how often bots defend a toss
    kick versus a plain throw, which defense works and how early. This is the highest-value input for
    a bot counter-rule.
- **Counters** (Shade's manual): saber throw is answered by block, evade, drain the thrower, counter-throw,
  absorb. Grip by 9 survivals and crouch-jump. PK/PTK by crouch-jump, counter-pull, push, rage, absorb, heal.
  Kick by pull within about 250 ms of landing, or backing off about 450 ms.
- **Poke**: any aim offset with a counter-turn inside a swing's arc. Humans start the offset toward the
  swing's start side, yaw INTO the opponent, then reverse, often with a back-and-forth "wiggle" that
  breaks defense. Bots do vertical/staff poke well but lack a horizontal counter-yaw.
- **FP economy**: FP does not regenerate while any power except drain is active. Drain heals the drainer,
  so HP-gain metrics favour drain by construction. Remove drain-heal before comparing HP per FP.
- Actor `kind`: 0 bot, 1 account human, 2 guest. Many human keys are the same few people.

## 3. Method: cross-reference many factors at every step
For each step of a sequence build one wide row. Never judge a step from one column.

| Factor | Source |
|---|---|
| Distance, closing speed | `geometry` self_x/y/z, enemy_x/y/z, self_v*, enemy_v* (66 ms cadence, ASOF backward, cap lag) |
| Momentum, vector, airborne | geometry velocities; `grounded`, `self_footing`, `enemy_footing`, `enemy_grounded` |
| HP+armor and FP, both players | per-player timeline built from own `self_*` rows and the opponent's `enemy_*` rows |
| Opponent state | `enemy_defense`, `enemy_recovery`, `enemy_stance`, `enemy_saber_move`, knockdown events |
| Own state | `saber_move`, `torso_anim`, `saber_stance`, `defense`, `recovery` |
| Aim | `self_yaw`, `target_yaw_error`, `aim_*`, `throw_yaw_offset`, `command_yaw` (usercmd cadence for humans) |
| Outcome (hit or miss) | see section 4 |
| Time | gap to previous and next step, attack_elapsed_ms |

Rules: outcomes come from the **responder's own** timeline, NULL stays NULL, rising edges for repeating
tokens, dedupe events on `(parent_id, participant_key, event_index)`, join `events.parent_id =
sessions.record_id`, `sessions.type` 1 = FF, 0 = saber-only, 21 = Arcade (ignore). `learned_evidence.session_id`
does not match `sessions.record_id`.

## 4. Hit and miss signals (verified in `g_account.c`)
- Saber throw: `throw_end` has `amount` = damage dealt in flight and note `hit`, `miss` or `unknown`
  (about line 6467). `throw_start` amount = release distance.
- Swings and force: `span_start`/`span_end` with `span_kind` and outcome `damage_observed`,
  `no_damage_observed`, or `capture_incomplete` (about line 2525). Drop `capture_incomplete`.
- Flipkick and PTK: no outcome event. Use the victim's `damage` rows filtered by `damage_source` (MOD)
  and `damage_attacker_key`, with a window chosen from the data (for example the 90th percentile of
  attack-to-damage latency per action). "No damage row" is unknown, not a miss. Check which MOD kick
  damage uses first.
- `saber_return_punish` fires on any saber flight, not only the return. `defense.amount` can be circular with
  damage. Game labels (overcommit, punish_success, reset_success, pressure_success, counter_success,
  force_to_saber) are generated from FP/HP/range, so they are not independent evidence.

## 5. Work plan (do all of it; do not stop after one table)
1. **Step table.** One row per action step (flipkick, pull, push, grip, drain, throw, swing, jump,
   evade, defense) with every factor in section 3, a hit flag from section 4, and the gap to the
   neighbouring steps. Assert row counts and sanity before use. Cache as Parquet.
2. **Validate by eye.** Print 15 full sequences (all factors, one row per step) and check them against
   `g_account.c` and the manual. Say in plain words what each sequence shows.
3. **Situation then action.** For each important situation (opener, range band, footing, FP bands for both
   players, opponent defense/recovery state), report which responses are followed by better victim
   outcomes, split by reaction time. Compare within a situation, not against a pooled baseline.
4. **Toss kick, PPK and PTK.** Detect and tabulate each (section 2 definitions), landed versus not, with
   the full per-step context, human versus bot, and the victim's defensive options and timing.
5. **Counters.** For each opener in the counter list in section 2, measure how often each counter is
   available (FP, footing, range), how often it is used, how fast, and what happens to HP and FP of the
   responder afterward. Separate "could have acted" from "did nothing".
6. **Sequences over 5/10/20 s with landed steps only.** Rebuild flipkick+throw/PTK combos counting only
   landed steps per matchup. Add retry detection (identical rising edges within a window) and
   change-of-plan rates (switch, repeat, retreat) after a miss versus after a hit.
7. **FP economy.** HP per FP exchange with drain-heal removed, controlling for start lead, footing,
   knockdown, airborne.
8. **Bot vs human gap.** For the same situation key, compare what humans do against what the bots do
   and their outcomes. The gaps are the candidate bot changes.
9. **Report.** For every candidate rule: the situation, the action, the numbers (HP and FP separate), n,
   duels, players, max_player_share, LOPO result, the SQL, and a caveat. Mark each as
   `ready`, `needs more data`, or `reject`. Renumber `findings.md`.

## 6. Extra plan steps
Do these before step 9 (Report) of the work plan: **step 7a, anti-drain** (section 7) and **step 7b,
responsiveness** (section 8). Use the same cell rules and the step table from step 1.

## 7. Anti-drain (owner priority; probably the hardest skill and needed to beat high-level players)
### Concept
- Drain: spend FP in 5 FP steps, the victim loses up to 4 FP, the drainer gains 4 HP. Never used below 20 FP.
  The drainer regenerates about 5 FP before the victim does, so drain favours whoever starts it.
  Drain lock: both players drain and the one with the FP and HP edge wins.
- Anti-drain means denying the opponent a safe drain so they cannot heal. Techniques (manual and
  `tutorial-curriculum.md` rows 103, 131-133, 138, 145, 210):
  1. Retreat and keep range above drain range (`MAX_DRAIN_DISTANCE` 512) or break line of sight around cover.
  2. Long-range saber throws. A throw dumps our FP so the opponent gains nothing from draining us,
     and the thrown blade threatens them while they drain.
  3. PPK / PTK spam (pull and push stuns with kicks): they keep the opponent stunned or unable to act,
     so no drain starts, and they buy time to regenerate FP for a throw, PTK or toss kick.
  4. Pure aggression: stay in the opponent's face with high DPS so drain is unsafe (a drainer is
     stationary and committed).
  5. Speed or rage-speed rush against a low-HP drainer (rage, speed, forward flipkicks even if gripped).
  6. Use pull on a draining opponent (draining is a pullable state).
  7. Counter-measures by the drainer: roll-drain, speed around corners, tapping drain right after a
     thrown saber returns while the thrower's FP is low, punishing an anti-drainer who dumped FP to zero
     with PK.
- Core tradeoff: dumping FP denies drain but leaves nothing for defense (grip break, pull, absorb), so
  the question is when each technique is worth its FP and exposure.

### What the bots do today (verify, do not trust this summary blindly)
- `NewBotAI_GetAntiDrainWeight` (`ai_main.c`, search by name), `bot_antidrainbias` (default 0 means off).
  It only triggers when the enemy can drain, the bot has a saber out, and either low FP (<=25) vs enemy
  FP>=20, or an anti-drain pressure state (`NewBotAI_ShouldUseAntiDrainPressure`: HP+armor lead >= 30,
  FP lead >= 20 out of drain range or >= 40 with >= 60 FP inside it), or FP deficit >= 20 with HP lead >= 30.
  Weight adds for low enemy HP, low own FP and lightning range, and feeds throw, lightning and PK weights.
- `NewBotAI_SaberThrowAntiDrainDump` (`ai_combat_tuning.h`): dump throw only if aggression leaning, enemy
  hurt, drain-capable and in drain range, no immediate threat, FP >= 20, leaving < 10 FP, and HP+armor lead below
  `NEWBOTAI_PTK_ADVANTAGE_LEAD`. Earlier data: bots that ended under 10 FP while ahead netted -20.5 HP+AP
  over 6 s (n=66) vs -3.7 keeping 25+ FP (n=443).
- Gaps to test: no explicit retreat-out-of-drain-range behaviour tied to anti-drain, no PPK spam loop as an
  anti-drain tool, bots have no response to "enemy is about to drain" beyond weights.

### Questions the data must answer (all with the step-table context: range, footing, velocity, HP, FP)
1. **Drain starts.** For every drain rising edge, record the drainer's and victim's HP, FP, range, footing,
   velocity, whether the victim was stunned, in knockdown, swinging or retreating, the previous 3 s of
   the victim's actions, and how many FP the drain lasted. What did the victim do in the 3 s before the
   drain that left them open?
2. **Safe versus unsafe drains.** Classify each drain as interrupted (drainer damaged, pulled, pushed,
   knocked down, or victim left range within 1 s), or completed. What predicts an interrupted drain
   (victim pressure type, range, drainer FP)? Report drainer HP gain and victim FP loss, plus what the
   drainer lost while draining (the damage they took).
3. **Denial techniques.** For each technique in the concept list, find episodes where an opponent
   with HP deficit and FP >= 20 did NOT successfully drain for the next 5, 10, 20 s, and what the
   anti-draining player did. Compare against episodes where drain succeeded. Count drain attempts
   per 60 s and healing gained per 60 s by matchup and by whether the opponent was a high-Elo human.
4. **Dump throws.** Throws made at FP under 10 afterward: what was the opponent's FP, HP, range, did
   they drain afterward, did the throw hit (`throw_end`), and what happened to HP, FP both sides over
   5/10/20 s? Compare high-Elo humans against bots. Prior numbers above are only directional.
5. **PPK/PTK spam as denial.** Chains of push/pull plus flipkick at range: how often the opponent
   drained in the window afterward, how much FP the chain cost, and whether FP regenerated enough for a
   follow-up throw, PTK or toss kick.
6. **Retreat as anti-drain.** After a drain attempt by the opponent, or when they have FP and we are
   behind, how often did the top humans increase range above 512, break line of sight, or turn?
   Closing speed and footing matter here.
7. **Drain locks.** Both draining: who wins, by FP and HP difference at start and range, and when the
   losing side's best exit was (speed, rage, throw, break range, pull).
8. **Bot gap.** Bots with `bot_antidrainbias` 0 versus humans: drain denial rate and heal gained per 60 s.
   Which techniques do humans use that bots never use?

## 8. Responsiveness (make bots faster to counter and to be aggressive)
- Goal: higher-level bots must react within the human median window or faster to enemy actions and take
  initiative earlier. Level 10 already has zero configured delay; this is about the code's own reaction
  gating, readiness windows and decision cadence (`NewBotAI_GetReactionBonus`, counter-PTK readiness,
  `NewBotAI_ReactToBeingGripped`, `NewBotAI_TryReactiveForcePull`, `NewBotAI_GetThrowSurvivalDefense`,
  saber counter readiness).
- Measure, per matchup and per stimulus (opener) and with the opener's context: the time from the
  enemy's rising edge to the responder's first deliberate reaction. Report the distribution
  (p10, p25, median, p75, p90) for humans and for bots separately, only for situations where the
  responder could act (FP, footing, not stunned). Do not use a pooled all-situation baseline.
- Then find: (a) which stimuli bots answer later than humans, (b) whether a faster answer is associated
  with a better outcome for the responder, within the same situation, (c) how long bots wait before
  starting their own offense after a good opportunity (enemy knocked down, drained, thrown out of
  range, FP low), and (d) how often bots take no action when the human median would have acted.
- Existing code constants of note: counter-PTK pull readiness window 750-1100 ms at range 400 (do not
  change without data pointing to about 600 ms), post-kick escape, throw survival defenses.
- Output: a table of stimulus -> human median reaction ms -> bot median reaction ms -> outcome
  association, with n, players, LOPO. Include a short list of candidate window changes.

## 8b. Answers to the step 1-2 questions, and long-horizon scope (added after the first local run)
- **Toss kick detector.** `throw_start` fires when `saberInFlight` rises and `throw_end` when it falls
  (`g_account.c`, search `DUEL_TRACK_EVENT_THROW_START`), so a flipkick edge between them is the
  right test. A held throw is a long flight. Add these filters instead of dropping the idea:
  flight duration `throw_end - throw_start` (print its distribution first and pick the held
  cluster from the data), thrower closing speed over the flight, and `saber_position_valid` with
  `saber_x/y/z` vs the opponent position (is the blade near the opponent at the kick?). A kick edge at the
  same ms as `throw_end` is the blade returning, not a toss kick: require kick edge at least 150 ms
  before `throw_end`. Keep the pull-in-last-1s exclusion. 35 candidates is fine: report it as
  descriptive and widen by also scoring ALL throws with a kick within the flight, then by flight duration.
  The throw missing while the kick lands is expected: the throw is pressure and the kick is the damage.
- **Kick hits vs grip kicks.** Exclude kicks within 1.5 s of the actor's own grip span (grip kick) and
  report them as a separate token class `gripkick`. `damage_source` (the MOD) on the damage row
  also distinguishes kick damage; list its values by class.
- **Long horizon (required).** Stop analysing 3-7 step chains. Build windows of 5, 10 and 20 s per
  duel and per player. For each window report net HP+armor and FP of both sides at start and end,
  time spent per range bucket, mean closing speed, time retreating vs advancing (footing code 2 vs 1),
  and counts of rising-edge actions by class. Then ask what the window winners did: PPK/throw
  frequency, drain denied or drain taken, retreats, and recovery to FP>=40. Keep fixed windows
  and event-anchored windows (from a drain start, a knockdown, a heal, or FP crossing 20).
- **Escape and chase.** Detect chase (sustained closing, advance footing, target FP/HP lower) and escape
  (sustained retreat from a closer enemy) episodes of at least 2 s. Report: what ended them, damage taken
  while escaping, whether retreat broke drain range (512) or line of sight, and what the escaper did
  with FP (throw, speed, regen). Compare high-Elo humans with bots.
- **Map-aware retreats.** Duel `geometry` has positions; join the duel's map (in `sessions`, check the column)
  and bin positions into a coarse grid (for example 128 unit cells) per map. For each escape episode, record
  the cell path. Find cells and corridors humans repeatedly retreat through (at least 3 players, at least
  30 episodes) and where retreats succeed. Cross-check with the strafe tracks: the strafe
  route tables (`exportStrafeTrack`, the `Strafetracks*` releases, `scripts/strafetrack_report.py`)
  give recorded human routes with start/landing nodes, speeds and bot deaths. Treat them as
  candidate retreat paths: overlay escape cells with route start/landing nodes per map and report
  overlaps. Use ALL strafetrack CSVs (inputs part1..4 are snapshots, check
  `docs/bot-cvar-outline.md` around the `Strafetracks4` note before combining). The goal is a
  list of named places per map (grid cell, direction, success rate) a bot could retreat to, not a
  general claim.
- **Report format for steps 7-8.** For each finding: stimulus or situation, window length, n, players,
  max_player_share, LOPO, HP and FP effects separately, and the query. End with ready / needs data / reject.

## 8c. Review of the steps 3-8 run (corrections before the next run)
- **My 8b toss-kick rule was too strict; revert it.** The local run found the flipkick edge is effectively
  CONTACT time (98% of hits within 100 ms). A toss kick lands as the thrower arrives, often just before
  the blade returns, so a kick edge near `throw_end` is legitimate. New test: any non-gripkick flipkick
  edge in `[throw_start, throw_end + 500 ms]`, thrower closing, no pull in the 1 s before the throw.
  First print the distribution of `kick_edge - throw_start` for ALL throw+kick pairs (any flight length)
  and look for a cluster. Also use the saber columns: `saber_x/y/z`, `saber_position_valid`, `aim_*` are
  in the `events` table (see `g_account.c` event column list), NOT geometry. Join them from the thrower's
  event rows nearest the kick. Ask the owner for 2-3 known toss kick examples (duel id and time) as ground truth.
- **Dump-throw comparison (7a-2) is unsafe as written.** The ASOF join uses `f.t >= t+10000` with no
  upper bound, so the "10 s later" row can be far later or the duel's last row. Bound it (9-11 s) and drop
  rows without one. Dump (FP 20-29) vs keep (50+) is also confounded by who was already losing and
  by recent FP spending; stratify by HP+armor lead band and opponent FP band before reading it. Do not
  conclude "dumps deal less damage" yet.
- **Reaction times (7b) are not usable as a window change.** `rx` is the first logged token of ANY kind,
  including idle movement or a reflex swing, and `rx_ms` quantiles are among responders who reacted only
  (7-26% did not). Redo per stimulus with RELEVANT responses only (pull/push/defense/evade/crouch-jump
  for a kick; block/evade for a throw; break/pull for grip), report the no-response share
  as censored (not dropped), and use survival-style percentiles (median including non-responders as
  >1500). Compare bots by `controller_skill` and by `.jkb`.
  Also fix the WHERE precedence in 7b (the `or` clause).
- **Step 4/5 caveats are right**: a flipkick hit flag after a pull is not the stun payoff, and reaction
  tokens are not outcomes. For PK/PPK measure the damage/HP+armor change over the 2 s after the
  pull (victim timeline) and whether the victim acted during the stun, versus a pull with no kick.
- **Window winners (6) are circular**; replace with anchored windows: from a drain start, knockdown,
  or FP crossing 20, compare outcomes at +5/10/20 s by what the player did first, stratified by start state.
- **Still to do**: escape/chase episodes, map-aware retreats and strafetrack overlay, retry/change-of-plan
  on landed-only sequences, FP economy with drain-heal removed. Do these next, in that order.

## 9. Do not
- Claim cause, intent, or planning. Say "associated with".
- Build cells from three or fewer players without marking them weak.
- Treat opener outcome as responder outcome, or count a missing snapshot as zero.
- Stop and call the task complete before the plan is done or genuinely blocked. Keep a TODO list.
- Change bot C code. Rules go to the owner as a written spec, which the cloud session implements.
