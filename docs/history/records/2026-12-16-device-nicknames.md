---
id: 2026-12-16-device-nicknames
title: Device nicknames stored as an optional field of device_configs
date: 2026-12-16
kind: decision
summary: A device nickname is an optional alias field in each device_configs entry, read through one controller method, and shown instead of the real name everywhere except its own settings row, which shows both.
tags: [ui, settings, devices]
decided-by: agent
---

# Device nicknames stored as an optional field of device_configs

## Context
The owner asked (2026-12-16) for per-device names set from the settings Audio list by right-click, with
the real name in small text beneath, and the nickname shown on the main window device cards. The user
did not specify the word, storage or which other surfaces change.

## Decision
- Stored as `alias` in the existing `device_configs` entries (omitted when empty), so old settings load
  unchanged and no new setting key or version bump is needed. Devices stay keyed by `device_name`.
- The UI word is "nickname", not "rename", so it is not read as renaming the Windows device.
- `FxController::getOutputDisplayName` and `setOutputAlias` are the single read and write path; changing
  one calls `refreshOutputList`, which already rebuilds every device view.
- The nickname also replaces the name in the tray menu, tray tooltip, the output-switch message and the
  hidden endpoint list; the real name stays in tile and row tooltips. The preset-per-device logic,
  device priority and the MCP/diagnostic output keep using the real name.

## Alternatives considered
- A separate `device_aliases` setting keyed by id: a second list to keep in sync with removal and reorder.
- Keying by `device_id`: the rest of the device config code keys by name; mixing the two risks mismatches.

## Consequences
- A device renamed in Windows loses its nickname, like it loses its preset and order today.
