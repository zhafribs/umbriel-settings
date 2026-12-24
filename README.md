# Umbriel Settings

A standalone settings application for the [Umbriel](https://github.com/noctalia-dev/umbriel) Wayland compositor, built with the same C++ UI framework as Noctalia Settings.

> This repository is an independent fork of [theblack-don/umbriel-settings](https://github.com/theblack-don/umbriel-settings).
> Changes in this fork: display overrides are written to the per-machine
> `umbriel-outputs.toml` instead of the shared `umbriel-settings.toml`,
> icon/cursor edits also update `xsettingsd/xsettingsd.conf` when present,
> running `umbriel-settings` while it is already open toggles it closed (like
> Noctalia Settings), the Keybinds editor is removed, and display changes can
> be tried with an automatic detached rollback. Unsaved drafts survive closing
> the window; Apply opens a review of pending changes first. Rules & Devices
> and Backups pages cover layer rules, scratchpads, input devices, security
> rules, environment variables, and snapshot restore/delete. When the base config is managed outside
> the app (for example by Nix), keep keybinds in the owning config file instead
> of the GUI override layer.

**Version 0.2.0.** Settings pages: Overview, General, Displays, Autostart, Hot Corners, Appearance, Animations, Icons, Cursors, Input, Keybinds, Layout & Workspaces, Window Rules, Rules & Devices, Default Apps, Advanced, and Backups.

## Quick start

```sh
nix develop
meson setup build
meson compile -C build
./build/umbriel-settings
```

Install through Nix:

```sh
./build-nix.sh
umbriel-settings
```

## Commands

| Command | What it does |
| --- | --- |
| `meson setup build` | Configure the build directory. |
| `meson compile -C build` | Build `build/umbriel-settings`. |
| `./build/umbriel-settings [--page <id>]` | Run from the source tree. |
| `meson test -C build --print-errorlogs` | Run `core`, `desktop`, and `schema` tests. |
| `./build-nix.sh` | Build with Nix and install to the user profile. |
| `just configure` / `just build` / `just run` / `just test` | Development shortcuts. |

Tests need `-Dtests=enabled` (`meson setup build -Dtests=enabled`); the Nix
package keeps tests disabled.

- Read-only Keybinds page for the effective bindings from `umbriel config dump`.
- Schema-driven settings pages remain targeted at the live Umbriel 1.1 schema.

## Repository map

| Path | What it is |
| --- | --- |
| `src/app/` | Window, chrome, palette, schema forms, and the settings pages under `src/app/pages/`. |
| `src/core/` | Reusable logic grouped into `schema/`, `storage/`, `rules/`, `desktop/`, `system/`. |
| `tests/` | Test binaries for core, desktop, and schema behavior. |
| `vendor/noctalia-ui/` | Vendored Noctalia UI library (5.6.0); patches in `vendor/patches/`. |
| `nix/` | Nix package and development shell. |
| `assets/` | App icon and desktop entry. |
| `docs/` | Architecture, development, configuration, pages, and vendoring docs. |
| `scripts/sync-noctalia-ui.sh` | Refresh the vendored UI library and apply patches. |

## Documentation

- [Architecture](docs/architecture.md) — layers, data flow, page map.
- [Development](docs/development.md) — build, run, test, and vendoring workflow.
- [Configuration](docs/configuration.md) — managed file contract and precedence.
- [User interface](docs/user-interface.md) — search, layout, sections, filters, Reload.
- [Pages](docs/pages/README.md) — one reference per settings page.
- [Vendoring](docs/vendoring.md) — vendored Noctalia UI and local patches.
- [Contributing](CONTRIBUTING.md) — rules and verification checklist.
- [Historical plan](docs/plan.md) — original design milestones.

## Managed configuration

- Base config: `~/.config/umbriel/config.toml` (read only; never rewritten).
- Managed overrides: `~/.config/umbriel/umbriel-settings.toml` (optional include).
- Per-machine display overrides: `~/.config/umbriel/umbriel-outputs.toml`.
- Default applications: `~/.config/mimeapps.list`.
- Palette override: `~/.config/umbriel/noctalia-palette.json` when present.

## Credits

See [CREDITS.md](CREDITS.md). Noctalia and its `noctalia-ui` library are MIT
licensed; Umbriel is MIT licensed; Tabler icons are included under their own
license.
