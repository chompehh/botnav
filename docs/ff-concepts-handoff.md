# Handoff: Full Force (FF) gameplay and what the bots should do

Audience: another AI or contributor who has not played FF. Source: `Shades_FF_Document.pdf`
("Force Fighting Ranking System" by -=Shade=-, a JA+ era clan manual, 49 pages). Read this
instead of the PDF for the concepts; open the PDF for exact wording.

**Verify before use.** The manual predates this mod. Numbers (grip damage 48, 6 packets per
second, force costs, regen timings) come from JA+ 2.x and may differ from `w_force.c`,
`bg_pmove.c` and the server cvars here. Check each number against code before encoding it.
Function and cvar names below were checked against this repo; line numbers are deliberately
omitted.

## 1. What Full Force is

A Jedi Academy duel where every Force power is available at level 3 and the saber is only
one of several weapons. Duels are won by managing two resources, HP/shield and Force points
(FP, 100 max), not by saber skill alone. The repo's two duel modes are recorded in dueltrack
data as mode 0 (saber-only) and mode 1 (full force); see `.github/copilot-instructions.md`.

Core loop:
1. Use Force powers (20 FP push/pull, ~10 FP kicks, 25+ FP drain) to create an opening.
2. Convert the opening into damage: kicks, saber throw, grip, fan (saber swings), drain.
3. Keep FP high enough to defend (pull/push out of grip, drain to heal, absorb/protect).
4. Punish opponent mistakes, especially being out of FP or locked into an animation.

FP does not regenerate during most active powers and some moves (side kick until landing,
force jump); the repo's regen rule is in `w_force.c` (active powers except Drain block regen,
see also `FT_FORCECOMBO` for Protect/Absorb).

## 2. Moves (manual name -> meaning -> bot token)

Learned tokens (ids 0-13): `none, idle, push, pull, grip, drain, throw, swing, kick, jump,
knockdown, wallrun, roll, hop`. They are *action* tokens, not saber moves.

| Move | What it is | Key facts from the manual | Bot token / code |
|---|---|---|---|
| Strafe jump (SFJ) | W + A/D + jump while turning the same way; chained jumps accelerate | Core of movement; used to chase, flee and cross gaps | `hop`; `BotSFJ_*` in `ai_main.c`, `ai_strafejump.h` |
| Flip kick | Hold forward, tap jump twice near the enemy | ~10 FP; regen continues in air; can steer, strafe and use powers mid-kick | `kick`, `jump` |
| Side kick | Strafe key + jump once | Faster but always knocks back; blocks FP regen until landing | `kick` |
| Push | 20 FP, slightly slower than pull, longer stun | Always stuns, even through absorb; 3 per grip | `push` |
| Pull | 20 FP, faster, shorter stun | 4 per grip; the main grip breaker and PK starter | `pull` |
| Pull-kick (PK) | Pull a target, ~0.5 s later flip kick | Valid when enemy is airborne, knocked down, using a power, or swinging; airborne targets are knocked down ~33% | `pull` -> `kick`; PTK logic in the PTK section of the outline |
| Pull-throw-kick (PTK) | Pull plus saber throw plus kick | Toss kick is about 30 shield + 20 HP and ~40 FP; two in a row is ~100 damage | `NewBotAI_PTKReadinessBonus` |
| Saber throw | Throw steered by crosshair | Hit unguarded sides; fast steering; keeps enemy FP low | `throw`; `NewBotAI_SaberThrow*` |
| Grip / grip-kick (GK) | Choke and move the victim to your crosshair, kick them while held | Victim hovers ~10 ft in front of the crosshair; max speed only; ends in ~3 kicks; victim breaks with pull/push | `grip`; `NewBotAI_*Grip*`, `NewBotAI_ReactToBeingGripped` |
| Drain | Spend 5 FP steps, victim loses up to 4 FP, you gain 4 HP | Never below 20 FP; "tap" 5/10/15 FP gives 4/8/12 HP; drain lock; drain rise/fall | `drain` |
| Rage/speed | Temporary buffs for rush or anti-drain | Rush = enable both before a duel starts | rage, speed power codes in dueltrack |
| Absorb / protect / heal / seeing | Defensive and utility | Nine ways to survive grip: push, pull, drain, rage, grip, absorb, protect, heal, fallen | `w_force.c` |
| Roll, crouch jump, wallrun | Evasion and mobility | Roll-drain-dodge when knocked down; wallrun speed boost | `roll`, `wallrun` |
| Fan | Saber swings in sequences (blue/yellow/red styles) | Fan at PK range; yellow poke; "no-force-strafe-jumping fan" | `swing`; `NewBotAI_PrepareHorizontalSwingStart` |
| Hilt throw | Server command, saber damage from an odd path | JA+ only, advanced | not implemented; check before proposing |

**Hard repo rules that override manual advice:** bots never DFA (red jump attack); blue/yellow
bots never use T2B (vertical); Tanks deal normal saber damage in saber-only duels. See the
repo memory notes and `ai_combat_tuning.h` (`NewBotAI_SaberAvoidWeakVertical`,
`NewBotAI_SaberSequenceAllowed`).

