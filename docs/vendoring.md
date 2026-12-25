# Vendored Noctalia UI

`vendor/noctalia-ui/` is Noctalia's `lib/` directory pinned to 5.8.0, plus a
small set of local patches needed by Umbriel Settings.

## Layout

- `vendor/noctalia-ui/` — upstream copy (`VERSION` = `5.8.0`).
- `vendor/patches/0001-umbriel-local-patches.patch` — server-side decoration
  request, keybind recorder fixes, and the matching `meson.build` entry.
- `scripts/sync-noctalia-ui.sh [path-to-noctalia/lib]` — replaces the vendored
  copy from a local Noctalia checkout, applies every patch in `vendor/patches/`
  in order, and restores `VENDORED.md`/`VERSION`.

## Patch policy

- Do not edit `vendor/noctalia-ui/` directly for project changes. Keep custom
  code in `src/` or add a patch under `vendor/patches/` and refresh it with
  `git diff --no-index` against a clean upstream copy.
- Upstream source for the current pin:
  `https://github.com/noctalia-dev/noctalia/tree/4990542c2812b4edc6da6148cc95446eeb444096/lib`.
- Noctalia and its UI library are MIT licensed; see `CREDITS.md`.

## Updating

1. Update `vendor/noctalia-ui/VENDORED.md` and `VERSION`.
2. Run `scripts/sync-noctalia-ui.sh /path/to/noctalia/lib`.
3. Re-generate or adjust `vendor/patches/` if upstream changed the patched areas.
4. `meson setup build --reconfigure && meson compile -C build && meson test -C build --print-errorlogs`.
