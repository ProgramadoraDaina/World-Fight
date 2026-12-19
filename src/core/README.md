# core

Pure game rules (fighters, combat, state machines, timing). Built as the static library `world_fight_core`; tests live in `tests/core/`.

Rule: nothing in this folder may include SDL headers or depend on `app/`, `infra/` or `ui/`.
That keeps the rules unit-testable without a window, renderer or audio device.
