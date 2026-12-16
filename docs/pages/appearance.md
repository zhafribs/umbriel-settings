# Appearance page

`umbriel-settings --page appearance` is driven by Umbriel's runtime schema.

- Reads option metadata from `umbriel config schema --json` and effective values from `umbriel config get appearance --json`.
- Curated sections: Window frame, Blur, Shadow, Title bar, and Tab bar.
- Supports booleans, integers, floats, enums, strings, and string arrays. Float sliders stage on drag end; string arrays preserve order and use suggested title-bar buttons.
- Managed values are written sparsely to `umbriel-settings.toml`. Rows show Override, Pending reset, Not active, or Staged badges; baseline values stay unbadged. The Advanced filter toggles technical path/range/default details.
- **Not active** compares the saved managed file with effective values. Shadowed saved values stay Not active while a new edit is staged, and pending managed edits also carry a **Staged** badge.
- Search filters rows and sections by label, path, or description. **Overridden** shows only managed rows.
- **Reset Page** (in the filter row, with confirmation) removes only `appearance.*` leaves from the managed file. Theme-owned `colors.*` values are never edited.
- **Apply** uses the normal validated publish/reload flow and refreshes the effective Appearance snapshot and saved baseline afterward.
- If the schema or effective-value query fails, the page shows the error and keeps controls read-only.

[All pages](README.md)
