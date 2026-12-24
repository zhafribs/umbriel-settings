# Window Rules page

`umbriel-settings --page windowrules` (also `window-rules`) manages `[[window_rule]]` entries.

- Managed rules live in `umbriel-settings.toml` and are ordered. Edits, duplicates, deletes, and moves stay in memory until **Apply**. Each rule card shows a human-readable title, **Matches** and **Changes** chips, and compact edit, duplicate, delete, and move controls; raw JSON sits behind **Config**.
- Inherited rules stay in `config.toml` or another include and are read-only here. They use the same readable cards with **Config** and **Copy to managed**; copying creates an editable managed copy without touching the owning file.
- Managed rules are appended through the optional include. A rule defined later in `config.toml` or another include is evaluated after the managed rules and wins conflicting fields; affected cards show a **Later** badge.
- Detection is a snapshot picker fed by `umbriel windows --json`; there is no compositor-side interactive pick. It hides the settings window and, by default, hidden windows. Refresh re-reads the list; while the picker is open it refreshes automatically when the reported windows change. **Use focused window** captures the currently focused window through `umbriel focused-window --json`. **Detect from open window** is the primary action; **Add rule manually** opens an empty editor.
- The picker exposes Application ID, Size, Position, Title, and Output by default. **More capture options** adds XDG tag, content type, dialog, and force-floating. Defaults capture an anchored exact `match.app_id` plus the floating pixel size. Position is stored relative to the output's usable area, and tiled, fullscreen, or maximized windows capture no geometry.
- Fields are discovered from `umbriel config schema --json` at runtime, including whichever floating-size or position keys the installed version exposes. The editor starts with grouped Match, Opening, Appearance, and Behavior fields; **More fields** reveals the complete five-group schema editor, and **Advanced** shows technical paths and captions. The editor supports Clear/Inherit on every row and omits border-color fields.
- A rule with no match selectors warns but is allowed; it affects every window. Rules have no enabled flag or description key, so deleting a managed rule is the only way to disable it.
- Search filters managed and inherited cards by friendly title, summary, or raw rule text. **Show all advanced window-rule settings** at the bottom enables Advanced mode; **Simple controls** returns to the compact view. **Reset Page** (in the filter row, with confirmation) stages deletion of all managed `[[window_rule]]` entries for the next Apply.

[All pages](README.md)
