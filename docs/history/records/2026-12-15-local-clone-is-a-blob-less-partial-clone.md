---
id: 2026-12-15-local-clone-is-a-blob-less-partial-clone
title: Local clone is a blob-less partial clone
date: 2026-12-15
kind: decision
summary: Committed installers and PDBs made .git 4.2 GB; a --filter=blob:none clone keeps full history at 271 MB without rewriting it.
tags: [git, storage]
decided-by: owner
---

# Local clone is a blob-less partial clone

## Context
The full clone's `.git` was 4.17 GiB: about 1.8 GiB of `release/fxsound_setup.exe` versions,
1.5 GiB of ARM64 installers and 0.8 GiB of `FxSound.pdb` versions. Compressed installers barely
delta, so each version costs nearly its full size.

## Decision
The owner asked for "the most appropriate" local layout (2026-12-15); the folder was replaced by
`git clone --filter=blob:none`. Old blobs are fetched on demand. The `upstream` remote uses the same
filter (`remote.upstream.promisor`, `remote.upstream.partialclonefilter`).

## Alternatives considered
- Shallow clone (`--depth 1`): rejected, breaks `log`, `blame` and merges with upstream.
- History rewrite: see the fork decision record.

## Evidence
- [verified] New `.git` 271 MB; working tree identical to the old clone (`diff -rq`, exit 0).

## Consequences
- Checking out or diffing old revisions needs network access the first time.
- Never run `git fetch --refetch` without the filter or `git repack` with options that drop the
  promisor settings.
