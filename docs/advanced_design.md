# Advanced Design

RTS Engine roadmap toward an **Age of Empires (1997)-like core game**.

Scope:
- Include core simulation/gameplay systems only.
- Exclude graphics polish, audio, and menu/UI shell.

Current baseline (already present in project):
- Grid map, unit movement, A* pathfinding.
- Multi-unit selection and command broadcasting.
- Building placement with footprint validation.
- Resources (basic gather/drop-off loop).
- Combat basics (range/cooldown/health/death).
- Enemy finite-state AI baseline.

---

## 1. What Is Still Missing (Core Systems Gap)

1. Economy depth
- Multiple resource types (Food/Wood/Stone/Gold).
- Worker role logic by resource type (hunt/chop/mine/farm/fish).
- Deposits and storage buildings by economy tier.
- Resource depletion lifecycle and long-term map economy.

2. Tech progression
- Age advancement (Stone/Tool/Bronze/Iron equivalent progression model).
- Technology research graph and unlock dependencies.
- Upgrade effects on units/economy/buildings.

3. Production and build pipeline
- Builder assignment and construction time.
- Unit training queues with per-building production slots.
- Building prerequisites and placement constraints by type.

4. Combat depth
- Attack classes (melee/ranged/siege), armor/pierce model.
- Projectile simulation for ranged units.
- Stances, target priorities, formation/group behavior.
- Auto-acquire + disengage rules.

5. Map control and visibility
- Fog of war and explored/unexplored memory.
- Line-of-sight per unit/building.
- Stealth/reveal interactions (optional advanced).

6. Ownership and diplomacy
- Full player model (human + AI players).
- Team/enemy/ally diplomacy matrix.
- Friendly-fire, shared vision options.

7. Win/lose and match rules
- Defeat conditions (no villagers/TC, resign, wonder/timer variants).
- Victory checks and deterministic end-state.
- Scenario/win-condition configuration.

8. AI gameplay capability
- Economy planner (worker distribution, age-up timing).
- Build order execution and adaptive military production.
- Attack/defend strategic decision layers.

9. Simulation quality
- Deterministic fixed-timestep simulation.
- Replay/recording foundation.
- Save/load world state consistency.

10. Scale and robustness
- Group pathing and congestion handling.
- Performance for hundreds of units.
- Test harness for simulation invariants and regressions.

---

## 2. Target Architecture Additions

Add/expand these modules:
- `player/`: players, stockpiles, diplomacy, pop cap, tech state.
- `economy/`: resource definitions, gathering rules, drop-off logic.
- `production/`: build progress, training queues, spawn rules.
- `technology/`: tech tree, prerequisites, modifiers.
- `combat/`: damage model, projectile logic, targeting rules.
- `vision/`: LOS + fog of war map layers.
- `rules/`: victory/defeat and match config.
- `ai/`: economy AI + military AI planners.
- `sim/`: fixed tick scheduler, replay hooks, serialization interface.

Keep current principles:
- Simulation-first, deterministic-friendly.
- Explicit ownership and clear module boundaries.
- Input emits intents; game orchestrates; systems execute.

---

## 3. Advanced Phases

### Phase 1.1 - Multi-Resource Economy
Goal:
- Add `Food/Wood/Stone/Gold`.
- Extend resource nodes by type and yield rate.
- Worker gather behavior per type, stockpile per player.
Deliverables:
- Typed resources, per-player inventory, gather balancing constants.
- Deterministic gather accounting tests.

### Phase 2.1 - Player Model and Population
Goal:
- Introduce `Player` entity and ownership for all assets.
- Population usage/cap system.
Deliverables:
- `PlayerState`, pop cap buildings, unit pop cost checks.
- Defeat if no surviving critical assets (configurable rule).

### Phase 2.5 - Unit Locomotion Model Upgrade
Goal:
- Move units from strict tile occupancy to continuous movement occupancy.
- Keep terrain/buildings/resources as tile blockers.
Deliverables:
- Units no longer reserve tiles in map occupancy.
- Unit collision radius and local separation/repulsion.
- Grid pathfinding retained; path execution becomes continuous with crowd handling.
- Group movement pressure tests to avoid deadlocks and unit clumping.

### Phase 2.6 - Readability and UX Layer (No Art/Audio)
Goal:
- Make the shape-based simulation clearly playable before deeper systems.
Deliverables:
- Ownership colors for units/buildings and stronger selection clarity.
- Command feedback markers (move/gather/attack).
- Unit state visualization (idle/moving/gathering/returning/attacking).
- Expanded HUD: resources, pop, selected-unit summary, alerts.
- Optional logic-only minimap for battlefield awareness.

### Phase 3.1 - Construction Pipeline
Goal:
- Construction takes time and builder commitment.
- Building blueprints define cost, size, build time, prerequisites.
Deliverables:
- `BuildingType` definitions.
- Build progress system, interruption/cancel behavior.

### Phase 3.5 - Production UX Layer
Goal:
- Make construction/training systems operationally readable.
Deliverables:
- Build/train queue visualization and progress display.
- Disabled-action reasons in HUD (cost/prereq/pop-cap).
- Rally point and spawn feedback markers.

