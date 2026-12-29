# Handoff: route-soak navigation and .bsp/.nav grid expansion

## Purpose

Improve actual bot route travel, not only route execution. The immediate problem is that bots
often leave a route, enter normal waypoint navigation, or walk to an exact historical route start
when a nearby recorded entry or direct .bsp/.nav connection would finish faster.

This is a navigation-soak task. It uses:

- all route data in `desktop/dueltracks/strafetrack_*.csv`;
- dueltrack escape and LOS-loss data;
- map `.bsp` files;
- `.nav` or waypoint data;
- server route-soak telemetry;
- existing bot route and waypoint code.

No bot logic should change until the local analysis produces a baseline and the proposed edits are
reviewed. The soak evidence can support the implementation, but observed route success, not
DuckDB/CSV popularity alone, decides whether a new edge is promoted.

## Existing code to check first

- Route selection: `BotSFJ_PickTrackRoute`, `BotSFJ_RoutePathsDirected`,
  `BotSFJ_GetTrackRouteCorridor`, `BotSFJ_GetRouteHintCorridor` in `ai_main.c`.
- Route soak: `BotSFJ_RouteSoakThink`, `BotSFJ_RouteSoakEnabledNow`,
  `BotSFJ_SoakStartSafe` in `ai_main.c`.
- Route entry, hop and replay helpers: `ai_strafejump.h`.
- Route data and export: `g_account.c`, `g_strafe_route.h`.
- Waypoint/navigation: `BotNav_NearestVisibleFreshWP`, `g_nav.c`, `g_navnew.c`, `ai_wpnav.c`.
- Existing cvars: `bot_soakmode`, `bot_strafetrial`, `bot_strafe_loosen`,
  `bot_strafe_trusthuman`, `bot_strafe_nodetimeout`, `bot_strafe_tolerance`,
  `bot_strafe_wallmargin`, `bot_strafe_minledge`.

Do not use line numbers. Search function names. Verify every name against the checked-out source.

## 1. Build a route baseline

For every map:

1. Import all `strafetrack_*` files into DuckDB. Keep route, node and input streams separate.
   Report record counts and which rows are duplicate imports.
2. Parse each recorded route:
   - exact start, every landing and end;
   - approach vector, hop direction, jump hold and strafe inputs;
   - success/fail/death/timeout;
   - entry node, end node and route family.
3. Build the waypoint graph from the `.nav`/waypoint data.
4. Build a `.bsp` collision graph:
   - floor and ledge polygons;
   - wall and door openings;
   - hazard, slime, lava, nodrop and trigger-hurt volumes;
   - movers and elevators if present.
5. For each recorded route start and end, report:
   - nearest `.nav` waypoint and Euclidean distance;
   - nearest reachable `.nav` waypoint with a swept floor-safe path;
   - nearest other route start/end;
   - direct swept route to the route start;
   - whether it is an island, a waypoint-adjacent link, or a route-chain endpoint.

Measure the current cost function against alternatives. Reproduce the bot's current selection where
possible, then calculate:

- Euclidean direct distance;
- `.nav` shortest walk distance;
- `.bsp` swept or grid shortest distance;
- route entry cost;
- route travel cost;
- route end-to-goal distance;
- route success and recent bot evidence.

The result must show when walking to the exact historical start is longer than a nearby entry,
direct ground link or alternate route chain.

## 2. Expand the route grid

Create a proposed edge format, not a new final format:

`map, from_type, from_id, from_xyz, to_type, to_id, to_xyz, mode, estimated_ms, risk, evidence`

Candidate edges:

- historical route start to historical route end;
- one landing to a later landing (valid mid-route entry);
- route end to nearby route start;
- route start/end to a nearby waypoint;
- offset start points 32-256 u around a valid route start;
- direct `.bsp`/`.nav` walk links that replace unnecessary detours;
- LOS-loss exits and escape/chase links.

Only add an edge if it has a swept, floor-safe path and every hazard check is present.
Do not lower or remove existing hazard barriers for a failed route.

