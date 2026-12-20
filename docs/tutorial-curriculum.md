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

The catalog contains 113 foundation (Tier B) and 110 advanced
decision-making (Tier A) lessons, followed by 90 evidence-selected,
personalized long-chain messages in **Group C** below. The introductory lessons
cover controls and health, Push/Pull, strafe-jumping, then flipkick and
sidekick. Subsequent lessons follow the
topic order below, except that three knockdown-recovery lessons are prioritized
after the first six controls and health lessons in Force duels. Their appended
IDs preserve existing lesson progress; unavailable power-specific lessons remain
eligible later. Advanced Tier A lessons are not moved ahead of the
foundation curriculum for new learners.
Force duels activate loss coaching. Players with at least ten saber or Force
duels and three wins, evidenced by stored tracked summaries, rated duel history
or the current session, are treated as experienced. Tutorial-history duel
counts can contribute to the total but do not by themselves prove wins.
Other beginner signals include losing more than winning, low Push or Pull,
level 3 Lightning, level 2+ Mind Trick, and no observed flipkick.
A winning session record offsets one such signal. Group C pattern advice is
selected after qualifying Force-duel losses, not draws. A win against a bot
instead earns the next unseen fact from a separate ordered advanced-reward
list, independent of beginner status and curriculum progress; it does not
advance the lesson catalog. Saber-duel wins and losses can deliver an eligible
mode-independent curriculum lesson, while Force-duel-only lessons remain
filtered out. A player who has started beginner lessons can finish eligible
beginner lessons after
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
account or guest identity. This reordered catalog uses a new progress-table
version so old numeric lesson indices cannot incorrectly mark different
lessons as seen. Older lesson records are left untouched; some lessons may be
offered again. Unavailable or unrenderable lessons remain unheard and may be
offered later if they become eligible; the catalog does not wrap.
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
Personalized advice requires three informative tracked Force duels, with
matching evidence recurring in at least two distinct duels. Group C counts
refer to matching bounded exchange windows versus all observed windows for
that chain and opponent kind. Bot-success evidence aggregates across bots;
the message still summarizes the latest chain. Chain summaries retain the `You:`/`Me:` sides and are abbreviated to keep
rendered messages below 150 bytes. After ten saber duels in a session, a bot
may suggest a Force duel once to a beginner.
The follow-up explains `/bind key engage_fullforceduel` (with the desired key
in place of `key`) and the Force-duel binding in the TaystJK controls menu.
Arcade duels do not produce tutorial lessons.
In-game lesson text highlights Force points in cyan (`^5`), health, damage and
armor in red (`^1`), and named attacks and core concepts such as
PK, GK, PTK and drainlock in yellow (`^3`). The base lesson text and initial
prompt are white (`^7`); the initial prompt only says to type yes or no. The
catalog below omits color codes for readability. The early recovery messages cover
sideways Drain rolls, the risks of a jump kick-up, and Push + jump.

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

---

## Catalog

### Tier B: Foundation (110 Messages — Core Mechanics & Step-by-Step Drills)

#### B1. Controls, Loadout & Early Health Management (1–6)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 1 | B | force | none | literal | Bind Push, Pull, Throw, Grip, Drain, and Heal to keys near WASD so you never cycle powers mid-duel. |
| 2 | B | force | none | literal | Place Grip on a key that lets you keep fingers free for WASD and jump so you can steer and kick cleanly. |
| 3 | B | force | none | literal | Bind Drain to an accessible key like Shift so you can tap or hold Drain while moving and aiming smoothly. |
| 4 | B | force | none | literal | Run level 3 Push, Pull, and Saber Throw; take level 3 Drain on Dark Side, or Heal and Absorb on Light Side. |
| 5 | B | force | none | literal | Heal or Drain often in force duels: damage happens fast, so build toward 100 HP before spending heavy FP on attacks. |
| 6 | B | any | none | literal | Manage your HP lead: at 80 HP vs 40, press steadily while keeping 20+ FP for Pull; at 40 HP vs 80, make space to Drain. |

#### B2. Push & Pull Fundamentals (7–17)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 7 | B | force | Push@1 | cost PUSH | Push spends %d FP to knock opponents back, creating breathing room when you need space or an interrupt. |
| 8 | B | force | Pull@1 | cost PULL | Pull spends %d FP to yank opponents toward you, setting up close-range kicks and saber attacks. |
| 9 | B | force | Push@1, Pull@1 | literal | Pull executes faster than Push, letting you recover first and start follow-up attacks sooner. |
| 10 | B | force | Push@1, Pull@1 | literal | Push is slightly slower than Pull, and creates a Grounded Stun when a grounded defender counters it. |
| 11 | B | force | Push@1, Pull@1 | literal | Grounded Stun happens on grounded targets with 20+ FP; Push's slightly longer stun opens a clean saber throw. |
| 12 | B | force | Push@1, Pull@1 | literal | Displacement applies to airborne targets and grounded targets under 20 FP—Push and Pull move them instead of stunning. |
| 13 | B | force | Push@1, Pull@1 | literal | Swinging your saber or channeling Force powers also leaves you open to displacement instead of a Grounded Stun. |
| 14 | B | force | Push@1 | literal | Push toward open space rather than into a nearby wall so the opponent does not rebound right back into saber range. |
| 15 | B | any | none | literal | Avoid getting backed into walls and corners; bait a Push, Pull, and/or flipkick as a last resort. |
| 16 | B | force | Pull@1 | literal | Spam Pull to bring an escaping opponent back into range—if they are running, they have a disadvantage or want range. |
| 17 | B | force | Push@1, Pull@1 | literal | Players below 20 FP lose their Grounded Stun, leaving them wide open to displacement and follow-up kicks. |

#### B3. Foundational Strafe Jumping (18–21)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 18 | B | any | none | literal | Strafe jump by holding W + A or W + D, jumping, and turning smoothly toward your strafe side to build speed. |
| 19 | B | any | none | literal | Aim roughly 20 to 30 degrees off your travel direction while strafe jumping—widening slightly as your speed builds. |
| 20 | B | any | none | literal | Keep your yaw turn slow and steady in the air—jerking your view too fast overshoots the angle and loses speed. |
| 21 | B | any | none | literal | Keep hopping during duels: chaining strafe jumps accelerates your speed and keeps your landing spot hard to read. |

#### B4. Flipkick & Sidekick Mechanics (22–31)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 22 | B | any | none | literal | Flipkick is a wall-flip off your opponent: get close, hold forward, and double-tap jump as you rise into them. |
| 23 | B | any | none | value FLIPKICK_BASE_DAMAGE | Flipkick deals %d base damage, bypasses armor completely, and knocks opponents flat onto the ground. |
| 24 | B | any | none | literal | You only need to hold forward during the two jump taps of a flipkick; once airborne, steer freely with WASD. |
| 25 | B | any | none | literal | Hold backward after triggering a flipkick to bounce up to ten feet away from close-range saber retaliation. |
| 26 | B | any | none | literal | Keep holding forward through a flipkick to land directly on top of your target for an immediate second kick. |
| 27 | B | any | none | literal | You can trigger Force powers like Pull mid-flipkick, and your Force pool continues regenerating while you are airborne. |
| 28 | B | any | none | literal | Sidekick (hold A or D and tap jump once) executes faster than flipkick and delivers strong horizontal knockback. |
| 29 | B | any | none | literal | Sidekick halts your Force regeneration until your feet touch the ground—strafe away immediately after landing the kick. |
| 30 | B | any | none | literal | In TaystJK, you can bind flipkick directly in the JAPro controls menu instead of timing double-jumps manually. |
| 31 | B | any | none | literal | Approach at a slight angle before flipkicking so a missed kick leaves you beside their swing arc rather than in front. |

