# Keybinds page

`umbriel-settings --page keybinds` opens a read-only reference for the
effective keybindings reported by `umbriel config dump`.

- Keybinds are grouped into **Applications**, **Noctalia**, **Windows**,
  **Columns & tabs**, **Workspaces**, **Tools & screenshots**, and
  **System & hardware** (plus **Other** for unrecognised actions).
- Categories are collapsible cards; the first category opens by default. The
  category pill row at the top expands, collapses, and scrolls to its card.
- Each category is sorted by keybind stroke: modifier count first, then
  modifier order (`Mod`, `Ctrl`, `Alt`, `Shift`), then the key naturally.
- Chords render as keycap tokens, and common Umbriel, Noctalia, and spawn
  actions get human-readable labels with readable option notes such as
  **Works when locked** or **No repeat**. Hover an action to see its raw
  configuration action.
- Search matches keybind, raw action, friendly action, options, and category
  name.
- The summary row has a button showing the keybinds file path
  (`~/.config/umbriel/config.d/keybinds.toml`, falling back to `config.toml`);
  clicking it opens that file in the default editor.
- Everything is read-only and never writes to the managed override files.
  Keybinds are owned by the base configuration or its includes, including
  Nix-managed configurations. Edit them there, then press **Reload**.

[All pages](README.md)
