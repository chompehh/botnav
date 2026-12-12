# Gemini handoff: single-player/co-op campaign on the multiplayer engine

## What this handoff is asking for

Discuss and design a **new gametype**, not a replacement for existing modes.
The owner wants to play through Jedi Academy's single-player campaign alone or
cooperatively using this mod's **multiplayer physics, combat rules and server
settings**. This document is a design brief and code map, not an implemented
campaign or a claim that SP maps already work end to end.

Work from `chompehh/botnav` source, a TaystJK/OpenJK/JAPro-derived multiplayer mod.
Paths below are relative to the repository root. Search by function name rather
than trusting line numbers; `ai_main.c` and `g_account.c` are particularly large.
Verify every proposed API against the checkout before writing code.

## Owner's requested experience

- Replace suitable hostile NPC combat with either real bot clients or NPCs
  adapted to behave like clients. Activate enemies near players, while preserving
  the original map's triggers, encounters and story progression.
- Preserve each archetype's SP weapons and Force capabilities, rather than
  giving every enemy the normal arena loadout.
- Bosses should be level 10; ordinary Stormtroopers level 2; Cultists and Reborns
  should occupy intermediate levels. Exact intermediate tiers are not decided.
- Add a scalable health cvar and a coherent relationship between SP difficulty,
  enemy skill, health and other appropriate statistics. No new campaign scaling
  cvars or exact formula have been implemented.
- Gun users should obey relevant `merc_*` rules. Some Force users should be
  Tanks, particularly in encounters with other Force users nearby. Which
  archetypes and whether composition is fixed or dynamic remain design choices.
- Use Arcade-like scoring and a reset when humans die. In co-op, clarify whether
  any human death ends the run, or players are eliminated until a full-party wipe;
  Arcade currently uses the latter. Clarify full-map versus checkpoint reset.

Do not silently substitute an arena wave-survival mode for campaign progression.

## Verified implementation map

| Responsibility | Existing code to read |
|---|---|
| Gametype IDs and team classification | `codemp/game/bg_public.h`: `gametype_t`, `BG_IsTeamGame`; `bg_jvm.h`: `JVM_IsTeamGame`, `JVM_IsMode`; `bg_misc.c`: gametype names/conversion |
| Arcade lifecycle and scores | `g_main.c`: `G_ArcadeRunFrame`, `G_ArcadeMaintainWaitingOpponent`, `G_ArcadeStartRound`, `G_ArcadeHandlePlayerDeath`, `G_ArcadeBeginGameOver`, `G_ArcadeFinishRound`, `G_ArcadeSaveRunScore` |
| Arcade state and pure rules | `g_local.h`: `level_locals_t` Arcade fields; `g_arcade_rules.h`; `tests/jvm_rules.cpp` |
| Participation/spawn/disconnect | `g_client.c`: `ClientConnect`, `ClientBegin`, `ClientSpawn`, `ClientDisconnect`; `g_cmds.c`: `SetTeam`; `g_session.c`: session persistence |
| Bot allocation and loadout userinfo | `g_bot.c`: `G_AddBot` (static), `G_AddRandomBotManaged`, `G_BotConnect`, delayed spawn queue |
| Bot state and input | `ai_main.h`: `bot_state_t`; `ai_main.c`: `botstates[MAX_CLIENTS]`, `BotAISetupClient`, `BotAI`, `StandardBotAI` |
| Combat decisions and navigation | `ai_main.c`: `NewBotAI`, `CombatBotAI`, `BotCombat_IsMerc`, `BotNav_ShouldHoldCombat`, `BotDamageNotification`, `BotSFJ_SelectIntent`, `BotSFJ_ApplyInput` |
| Engine-independent tuning | `ai_combat_tuning.h`, `ai_strafejump.h`; `tests/bot_ai_tuning.cpp` |
| Class/loadout implementation | `bg_jvm.h`; `g_client.c`: `G_JVMApplyClass`, `G_JVMCanReceive`; `g_combat.c`, `w_force.c`, `ai_main.c`: class-specific consumers |
| NPC map entity registration | `g_spawn.c`: `spawns[]`, `G_SpawnGEntityFromSpawnVars` |
| NPC creation and trigger lifecycle | `NPC_spawn.c`: `SP_NPC_spawner`, `NPC_Spawn`, `NPC_Spawn_Do`, `NPC_Begin`, archetype-specific `SP_NPC_*` wrappers |
| NPC type definitions | `NPC_stats.c`: `NPC_ParseParms`; parser includes health, aim, aggression and rank |
| NPC control | `NPC.c`, `NPC_behavior.c`, `NPC_move.c`, `NPC_AI_Stormtrooper.c`, `NPC_AI_Jedi.c` |
| Script/mover/trigger progression | `g_ICARUScb.c`, `g_target.c`, `g_trigger.c`, `g_mover.c`; `g_target.c`: `target_level_change_use`, `SP_target_level_change` |
| Learning and combat telemetry | `g_bot_learning.h/.c`: `G_BotLearnBonus`, `G_BotLearnSaberBonus`; `g_account.c`: `G_StartTrackedArcadeCombat`, `G_FinishTrackedArcadeCombat` |
| Cvars and operator reference | `g_xcvar.h`, `g_cvar.c`, `docs/bot-cvar-outline.md` |
| Builds and unit tests | root and `codemp/game/CMakeLists.txt`; `tests/CMakeLists.txt` |

