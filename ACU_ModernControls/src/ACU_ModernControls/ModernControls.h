#pragma once

#include "AutoAssemblerKinda/AutoAssemblerKinda.h"

// A single per-frame hook into the game's input update that applies this plugin's
// input tweaks (all of them share this one detour so nothing new can collide):
//   - Freerun Down on a configurable key (forces the ParkourDown action).
//   - Toggleable Sprint (tap a key to latch Sprint on/off).
//   - Parry on a separate configurable key (forces the RMB/parry combat action).
//
// The detour is installed right after the game has translated raw scancodes into the
// per-frame "action key" states and before the gameplay systems read them. See the
// implementation for why the exact injection site was chosen (it composes with the
// PluginLoader's and ACUFixes's hooks instead of colliding).
struct AcuInputInjection : AutoAssemblerCodeHolder_Base
{
    AcuInputInjection();
};
