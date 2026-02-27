# AGENTS.md

This file defines default working rules for coding agents in this repository.

## Workflow Rules
- Always run `make test` after code changes.
- Always run `make -j4` to verify build success.
- If tests fail, fix or clearly document why they fail.

## Code Readability Rules
- This project is both implementation and learning material.
- Prefer simple, explicit C over advanced/clever syntax that is hard to reason about mentally.
- Avoid techniques that are difficult to revisit months later unless they provide clear value.
- If an advanced technique is necessary, explain it in code comments and in phase docs.
- Include order in `.c` files:
  - include the module's own header first
  - then standard library headers
  - then project headers
- Header/source boundaries:
  - headers should contain declarations only (except small `static inline` helpers when justified)
  - source files contain definitions
- Pointer style: use `Type *name` (not `Type* name`)
- Use `const` for read-only inputs wherever applicable.
- Maintain explicit formatting discipline:
  - 4 spaces indentation, no tabs
  - braces on new lines
  - one statement per line

## Commenting Rules
- Add short file header comments explaining **what** each file/module is responsible for.
- Add function comments explaining **how** the function works when behavior is not immediately obvious from the code.
- Add line comments for non-obvious behavior, edge cases, invariants, or tricky state transitions.
- Keep comments precise and technical; avoid redundant comments that restate obvious code.

## Documentation Rules
- For each completed phase/stage, add a summary document under `docs/codex/`.
- Use filename pattern: `docs/codex/<phase-name>.md`.
- Include:
  - goal
  - key code changes
  - validation commands run
- For architecture patterns, algorithms, advanced C syntax/techniques, and important tradeoffs:
  - document in code comments
  - document in the phase summary under `docs/codex/`

## Git Rules
- After completing requested work:
  - stage all related changes.
  - do not commit immediately; ask for confirmation and wait.
  - usually, manual testing will be done first; after that, address regressions (fixes or revert), then commit.
- Prefer commit message as the stage/phase name plus short description (for example: `4.3 - combat engagement stabilization`).

## Phase Naming Rules
- Do not use `A` prefix in phase names.
- Use numeric phase naming only, for example:
  - `4.5.15 render decomposition`
  - `2.6 economy balance pass`
- Apply this naming consistently in:
  - commit messages
  - phase summary docs in `docs/codex/`
  - references in architecture-oriented documentation

## Test Organization Rules
- Keep broad flow tests in integration-style files (for example `tests/test_game_integration.c`).
- Add isolated edge-case tests in module-specific test files when possible.
- For every touched deterministic behavior/system, add or update tests.
- If behavior is testable as deterministic simulation logic, it must be covered by unit and/or integration tests.
- If behavior is not realistically automatable (for example visual-only graphics output), tests are optional and manual verification is acceptable.
- For each phase/behavior change, tests should cover:
  - at least one happy path
  - at least one failure or edge path
- If behavior changes intentionally, update existing tests in the same change.
- If camera/screen/world transforms are touched:
  - add/update round-trip conversion tests (`screen -> world -> screen`, and/or tile parity checks)
  - verify orthographic + isometric paths
  - verify at least two zoom levels and non-zero camera pan.

## Architecture Discipline Rules
- Prefer `simulation > rendering` when deciding system ownership and responsibilities.
- Keep module boundaries clear and avoid circular dependencies.
- Keep tile-space and world-space logic explicit; use conversion APIs instead of mixing coordinate spaces ad hoc.
- Avoid premature abstractions and premature optimizations unless justified by clear correctness/maintainability/perf evidence.
- Camera coordinate conversion must use `WorldCamera` APIs as the authoritative path.
- Avoid duplicated camera state across modules; keep one source of truth for zoom/origin/viewport fields.

## Refactor Safety Rules
- Keep architecture/style refactors and behavior changes in separate commits whenever feasible.
- For camera/input/render refactors, run a manual smoke pass before commit:
  - unit selection box
  - single-click select
  - move/gather/attack target markers
  - building placement preview
  - minimap click/drag navigation
  - orthographic and isometric modes


## General
- Keep changes incremental and phase-based.
- Do not skip tests, docs, or commit unless explicitly requested.
- Keep the codebase suitable for future AI-agent simulation runs by preserving deterministic logic where possible.
- Always update `GAME_VERSION_TEXT` in `src/game/constants.h` for each completed phase/stage change before commit.