## 3. Strategy concepts the manual teaches (what we want in bot behaviour)

Each is written as when -> then so it can be turned into a testable rule. All are *additive*
preferences; they must never override legal-action, movement-safety or defense-recovery gates.

1. **Balance the offense.** An opponent who sees only grips (or only throws) will counter
   them. *When* a bot has repeated one offensive three times and it was countered or
   punished, *then* weight a different one. Evidence to collect: per-bot repeat counts and
   outcomes (`learned_sequence` tokens, `ctx_key` mode).
2. **Copy-cat catch-on.** Humans mirror the opponent's last offense. *When* the enemy starts
   copying the bot's last move (fan answered with fan), *then* switch to the counter
   (pre-emptive pull and PK/fan vs a grip; crouch jump vs PK).
3. **Pullable states.** *When* the enemy is airborne, knocked down, using drain, grip,
   lightning, speed or rage, just pushed/pulled, or swinging, *and* FP >= 20-40 *then*
   PK or PTK is available. This is the single most valuable FF concept.
4. **Anti-drain.** Drain is its own counter and favours the drainer (drainer regenerates
   ~5 FP before the victim). *When* the enemy's HP is low and drain is imminent, *then* keep
   their FP near 0 with throws, jump away, or use speed/seeing; do not over-drain (use the
   smallest drain that heals the needed HP, stop at 20 FP).
5. **Never be drained out.** *When* the bot is in a drain lock, *then* avoid grip, kick or
   throw that costs FP and re-enter with speed/rage or break range.
6. **Movement as defense.** Side-side shifty (strafe changes to dodge red swings and DFA),
   sticky crosshair when low on HP, circle with A/D plus counter-turn instead of WASD, dead
   run then veer 8-10 ft away, never stay still.
7. **Stone demeanor.** Don't telegraph low HP: when hit, keep the same pattern unless
   survival requires retreat. Optional, low priority and hard to measure.
8. **Berserker.** When both are low or the bot is drain-locked, commit to low-thought
   attacks (fan, kicks); not PK/GK.
9. **Knocked down.** Break a grip with target+jump+pull; in open combat roll-drain-dodge when
   low on HP; avoid back-get-up unless gripping the enemy. Knocked-down targets are 40%
   harder to flip kick.
10. **Rage tricks.** Rage during an enemy pull-kick chain to take only ~1/2 effective damage
    and bait wasted FP; rage+speed rush at duel start.

## 4. GK (grip-kick) concepts

- Grip damage and ~3 kicks per grip is the core trade; use air, thunder, under, over and side
  kicks to vary timing.
- Moves: **pump-fake** (short yank one way then back), **inside turning** (turn away so the
  victim arcs inward), yanks with consistent crosshair spacing so the victim keeps max speed.
  Victim moves toward the crosshair position each server frame; very fast or 180-degree
  crosshair changes make the victim stall.
- Aim: move the victim when they begin to turn to pull out; that defeats the break.
- Defense against GK: pre-emptive pull when gripped, crouch jump, absorb/protect/heal, push.
- Repo hooks: `bot_gkmistakebias` (escape mistakes only), `NewBotAI_GripMistakeScale`,
  `NewBotAI_ReactToBeingGripped`.

## 5. Skill ladder from the manual and how it maps to bot levels

| Manual level | Representative abilities |
|---|---|
| 1-3 | Grip kick, pull throw, pull/push from grips; PK; strafe jump basics; early fan; basic drain range |
| 4-6 | PK mastery, balanced offense, rolling/sliding drains, one-two anti-drain tactics, yellow poke, constant movement |
| 7-9 | Fan at PK, pull-throw-kick chaining, randomized offense, defends PK, advanced saber throw/flip kick, all 9 grip survivals |
| 10-12 | Hide-and-chase with SFJ, grip/drain range knowledge, swipe-kick, all kick methods in grip, constant pressure, recovery from any state |
| 13-15 | Manipulating the opponent's offense, drain-lock picking, hilt throw, accurate staff kicks, max speed grips, automatic offense, duels under 2 minutes |

The manual's "Application Factor" is the share of the time a player *uses* an advanced
option when one is available (20% at level 4 up to 100% at level 15). That maps directly to
a bot design lever: skill level controls how often an available advanced action is taken
(and `bot_mistakebias` controls mistakes), rather than which moves exist.

Bot level targets, agreed with the owner:
- Level 10: zero response delay, no combat mistakes, full aim.
- Levels 7-9: delay capped at 60/60/30 ms; weaker than 10 through `bot_mistakebias`, not
  through delay or aim speed.
- Lower levels: delay and `bot_aimspeed` handicap fade in toward level 1.

## 6. How to use this with dueltrack data

Questions worth answering, each needs a query and a number:
- Do humans at higher Elo spend FP differently (PK vs drain vs grip counts per duel)?
- What fraction of enemy pulls are answered within the human median window?
- After a GK ends, how often do top humans drain vs retreat?
- Which openings (token sequences) lead to positive HP swing at each FP band?

Deliver findings as: goal, evidence (numbers + exact query), desired when/then rules, what
must not break, acceptance check. See `docs/dueltrack-analysis-handoff.md`.
