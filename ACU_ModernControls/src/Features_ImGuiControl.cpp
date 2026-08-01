#include "pch.h"

#include "MyLog.h"
#include "MainConfig.h"
#include "ImGuiCTX.h"
#include "ImGuiConfigUtils.h"

#include "ACU_ModernControls/ModernControls.h"


class MyFeatures
{
public:
    // All three input tweaks share this one detour, so enabling any of them installs
    // the hook and disabling all of them removes it.
    AutoAssembleWrapper<AcuInputInjection> inputHook;

    static bool AnyFeatureEnabled()
    {
        return g_Config.rebindableFreerunDown->isActive
            || g_Config.sprintToggle->isActive
            || g_Config.parry->isActive;
    }
    void SyncHookActivation()
    {
        inputHook.Toggle(AnyFeatureEnabled());
    }

    void DrawControls()
    {
        if (ImGuiCTX::Tab _tab{ "Freerun Down" })
        {
            if (ImGui::Checkbox("Enable Freerun Down rebind", &g_Config.rebindableFreerunDown->isActive.get()))
            {
                SyncHookActivation();
            }
            if (ImGui::IsItemHovered())
            {
                ImGui::SetTooltip(
                    "While the chosen key is held, the game behaves as if\n"
                    "\"Freerun Down\" (High Profile Descend) is pressed.\n"
                    "Your original Freerun Down binding keeps working too."
                );
            }
            ImGui::TextUnformatted("Freerun Down key:");
            ImGui::DrawEnumPicker("##FreerunDownKey", g_Config.rebindableFreerunDown->freerunDownKey.get(), ImGuiComboFlags_None);
            ImGui::TextDisabled("Default: KEYBOARD_LCTRL (Left Control)");
        }
        if (ImGuiCTX::Tab _tab{ "Sprint" })
        {
            if (ImGui::Checkbox("Toggleable Sprint", &g_Config.sprintToggle->isActive.get()))
            {
                SyncHookActivation();
            }
            if (ImGui::IsItemHovered())
            {
                ImGui::SetTooltip(
                    "Tap the key (quick press) to latch Sprint on; tap again to release.\n"
                    "Hold it longer than the threshold below and it works as a normal\n"
                    "hold-to-sprint instead (Sprint stops when you let go)."
                );
            }
            ImGui::TextUnformatted("Sprint toggle key:");
            ImGui::DrawEnumPicker("##SprintKey", g_Config.sprintToggle->sprintKey.get(), ImGuiComboFlags_None);
            ImGui::TextDisabled("Default: KEYBOARD_LSHIFT (Left Shift)");
            ImGui::InputInt("Tap-vs-hold threshold (ms)", &g_Config.sprintToggle->holdThresholdMs.get());
            if (g_Config.sprintToggle->holdThresholdMs.get() < 0)
            {
                g_Config.sprintToggle->holdThresholdMs = 0;
            }
            if (ImGui::IsItemHovered())
            {
                ImGui::SetTooltip("Released sooner than this = tap (toggle); longer = hold. Default 500.");
            }
            ImGui::Separator();
            ImGui::Checkbox("Un-toggle when movement stops", &g_Config.sprintToggle->untoggleOnStop.get());
            if (ImGui::IsItemHovered())
            {
                ImGui::SetTooltip(
                    "When Sprint is latched on, releasing all movement keys (WASD)\n"
                    "drops the latch. Only kicks in after you've actually moved."
                );
            }
            ImGui::InputInt("Un-toggle delay (ms)", &g_Config.sprintToggle->untoggleDelayMs.get());
            if (g_Config.sprintToggle->untoggleDelayMs.get() < 0)
            {
                g_Config.sprintToggle->untoggleDelayMs = 0;
            }
            if (ImGui::IsItemHovered())
            {
                ImGui::SetTooltip("How long movement must stay released before the latch drops. Default 300.");
            }
        }
        if (ImGuiCTX::Tab _tab{ "Parry" })
        {
            if (ImGui::Checkbox("Separate Parry key", &g_Config.parry->isActive.get()))
            {
                SyncHookActivation();
            }
            if (ImGui::IsItemHovered())
            {
                ImGui::SetTooltip(
                    "While the trigger key is held, the mod presses your in-game\n"
                    "Parry key for you, giving parry an extra separate binding."
                );
            }
            ImGui::TextUnformatted("Trigger key (press this to parry):");
            ImGui::DrawEnumPicker("##ParryKey", g_Config.parry->parryKey.get(), ImGuiComboFlags_None);
            ImGui::TextDisabled("Default trigger: KEYBOARD_F");
            ImGui::TextUnformatted("In-game Parry binding (what the mod presses):");
            ImGui::DrawEnumPicker("##ParryGameKey", g_Config.parry->parryGameKey.get(), ImGuiComboFlags_None);
            ImGui::TextDisabled("Set to match ACU's Parry key. Default: KEYBOARD_E");
        }
    }
};
std::optional<MyFeatures> g_MyHacks;
void WhenMenuOpen_DrawFeaturesControls()
{
    if (g_MyHacks)
    {
        g_MyHacks->DrawControls();
    }
}

void StartVariousFeatures()
{
    g_MyHacks.emplace();
    // Config was already loaded before this call; install the hook iff something needs it.
    g_MyHacks->SyncHookActivation();
    MainConfig::WriteToFile();
}
void SaveFeaturesStateToConfig()
{
    // The checkboxes/pickers edit g_Config directly, so there is nothing to copy back;
    // just make sure the hook's active state still matches the config before saving.
    if (g_MyHacks)
    {
        g_MyHacks->SyncHookActivation();
    }
}