#### B5. Pullkick (PK) Execution (32–41)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 32 | B | force | Pull@1 | cost PULL | Pullkick (PK) is your bread and butter: spend %d FP to Pull a displaced or vulnerable target, then flipkick on arrival. |
| 33 | B | force | Pull@1 | literal | Look directly at your target when pulling for a PK and press flipkick roughly half a second after the Pull connects. |
| 34 | B | force | Pull@1 | literal | Pull opponents for a PK while they are jumping, knocked down, swinging their saber, or using Drain, Grip, or Speed. |
| 35 | B | force | Pull@1 | literal | When pulling a knocked-down opponent, pause briefly before kicking so they do not slide underneath you. |
| 36 | B | force | Pull@1 | literal | Pulling an airborne target into a flipkick knocks them flat—follow immediately with a second PK while they are down. |
| 37 | B | force | Pull@1 | literal | If they push you away after a knockdown PK, Pull again right away to bring them back into range. |
| 38 | B | force | Pull@1 | literal | Chain PKs rapidly by pressing Pull while still airborne in your flipkick to close the gap before they stand up. |
| 39 | B | force | Pull@1 | literal | When a knocked-down opponent stays flat, they are 40% harder to hit with a raw flipkick—Pull them first to line up the kick. |
| 40 | B | force | Pull@1 | literal | Pulling an opponent near a wall shortens their travel distance—trigger your flipkick earlier than you would in open space. |
| 41 | B | force | Pull@1 | literal | Confirm that your Pull actually displaced the target before committing to the flipkick so you do not jump into a swing. |

#### B6. Grip Defense & Gripkick (GK) Basics (42–54)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 42 | B | force | Grip@1 | threshold GRIP; cost GRIP | Grip requires %d FP to start and spends %d FP on grab, plus 1 FP per hold tick—save enough FP to kick or escape. |
| 43 | B | force | Grip@1 | literal | A gripped target naturally hovers ten feet in front of your crosshair, and you run and jump faster than they drift. |
| 44 | B | force | Grip@1 | literal | Look downward while holding Grip—since your target cannot pass through the floor, they slide right next to your feet. |
| 45 | B | force | Grip@1 | literal | Gripkick (GK): Grip your target, look down to pull them close, and flipkick while holding them in place. |
| 46 | B | force | Grip@3 | literal | Level 3 Grip deals 40 choke damage after 3 seconds; three 20-damage kicks plus choke equals 100 HP. |
| 47 | B | force | Push@1, Pull@1 | literal | To break an enemy Grip, read the backdrop to spot where they stand, snap your aim to them, and Pull or Push. |
| 48 | B | force | Push@1, Pull@1 | literal | Pull recovers faster (up to 4 pulls per Grip vs 3 pushes) to counter close; Push helps push them away when low on HP. |
| 49 | B | force | Grip@1 | literal | Never bring a gripped opponent back to the same room backdrop between kicks, or they will snap-turn and Pull free. |
| 50 | B | force | Grip@1 | literal | Shift your angle around the room between each kick in a GK so the opponent loses track of your position. |
| 51 | B | force | Grip@1 | literal | Grip from mid-range rather than point-blank so the victim cannot immediately flipkick you during the grab animation. |
| 52 | B | force | Grip@1 | literal | Grip when your opponent is focused elsewhere or mid-fan rather than charging straight into their crosshair. |
| 53 | B | force | Grip@1 | literal | After Grip ends or breaks, check where the target landed before swinging so you do not slash empty air. |
| 54 | B | any | none | literal | Vary your PK and GK entries with lateral strafe jumps so your opponent cannot pre-swing into a straight-line rush. |

#### B7. Saber Throw & Pull-Throw-Kick (PTK) (55–66)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 55 | B | force | Throw@1 | value THROW_BASE_DAMAGE | Saber throw deals %d base damage on contact and catches opponents while they swing, cast Force, or recover. |
| 56 | B | force | Throw@1 | cost THROW | Throw spends %d FP on launch, and your normal Force regeneration pauses while the blade is flying through the air. |
| 57 | B | force | Throw@3 | literal | Aim level 3 Throw like a laser pointer: your flying blade steers straight toward whatever surface or player you trace. |
| 58 | B | force | Throw@3 | literal | If you throw far across the room and then aim at a nearby wall, your blade immediately backtracks to the new point. |
| 59 | B | force | Throw@3 | literal | Start throws aimed directly at your opponent, then flick your crosshair to an unguarded side at the last instant to hit. |
| 60 | B | force | Throw@3 | literal | Leading a throw too early to one side lets your opponent turn and block—hide the curve until the blade closes in. |
| 61 | B | force | Push@1, Throw@1 | cost PUSH; cost THROW; sum | Push (%d FP) + Throw (%d FP) costs %d FP; use Push's longer Grounded Stun to hold them still for the flying blade. |
| 62 | B | force | Pull@1, Throw@1 | cost PULL; cost THROW; sum; value THROW_BASE_DAMAGE | Pull (%d FP) + Throw (%d FP) costs %d FP total; yank them into the blade's path for %d base damage. |
| 63 | B | force | Pull@1, Throw@1 | literal | Pull-Throw-Kick (PTK): throw your saber, Pull the target into the blade, then flipkick—30 throw + 20 kick deals 50 damage. |
| 64 | B | force | Pull@1, Throw@1 | literal | Sequence your PTK cleanly: launch the throw first, Pull them into the incoming blade, and flipkick as they arrive. |
| 65 | B | force | Pull@1, Throw@1 | literal | Chain 2 to 3 PTKs in a row against a panicked defender by starting the next throw as your flipkick lands. |
| 66 | B | force | Throw@1 | literal | Watch cover when throwing: walls block your blade's path and leave you unarmed while the saber travels back. |

#### B8. Saber Fanning, Shield Shaving & Yellow Poke (67–76)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 67 | B | any | none | literal | Fanning—sweeping your saber side-to-side while strafing—builds an active block box and shreds enemy shields. |
| 68 | B | any | none | literal | Use yellow stance for fast, agile fanning swings that let you stay mobile without locking yourself into slow animations. |
| 69 | B | any | none | literal | Shave their shields early: HP can be drained or healed back, but lost armor is gone for the rest of the duel. |
| 70 | B | any | none | literal | Fan straight into a predictable PK rush; you trade a small amount of HP while stripping away their unrecoverable shields. |
| 71 | B | any | none | literal | Once your opponent's shields are stripped, every late-game throw, kick, and lightning tick cuts straight into HP. |
| 72 | B | any | none | literal | Yellow poke: aim right of your target, swing right-to-left (D + attack), then turn back against the swing to isolate the blade. |
| 73 | B | any | none | literal | Turning back against a yellow poke swing isolates the blade inside their hitbox for extra damage through guards. |
| 74 | B | any | none | literal | Use yellow poke to punish opponents who open a duel with a reckless kata or stand still waiting for a Grounded Stun. |
| 75 | B | any | none | literal | Swipe-kick: with yellow or staff stance, step forward with a horizontal slash and immediately flipkick while they recover. |
| 76 | B | any | none | literal | Wall-running straight up: space out your initial jump taps to gain a higher starting point and jump off at the peak. |

