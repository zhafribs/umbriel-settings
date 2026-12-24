# Managed configuration contract


The persistence model is intentionally narrow:

- It writes shared overrides to `~/.config/umbriel/umbriel-settings.toml`.
- It writes per-machine display overrides to `~/.config/umbriel/umbriel-outputs.toml`.
- It adds both files to `[include.optional].files` in `config.toml` as optional includes.
- It does not edit the rest of `config.toml`; the include editor preserves comments and unrelated keys.
- Before writing, it validates a temporary candidate include with `umbriel config validate -c`.
- On success it writes the managed file, adds the include if needed, and runs `umbriel msg config-reload`.
- Backups are stored under `$XDG_STATE_HOME/umbriel-settings/backups/` with a `.meta` sidecar recording the original target path; the Backups page can restore or delete them.
- Unsaved edits are persisted as `$XDG_STATE_HOME/umbriel-settings/draft.json` and restored on the next start for the same config path. Apply first opens a review of pending changes.
- The Displays **Try** action snapshots the affected files, writes a `$XDG_STATE_HOME/umbriel-settings/trial.json` token, spawns a detached `umbriel-settings --watch-trial <token>` process, and restores the snapshot after 30 seconds unless **Keep** is chosen. **Go back** restores immediately.
- Removing the include line and the managed file cleanly uninstalls the config contribution.
- Icons and default applications use the standard XDG/GTK/Qt locations, not Umbriel TOML. Cursors also write Umbriel's `[input.cursor]` and `[effects] cursor` because the compositor owns the live cursor and cursor effect.
- Keybinds are read-only in this app and come from `umbriel config dump`; they are never added to the managed override files.

## Files and precedence

- Base config: `$XDG_CONFIG_HOME/umbriel/config.toml` (read, never rewritten).
- Managed overrides: `$XDG_CONFIG_HOME/umbriel/umbriel-settings.toml` (optional include).
- Per-machine display overrides: `$XDG_CONFIG_HOME/umbriel/umbriel-outputs.toml`.
- Default applications: `$XDG_CONFIG_HOME/mimeapps.list`.
- Palette override: `$XDG_CONFIG_HOME/umbriel/noctalia-palette.json` when present.
