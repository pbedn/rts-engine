# Implemented But Currently Unused (Tracking TODO)

## Goal
Keep a concrete list of features/data already implemented in code or editor workflows that are not yet consumed by runtime gameplay/rendering, so future phases can intentionally wire them in.

## Current TODO List
- Map script objects (`waypoint`, `trigger zone`, `ambient spawner`)
  - Status: editor tool + save/load + validation + editor rendering are implemented.
  - Gap: no match/runtime gameplay system reads `map.script_objects`.
  - References: `src/core/map.h`, `src/core/map_io.c`, `src/render/render_scenes.c`, `src/input/input.c`

- Map `region_id` layer
  - Status: stored in `Map`, serialized/deserialized, covered by map I/O tests.
  - Gap: no current simulation, AI, or renderer logic uses `region_id`.
  - References: `src/core/map.h`, `src/core/map_io.c`, `tests/test_map_io.c`

- Map rule flag `MAP_RULE_NO_RUSH`
  - Status: editable in map editor, persisted in map files, shown in editor metadata line.
  - Gap: no gameplay/rules system enforces a no-rush restriction in matches.
  - References: `src/input/input.c`, `src/core/map_io.c`, `src/render/render_scenes.c`

- `res/aoe1hud.png` art asset
  - Status: present in repository resources; render asset registry now includes planned texture entry and optional runtime loading path.
  - Gap: no HUD/world render path consumes this texture yet (still placeholder panels).
  - References: `res/aoe1hud.png`, `src/render/render_assets.c`, `src/render/render_match.c`

## Notes
- This list is intentionally scoped to items verified in the current code review.
- When a TODO item is integrated, remove it here and reference the phase summary doc that completed the integration.
