# History index

One line per record in `records/`, oldest first. Format and rules: [README.md](README.md).
Read this first, then open only the records you need.

<!-- history-index:start -->
- 2026-12-15 | decision | [Accent colour by central hue rotation in FxTheme](records/2026-12-15-accent-hue-rotation.md) - Accent colours in the palette and in SVG icon text are hue-rotated in FxTheme, so every control and icon follows one setting without per-call changes. [tags: ui, theme]
- 2026-12-15 | decision | [Fork main tracks upstream plus workspace docs only](records/2026-12-15-fork-main-tracks-upstream-plus-workspace-docs-on.md) - Keep history unrewritten so PRs to fxsound2/fxsound-app stay possible; fork-only files are limited to workspace docs and tooling. [tags: fork, git]
- 2026-12-15 | decision | [JUCE comes from the shared download cache](records/2026-12-15-juce-in-shared-cache.md) - JUCE 9.0.5 release zip lives in AGENTIC_SHARED_DATA; a fork-only Directory.Build.props adds it to the include path instead of C:\JUCE. [tags: build, juce]
- 2026-12-15 | decision | [Local clone is a blob-less partial clone](records/2026-12-15-local-clone-is-a-blob-less-partial-clone.md) - Committed installers and PDBs made .git 4.2 GB; a --filter=blob:none clone keeps full history at 271 MB without rewriting it. [tags: git, storage]
- 2026-12-15 | decision | [Upstream CLAUDE.md exceeds the instruction budget](records/2026-12-15-upstream-claude-md-over-budget.md) - Upstream's CLAUDE.md (~1240 est. tokens) stays unchanged except an @AGENTS.md import; only AGENTS.md is held to the 500-token budget. [tags: instructions, fork]
- 2026-12-16 | decision | [Device nicknames stored as an optional field of device_configs](records/2026-12-16-device-nicknames.md) - A device nickname is an optional alias field in each device_configs entry, read through one controller method, and shown instead of the real name everywhere except its own settings row, which shows both. [tags: ui, settings, devices]
<!-- history-index:end -->
