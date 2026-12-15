---
id: 2026-12-15-juce-in-shared-cache
title: JUCE comes from the shared download cache
date: 2026-12-15
kind: decision
summary: JUCE 9.0.5 release zip lives in AGENTIC_SHARED_DATA; a fork-only Directory.Build.props adds it to the include path instead of C:\JUCE.
tags: [build, juce]
decided-by: agent
related: [2026-12-15-fork-main-tracks-upstream-plus-workspace-docs-on]
---

# JUCE comes from the shared download cache

## Context
`FxSound_App.vcxproj` names JUCE at `C:\JUCE\modules`: 12 include-path entries and 760 `ClCompile`
entries through a relative path that clamps at the drive root. All 760 are `ExcludedFromBuild`;
compilation reaches JUCE only through `#include` in `fxsound/JuceLibraryCode/include_juce_*.cpp`.

## Decision
The owner asked "Does it have to be directly in C? Is there not a better location to put juce?" and,
asked to approve the zip download and include-path file, replied "Use the best judgment method that
you previously researched and build the app." (2026-12-15); the location and method were the agent's choice. The official `juce-9.0.5-windows.zip` is extracted to
`%AGENTIC_SHARED_DATA%\Cache\Downloads\JUCE-9.0.5` (manifest in `data-manifest.toml`), and the
fork-only `fxsound/Project/Directory.Build.props` prepends its `modules` folder to the inherited
include directories; `JUCE_MODULES_DIR` overrides the location.
Correction (2026-12-15): first recorded as the owner's decision; the owner's words did not make this choice, so it is the agent's.

## Alternatives considered
- Directory junction `C:\JUCE`: rejected, a machine-wide change outside the workspace.
- Visual Studio: offers no JUCE component.
- vcpkg `juce` port: rejected, version 8.0.7 and a CMake library layout, not the raw modules folder.
- Shallow `git clone` of tag 9.0.5: viable (~140 MB), but lacks the prebuilt Projucer the zip has.
- Editing the vcxproj: rejected, a Projucer-generated upstream file that conflicts on every re-export.

## Evidence
- [verified] Zip SHA-256 matches GitHub's asset digest; `juce_StandardHeader.h` says 9.0.5.
- [verified] 760 JUCE `ClCompile` entries, 760 `ExcludedFromBuild` in `FxSound_App.vcxproj`.

## Consequences
- An existing `C:\JUCE\modules` takes precedence; keep it at 9.0.5 or absent.
- Solution Explorer shows JUCE module files as missing; the build is unaffected.
