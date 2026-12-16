# Keybinds page

`umbriel-settings --page keybinds` opens the keybind editor.

Apply/Discard live in the filter row and appear when bindings are staged.

- It reads the effective map from `umbriel config get keybinds --json`, which already merges `config.toml` with every include.
- Bindings are grouped by Umbriel’s action categories under collapsible cards; the first group opens by default. Managed entries carry an Override badge.
- The main search field filters the binding list while this page is active and hides the Add keybind card.
- **Overridden** hides inherited bindings so overrides can be reviewed or cleared.
- New bindings use the recorder plus a free-form Umbriel action (`window-close`, `overview-toggle`, `spawn kitty`, …).
- Managed bindings can be rebound or deleted; rebinding a **Not active** entry to a free chord makes it effective.
- Inherited bindings are read-only here; change or remove one in the file that owns it.
- A managed override is only active when `config.toml` and later includes do not define the same chord. Shadowed entries show a **Not active** badge with the action Umbriel is actually using.
- Recording activates a `zwp_keyboard_shortcuts_inhibit_v1` inhibitor so Umbriel does not consume a chord that is already bound.

[All pages](README.md)
