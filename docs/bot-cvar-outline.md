# Bot AI Cvar Outline

This document describes all cvars added for the NewBotAI system and how they relate to one another.

## Console inspection

Run `botcvars` from the server console or through RCON to print the current registered bot
behavior, difficulty, and related Force/duel cvars. Values are read at command time, so this
is useful for checking the active settings after executing a config or test preset.

## Core Enable

| Cvar | Default | Description |
|------|---------|-------------|
| `g_newBotAI` | `0` | Master switch. 0 = legacy bot AI, 1 = NewBotAI combat logic. |
| `g_flipKick` | `0` | Engine-level flipkick enable. 1 = JA+ style, 2 = flood-protected, 3 = JK2 style. Required for flipkicks and PTK combos. |
| `g_saberduelflipkick` | `0` | Allow flipkicks in private saber-only duels when `g_flipKick` is enabled. Replicated to compatible clients for prediction. |
| `bot_navigation` | `1` | Enable waypoint-based navigation pathing while NewBotAI is active. |

Recorded force-jump hops adapt their hold per route node and speed context after clear
short or long landings. Improvised upward strafe jumps can also try a force hold when
levitation is legal and the full predicted arc is safe; their bounded map-local results
are kept separately by takeoff, target, Speed state and levitation level. Trials change
by 40 ms (or the equivalent 16u height), bounded to 200 ms; successful holds are retained
in route stats. Sideways misses and predicted hazards do not train the hold. Existing
route safety and human-route trust rules remain.
Yellow and red horizontal pressure keeps moving forward during the swing; red also
uses the existing stance-specific learned recipe selection. Defense and movement-safety
gates still take priority.

## Targeting

| Cvar | Default | Description |
|------|---------|-------------|
| `g_newBotAITarget` | `-1` | Target selection mode. `-1` = default (closest), `-2` = humans only, `-3` = target nearest and issue/accept duels while otherwise fighting normally, `-4` = prefer humans then bots and default to force-duel offers while retreating/healing instead of attacking, `-5` = like `-4` but default to saber-duel offers, `>=0` = force specific client index. |
| `bot_targetdistance` | `4096` | Max distance at which bots will acquire, keep, or keep waypoint-pursuing a target through walls. If the target exceeds this distance, the lock is dropped unless a new in-range target is found. |
| `bot_target_timeout` | `3000` | How long (ms) a bot keeps its current lost-sight combat lock before fully falling back to normal navigation when it is not using waypoint pursuit retention. |
| `bot_duelcorner` | empty | Optional single peek hint: `set bot_duelcorner "mapname x y z"`. Coordinates are the visible peek position, not the hidden cover position. The hint is considered only on that map when within 145 units; collision, ground, hazard, sight and power checks still apply. Clear the cvar to use automatic probes alone. |
| `g_newBotAITargetDistance` | `4096` | Declared but currently unused (superseded by `bot_targetdistance`). |
| `bot_lowhangingfruitHP` | `40` | HP threshold below which a target is considered "low-hanging fruit" (easy kill). |
| `bot_lowhangingfruitdistance` | `1024` | Preferred cvar for the max distance at which bots will prioritize low-HP targets over a nearer normal target. |
| `bot_lowhanginfruitDistance` | `1024` | Legacy alias for `bot_lowhangingfruitdistance`; spelling intentionally omits the second `g`. |

In duels, a grounded bot that has just lost sight can probe nearby safe walking
positions for a brief Drain peek and return, or pause behind cover at low health
against a drain-capable opponent. It first searches for a safely reachable
position farther behind cover, checking the last-seen enemy position against
the bot's center, head and both sides; if no deeper position is safe, its current
position must pass those cover checks. Peek and cover probes track the opponent's
current position through the wall and favor a safe peek in its direction; a
Drain or attack still requires actual visibility and normal power legality. Danger,
damage, movement recovery and route ownership interrupt the tactic. These are
transient probes, not a persistent learned map of corners.
With positive aggression and an advantage, a newly lost low-health or
drainlocked opponent instead triggers a chase toward the last-seen position.
This intent can be latched while airborne, without taking input ownership away
from the current hop.
The pursuit latch can retain that goal for up to two seconds while selecting a
safe route; objective, retreat and route-safety gates still apply.
Positive aggression can instead select an offensive peek: the bot moves to a
safe visible point and can throw its saber with normal launch-clearance checks,
then attempt a push or pull, or briefly use lightning. At close range it yields
to normal combat and pullkick logic instead of insisting on returning to cover.
On strafe routes, nearby valid opponents within 512 units (including behind the
bot or through walls) can inform pursuit or escape, bounded by `bot_targetdistance`.
Awareness does not claim route input or make a hidden opponent visible.
On a recorded route, a nearby visible target is remembered for up to five
seconds after it was last seen, including just before takeoff; after an airborne
hop it can be reacquired on landing if visible and the existing combat and
objective priorities permit it.

## Aggression System

The aggression bias is the central personality axis. It flows through `BotGetAggressionBias()` which combines:

```
base = carrying any flag ? bot_flagaggressionbias : bot_aggressionbias
BotGetAggressionBias = clamp(clamp(base, -1, 1) + healthComponent*bot_healthbias + forceComponent*bot_forcebias + hateLevelAggressionBias, -1, 1)
```

| Cvar | Default | Range | Description |
|------|---------|-------|-------------|
| `bot_aggressionbias` | `0` | `[-1, 1]` | Base aggression. Positive = aggressive, negative = defensive. Feeds into nearly every combat decision. |
| `bot_flagaggressionbias` | `-0.5` | `[-1, 1]` | Replaces the base aggression while carrying a red, blue or neutral flag; normal base aggression resumes immediately after losing/capturing it. Health, Force and `.jkb` personality adjustments still apply. Set below `bot_aggressionbias` for more defensive carriers, or equal to it to preserve the same base. In CTF/CTY, flag recovery, carrier escort and balanced attack/defense roles take priority over discretionary hunting. Forced roles remain authoritative except for urgent flag recovery; nearby threats, flag thieves and hard hits still permit combat. |
| `bot_healthbias` | `0` | `[-1, 1]` | How much current health shifts aggression. At 1: full HP = +1 aggression, 0 HP = -1. |
| `bot_forcebias` | `0` | `[-1, 1]` | How much force-point advantage shifts aggression. At 1: full FP advantage = +1 aggression. |
| **Per-bot `.jkb` `hatelevel`** | `3` | `1-5` | Not a cvar, but feeds into aggression as `hateLevelAggressionBias`. Higher hatelevel = more aggressive personality. |

**How aggression is consumed:**
- `BotGetAggressionWeightedBonus(bs, biasPercent, maxBonus, aggressiveOnly)` scales a bonus by `aggressionBias * biasPercent/100 * maxBonus`. Only applies when aggression is positive (for `aggressiveOnly=true`).
- Retreat thresholds: `hardRetreatHealth = 30 - aggression*25`, `softRetreatHealth = 60 - aggression*35`.
- Light-side Protect normally requires its activation cost plus 50 FP, adjusted by ±10 for aggression; at 20 HP or less the reserve is waived, not the actual activation cost or legality checks. Absorb needs only its activation cost. Ordinarily a dark-side opponent also requires a usable, affordable Absorb after Protect. Against a visible nearby saber attack, including while knocked down, a light-side bot may instead use legal Protect with only its activation cost; without `FT_FORCECOMBO` it must first stop Absorb after its minimum hold. Active nearby dark powers, incoming throws and grip take priority. Protect is stopped below its reserve unless health is critical; both defenses stop after the threat passes and the engine's minimum activation time has elapsed.
- A bot with under 20 FP retreats from nearby drain, a dark-side opponent, or, on the dark side, an absorbing opponent, subject to existing escape and hazard checks. Against a nearby dark-side opponent, a low-FP light-side bot saves for Absorb and attempts it when affordable, while retaining reactive counterpull priority. Dark-side bots may pursue a visibly healing enemy and defensive, injured bots may release an acquired grip for a legal recovery drain; the drain is revalidated after the engine releases the grip animation.
- In full-force combat, a visible opponent with at least a 40-point HP+armor lead when the bot is under 40 HP, or any FP lead when the bot is under 30 FP, triggers recovery. A dark-side bot under 35 HP with a drainable opponent tries to approach into Drain range, hold a safer distance, or retreat if too close, instead of running indefinitely. It waits for at least 25 FP and the engine's power gates before approaching for Drain. Lost-sight recovery favors pursuit and a legal corner Drain peek; actual casting still requires visibility, range, aim and power legality. Ordinary flee intent can yield when the bot is ready and no nearby projectile or other danger demands escape; objective goals, recent damage, emergency defenses, light-side defensive recovery, safe movement and existing route ownership still take priority. Light-side bots may use legal recovery Heal. Saber-only duels are unchanged.
- Level 8+ bots with level-3 Rage may activate it late in a confirmed level-3 Grip, before the 3-second choke, at 10–40 HP and 75+ FP. In full-force combat, active Rage and its ten-second recovery prioritize retreat over ordinary offense; once the minimum hold expires, the bot stops Rage when a visible opponent is beyond Drain range plus 128 units. During recovery it attempts legal Drain against visible, vulnerable enemies in range when immediate danger permits. While Rage or severe-disadvantage recovery is active, retreat wall escapes exclude the options that move through or attack the enemy; a legal vertical wallrun or ordinary safe retreat remains available. Knockdown and Grip reactions still take priority.
- In discretionary Force choices, levels 8–10 progressively reduce the influence of attack-category and aggression biases and adjust eligible scores using current HP, armor and both players' FP. An FP deficit reduces Pull, Grip, Lightning and especially Throw scores; a large HP+armor deficit further reduces Grip and Throw, while a vulnerable low-health opponent softens these reductions. Eligible Drain gains weight when health is missing and the opponent has FP. These are preferences, not new legal-action or emergency-defense overrides; levels below 8 retain their prior scoring.
- After a recent observed Push or Pull visibly displaces a level 8+ bot without stunning it, the bot can immediately Pull the same attacker back once per push effect, with more than 40 HP, at least 40 FP, 70–400 units of range, and existing aim, visibility, power and immediate-danger checks. It does not infer a displacement solely from a Pull animation, and it does not queue a blind kick.
- At levels 8–10, additional situational weights favor an eligible Throw against a non-imminent visible swing; Pull or, when injured, Drain against an airborne saber; Pull or Throw against an active Drain or Grip; and Pull or Throw against active Heal. Push and Pull lose weight against active Absorb. These weights are scaled with skill and only apply to already-eligible actions; immediate saber and collapse danger suppresses the offensive bonuses.
- When a level 8+ bot selects an eligible throw against an exposed, non-imminent saber swing at 120–400 units, it does not automatically add the usual Pull or Push combo. This preserves Force for subsequent decisions rather than spending on every counter-throw.
- Against a visible nearby active Drain, a level 8+ bot only starts a selected counter-throw with an existing safe lateral/retreat input or a safety-checked sidestep; exclusive flipkick movement also qualifies. If it cannot establish that movement, it defers the throw rather than launching stationary. An already airborne throw is governed separately by its hold and safety rules.
- Light-side recovery against either side starts at 80% HP when healing is available, at the `bot_absorbFP` retreat threshold, before Absorb's final second, or below 40 FP under unabsorbed drain. Recovery can acquire and continue an escape route despite visible combat; on landing it can replan a non-retreat route, while objectives, immediate defense and route safety retain priority. At under 75% FP or 80% HP, the bot releases Absorb when its minimum hold expires and no immediate Force threat exists, allowing regeneration or healing; it avoids discretionary reactivation during that recovery. A nearby dark-side opponent capable of Drain is normally treated as a threat even before casting. If the light-side bot has at most 80% HP and lacks a substantial HP+armor or FP advantage, it may instead release Absorb to regenerate and attempt legal Heal even without separation. Active nearby Drain, Grip or Lightning, incoming grip, and imminent saber threats still take priority. This exposed recovery can spend the usual 20 FP Heal reserve; other recovery Heal retains it. Pursuit allows a smaller reentry budget (Absorb cost plus 40 FP and 90% HP); unavailable healing does not hold reentry. A completed recovery clears even when separated so the bot can resume engaging. Observed fleeing light-side opponents with low HP or FP, or with Absorb active beyond 320 units, also trigger dark-side pursuit before healing starts; existing defense and movement-safety gates still take priority.
- Light-side bots versus a dark-side opponent fight in bursts. While Absorb is up, aggression gains +0.15 at 40 FP, +0.30 at 60, +0.45 at 80 and +0.60 at 90 (plus `bot_ls_aggressionbias`). A burst is spent below 40 FP even when ahead; an already committed PPK/PTK or scheduled kick may finish with at least 10 FP, without overriding health-based severe recovery or immediate defense. Health alone forces recovery when the burst is spent or HP is at most 40%. Legal throw-first PTK is preferred at the default PTK bias against dark-side opponents (negative bias retains the opt-out). PPK has a baseline chance against healthy dark-side opponents without requiring antidrain bias, with extra weight while airborne or Absorb is active; airborne bait pulls keep normal power, range and defense checks.
- Light-side recovery seeks safe escape routes or target-facing back-diagonal movement, then holds position once out of sight or beyond Drain range plus 128 units and no recent damage or active Force threat remains. It releases Absorb after the minimum hold when no active threat requires it; mere enemy Drain capability does not prevent recovery. It heals and banks at least 90% of maximum FP and 90% HP when Heal is available before reentry, accounting for Absorb's activation cost after reactivation. Absorb reset no longer permits a 10-FP-reserve reentry. Fully recovered bots resume pursuit from cover and reactivate Absorb as they enter range. While retreating on foot or on backward routes, legal Push may deter a follower every 600 ms (25 FP, 30 with Absorb up); it is not restricted to route takeoff. Retreating bots retain the existing 600 ms sight grace.
- A visible opponent one conservative kick, saber throw or nearby saber hit from death takes priority over discretionary retreats and conservation, independent of aggression or antidrain bias. Kick projections ignore armor; throw and swing projections include it. Unavailable attacks, route ownership, immediate saber threats, grip, knockdown, defense recovery and unsafe steps do not gain a finishing override.
- Vertical wallruns (retreat wall escape) need a grounded bot moving at 120+ units/s into a flat wall that stays solid up to 120 units, and are not retried for 4 s after a failed attempt.
- PTK stays weighted whenever it is legal: a workable lane (aware, within 512 units, facing within 70 degrees) replaces the strict commit window, an unstable lane is discounted to 70% instead of vetoed, and a baseline bonus applies. While saving FP for a PTK under budget, plain saber throws are suppressed. Throws that follow PTK, a Force stun/displacement or a fast-moving opponent aim directly; only standalone flying throws plan a route around the opponent's defense.
- In stable, legal light-side pullkick windows, PK and throw-first PTK receive extra selection priority over routine Force choices. Against dark-side opponents, a legal close Push that cannot be countered also gains stun-kick priority. The `bot_ptk_aggressionbias` preference adjusts that priority; a disabled or unsafe action remains unavailable, and emergency defenses and recovery still win. Recovery suppresses discretionary saber attacks rather than letting new swings obstruct escape.
- PK, PPK, PTK and pulled-counter setup timing projects both players' horizontal relative velocity, including lateral divergence and retreat, rather than only forward closing speed. Before a scheduled jump the bot rechecks the target and current trajectory; a stun-only throw combo also requires the stun still to be active. This is a linear estimate, not a guarantee of contact or a substitute for engine and safety checks.
- Against a nearby grounded light-side opponent who can Pull, a dark-side bot without a substantial advantage avoids some exposed kicks, new saber swings, Grip and saber throws while preserving counters and opportunities against incapacitated or airborne opponents. Eligible Drain remains available. Experimental 90-degree lateral retreat is disabled by default via `bot_smartRetreat`; ordinary safe back-diagonal retreat remains available.
- Against an unabsorbed light-side opponent, a dark-side bot with at least 35 FP and no Force deficit can favor Drain to deny recovery even at full health. It stops extending this extra pressure if Absorb returns or its reserve or lead falls; existing drainlock and survival checks remain in control.
- Pursuit recognizes outward runs at 300 u/s, or 250 u/s with positive aggression or an advantage. Positive aggression reduces the chase-start distance even without an advantage; a neutral bot with an advantage also starts closer. Defensive disposition, objective and movement-safety rules still apply.
- When a target disappears outside objective modes, aggression and a health advantage weight a choice between pursuing its last known position or roaming; in duels, waiting 2–15 seconds is also possible. A waiting bot first moves toward a nearby covered point when the existing walking and cover checks find one, stopping on arrival, a blocked path or after 1.2 seconds. A wait is followed by roaming; a visible enemy or damage interrupts it. Lost-target pursuit still respects `bot_target_timeout`, and escape and recovery take priority.
- On a latched pursuit route, rising ordinary jumps can use repeated jump presses to attempt flipkicks against a visible opponent. Force-jump holds, nearby walls, and the existing flipkick restrictions take priority; route safety checks remain unchanged.
- Saber counter selection has a skill-scaled post-hit decision delay, reaching zero extra delay at level 10. Level 10 can also prepare an ordinary attack within one command of an idle saber's weapon timer expiring. Engine legality and saber-defense recovery still gate the attack.
- Level-3 cone Drain aims to include more enemies and avoid allies; at 40% health or less it favors including allies for faster recovery. With friendly fire enabled and no nearby enemy, a critically injured bot may also Drain allies when legal. Line Drain keeps its normal enemy aim.
- Saber throw defense break: a fleeing target favors pull, a closing target favors push, and otherwise skill 7+ or positive aggression favors pull. Casts are timed for saber contact and use the engine's level-dependent range and targeting restrictions.
- Airborne throws and throws within 1.2 seconds of a flipkick attempt limit downward launch pitch to the target's body from the recent saber-base position (or bot origin if unavailable). The normal launch-clearance test still applies; in-flight steering remains separate.
- On entering a duel or changing between full-force and saber-only combat paths, stale recovery, force-choice, combo and saber-planning commitments are cleared. An already airborne saber is not recalled by this reset.
- **Disposition (negative aggression).** Below −0.15 the bot keeps its distance instead of always closing in. The kite range grows from 160 u at −0.15 to 600 u at −1. Every 2.5 s the bot rolls whether to engage for 1.2–2.2 s; the chance falls from 100% at −0.15 to 10% at −1. It always engages when cornered (touching a wall within 128 u) or when the enemy is open (knocked down, getting up, saber thrown, or at 25 HP+AP or less while weaker). Otherwise it retreats inside the kite range (wall escape or diagonal retreat, and strafe routes) and strafes sideways up to 200 u beyond it. In saber-only duels the saber controller resets instead of advancing; counters are kept. At −0.15 and above the old logic is unchanged.
- Lightning: fires at/above `bot_lightningdistance` for bots that know lightning and have a usable lightning level. Normal bursts last 2–3 s; a long-range corner peek instead holds while the opponent stays visible at 800–2048 units, reassessing if they close, visibility is lost, force runs out, or a safety gate intervenes. Long-range peeks use levels 1–2: level 3 is a 300-unit arc, and level 1 has an engine-limited burst duration. After actual lightning damage, a disadvantaged bot stops trading lightning; it retreats or, with positive aggression, over 50 health and a legal Drain, approaches from under 900 units and prioritizes Drain in range. Objective and emergency safety gates still apply. `bot_lightningbias` must enable lightning. The engine stops lightning when the button is released and then debounces it for 1.5–3 s; the 25-force cost only gates the start. While lightning is active the bot aims about 8 units above the target's head: the bolt is traced from the caster's waist, so that view line carries it through the upper body.

## Combat Behavior Biases

A qualifying lightning-to-Drain response releases the bot's own lightning first,
keeps a safe approach while that hand animation clears, then waits for normal
Drain legality before casting. Final input filtering also prevents another
chooser from restarting the unwanted lightning trade.

Chance weights are clamped to 0-100 by `BotGetChanceBiasPercent()`. Preference weights (saber throw, PTK, antidrain push, the force-choice category, pull/grip/drain/absorb scores and saber fan weights) use `BotGetSignedBiasPercent()` and accept −100 to 100: 0 keeps the old behaviour and negative values reduce the technique below its old floor, to a quarter of its discretionary weight and no preference bonus at −100. Legacy attack weights can also use `BotGetAggressionWeightedBonus()`; the new saber controller uses `bot_fanbias` directly to weight coordinated horizontal techniques without gating basic attacks.

| Cvar | Default | Description |
|------|---------|-------------|
| `bot_smartRetreat` | `0` | Opt-in experimental sideways retreat: enables 90-degree, pure A/D retreat footwork and sideways backward-route takeoff. At `0`, bots retain target-facing safe back-diagonal retreat and ordinary inverse-key strafe escapes. Does not disable retreat routes or relax collision, hazard, legal-action or defense checks. |
| `bot_ls_aggressionbias` | `0` | Signed (-1..1) aggression added only to light-side bots fighting dark-side opponents, on top of the FP-tier burst aggression. Forced to feed into the shared aggression bias used by force, health and aggression weighting. |
| `bot_absorbFP` | `20` | Force threshold input for light-side recovery, clamped to 0–100. The retreat threshold is the average of this value and the Protect reserve (`50 - aggression*10`), so default neutral aggression retreats at 35 FP, defensive at 40 and aggressive at 30. This weights recovery, not permission to use a power. |
| `bot_saberthrowbias` | `0` | Chance weight for saber throw decisions. Higher = more throws. Feeds into `NewBotAI_GetSaberthrow()`. |
| `bot_saberthrowisolation` | `2` | Lost-sight throw comparison: `0` uses stationary isolation; `1` uses a traveling line while advancing, then isolates; `2` learns a preference per map area. Both retain world-space movement and collision/recall checks. |
| `bot_saberthrowsoak` | `1` | Level 3 lost-sight throws steer with the throw-soak result: in a corridor 192 u or wider the view flips 180 degrees along it every 400 ms (5 degrees up, or level if blocked); narrower corridors hold the line. The flight trace must be clear; otherwise the older isolation steering runs. `0` always uses the older steering. |
| `bot_flipkicksoak` | `1` | A bot backing away from an enemy that is not closing the gap, and not yet in contact range, regains its approach before starting a flipkick. The original soak evidence has a substantial slot-order bias, so it does not establish that this gate improves live combat. Gripkick sequences are unaffected. `0` disables. |
| `bot_gripkickbias` | `0` | Chance weight for grip-kick combo initiation. Feeds into `NewBotAI_GetGrip()`. |
| `bot_fanbias` | `0` | Chance weight for coordinated human-derived horizontal saber techniques in NewBotAI saber-only duels and general saber combat. Zero uses the legacy NewBotAI saber path at every skill; positive values enable the human-technique controller and favor L2R/R2L pressure, counters, finishing and burst-exit sequences with bounded swing-phase yaw. Skill does not replace the configured bias with 50. Diagonal/vertical attacks remain intentional alternatives. Blue and yellow never select T2B (vertical): forward-only selections become the forward diagonal and recipes containing T2B are skipped. In the duel tracks bots used yellow T2B for 27% of yellow swings vs 1-2% for humans, and it dealt about a third of the damage of the other yellow attacks. Red keeps T2B. The bot_duel_nostrafetime window still allows it. Legal force tactics remain separate. |
| `bot_fan_debug` | `0` | Print selected fan package, direction, range, HP, and FP when a bot commits to a fan-pressure entry. |
| `bot_fanhold` | `220` | How long (ms) each fan gate holds exclusive left/right strafe plus attack to start the current horizontal swing. |
| `bot_firstfandwell` | `250` | Special dwell (ms) used only between the first and second swings of a fan chain. |
| `bot_fandwell` | `250` | Free-movement dwell (ms) between all later fan swings in the chain. During this dwell the bot applies a triangular yaw offset: it drifts away from center during the first half of the dwell and returns by the end. |
| `bot_fanyawspeed` | `90` | Degrees per second used to build that triangular fan-dwell yaw offset, clamped to `[-360, 360]`. Negative values mirror the offset to the opposite side of the current swing direction. |
| `bot_wobbledelay` | `120` | Delay in ms after fan-chain attack hold begins before aim wobble starts. |
| `bot_wobbleyaw` | `6` | Fan-chain wobble horizontal amplitude in yaw degrees. |
| `bot_wobblepitch` | `2` | Fan-chain wobble vertical amplitude in pitch degrees. |
| `bot_wobblespeed` | `2` | Fan-chain wobble speed in cycles per second. |
| `bot_drainbias` | `0` | Scales ordinary non-drainlock drain holds. Higher = longer opportunistic drain taps. Feeds `BotGetDrainHoldBiasMs()`. Independently, health deficit can boost drain/heal priority in combat; defensive aggression strengthens that recovery preference. |
| `bot_drainlockbias` | `0` | Chance weight for committing to long deep-drain taps when the bot has a big FP lead. Separate from that cvar-driven behavior, bots that are behind on HP will keep heal-driven deep drainlocks until topped off unless aggression becomes extremely reckless. Feeds `NewBotAI_ShouldDrainlockDeep()`. |
| `bot_antidrainbias` | `0` | Weight bonus for attacking drain-users. When enemy can drain and is low HP, bots prioritize killing them. Feeds `NewBotAI_GetAntiDrainWeight()`. |
| `bot_lightningbias` | `0` | Chance weight for using lightning. Applies to bots that know lightning and pass the normal range/visibility/resource checks. |
| `bot_lightningdistance` | `400` | Minimum range for lightning usage. Bot must be at least this far from the enemy. |
| `bot_mistakebias` | `0` | Chance weight (0-100) for imperfect combat decisions. Gripkick escapes use `bot_gkmistakebias` instead. Saber choices account for spacing, recovery, recent trades, and opponent pressure: countering or continuing after a hit is useful only when the opening supports it. Lower skill and higher bias now more often select weaker timing, positioning, and combinations rather than persistent inactivity. Level 10 has no configured mistake roll, but can still select another credible legal option; good-option variety is independent of mistakes. |
| `bot_gkmistakebias` | `0` | Chance weight (0-100) for gripkick escape mistakes only: delayed or never-attempted pull-outs, push instead of pull, mis-aimed escape pulls and being rattled by a fast gripkick (scaled by how fast the gripper moves the bot). Scales with skill the same way as `bot_mistakebias`; level 10 never makes them and `0` disables them at every level. Tune it separately to keep high-level bots clean while lower levels still fumble. |
| `bot_learning` | `1` | Enables learned sequence weights from compatible `LocalBotLearnedSequence` rows loaded on map load and between duels; force reactions, combo follow-ups, throw decisions and saber-controller attack preferences receive bounded bonuses. Levels 8–10 also adapt to recent visible opponent repetitions in a fixed-size, transient buffer. `0` disables these live learned weights but does not disable recording or the separate `bot_learningbaseline`. |
| `bot_learningstrength` | `1` | Scales the live learned bonus (`0` disables it). After scaling by strength and skill the sequence bonus is capped at ±30 weight, and the separate recent-pattern bonus at +20; neither bypasses hard safety gates. The separate baked baseline is controlled by `bot_learningbaseline`. |
| `bot_learninghumansonly` | `0` | `0` learns from every tracked participant, but bot-performed rows count a quarter of a human row so poor bot execution does not teach that an action loses. `1` loads only human-performed sequences and excludes bot opponents from recent-pattern adaptation. |
| `bot_learningminsamples` | `4` | Minimum recorded samples before a context/response entry influences choices. Below this the bot pools similar contexts (neighbouring HP+armor/force buckets, see Learned Sequences), then falls back to the coarse (force/range only) context, then to the baked baseline (`bot_learningbaseline`), then to built-in weights. |
| `bot_learningbaseline` | `1` | Strength (`0` disables) of the built-in baseline baked from the last exported learning (`dueltrack_learned.csv`). It applies only where live learned data has fewer than `bot_learningminsamples` samples, so a `resetlearningtrack` no longer drops bots back to unlearned choices. Pools every context of a duel mode (saber-only vs full force) per stimulus/response/follow-up, and is withheld while the bot's own defense is broken/knocked down/lost, in return recovery or airborne. Works independently of `bot_learning`. |
| `bot_learning_debug` | `0` | `1` prints the top learned responses per context to the console after each map load (only at map load or `botlearn reload`). Use the `botlearn` server command to print the table at any time. While set, it also prints duel stalemate break-ups. Retreat wall-escape choices (`WALL ESCAPE: ...`) print only with `bot_combatdebug`. |
| `bot_combatdebug` | `0` | `1` prints one line per key combat decision, decision type first, then its key factors: `[combat] <bot> DECISION \| factors`. Decisions include `PULLKICK: kick scheduled`/`kick jump`, `GRIP (gripkick setup)`, `GRIPKICK`, `GRIPKICK: kick`, `GRIP ESCAPE: push/pull/absorb/held`, `FLIPKICK`, `SABERTHROW (+ PULL (PTK) / + PUSH)`, `SABERTHROW: hold/recall`, `FORCE: <power>`, `DRAIN TAP`/`DRAINLOCK DEEP`, `FAN CHAIN (fanbias)`, `FAN RECIPE[n]`, `SABER ATTACK[family n]`, `LEARNED ATTACK[...]`, `LEARNED FORCE[...]`, `LEARNED MOTION[...]`, `RETREAT: <reason>`, `CONSERVE FORCE`, `PULLED -> FLIPKICK COUNTER`/`PUSH`, `DODGE SABERTHROW`, `SWING DODGE`, `PURSUE`, `CHASE`, `SABER RECALL`, and `EDGE: hazard detour / hold at hazard / jump cancelled / air-steer back / reposition from push/pull / exposed, fighting in place`. Colours: green attack, cyan defence/state, yellow retreat/escape, red edge/hazard. A new decision prints at once (at most 4/s per type); a repeated one about once per second. Repeated red decisions are suppressed and summarized with their duration when the next non-red decision prints. A 2 s `STATE` heartbeat per bot with an enemy shows the last decision, range, visibility, saber-only/full-force mode, grounded, detour and push-exposure state. In combat, bots also keep a 30 HP margin over predicted fall damage, look further ahead at speed, cancel jumps that would land in a lethal drop, and back off to the last safe floor instead of standing on the edge. A bot exposed to push/pull with no safer floor keeps fighting (jumps blocked) unless its own movement leads into a hazard, so duels on narrow ledges never freeze. Level `1` outputs to the server console and every client console with a confirmation banner; `2` sends bot-specific output only to connected spectators currently following that bot, with no server broadcast or banner. |

Discretionary built-in and learned preferences share existing technique categories: saber techniques
use `bot_fanbias`, throws use `bot_saberthrowbias`, drain-denial pressure also uses
`bot_antidrainbias`, PTK uses its existing aggression/HP/FP controls, and grip/drain use their
respective biases. Category values affect preference, not action legality. Basic legal actions
remain available at zero category bias. Discretionary human/learned priors retain half strength at
neutral zero category values and reach full strength at 100 before aggression scaling; learned
contributions remain capped at ±30 afterward. `bot_fanbias 0` disables the human-technique
controller, not ordinary saber attacks, Force tactics, defensive safety or learning generally.
Zeroing all preference biases does not restore an unchanged historical JAPro build.
Negative final aggression favors defensive force responses and shorter unproductive saber chains,
without withholding safe finishers or interrupting necessary recovery.
In saber-only duels, levels 8–10 progressively attenuate aggression bias in the
technique controller's family, reset and disposition choices; this reduces persistent
kiting without bypassing defensive or movement-safety gates.

Force and saber-family selection samples credible alternatives rather than always taking the
largest score. Skill 7–10 increasingly favors the strongest score but retains good-option variety
independently of mistake rolls, including at level 10. Force choices persist through a short
per-bot decision window while the same enemy and a credible legal choice remain; saber choices
respect existing swing/transition commitment. Emergency defenses and committed tactical packages
remain higher priority than discretionary variety. No new bias cvars are introduced.

The human-technique controller owns saber movement, primary inputs and technique yaw while eligible. Horizontal selection holds lateral-only input through starts and transitions; forward pressure resumes during the accepted active swing. Next-swing direction follows the accepted engine move, including engine-imposed responses, rather than flipping on an attack-button request. Yaw preparation, active counter-yaw and recovery follow animation progress instead of legacy dwell timers. Legacy fan hold/dwell/yaw controls and `bot_fan_debug` still describe the legacy path; they do not schedule the new controller's attacks. The controller also uses the existing wobble amplitude, delay and speed controls for bounded active-swing yaw/pitch wiggle, separately from its counter-yaw. Random strafe overlays do not overwrite its selected footwork. Legal force actions, knockdown recovery, navigation, and saber retrieval can temporarily take priority.

Broken-parry recovery remains active through engine lockout and nearby enemy follow-up, rather than ending solely when the ordinary exit timer expires. Follow-up pressure uses current and short-horizon predicted range; distant swings no longer prolong a successful disengagement indefinitely. It suppresses offensive inputs and aim offsets, but permits a safety-checked escape jump once the engine is ready, even while waiting for nearby follow-up to clear. Safe retreat/lateral lanes and approach footing are held through meaningful phase boundaries; outside engine-sensitive swing selection, movement remains world-relative even while the view is offset. Bounded poke counter-yaw is composed separately from sweep smoothing and wiggle. These control curves are conservative approximations, not measured human motor templates.

Against a fast-closing saber-only swing, skill 7+ bots can counter early when grounded, ready, in reach and outside recovery. If instead already retreating under that pressure, they prefer a safety-checked circle escape, with at most one extra hop while the opponent remains close, before re-engaging.

After confirmed flipkick damage in a duel, a bot may use a nearby recorded route away from the same attacker during a short recovery window. Knockdown, force locks, incoming-throw survival, route availability and all route hazard checks still take precedence; a later hit cancels the window.

