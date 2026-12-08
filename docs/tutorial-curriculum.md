# Duel tutorial curriculum

Current revision: Full Force duel coaching is organized into foundation (B),
advanced decision-making (A), and registered-session evidence (C). Shade's
manual supplied the progression and language for meta-game concepts; mechanics
and availability remain checked against this mod.

`bot_tutorial 1` and `2` enable coaching globally (private and public);
`-1` and `-2` offer the same modes by individual opt-in, and `0` sends no
automatic prompts or coaching. In opt-in modes, new guests are prompted after
8 saber duels against bots, returning guests and logged-in players after 20.
Prior opt-ins are prompted on reconnect until they decline; declining or
allowing the 45-second prompt to expire waits another interval in the current
connection. Reply `yes` or `no` in chat, or use
`/yes` or `/no` in chat or console. `/tutorial` opts in without waiting,
including when the cvar is 0. `bot_nochat` still disables bot messages.
If no bot prompt is pending, `yes`/`no` casts an active public vote instead.
Prompt counts and decisions persist by account or guest identity, including
when detailed duel tracking is disabled. Guest prompt history is not merged
into an account on login. A server may also define a `tutorial` vstr and
enable vstr voting so players can use `/callvote vstr tutorial` to enable
coaching server-wide.

The catalog contains 150 beginner and 150 advanced original messages, plus
100 evidence-selected, personalized long-chain messages in **Group C** below. The
Force duels activate loss coaching. Players with at least ten saber or Force
duels and three wins, evidenced by stored tracked summaries, rated duel history
or the current session, are treated as experienced. Tutorial-history duel
counts can contribute to the total but do not by themselves prove wins.
Otherwise losing more than winning, low Push or Pull, level 3
Lightning, level 2+ Mind Trick, and no observed flipkick are beginner signals.
A winning session record offsets one such signal. Advanced and personalized
advice is only offered after a Force-duel loss, not a win or draw. A player
who has started beginner lessons can finish eligible beginner lessons after
losses even if later classified as experienced, unless their Force rating
selects a higher tier. At a stored, rated **Force** Elo of 1100 through 1200
inclusive, the welcome and all beginner lessons are skipped; eligible lessons
from the existing advanced catalog are offered first, with evidence-backed
personalized coaching available if no stock lesson is eligible. Above 1200,
personalized sequence/chain and pattern coaching takes priority when eligible,
falling back to the advanced catalog. There is no human-trainer annotation
system. The latest valid rated Force duel for the
current account or guest identity determines the tier; saber Elo, unrated
rows and the default seed do not. Without a rated Force history, the original
classification and selection behavior applies. Skipping does not mark a
lesson delivered, and normal consent, availability, loss and evidence gates
still apply.
The catalog is scanned in order and each delivered lesson is recorded per
account or guest identity. Unavailable or unrenderable lessons remain unheard
and may be offered later if they become eligible; the catalog does not wrap.
On login, only lessons actually delivered to the guest during that connection
are merged into the account. Other guest history is not linked to the account,
and accounts sharing an IP are not linked to each other.
Before a guest's first tutorial message, the bot explains that `/register` and
`/login` save progress. After ten tutorial messages in a connection, it explains
personalized advice at the end of the current message series. These reminders
do not advance lesson progress.
Old cursor-only progress cannot distinguish delivered from skipped lessons,
so it is not imported; some lessons from before this change may be repeated.
Related introduction and adjacent same-power beginner lessons can be queued
in batches of up to five. Messages are separated by seven seconds plus 30 ms
per character of the longer adjacent message; personalized advice is individual.
Session results and flipkick evidence reset when the player disconnects;
stored duel experience does not.
When coaching is enabled, a bot automatically sends the first two unheard
introductory messages to an active player with beginner signals, without
requiring a duel. After the first human loss in a Force duel, a bot can send
stock advice even if the opponent was human or the capture was incomplete.
Personalized advice requires three informative tracked Force duels. After ten
saber duels in a session, a bot may suggest a Force duel once to a beginner.
The follow-up explains `/bind key engage_fullforceduel` (with the desired key
in place of `key`) and the Force-duel binding in the TaystJK controls menu.
Arcade and saber duels do not otherwise produce tutorial advice.
In-game lesson text highlights Force points in cyan (`^5`), health and
damage in red (`^1`), and concepts such as PK, GK and drainlock in yellow
(`^3`). The catalog below omits the color codes for readability.

The Drain example describes ten successful processed ticks, not a fixed
full-hold duration: available Force, target Force, missing health and actual
tick cadence limit the result.

## Integration and safety

`G_DuelCurriculumAllowed` checks duel mode, every required power bit, and
minimum levels. Supply a mask reflecting the player's known powers *and* the
live duel, server and player restrictions; do not infer availability from
level alone. Bits correspond to `FP_*` in `codemp/qcommon/q_shared.h:369`.
The level-2 and level-3 masks add requirements to the level-1 mask. A missing
levels array rejects power-dependent lessons.

`G_DuelCurriculumRender` takes `duel_curriculum_inputs_t`. Set
`validMinimums` only for an activation threshold verified for the live
player, mode and settings. `validActionCosts` marks separately verified
initial expenditures, indexed by power; `validValues` marks the named values
below. A threshold is not necessarily the expenditure, and ongoing costs
are separate. The `%d` placeholders below are ordered as listed in the
format column. Omit any unknown value: rendering fails and selection must
choose another eligible entry. In particular,
Lightning and Drain both require **25 FP** to start, despite their different
table entries (`codemp/game/w_force.c:1922`, `codemp/game/w_force.c:2195`). A hold can cost more.
Jump and throw have their own checks. Special modes and active-power
deactivation can alter availability (`codemp/game/w_force.c:665`,
`codemp/game/bg_saber.c:2991`).
Do not pass a guessed or stale value. Rendering rejects truncation and any
message of 150 bytes or more. `G_DuelCurriculumSelect` is an optional,
zero-based pure selector: the first 28 full-force rotations select from the
introduction, then it alternates eligible tiers. It skips unrenderable lessons.

### Input values for the current implementation

For ordinary power use, costs come from `forcePowerNeeded[level][power]`
(`codemp/game/bg_pmove.c:140`) and `BG_ForcePowerDrain`
(`codemp/game/bg_saber.c:55`), **not** from an assumed default level.
Applicable overrides are Pull 60 for `FT_WEAKPULL`, Push 95 for `WT_TRIBES`
(`codemp/game/w_force.c:3472`); Protect 40, Absorb 20 for `WT_TRIBES`
(`codemp/game/w_force.c:1795`, `codemp/game/w_force.c:1845`); Speed 75
in race (`codemp/game/w_force.c:1206`). The Push saber-lock branch uses
the normal cost; do not mark a single cost valid if the applicable branch
is ambiguous. `FT_WEAKPULL` first checks ordinary usability and then calls
the 60-FP start helper without checking whether that helper succeeded;
leave Pull's cost invalid under that tweak unless the insufficient-FP
branch is explicitly accounted for (`codemp/game/w_force.c:3459`).
Activation requirements can be different from costs:
Tribes Protect/Absorb require 50/30 FP but spend 40/20; level-3 Grip
requires 60 but acquisition spends 30 (`codemp/game/w_force.c:665`,
`codemp/game/w_force.c:5195`). Grip's additional hold and Protect's
additional upkeep/damage costs are **not** included in pair sums. Drain
activation costs zero; a processed shot costs 5. Lightning activation and
its ongoing ticks each use the level table cost
(`codemp/game/w_force.c:1133`, `codemp/game/w_force.c:1214`,
`codemp/game/w_force.c:5024`). Throw spends its table cost at launch
(`codemp/game/bg_saber.c:3302`).

Set the corresponding `DUEL_VALUE_*` validity bit only if the stated
conditions apply:

