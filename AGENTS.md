# Agent instructions — umbriel-settings

Small C++/Wayland settings app. Ponytail style: smallest change that fully
solves the task, no unrequested abstraction.

## Read first

- `docs/architecture.md` — layers, data flow, page map.
- `docs/configuration.md` — managed-file contract (do not write outside it).
- `docs/development.md` — build and test commands.
- `docs/vendoring.md` — vendored `noctalia-ui` patch workflow.

## Rules

- Verify changes:
  ```sh
  nix develop --command bash -c 'meson compile -C build && meson test -C build --print-errorlogs'
  ```
- Keep page code in `src/app/pages/`; shared helpers live in
  `src/app/window_internal.h`. Do not grow `window.cpp` with page bodies.
- Never edit `vendor/noctalia-ui/` directly; patch files under `vendor/patches/`.
- Keep `schema_meta` curated lists in sync with the live Umbriel schema; update
  the expected curated count in `tests/schema_test.cpp` when intentionally
  adding/removing a curated path.
- Test before claiming done; report what was verified and what was not.
