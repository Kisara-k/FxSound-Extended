# Architecture

How the system is built. States the current outcome only: reasoning and rejected alternatives belong
in [history/](history/README.md), required behavior in [SPEC.md](SPEC.md), upcoming work in
[PLAN.md](PLAN.md). Component risk guidance for reviews is in the root `CLAUDE.md` (upstream's).

Status: implemented (upstream code); fork additions none yet

## Context and scope
Inside: the FxSound app and its libraries, the diagnostic tool, the MCP server and the DSP tutorial,
as in upstream `fxsound2/fxsound-app`. Outside: the FxSound Audio Enhancer virtual audio driver
(installed by the FxSound installer, service `FXVAD`), Windows audio endpoints, the JUCE framework
(9.0.5, found through the include path; see D4) and the `Resources` submodule (`fxsound2/Resources`, language strings).

## Overview
A C++20 Windows app built with Visual Studio from a Projucer-generated solution. The JUCE GUI links
two static libraries: `audiopassthru` routes system audio through the virtual driver, and `DfxDsp`
processes it. `JuceLibraryCode/` is committed, so Projucer is only needed to change project settings.

## Components
| Component | Responsibility (what it owns, and what it does not) | Location |
|---|---|---|
| FxSound_App | JUCE GUI, settings, presets, CLI options, single-instance forwarding. Not audio I/O. | `fxsound/Source/`, `fxsound/Project/` |
| audiopassthru | Device enumeration and the driver interface. Static lib. | `audiopassthru/` |
| DfxDsp | Real-time DSP effects and EQ. Static lib. | `dsp/` |
| fxdiag | Console diagnostics for devices and sessions; own solution. | `fxdiag/` |
| fxmcp | Go MCP server over stdio that drives `FxSound.exe` and `fxdiag.exe`. | `fxmcp/` |
| DSP tutorial | Static web page with a JS port of the DSP; published to GitHub Pages. | `web/dsp-tutorial/` |
| Installer | Installer helper DLL, driver and prebuilt app binaries. Not built here. | `Installer/` |
| Prebuilt output | Committed presets (`Factsoft/*.fac`), `fxdiag.exe`, PDBs, installers. | `bin/`, `release/` |
| Workspace docs (fork-only) | `AGENTS.md`, `docs/` workspace documents, `.claude/`, `.template-sync.json`, `data-manifest.toml`, `scripts/`, `fxsound/Project/Directory.Build.props`. | root, `docs/`, `scripts/` |

## Dependencies
- `FxSound_App -> audiopassthru, DfxDsp, JUCE`; `audiopassthru -> FXVAD driver` (only place the driver is touched).
- `fxmcp -> FxSound.exe CLI, fxdiag.exe` as processes; no link-time dependency.
- `DSP tutorial` depends on nothing at runtime; its golden test builds a harness against `dsp/`.

## Interfaces
| Interface | Provider | Consumers | Contract (where defined) | Stability |
|---|---|---|---|---|
| Command-line options | FxSound_App | users, fxmcp | `docs/COMMAND_LINE_OPTIONS.md` (copy embedded in fxmcp) | stable |
| Preset files `.fac` | FxSound_App | users, DfxDsp settings | `fxsound/Source/GUI/FxController.cpp` | stable |
| Status file | FxSound_App | fxmcp, scripts | `%APPDATA%\FxSound\status.json` | stable |
| MCP tools | fxmcp | Claude Desktop | `docs/MCP_SERVER.md` | draft |

## Data and state
Settings in `HKCU\Software\DFX`; autostart in `HKCU\...\Run`; user presets as `.fac` files in the
user's FxSound folder; built-in presets in `Factsoft\` next to the exe's working directory.

## Device nicknames (fork)
`DeviceConfig::alias` (optional, in the `device_configs` JSON; devices stay keyed by `device_name`) is the
nickname. `FxController::getOutputDisplayName` and `setOutputAlias` are the only readers and writer of
it outside the settings list; setting one saves the configs and calls `refreshOutputList`, so the
main window tiles, tray menu and the settings list all rebuild from the same model event.

## Settings window (fork)
The gear button (and Alt+Enter) toggles one `FxSettingsDialog`, owned by `FxMainWindow` and created
on first use; the tray menu calls `FxSettingsDialog::show`, which shows the main window and opens it.
Pages: Presets (preset actions formerly in the menu, factory reset), Audio (output preference; the page
fills the panel height and the device list takes what the toggle leaves),
Appearance (theme, accent colour, always on top, attach settings), General, About (version, support,
updates, donate). It is not modal. It goes on the desktop as a window owned by the main window
(JUCE 9 `DesktopWindowOptions::withAssociatedComponent`; plain `addToDesktop(0)` on older JUCE), so
Windows keeps it above the main window, minimizes it with it and moves it when the main window moves;
closing removes it from the desktop, so each opening binds to the main window's current peer.
Attached (setting `settings_attached`, default on) `dock()` puts it on the main window's right, or
its left when the display has no room, 10 px apart and at the main window's height, so it reads as
its own rounded panel while moving with the main window. Detached, it is the same panel (same height,
no shadow) that simply stays where it is put; `FxMainWindow::moved` and `resized` call
`dock()`, and its title bar drags the main window (`FxWindow::getDragTarget`). Pages sit in a
`Viewport` and scroll when the panel is shorter than the page. The dialog rebuilds its content
asynchronously on a theme or language change, so every control picks up the new colours.
Controls are soft, without outlines: `FxTheme` draws filled rounded buttons (a tinted selected
segment), text fields with a focus ring only, and toggles marked `FxTheme::SWITCH_PROPERTY` as
switches. `FxOutputPreference` lays its rows out itself (no `ListBox`): a drag past a 5 px threshold
lifts a row, the others glide to their new slots (timer easing), the order is saved on release, Esc
cancels, and the viewport auto-scrolls near its edges. Device config change notices can arrive on an
audio thread, so the list only triggers an `AsyncUpdater` from them.

## Preset and device tiles (fork)
`FxTileGrid` (own file) is a scrollable, wrapping grid of selectable text tiles (a star marks unsaved
changes; action tiles such as "+" fire on every click; right-click calls `onContextMenu`), laid out by text width or in fixed columns; `FxProView` uses one for presets and
one (two columns) for output devices in place of the two combo boxes (the Lite view keeps its combo
boxes). Both grids share one height, the rows the fuller one needs, from one to four, then they
scroll; `FxProView::onHeightChanged` makes the main window refit. `FxModel::Preset` carries a `hidden` flag that
`FxController` sets from the setting `hidden_presets` (preset names, newline separated) whenever the
preset list loads, and keeps in step on rename, delete and reset. Every preset enumeration meant
for quick selection (tiles, Lite combo, tray menu, next/previous shortcuts) skips hidden presets
except the selected one. `FxController::undoPreset(index)` undoes any preset: for a non-selected one
it only deletes its auto-save and clears its flag. The user-preset limit is removed. A preset tile's
right-click menu (save, save as new, undo, rename, hide, delete) and the "+" tile live in
`FxProView`; save-as-new and rename first select that preset, then ask for a name in a `CallOutBox`.
Device tiles refresh their own highlight after `setOutput(index, false)`, which does not notify.

Device presets build on upstream's per-device `DeviceConfig::preset` (setting `device_configs`,
also edited on the settings Audio page). The setting `device_presets` (default on) gates every place
that applies it (`FxController::applyDevicePreset`, called after the output changes). While on,
every successful `setPreset` records the selected preset for the current output
(`rememberDevicePreset`), except while a device preset is being applied; a device with no preset, or
a deleted one, takes the current preset. Renames carry over. The settings list hears of changes
through `DeviceConfig::onDeviceConfigsUpdate` and reloads asynchronously, so a settings row is never
rebuilt inside its own callback. The title bar toggle is a `DrawableButton` like its neighbours, with chain link images built in `FxMainWindow::setLookAndFeel` (broken when off), so it has no focus border or paint code of its own.
`FxWindow::setContentOverlap` lets a window's content start inside the empty lower edge of the title
bar; the main window uses 4 px so the panel sits close under the title bar buttons.

