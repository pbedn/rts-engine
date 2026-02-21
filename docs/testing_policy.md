# Testing Policy

This repository uses `make test` as the required regression check for gameplay code changes.

Rules:
1. Run `make test` before finalizing every phase implementation.
2. Any new phase must add or update tests that cover:
- New data invariants.
- New command/state transitions.
- At least one happy path and one failure/edge path.
3. If behavior changes intentionally, update existing tests in the same change.
4. A phase is not complete until tests pass.

Current suite entry point:
- `tests/test_all.c`

Command:
- `make test`
