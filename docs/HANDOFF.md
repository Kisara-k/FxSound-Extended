---
updated: 2026-12-15
branch: main
history: [2026-12-15-fork-main-tracks-upstream-plus-workspace-docs-on, 2026-12-15-local-clone-is-a-blob-less-partial-clone, 2026-12-15-upstream-claude-md-over-budget]
plan: docs/PLAN.md
---

# Handoff

Current development state, written so a different person or coding agent can continue without the
previous conversation. Overwrite it at each handoff (git keeps earlier versions). Durable decisions
go to `docs/history/`, not here.

## Goal
Milestone M1 in [PLAN.md](PLAN.md): build and run the app from this checkout.

## Constraints
- Requirements and criteria are in [SPEC.md](SPEC.md); design in [ARCHITECTURE.md](ARCHITECTURE.md).
- Never rewrite history; PR branches start from `upstream/main` (history record on the fork decision).

## State
- [verified] Workspace extended template adopted; fork-only files listed in ARCHITECTURE.md.
- [verified] `node tests/spot-values.js` in `web/dsp-tutorial` passes.
- [verified] Before this setup, `main` equalled `upstream/main` (`576eb5d`).
- [unverified] The Build command; JUCE and the `Resources` submodule are not fetched yet.

## Done since last handoff
- Partial clone replaced the 4.2 GB full clone; `upstream` remote added with the same filter.
- Template adopted; SPEC, ARCHITECTURE, PLAN, data manifest and history records written.

## In progress
- M1 T1 to T3: fetching build prerequisites and building.

## Working tree
- Branch `main`, tracking `origin/main`.

## Next steps
1. PLAN M1 T1 and T2, then T3 with the Build command in `AGENTS.md`.
2. T4: `git restore bin`, mark commands verified, commit.

## Blockers and open questions
- Only Visual Studio 2022 (toolset v143) is installed; the projects name v145.

## Relevant files and records
- Plan: [PLAN.md](PLAN.md). Specification: [SPEC.md](SPEC.md). Architecture: [ARCHITECTURE.md](ARCHITECTURE.md). History: [history/INDEX.md](history/INDEX.md).

## Run and verify
Commands are listed under Commands in [../AGENTS.md](../AGENTS.md); they are not repeated here.
Last verification run: 2026-12-15, Test command passed; Build not yet run.

## Gotchas
- The post-build step overwrites tracked `bin\x64\FxSound.pdb`; restore before committing.
- `CLAUDE.md` is upstream's and partly stale on toolset and JUCE version; `docs/DEVELOPMENT.md` is current.
- `instruction_budget.py check` fails by design: upstream `CLAUDE.md` is over budget (history record D3).
