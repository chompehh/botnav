# Handoff: strafe-route connectivity and smoother navigation

Self-contained brief for a new session. Routing is known to be poor: **bots often take the long
way to their destination**. Do not spend the session proving that. Fix it, using route data and
map geometry to choose where to start and to check the result.

Combat soak modes are separate work (`docs/soak-modes-handoff.md`); do not change combat logic here.

## Goals

1. Smoother, faster strafe route travel and quicker reaction to a new goal (a fleeing opponent).
2. A denser route web: join or start a route **near** its recorded point instead of detouring to
   the exact spot.
3. Use the escape routes that exist in the recorded routes and dueltracks (they often break line
   of sight and use the environment), both to flee and to chase.
4. A soak mode that tries offset starts and repairs failed jumps (short, long, sideways) by
   varying movement input, yaw and Force Jump hold.
5. Remember where line of sight is repeatedly lost, and learn how to escape into or chase
   through those places.

## What the code does today (verify by searching the names)

`BotSFJ_PickTrackRoute` (`ai_main.c`) already chains routes and allows mid-route joins, but with
tight limits that are the first suspects for long detours:

| Entry type | Limit |
|---|---|
| Circle-jump start (`entry 0`) | within `BOT_SFJ_TRACK_APPROACH_RADIUS` (3072 u), height ≤256 u |
| Mid-route landing (`bot_strafe_loosen 1`) | within 192 u (`BOT_SFJ_TRACK_LOOSE_PICKUP_RADIUS`; 96 u strict), height ≤256 u, and ≥0.5 alignment with the current move direction |
| Route chaining | 1024 u (`BOT_SFJ_TRACK_CHAIN_RADIUS`) |

- A circle start is approached at its exact recorded position (touch 48 u). There is no offset start.
- Entries also need `BotSFJ_CorridorSegmentIsClear` and `BotWaypointSkipPathSafe`; a straight
  unsafe segment rejects an entry that a walk path could reach.
- `rejected[]` in the picker counts why candidates were dropped.
- Related: `BotSFJ_UpdateConnections`, `BotSFJ_RoutePathsDirected`, `BotSFJ_RouteSoakThink`,
  `BotSFJ_RouteSoakEnabledNow`, `BotSFJ_SoakStartSafe`, `ai_strafejump.h`, `g_strafe_route.h`,
  export code in `g_account.c`, `ai_wpnav.c`.
- `bot_soakmode 2` cycles route starts with no humans; `3` also runs while humans spectate.

## Work, in order

1. **Picker cost.** Make the choice minimise estimated total time to the goal: approach (walk
   path, not straight line) + route + end-to-goal. Compare it with plain waypoint travel and take
   whichever is faster. Re-plan promptly when the goal moves sharply, but never mid-air.
2. **Wider entry.** Accept landings and offset starts (32–256 u around a start) when the swept,
   floor-safe check passes; relax the alignment rule when a turn is achievable on the ground.
3. **Connectivity grid.** Add validated edges: route end to nearby start, route to waypoint,
   waypoint shortcuts, landing to landing.
4. **Soak.** Extend route soak to try offset starts and repair failed hops one factor at a time
   (yaw, forward/strafe timing, jump frame, Force Jump hold, approach speed). Record landing
   error. Promote after ≥5 resolved attempts, >70% success, no deaths and faster than before.
5. **Escape and LOS spots.** Cluster LOS-loss positions into map cells; tag routes through them
   as escape or chase with a small capped bonus.

Ship 1–2 first; they need no new data.

## Data (local machine only)

`~/Desktop/dueltracks` holds `strafetrack_*` and `dueltrack_*` CSVs; `.bsp` and `.nav` files are
also local. Use DuckDB and report sample sizes with the query. A cloud session cannot see these:
it can do steps 1–2 from code and ask for exports for the rest. Never edit the raw files.

## Must not break

- Never drop hazard, `trigger_hurt`, lava, slime or nodrop checks. Recorded human hops with
  `bot_strafe_trusthuman 1` keep their existing exception.
- Learned bonuses are additive, capped, and never override legality or movement safety.
- Airborne input stays route-owned; explicit objective goals (flags etc.) keep priority.
- C89 style in `codemp/game`; testable logic as `static inline` helpers with tests in `tests/`.
- New cvars: `XCVAR_DEF` in `g_xcvar.h`, documented in `docs/bot-cvar-outline.md`.

## Done when

- Unit tests cover entry choice, offset entry, cost ranking and edge promotion.
- `jampgamex86_64` builds and `UnitTests` pass.
- With route debug on, a repeatable case shows a shorter chosen path than before.

## Paste into the new session

```text
Read docs/route-soak-navigation-handoff.md and improve bot strafe routing and connectivity.
We already know routing needs work (bots take the long way), so implement, don't just analyse.
Start with steps 1 and 2, add tests, build, and open a PR.
```
