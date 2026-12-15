# fxsound

Fork (`origin`) of FxSound (`upstream`, fxsound2/fxsound-app), a Windows audio enhancer. `CLAUDE.md` is upstream's: its risk guidance holds, its build section is stale.

## Commands
PowerShell, repository root; prerequisites in `docs/DEVELOPMENT.md`.
- Install: `git submodule update --init`; JUCE per `data-manifest.toml`
- Build: `powershell -NoProfile -File scripts\build.ps1` (x64 Release)
- Run: `bin\x64\FxSound.exe` from `bin\x64`; quit installed FxSound first
- Lint/format: n/a (none upstream)
- Test: `node web\dsp-tutorial\tests\spot-values.js`; `go test ./...` in `fxmcp`
- Verify: `powershell -NoProfile -File scripts\verify.ps1`

## Rules
- Never rewrite history or commit `bin/`/`release/` output. Upstream PRs branch from `upstream/main`, without fork-only files.
- Requirements only in `docs/SPEC.md`, design only in `docs/ARCHITECTURE.md`. Follow `docs/DEVELOPMENT.md`; plan changes over 3 files.
- Done means the check ran; report it. Commit locally without asking; push finished work, never force.
- Record decisions in `docs/history/`; update `docs/HANDOFF.md` before stopping.

## Read on demand
- `docs/README.md` maps every document.