## Cross-cutting concerns
Real-time safety in `dsp/` and `audiopassthru/` (SPEC N1). No logging framework; diagnostics through
`fxdiag`. The app runs per user and needs no elevation.

## Quality strategy
No C++ unit tests exist upstream. Checks: the Release build (AC1), the DSP tutorial spot values
(N2, every change), the golden diff against `dsp/` (changes to DSP or its port), `go test ./...` in
`fxmcp` (changes there; needs Go), and a manual run (AC2). Commands are in `AGENTS.md`.

## Runtime and deployment
Built output goes to `fxsound\Project\x64\Release\App\FxSound.exe`; a post-build step copies the exe
and PDB into `bin\x64\`, which is the working directory that holds the presets. The installed copy in
`%ProgramFiles%\FxSound LLC\FxSound` is unaffected.

## Significant design decisions
| Id | Decision | Decided by | Status | History record |
|---|---|---|---|---|
| D1 | Fork `main` = upstream plus fork-only files; history not rewritten; PRs from `upstream/main` branches. | owner | accepted | 2026-12-15-fork-main-tracks-upstream-plus-workspace-docs-on |
| D2 | Local checkout is a blob-less partial clone. | agent | accepted | 2026-12-15-local-clone-is-a-blob-less-partial-clone |
| D3 | Upstream `CLAUDE.md` kept unchanged except an `@AGENTS.md` import; only `AGENTS.md` meets the 500-token budget. | agent | accepted | 2026-12-15-upstream-claude-md-over-budget |
| D5 | Accent colour applied centrally in `FxTheme` by hue rotation of palette entries and SVG icon text; setting `accent_colour`. | agent | accepted | 2026-12-15-accent-hue-rotation |
| D4 | JUCE 9.0.5 from the shared download cache, added to the include path by `fxsound/Project/Directory.Build.props`. | agent | accepted | 2026-12-15-juce-in-shared-cache |
| D6 | Settings is a window owned by the main window and docked beside it with a small gap, not pages embedded in the main window: no main window resize, and detaching is a setting. | agent | accepted | none |

## Risks and open questions
- The committed projects require toolset v145 (Visual Studio 2026) and name JUCE at a fixed
  path; building with another toolset is an override, not upstream's configuration.
- Building rewrites the tracked `bin\<arch>\FxSound.pdb`, which must not be committed (SPEC R5).
- The root `CLAUDE.md` is upstream's and partly stale (it names Visual Studio 2022 and JUCE 6.1.6).
