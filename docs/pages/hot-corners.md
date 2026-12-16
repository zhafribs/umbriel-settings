# Hot Corners page

`umbriel-settings --page hotcorners` configures the four screen corners.

- Each corner has an enabled toggle, a delay in milliseconds, and an action string.
- Actions accept the same Umbriel action syntax as keybinds, including `spawn <command>`.
- Disabled corners do nothing, and an empty action is ignored even when the corner is enabled.
- Rows show Managed, Pending reset, Not active, Staged, Inherited, Default, or Unset state with individual Reset buttons.
- The search field filters corner cards and rows by corner title, label, path, or description.
- **Reset Page** removes managed `hot_corners.*` keys.

[All pages](README.md)
