# Architecture

Umbriel Settings is a standalone Wayland/C++23 application built with the UI
library from Noctalia Settings (vendored under `vendor/noctalia-ui/`).

## Layers

| Path | Responsibility |
| --- | --- |
| `src/main.cpp` | Entry point and CLI argument parsing (`--page`). |
| `src/app/application.*` | Wayland connection, window lifecycle, single-instance toggle. |
| `src/app/window.*`, `chrome.cpp`, `window_internal.h` | Settings window state, chrome (header/sidebar/filter/content), shared UI helpers. |
| `src/app/pages/` | One file per settings page (including `animations.cpp`); each defines `SettingsWindow::build*Page(...)`. |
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

- Pages share the page heading, card, compact option-row, badge, collapsible
  section, and jump-pill helpers in `src/app/window_internal.h`.
- Every page pins its notice banner, heading, and jump-pill row above the
  scrolling content. The first section opens by default.
- Schema rows are compact and Noctalia-style: label and explanation on the left,
  override state, Reset, and the control on the right. Status/Summary and
  Apply/Discard footer cards are not used; Reset Page and pending Apply/Discard
  actions live in the filter row.

## Verification

See [development.md](development.md) and [CONTRIBUTING.md](../CONTRIBUTING.md).
