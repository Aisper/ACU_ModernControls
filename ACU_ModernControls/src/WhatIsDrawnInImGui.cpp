#include "pch.h"

#include "ImGuiCTX.h"
#include "MainConfig.h"

#include "Common_Plugins/Common_PluginSide.h"

void WhenMenuOpen_DrawFeaturesControls();
void SaveFeaturesStateToConfig();

static void DrawModMenuControls()
{
    if (ImGui::Button("Open DLL's folder in File Explorer (has config)"))
    {
        system(("explorer \"" + GetThisDLLAbsoluteFilepath().parent_path().string() + "\"").c_str());
    }
}

void ImGuiLayer_WhenMenuIsOpen()
{
    if (ImGui::Button("Save config file"))
    {
        SaveFeaturesStateToConfig();
        MainConfig::WriteToFile();
    }
    ImGui::Separator();
    if (ImGuiCTX::TabBar _tabbar{ "MainWindowTabs" })
    {
        WhenMenuOpen_DrawFeaturesControls();
        if (ImGuiCTX::Tab _extraoptions{ "Extra" })
        {
            DrawModMenuControls();
            ImGui::Separator();
            if (ImGui::Button("Unload this plugin"))
            {
                RequestUnloadThisPlugin();
            }
        }
    }
}
