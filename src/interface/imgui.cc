#include "imgui_internal.h"
#include <interface/imgui.h>
#include <script/script_manager.h>
#include <input/common.h>
#include <config/config.h>

#include <spdlog/spdlog.h>
#include <imgui.h>

#include <algorithm>
#include <string>
#include <vector>

static bool waitingForInput = false;
static unsigned long long bindingScriptIndex = 0;
static std::vector<unsigned int> bindingHeldKeys;

void CoilpackImGui::DrawFrame() {
    if (ImGui::BeginTabBar("Main tab bar")) {
        if (ImGui::BeginTabItem("Main")) {
            ImGui::Text("openpack");
            ImGui::Separator();
            ImGui::Button("Install script");
            ImGui::Separator();

            if (ImGui::BeginChild("##InstalledScripts")) {
                for (auto& s : ScriptManager::LoadedScripts)  {
                    unsigned long long i = std::find(ScriptManager::LoadedScripts.begin(), ScriptManager::LoadedScripts.end(), s) - ScriptManager::LoadedScripts.begin();
                    if (ImGui::BeginChild(std::string("##Script" + std::to_string(i)).c_str(), ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY)) {
                        ImGui::TextWrapped("%s", s->name.c_str());
                        ImGui::SameLine();
                        const char* uninstallButtonlabel = "Uninstall";
                        float buttonWidth = ImGui::CalcTextSize(uninstallButtonlabel).x + ImGui::GetStyle().FramePadding.x * 2.0f;
                        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - buttonWidth);
                        ImGui::Button(uninstallButtonlabel);
                        ImGui::Separator();
                        ImGui::TextWrapped("%s", s->description.c_str());
                        ImGui::SameLine();
                        const std::string authorText = "by " + s->author;
                        float authorTextLabelWidth = ImGui::CalcTextSize(authorText.c_str()).x + ImGui::GetStyle().FramePadding.x * 2.0f;
                        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - authorTextLabelWidth);
                        ImGui::TextDisabled("%s", authorText.c_str());
                        ImGui::Separator();
                        if (ImGui::Button("Bind")) {
                            waitingForInput = true;
                            bindingScriptIndex = i;
                            bindingHeldKeys.clear();
                        }
                        ImGui::SameLine();
                        
                        if (waitingForInput && bindingScriptIndex == i) {
                            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.113f, 0.517f, 0.729f, 1.0f));
                            ImGui::TextWrapped("Press any key to bind...");
                            ImGui::PopStyleColor();
                        } else {
                            ImGui::TextWrapped("Current bind: %s", InputCommon::bindsToString(s->binds).c_str());
                        }

                        ImGui::SetNextItemWidth(120.0f);
                        if (ImGui::InputInt("Debounce (ms)", &s->debounceTimeMS, 10, 100)) {
                            s->debounceTimeMS = std::max(0, s->debounceTimeMS);
                        }

                    }
                    ImGui::EndChild();
                }
            }
            ImGui::EndChild();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Settings")) {
            ImGui::Spacing();
            if (ImGui::BeginChild("##ScriptSettings", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                ImGui::SeparatorText("Script");  // (ImGui 1.89+)

                ImGui::SetNextItemWidth(120.0f);
                if (ImGui::InputInt("Global debounce (ms)", &OPConfig::GlobalScriptDebounceMS, 10, 100)) {
                    OPConfig::GlobalScriptDebounceMS = std::max(0, OPConfig::GlobalScriptDebounceMS);
                }

                ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                ImGui::TextWrapped("Applied globally, after each script's own debounce.");
                ImGui::PopStyleColor();

                ImGui::Spacing();
            }
            ImGui::EndChild();

            
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    // binding code section, i know this is also in input/common.cc and i know this can be done better but i really can't be bothered
    if (waitingForInput) {
        if (InputCommon::CurrentEvent.etype == InputCommon::KEY_EVENT_PRESSED) {
            if (std::find(bindingHeldKeys.begin(), bindingHeldKeys.end(), InputCommon::CurrentEvent.key) == bindingHeldKeys.end()) {
                bindingHeldKeys.push_back(InputCommon::CurrentEvent.key);
            }
        } else if (InputCommon::CurrentEvent.etype == InputCommon::KEY_EVENT_RELEASED) {
            auto it = std::find(bindingHeldKeys.begin(), bindingHeldKeys.end(), InputCommon::CurrentEvent.key);
            if (it != bindingHeldKeys.end()) {
                ScriptManager::LoadedScripts[bindingScriptIndex]->binds = bindingHeldKeys;
                waitingForInput = false;
            }
        }
    }
}