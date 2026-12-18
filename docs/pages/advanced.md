# Advanced page

`umbriel-settings --page advanced` browses the installed Umbriel schema.

- Sections are collapsible and lazy: effective values load only when a section is expanded, while headers show leaf and managed counts.
- Safe scalar types (bool, int, float, string, enum) are editable and staged through the managed file. Nullable values use Default/Inherit controls.
- Dedicated-page keys are hidden by default. **Show dedicated-page keys** reveals them read-only with an owner reason; **Modified only** limits the page to managed or pending changes.
- Read-only reasons distinguish theme-owned colors, file/restart-managed configuration, preset/file-managed effects, file-managed rule lists, file-managed keybinds and global shortcuts, containers, and unsupported types.
- Search covers labels, paths, and descriptions and auto-expands matching sections. It includes dedicated-page keys.
- Individual managed rows can be reset. There is deliberately no page-wide Reset on Advanced.
- **Apply** uses the normal validated publish/reload flow and refreshes the effective value caches and saved baseline afterward.

[All pages](README.md)