On confirmed in-hand damage from an accepted horizontal swing with a recently observed sweep direction, the controller reverses from its current yaw into a bounded counter-yaw, with the existing wiggle superimposed. Footing remains based on the normal sweep rather than the poke correction, and the learned close-range forward clamp is bypassed during the wider grounded sweep and confirmed poke. Blocks without damage are not treated as confirmed hits.

In combat, ordinary parries can hold attack during the final 200ms of weapon time and through the counter transition. `bot_parrylevel` controls the per-block chance; lower skills react later. Broken-parry recovery and force/movement ownership still veto the counter. Blue/yellow top parries are left idle because their engine counter is the forbidden T2B. Against observed horizontal fan chains, safe yellow/staff pressure can complete four alternating swings before the ordinary unproductive-chain exit; staff-vs-staff favors that family more strongly. Damage received, broken defense and unsafe range still end the continuation.

Skill 7+ grounded horizontal swings start with a 90-degree view offset and sweep with increasing yaw rate through the target toward the opposite diagonal. Footing follows the sweep toward the target rather than holding a side key that points away. Starts and transitions retain the engine's deliberate move-selection inputs, and all changed footing still passes the existing body, floor and hazard checks. Poke counter-yaw requires a recent confirmed contact during the current swing; proximity alone does not trigger it.

Incoming-throw survival takes precedence over pullkick, push, attacks and new throws when the hit would be lethal, regardless of aggression. At nonpositive effective aggression this also applies to survivable inbound throws, except when the bot already has an outbound throw and can survive the hit and anticipated follow-up with a five-HP margin. Skill 7+ avoids starting a throw-versus-throw trade at 60 or less total HP and armor, except for a mistake roll. The controller considers up to 450ms of flight, actual saber damage, armor, nearby pull/flipkick follow-ups and usable drain. Healing credit is limited to whole 50ms drain ticks before impact, the opponent's available FP and the bot's own 5-FP tick budget above the engine's 25-FP continuation threshold. Kick damage bypasses armor. An immediately blockable throw keeps idle saber defense; drain is held while strafing only when projected survival retains a five-HP margin. Otherwise the bot faces the saber and uses a safe lateral escape, with a roll only when blocking is unavailable. A defensive hop while being pulled requires surviving the kick without relying on armor. A healing drain can continue into the existing heal-driven drainlock, but cannot guarantee one when force reserves, range, absorb or recovery lockouts prevent it. Skill 7+ bots also favor legal pull, pullkick and throw-pull-kick opportunities during the confirmed server-side saber return phase, without bypassing throw survival, alignment, Force budget or combo-safety gates.

NewBotAI does not select Mind Trick, including when falling back to the legacy controller. Anti-drain Push requires a wounded opponent capable of draining, a victim with Force to drain, and positioning where Push can move the opponent beyond the 512-unit Drain limit; unrestricted line Drain does not have that limit. Retreat-route Push is limited to the first 500ms after takeoff and is suppressed when the bot has a substantial health and Force advantage. The usual targeting, Force and incoming-throw safety checks still apply.

Skill 8+ bots may also select a plain pull against an outgoing saber when aligned,
the blade is not imminent or lethal, and they have over 30 FP and 50 HP. Other
pull, flipkick and defense gates still apply. They also give an exposed enemy
swing at 120-400 units a throw weight when they have at least 50 FP and more
than 35 HP, subject to the existing throw legality, drainlock and clearance
checks; this does not guarantee a hit or a fixed throw cost.

Steerable throws use launch, bypass, rear placement, cut-through and recall phases. When the power is legal and not globally disabled, bots at skill 1–3 configure throw level 2; skill above 3 configures level 3. Level 1 remains non-steerable. A nearby wall within 48 units and nearly parallel to the desired throw changes the launch yaw to the wall's outward normal. The bot holds that direction briefly, then turns at up to 120 degrees per second before resuming normal steering. Before launch, a saber-sized hull trace starts from the recent cached hand/bolt position when available, checks 96 units forward with ±16-unit side lanes and a 12-unit vertical clearance, then requires the clearance to remain stable for 150ms. The final outgoing attack input repeats the clearance check and is removed if it no longer passes.

Each newly observed flight starts with a fresh hold budget even before the engine updates its throw timestamp. Older timestamps cannot immediately latch recall. Launch aim starts 15 degrees above the target's normal torso; knocked-down and getting-up targets retain normal standing aim height. During flight, grounded targets are aimed at roughly six degrees below the eye line, with the torso drop bounded to 8-32 units; overhead bypass/rear lanes add only 12/8 units rather than the former 128/96. Airborne and recent-flipkick guided waypoints are capped at torso height. A post-kick retreat does not itself cancel a throw that the throw controller still wants to hold. Route-clearance, returning-saber and lethal-danger recalls remain authoritative.

While starting or holding a throw, Push is suppressed against a visible airborne opponent under 20 FP if the saber has not passed behind them. A Push is still allowed to interrupt an active Drain when the bot has at least 60 FP, or to escape being gripped. Other Force legality and safety gates remain in force.

Guarded targets: the rear lane waits until the saber is over 72 units behind the target's facing before cutting in, or until it has spent 900 ms in the rear lane. The routing hold keeps the throw out for that time, within the usual 2.2 s budget.

Guard break: Push/Pull is timed to predicted contact, not a fixed delay after launch or a proximity threshold. The controller uses saber velocity relative to the moving target and the engine's 50-unit outbound hit radius. It queues one legal Push/Pull per throw only when contact is predicted 100-300 ms after the next command interval, preserving at least 100 ms of predicted lead after command latency. A saber moving away, missing the target or already too close does not trigger a late guard break. The engine's thrown-saber block check is evaluated on the predicted contact bearing; exposed opponents and unguarded rear hits do not need a Push/Pull. The command is selected in the final input pass so later combat choices cannot replace it. Existing defensive Force input has priority. The usual pull/push preference, Absorb check, `bot_forcepowers`, `g_forcePowerDisable`, `g_useWhileThrowing`, release latch and engine force cooldown still apply. Saber-only duels never use it. Contact timing is a linear prediction, not a guarantee against subsequent target movement or saber steering.

After a guard-break Push/Pull, alt-attack remains held through predicted contact plus 200 ms of follow-through. Ordinary aggression, health/Force preference and pass-based recall decisions cannot shorten that protected window. The controller only starts the combo if this window fits within the existing 5.2 s safe-progress limit (750 ms for level-1 throws), with at most 900 ms of protection per guard break. A new flight or target change clears the protection. Unsafe steering/flight paths, target loss beyond reacquisition, engine return, illegal Force use and lethal danger still recall immediately.

Ready saber defense selects a bypass immediately; broken defense, knockdown, an unavailable blade or a different weapon selects direct interception. Rear placement is relative to the opponent's facing. During the first 450ms after launch, raised overhead lanes are tried before horizontal alternatives, except that airborne and recent-flipkick aim stays at or below torso height; the order then favors the horizontal lanes first. Bypass/rear steering aims along the saber-to-waypoint tangent rather than the eye-to-waypoint line, avoiding off-axis eye-parallax. The view ray can extend to its 4096-unit endpoint, but the saber hull's collision horizon is limited to the next steering interval plus a 48-unit margin; a distant wall beyond that horizon alone does not reject the waypoint. Bypass/rear waypoints also require hull-clear paths to the waypoint and cut-through endpoint. Unsafe or stale opportunities request recall.

Enemy travel lead uses current distance divided by 500 units/s, bounded below by the steering cadence and capped at 450ms. If the target disappears, level-2/3 throws may reacquire for 600ms, extended to 2s while the last observed health and Force advantage remains and at least 40 FP remains, or for a recently observed low-health finisher. With `bot_saberthrowisolation 0`, the bot normally tries a hull-clear tangential isolation waypoint around the saber's position when sight was lost. With `1`, while safely advancing toward a nearby last-seen position it instead steers back and forth along a line whose center follows its progress, limited to 320 units and stopping before the bot reaches the original blade position; it then isolates around that center. `2` selects between these modes using local outcomes if `bot_learning` is enabled, or uses mode `1` otherwise. These lost-sight waypoints are flown 5 degrees higher unless that path is blocked. Neither mode tracks the hidden opponent's live position. Fallbacks also require a clear flight trace. When the observed advantage is lost, it normally holds only for a predicted contact within 900ms, with the bounded finisher exception below. A visible, nearby target may be flipkicked during a safe advantaged throw, and an eligible kick briefly protects the hold. Movement is converted to world direction before changing yaw. A deliberate bypass/rear detour can remain held when flight points away from the opponent, within bounded level-dependent budgets and safety gates. Once the saber is over 72 units behind a guarded target (or after 900ms in the rear phase), cut-through redirects it through the opponent, not farther behind them. Level 2 steering follows the engine's 400ms cadence and level 3 its 100ms cadence. Close committed interceptions and knockdown finishes receive a protected completion window independent of aggression soft recall. Force legality, unsafe routes, return state and lethal-danger recalls retain priority. These are control rules, not a measured guarantee against throw stalls or collisions.

Steering collision checks use the engine's larger throw-compensation hull.
Safe lost-sight movement can continue to within 32 units of the last-seen
position rather than stopping 120 units short. When the direct approach is
blocked, isolation yields to normal navigation instead of forcing zero movement;
blade steering continues independently of the navigation direction.
While safely advancing on a visible Drain threat, a guided throw can remain
held for up to 5.2 seconds to support an approach and flipkick. Launch
adjustments check for walls up to 96 units away at two heights, and aim about
20 degrees outward from the wall tangent.

Automatic isolation choice groups starts into 512×512×256-unit map cells. Each mode receives at least two trials when possible; later choices use smoothed success rates with 20% exploration. A trial requires a moving, steerable throw and a clear chosen flight path. A success is thrown-saber damage to the same opponent at least equal to damage taken from them before the saber returns; aborted/invalid trials are excluded where identifiable. Manual modes also contribute trials when `bot_learning 1`. Results are stored separately in `botroutes/<map>.throw_isolation`, saved periodically and at shutdown; they are not dueltrack imports or route statistics. These coarse, observational outcomes do not establish causal superiority and never relax movement, trace or survival gates.

On losing sight, paired saber-hull probes can identify a narrow corridor and align the stationary isolation line with it; open areas and dead ends retain the usual fallback. For up to 600ms after last sight the saber may first steer along that corridor and upward at approximately 45 degrees. A vertical floor-to-ceiling solid trace at the saber (or launch position) disables the rise in spaces below 200 units tall and limits it to 400ms below 400 units. A separate saber-hull clearance trace and the actual flight/view traces still veto unsafe rises. Sloped, stepped, open or moving geometry can make a single vertical room-height measurement approximate; if a floor cannot be found, the rise is disabled. A recent observation of the same opponent can also select a hidden corridor launch: above 50 raw HP it requires positive throw bias and observed health/armor and Force advantages; at 50 or less it uses the finisher exception. Both remain subject to Force, survival, route ownership and launch-clearance gates. The same threshold permits a bounded low-FP finish or moving-line advance, including during a recent kick, without requiring an HP+armor lead; the bot needs at least 50 raw HP to start or advance. Engine Force legality, return, lethal danger and collision checks still win. Steering cadence, maximum range and automatic return continue to apply.

### Human throw evidence

Download the `dueltracks` release exports outside the checkout, then run
`python3 scripts/dueltrack_report.py /path/to/duel-release --throw-evidence`.
This standard-library report prints its exact SQL alongside every result, preserves source batches,
excludes conflicting event identities, and pairs only adjacent throw-start/end boundaries within
the same duel, participant and opponent. `--release-dir PATH` keeps a separately downloaded capture
in its own batch. The `flights` table is constructed by the report, not a persisted game table.

The November 4 `dueltracks` release produces the following airtime result.
All renamed download parts (`.2.csv`, `.1.csv`, etc.) are included:

```sql
SELECT batch, count(*) AS complete_flights, round(avg(flight_ms),1) AS mean_airtime_ms,
 min(flight_ms) AS min_ms, max(flight_ms) AS max_ms,
 sum(flight_ms >= 1500) AS flights_ge_1500ms,
 sum(flight_ms >= 3000) AS flights_ge_3000ms,
 sum(flight_ms >= 3000 AND damage > 0) AS damaging_flights_ge_3000ms
FROM flights GROUP BY 1;
```

| Batch | Complete flights | Mean ms | Min ms | Max ms | ≥1500ms | ≥3000ms | Damaging ≥3000ms |
|-------|------------------|---------|--------|--------|---------|---------|-----------------|
| release capture | 1,582 | 901.5 | 231 | 5,907 | 161 | 16 | 4 |

Airtime includes return travel and is **not** alt-input hold duration. There are no recorded
input-end events. The report separately measures sampled alt-button observations and forward input,
then joins flight windows to geometry and opponent drain spends. Held observations separated in time
do not prove an uninterrupted hold. Sampled cumulative yaw is not proof of a deliberate circle;
`MOD_MELEE` does not identify flipkicks, and simultaneous drain spending does not establish drain
denial. The observations support occasional longer commitments and forward pressure, not a universal
long-hold rule or a demonstrated spin/hold/flipkick motor recipe. The longest recorded airtime can
exceed the engine's six-second outbound limit because return travel is included.

There are 22,002 sampled attack observations within these flights; 17,776 have alt
held and 12,584 have both alt and forward held. Held observations span at least
1,500ms in 93 flights and 3,000ms in nine. Geometry covers all 1,582 flights:
38 accumulate at least 360 degrees of sampled yaw; 487 overlap an opponent drain,
267 of those close by more than 32 units, and seven both turn and close. None of
those seven also have the report's nearby melee-damage event. These correlations
do not establish a successful spin/flipkick recipe. In particular, a sampled
THROW outcome bonus is not evidence for a specific hold duration.

