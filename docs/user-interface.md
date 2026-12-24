# User interface

Umbriel Settings follows the Noctalia Settings layout: a compact header, a filter
row, a keyboard-friendly sidebar, and a single scrolling page column whose title
and section shortcuts stay pinned above the content.

## Search

- Content-search pages filter their own rows and cards; their search placeholder
  names the page, such as `Search hot corners…`. Keybinds uses the same search
  to filter the effective chord, action, and options.
- Other pages use `Search pages…` and filter the sidebar page list.
- Search text and caret position are preserved across rebuilds. IME preedit
  composition is not preserved.

## Sidebar

Pages are grouped so related settings sit together: Overview first, then
Desktop, Appearance, Input, Windows, and System. Group headings disappear when
a page filter leaves the group empty.

## Header and filters

- The header shows **Settings**, a refresh (Reload) button, and Close. Reload or
  Ctrl+R re-reads `config.toml`, the managed settings file, live outputs and
  workspaces, and the icon, cursor, and application catalogs. It refuses while
  the rule editor or unapplied edits are open, so staged changes are not lost.
- The filter row holds the search field, **Advanced**, **Overridden** (on pages
  that support it), and **Reset Page**. Reset Page asks for confirmation before
  staging removal of the page’s managed keys.
- **Discard** and **Apply** appear in the filter row only while changes are
  pending. Apply or Ctrl+S opens a **Review changes** screen first, then
  **Confirm Apply** (or Ctrl+S again) validates the candidate configuration
  before publishing and reloading. On Displays a **Try** button publishes
  display-only changes and shows Keep / Go back with a 30-second auto-rollback.
- Unsaved edits are written to a draft in the state directory within a moment
  of changing and restored when the window reopens for the same config path.

## Setting rows

- Each schema-driven setting is a single compact row: the label and a short
  explanation on the left, and its state badge, Reset button, and control on the
  right. Schema keys without curated metadata get a generated description, and
  custom rows such as Displays properties, Window Rules fields, workspace rule
  fields, and Cursor size carry their own help text.
- Only actionable states are badged: **Override**, **Staged**, **Pending
  reset**, and **Not active**. The normal Default/Inherited state stays unbadged.
- **Advanced** reveals technical metadata (configuration path, kind, range,
  default, and allowed values) under the explanation. On General, Displays, and
  Overview it reveals their extra advanced controls instead.
- **Overridden** hides rows that have no managed override.
- Enums with up to four choices use a segmented control; longer enums use a
  compact dropdown. Sliders and numeric steppers sit on the right with the value
  beside the control.

## Sections and filters

- The page heading is a Primary glyph and bold title. A compact jump-pill row
  lists the page sections and scrolls to them.
- The first section opens by default; the rest are collapsible cards whose
  expansion is remembered per page for the session. Clicking a pill expands its
  card and scrolls it to the top, and clicking a card header toggles it.
- Search hides pills, searches every section, and renders matching rows in flat
  expanded cards. Clearing search restores the accordion and its expansion
  state.
- Advanced uses category filter pills for All, Animation, Effects & theme,
  Rules, System, and Other, and keeps its lazy-loading schema cards. Its first
  visible section opens by default.
- Errors and status notices appear as banners above the page content; pages no
  longer carry separate Status/Summary or Apply cards.

See also: [Pages](pages/README.md) · [Configuration](configuration.md).
