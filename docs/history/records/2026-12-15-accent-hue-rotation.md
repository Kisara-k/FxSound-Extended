---
id: 2026-12-15-accent-hue-rotation
title: Accent colour by central hue rotation in FxTheme
date: 2026-12-15
kind: decision
summary: Accent colours in the palette and in SVG icon text are hue-rotated in FxTheme, so every control and icon follows one setting without per-call changes.
tags: [ui, theme]
decided-by: agent
---

# Accent colour by central hue rotation in FxTheme

## Context
The owner asked for accent colour customization (2026-12-15). The accent lives in two places: the
`theme_colors_` palette (reds in dark mode, blues in light mode, read through `FXCOLOR`) and hex
colours inside the themed SVG icons (`#e63462`, `#23b6eb`, slider-thumb shades), read through
`FXIMAGE`. No other GUI code hardcodes accent colours.

## Decision
`FxTheme` holds an optional accent colour. When set, `getColor` hue-rotates the accent-family palette
entries, and `getImage` returns SVG text in which every `#rrggbb` near the mode's base accent hue is
rotated the same way (cached per mode and accent). Rotation keeps each shade's brightness and scales
its saturation by the accent's, so contrast stays as each theme designed it. Validation borders and
the red remove icon keep their meaning colours. The window and tray `.ico` icons are unchanged.

## Alternatives considered
- `Drawable::replaceColour` at each icon call site: many call sites, easy to miss one.
- A full palette per accent: multiplies the tables and still misses the SVG icons.
- Use the chosen colour verbatim: breaks contrast in one of the two themes.

## Evidence
- [verified] `grep` of `fxsound/Source`: only `FxTheme.cpp` holds accent hex values.

## Consequences
- New accent-coloured icons must use hex colours near the base accent hue to follow the accent.
