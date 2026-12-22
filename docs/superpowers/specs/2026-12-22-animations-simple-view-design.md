# Animations Simple View Design

## Intent

Make the Animations page approachable without removing Umbriel's advanced controls. The page currently exposes 14 event tables and raw schema fields; a person should be able to pick a motion feel or change a common transition's style/speed without knowing curve syntax or spring tuning.

## UX

The default Animations view has three cards:

1. **Motion feel**
   - **Animations** master toggle (`animation.enabled`).
   - **Motion feel** dropdown for top-level defaults:
     - Balanced — clears `animation.curve` and `animation.duration_ms` (Umbriel defaults).
     - Gentle — `easeout`, 320 ms.
     - Snappy — `snappy`, 150 ms.
     - Playful — `bouncy` spring; clears `animation.duration_ms`.
     - Custom — shown only when current values match no preset.
2. **Everyday motion**
   - New windows (On/Off, Style, Speed)
   - Closing windows (On/Off, Style, Speed)
   - Workspaces (On/Off, Style, Speed)
   - Window move (On/Off, Speed)
   - Window resize (On/Off, Speed)
   - Overview (On/Off, Speed)
3. **More motion**
   - Minimize (On/Off, Speed)
   - Focus fade (On/Off, Speed)
   - Border (On/Off, Speed)
   - Layers (On/Off, Speed)
   - Dialogs (On/Off, Dim)
   - Dim unfocused (On/Off, Dim)
   - Scratchpad (On/Off, Dim, Blur)
   - Drag physics (physics toggle)

A **Show all advanced animation settings** button switches `m_showAdvanced` on and reveals the existing schema cards, search, Overridden filter, and full field list. An **Advanced** filter toggle continues to work both ways; when full view is active a **Simple controls** button switches back.

## Speed semantics

Per-event Speed writes the event's `curve` and `duration_ms` keys:

- Inherit — clears both managed keys; follows Motion feel / built-in default.
- Slow — `easeout`, 350 ms.
- Normal — `easeout`, 250 ms.
- Fast — `snappy`, 150 ms.
- Custom — shown only when existing values match no speed preset.

Existing custom curve values are preserved; simple view shows Custom rather than overwriting them.

## Behavior rules

- Simple view is shown only when not searching, `m_showOverriddenOnly` is off, and `m_showAdvanced` is off. Otherwise the existing schema-driven view/search results render unchanged.
- Staged values use the existing managed store and Apply/Discard/Reset Page flow.
- Missing schema options are skipped rather than crashing.
- Reset Page continues to remove all managed `animation.*` keys.
- Styling and layout follow existing `addSection` cards and compact rows.

## Files

- New `src/core/schema/animation_presets.h`: pure preset/speed detection and value mappings.
- Update `src/app/pages/animations.cpp`: default simple view, controls, advanced switching.
- Update `tests/schema_test.cpp`: preset/speed mapping tests.
- Update `docs/pages/animations.md`: document simple view and mapping.

## Non-goals

- No live animation preview canvas.
- No changes to Umbriel's config schema or managed file contract.
- No redesign of the full advanced view beyond the simple-view return button.
