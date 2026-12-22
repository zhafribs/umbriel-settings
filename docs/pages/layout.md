# Layout & Workspaces page

`umbriel-settings --page layout` covers global layout, workspaces, overview, and per-workspace rules.

## Simple view

By default the page shows grouped, collapsible cards with top shortcut pills
for Layout, the active mode, Workspaces, Workspace rules, Overview, and
Per-output. Pills and card headers collapse/expand; pills also scroll to their
card.

- **Layout** — Layout mode with a one-line explanation, Gap, Client maximize,
  Extent presets as percentages (e.g. `33%, 50%, 67%`), and New windows exit
  fullscreen.
- **Active layout mode** — only the selected mode's settings appear
  (Scrolling, Dwindle, Master, or Stacking).
- **Workspaces** — runtime workspace chips grouped by output, read-only state,
  plus switching behavior (`back_and_forth`, `cross_output_switch`,
  `empty_above`, `skip_empty`).
- **Workspace rules** — managed `[[workspace]]` cards and focused editor.
  The editor shows **Layout mode** and **Gap** first; **More options** reveals
  struts, scrolling extent, master position/width, dwindle preserve-split, and
  fullscreen exit behavior. Other fields already present in a managed rule are
  preserved untouched.
- **Overview** — overview behavior plus **Window switcher** settings.
- **Per-output overrides** — grouped by output, inherited from global values
  unless overridden.
- A footer button **Show all advanced layout settings** switches to the full
  schema view.

## Advanced view

The filter-row **Advanced** toggle or **Show all advanced layout settings**
opens the full schema cards, including all layout modes, Tabs, Struts, Runtime
workspaces, per-output cards, and Additional schema keys. **Simple controls**
returns to the simple view. Search and the **Overridden** filter always use the
full schema view.

- Layout mode, gap, extent presets, fullscreen exit behavior, struts, and the
  rest are read from the runtime schema and written sparsely to
  `umbriel-settings.toml`.
- `new_exits_fullscreen` is a toggle-chip control. Selecting **All** writes the
  string `all`; selecting individual values writes an array, with an empty array
  when nothing is selected.
- Workspace rules are managed as `[[workspace]]` entries. Inherited effective
  rules are shown read-only; duplicate selectors are rejected across effective
  and managed rules.
- Workspace inventory is managed on the Displays page.
- Search filters rows and sections by label, path, or description, and rule
  cards by selector or layout summary.
- **Reset Page** (in the filter row, with confirmation) removes `layout.*`,
  `workspaces.*`, `overview.*`, per-output layout overrides, and managed
  `[[workspace]]` rules. It keeps workspace inventory, inherited rules, and
  other output keys.
- **Apply** uses the normal validated publish/reload flow and refreshes the
  layout/output snapshots, saved baselines, runtime workspace list, and
  workspace rules afterward.

[All pages](README.md)
