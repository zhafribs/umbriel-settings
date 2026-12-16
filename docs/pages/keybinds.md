# Keybinds page

`umbriel-settings --page keybinds` opens the keybind editor.

A bottom Apply/Discard footer mirrors the other long pages; the top filter actions remain available.

- It reads the effective map from `umbriel config get keybinds --json`, which already merges `config.toml` with every include.
- Bindings are grouped by Umbriel’s action categories and show inherited vs. managed state.
- The main search field filters the binding list while this page is active (`Showing N of total`).
- **Managed only** hides inherited bindings so overrides can be reviewed or cleared.
- New bindings use the recorder plus a free-form Umbriel action (`window-close`, `overview-toggle`, `spawn kitty`, …).
- Managed bindings can be rebound or deleted; rebinding a **Not active** entry to a free chord makes it effective.
- Inherited bindings are read-only here; change or remove one in the file that owns it.
- A managed override is only active when `config.toml` and later includes do not define the same chord. Shadowed entries show a **Not active** badge with the action Umbriel is actually using.
- Recording activates a `zwp_keyboard_shortcuts_inhibit_v1` inhibitor so Umbriel does not consume a chord that is already bound.

[All pages](README.md)