#### B9. Foundational Drain & Health Economy (77–91)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 77 | B | force | Drain@1 | value DRAIN_SHOT_COST; value DRAIN_SHOT_MS | Drain needs 25 FP to start and fires every %d ms in %d-FP ticks; missing a line trace skips the FP cost. |
| 78 | B | force | Drain@1 | value DRAIN_TARGET_LOSS; value DRAIN_HEAL_GAIN | Each 5-FP Drain tick steals up to %d enemy FP and heals %d HP—giving you the full 4 HP even if they only had 1 FP left. |
| 79 | B | force | Drain@1 | literal | Drain Tap conversions: 1 tick (5 FP) steals 4 FP for 4 HP; 2 ticks (10 FP) steals 8 FP for 8 HP. |
| 80 | B | force | Drain@1 | literal | A Triple-Tap (15 FP) steals up to 12 FP for 12 HP; even if they only have 9 FP, that 3rd tick still takes 15 FP for 12 HP. |
| 81 | B | force | Drain@1 | literal | Because any leftover enemy FP in a tick still awards the full 4 HP, short 1- to 3-tick Drain taps give huge HP value. |
| 82 | B | force | Drain@1 | literal | Drain stops spending FP once your pool hits 20—never hold Drain down to 20 FP when you only needed a few ticks. |
| 83 | B | force | Drain@1 | literal | Over-draining down to 20 FP wastes your reserve and hands your opponent more Force than you have to counter. |
| 84 | B | force | Drain@1 | literal | Wait a split second before draining if your FP ends in 9 or 4 so you get a clean 5-FP tick down to 20 instead of stopping at 24. |
| 85 | B | force | Drain@1 | literal | Drain only heals missing HP—release it the instant you top off your health so extra ticks do not burn your FP pool. |
| 86 | B | force | Drain@1 | literal | Release Drain a split second early near full health because the power has a brief tail tick after you let go. |
| 87 | B | force | Drain@1 | literal | Drain multiplies its healing when hitting multiple targets in TFFA, restoring 4 HP per target on every clean tick. |
| 88 | B | force | Pull@1, Drain@1 | literal | Drainlock traps an opponent in repeated Drain ticks; keeping them below 20 FP removes Grounded Stun and opens PKs. |
| 89 | B | force | Drain@1 | literal | Stop fanning and tap Drain after a close exchange to shave shields and steal HP while your opponent recovers. |
| 90 | B | any | none | literal | Horizontal wall-running: hold forward along curved or flat walls to travel farther and faster in the same time. |
| 91 | B | any | none | literal | Hold backward during a horizontal wall-run to stall your distance and bait an opponent into misjudging your landing. |

#### B10. Defensive Powers, Speed & Knockdown Survival (92–110)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 92 | B | force | Heal@1 | cost HEAL; value HEAL_GAIN | Heal spends %d FP for %d HP (capped at max health); create space with Push or cover before casting. |
| 93 | B | force | Heal@1 | cost HEAL | Heal always spends %d FP even if you are only missing 5 HP—do not cast Heal near full health when FP is tight. |
| 94 | B | force | Heal@1, Push@1 | cost PUSH; cost HEAL; sum | Push (%d FP) + Heal (%d FP) costs %d FP; knock the attacker back first so they cannot punish your Heal animation. |
| 95 | B | force | Absorb@1 | cost ABSORB | Absorb spends %d FP to blunt Push, Pull, and Grip while converting incoming Force attacks into extra FP for you. |
| 96 | B | force | Grip@1 | literal | Against an Absorb user, hold Grip steady to drain their FP or switch to saber fanning—never waste Force on raw Push. |
| 97 | B | force | Protect@1 | cost PROTECT | Protect spends %d FP to cut incoming saber and kick damage, while Absorb handles Force powers—keep them distinct. |
| 98 | B | force | Protect@1, Absorb@1 | literal | Activating Protect, Absorb, or Rage switches off your previous defensive buff—recheck your active power after swapping. |
| 99 | B | force | Rage@1 | minimum RAGE; action cost RAGE | Rage needs %d FP and 10 HP to start, spending %d FP; activate level 3 Rage before Grip's choke lands to survive. |
| 100 | B | force | Rage@1 | literal | Triggering Rage before Grip's 40-damage choke saves that HP; once Grip ends, strafe out of Drain range before de-raging. |
| 101 | B | force | Rage@1, Drain@1 | literal | Keep at least 75 FP before popping Rage so you have 25 FP left to Drain back lost health right after de-raging. |
| 102 | B | force | Speed@1 | cost SPEED | Speed spends %d FP to burst across the arena; tap it to catch regenerating opponents, but brake before overshooting. |
| 103 | B | force | Speed@1 | literal | Use Speed around corners to surprise an anti-draining opponent, Drain with your remaining 50 FP, and escape cleanly. |
| 104 | B | any | none | literal | Know all 9 ways to survive a Gripkick: Pull, Push, Drain, Rage, counter-Grip, Absorb, Protect, Heal, and staying flat. |
| 105 | B | any | none | literal | When knocked down inside a Gripkick, stay flat—lying down makes you 40% harder to kick until you target-jump-Pull. |
| 106 | B | any | none | literal | In open combat, crouch + Push or Pull gets you off the ground fastest while immediately threatening a counter PK. |
| 107 | B | force | Drain@1 | literal | When knocked down at low HP, hold Drain while pressing A or D to steal health and roll 90 degrees away from throws. |
| 108 | B | any | none | literal | Use a forward get-up roll with directional steering to circle behind an opponent who tries to fan you while you are down. |
| 109 | B | force | Grip@1 | literal | Avoid slow backward get-ups in the open unless you Grip the attacker mid-animation and yank them behind your feet. |
| 110 | B | any | none | literal | Use no-force strafe jumps when repositioning to preserve your Force pool while still moving faster than a sprint. |

---

### Tier A: Advanced Decision-Making (110 Messages — Advanced Strafe Physics, Drain Mastery, Grip & Meta)

