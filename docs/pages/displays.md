# Displays page

`umbriel-settings --page displays` lists the outputs reported by `umbriel outputs --json`.

- Enable/disable each output
- Select an advertised mode, or **Auto max** for the highest refresh at the current resolution
- Set scale, transform, position, and VRR policy; VRR and HDR choices come from the live Umbriel schema
- Set the workspace inventory (dynamic, global, or a fixed count) and the minimum dynamic workspace count; named workspace lists stay file-managed
- Advanced: HDR, bit depth, direct scanout, tearing, and focus at startup
- A dynamic arrangement viewport that fills the available window width and follows the combined display aspect ratio. Resizing the window recalculates the canvas and keeps the displays centered.
- The arrangement viewport has draggable monitor rectangles; positions snap when edges align
- Output sections are written as `[output.<connector>]` overrides in `umbriel-outputs.toml`
- Reset an individual output or all display overrides; **Reset Displays** lives in the filter row with confirmation
- Apply and Discard appear in the filter row when changes are pending; **Try** publishes display-only changes as a trial. A trial shows Keep and Go back controls and an automatic detached rollback 30 seconds after it starts unless kept.
- The page polls `umbriel outputs --json` in the background for live output/state changes without discarding edits

Live output-management preview is still later work; dragging updates the managed position values and the normal validated config reload applies them.

[All pages](README.md)
