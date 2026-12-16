# Cursors page

`umbriel-settings --page cursors` manages the live cursor theme and size.

- Umbriel's live cursor is owned by `[input.cursor]` in the managed TOML. Changed theme/size keys are written sparsely and reloaded normally.
- GTK3/GTK4 `settings.ini` receive `gtk-cursor-theme-name` and `gtk-cursor-theme-size`; `xsettingsd/xsettingsd.conf` receives `Gtk/CursorThemeName` and `Gtk/CursorThemeSize` when present; GSettings receives `org.gnome.desktop.interface cursor-theme` and `cursor-size`.
- Themes are discovered from the Xcursor search path by finding directories that contain `cursors/`. Duplicate IDs merge in search order, and `Inherits` drives fallback.
- The list shows four previews (`left_ptr`, `xterm`, `hand2`, `watch`) plus name, exact ID, and Current, Staged, or Missing badges. A larger `left_ptr` preview uses the selected size (capped for layout).
- Size is constrained to 1–512. **Reset Page** in the filter row (with confirmation) stages removal of the managed Umbriel keys, GTK keys, and GSettings values. **Discard** clears pending changes without writing.
- Xcursor previews are decoded internally; no libXcursor dependency is added. Malformed or truncated cursor files are ignored.
- `XCURSOR_PATH` overrides the Xcursor search path. `XCURSOR_THEME` and `XCURSOR_SIZE` are exported by Umbriel only at startup, so already-running Qt/X11/libXcursor applications may keep the old cursor until Umbriel restarts. No environment.d or systemd publication is performed.

[All pages](README.md)