#### A1. Advanced Strafe-Jump Angles, Input Methods & Aerial Defense (111–122)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 111 | A | any | none | literal | Strafe jumping works because the engine caps single-axis speed; angling W + A/D near 20°–30° off-center adds acceleration. |
| 112 | A | any | none | literal | As your air speed climbs across jumps, the optimal acceleration angle widens slightly—keep your mouse yaw smooth and gradual. |
| 113 | A | any | none | literal | Fullbeat strafing alternates W + A and W + D on each jump with a smooth yaw switch, keeping your travel line straight. |
| 114 | A | any | none | literal | Halfbeat strafing holds a single strafe key (A or D) across multiple hops with slow continuous yaw for high-speed curves. |
| 115 | A | any | none | literal | Tap jump as briefly as possible on touchdown—holding jump down longer than needed trims your air acceleration rate. |
| 116 | A | any | none | literal | Start a strafe chain with a circle jump—turn ~45°–90° smoothly into your first jump while holding W + A/D for max launch speed. |
| 117 | A | any | none | literal | Crouch-jump when strafing laterally; your lit saber creates a large block box that deflects incoming throws mid-air. |
| 118 | A | any | none | literal | While crouch-jumping, only your top and bottom angles are exposed—keep your crosshair tracking the flying blade. |
| 119 | A | any | none | literal | Always crouch-jump during mid-range exchanges because a fast PTK can catch a standing strafe at any instant. |
| 120 | A | any | none | literal | Keep your crosshair on an incoming throw until half a second before impact, then glance at the thrower to spot a flank. |
| 121 | A | any | none | literal | Against a direct throw, strafe sideways first and watch whether the blade curves toward your new line before jumping. |
| 122 | A | force | Throw@1 | literal | Watch your opponent's returning saber just as closely as the outgoing throw—the return path still deals full contact damage. |

#### A2. Intermediate & Advanced Drain Mastery (123–138)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 123 | A | force | Drain@1 | value DRAIN_TARGET_REGEN_DELAY_MS; value DRAIN_SELF_REGEN_DELAY_MS | Drain delays their FP regen by %d ms vs your %d ms—you recover 5 FP sooner, letting you lock their Force pool down. |
| 124 | A | force | Drain@1 | literal | Because your Force regenerates 5 FP sooner after Drain, repeated triple-taps keep you at 20–35 FP while draining them dry. |
| 125 | A | force | Drain@1 | literal | Drain-Rise: once they are drainlocked, space out brief taps so your FP climbs to 40 (Toss-Kick) or 60 (Grip) while theirs stays dry. |
| 126 | A | force | Drain@1 | literal | Drain-rising to 40 FP sets up a Toss-Kick while your opponent is still locked under 20 FP without a Grounded Stun. |
| 127 | A | force | Speed@1, Drain@1 | literal | Drain-rise to 50 FP and pop Speed against a low-HP, drainlocked opponent to shred them with fast saber fans before they recover. |
| 128 | A | force | Grip@1, Drain@1 | literal | Drain-rising all the way to 60 FP lets you grab an opponent who has zero FP left to Pull out of your Grip. |
| 129 | A | force | Pull@1, Drain@1 | literal | Drain-Fall: with a big Force lead, alternate PK damage with timed Drain taps so they never reach 20 FP to break lock. |
| 130 | A | force | Pull@1, Drain@1 | literal | During a Drain-Fall, match each Drain tap's length to your last hit so you never over-drain and run out of PK Force. |
| 131 | A | force | Drain@1 | literal | Anti-Drain denies their heal: dump your FP with Throw or Speed so they gain nothing, or break line of sight around cover. |
| 132 | A | force | Drain@1, Throw@1 | literal | Against a throw-based anti-drainer, dodge the blade and tap Drain half a second after their saber returns while their FP is still low. |
| 133 | A | force | Pull@1, Drain@1 | literal | When an anti-drainer dumps their FP to zero with throws, punish them immediately with PK—they have no Force left to resist. |
| 134 | A | force | Drain@1 | literal | Break an enemy drainlock by rounding a corner to cut line of sight or strafing outside Drain range—never waste FP on panic casts. |
| 135 | A | force | Drain@1 | literal | Memorize exact Drain range so you never walk into saber range unnecessarily or miss a Drain and expose your position. |
| 136 | A | force | Drain@1 | literal | Missing Drain just outside range leaves your target's Force pool untouched, telling them immediately that they have the Force lead. |
| 137 | A | force | Drain@1 | literal | Roll-Drain: press Drain right before rolling sideways to dodge incoming PKs and throws while stealing HP around corners. |
| 138 | A | force | Drain@1 | literal | Use Roll-Drain to chase anti-drainers hugging corners—the roll closes distance while draining continuously through the motion. |

#### A3. Offensive Balance & Psychological Mindgames (139–152)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 139 | A | force | none | literal | Split your offense evenly: 1/3 PTK, 1/3 saber fanning/pokes, and 1/3 Grip—never rely on one predictable attack. |
| 140 | A | force | Grip@1 | literal | Save Grip for 15–20% of your offense; an unexpected Grip lands far more often than forcing grabs under pressure. |
| 141 | A | force | Grip@1 | literal | Never grip twice in a row—after one Grip attempt, switch to PTK or saber pressure so your opponent cannot time a pre-Pull. |
| 142 | A | force | none | literal | Copy-Cat-Catchon: opponents naturally mirror whatever attack you repeat—bait them with one style, then counter their copy. |
| 143 | A | force | none | literal | Wave a yellow fan in front of a saber-happy opponent to trigger Copy-Cat-Catchon, then punish their incoming fan with Throw or Grip. |
| 144 | A | force | Pull@1, Throw@1 | literal | Bait a PTK mirror with Copy-Cat-Catchon, then crouch-jump their throw and counter with a utility Grip or saber swipe. |
| 145 | A | force | none | literal | Stone Demeanor: hide your tells after taking a heavy staff kick—keep pressing briefly so they drop anti-drain and open up. |
| 146 | A | force | none | literal | Reverse Stone Demeanor: after taking a tiny 10-shield scratch, backward-strafe fast to bait them into reckless finisher attempts. |
| 147 | A | force | none | literal | Dead-On Run: sprint straight at a cautious opponent without fanning or casting, then veer off at 8–10 feet to force an early move. |
| 148 | A | any | none | literal | Side-Side Shifty: snap from forward/back movement into a sharp A/D strafe to dodge red swings and DFAs in the ping gap. |
| 149 | A | any | none | literal | After dodging a heavy swing with Side-Side Shifty, immediately retaliate with a PK or quick swipe before they recover. |
| 150 | A | any | none | literal | Sticky Crosshair: at low HP, keep your crosshair locked on their blade while circling with A/D + mouse turn to snap-break. |
| 151 | A | any | none | literal | Circle opponents using A or D plus opposite mouse turn rather than WASD diagonals so your crosshair never leaves their saber. |
| 152 | A | any | none | literal | Berserk only when both players are near death or you are trapped in a drainlock—overwhelm them with fast fans and kicks. |

#### A4. Map Control, Chase & Animation Tricks (153–162)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 153 | A | any | none | literal | Map mastery wins chases: memorize direct room-to-room strafe routes and exact gap jumps to cut off fleeing opponents. |
| 154 | A | any | none | literal | Chain no-force strafe jumps across wide gaps to overtake fleeing targets while arriving with a full 100-FP pool. |
| 155 | A | any | none | literal | Chase and fan simultaneously: swing while airborne and tap jump on every landing so you keep strafe momentum while slashing. |
| 156 | A | any | none | literal | Double-roll in the same direction to freeze your roll animation on your opponent's screen, hiding where your second roll ends. |
| 157 | A | any | none | literal | Repeat a forward staff kick twice in a row—the second kick turns invisible on your opponent's screen, catching fanners off guard. |
| 158 | A | any | none | literal | Place staff kicks where a rushing opponent is moving rather than where they stand to score clean 150-damage knockdowns. |
| 159 | A | any | none | literal | Hold the final pose of a butterfly or duals kata by tapping jump on each landing without pressing directional keys mid-touchdown. |
| 160 | A | any | none | literal | Maintain an immediate warm-up: drill strafe jumps, PK timing, and Drain taps before your first duel so you start at full speed. |
| 161 | A | any | none | literal | Practice comeback discipline when down 17 HP to 100: play pure Sticky Crosshair defense, shave shields, and punish every overextension. |
| 162 | A | any | none | literal | Identify why a combo failed—aim, spacing, FP cost, or a counter—and adjust your next entry instead of forcing the same line. |