| Value | Meaning and source |
|---|---|
| `HEAL_GAIN` | Maximum uncapped Heal gain, 5/10/25 HP at levels 1/2/3 (`codemp/game/w_force.c:1237`). |
| `GRIP_START_COST`, `GRIP_HOLD_COST`, `GRIP_HOLD_MS` | 30 FP on successful acquisition, 1 FP per nominal 100 ms hold tick (`codemp/game/w_force.c:5195`, `codemp/game/w_force.c:4914`; `codemp/game/w_saber.h:55`). |
| `DRAIN_SHOT_COST`, `DRAIN_SHOT_MS` | 5 FP per processed shot at nominal 50 ms cadence (`codemp/game/w_force.c:2628`, `codemp/game/w_force.c:4842`, `codemp/game/w_force.c:5002`). A line-trace miss returns before the charge (`codemp/game/w_force.c:2528`); level-3 cone processing can charge without hitting. |
| `DRAIN_TARGET_LOSS` | Clean-hit maximum FP removed: 2/3/4 at levels 1/2/3, except level-3 `FT_DRAINDMGNERF` gives 3. Do not populate for race or other exceptional target rules (`codemp/game/w_force.c:2237`). Absorb and insufficient target FP alter the result. |
| `DRAIN_HEAL_GAIN` | Clean-hit maximum HP gained: 2/3/4 at levels 1/2/3, including 4 at level 3 with `FT_DRAINDMGNERF`. Leave invalid for race or JVM target modifiers; Absorb and missing HP affect the result (`codemp/game/w_force.c:2250`, `codemp/game/w_force.c:2307`). |
| `DRAIN_TARGET_REGEN_DELAY_MS`, `DRAIN_SELF_REGEN_DELAY_MS` | 800/500 ms with current `_draintest 0`; if that compile-time switch changes, use the actual cvars (`codemp/game/g_xcvar.h:621`, `codemp/game/w_force.c:2326`, `codemp/game/w_force.c:2630`). A missed line with `FT_FIXLINEDRAIN` has a different self delay (`codemp/game/w_force.c:2528`). |
| `THROW_BASE_DAMAGE` | 30 base contact damage before G_Damage modifiers and blocking (`codemp/game/w_saber.c:6120`, `codemp/game/w_saber.c:6231`, `codemp/game/w_saber.c:6953`). The defined 5 return constant is unused: do not infer a 5-damage return. Flight suppresses normal FP regeneration (`codemp/game/w_force.c:6305`). |
| `FLIPKICK_BASE_DAMAGE` | Set to 20 only for `g_flipKick >= 3` and nonzero damage enable; the gripkick bonus and other damage rules can change actual damage (`codemp/game/g_active.c:5724`). Other branches vary with velocity/scale. |
| `RAGE_HEALTH_DRAIN`, `RAGE_DRAIN_MS` | 2 HP at nominal 150/300/450 ms at levels 1/2/3. Rage needs 10 HP to activate and stops at 1 (`codemp/game/w_force.c:1885`, `codemp/game/w_force.c:4943`). |
| `LIGHTNING_SHOT_COST`, `LIGHTNING_SHOT_MS` | The current level's table cost and nominal 50 ms (`codemp/game/w_force.c:4842`, `codemp/game/w_force.c:5024`). |
| `LIGHTNING_BASE_MAX` | With a saber, the base hit roll is 1..1 if `g_fixLightning > 1`, otherwise 1..2, before Absorb and other damage rules. Leave invalid for non-saber cases (`codemp/game/w_force.c:1984`). |

## Checked mechanics and caveats

- Force table values are level-dependent (`codemp/game/bg_pmove.c:140`).
  Charged jumping checks FP and has variable expenditure (`codemp/game/w_force.c:2653`,
  `codemp/game/w_force.c:2818`, `codemp/game/bg_saber.c:55`).
- Heal adds 5, 10 or 25 HP at levels 1, 2 or 3, capped at maximum health
  (`codemp/game/w_force.c:1220`). Protect spends FP to reduce qualifying
  damage (`codemp/game/g_combat.c:6041`). Absorb interactions depend on
  incoming power, levels and settings (`codemp/game/w_force.c:877`).
- Protect, Absorb and Rage normally switch each other off unless the
  Force-combo tweak permits coexistence (`codemp/game/w_force.c:1779`,
  `codemp/game/w_force.c:1830`, `codemp/game/w_force.c:1892`);
  `g_tweakForce` defaults to 0 (`codemp/game/g_xcvar.h:232`).
- The tutorial recommends level 3 Throw; its steering traces both world solids
  and players
  (`codemp/game/w_saber.c:7530`). The saber travels toward the traced point;
  it does not teleport. Release, maximum duration and distance can recall it
  (`codemp/game/w_saber.c:7495`).
- Flipkick uses `DAMAGE_NO_ARMOR`, but the damage branches differ. In the
  `g_flipKick == 2` branch, speed above the threshold becomes 20 plus the
  glitch bonus before scaling; other values use different calculations
  (`codemp/game/g_active.c:5724`). Defaults are `g_flipKick 0` and
  `g_flipKickDamageScale 1` (`codemp/game/g_xcvar.h:252`,
  `codemp/game/g_xcvar.h:294`). Thus 20 is not a universal kick damage.
  Knockdown also depends on target state and settings (`codemp/game/g_active.c:5750`).
  Armor bypass does not imply bypassing every other protection
  (`codemp/game/g_combat.c:3289`, `codemp/game/g_combat.c:6041`).
- Drain's regeneration delays currently use 800/500 ms because `_draintest`
  is zero. The alternative build branch uses the corresponding cvars
  (`codemp/game/w_force.c:2327`, `codemp/game/g_xcvar.h:621`).
  Arithmetic examples are labeled as examples; live placeholders report
  verified activation requirements, expenditures, damage and recovery timing.
- Level-3 Grip applies 40 base choke damage after three seconds; level 2
  applies 20 (`codemp/game/w_force.c:4588`, `codemp/game/w_force.c:4690`).
  Three 20-damage kicks plus a 40-damage choke total 100 only if all connect
  and deal those amounts. Rage, escape, protection and damage modifiers prevent
  that from being a guaranteed kill.
- A ready grounded defender may automatically counter Push or Pull if the
  power is usable; movement reduces defense level, and the relative power
  levels determine whether movement is prevented (`codemp/game/w_force.c:3229`,
  `codemp/game/w_force.c:3917`). Counter animation is not a guaranteed stun.
- The Pull-throw lesson combines live initial costs and base throw damage.
  At 20 FP each it shows 40 FP and 30 base damage; activation thresholds,
  regeneration, blocks and later modifiers remain separate. The swing plus
  PTK example assumes a 30-damage swing and uses verified throw and kick base
  values. Neither sum promises damage or that a sequence connects. The
  historical manual describes pull-throw-kick and its usual 30 plus 20 damage,
  but does not establish a reliable 130+ follow-up in this implementation.
- Drainlock describes repeated hits delaying recovery, not an unavoidable
  state. Anti-Drain can deny a heal by spending FP but exposes the attacker to
  counters. Rage requires 10 HP, an available power and enough FP; health
  drain and recovery remain risks. Advice to escape Grip with Rage describes a
  survival technique, not an automatic release of Grip.

The historical Shades manual was consulted for topics, particularly Force
management, pull/kick and laser-pointer steering; messages are newly written
and mechanics were checked against this mod rather than taken as current
rules. The earlier example chats were unavailable, so their exact wording
cannot be reconstructed.

## Catalog

