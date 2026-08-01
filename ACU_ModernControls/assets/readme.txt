ACU_ModernControls - an ACUFixes plugin
==========================================

Configurable input tweaks for Assassin's Creed Unity:
  - Freerun Down (High Profile Descend) on any key   (default Left Control)
  - Sprint: tap to toggle, hold to sprint (threshold) (default Left Shift)
      optionally un-toggles when you stop moving (WASD), after a grace delay
  - Parry on its own key: trigger key presses your      (default F trigger,
      in-game Parry binding, which is configurable        presses E by default)

Each tweak is independently toggleable and rebindable.

Install:
  1. Make sure ACUFixes / ACUFixes-PluginLoader is installed for Assassin's
     Creed Unity (see https://github.com/antr1x/ACUFixes).
  2. Copy ACU_ModernControls.dll into:
         <Assassin's Creed Unity>/ACUFixes/plugins/
  3. Launch the game. Open the mod menu (Tilde/Backtick key by default),
     find the "ACU_ModernControls" section, and enable it.

Config:
  A ACU_ModernControls-config.json file is created next to the DLL.
  You can change the key there or from the in-game menu, then "Save config file".
