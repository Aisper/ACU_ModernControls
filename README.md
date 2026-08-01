# ACU_ModernControls

An [ACUFixes](https://github.com/antr1x/ACUFixes) plugin for **Assassin's Creed Unity**
with a few configurable input tweaks:

- **Freerun Down on any key** (High Profile Descend / *ParkourDown*) — Left Control by
  default. Holding it makes parkour descents (dropping down facades, spin-descents,
  lowering from swings) available on that key, additively — your original binding still
  works.
- **Toggleable Sprint** — a quick tap of the key (Left Shift by default) latches Sprint
  on, tap again to release; holding it longer than a configurable threshold (500 ms by
  default) works as a normal hold-to-sprint instead. Optionally, a latched Sprint also
  releases once you stop moving (let go of WASD), after a configurable grace delay.
- **Parry on its own key** — hold a trigger key (F by default) to press your in-game
  Parry key for you, giving parry an extra separate binding. The key it presses is
  configurable (defaults to **E**), so it adapts if you rebind Parry in-game.

Each tweak is independently toggleable and rebindable from the in-game menu or the
config file, and all default to Freerun-Down-on for the classic behaviour with Sprint
toggle and Parry off.

## How it works

Assassin's Creed Unity keeps a per-frame table of "action key" states
(`KeyStates::isPressed_byAction`), one byte per logical action — e.g. `ParkourDownInteract`
(`0x3`) for the parkour descent and `Sprint` (`0xC`).

Every frame, the game translates the raw keyboard/mouse scancodes into that action
table. The plugin installs two tiny hooks inside that input update, one on each side
of the translation:

- **Before** the translation, for Parry — pressing the trigger key sets the configured
  in-game Parry key (default **E**), so the game's own mapping turns it into the parry
  action. Parry has no cleanly identified action byte, so going through the game's
  mapping is the robust way (and lets the pressed key be configurable).
- **After** the translation, for Freerun Down and Sprint — these force their action
  bytes (`ParkourDownInteract` / `Sprint`) directly, which is independent of what key
  the game has bound.

Both hooks (and everything else in that function) chain cleanly instead of colliding.

The hook is placed at the instruction immediately following ACUFixes's own
input-injection site, so the two compose cleanly rather than fighting over the same
bytes — the plugin runs happily alongside `ACUFixes.dll` (including its "cycle
equipment on mousewheel" feature) and the PluginLoader's input hook.

Because the hook reads the input state that the PluginLoader has already sanitized,
Freerun Down is **not** injected while the ImGui menu has keyboard/mouse focus (e.g.
while you're typing into the menu).

The interesting code is small and lives in
[`ModernControls.cpp`](ACU_ModernControls/src/ACU_ModernControls/ModernControls.cpp).

## Building

This repository is self-contained and mirrors the layout of the official example
plugins (Asset Overrides, Halzoid98CPP): it vendors `CommonLibACU` (the plugin SDK
shipped with ACUFixes) so the solution builds out of the box.

1. Open `ACU_ModernControls.sln` in **Visual Studio 2019+** (toolset v142).
2. Select the **Release | x64** configuration.
3. Build the `ACU_ModernControls` project.

The plugin DLL is written to `build/x64/Release/plugins/ACU_ModernControls.dll`.

## Installing

1. Install [ACUFixes / ACUFixes-PluginLoader](https://github.com/antr1x/ACUFixes).
2. Copy `ACU_ModernControls.dll` into
   `…/Assassin's Creed Unity/ACUFixes/plugins/`.
3. Launch the game, open the mod menu (Tilde/Backtick by default), find the
   **ACU_ModernControls** section, and tick **Rebindable Freerun Down**.

## Configuration

A `ACU_ModernControls-config.json` file is created next to the DLL:

```json
{
    "rebindableFreerunDown": {
        "isActive": true,
        "freerunDownKey": "KEYBOARD_LCTRL"
    },
    "sprintToggle": {
        "isActive": false,
        "sprintKey": "KEYBOARD_LSHIFT",
        "holdThresholdMs": 500,
        "untoggleOnStop": true,
        "untoggleDelayMs": 300
    },
    "parry": {
        "isActive": false,
        "parryKey": "KEYBOARD_F",
        "parryGameKey": "KEYBOARD_E"
    }
}
```

- Each section has an `isActive` flag (enable/disable that tweak) and a key. The plugin's
  code patch is installed only while at least one tweak is enabled.
- The key fields accept any `BindableKeyCode` value — keyboard keys (`KEYBOARD_LCTRL`,
  `KEYBOARD_RCTRL`, `KEYBOARD_F`, `KEYBOARD_C`, …) or mouse buttons (`MOUSE_X4`, `MOUSE_X5`).
- `freerunDownKey` triggers Freerun Down while held; `sprintKey` **toggles** Sprint on a
  quick tap and **holds** it when pressed longer than `holdThresholdMs`; `parryKey`
  (trigger) presses `parryGameKey` (your in-game Parry binding, default `KEYBOARD_E`)
  while held.
- `untoggleOnStop` drops a latched Sprint when you release movement (WASD); `untoggleDelayMs`
  is the grace period before it does. WASD is read directly, so this is keyboard-only
  (a gamepad stick or rebound movement keys won't count as "moving").
- You can set all of this from the in-game menu (one tab per tweak) and press
  **Save config file**.

## Compatibility

Targets the same Assassin's Creed Unity build as ACUFixes (the hook address is
version-specific, matching the addresses used throughout ACUFixes).

Runs alongside the full `ACUFixes.dll` and the PluginLoader without conflict: the
hook sits immediately after ACUFixes's input-injection site, so ACUFixes's
trampoline returns into this plugin's hook rather than colliding with it. No ACUFixes
feature needs to be disabled.
