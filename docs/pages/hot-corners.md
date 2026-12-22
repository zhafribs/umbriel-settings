# Hot Corners page

`umbriel-settings --page hotcorners` configures the four screen corners.

- The page opens with a dynamic desktop preview sized to the available window width and the connected displays' layout and aspect ratio. Resizing the window recalculates the preview and keeps the four hotspots at the calculated desktop corners. Click a corner in the preview or use the corner buttons to edit it below.
- The earlier card overview is preserved as the `hot-corner-1` git tag.
- Each corner has an enabled toggle, a delay in milliseconds, and an action string.
- Actions accept the same Umbriel action syntax as keybinds, including `spawn <command>`.
- Disabled corners do nothing, and an empty action is ignored even when the corner is enabled.
- Rows show Override, Pending reset, Not active, or Staged badges with individual Reset buttons; Advanced reveals technical metadata.
- The search field filters corner settings by corner title, label, path, or description, and shows matching cards for all corners.
- **Reset Page** (in the filter row, with confirmation) removes managed `hot_corners.*` keys.

[All pages](README.md)
