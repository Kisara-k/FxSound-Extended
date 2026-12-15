---
status: draft
updated: 2026-12-15
---

# Specification: fxsound

Required product behavior: what must be true and why, not how. Design is in
[ARCHITECTURE.md](ARCHITECTURE.md), work in [PLAN.md](PLAN.md). Requirements and acceptance criteria
exist only here (no separate PRD or requirements document); other documents refer to their ids.
Product behavior of FxSound itself is upstream's; this specification covers what this fork must do.

## Objective
The owner runs a personal fork (`Kisara-k/FxSound-Extended`) of the FxSound Windows audio enhancer
(`fxsound2/fxsound-app`) to build it from source, experiment with extensions, and contribute fixes
back upstream. Success: the app builds and runs from this checkout on the owner's machine, the fork
keeps merging upstream cleanly, and contributions can be offered upstream without fork-only files.

## Users and scenarios

### S1 (P1): Build and run from source
The owner builds the x64 Release app from a clean checkout and runs it against the already installed
FxSound Audio Enhancer driver. Independent check: AC1 and AC2.

### S2 (P1): Stay current with upstream
The owner merges `upstream/main` into the fork's `main`. Independent check: AC3.

### S3 (P2): Contribute upstream
The owner prepares a change on a branch based on `upstream/main` and opens a pull request to
`fxsound2/fxsound-app`. Independent check: AC4.

### S4 (P3): Extend
The owner adds fork features (for example to the CLI, `fxmcp` or the DSP tutorial) without breaking
S1 to S3. Independent check: the checks of the area changed, plus AC1 and AC3.

## Functional requirements
| Id | Priority | Requirement | Scenario |
|---|---|---|---|
| R1 | P1 | The x64 Release build of `fxsound/Project/FxSound.sln` must succeed from a clean checkout once the documented prerequisites are present. | S1 |
| R2 | P1 | The built `FxSound.exe` must start, find the installed driver and process system audio. | S1 |
| R3 | P1 | The fork's `main` must differ from `upstream/main` only by fork-only files or intended fork features. | S2 |
| R4 | P2 | A branch meant for an upstream pull request must contain no fork-only files. | S3 |
| R5 | P1 | Fork work must not commit build output (new `release/` installers, `bin/` executables or PDBs). | S1, S2 |

## Non-functional requirements
| Id | Requirement | Measure |
|---|---|---|
| N1 | Real-time safety of the audio path in `dsp/` and `audiopassthru/`. | No allocation, lock or blocking call added to the audio callback path; reviewed on every change there. |
| N2 | DSP tutorial stays numerically faithful to the engine. | `node tests/spot-values.js` passes; golden diff passes when the engine or its JS port changes. |

## Constraints
- Windows 10/11 x64 with the FxSound driver installed (service `FXVAD`); the driver is not built here.
- License AGPL v3.0 (FxSound and JUCE).
- JUCE 9.0.5; the committed projects expect `C:\JUCE\modules`, which the fork redirects (ARCHITECTURE D4).
- The commit history is not rewritten (see the fork decision in [history/](history/INDEX.md)).

## Out of scope
- Building the virtual audio driver and the installer (`Installer/`, Advanced Installer).
- The Windows 7 build (`fxsound/ProjectWin7`, JUCE 6.1.6) and the ARM64 and x86 builds, until needed.
- Publishing releases.

## Acceptance criteria
- [x] AC1 (R1): Given the prerequisites in [DEVELOPMENT.md](DEVELOPMENT.md), when the Build command in
  `AGENTS.md` runs, then it exits 0 and `fxsound\Project\x64\Release\App\FxSound.exe` exists.
  Check: the Build command.
- [ ] AC2 (R2): Given AC1 and the installed FxSound closed, when the built exe is launched from
  `bin\x64` with `--status`, then `%APPDATA%\FxSound\status.json` is rewritten, and toggling power in
  the window audibly changes playback. Check: manual steps in [DEVELOPMENT.md](DEVELOPMENT.md).
- [x] AC3 (R3): `git diff --name-only upstream/main main` lists only fork-only paths or intended
  features. Check: that command after `git fetch upstream`.
- [ ] AC4 (R4): For a PR branch, `git diff --name-only upstream/main <branch>` contains none of the
  fork-only paths listed in [ARCHITECTURE.md](ARCHITECTURE.md). Check: that command.
- [x] AC5 (R5): After a build, `git status --short` shows no change to tracked files under `bin/` or
  `release/` once restored per [DEVELOPMENT.md](DEVELOPMENT.md), and no commit adds such files.
  Check: `git status --short`, review of `git diff --stat upstream/main main`.
- [x] AC6 (N2): `node tests/spot-values.js` in `web/dsp-tutorial` reports all spot checks passed.
  Check: the Test command.

## Open questions
- None.

## Changing this specification
Requirement changes need the user's agreement. Record the reason as a history record and, if an earlier
requirement is replaced, say which one. Refine a covered requirement in place; never renumber or reuse ids.
