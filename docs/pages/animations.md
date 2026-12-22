# Animations

`umbriel-settings --page animations` manages every `animation.*` option from
Umbriel's schema: global duration/curve, border, dialogs, dim unfocused,
layers, overview, scratchpad, window open/close/minimize/move/opacity/resize,
window drag physics, and workspace transitions, plus curve/effect/spring
configuration exposed by the installed schema.

- Each event card has a short introduction, and every option row explains its
  range, units, and effect.
- `Curve` is chosen from a dropdown of built-in easing presets and springs
  (`easeout`, `snappy`, `linear`, `bounce`, `elastic`, `smooth`, `bouncy`,
  `stiff`, and others). Choosing **Custom…** reveals a text input for a custom
  spring or Bézier value such as `spring:1,900` or `0.1,0.9,0.2,1`; existing
  custom values are prefilled. Springs set their own duration and ignore
  `Duration`.
- Extra controls are event-specific: `Style` picks the built-in window or
  workspace transition; `Scale` sets the Popin/Minimize size; `Effect` selects a
  custom animation preset and replaces `Style`/`Scale`; `Dim` and `Blur` control
  the shades and backdrop blur behind dialogs, unfocused windows, and
  scratchpads.

Every section is a collapsible card with a pinned jump pill. Edits are staged
in `umbriel-settings.toml`; **Reset Page** stages removal of all managed
`animation.*` keys.

[All pages](README.md)