## Important constraints: do not skip these

### Real clients are not the same thing as NPC clients

`NPC_Spawn_Do` allocates an entity with `G_Spawn(qtrue)`, gives it NPC state,
and calls `G_CreateFakeClient` for a `gclient_t`. This is **not** a connected bot,
does not allocate an engine client slot, and is unrelated to `g_fakeClients`
server-list presentation. Having a `gclient_t` alone does not make an NPC safe
to pass into `BotAI`.

The current bot system indexes `botstates[MAX_CLIENTS]`, uses engine bot input
APIs such as `trap->EA_*`, and obtains client state using client indices.
Do not pass arbitrary NPC entity numbers into those arrays or APIs.

Real bots offer the shortest path to existing player-like combat and MP
movement, but consume `sv_maxclients` slots, compete with humans/spectators,
appear in player/configstring/scoreboard systems, and inherit arena spawn and
respawn assumptions. A campaign needs reserved human capacity and an explicit
encounter queue when slots are exhausted. Never busy-loop spawn/kick retries.

NPC entities scale beyond that slot budget and preserve more script identity,
but need a deliberately separated combat/input adapter. Reusing the pure tuning
helpers is much easier than transplanting the entire bot think loop.
Nonhumanoids, vehicles and cinematic actors should not automatically be converted
into humanoid saber/gun bots.

### There is already an NPC and scripting system, not a finished SP port

`SP_NPC_spawner` precaches the NPC, waits for `use` when it has a `targetname`,
and otherwise schedules an automatic spawn. `NPC_Spawn_Do` consumes `count`.
The code is **not** a generic proximity-spawn system. Preserve target-triggered
activation, delays, counts, spawnflags and scripts before adding a proximity gate.
Distance to one player must not activate everything behind walls or bypass story
gates; in co-op consider every living participant.

Preserve `targetname`, script identity, death/use targets, allies, script tasks,
entity references and encounter completion exactly once. If using a proxy NPC
plus a client body, specify which owns health, death, scripts and movement, and
how references survive despawn/reallocation. Merely copying the model is not a
campaign implementation.

MP contains ICARUS hooks and NPC support, but SP mission scripts may assume a
single protagonist, entity/client 0, SP-only script commands, cinematic control,
inventory or mission variables. Audit those assumptions per map. A cinematic
may need synchronized presentation, a server-side substitute or an explicit
unsupported-feature report. Do not promise full compatibility from BSP loading.

`target_level_change_use` currently issues `map`/`devmap`; it is not a campaign
save/party transfer system. Checkpoint restoration must reset triggers, doors,
script tasks, enemies, projectiles, scores and pending spawns, not only move and
heal players. An initial full-map restart is simpler than arbitrary snapshots.

### SP difficulty, bot skill and health must be separate inputs

The NPC path traditionally uses `g_npcspskill` values 0/1/2 for difficulty.
`NPC_Begin` uses explicit map health first, then NPC definition health, then 100;
it also applies class-specific difficulty changes. For example, many non-Jedi
NPCs gain a quarter of definition health per difficulty step. Other branches
adjust aim/yaw. These rules are not uniform across archetypes.

The bot path reads userinfo `skill` into `bs->settings.skill` and supports the
mod's 1-10 tuning. Arcade also uses `g_npcspskill` as an intermediate source for
adding bots. **Do not set that global to 10 to make a campaign boss level 10**:
it can contaminate SP difficulty calculations and subsequent spawns.

Proposed discussion model, not an existing API:

1. Resolve an immutable archetype record from the NPC definition and map
   overrides: weapons, Force ranks, base health, faction, model and role.
2. Select a 1-10 bot combat tier independently from campaign difficulty.
3. Derive maximum health from original health, a documented difficulty factor
   and a positive, bounded campaign health multiplier. Apply each factor once.
