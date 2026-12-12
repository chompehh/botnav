# Gemini handoff: detailed public post about the mod

## Assignment and source policy

Help the owner write a detailed, accurate post about this Jedi Academy
multiplayer bot mod, based on `chompehh/botnav` (TaystJK/OpenJK/JAPro-derived).
This is a writing brief, separate from `gemini-campaign-handoff.md`.
The campaign/co-op mode in that document is **proposed, not implemented**.
Discuss audience, tone and examples with the owner before final copy.

Primary operator reference: **`docs/bot-cvar-outline.md`**.
It is a large technical outline, not polished promotional copy. Use its headings
and selected controls to explain player benefits, rather than dumping every
cvar into the post. For defaults and implementation claims, cross-check
`codemp/game/g_xcvar.h` and actual consumers. Some documented variables are
legacy aliases, debug controls or intentionally unused.

Use symbol names and paths to navigate, not hardcoded line numbers. Distinguish
code in the checkout from what is installed on a public server or included in a
release. Do not claim test coverage or observed player results without evidence.

## Suggested headline themes, with evidence to inspect

| Player-facing theme | Reference and code |
|---|---|
| Configurable 1-10 bot combat | Outline: Core Enable, Aim & Response, Combat Behavior Biases; `ai_main.c`: `StandardBotAI`, `NewBotAI`, `CombatBotAI`; `g_bot.c`: `G_BotConnect` |
| Saber spacing, chains and counters | Outline: saber technique adjustments, fan controls; `ai_combat_tuning.h`; saber controller and `NewBotAI_PrepareHorizontalSwingStart` in `ai_main.c` |
| Force combat and recovery | Outline: Aggression System, PTK, Gripkick Tuning; `ai_main.c`, `w_force.c` |
| Movement learned from recorded human routes | Outline: Movement & Strafe, Recorded strafe routes, Human replay samples; `ai_strafejump.h`, `BotSFJ_*` in `ai_main.c`, strafe recording/export in `g_account.c` |
| Outcome-based learned preferences | Outline: Learned Sequences, Baked baseline; `g_bot_learning.h/.c`: `G_BotLearnBonus`, `G_BotLearnSaberBonus` |
| Duel practice and social behavior | Outline: Duel & FFA Exploration; targeting/duel logic in `ai_main.c`; `g_duel_tutorial*.h`, `docs/tutorial-curriculum.md` for tutorial specifics |
| Arcade solo/co-op runs | Outline: Arcade round admission; `g_main.c`: `G_ArcadeRunFrame`, `G_ArcadeStartRound`, `G_ArcadeFinishRound`, `G_ArcadeSaveRunScore` |
| Jedi/Merc/Tank modes | Outline: Jedi vs Merc / Jedi or Merc, CTF+Classes; `bg_jvm.h`, `g_client.c`: `G_JVMApplyClass`; class consumers in combat/Force code |
| Customizable gun bots | Outline: Gun bot weapon and pickup priorities; `ai_main.c`: `BotCombat_IsMerc` and weapon scoring; `merc_*` definitions in `g_xcvar.h` |
| Server tuning and diagnostics | Outline: cvar tables, Tracking export commands; `g_xcvar.h`, `g_svcmds.c`, `g_account.c` |

## Explain these features without overstating them

**Combat personality and skill.** `g_newBotAI` enables the new combat controller
and defaults to **0**, not 1. Skill is the bot's individual `skill` userinfo,
read by `G_BotConnect`, not the `bot_s1` through `bot_s6` debug controls.
`bot_aggressionbias`, `bot_healthbias` and `bot_forcebias` affect decisions;
the flag carrier has `bot_flagaggressionbias`. `.jkb` personality also matters.
`bot_aimspeed` controls turning, while `bot_delay` adds response latency scaled
by reflex and skill. Level 10 removes the configured extra delay/mistake
handicaps; it does not mean infallible play, zero engine latency or solved AI.

**Saber and Force play.** Describe contextual attack selection, coordinated
horizontal pressure, spacing, throw decisions, counters, gripkick escapes and
resource-aware recovery. `bot_fanbias`, `bot_saberthrowbias`,
`bot_gripkickbias`, `bot_drainbias`, `bot_mistakebias` and
`bot_gkmistakebias` tune different things. Zero bias is not necessarily an
off switch; some preference controls also accept negative values.
Techniques remain constrained by available powers, Force points, recovery,
movement safety and the server's rules. Flipkicks require the appropriate
`g_flipKick` setting and duel restrictions; do not advertise every technique
as active on every server. Do not describe PTK, gripkick or saber throw as
unconditional scripted combos.

**Movement.** Bots can use map navigation and human-recorded strafe-jump/wallrun
routes, with selection and execution informed by goals and outcomes.
`bot_strafetrack` records and `exportStrafeTrack` exports/regenerates routes.
Read the exact current command syntax before publishing a tutorial. Avoid
claims of universal navigation, instant learning of any map or perfect replay.
The trusted-human-route setting deliberately changes how predicted hazards
are treated; do not say every recorded route always passes the same prediction
gates as an improvised jump. Route files and recorded evidence are map-specific.

