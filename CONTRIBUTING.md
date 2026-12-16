# Contributing

## Setup

```sh
nix develop
meson setup build -Dtests=enabled
meson compile -C build
meson test -C build --print-errorlogs
```

## Rules

- Keep changes small and behavior-preserving refactors in separate commits from
  feature changes.
- Do not edit `vendor/noctalia-ui/` directly; add or update a patch under
  `vendor/patches/` and refresh with `scripts/sync-noctalia-ui.sh`.
- Put shared helpers in `src/app/window_internal.h` or `src/core/`; keep page
  builders in `src/app/pages/`.
- Update the matching doc in `docs/` when changing user-visible behavior or the
  managed file contract.
- Do not broaden file writes beyond the managed contract in
  [docs/configuration.md](docs/configuration.md).

## Verification checklist

```sh
nix develop --command bash -c 'meson compile -C build && meson test -C build --print-errorlogs'
./build-nix.sh   # optional: verify the Nix package builds
```

All three tests (`core`, `desktop`, `schema`) must pass. The `schema` test skips
live-compositor checks when `umbriel` is not on `PATH` (as in CI).
