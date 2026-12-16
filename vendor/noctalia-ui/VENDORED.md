Vendored from Noctalia 5.8.0 (upstream rev 193d8644a0b03c85dca39f66d760c0a38422e0ee):
  https://github.com/noctalia-dev/noctalia/tree/193d8644a0b03c85dca39f66d760c0a38422e0ee/lib

Local changes are stored in vendor/patches/ and applied automatically by
scripts/sync-noctalia-ui.sh:

- 0001-umbriel-local-patches.patch:
  - wayland/xdg_decoration_globals.{cpp,h} and ToplevelSurfaceConfig::decorated
    request server-side decorations from the compositor.
  - ui/controls/keybind_recorder.{cpp,h}: Meta/Super modifier tracking from key
    symbols (Umbriel's modifier mask omits Super), KDE-style Shift-as-modifier
    handling, Escape cancels an in-progress recording, and an
    onRecordingChanged callback for the host's shortcuts inhibitor.
  - meson.build: build the added Wayland decoration source.

Run scripts/sync-noctalia-ui.sh /path/to/noctalia/lib to refresh the upstream
copy and re-apply the patches.
