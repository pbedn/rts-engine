# AGENTS.md

This file defines default working rules for coding agents in this repository.

## Workflow Rules
- Always run `make test` after code changes.
- Always run `make -j4` to verify build success.
- If tests fail, fix or clearly document why they fail.

## Documentation Rules
- For each completed phase/stage, add a summary document under `docs/codex/`.
- Use filename pattern: `docs/codex/<phase-name>.md`.
- Include:
  - goal
  - key code changes
  - validation commands run

## Git Rules
- After completing requested work:
  - stage all related changes
  - create a commit
- Prefer commit message as the stage/phase name plus ome description(for example: `A4.3 - combat engagement stabilization`).

## Test Organization Rules
- Keep broad flow tests in integration-style files (for example `tests/test_game_integration.c`).
- Add isolated edge-case tests in module-specific test files when possible.

## General
- Keep changes incremental and phase-based.
- Do not skip tests, docs, or commit unless explicitly requested.