#### A5. Grip Mastery: Train Tracks, Velocity & Angles (163–178)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 163 | A | force | Grip@1 | literal | The server updates your gripped target's destination six times per second—smoothly space your turns like train tracks so they never stall. |
| 164 | A | force | Grip@1 | literal | Jerking your crosshair wildly back and forth in Grip causes your target to stall in mid-air and gives them an easy Pull break. |
| 165 | A | force | Grip@1 | literal | Move gripped targets at maximum velocity at all times—time your sudden directional shifts right as they turn to Pull out. |
| 166 | A | force | Grip@1 | literal | Short yanks snap your view to a new angle before the target finishes traveling, pulling them in tight, fast straight-line cuts. |
| 167 | A | force | Grip@1 | literal | Avoid long yanks in Grip—waiting for the target to reach the end of a wide track gives them time to read your angle and Pull. |
| 168 | A | force | Grip@1 | literal | Outer revolutions orbit a gripped target at max 10-foot radius using a smooth turn speed around cl_yawspeed 235. |
| 169 | A | force | Grip@1 | literal | Inner revolutions turn faster (up to cl_yawspeed 310), pulling the target into a tighter, faster arc right around your body. |
| 170 | A | force | Grip@1 | literal | Alternate between outer and inner revolutions mid-Grip so your victim cannot predict your radial distance or turn speed. |
| 171 | A | force | Grip@1 | literal | Randomize your Grip kick angles by 120°–210° around the room rather than predictable 90° or 180° turns. |
| 172 | A | force | Grip@1 | literal | Never use a sidekick to bring a gripped target back in front of the same room backdrop you used on the previous kick. |
| 173 | A | force | Grip@1 | literal | Pre-kick in Grip: trigger your flipkick slightly before the target reaches the track on your screen to beat server ping delay. |
| 174 | A | force | Grip@1 | literal | Overkick: whip your gripped target in a tight vertical arc directly over your head and flipkick as they drop down the front. |
| 175 | A | force | Grip@1 | literal | Hold backward after an overkick so your airborne momentum carries you cleanly into position for a second arc. |
| 176 | A | force | Grip@1 | literal | Underkick: look straight down to flipkick first, then 180 and hold back to sweep the target underneath you to the far side. |
| 177 | A | force | Grip@1 | literal | Air-kick in Grip: pause slightly between your two flipkick jumps to strike higher and keep your victim suspended off the floor. |
| 178 | A | force | Grip@1 | literal | Thunderkick: pull your gripped target directly above your head, crouch, and sidekick to launch them diagonally at high speed. |

#### A6. Named GK Tech, Grip Starts & Post-Grip Finishers (179–198)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 179 | A | force | Grip@1 | literal | Watch sidekick Force costs inside Grip: three sidekicks burn 48 FP and stall regen, leaving zero FP for a post-Grip PK. |
| 180 | A | force | Grip@1 | literal | Pump-fake Grip starts: yank up briefly so they 180 and look down to Pull, then drop them right back in front of you. |
| 181 | A | force | Grip@1 | literal | Inside Turning: flick fast in the opposite direction to pull your target across a tight inner arc toward your other side. |
| 182 | A | force | Grip@1 | literal | Merry-go-Round: hold your gripped target stationary while you orbit around them with WASD, reversing direction mid-spin. |
| 183 | A | force | Grip@1 | literal | Roll-Over GK start: roll sideways, Grip mid-roll, and whip the target over you with a 150°–210° inner revolution. |
| 184 | A | force | Grip@1 | literal | Loop-d-Loop: underkick your gripped target, then arc them straight back over your head in a continuous vertical loop. |
| 185 | A | force | Grip@1 | literal | Intercept Thunderkick: yank wide, 180-yank them straight into your body, and crouch-sidekick as they pass overhead. |
| 186 | A | force | Grip@1 | literal | Axial Fake-Out: hold your victim directly above or below you while strafing in all four directions so they cannot tell which way to 180. |
| 187 | A | force | Grip@1 | literal | Sector-GK: flipkick upward, yank 120° to one side, and strafe over your target to land on their blind side before they Pull. |
| 188 | A | force | Pull@1, Grip@1, Throw@1 | literal | Throw-Toss-Kick: yank your gripped target straight up, release Grip so they fly behind you, then 180 and PTK their down-Pull. |
| 189 | A | force | Grip@1 | literal | Utility Grip: if their saber is mid-throw, hold them at steady speed so the blade stays out of their hand and they cannot Pull. |
| 190 | A | force | Grip@1 | literal | Undergripping just outside Grip range flickers your hand and wastes 20 FP; learn exact lock-on distance before committing. |
| 191 | A | force | Grip@1 | literal | Manipulate your victim's mind's eye by moving them first, then strafing yourself while keeping them pinned in one spot. |
| 192 | A | force | Grip@1 | literal | Pre-pull right before rolling into a Grip start—the brief Pull stun guarantees you win the Grip grab first. |
| 193 | A | force | Pull@1, Grip@1 | literal | Vertical PK: aim slightly above an airborne target so they land at your feet rather than your head, and delay your second jump. |
| 194 | A | force | Pull@1, Grip@1 | literal | Post-Grip finisher: if they survive and jump away to Drain, immediately vertical-PK into their airborne escape path. |
| 195 | A | force | Pull@1, Grip@1, Throw@1 | literal | Combine a saber throw with a vertical PK post-Grip to dump your FP to zero, denying their Drain while hitting them mid-air. |
| 196 | A | force | Push@1, Pull@1, Grip@1 | literal | If they survive Grip and roll away, stun them with Push or Pull to interrupt their Drain and finish with a kick. |
| 197 | A | force | Speed@1, Grip@1 | literal | Post-Grip Speed trap: pop Speed and stand still until they try to Drain, then burst forward into a finishing kick. |
| 198 | A | force | Grip@1 | value GRIP_HOLD_COST; value GRIP_HOLD_MS | Grip drains %d FP every %d ms after grab; track your remaining FP during long holds so you always have 20 FP to finish. |

#### A7. Rolling Combos, Toss Rejection & Meta Counters (199–220)

