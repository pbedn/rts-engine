# Isometric Sprite Migration Plan (Pixel Art First)

## Goal
Define an incremental path from the current shape-based orthographic debug renderer to a 2D isometric, pixel-art presentation using sprites/spritesheets without destabilizing the simulation.

## Constraints (Current Architecture)
- Simulation logic is grid-based and should remain deterministic.
- Input/editor workflows currently assume orthographic tile-to-screen math.
- Rendering currently uses immediate-mode debug shapes (no texture pipeline yet).

## Migration Strategy (Phased)
1. Projection foundation (no visual change)
- Introduce explicit projection APIs for orthographic and isometric conversions.
- Keep current behavior on orthographic path as default.
- Add tests for conversion correctness and backward compatibility.

2. Render abstraction split (still shape fallback)
- Centralize world->screen projection usage in renderer and input/editor.
- Remove direct `tx * TILE_SIZE` / `ty * TILE_SIZE` math from scene code where practical.
- Add per-entity render sort key generation (base tile / feet position).

3. Texture asset pipeline foundation
- Add texture lifecycle ownership (load/unload) in render module.
- Introduce sprite descriptors:
  - texture handle
  - source rect (atlas frame)
  - anchor/pivot (feet/base point)
  - draw layer and z-sort key
- Keep shape rendering fallback for missing assets.

4. Isometric terrain rendering
- Render terrain as diamond tiles (or chunked terrain sprites) from authored terrain data.
- Preserve simulation map dimensions and pathfinding grid unchanged.
- Add editor overlay projection support (hover tile, flags, move-cost labels) on top of isometric terrain.

5. Entity sprite rendering (units/resources/buildings)
- Replace circles/rectangles/triangles with sprite draw commands.
- Add depth sorting by base/feet Y.
- Keep selection rings, HP bars, and command markers as overlays (projected to screen).

6. Map render-layer data authoring
- Extend map/editor data with visual tile IDs/variants separate from simulation terrain/flags.
- Keep simulation-authoring tools (walkable/buildable/move-cost/resource allowed) independent.
- Add deterministic save/load validation for render-layer references.

7. Animation and facing
- Add unit animation state mapping (idle/walk/attack/gather/death).
- Add directional facings (4/8 directions) while preserving deterministic simulation events.
- Decouple animation time from simulation state transitions where needed.

8. Pixel-art polish pass
- Camera/pixel snapping rules to avoid jitter.
- Consistent UI/world scaling policy.
- Palette/contrast pass for terrain readability and overlays.

## Technical Notes
- Simulation coordinates should stay in grid/world space; projection only affects presentation/input mapping.
- Isometric conversion introduces tile-edge ambiguity for screen->tile; editor/game input should sample consistently (tile center/bias rules).
- Tall sprites require base-point sorting; footprint rectangle order is not sufficient.

## Recommended First Implementation Chunk
- Complete Phase 1 (projection foundation), then refactor match/editor rendering and input code to call projection APIs before changing visuals.
