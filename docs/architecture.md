# Architecture

Umbriel Settings is a standalone Wayland/C++23 application built with the UI
library from Noctalia Settings (vendored under `vendor/noctalia-ui/`).

## Layers

| Path | Responsibility |
| --- | --- |
| `src/main.cpp` | Entry point and CLI argument parsing (`--page`). |
| `src/app/application.*` | Wayland connection, window lifecycle, single-instance toggle. |
| `src/app/window.*`, `chrome.cpp`, `window_internal.h` | Settings window state, chrome (header/sidebar/filter/content), shared UI helpers. |
| `src/app/pages/` | One file per settings page; each defines `SettingsWindow::build*Page(...)`. |
| `src/app/schema_form.*` | Renders controls for a schema option (bool, int, enum, path, etc.). |
| `src/app/palette.*` | Loads the Noctalia palette JSON and installs UI colors. |
| `src/core/schema/` | Parses live `umbriel config schema --json`: option model, curated metadata, value resolution. |
| `src/core/storage/` | Settings store, include manager, file edits, apply/discard. |
| `src/core/rules/` | Window rules, workspace rules, workspaces, keybinds. |
| `src/core/desktop/` | Icons, cursors, default apps, desktop-entry catalog, MIME apps. |
| `src/core/system/` | Command execution, GSettings, XDG dirs, Umbriel wrapper, external-edit detection. |
| `tests/` | Unit/integration tests (`core`, `desktop`, `schema` binaries). |
| `vendor/noctalia-ui/` | Upstream Noctalia `lib/` (5.8.0) + local patches. |
| `vendor/patches/` | Local vendor patches applied by `scripts/sync-noctalia-ui.sh`. |

## Data flow

1. `core/schema/schema` runs `umbriel config schema --json` and builds the
   option catalog; `core/schema/schema_meta` adds curated section names,
   labels, units, and descriptions.
2. Pages read effective values from the managed store
   (`core/storage/settings_store`, `include_manager`) and the live
   schema/outputs snapshots.
3. Edits are staged in the page state; **Apply** produces `settings::FileEdit`s
   and writes only the managed files (`umbriel-settings.toml`,
   `umbriel-outputs.toml`, `mimeapps.list`, and icon/cursor targets).
4. **Reload**/startup re-reads config, managed files, outputs, workspaces, and
   catalogs. Palette overrides come from
   `~/.config/umbriel/noctalia-palette.json` when present.

## UI conventions

- Pages share the same page hero, card, badge, and collapsible-section helpers
  in `src/app/window_internal.h`.
- Appearance, Input, and Layout & Workspaces pin the notice + hero + jump-pill
  row above their scroll region; other long pages use a normal scrolling column
  with an Apply/Discard footer.
- All user-visible strings are added through the translation table (`i18n`).

## Verification

See [development.md](development.md) and [CONTRIBUTING.md](../CONTRIBUTING.md).
