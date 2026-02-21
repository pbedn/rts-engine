# Grid Design in RTS Games

## 1. Small vs Big Tiles
Most RTS games separate **simulation resolution** from **visual presentation**:
- Simulation usually runs on many small cells (fine logical grid).
- Visual terrain can use larger art tiles/chunks.

So the map can look like larger terrain pieces while gameplay/pathfinding still uses fine cells.

## 2. Common RTS Pattern
Typical architecture is:
- Global pathfinding grid (walkable/blocked/cost per cell).
- Unit movement in continuous world space (not snapping every frame).
- Local avoidance/collision on top of path following.

This keeps pathfinding deterministic and understandable while motion looks smoother.

## 3. Pathfinding Flow
1. Convert start/goal world positions to grid cells.
2. Run A* (or equivalent) on grid graph.
3. Reconstruct cell path as waypoints.
4. Move unit in world space toward next waypoint.
5. Repath when dynamic blockers or congestion invalidate progress.

## 4. Tradeoffs
Smaller logical cells:
- Better movement fidelity and placement precision.
- Higher CPU/memory cost for pathfinding.

Larger logical cells:
- Faster pathfinding.
- Coarser control and more blocking artifacts.

A practical approach is to start with one logical cell per gameplay tile, then optimize with:
- hierarchical pathfinding,
- path caching,
- local steering,
- selective repathing.

## 5. Recommended Direction for This Project
For current architecture and learning goals:
- Keep deterministic grid pathfinding as the authoritative navigation model.
- Keep units in continuous movement execution with anti-stuck repathing.
- Design map as layered data (terrain/blockers/resources/spawns/metadata).
- Build map editor on top of the same map format used by runtime.

This gives a clear path toward better maps and AI-agent simulation without losing code readability.