## 3. Add near-start route-soak trials

Use `bot_strafetrial` and `bot_soakmode`; add a program bit only after the current mode gates are
reviewed. Soak trials must:

- teleport to a start proven safe by `BotSFJ_SoakStartSafe` or the same checks;
- wait grounded and nearly motionless before the attempt;
- try exact start, mid-route entry and 32-256 u offset entries;
- vary only one input factor in paired trials;
- measure short, long, sideways, stall, hazard, death and no-progress failures;
- record actual landing error in route-frame forward/lateral/vertical components;
- count route node timeout separately from map geometry failure;
- never include a human in the soak unless `bot_soak_observe 1`.

Failure repair trials should vary:

- start yaw offset;
- forward and strafe onset/duration;
- Force Jump hold;
- jump frame relative to the takeoff;
- approach velocity;
- recorded hop input versus an improvised input.

Promote a candidate offset or route edge only after repeated resolved successes and no deaths.
Suggested initial promotion gate: at least 5 resolved attempts, >70% success, no hazard/death
failures and a speed improvement over the old entry.

## 4. Improve route selection

The handoff is not to replace route replay with a separate all-purpose pathfinder. Improve
`BotSFJ_PickTrackRoute` and its surrounding navigation plan in stages:

1. add realistic entry cost (walk/jump to the entry);
2. add edge cost for the route prefix and landing chain;
3. add cost from the route end to the live goal;
4. rank alternate entries and route chains by total cost;
5. demote loops and repeated starts that made no goal progress;
6. keep route legality and hazard gates above learned bonuses.

Before changing bot logic, print the selected route, rejected reason counts and proposed
alternative cost for one repeatable movement case. The data should explain which bot code decision
creates the long detour.

## 5. LOS-loss and escape-route expansion

Join dueltrack geometry to LOS-loss events. Create 128 u map cells or a tighter grid in
narrow corridors. For each cell record:

- escape wins versus chase wins;
- time until sight is regained;
- route starts/ends reachable in the cell;
- human/bot side;
- average and recent outcome.

Tag route segments as escape, chase or neutral. They may receive a capped additive selection bonus,
but they must never bypass route legality or hazard checks.

## 6. Pure helpers and tests

Put testable navigation math in a new header, or an existing appropriate header. Unit-test:

- nearest safe route entry;
- reachability through a swept floor-safe segment;
- offset-entry legality;
- landing error classification;
- route-edge promotion thresholds;
- loop/short-shuffle penalties;
- LOS-cell merge and score update;
- Wilson or Wilson-like confidence for sparse evidence.

Run the smallest existing route/unit test target first, then the build and UnitTests command in
the repository instructions.

## 7. Required outputs

The local Copilot should provide:

1. per-map island and detour tables;
2. the route that would reduce a selected bot's current detour;
3. `.bsp` reachability evidence for each proposed edge;
4. exact cvar/code changes proposed;
5. tests that fail before and pass after the implementation;
6. one repeatable replay or soak command for acceptance;
7. no raw-frame CSV changes and no learned records promoted without soak evidence.

## Pasteable local-Copilot prompt

```text
Analysis and implementation handoff, but do not edit code yet.

Read docs/route-soak-navigation-handoff.md and docs/soak-modes-handoff.md.
Use Desktop/dueltracks for all strafetrack CSVs, dueltrack escape/LOS data,
and the relevant map .bsp/.nav files.

Build the route/waypoint/.bsp baseline described in the handoff. For each map,
identify exact-route islands, unnecessary long walks, alternate offsets, route
chains and LOS-loss escape zones. Reproduce the current route-selection cost
and explain the exact code path that chose the long route.

Return:
- per-map table of the 20 highest-cost avoidable detours;
- each candidate edge with .bsp reachability and hazard checks;
- proposed pure helpers and test cases;
- exact existing functions/cvars to change;
- a stopping rule for edge promotion.

Distinguish measured evidence, geometry facts and hypotheses. Include sample
sizes and reproducible queries. Do not edit source or raw data.
```