4. Decide explicitly which other stats scale; do not multiply all stats by skill.
   Keep weapon identity and Force legality, and bound damage/aim/attack rates.

Suggested provisional tiers for discussion: Stormtrooper 2, advanced gunner 3-4,
Cultist/Reborn 4-8 by variant, named boss 10. Only Stormtrooper 2 and boss 10
are fixed owner requests. Prefer preserving authored differences over inferring
everything from the display name. Respect explicit boss health/script phases.

### Existing class gates must be extended deliberately

`JVM_IsMode` currently recognizes modes 11/12/13 only. `G_JVMApplyClass` returns
for non-client entity numbers or other gametypes, and its loadout path grants
the generic class inventory. Many combat/Force/damage consumers have their own
mode gates. Assigning `sess.jvmClass` alone will not enable campaign Merc rules.

Relevant existing cvars include `merc_startingweapons`, `merc_startingitems`,
`merc_forcejumplevel`, `merc_damageoutput`, `merc_damagetaken`,
`merc_botfloodprotect`, `merc_countergrip` and `merc_nerfdrain`.
Tank settings are actually named **`jedi_*`**, including `jedi_tankscale`,
`jedi_saberdamagescale`, `jedi_saberthrowdamagescale`, `jedi_healthregen`,
`jedi_alwaysabsorb` and `jedi_pushpull`; do not invent a `tank_*` API.

Separate class restrictions/modifiers from generic class starting inventory:
the campaign should preserve a Stormtrooper's authored gun rather than grant
the whole Merc starting arsenal. A Tank intentionally lacks many active Force
powers, so do not strip a scripted Force boss's identity merely because another
Force user spawns nearby. Discuss stable role assignment at encounter activation.

### Teams, targeting, physics and learning are cross-cutting

Appending a gametype ID can accidentally make it a team mode because
`JVM_IsTeamGame` includes `gametype >= 6` with exceptions. Audit mode ranges,
map entity filters, win conditions, bots, UI names, voting and server browser
handling; do not renumber current modes (Arcade 10, JvM 11, JoM 12, CTFC 13).

Campaign hostility should use explicit factions/party membership. Default
closest-target arena logic, human-only target modes and duel-offer modes are
not sufficient; allies, neutrals and plot actors must not become enemy targets.
MP player and NPC collision/damage paths must be checked separately. Do not
silently replace `bg_pmove.c` or force SP movement settings for this gametype.

Keep route/combat ownership: `BotNav_ShouldHoldCombat(bs)` gates route runners;
`BotDamageNotification(bot, attacker, mod, damage, dflags)` receives player hits.
Preserve movement hazard checks and defense/Force legality gates.
New campaign geometry will need navigation/route support, not just enemy AI.

Existing learned bonuses are contextual, bounded preferences, not general
campaign intelligence or a neural model. Keep campaign encounters out of duel
learning/rankings until a separate context and evidence policy are designed.
Arcade tracking and scores can provide prior art without mixing datasets.

## Recommended first slice and acceptance

First agree on a real-client versus NPC-adapter architecture, the human-death
policy, scaling semantics and what "preserve settings" means when authored NPC
loadouts conflict with global weapon/Force disables. Recommend server legality
gates remain authoritative and unsupported scripted requirements be reported.

Prototype one legally installed SP map/encounter with two humans, one
Stormtrooper, one intermediate Force user and one boss. Keep original content
outside the repository: players/server operators supply their own licensed game
assets. This checkout and its code do not establish redistribution rights for
retail maps, dialogue, music, models or scripts.

Acceptance should demonstrate: no enemies before their story trigger; bounded
nearby activation; correct original loadouts and factions; level 2 versus 10
behavior; health scaling applied exactly once; Merc/Tank modifiers without
inventory loss; no repeated kill rewards; correct party-wipe/reset behavior;
clean reconnect/map transition; bounded slot exhaustion with no kick loop; and
unchanged existing modes and multiplayer movement. Audit at least one door,
scripted death target, cinematic and level transition before claiming a
campaign map is supported.

Use engine-free helpers plus Boost tests for deterministic scaling, role
selection, activation gates, slot queues and score/reset policy. Add real
dedicated-server/client playthrough checks for scripts, physics and progression.
The build commands are in the repository's contributor instructions; game-only
target is `jampgamex86_64`, tests `UnitTests`, dedicated target on Linux x86_64
is `taystjkded.x86_64`.

Ask Gemini for a phased design and per-map compatibility checklist before
implementation. The owner intends to work out those specifics with Gemini;
do not treat unresolved proposals here as approved functionality.
