# Animations Simple View Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make Animations default to a human-friendly Motion feel / Everyday / More layout while keeping the full schema view one click away.

**Architecture:** Add a small pure header for preset detection/mapping, then render simple rows in `buildAnimationsPage` when not searching/overridden/advanced; the existing card loop remains as the advanced/search view.

**Tech Stack:** C++23, Meson, noctalia-ui builders, existing `m_store` / schema resolution.

**Spec:** `docs/superpowers/specs/2026-12-22-animations-simple-view-design.md`

## Global Constraints

- Keep existing Apply/Discard/Reset Page semantics.
- Search, Overridden, and Advanced toggle continue to show the existing schema cards.
- Missing schema options are skipped safely.
- Do not change Umbriel config schema or managed store contract.

## Review Focus

- Preset detection must not misclassify inherited defaults as custom.
- Speed Inherit must clear only event curve/duration overrides, not enabled/style/dim/blur.
- Switching Motion feel on a disabled master switch must not silently enable animations.
- Existing custom curve/spring values must never be overwritten just by opening the page.
- Reset Page must still clear all managed animation keys including simple-view stages.

---

### Task 1: Preset and speed mapping helpers

**Files:**
- Create: `src/core/schema/animation_presets.h`
- Modify: `tests/schema_test.cpp`
- Test: `umbriel-settings:schema`

**Interfaces:**
- Produces:
  - `animation_presets::CurveOverride { std::optional<std::string> curve; std::optional<int> durationMs; }`
  - `animation_presets::MotionFeel { Balanced, Gentle, Snappy, Playful, Custom }`
  - `animation_presets::Speed { Inherit, Slow, Normal, Fast, Custom }`
  - `motionFeelFor(std::optional<std::string_view> curve, std::optional<int> durationMs, bool durationManaged)`
  - `motionFeelValues(MotionFeel)`
  - `speedFor(std::optional<std::string_view> curve, std::optional<int> durationMs, bool durationManaged)`
  - `speedValues(Speed)`

- [x] Add `testAnimationPresets()` in `tests/schema_test.cpp` asserting:
  - absent curve + unmanaged duration → Balanced/Inherit
  - absent curve + managed duration → Custom
  - Gentle `("easeout", 320)`, Snappy `("snappy", 150)`, Playful `("bouncy", nullopt)` detect and round-trip
  - Slow `("easeout", 350)`, Normal `("easeout", 250)`, Fast `("snappy", 150)` detect and round-trip
  - unmatched pair → Custom
- [x] Create `src/core/schema/animation_presets.h` with the pure inline helpers.
- [x] Run `nix develop --command bash -c 'meson compile -C build && meson test -C build --print-errorlogs'`.
- [x] Commit `test(core): cover animation preset mappings`.

### Task 2: Simple Animations view

**Files:**
- Modify: `src/app/pages/animations.cpp`
- Test: manual screenshot + build/tests

**Interfaces:**
- Consumes helpers from Task 1, existing `resolve`, `stageValue`, `clearNotice`, `m_store`, `schema_form::buildControl`.

- [ ] In `buildAnimationsPage`, after the existing error notice, branch to simple view when `!searching && !m_showOverriddenOnly && !m_showAdvanced`.
- [ ] Render **Motion feel** card:
  - master `animation.enabled` toggle
  - Motion feel dropdown with Balanced/Gentle/Snappy/Playful (+ Custom when unmatched)
  - selecting a preset writes/removes only `animation.curve` and `animation.duration_ms` via mapped `CurveOverride`
- [ ] Render **Everyday motion** card with rows: New windows, Closing windows, Workspaces (enabled + style + speed), Window move, Window resize, Overview (enabled + speed).
- [ ] Render **More motion** card with rows: Minimize, Focus fade, Border, Layers (enabled + speed), Dialogs, Dim unfocused (enabled + dim), Scratchpad (enabled + dim + blur), Drag physics (physics toggle).
- [ ] Speed dropdown maps Inherit/Slow/Normal/Fast/Custom using Task 1 helpers; writes/removes only event `.curve` and `.duration_ms`.
- [ ] Add footer button **Show all advanced animation settings** setting `m_showAdvanced = true`; in full view show **Simple controls** button when `m_showAdvanced && !searching && !m_showOverriddenOnly`.
- [ ] Hide empty pill row in simple branch and return page.
- [ ] Build, run tests, screenshot Animations default view.
- [ ] Commit `feat(animations): add simple motion controls`.

### Task 3: Documentation and release

**Files:**
- Modify: `docs/pages/animations.md`
- Update flake input and rebuild desktop.

- [x] Update `docs/pages/animations.md` with simple view cards, presets, speed mapping, advanced button, search behavior.
- [x] Run tests, `git diff --check`, push `origin main`.
- [x] In `~/nixos-btw`: `nix flake update umbriel-settings`, `nix flake check --no-build`, `nix fmt`.
- [x] Rebuild desktop via `pkexec` and report generation.
