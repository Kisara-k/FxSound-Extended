---
updated: 2026-12-16
branch: main
history: [2026-12-15-fork-main-tracks-upstream-plus-workspace-docs-on, 2026-12-15-local-clone-is-a-blob-less-partial-clone, 2026-12-15-upstream-claude-md-over-budget, 2026-12-15-juce-in-shared-cache, 2026-12-15-accent-hue-rotation, 2026-12-16-device-nicknames]
plan: docs/PLAN.md
---

# Handoff

Current development state, written so a different person or coding agent can continue without the
previous conversation. Overwrite it at each handoff (git keeps earlier versions). Durable decisions
go to `docs/history/`, not here.

## Goal
Milestone M4 in [PLAN.md](PLAN.md): compact title bar, preset and device tiles, hidden and unlimited
presets. Built, merged to `main`; open: the manual checks listed under Next steps. M2 still needs AC8
and M1 still needs AC2 (both manual).

## Constraints
- Requirements and criteria are in [SPEC.md](SPEC.md); design in [ARCHITECTURE.md](ARCHITECTURE.md).
- Never rewrite history; PR branches start from `upstream/main` (history record on the fork decision).
- Windows 7 build and checks are out of scope unless the owner asks.

## State
- [verified] Build and `scripts\verify.ps1` pass (Go tests skipped, Go absent; the exe copy step fails
  while FxSound runs, so quit it before building to refresh `bin\x64`).
- [verified] Title bar 42 px, dimmed smaller logo, smaller icons, no separator (dark theme screenshot).
- [verified] Preset tiles and two-column device tiles; clicking a tile selects it; a modified preset
  keeps its undo icon after switching away; grids grow to the rows needed (3 with 12 presets) and
  shrink when presets are hidden; the window refits.
- [verified] Settings Presets list: Hide and Show update the tiles and the row tags; hidden state
  survives a restart. All presets were shown again afterwards.
- [verified] AC13: no preset-count limit left in the source.
- [unverified] Light theme title bar; undo on a non-selected preset; selecting several rows with the
  mouse; Delete of several own presets; tray menu without hidden presets; next/previous shortcuts.

## Done since last handoff
- Device nicknames (R18) and a full-height Audio device list (R17): built and compiled; not yet run (the
  owner's FxSound was running from `bin\x64`, so the exe could not be refreshed). AC18 and AC19 are open.
- `FxTileGrid` (new file, registered in both vcxproj, filters and .jucer files).
- `FxModel::Preset::hidden`, setting `hidden_presets`; `FxController::undoPreset(int)`,
  `deletePresets`, `setPresetsHidden`, `loadPresetAfterReload` (fixes a wrong-preset auto-save after
  the list reloads).

## In progress
- Nothing.

## Working tree
- Branch `main`, tracking `origin/main`; `upstream` remote is fxsound2/fxsound-app.

## Next steps
1. Manual checks above (M4), then tick AC11, AC12, AC14 and close M4.
2. AC8 (M2) and AC2 (M1).

## Blockers and open questions
- None.

## Relevant files and records
- Plan: [PLAN.md](PLAN.md). Specification: [SPEC.md](SPEC.md). Architecture: [ARCHITECTURE.md](ARCHITECTURE.md). History: [history/INDEX.md](history/INDEX.md).

## Run and verify
Commands are listed under Commands in [../AGENTS.md](../AGENTS.md); they are not repeated here.
Last verification run: 2026-12-15 (M2), `scripts\verify.ps1` passed (Go tests skipped).

## Gotchas
- A second `FxSound.exe` forwards its options to the running instance instead of starting.
- `CLAUDE.md` is upstream's and partly stale on toolset and JUCE version; `docs/DEVELOPMENT.md` is current.
- `instruction_budget.py check` fails by design: upstream `CLAUDE.md` is over budget (history record D3).