| # | Tier | Mode | Required | Format inputs | Message |
|---:|:---:|:---:|---|---|---|
| 199 | A | force | Pull@1, Throw@1 | literal | Toss Kick: throw your saber at close range and immediately Pull-kick so the blade strikes first and your flipkick lands second. |
| 200 | A | force | Pull@1, Throw@1 | literal | Landing two Toss Kicks in a row deals 100 combined HP and shield damage—follow with Push after the second kick to reset safely. |
| 201 | A | force | Pull@1, Throw@1 | literal | Roll-PTK: launch your saber, then Pull while rolling sideways—the roll moves you automatically while keeping your aim free. |
| 202 | A | force | Pull@1, Throw@1 | literal | Roll forward during a Roll-PTK to keep offensive pressure on, or roll backward if you expect an immediate counter-Drain. |
| 203 | A | force | Pull@1, Grip@1, Throw@1 | literal | Pull-Throw-Roll-Grip requires 100 FP (20 throw + 20 pull + 60 grip)—use fast kicks because you have zero FP left for a post-Grip PK. |
| 204 | A | force | Throw@1 | literal | Clouded Toss Rejection (dual sabers): time a forward swing's 'X' animation into an incoming throw to knock it out of the air. |
| 205 | A | force | Throw@1 | literal | Grounded Toss Rejection: crouch to lower your dual-saber hitbox, then release crouch as you swing so the 'X' traps the blade from below. |
| 206 | A | force | Throw@1 | literal | Jumping Toss Rejection: jump, swing forward, and crouch right as the 'X' forms to catch high diving throws above your head. |
| 207 | A | force | Throw@1 | literal | Laser-Sight Toss Rejection: steer your own throw slightly above or below an incoming blade to knock their saber out of the sky. |
| 208 | A | force | Throw@1 | literal | Close-quarters throw control: practice steering a level 3 throw inside tight rooms without letting the blade clip a wall. |
| 209 | A | force | Rage@1 | value RAGE_HEALTH_DRAIN; value RAGE_DRAIN_MS | Rage drains %d HP every %d ms; against a PK-spamming Light Sider, pop level 3 Rage to eat two kicks and burn 40 of their FP. |
| 210 | A | force | Speed@1, Rage@1 | literal | Rage-Speed anti-drain: pop Speed and Rage at 100 FP and rush a low-HP drainer—if they Grip you, spam forward flipkicks to pummel them. |
| 211 | A | force | Speed@1, Rage@1 | literal | Duel-start Rush: activate Speed and Rage right before a duel begins to enter with 100 FP plus active speed and damage buffs. |
| 212 | A | force | Lightning@1 | value LIGHTNING_SHOT_COST; value LIGHTNING_BASE_MAX | Level 2 Lightning reaches half the map at %d FP/tick (1–%d dmg); use it to finish a fleeing, shield-stripped opponent. |
| 213 | A | force | Lightning@1 | literal | Lightning-Roll: tap Lightning right before rolling sideways to shock an approaching opponent while evading their swing line. |
| 214 | A | force | Throw@1 | literal | Duel opening vs Throw: crouch-jump strafe laterally while keeping your crosshair on the blade, or counter-throw into their Pull. |
| 215 | A | force | Pull@1, Throw@1 | literal | Duel opening vs Jumpers: wait until an airborne opponent reaches the peak of their jump, then PK them and follow with a steered throw. |
| 216 | A | force | Pull@1, Grip@1 | literal | Open with a single PK for 20 damage—opponents rarely Drain after one kick, leaving them at 80 HP where a two-kick GK finishes them. |
| 217 | A | force | Throw@1 | literal | Duel opening vs Fanners: backstep out of saber range and launch one or two steered throws straight into their swing path. |
| 218 | A | force | Speed@1 | literal | Against a Light Sider spamming Absorb-rolls, pop Speed and fan aggressively to strip their shields and stop their Force gain. |
| 219 | A | force | Grip@1 | literal | Break out of Grip with a Pull-kick: snap toward the gripper, Pull to break the hold, and flipkick immediately in the same motion. |
| 220 | A | force | none | literal | Meta-game mastery means turning every clean opening into a killing sequence while using your opponent's own habits against them. |

#### Early knockdown recovery (appended IDs 221–223)

| # | Tier | Mode | Powers | Format | Message |
|---|---|---|---|---|---|
| 221 | B | force | Drain@1 | literal | Knocked down and hurt? Hold Drain and press A or D without forward input to roll sideways; aim at a target with FP. |
| 222 | B | force | none | literal | A jump kick-up can get you moving, but exposes you to Pull, saber throws and swings. Check the attacker and your escape route first. |
| 223 | B | force | Push@1 | literal | While knocked down, face the attacker and use Push + jump to make space and rise; a throw can punish the exposed Push animation. |

---

## Group C: Personalized Long-Chain Messages (90 Messages)

These 90 templates are selected from recurring two-sided exchanges, not a
stock rotation. For C001-C060, `%s` is the latest compact chain summary, with
`You:` on the left and `Me:` on the right; the stored signature retains the
exact action order even when the label is abbreviated. Their two `%d` inputs
are described in the table below. Counts refer to matching bounded
windows out of all observations of that chain against the same opponent kind,
not the total number of duels. Evidence must recur in two distinct duels.
Bot-success counts can span different bots; the latest summary concerns the
bot giving the message.

