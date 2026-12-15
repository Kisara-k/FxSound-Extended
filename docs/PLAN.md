---
status: active
updated: 2026-12-15
---

# Plan

The current implementation plan: milestones and the tasks of the current milestone. Requirements are
in [SPEC.md](SPEC.md) and design in [ARCHITECTURE.md](ARCHITECTURE.md). Detailed plans for a milestone
go in [plans/](plans/README.md); finished ones move to `plans/archive/`. Completed work is recorded in
[HANDOFF.md](HANDOFF.md) and `history/`, not kept here.

## Milestones
| Id | Goal | Covers | Status | Detailed plan |
|---|---|---|---|---|
| M1 | Build and run the app from this checkout | R1, R2, R5, AC1, AC2, AC5 | active | none (tasks below) |
| M2 | Settings window: gear button, reorganized pages, accent colour | R6 to R9, AC7 to AC10 | active | none (tasks below) |
| M3 | First upstream contribution | R4, AC4 | planned | none yet |
| M4 | Compact title bar, preset and device tiles, hidden and unlimited presets, device presets toggle | R10 to R14, AC11 to AC15 | active | none (tasks below) |
| M5 | Settings as an attached panel, softer settings styling, drag-to-reorder device list | R15, R16, AC16, AC17 | active | none (tasks below) |

Status: `planned`, `active`, `done`. Each milestone leaves the repository working and demonstrable.

## Current milestone: M1
`needs` lists task ids that must finish first. Tick a task only after its check has passed.
- [x] T1 Fetch JUCE 9.0.5 into the shared download cache - needs: -; done when: `juce_StandardHeader.h` says 9.0.5 and the zip hash matches the manifest; verify: `Get-FileHash`
- [x] T2 Initialize the `Resources` submodule - needs: -; done when: `Resources\Strings` holds the language files; verify: `git submodule status`
- [x] T3 x64 Release build - needs: T1, T2; done when: AC1 passes; verify: Build command in `AGENTS.md`
- [x] T4 Restore tracked build output and record commands - needs: T3; done when: AC5 holds and AGENTS.md lists only verified commands; verify: `git status --short`
- [ ] T5 Run the built app - needs: T3; done when: AC2 passes; verify: manual steps in [DEVELOPMENT.md](DEVELOPMENT.md)

## Milestone M2 (branch `feat/settings-panel`)
- [x] T6 Accent recolouring in `FxTheme` (palette and SVG text) plus controller setting `accent_colour` - needs: -; done when: setting an accent recolours palette and icons; verify: build, screenshot
- [ ] T7 Settings dialog (built and screenshotted; open: AC8 with a modified user preset and with power off) pages Presets, Audio, Appearance, General, About; async content rebuild on theme, accent or language change - needs: T6; done when: AC8, AC9; verify: build, run, screenshots
- [x] T8 Title bar: gear replaces menu and donate; Alt+Enter and help tip point to settings; tray opens the same dialog - needs: T7; done when: AC7; verify: screenshot
- [ ] T9 Verify AC7 to AC10, docs, merge to `main` - needs: T6, T7, T8; verify: Verify command, manual checks

## Milestone M4 (branch `feat/preset-tiles`)
- [ ] T10 Compact title bar: height, logo size and dimming, icon sizes, no separator - needs: -; done when: AC11; verify: screenshots (dark verified; light open)
- [x] T11 Model and controller: hidden flag and setting, undo any preset, delete several, no limit, filtered tray and shortcuts - needs: -; done when: builds; verify: build
- [ ] T12 `FxTileGrid` and Pro view tiles, up to four rows; Lite combo filtered - needs: T11; done when: AC12; verify: run, screenshots (selection, growth and shrink, star, "+" prompt, device switch verified; right-click menu, typing a name and undo of a non-selected preset open)
- [ ] T13 Settings Presets page: multi-select list with Hide, Show, Delete - needs: T11; done when: AC13, AC14; verify: run, screenshots, restart (hide, show, restart verified; mouse multi-select, Delete and tray menu open)

## Milestone M5 (on `main`)
Settled: settings stays its own `FxWindow`, opened as a window owned by the main window (JUCE 9
`DesktopWindowOptions::withAssociatedComponent`), so Windows keeps it above, minimizes it and moves it
with the main window; the main window owns the dialog and docks it on move and resize. Embedding the
pages in the main window was rejected: it would resize the main window and make detaching costly.
- [x] T14 `FxWindow`: drag target, dimmed named title - needs: -; done when: builds; verify: build
- [ ] T15 Non-modal docked settings owned by `FxMainWindow`, gear toggle, detach option - needs: T14; done when: AC16; verify: run, screenshots (docked with a gap at the same height, gear toggle and colour, detach and re-attach, main window clickable with the panel open verified; moving and resizing the main window open)
- [x] T16 Softer settings styling: sidebar, list, buttons, switches, scrolling pages - needs: T15; done when: screenshots reviewed; verify: run, screenshots
- [ ] T17 Drag-to-reorder `FxOutputPreference` - needs: -; done when: AC17; verify: run, drag, read settings (rows render; a real mouse drag is open: background tools cannot drag)

## Checkpoints
- C1 after T4: the app builds from a clean checkout and the working tree is clean. Commit and refresh
  [HANDOFF.md](HANDOFF.md) here.

## Parallel work and ownership
Sequential: M2 tasks share `FxSettingsDialog` and `FxTheme`.

## Open questions
- None.
