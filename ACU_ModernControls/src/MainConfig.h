#pragma once

#include "Common_Plugins/Enum_BindableKeyCode.h"

namespace MainConfig {

void FindAndLoadConfigFileOrCreateDefault(
    const std::filesystem::path &filename);
void WriteToFile();

} // namespace MainConfig

#include "OLYAFSer/OLYAFSer.h"
#include "Serialization/EnumAdapter.h"
#include "Serialization/NumericAdapters.h"

#define ACM(varName, VarType, AdapterType, optionalDefaultValue)               \
  ADD_CONFIG_MEMBER(varName, VarType, AdapterType, optionalDefaultValue)
#define YACSTOR(SubclsName) YACONFIGSECTION_SUBCLASS_CTOR(SubclsName)
struct ConfigTop : YAConfigSection {
  YACSTOR(ConfigTop);
  struct YACS_FreerunDown : YAConfigSection {
    YACSTOR(YACS_FreerunDown);
    // When active, holding `freerunDownKey` makes the game behave as if the
    // "Freerun Down" (a.k.a. High Profile Descend / ParkourDown) action is
    // held.
    ACM(isActive, bool, BooleanAdapter, true);
    // The physical key that triggers Freerun Down. Defaults to the Left Control
    // key.
    ACM(freerunDownKey, BindableKeyCode, EnumAdapter_template<BindableKeyCode>,
        BindableKeyCode::KEYBOARD_LCTRL);
  };
  ACM(rebindableFreerunDown, YACS_FreerunDown, YAConfigSectionAdapter, );

  struct YACS_SprintToggle : YAConfigSection {
    YACSTOR(YACS_SprintToggle);
    // When active, a quick tap of `sprintKey` latches Sprint on (tap again to
    // release), while holding it down longer than `holdThresholdMs` behaves as
    // a normal hold-to-sprint (Sprint stops when released).
    ACM(isActive, bool, BooleanAdapter, false);
    // The physical key that toggles/holds Sprint. Defaults to the Left Shift
    // key.
    ACM(sprintKey, BindableKeyCode, EnumAdapter_template<BindableKeyCode>,
        BindableKeyCode::KEYBOARD_LSHIFT);
    // A press released within this many milliseconds counts as a "tap"
    // (toggle); held longer, it counts as a hold. Defaults to 500 ms.
    ACM(holdThresholdMs, int, IntegerAdapter_template<int>, 500);
    // When active, a latched Sprint releases once movement (WASD) is let go.
    ACM(untoggleOnStop, bool, BooleanAdapter, true);
    // Movement must stay released this many milliseconds before the latch
    // drops; a grace period so quick direction changes don't cancel Sprint.
    // Defaults to 300 ms.
    ACM(untoggleDelayMs, int, IntegerAdapter_template<int>, 100);
  };
  ACM(sprintToggle, YACS_SprintToggle, YAConfigSectionAdapter, );

  struct YACS_Parry : YAConfigSection {
    YACSTOR(YACS_Parry);
    // When active, holding `parryKey` presses the game's default Parry key (E)
    // for this frame, giving parry an additional separate binding.
    ACM(isActive, bool, BooleanAdapter, false);
    // The extra physical key that triggers Parry. Defaults to the F key.
    ACM(parryKey, BindableKeyCode, EnumAdapter_template<BindableKeyCode>,
        BindableKeyCode::KEYBOARD_F);
    // The key the game itself has bound to Parry (what the mod actually
    // presses). Set this to match your in-game Parry binding. Defaults to E.
    ACM(parryGameKey, BindableKeyCode, EnumAdapter_template<BindableKeyCode>,
        BindableKeyCode::KEYBOARD_E);
  };
  ACM(parry, YACS_Parry, YAConfigSectionAdapter, );
};
extern ConfigTop g_Config;

#undef ACM
#undef YACSTOR
