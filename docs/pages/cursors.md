# Cursors page

`umbriel-settings --page cursors` manages the live cursor theme, size, and effect.

- Umbriel's live cursor is owned by `[input.cursor]` in the managed TOML. Changed theme/size keys are written sparsely and reloaded normally.
- The Cursor effect dropdown lists `Off` plus the cursor presets and pools reported by the running compositor (`umbriel effects --json`). Selecting one writes `[effects] cursor` to the managed TOML; `Off` writes an empty string. The presets themselves must be included in the base config, for example Umbriel's bundled `glow`, `trail`, and `trail-path`.
- GTK3/GTK4 `settings.ini` receive `gtk-cursor-theme-name` and `gtk-cursor-theme-size`; `xsettingsd/xsettingsd.conf` receives `Gtk/CursorThemeName` and `Gtk/CursorThemeSize` when present; GSettings receives `org.gnome.desktop.interface cursor-theme` and `cursor-size`.
- Themes are discovered from the Xcursor search path by finding directories that contain `cursors/`. Duplicate IDs merge in search order, and `Inherits` drives fallback.
- The list shows four previews (`left_ptr`, `xterm`, `hand2`, `watch`) plus name, exact ID, and Current, Staged, or Missing badges. A larger `left_ptr` preview uses the selected size (capped for layout).
- Size is constrained to 1–512. **Reset Page** in the filter row (with confirmation) stages removal of the managed Umbriel keys, GTK keys, GSettings values, and `effects.cursor`. **Discard** clears pending changes without writing.
- Xcursor previews are decoded internally; no libXcursor dependency is added. Malformed or truncated cursor files are ignored.
- `XCURSOR_PATH` overrides the Xcursor search path. `XCURSOR_THEME` and `XCURSOR_SIZE` are exported by Umbriel only at startup, so already-running Qt/X11/libXcursor applications may keep the old cursor until Umbriel restarts. No environment.d or systemd publication is performed.

[All pages](README.md)