| # | Evidence theme | Inputs after chain summary | Message |
|---|---|---|---|
| C001 | Poor Force | matching windows; all observations | %s: %d/%d dry casts—you spent Force for zero hit damage. Switch to saber fanning or poke instead of forcing another cast. |
| C002 | Poor Force | matching windows; all observations | %s: %d/%d empty Force dumps. Do not fire a second Pull before your first throw lands; strafe out and rebuild FP. |
| C003 | Poor Force | matching windows; all observations | %s: %d/%d unrewarded Force entries. Let the kick finish, then punish recovery with a saber swing instead of another power. |
| C004 | Poor Force | matching windows; all observations | %s: %d/%d low-value Force spends. Save your remaining FP for a Pull break or defensive move rather than chasing a miss. |
| C005 | Poor Force | matching windows; all observations | %s: %d/%d repeated Force attempts failed to land. Change your angle or use a yellow poke before spending Force again. |
| C006 | Poor Force | matching windows; all observations | %s: %d/%d Force-heavy tries missed. Mix in saber pressure so your opponent cannot sit on a single defensive read. |
| C007 | Drain Exposure | matching windows; all observations | %s: Caught in Drain %d/%d times and dropped under 20 FP. Break line of sight or roll-drain instead of casting Pull. |
| C008 | Drain Exposure | matching windows; all observations | %s: %d/%d exchanges ended under 20 FP after Drain—another Pull just resets your regen delay. Make space first. |
| C009 | Drain Exposure | matching windows; all observations | %s: Drained below 20 FP in %d/%d windows; you lose your Grounded Stun there. Strafe around cover before re-engaging. |
| C010 | Drain Exposure | matching windows; all observations | %s: %d/%d times drained dry while holding close. Back off or roll-drain laterally so you do not feed extra Drain ticks. |
| C011 | Drain Exposure | matching windows; all observations | %s: %d/%d Drain-lock windows left you under 20 FP. Step out of Drain range and regen before contesting Force again. |
| C012 | Drain Exposure | matching windows; all observations | %s: %d/%d times caught low on FP under Drain. Use cover or a lateral roll-drain to break the lock cleanly. |
| C013 | Low Health | trainee HP; opponent HP | %s: Attacked at %d HP vs %d with no recovery after. Create space with Push or cover and tap Drain or Heal. |
| C014 | Low Health | trainee HP; opponent HP | %s: Entered at %d HP vs %d without topping up. Build toward 100 HP with Drain or Heal before spending heavy FP. |
| C015 | Low Health | trainee HP; opponent HP | %s: %d HP vs %d at engagement—no recovery followed. Use Stone Demeanor to disengage safely, then Drain or Heal. |
| C016 | Low Health | trainee HP; opponent HP | %s: Pushed in at %d HP against %d while Drain or Heal was ready. Take a quick Drain tap or Heal before trading close. |
| C017 | Low Health | trainee HP; opponent HP | %s: %d HP vs %d with low buffer—no recovery tried. Back off around a corner and recover before taking another hit. |
| C018 | Low Health | trainee HP; opponent HP | %s: Traded at %d HP vs %d without healing. Recover HP first so one kick or throw does not end the round. |
| C019 | Force Deficit | trainee FP; opponent FP | %s: Entered at %d FP vs %d. Back off and regen—casting heavy combos at a Force deficit leaves nothing to break Grip. |
| C020 | Force Deficit | trainee FP; opponent FP | %s: %d FP vs %d at attack; answer with low-cost saber swings or pokes instead of matching expensive Force casts. |
| C021 | Force Deficit | trainee FP; opponent FP | %s: Down %d FP to %d—save your reserve for a Pull or Push break rather than forcing another 40-FP Pull-Throw. |
| C022 | Force Deficit | trainee FP; opponent FP | %s: Started the exchange at %d FP vs %d. Let your Force pool rebuild before committing to a PK or Grip entry. |
| C023 | Force Deficit | trainee FP; opponent FP | %s: %d FP against %d—you had too little reserve to counter after casting. Hold back and recover FP first. |
| C024 | Force Deficit | trainee FP; opponent FP | %s: Engaged at %d FP vs %d. Use movement and saber spacing to buy time for regeneration before attacking again. |
| C025 | Vs Ptk | matching windows; all observations | %s: Lost %d/%d trades to PTK. Strafe out laterally to avoid the blade, then fan into the kick instead of mirroring Pull. |
| C026 | Vs Ptk | matching windows; all observations | %s: %d/%d bad PTK trades—your shields are getting shaved. Swing during kick recovery to save FP and trade back. |
| C027 | Vs Ptk | matching windows; all observations | %s: Took %d/%d bad trades against PTK. Reset your spacing and vary your angle instead of walking into the same line. |
| C028 | Vs Ptk | matching windows; all observations | %s: %d/%d PTK losses came from chasing in a straight line. Angle your strafe jumps and punish the kick recovery. |
| C029 | Vs Ptk | matching windows; all observations | %s: %d/%d negative PTK exchanges. Avoid spending 20 FP on a mirror Pull when a timed saber hit punishes the landing. |
| C030 | Vs Ptk | matching windows; all observations | %s: Lost %d/%d trades against PTK. Break the rhythm with a lateral dodge and yellow poke rather than trading head-on. |
| C031 | Vs Pk | matching windows; all observations | %s: Lost %d/%d trades to PK. Fan through the incoming kick to shave shields, or angle your jump to throw off timing. |
| C032 | Vs Pk | matching windows; all observations | %s: %d/%d bad PK trades—Pull costs 20 FP every time you mirror it. Let the kick miss and punish with a saber swipe. |
| C033 | Vs Pk | matching windows; all observations | %s: %d/%d negative PK exchanges; rebuild above 20 FP before re-engaging so Pull displaces you instead of stunning. |
| C034 | Vs Pk | matching windows; all observations | %s: %d/%d PK losses happened on predictable straight-line entries. Vary your approach angle and hop timing. |
| C035 | Vs Pk | matching windows; all observations | %s: Took %d/%d bad PK trades. Avoid getting backed toward walls or corners where your escape options shrink. |
| C036 | Vs Pk | matching windows; all observations | %s: %d/%d PK exchanges went against you. Punish the post-kick pause with a saber hit instead of racing another Pull. |
| C037 | Vs Gk | matching windows; all observations | %s: Caught in %d/%d bad GK trades. Snap toward the backdrop and Pull or Push before the 40-damage level-3 choke hits. |
| C038 | Vs Gk | matching windows; all observations | %s: %d/%d bad GK trades—if Pull breaks fail and you have 50+ FP, trigger Rage before the choke, then strafe out. |
| C039 | Vs Gk | matching windows; all observations | %s: %d/%d GK losses; if knocked down mid-Grip, stay flat to make kicks harder, then break out on a stall. |
| C040 | Vs Gk | matching windows; all observations | %s: %d/%d times held in GK with low reserve left. Save FP for your break rather than burning it right before the grab. |
| C041 | Vs Gk | matching windows; all observations | %s: Caught in %d/%d repeated GK angles. Read the backdrop change quickly and snap your view toward the new side. |
| C042 | Vs Gk | matching windows; all observations | %s: %d/%d GK trades cost heavy HP/AP. If low on HP after breaking free, use Push to create distance and recover. |
| C043 | Vs Saber | matching windows; all observations | %s: Lost %d/%d saber exchanges. Stop pulling into active swings—use lateral strafes and counter during recovery. |
| C044 | Vs Saber | matching windows; all observations | %s: %d/%d bad trades vs saber fanning; step back and throw your blade into their swing instead of trading close. |
| C045 | Vs Saber | matching windows; all observations | %s: %d/%d negative saber trades—save your FP for defense and vary your entry timing between swings. |
| C046 | Vs Saber | matching windows; all observations | %s: %d/%d saber losses happened near walls or corners. Keep open space behind you so you can evade swings cleanly. |
| C047 | Vs Saber | matching windows; all observations | %s: Took %d/%d bad saber trades. Use a yellow poke or timed throw rather than walking straight into a live fan. |
| C048 | Vs Saber | matching windows; all observations | %s: %d/%d close saber exchanges went poorly. Back off to reset spacing and shave shields from a safer angle. |
| C049 | Saber Reply | exchange damage dealt; taken | %s: Good trade (%d dealt vs %d taken)—your saber replies saved FP while shaving shields. Keep mixing that in. |
| C050 | Saber Reply | exchange damage dealt; taken | %s: %d dealt vs %d taken using low-cost saber answers. Holding your FP reserve set up the stronger follow-up. |
| C051 | Saber Reply | exchange damage dealt; taken | %s: Strong %d vs %d damage trade; punishing with your saber instead of extra Pulls kept your Force pool healthy. |
| C052 | Saber Reply | exchange damage dealt; taken | %s: %d dealt vs %d taken on saber-backed replies. Mixing saber punishes with your 1/3 offense keeps opponents guessing. |
| C053 | Saber Reply | exchange damage dealt; taken | %s: Clean %d vs %d trade—using a yellow poke or swing on recovery got damage without spending extra Force. |
| C054 | Saber Reply | exchange damage dealt; taken | %s: %d dealt vs %d taken with disciplined saber replies. Saving FP there gave you room for a finisher next. |
| C055 | Bot Success | matching windows; all observations | %s: That habit worked %d/%d times vs bots, but human duelists will read the repeat and counter-Pull or yellow poke. |
| C056 | Bot Success | matching windows; all observations | %s: %d/%d positive bot trades on this chain—good drill, just mix up your angles and timing against real players. |
| C057 | Bot Success | matching windows; all observations | %s: %d/%d bot wins with this pattern; against humans, follow the 1/3 offense split so you do not get Copy-Cat countered. |
| C058 | Bot Success | matching windows; all observations | %s: %d/%d positive bot exchanges on this repeat. Bots fall for fixed patterns faster than humans—vary your kicks and entries. |
| C059 | Bot Success | matching windows; all observations | %s: Worked %d/%d times vs bots; against human players, change your Grip angles and timing so they cannot snap-break. |
| C060 | Bot Success | matching windows; all observations | %s: %d/%d positive bot trades with this habit. Test different follow-ups against humans once they adapt to the opening. |
| C061 | Missed Finish | enemy HP; your HP; your FP | I was at %d HP and you had %d, enough to finish me, but you let me recover. Press with a kick, throw or fan. |
| C062 | Missed Finish | enemy HP; your HP; your FP | I was down to %d HP vs your %d and you gave me time to heal. Chase with a fan or PK before I Drain or Heal. |
| C063 | Missed Finish | enemy HP; your HP; your FP | At %d HP I was one hit from losing, with you at %d. Do not stop pressing to let me recover; finish the exchange. |
| C064 | Missed Finish | enemy HP; your HP; your FP | My %d HP vs your %d: a PTK or kick ends it. Backing off here let me recover and wasted your lead. |
| C065 | Missed Finish | enemy HP; your HP; your FP | I was at %d HP vs your %d with %d FP to spare on your side; that is enough for a PK. Close in instead of waiting. |
| C066 | Missed Finish | enemy HP; your HP; your FP | Missed lead: I had %d HP, you %d. Do not hand a low-HP opponent free recovery; keep fanning or Pull-kick. |
| C067 | Missed Force Lead | enemy FP; your FP; your HP | I was down to %d FP and you had %d, but you let me regen. Keep me under 20 with Drain taps so I cannot Pull-break. |
| C068 | Missed Force Lead | enemy FP; your FP; your HP | At %d FP I could not break a Grip, and you had %d. Use that window for a PK or Grip instead of waiting. |
| C069 | Missed Force Lead | enemy FP; your FP; your HP | I was at %d FP vs your %d: too low to answer a PK. Press the lead before my Force comes back. |
| C070 | Missed Force Lead | enemy FP; your FP; your HP | My FP was %d vs your %d and you did not press. A drainlock keeps me under 20 and opens PKs. |
| C071 | Missed Force Lead | enemy FP; your FP; your HP | With %d FP against your %d, I could not Pull or Push out. Spend your reserve on a kick or Grip now. |
| C072 | Missed Force Lead | enemy FP; your FP; your HP | I was dry at %d FP while you held %d. Convert that Force lead into damage before my regen returns. |
| C073 | Recover Into Throw | power; your HP; enemy HP | You used %s at %d HP (me %d) after my throw and got hit. Watch the blade before recovering. |
| C074 | Recover Into Throw | power; your HP; enemy HP | %s at %d HP vs my %d after a throw left you exposed. Crouch-jump or sidestep the blade before casting. |
| C075 | Recover Into Throw | power; your HP; enemy HP | You used %s at %d HP after my throw (I had %d) and got hit. Watch the blade, then try roll-drain. |
| C076 | Recover Into Throw | power; your HP; enemy HP | %s at %d HP vs %d after my throw left you exposed. Face and block the blade before recovering. |
| C077 | Recover Into Throw | power; your HP; enemy HP | You committed to %s at %d HP against my %d after my throw and got hit. Make space before recovering. |
| C078 | Recover Into Throw | power; your HP; enemy HP | %s at %d HP (my %d) after my throw left you open. Watch the blade and strafe before recovering. |
| C079 | Recover While Pressed | power; your HP; enemy HP | You used %s at %d HP (me %d) after I attacked and got hit. Push or step out of range first, then recover. |
| C080 | Recover While Pressed | power; your HP; enemy HP | %s at %d HP vs my %d after my attack left you exposed. Break contact or use cover before recovering. |
| C081 | Recover While Pressed | power; your HP; enemy HP | Recovering with %s at %d HP (my %d) after my attack left you open. Make space first; recovery needs a clear window. |
| C082 | Recover While Pressed | power; your HP; enemy HP | %s at %d HP vs %d after my attack got punished. Back off around a corner before you Drain or Heal. |
| C083 | Recover While Pressed | power; your HP; enemy HP | You cast %s at %d HP against my %d after my attack and got hit. Kick or Push me away first. |
| C084 | Recover While Pressed | power; your HP; enemy HP | %s at %d HP (me %d) after my attack left you open. Roll or retreat out of reach, then recover. |
| C085 | Mirror At Low Resources | power; your HP; your FP; enemy HP | You answered my %s with the same power at %d HP/%d FP vs my %d and lost the trade. Back off or Drain instead. |
| C086 | Mirror At Low Resources | power; your HP; your FP; enemy HP | Mirroring my %s at %d HP and %d FP (me %d HP) lost you HP. Hold FP for a break; fan or retreat. |
| C087 | Mirror At Low Resources | power; your HP; your FP; enemy HP | %s mirrored at %d HP/%d FP vs my %d HP lost the trade; opponents expect the copy. Vary your answer. |
| C088 | Mirror At Low Resources | power; your HP; your FP; enemy HP | Answering my %s at %d HP and %d FP (me %d HP) left you behind. Retreat, Drain or block instead of matching. |
| C089 | Mirror At Low Resources | power; your HP; your FP; enemy HP | Matching my %s at just %d HP and %d FP vs my %d HP cost the trade. Save FP for a Pull or Push break. |
| C090 | Mirror At Low Resources | power; your HP; your FP; enemy HP | You copied my %s at %d HP/%d FP (me %d HP) and came out behind. Fan or step out first, then Drain back. |

### Moment-based evidence (C061-C090)

These five themes record single moments rather than action chains: a missed finish (enemy at or under 40 HP while you could finish), a missed Force lead (enemy under 20 FP), recovering shortly after a saber throw, recovering after an attack, and mirroring a Force power at low HP/FP. Each fills in the real HP/FP numbers from the duel and must recur in at least two distinct duels like other Group C advice. Their inputs differ from the two-number chain messages, as shown in the table.

### Cumulative exchange damage

When a recurring losing PTK, PK, GK, or saber exchange contains at least two
recorded hits, the corresponding chain advice instead reports the sum of
damage taken in that latest exchange. The total is for the whole bounded
exchange, not an attribution to any one move; single-hit exchanges keep the
ordinary advice. These variants retain the same evidence and beginner gates.

### When evidence advice appears

Evidence-driven advice (Group C and pattern advice) is withheld from players still in the beginner curriculum, meaning intro lessons or beginner lessons remain, unless their Elo tier is intermediate or above. Once the beginner lessons are covered, players without an Elo tier receive evidence advice on one coached loss in three; the other losses go to the next advanced lesson while any remain.
