# Animations

`umbriel-settings --page animations` manages every `animation.*` option from
Umbriel's schema: global duration/curve, border, dialogs, dim unfocused,
layers, overview, scratchpad, window open/close/minimize/move/opacity/resize,
window drag physics, and workspace transitions.

## Simple view

By default the page shows three cards:

- **Motion feel** — master **Animations** toggle (`animation.enabled`) and a
  **Motion feel** preset for top-level defaults:
  - **Balanced** clears `animation.curve` and `animation.duration_ms` to use
    Umbriel's defaults.
  - **Gentle** sets `easeout` with 320 ms.
  - **Snappy** sets `snappy` with 150 ms.
  - **Playful** sets the `bouncy` spring and clears `animation.duration_ms`.
  - **Custom** appears when the current values match no preset; edit raw values
    under Advanced.
- **Everyday motion** — New windows, Closing windows, and Workspaces have
  On/Off, Style, and Speed controls; Window move, Window resize, and Overview
  have On/Off and Speed.
- **More motion** — Minimize, Focus fade, Border, and Layers have On/Off and
  Speed; Dialogs and Dim unfocused have On/Off and Dim; Scratchpad has On/Off,
  Dim, and Blur; Drag physics has its physics toggle.

Each event **Speed** choice writes only that event's `.curve` and
`.duration_ms` keys:

- **Inherit** clears both managed keys so the event follows Motion feel or its
  built-in default.
- **Slow** uses `easeout` with 350 ms.
- **Normal** uses `easeout` with 250 ms.
- **Fast** uses `snappy` with 150 ms.
- **Custom** appears when existing curve/duration values match no speed preset.

## Advanced view

**Show all advanced animation settings** at the bottom (or the filter row's
**Advanced** toggle) opens the full schema cards with every field, including
raw curves, scales, custom effects, and drag tuning. **Simple controls** returns
to the simple view. Search and the **Overridden** filter always use the full
schema view.

- Every event card has a short introduction, and every option row explains its
  range, units, and effect.
- `Curve` is chosen from a dropdown of built-in easing presets and springs,
  named `animation.springs.<name>` and `animation.beziers.<name>` presets when
  defined, plus structured **Spring** and **Cubic Bézier** editors. Spring
  exposes Damping (0.01–5) and Stiffness (1–10000) and writes
  `spring:<damping>,<stiffness>`; Cubic Bézier exposes x1, y1, x2, y2 and writes
  four comma-separated values. **Custom…** remains a raw text fallback for
  other curve values. Springs set their own duration and ignore `Duration`.
- Extra controls are event-specific: `Style` picks the built-in window or
  workspace transition; `Scale` sets the Popin/Minimize size; `Effect` selects a
  custom animation preset and replaces `Style`/`Scale`; `Dim` and `Blur` control
  the shades and backdrop blur behind dialogs, unfocused windows, and
  scratchpads.

Every section is a collapsible card with a pinned jump pill. Edits are staged
in `umbriel-settings.toml`; **Reset Page** stages removal of all managed
`animation.*` keys.

[All pages](README.md)