### Phase 4.1 - Unit Production System
Goal:
- Train units from building queues.
- Spawn validation and rally points.
Deliverables:
- Production queues, queue UI data (logic only), unit templates.
- Cost/time deduction and deterministic spawn timing.

### Phase 4.6 - Map System Upgrade
Goal:
- Build a robust, data-driven map system suitable for long-term RTS growth.
Deliverables:
- Multi-layer map data model (terrain, blockers, resources, spawns, metadata).
- Clear separation of simulation layers vs render layers.
- Deterministic map load/save format with versioning support.
- Validation pipeline for map integrity (bounds, blocked zones, unreachable critical spawns).

### Phase 4.7 - Map Editor
Goal:
- Create an in-project editor workflow for authoring and iterating RTS maps quickly.
Deliverables:
- Terrain/blocker painting and entity placement tools (resources, start positions, scripted objects).
- Editable map metadata (name, size, rules hooks).
- Save/load integration with runtime map format.
- Editor-side validation preview (walkability, buildability, spawn sanity).

### Phase 4.8 - Unit Flow and Anti-Blocking
Goal:
- Make multi-unit movement robust under crowding so units do not deadlock each other.
Deliverables:
- Hybrid movement model: global grid pathfinding + local steering/separation.
- Soft dynamic unit blocking (terrain/buildings remain hard blockers).
- Interaction slotting/reservations around gather/build/attack targets.
- Stuck detection with incremental repath and symmetry-breaking fallback.
- Deterministic regression scenarios for crowding near resources, buildings, and melee targets.

### Phase 4.9 - Hybrid Pathing Stabilization
Goal:
- Evolve the 4.8 foundation into a more stable hybrid model:
  global pathfinding + local crowd flow + persistent task-slot reservations.
Deliverables:
- Shared interaction-slot reservation layer with short TTL to reduce slot thrashing.
- Local crowd movement pass that biases velocity/step choice around nearby units (without diagonal commands).
- Group movement policy (leader route + follower offsets) for multi-unit orders.
- Deterministic incremental replan policy (budgeted retries, cooldowns, bounded fallback).
- Stress tests for choke points, resource drop-off crowding, and multi-attacker convergence.

### Phase 4.10 - Simulation Foundation Hardening
Goal:
- Lock simulation timing and deterministic utility layer before tech progression.
Deliverables:
- Fixed-step simulation loop with bounded catch-up and frame-delta clamp.
- Deterministic RNG utility with explicit GameState-owned seed/state.
- Determinism verification tests for repeated runs under identical inputs.

### Phase 5 - Technology and Age Advancement
Goal:
- Add tech tree and age-up progression.
- Unlock units/buildings/upgrades by age and prerequisites.
Deliverables:
- Tech graph data, research queue, upgrade modifiers.
- Age transition with global unlock propagation.

### Phase 5.1 - Age-Up Foundation
Goal:
- Add base age progression request + timed completion flow.
Deliverables:
- Age-up command flow and in-progress tracking per player.
- Initial HUD visibility for age-up state.

### Phase 5.2 - Age-Up Prerequisites and Tiered Costs
Goal:
- Gate age transitions by building prerequisites and per-age costs.
Deliverables:
- Query API with explicit lock reasons.
- Age2/Age3/Age4-specific cost model.

### Phase 5.3 - First Research Track (Logistics)
Goal:
- Add first full research pipeline end-to-end.
Deliverables:
- Research request + timed completion state.
- First applied effect (population-cap tech bonus).

### Phase 5.4 - Tech Graph and Dependencies
Goal:
- Move to explicit technology definitions with prerequisite links.
Deliverables:
- Dependency-aware unlock checks.
- Additional tech node and gather-bonus effect path.

### Phase 5.5 - Age-Gated Building Unlocks
Goal:
- Connect age progression to building availability.
Deliverables:
- Building blueprint min-age gating.
- Build panel/preview lock-state visibility.

### Phase 5.6 - Unified Unlock APIs
Goal:
- Centralize build/train unlock checks to one technology API layer.
Deliverables:
- Shared unlock calls for buildings and units.
- Reduced duplicated gating logic in build/train systems.

### Phase 5.7 - Additional Tech Effects
Goal:
- Extend tech effects beyond single stat toggles.
Deliverables:
- Carry-capacity tech bonus applied to existing and new units.
- Expanded research chain validation.

### Phase 5.8 - Phase Signoff and Progression Verification
Goal:
- Lock phase-level correctness before moving to next systems.
Deliverables:
- End-to-end progression tests (ages, unlocks, dependencies, effects).
- Stable baseline for data-driven extraction in 5.9.

### Phase 5.9 - Data-Driven Gameplay Definitions
Goal:
- Move balance/config values from C constants into flat data files so tuning does not require recompilation.
Deliverables:
- `data/` root directory with CSV tables for units/buildings/technologies and TOML for global rules.
- Strict loaders with clear parse/validation errors (file + line context).
- Runtime data catalog API used as the single source of loaded definitions.
- Deterministic tests for CSV and TOML parsing/validation paths.