**Learning.** This is recorded evidence, contextual scoring, bounded bonuses,
and a baked fallback baseline, **not an LLM, online neural training or a bot
that copies arbitrary human strategy**. `bot_learning` controls live learned
weights; `bot_learningbaseline` is separate. Learned preferences can tip choices,
not override legal-action, defense or movement-safety gates.
`bot_learninghumansonly` changes which performers contribute; do not say only
human data is used by default. `botlearn` can inspect/reload the cache.
`exportDuelTrack` exports telemetry; it is not itself a universal AI-training
command. Explain raw recordings versus aggregate preferences versus baked
baseline as three separate things.

**Duel-friendly modes.** `g_newBotAITarget -3`, `-4`, `-5` have different
targeting, duel offers and outside-duel behavior. Consult the outline rather
than describing all three as "only attack humans" or "always passive."
The mod includes tutorial/curriculum machinery, but any detailed claims about
lessons, account requirements and progress should be checked in
`docs/tutorial-curriculum.md` and `g_duel_tutorial*.h`. Distinguish implemented
curriculum from `docs/tutorial-and-combat-proposal.md`.

**Arcade.** `g_gametype 10`; humans explicitly join using `/team free`.
There are 12 progression levels. The first-level waiting opponent is already
in the arena, respawns normally if killed before a round, and is reused with
fresh resources when play starts. This means the first Arcade **round's**
opponent; the patch does not change existing skill progression into skill 1.
Managed opponents begin immediately, rather than receiving the optional
fake-client joining delay. Active-round managed deaths eliminate the opponent.
The human queue, countdown, level-1 admission window and game-over delay remain.
An empty or abandoned run returns to waiting rather than endlessly spawning
and kicking opponents. Unmanaged spectator bots are retained.

Arcade supports multiple humans with individual scores, elimination and
party-wipe game over. The leaderboard stores a ranked team-name/score record;
it ranks by the leading player's score, not a sum inflated by team size.
Round rewards include health, armor, time, kills and flawless bonuses.
Do not call Arcade a campaign or imply single-player maps/story missions
are available through it.

**Classes and modes.** JvM (`11`) is Red Jedi/Tanks versus Blue Mercs.
JoM (`12`) is free-for-all with selectable Jedi/Merc/Tank loadouts.
CTF+Classes (`13`) adds those classes to CTF, with any class on either team.
Read the outline's join/class commands and client compatibility notes.
Merc settings use `merc_*`; the actual Tank controls use **`jedi_*`**
(for example `jedi_tankscale`, `jedi_healthregen`,
`jedi_saberdamagescale`), not a literal `tank_*` cvar family.
Do not call Tank a normal all-powers Jedi or imply JoM is team deathmatch.

## Deployment and presentation caveats worth telling operators

Most AI/gameplay lives in the server game module, `jampgamex86_64` on Linux.
Client UI/prediction and dedicated-engine changes are separate components.
Read the outline's Profile menu deployment section before claiming all stock
and third-party clients expose every custom mode identically.

`g_fakeClients N` is an optional presentation feature: advertise up to N
eligible public bot connections in browser player/human counts. With
`g_fakeClientsSpectators 1`, already-connected spectator bots are eligible too.
It does not create clients, invent available slots or provide real network
latency. With presentation enabled, in-game bot score pings use the
skill-scaled configured delay (at least 1 ms) and omit the replicated `skill`
marker used by clients to print BOT. Internal bot identity remains intact.
Ordinary bots may wait 2-7 seconds to join; Arcade-managed opponents do not.

Browser status/count handling lives in **`codemp/server/sv_main.cpp`**.
Operators must deploy this repository's updated dedicated executable as well
as the game module for browser advertising. A game DLL alone cannot patch
another server engine's `getinfo`/`getstatus` responses. Do not promise that
every third-party browser/cache/filter will classify clients identically.
The public post should describe these as simulated bot entries, not claim
the server actually has more human players.

For an example involving spectator entries, the operator can enable
`g_fakeClients 2` and `g_fakeClientsSpectators 1`, then add actual bot definitions
with `addbot <botname> <skill> spectator`. Names must exist in the installed
bot definitions. Delay/skill/class parameters and mode-specific handling are
documented in the outline. Keep enough real slots for humans and Arcade.

## Suggested post structure

1. Lead with the experience: configurable opponents for practicing JA
   multiplayer movement, saber and Force play.
2. Show what differs from stock bots, using two or three concrete encounters:
   saber pressure/counter, Force recovery or escape, and goal-aware movement.
3. Explain individual skill/personality and server configuration in plain
   language. Provide a compact, verified starter example, not hundreds of cvars.
4. Cover ways to play: FFA/duels, Arcade with friends, JvM/JoM and CTF+Classes.
5. Explain recording/learning honestly, then operator tools and compatibility.
6. End with current limitations and how players can provide useful feedback.
   Keep future campaign/co-op ambitions clearly labeled as future design.

Potential demonstration material: two bots of different skills with the same
loadout; a safe human-recorded route in motion; an Arcade waiting opponent,
join countdown and score breakdown; Merc versus Tank class differences.
The repository does not establish that any particular screenshot/video or
public-server measurement already exists.

## Fact-check checklist for Gemini

Use exact current cvar spellings/defaults; distinguish skill from debug knobs;
verify numeric gametype IDs and join commands; separate server module, engine,
cgame and UI requirements; distinguish live learning from baked fallback;
do not turn preferences into guaranteed behaviors; do not present proposals as
released features. If citing success rates, damage averages or learning
improvements, provide dataset/version, sample count and reproducible query.
Observational duel samples are not proof of causal improvement or superiority
to humans. No fresh performance study is included in this handoff.
