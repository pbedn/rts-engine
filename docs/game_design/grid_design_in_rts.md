# Grid Design in RTS Games

## 1. Small vs Big Tiles
Most RTS games separate **simulation resolution** from **visual presentation**:
- Simulation usually runs on many small cells (fine logical grid).
- Visual terrain can use larger art tiles/chunks.

So the map can look like larger terrain pieces while gameplay/pathfinding still uses fine cells.

## 2. Typical Patterns
1. Uniform grid (classic RTS style)
- Map is a 2D array of small cells.
- Each cell has flags: walkable, blocked, terrain cost, occupancy.
- Units move in world-space, but path planning happens on cell centers.
- Easiest model to debug, reason about, and pair with deterministic simulation.

2. Grid + subcell precision
- Path is found on a grid.
- Movement is smoothed with local steering/collision.
- Reduces blocky motion while keeping grid-based authority.

3. Navmesh (more modern RTS/MOBA)
- Pathfinding is not tile-based.
- Better for open irregular maps.
- Harder to implement/debug/editor early.

## 3. Common RTS Runtime Model
Typical architecture:
- Global pathfinding grid (walkable/blocked/cost per cell).
- Unit movement in continuous world space (not snapping every frame).
- Local avoidance/collision on top of global path following.

This keeps pathfinding deterministic and understandable while movement looks smoother.

## 4. How Pathfinding Usually Works
1. Convert start/goal world positions to grid cells.
2. Compute global path (usually A*) on the grid graph.
3. Reconstruct the path into waypoints.
4. Move unit in world space toward next waypoint.
5. Apply dynamic avoidance:
- temporary occupancy by units,
- repath when blocked too long,
- near-target tolerance (avoid requiring exact same cell),
- optional slot/reservation logic around targets.

For higher unit counts, common optimizations include:
- hierarchical A* (regions/chunks),
- flow fields for large groups,
- path caching.

## 5. Tradeoffs and Sizing
Smaller logical cells:
- Better movement fidelity and placement precision.
- Higher CPU/memory cost for pathfinding.

Larger logical cells:
- Faster pathfinding.
- Coarser control and more blocking artifacts.

Practical starting point:
- 32-64 px visual tile,
- 1 logical cell per tile.

Later evolution:
- keep visuals unchanged,
- increase navigation granularity (for example logical 2x2 subcells),
- then optimize with:
- hierarchical pathfinding,
- path caching,
- local steering,
- selective repathing.

## 6. Recommended Direction for This Project
For current architecture and learning goals:
- Keep deterministic grid pathfinding as the authoritative navigation model.
- Keep units in continuous movement execution with anti-stuck repathing.
- Design map as layered data (terrain/blockers/resources/spawns/metadata).
- Build map editor on top of the same map format used by runtime.

This gives a clear path toward better maps and AI-agent simulation without losing code readability.
