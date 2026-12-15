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
| M2 | First fork feature or upstream contribution | R3, R4, AC3, AC4 | planned | none yet |

Status: `planned`, `active`, `done`. Each milestone leaves the repository working and demonstrable.

## Current milestone: M1
`needs` lists task ids that must finish first. Tick a task only after its check has passed.
- [x] T1 Fetch JUCE 9.0.5 into the shared download cache - needs: -; done when: `juce_StandardHeader.h` says 9.0.5 and the zip hash matches the manifest; verify: `Get-FileHash`
- [x] T2 Initialize the `Resources` submodule - needs: -; done when: `Resources\Strings` holds the language files; verify: `git submodule status`
- [x] T3 x64 Release build - needs: T1, T2; done when: AC1 passes; verify: Build command in `AGENTS.md`
- [x] T4 Restore tracked build output and record commands - needs: T3; done when: AC5 holds and AGENTS.md lists only verified commands; verify: `git status --short`
- [ ] T5 Run the built app - needs: T3; done when: AC2 passes; verify: manual steps in [DEVELOPMENT.md](DEVELOPMENT.md)

## Checkpoints
- C1 after T4: the app builds from a clean checkout and the working tree is clean. Commit and refresh
  [HANDOFF.md](HANDOFF.md) here.

## Parallel work and ownership
Sequential.

## Open questions
- None.
