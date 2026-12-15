---
updated: 2026-12-15
branch: main
history: [2026-12-15-fork-main-tracks-upstream-plus-workspace-docs-on, 2026-12-15-local-clone-is-a-blob-less-partial-clone, 2026-12-15-upstream-claude-md-over-budget, 2026-12-15-juce-in-shared-cache]
plan: docs/PLAN.md
---

# Handoff

Current development state, written so a different person or coding agent can continue without the
previous conversation. Overwrite it at each handoff (git keeps earlier versions). Durable decisions
go to `docs/history/`, not here.

## Goal
Milestone M1 in [PLAN.md](PLAN.md): build and run the app from this checkout. Only T5 (run) is open.

## Constraints
- Requirements and criteria are in [SPEC.md](SPEC.md); design in [ARCHITECTURE.md](ARCHITECTURE.md).
- Never rewrite history; PR branches start from `upstream/main` (history record on the fork decision).

## State
- [verified] x64 Release builds with toolset v143 (Visual Studio 2022 17.14) against JUCE 9.0.5 from
  the shared cache: `scripts\build.ps1`, 0 errors, 4 upstream warnings (C4996 x2, C4244, D9025).
- [verified] Verify passes: build plus DSP tutorial spot values; fxmcp Go tests skipped (Go absent).
- [verified] Working tree clean after a build (tracked `bin\x64\FxSound.pdb` restored).
- [verified] The build runs from `bin\x64` (process path and hash match the build, v1.2.19.0); `--status` reports power on, 3 output devices and existing settings.
- [unverified] AC2 audible check: toggling power and hearing the change (manual).
- [verified] AC3: `git diff --name-only upstream/main main` lists only fork-only paths.

## Done since last handoff
- JUCE 9.0.5 release zip extracted to the shared cache; `Resources` submodule initialized.
- Fork-only `fxsound/Project/Directory.Build.props` adds JUCE to the include path.
- `build.ps1` toolset detection fixed; ignored `FxSound.lnk` shortcut to `bin\x64\FxSound.exe`.

## In progress
- Nothing.

## Working tree
- Branch `main`, tracking `origin/main`; `upstream` remote is fxsound2/fxsound-app.

## Next steps
1. T5: confirm the audible power toggle (AC2), then tick T5 and close M1.
2. M2: pick a first fork feature or upstream fix.

## Blockers and open questions
- None.

## Relevant files and records
- Plan: [PLAN.md](PLAN.md). Specification: [SPEC.md](SPEC.md). Architecture: [ARCHITECTURE.md](ARCHITECTURE.md). History: [history/INDEX.md](history/INDEX.md).

## Run and verify
Commands are listed under Commands in [../AGENTS.md](../AGENTS.md); they are not repeated here.
Last verification run: 2026-12-15, `scripts\verify.ps1` passed (Go tests skipped).

## Gotchas
- A second `FxSound.exe` forwards its options to the running instance instead of starting.
- `CLAUDE.md` is upstream's and partly stale on toolset and JUCE version; `docs/DEVELOPMENT.md` is current.
- `instruction_budget.py check` fails by design: upstream `CLAUDE.md` is over budget (history record D3).
