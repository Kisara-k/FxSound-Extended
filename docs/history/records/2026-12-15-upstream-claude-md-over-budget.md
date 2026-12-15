---
id: 2026-12-15-upstream-claude-md-over-budget
title: Upstream CLAUDE.md exceeds the instruction budget
date: 2026-12-15
kind: decision
summary: Upstream's CLAUDE.md (~1240 est. tokens) stays unchanged except an @AGENTS.md import; only AGENTS.md is held to the 500-token budget.
tags: [instructions, fork]
decided-by: agent
related: [2026-12-15-fork-main-tracks-upstream-plus-workspace-docs-on]
---

# Upstream CLAUDE.md exceeds the instruction budget

## Context
The workspace convention caps always-loaded instructions at 500 estimated tokens. Upstream's root
`CLAUDE.md` alone is about 1240 and is also read by upstream's Claude GitHub workflows
(`.github/workflows/claude*.yml`) for PR review and issue triage.

## Decision
Leave `CLAUDE.md` as upstream wrote it, apart from a first line `@AGENTS.md` (required so Claude Code
loads `AGENTS.md` under the default setting). Keep `AGENTS.md` itself under 500 (460 at adoption).
`instruction_budget.py check` therefore reports the repository over budget; that error is expected.

## Alternatives considered
- Move upstream's review and triage sections out of `CLAUDE.md`: rejected, changes what upstream's
  workflows read and makes every upstream edit to the file conflict.
- Raise the budget with `--budget`: rejected, the convention reserves it for experiments.

## Evidence
- [verified] `instruction_budget.py check .`: AGENTS.md 460, CLAUDE.md 1240, total 1700.

## Consequences
- Re-evaluate if upstream shrinks or splits `CLAUDE.md`.
