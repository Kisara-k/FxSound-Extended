---
id: 2026-12-15-fork-main-tracks-upstream-plus-workspace-docs-on
title: Fork main tracks upstream plus workspace docs only
date: 2026-12-15
kind: decision
summary: Keep history unrewritten so PRs to fxsound2/fxsound-app stay possible; fork-only files are limited to workspace docs and tooling.
tags: [fork, git]
decided-by: owner
owner-words: "Then it is fine as is. Analyze the repository, creating any documentation or template as needed. Initialize this project with the Extend the template, make the necessary documentation and commit" (2026-12-15)
---

# Fork main tracks upstream plus workspace docs only

## Context
`Kisara-k/FxSound-Extended` is a GitHub fork of `fxsound2/fxsound-app`. Its history carries about
4 GB of committed installers (`release/`) and PDBs (`bin/`). Rewriting history with `git filter-repo`
would shrink new clones, but changes the hash of every commit from `49c2753` (2024-08-22) on: 442 of
556 commits.

## Decision
The owner kept the history as is (2026-12-15: "Then it is fine as is") after learning that a rewrite
breaks pull requests to upstream and upstream merges. Following from that, the fork's `main` stays
upstream's `main` plus fork-only workspace files (`AGENTS.md`, `docs/` workspace documents,
`.claude/`, `.template-sync.json`, `data-manifest.toml`, `scripts/`, `.gitignore` additions, one import line in
`CLAUDE.md`). Pull requests to upstream are made from branches based on `upstream/main`.

## Alternatives considered
- Rewrite history to remove binaries: rejected, breaks shared ancestry with upstream; GitHub keeps
  fork-network objects anyway [reported, not measured].
- Keep workspace docs off `main` (separate branch): rejected, agents working on `main` would lose them.

## Evidence
- [verified] `git rev-parse main` = `upstream/main` = `576eb5d` before the first fork-only commit.
- [verified] `git log --reverse -- 'release/*.exe' 'bin/*.pdb'` first hit is `49c2753`.

## Consequences
- Upstream merges stay conflict-free unless upstream adds files with the same names.
- Fork-only files must never reach a PR branch (SPEC R4).