### Phase 5.9.1 - CSV Gameplay Tables
Goal:
- Introduce tabular balance data for units, buildings, and technologies.
Deliverables:
- CSV schema with stable IDs and fixed headers.
- Loader + validation (unknown IDs, duplicates, missing rows).

### Phase 5.9.2 - TOML Global Rules
Goal:
- Introduce non-tabular game rule config in TOML.
Deliverables:
- Loader for simulation/economy/AI/age-up rule sections.
- Required-key validation to avoid silent defaults.

### Phase 5.9.3 - Runtime Integration
Goal:
- Wire loaded data into game systems in place of hardcoded constants.
Deliverables:
- Systems read from runtime data catalog (unit/building/tech/rules).
- Startup failure path when data is invalid or incomplete.

### Phase 5.9.4 - Authoring Workflow
Goal:
- Improve balancing iteration speed and safety.
Deliverables:
- Data validation command path (`make test` covered).
- Documentation for schema evolution and future editor compatibility.

### Phase 6 - Combat Model Upgrade
Goal:
- Replace flat damage with armor/pierce/class interactions.
- Add ranged projectiles and hit timing.
Deliverables:
- Unit combat stats schema, projectile subsystem.
- Targeting priorities, attack-move behavior.

### Phase 6.5 - Combat Readability Layer
Goal:
- Improve tactical clarity without art/sound dependencies.
Deliverables:
- Attack range previews and cooldown feedback.
- Target/focus indicators and hit feedback.
- Better visibility of unit roles and threat focus.

### Phase 7 - Formations and Group Commands
Goal:
- Stable control groups and formation movement.
- Better multi-unit command execution.
Deliverables:
- Group IDs, formation offsets, regroup logic.
- Collision stress tests.

### Phase 8 - Vision and Fog of War
Goal:
- Implement LOS and fog memory per player.
Deliverables:
- Visibility grids (`visible`, `explored`) per player.
- Enemy information gating based on visibility.

### Phase 8.5 - Fog and Intel UX Layer
Goal:
- Make fog-of-war information readable and actionable.
Deliverables:
- Distinct visible/explored/unexplored presentation.
- Last-known enemy ghosting/silhouette markers.
- Scouting and contact alerts in HUD.

### Phase 9 - Map Objects and Economy Extensions
Goal:
- Add farms/berries/hunt/fish style renewable/depleting economy mix.
- Add drop-off specialization and efficiency modifiers.
Deliverables:
- Resource lifecycle rules and worker task switching.

### Phase 10 - Rule System and Victory Conditions
Goal:
- Robust configurable match rules.
Deliverables:
- Standard annihilation victory.
- Optional timer/wonder/score rule hooks.

### Phase 11 - Strategic AI
Goal:
- AI can play full match loop (eco -> tech -> army -> attack).
Deliverables:
- Build orders, adaptive worker allocation, scouting assumptions.
- Army production + attack timing logic.

### Phase 12 - Determinism, Replay, Save/Load
Goal:
- Simulation reliability for long matches.
Deliverables:
- Fixed tick loop, deterministic RNG handling.
- Replay event log and snapshot/load format.

### Phase 12.5 - Debug and Replay Inspector
Goal:
- Improve balance iteration and desync/debug speed.
Deliverables:
- Tick-step, pause, and simulation speed controls.
- Overlay toggles for pathing, collision, AI states, and economy rates.
- Replay inspection hooks for core events.

### Phase 13 - Scale and Optimization
Goal:
- Support AoE-like match scale smoothly.
Deliverables:
- Pathfinding optimizations, update bucketing, profiling pass.
- Regression benchmarks and performance budgets.

---

## 4. Implementation Order Notes

Recommended strict order:
1. `1.1 -> 2.1 -> 2.5 -> 2.6 -> 3.1 -> 3.5 -> 4.1 -> 4.6 -> 4.7 -> 4.8 -> 4.9 -> 4.10 -> 5` (economy/ownership/locomotion/ux, map foundation, unit-flow stability, then simulation foundation before tech)
2. `6 -> 6.5 -> 7 -> 8 -> 8.5` (combat/control/visibility with readability support)
3. `9 -> 10 -> 11` (full game loop + AI)
4. `12 -> 12.5 -> 13` (stability/debugability/performance hardening)

Rationale:
- Economy and production systems are prerequisites for meaningful strategy.
- Continuous locomotion before production/combat expansion prevents heavy rework.
- A stronger map system and editor before deep tech/combat expansion reduces content bottlenecks.
- Dedicated anti-blocking phase prevents late-stage rewrites in economy/combat behaviors.
- Readability layers should ship alongside core systems, not after them.
- Advanced combat without production/tech causes rework.
- AI should be implemented after systemic rules are stable.

---

## 5. Minimum "AoE-like Core Complete" Definition

Core is considered complete when all are true:
- Multiple resource types with full gather/deposit/depletion loop.
- Construction + training queues with prerequisites and costs.
- Age progression and research upgrades affecting gameplay.
- Full combat model (melee+ranged, cooldown, armor interactions).
- Fog of war and LOS per player.
- At least one AI opponent that can run full economy/military loop.
- Deterministic enough to support replay/save-load without divergence.
