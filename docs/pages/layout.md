# Layout & Workspaces page

`umbriel-settings --page layout` covers global layout, workspaces, and overview behavior.

- Curated sections: Layout, Scrolling, Dwindle, Master, Stacking, Tabs, Struts, Workspaces, and Overview.
- Layout mode, gap, extent presets, fullscreen exit behavior, struts, and the rest are read from the runtime schema and written sparsely to `umbriel-settings.toml`.
- `new_exits_fullscreen` is a toggle-chip control. Selecting **All** writes the string `all`; selecting individual values writes an array, with an empty array when nothing is selected.
- Per-output overrides use **Inherit** for layout mode and scrolling extent, plus workspace axis and cyclic workspace settings. Other output keys are left untouched.
- **Runtime workspaces** are read from `umbriel workspaces --json`, grouped by output, and show Active, Focused, and Override state with layout and window counts. The list is read-only.
- **Workspace rules** are managed as `[[workspace]]` entries. Inherited effective rules are shown read-only with an explanation of the file that owns them; duplicate selectors are rejected across effective and managed rules.
- The focused rule editor covers layout mode, gap, struts, scrolling extent, master position and width, dwindle preserve-split, and fullscreen exit behavior. Other fields already present in a managed rule are preserved untouched.
- Workspace inventory is managed on the Displays page.
- Search filters rows and sections by label, path, or description, and rule cards by selector or layout summary.
- **Reset Page** (in the filter row, with confirmation) removes `layout.*`, `workspaces.*`, `overview.*`, per-output layout overrides, and managed `[[workspace]]` rules. It keeps workspace inventory, inherited rules, and other output keys.
- **Apply** uses the normal validated publish/reload flow and refreshes the layout/output snapshots, saved baselines, runtime workspace list, and workspace rules afterward.

[All pages](README.md)
