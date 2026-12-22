# Window Rules page

`umbriel-settings --page windowrules` (also `window-rules`) manages `[[window_rule]]` entries.

- Managed rules live in `umbriel-settings.toml` and are ordered. Edits, duplicates, deletes, and moves stay in memory until **Apply**.
- Inherited rules stay in `config.toml` or another include and are read-only here. **Copy to managed** creates an editable managed copy without touching the owning file.
- Managed rules are appended through the optional include. A rule defined later in `config.toml` or another include is evaluated after the managed rules and wins conflicting fields; affected cards show a **Later** badge.
- Detection is a snapshot picker fed by `umbriel windows --json`; there is no compositor-side interactive pick. It hides the settings window and, by default, hidden windows. Refresh re-reads the list.
- Defaults capture an anchored exact `match.app_id` plus the floating pixel size. Title, XDG tag, content type, output, position, dialog, and force-floating are opt-in. Position is stored relative to the output's usable area, and tiled, fullscreen, or maximized windows capture no geometry.
- Fields are discovered from `umbriel config schema --json` at runtime, including whichever floating-size or position keys the installed version exposes. The editor uses the schema leaf path, shows a short explanation for every field, supports Clear/Inherit on every row, and omits border-color fields.
- A rule with no match selectors warns but is allowed; it affects every window. Rules have no enabled flag or description key, so deleting a managed rule is the only way to disable it.
- Search filters managed and inherited cards by summary or raw rule text. **Reset Page** (in the filter row, with confirmation) stages deletion of all managed `[[window_rule]]` entries for the next Apply.

[All pages](README.md)
