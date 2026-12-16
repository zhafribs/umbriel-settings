# User interface

## Search

- Content-search pages filter their own rows and cards; their search placeholder names the page, such as `Search hot corners…`.
- Other pages use `Search pages…` and filter the sidebar page list.
- Search text and caret position are preserved across rebuilds. IME preedit composition is not preserved.

## Page layout

- Pages open with a Noctalia-style heading: a Primary glyph beside a Primary, bold title.
- Boolean toggles are right-aligned on their row title, and the content column is capped at a Noctalia-style maximum width on wide windows.
- Long settings pages end with an Apply/Discard footer. Displays keeps Reset Displays in its Summary card and does not duplicate it in the footer.
- **Reload** (the header menu button or Ctrl+R) re-reads `config.toml`, the managed settings file, live outputs and workspaces, and the icon, cursor, and application catalogs. It refuses while the rule editor or unapplied edits are open, so staged changes are not lost.

## Sections and filters

- Every page pins the notice, heading, and a compact jump-pill row above the scrolling sections, so the shortcuts stay reachable. Most pages include a Status/Summary pill that scrolls back to the top card. Content sections are collapsible cards that start collapsed; expansion is remembered per page for the session. Clicking a pill expands its card and scrolls it to the top, and clicking a card header toggles it.
- Keybinds and Advanced keep their category/group filter pills in addition to the pinned shortcuts.
- Hot Corners uses the same collapsible cards without jump pills.
- Keybinds uses filter pills for All and each action group. Selecting a pill filters the list and the Showing count follows it.
- Advanced uses category filter pills for All, Animation, Effects & theme, Rules, System, and Other, and keeps its lazy-loading schema cards.
- Status, summary, notices, and Apply/Discard cards are always visible and never collapsible.
- Search hides pills, searches every section, and renders matching rows in flat expanded cards. Clearing search restores the accordion and its expansion state.
- The Layout runtime workspace list stays hidden while searching.

See also: [Pages](pages/README.md) · [Configuration](configuration.md).
