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

### S5 (P2): Settings in one place
The owner opens one settings window from a gear icon in the title bar and finds every app and
preset action there, including theme, accent colour and donation. Independent check: AC7 to AC10.

### S6 (P2): Presets at a glance
The owner sees every preset they use and every output device in the main window without opening a
dropdown, keeps unsaved changes on several presets and undoes any of them in place, keeps any number
of own presets, and hides the ones they never use. Independent check: AC11 to AC14.

## Functional requirements
| Id | Priority | Requirement | Scenario |
|---|---|---|---|
| R1 | P1 | The x64 Release build of `fxsound/Project/FxSound.sln` must succeed from a clean checkout once the documented prerequisites are present. | S1 |
| R2 | P1 | The built `FxSound.exe` must start, find the installed driver and process system audio. | S1 |
| R3 | P1 | The fork's `main` must differ from `upstream/main` only by fork-only files or intended fork features. | S2 |
| R4 | P2 | A branch meant for an upstream pull request must contain no fork-only files. | S3 |
| R5 | P1 | Fork work must not commit build output (new `release/` installers, `bin/` executables or PDBs). | S1, S2 |
| R6 | P2 | The main window title bar must show a gear button at the top right that opens the settings window directly, and no menu (hamburger) or donate button. | S5 |
| R7 | P2 | Every action of the former menu (save new, overwrite, undo, rename, delete, export, import and download presets; check for updates; theme; always on top; donate) must be available in the settings window, enabled under the same conditions as before. | S5 |
| R8 | P2 | Donate and Check for updates must be in the settings window's About page. | S5 |
| R9 | P2 | The user must be able to choose an accent colour (theme default, a set of presets, or a custom colour) that applies to controls, icons and the visualizer in both themes and persists across restarts. | S5 |
| R10 | P2 | The title bar must be compact: lower than before, smaller and subdued logo (darker in the dark theme, lighter in the light theme), smaller icons, and no line under it. | S6 |
| R11 | P2 | The Pro view must show presets and output devices as always-visible selectable tile grids instead of dropdowns (devices in two columns); the grids take as many rows as needed up to four, then scroll; every preset with unsaved changes shows a star, and its right-click menu offers save, save as new, undo (whether or not that preset is selected), rename, hide and delete; a "+" tile saves the current sound as a new named preset. | S6 |
| R12 | P2 | There must be no limit on the number of the user's own presets. | S6 |
| R13 | P2 | The settings Presets page must list all presets with standard multiple selection (click, Ctrl-click, Shift-click, Ctrl+A, Delete key); selected presets can be hidden and shown again, and selected own presets deleted. Hidden presets are left out of the main window, the tray menu and the next/previous preset shortcuts (the selected preset always stays listed), and stay hidden after a restart and a rename. | S6 |
| R14 | P2 | A title bar toggle (Device presets, on by default, remembered) must make each output device remember the last preset chosen on it and load it when switching to that device; when off, switching devices keeps the current preset. Turning it on must not change the current sound. | S6 |
| R15 | P2 | Settings must open as a separate-looking rounded panel beside the main window with a small gap (on its right, or its left when the screen has no room), matching its height and moving, minimizing and hiding with it; the gear toggles the panel and shows the accent colour while it is open; the main window stays fully usable while settings is open; an option lets the panel float detached instead. | S6 |
| R16 | P2 | The output device preference list must be reordered by dragging rows, with the other rows sliding aside as the dragged row passes them; Shift+Up and Shift+Down still move the selected row, and Esc cancels a drag. | S6 |
| R17 | P2 | The Audio settings page must use the height of the settings panel for the device list (no fixed height; the list scrolls only when its rows need more). | S6 |
| R18 | P2 | A device can be given a nickname from its row (right-click: set, edit or remove; F2 edits). A nicknamed row shows the nickname with the real device name beneath in small text, and the nickname replaces the name on the main window device tiles (the real name stays in the tooltip), the tray menu and tray tooltip, and the output-switch message. Removing it restores the real name. | S6 |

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
- The Windows 7 build (`fxsound/ProjectWin7`, JUCE 6.1.6) and its compatibility checks, and the ARM64 and x86 builds, unless the owner asks. Fork code only has to build and run with the x64 JUCE 9 build.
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

- [x] AC7 (R6): Given the main window in either view, then the title bar's top left shows only the
  logo, the top right shows gear, power, resize and minimize, and clicking the gear (or Alt+Enter)
  opens the settings window. Check: run the app and screenshot.
- [ ] AC8 (R7): Given a modified user preset with power on, when the Presets page is open, then save
  new, overwrite, undo and delete are enabled and work; with power off they are disabled.
  Check: manual steps on the running app.
- [x] AC9 (R8): The About page shows Donate (opens the PayPal donation page) and Check for updates.
  Check: screenshot of the About page.
- [x] AC10 (R9): Choosing a non-default accent in Appearance recolours buttons, sliders, icons and the
  visualizer immediately in both themes, and the choice is still applied after restarting.
  Check: screenshots before and after, then restart.
- [ ] AC11 (R10): The main window title bar is at most 42 px high with a smaller, dimmed logo, smaller
  icons and no separator line, in both themes. Check: screenshots in both themes.
- [ ] AC12 (R11): In the Pro view, clicking a preset or device tile selects it; with two presets
  modified, both show a star and undoing the non-selected one from its menu clears only its changes; "+" asks for a name and adds the preset.
  Check: run the app and screenshot.
- [x] AC13 (R12): Saving a new preset is never refused for reaching a count. Check: code search finds
  no preset-count limit, and Save new is enabled with a modified preset.
- [ ] AC14 (R13): Hiding two presets from the settings list removes them from the main window tiles
  and the tray menu; showing them restores them; the hidden set survives a restart.
  Check: run the app, screenshots, restart.
- [x] AC15 (R14): With device presets on, choosing a preset on one device and switching away and
  back restores it, and a device with no preset keeps the current one; with it off, switching
  devices keeps the current preset. Check: run the app, switch devices, read `device_configs`.
- [ ] AC16 (R15): Clicking the gear opens settings beside the main window, a small gap apart, with the same height and turns the gear to the accent colour; clicking it again hides the panel; with the panel open, preset tiles, sliders and the power button still respond; moving or resizing the main window keeps the panel attached.
  Check: run the app, screenshots.
- [ ] AC17 (R16): Dragging a device row past another moves the other row aside during the drag and saves the new order on release (`device_configs` order changes); Esc during a drag restores the order.
  Check: run the app, drag, read `device_configs`.
- [ ] AC18 (R17): With the settings panel at its normal size and more than five devices in the list, the list extends to near the bottom of the panel above the "Prioritize new output devices" switch and no empty band remains below it.
  Check: run the app, screenshot the Audio page.
- [ ] AC19 (R18): Right-clicking a device row offers "Set nickname..." ("Edit nickname..." and "Remove nickname" when it has one); saving shows the nickname with the real name beneath it, and the same nickname appears on that device's tile in the main window and survives a restart (`alias` in `device_configs`); removing it restores the real name.
  Check: run the app, set, edit, remove, restart, read `device_configs`.

## Open questions
- None.

## Changing this specification
Requirement changes need the user's agreement. Record the reason as a history record and, if an earlier
requirement is replaced, say which one. Refine a covered requirement in place; never renumber or reuse ids.
