#include <interface/imgui.h>
#include <interface/sdl.h>
#include <script/script_manager.h>
#include <input/common.h>
#include <config/config.h>
#include <script/api.h>

#include <spdlog/spdlog.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <nfd.h>

#include <sstream>
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef __linux__
#include <input/linux.h>
#endif

static const char* _robloxAgnosticProcessSettingsStringArray[] {"Process name", "PIDs"};
static char _robloxAgnosticPIDsString[64];

#ifdef __linux__
//static bool _pickingKeyboardLayout;
static const char* _linuxClipboardMethodsStringArray[] {"SDL", "wl-clipboard", "xclip"};
#endif

static Script* toUninstall = nullptr;
static Script* toReload = nullptr;
static nfdchar_t *outPath = NULL;
static std::unordered_map<void*, void*> commonSharedVariablesPreview;
static void h_ImGuiInputSharedVariables(const std::string& n, int t, void* v) {
    switch (t) {
        case OPApi::TYPE_INT: {
            ImGui::SetNextItemWidth(120.0f);
            ImGui::InputInt(n.c_str(), (int *) v);
            break;
        }
        case OPApi::TYPE_FLOAT: {
            ImGui::SetNextItemWidth(120.0f);
            ImGui::InputFloat(n.c_str(), (float *) v);
            break;
        } 
        case OPApi::TYPE_STRING: {
            ImGui::SetNextItemWidth(120.0f);
            ImGui::InputText(n.c_str(), (char *) v, OPApi::SHARED_VARIBALE_MAX_SIZE);
            break;
        }
        case OPApi::TYPE_BOOLEAN: {
            ImGui::SetNextItemWidth(120.0f);
            ImGui::Checkbox(n.c_str(), (bool *) v);
            break;
        }
    }
}

static void _UninstallScript() {
    // don't leave the input code pointing at a deleted script's binds
    if (InputCommon::currentlyBindingBinds == &toUninstall->binds) {
        InputCommon::Binding = false;
        InputCommon::currentlyBindingBinds = nullptr;
    }
    ScriptManager::UninstallScript(toUninstall);
    toUninstall = nullptr;
}

static void _ReloadScript() {
    std::string p(toReload->path);
    auto& scripts = ScriptManager::LoadedScripts;
    auto it = std::find_if(scripts.begin(), scripts.end(), [&](const std::unique_ptr<Script>& sp) { return sp.get() == toReload; });
    if (it == scripts.end()) {
        spdlog::error("ScriptManager: Failed to find script {} in ScriptManager::LoadedScripts, not reloading.", fmt::ptr(toReload));
    } else {
        const auto index = std::distance(scripts.begin(), it);
        toUninstall = toReload;
        _UninstallScript();
        if (ScriptManager::InstallScript(p) < 0) {
            spdlog::error("ScriptManager: Failed to reload script: \"{}\".", p);
        } else {
            std::rotate(scripts.begin() + index, scripts.end() - 1, scripts.end());
        }
    }
    toReload = nullptr;
}

void CoilpackImGui::Initialize() {}