The entries below reproduce the catalog text. `B`/`A` are the tiers; `any`
means either duel mode, while `force` requires full Force. Requirements list
all player powers, with `@2`/`@3` for minimum levels. `none` means no player
power is required. `%d` values are the checked inputs in the format column.
The first lessons cover binds and the level-3 loadout, Push/Pull stuns and the
below-20-FP counter/displacement risk, throw vulnerability and laser-pointer
steering, then flipkick, PK/PTK, GK/Rage and Drain/Heal. Push is not taught as
pushing an opponent into the blade: its longer counter stun is the opening.

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 1 | B | force | none | literal | Bind your Force powers to keys you can reach, so you can react without cycling through the list. |
| 2 | B | force | none | literal | Choose level 3 Push, Pull and Saber Throw; take level 3 Drain for dark side, or Heal and Absorb for light side. |
| 3 | B | force | Push@1 | cost PUSH | Push spends %d FP. It can stun a ready defender during their counter, leaving an opening for saber throw. |
| 4 | B | force | Pull@1 | cost PULL | Pull spends %d FP. Its counter stun briefly exposes a ready defender to saber throw. |
| 5 | B | force | Push@1, Pull@1 | literal | Push and Pull can stun a grounded opponent. Push has a slightly longer stun than Pull. |
| 6 | B | force | Push@1, Pull@1 | literal | Airborne or attacking opponents, or those below 20 FP, can be moved by Push or Pull instead of stunned. |
| 7 | B | force | Throw@1 | value THROW_BASE_DAMAGE | A saber throw can deal %d base damage on contact. |
| 8 | B | force | Throw@1 | literal | A throw can catch an opponent while they attack, recover or cannot block; watch for their defense. |
| 9 | B | force | Throw@3 | literal | Think of your crosshair as a laser pointer: the flying saber steers toward the traced point. |
| 10 | B | force | Push@1, Throw@1 | literal | Push can stun the opponent during their counter; throw into that opening for up to 30 base damage. |
| 11 | B | force | Pull@1, Throw@1 | cost PULL; cost THROW; sum; value THROW_BASE_DAMAGE | Pull %d FP plus throw %d FP costs %d FP; an unblocked throw deals %d base damage. |
| 12 | B | any | none | literal | A flipkick is a wall-flip off your opponent: get close and jump into them as if they were a wall. |
| 13 | B | any | none | literal | For a front flipkick, hold forward and tap jump again while rising near your opponent. For a side flip, strafe and jump. |
| 14 | B | any | none | value FLIPKICK_BASE_DAMAGE | A flipkick can deal %d base damage; it bypasses armor and can knock the opponent down. |
| 15 | B | any | none | literal | If you use TaystJK, you can bind flipkick in the JAPro menu instead of timing the jumps manually. |
| 16 | B | force | Pull@1 | literal | Pullkick (PK): Pull, then flipkick as the opponent reaches you. |
| 17 | B | force | Pull@1, Throw@1 | literal | PTK: throw, Pull into the blade, then flipkick. If the hits deal 30 and 20, that totals 50 damage. |
| 18 | B | force | Grip@1 | threshold GRIP; cost GRIP | Grip needs %d FP available; acquiring a target spends %d FP, then holding spends more. |
| 19 | B | force | Grip@1 | literal | Gripkick (GK): Grip the target, look down to bring them closer, and flipkick while holding them. |
| 20 | B | force | Grip@3 | literal | Level 3 Grip deals 40 base choke damage after about 3 seconds; reductions or escape can change the outcome. |
| 21 | B | force | Grip@1 | literal | Example: three 20-damage kicks plus a level 3 Grip's 40 choke total 100 HP, enough to defeat a 100-HP target. |
| 22 | B | force | Rage@1 | minimum RAGE; action cost RAGE | Rage needs %d FP and spends %d FP to activate; use it before Grip's choke damage, then escape. |
| 23 | B | force | Drain@2 | 10 x DRAIN_SHOT_COST; 10 x DRAIN_HEAL_GAIN; 10 x DRAIN_TARGET_LOSS | Ten clean Drain ticks cost %d FP, heal up to %d HP and remove up to %d enemy FP. |
| 24 | B | force | Drain@1 | literal | A held Drain has no fixed total: its effect depends on your FP, missing HP, target FP and time held. |
| 25 | B | force | Pull@1, Drain@1 | literal | A drainlock delays FP recovery. Keeping an opponent below 20 FP can deny their Pull and expose them to your pullkick. |
| 26 | B | force | Heal@1 | cost HEAL; value HEAL_GAIN | Heal spends %d FP for up to %d HP at your level, capped by missing HP. |
| 27 | B | force | Heal@1 | literal | If you have 40 HP and the opponent has 80, create space and Heal rather than charging into another exchange. |
| 28 | B | force | none | literal | If you have 80 HP and the opponent has 40, press the advantage, but leave enough FP to answer a counter. |
| 29 | B | force | Grip@1 | threshold GRIP; cost GRIP | Grip requires %d FP to start, then takes %d FP on acquisition plus 1 FP per hold tick. |
| 30 | B | force | Drain@1 | value DRAIN_SHOT_MS; value DRAIN_SHOT_COST | Drain fires at a nominal %d ms cadence and costs %d FP per processed shot; line misses can skip the cost. |
| 31 | B | force | Lightning@1 | value LIGHTNING_SHOT_COST; value LIGHTNING_SHOT_MS | Lightning's ongoing ticks cost %d FP each at a nominal %d ms cadence. |
| 32 | B | force | Heal@1 | literal | Level 1 Heal restores up to 5 HP per activation, limited by your maximum health. |
| 33 | B | force | Heal@2 | literal | Level 2 Heal restores up to 10 HP per activation, limited by your maximum health. |
| 34 | B | force | Heal@3 | literal | Level 3 Heal restores up to 25 HP per activation, limited by your maximum health. |
| 35 | B | force | Heal@1 | literal | Heal cannot restore armor. Use it to repair health lost in the last exchange. |
| 36 | B | force | Heal@1, Push@1 | literal | After Push creates separation, Heal can trade FP for health before the opponent closes again. |
| 37 | B | force | Heal@1 | literal | A heal spends FP that might otherwise answer Push or Grip. Consider the next exchange first. |
| 38 | B | force | Heal@1 | literal | Example: at 90 of 100 HP, a 25 HP heal can restore only 10 HP. |
| 39 | B | force | Heal@1 | cost HEAL | Heal costs %d FP even if the health cap limits its gain. Escape before paying that cost. |
| 40 | B | force | Heal@1 | literal | If the opponent is closing, healing in place may cost you the space needed to defend. |
| 41 | B | force | Push@1 | literal | Push can interrupt an approaching opponent and create space for a Heal or a counterattack. |
| 42 | B | force | Push@1 | literal | Push can create space after a close exchange. Reposition instead of immediately following them. |
| 43 | B | force | Push@1 | cost PUSH | Push spends %d FP even if it misses; repeated attempts leave less FP for a counter. |
| 44 | B | force | Push@1 | literal | A Push into open space gives you room to recover; a nearby wall limits the space gained. |
| 45 | B | force | Push@1, Throw@1 | cost PUSH; cost THROW; sum | Push then throw costs %d and %d FP: reserve %d FP before using both. |
| 46 | B | force | Push@1 | literal | After pushing an opponent away, avoid running straight into the counterattack. |
| 47 | B | force | Push@1 | literal | A failed Push still leaves you facing an opponent. Keep an exit direction in mind. |
| 48 | B | force | Push@1 | literal | Watch for an opponent's active Absorb before depending on Push to create space. |
| 49 | B | force | Push@1, Throw@1 | literal | A Push counter briefly occupies the defender; a 30-base-damage saber throw can punish that stun. |
| 50 | B | force | Pull@1, Drain@1 | literal | Pull-Drain can bring an opponent into Drain range; follow only if you have enough FP to use Drain. |
| 51 | B | force | Pull@1 | literal | Pull draws the fight closer. Prepare for a saber attack at the new distance. |
| 52 | B | force | Pull@1 | cost PULL | Pull spends %d FP on use; bringing the opponent closer also exposes your HP. |
| 53 | B | force | Pull@1 | cost PULL | Pull costs %d FP; delay your kick until the target is close enough to connect. |
| 54 | B | force | Pull@1 | literal | Pull toward open ground rather than trapping yourself against a wall. |
| 55 | B | force | Pull@1 | literal | After a missed Pull, move sideways instead of standing still in front of the opponent. |
| 56 | B | force | Pull@1 | literal | A close Pull can change the spacing quickly. Leave room to react rather than holding forward. |
| 57 | B | force | Pull@1 | literal | Against Absorb, Pull may be weakened; do not assume the opponent will move. |
| 58 | B | force | Pull@1, Throw@1 | literal | Pull-throw can catch a target moving toward the blade; a clean throw has 30 base damage before reductions. |
| 59 | B | force | Pull@1 | literal | After Pull, a close-range kick can knock the opponent down and open a saber follow-up. |
| 60 | B | force | Pull@1 | literal | Vary a Pull approach with movement so the opponent cannot prepare for the same entry each time. |
| 61 | B | force | Grip@1 | literal | Gripkick: hold Grip and flipkick. A 20-damage kick plus level 3 Grip's 40 choke can total 60 HP if both land. |
| 62 | B | force | Grip@1 | literal | You can steer a gripped target with your view; abrupt turns can make their movement hard to predict. |
| 63 | B | force | Grip@1 | literal | A Grip attempt can fail against active Absorb. Keep a second plan for that response. |
| 64 | B | force | Grip@1 | literal | During Grip, watch the opponent's movement and your own distance; a kick can punish close range. |
| 65 | B | force | Grip@1 | value GRIP_HOLD_COST; value GRIP_HOLD_MS | Grip's hold ticks spend %d FP at a nominal %d ms interval after acquisition. |
| 66 | B | force | Grip@1 | literal | A gripped opponent may have a counter. Leave room instead of assuming they are helpless. |
| 67 | B | force | Grip@1 | literal | Grip from farther away reduces your exposure to a close kick, but gives the target time to respond. |
| 68 | B | force | Grip@1 | literal | After Grip ends, check the opponent's position before choosing a saber follow-up. |
| 69 | B | force | Grip@1 | literal | A Grip into a wall gives the target less room to move, but also brings the wall into your escape path. |
| 70 | B | force | Grip@1 | value GRIP_START_COST | Successful Grip spends %d FP immediately; reserve more for the hold and your escape. |
| 71 | B | force | Lightning@1 | value LIGHTNING_SHOT_COST | Lightning needs 25 FP to start and its ongoing ticks cost %d FP each. |
| 72 | B | force | Lightning@1 | value LIGHTNING_SHOT_COST; value LIGHTNING_SHOT_MS | Lightning spends %d FP per tick at a nominal %d ms cadence; track the moving target. |
| 73 | B | force | Lightning@1 | value LIGHTNING_BASE_MAX | With a saber, Lightning rolls 1 to %d base damage per hit before Absorb or other reductions. |
| 74 | B | force | Drain@1 | value DRAIN_SHOT_COST | Drain needs 25 FP to start and costs %d FP per processed shot; a line miss can skip that cost. |
| 75 | B | force | Drain@1 | value DRAIN_TARGET_LOSS | A clean Drain hit can remove up to %d FP at your level; Absorb and target FP alter the result. |
| 76 | B | force | Drain@1 | literal | After Drain, watch whether the opponent retreats or closes before choosing a saber attack. |
| 77 | B | force | Drain@1 | value DRAIN_HEAL_GAIN | A clean Drain hit can restore up to %d HP at your level, capped by missing HP. |
| 78 | B | force | Lightning@1 | literal | Absorb changes the result of incoming Force attacks. Watch for it before holding Lightning. |
| 79 | B | force | Lightning@1 | literal | Switching from Lightning to a saber approach changes the distance you need to manage. |
| 80 | B | force | Drain@1 | literal | Drain heals only while there is missing HP; stop when you have recovered enough. |
| 81 | B | force | Protect@1 | cost PROTECT | Protect costs %d FP to activate and drains additional FP while active or absorbing damage. |
| 82 | B | force | Protect@1, Absorb@1 | literal | Protect and Absorb answer different threats: damage protection is not the same as Force absorption. |
| 83 | B | force | Absorb@1 | literal | Absorb can lessen incoming Push, Pull or Grip; compare its effect with the attacker's power level. |
| 84 | B | force | Absorb@1 | cost ABSORB | Absorb costs %d FP to activate and drains more while active; turn it on before a Force attack. |
| 85 | B | force | Push@1, Protect@1 | cost PROTECT; cost PUSH; sum | Protect then Push costs %d plus %d FP, or %d FP before Protect's ongoing drain. |
| 86 | B | force | Protect@1, Absorb@1 | literal | Neither Protect nor Absorb removes the need to track an opponent's saber. |
| 87 | B | force | Absorb@1 | literal | Absorb can change a Force exchange, but it does not make close-range positioning irrelevant. |
| 88 | B | force | Protect@1, Absorb@1 | literal | Watch your active powers after switching defenses; the earlier defense may have stopped. |
| 89 | B | force | Protect@1, Absorb@1 | literal | Choose a defensive power based on the threat you see, then keep an escape route open. |
| 90 | B | force | Protect@1, Absorb@1 | literal | A defensive power can end or be switched off. Recheck its active state before the next exchange. |
| 91 | B | force | Speed@1 | cost SPEED | Speed spends %d FP to start. Stop at saber range instead of overshooting your opponent. |
| 92 | B | force | Speed@1 | literal | Speed can help you close on an opponent who is trying to regenerate FP. |
| 93 | B | force | Speed@1 | literal | Speed can help you retreat; avoid running backward into walls or ledges. |
| 94 | B | force | Speed@1 | literal | A fast approach spends FP and can carry you past your target. Leave room to turn. |
| 95 | B | force | Rage@1 | value RAGE_HEALTH_DRAIN; value RAGE_DRAIN_MS | Rage requires 10 HP to start and drains %d HP per tick at a nominal %d ms interval. |
| 96 | B | force | Rage@1 | literal | Rage has a recovery period after it ends. Plan your next exchange around that downtime. |
| 97 | B | force | Grip@1, Rage@1 | literal | Rage can help you survive a Grip; activate it before the choke damage if you can, then get away. |
| 98 | B | force | Rage@1, Drain@1 | literal | Rage consumes health and eventually ends. Leave the attacker's Drain range before turning it off. |
| 99 | B | force | Rage@1, Drain@1 | literal | If you can afford it, keep enough FP after Rage to Drain once you have escaped. |
| 100 | B | force | Drain@1 | literal | Drain has a short tail after release. Let go early near full HP so extra shots do not waste FP. |
| 101 | B | force | Throw@3 | literal | Use level 3 Saber Throw: the crosshair is a laser pointer, and the blade heads toward the point it hits. |
| 102 | B | force | Throw@3 | literal | The flying saber takes time to reach the pointer's destination; a stun can give it time to hit. |
| 103 | B | force | Throw@3 | literal | Pull's counter stun creates a short opening for a throw with 30 base damage. |
| 104 | B | force | Throw@3 | literal | Push's longer counter stun gives a 30-base-damage throw more time to connect. |
| 105 | B | force | Throw@3 | literal | An opponent can block a throw after recovering from a stun; use the opening before their defense returns. |
| 106 | B | force | Throw@3 | literal | A wall can stop the blade before it reaches the target; the crosshair cannot make it pass through cover. |
| 107 | B | force | Throw@3 | literal | An attacking opponent cannot auto-counter Pull; pulling toward a flying blade can add 30 base damage. |
| 108 | B | force | Throw@3 | literal | Below 20 FP, an opponent loses their normal Push/Pull counter; expect movement rather than a counter stun. |
| 109 | B | force | Throw@1 | literal | Release alternate attack to recall a thrown saber after its initial flight period. |
| 110 | B | force | Throw@1 | value THROW_BASE_DAMAGE | A thrown saber's base contact damage is %d before reductions; blocks can prevent the hit. |
| 111 | B | force | Push@1, Throw@1 | cost PUSH; cost THROW; sum | Push then saber throw costs %d plus %d FP, or %d FP; the throw can punish their retreat. |
| 112 | B | force | Pull@1 | cost PULL | Pull costs %d FP; confirm the target moved before following with a saber swing. |
| 113 | B | force | Drain@1 | literal | A short Drain tap can heal after a hit; stop early so you retain FP for the next exchange. |
| 114 | B | force | Speed@1 | cost SPEED | Speed costs %d FP to start; stop at saber range instead of running past the target. |
| 115 | B | force | Grip@1 | literal | A Grip attempt followed by a saber attack needs both FP and a clear route to the opponent. |
| 116 | B | force | Drain@1 | literal | Use Drain to pressure FP, then judge whether the opponent has closed into saber range. |
| 117 | B | force | Heal@1, Push@1 | cost PUSH; cost HEAL; sum | Push and Heal spend %d plus %d FP, or %d FP; use the separation to restore HP. |
| 118 | B | force | Pull@1 | literal | Pull and a kick require close spacing; time the flipkick as the opponent reaches you. |
| 119 | B | force | Throw@1 | literal | A thrown saber may return while you reposition. Watch its path before starting another approach. |
| 120 | B | force | Push@1, Lightning@1 | cost PUSH | Push costs %d FP; reserve that much after using Lightning if you need Push to escape. |
| 121 | B | any | none | literal | A flipkick can knock an opponent down, creating an opening for a follow-up. |
| 122 | B | any | none | value FLIPKICK_BASE_DAMAGE | A flipkick can deal %d base damage; the actual hit can differ. |
| 123 | B | any | none | literal | After a kick, watch the opponent's recovery before committing to a saber follow-up. |
| 124 | B | any | none | literal | A kick that misses leaves you close to the opponent. Plan your landing direction. |
| 125 | B | any | none | literal | After a knockdown, watch the opponent's recovery before committing to another close attack. |
| 126 | B | any | none | literal | If you are knocked down, watch the attacker and choose a recovery direction away from hazards. |
| 127 | B | any | none | literal | A wall behind you reduces retreat space after a kick. Move away from it before re-engaging. |
| 128 | B | force | Pull@1 | literal | For a pullkick, Pull first and kick as the target reaches you. |
| 129 | B | force | Pull@1, Throw@1 | example swing; value THROW_BASE_DAMAGE; value FLIPKICK_BASE_DAMAGE; sum | Example: swing, throw and kick deal %d, %d and %d; swing + PTK totals %d damage. |
| 130 | B | any | none | literal | Approach at an angle to leave room to evade after a close-range kick. |
| 131 | B | any | none | literal | Track the opponent's position while retreating; turning away can hide their approach. |
| 132 | B | any | none | literal | Move sideways as well as backward to avoid being driven into a wall. |
| 133 | B | any | none | literal | A missed attack is a cue to restore distance before starting another one. |
| 134 | B | any | none | literal | Vary your approach after a knockdown; a repeated close entry is easier to counter. |
| 135 | B | any | none | literal | Keep your footing in view near ledges; a retreat is only useful if it has room. |
| 136 | B | force | none | literal | After the opponent spends FP, watch for their next movement rather than assuming they are empty. |
| 137 | B | any | none | literal | If both players are low on HP, a reckless approach can end the duel before your attack lands. |
| 138 | B | any | none | literal | An opponent backing away may be preparing a power. Do not follow in a straight line every time. |
| 139 | B | any | none | literal | After your saber returns, check spacing before pressing the next attack. |
| 140 | B | any | none | literal | Keep a clear route out of close range before starting an attack. |
| 141 | B | force | Throw@1 | literal | A thrown saber has travel time. Move out of its path rather than waiting for it to reach you. |
| 142 | B | force | Throw@1 | literal | Cover can obstruct a thrown saber. Keep track of the opponent while moving behind it. |
| 143 | B | force | Throw@1 | literal | The opponent can steer a level 3 throw. Watch the blade, not only the thrower. |
| 144 | B | force | Throw@1 | literal | An opponent's returning saber is still a moving object. Watch its path as you change position. |
| 145 | B | force | Throw@1 | literal | Closing on an opponent whose saber is away can pressure them, but watch for Force counters. |
| 146 | B | force | Throw@1 | literal | If the opponent attacks while throwing, watch both the blade and their approach. |
| 147 | B | force | Throw@1 | literal | If a throw passes you, track where the thrower is aiming before moving into its path again. |
| 148 | B | force | Throw@1 | literal | Move sideways against a direct throw, then check whether the blade is turning toward you. |
| 149 | B | force | Throw@1 | literal | At close range, a thrower can still reposition. Do not aim your approach at their old location. |
| 150 | B | force | Throw@1 | literal | Avoid backing into a wall while tracking a throw; you need space to dodge its changing path. |
| 151 | A | force | Heal@1, Speed@1 | cost SPEED; cost HEAL; sum | Speed plus Heal costs %d and %d FP, totaling %d FP before regeneration or any other drain. |
| 152 | A | force | Drain@1 | literal | Anti-Drain means denying healing: spend or preserve FP deliberately, and pressure the opponent's approach. |
| 153 | A | force | Pull@1, Throw@1 | cost PULL; cost THROW; sum; value THROW_BASE_DAMAGE | Pull %d plus throw %d costs %d FP; a clean throw has %d base damage before reductions. |
| 154 | A | force | Speed@1, Absorb@1 | cost ABSORB; cost SPEED; sum | Absorb and Speed cost %d and %d FP, totaling %d FP before Absorb's ongoing drain. |
| 155 | A | force | Pull@1, Protect@1 | cost PROTECT; cost PULL; sum | Protect and Pull cost %d and %d FP, totaling %d FP before Protect's ongoing drain. |
| 156 | A | force | Grip@1 | threshold GRIP; cost GRIP | Keep %d FP before Grip; the grab takes %d FP, then each hold tick takes 1 FP more. |
| 157 | A | force | Drain@1 | literal | After Drain, both players have a recovery delay; repeated clean hits can keep the target's delay refreshed. |
| 158 | A | force | Lightning@1 | literal | Lightning can interrupt an opponent's approach; combine it with movement to control the distance. |
| 159 | A | force | Throw@1 | cost THROW | Throw spends %d FP on launch; normal FP regeneration is suppressed while the blade is in flight. |
| 160 | A | force | Heal@1 | cost HEAL; value HEAL_GAIN | Heal spends %d FP for at most %d HP at your level. The health cap can reduce that return. |
| 161 | A | force | Drain@1 | literal | A drainlock is repeated Drain pressure that delays an opponent's FP recovery and limits their options. |
| 162 | A | force | Drain@1 | literal | Drainlock is not permanent: breaking range or line of sight can let the target regenerate. |
| 163 | A | force | Drain@1 | literal | A successful Drain delays the target's FP regeneration, helping you create a temporary Force advantage. |
| 164 | A | force | Drain@1 | value DRAIN_TARGET_LOSS | A clean Drain hit can remove up to %d FP; Absorb and the target's remaining FP affect the result. |
| 165 | A | force | Drain@1 | value DRAIN_HEAL_GAIN | A clean Drain hit can restore up to %d HP; your missing HP and target conditions limit the gain. |
| 166 | A | any | none | literal | A flipkick can knock an opponent down; use the opening to control the next exchange. |
| 167 | A | force | Drain@1 | literal | In a drainlock, short taps can refresh the target's recovery delay without spending as much as a long hold. |
| 168 | A | force | Drain@1 | literal | Drain costs FP too: holding it too long can leave you unable to capitalize on your opponent's low FP. |
| 169 | A | force | Drain@1 | literal | Escape Drain by breaking line of sight or moving out of range; avoid spending the FP you need for defense. |
| 170 | A | any | none | literal | After an exchange, consider your remaining health and position before committing again. |
| 171 | A | force | Heal@3 | literal | Example: at 75 of 100 HP, level 3 Heal can restore 25 HP; at 95 it restores only 5. |
| 172 | A | force | Heal@2 | literal | Example: at 88 of 100 HP, a level 2 Heal restores 10 HP, leaving 98 HP. |
| 173 | A | force | Heal@1 | literal | Example: at 97 of 100 HP, even a level 1 Heal is capped to 3 HP restored. |
| 174 | A | force | Heal@1 | cost HEAL; value HEAL_GAIN | Heal spends %d FP for at most %d HP; near maximum health its FP-to-HP return is worse. |
| 175 | A | force | Drain@1 | literal | After Drain stops there is a restart delay, so time your next attempt instead of assuming it fires immediately. |
| 176 | A | force | Heal@1 | literal | If the opponent is about to re-enter saber range, account for the time spent healing. |
| 177 | A | force | Heal@3 | literal | Level 3 Heal trades FP for up to 25 HP. Its actual gain is smaller near maximum health. |
| 178 | A | force | Heal@1 | literal | After healing, compare your remaining FP with the cost of the defense you might need next. |
| 179 | A | force | Speed@1 | literal | Closing with Speed can surprise a player waiting for FP regeneration, but costs part of your own reserve. |
| 180 | A | force | Heal@1, Push@1 | literal | Push can buy time to Heal, but an opponent with room to chase can close the gap again. |
| 181 | A | force | Push@1 | literal | Push creates separation in the direction of the exchange; position yourself before choosing the direction. |
| 182 | A | force | Push@1 | literal | Push near a wall can leave the opponent nearby. Prepare for the rebound in spacing. |
| 183 | A | force | Push@1 | literal | If the opponent activates Absorb, test their response with movement rather than repeatedly spending on Push. |
| 184 | A | force | Push@1 | literal | Use Push to interrupt an entry, then move off the line the opponent used to approach. |
| 185 | A | force | Heal@1, Push@1 | literal | Use the space after Push to decide between healing and preserving FP for a counter. |
| 186 | A | force | Pull@1, Drain@1 | literal | A quick pullkick can interrupt an opponent trying to close for Drain. |
| 187 | A | force | Push@1 | literal | If Push fails, retreat around cover rather than continuing the same close-range approach. |
| 188 | A | force | Push@1 | literal | Against a close gripper, Push can be a response; face the attacker and check available FP. |
| 189 | A | force | Push@1 | literal | Push toward open ground and keep a different path for your own retreat. |
| 190 | A | force | Push@1 | cost PUSH | Push spends %d FP each use; two attempts cost twice that amount before regeneration. |
| 191 | A | force | Pull@1 | literal | Pull changes both players' threat distance. Prepare a landing or escape route before drawing them in. |
| 192 | A | force | Pull@1 | literal | Pull toward your saber range, not blindly into contact; the opponent can attack at close range too. |
| 193 | A | force | Pull@1 | literal | A Pull and kick sequence needs aim, spacing and timing; the Pull alone does not guarantee a knockdown. |
| 194 | A | force | Pull@1 | literal | After Pull moves a target, a saber reply avoids paying for another Force attack; its damage depends on the swing and hit. |
| 195 | A | force | Pull@1 | cost PULL | Pull spends %d FP even if the follow-up swing misses; reposition before the opponent counters. |
| 196 | A | force | Pull@1 | literal | Pulling an opponent near a wall can shorten their travel; do not time the follow-up as if space were open. |
| 197 | A | force | Pull@1 | literal | After an opponent resists Pull, change angle before spending on the same entry again. |
| 198 | A | force | Pull@1 | literal | Watch whether Pull actually displaced the opponent before committing to a kick. |
| 199 | A | force | Pull@1 | literal | Pull then retreat is a spacing mix-up: it creates a close threat without requiring an immediate swing. |
| 200 | A | force | Pull@1, Drain@1 | literal | Pull-Drain can bring a target into range to recover HP, but missing Pull wastes FP before the Drain. |
| 201 | A | force | Grip@1 | literal | A wall can break Grip's connection; use the opening to change position or recover FP. |
| 202 | A | force | Grip@1 | literal | A gripped opponent close enough to kick may punish the hold. Control separation during acquisition. |
| 203 | A | force | Grip@1 | literal | Grip followed by a saber approach requires releasing the hold and tracking the target's new location. |
| 204 | A | force | Grip@1 | literal | An opponent's Absorb can reduce or prevent Grip effects; watch the result before closing. |
| 205 | A | force | Grip@1 | threshold GRIP; cost GRIP | Grip can't start below %d FP; once it grabs, it takes %d FP plus 1 FP per hold tick. |
| 206 | A | force | Grip@1 | literal | Choose the Grip line before starting: terrain can obstruct the target or your own retreat. |
| 207 | A | force | Grip@1 | literal | A failed Grip leaves a committed attacker; strafe out of the opponent's counterattack line. |
| 208 | A | force | Grip@1 | literal | If a Grip ends without moving the opponent as expected, do not swing at their assumed landing spot. |
| 209 | A | force | Push@1, Grip@1 | cost PUSH | After Grip, Push spends %d FP; Grip's acquisition and hold are additional costs. |
| 210 | A | force | Grip@1 | literal | An opponent attempting Grip needs a line to you. Break that line with terrain and change position. |
| 211 | A | force | Drain@1 | literal | After hurting an opponent, watch for their attempt to Drain you back to recover health. |
| 212 | A | force | Drain@1 | value DRAIN_TARGET_REGEN_DELAY_MS; value DRAIN_SELF_REGEN_DELAY_MS | Drain delays target FP recovery by %d ms after a valid hit and yours by %d ms per processed shot. |
| 213 | A | force | Pull@1, Drain@1, Throw@1 | literal | Repeated Drain taps can deny regeneration while leaving more FP for a later pull-throw-kick. |
| 214 | A | force | Drain@1, Throw@1 | literal | Against a throw used to deny Drain, evade the blade and look for the return before draining. |
| 215 | A | force | Drain@1 | value DRAIN_TARGET_LOSS; value DRAIN_HEAL_GAIN | A clean Drain hit can remove up to %d enemy FP and restore up to %d HP; both depend on conditions. |
| 216 | A | force | Lightning@1 | literal | Lightning can pressure at a distance, but a close opponent may interrupt your sustained attack. |
| 217 | A | force | Push@1, Lightning@1 | cost PUSH | Push costs %d FP; reserve it after Lightning's starting and ongoing costs. |
| 218 | A | force | Lightning@1 | value LIGHTNING_BASE_MAX | With a saber, Lightning rolls 1 to %d base damage per hit; Absorb and armor change the result. |
| 219 | A | force | Lightning@1 | literal | If Lightning is absorbed or the target reaches cover, stop spending and change the angle. |
| 220 | A | force | Drain@1 | value DRAIN_SHOT_COST | Drain spends %d FP per processed shot. After a hit, a saber approach pressures HP as well as FP. |
| 221 | A | force | Absorb@1 | literal | Absorb can weaken incoming Push, Pull and Grip; stronger attacks may still affect you. |
| 222 | A | force | Absorb@1 | literal | Absorb can convert some incoming Force into FP; check the exchange before relying on it. |
| 223 | A | force | Protect@1 | cost PROTECT | Protect costs %d FP to activate, then spends more over time and on qualifying damage. |
| 224 | A | force | Protect@1 | literal | Protect does not replace movement: each protected hit can still consume resources or deal damage. |
| 225 | A | force | Rage@1 | literal | Rage can buy time against Grip or a drainlock, but needs enough HP and FP to activate. |
| 226 | A | force | Grip@1, Rage@1 | literal | Rage before choke damage can preserve more health than waiting until after it lands. |
| 227 | A | force | Rage@1, Drain@1 | literal | After escaping with Rage, leave Drain range before ending it; then recover FP and look for a short Drain. |
| 228 | A | force | Protect@1, Absorb@1 | literal | Pick Absorb for an incoming Force threat and Protect for qualifying damage; they are not interchangeable. |
| 229 | A | force | Rage@1 | literal | Rage drains HP over time. Do not stay in it longer than needed to escape. |
| 230 | A | force | Push@1, Pull@1, Grip@1 | literal | An opponent's active Absorb changes the expected value of Grip, Push and Pull; change the approach. |
| 231 | A | force | Speed@1 | literal | Speed helps close a gap, but an overshoot gives the opponent your back. Brake before saber range. |
| 232 | A | force | Speed@1 | literal | Speed also helps disengage; steer around terrain rather than spending the full duration against a wall. |
| 233 | A | force | Speed@1, Pull@1 | cost SPEED; cost PULL; sum | Speed plus Pull costs %d plus %d FP, or %d FP before regeneration; stop at saber range. |
| 234 | A | force | Pull@1, Drain@1 | literal | When the opponent tries to Drain, a pullkick can interrupt their healing attempt and threaten low HP. |
| 235 | A | force | Drain@1, Throw@1 | literal | A flying saber suppresses your normal FP regeneration; an opponent cannot Drain FP you do not have. |
| 236 | A | force | Speed@1, Drain@1, Throw@1 | literal | Speed plus throw can deny Drain by spending FP and pressuring the opponent, but leaves little reserve. |
| 237 | A | force | Rage@1 | value RAGE_HEALTH_DRAIN; value RAGE_DRAIN_MS | Rage needs 10 HP to start and drains %d HP every nominal %d ms; it stops at 1 HP. |
| 238 | A | force | Drain@1 | literal | Anti-Drain has a tradeoff: empty FP denies healing, but also prevents your own Force defense. |
| 239 | A | force | Drain@1, Throw@1 | literal | Against anti-Drain, wait for their saber to return and FP to recover, then use a brief Drain. |
| 240 | A | force | Drain@1 | literal | A drainlock can be broken by cover, distance or a counterattack; none works in every position. |
| 241 | A | force | Throw@3 | literal | Level 3 throw traces players and solid cover; the blade heads toward the crosshair's destination. |
| 242 | A | force | Throw@3 | literal | At throw level 3, the steering trace includes players, allowing direct aim at the target. |
| 243 | A | force | Throw@3 | literal | Treat the crosshair as a laser pointer: a nearby wall becomes the steering destination. |
| 244 | A | force | Throw@3 | literal | A counter-stunned opponent has fewer immediate saber options; a 30-base-damage throw can exploit that delay. |
| 245 | A | force | Throw@3 | literal | A moving or attacking opponent resists Pull less effectively; confirm whether they moved before following. |
| 246 | A | force | Throw@3 | literal | Below 20 FP, an opponent is vulnerable to Pull movement and a 20-damage flipkick if it connects. |
| 247 | A | force | Throw@3 | literal | Push near an unguarded ledge threatens a low-FP target through displacement, not guaranteed throw damage. |
| 248 | A | force | Throw@3 | literal | A low-FP defender may still evade or block after movement; low FP does not guarantee your next hit. |
| 249 | A | force | Throw@3 | literal | A distant pointer destination and a nearby destination produce different paths from the saber's position. |
| 250 | A | force | Throw@3 | literal | The saber's travel time can outlast Pull's stun; an opening is not proof the blade will arrive in time. |
| 251 | A | force | Throw@3 | literal | Cover can end a throw's pressure; continuing to hold it also delays your own FP regeneration. |
| 252 | A | force | Throw@3 | literal | A defender may sidestep your throw after a stun; repeated failed throws spend FP without returning damage. |
| 253 | A | force | Throw@3 | literal | A throw that never connects still costs FP and delays recovery; recall before committing to the same entry. |
| 254 | A | force | Throw@3 | literal | Watch the flying saber as well as the pointer: it approaches the traced point from its location. |
| 255 | A | force | Throw@3 | literal | Push and Pull stun through a defender's counter animation; the blade still needs an unblocked contact to deal 30 base damage. |
| 256 | A | force | Throw@3 | literal | Use Push or Pull to stun opponents and open them up to incoming attacks. |
| 257 | A | force | Throw@1 | literal | Release alternate attack after the initial flight period to call the saber back rather than hold it out. |
| 258 | A | force | Throw@1 | literal | The saber also returns at its range limit or after its maximum flight time; do not plan an indefinite hold. |
| 259 | A | force | Throw@1 | literal | During the return, move to avoid the opponent while tracking where your saber will reach you. |
| 260 | A | force | Drain@1, Throw@1 | literal | A throw used to deny Drain also delays your own FP recovery; recall before you need a Force response. |
| 261 | A | force | Push@1, Throw@1 | cost PUSH; cost THROW; sum | Push then throw spends %d plus %d FP, or %d FP; Push's counter stun can expose the target to 30 base damage. |
| 262 | A | force | Throw@3 | literal | Pull's counter stun and a flying blade can combine for 30 damage. |
| 263 | A | force | Throw@3 | literal | After a Grip release, a 30-base-damage throw is another threat, but spending its FP can leave no reserve for escape. |
| 264 | A | force | Throw@3 | literal | A throw can punish a Force counter's stun without committing you to a close kick; its clean base damage is 30. |
| 265 | A | force | Throw@3 | literal | After a blocked throw, repeated Pull attempts may spend FP without any HP return; change the next response. |
| 266 | A | force | Throw@1 | literal | After an unsuccessful throw, check your FP and recall the saber before entering close range. |
| 267 | A | force | Throw@1 | literal | Use a throw to pressure retreat, then keep enough distance to react if the opponent closes instead. |
| 268 | A | force | Pull@1, Throw@1 | literal | A successful pull-throw can push the fight toward a close kick; judge the target's movement first. |
| 269 | A | force | Throw@3 | literal | A target behind cover can recover FP while your saber stays out; holding a blocked line may lose your resource advantage. |
| 270 | A | force | Throw@1 | literal | A returning saber changes your attack options; create space until you can use it again. |
| 271 | A | force | Pull@1, Throw@1 | literal | For PTK, throw, Pull the target into the blade, then kick; hits dealing 30 and 20 total 50 damage. |
| 272 | A | any | none | value FLIPKICK_BASE_DAMAGE | A flipkick can deal %d base damage; Grip and other factors can alter the hit. |
| 273 | A | force | Pull@1, Throw@1 | literal | If the throw in a PTK is blocked, the kick can still threaten; do not assume both hits land. |
| 274 | A | any | none | literal | A kick's knockdown is not guaranteed; the target's state can affect the outcome. |
| 275 | A | any | none | literal | Do not commit to a grounded follow-up until the kick actually knocks the opponent down. |
| 276 | A | force | Grip@1 | literal | During Grip, a close opponent can kick. Distance reduces that counter's immediate reach. |
| 277 | A | force | Pull@1 | literal | Pull can set up a close kick, but the opponent's counterattack has the same short distance. |
| 278 | A | any | none | literal | After a kick, use the resulting spacing to decide between pursuit and retreat, not an automatic chain. |
| 279 | A | any | none | literal | After a flipkick lands, watch the knockdown before choosing whether to pursue or recover FP. |
| 280 | A | any | none | literal | At low HP, treat a close kick as a direct HP threat even with substantial armor remaining. |
| 281 | A | force | Pull@1, Throw@1 | literal | Mix pullkick and pull-throw-kick rather than committing to an identical entry every time. |
| 282 | A | force | Drain@1 | literal | Short Drain taps after successful attacks can keep pressure on a low-FP opponent while recovering HP. |
| 283 | A | force | Speed@1 | cost SPEED | Speed spends %d FP; close and stop at saber range rather than running past the target. |
| 284 | A | force | Pull@1 | cost PULL | Pull spends %d FP; confirm displacement before committing to a close kick. |
| 285 | A | force | Grip@1 | threshold GRIP; cost GRIP | Grip needs %d FP, takes %d on the grab plus hold ticks; release and track the target before swinging. |
| 286 | A | force | Push@1, Lightning@1 | cost PUSH | Push spends %d FP; keep that reserve after Lightning if you plan to Push away. |
| 287 | A | force | Pull@1, Throw@1 | literal | After a saber hit, PTK adds a throw and kick threat while the opponent recovers. |
| 288 | A | force | Absorb@1 | literal | Absorb, close distance, then use the saber: active defense does not guarantee the opponent cannot counter. |
| 289 | A | force | Protect@1 | literal | Protect, move off the attack line, then reassess FP: absorbing damage consumes resources. |
| 290 | A | force | Pull@1, Throw@1 | literal | Example: a 30 swing, 20 kick, 50 PTK and 30 throw total 130 damage if every hit deals those amounts. |
| 291 | A | force | Heal@1, Throw@1 | cost HEAL; cost THROW; sum | Heal then throw costs %d plus %d FP, or %d FP; a full-health player cannot use Heal. |
| 292 | A | force | Speed@1, Throw@1 | cost SPEED; cost THROW; sum | Speed plus throw costs %d + %d = %d FP; the low reserve can deny Drain healing but leaves you exposed. |
| 293 | A | force | Heal@1, Absorb@1 | cost ABSORB; cost HEAL; sum | Absorb and Heal cost %d plus %d FP, or %d FP before Absorb's ongoing drain. |
| 294 | A | force | Drain@1 | literal | An opponent can counter a long Drain hold: leave enough FP and space to react. |
| 295 | A | force | Pull@1, Throw@1 | cost PULL; cost THROW; sum; value THROW_BASE_DAMAGE | Pull %d plus throw %d FP totals %d FP; a clean throw has %d base damage. |
| 296 | A | force | Push@1, Pull@1, Grip@1 | literal | Break an enemy Grip with Push or Pull if you can target the attacker and have enough FP. |
| 297 | A | force | Drain@1 | literal | After escaping a drainlock, regenerate enough FP for a counter before entering the same Drain range. |
| 298 | A | force | none | literal | If the opponent moves behind cover, cancel the aimed follow-up and choose a new line. |
| 299 | A | force | none | literal | If a defensive power ends during a sequence, do not assume it remains active for the next hit. |
| 300 | A | force | none | literal | When a combination fails, identify whether aim, distance, FP or an enemy counter caused the failure. |
## Group C: personalized long-chain messages

