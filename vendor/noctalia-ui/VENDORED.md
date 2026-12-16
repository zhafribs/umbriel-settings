Vendored from Noctalia 5.8.0:
  https://github.com/noctalia-dev/noctalia/tree/193d8644a0b03c85dca39f66d760c0a38422e0ee/lib

Local patches carried on top of upstream 5.8.0:
- wayland/xdg_decoration_globals.{cpp,h} and ToplevelSurfaceConfig::decorated
  request server-side decorations from the compositor.
- ui/controls/keybind_recorder.{cpp,h}:
  - Meta/Super modifier tracking from key symbols (Umbriel's modifier mask
    omits Super) and KDE-style Shift-as-modifier handling.
  - Escape cancels an in-progress recording.
  - onRecordingChanged callback for the host's shortcuts inhibitor.

Run scripts/sync-noctalia-ui.sh to refresh the upstream copy, then re-apply
these patches (see git history for the diff).