Historical saber tuning (dueltracks2, capture v8; newer recovery/aim/throw behavior is described above):
- Fan chain (`bot_fanbias`): the pause between L2R/R2L swings shrinks with skill and fan bias and reaches zero at skill 7+. The next swing is linked on the last frames of the current swing (strafe direction flips together with the swing direction), so the engine chains it immediately, as in the long human fan sessions. The chain runs past 3s (up to 6s) while swings keep landing within 700ms. While a horizontal swing is active the aim sweeps through the swing (up to ±80° half-arc at close range, scaled by skill/fan bias, faded out by 200u) instead of a slow fixed turn.
- Footing: swing starts use predicted 2D range (the range ~150ms ahead, at the swing's damage peak). Inside 60u (70u staff), or inside ~100u while not backing off, the bot steps in and swings together, holding forward until the peak would land at ~40–55u; above ~100u it steps in first. A 10u buffer keeps the in-reach decision from flickering. Swings are blocked while the bot is backing away from 100u or more. Chained swings keep forward pressure, and a fan chain that is still landing hits links straight into the next swing and keeps driving forward.
- Movement safety ignores the current opponent's body (walls, ledges and hazards are still checked), so the opponent standing in front no longer cancels the step or the attack.
- Decisiveness: the saber choice grade is held through the current swing (at least 500ms, at most 1s) instead of being re-rolled every 300ms. When control passes between the saber controller and the force/fan code, forward intent carries over for 200ms unless the new owner is deliberately escaping. Skill 7+ bots never start a swing while backpedalling outside a deliberate escape (humans: 0%); backpedal swings remain a low-skill mistake.
- Saber footing during swings: this also covers swings the saber controller starts itself. While a skill 7+ bot's swing is starting or chaining and no defense recovery is active, the backward part of its footing is dropped and only the sideways part is kept, if that step is safe. Before this, 29% of bot swing starts under 128 units had back input, against 0.4% for humans. When the bot is attacking, chaining or countering but its swing window is closed, it steps in (beyond 45 units) and circles instead of standing still. A GOOD-grade chain that has landed a hit in the last 700 ms keeps chaining instead of resetting.
- Aim: controller swings start ~20° off the target on the swing's starting side and sweep ~50–70° per swing at 200–450°/s (scaled by skill and `bot_fanbias`). Approaching without attacking, the aim is held 10–15° off centre like humans.
- Saber throw: bot levels above 2 use throw level 3 when bot force powers and game rules allow it; levels 1–2 retain their configured level. The early controller and final input share one hold policy: protect the initial 600ms and outbound first pass (up to 1.5s), and validated guarded-target routing, from soft health/aggression recalls. Disabled powers, unsafe routes, return state and lethal threats still recall immediately. Exposed or committed targets receive direct intercepts instead of unnecessary guarded-target routing. The former learned continuation ended at 900ms; contextual completion/extension budgets now also consider range, force and target commitment. A THROW outcome bonus is still not a learned duration. The aim trails sideways motion by 5–10°, then switches ~9° once the actual saber passes so the return cuts back through the target.
- Dodging: when an enemy swing starts within ~130u, skill 7+ bots strafe or jump sideways. Backpedalling is reserved for mistake rolls at lower skill. Jump attacks are discouraged unless the enemy is knocked down or getting up.
- Combos: at skill 7+ pull→kick has no gap, throw→pull ~66ms, grip→throw ~100ms, drain→pull ~66ms. Lower skills add 100–250ms plus a `bot_mistakebias` delay. Pull→swing is replaced by pull→kick or pull→throw unless the bot is already closing in on the target.
- Elevators and crushers: grounded bots try to leave beneath a platform whose low position reaches them, or an actively descending train or crusher door that can reach them. Ordinary doors are not treated as elevators. Escape paths retain floor, fall and hazard checks, and can make partial progress toward an exit. The ledge push/pull logic only treats descending, activated lethal movers as offensive hazards; inactive lifts are not offensive targets.
- Reactions: enemy drain → pull (or throw); enemy grip → throw, pull or jump rather than a late push; enemy throw → counter-throw; enemy pull → throw or pull back; enemy push → drain. Saber throws are favoured when the bot's own force is ~50 or less or as part of throw→pull. Mid-range throws at high force are discouraged. Pull is preferred while the enemy has force; drain is kept for when the enemy is low.
- Skill gradient: the historical controller took the best choice at skill 7+ except for a small mistake roll disappearing at skill 10. Discretionary force and saber-family choices now retain weighted variety among credible options at every level; higher levels favor the best-supported option more strongly. Skills 1–5 still draw from mistakes observed in the data: backpedal swings, long-range swings, late pushes and jump-dodging throws.

Red combat-debug decisions are all withheld, including single occurrences; their count and duration are printed only when a subsequent non-red decision is printed.

During the temporary duel no-strafe gate, free selection boundaries deliberately fall back to an ordinary vertical attack rather than withholding all attacks. A committed start/transition keeps its actual selection; unsafe or suppressed movement must not silently select a different swing. Movement safety is rechecked against the live position and final yaw before emitting technique inputs.

## PTK (Throw-Pull-Kick) System

| Cvar | Default | Description |
|------|---------|-------------|
| `bot_ptk_fpdifference` | `20` | Minimum force-point lead for the PTK difference bonus, not a legality gate. |
| `bot_ptk_hpdifference` | `15` | Minimum raw-health lead for the PTK difference bonus, not a legality gate. |
| `bot_ptk_aggressionbias` | `0` | Signed PTK preference; difference bonuses use the bias clamped to 0–100. Meeting the FP threshold adds `floor(0.40*bias)`, meeting the HP threshold adds `floor(0.35*bias)`. For both leads 15 and bias 100, thresholds 10/10 add 75, while 20/20 add 0. At 40+ FP readiness adds `20 + bias/2`, plus `20 + bias/4` within 800ms of a confirmed hit. With a 20–39 HP+AP lead, advantage adds `25 + bias/2` (two-thirds under 60 FP); at a 40+ lead it adds `10 + bias/5`. Scores remain discretionary and other modifiers and safety gates still apply. |
| `bot_pkbias` | `0` | Extra 0–100 preference for situational pull-pull-kick attempts. Anti-drain, finishing health and learned outcomes also affect selection; PTK bias does not increase PPK frequency. |

PTK also favors enemies below 90 raw HP, recently hit, knocked down, in broken parry,
attacking, or exposed to antidrain pressure. At up to 384 units these or PTK bias 50+
open an opportunity against an exposed grounded enemy; guarded enemies who can counter
the pull are also considered. Counterable pulls use stun-only rather than displacement
timing. Pull legality, stable alignment, visibility, Force budget, throw survival and
movement gates remain. When opponents have similar Force and no clear health or
knockdown advantage, the PTK exception to throw conservation applies only if the
pull-and-throw combination is currently selectable.
An eligible selected throw can pair with a legal PTK pull, not just a free-pull window,
when `g_useWhileThrowing` permits it. The bot requests the throw first, then waits for
the launched saber before using Force: at close range it may pull immediately, while
farther away it waits until the blade approaches the target. Kick scheduling begins
only after the pull is confirmed by the engine; cooldowns, Force expenditure on the
throw or later safety gates can still prevent a cast or kick.
At PTK bias 50 or higher, both Force sides consider a legal throw-first PTK before
starting PPK or selecting ordinary Force powers, without requiring positive throw,
grip, drain or fan biases. Existing PPKs are not interrupted. The bot maintains
alt-attack until launch. A nearby flipkick opportunity does not suppress a throw or
the pull in a viable throw-first PTK.
An eligible staff stance can cycle toward a throw-capable stance before conservation
rejects the setup. `PTK: unavailable` debug output reports throw/pull/PTK weights,
launch eligibility, Force budget, range, stance and throw capability.

A nearby approaching opponent whose jump has reached its apex or descent can prompt a
flipkick when the normal safety, ownership and recovery gates permit it, including from
a non-emergency retreat. An already committed swing can continue during the kick, and an
otherwise legal non-staff throw can coexist; neither is forced. A new W-only attack while
jumping is suppressed to avoid DFA and blue/yellow vertical attacks.

For a visible opening such as a recovery, broken defense or a safe returning saber, attack
preferences consider a bounded hypothetical exchange: a PTK can change the HP+armor
comparison by up to 40, and a kick by up to 20, with kick damage limited by the target's
raw HP. PTK's delayed payoff is discounted, more so at longer range; throws and swings
receive smaller, range-sensitive preferences. These are not applied as actual damage or
used to bypass danger, route, defense, visibility or Force legality checks. A confirmed
close saber hit can also raise local saber aggression when the bot actually has the lead.

An eligible stable pullkick opening against an opponent under 51 raw HP, or a wounded,
drain-capable opponent when `bot_antidrainbias` is enabled, gains extra preference independently
of `bot_ptk_aggressionbias`. At 26–39 FP this may favor a pullkick rather than waiting
for the 40-FP pull-and-throw budget. It does not force a full PTK without that budget,
override recovery or safety checks, or guarantee a hit or drain denial.

PPK attempts are reserved for finishers or anti-drain against wounded opponents with usable Drain. Their situational chance is capped at 45% per attempt, including learned preference; PTK bias does not raise it. They start outside immediate kick range and within the engine's pull range (under 512 units for level 1 or weak pull, under 1024 for levels 2–3), with at least 55 force, including while descending near the ground. Casts must be confirmed; the bot releases the force button and waits for the engine cooldown between pulls. With anti-drain enabled against a wounded drain-capable opponent, the sequence can repeat pulls until the opponent closes, force runs low, six pulls have cast, or seven seconds pass. A final push is considered only at close range against a grounded opponent who can counter it at equal or greater effective push level, limiting displacement. A viable kick takes priority; the stun-only estimate limits its extended range to the distance the players are closing over 400ms, not a larger physical kick range. Other PPKs stop after two pulls unless a kick becomes available sooner. At high remaining force and aggression/PK bias, an optional saber throw can be attempted before the kick when its normal gates allow it. Absorb, lost sight, lethal throw defense, power restrictions, target changes and recovery still cancel or preempt the sequence. Long-range plain pulls also consider visibly escaping opponents moving away at least 80 units/s, without changing kick-range gates.

Tracked full-force duels separately aggregate observed push/pull → pull → kick and push/pull → pull → throw → kick sequences, including jump preparation and opponent reactions. A recorded kick animation or confirmed flipkick against the opponent is required; a generic melee-damage event alone is not treated as a kick. Their contextual, source-weighted outcomes provide bounded additive PPK/PPTK preferences, not evidence that the combo caused all subsequent damage.

**PTK chain flow:** PTK means saber throw → pull → flipkick; pull → flipkick alone
is PK. A legal PTK opportunity raises the throw choice as well as informing pullkick
preferences. After a confirmed throw launch the bot attempts the timed pull, then
plans the kick after a confirmed cast. A recent attempted kick in a confirmed PTK
raises a subsequent legal PTK throw's preference, without bypassing safety or Force
gates. The separate saber isolation guard-break logic may also choose push or pull.

**Force reactions from duel timings** (full force, release dueltracks):
- *Counter-PTK.* After an enemy pull, an airborne puller within 400 units is pulled back 750–1100ms after their pull (humans countered at 800–1000ms and knocked 31%; bots at 400–800ms knocked 13–16%).
- *After a flipkick with a lead.* With a force lead of 20+ within 300 units, the bot backs off straight for 450ms after landing and pulls in the first 250ms instead of draining (human pull +15..+20 HP+AP, straight back +13.5, drain worst).
- *Enemy saber throw.* The victim pulls the saber-less thrower first when pull is usable (humans −5 net), with drain as the fallback (bots drained 45% for −19).

## Aim & Response

| Cvar | Default | Description |
|------|---------|-------------|
| `bot_aimspeed` | `0` | 0 = legacy aim speed from per-bot `.jkb` turnspeed_combat. 1-10 = progressively faster aim turns with a slight upward curve. The configured value is a handicap that fades with bot level using the same curve as `bot_delay` (full effect at level 1, about half at level 4, almost none at 7-9, none at 10), and levels 8-10 always use full combat aim. Levels 7-9 should be weakened through `bot_mistakebias` rather than aim speed or delay. Direct saber-technique and saber-throw steering also respect skill and aim speed, so hard-coded corrections do not bypass the turn limit. |
| `bot_parrylevel` | `65` | Percent chance (0-100) of attempting an ordinary parry counter, rolled once per block episode. Selected counters hold attack through the transition; recovery, unsafe movement and unavailable targets still take priority. |
| `bot_delay` | `0` | Preferred name for extra response delay (ms). The configured delay is scaled by each bot’s `.jkb` reflex and a curved skill-level scale; the scale falls from 100% at level 1 (about 80% at 2, 50% at 4) to 0 at level 10, levels 7-8 are capped at 60 ms, level 9 at 30 ms, and level 10 gets none. It also lengthens saber counter readiness after taking a hit. |
| `bot_delayresponsetime` | `0` | Legacy alias for `bot_delay`. |
| `bot_responseTimeDelay` | `0` | Legacy alias for `bot_delay`. |

| `g_fakeClients` | `0` | Positive values advertise up to this many connected public bots as player entries in server status/browser listings. Bot pings on `+scores` and reported browser pings use each bot's curved, skill-scaled `bot_delay` (0 displays as 1 ms); levels 7-8 are capped at 60 ms and level 9 at 30 ms; level 10 shows the 1 ms minimum. In-game presentation omits the replicated bot-skill marker while enabled, including for bots already connected; internal bot flags and AI skill are unchanged. This setting does not delay joining; explicit `addbot` delays still apply. This is simulated, not measured network latency. |
| `g_fakeClientsSpectators` | `0` | Number of bots to hold in spectator. Changing the value immediately moves that many bots to spectator (taking from the larger team first in team games) or returns spectating bots to the game (to the smaller team) when it is lowered. Any non-zero value also lets spectator bots occupy `g_fakeClients` advertised player entries. Not applied in Duel, Power Duel, Siege or Arcade. |

Browser counts/status require this repository's updated dedicated server executable
(`taystjkded.x86_64` on Linux), not only the game module: they are handled in
`codemp/server/sv_main.cpp`. The game module supplies scoreboard pings and
client identity metadata. For two existing spectator bots to be eligible,
set `g_fakeClients 2` and `g_fakeClientsSpectators 1`; add them with
`addbot <botname> <skill> spectator` using installed bot-definition names.
These entries represent bots, not additional real human players. Browser caches
and third-party filtering may differ.

## Movement & Strafe

| Cvar | Default | Description |
|------|---------|-------------|
| `bot_strafefrequency` | `35` | Base percentage chance (0-100) for the random strafe overlay; combat context can adjust it. Grounded bots may sidestep during Drain, lightning and saber throws when their movement is otherwise uncommitted and safe. Failed free-movement rolls retry after 150ms. `0` disables the added overlay, not existing circling or post-kick escape. Committed attacks, defense, routes and air inputs retain priority. |
| `bot_strafeduration` | `60` | Scale (0-100) for sampled random-strafe duration: bounds are 80–300ms at 0, 332–1620ms at 60, and 500–2500ms at 100. A selected side persists while compatible and safe. Free movement can include forward or backward input and uses bounded aim yaw offsets; Drain, lightning and throws retain normal combat aim. A single nearby side wall weights movement away; opposing side walls do not select a side. For skill 8+ at 220–640 units, a recent observed pull raises a nonzero overlay frequency to at least 75% and selects lateral movement when the overlay is next rolled. Post-flipkick escape chooses a safe lateral side instead of backpedaling; specialized defensive and navigation retreats are unchanged. |
| `bot_strafeOffset` | `0` | Legacy strafe offset. |
| `bot_editmode` | `0` | Server-side recorded strafe-route inspection; enable with `bot_editmode 1` (or `rcon bot_editmode 1` remotely). No cheats or client update required. Cycles numbered start markers within 2,048 units for every human client, including spectators. Within 96 horizontal / 64 vertical units of a start, shows its connected landing markers numbered from hop 1; face the route direction to distinguish overlapping starts. In CTF/CTY, red or blue marks clear progress toward that flag's base, regardless of who carries the flag; neutral routes keep green starts and cyan landings. Problem routes are drawn in purple instead (and the details start with `PROBLEM ROUTE`): any recorded bot death or unsafe mark, any hop that has lost trust (`BotSFJ_TrackHopTrusted`), or failed/stalled runs outnumbering clean finishes after at least 3 runs. On-screen details refresh once per second: recording ID, landing count, recorded maximum speed (ups), flag direction where known, bot completions, failed/stalled attempts, interruptions and the hop with most failures. Entering a start also prints all per-hop passes/failures/deaths to that client's console; leave and re-enter to print again. Results sum all four Force Speed contexts; interruptions are not failures and hop failures can include retries on completed routes. Number labels use vanilla score plums (`cg_scorePlums 1`); lines remain visible without them. Visuals cycle in batches and expire within 4.5 seconds after disabling. This only inspects loaded routes; it does not change recordings, bot movement, recording controls or `bot_wp_edit`. |
| `bot_strafejumps` | `1` | Enables human-shaped strafe jumping with circle-jump starts and landing chains. The strafe key matches the turn side (left turn: W+A or A, right turn: W+D or D), so the view stays within about 25° of the velocity like a human's. Each hop keeps turning toward the route (the side survives landings unless the route bends the other way), uses full beat below 400 u/s and half beat / side-only above, and may switch side mid-air at the recorded point. Aim is rate-limited by skill: a flick on the ground, a fast settle for 150 ms after takeoff (200 + 20 x skill °/s, unlimited at skill 10), then a slow tracking turn (60 + 6 x skill °/s), raised to the recorded human rates. While the view catches up, the keys whose direction is closest to the wanted wish (including W only) are pressed. Validated waypoint lookahead allows gentle curves; direct enemy corridors remain straight. In CTF, carrying a flag counts as escape and chasing an enemy flag carrier counts as chase. |
| `bot_strafejumpfrequency` | `100` | Initiation frequency scale, clamped to 1–1000 when enabled: `100` waits 1000 ms before starting a new eligible sequence, `200` waits 500 ms, `50` waits 2000 ms. `0` or negative disables strafe jumping. No per-frame random rolls; established safe chains are not delayed. |
| `bot_strafejumpwaypoints` | `128` | Strafe corridor waypoint budget, clamped to 1–512, independent of ordinary `bot_waypointskip`. Dense trails need enough points to reach the minimum corridor length; look-ahead remains distance-bounded to about 1024 units and stops at required interactions, destinations, disconnected links, excessive bends or height changes. |
| `bot_strafe_minledge` | `200` | Downward route-search/continuity bound, units, clamped 0–200; not a landing-damage limit. Confirmed walkable landings use predicted engine fall damage versus current health. Lethal or unresolved falls and explicit hazards remain forbidden. A fresh validated jump may cross a gap. |
| `bot_strafe_wallmargin` | `32` | Endpoint setback from walls for direct enemy corridors, units, clamped 0–128. Lower values allow closer approaches without shrinking the collision hull or disabling wall-slide prediction. |
| `bot_strafe_tolerance` | `80` | Horizontal waypoint/recorded-node acceptance and landing-corridor tolerance, units, clamped 16–256. Nodes mark progress rather than requiring exact touchdown; grounded height and lateral checks prevent unrelated nodes being skipped. |
| `bot_strafe_loosen` | `1` | `1` relaxes non-hazard strafe-jump checks so bots commit to chains: waypoint lookahead allows 64-unit rises per link and 96 units overall, a 96-unit minimum grounded corridor, a temporarily hidden current waypoint, step-ups onto stairs/ramps in the arc simulation, takeoff from and landing on solid brush entities, bumping players, and pauses (instead of aborting) a running chain during a roll. Navigation crouch is held off while a chain owns input and for 300 ms after strafe input at speed, so it cannot turn into a roll. Hazard, `trigger_hurt`, lava, slime, no-drop, fall-damage and route-endpoint checks are unchanged. `0` restores the strict limits (32/64-unit rises, 160-unit corridor, world-only contacts, roll aborts). Compare with `strafeJumpStats`. |
| `bot_strafes_backwards` | `1` | Master switch for backward strafe escapes, including saber-only duels. With `bot_smartRetreat 1`, eligible retreats use a sideways circle launch when the safe route points within 20 degrees of directly away from the opponent: A/D without W/S, viewing approximately 90 degrees from the opponent. With the default `bot_smartRetreat 0`, takeoff retains ordinary inverse-key movement. Ground preparation keeps the existing 15-degree wish sweep; takeoff uses the validated route heading. Off-axis routes retain inverse-key movement instead of changing the safe path to achieve a pose. After takeoff the normal inverse strafe controller and 60-degree target-view cone resume; only the opt-in grounded sideways launch permits 70-110 degrees. Ground approaches face the target. Backward escape routes may repeatedly attempt Push against a visible opponent within effective Push and pull/Drain range, subject to cooldown, aim, Force legality and defense. Close visible-enemy escapes remain disallowed when backwards movement is disabled. Flag carriers retain their scoring-base goal. |
| `bot_footing` | `1` | Final movement smoother. When separate subsystems queue opposite forward/back or left/right moves within 150–250 ms (shorter for higher skill), the reversal becomes a stop until the hold has passed, and crouch/walk cannot be re-pressed within the same hold after release. Stopping is always immediate. Strafe-jump chains, flipkicks, gripkick, pullkick jumps, rolls, knockdowns and swing dodges are exempt. The drain/retreat lateral step now holds one trace-checked side for 1.2–2.4 s instead of flipping every 1.5 s. `0` disables. |
| `bot_footing_debug` | `0` | `1` prints each bot's deferred direction reversals per second, to measure leg twitching. |
| `bot_strafe_nodetimeout` | `5000` | Recorded-route node progress timeout, milliseconds, clamped 1000–15000. Increase for longer or slower segments; stalled routes still fall back to normal navigation. |
| `bot_onlystrafes` | `0` | Test preference: starts eligible strafe navigation without the frequency wait and also considers safe direct enemy corridors without requiring increasing separation. Requires enabled strafe jumps and positive frequency. Does not force jumping: combat, required interactions, physics, proximity, collision and hazard checks still take priority, with ordinary navigation as fallback. |
| `bot_minstrafe` | `320` | Minimum opponent distance before chase/escape strafe jumps; improvised jumps stop below 75% of this. Navigation strafes yield inside close-combat range (~384 units) or to a closing enemy. Recorded routes retain airborne input, but non-carriers in every mode hand off on landing to visible enemies within the bounded `bot_targetdistance` combat range unless deliberately chasing/escaping. Nearby flag threats take priority. |
| `bot_strafetrack` | `1` | Records human routes beginning with a circle jump, a roll off a ledge, or a vertical wallrun. `0` off, `1` start/end messages, `2` also prints landings. Special starts need a recent grounded run-up and a real airborne-to-ground landing; an ordinary ground roll is not saved. Spectators are never recorded; bots only with `bot_strafetrack_bots`. |
| `bot_strafetrack_bots` | `0` | Comparison mode: `1` also records bot strafe jumps (from the bot's own takeoff) into the same tables with `bot = 1` and the player name prefixed `[bot] `, so bot and human keys/yaw can be compared command by command after `exportStrafeTrack`. Bot recordings never go into `.botroute` files and are quiet unless `bot_strafetrack 2`. |
| `bot_strafetrack_autoexport` | `1` | Automatically rewrites and reloads generated `.botroute` data after saved human routes or confirmed CTF objectives. `0` leaves database capture enabled but requires manual `exportStrafeTrack` to regenerate route files. |
| `bot_strafetrack_exportinterval` | `60` | Minimum seconds between automatic route-file refreshes while the server is running; values below 10 are clamped to 10 seconds. End-of-match/map/shutdown refreshes are separate. |
| `bot_trackexport_partmb` | `2000` | Size in decimal MB at which `exportDuelTrack`, `exportStrafeTrack` and `exportSoak` start a new `_partN` CSV. Values outside 1–2000 use 2000 (GitHub release assets must be under 2 GiB). Use `24` for repository/chat uploads. |
| `bot_strafe_escaperoutes` | `1` | Retreating bots try recorded wallrun escape routes before ordinary routes. |
| `bot_strafe_landtolerance` | `64` | A hop touchdown further than this (horizontal units) from the recorded landing is a miss: the bot takes no further hops of that attempt and continues from where it is. Hops that mostly miss (per route and speed context) trim the route after that hop; good landings restore it. `0` disables misses and trimming. |
| `bot_strafe_landheading` | `25` | Touchdown travel direction this many degrees off the recording is also a miss. `0` ignores heading. |
| `bot_strafe_landspeed` | `0.8` | Touchdown speed below this fraction of the recorded speed is also a miss. `0` ignores speed. |
| `bot_strafe_subroutes` | `1` | Try one-factor variations on recorded hops that miss, are shorter than 150 u or restart within 51-150 ms: takeoff offset (±12/36/72 u, only along a safe walk), yaw ±6°, jump delayed 50/100 ms, Force Jump hold ±80 ms, strafe timing ±50 ms. The route soak tries the least tested; live play uses one only after it and the recording each have 5 tries and it has the better success bound. `0` always follows the recording. |
| `bot_strafe_trusthuman` | `1` | `1` skips predictive arc, flight and ground checks on trusted recorded hops (no recorded death, failures within bounds), including circle preparation, landing-release commands and rejumps. Drift changes steering but does not end a trusted hop by itself. Collision, landing and progress checks still use actual movement. Recorded deaths make the hop untrusted. `0` restores hazard prediction. Ordinary walking approaches/connections and improvised jumps always keep their hazard checks. |
| `bot_strafetrial` | `1` | Explore underused/untried recordings while retaining success-weighted selection. Two uninterrupted attempts resolve an ordinary trial; high-priority recordings get a bounded boost through four resolved attempts. Direct highways and highway feeders receive trial credit. `0` and flag carriers favor proven routes; carriers do not receive novelty bonuses. Player contact/combat interference earns neither success nor failure. Bonuses never override progress, legality or safety. |
| `bot_route_combathold` | `1` | Holds incidental combat during recorded travel. In every mode, grounded non-carriers yield to a visible opponent within `bot_targetdistance` (capped at 2048 units; 512 when unlimited). During an airborne navigation hop without a higher-priority objective, bots may face and fight a visible enemy while preserving the planned movement; eligible combat takes over on landing. Deliberate chase/escape travel can continue. Nearby flag threats take priority even for carriers. Waiting carriers do not start another route. `0` permits combat without releasing airborne recorded movement. Hard engine states and required interactions retain priority. |
| `bot_route_gunfire` | `1` | Bots holding a gun with ammo keep aiming and firing at a visible enemy (within 2048 units) on recorded routes and during strafe jumps, including in mid-air. The view turns to the enemy while the movement keeps its planned world-space direction toward the landing. Mercs discard queued fire when their target is lost, invalid, obscured or outside the final command's 90-degree aim cone; valid aimed breakable shots and planted detpack detonation remain allowed. Queued gun fire no longer pauses strafe jumps. `0` restores `bot_route_combathold` behaviour for gun bots. |
| `bot_gun_kitedistance` | `600` | Gun bots retreat (strafe-jumping away when a safe corridor exists) from enemies holding a saber or knowing push, pull, grip, lightning or drain, while closer than this many units, and keep shooting while they move. Flag carriers keep their own escape logic. `0` disables kiting. |
| `bot_disruptor_sniperange` | `512` | At or beyond this range a disruptor bot not on a route taps alt-fire to zoom, waits for the zoom to lock, then holds attack without movement input (required by the engine) for a full charge (1500 ms by default). It can begin near a jump's apex with a target in view when its predicted ballistic path is safe; route and hazard movement take priority. It aims at head height and releases when its aim trace hits the enemy's head, or after 4 s. It unzooms when the enemy closes in, is lost, or it needs to move. The disruptor is also preferred at this range. `0` disables sniping. |
| `bot_soakmode` | `0` | `1` bypasses NewBotAI's no-human sleep gate in humans-only target mode, allowing navigation and route learning on an unattended server; it does not enable bot enemies there. With `bot_strafetrial 1` and no connected humans, under-tried routes and nonlethal failures with fewer than eight resolved attempts receive additional selection weight; route legality, progress and hazard checks remain in force. With target mode `-5` and no connected humans, mode 1 also enables continuous bot saber duels as described below. `2` cycles recorded route starts while no humans are connected; `3` continues while connected humans are spectating, but yields when a human is connecting or playing. Each attempt teleports to a clear, safe start and waits grounded at zero velocity. Wall contacts and low momentum do not by themselves fail an active hop: it continues toward the landing, with normal hazard checks and timeouts. Collisions remain counted; a real stall or death still counts as a failure. Blocked, unavailable and previously lethal routes are skipped. Existing duels finish normally before route soaking begins. Independently of this cvar, a living bot that stays within 32u of one spot kills itself to respawn after 1 minute when no humans are connected, or after 15 minutes when humans are connected. Meditation restarts that timer, so a meditating bot never does this. |
| `g_forceInputDebug` | `0` | `1` logs grip/push/pull acquisition or rejection reasons, command timing, aim and lockouts to the server console (at most once per second per client). Grip acquisition follows processed movement commands and adaptively sweeps continuous held-grip aim, independently of saber substeps. |
| `g_inputBufferMs` | `0` | Optional human input buffer, capped at 250 ms; `0` disables it. A generic push/pull press blocked by a temporary hand, weapon or push/pull cooldown may be retried on subsequent processed commands while it remains legal. A new generic command replaces the pending one; expiry, death, spectator, pause, or a change in duel state cancels it. Replayed force powers use current aim and still obey the normal legality checks. This does not buffer grip, saber throw, duel commands, or the selected `+useforce` key. |
| `g_inputDebug` | `0` | Player input trace that only observes and never changes input handling. `1` lets each player toggle `/inputdebug` to print the server's view of their own inputs to their console. `2` also writes every human player's trace to the server log. Each line shows the server and command time, FP, selected power, hand and weapon locks, push/pull cooldown, the `+useforce` release latch and whether the player is gripped. Events include `+useforce`/`+grip`/`+lightning`/`+drain` presses and releases, each received generic command (`force_pull`, `engage_duel`, ...) with the exact outcome (`cast`, or reasons such as `insufficient-force`, `hand-lock`, `weapon-lock`, `throw-cooldown`, `release-latch`, `duel trace hit no player`, `own duel request still locked`), and held `+useforce` push/pull/grip outcome changes. `usercmd discarded` lines show usercmds the server dropped because their time did not advance (`pmove_fixed` or race rounding, or the +200 ms clamp). Their presses, releases and generic command are now carried to the next processed usercmd, so a release lost this way no longer leaves the release latch stuck. Output is capped at 20 lines per second per player. |
| `bot_flagprioritydistance` | `512` | CTF. A grounded non-carrier within this distance of an actionable flag goal cancels its recorded route and walks toward the flag when the height, swept path and floor checks are safe. If a direct walk is unsafe, strafe-route starts are suppressed and safe ground navigation takes over. The flag remains the movement goal during combat while combat actions may continue. `0` disables the enlarged radius; the ordinary 256-unit safe direct-finish check remains. |
| `bot_strafejumps_debug` | `0` | Levels are separate views. `1`: decisions only - coloured `[SFJ reject]`, `[SFJ start]` (route, Force Speed, goal), `[SFJ end]` (route, node, reason; an enemy-close end names the enemy as `[name]`), with start/walk/no-pick lines naming the goal player or flag instead of a generic "enemy", `[SFJ trust]` and `[SFJ speed]`. `2`: level 1 plus route planning and following - `[SFJ goal]` (goal type and player/flag, distance, route chain toward it, whether the next start is ahead or a ^3BACKTRACK^7), `[SFJ approach]`, replay and pick explanations. `3`: level 1 plus execution - `[SFJ yaw]` corner/replay yaw traces, `[SFJ edge]` ledge-escape candidates, hazard vetoes, and lines drawn to the goal (cyan) and next start/landing (green ahead, yellow backtrack). Colours: ^5cyan plan/goal, ^2green start/trust, ^3yellow end/reject, ^1red hazard, ^6magenta yaw, ^8orange edge. Older detail: `2` also reports starts and selected recorded-route explanations (goal, chosen/next-best route, entry, speed summary, replay sample and wallrun counts, reliability and prior results), `trusting human route hop` with node, deviation and bot/human speed, a 1 s `[SFJ replay]` heartbeat (sample, deviation, cross-track, speeds, copied keys and yaw), route ends for going off course or losing momentum, and recorded wallrun trigger/jump-off timings; `3+` adds hop traces. All levels print to the server console and every client console, and turning the cvar on prints a banner with the loaded route, replay and wallrun counts. Rejections are rate-limited to once per second per bot, level-2 info to every 250 ms. Includes initiation waits, final-input conflicts, and waypoint-skip rejection reasons. |
| `bot_hopfrequency` | `0` | Deprecated but retained for existing configurations. Controls ambient and discretionary combat hops only; leave `0` to disable them. Emergency jumps, kicks and required map traversal are separate. Use `bot_strafejumpfrequency` for navigation strafe initiation. |
| `bot_waypointskip` | `2` | Waypoint goal distance, in trail points, clamped 0–256 (`0` = legacy one-point-at-a-time). Out of visible combat the bot picks a goal this many points ahead along its trail direction, follows the points in between (taking the farthest directly reachable one, with a clear grounded hull path and safe floor, up to 8 points at a time), and chains a new goal in the same direction on arrival. The goal stops at flagged waypoints and the destination, which are still visited. When the next trail point fails, the bot looks for a visible unvisited point closer to the goal and only reverses direction after 750 ms without progress. Re-acquiring a lost waypoint also prefers points toward the goal instead of the nearest one, which is often behind. A visible enemy clears the goal. |
| `bot_redirectcooldown` | `800` | Cooldown (ms) after a wall-triggered redirect reaction. During this window the bot keeps the chosen redirect heading instead of immediately rerolling another wall reaction, reducing tight-space spin loops and repeated reaction hopping. |

`bot_strafejumps` supports only the effective JKA/co-op-JKA physics selected by `PM_GetMovePhysics`; special/ramp/super-jump styles and force-speed/rage modifiers fall back to normal AI movement. Its conservative predictor uses live speed/gravity, the command's actual pmove slicing, JKA air acceleration, and the level 0-3 levitation launch adjustment made by the second `PM_CheckJump` call in the takeoff slice. It approximates future released-command air movement; it does not run pmove, inject velocity, or change shared physics. Close combat, attacks and saber techniques/defense can prevent improvised jumps, but soft combat conflicts do not interrupt a selected recorded route. Deliberate use, exclusive force movement, flipkicks, knockdowns, mounted/water/use states, forced movement, special jumps and required map interactions retain priority; eligible rolls can pause travel. Opportunistic random-use presses are suppressed only while this controller owns the command. Airborne jump is released; a landing may immediately re-jump only after pmove consumed a released command and cleared `PMF_JUMP_HELD`. Otherwise the landing release phase remains.

Recorded human routes are considered before improvised waypoint corridors. Circle starts can be approached from up to 3,072 units away along a swept, floor-checked path, even when a legacy waypoint is closer or points elsewhere; mid-route joins still require forward alignment. Routes can cross fatal drops: a validated jump is checked along its flight path and at its landing, not against empty ground underneath. With `bot_strafe_trusthuman 1`, trusted recorded hops also retain input through circle preparation and landing-release/rejump transitions when prediction sees a ledge or hazard. Ordinary grounded approaches, walking connections, improvised jumps and untrusted hops retain all checks; required mover interactions remain barriers. Ordinary walking treats a wall or a small ledge riser ahead as an obstacle, not a pit: the floor is probed where the bot can actually reach, so it keeps walking (and jumping obstacles) instead of freezing.

On detecting a ledge before acquiring a route, navigation gives recorded circle-start discovery a chance before starting ledge recovery. Only a trusted, ready-to-start hop can bypass that recovery; discovering a walking approach does not authorize crossing a gap.

### Sideways retreat circle jumps

The escape controller previously forced inverse-diagonal input during circle preparation and kept the enemy inside a 60-degree view cone. That prevented the side-only, approximately 90-degree launch used by humans. The ground preparation and takeoff now use side-only input when the validated escape wish points nearly directly away from the enemy. This includes saber-only retreats, not just flipkick recoil. The view/key transformation preserves the world-space wish exactly; it does not rotate the route, invent a landing, bypass a hazard check or add a new getup escape. Recorded-route combat aiming cannot overwrite the launch view. Airborne continuation retains the existing controller.

A targeted sample from the `Dueltracks` release joined the base and part-40 event attachments with the base and part-8 geometry attachments (local aliases `events.csv`, `events40.csv`, `geometry.csv`, `geometry8.csv`). Among matched player-commanded takeoffs with **own** horizontal velocity away from the opponent above 100 u/s, humans had 164 jumps: 74 included strafe input, 64 were side-only, 23 viewed the opponent from 70-110 degrees, and 15 combined side-only input with that angle. The four matched bot retreat jumps had none of these features. This supports adding the launch style, not claiming it is universal or proving a success-rate advantage; the bot sample is particularly small. Reproduce the counts using DuckDB in that CSV directory:

```sql
CREATE VIEW e AS SELECT * FROM read_csv_auto('events*.csv',
  all_varchar=true, union_by_name=true);
CREATE VIEW g AS SELECT * FROM read_csv_auto('geometry*.csv',
  all_varchar=true, union_by_name=true);
WITH movement AS (
  SELECT e.participant_kind::int AS kind,
    e.forwardmove::int AS f, e.rightmove::int AS r,
    g.self_yaw::float AS yaw,
    degrees(atan2(g.enemy_y::float-g.self_y::float,
      g.enemy_x::float-g.self_x::float)) AS bearing,
    ((g.self_x::float-g.enemy_x::float)*g.self_vx::float+
     (g.self_y::float-g.enemy_y::float)*g.self_vy::float) /
    nullif(sqrt(pow(g.self_x::float-g.enemy_x::float,2)+
      pow(g.self_y::float-g.enemy_y::float,2)),0) AS away
  FROM e JOIN g USING(parent_id,participant_key,event_index)
  WHERE e.event_type='air' AND e.note='jump' AND e.upmove::int>0
), retreats AS (
  SELECT *, abs(degrees(atan2(sin(radians(yaw-bearing)),
    cos(radians(yaw-bearing))))) AS angle
  FROM movement WHERE away>100
)
SELECT CASE WHEN kind=0 THEN 'bot' ELSE 'human' END AS player,
  count(*) AS jumps,
  count(*) FILTER(WHERE r<>0) AS strafe,
  count(*) FILTER(WHERE f=0 AND r<>0) AS side_only,
  count(*) FILTER(WHERE angle BETWEEN 70 AND 110) AS near_90,
  count(*) FILTER(WHERE f=0 AND r<>0 AND angle BETWEEN 70 AND 110)
    AS side_only_near_90
FROM retreats GROUP BY ALL ORDER BY player;
```

### Flag final links, carrier commitment and chain learning

- **Final links.** A route segment of 1-3 hops that lands within 384 units of the travel goal (the flag stand, or the capture point for carriers) is a final link. It may start up to 768 units behind the bot, and is treated as a forward start. This holds even when the goal is out of view, because a tall Force jump often hides it. Picking a final link adds a bonus: (768 − end distance) × reliability (0.25-1), and ×1.25 when the link starts with a Force jump. Chains and longer routes landing there get the same arrival bonus, so a short route does not displace a continuous highway merely for being short. A picked final link, or a carrier's pick within 768 units, is not swapped for a "forward walk" diversion.
- **Plan stickiness.** A new plan replaces the previous first route only if it scores more than 1.15× higher. The previous plan is kept for 1.5 s; for flag carriers the margin is 1.35× and the plan is kept for 4 s. When the bot picks up or loses a flag, old plans and route-start walks are dropped. A carrier keeps walking to its chosen route start for at least 4 s. A route started before the pickup ends at the next landing unless its remaining landings get the bot at least 128 units closer to the capture point.
- **Urgent flag recovery.** When an enemy carrying the team's flag is closer to its own scoring base than the bot is, non-carriers prioritize recovering that flag over other flag goals. An existing recorded route that ends no closer to the carrier is released on landing; scoring with a carried flag and movement safety remain higher priorities.
- **Momentum floor.** A landing below 220 ups on a hop the human carried at 300+ ups can count as an ordinary momentum failure, never a death. This is evaluated only on the ground, at least 100 ms after launch; knockback and grabs are excluded. Airborne speed dips and collision evidence do not release steering before landing. Only genuine terrain deaths produce lethal evidence.
- **Chain results.** Bots record each route-to-route chain they run in `botroutes/<map>.botroute_chains` (`botroute_chains 1`, then `fromId fromAt toId toAt successes failures` per line). Entries are matched by recording identity, keep up to 2,048 pairs, and halve old tallies above 24. A completed chained route is a success; a stall or failure is a failure; interruptions are ignored. Chain edge costs are multiplied by 0.5-1.5 based on these results, so a better chain can still win. The route a human ran next on a capture journey (`objective_next` in the export) counts as two prior successes. Right after a route, the seed cost of its proven follow-up gets the same factor.
- **Flag post.** In CTF modes and CTY, a defender with return-capable teammates, or a carrier waiting at home, settles within 40 units of its explicit post and stays settled through 96 units of drift, with no more than 48 units of height difference. Escorts settle within 128 units of a visible friendly flag carrier and resume following beyond 192 units. Waiting holds final movement and yaw, crouching after 3 s; it does not trigger stuck-navigation replans, stuck respawns or new routes. A changed objective/carrier, flag loss, nearby combat, damage or hazard/recovery movement releases the hold. Pickups, flag recovery and scoring never count as waiting posts, and airborne hops retain movement until landing. Defenders do not run patrol routes around the base yet.

### Goal-aware route acquisition and recovery

CTF/CTY goals work without a legacy waypoint file. Carrying a flag selects the
home base; otherwise a stolen/dropped own flag is preferred when its estimated
travel cost is no greater than the enemy flag's. A safe own flag selects enemy
flag attack; an allied carrier selects escort. Nearby visible combat still takes
input priority for non-carriers. Defenders pursue a stolen own flag (or recover
its dropped location), unless a teammate carrying the enemy flag is closer to
the bot; then they escort that teammate. Assigned defenders
escort when their own flag is safe, or guard home if a return-capable teammate
is available; a lone defender attacks instead. When both teams' flags are not being
carried and the own flag is safe, unforced bots reserve one defender, increasing
that allocation with the number of enemies within 1024 units of home while keeping
at least one teammate free to attack. Nearby human or explicitly ordered defenders
count toward that allocation. Roles are cached for three seconds; carriers,
retrieval, escort and explicit orders retain priority. TFFA route selection seeks
an eligible teammate when isolated, rather than independently hunting, while an
already nearby teammate satisfies the grouping preference. Base guards engage visible enemies
within 512 units only while those enemies remain within 768 units of the base;
hard hits still permit immediate self-defense. Defensive recovery/escort/capture
runs ignore discretionary enemies beyond 256 units, but recovery may engage the
flag thief. Carriers prioritize returning
to the original home base over equipment gathering and forced roles. Within 512
units of home, a carrier whose own flag is missing waits near the stand if a live,
connected, non-carrying teammate can retrieve it; without that support it can
hunt the thief or recover the dropped flag. Waiting does not suppress self-defense.
Non-carriers prioritize returning the missing flag when an allied carrier is
waiting at home, rather than all choosing to escort it.
Bots within 512 units of their flag prioritize visible opponents within 768 units
of it over starting or continuing a grounded strafe route. In a valid force-use
opportunity, they push when the flag lies between them and the opponent, or pull
when the opponent lies between them and the flag. Costs, aim, power-disable bits
and emergency defense still gate these actions. Other modes pursue the current visible/recently seen enemy, or
use a map objective/free-run goal; defensive routes must increase separation.
`bot_strafejumps_debug 2` names the goal and player, selected entry, next chain
route, destination route, goal gain, travel cost, alternative, mean/peak/end speed,
completion history and rejection categories.

Route starts also form a bounded walking graph: up to eight nearby safe links
per start (1,024 units each), acquired within 3,072 units and at most 12,000 units
of walking. Complete paths of up to 16 starts are followed; overlong paths are
rejected, never truncated. Every leg is swept/floor/hazard checked, refreshed
while walking, and final commands retain the immediate ground-safety check.
Unreachable/distant starts fall back to ordinary navigation. Progress timeouts
discard stalled plans. Walking acquisition does not depend on a queued legacy
movement direction and never treats a walk connector as a jump permission.

Backtracking: a walk to a route start is committed for 2.5-6 s (by distance) and
is not wiped by heading changes before then. A start behind the goal heading is
only chosen when its goal gain is at least half the walk cost plus 384 units.
When the flag/objective travel goal (else the waypoint destination) is in line
of sight within 3,072 units, bots keep going forward: route starts behind them
are skipped unless within 192 units, and a committed walk back to such a start
is dropped.
Bots learn backtrack loops: three replans to the same start within 12 s without
getting 64 units closer, or 10 s without 128 units of progress toward a flag
goal, records a loop on that route (persisted in `.botroute_stats`) and blocks
it for that bot for 30 s. Each learned loop lowers the route's walk score
(1/(1+0.5×loops), floor 0.15); actually starting the route removes one loop.
Each bot also keeps a progress memory of its last 8 route starts with the goal
distance at each start. Re-picking one of those routes within 45 s without
having gained 128 units toward the goal is vetoed as a loop (same 30 s block and
loop count), for every goal type including flag recovery. The memory resets when
the goal type changes, on death and on capture. Backtracking to a route start
behind the bot must pay off twice the walk-back distance, and a chain must gain
at least 128 units toward the goal unless it lands on the goal.
Near-goal cutoff: for flag-attack and scoring goals, once a hop lands within
768 units of the flag and the remaining landings get no closer (64 units slack,
128 when the goal changed mid-route), the bot ends the route there instead of
hopping on and carrying momentum away. This applies to carriers and attackers
and counts as an interrupted attempt, not a failure.
Flag landings gain exponential priority: (384 − d + 1536·2^(−d/96)) × reliability
× capture evidence, where capture evidence (1–3) grows with human capture
journeys and bot captures, weighted by capture speed against a 40 s reference
(0.5–2×). Route edges that led to captures cost up to 3× less in chain planning,
so highways that feed scoring routes rank higher.
CTF bots with no assigned role attack the enemy flag (or recover their own flag
when it is away) instead of returning to their safe own flag; a carrier near
home whose own flag is taken goes to recover it.

Whole-route scoring combines 65% mean and 35% peak speed, with completion,
per-hop reliability and measured performance. New exports include `max_speed`
and `average_speed` (distance / elapsed time); older files use all landing-node
speeds, not just circle-start speed. Chain edge costs also favor faster routes.
A newer recording supersedes a nearby matching route only after both have four
resolved attempts, the newer has at least three completions, more than 5% better
measured speed, no fewer jumps, no worse smoothed completion rate/deaths/unsafe
results, and an available, safely reachable approach. `route_id`/`recorded_at`
keep recording identities distinct in version-6 route statistics; old statistics
remain readable but are not silently credited to a new recording.

Trusted recorded corners can trade acceleration for turning/braking, widening
the wish/velocity angle from 74 up to 110 degrees and anticipating the next
segment near its landing. Predictor and command generation use the same cap.
Full, side-only/half-beat, W-only transition and inverse retreat keys preserve
the intended world-space wish direction rather than changing side accidentally.
Hazard, endpoint and actual-landing gates remain unchanged.

Blocked grounded navigation tries a safe back/diagonal/side step for 400ms,
rechecking the actual command, rather than endlessly renewing a stationary ledge
pause. With no opponent within the navigation guard distance, a level-3
levitation bot contacting a tall wall can attempt a short vertical run using
fresh jump/release/jump inputs, then release forward after 160ms. This requires
legal powers, no exclusive combat movement, headroom, a clear rear floor lane
and a nonlethal swept return arc; it has a three-second cooldown. Lower-level
wall flips and unverified forward vaults are deliberately not substituted.

Ledge escapes aim for the route start, the active route's next landing or the
travel goal (flag, enemy, item) before a legacy waypoint. Legacy waypoints are
only swapped for edge dancing when no route or travel goal is active. A new
escape at the same edge within four seconds never reverses the previous one
unless nothing else is safe. An escape keeps going past its 700 ms commit until
the bot is 64 units from where it started (at most 1.4 s), while the way ahead
stays safe.

Reproduce the `Strafetracks4` input comparison:

```sh
python3 scripts/strafetrack_report.py /path/to/strafe-release
```

The script prints file hashes and exact SQL. Of 1,120 routes, 1,071 are human
routes on eight maps: mean start/peak/end speeds are 294.3/571.7/114.4 u/s, and
1,066 have a peak above the circle start. Across 313,415 human airborne samples
with recorded velocity and yaw rate at least 45 degrees/s, 17.1% exceed a
74-degree wish/velocity offset (90th percentile 80.0 degrees). Another 27,606
such samples require displacement-estimated velocity; they are reported
separately (20.3%, p90 82.3 degrees). These are post-pmove observations, not exact
pre-acceleration motor templates. The earlier unverified 34%/94-degree estimate
is not used. Missing hop style values remain unknown rather than becoming zero.

Arc validation performs bounded swept player-hull integration at the command's pmove slice size until a real static, walkable contact; unresolved falls are rejected rather than vertically probing for a floor. Ceilings, dynamic blockers, lava, slime, no-drop/void areas, and instant-kill `trigger_hurt` volumes along the full arc reject the intent. Landing-corridor slack uses `bot_strafe_tolerance` instead of requiring exact waypoint landings. Cached checks are reused only for matching route/input choices; every takeoff/rejump is refreshed, and meaningful airborne heading changes require revalidation. Instant-kill triggers are cached per map instead of being queried with an area search for every sample. Selection and final command ownership both require the AI's own queued movement to be aligned with the corridor.

The lookahead permits local turns up to 45 degrees and a total departure up to
60 degrees from the first segment, not arbitrary hairpins. Both starting sides
can be tested for clearance. Compensated view yaw makes diagonal and strafe-only
commands produce the world wish direction used by prediction. Required route
endpoints and lethal terrain remain barriers. Holding-position diagnostics
separate `beStill`, waiting, and camping; these are not blanket-disabled.

The latest uploaded human strafe export has 2,114 routes, 7,507 landing nodes,
and 461,386 input frames. A total of 57,846 input frames have `force_jump = 1`,
across 312 routes; on `mp/ctf4`, 38 of 82 routes include force-jump input. The
input rows include position, velocity, jump-held and force-jump state, but not
force-speed state, wallrun timing, or collision entities/outcomes. These exports
are snapshots split across `strafetrack_inputs (3).csv` and
`strafetrack_inputs_part2.csv` through `part4.csv`; do not add the older,
fully-contained snapshots to these counts.

Reproduce the route, frame, and force-jump counts using Python's CSV reader:

```python
import csv
from pathlib import Path
root = Path("/absolute/path/to/botnav")
def load(name):
    with (root / name).open(encoding="latin1", newline="") as source:
        return list(csv.DictReader(source))
routes = load("strafetrack_routes (3).csv")
inputs = sum((load(name) for name in [
    "strafetrack_inputs (3).csv", "strafetrack_inputs_part2.csv",
    "strafetrack_inputs_part3.csv", "strafetrack_inputs_part4.csv"
]), [])
force_routes = {r["route_id"] for r in inputs if r["force_jump"] == "1"}
ctf4 = {r["id"] for r in routes if r["mapname"].lower() == "mp/ctf4"}
print(len(routes), len(inputs), len(force_routes), len(ctf4), len(ctf4 & force_routes))
```

Recorded hop styles carry a force-jump flag and estimated apex height. For trusted
Force jumps with replay input, bots time release from their own takeoff using the
recorded jump command, independently of which sample is steering the bot.
Without usable timings they use the recorded height. Levitation must be available
and enabled. Confirm route starts, force-jump takeoffs, landing
completion, and retained speed with `strafeJumpStats reset` / `strafeJumpStats`.
The capture does not identify individual collision normals or entities, so bot
route stalls are the available evidence for collision-prone route selection.
Future recordings should include force-speed state, wallrun state/timing, and
bot collision outcomes before those behaviors can be replayed or learned safely.

Walls: the takeoff arc uses the real 15-unit player hull and removes speed into
walls while continuing bounded wall-slide simulation (up to 64 contact slices).
Brief speed losses near ground speed no longer immediately discard an established
chain: slowdown must persist for one second before recovery or release. Loosened
recorded routes may rebuild speed after a safe landing while node progress remains
within its timeout. Recoverable predicted contacts continue acceleration and
wall-slide simulation rather than requiring a collision-free hop. A safe landing
is still required; lava, slime, no-drop and `trigger_hurt`/kill checks are unchanged.

Initiation ignores queued navigation jump/delayed-jump/walk requests (the controller supplies its own jump timing once it owns input).

`strafeJumpStats [reset]` (server console) prints how often bots started, took off, followed recorded routes, aborted and were released by a wall/slow-down, plus the most frequent rejection reasons since the last reset. Rejection reasons are only tallied after the command has been run once (or while `bot_strafejumps_debug` is on), so run `strafeJumpStats reset`, play, then `strafeJumpStats` to compare wall rejections before and after tuning.

It also reports recorded completions, stalls, interruptions, blocked takeoffs,
and circle approaches started/reached. Compare these with takeoffs per route
start and retained speed, rather than treating every rejected frame as a failed
route. Live map acceptance still requires an in-game run: approach a human start
past a nearer jump/duck waypoint, complete and chain routes, bump an ordinary wall,
then repeat near lethal terrain and required doors/lifts. Confirm ordinary
navigation resumes when no reachable start or continuation exists, and compare
retreat view/input with `bot_strafes_backwards` set to `0` and `1`.

Movement references: [OpenJK](https://github.com/JACoders/OpenJK) maintains the
Jedi Academy engine, derived from the Quake III/id Tech 3 family.
[Injx's strafing theory](https://github.com/5xp/strafe-theory/blob/master/strafing-theory.md)
explains why half-beat's diagonal input followed by the opposite strafe-only
input can produce the same acceleration vectors as ordinary alternating strafes,
with different view angles. It is not a special acceleration boost or a rule to
hold one strafe key for two jumps. Use this repository's `PM_GetMovePhysics`,
`PM_AirMove`, `PM_CheckJump`, and command slicing as the authority for JKA
prediction; do not import CPMA/race constants into ordinary combat movement.

Dense waypoint trails use `bot_strafejumpwaypoints`, not a large ordinary skip setting. During a committed strafe sequence, already-passed, unflagged waypoints may advance within the validated linked corridor so navigation does not aim backward at them. Advancement remains bounded, stops at required interactions/destinations and visible-enemy combat locks, and rechecks collision/hazards at the bot's actual flight height. It does not demand a walking floor immediately under an airborne bot or blindly advance to the hundredth point. Budget exhaustion and rejected advances appear in strafe diagnostics.

Hand-authored strafe-jump routes: put a `botroutes/<map>.botroute` file next to the map's `.wnt` waypoint file (`routes/<map>.botroute` is also read), e.g. `botroutes/mp/ffa1.botroute`. Up to 256 single-jump hints and 896 recorded routes (768 plus 128 wallrun escape routes) are read per map (48 MiB per file):

```
// comments are allowed
strafejump
{
    start_pos   1200.5 -450.0 128.0
    end_pos     1850.0 -450.0 128.0
    min_speed   450
}
```

A bot uses a route when it is within 96 units of `start_pos`, or alongside the route (within 96 units sideways, 64 units of the route's height) before 85% of its length, and is moving toward `end_pos`. Routes take priority over the waypoint corridor and do not need straight waypoints, but every takeoff still passes the same arc/landing/hazard checks and enemy rules. `min_speed` (optional): the first half of the route is for building speed; past halfway, a grounded bot slower than `min_speed` will not take off on the route. `src_area`/`dest_area` from AAS-based route files are accepted and ignored (these bots use waypoints, not AAS). Use `/viewpos` in-game to read coordinates. With `bot_strafejumps_debug 1`, a speed-gated route prints `route hint: below min_speed past the speed gate`.

**Chaining and escape behaviour (no cvars):**
- **Re-jumps:** once a chain is running (air, landing or re-jump phase), a landing that fails the strict corridor or route-continuity check is still accepted if the floor is walkable and the landing heads at least half along the route (`BotSFJ_ChainLandingAllows`). The first takeoff keeps the strict rule. Hazard, trigger_hurt, lava, slime, nodrop, steep-floor and fall-speed checks are never relaxed.
- **Wall scrapes:** a chain is only released for being slowed below ground speed after it has stayed slowed for 200 ms (`BOT_SFJ_WALL_SCRAPE_GRACE_MS`), so a brief scrape no longer ends it.
- **No ground crouch at strafe speed:** the combat hop and the navigation duck do not crouch on the ground while the bot moves faster than ground speed, because in JKA that starts a roll and drops the chain. Deliberate dodge and wall-escape rolls are unchanged.
- **Escapes:** a retreating bot may start an escape strafe once the enemy is 128 units away (`BOT_SFJ_ESCAPE_MIN_DISTANCE`), or at `bot_minstrafe` if that is lower. The escape is cancelled below 75% of that distance. Chase strafes still use `bot_minstrafe`.

### Adding spawn points

`setspawnpoint [team]` adds a spawn at your current position and facing, using
the same spectator-follow position adjustment as `amtelemark`. Omit the team
(or use `0`/`free`) for a neutral deathmatch spawn; `1`/`red` and `2`/`blue`
add team spawns. Team names are case-insensitive and require a team gametype.
CTF/CTY creates both initial-spawn and respawn points; Team DM/JVM and Siege
use their respective team spawn types. Spawns are immediately available to
normal human/bot spawn selection, alongside existing map spawns.

This client-console command requires the `ammap`/change-map admin permission,
not cheats or race teleport access. It does not require `bot_editmode`.
Placement inside solid geometry is rejected. Added points last only for the
current map session; they are not saved and disappear on restart/map change.

### Recorded strafe routes (`bot_strafetrack`, `exportStrafeTrack`)

Use `exportStrafeTrack` with no selector for the complete CSV export and normal
route-file regeneration. To avoid large raw input exports, select one dataset:
`exportStrafeTrack routes|nodes|inputs|objectives|sessions|journeys [prefix]`.
Only the selected CSV is rewritten; a selector does not regenerate or reload
bot route files. `exportTrackSummary [prefix] [-timestamped|-stable]` writes a
compact, grouped inventory of duel sessions/participants/events/geometry, strafe
routes/nodes/inputs, learned sequences and CTF objective events/journeys/sessions
without exporting raw streams. The single CSV uses `record_type`, `category`,
`mapname`, `records` and named metric columns; metrics not applicable to a row
type are zero.
By default it overwrites the stable summary filename; `-timestamped` preserves
prior summary files.

#### Editing recordings (server console or rcon only)

Stop active recordings and let queued saves finish before deleting. Database IDs
are printed when recordings save; they are not the debug route-array index.

| Command | Effect |
|---|---|
| `deleteroute <ID>` | Delete one saved recording and its bot outcomes. |
| `deleteroute last [clientnum]` | Delete the newest recording in the server's current map recording session, or the specified client's recording session. |
| `deleteroute session [clientnum]` | Delete that entire recording session and begin a fresh session. |
| `deleteroute <mapname>` | Clear all saved recordings and bot outcomes for that map. |
| `deleteroute radius [units] [clientnum]` | Immediately delete current-map recordings whose **start** is within this 3D radius of the reference player; remember a supplied positive radius (default 200). Endpoints and crossing paths do not match. |
| `routepriority high\|normal [clientnum]` | Set priority for future recordings: server default without a client, or an override for that recorder. Default `normal`. |

Radius commands require an explicit playing human client number unless exactly
one human is playing. Deletions include stored inputs/nodes and applicable chain
evidence, regenerate the route file and reload it; ordinary waypoints, manual
route blocks and combat learning are not deleted. Recording sessions are
independent of CTF capture sessions. High priority persists with the recording,
gets export preference during trials, and gives a bounded runtime boost for its
first four resolved trials with `bot_strafetrial 1`; it cannot bypass safety.

Old nonlethal route-end markers are repaired automatically on loading outcome
format 12. Positive lifetime hop evidence also repairs older recent counters
when passes at least match failures and no traversal death exists. No manual
reset is needed; genuine recorded deaths remain conservative.

With `bot_strafetrack 1` (default), the server records human strafe jumps on every map:
- **Start:** a circle jump (grounded forward+strafe, yaw turning at least 90 degrees/s, faster than ground speed, then jumping), or a grounded roll that leaves a ledge. Wallruns start an escape route instead (below). Roll starts include up to 250 ms of grounded run-up. Mid-air rolls and landing rolls cannot initiate recordings. The console reports the entry type and a temporary session counter; the saved database ID is reported separately.
- **While recording:** every usercmd the server processes (about every 8 ms at 125 fps, not once per server frame) stores forward/strafe/jump input, yaw, pitch, yaw change, command time and msec, position, horizontal velocity, speed, grounded state, jump-held, force-jump state, and Force Speed active state and level. The last 150 ms before the start (the takeoff flick) are kept from a short pre-roll buffer and have negative `time_ms`. Ground-to-air and air-to-ground transitions are measured at command resolution, so a landing and its hop style cannot be lost when multiple hops occur between server frames. Each landing becomes a route node (position, speed, strafe key held on that hop, air time) plus the hop's style: side-only share of the air time, side-switch point (% of the air time), first key side, takeoff and in-air yaw speed, and whether the player force jumped and how high. Each landing is the bots' next goal.
- **Capture/save separation:** each processed usercmd copies route measurements into a fixed per-player buffer; database writes happen later. Finished routes are saved at most one per server frame, and input rows are written in batches of up to 128 per frame. A new route from the same player starts once its previous route and inputs are persisted. Pending route and input saves are flushed on disconnect, match end, map change and shutdown. This describes the write schedule, not a guarantee of zero frame-time impact.
- **End:** the player has been on the ground at or below normal ground speed for 150 ms. Routes need a completed landing and normally at least 128 units of travel. Roll entries and escape routes may instead retain at least 32 units of travel or vertical change, allowing genuine ledge transitions. Ground-only rolls, hazards, death, teleporting, spectating and forced movement still discard the recording.
- **Escape routes:** any human vertical or diagonal (left/right side) wallrun starts a separate escape recording, anchored at the last ground contact within the past second. It runs alongside any normal recording, so a wallrun during a strafe route saves both. It ends after 500 ms on the ground with no movement keys or nearly still; the idle tail is trimmed and the stopping spot becomes the last node. Death or teleport discards it. Escape routes are stored with `escape_route=1` (older wallrun-entry routes count too), exported with `escape 1`, and have their own budget of 128 per map, newest first on cleanup. Human wallruns are recorded as escape routes. When a bot is retreating it takes a viable escape route before an ordinary one (`bot_strafe_escaperoutes`), copies the recorded ground run between hops, and replays side wallruns (ground jump into the wall, then the flip-off at the human's time). Recorded side wallruns are not counted as hop failures; accidental ones still are.

Kept routes go into the local tracking database (`LocalStrafeRoute`, `LocalStrafeRouteNode`, `LocalStrafeRouteInput`, the same file as duel tracking) and are never deleted by restarts, map changes or `resetdueltrack`. The player sees `Saved strafe route #<database id>`. Map names are stored in lower case, so `MP/FFA3` and `mp/ffa3` share routes; export also matches older mixed-case rows. A route saved with no input rows prints a warning, which usually means the server runs an older game module.

All three tables and their CSV exports include nullable `speed_active` and `speed_level` columns. `speed_active` is the actual `FP_SPEED` active bit (`0` or `1`); `speed_level` is the player's configured Force Speed level (`0`–`3`), retained even while inactive. Route values describe the first hop's takeoff; node values describe the **takeoff of the hop ending at that node**, never its landing. The processed takeoff command is preferred over the end-of-frame snapshot. Input values are sampled after every processed command, including pre-roll, so Speed activation, expiry and level changes during a hop remain visible. Additive migrations leave older rows `NULL` (unknown); export never infers Speed from velocity or backfills it from landing state.

CTF/CTY objective recording identifies the actual gametype and explicit flag
`pickup`, `drop`, `return`, and `capture` events. `exportStrafeTrack` also writes
`strafetrack_objective_sessions.csv`, `strafetrack_objective_journeys.csv`, and
`strafetrack_objectives.csv` (with the normal optional prefix and part splitting).
Session/journey IDs and route `start_ms`/`end_ms` connect movement segments across
ground pauses. Player-confirmed captures and returns mark associated routes
`objective_success = 1`; automatic flag resets are not player success evidence.
Historical rows without this instrumentation remain unknown, not failed runs.
Objective-confirmed demonstrations retain their success labels, but receive no
unconditional navigation bonus: a successful journey contains both outbound
flag acquisition and return segments. Current goal progress, power availability
and movement safety determine which direction is useful now.

The October 28 "Strafetracks 3" snapshot contains 265 human and 2,115 bot routes on
`mp/ctf4`, but its old schemas have no flag events or gametype, so they cannot prove
scoring. Reproduce the map counts with Python's `csv.DictReader` over the release's
`strafetrack_routes.4.csv` and
`Counter((row["mapname"], row["bot"]) for row in rows)`.
To find potential ground restarts, join nodes to routes and compute
`time_ms - LAG(time_ms) OVER (PARTITION BY route_id ORDER BY node_index) - air_ms`.
Filtering human `mp/ctf4` rows to at least 250 ms finds 231 intervals across 122
routes; this measures ground time, not the intent of each pause.

`resetstrafetrack preview` reports a preservation-first cleanup without deleting
recordings. `resetstrafetrack` keeps the newest 128 escape routes per map and targets 768 other human demonstrations,
prioritizing objective success and diversifying speed contexts, start areas and
directions. Sole connectors and distinct force/speed/movement types survive
beyond that soft target; redundant routes require nearby starts and endpoints.
Bot comparison recordings are removed. Maps exceeding 4,096 human candidates
cause cleanup to abort rather than discard unseen routes. Kept demonstrations
retain their raw inputs and ground/takeoff measurements.

For a hard limit on the retained set, use `resetstrafetrack aggressive preview`
then `resetstrafetrack aggressive`. Aggressive mode uses the same ranking and
coverage selection but has a hard maximum of 768 human routes per map: unlike the
default cleanup, it may discard sole connectors, distinct movement types, or
objective-success routes when they exceed that budget. It still removes bot
comparison recordings and aborts if the 4,096-candidate work limit is exceeded.
Preview reports the retained total and the 768-per-map cap without changing data.
The `all` purge remains a separate mode and cannot be combined with `aggressive`.

All reset variants refuse while recordings or pending input saves are active:
stop recording with `bot_strafetrack 0`, let pending saves finish, then run the
command and re-enable recording if desired. Cleanup regenerates `.botroute`
files, preserves hand-authored blocks and `.botroute_stats`, and does not clear
combat learning or CTF objective evidence (except `resetstrafetrack all`, which
removes CTF objective/session/journey rows). Export/back up first; pruning is
not reversible.
Either non-preview cleanup regenerates the strafe-track CSV snapshots,
removes stale split parts and VACUUMs `dueltracks.db`, printing its size
before and after (without the VACUUM the file never shrank); preview variants only report what would change.
The non-preview command performs its transaction, VACUUM, route-file regeneration
and CSV refresh during the command call; the preview avoids those writes. There
is no measured duration or no-stall guarantee, so inspect with `bot_perfwarn`
and run destructive cleanup during maintenance.
`resetstrafetrack all preview` reports a full strafe-data purge;
`resetstrafetrack all` removes all recorded routes, route nodes/inputs and CTF
objective tracking rows, while preserving duel tracking, learned data, route
outcomes and hand-authored route blocks.

With `bot_strafetrack_autoexport 1` (default), a saved route marks the current map's `botroutes/<map>.botroute` dirty; while running, the file is rewritten and reloaded at most once every `bot_strafetrack_exportinterval` seconds (default `60`, minimum 10) when no human route is being recorded and no save is pending. Pending records are flushed at match end, disconnect, map change and shutdown; autoexport also refreshes the route file at match end/map change/shutdown. Route/node inserts are deferred from capture handling and staggered to at most one route per server frame; CTF objective events still persist at the event boundary. Route inputs are saved in batches of 128 per frame. The interval limits refresh frequency, not work duration; no no-stall guarantee is implied. Setting autoexport to `0` leaves saved route data in the database but disables automatic route-file refresh; run `exportStrafeTrack` to regenerate files manually.

For conservative capture settings (not a measured performance guarantee), use
these server console commands:

```
set bot_dueltracking 0
set bot_dueltracking_geometry 0
set bot_learninglog 0
set bot_strafetrack 0
set bot_strafetrack_bots 0
set bot_strafetrack_autoexport 0
set bot_learning 1
set bot_learningstrength 1
set bot_learningbaseline 1
botlearn reload
```

This turns off duel recording, optional geometry, public-chat logging, human/bot
route recording, and automatic route-file refresh. Existing learned data still
loads: `bot_learning 1`, `bot_learningstrength 1`, and `bot_learningbaseline 1`
can remain enabled. This preset does not turn off bot route-result statistics
or CTF objective-event recording; those are separate stores.
`botlearn reload` explicitly refreshes stored combat preferences if learning was
previously disabled; run reloads/exports during a quiet moment rather than
repeatedly during fights.
To checkpoint routes before switching to this preset, run `exportStrafeTrack`
during maintenance after pending captures finish. It regenerates and reloads
route files; route-hint reload also saves accumulated bot outcome statistics.
Recording off does not freeze those in-memory outcomes or disable route use.
There is no separate cvar to freeze only outcome learning; its normal file writes
occur on route reload/shutdown, not on every hop. An unclean process exit can
still lose outcomes accumulated since the last save.

For a fuller capture session, use:

```
set bot_dueltracking 1
set bot_dueltracking_geometry 2
set bot_learninglog 0
set bot_strafetrack 1
set bot_strafetrack_bots 1
set bot_strafetrack_autoexport 1
set bot_strafetrack_exportinterval 60
```

This captures eligible duels, the full
non-command-sample geometry event set, human and bot
strafe-jump demonstrations, and automatic route-file refreshes. `bot_learning`
and its strength/baseline settings govern use of stored sequence preferences,
not whether those demonstrations are recorded. For bot use of stored sequence
preferences, set `bot_learning 1`, `bot_learningstrength 1`, and
`bot_learningbaseline 1`; optionally, `bot_learninglog 1` separately records
accepted public chat, not combat sequences. Combat sequence learning is
not live aim learning: it uses action-token sequences and outcomes, not human
aim or key playback. Separate motor evidence remains a distinct bounded
preference path.

With `bot_strafetrack 0`, neither human nor bot strafe-jump demonstrations are
captured, even if `bot_strafetrack_bots 1`; existing routes remain in the
database. Bot success/failure outcomes for routes they use are kept separately
in `botroutes/<map>.botroute_stats` and are not disabled by those recording
cvars; the stats file is loaded with the map's route hints and saved when route
hints are reloaded or the game shuts down. Resetting recorded routes does not
clear these outcome rows; entries for routes no longer present may remain unused
in the stats file. CTF objective/session/journey events are also tracked
separately from strafe route capture. `resetstrafetrack` preserves both stores;
`resetstrafetrack all` removes the CTF rows but still preserves `.botroute_stats`.

`exportStrafeTrack [prefix]` (server console):
- writes `strafetrack_routes.csv`, `strafetrack_nodes.csv` and `strafetrack_inputs.csv` next to the database (split into `_partN` files at `bot_trackexport_partmb`, like `exportDuelTrack`);
- regenerates `botroutes/<map>.botroute` (lower-case name) for every map with recorded human routes. Up to 768 routes per map are chosen across Speed-context quotas, plus up to the newest 128 escape routes. With `bot_strafetrial 1`, routes the bots have not yet tried on the loaded map rank at 1.25x so new human recordings rotate in for overnight trials. A quarter of each quota is reserved for short connectors (128-768 units), ranked by average speed divided by duration plus 0.25 seconds, weighted by observed bot results. Within that reservation, an eighth of the quota prioritizes one-/two-landing routes whose first hop uses Force Jump, so slower obstacle-clearing starts survive faster flat connectors. Start coverage then fills to half the quota using starts at least 192 units apart; selection preserves distinct endpoints and movement types before filling remaining slots by quality. Short connectors use a tighter 64-unit endpoint-equivalence radius so nearby but useful links are not mistaken for duplicates. Before those passes, when the exported map is loaded, an extra eighth of the quota is reserved for final links: routes whose last landing is within 384 units of a flag stand. They are ranked by (2 for ≤3 hops) × (1.5 for capture journeys) × recency × bot evidence, and duplicates within 64 units are dropped. The later reservations are added on top, so routes near flags no longer push out general coverage. Route quality is also multiplied by recency (0.9 for the oldest recording up to 1.15 for the newest), so improved samples replace older takes. Capture-journey routes write `objective_capture_ms <ms>` (pickup-to-capture time from the japro timer events) and rank by an extra (1 + 0.25 × capture speed), so faster human captures are preferred. Capture-journey routes write `objective_next <route_id>` when the route the human ran next is also exported. `resetstrafetrack` uses the same connector reservation and preserves sole connectors. Other human route value (length x average speed) is weighted by bounded recent bot hop results and measured performance on the loaded map, matched to recording identity and Speed context. Lifetime stalls and whole-route noncompletion do not progressively erase useful prefixes. Objective-success labels are retained without a direction-blind ranking bonus. Routes saved by older builds get their hop style measured once from stored inputs. Only the section between `// BEGIN recorded strafe routes (exportStrafeTrack)` and `// END recorded strafe routes` is replaced, preserving hand-written `strafejump` blocks;
- reloads the routes, so bots start using them immediately.

Recorded route block format:

```
strafejump_route
{
    start_pos   1200.5 -450.0 128.0     // circle-jump position
    entry_kind  0                       // 0 circle jump, 1 ledge roll, 2 vertical wallrun
    route_priority 0                    // 0 normal, 1 high
    min_speed   320                     // speed at the circle jump
    speed_active 1                     // optional: Force Speed active at first takeoff
    speed_level  3                     // optional: configured Speed level at first takeoff (0..3)
    node        1500.0 -460.0 128.0 410 1 640   // landing x y z, speed, strafe side (-1 left, 1 right), air ms
    node_style  60 45 1 210 55          // hop to the node above: side-only %, side-switch % of air time, first key (1 D, -1 A), takeoff yaw deg/s, air yaw deg/s
    node_force  160                     // optional: the human force jumped on that hop, peak height above takeoff
    node_speed  1 3                     // optional: Speed active and level at TAKEOFF of the hop ending above
    node        1820.0 -470.0 132.0 470 -1 610
}
```

The route-level `speed_active` / `speed_level` keywords precede all nodes. `node_speed <active> <level>` follows its `node` and any `node_style` / `node_force` lines. Unknown route fields are omitted individually; `node_speed` is omitted if either value is unknown. Missing fields mean unknown (`-1`) to the loader, not inactive or level zero. `.botroute` stores takeoff snapshots only; command-by-command transitions are in `strafetrack_inputs.csv`.

`node_takeoff <x> <y> <z> <ground_ms>` follows its landing node. A ground
duration of `-1` means unmeasured, not malformed: the route and its replay still
load, without inferring a grounded restart from that unknown interval. Loader
rejections name the first invalid field instead of reporting only missing replay
samples after metadata validation failed. `python3 scripts/strafetrack_report.py
<csv-directory>` reports these legacy takeoffs and short Force-jump starts with
the exact SQL queries; route CSVs alone cannot establish bot failure rates.

### Human replay samples and recorded wallruns

Exported routes also carry the human's decimated inputs. Both sides of every
key, flag, and node transition survive, alongside samples every 20 units,
4 degrees of yaw or 100 ms. There is no final uniform downsampling that removes
ground contacts. Complete replays share a dynamically allocated pool of up to
196,608 samples per map, with at most 4,096 per route, rather than allocating
that maximum for every route. Routes that cannot fit produce diagnostics instead
of a silently truncated replay. Vertical wallruns are included:

```
    replay_samples 2   // complete number of input lines in this block
    input   2 1840 1532.0 -462.0 140.0 96.5 81.0 512 127 -127 0 0   // node, ms, x y z, view yaw, velocity yaw, speed, forward right up, flags
    input   2 1850 1537.0 -462.0 138.0 96.5 81.0 514 127 -127 0 0
    wallrun 3 1710.0 -300.0 180.0 90.0 620 540 1 0                    // node, wall x y z, yaw, air ms before, ms on wall before the second jump, exit (1 jump-off, 2 ledge flip, 0 drop), inferred
```

Flags: 1 grounded, 2 jump held, 4 on a wall (`BOTH_FORCEWALLRUNFLIP_START`), 8 force jump, 16 wall state was recorded, 32 crouch input, 64 rolling. `LocalStrafeRouteInput.wall_run` (and the `wall_run` column of `strafetrack_inputs.csv`) records the wall state; older rows have it `NULL`, so their wallruns are inferred from a forward-held airborne stop after a jump press followed by a climb of at least 40 units. Legacy blocks without `replay_samples` and node-only routes remain readable. Declared replays must contain exactly the promised number of valid inputs; malformed, incomplete or over-budget blocks are rejected as a whole. Older game modules cannot retain replays longer than 256 samples; use the updated module with the regenerated files. Run `exportStrafeTrack` (or let autoexport rewrite the file) to add samples to existing routes.

During ordinary recorded hops, bots replay recorded airborne crouch inputs, but
release them before a detected landing to reduce accidental rolls. This does not
add crouches to routes that did not record them or bypass route hazard checks.

While airborne on a route with samples, a bot matches its position to the human path (monotonically, so looping routes do not snap back) and copies the human's movement keys and the human's view angle **relative to velocity** at that point, plus a correction that steers the bot's velocity onto the human's travel direction (75% of the heading error) and path (up to 15°), capped at ±45°. The resulting wish (view minus the key axes) always stays within 90° of the bot's velocity, so an overturned bot turns back and a bot late into a corner turns harder without braking the hop. Replay matching continues while flying near or past a landing; it does not freeze until touchdown. A per-hop clock advances through stationary samples only as their recorded time becomes due, avoiding a stalled cursor without skipping pauses or later visits to the same location. Matching stays on the current hop, with up to 50 ms of lookahead that stops before key, flag or node transitions. Legacy hops without samples use their landing corridor. Each corner therefore gets the human's own yaw, not a fixed corner rule, and the view is not rate-limited during replay. Grounded repositioning before a new circle jump replays the human's absolute yaw and keys.

Human yaw is copied only where it solves a problem: the recorded travel direction turns by 45° or more within the next 400 ms (an obvious corner), the human wallran there, or the bot has had two or more momentum collisions on the hop and is losing speed. Otherwise the bot's own strafe controller follows the human line (keys and path matching still apply). Grounded repositioning before a circle jump always replays the human's yaw.

When the bot is more than 160 units off the human path, more than 80 units for 300 ms, or below 1.05× normal speed (or under 60% of the human's speed) for 350 ms where the human was above 1.15× normal speed, the route is kept and the hop is steered by the corner controller (with corner anticipation) instead of the human's yaw. Replay resumes once the bot is back within 40 units and has its speed again. Routes without samples use 256 / 192 units for 400 ms. Trusted hops get longer before switching steering. With human trust enabled, a trusted hop never ends on drift alone. Otherwise, drifting more than 256 units (384 without samples) for 500 ms can end replay but never counts as a hop failure or costs trust.

Only observed traversal deaths, repeated corroborated collisions and sustained failed acceleration count against a human hop. Prediction rejections remain diagnostics rather than failure evidence. Lethal traversal deaths during an active circle/rejump, or within five seconds after interrupted input, are attributed to the responsible hop even if takeoff was never confirmed. A terminal landing retains a shorter 1.5-second attribution window so momentum carrying the bot off that landing is not lost as a completed route; a confirmed new takeoff replaces the old attribution. Useful earlier hops retain their own pass history. Ledge or wall recovery and rolls on the ground pause a recorded route for up to 1.5 s instead of ending it; the route's node and approach timers are extended by the pause. Genuine engine-state conflicts still end a mid-jump route; opponent proximity does not.

**Route end markers.** Only an observed traversal death (falling, trigger_hurt,
lava or slime) permanently shortens a route to the preceding landing.
Nonlethal failures reduce preference but only pause a hop after at least three
recent failures and at least 1.5 failures per recent pass. Passes count 1.5×
in reliability. Markers use only the recording's matching Speed context; normal and
Speed results cannot shorten one another. Connections and goal scoring use the
usable prefix, and reaching it counts as a completion. Stale nonlethal markers
are cleared automatically, restoring the original suffix and rebuilding links.
Results with no evidence are not written; up to 3,072 stat slots retain results
for recordings outside the current export.

**Similar-route rejection.** Starts within 160 units and ends within 256 units
are compared within the available range. A death, or repeated recent failures
at least 1.5× as numerous as passes, permits preferring a demonstrably better available
alternative. One failed last attempt no longer discredits a mostly successful
route. Level 2 debug prints the skip as `[SFJ reject]`.

Normal hops lose trust after five recent failures; Force Speed hops after two.
In both cases, failures must be at least 1.5× as numerous as passes. Speed
retry delays remain doubled (capped at five minutes), and reliability penalties
are squared. Successful retries restore nonlethal trust/preference; recorded
deaths retain strict prediction checks. Speed and normal evidence stay separate.

A recorded vertical wallrun is replayed when an airborne bot (in `BOTH_JUMP1`/`BOTH_INAIR1`, Levitation 3 usable under `bot_forcepowers`/`g_forcePowerDisable`, no `SFL_NO_WALL_RUNS` saber) is within 48 units (40 vertically) of where the human hit the wall and a wall is directly ahead along the human's yaw. The bot faces the wall, presses and releases jump, then presses it again near the end of the wallrun animation (never sooner than the engine's 400 ms); after leaving the wall it turns outward. The jump-off is skipped if the landing behind is an instant-death hazard. Recorded ledge-flip exits still ride the wall. Wallrun time is excluded from collision, momentum and off-course checks. Legacy wallrun inference follows the climb without a fixed 1,200 ms cutoff.

Route entries can be selected up to 256 units above or below the bot, and route-to-route connectors are not limited to a 64-unit height difference. Both still require a validated walkable, hazard-checked connection; height alone does not connect stacked floors.

### Combat hazard avoidance

In combat (enemy within 1024 units) a grounded bot checks its movement and velocity direction for kill triggers, lava/slime/nodrop and lethal or bottomless drops at 48, 96 and 144 units. If a pit is in the way it keeps aiming at its target and sidesteps (±90°), backsteps diagonally (±135°) or backs off (180°), preferring the detour closest to the intended direction and holding it for 300 ms; with no safe detour it stops instead of walking in. Against a visible enemy within 512 units that knows Push or Pull (full-force mode only), it checks whether a push (away from the enemy, 64–192 units) or a pull (toward it) would end in a chasm and, if so, repositions to a spot where neither would.

Bots copy each hop: the first key side (when the route is within 20° of the velocity), side-only vs full beat, the mid-air switch point and the yaw speeds. On a `node_force` hop a bot with levitation (and `bot_forcepowers` on, levitation not in `g_forcePowerDisable`) keeps holding jump from takeoff until it is as high as the human was. Older game modules skip the `node_style` / `node_force` lines.

Travel goals: legacy CTF navigation and strafe-route goals share the defender recovery/escort priorities above. There is no 512-unit base exclusion or 320-unit arrival cutoff: a route that makes worthwhile progress toward the goal remains eligible even on the final capture approach. Explicit goals survive route completion, so chaining remains goal-directed rather than reverting to free-run selection near the flag. A goal change keeps the recently-run route memory, preventing an immediate run back along the same route.

Elevators: a bot standing on a rising mover (`ET_MOVER`, including one moving from its low to its high position) holds still and skips ledge escape until the lift reaches the top (at most 20 s), pausing (not ending) an active recorded route; brief ground flicker on the platform (up to 400 ms) does not end the ride. On a lift resting at its low end with the goal above, it waits up to 4.5 s for the lift to start. A close visible enemy cancels the wait only while the lift is not rising.

Selected recorded routes own movement through approaches, circle preparation,
flight, landing release and rejumps. `bot_route_combathold 1` (default) suppresses
incidental combat, except deliberate chase/escape and grounded handoffs in every
mode to visible opponents within `bot_targetdistance`, capped at 2048 units
(512 when unlimited). Nearby flag threats override carrier travel; carriers
waiting for a teammate to return their flag do not initiate routes. With `0`,
bots may face and react to enemies while preserving planned world-space input.
Outside routes the existing carrier/flag-attacker damage rules still apply.
Soft attack/weapon/defense conflicts cannot interrupt a selected route; genuine
engine-state conflicts and required interactions still apply.

Player-body contact, external damage, grip, push/pull or knockback latches
interference for the affected route/hop, including delayed fall attribution.
Those attempts earn neither success nor failure, speed ratings or chain outcomes.
Clean earlier hops keep already-earned evidence.

FFA hunting: in FFA-style modes (not CTF/CTY/siege/duel) a bot with no other goal targets the nearest opponent's live position, refreshed every `bot_hunt_interval` ms (default `3000`, `0` disables), for both recorded-route goals and legacy waypoint destinations.

Route runners scan for visible opponents before the route combat hold, including
CTF bots. They finish an airborne hop before yielding within the bounded target
distance above. Flag guards prioritize nearby visible flag threats during scans.
Intentional retreat and an aligned chase of a fast, separating opponent remain
eligible for recorded or improvised strafe travel.

Combat strafe initiation timing uses bounded human jump-outcome priors plus
live contextual `hop` preferences: at most 30% earlier/later, after all normal
combat, movement and hazard gates. `bot_learningbaseline` scales the human
prior independently of live learning. This does not delay established routes.
Reproduce the prior table from the complete Dueltracks `dueltrack_learned.csv`:

```sh
python3 scripts/analysis/analyze_strafe_decisions.py --learned dueltrack_learned.csv
```

The query filters human rows to `(ctx_key & 0x60000000) == 0x60000000`, groups
`response == "jump"` by mode/stimulus and subtracts each mode's human baseline
win rate. For example, full-force jump-after-jump has 506 samples and +2,313 net
damage; saber-only jump-after-swing has 156 samples and -741 net damage.
These action tokens do **not** identify actual strafe jumps or intent. The
script's optional paired `--events ... --geometry ...` analysis additionally
requires sustained diagonal airborne input and reports radial motion, but the
available paired sample is too sparse to infer optimal chase/escape thresholds.
Direction/escaping checks remain explicit, not claims inferred from jump tokens.

Recommended test cfg (fewest interferences, most route attempts): `bot_strafejumps 1`, `bot_onlystrafes 1`, `bot_strafejumpfrequency 100`, `bot_strafe_loosen 1`, `bot_strafe_tolerance 128`, `bot_strafe_wallmargin 24`, `bot_strafejumpwaypoints 192`, `bot_strafe_nodetimeout 6000`, `bot_minstrafe 0` (navigation only) or `448` (combat), `bot_strafes_backwards 0` or `1` (backward retreat), `bot_strafetrack 1`, `bot_strafetrack_autoexport 1`, `bot_strafejumps_debug 1`, bots at skill 10 first.

A grounded bot searches for human circle-jump starts within 3,072 horizontal units
and 64 vertical units, independently of its legacy waypoint heading or the
distance to the current waypoint. The approach must pass swept clearance,
footing and hazard checks; a recording is not permission to walk across a gap.
The bot walks at full speed to the recorded start and begins its jump only once it
is lined up there: grounded, within 24 units of the start height, within 16
units of the start-to-first-landing line and at most 16 units past the start,
and moving within 25 degrees of that heading (human takeoffs were 2-12 units
from the start, about 70% within 19 degrees). A running bot may begin up to
48 units early by the distance it covers before leaving the ground. When the
bot is not already behind the start, it first walks to a clear run-up point
96 (or 48) units behind it; without a clear run-up it walks straight to the
start and only position is checked. Being near the start is never enough on
its own. A blocked approach, two seconds without 16 units of progress, or an
approach over twenty seconds falls back to ordinary navigation and looks for
another start right away. A chain into another route at 250 u/s or more keeps
its momentum and uses the earlier 48-unit entry. Each recorded ground restart
gets its own approach timer, even after twenty seconds of successful route travel.
Residual weapon cooldown without a visible enemy or queued attack does not
interrupt navigation; exclusive special movement retains its gates.
Nearby mid-route pickups remain available as described below.

Recorded routes take precedence over single-jump hints and waypoint corridors.
During approach and chaining, incidental waypoint jump/duck flags and navigation
input cannot redirect the bot; nearby required mover interactions, deliberate
use and hard engine-forced states still take priority. While on a route,
each landing node is the movement goal and the strafe frequency wait is skipped.
Takeoffs retain landing and hazard checks unless recorded-hop trust makes
prediction advisory. Finishing without a
continuation, a sustained stall, a node timeout, or an overriding interaction
returns control to ordinary navigation. A route approach step vetoed by a real hazard holds position facing the start instead of handing frames to legacy waypoint navigation; the approach watchdog ends a real stall.

With `bot_strafe_loosen 1` (default) recorded routes allow for frame-rate differences between the human and the bot:
- a landing counts as reached within 30% of the hop length (at least 80 and at least `bot_strafe_tolerance`, at most 256 units), or once the bot passes the landing's perpendicular plane within that width;
- grounded height tolerance is 96 units instead of 64;
- a bot that lands short or wide but is already closer to one of the next two landings continues from there instead of dropping the route;
- pickup radius is 192 units instead of 96, and a bot may join a route at any landing (not only at the circle-jump start) if the next landing is ahead of it;
- each landing's timeout is at least twice the human's recorded air time plus 1.5 s (capped at 15 s), so long hops are not abandoned by `bot_strafe_nodetimeout`.

The terminal endpoint keeps its existing bounded tolerance; relaxing intermediate
node matching does not remove terminal checks. Nodes are confirmed on the ground,
not merely by flying past their horizontal coordinates.

Route choice and chaining:
- Retreat route scores prioritize increased distance from the opponent, minus
  traversal cost, not route length alone. Acquired routes must initially lead
  away and finish at least 128 units farther from the opponent. Cached choices
  and planned successors recheck endpoint separation against the opponent's
  current position; chained escape searches use the away-from-opponent heading.
- Safe forward starts take priority over higher-rated starts behind the bot.
  Walking forward to a useful start is checked before accepting a backward
  acquisition. Direction is measured toward the current strategic goal, or
  current momentum when there is no strategic goal. Existing forward walks
  remain committed; backward walks are reconsidered periodically. A short-lived,
  per-bot recent-route penalty discourages ping-pong without permanently banning
  routes or preventing necessary retreat/goal-change reversals.
- Connections retain their exact destination entry node, not only their distance.
  Planning can traverse multiple routes that are not directly reachable from the
  bot's current position; every connected suffix must actually be available.
  A route with an unavailable later hop can still be acquired for its usable
  prefix. Its score uses that prefix's endpoint and evidence, never the unreachable
  original endpoint. At the boundary, the bot replans from its actual position;
  connections from the original endpoint are not borrowed for a partial route.
  Successors are reconsidered against the current goal and forward walking
  alternatives when the first route finishes. Endpoint progress must outweigh
  traversal cost; a short local detour may still lead to a better connected endpoint.
- `node_takeoff <x> <y> <z> <ground_ms>` records the takeoff for the hop ending at
  the preceding `node`. A ground interval of at least 250 ms, or repositioning
  more than 48 units from the previous landing, starts a fresh circle jump. A bot
  that is within 48 units of that takeoff, already past it along the hop, or still
  moving at 250 u/s or more re-jumps where it is; otherwise it walks forward to the
  takeoff at full speed (no run-up point behind it, no arrival slowdown). It is not treated as an uninterrupted hop chain or
  an instruction to wait an exact number of milliseconds. Legacy input rows
  are used to recover takeoffs where possible; missing measurements stay unknown.
  Bot takeoff and landing transitions are also observed after each processed
  movement command, not only at AI think intervals. Emitting jump input alone
  is not credited as takeoff, and passing a landing in flight is not success.
  Confirmed passes clear hop-local collision and replay drift timers.
- A measured speed loss of at least 200 u/s to at most 45% of the preceding
  speed, from at least 300 u/s within 150 ms, is a collision failure only when
  a world-wall hull sweep corroborates it during a launched hop. Forced movement,
  ordinary ground pauses and uncorroborated speed loss are not collision evidence.
  The failure belongs to the hop's takeoff, even if a landing marker changes.
  Collision hops cool down; retries try bounded, floor-checked takeoff
  repositioning rather than repeating the exact failed spot.
- Before rejecting an untrusted recorded gap/corner hop (or with strict prediction enabled), the controller can test yaw
  corrections of +/-8 and +/-16 degrees and resource-legal Force Jump holds.
  Only independently safe predicted alternatives are emitted; failed alternatives
  do not discredit the original human input. Successful yaw/hold choices are
  retained with route outcomes. Kill triggers, liquids, nodrop, unsafe drops,
  damaging landings and mover restrictions still apply to these trials. Trusted
  hops with `bot_strafe_trusthuman 1` keep their recorded/learned input instead of
  changing yaw, side or Force Jump hold merely to satisfy prediction.
- If all corridors fail while grounded and slow, a bounded, swept and
  floor-checked turn/reposition can move the bot off an edge or corner before
  replanning. This recovery walks on supported ground; it never grants permission
  to walk across a gap just because a jump route exists.
- At takeoff, the controller probes the engine's lateral wallrun trace; if the selected diagonal side would trigger a sideways wallrun, it tries the opposite strafe with a freshly validated arc.
- A bounded, directed route network joins recorded endpoints to circle starts
  or intermediate landings
  through swept, floor-checked connectors up to 1,024 units long. Connectivity
  is refreshed one route per frame and shared between bots, with travel-direction
  diversity and alternative destination entries after failed connector checks.
  Verified outgoing links accumulate across refreshes instead of repeatedly
  replacing the same small set. A changed learned endpoint invalidates its old
  links immediately; new links start from the saved safe landing coordinate.
  Planning considers safe acquisition cost, recorded speed, and bounded hop
  evidence. Reliability is averaged across the selected range, not multiplied
  across every hop in a long recording. A longer, faster or more reliable route may be chosen over
  a nearer one: its credit is up to 384 units of extra walking, scaled by its
  completion rate, hop reliability, length (full at 2,048 units) and average
  recorded speed (full at 600 u/s). Actual approaches are checked again
  against the live map.
- Every inter-route transfer adds a bounded setup/momentum cost (96-288
  walking-equivalent units, depending on gap and entry speed). A continuous
  highway therefore wins close choices over a chain of tiny recordings.
  Beyond trials, a fast first recording of at least four usable hops earns a
  bounded bonus based on how far that recording moves the bot toward the goal
  (or forward with no goal), scaled by speed and reliability. Later handoffs
  do not inflate that bonus.
  Short feeders, goal links and safe recovery connections remain available;
  direct highways receive the same exploration credit as feeder plans.
- One-/two-hop connectors that reduce distance to the current objective receive
  an additive bonus of up to 128 units (192 for a Force-jump start), reduced by
  approach cost and poor hop reliability. The bonus cannot authorize an unavailable
  hop or turn a route with no net goal progress into a valid selection. A nearby
  flag within 256 units, at compatible height and directly reachable by a swept,
  floor-checked walk, is finished on foot rather than starting another detour.
- Short connectors are identified by hop count, not a 768-unit path-length cap.
  Export ranking favors 1-2 hop routes near either flag and those feeding a
  speed-compatible highway (at least four hops, 3,000 units of displacement,
  450 ups average and 600 ups peak). Runtime feeder bonuses require an available
  connected chain and forward improvement toward the highway start; they grow
  near flags and shrink with poor reliability or walking gap. Export reserves
  space for different exits sharing a start area before filling quality slots.
- With `bot_strafetrial 1`, non-carriers explore underused destination families:
  starts within 192 units and endpoints within 384 units share resolved usage.
  The novelty bonus is bounded at 35% (20% with `bot_strafetrial 0`); failing
  routes do not receive it. In busy start clusters (6+ resolved runs), a route
  with fewer than 3 runs gets an extra +256×novelty so nearby alternatives get a
  try. Each bot also remembers 16 recent routes for 60 seconds; re-running one
  while a nearby alternative exists scores 0.8x. Carriers keep
  reliability-first selection without novelty or repeat penalties.
- Strategic destinations are distinct from the next landing: CTF flag/base or
  carrier goals, visible targets or last-seen enemy positions, and other explicit
  objectives guide route-network selection. Last-seen enemies are pursued only
  within `bot_target_timeout` and `bot_targetdistance`; a flag carrier's return
  route cannot be displaced by an incidental pickup. When no such goal exists, the bot
  retains a distant reachable route endpoint broadly in its current direction.
  Connected routes may take a local detour to make overall progress. If no circle
  can be approached directly, idle bots can use a reachable waypoint trail to
  acquire a circle start; legacy navigation is a connector/fallback, not a nearer
  waypoint veto. Recovery, camping and required interactions retain
  their ownership gates.
- Pursuit requires a visible escaping opponent moving at least 400 u/s and
  separating along the line of sight by at least 100 u/s, beyond the normal
  strafe start distance. Selected routes must point toward the opponent.
  Defensive aggression and existing retreat decisions favor routes
  that gain enemy separation; carrying a flag keeps the objective destination.
  Backward-facing escape and saber-only restrictions still apply.
- Pursuit distance follows the disposition. With the advantage (the bot's HP+AP
  is at least the enemy's, it may press its advantage, or the enemy is knocked
  down or has thrown its saber), positive aggression shortens the start distance
  to `bot_minstrafe × (1 − aggression/2)` (never below 160 u) and an opponent
  running at 250 u/s already counts as escaping. Negative aggression lengthens
  it up to 1.5×. `bot_healthbias` and `bot_forcebias` feed aggression, so a bot
  with health bias and aggression bias chases while it is ahead.
- Urgent route starts skip the improvised-strafe frequency interval: escapes
  from flipkick recoil, a disposition retreat, and latched
  pursuit with the advantage. Hazard, landing and facing checks still apply.
- Flipkick escape is triggered by airborne recoil, not getting up: within
  400 ms of a received flipkick, the bot must be airborne and moving away
  from its attacker at 80 u/s or more. This arms escape intent during flight,
  retained through the first 300 ms after landing within the existing 1.6 s
  post-kick window. On landing the controller acquires a safe recorded escape
  route or its connector, with safe improvised strafe jumps as a fallback.
  With `bot_strafes_backwards 1`, recoil escapes can face the enemy and jump
  backwards in saber-only duels too. A knockdown/getup cancels this trigger
  for that kick; unrelated jumps, landings and getups do not trigger it.
  A disposition retreat (`bot_aggressionbias` below −0.15) may independently
  use strafe routes in saber-only duels.
- Bot outcomes are kept in `botroutes/<map>.botroute_stats`, matched by recording
  ID, creation time, start and last landing, and execution speed context so
  re-exports retain history without contaminating different recordings.
  The versioned format begins with `botroute_stats 13`; each route stores start x/y/z, last landing x/y/z,
  attempts, completions, stalls, interruptions, measured distance, duration in
  milliseconds, speed integral and reference-speed integral, speed context,
  traversal deaths, unsafe-arc rejections, and 32 groups of hop failures, passes,
  successful force-jump hold height, and successful yaw correction, followed by
  recording ID and creation time, then 32 groups of hop deaths, recent failures,
  and recent passes, then (version 8) the learned backtrack-loop count,
  (version 9) collision count and last outcome, and (version 10) an exclusive
  usable-hop marker plus its saved terminal x/y/z. Marker 0 means untrimmed;
  marker n+1 retains n hops. The original recording endpoints remain identity
  fields, separate from this learned terminal. Version 11 appends bot captures
  credited to the route (every route in the capturing journey) and their summed
  capture time in milliseconds.
  Version 12 keeps the same fields and migrates older positive-evidence recent
  counters; only death evidence now retains a permanent terminal marker.
  Version 13 clears old hop deaths, recent failures, end markers, and
  whole-route failure/loop penalties once so the original recordings can be
  retried. It keeps passes, successful run counts and movement calibration,
  and lifetime hop failure counts for diagnosis.
  Context 0 is normal movement; 1-3 are active Force Speed levels; -1 preserves
  unknown legacy history. Legacy eight-field and versions 2-10
  remain readable. Version 3 files are migrated once: hop failures, stalls
  and unsafe-arc counts (inflated by the earlier arc-prediction rejections) are
  cleared, while passes and completions are kept. New deaths are localized to
  the launched hop. Lifetime hop counters
  remain available for diagnosis, while bounded recent evidence drives preferences.
  Joining mid-route or chaining in counts as an attempt.
  Interrupted attempts are excluded from the completion-rate denominator.
  Approach walking is excluded from the measured distance, duration and speed
  integrals; measurement begins at the circle start.
  Measured travel speed and retention relative to recorded speed influence
  selection; unmeasured history stays neutral. An unsuccessful route retains its
  five-second per-bot retry delay. Human route hops are trusted: when the bot's
  own arc prediction finds wall or ledge contact, an off-corridor landing or a
  slide, but no hazard (trigger_hurt, lava, slime, nodrop, open drop, damaging
  landing or mover), the bot still takes the hop the human took. Grounded
  frames on a trusted hop are not released merely for ledge lips.
  With `bot_strafe_trusthuman 1` (default) recorded evidence, not the bot's
  scan, decides trusted hops: the prediction is skipped before takeoff and
  during flight. A trusted hop survives two momentum
  collisions (the bot copies the human's yaw after the second if it is losing speed) and ends on the
  third after landing, retaining airborne steering. Drift alone does not end
  a trusted hop. A hop loses that trust after a death on it (falling, `trigger_hurt`,
  lava, slime), or after five or more real failures (two with Force Speed)
  at least 1.5× as numerous as recent passes; untrusted hops and improvised jumps
  keep every hazard check. Drifting off the human line or a wall-only arc
  prediction is not a failure. Nonlethal cooldowns start at 15 seconds (30 with
  Force Speed) once the hop reaches both three recent failures and the 1.5×
  threshold, and double per excess failure up to five minutes. These temporary
  timers are not restored on map load. Recent evidence
  persists across maps/restarts but recovers as successful passes accumulate;
  lifetime stall and repeated whole-route noncompletion penalties are not stacked.
  Acquisition failures and interruptions do not count as launched-hop failures.
  Only an actual hop death permanently shortens the usable route to the preceding
  recorded landing. Nonlethal failures cannot erase a successful suffix.
  Death markers survive reload and the network reconnects from that endpoint.
  Reaching this learned endpoint
  is a completion of the usable prefix, not another failed hop. Temporary
  cooldown handoffs remain interruptions. After a new traversal death, routes
  without evidence of a clean full-length finish keep only 20% of their
  selection score; routes with such evidence keep 50%. The death also makes
  chaining into that recording more expensive.
  Similar-route comparisons
  use the available entry/end and evidence within that range, in the intended
  post-toggle Speed context. Takeoff waits for the engine to confirm the recorded
  Speed state; Speed is not toggled mid-flight. Falling, lava, slime
  and kill-trigger deaths are attributed to the launched hop, including a
  three-second window after airborne input release. Unrelated combat deaths are
  interruptions, not terrain failures. Results are saved every 30 seconds when
  dirty, on reload, and at map end/shutdown.
- Force Speed for navigation comes only from human routes recorded with it.
  Plain waypoint travel no longer switches Speed on. A bot taking a hop
  recorded with active Speed (at a level no higher than its own) taps Force
  Speed itself once it is within 256 units of the circle start, when
  `bot_forcepowers` is on, Speed is not disabled, and it has the force power.
  Unknown (legacy) recordings never authorize Speed. On a route recorded
  without Speed, out of sight of enemies, a bot taps Speed off once (after the engine's 1.5 s
  deactivation delay) unless an active Speed route needs it. Combat Speed use is
  unchanged. Speed and normal routes are kept completely apart: while Speed is
  on (and cannot be dropped) a bot only takes routes recorded with Speed at a
  level it has; with Speed off it only takes normal or legacy-unknown routes, or
  Speed routes it can switch Speed on for before the start. A route in progress
  ends if Speed comes on during a normal route or runs out during a Speed route.
  Human recordings are split the same way: switching Speed on or off while
  recording saves the route so far and starts a new one in the new mode. The 128-route export budget is shared between normal,
  active Speed levels, and unknown legacy recordings, with spatial coverage
  selected within each group so fast recordings cannot crowd out normal starts.
  Speed changes invalidate the arc cache and split measured
  execution history into the appropriate speed context.
- Trusted recorded force-jump hops replay the original jump release when
  timing is available; older recordings fall back to height-based holds.
  Force-jump hops that still require prediction use a held-jump trajectory forecast, with up to four
  seconds of prediction and force-drain accounting. If the recorded hold predicts
  a short/unsafe landing, bounded longer holds are tested before launch and while
  still rising with jump held. Only a hold predicting a safe landing is emitted;
  it cannot restart levitation after jump release. Failed hops bias later probes
  toward up to 128 extra units of hold height, capped by the bot's levitation
  level; successful hold heights are remembered per hop and speed context.
  Additional height never bypasses ceiling, flight-hazard, terminal or
  landing checks.

### Waypoint navigation

- Bots remember their last 8 reached waypoints and avoid re-picking them when they re-path, unless no other waypoint is visible. This stops walking back to points already passed.
- When a drop or ledge is detected ahead, the bot switches to the next waypoint in its travel direction if that one is visible and safe, instead of dropping its waypoint and re-pathing to the nearest (often earlier) point.
- Walkable stairs and ramps use swept engine-step probes rather than unnecessary legacy jumps or repaths. Grounded strafe corridors may follow those validated steps when a straight hull sweep clips a riser; headroom, static walkable support, endpoint connection, hazards and the final jump arc are still checked.
- Confirmed navigation and strafe landings compare predicted engine fall damage against current health. Prediction includes momentum, gravity, crouch, landing water, Force-jump reduction and server damage rules, but assumes neither a successful roll nor temporary protection. Missing floors and lethal falls remain forbidden.
- A navigation jump over an obstacle clears any crouch, and no obstacle crouch starts while a navigation jump is active, so bots no longer crouch-jump at obstacles.
- Out of combat, a bot whose distance to its waypoint destination has not improved by 32 units for 3 s re-paths to an unvisited waypoint without reversing its path direction.

Live-map validation checklist:
- Test long, level waypoint corridors at low and high accumulated speed and with variable server frame times.
- Confirm jump is released during flight and for one command after landing; verify no force jump or flipkick occurs.
- Place doors, movers, players, low ceilings, walls, lethal ledges, lava/slime, death triggers, and voids along or below the predicted arc and confirm immediate abort. Confirmed nonlethal landings may continue; repeat at low health to check rejection.
- Exercise navigation, retreat, and increasing-separation pursuit; confirm direct close combat and an enemy off the routed corridor never start a jump.
- Toggle `bot_strafejumps` off during each phase and confirm ordinary movement/jumps resume without yaw or input ownership.
- Compare `bot_strafejumpfrequency` at 0, 50, 100 and 200, checking initiation waits and uninterrupted safe chains; repeat with `bot_onlystrafes 1`.
- Keep `bot_hopfrequency 0` and confirm ambient hops stay disabled. With `bot_strafejumps_debug 3`, inspect client-visible rejections while comparing `bot_waypointskip` at 0, 2 and 4 on linear and branched trails, including flagged waypoints, gaps and required destinations.
- On densely spaced trails, compare `bot_strafejumpwaypoints` at 16, 128 and 256. Verify corridor initiation and forward waypoint progression during flight without backtracking, and confirm flagged interactions, destinations and unsafe terrain remain barriers rather than being blindly skipped.

Human strafe-jump demonstrations are captured with `bot_strafetrack` and exported with `exportStrafeTrack` (see above); dueltrack CSVs do not include strafe routes.

### Saber technique adjustments from duel data

Figures come from the exported dueltrack and learned CSVs (DuckDB over `dueltrack_events*.csv`, partitioned by `parent_id`). Bots won 7% of saber-only duels against humans (11/156) and 30% of full-force duels (109/367).

- **Pursuit jump.** When the opponent moves away at more than 100 u/s at 96–260 units, the technique controller may jump forward once (20% per flight in saber-only, 8% in full force, adjusted by the learned `idle>jump>swing` bonus within ±`BOTLEARN_BONUS_CAP`/3, then a 2.2–4.2 s cooldown) and swing on landing within 0.9 s. Humans followed 21.4% of jumps with a swing within 0.9 s; bots 0.6%. The landing swing still needs a legal attack, and airborne swing starts stay gated.
- **Longer bursts.** A burst only ends early on a soft exposure (health behind, no landed hit) after 2 swings, plus one for skill 6+ and one when the learned `swing>swing` preference is positive (max 4). Hard exposure (enemy attacking, recently hurt, blocked) still ends it after 2.
- **Swing timing vs the enemy swing (saber-only study).** Bot hit/hurt % by start delay after the enemy swing start: 48–72u 35/50 at 0–300ms vs 23.5/7 at 400–700ms; under 48u 54.5/65.9 vs 43.8/8.3. Beyond 48 units a fresh swing now waits until 350ms after the enemy swing started, so it lands as the enemy recovers.
- **Recovery footing.** With the opponent swinging, retreating straight back was hit within 900ms 23.7% of the time (n=393), back-diagonal 10.5%, sideways 4%. Healthy escapes now use the diagonal (or circle jump, 35% + a third of the learned hop bonus) whenever a side step is safe; straight back-pedal is kept only without one. With the opponent idle, recovery re-enters on the forward diagonal (humans hit 34%, hurt 6.5%).
- **Horizontal yaw profile.** Below skill 7, single-saber L2R/R2L swings retain the human-derived, lag-corrected yaw curve. Skill 7+ uses the wider grounded sweep described above. A confirmed hit with a recently observed sweep direction can replace the curve with the bounded poke reversal; these trajectories need live-match validation.
- **Blue/yellow T2B guard.** Every blue/yellow attack press without a strafe key gets the planned side at the final input (the engine also picks T2B for S-only presses and presses with no movement), so these stances never perform T2B; backstabs are kept.
- **Low-health escapes (full force only).** At 40 HP+armor or less, retreats choose (held 0.7–1.3 s) between a back-and-side diagonal (45), an eager escape jump (30, ± half the learned `swing>hop` bonus) and a plain back-pedal (25). Bots back-pedalled 81% of the time at low HP (humans 23%).
- **Fewer reflexive jumps in full force.** The escape jump is skipped while recently hurt in full-force play unless the jump escape was chosen. Bots jumped after 63% of hits (humans 29%).
- **Stall breaker.** Grounded, slower than 40 u/s within 150 units for 600 ms and not swinging or locked: the bot swings if in reach (half the time) or takes a 450 ms traced side step.
- **Hallways and corners.** Saber footwork traces no longer reject a direction because of a wall or prop in the way; only the floor up to the contact is checked (hazards, lava, slime, drops). Solid non-player brush entities count as floor. Bots took 17.4% of hits standing still against 8.1% for humans.

Saber-only adjustments from the newest sessions (`dueltrack_* (2).csv`: 32 saber-only duels, bots won 2; 18 full-force duels, bots won 9). Swings are the horizontal L2R/R2L moves; a chain link is an `attack_chain` row within 400 ms of the previous `swing_end`; range comes from the geometry row with the same `parent_id`/`event_index`:
- **Low health does not change saber-only play.** Saber-only bots cannot heal. Below 40 HP their damage per second fell from 3.79 to 0.13 and they won 0 of 20 such duels. In saber-only play the health-based retreats, the low-HP escape styles, the critical-health safety exit and the 70 HP fan-chain cutoff no longer apply. The bot only exits when a live enemy chain is running, and fan bias is scaled by the HP difference no lower than 0.75x (was 0.35x).
- **Responding to an incoming swing within 120 units (saber-only).** From 90–120 units the bot backs off aside and back (hit 2% when retreating vs 24% holding). From 60–90 units it steps in (60%) or holds and blocks (step-in hit 4%, retreat 24%). Under 60 units it steps in (70%) or holds (retreat hit 51%). Counter-swinging into a live swing was hit 38.5% of the time, so saber-only bots punish only within 300 ms after the enemy swing ends, within 110 units. While the enemy is linking swings (two or more within 400 ms) and the bot is 120–170 units away, it sidesteps instead of charging in.
- **Countering continuous sweeps (saber-only).** Against a chain of two or more linked enemy swings within 120 units, the bot counter-swings 0–150 ms after the next swing starts instead of retreating again (human counters in that window hit 81.2%, n=5649, vs 61% at 150–300 ms and about 55% later). From three linked swings it steps in rather than backing off.
- **Jump attacks (never DFA).** At 64–200 units, when the enemy is not swinging or knocked down, the bot occasionally (15% per 600 ms roll, 3–6 s cooldown) starts a grounded strafe swing and then circle-jumps during it. Strong stance sometimes starts a grounded vertical swing instead; blue/yellow retain their no-vertical rule. In a duel, an opponent taking off and moving away above 100 u/s at 64–260 units triggers a pursuit jump-swing once per enemy flight, without waiting for the normal roll or cooldown. The bot must be grounded and saber-ready, and defense, route ownership and jump-footwork safety still take priority. Forward jumps turn through the diagonal and forward into the opposite diagonal while retaining target-directed movement; retreating jumps use a backward diagonal. Attack is released before jumping to avoid DFA.
- **Yellow and staff sweep chains (both modes).** Humans linked 70% of horizontal swings (bots 7.5%). Yellow chains ran 2–4 swings, staff chains 3–6, alternating L2R/R2L about 300 ms apart. A chained yellow sweep landed at least once in 46% of chains (isolated 25%); staff 37% (isolated 14%). Fan bias is now 1.4x in yellow (`SS_MEDIUM`) and staff, and a chain plans 2–4 (yellow) or 3–6 (staff) swings. It links without the random link roll until it reaches that length, unless the enemy is beyond 120 units.

## Retreat Wall Escapes

When a retreating bot (hard/soft retreat, or backing off from a fast incoming enemy) is about to back into a wall, a probe along its actual movement direction spots the wall shortly before contact. The bot then commits (~0.9 s) to one of: a vertical wallrun, flipkick then drain, drain then flipkick, a roll around the opponent, or a hop around/over the opponent. Each option is only offered when it is possible right now (flipkick enabled and in range, drain known and allowed, open space beside or above the enemy, levitation for the wallrun). The choice is uniformly random at first and then weighted by bot learning (`wallrun`, `roll`, `hop` learning tokens plus the existing kick/drain sequences); during tracked duels each choice is recorded as a decision so its outcome feeds the learned weights.

## Gripkick Tuning

| Cvar | Default | Description |
|------|---------|-------------|
| `bot_gripkickdwell` | `100` | Percent scaling of grip phase durations: the aim-down/hold phases (holding the target gripped with forward-only movement before the flipkick approach, and the dwell after a failed kick attempt) run at 1.5x this scaling, while the upward jerk phases run at 1x. 100 = default timings. Higher = longer dwell per phase, lower = faster cycling. Each upward jerk also rolls its own random pitch between 45 and 80 degrees so the swing height of the gripped target varies jerk to jerk. |
| `bot_bully` | `0` | 1 = bully mode: while gripping a knocked-down target that is falling fast enough to splat, release grip early to let them splat; and when the bot's back is to lava or a lethal fall, release grip after the first jerk phase begins so the jerk hurls the target off the edge. Lethal-hazard push/pull can also take priority over nonemergency queued attacks. 0 (default) = keep holding grip rather than releasing for the splat/hazard; legal hazard push/pull remains available when no higher-priority action is queued. |

## Duel & FFA Exploration (`g_newBotAITarget` -3 / -4 / -5)

| Cvar | Default | Description |
|------|---------|-------------|
| `bot_duelcountmax` | `3` | Completed duels before a -3/-4/-5 bot returns to FFA to find a new opponent: outgoing duel requests are suppressed while the bot explores. |
| `bot_ffaexploretime` | `180000` | How long (ms) a -4/-5 bot keeps exploring for a new non-dueling opponent once the post-duel FFA window begins (default 3 minutes), before it may duel again. |
| `bot_perfwarn` | `0` | Performance diagnostics: when `> 0`, logs any game frame, bot AI frame, or duel-save/learning-cache step that takes at least this many milliseconds. Use it to inspect measured durations on the running server; it does not itself establish a performance guarantee. |

Notes:
- `-4` and `-5` bots fight normally once a duel actually starts (`duelInProgress`); outside an accepted duel they remain passive, including during route travel and explore windows. Route recovery drain and stale attack/force inputs cannot bypass this policy. Self-defense buffs, heal, speed and navigation jumps remain available; offensive channels are stopped. Saber-only duels reject offensive force input while retaining ordinary jump movement.
- Outside an accepted duel, `-4`/`-5` bots try to keep their sabers holstered. A hit from another player dealing more than 9 health and armor damage makes them attempt to ignite for three seconds; engine animation and saber-lock restrictions still apply. They walk toward human targets within a per-target random 400–600u threshold when grounded, not recently hurt and not on a recorded hop. Bots approach other bots at normal speed. When a visible human within 512u meditates, the bot reacts after 1.2-3.3 s and meditates too, holding the pose without attack, force or jump input. It stays another 1.2-3.3 s after the human stops, then stands. Being hurt, or a duel starting, ends the pose at once. Bots never challenge a meditating player and never challenge while meditating. Only human meditation triggers this, so bots cannot keep each other meditating. The pose obeys `g_emotesDisable`. Bots never meditate in CTF, CTY, CTF+Classes, Team FFA or Arcade.
- `-3` bots target the true nearest enemy (no health weighting), like `-1`, while still issuing/accepting duels.
- Bots throttle self-initiated duel requests to one every 7 seconds by default. While humans are active, bot-vs-bot offers in `-3`/`-4`/`-5` are throttled to once every 15 seconds so human duel opportunities are not crowded out; with no humans around the normal 7 second cooldown applies.
- If two distinct bots have successfully offered a challenge to the same human in the last five seconds, other autonomous bot offers and target scans temporarily prefer someone else. A human's own incoming challenge still has priority.
- Before offering or accepting, a grounded bot stops near the partner and turns toward them over 100ms. It issues the command only when the engine's duel trace hits that partner. Navigation and attacks yield to this preparation unless safety requires movement; target loss or heavy damage end it. Outgoing preparation also has a two-second timeout.
- After offering a duel, a bot stays passive for 3 seconds: it stands still, faces the target, and does not attack, so the offer can be accepted. In `-3` it may drain if it was just hurt or is low on health; `-4`/`-5` do not drain outside an accepted duel. The hold ends early if the duel starts or the bot takes heavy damage.
- Valid incoming human and mode-compatible bot offers take priority over navigation, reaction delay, outgoing request throttles, FFA exploration and the bot's own offer for the engine's full acceptance window. The bot approaches only with clear sight, otherwise waits facing the challenger; hazard and emergency movement remain active.
- `bot_combatdebug` reports `DUEL ACCEPT` approach, aim, trace miss, engine rejection, acceptance and expiry decisions, subject to its normal rate and recipient limits.
- Mutual bot offers can accept one another rather than waiting on both own-offer cooldowns. Request and stalemate retry times include small independent jitter.
- When a duel starts, a random aggression-weighted opening favors ordinary attacking, normal reactions, or 1–3 seconds of safe retreat/strafe, sometimes with a hop. Threats, recovery and movement safety override the opening. The engine ignites duel sabers after its countdown; bots retry ignition during the first 300ms if needed, subject to engine locks.
- Each bot remembers the last duel type (saber or force) a human offered it and uses that type for its own offers to humans until a human offers a different one. Bot-vs-bot offers and acceptances are force in -3/-4 and saber in -5.
- `-4`/`-5` bots roam via waypoints during the explore window instead of walking up to the nearest bot and idling. If two bots stand near each other for ~4 seconds without a duel or an offer, they blacklist each other for 20 seconds and roam apart; bots that neither side can currently challenge are skipped when picking a target, so newcomers don't join idle groups.
- After a bot-vs-bot duel ends, both bots temporarily blacklist each other so they search for a new opponent instead of immediately rematching.
- Unattended saber soak: with `g_newBotAI 1`, `g_newBotAITarget -5`, `bot_soakmode 1`, and **no connected human clients** (including spectators or connecting clients), bots select an available saber and can repeatedly offer and accept saber duels even when `bot_honorableduelacceptance` is `0`. Private duels must still be enabled with `g_privateDuel 1`, and all engine duel, target, visibility and movement-safety checks remain in force. Bot-pair blacklists and FFA explore gates are ignored, and bot-vs-bot completions do not start those gates; an inherited long human-presence cooldown is ignored for bot offers. The normal 7-second request cooldown, one-second throttle, offer hold and stalemate roaming remain. `-5` already stays awake without humans; the soak wake override is only needed in humans-only mode.
- As soon as any human connects, normal `-5` challenge, blacklist and exploration rules resume, including `bot_honorableduelacceptance`, human target priority and human-offer priority. Other target modes retain their existing behavior.
- Recorded duels are saved in small steps over several frames after the duel ends (summary, events in chunks, aggregates, learning), on one persistent database connection in WAL mode. Pending saves are flushed on map change or shutdown. The bot-learning cache reload is also deferred to quiet frames. This describes persistence scheduling, not a measured guarantee against frame stalls.
- Persistence acquires its write lock before each step; transient BUSY/LOCKED errors retain queued saves and retry later. Queue-overflow draining is bounded (128 steps / 10ms, apart from an individual database call), rather than spinning on a blocked writer. If all eight slots remain occupied, the new incoming duel is explicitly rejected and logged; existing queued saves are not overwritten. Shutdown flushing has a one-second budget; remaining unsaved recordings are reported as lost and their snapshots freed, while committed learning is unchanged. Avoid prolonged external writer locks and inspect these warnings before resetting or shutting down.
- Ranked bot-vs-bot ELO progression defaults to 5 duels per bot level per UTC day, across all opposing bot levels. Extra duels are recorded unranked.

## Flipkick soak lab

Two bots are reset on a marked arena, each runs one scripted footing/kick option (approach `W`,
`S>W`, `W>S` or still; kick after 0-300 ms or never; strafe left, none or right) from 64-240 u,
and damage dealt and taken is learned into `botsoak.db`. Each distance bin first fills the direct
forward kicks (`W`, no strafe, 0-300 ms) to 10 trials each, then the unstrafed footing changes.
Only then do strafing, still, never-kick and modified kicks open; after that about 80% of picks
reuse the best tried options and 20% try something new. A footing change (a later or earlier W/S
switch, halting or reversing just before the kick, halting or retreating after it, or reversing
the strafe; `footing_change` column) also needs 3 trials of its base option. Only coming out ahead
on damage scores, so never making contact earns nothing. Saved results are kept.
Response kicks (`footing_change` column / kick mods `pk`, `ptk`, `ppk`, `saber`, `saber_kick`)
open only with `W` approach and a delay of 0 or more, once the base option has 30 trials and
the bot knows Force Pull (and Saber Throw for `ptk`/`ppk`). `pk` pulls then kicks, `ptk` pulls, throws
the saber, then kicks, `ppk` pulls twice then kicks, `saber` swings, and `saber_kick` swings then kicks.

**Reaction chains.** Once the plain `W`, delay 0 kick has 30 trials in a distance bin, about half
of the picks go to chains of up to 8 steps, played back to back from the plain `W` approach. Each
step is one of `flipkick`, `pullkick`, `pushkick` (push/stun, then kick), `ptk` (pull, saber throw,
kick), `throw`, `saber` (swing) and `saber_flipkick` (swing, then kick); a step needs Pull, Push
and/or Saber Throw as listed, and chains the bot cannot perform are skipped. The search runs shortest
first: every single step is tried to 30 trials, then each exhausted chain that dealt damage without
taking more is extended by every step (so `pullkick>pullkick`, `pullkick>ptk>saber`, ... up to 8).
Chains that lost or did nothing are not extended, which keeps the tree tractable. Each adaptive
chain has its own clock. Swing steps wait up to 1.2 seconds for a sampled basic-attack transition,
retrying short presses only while grounded and out of weapon/knockdown recovery; they then advance,
or time out and skip ahead. A downed-only swing is not requested against a standing opponent.
Other step windows remain time-based. The shorter participant repeats while the longer chain is
running, and an overall timeout bounds each trial. A transition after a request is an observation,
not proof that the intended swing or a hit occurred. Force is topped up at every pull or push,
and chain trials count damage from the saber and thrown blade as well as kicks. Chains are stored in
`flipkick_chain_v4` and exported to `botsoak_flipkick_chains.csv` (`chain` like `pullkick>ptk>saber`).
Historical chain tables are preserved separately and are not loaded into the new cohort.

**Toss kick.** The `tosskick` chain step tries a steerable saber throw while advancing for a
flipkick. It explores 27 combinations of range-dependent upward pitch, delay after an observed
above-head crossing, and downward pitch speed toward the opponent's feet. Pitch uses the current
horizontal range before launch rather than the trial's original spacing. The crossing test requires
the blade to be above the opponent's current collision box. A 28th option instead aims directly
at the opponent when they are attacking, knocked down, have their saber in flight, or have no drawn
saber; otherwise it falls back to an overhead option. These are candidate openings, not a guarantee
that a throw will bypass defense. Both direct and overhead attempts still advance for a flipkick.
It requires a throwable
non-staff saber and Force Throw level 2 or higher. Launch headroom, movement hazards and blade
flight traces are checked. `botsoak_tosskick.csv` groups selected variants by initial distance;
`botsoak_actions.csv` records the selected variant and whether launch, a geometrically plausible
bypass, or a safety block was observed. A bypass observation is not proof of avoiding defense or
landing a hit, and aggregate damage is not attributed specifically to the throw or kick.
`botsoak_toss_setups.csv` records the last sampled pre-launch range and aim pitch before the
first observed launch for each participant; if no launch occurs it records the last attempted setup.
A range of `-1` means no setup was sampled. Variants remain grouped by initial trial distance bin,
not actual launch range. `direct` reports the selected flight mode, and `exposure` combines attack
or attack start `1`, knockdown `2`, saber in flight `4`, and no drawn saber `8`. Both are `-1`
when no setup was sampled. `botsoak_tosskick.csv` labels the policy; its raise, delay and pitch
speed describe the overhead fallback for `direct_if_exposed`.

**Knockdown steps.** Five more steps test attacking a downed opponent: `push` (push alone, the
knockdown originator), `down_swing_left`/`down_swing_right` (forward plus a strafe key and attack), `down_flipkick` and
`down_throw`. The stab-down (plain forward attack) is deliberately not tested: it is slow and readable
against skilled opponents, while ordinary swings at a downed opponent can work. The follow-ups act only while the opponent is knocked down and otherwise just keep
closing in, so they never open a chain, and their swings aim straight down; they are tried after a step that can cause a knockdown
(`push>down_swing_left`, `pullkick>push>down_flipkick`, ...) and so are covered at every point of the chains.
**Knockdown recovery.** A bot knocked down in a trial gets up by one of `jump`, `jump_push` (the
live default) or a sideways roll (`roll_left`/`roll_right`, last-ditch, only against a follow-up that
attacks the ground). The pick is per follow-up type (`none`, `kick`, `throw`, `swing`) with
UCB; a recovery with 40+ trials that lost more than it won and took more damage than it dealt is
skipped while others remain. Controlled trials always jump. Results are in `flipkick_recovery_v4` and
`botsoak_flipkick_recovery.csv`.
Live bots use the results through `bot_flipkicksoak`: a flipkick is held back while the bot alone is
backing off, so the approach is regained first. The soak results themselves are not read live.

**Parallel soaks and isolation.** Each `soakMark` adds an arena. Pairs can share a mark: set
`bot_soak_pairs` above the number of marks to overlap their isolated duels. Throwers claim eligible
bots first, then arena pairs, and any bots left over are free for the route entry lab, so add
at least 2 x pairs + throwers + route bots. Enabling or increasing throwers can reclaim bots from
scripted pairs; it does not interrupt a normal fight. Lab bots are put in a private duel (a thrower duels
itself): other players pass through them and cannot hurt them. These duels are never tracked,
rated or announced. When a player joins, each running pair gets full health and finishes that
duel as a normal fight; throwers stop, and nothing new starts while the player is there.

| Cvar | Default | Effect |
|------|---------|--------|
| `bot_soakprogram` | `0` | Bitmask: `1` route entry, `2` line of sight, `4` throw isolation, `8` flipkick, `16` saber. All can be combined. With `8` and `16` both set, new trials favor whichever lab has fewer active pairs and alternate ties; with one pair, starts alternate. If too few eligible bots can flipkick, saber trials can still run. Set only bit `8` or `16` to run only that arena lab. |
| `bot_soak_pairs` | `0` | Arena pairs (up to 8). `0` is one per mark; more than the marks share them. |
| `bot_soak_throwers` | `1` | Throw isolation bots (up to 4) when bit `4` is set. |
| `bot_soak_observe` | `0` | `0`: any connected human, even spectating or joining, counts as a player and ends the labs. `1`: spectators may watch (progress announced every 10 s); only a human on a team counts. |
| `bot_soak_trials` | `0` | Trials per map load, counted separately for the arenas and for throws; `0` is unlimited. |

With `bot_soak_observe 1`, the progress message also shows arena placements, starts,
rejected completed trials (damage attribution did not match), and settle timeouts. Timeout
categories report whether either bot was airborne, moving, extending a hand or had a leg
animation timer above the settle threshold when the timeout occurred; categories may overlap.
These are per-map diagnostic counts, not a count of all aborts or evidence of accepted actions.
The second status line counts adaptive kick option/distance cells and exact-style-pair saber
contexts with at least 30 or 100 observations; controlled trials are excluded from those coverage
counts. It also shows how many bot trials had at least three observed basic-saber transitions,
how many matchups had three for both bots, and how many selected third-step windows sampled an
action transition. These per-map counts are not proof of a completed scripted chain.
`exportSoak` also writes `botsoak_arena_settle.csv`, one row per recorded arena settle timeout,
with the run, bot slots, squared speeds, leg timers and per-bot blocker masks: airborne `1`,
moving `2`, hand extension `4`, and leg timer `8`. Masks may combine flags; zero means no
condition applied to that bot at the final sample. Both masks can be zero if the bots had not
settled long enough before the timeout.
These timeout records do not cover throw or route teleports, and historical timeouts are unavailable.
An arena pair keeps its assigned bots and lab through settle retries. After three consecutive
settle timeouts it waits 10 seconds before another placement, and keeps that cooldown for further
failures until a trial starts. A pair that settles during the wait can start immediately. This
limits failed-settle teleport bursts without assuming which blocker caused them.

Bots actively participating in a soak test ignore `bot_mistakebias`, `bot_gkmistakebias`,
`bot_delay` and `bot_aimspeed`, regardless of skill level. This includes unattended saber
soak duels (`bot_soakmode 1`, target mode `-5`, with no connected humans); normal play keeps
the configured restrictions.

### Route entry lab (`bot_soakprogram 1`)

Runs the recorded-route soak (needs `bot_strafejumps` and `bot_strafejumpfrequency`), even with
`bot_soakmode 0`. It stays off while a human is playing; `bot_soak_observe 1` allows spectators.
Each attempt starts on the recorded start or 48-224 u behind or beside it and heads straight for
the first landing. Soak attempts run the whole route: missed landings and failure cooldowns do
not cut it short (recorded deaths still do, and normal play keeps the trim). An attempt ends at
the finish, on a stall or hazard, or after 60 s. This also applies to `bot_soakmode 2`/`3`.
Off-start attempts are left out of the route's trust statistics, attempts ended
by a hit are dropped, and hazard checks stay on. `exportSoak` writes `botsoak_routes.csv`
(`entry` 0 is the exact start; `ok` counts attempts that passed at least one landing).
The entry is no longer picked uniformly: the exact start and the 12 first-ring offsets get 3 trials
each, then the best success rate wins (20% of picks try another). Entries 13-36 are a nearer and a
farther, slightly turned neighbour of each first-ring offset and open once that offset has worked,
so the search spreads out from entries that succeed. Unsafe entry spots are skipped. Failed trials
are counted by reason (`died`, `timeout`, `stalled` before the first landing, `not_started`) and
exported as `botsoak_route_failures.csv`; `not_started` trials are not counted as entry results.
Older databases may lack failure counts because the previous failure write used SQL unsupported
by the bundled SQLite version. Missing historical failures cannot be reconstructed from these
aggregates.

Every live hop touchdown on a recorded route is also added to `botsoak.db` (even outside soak
mode). `exportSoak` writes `botsoak_landings.csv`: per map, route start, hop and speed context,
the count, misses (`bot_strafe_landtolerance` and related cvars) and mean signed forward,
lateral (right positive), vertical, speed and heading error against the recording.

Hop variations (`bot_strafe_subroutes`) are counted in `botsoak.db` and exported as
`botsoak_variants.csv`. A soak trial with a changed hop does not count for or against the
recording's own trim or trust evidence.

`botsoak_connectors.csv` records resolved route-to-route outcomes using the existing chain
controller's stable route IDs and recorded-at timestamps. A success means the destination route
completed; a failure is a counted destination-route failure. Combat and other interruptions are
excluded. `soak_active` is the soak flag at outcome time, not proof that the handoff did or did
not originate in a soak. Entries, first landings and connectors are separate measurements;
historical outcomes before this recording was added are unavailable.

### Line-of-sight lab (`bot_soakprogram 2`)

Passive, so it runs during real play. For duel partners and bots' current enemies it records the
128 u cell and compass direction where the opponent dropped out of sight, and whether sight came
back within 5 s. `exportSoak` writes `botsoak_los.csv`. Results are recorded only.

### Saber lab (`bot_soakprogram 16`)

Uses the `soakMark` arenas, with padded health so nobody dies. One bot swings (left, right or a
forward diagonal; no vertical or jump attack) from 48-180 u in the bot's legal saber stance. The
other counters, evades back or sideways, or evades then counters, after 0-350 ms. `exportSoak`
writes `botsoak_saber.csv` (the reply, scored for the defender). Replies start with plain
counters until a context has 12 of them; a no-damage dodge counts as half a win for the defender.

The attacker also varies, scored for the attacker in `botsoak_saber_attack.csv`; only coming out
ahead on damage scores. It starts with stepping or advancing into the swing. Factors unlock as
a distance/swing/stance context gains trials:

| Column | Values (0 = plain) | Unlocks at |
|--------|--------------------|------------|
| `footing` | 0 step in, 1 advance, 2-4 retreat 100/300/500 ms after the swing starts, 5-7 back then in (switch at 300/200/100 ms), 8 retreat, 9 halt before the swing, 10 halt after, 11 reverse out and back, 12 feint, 13 stand | 12 (0-1 before) |
| `strafe` | 0 none, 1 toward the swing key, 2 away, 3 reverse mid-swing | 24 |
| `aim_yaw` | 0, +20, -20, +45, -45 degrees (mirrored for left swings) | 24 |
| `motion` | 0 still, 1-2 sweep in/out (35 degrees), 3-5 wiggle 8/20/40 degrees at 100/150/200 ms | 36 |
| `aim_pitch` | 0, -12 (up), +12 degrees | 72 |

Factors are learned independently, so combinations are explored without trying all 5040 per context.
The new adaptive context distinguishes both exact saber styles as well as distance and incoming
swing; staff, dual and special stances are no longer pooled as `other`. Legal single-saber
selection weights red and yellow four times as often as blue for both participants. Staff and
dual loadouts are not converted to single sabers.
Controlled trials retain a single attack and reply. Adaptive trials run three 1.8-second phases,
rotating their selected swing directions; counter-capable replies can act in each phase, while
evasion-only replies remain defensive. Attack presses are retried in short windows while recovery
permits and stop when a basic saber-move transition is observed. Scores cover the full exchange,
but the context identifies its initial swing; these observations do not prove a specific scripted
step connected or that three transitions formed a continuous combo.

### Throw isolation lab (`bot_soakprogram 4`)

Only Saber Throw level 3 bots are placed on paths they can travel without jumping: the
landings of a recorded strafe route, or a chain of waypoints. Each holds a throw while running
the path (turning back at the end; never walking), with movement keys converted to whatever yaw
the view is at. Each trial picks a view pattern (`hold` a line, `flip` 180 degrees, `sweep` either
side, `triangle` of far points, `circle`), hold time (80-400 ms), offset from the travel heading
(0, 25, 50, 90, 135 or 180 degrees, so sideways and backward isolation are learnable) and yaw
speed, keyed by corridor width (under 192 u, under 448 u, wider). The view starts 5 degrees up;
only after an option averages 0.75 over 3 trials with that normal aim is it retried with halting
or reversing footing, and with the view raised to 10, then 20, then 30 degrees. A raised view
applies only while the blade has 256 u of clear flight along it, otherwise it stays at 5 degrees
(a low hallway) until there is room. Score is mostly how long the saber stayed out (4 s is full
marks) plus how fast the bot kept moving.

Before a turn of 40 degrees or more (including the turn back at the path's end) the bot looks
directly away from the blade to pull it home, waits up to 600 ms at the corner if it is late, then
redirects it down the new line. It does not reverse while doing so. Each corner (64 u cell plus
entry and exit headings) learns how early to pull back (margin 150, 350, 600 or 900 ms); success
is the blade still out 700 ms after the turn (or at the next close turn). No `soakMark` is needed.
`exportSoak` writes `botsoak_throw.csv` and `botsoak_corners.csv`. Live bots use the
throw findings through `bot_saberthrowsoak` (flip the view 180 degrees every 400 ms in wide
corridors, hold the axis in narrow ones); corner results are still recorded only. Throw scores are stored in `throwiso2`; the older `throwiso` table
is left in place but no longer read, as its aim and pitch behaviour differ.

### Flipkick lab (`bot_soakprogram 8`)

Needs a non-team gametype, `g_flipKick` above `0`, and living saber bots with Force Jump 2 or
higher. Server console / rcon commands:

- `soakMark [clientNum | x y z | list | clear]` — add an arena for this map (default: the first
  connected human's position; up to 8). It is rejected unless floor within 256 u is flat, open and
  hazard free. `clear` removes all of this map's arenas.
- `exportSoak` — write `botsoak_flipkick.csv` (one row per tried distance bin and option).

All `exportSoak` CSVs, including `botsoak_matchups.csv`, split at `bot_trackexport_partmb`
decimal MB. Set `bot_trackexport_partmb 24` before exporting for chat/repository uploads.
Part 1 keeps its original name; later parts use `_part2.csv`, `_part3.csv`, etc., with the
same header in every part and no split rows. Stale parts from larger exports are removed.
Failed exports are reported and their incomplete parts are removed.

Use `bot_soak_observe 1` while first checking it, then `0` for unattended running.

### Arena matchup comparisons

`exportSoak` also writes `botsoak_matchups.csv`, one row per completed flipkick or saber arena
trial recorded after this feature was added. Existing aggregate rows and database contents are
preserved; earlier trials cannot be reconstructed. This file grows with trials, unlike the
aggregate CSVs, whose `n` counts grow within existing rows. It includes a map-load `run_id`,
UTC start time, map, trial start time, arena coordinates, gametype, initial distance, both bot
client numbers, styles and options, damage taken by each slot, `sv_fps`, flipkick settings and
saber damage settings. Client numbers are only meaningful within a run. `settings_changed=1` means
one of those recorded settings changed during the trial; exclude it from controlled comparisons.
New runs also export `build` (Git hash), `compiled` (compile date/time), `chain_base`,
`saber_context`, and `cohort`. These columns are blank for older runs whose provenance is
unknown. `arena-v4-unverified` identifies the new isolated arena cohort; it does not indicate
that client-processing bias has been corrected or that the results are fair. The build
hash alone may not include local uncommitted changes. Other settings and bot/loadout differences
are not captured, so this is not complete provenance.
The new cohort does not load historical kick, chain, recovery, saber or attacker scores.
Historical rows, including the earlier v2 and v3 draft cohorts, remain in their original tables and are
exported as `*_legacy.csv`, `*_v2_legacy.csv` or `*_v3_legacy.csv`; chain codes
are exported without assuming an encoding for mixed-build historical data. Rows deleted by
earlier versions cannot be recovered. The current cohort must be versioned again if experiment
rules change.
Samples are flushed with the existing aggregates; the server pauses new arena trials if a
database failure fills the pending matchup queue, and warns if unsaved trials remain on shutdown.

Approximately 20% of arena trials are marked `controlled=1` and excluded from the adaptive
aggregate tables. For flipkicks, `attacker` is a randomly selected slot whose forward kick delay
is chosen uniformly from 0/100/200/300 ms; the other slot uses a 0 ms forward kick. For saber,
the attacker advances with a plain swing and the defender uses the same swing direction with a
uniformly chosen 0/50/100/200/350 ms delay. This concentrates trials on one counter per incoming
swing rather than spreading them across all four. Other trials retain the existing adaptive selection. Controlled
choices are randomized, not guaranteed to have identical counts, and each map, style, distance
and incoming swing still needs enough samples. Delays are applied at server-frame granularity,
so the actual input time may be later than requested. They are scripted offsets, not measured
reaction times to a detected attack. `bot_soak_trials` and status counts include both controlled
and adaptive completions. No arena lab result changes live combat behavior.
Arena slots swap clients between placements, but client processing order still follows client
number; this is a measurement control, not a proven correction for the observed asymmetry.
During adaptive trials, a shorter option repeats if its opponent runs a longer chain; controlled
trials retain their original fixed scripts.

The flipkick lab's ordinary saber swings use the first two existing horizontal fan recipes,
weighted by their live learned recipe bonus when available. They are not the full live combat
controller. Airborne swing requests are suppressed to avoid jump attacks; the explicit downed
swing directions are retained. `botsoak_actions.csv` records each completed matchup's recipe,
requested swing and kick windows and observed basic-saber-move and forward-flip transitions for
both slots. These sampled transitions can miss short actions and do not establish that a specific
selected chain step was accepted or that a flip dealt kick damage. Match on run ID, trial time
and both bot numbers; historical matchups have no action rows.

`botsoak_steps.csv` breaks completed chain matchups down by participant and zero-based selected
step, including unobserved steps. `samples` counts frames in that step's scripted time window;
`requested` and `observed` are bit masks for swing `1`, flip `2`, thrown-saber launch `4`, and
Force command `8` (Force acceptance is not observed). `blocked` combines self knocked down `1`,
downed-only target not down `2`, unsafe movement `4`, and swing observation timeout `8`. Repeated executions of the same shorter
chain are combined. An observed transition belongs to the window in which it was sampled; it can
lag a prior request and is not proof that the selected step caused it, hit, or completed.
Aborted or rejected trials do not have step rows.

`botsoak_first_hits.csv` records the first positive damage event between the paired bots in each
completed trial, in engine execution order, including elapsed time, target slot, damage and
means of death. A target slot of `-1` means no paired damage event was recorded. Older matchups
and aborted trials have no first-hit row. Events in the
same server frame can still be ordered by engine processing; this measurement alone does not
isolate processing order from spacing, animation or collision differences.

`botsoak_arena_events.csv` records pair placements, starts, completions, rejected damage,
settle timeouts, ownership releases, human handoffs and observed abort reasons. Pair IDs are
map-load-local; `trial_time` identifies an active trial or is `-1` outside a run. A death event
does not identify the cause of death, and `abort_unfit_or_duel_lost` does not distinguish its
possible causes. These records cover arena pairs, not throw or route teleports. Database errors
are reported and can leave gaps.
`botsoak_placements.csv` records individual route (`lab=1`), throw-isolation (`2`) and
arena (`3`) placements with client, destination and time. `detail` is the recorded route ID
for route starts, the pair ID for arenas, and zero for throw isolation. This identifies which
lab placed a bot but does not by itself explain why a route or throw run stopped.

`saber=0` means flipkick and `saber=1` means saber. Slots `0` and `1` are trial-local. For
flipkicks `option0` and `option1` are the encoded options decoded by `BotSoak_Option*`; the
controlled forward kick codes are 0, 3, 6 and 9. For saber, `attacker` identifies the attack
slot; its option is the encoded attacker footing/strafe/yaw/motion/pitch, and the other slot's
option is the reply code decoded by `BotSoak_SaberOption`. Controlled reply codes are
`delay_index * 4 + swing_index`, with delay indices 0/1/2/3 for 0/100/200/350 ms and swing
indices 0/1/2/3 for D/A/W+D/W+A. Codes 56–59 represent 50 ms with those same swing indices.
For `saber_context=2`, `ctx` encodes distance, attack direction, exact attacker style and exact
defender style, in that order. Historical contexts use the previous attacker-only `other` bucket
and must not be interpreted as version 2. `damage0` and `damage1` are damage
**taken** by those slots, not damage dealt.

For example, after importing the CSV into a SQLite table named `matchups` with numeric columns:

```sql
WITH controlled AS (
  SELECT *, CASE WHEN attacker=0 THEN option1 ELSE option0 END AS reply,
    CASE WHEN attacker=0 THEN style1 ELSE style0 END AS defender_style,
    CASE WHEN attacker=0 THEN damage0-damage1 ELSE damage1-damage0 END AS defender_net
  FROM matchups WHERE saber=1 AND controlled=1 AND settings_changed=0
)
SELECT run_id, ctx, defender_style, reply % 4 AS counter_swing,
  CASE WHEN reply >= 56 THEN 50
       WHEN reply / 4 = 0 THEN 0 WHEN reply / 4 = 1 THEN 100
       WHEN reply / 4 = 2 THEN 200 ELSE 350 END AS delay_ms,
  COUNT(*) AS n, AVG(defender_net) AS net_damage
FROM controlled GROUP BY run_id, ctx, defender_style, counter_swing, delay_ms;
```

Compare delays within a group, not total exported row counts. About 100 samples per option
provides an initial screen; 400–800 can support finer comparisons if conditions are stable.
These are rough targets, not proof of causality or a substitute for testing against humans.

## Miscellaneous

| Cvar | Default | Description |
|------|---------|-------------|
| `sv_dlRate` | `1024` | Dedicated server: per-client UDP download rate in KB/s (requires `sv_allowDownload 1`). Download-only packets are sent every server frame, separate from snapshots, with up to 48 blocks (96 KB) waiting for client acknowledgement. Legacy downloads were limited to `rate`/`sv_maxRate` per snapshot with an 8-block window. Set to `0` for legacy behaviour. Lower it on servers with limited upload bandwidth, because each downloading client can use this much. |
| `bot_nochat` | `0` | Disable bot chat globally. A player can also accept a private bot prompt to mute all bot chat for their current connection. |
| `bot_tutorial` | `0` | `0` disables automatic coaching and prompts; `1` enables private coaching globally, `2+` enables public coaching globally. `-1` offers opt-in private coaching and `-2` offers opt-in public coaching. New guests are asked after 8 completed saber duels against bots; returning guests and logged-in players after 20. A prior opt-in prompts immediately on reconnect until declined; after declining or a 45-second timeout, the next prompt in that connection waits another 8 or 20 bot saber duels. Answer `yes`/`no` in public chat or `/yes`/`/no` in chat or console. `/tutorial` opts in without a prompt, even at `0`; `bot_nochat` still suppresses messages. Prompt history is stored by account or guest identity independently of duel capture; guest identities can be shared or change with IP. Introductory lessons and Force-duel coaching retain their normal eligibility requirements. Personalized advice requires three complete informative tracked Force duels (at least 10 events and 12s). Delivered lessons persist by account or guest identity; only lessons delivered during this guest connection merge on login. See `docs/tutorial-curriculum.md`. |
| `bot_hints` | `0` | Duel hints from configured `hint1`–`hint20` messages; `1` private, `2+` public. Logged-in accounts receive configured messages in order every `bot_hintfrequency` bot duels, then random hints at 75% of that interval. Guests have session-only progress and a 50% chance of a random hint per interval. Hints share the bot chat queue and respect `bot_nochat`; after the first delivered hint, a bot privately offers a one-time `yes`/`no` choice to mute bot chat for that connection. |
| `bot_hintfrequency` | `5` | Number of completed bot duels between configured hints; after all 20 logged-in account hints are delivered, repeat hints are random and use 75% of this interval. |
| `hint1`–`hint20` | empty | Server-configured hint messages, delivered in numeric order to logged-in accounts. Empty messages are skipped; after all 20 slots, a random configured slot is selected. |
| `bot_learninglog` | `0` | Opt-in recording of accepted public chat in the existing events export, independently of tutorial chat and learned weight consumption. Private tells, team, clan and admin chat are excluded. Human explanations remain untrusted annotations, not automatic behavior rules. |
| `bot_dueltracking` | `1` | Record duel summaries, per-player force-spend stats, and sequential duel events for eligible human-vs-human and human-vs-bot duels (bot-vs-bot excluded). `0` disables this recording; it does not disable use of already stored learned preferences. |
| `bot_eloMiningLimit` | `0` | Maximum ranked human-vs-bot duels per human per UTC day, across bot levels and duel types. `0` or less disables the limit. Extra duels are recorded without changing either rating. |
| `bot_botEloMiningLimit` | `5` | Maximum ranked bot-vs-bot duels per bot skill level per UTC day, across opponents and duel types. `0` or less disables the limit. Either level reaching the limit leaves the duel unranked. |

| `bot_dueltracking_geometry` | `2` | Optional geometry on tracked duel events. `0` disables geometry; `1` captures it for damage/range/air/knockdown, attack and swing, counter/punish/follow-up, input, throw, dodge, defense, attack-sample, decision, visibility and Drain-transfer events; `2` captures geometry for all tracked non-command-sample events. Geometry is supplementary to duel recording and does not enable tracking by itself. |
| `bot_yawswitch` | `10` | Legacy/unused cvar; current wall-escape yaw behavior is hardcoded in `ai_main.c`. |

Tracked duels from capture version 16 emit `visibility` events initially and
when the sampled eye-to-opponent-origin solid trace changes (`amount` 1 clear,
0 occluded; sampled at most every 100 ms). This is line of sight, not field of
view or proof of player intent, and short transitions can be missed.
`drain_transfer` records a confirmed resource transfer to the tracked opponent:
`amount` is Force lost and `note` is `health_gain_N`. These events are sampled
at most once per 250 ms, so their amounts are not totals and absence does not
prove no transfer. Both event types remain subject to capture limits; geometry
is present only when enabled.

Prompt replies are bound only to the requesting player's tutorial or bot-chat
preference for the current connection. They do not execute arbitrary console
commands or change server-wide settings; gametype changes continue through
existing vote/admin controls.
| `bot_forcepowers` | `1` | Enable bots using force powers. |
| `bot_forgimmick` | `0` | Force gimmick mode. |
| `bot_honorableduelacceptance` | `0` | Accept duel challenges honorably. |
| `bot_pvstype` | `1` | PVS check type for enemy scanning. |
| `bot_maxbots` | `0` | Max bots allowed (0 = unlimited). |
| `bot_team` | `0` | Force bot team. |
| `g_flipKickDamageScale` | `1` | Scale flipkick damage. |
| `g_movementStyle` | `1` | Movement physics style (affects bot movement code paths). |

`rebuildElo` reapplies the current mining limits to recorded duels in chronological order, so changing a limit before rebuilding can change historical ratings.

Tracked duel data access:
- Stored in `fs_homepath/fs_game/dueltracks.db` (fallback: `fs_game/dueltracks.db`); Elo and account data remain in `data.db`.
- Database paths are printed to the server console on map load. `exportDuelTrack` reports exported CSV filenames and row counts without printing their filesystem paths. If a database cannot be opened or created, the failure is printed with the sqlite error instead of failing silently.
- Tracked rows from older builds (`dueltrack.db`, or `data.db` for the oldest builds, including the old `LocalArcadeTrack*` arcade tables) are not imported automatically. On map load the server prints how many legacy sessions it found. Run server console command `importDuelTrack` once to merge them into `dueltracks.db`: legacy files are only read, duels already present are skipped, aggregates are added only when every legacy duel was new, and each source is imported at most once (until `resetdueltrack` is run).
- Duel Elo for bots is one rating per bot level: `botlvl1` ... `botlvl10`, shared by every bot played at that level. Older per-bot keys (`<bot> [bot LN]`) in `data.db` are folded into `botlvlN` on map load.
- Use server console command `resetdueltrack` to clear duel tracking summaries, participants, events, geometry, and aggregates from `dueltracks.db`. It refuses while a duel is active. Pending saves are completed first; a busy/failed save prevents the reset. The command reports the path and number of rows cleared and clears stale runtime tracking. It also forgets which legacy sources were imported, so `importDuelTrack` can bring them back. Learned aggregates, individual learning evidence, preserved motor evidence and strafe routes are retained; accounts, Elo duel history, and legacy databases are not reset. If outstanding human motor evidence cannot be preserved the command refuses and prints the SQLite cause; `resetdueltrack force` resets anyway, dropping only that unextracted motor evidence.
- Use server console command `compactdueltrack [keep N] [preview] [force]` to shrink `dueltracks.db` while keeping what bots learned: it extracts learning evidence from every duel first, then deletes raw event and geometry rows except for the newest N duels (default 0), keeps summaries, participants, aggregates, learned sequences/evidence and strafe routes, VACUUMs and prints the size before and after. `preview` only counts the rows it would delete. It refuses during a duel and if learning extraction fails (`force` skips that check).
- Use the separate server command `resetlearningtrack` to clear learned aggregates and evidence and refresh the runtime cache without deleting duel recordings, accounts or Elo. It refuses while a duel is active and flushes queued saves before resetting. These are commands, not persistent destructive cvars. Export/back up first.
- For routine uploads, export both tracking families before cleanup and archive
  that batch outside the live export directory. `resetdueltrack` preserves
  `LocalBotLearnedSequence` and `LocalBotLearnedEvidence`; `resetstrafetrack`
  preserves a compact demonstration set and route outcomes. Re-export after
  cleanup to replace stale CSV parts. Exported CSVs are snapshots: removing
  them does not erase live learning. Keep the learned/evidence exports in your
  archive and back up `dueltracks.db` plus `botroutes/*.botroute` and
  `botroutes/*.botroute_stats` for restoration. Do not delete the live database
  or use `resetlearningtrack` merely to make a smaller upload. When copying a
  live SQLite database, use an SQLite backup or stop the server; copying only
  the `.db` while WAL writes are active is not a complete backup.
- Use server console command `exportDuelTrack [prefix]` to export timestamped CSV files for:
  - `LocalDuelTrackSummary`
  - `LocalDuelTrackParticipant`
  - `LocalDuelTrackEvent` (includes sequence id/label, outcome-ranked quality, buttons, movement commands, saber stance and grounded state, saber moves, yaw delta, self/opponent HP/AP/FP snapshots, swing side, pre-swing strafe direction, radial movement intent/speed, measured yaw sweep, attack elapsed time, saber-throw yaw offset, and damage source/attacker identity)
  - `LocalDuelTrackGeometry` (when `bot_dueltracking_geometry` is enabled)
  - `LocalDuelTrackAggregate`
  - `LocalBotLearnedSequence` (`learned` CSV: source kind, skill band, context key, stimulus, response, follow-ups, samples, wins, net damage, average response time)
  - `LocalBotLearnedEvidence` (`learned_evidence` CSV: individual extracted examples with source duel, participant, action index, outcome window and recording provenance)
- Every exported CSV is split at `bot_trackexport_partmb` megabytes (default `2000`, which is also the maximum, so each part stays under GitHub's 2 GiB release-asset limit and can be uploaded from a mobile browser to the Releases page; set `24` for repository/issue uploads, which must be under 25MB). A larger export is split into `<name>.csv`, `<name>_part2.csv`, `<name>_part3.csv`, ...; each part repeats the header row and whole rows are never split across files. Leftover parts from an earlier, larger export are removed.
- `capture_version` and `capture_revision` identify the recording implementation and build revision for each session, also included in event and participant exports. Imported/historical sessions without provenance remain `0`/blank; an export schema version alone does not establish recording provenance.
- `input_start` records an attack-button request, not a successful swing; historical `attack_start` records retain their original meaning. `swing_start` records an accepted saber attack animation, and `attack_chain` marks accepted continuations through legal transitions, including same-direction links, already counted by `swing_start`. `swing_end` preserves measured signed yaw sweep, and `swing_damage` records confirmed in-hand saber damage. Count distinct swings containing hits, not raw hit events. `damage_dealt`/`damage` record actual attributed resource loss; `damage_source` is the engine means-of-death value (`MOD_*`), and `damage_attacker_key` identifies the actual attacker. Environmental damage must not be credited as opponent saber damage.
- Version 14 adds continuous resolved-command streams and correlated action spans; see [Combat sequence recording](combat-sequence-recording.md). A future versioned decision ID could additionally link every decision candidate to its exact resulting command and hit/miss. Adjacency alone still does not establish causality.
- New event diagnostics distinguish controller enablement from actual ownership: `controller_enabled` records `g_newBotAI`, `controller_candidate` identifies a bot routed toward the technique controller, and `controller_owns_inputs` records actual ownership. Candidate `1` with ownership `0` identifies refused ownership. `controller_family` identifies the selected family (`0` basic, `1` horizontal, `2` diagonal/vertical, `3` counter-entry, `4` finish, `5` burst). `controller_fanbias`, `controller_mistakebias` and `controller_skill` record configured biases and raw bot skill. Humans/no bot state have family/skill `-1` and candidate/ownership `0`; migrated old diagnostic fields are unknown (`-1`).

- `python3 scripts/dueltrack_report.py [csv_dir] [--revision REV]` (needs `pip install duckdb`) prints the tuning figures (swing-start footing, chains per swing, roll-stab use, learned sequences per mode) together with the SQL that produced each one. It handles the latin-1 bytes, the differing column sets of the parts, and duplicate rows. Use `--revision` to measure one build's capture.

### Current capture distribution

Old root `dueltrack*.csv` files, including learned/evidence snapshots, are removed
from source control and ignored. Obtain current captures from Releases, keep
each download in its own directory, and pass that directory to the report.
The repository's compiled baseline and server databases are not removed or
reset. This cleanup does not rewrite Git history.

`Shades_FF_Document.pdf` at the repository root is the manual used for this
review. Its throw-steering, late angle changes and resource-aware drain guidance
support contextual holds/aim changes and bounded commitments, not unconditional
long throws or blind drain holds. The existing bypass/rear/cut-through controller
already implements the relevant steering structure. Engine legality, recovery,
resource budgets and collision checks take precedence over manual anecdotes;
through-wall throws and claimed invulnerability are not imported as rules.

For resource-conditioned review, run
`python3 scripts/dueltrack_report.py /path/to/duel-release --saber-evidence`.
The "Accepted swing resource contexts" query groups confirmed damage by capture
version, participant kind, HP+armor and relative FP. The "Within-player
resource/choice comparisons" query separately groups each batch-local anonymous
actor, stance, attack family and resource state, requiring four starts per cell.
For example, capture 13's low-HP/even-FP bot cell contains 403 starts and 58
confirmed damaging starts; the account-human cell has only 18/3 and the
guest-human cell 249/37. These are annotated swing outcomes, not wins or proof
that a choice caused success. Sparse per-player cells and differing opponents
do not justify unconditional drain, grip or throw thresholds. Prefer
confidence-gated contextual timing over replaying a single successful sequence.

### Historical repository/release comparison

The figures below describe older captures, not the current release and not files
still shipped in the checkout. Recover those exact snapshots from Git history
to reproduce their comparison; do not substitute the current release.

Keep the [Dueltracks1 release attachments](https://github.com/chompehh/botnav/releases/tag/Dueltracks)
outside the checkout, in a separate batch directory. These attachments are not a ZIP
of the repository. Do not concatenate their aggregate or learned snapshots with
the checked-in snapshots and sum the results.

The initial metadata comparison found 647 repository session rows versus 212
release session rows, and 92 repository strafe routes versus 234 release routes.
All 92 repository route rows occur unchanged in the release. Session IDs are not
globally unique: 179 `(source_context, record_id)` keys overlap, but no
`(source_context, start_time, end_time, mapname)` keys overlap. Therefore joins on
`parent_id`/`record_id` must also include the source batch; matching an ID alone
does not establish that two exports describe the same duel.

Reproduce those metadata checks with Python's CSV parser (not physical line
counts, since CSV fields can contain newlines):

```python
import csv
import io
from pathlib import Path

def rows(path):
    data = Path(path).read_bytes()
    try:
        text = data.decode("utf-8-sig")
    except UnicodeDecodeError:
        text = data.decode("latin-1")
    return list(csv.DictReader(io.StringIO(text, newline="")))

# Set repository and release to their separate absolute directory paths.
a = rows(repository / "dueltrack_sessions.csv")
b = rows(release / "dueltrack_sessions.1.csv")
print("sessions:", len(a), len(b))
for fields in [("source_context", "record_id"),
               ("source_context", "start_time", "end_time", "mapname")]:
    keys = lambda records: {tuple(r[k] for k in fields) for r in records}
    print(fields, len(keys(a) & keys(b)))
a = rows(repository / "strafetrack_routes.csv")
b = rows(release / "strafetrack_routes.1.csv")
keys = lambda records: {tuple(sorted(r.items())) for r in records}
print("routes:", len(a), len(b), "exact overlap:", len(keys(a) & keys(b)))
```

These counts describe file scope, not proof of improved combat or bot chain
completion. Filter routes on `bot=0` for human evidence. A human multi-hop route proves that
the route was demonstrated, not that the bot reproduced it.

The extended report uses only Python's standard library in evidence mode:

```sh
python3 /absolute/path/to/botnav/scripts/dueltrack_report.py \
  /absolute/path/to/botnav --saber-evidence --release-dir /absolute/path/to/release
```

It prints the source-file manifests and the exact SQL alongside each result.
For the repository and Dueltracks1 attachments examined here:

| Printed query | Repository | Dueltracks1 |
|---------------|------------|-------------|
| Batch duplicate identities and payload variants: raw event rows | 420,962 | 182,343 |
| Same query: event identities | 338,204 | 182,343 |
| Human adjacent accepted starts: explicit R2L → L2R links | 1,170 | 519 |
| Same query: explicit L2R → R2L links | 949 | 412 |

The repository repetitions reflect schema-upgrade exports; the report retains raw
variants and uses the newest export schema per identity. These are observed
accepted adjacent links, not independent duel outcomes or proof of a complete
three-attack technique. The learned-snapshot overlap query finds 13,250 shared
sequence keys: 13,147 unchanged aggregates and 103 changed aggregates. Summing
both snapshots would double-count shared learning evidence. Use the printed
provenance and animation-coverage queries before trying to reconstruct swing
phase or comparing capture revisions.

The accepted-triple query also finds staff R2L → L2R → R2L windows with both
continuations explicitly linked (446 repository / 247 release), and staff
L2R → R2L → L2R windows (398 / 213). These overlapping windows support the
alternating recipes' frequency priors; they do not establish player intention,
independent trials, causality, or superior damage per second. The inventory
checks internal part gaps, not trailing completeness: only an exporter manifest
could establish that no final part was omitted.

The same command now prints **Saber close-range input ownership and lateral bias**
and **Released human directional priors**. In the examined release, bot-owned
grounded close-range attack samples had no movement input in 263/2,087 samples,
versus 262/9,096 human samples. Bot right/left input counts were 902/888: this
capture does not demonstrate a global rightward bias. Samples are not independent
frames or duel outcomes. New chain entries discard the previous chain's strafe
side, while idle footing refreshes changed approach commands even inside 100 units.

Directional priors use confirmed `swing_damage` joined to an accepted start by
batch, duel, participant, opponent, actual move and captured start timestamp.
The printed SQL separates mode and both stances and requires grounded range under
128 units with no self defense/recovery. For example, released human full-force
staff-versus-yellow vertical starts had 6/16 confirmed hits, versus 3/16 for
TL2BR. These are limited observational samples, not causal comparisons. The
bounded single-direction priors only nudge compatible recipe weights; they do not
claim complete-recipe effectiveness or derive saber direction from generic
`swing` tokens. Missing hit records are not proof of misses, and repository and
release snapshots remain separate.

### Arcade round admission

While level 1 is waiting for players (including its join countdown), one managed
first-round opponent is already in the arena. Deaths in that waiting state use
normal bot respawning, not round elimination. Round start keeps that opponent
and refreshes its spawn/resources, adding opponents for additional humans as
needed. This does not change Arcade's existing opponent skill progression.
Managed opponents join without a fake-client-specific delay.
Unmanaged spectator bots are left alone by waiting and round cleanup.

Players join the level 1 queue with `/team free`; an active round admits them
at the next round. The first queued player starts a seven-second wait, with a
five-second public countdown inviting other players to join. If everyone leaves,
the wait is cancelled. A queued player already occupies a `g_maxGameClients` slot,
including during promotion. Abandoned rounds are cleared even if opponent bots
remain. The game-over delay completes before another round can start. If no
opponent bot spawns, Arcade keeps the queue and reports the failure; check bot
configuration and the server logs. Managed opponents are looked up using their
full bot-definition names, including color codes, rather than cleaned display
names. Rejected bot connections log the reason and release their client slot.

Arcade match scores remain individual. A multiplayer run saves one leaderboard
entry with teammates ordered by descending final score, followed by their scores
in the same order (for example `void-jundon-iceman 30000-25000-20000`).
Runs rank by the leading player's score, not a sum that rewards larger teams;
kills are the team's total. Guests are saved under their cleaned display names
(up to 15 characters); names are not authenticated and can be changed or impersonated.
Solo entries and older records remain readable. Round/final score snapshots
include participants and queued players, not unrelated spectators.

### Profile menu deployment

The Profile item in `ui/jamp/ingame.menu` is hidden only for Siege (`7`), where
Objectives occupies its slot. Arcade (`10`), Jedi-v-Merc (`11`), JOM (`12`),
and CTF+Classes (`13`)
should retain Profile. The UI now refreshes `ui_about_gametype` directly from
`CS_SERVERINFO` whenever current server information is refreshed, including before
opening the in-game menu, rather than relying solely on a previous cgame update.
Unavailable server information leaves the existing value unchanged.

Deploy the matching client UI module and CMake's `japro-assets.pk3`, not only the
server game module. Clients that ship their own UI module and menus (for example
the base Android client) never load these menus, so the Profile button can be
missing there. As a fallback, `/ui_openprofile` (TaystJK UI) or
`/ui_openmenu ingame_player` opens the profile menu directly, and players in
Arcade, JvM and JoM are told about it when they join.
A server-only update cannot replace menus on an independently installed Android
client. The refresh guards against stale state; it does not prove that stale
state, rather than an overriding client asset, caused a particular screenshot.

The `ui_profile` unit tests check both Profile entry points, the in-game menu
manifest, Apply/Join actions, and the JvM red/blue versus Arcade/JoM free-join
visibility rules. Build `uix86_64` (or the platform's UI target) and `Assets`
together; the PK3 must contain the same `ui/jampingame.txt`,
`ui/jamp/ingame.menu`, `ui/jamp/ingame_player.menu`, and
`ui/jamp/ingame_playerforce.menu` as the source checkout.
These are static checks, not a reproduction of missing buttons on a live client.
If Profile is still missing with those artifacts installed, capture the client's
`path`, `fs_game`, and `ui_about_gametype` output with the menu open and check for
overriding menu files. In each mode, manually verify both Profile entry points,
changing a model/name, Apply, and joining from spectator. JvM is a team mode;
its red/blue choices must not be hidden merely because JoM is a class mode too.

**Base and third-party clients.** Stock JKA and EternalJK menus show Profile only
for `g_gametype` 0-6 and 8, so they hide it in Arcade, JvM, JoM and CTF+Classes.
The server now sends those clients their own copy of `CS_SERVERINFO` with a stock
gametype (`JVM_LegacyClientGametype`): Arcade and JoM as FFA (`0`), JvM as Team
(`6`), CTF+Classes as CTF (`8`). The copy also carries the real mode in
`tjk_gametype`. It is re-sent after every serverinfo change and twice after
`ClientBegin`, and only the in-game display changes; server rules still use the
real gametype. Scoreboards and HUDs on those clients show the stock mode.

| `g_legacyGametypeInfo` | Who gets the stock gametype |
|---|---|
| `0` | Nobody |
| `1` (default) | All clients that do not send `tjk_client`, including base JKA, EternalJK, JAPro and older TaystJK builds |
| `2` | Same as `1` (retained for existing configurations) |

TaystJK clients send the `tjk_client` userinfo key and read `tjk_gametype`. Their UI
also repairs gametype-based visibility and enable/disable gates on both Profile
entry points outside Siege when the in-game menu opens. Other cvar gates, such as
account/login restrictions, remain unchanged. Deploy the matching UI module for
this repair; server compatibility alone cannot update a separately installed UI.

Saber combat verification:
- Enable `g_newBotAI 1` to exercise the shared technique controller; the legacy StandardBotAI fallback is unchanged.
- Validate saber-only duels separately from full-force and arcade matches. Human techniques guide contextual attack and escape choices, not blind replay of recorded commands.
- With `bot_fanbias 0`, bots should still issue primary attacks, start real swings, and link legal transitions. Compare against `bot_fanbias 100` with the same stance and skill: horizontal L2R/R2L frequency and phase-coordinated yaw should increase, not merely the number of vertical attacks.
- Saber footwork (dueltracks3/jundon): fresh swings start when the predicted peak range is within 70u, or 70–100u while closing faster than ~150u/s; beyond ~130u bots keep stepping in. Yellow and staff alternate R2L/L2R (R2L opens ~54% of chains; an L2R→R2L link is taken about two-thirds as often as R2L→L2R unless the chain is landing hits) and use T2B only as a finisher. An unchained swing that did not land ends with a ~200ms sidestep-back. Against an enemy swing within 130u bots advance about 65% of the time and dodge back/aside otherwise, and may counter-swing 100–350ms into the enemy swing when inside 90u.
- Backward/lateral jumping exits should avoid unsafe terrain and return to engagement after landing; saber-only bots cannot heal by waiting.
- Compare primary input requests with accepted swing starts and damaging swings. Define chain frequency as accepted linked swings divided by all accepted swings (count each swing once), and compare damage per second within the same duel mode and stance.
- Capture version 8 grows event storage on demand, up to 8,192 records per participant, instead of stopping at 128. At the bound (or after a growth allocation failure), compaction prioritizes damage/knockdown events, preserves the opening record and recent tail, and samples older records. Capture continues through later exchanges; it is not unlimited or lossless.
- Participant exports expose `event_total`, `event_retained`, `event_dropped`, `event_critical_dropped`, `event_compactions` and `event_allocation_failures`. Event indices remain monotonic across compaction, so gaps identify missing records. Any capture loss disables outcome/sequence ranking for that participant: attack quality becomes `unknown` and good/bad sequence coaching is withheld. Do not compute complete-match event rates from compacted samples. Aggregate damage/force totals remain independent of retained events. Migrated old records have unknown coverage counters (`-1`), and old version-7 recordings remain truncated at their original limit.
- Confirm the deployed build with fresh `capture_revision` values before comparing results. Old rows can be re-exported by a newer build without acquiring movement measurements or proving that build was deployed.
- Compare defense resets separately from ordinary retreats: measure damage taken after a broken parry, whether the bot leaves immediate swing reach, and whether its next entry happens after recovery rather than while the opponent is still following up.
- Verify pursuit during offset aim with world-space displacement, not `forwardmove` alone. Local movement commands can change when the view turns even though the intended path stays the same. Starts and transitions must still preserve the movement inputs that select the accepted swing.
- Test poke and wiggle separately: counter-yaw should improve early contact; alternating yaw/pitch should be evaluated by repeated contact and net damage, not by visual oscillation or the largest recorded sweep.
- Test throw routing against guarded opponents near walls and under low ceilings, with both throw levels 2 and 3. Check the actual view-trace endpoint and saber route; a successful wide release alone does not prove that the saber passed behind the block.
- Use matched stance, skill, map, opponent and duel mode for baseline comparisons. Record first-hit timing, damage per accepted swing, recovery damage, safe re-entry and throw hit rate; do not combine duplicate damage summaries or treat aggregate sequence samples as independent duels.

Technique evidence and limitations:
- The technique catalog adds twelve three-attack recipes without changing persisted
  action-token IDs. Family diagnostics `6` through `17` identify recipe IDs `0`
  through `11`; original family IDs `0` through `5` keep their meaning. The first
  two recipes use the observed alternating-horizontal pattern, not a claim of
  demonstrated complete three-hit combos:

  | Recipe | Requested accepted-move sequence | Evidence status |
  |--------|----------------------------------|-----------------|
  | 0 | R2L → L2R → R2L | Alternating-horizontal prior |
  | 1 | L2R → R2L → L2R | Alternating-horizontal prior |
  | 2 | R2L → L2R → T2B | Experimental |
  | 3 | L2R → R2L → T2B | Experimental |
  | 4 | TL2BR → R2L → L2R | Experimental |
  | 5 | TR2BL → L2R → R2L | Experimental |
  | 6 | R2L → TL2BR → T2B | Experimental |
  | 7 | L2R → TR2BL → T2B | Experimental |
  | 8 | T2B → R2L → L2R | Experimental |
  | 9 | T2B → L2R → R2L | Experimental |
  | 10 | TL2BR → T2B → R2L | Experimental |
  | 11 | TR2BL → T2B → L2R | Experimental |

  These are ordinary attack selections, not forced engine transitions. Only
  accepted matching moves advance a recipe's execution evidence. Mixed recipes
  have low priors and require an exposed/recovering opponent without immediate
  attack/recent-hurt pressure. Catalog selection is limited to yellow/staff fan
  stances and preserves dedicated counter-entry, finishing, and burst families.
  Recipes cannot override defense recovery or movement
  safety. No telemetry result establishes that all ten experimental recipes
  improve DPS; use matched live comparisons before increasing their weights.
- Recipe execution evidence is a separate map-local cache keyed by exact recipe,
  full safety context, and both stances. Completed matching sequences receive a
  bounded observational outcome window; interrupted or engine-changed attempts
  are discarded rather than scored as successful executions. The existing
  persisted action-token aggregates remain unchanged. Recipe learning does not
  reconstruct fine-grained human motor templates from the coarse `swing` token,
  and its outcome association is not proof that the recipe caused the damage.
  Ordinary between-duel token-cache refreshes retain recipe evidence; map
  initialization and a successful `resetlearningtrack` clear it. Because this
  cache observes controlled bots, `bot_learninghumansonly 1` excludes its
  observations and bonuses. Outcomes use attributed damage within the observed
  pair; environmental, self, or third-party damage invalidates the sample,
  while healing supplies no reward.
- Active wiggle now fades at animation boundaries and its configured delay;
  amplitude remains bounded and depends on the accepted attack axis. Contact
  counter-yaw is range- and skill-scaled independently of wiggle. Neither net
  signed yaw sweep nor a large aim offset proves blade isolation or extra hit
  detection. These remain conservative control curves requiring live validation.
- Sugar Kane's saber-only duel 162 includes L2R at 25.377s, R2L at 25.707s, another L2R at 26.763s, and a recorded 40-damage finishing punish at 26.994s. This supports alternating horizontal pressure and finishing continuation, not a universal instruction to hold attack forever.
- BK's full-force duel 563 includes R2L/L2R/R2L at 10.300s/10.600s/10.900s, two recorded 40-damage successes, then 40 damage taken at 10.950s. Use this as a burst-and-counter-risk example, not a saber-only training outcome. His backward/lateral rising movement in duel 565 at 8.300s supports the escape shape, not unconditional jumping or a guaranteed successful exit.
- Duel 625 (capture version 7, revision `509427374`) confirms accepted bot attacks but records 10 vertical, 8 diagonal and only 1 horizontal swing in the retained prefix. The human used staff while the bot used red stance; their attack timing is not directly interchangeable.
- Historical geometry is event-sampled, and many old rows lack measured swing sweep. Direction/sequence choices are evidence-backed; bounded phase-aware yaw is a controller approximation, not an exact replay or a proven optimal early/extra-damage curve. Validate new yaw trajectories and damage trades in fresh, stance-matched recordings before tuning them.
- The same Sugar Kane yellow-stance sequence has only two geometry samples per interval: approximately -15.8 degrees over 25.377–25.707s and +31.5 degrees over 25.707–25.938s. BK's full-force yellow sequence has seven samples per 300ms interval and approximately -190.6/+238.8 degrees of accumulated yaw. These different shapes are not interchangeable; sparse endpoints cannot establish exact active-blade timing. The initial controller used a conservative 18-degree offset envelope and a 240-degrees/second turn limit. Neither that fallback nor the newer bounded counter-yaw is a replay of BK's large spins.

### Throw clearance and counterpressure controls

Legal saber throws use level 2 for bot skills 1-3 and level 3 above skill 3;
private-duel restrictions and the saber-throw disable bit still apply. Launch
clearance now sweeps the thrown saber's hull from the cached hand position, not
just point rays from the eye. A clear launch lane must settle for 150ms, and
the final emitted aim is checked again before alt-attack reaches the engine.
Normal movement continues while a wall prevents a throw.

The engine steers toward the endpoint of a 4096-unit view ray, not an arbitrary
point beside the opponent. Bypass and interception steering compensate for the saber's
off-axis position; otherwise an apparently correct aim offset can drag it back
through the opponent's front. After a pass, leading a moving target can
deliberately require looking away from the target to send the saber back through
them; movement remains in world space during that turn. Collision checks cover the next 100/400ms steering
interval plus margin, while the intended bypass and cut-through waypoints must
also be clear. A distant wall beyond that interval no longer causes an immediate
recall. Guarded targets try the overhead lane first during the first 450ms, with
checked horizontal fallbacks; exposed targets still get direct interception.
Motion lead uses distance from the flying saber, bounded at 450ms.

A brief loss of sight can preserve a steerable throw for 600ms, or up to 2s
with the observed advantage and Force reserve described above, using
the saber's own position and checked steering rather than aiming at the
unseen opponent's current position. Return state, lethal danger,
illegal powers and blocked flight still override holding. The existing
travel protection also covers a saber heading back through the target after
its first pass; a sticky "passed once" flag no longer cancels that cut-through.
Bounded motor hold extensions (at most 250ms) are no longer discarded by the
older 1400ms completion clamp; their completion cap is 1650ms. These are control
budgets, not measurements of an optimal human throw duration.

Live continuation no longer subtracts the launch reserve from force already
spent. It checks active drain exposure and compares
health/armor and force advantage with the launch snapshot. A visible throw that
has made progress within 1300ms can continue through the older soft timeouts:
levels 2 and 3 are bounded below 5200ms. A worsening health lead
of more than 20 or force lead of more than 30 ends this protection. A pass is
still geometric evidence, not a confirmed hit. A visible, recently progressing
level-2/3 throw can continue under drain threat even if the resource lead has
worsened, up to 5200ms; stalled flight and safety gates still end it. Illegal powers, engine return,
lethal threats, blocked flight and stalled progress remain recall reasons.

Saber-only bots no longer automatically retreat just because an opponent closes
faster than 420 units/second. Their controller can counter point-blank pressure
within 64 units without waiting for a long swing to finish. At 64-120 units,
a late counter is considered 400-700ms after the accepted attack start (not
the earlier windup), only while the opponent is closing. Both require predicted
reach and respect engine readiness, blocked defense and recovery. These are
bounded controller heuristics, not an optimal timing fitted from the recordings.
A legal pressure counter can end an optional grounded retreat,
and successful short chains are not abandoned merely because the opponent
starts attacking. Recovery gaps also receive counter priority. Existing
red/horizontal/poke/wiggle selections remain responsible for the actual attack;
this is not an instruction to trade into every incoming swing.

With bot-performed learning enabled (`bot_learninghumansonly 0`), saber-only
counter trials explore three bounded entry delays or a safe lateral/backward
reposition against an observed swing's
wind-up, active attack, return or transition. Keys separate swing direction,
both stances, chain length, phase, duration, distance and closing-speed bands.
Timing and repositioning explore 20% of eligible human-opponent opportunities;
unattended soak (no connected or connecting human, including spectators) chooses a
least-sampled timing and motor per observed key, breaking ties randomly. When a
human is present, bot-opponent trials retain their soak source but use normal selection.
Human-opponent motor exploration (20%) compares
subtly reduced or normal poke/wiggle, with normal or less forward footing
inside 72 units. Existing recipes receive bounded counter-specific bonuses.
Accepted attacks and actual safe reposition inputs use the next two seconds
of attributed pair damage; outside damage invalidates the observation.
Unaccepted attack requests are not successes.
These are observational trade outcomes, not proof of causation.

`LocalBotCounterV2` stores human-opponent and -5 soak bot-opponent evidence
separately. Human-opponent samples are weighted 4x against a rated human above
1100 Elo, 6x above 1200, and otherwise 2x relative to soak. The rating is the
latest available rated saber Elo at trial start; missing ratings and historical
untiered samples remain at 2x, never inferred from session wins. Raw counts and
net damage remain separate and unweighted in storage. Total soak contribution
per choice is capped at four effective samples.
`LocalBotCounterSkillV1` also stores human-opponent trials by a bounded skill
band: at least three rated saber duels provide Elo, and four session saber duels
can adjust the band by win rate. Sparse or unrated opponents without enough
session results fall back to the aggregate. With at least two matching-band
effective samples, matching evidence biases the human mean without increasing its
total weight against soak;
the band's next assessment uses the updated session and rating.
Mixed-source `LocalBotCounterV1` rows are retained but not used because their
sources cannot be distinguished. The independent map-local saber-only recipe
cache accepts human-opponent results only. `bot_learning 0`,
`bot_learningstrength 0`, and `bot_learninghumansonly 1` disable these
bot-performed trials. Counter evidence is saved even if `bot_dueltracking` is
disabled. `resetSaberSoakLearning` removes only V2 soak counter evidence,
including unsaved soak increments; it preserves human evidence and other
learning. Stop active duels before resetting. `resetlearningtrack` clears the
counter and skill tables, PPK aggregates and all other learned aggregates. These trials never bypass
defense recovery, attack legality or movement safety. `bot_learning_debug 1`
logs each trial's source, swing/phase and range/closing bands, choices, accepted
state and observed net damage.

Idle grounded saber footing can sample an additional safe left/right strafe
according to `bot_strafefrequency` and hold it for `bot_strafeduration`; a miss
retries after 150 ms. Committed
attack selection, defense/recovery and airborne route inputs are not randomized.
Saber-only circle-jump retreats may chain one additional safety-checked hop while
the opponent remains within 250 units, then re-engage.

### Route reactions, lethal hazards and wall grabs

FFA hunting, pursuit and fallback opponent waypoints exclude players in somebody
else's private duel. A bot in a private duel still targets its own partner.

A selected recorded route retains its planned world-space movement while airborne.
Nearby visible opponents can end it on landing rather than letting the bot
immediately start another route. With `bot_route_combathold 0`, legal combat aim/actions may
continue without converting an aim turn into a different jump direction.
The default `1` holds incidental combat during a hop but yields at grounded
combat handoffs and nearby flag threats. Outside a route, traveling carriers and flag attackers retain their
ordinary damage-response rules. Hard movement restrictions still apply.

Lethal-hazard push/pull selection is available without `bot_bully`.
`bot_bully 1` lets it take priority over nonemergency queued attacks; it does not
bypass force costs, power restrictions, target legality, actual aim arcs or
emergency defense. Checked displacement behind the opponent favors push; a
checked hazard between the opponent and bot favors pull. When both powers would
only stun a grounded countering opponent, push is preferred. A hazard behind the
bot also favors a preemptive pull before an enemy push, not a promised pull-over
kill. A hazard is required,
and a wall blocking the displacement invalidates the probe. These short probes
are tactical estimates, not a guarantee of displacement or a kill.

Wall-grab recovery searches for a reachable, safe ledge over the grabbed wall
instead of requiring a floor beneath the rebound over a void. It checks the
rebound arc, ceiling, ledge hull and lethal volumes, releases the wall latch,
then holds legal force jump while steering back toward the ledge. Recovery has
a height target and timeout; without a safe ledge, it does not launch a blind
recovery jump and can fall back toward a recent safe position after releasing.

### Release recheck: throws and saber-only pressure

The following is a bounded historical cohort from capture revision `31c39eb21`,
not a before/after test of the current changes. Download event parts 30-40,
geometry part 8, sessions and participants from the release. With local aliases
`events30.csv` through `events40.csv`, `geometry8.csv`, `sessions.csv` and
`participants.csv`, reproduce every figure below with:

```bash
D=/path/to/downloaded-csvs
python3 scripts/analysis/analyze_dueltrack_combat.py \
  --events "$D"/events{30..40}.csv \
  --geometry "$D"/geometry8.csv --sessions "$D"/sessions.csv \
  --participants "$D"/participants.csv \
  --summary-ids 697 698 699 701 704 711 724 712 715 716 \
  --revision 31c39eb21 --trace-output "$D"/throw-trace.csv
```

The script prints the query definition before each result. It rejects ambiguous
session/revision joins and malformed numbers; missing telemetry remains unknown.
Actual-flight measurements exclude pre-launch frames even when the motor span
started earlier. Geometry must be within 60ms of the command sample.

**Saber-only pressure:** summaries 697, 698, 699, 701, 704, 711 and 724 have
complete bot/human event capture: 110 paired accepted bot swings and 24 human
`counter_success` events. Negative forward input occurred in 2,966/8,042 bot
command samples (36.9%); only 11 of those also had attack pressed. This supports
examining passive back-input behavior, but view-relative back input is not proof
of a world-space retreat. Human attack input included 118 observed runs, 43
lasting at least 500ms; median duration was 315ms and maximum 7,600ms.

Of the 24 human successes, 19 matched an accepted bot swing or its next 1,000ms:
10 occurred during the swing and nine after it ended. Only three were
400-700ms after accepted start, all in summary 704 and all **after** the swing
ended. They do not validate a universal late live-swing counter rule.
Summary 724 contains closer live-swing examples: at 4,150ms, a counter landed
150ms after accepted start at 49.4u; at 18,100ms, one landed after 25ms at
43.7u. Both had self-defense/recovery state 0. Other live counters included
already-recovering or broken-defense actors. These are damage-outcome times,
not the time the human decided to press attack. The controller therefore
preserves successful own chains, prioritizes recovery gaps and permits
engine-ready point-blank aggression rather than fitting a fixed reaction delay.
Exported swing-side labels do not establish red/fan/poke/wiggle animations.

**Full-force throws:** summaries 712, 715 and 716 contain 47 observed human
launches: 21 hits, 16 misses, nine unknown outcomes and one without an end.
They also contain 36 bot launches: 10 hits, 25 misses and one without an end.
Human capture retained only 31.3%, 56.1% and 55.7% of event rows respectively;
these are retained-event counts, not complete match totals or comparable win
rates. Their bot event captures are complete.

| Actual-flight observation | Human hits | Human misses |
|---|---:|---:|
| Launches | 21 | 16 |
| Sampled button windows with endpoints/gaps within 100ms | 18 | 10 |
| Median longest observed alt-attack run | 700ms | 512.5ms |
| Early pitch above horizontal by >5 degrees | 1/21 | 1/15 |
| Saber sampled >24u behind opponent's facing plane | 3/21 | 2/14 |
| Saber sampled >96u above opponent origin | 3/21 | 4/14 |

Unknown measurements are excluded from each denominator. The successful human
flight medians were 1,050ms, 825ms and 512.5ms by duel. A miss in 715 lasted
2,425ms, with an observed 2,300ms alt-attack run: simply holding longer is not
sufficient. In contrast, the 25 bot misses had **zero alt-attack samples out of
678 known actual-flight samples**. This historical command pattern matters
because the engine begins auto-return after 500ms without alt-attack, but does
not prove the current build has the same defect. Bounded hold protection and
final emitted input must remain consistent with steering, force and safety.

Closer geometry alone also fails to classify throws: in 715, median closest
recorded saber/opponent separation was 44.8u for hits and 38.3u for misses.
Human rear/overhead observations above do not support making every throw higher
or longer. Guarded-target bypasses remain conditional and hull-checked; exposed
targets receive direct interception. Enemy defense was exported as 0 at all
selected launches, and force reserves are not push/pull capability flags, so
these rows cannot establish when humans deliberately bypassed an intact guard.

No sampled human throw in these three full-force duels exceeded 150 degrees
of view-to-opponent bearing error. The seven saber-only duels contain 121/3,551
such geometry samples and 36 observed transitions back below 45 degrees, but
those are not thrown-saber isolation episodes. This does not justify copying a
fixed 180-degree spin routine; short lost-sight steering remains a checked,
bounded fallback. Rejected launches, brush collisions and intentional isolation
are not identifiable from these exports. New throw geometry and counter
heuristics still require fresh live-match comparison.

## Tracking export commands

`exportDuelTrack` exports raw duel data as split CSVs. Add `saber` or `force` to
export only that duel mode, or add `summary` to export grouped per-map counts
instead of raw streams. Examples: `exportDuelTrack saber`,
`exportDuelTrack force summary`, and `exportDuelTrack summary`. An optional
prefix can be supplied; `-timestamped` preserves earlier exports and `-stable`
uses reusable filenames. Mode-specific exports include matching duel children
and compatible learned-sequence/evidence rows.

`exportDuelTrack -priority` creates separate `priority_`-prefixed files without
deleting recorded data. For human-versus-bot duels, it excludes humans with
at least three rated duels in the same mode whose latest available rating is
below 1100. This is the current rating, not a skill snapshot at capture time;
unrated or insufficiently rated humans, human-versus-human duels and bot-only
duels remain included. `-minelo N` changes the threshold (0 disables this
rating exclusion), and `-exclude identity` also excludes that exact account,
`user:` key or IP key only when playing a bot. For example,
`exportDuelTrack saber -priority -exclude iceman -minelo 1100`.

Priority exports omit `command_sample` rows and their matching geometry to
reduce size; use `-fullcommands` for frame-level movement and aim analysis.
Unassociated chat is omitted. `-after ID` selects summary IDs strictly greater
than ID for incremental exports; IDs are local to the database and must not be
used across resets or imports. Evidence and motor rows follow the selected
sessions, and the duel aggregate is recomputed from them. Learned-sequence
aggregates are global (or mode-filtered), not restricted to selected sessions.
The accompanying `manifest.csv` records the filter, capture drops, export
status and expected filenames and row counts for every part. Upload all listed
parts and the manifest; a complete export does not imply complete capture.
Use `-timestamped` to avoid overwriting an earlier priority export.

`exportTrackSummary` combines compact duel, strafe, learning and objective
counts in one CSV. Use it before requesting large raw exports to identify which
mode, map or dataset needs deeper analysis.

## Learned Sequences

At the end of every tracked duel, each participant's events are broken into short sequences of 2–4 tokens: the opponent's move (or `idle` when the participant acted on their own), the participant's response within 700ms, then up to two follow-ups within 1s. Tokens are `push`, `pull`, `grip`, `drain`, `throw`, `swing`, `kick`, `jump`, `knockdown`. Repeated holds of the same power within 400ms are merged; swings are not merged, so fan chains count as chains.

This sequence learner is not live aim learning: it learns coarse action-token choices and their outcomes, not human view angles, mouse movement, or button-by-button combat playback. Version-14 motor evidence is a separate dataset and supplies bounded timing/rate preferences; it does not turn sequence tokens into an aim model.

Uploading CSVs to a release does not train a running server or replace its
compiled baseline. These files supply offline analysis; live preferences come
from the server's tracking database and the compiled fallback. The throw
steering and counterpressure corrections above are controller changes, not a
new neural aim model or an automatic replay of the release recordings.

- Context key: HP+armor and force buckets (four each) for both sides, range bucket (<128u, <384u, beyond) and stance at the start of the sequence, so similar (not identical) HP/AP/FP/range snapshots already share a key. When the exact key has fewer than `bot_learningminsamples` samples, contexts up to two bucket steps away in HP+armor/force (same range, stances and safety dimensions) are pooled with weight 0.5 per step (1 step 0.5, 2 steps 0.25). A coarse key drops health buckets but retains both force buckets, range, stances and safety dimensions.
- Outcome: net damage (dealt − taken) over the 2s after the response, plus whether the participant won the duel.
- Storage: `LocalBotLearnedSequence` in `dueltracks.db`, keyed by source kind (human/bot), skill band (human, bot 1–3, 4–5, 6–7, 8–10), context and token sequence. Rows accumulate samples, wins, net damage and response time. `resetdueltrack` preserves these aggregates, `LocalBotLearnedEvidence` and version-14 `LocalBotLearnedMotor`; only `resetlearningtrack` clears learning. A learning reset also prevents re-extraction from retained raw motor streams.
- Map load: rows are loaded into memory, filtered by `bot_learninghumansonly` (bot rows are weighted ×0.25). Each context/response gets a confidence-weighted score based mainly on net damage; wins only count relative to the source's usual win rate (humans win most tracked duels, so a raw win rate would inflate every human row). With few samples the score is pulled towards zero, and the learned bonus only approaches its ±30 cap once a context has many samples (half strength at 20).
- Server command `botlearn` (or `botlearn print [lines]`) prints learned responses without a map restart. Finished duels mark the cache for automatic refresh between duels; `botlearn reload` also defers if a duel is active, so weights do not change halfway through an exchange.
- In game: the same lookup feeds force reactions, combo follow-ups (e.g. pull→kick), the saber-throw decision and fan entry. The technique controller consults capped initiative/counter/chain preferences at selection boundaries and records the bonus when its requested attack is accepted. Learned preferences never override legal-action, movement-safety or defense-recovery gates.
- New contexts separate saber-only from full-force duels and retain defensive, recovery, airborne and self-footing dimensions through exact, neighboring and coarse lookup. Footing distinguishes still, advance, retreat and lateral movement using the actor's own horizontal velocity toward the opponent, not relative closing speed. Legacy aggregates remain exportable but lack these dimensions and do not influence the new contexts. Fresh compatible recordings must reach the sample threshold; old CSV aggregates alone do not supply motor imitation.
- `LocalBotLearnedEvidence` preserves each extracted example's duel, participant, action index, outcome window, recording version/revision, extraction time and session ID. Match session ID plus summary ID when using archived recordings: summary IDs alone can be reused after a duel reset. Existing evidence receives its session from retained events, or a `legacy:<summary_id>` marker if unavailable. Deleted raw recordings cannot be reconstructed from evidence alone. Use examples behind aggregate scores rather than infer build-to-build improvement from an aggregate's latest `capture_version`.

### Baked baseline (`bot_learningbaseline`)

The last compatible export (`dueltrack_learned.csv`, 2,418 samples from 67 duels) is compiled into `BotLearn_FindBaseline` in `codemp/game/g_bot_learning.h`, using the same source weighting and baseline-relative win scoring as the live cache. Strongest kept entries:

| Mode | Sequence | Effect |
|------|----------|--------|
| Saber-only | idle → swing (→ swing) | Strong bonus: opening fan chains (+15 net damage/sample, 93% human wins) |
| Saber-only | swing → swing → swing | Bonus: continuing a fan chain after a swing exchange |
| Full force | idle → throw (→ pull), drain → throw → pull | Bonus: throw commitment with pull follow-up |
| Full force | drain → pull/jump, idle → pull → jump | Bonus |
| Full force | pull → drain, throw → drain, grip → drain | Penalty: draining after control/throw lost exchanges |
| Full force | throw → swing → swing, swing → swing, swing → jump | Penalty |

Through `G_BotLearnBonus` the baseline reaches fan entry (saber-only fan chains need `bot_fanbias` > 0 below level 8), force reactions, combo follow-ups and throw decisions. New recordings override it once a context reaches `bot_learningminsamples`.

### Recent exported learning: interpretation

The historical `dueltrack_learned.csv` used for the baked-baseline analysis contained 13,250 aggregate rows, but only 2,311 rows (2,418 samples) satisfied the current safety/footing compatibility filter. Those samples comprised 1,336 human examples and 1,082 bot examples. Most exact sequences were sparse: the most sampled compatible row had only five samples. Neighbor/coarse pooling can supply confidence, but must retain safety dimensions. This obsolete CSV has been removed from source control; the compiled baseline remains.

| Response | Human samples / mean net damage | Bot samples / mean net damage |
|----------|---------------------------------|-------------------------------|
| Throw | 164 / +14.36 | 251 / +7.20 |
| Pull | 152 / +5.00 | 173 / +6.02 |
| Swing | 374 / +5.30 | 176 / +1.91 |
| Drain | 281 / -0.61 | 362 / -5.20 |
| Grip | 71 / -2.61 | 54 / +5.81 |

These descriptive totals pool unlike contexts and overlapping outcome windows; they are neither causal action scores nor isolated damage from the named move. They suggest investigating throw execution and whether bots overcommit to drain, not globally disabling drain or maximizing throws.

One compatible human throw→pull row against a knocked-down opponent has three samples and +63 total net damage; a bot row has four samples and +98 but no duel wins. Conversely, a human pull→grip row has four wins yet -71 net damage. The learner therefore uses local damage plus baseline-relative wins instead of treating victory as proof every move was good. This supports testing built-in throw commitment and timely pull follow-ups while preserving force budgets and drain-lock opportunities.

Current action learning can favor a throw or follow-up; it does not fit a continuous steering trajectory or derive an optimal alt-attack hold duration from those aggregate rows. Check current event/geometry samples and actual saber/view-trace positions for above/behind routes. A long `throw_start`→`throw_end` interval includes return flight and cannot alone demonstrate a long held throw or a successful block bypass.

New bot hold/recall decisions use existing duel decision events: `amount` is elapsed throw milliseconds and the note is `st:H|R:<reason>:p<phase>:x<passed>:h<heading>`. `H` means hold, `R` recall; phase, actual pass detection and target-heading status explain the decision. Transitions are recorded immediately and unchanged samples are throttled to 250ms. These are diagnostic annotations, not extra learning actions; use them alongside human input/geometry samples to investigate premature recalls without counting return flight as held time.

Duel capture version 9:
- `throw_start` is logged when a saber throw is released: amount = 2D distance to the opponent at release. In version 9, `throw_yaw_offset` uses saber flight direction when available and can be reused on subsequent rows; it is not a continuous camera-steering measurement. (Older builds required a saber state the engine never set at release, so no `throw_start` rows were exported.) `throw_end` is logged when the saber is back in hand: amount = damage the throw dealt in flight, note `hit` or `miss`. The interval includes return flight and is not necessarily the duration of held alt attack.
- `dodge` is logged for the defender when an enemy swing ends within close range without damaging them (note `air`, `blocked` or `evaded`).
- Knockdown notes record `knockdown_by_opponent` or `knockdown_self`, and the damage attacker key identifies who caused it.
- Duel winners no longer get `low_force` as their primary issue for deliberately spending force.
- `force` events whose power could only be guessed from the selected power (force lost to an enemy drain, or the cost of a saber throw) carry the note `selected_fallback`. Leaving the ground with jump held and upward velocity is noted `jump` instead of `airborne`. Learning ignores both guessed force spends and non-jump launches, so victims are not credited with actions they never took.
- `LocalDuelTrackAggregate` rows carry `capture_version` and `capture_revision` of the latest update (aggregate export format 3).

Current duel capture (version 14):
- Every resolved Pmove command in an active tracked duel adds `command_sample`, including idle commands. Actual post-Pmove yaw/pitch, command duration, buttons and movement preserve observed hold/release timing. `span_start`/`span_end` correlate saber, flight and force windows. Recording remains bounded by the existing event budget; dropped streams never become motor-learning evidence.
- Bounded attack/throw/recovery windows also retain the older `attack_sample` events at a minimum 50ms interval (limited by server frame cadence). Samples are low-priority during compaction; damage and defensive transitions retain higher priority.
- `LocalBotLearnedMotor` stores complete human timing/rate examples with individual provenance, exported as `dueltrack_learned_motor.csv`. Confidence-gated aggregate profiles can extend throw completion by at most 250ms and adjust throw/saber aim rates by bounded amounts. They do not replay arbitrary keys or override legality, recovery, force or movement safety. Old release aggregates cannot fabricate these profiles; sufficient new version-14 human recordings are required.
- Event telemetry adds self/opponent pitch, target-relative yaw/pitch errors, saber position when valid and the live view-trace endpoint. Historical release-offset and cumulative-sweep fields retain their meanings.
- Saber defense is classified separately from absorb/protect buffs: none, ordinary parry, attack bounce, broken parry, knockdown or lost saber. Raw `saberBlocked` is also exported, and normal return-animation recovery is separate.
- Self/opponent footing identifies actual movement independently of the legacy relative-speed label. It is an execution context, not proof of deliberate movement intent.
- `torso_anim` and `torso_timer`, alongside accepted attack elapsed time, align samples with engine animation/recovery. Historical missing animation fields are `-1`; a full normalized animation curve cannot be reconstructed from these fields alone.
- `decision` records identify the accepted controller action and its learned context, stimulus, response, follow-up and applied bonus. Missing historical decisions remain unknown rather than appearing to be zero-bonus choices.

Interpreting historical recordings:
- `yaw_delta` compares the participants' facing directions, not aim against the bearing to the opponent.
- `yaw_sweep` is accumulated signed rotation since swing start. Opposing rotations can cancel; this field alone cannot establish wiggle frequency or sustained saber contact.
- `radial_speed` is relative closing speed, including both participants' velocities. It cannot by itself establish which participant deliberately advanced.
- Event-sampled geometry cannot establish continuous pitch motion, a throw's overhead/rear path, or the steering trace endpoint when those fields were not captured. Do not treat successful damage as proof of a particular bypass technique.
- Learned rows are cumulative sequence samples. `wins` describes the containing duel's outcome, not an independent action success; `avg_response_ms = 0` with stimulus `idle` means initiative, not zero reaction latency.

Public teaching annotations:
- Enable `bot_learninglog 1` before a demonstration session. `exportDuelTrack` includes `public_chat` records in its existing events CSV; no separate chat file is needed.
- Active participants' messages link to their tracked duel when it is persisted. Messages from the same participant within 15s of completion can be marked `recent_inferred`; spectators and unmatched messages remain session annotations instead of being assigned to another participant's duel.
- Chat rows include bounded full text, speaker type, map/session timing and association metadata. Public tutorial broadcasts are bot annotations; private tutorial tells are not recorded.
- Chat is excluded from combat sequence scoring. Review a human explanation against the associated combat window before treating it as a correction; the engine does not interpret arbitrary chat as commands or trusted training labels.

Tutorial history is stored independently in `LocalBotTutorialV1` and
`LocalBotTutorialPatternV1`. Raw duel and learning resets preserve it. New
identities can import up to 100 recent version-14-or-newer captures only when
stored events and explicit diagnostics prove completeness. Existing history is
not backfilled without a safe double-counting boundary. Pattern messages report
recorded occurrence and distinct-duel counts, not inferred causes: force falling
during a power before low-force damage, drain followed by damage, knockdown
followed by damage, straight approaches during hits and saber-recovery reentry.
The same pattern waits four coaching opportunities before repeating. General
force-bar and binding lessons do not require push/pull; named-power techniques
require their relevant power. Guest IP hashes are existing unsalted 32-bit
pseudonyms: shared addresses and collisions can share history, and changing an
address can lose it. They are not proof of a person's identity.

Full-force personalized coaching also retains recognized action sequences in
`LocalBotTutorialSequenceV3`, with transactional duel receipts preventing
duplicate sequence counts. Repeated combo outcomes include each player's signed
HP, AP and FP changes and attributed damage dealt/taken. These are bounded
exchange measurements: an FP decrease is not automatically the cost of the
named power, and regeneration or enemy drain can alter it. Sequence-specific
resource evidence takes priority over stock lessons; full-force coaching does
not fall back to the older standalone saber-entry/recovery diagnoses. Exact supported sequences,
window timing, confidence thresholds and emitted templates are in
`docs/tutorial-sequence-evidence.md`. The tutorial tables are independent of
raw duel and combat-learning resets.

Group C adds 100 personalized messages selected from interleaved actions by both
duel participants, retained in `LocalBotTutorialChainV1`. It requires complete
paired captures, at least two offensive actions per side, three observations
of the same exact ordered chain and matching outcomes in two distinct duels.
Recovery reminders use power usability captured at the attack, not merely the
player's loadout after respawn. Other themes cover Force deficits, bad exchanges
with PK/PTK/GK or saber replies, and repeated positive bot exchanges in human
wins. The bot does not claim it proved prediction, a causal Drainlock or a
counterfactual successful counter. Historical release measurements and a
reproducible analysis script are described in `docs/tutorial-sequence-evidence.md`.

#### Personalized tutorial capture settings

Use `bot_dueltracking 1` to collect duel events and `bot_dueltracking_geometry 2`
for the fullest positional/resource context (`1` captures selected combat events).
Use `bot_tutorial 1` for private coaching or `2` for public coaching, with
`bot_nochat 0` to permit delivery. Tutorial history can accumulate while
`bot_tutorial` is off; turning coaching on does not reconstruct missing events.
Commands are recorded automatically during eligible tracked duels; there is no
separate command-recording cvar. Complete captures, at least 10 events and 12
seconds, and the multi-duel evidence gates still apply. Logged-in accounts use
their tracking identity; guests use the existing IP hash.

`bot_learning`, `bot_learningstrength`, `bot_learninghumansonly` and
`bot_learningminsamples` control bot combat preferences, not personalized
tutorial capture. `bot_learninglog` records public chat only and is not required.
`bot_forcepowers 1` enables bot force actions, while `g_forcePowerDisable` controls
power legality; neither is a switch for tutorial recording. Lessons must match
the duel's power availability and current costs, not assume every server uses
the same damage/force settings.

Recommended data: record duels against bots at skill 6+ so the skill gradient can be checked against data; the dueltracks2 set had no bots above skill 5.

Saber-only data: 392 of the 397 duels in the dueltracks3 upload were force-enabled, so saber-only footwork (swing start window, sidestep-back, advance/dodge split, counter-swing timing) is currently tuned from force-duel saber exchanges. To tune saber-only behaviour separately, record dedicated saber-only duels (force powers disabled for the duel) against humans and bots at skill 6+ in each stance, ideally a few dozen per stance, and export them with `exportDuelTrack` so the saber-only subset can be compared with the full-force set.

## Skill Tuning (Debug)

| Cvar | Default | Description |
|------|---------|-------------|
| `bot_s1` | `16` | Skill parameter 1. |
| `bot_s2` | `24` | Skill parameter 2. |
| `bot_s3` | `48` | Skill parameter 3. |
| `bot_s4` | `0.5` | Skill parameter 4. |
| `bot_s5` | `0` | Skill parameter 5. |
| `bot_s6` | `64` | Skill parameter 6. |

## Dependency Graph

```
g_newBotAI (master switch)
  |
  +-- g_flipKick (required for flipkick/PTK)
  |
  +-- Targeting
  |     +-- g_newBotAITarget
  |     +-- bot_targetdistance
  |     +-- bot_target_timeout
  |     +-- bot_lowhangingfruitHP / bot_lowhanginfruitDistance
  |
  +-- Aggression Core
  |     +-- bot_aggressionbias (base)
  |     +-- bot_flagaggressionbias (base override while carrying a flag)
  |     +-- bot_healthbias (health modifier)
  |     +-- bot_forcebias (force modifier)
  |     +-- .jkb hatelevel (personality modifier)
  |     |
  |     +-- Consumed by:
  |           +-- bot_saberthrowbias --> saber throw weight
  |           +-- bot_gripkickbias --> grip initiation weight
  |           +-- Legacy fan hold/dwell/yaw controls --> legacy fan-chain patterns only
  |           +-- bot_drainbias --> drain hold duration; health recovery weight
  |           +-- bot_antidrainbias --> anti-drain priority
  |           +-- bot_lightningbias + bot_lightningdistance --> lightning
  |           +-- bot_ptk_aggressionbias + bot_ptk_fpdifference + bot_ptk_hpdifference --> PTK
  |           +-- Retreat thresholds (health/distance)
  |           +-- Saber throw defense break (pull vs push)
  |
  +-- Shared Saber Techniques
  |     +-- bot_fanbias --> coordinated horizontal family weight (not attack permission)
  |     +-- bot_mistakebias + skill --> contextual timing/positioning choices
  |     +-- Accepted animation + final input ownership --> selection, pressure and bounded yaw
  |     +-- Live movement safety + engine/force/navigation priority --> legal inputs
  |
  +-- Aim & Response
  |     +-- bot_aimspeed
  |     +-- bot_delay / bot_delayresponsetime / bot_responseTimeDelay
  |
  +-- Movement
  |     +-- bot_strafefrequency / bot_strafeduration
  |     +-- bot_strafejumps
  |     +-- bot_hopfrequency
  |     +-- bot_navigation
  |     +-- bot_waypointskip
  |     +-- bot_redirectcooldown
  |
  +-- Gripkick
  |     +-- bot_gripkickdwell
  |     +-- bot_bully
  |
  +-- Misc
        +-- bot_nochat, bot_forcepowers, bot_maxbots, etc.
```

## Jedi vs Merc / Jedi or Merc

`g_gametype 11` (`jvm`) is team deathmatch: **Red Jedi/Tanks, Blue Mercs**.
`g_gametype 12` (`jom`) is free-for-all: Jedi, Merc and Tank are loadout
classes, not teams. Everyone else is an enemy, spawning and scores are individual.
CTF (8), CTY (9) and Arcade (10) retain their IDs and rules.

In JoM, use `/class jedi`, `/class merc`, or `/class tank` (also `/team jedi|merc|tank`,
or `/team 1`, `/team 2`, `/team 3` for Jedi, Merc, Tank; `/class 1|2|3` works too). `/team free`
and `/team spectator` behave as in FFA. JoM is not a team game: the server sends no team scores.
Clients running an older cgame that treats every gametype from 6 up as a team game will still
draw team scores; deploy the cgame from this repo.
Changing class kills and respawns an active player, has a five-second cooldown,
and is forbidden during private duels. Spectators select their next spawn's class.
Class persists across reconnects/map restarts and is replicated without changing
the player-state layout. Bots default to a mix of JoM classes; `class` userinfo
can select Merc or Tank. In JvM, Blue always uses Merc; Red can select Jedi or Tank.

### CTF+Classes (`g_gametype 13`, `ctfc`)

CTF+Classes is Capture the Flag with the Jedi, Merc and Tank classes. Flags, captures,
`capturelimit`, team spawns and the CTF bot logic all work as in CTF (8). The class rules,
loadouts and `merc_*` / `tank_*` cvars work as in JvM/JoM. Any class can join either team
and carry a flag. It uses CTF maps: entities tagged `gametype "ctf"` spawn unless they are
tagged `ctfc` specifically.

- `/team <red|blue|1|2> <jedi|merc|tank|1|2|3>` joins a team with a class, for example
  `/team blue merc` or `/team 2 2`.
- `/team red` keeps your current class.
- `/team merc` or `/class merc` changes class on your current team. As in JoM, a class change
  kills and respawns you and has a five-second cooldown.
- Bots get a mix of classes; the `class` userinfo key can select one.
- Joins are announced as "<name> joined the Red team as a Merc".

On their first `ClientBegin` in JvM, JoM or CTF+Classes, players get a console print with the
join commands for that mode.

Stock or third-party cgames only know gametypes 0–9 and show "Unknown Gametype" on the
loading screen. For Arcade, JvM, JoM and CTF+Classes, the server therefore appends the mode
name to the map message (`CS_MESSAGE`, for example "Bespin Streets - CTF+Classes"), which every
cgame draws. This repo's cgame skips its own duplicate gametype line in that case.

| Cvar | Default | Meaning (only in JvM/JoM/CTF+Classes) |
|---|---:|---|
| `g_jediVmerc` | 0 | Legacy JA "Jedi vs Merc" modifiers for non-JvM gametypes (latched). In JvM/JoM the class rules below replace these bonuses instead of stacking. |
| `merc_startingweapons` | 102384 | Merc spawn weapons, same bit layout as `g_startingWeapons` (bit = 1 << weapon number). The default is bryar pistol, E-11 blaster, disruptor, bowcaster, repeater, DEMP2, flechette, rocket launcher, concussion rifle and old bryar pistol, i.e. every gun but no stun baton, thermal detonators, trip mines or det packs. The saber bit is always removed, melee is always added, `g_weaponDisable` still applies and ammo is filled for every weapon owned. |
| `merc_startingitems` | 0 | Merc spawn holdable items, same bit layout as `g_startingItems` (bit = 1 << holdable number). Medpacs are never given (Mercs heal only from pickups). |
| `g_mercforceregentime` | 200 | Merc Force-energy regeneration interval, milliseconds (minimum 1). |
| `merc_grapple` / `jedi_grapple` | 1 | Allow Merc / Tank grapple (`+grapple`), independent of legacy `g_allowGrapple`. |
| `merc_grappleFPscale` / `jedi_grappleFPscale` | 10 | Merc / Tank Force points/second while the hook exists; fractional drain is accumulated across frames/releases. Clamped 0–1000. Depletion releases the real hook. |
| `jedi_forceregentime` | -1 | Tank Force regeneration interval in milliseconds; -1 retains the normal interval, otherwise minimum 1. Mercs use `g_mercforceregentime`. |
| `merc_gripkickreduction` | 0 | Fraction of actual Force Grip and flipkick damage resisted by Mercs, clamped 0–1. Does not reduce lightning, punches or ordinary saber kicks. |
| `merc_nerfdrain` | 0.5 | Fraction of Force Drain health gain removed when the drained player is a Merc (JvM, JoM and CTF+Classes), clamped 0–1. The Merc still loses the full health/force amount; only the drainer's heal is reduced. |
| `merc_forcejumplevel` / `jedi_forcejumplevel` | 1 | Merc / Tank Force Jump rank, clamped 0–3 and replicated for prediction. If Jump is globally disabled, positive ranks are capped at 1 (the normal basic-jump exception); rank 0 stays disabled. |
| `merc_botfloodprotect` | 100 | Minimum milliseconds between Merc bot primary/alternate gun attack commands, clamped 0–2000; all bot AI paths share the final command gate. Melee and saber attacks are not throttled. |
| `merc_flipkick` | 1 | Merc flipkick permission, replicated for shared movement prediction; rank-1 Mercs can front-flipkick. No duplicate `g_mercflipkick` cvar. |
| `merc_countergrip` | 1 | Allow Merc primary/alternate gun fire while gripped. Only grip-related attack suppression is bypassed; movement restrictions and other firing gates remain. Requires the updated cgame for matching prediction. |
| `merc_dropchance` | 50 | Merc weapon disarm percentage at 100 units, scaled inversely with pull distance and capped at 100%. Zero disables disarming Mercs; normal enemy, range, weapon and resistance gates still apply. |
| `merc_damagetaken` / `merc_damageoutput` | 1 | Merc incoming / outgoing combat damage multipliers, clamped 0–10; the same forced-death and environmental exclusions as `jedi_tankscale` apply. |
| `jedi_tankscale` | 0.5 | Tank incoming combat-damage multiplier, clamped 0–10. Does not mitigate suicide, team changes, forced deaths or environmental hazards. |
| `jedi_saberdamagescale` | 2 | Tank outgoing held-saber damage multiplier, clamped 0–10. Saber-only private duels use normal damage. |
| `jedi_saberthrowdamagescale` | 2 | Tank outgoing thrown-saber damage multiplier, clamped 0–10, instead of `jedi_saberdamagescale`. Saber-only private duels use normal damage. |
| `jedi_healthregen` | 1 | Tank health restored per regeneration interval; fractional amounts accumulate. Zero disables regeneration. Never heals dead players or exceeds maximum health. |
| `jedi_healthregentime` | 1000 | Tank health regeneration interval in milliseconds, minimum 1. Default settings restore one HP per second. |
| `jedi_gripkickreduction` / `jedi_tankgripkickreduction` | 0 | Grip/flipkick damage reduction for ordinary Jedi / Tanks, clamped 0–1, separate from Merc resistance. |
| `jedi_alwaysabsorb` | 1 | Tanks passively resist Push, Pull and Grip as with level-3 Absorb. No Force-energy gain; Drain and Lightning are unaffected. Push/Pull feedback is controlled by `jedi_absorbtype`. |
| `jedi_absorbtype` | 1 | With `jedi_alwaysabsorb` enabled, 1 preserves silent Push/Pull immunity; 2 shows the hit and briefly stuns the Tank without knockback, disarm, knockdown or Force gain. Grip immunity is unchanged. |
| `jedi_pushpull` | 1 | Give Tanks rank-3 Push/Pull, subject to globally disabled powers. |
| `jom_cycleloadout` | 0 | In JoM and CTF+Classes, `1` cycles everyone's class after death; `2` cycles only bots and leaves humans in their selected class. Order: Jedi → Merc → Tank → Jedi. `0` disables cycling. Automatic bot class cycles are not announced. JoM class-join announcements are console-only. |

In JoM and CTF+Classes, bots added without a class rotate initial classes in that
same order, independently of death cycling. To specify a class, use
`addbot <name> <skill> <team> <delay> <altname> <arcademanaged> <jedi|merc|tank>`
(class numbers 1–3 also work); explicitly assigned classes do not advance the rotation.

Pickups by class (team objectives such as CTF flags are allowed for everyone):

| Class | Can pick up / use |
|---|---|
| Merc | Everything: weapons, ammo, health, armor, holdable items, powerups, ammo/health/shield dispensers and power converters. |
| Tank | Health and armor only (including health/shield power converters). |
| Jedi | Nothing. |

Jedi have their normally configured Force powers and only a saber. Pickups they
cannot take render at 50% opacity to them (including simple items, holograms and
respawn passes). Jedi can push/pull world items and disarm opponents using normal Force rules.
Jedi and Tanks deny non-saber weapons on contact without receiving a weapon or
ammunition, or producing a pickup sound, HUD notification or console message.
Map weapons use their ordinary respawn timers (including map `wait`/`random`
overrides); dropped weapons are removed. Ammo and other forbidden pickups remain
untouched and silent. Denial is disabled for spectators, race mode and private duels.
Deploy the updated cgame as well as the game module to suppress invalid local
pickup feedback.

Mercs spawn with melee plus `merc_startingweapons` and `merc_startingitems`
(`g_startingWeapons`/`g_startingItems` are not used for Mercs), but never a saber.
They have no Force powers except configured Jump, cannot push/pull/disarm, and
heal only through health pickups (no medpac use, starting medpacs or external Force healing).
In JoM full-force private duels, Mercs retain **only already owned** guns and ammo;
duels do not grant new guns or replace their inventory with a saber. Gun-duel
variants are disabled in JoM; saber-only duels require a saber on both sides.
JoM duels use `g_duelStartHealth` and `g_duelStartArmor` at acceptance just like
other private duels. With `g_duelStartHealth 0`, current health/armor is retained.
The configured start refill does not grant weapons or ammo. Mercs and Tanks do not
receive the legacy automatic health/armor refill for winning a private duel.

Tanks have a saber, rank-3 saber offense/defense/throw, and their own configured
Jump rank. Globally disabled saber throw is not granted; offense/defense keep
the normal rank-3 free-saber exception. Optional rank-3 Push/Pull is controlled by
`jedi_pushpull`. Tanks do not gain Heal or Drain, and cannot use medpacs or receive external
Force healing. They regenerate health using the settings above. Only health/armor pickups are
allowed, at ordinary opacity. Explicit class modifiers replace legacy
`g_jediVmerc` bonuses rather than stacking with them. Weapon loadouts are applied
at spawn, not granted every frame, so disarming a Merc remains effective.

FFA arena maps support JoM, and FFA/team arena maps support JvM. Both modes are
available through gametype votes and server-browser filters in the updated UI.
The in-game menu's Profile button is shown in Arcade, JvM and JoM as well.
Both Profile buttons open the loaded in-game customization menu; deploy the updated
UI module and menu assets together.

### Gun bot weapon and pickup priorities

Merc bots keep a usable ranged weapon instead of switching to melee just because
an enemy is close. Close-range choices prefer safe firing modes; unsafe splash
shots are suppressed and bots try a hazard-checked retreat. Melee remains the
fallback when no ranged ammunition is usable.

Skills 3–6 favor lower/medium-tier guns without banning stronger fallback choices.
Skills 1–2 retain legacy preferences, while higher skills score effective damage
output. Ammo availability and splash safety override these preferences.

Bots without usable ranged equipment prioritize actual available, legal weapon
and compatible-ammo pickups over random wandering. They route through reachable
waypoints and approach the item itself, retaining map and objective safety gates.
Saber approach movement refreshes stale footing directions and tries safe forward
lanes before retreating rather than injecting an unconditional attack.
Deploy matching game, cgame and UI modules for class display and prediction.
