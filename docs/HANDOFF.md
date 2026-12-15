---
updated: 2026-12-15
branch: main
history: [2026-12-15-fork-main-tracks-upstream-plus-workspace-docs-on, 2026-12-15-local-clone-is-a-blob-less-partial-clone, 2026-12-15-upstream-claude-md-over-budget, 2026-12-15-juce-in-shared-cache, 2026-12-15-accent-hue-rotation]
plan: docs/PLAN.md
---

# Handoff

Current development state, written so a different person or coding agent can continue without the
previous conversation. Overwrite it at each handoff (git keeps earlier versions). Durable decisions
go to `docs/history/`, not here.

## Goal
Milestone M2 in [PLAN.md](PLAN.md): gear button, reorganized settings window, accent colour. Built,
merged to `main`; only manual check AC8 is open. M1 still has T5 (audible power toggle, AC2).

## Constraints
- Requirements and criteria are in [SPEC.md](SPEC.md); design in [ARCHITECTURE.md](ARCHITECTURE.md).
- Never rewrite history; PR branches start from `upstream/main` (history record on the fork decision).
- Windows 7 build and checks are out of scope unless the owner asks.

## State
- [verified] x64 Release builds (`scripts\build.ps1`, 0 errors, only the 4 upstream warnings) and
  `scripts\verify.ps1` passes (Go tests skipped, Go absent).
- [verified] AC7: title bar shows logo only on the left; gear, power, resize, minimize, close on the
  right; the gear opens settings (screenshot). Alt+Enter not exercised.
- [verified] Settings pages Presets, Audio, Appearance, General, About render; Presets enables only
  Undo for a modified built-in preset; disabled Save and Rename are dimmed.
- [verified] AC9: About shows Check for updates and Donate (buttons not clicked: they launch
  `updater.exe` and the browser).
- [verified] AC10: Blue accent recolours main window and dialog in Dark and Light, and persists
  across a restart; reset to Theme default afterwards.
- [verified] Custom swatch opens the colour picker inside the dialog. [unverified] Picking a colour
  in it (needs foreground input).
- [unverified] AC8 with a modified user preset and with power off (manual).
- [unverified] AC2 audible check (manual).

## Done since last handoff
- `FxTheme` accent: hue rotation of the accent palette entries and SVG colours (history D5);
  stored in setting `accent_colour` (RRGGBB, empty for default).
- `FxSettingsDialog` rewritten: single instance via `FxSettingsDialog::show()`, pages Presets,
  Audio, Appearance, General, About; rebuilds itself on theme or language change.
- `FxMainWindow`: hamburger menu, donate button and `showMenu` removed; gear `settings_button_`;
  tray Settings item uses the same dialog.

## In progress
- Nothing.

## Working tree
- Branch `main`, tracking `origin/main`; `upstream` remote is fxsound2/fxsound-app.

## Next steps
1. AC8: on a user preset, change a slider and check Save changes, Save new, Undo, Delete; turn power
   off and check they disable. Then tick T7, T9 and close M2.
2. T5: confirm the audible power toggle (AC2), close M1.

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
