# ADR-0001: Vendor Noctalia's UI library with a patch series

## Status
Accepted

## Date
2026-12-16

## Context
Umbriel Settings uses Noctalia Settings' C++ UI toolkit, but needs a few
behavior fixes that upstream does not provide (server-side decoration requests
and keybind-recorder handling for Umbriel) and must build reproducibly without
a local Noctalia checkout.

## Decision
Keep Noctalia's `lib/` under `vendor/noctalia-ui/`, pinned to 5.6.0, and store
local changes as `vendor/patches/0001-umbriel-local-patches.patch`.
`scripts/sync-noctalia-ui.sh` refreshes the copy and applies the patches.

## Alternatives considered
- Depend on a Noctalia flake input: couples releases and makes patching harder.
- Carry a full fork of the UI library: too much maintenance for a small diff.
- Patch at build time only: hides changes from code navigation and review.

## Consequences
- The vendored copy is reproducible and upgradeable by re-running sync.
- Local changes stay visible in one patch file.
- Upstream API changes need a patch refresh on version bumps.
