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

## 6. Do not
- Claim cause, intent, or planning. Say "associated with".
- Build cells from three or fewer players without marking them weak.
- Treat opener outcome as responder outcome, or count a missing snapshot as zero.
- Stop and call the task complete before the plan is done or genuinely blocked. Keep a TODO list.
- Change bot C code. Rules go to the owner as a written spec, which the cloud session implements.