These 100 templates are selected from recurring two-sided exchanges, not a
stock rotation. `%s` is the latest compact chain summary, with `You:` on the
left and `Me:` on the right; the stored signature retains the exact action
order even when the label is abbreviated. Every message has two `%d` inputs.
Their meaning is stated in the table below. Counts refer to matching bounded
windows out of all observations of that chain against the same opponent kind,
not the total number of duels. Evidence must recur in two distinct duels.
Bot-success counts can span different bots; the latest summary concerns the
bot giving the message.

The full capture, confidence, recovery-readiness and cooldown conditions,
historical release sample and executable query are in
`tutorial-sequence-evidence.md`. Numerical combo examples are illustrative
base arithmetic, not guarantees that every hit landed or that an untried
counter would work. Damage totals for saber-reply messages cover the whole
exchange, not just saber hits.

| # | Evidence theme | Inputs after chain summary | Message |
|---|---|---|---|
| C001 | Poor Force | matching windows; all observations | %s: No damage credited, worse Force balance in %d/%d attempts; try a saber reply. |
| C002 | Poor Force | matching windows; all observations | %s: No damage and net Force loss in %d/%d attempts; retreat briefly to rebuild. |
| C003 | Poor Force | matching windows; all observations | %s: %d/%d attempts: zero credited damage, worse Force balance; save Force for defense. |
| C004 | Poor Force | matching windows; all observations | %s: %d/%d no-damage FP losses; don't pay for a second Pull before the first throw arrives. |
| C005 | Poor Force | matching windows; all observations | %s: %d/%d attempts had no credited damage and worse net Force; reset before another attack. |
| C006 | Poor Force | matching windows; all observations | %s: %d/%d no-damage FP losses. Pull+Throw costs 40 FP for 30 damage. |
| C007 | Poor Force | matching windows; all observations | %s: %d/%d attempts: no damage credited, net Force down; break off and recover. |
| C008 | Poor Force | matching windows; all observations | %s: %d/%d no-damage FP losses; let my kick finish, then test a saber reply instead of casting. |
| C009 | Poor Force | matching windows; all observations | %s: %d/%d attempts had no damage and lost Force; recover before returning. |
| C010 | Poor Force | matching windows; all observations | %s: No damage credited, Force balance worsened in %d/%d attempts; test a low-cost saber option. |
| C011 | Drain Exposure | matching windows; all observations | %s: Drain active in %d/%d attempts; net Force fell, own Force ended under 20. Make space. |
| C012 | Drain Exposure | matching windows; all observations | %s: Drain active in %d/%d attempts; net Force fell, your Force ended under 20. Reset. |
| C013 | Drain Exposure | matching windows; all observations | %s: %d/%d ended below 20 FP with my Drain active earlier; another Pull delays recovery. |
| C014 | Drain Exposure | matching windows; all observations | %s: Drain active, net Force down, your Force under 20 at end: %d/%d attempts. Save reserve. |
| C015 | Drain Exposure | matching windows; all observations | %s: %d/%d attempts: Drain active, net Force fell, your Force ended below 20; break contact. |
| C016 | Drain Exposure | matching windows; all observations | %s: %d/%d fell below 20 FP with my Drain earlier; break range before spending on a reply. |
| C017 | Drain Exposure | matching windows; all observations | %s: %d/%d fell below 20 FP with my Drain earlier; break line of sight to recover. |
| C018 | Drain Exposure | matching windows; all observations | %s: %d/%d attempts ended below 20 Force after Drain; break contact. |
| C019 | Drain Exposure | matching windows; all observations | %s: %d/%d FP losses under 20 with my Drain earlier; rebuild first, not another costly PTK. |
| C020 | Drain Exposure | matching windows; all observations | %s: Net Force fell in %d/%d attempts with Drain active and your Force under 20; reset. |
| C021 | Low Health | trainee HP; opponent HP | %s: Attack at %d HP vs %d; no recovery followed. Use the available Heal or Drain. |
| C022 | Low Health | trainee HP; opponent HP | %s: Later attack: %d HP to their %d; Heal or Drain was available, but unused afterward. |
| C023 | Low Health | trainee HP; opponent HP | %s: You attacked at %d HP vs %d; no recovery followed. Use available Heal or Drain. |
| C024 | Low Health | trainee HP; opponent HP | %s: %d HP vs %d, still attacking; recovery was usable. Make room to Heal or reach with Drain. |
| C025 | Low Health | trainee HP; opponent HP | %s: %d HP to their %d at attack; no later recovery attempt. Heal or Drain was available. |
| C026 | Low Health | trainee HP; opponent HP | %s: Attack snapshot: %d HP vs %d; no recovery followed. Use the available Heal or Drain. |
| C027 | Low Health | trainee HP; opponent HP | %s: Later attack at %d HP, they had %d; no recovery followed though Heal or Drain was legal. |
| C028 | Low Health | trainee HP; opponent HP | %s: %d HP vs %d, no recovery; Heal/Drain was usable. Recover before trying the same entry. |
| C029 | Low Health | trainee HP; opponent HP | %s: At the later attack: %d HP vs %d; no recovery followed; Heal or Drain was available. |
| C030 | Low Health | trainee HP; opponent HP | %s: %d HP against their %d at attack; recovery wasn't tried despite legal Heal or Drain. |
| C031 | Force Deficit | trainee FP; opponent FP | %s: At attack: %d own Force to their %d; retreat briefly and rebuild your reserve. |
| C032 | Force Deficit | trainee FP; opponent FP | %s: You had %d Force, they had %d; avoid optional casts until you recover. |
| C033 | Force Deficit | trainee FP; opponent FP | %s: At attack: %d own Force, %d theirs; step back and regain Force. |
| C034 | Force Deficit | trainee FP; opponent FP | %s: %d FP vs my %d; a saber reply to PTK can return damage without paying for another Pull. |
| C035 | Force Deficit | trainee FP; opponent FP | %s: %d own Force to their %d; a saber reply avoids extra activation costs. |
| C036 | Force Deficit | trainee FP; opponent FP | %s: At attack: %d own Force vs %d theirs; save reserve for defense, not optional casts. |
| C037 | Force Deficit | trainee FP; opponent FP | %s: %d FP vs my %d; Pull+Throw costs 40 FP in the base example. Repeating it widens the gap. |
| C038 | Force Deficit | trainee FP; opponent FP | %s: Attack snapshot: %d Force for you, %d for them; wait for a useful opening. |
| C039 | Force Deficit | trainee FP; opponent FP | %s: You had %d Force to their %d; favor a low-cost reply while recovering. |
| C040 | Force Deficit | trainee FP; opponent FP | %s: %d own Force against their %d at attack; conserve it for a meaningful response. |
| C041 | Vs Ptk | matching windows; all observations | %s: Observed PTK with bad HP/AP trades in %d/%d attempts; reset your defense. |
| C042 | Vs Ptk | matching windows; all observations | %s: Observed PTK, poor trades: %d/%d attempts; saber reply during recovery can save Force. |
| C043 | Vs Ptk | matching windows; all observations | %s: %d/%d bad trades with my PTK; test a saber swing as my kick ends, rather than a second Pull. |
| C044 | Vs Ptk | matching windows; all observations | %s: %d/%d bad trades with my PTK; vary your saber entry between my throw and kick, not every cast. |
| C045 | Vs Ptk | matching windows; all observations | %s: Observed PTK, %d/%d negative HP/AP trades; retreat to regain Force before re-entry. |
| C046 | Vs Ptk | matching windows; all observations | %s: %d/%d poor trades alongside observed PTK; answer with saber to conserve Force. |
| C047 | Vs Ptk | matching windows; all observations | %s: %d/%d bad PTK trades. Example: 30 saber + 30 throw + 20 kick = 80 damage if all land. |
| C048 | Vs Ptk | matching windows; all observations | %s: %d/%d negative trades with PTK observed; avoid spending Force on a repeated plan. |
| C049 | Vs Ptk | matching windows; all observations | %s: Observed PTK accompanied %d/%d poor trades; reset defense, then choose a new entry. |
| C050 | Vs Ptk | matching windows; all observations | %s: %d/%d bad PTK trades; a fresh Pull+Throw example costs 40 FP for 30 damage if it lands. |
| C051 | Vs Pk | matching windows; all observations | %s: Observed PK with bad HP/AP trades in %d/%d attempts; change your response. |
| C052 | Vs Pk | matching windows; all observations | %s: PK pattern, %d/%d poor trades; a saber reply during recovery can conserve Force. |
| C053 | Vs Pk | matching windows; all observations | %s: %d/%d bad PK trades; test a saber reply after my kick. Pull's base cost is 20 FP. |
| C054 | Vs Pk | matching windows; all observations | %s: Bad trades in %d/%d attempts with PK observed; retreat and recover before re-engaging. |
| C055 | Vs Pk | matching windows; all observations | %s: %d/%d bad PK trades; rebuild FP before re-entry. Under 20, another Pull can move you. |
| C056 | Vs Pk | matching windows; all observations | %s: %d/%d poor trades alongside observed PK; consider a low-cost saber answer. |
| C057 | Vs Pk | matching windows; all observations | %s: PK observed in %d/%d negative-trade attempts; vary your defense after the exchange. |
| C058 | Vs Pk | matching windows; all observations | %s: %d/%d bad PK trades; let the kick pass, then test a saber hit instead of matching Pulls. |
| C059 | Vs Pk | matching windows; all observations | %s: Observed PK and %d/%d bad trades; make space, then return with a different plan. |
| C060 | Vs Pk | matching windows; all observations | %s: %d/%d negative trades alongside observed PK; don't spend Force just to repeat a plan. |
| C061 | Vs Gk | matching windows; all observations | %s: GK observed in %d/%d bad HP/AP trades; break the hold before choke. |
| C062 | Vs Gk | matching windows; all observations | %s: %d/%d bad GK trades; level-3 choke adds 40 base damage. Break the hold before that arrives. |
| C063 | Vs Gk | matching windows; all observations | %s: %d/%d negative trades with observed GK; if gripped, break hold first, then make space. |
| C064 | Vs Gk | matching windows; all observations | %s: Bad trades in %d/%d attempts with GK observed; if gripped, save Force for escape. |
| C065 | Vs Gk | matching windows; all observations | %s: Observed GK, %d/%d poor trades; if held, break free before attacking. |
| C066 | Vs Gk | matching windows; all observations | %s: %d/%d bad GK trades. Three 20-damage kicks + 40 choke = 100 HP; escape before the choke. |
| C067 | Vs Gk | matching windows; all observations | %s: GK observed in %d/%d negative-trade attempts; reset after escaping, then recover. |
| C068 | Vs Gk | matching windows; all observations | %s: %d/%d bad GK trades; if you have Rage and 50 FP, use it before choke, then escape. |
| C069 | Vs Gk | matching windows; all observations | %s: Observed GK accompanied %d/%d bad trades; if held, prioritize escape over attack. |
| C070 | Vs Gk | matching windows; all observations | %s: %d/%d negative trades alongside GK; if gripped, break hold, retreat, and rebuild Force. |
| C071 | Vs Saber | matching windows; all observations | %s: Saber swings with bad HP/AP trades in %d/%d attempts; defend, then reset. |
| C072 | Vs Saber | matching windows; all observations | %s: %d/%d poor trades with observed swings; retreat after the exchange to recover. |
| C073 | Vs Saber | matching windows; all observations | %s: Negative trades in %d/%d swing patterns; choose a defensive reply before re-entry. |
| C074 | Vs Saber | matching windows; all observations | %s: %d/%d bad saber trades; test a reply as my swing recovers, not another Pull into its arc. |
| C075 | Vs Saber | matching windows; all observations | %s: %d/%d poor trades during swing patterns; use a saber defense to spare Force. |
| C076 | Vs Saber | matching windows; all observations | %s: Saber pattern with %d/%d negative trades; reset defense before countering. |
| C077 | Vs Saber | matching windows; all observations | %s: %d/%d bad saber trades; vary when you enter between my swings instead of charging every time. |
| C078 | Vs Saber | matching windows; all observations | %s: Observed saber swings and %d/%d poor trades; save Force for defense. |
| C079 | Vs Saber | matching windows; all observations | %s: %d/%d negative trades vs swings; disengage briefly rather than answer each one. |
| C080 | Vs Saber | matching windows; all observations | %s: Poor exchanges in %d/%d saber attempts; keep a low-cost defense ready. |
| C081 | Saber Reply | exchange damage dealt; taken | %s: Whole-window totals: %d dealt, %d taken; keep saber as a low-cost option. |
| C082 | Saber Reply | exchange damage dealt; taken | %s: %d damage dealt vs %d taken, with saber replies and a good FP trade; keep that option. |
| C083 | Saber Reply | exchange damage dealt; taken | %s: Window-wide damage was %d dealt, %d taken; consider a saber reply to save Force. |
| C084 | Saber Reply | exchange damage dealt; taken | %s: %d dealt vs %d taken across this chain; you kept pace in FP with saber replies, too. |
| C085 | Saber Reply | exchange damage dealt; taken | %s: %d dealt vs %d taken across all attacks; keep the saber reply before adding a costly Pull. |
| C086 | Saber Reply | exchange damage dealt; taken | %s: Window totals were %d dealt, %d taken; preserve Force with a saber response when useful. |
| C087 | Saber Reply | exchange damage dealt; taken | %s: %d dealt vs %d taken across this chain; your saber replies coincided with a better trade. |
| C088 | Saber Reply | exchange damage dealt; taken | %s: You dealt %d and took %d overall; this positive exchange kept pace in net Force. |
| C089 | Saber Reply | exchange damage dealt; taken | %s: Across all actions: %d dealt, %d taken; favor a saber answer over extra Force costs. |
| C090 | Saber Reply | exchange damage dealt; taken | %s: %d dealt vs %d taken across this chain; fewer extra casts may preserve that FP advantage. |
| C091 | Bot Success | matching windows; all observations | %s: Repeated habit: %d/%d positive trades vs bots in won duels; humans may read it differently. |
| C092 | Bot Success | matching windows; all observations | %s: This pattern: %d/%d positive bot exchanges in won duels; people may answer another way. |
| C093 | Bot Success | matching windows; all observations | %s: %d/%d positive trades vs bots in won duels; human opponents may read the repeat. |
| C094 | Bot Success | matching windows; all observations | %s: Your repeated chain had %d/%d positive bot trades in won duels; human replies can differ. |
| C095 | Bot Success | matching windows; all observations | %s: This habit: %d/%d positive bot trades in won duels; don't assume people will copy it. |
| C096 | Bot Success | matching windows; all observations | %s: %d/%d positive exchanges with bots in won duels; a person may recognize the repeat. |
| C097 | Bot Success | matching windows; all observations | %s: Your repeated sequence: %d/%d positive bot trades in won duels; human reads may differ. |
| C098 | Bot Success | matching windows; all observations | %s: %d/%d bot exchanges were positive in won duels; vary the habit if a human adapts. |
| C099 | Bot Success | matching windows; all observations | %s: This repeated approach had %d/%d positive bot trades in won duels; human responses vary. |
| C100 | Bot Success | matching windows; all observations | %s: %d/%d positive bot trades in won duels; use the lesson cautiously against people. |
