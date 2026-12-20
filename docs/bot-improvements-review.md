# Bot improvements: implementation review

## Tutorial curriculum and evidence

The full current message catalog, mechanic references and lesson conditions are
in `tutorial-curriculum.md`. It replaces the earlier 75-message catalog with
150 beginner and 150 advanced messages, plus 100 personalized long-chain
messages. The emphasis is force management,
health/armor exchanges and force-plus-saber combinations, not generic saber
movement tips. Numeric examples distinguish configured mechanics from illustrative
combo arithmetic. Throw steering is explained as a crosshair laser pointer:
the blade heads toward the point the crosshair trace hits.

Personalized sequence calculations, confidence requirements and all emitted
message templates are documented in `tutorial-sequence-evidence.md`.
Measured repeated exchanges take priority for players whose results and signals
do not favor beginner lessons, or after those lessons are exhausted. Force decreases
are not automatically called power costs, and a repeated sequence does not
prove the opponent predicted it. Missing or incomplete evidence never becomes
a diagnosis.

Personalized evidence needs three complete informative Force-duel captures,
each with at least 10 events and 12 seconds. Bots automatically offer the
first two unheard introductory lessons to active beginners, and can offer stock
lessons after a human's first Force-duel loss even when captures are short or
incomplete or the opponent was human. Related lessons can be batched with
length-dependent delays.
Winning players can receive bot-specific acknowledgments: repetition is
observed, not proof the habit works against humans. Busy queues are left alone.
Saber duels and arcade do not trigger coaching; after ten saber duels a bot
may suggest a Force duel once per session.

### Capture cvars

| Setting | Purpose |
| --- | --- |
| `bot_dueltracking 1` | Collect eligible duel events. |
| `bot_dueltracking_geometry 2` | Full geometry/resource context; `1` records selected combat geometry. |
| `bot_tutorial 1` | Private coaching; `2` enables public coaching. |
| `bot_nochat 0` | Permit delivery. |

Command capture is automatic during tracked duels. There is no separate
command-recording cvar. `bot_learninglog` records public chat, not personalized
evidence. `bot_learning`, `bot_learningstrength`, `bot_learninghumansonly` and
`bot_learningminsamples` control bot combat learning, not tutorial capture.
`bot_forcepowers` and `g_forcePowerDisable` govern legal actions; lessons must
respect the duel rules and available powers.

For levels 8–10, recent visible Swing, Throw, Drain and Grip events are retained
in an eight-entry per-bot ring (116 bytes per bot), without a new persistent
history. Three occurrences in eight seconds can add up to 10 weight to an
already-eligible situational counter; two occurrences shortly after the bot's
same action can raise that to 20. This timing is only a possible mirror, not
proof of intent. The buffer resets on target, connection or spawn changes and
obeys `bot_learning`, `bot_learningstrength` and `bot_learninghumansonly`.
The existing tutorial's evidence-based mirror coaching remains separate;
this transient ring does not create tutorial records or new coaching messages.

### Persistence and privacy

Accounts use their existing tracking identity. Guests use the existing
`iphash:` key, not a raw IP; account and guest histories are not merged.
The unsalted 32-bit hash is pseudonymous, not anonymous or collision-resistant:
shared addresses can share history, and changing an address can lose history.
No identity is shown in coaching chat.

Tutorial history is independent of asynchronous raw duel saving. Raw duel and
combat-learning resets preserve tutorial history. New identities can import
up to 100 recent version-14-or-newer captures only when explicit diagnostics
and retained events prove completeness. Existing histories cannot safely be
backfilled without a double-counting boundary.

Arcade fights do not trigger duel coaching or infer duel combo efficiency.

## Routes and flags

Grounded non-carriers following routes yield to visible opponents in all modes
within `bot_targetdistance`, capped at 2048 units (512 when unlimited).
Airborne route movement is preserved. Deliberate chase/escape travel can
continue, except for nearby flag threats.

Flag threats take priority when the bot is within 512 units of its own flag
and the opponent within 768 units of that flag. Push is selected when the flag
lies between the players; pull when the enemy lies between the bot and flag.
Power legality, aim and emergency defense remain authoritative.

