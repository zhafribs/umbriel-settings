# Animations

`umbriel-settings --page animations` manages every `animation.*` option from
Umbriel's schema: global duration/curve, border, dialogs, dim unfocused,
layers, overview, scratchpad, window open/close/minimize/move/opacity/resize,
window drag physics, and workspace transitions, plus curve/effect/spring
configuration exposed by the installed schema.

- **How animations work** at the top explains the shared model: each card is one
  event, `Enabled` switches it on or off, `Duration` is the non-spring length in
  milliseconds, and `Curve` shapes the motion. Unset rows inherit `General`.
- `Curve` accepts built-in names such as `easeout`, `snappy`, `bouncy`, or
  `elastic`, a cubic Bezier like `"0.1,0.9,0.2,1"`, or a spring like
  `"spring:1,900"`. Spring curves set their own duration and ignore `Duration`.
- Extra controls are event-specific: `Style` picks the built-in window or
  workspace transition; `Scale` sets the Popin/Minimize size; `Effect` selects a
  custom animation preset and replaces `Style`/`Scale`; `Dim` and `Blur` control
  the shades and backdrop blur behind dialogs, unfocused windows, and
  scratchpads.
- Every event card has a short introduction, and every option row explains its
  range, units, and effect.

Every section is a collapsible card with a pinned jump pill. Edits are staged
in `umbriel-settings.toml`; **Reset Page** stages removal of all managed
`animation.*` keys.

[All pages](README.md)