void CoilpackImGui::DrawFrame() {
    /*
#ifdef __linux__
    if (_pickingKeyboardLayout) {
        if (ImGui::BeginChild("##KeyboardLayoutSelectionScreen")) {
            for (auto& L : InputCommon::XKBLayouts) {
                std::string _childName = "##" + L->name + L->brief + L->desc + L->variant; 
                if (ImGui::BeginChild(_childName.c_str(), ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    ImGui::SeparatorText(L->desc.c_str());
                    ImGui::TextWrapped("%s | %s | %s", L->name.c_str(), L->brief.c_str(), L->variant.c_str());
                    ImGui::SameLine();
                    if (ImGui::Button("Select")) {
                        InputCommon::SelectKeyboardLayoutFromXKBLayout(L);
                        _pickingKeyboardLayout = false;
                    }
                }
                ImGui::EndChild();
            }
        }
        ImGui::EndChild();
        return;
    }
#endif
    */
    if (ImGui::BeginTabBar("Main tab bar")) {
        if (ImGui::BeginTabItem("Main")) {
            ImGui::Text("openpack");
            ImGui::Separator();
            if (ImGui::Button("Install script")) {
                nfdresult_t result = NFD_OpenDialog( NULL, NULL, &outPath );
        
                if (result == NFD_OKAY) {
                    spdlog::info("NFD: Got path: {}", outPath);
                    ScriptManager::InstallScript(outPath);
                    free(outPath);
                } else if (result == NFD_CANCEL) {
                    spdlog::info("NFD: User pressed cancel");
                } else {
                    spdlog::info("NFD: Error: {}", NFD_GetError());
                }
            }
            ImGui::SameLine(118);
            if (ImGui::Button("Reload all")) {
                for (auto& s : ScriptManager::LoadedScripts) {
                    toReload = s.get();
                    _ReloadScript();
                }
            }
            ImGui::Separator();

            if (ImGui::BeginChild("##InstalledScripts")) {
                for (auto& s : ScriptManager::LoadedScripts)  {
                    if (ImGui::CollapsingHeader(s->name.c_str())) {
                        unsigned long long i = std::find(ScriptManager::LoadedScripts.begin(), ScriptManager::LoadedScripts.end(), s) - ScriptManager::LoadedScripts.begin();
                        if (ImGui::BeginChild(std::string("##Script" + std::to_string(i)).c_str(), ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY)) {
                            ImGui::TextWrapped("%s", s->name.c_str());
                            ImGui::Separator();
                            ImGui::TextWrapped("%s", s->description.c_str());
                            //ImGui::SameLine();
                            const std::string authorText = "by " + s->author;
                            /*
                            float authorTextLabelWidth = ImGui::CalcTextSize(authorText.c_str()).x + ImGui::GetStyle().FramePadding.x * 2.0f;
                            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - authorTextLabelWidth);
                            */
                            ImGui::TextDisabled("%s", authorText.c_str());
                            ImGui::Separator();
                            if (ImGui::Button("Bind")) {
                                InputCommon::Bind(&s->binds);
                            }
                            ImGui::SameLine();
                            if (ImGui::Button("Unbind")) {
                                s->binds.clear();
                            }
                            ImGui::SameLine();
                            
                            if (InputCommon::Binding && &s->binds == InputCommon::currentlyBindingBinds) {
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

                            if (s->shared_variables.size() >= 1 && ImGui::TreeNode("Shared")) {
                                for (auto& k : s->shared_variables) {
                                    h_ImGuiInputSharedVariables(k.first, k.second.type, k.second.value);
                                }
                                ImGui::TreePop();
                            }

                            ImGui::Separator();
                            if (ImGui::Button("Reload", ImVec2(80.0f, 20.0f))) {
                                toReload = s.get();
                            }
                            ImGui::SameLine(94.0f);
                            if (ImGui::Button("Uninstall", ImVec2(80.0f, 20.0f))) {
                                toUninstall = s.get();
                            }
                            ImGui::SameLine();
                        }
                        ImGui::EndChild();
                    }
                }
                if (toUninstall) _UninstallScript();
                if (toReload) _ReloadScript();
            }
            ImGui::EndChild();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Common")) {
            ImGui::TextDisabled("Common shared variables across your scripts.");
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::TextWrapped("\"Not unified\" is for shared variables whose values are not the same across the scripts.");
            ImGui::PopStyleColor();
            ImGui::Separator();
            for (auto it = ScriptManager::CommonSharedVariables.begin(); it != ScriptManager::CommonSharedVariables.end(); it++) {
                std::string var_label(it->first.c_str());
                switch (it->second.type) {
                    case OPApi::TYPE_STRING:
                        var_label += " : string";
                        break;
                    case OPApi::TYPE_FLOAT:
                        var_label += " : float";
                        break;
                    case OPApi::TYPE_INT:
                        var_label += " : int";
                        break;
                    case OPApi::TYPE_BOOLEAN:
                        var_label += " : bool";
                        break;
                }
                
                for (auto& v : it->second.values) {
                    if (*(int *)v != *(int *)it->second.values[0]) { // i don't even know man
                        var_label += " (not unified)";
                        break;
                    }
                }

                if (ImGui::TreeNode(var_label.c_str())) {
                    if (commonSharedVariablesPreview.count(&it->second.values) <= 0) {
                        commonSharedVariablesPreview[&it->second.values] = malloc(OPApi::SHARED_VARIBALE_MAX_SIZE);
                        memset(commonSharedVariablesPreview[&it->second.values], 0, OPApi::SHARED_VARIBALE_MAX_SIZE);
                    }
                    h_ImGuiInputSharedVariables(it->first, it->second.type, commonSharedVariablesPreview[&it->second.values]);
                    ImGui::SameLine();
                    if (ImGui::Button("Update")) {
                        void* src = commonSharedVariablesPreview[&it->second.values];
                        for (auto& v : it->second.values) {
                            switch (it->second.type) {
                                case OPApi::TYPE_INT:
                                    *(int*)v = *(int*)src;
                                    break;
                                case OPApi::TYPE_FLOAT:
                                    *(float*)v = *(float*)src;
                                    break;
                                case OPApi::TYPE_STRING:
                                    memcpy(v, src, OPApi::SHARED_VARIBALE_MAX_SIZE);
                                    break;
                                case OPApi::TYPE_BOOLEAN:
                                    *(bool*)v = *(bool*)src;
                                    break;
                            }
                        }
                    }
                    ImGui::TreePop();
                }
            }

            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("Settings")) {
            ImGui::Spacing();

            if (ImGui::CollapsingHeader("Script settings")) {
                if (ImGui::BeginChild("##ScriptSettingsGlobalDebounce", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    ImGui::SeparatorText("Global debounce time");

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

                if (ImGui::BeginChild("##ScriptSettingsMultiThreadedScripts", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    ImGui::SeparatorText("Multi-threaded scripts");

                    ImGui::SetNextItemWidth(120.0f);
                    ImGui::Checkbox("Enabled", &OPConfig::MultiThreadedScripts);

                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("Spawns a new thread for the scripts each time they're triggered.");
                    ImGui::PopStyleColor();

                    ImGui::TextColored(ImVec4(0.196, 0.450, 0.611, 1), "Tip: Use debounces.");
                    ImGui::Spacing();
                }
                ImGui::EndChild();
                
            }
            
            if (ImGui::CollapsingHeader("Roblox Settings")) {
                if (ImGui::BeginChild("##RobloxSettingsProcess", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    ImGui::SeparatorText("Roblox process settings");

                    ImGui::SetNextItemWidth(120.0f);
                    int type = OPConfig::AgnosticRobloxProcessType;
                    if (ImGui::Combo("Process find type", &type, _robloxAgnosticProcessSettingsStringArray, IM_ARRAYSIZE(_robloxAgnosticProcessSettingsStringArray))) {
                        std::lock_guard<std::mutex> lock(OPConfig::AgnosticRobloxMutex);
                        OPConfig::AgnosticRobloxProcessType = static_cast<OPRoblox::AgnosticRobloxProcessType>(type);
                    }

                    switch (OPConfig::AgnosticRobloxProcessType) {
                        case OPRoblox::AgnosticRobloxProcessType::ROBLOX_AGNOSTIC_PROCESS_NAME: {
                            char _name[64];
                            memcpy(_name, OPConfig::AgnosticRobloxProcessName, sizeof(_name));
                            if (ImGui::InputText("Process name", _name, sizeof(_name))) {
                                std::lock_guard<std::mutex> lock(OPConfig::AgnosticRobloxMutex);
                                memcpy(OPConfig::AgnosticRobloxProcessName, _name, sizeof(_name));
                            }

                            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                            ImGui::TextWrapped("Recommended process name for your current platform: \"%s\".", OPRoblox::RecommendedRobloxProcessName.c_str());
                            ImGui::PopStyleColor();
                            break;
                        }
                        case OPRoblox::AgnosticRobloxProcessType::ROBLOX_AGNOSTIC_PIDS: {
                            if (ImGui::InputText("PIDs", _robloxAgnosticPIDsString, sizeof(_robloxAgnosticPIDsString))) {
                                std::vector<unsigned long long> parsed;
                                std::stringstream stream(_robloxAgnosticPIDsString);
                                std::string token;
                                while (std::getline(stream, token, ',')) {
                                    try {
                                        parsed.push_back(std::stoull(token, nullptr, 16));
                                    } catch (const std::exception&) {}
                                }
                                std::lock_guard<std::mutex> lock(OPConfig::AgnosticRobloxMutex);
                                OPConfig::AgnosticRobloxPIDs = std::move(parsed);
                            }

                            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                            ImGui::TextWrapped("Separate PIDs with commas! \",\"");
                            ImGui::PopStyleColor();
                            break;
                        }
                    }

                    ImGui::Separator();
                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("Finding Roblox is required for certain scripts that use the freezing function.");
                    ImGui::PopStyleColor();

                    ImGui::Spacing();
                }
                ImGui::EndChild();
                
            }

            if (ImGui::CollapsingHeader("Openpack settings")) {
                if (ImGui::BeginChild("##OPSettingsKillSwitch", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    ImGui::SeparatorText("Kill switch");
                    ImGui::SetNextItemWidth(120.0f);
                    if (ImGui::Button("Bind")) {
                        InputCommon::Bind(&OPConfig::KillSwitchBinds);
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("Unbind")) {
                        OPConfig::KillSwitchBinds.clear();
                    }
                    ImGui::SameLine();
                    if (InputCommon::Binding && &OPConfig::KillSwitchBinds == InputCommon::currentlyBindingBinds) {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.113f, 0.517f, 0.729f, 1.0f));
                        ImGui::TextWrapped("Press any key to bind...");
                        ImGui::PopStyleColor();
                    } else {
                        ImGui::TextWrapped("Current bind: %s", InputCommon::bindsToString(OPConfig::KillSwitchBinds).c_str());
                    }

                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("Kills openpack.");
                    ImGui::PopStyleColor();
                }
                ImGui::EndChild();

                if (ImGui::BeginChild("##OPSettingsMonitorIndex", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    ImGui::SeparatorText("Monitor");
                    ImGui::SetNextItemWidth(120.0f);
                    
                    ImGui::InputInt("Index", &OPConfig::MonitorIndex);
                    ImGui::SameLine();
                    if (ImGui::Button("Apply")) {
                        SDLBackend::CurrentScreenIndex = OPConfig::MonitorIndex;
                        SDLBackend::UpdateMonitorInfo();
                    }

                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("Pick your monitor index, 0 is default, scripts might want your monitor screen resolution to do certain tasks.");
                    ImGui::TextColored(ImVec4(0.353, 0, 1, 1), "Current global resolution: %dx%d", SDLBackend::CurrentW, SDLBackend::CurrentH);
                    ImGui::PopStyleColor();
#ifdef __linux__
                    if (ImGui::TreeNode("Important Linux info, read me.")) {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.196, 0.450, 0.611, 1));
                        ImGui::TextWrapped("Monitor resolution is needed when creating the openpack uinput device, you might want to restart openpack if you change the index for everything to properly apply.");
                        ImGui::PopStyleColor();
                        ImGui::TreePop();
                    }
#endif
                }
                ImGui::EndChild();

#ifdef __linux__
                if (ImGui::BeginChild("##OPSettingsPreventRecursion", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    ImGui::SeparatorText("Recursion prevention");
                    ImGui::SetNextItemWidth(120.0f);

                    ImGui::Checkbox("Prevent?", &OPConfig::PreventRecursion);

                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("Prevents scripts from triggering other macros or themselves.");
                    ImGui::TextColored(ImVec4(0.196, 0.450, 0.611, 1), "Linux only!");
                    ImGui::PopStyleColor();
                }
                ImGui::EndChild();

                /*
                if (ImGui::BeginChild("##OPSettingsKeyboardLayout", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    ImGui::SeparatorText("Keyboard layout");

                    if (ImGui::Button("Pick layout")) _pickingKeyboardLayout = true;

                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("Certain scripts might want to type certain texts or whatever without worrying about what keyboard layout you're using, please choose your layout here so those keys can convert safely.");
                    ImGui::PopStyleColor();
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.353, 0, 1, 1));
                    ImGui::TextWrapped("Current layout: %s %s %s %s", InputCommon::CurrentXKBLayout->name.c_str(), InputCommon::CurrentXKBLayout->variant.c_str(), InputCommon::CurrentXKBLayout->brief.c_str(), InputCommon::CurrentXKBLayout->desc.c_str());
                    ImGui::PopStyleColor();
                    ImGui::TextColored(ImVec4(0.196, 0.450, 0.611, 1), "Linux only!");
                }
                ImGui::EndChild();
                */

                if (ImGui::BeginChild("##OPSettingsClipboard", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    ImGui::SeparatorText("Clipboard");
                    ImGui::SetNextItemWidth(120.0f);

                    if (ImGui::Combo("Clipboard method", &OPConfig::ClipboardMethod, _linuxClipboardMethodsStringArray, IM_ARRAYSIZE(_linuxClipboardMethodsStringArray))) {

                    }

                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("You NEED these tools installed if you are going to use them. \"SDL\" is recommended for most people but if that doesn't work pick \"wl-clipboard\" if you're on wayland and \"xclip\" if you're on X11.");
                    ImGui::TextColored(ImVec4(0.196, 0.450, 0.611, 1), "Linux only!");
                    ImGui::PopStyleColor();
                }
                ImGui::EndChild();
#endif

#ifdef _WIN32
                if (ImGui::BeginChild("##OPSettingsSetForegroundWindow", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    ImGui::SeparatorText("Set foreground window");
                    ImGui::SetNextItemWidth(120.0f);

                    ImGui::Checkbox("Set foreground window to roblox", &OPConfig::SetForegroundWindowToRoblox);
                    
                    if (OPConfig::SetForegroundWindowToRoblox)
                        ImGui::Checkbox("Set foreground window back", &OPConfig::SetForegroundWindowBack);

                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("\"Set foreground window to roblox\" sets the foreground window to roblox when a macro is triggered, \"Set foreground window back\" sets the foreground window back to the old one when the script finishes running.");
                    ImGui::TextColored(ImVec4(0.196, 0.450, 0.611, 1), "Windows only!");
                    ImGui::PopStyleColor();
                }
                ImGui::EndChild();
#endif

                if (ImGui::BeginChild("##OPSettingsConfig", ImVec2(0, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    ImGui::SeparatorText("Config");
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.671, 0, 0, 1));
                    ImGui::TextWrapped("Please don't touch this, settings and binds get saved on exit and startup automatically.");
                    ImGui::PopStyleColor();
                    ImGui::SetNextItemWidth(120.0f);
                    if (ImGui::Button("Save now")) {
                        OPConfig::SaveToFile();
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("Load now")) {
                        OPConfig::LoadFromFile();
                    }
            
                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("Manually load and save stuff to file.");
                    ImGui::TextWrapped("Current config file path: %s", OPConfig::ConfigFilePath);
                    ImGui::PopStyleColor();
                }
                ImGui::EndChild();
                
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}