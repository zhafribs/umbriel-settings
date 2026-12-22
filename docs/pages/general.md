# General page

`umbriel-settings --page general` opens the first live page. It manages:

- The physical key behind `Mod` in keybinds (`general.mod_key`): Automatic, Super, Alt, Ctrl, or Shift. `Mod` is a placeholder, not a physical key.
- Xwayland and its advanced variants, with the primary Xwayland output chosen from connected outputs
- Cheatsheet, focus-on-activate, modal-dialog attachment, restored maximize
- NVIDIA synchronization workaround

Edits are staged. **Apply** validates and writes; **Discard** drops pending edits; **Reset Page** in the filter row (with confirmation) stages removal of all managed General keys. The first section opens by default.

[All pages](README.md)

## Events & screencast

- Lid open/close command fields (`events.lid_open`, `events.lid_close`).
- `screencast.disable_dynamic_confirmation` toggle.
