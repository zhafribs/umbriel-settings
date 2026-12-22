# Keybinds page

`umbriel-settings --page keybinds` opens a read-only list of the effective
keybindings reported by `umbriel config dump`. The list is searchable by chord,
action, or option, and never writes to the managed override files.

Keybinds are owned by the base configuration or its includes, including
Nix-managed configurations. Edit them there, then press **Reload**.

[All pages](README.md)