A carrier at home waits for its missing flag when a live connected non-carrier
teammate can retrieve it; otherwise it pursues the flag. Non-carriers prioritize
returning that missing flag rather than all escorting the waiting carrier.
Assigned defenders guard a safe home flag.

## Saber throws

Live continuation assesses the next force tick instead of charging the launch
budget twice. Levels 2 and 3 can continue below 5200 ms when visible progress
occurred within 1300 ms and launch-relative health/armor and force leads worsened
by no more than 20 and 30 respectively. A progressing visible throw under drain
threat may continue despite a worsening lead. Lethal danger, obstruction,
illegality, engine return and a stalled flight override this protection.
Geometric progress is not proof of contact.

When a visible nearby opponent has a saber in flight after a recent Pull,
levels 8–10 with at least 75 HP and at most 35 FP can conserve their Force
for a possible saber trade. They must be within 60–112 units, no more than
35 combined HP/armor behind, grounded and saber-ready, and outside imminent
saber, active Grip/Drain and kick danger. This suppresses discretionary Force
selection; the regular saber controller still decides whether it can attack.
The observed Pull plus thrown saber is a PTK-like cue, not proof of a kick.
Emergency defenses and ongoing recovery retain priority.

## Full-force counter review

These are decision preferences or existing defensive paths, not guaranteed
successful executions. All powers still require their engine legality, aim
and resource checks.

| Opponent action | Implemented response and limits |
| --- | --- |
| Saber swing/fan | Levels 8–10 weight an eligible Throw at 120–400 units when HP is above 45, FP is at least 40 and no imminent danger exists. A selected counter-throw can omit the usual automatic Push/Pull. Close lethal swings retain dodge/defense priority. |
| Saber Throw | Eligible Pull is favored at above 40 HP and 40+ FP; injured bots may favor Drain when the opponent has FP. Imminent impact uses existing throw-survival defenses rather than the discretionary bonus. |
| Pull plus Throw | A recent observed Pull and in-flight saber can trigger the narrow low-FP, high-HP saber-conservation window described above; this does not prove a PTK or force a saber attack. Existing pullkick and drainlock decisions remain separate. |
| Pullkick | A recent Pull increases enabled lateral strafe frequency at 220–640 units; it is not a confirmed kick detector. The existing pulled flipkick/push defenses still run. Deliberate crouch-through-PK fan execution is not implemented. |
| Push or Pull displacement | A free-to-act level 8+ bot may Pull the same recently observed attacker once per new displacement effect at 70–400 units, above 40 HP and at 40+ FP. The effect/attacker correlation is an inference, not proof of displacement by that exact power. |
| Drain | Eligible Pull or Throw can receive a bonus. A newly selected anti-Drain Throw requires safe lateral/retreat footwork or exclusive flipkick movement. While a level-2/3 Throw is progressing, Drain threat alone does not force its recall; lethal danger and other flight safety gates still apply. |
| Grip/gripkick | Eligible Pull or Throw can receive a bonus against active Grip. Existing Grip escape logic remains in charge when held; level-3 Rage can be attempted in the late pre-choke window described above. |
| Heal | Eligible Pull and Throw are favored against active Heal, unless immediate danger prevents offensive weighting. |
| Absorb | Push and Pull lose situational weight against active Absorb; normal action legality and existing anti-Absorb behavior remain in force. |
| Lightning, Speed, Protect and opponent Rage | Existing power-specific defense and attack logic remains; no new complete counter policy for these powers was added. |
| Knockdown | Beginner lessons cover sideways Drain rolls, kickup risks and Push plus jump. A new timed jump-then-crouch recovery is not implemented. |

## Counterattack learning

Counter trials classify observed wind-up, active, return and transition phases
alongside direction, both stances, duration, distance and closing bands.
Three entry delays use 30% timing exploration; two poke/wiggle motor alternatives
use 20% exploration. Four samples are required before confidence-based use.
Timing, attack-family/motor trades and completed 12-recipe outcomes persist
in `LocalBotCounterV1`; self-trials require `bot_learninghumansonly 0`.

The observed animation duration is approximate. Trials do not establish
independent-opponent confidence, and the aggregate is not included in CSV export.
Live gameplay validation remains outstanding.
