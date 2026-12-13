#include <jni.h>     // for JNI_ERR, JNIEnv, jclass, JNINativeM...
#include <pthread.h> // for pthread_create
#include <algorithm>
#include <array>
#include <cstring>
#include <thread>
#include <unistd.h>              // for sleep
#include "Il2cpp/Il2cpp.h"       // for EnsureAttached, Init
#include "Il2cpp/il2cpp-class.h" // for Il2CppImage, Il2CppObject
#include "Includes/Logger.h"     // for LOGD, LOGI
#include "Includes/Utils.h"      // for isGameLibLoaded, isLibraryLoaded
#include "Includes/obfuscate.h"  // for make_obfuscator, OBFUSCATE
#include "Menu/ImGui.h"
#include "Tool/Keyboard.h"
#include "Tool/Localization.h"
#include "Tool/Tool.h"
#include "Tool/Util.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "sstream"
#include <android/native_window_jni.h>
#include "Tool/Unity.h"

void logcatJson(nlohmann::ordered_json &json)
{
    auto str = json.dump(4, '#');
    std::istringstream iss(str);
    std::string line;
    while (std::getline(iss, line))
    {
        usleep(100);
        LOGD("%s", line.c_str());
    }
}

template <typename T>
void ConfigSet(const char *key, T value);

Il2CppImage *g_Image = nullptr;
std::vector<MethodInfo *> g_Methods;
extern std::unordered_map<void *, HookerData> hookerMap;
extern int maxLine;

extern ImVec2 initialScreenSize;

// config
bool collapsed = false;
bool fullScreen = false;
bool resetWindow = false;
bool runtimeReady = false;
int selectedScale = 3;
int selectedTheme = 0;

bool doChangeScale = false;
bool doChangeTheme = false;


constexpr std::array<const char *, 7> possibleScale = {
    "25%", "50%", "75%", "100%", "125%", "150%", "200%",
};
constexpr std::array<float, 7> scaleFactors = {0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 2.0f};

constexpr std::array<const char *, 3> possibleThemes = {
    "Dark", "Light", "Classic",
};

constexpr std::array<const char *, 4> modernThemes = {
    "Dark Modern Teal", "Classic Dark", "Midnight Plum", "OLED Black",
};
int selectedModernTheme = 0;
bool isMenuOpen = false;
bool hideFpsCounter = false;
int maxFps = 60;
int fpsIndex = 0;
AppSettings g_Settings;
bool tabEnabled[] = {true, true, true, true, true};
ImGuiStyle g_DefaultStyle;

const char *TR(const char *key)
{
    struct Entry { const char *key; const char *id; const char *en; const char *vi; };
    static const Entry entries[] = {
        {"Tools", "Alat", "Tools", "Công cụ"}, {"Tracer", "Pelacak", "Tracer", "Trình theo dõi"},
        {"Strings", "String", "Strings", "Chuỗi"}, {"Dumper", "Dump", "Dumper", "Trình dump"},
        {"Settings", "Pengaturan", "Settings", "Cài đặt"}, {"AI & MCP", "AI & MCP", "AI & MCP", "AI & MCP"},
        {"Display", "Tampilan", "Display", "Hiển thị"}, {"Style", "Gaya", "Style", "Giao diện"},
        {"Scale", "Skala", "Scale", "Tỷ lệ"}, {"Language", "Bahasa", "Language", "Ngôn ngữ"},
        {"Max FPS", "FPS Maks", "Max FPS", "FPS tối đa"}, {"Fullscreen", "Layar penuh", "Fullscreen", "Toàn màn hình"},
        {"Options", "Opsi", "Options", "Tùy chọn"}, {"Filter", "Filter", "Filter", "Lọc"},
        {"Split Layout", "Tata letak terpisah", "Split Layout", "Bố cục chia đôi"},
        {"Trace All", "Lacak semua", "Trace All", "Theo dõi tất cả"}, {"Call", "Panggil", "Call", "Gọi"},
        {"Call in Main Thread", "Panggil di thread utama", "Call in Main Thread", "Gọi trên luồng chính"},
        {"Patch", "Patch", "Patch", "Vá"}, {"Redirect", "Alihkan", "Redirect", "Chuyển hướng"},
        {"Dump Object", "Dump objek", "Dump Object", "Dump đối tượng"},
        {"Include Properties", "Sertakan properti", "Include Properties", "Bao gồm thuộc tính"},
        {"Manual Input", "Input manual", "Manual Input", "Nhập thủ công"},
        {"Tabs", "Tab", "Tabs", "Thẻ"}, {"Info", "Info", "Info", "Thông tin"},
        {"Object", "Objek", "Object", "Đối tượng"}, {"Objects", "Objek", "Objects", "Đối tượng"},
        {"Inspector", "Inspektur", "Inspector", "Trình kiểm tra"},
        {"Field/Prop", "Field/Properti", "Field/Prop", "Trường/Thuộc tính"},
        {"Value & All", "Nilai & Semua", "Value & All", "Giá trị & Tất cả"},
        {"Type", "Tipe", "Type", "Loại"}, {"Dump Object", "Dump Objek", "Dump Object", "Dump đối tượng"},
        {"Restore", "Pulihkan", "Restore", "Khôi phục"}, {"All", "Semua", "All", "Tất cả"},
        {"Find Objects", "Cari objek", "Find Objects", "Tìm đối tượng"},
        {"Caller", "Pemanggil", "Caller", "Người gọi"}, {"Patcher", "Patcher", "Patcher", "Trình vá"},
        {"Call Results:", "Hasil pemanggilan:", "Call Results:", "Kết quả gọi:"},
        {"Include Properties", "Sertakan properti", "Include Properties", "Bao gồm thuộc tính"},
        {"Manual Input", "Input manual", "Manual Input", "Nhập thủ công"},
    };
    for (const auto &entry : entries)
        if (strcmp(key, entry.key) == 0)
            return g_Settings.language == 0 ? entry.id : (g_Settings.language == 2 ? entry.vi : entry.en);
    return key;
}

static void ApplyModernTheme(int theme)
{
    ImGuiStyle &style = ImGui::GetStyle();
    style = g_DefaultStyle;
    ImGui::StyleColorsDark(&style);
    style.WindowRounding = 8.0f;
    style.ChildRounding = 6.0f;
    style.FrameRounding = 6.0f;
    style.PopupRounding = 6.0f;
    style.TabRounding = 5.0f;
    style.GrabRounding = 6.0f;
    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.FramePadding = ImVec2(8.0f, 6.0f);
    ImVec4 *c = style.Colors;
    c[ImGuiCol_Text] = ImVec4(0.925f, 0.937f, 0.945f, 1.0f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.565f, 0.643f, 0.682f, 1.0f);
    c[ImGuiCol_WindowBg] = ImVec4(0.071f, 0.086f, 0.098f, 0.96f);
    c[ImGuiCol_ChildBg] = ImVec4(0.094f, 0.118f, 0.133f, 1.0f);
    c[ImGuiCol_PopupBg] = ImVec4(0.094f, 0.118f, 0.133f, 0.98f);
    c[ImGuiCol_Border] = ImVec4(0.149f, 0.196f, 0.220f, 1.0f);
    c[ImGuiCol_FrameBg] = ImVec4(0.122f, 0.153f, 0.176f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.16f, 0.22f, 0.24f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.19f, 0.27f, 0.28f, 1.0f);
    c[ImGuiCol_CheckMark] = ImVec4(0.0f, 0.75f, 0.647f, 1.0f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.0f, 0.75f, 0.647f, 1.0f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.114f, 0.914f, 0.714f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(0.0f, 0.537f, 0.482f, 1.0f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.114f, 0.914f, 0.714f, 1.0f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.0f, 0.75f, 0.647f, 1.0f);
    c[ImGuiCol_Header] = ImVec4(0.0f, 0.537f, 0.482f, 0.55f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.114f, 0.914f, 0.714f, 0.65f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.0f, 0.75f, 0.647f, 0.8f);
    c[ImGuiCol_Tab] = ImVec4(0.094f, 0.118f, 0.133f, 1.0f);
    c[ImGuiCol_TabHovered] = ImVec4(0.0f, 0.75f, 0.647f, 0.8f);
    c[ImGuiCol_TabActive] = ImVec4(0.0f, 0.537f, 0.482f, 1.0f);
    if (theme == 1) ImGui::StyleColorsClassic(&style);
    if (theme == 2) {
        c[ImGuiCol_WindowBg] = ImVec4(0.055f, 0.043f, 0.078f, 0.98f);
        c[ImGuiCol_ChildBg] = ImVec4(0.10f, 0.075f, 0.14f, 1.0f);
        c[ImGuiCol_Button] = ImVec4(0.48f, 0.20f, 0.68f, 1.0f);
        c[ImGuiCol_ButtonHovered] = ImVec4(0.66f, 0.36f, 0.86f, 1.0f);
        c[ImGuiCol_Header] = ImVec4(0.48f, 0.20f, 0.68f, 0.55f);
    }
    if (theme == 3) {
        c[ImGuiCol_WindowBg] = ImVec4(0.0f, 0.0f, 0.0f, 1.0f);
        c[ImGuiCol_ChildBg] = ImVec4(0.025f, 0.025f, 0.025f, 1.0f);
    }
}

ImGuiStyle g_BaseStyle;

const char *title = OBFUSCATE("BAYOO BY CODEX");


void draw_thread()
{
    ImGuiIO &io = ImGui::GetIO();
    static ImVec2 floatingCenter(-1.0f, -1.0f);
    static ImVec2 touchStart(0.0f, 0.0f);
    static bool trackingFloating = false;
    const float iconRadius = 80.0f;
    if (floatingCenter.x < 0.0f)
        floatingCenter = ImVec2(io.DisplaySize.x - iconRadius - 12.0f, io.DisplaySize.y * 0.5f);

    // Keep a draggable touch target visible while the full inspector is closed.
    ImDrawList *overlay = ImGui::GetForegroundDrawList();
    ImVec2 mouse = io.MousePos;
    const float dx = mouse.x - floatingCenter.x, dy = mouse.y - floatingCenter.y;
    bool overIcon = dx * dx + dy * dy <= iconRadius * iconRadius;
    if (io.MouseClicked[0] && overIcon)
    {
        touchStart = mouse;
        trackingFloating = true;
    }
    if (trackingFloating && io.MouseDown[0])
    {
        floatingCenter.x = ImClamp(floatingCenter.x + io.MouseDelta.x, iconRadius, io.DisplaySize.x - iconRadius);
        floatingCenter.y = ImClamp(floatingCenter.y + io.MouseDelta.y, iconRadius, io.DisplaySize.y - iconRadius);
    }
    if (trackingFloating && ImGui::IsMouseReleased(0))
    {
        float tx = mouse.x - touchStart.x, ty = mouse.y - touchStart.y;
        if (tx * tx + ty * ty < 100.0f)
            isMenuOpen = !isMenuOpen;
        trackingFloating = false;
    }
    overlay->AddCircleFilled(floatingCenter, iconRadius, IM_COL32(0, 137, 123, 235), 48);
    overlay->AddCircle(floatingCenter, iconRadius, IM_COL32(29, 233, 182, 255), 48, 2.0f);
    const char *iconText = isMenuOpen ? "×" : "B";
    ImVec2 iconTextSize = ImGui::CalcTextSize(iconText);
    overlay->AddText(ImVec2(floatingCenter.x - iconTextSize.x * 0.5f, floatingCenter.y - iconTextSize.y * 0.5f),
                     IM_COL32(236, 239, 241, 255), iconText);
    if (!hideFpsCounter)
    {
        char fpsLabel[32];
        snprintf(fpsLabel, sizeof(fpsLabel), "%.0f FPS", io.Framerate);
        overlay->AddText(ImVec2(12.0f, 12.0f), IM_COL32(144, 164, 174, 255), fpsLabel);
    }
    if (!isMenuOpen)
        return;
    if (!runtimeReady)
    {
        overlay->AddText(ImVec2(floatingCenter.x - 64.0f, floatingCenter.y + iconRadius + 8.0f),
                         IM_COL32(255, 200, 90, 255), "Runtime initializing");
        return;
    }

    // ImGui is driven from Unity's render/swap thread, which is not guaranteed
    // to be attached to IL2CPP even when the initialization thread is attached.
    if (!Il2cpp::EnsureAttached())
    {
        overlay->AddText(ImVec2(floatingCenter.x - 72.0f, floatingCenter.y + iconRadius + 8.0f),
                         IM_COL32(255, 160, 80, 255), "IL2CPP unavailable");
        return;
    }

    static ImVec2 lastSize = ImVec2(0, 0);
    static ImVec2 lastPos = ImVec2(0, 0);

    if (resetWindow)
    {
        resetWindow = false;
        if (fullScreen)
        {
            ImGui::SetNextWindowPos(ImVec2(0, 0));
            auto screenSize = ImGui::GetIO().DisplaySize;
            ImGui::SetNextWindowSize(screenSize);
        }
        else
        {
            ImGui::SetNextWindowPos(lastPos);
            ImGui::SetNextWindowSize(lastSize);
        }
    }
    if (fullScreen)
    {
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, ImGui::GetFrameHeight()));
    }
    int i = 0;
    auto drawList = ImGui::GetBackgroundDrawList();

    for (auto &v : HookerData::visited)
    {
        if (v.name.empty())
            continue;
        char label[256]{0};
        sprintf(label, "%s", v.name.c_str());
        if (v.hitCount > 0)
        {
            sprintf(label, "%s (%dx)", label, v.hitCount);
        }
        auto labelSize = ImGui::CalcTextSize(label);
        ImVec2 labellPos{20, 150 + (labelSize.y * i)};

        auto dt = ImGui::GetIO().DeltaTime;
        constexpr ImVec4 GREEN = {0.f, 1.f, 0.f, 1.f};
        ImColor color = ImColor(1.f, 1.f, 1.f, 1.f);
        if (v.time > 0.f)
        {
            v.time -= dt;
            auto t = v.time;
            color = ImColor(ImLerp(color.Value.x, GREEN.x, t), ImLerp(color.Value.y, GREEN.y, t),
                            ImLerp(color.Value.z, GREEN.z, t), 1.f);
        }
        v.goneTime -= dt;
        if (v.goneTime > 0.f && v.goneTime <= 1.f)
        {
            auto t = v.goneTime;
            color.Value.w = ImLerp(0.f, color.Value.w, t);
        }
        if (v.goneTime <= 0.f)
        {
            v.name = "";
        }

        drawList->AddRectFilled(labellPos, {labellPos.x + labelSize.x, labellPos.y + labelSize.y},
                                IM_COL32(0, 0, 0, 100));
        drawList->AddText(labellPos, color, label);
        i++;
    }
    collapsed = !ImGui::Begin(title, nullptr, (fullScreen ? ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove : 0));
    if (fullScreen)
    {
        ImGui::PopStyleVar();
    }

#ifdef __DEBUG__
    static bool showDemoWindow = false;
#endif
    Keyboard::Update();
    static bool changeToToolsTab = false;
    if (ImGui::BeginTabBar("mainTabber"))
    {
        if (tabEnabled[0] && ImGui::BeginTabItem(TR("Tools"), nullptr, changeToToolsTab ? ImGuiTabItemFlags_SetSelected : 0))
        {
            changeToToolsTab = false;
            Tool::Draw();
            ImGui::EndTabItem();
        }

        if (tabEnabled[1])
        {
            if (ImGui::BeginTabItem(TR("Tracer")))
            {
                ImGui::Text("Traced method count : %zu", hookerMap.size());
                std::vector<HookerData *> sortedHooker;
                for (auto &[name, data] : hookerMap)
                {
                    if (data.hitCount > 0)
                        sortedHooker.push_back(&data);
                }
                if (!sortedHooker.empty())
                {
                    if (ImGui::Button("Quick Restore"))
                    {
                        ImGui::OpenPopup("QuickRestorePopup");
                    }
                    std::sort(sortedHooker.begin(), sortedHooker.end(),
                              [](const HookerData *a, const HookerData *b) { return a->hitCount > b->hitCount; });
                    ImGui::BeginChild("TracerList", ImVec2(0, 0), ImGuiChildFlags_None,
                                      ImGuiWindowFlags_HorizontalScrollbar);
                    auto &tab = Tool::GetFirstTab();
                    for (auto v : sortedHooker)
                    {
                        char label[256]{0};
                        sprintf(label, "%s::%s (%dx)###%p", v->method->getClass()->getName(), v->method->getName(),
                                v->hitCount, v->method);
                        // if (ImGui::Button(label, ImVec2(ImGui::GetContentRegionAvail().x, 0)))
                        // {
                        //     toBeErased = v;
                        // }

                        ImGui::PushID(v->method);
                        bool opened =
                            tab.MethodViewer(v->method->getClass(), v->method, tab.getCachedParams(v->method));
                        if (!opened && !changeToToolsTab && ImGui::IsItemHeld())
                        {
                            LOGD("IsItemHeld %s", v->method->getName());
                            changeToToolsTab = true;
                            Tool::OpenNewTabFromClass(v->method->getClass()).setOpenedTab = true;
                            ;
                            ImGui::PopID();
                            break;
                        }
                        ImGui::PopID();
                    }
                    ImGui::EndChild();
                    static auto &io = ImGui::GetIO();
                    ImGui::SetNextWindowSizeConstraints(ImVec2(io.DisplaySize.x / 1.2f, 0),
                                                        ImVec2(io.DisplaySize.x / 1.2f, io.DisplaySize.y / 2));
                    if (ImGui::BeginPopup("QuickRestorePopup",
                                          ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_MenuBar))
                    {
                        HookerData *toBeErased = nullptr;
                        for (auto v : sortedHooker)
                        {
                            char label[256]{0};
                            sprintf(label, "%s::%s (%dx)###%p", v->method->getClass()->getName(), v->method->getName(),
                                    v->hitCount, v->method);
                            if (ImGui::Button(label, ImVec2(ImGui::GetContentRegionAvail().x, 0)))
                            {
                                toBeErased = v;
                            }
                        }
                        if (toBeErased)
                        {
                            Tool::ToggleHooker(toBeErased->method, 0);
                        }
                        ImGui::EndPopup();
                    }
                }
                else
                {
                    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 0, 0, 255));
                    ImGui::Text("No traced method has been called yet");
                    ImGui::PopStyleColor();
                }
                ImGui::EndTabItem();
            }
        }
        if (tabEnabled[2] && ImGui::BeginTabItem(TR("Strings")))
        {
            Tool::Strings();
            ImGui::EndTabItem();
        }
        if (tabEnabled[3] && ImGui::BeginTabItem(TR("Dumper")))
        {
            Tool::Dumper();
            ImGui::EndTabItem();
        }
        if (tabEnabled[4] && ImGui::BeginTabItem(TR("AI & MCP")))
        {
            static char endpoint[256] = "http://localhost:8000";
            static char model[128] = "";
            static char prompt[1024] = "";
            static char server[256] = "";
            static std::string transcript;
            ImGui::Text("AI Assistant");
            ImGui::InputText("Endpoint", endpoint, sizeof(endpoint));
            ImGui::InputText("Model", model, sizeof(model));
            ImGui::InputTextMultiline("Prompt", prompt, sizeof(prompt), ImVec2(-1, 100));
            if (ImGui::Button("Add to local log"))
                transcript += std::string("You: ") + prompt + "\n";
            ImGui::BeginChild("AIResponse", ImVec2(0, 110), true);
            ImGui::TextWrapped("%s", transcript.c_str());
            ImGui::EndChild();
            ImGui::Separator();
            ImGui::Text("MCP Configuration");
            ImGui::InputText("Server URL / command", server, sizeof(server));
            ImGui::TextDisabled("Disconnected · MCP transport is not configured in this build.");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(TR("Settings")))
        {
            ImGui::Separator();
            ImGui::Text("General / %s", TR("Display"));
            if (ImGui::BeginCombo(TR("Style"), modernThemes[selectedModernTheme]))
            {
                for (int i = 0; i < modernThemes.size(); ++i)
                {
                    bool selected = selectedModernTheme == i;
                    if (ImGui::Selectable(modernThemes[i], selected))
                    {
                        selectedModernTheme = i;
                        ConfigSet("selectedModernTheme", selectedModernTheme);
                        ApplyModernTheme(selectedModernTheme);
                        g_BaseStyle = ImGui::GetStyle();
                        doChangeScale = true;
                    }
                    if (selected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
            auto preview = possibleScale[selectedScale];
            if (ImGui::BeginCombo(TR("Scale"), preview))
            {
                for (int i = 0; i < possibleScale.size(); i++)
                {
                    bool selected = i == selectedScale;
                    if (ImGui::Selectable(possibleScale[i], selected))
                    {
                        selectedScale = i;
                        ConfigSet("selectedScale", selectedScale);
                        doChangeScale = true;
                    }
                    if (selected) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
            const char *languages[] = {"Indonesia", "English", "Tiếng Việt"};
            if (ImGui::BeginCombo(TR("Language"), languages[g_Settings.language]))
            {
                for (int i = 0; i < 3; ++i)
                    if (ImGui::Selectable(languages[i], g_Settings.language == i))
                    {
                        g_Settings.language = i;
                        ConfigSet("language", g_Settings.language);
                    }
                ImGui::EndCombo();
            }
            const char *fpsOptions[] = {"60", "90", "120"};
            if (ImGui::BeginCombo(TR("Max FPS"), fpsOptions[fpsIndex]))
            {
                for (int i = 0; i < 3; ++i)
                    if (ImGui::Selectable(fpsOptions[i], fpsIndex == i))
                    {
                        fpsIndex = i;
                        maxFps = i == 0 ? 60 : (i == 1 ? 90 : 120);
                        ConfigSet("maxFps", maxFps);
                    }
                ImGui::EndCombo();
            }
            ImGui::SameLine();
            if (ImGui::Checkbox(TR("Fullscreen"), &fullScreen))
            {
                if (fullScreen)
                {
                    lastSize = ImGui::GetWindowSize();
                    lastPos = ImGui::GetWindowPos();
                }
                resetWindow = true;
            }
            ImGui::Checkbox("Hide FPS Counter", &hideFpsCounter);
            ImGui::SeparatorText(TR("Tabs"));
            ImGui::Checkbox("Tools", &tabEnabled[0]); ImGui::SameLine();
            ImGui::Checkbox("Tracer", &tabEnabled[1]); ImGui::SameLine();
            ImGui::Checkbox("Strings", &tabEnabled[2]);
            ImGui::Checkbox("Dumper", &tabEnabled[3]); ImGui::SameLine();
            ImGui::Checkbox("AI & MCP", &tabEnabled[4]);
            ImGui::TextDisabled("Settings is always available.");
            ImGui::Checkbox("Enable if keyboard input is not being received", &Keyboard::check);
#ifdef __DEBUG__
            if (ImGui::Checkbox("Show Demo Window", &showDemoWindow))
            {
            }
#endif
            ImGui::Separator();
            ImGui::Text("Info");
            static auto packageName = Il2cpp::getPackageName();
            static auto unityVersion = Il2cpp::getUnityVersion();
            static auto gameVersion = Il2cpp::getGameVersion();
            ImGui::Text("Package: %s", packageName.c_str());
            ImGui::Text("Version: %s", gameVersion.c_str());
            ImGui::Text("Unity: %s", unityVersion.c_str());
#ifdef __aarch64__
            ImGui::Text("Arch: %s", "arm64-v8a");
#else
            ImGui::Text("Arch: %s", "armeabi-v7a");
#endif
            ImGui::Separator();

            // here you can add your telegram id/channel link
           
            if (ImGui::Button("Updates and stuff : https://t.me/CheatCodeRevo", ImVec2(-1, 0)))
            {
                auto Application = Il2cpp::FindClass("UnityEngine.Application");
                auto OpenURL = Application->getMethod("OpenURL", 1);
                if (OpenURL)
                {
                    OpenURL->invoke_static<void>(Il2cpp::NewString(OBFUSCATE("https://t.me/CheatCodeRevo")));
                }
                else
                {
                    Keyboard::Open(OBFUSCATE("https://t.me/CheatCodeRevo"), nullptr);
                }
            }
            ImGui::Separator();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    static bool doCalculate = false;
    if (doCalculate)
    {
        doCalculate = false;
        Tool::CalculateSomething();
    }

    if (doChangeTheme)
    {
        doChangeTheme = false;
        ApplyModernTheme(selectedModernTheme);
        ImGui::GetStyle().WindowTitleAlign = ImVec2(0.5f, 0.5f);
        // Keep the selected theme as the unscaled base for subsequent size changes.
        g_BaseStyle = ImGui::GetStyle();
        doChangeScale = true;
    }

    if (doChangeScale)
    {
        doChangeScale = false;
        float uiScale = scaleFactors[selectedScale];
        ImGui::GetStyle() = g_BaseStyle;
        ImGui::GetStyle().ScaleAllSizes(uiScale);
        ImGui::GetStyle().ScrollbarSize = std::max(14.0f, 16.0f * uiScale);
        ImGui::GetIO().FontGlobalScale = uiScale;
        doCalculate = true;
        if (fullScreen)
            resetWindow = true;
    }

#ifdef __DEBUG__
    if (showDemoWindow)
    {
        ImGui::ShowDemoWindow();
    }
#endif
    ImGui::End();
    Tool::DrawNotifications();
}

static nlohmann::ordered_json gConf;

template <typename T>
void ConfigSet(const char *key, T value)
{
    LOGD(__FUNCTION__);
    gConf[key] = value;
    LOGD("ConfigWrite %s = %s", key, gConf[key].dump().c_str());
    Util::FileWriter fileWriter("tool_conf.json");
    fileWriter.write(gConf.dump(2).c_str());
}

template <typename T>
T ConfigGet(const char *key, T defaultValue)
{
    LOGD(__FUNCTION__);
    if (gConf.contains(key))
    {
        LOGD("ConfigGet %s = %s", key, gConf[key].dump().c_str());
        return gConf[key].get<T>();
    }
    else
    {
        ConfigSet(key, defaultValue);
    }
    return defaultValue;
}

void ConfigInit()
{
    Util::FileReader fileReader("tool_conf.json");
    if (fileReader.exists())
    {
        auto data = fileReader.read();
        try
        {
            gConf = nlohmann::json::parse(data);
            logcatJson(gConf);
        }
        catch (nlohmann::json::exception &e)
        {
            LOGE("ConfigInit error : %s", e.what());
            Util::FileWriter fileWriter("tool_conf.json");
            fileWriter.write("{}");
        }
    }
    else
    {
        Util::FileWriter fileWriter("tool_conf.json");
        fileWriter.write("{}");
    }
}

void on_init()
{
    LOGD(__FUNCTION__);
    while (!isLibraryLoaded(targetLibName))
    {
        sleep(1);
    }

    LOGI("%s has been loaded", (const char *)targetLibName);

    Il2cpp::Init();
    if (!Il2cpp::EnsureAttached())
    {
        LOGE("IL2CPP initialization deferred: current thread could not attach");
        return;
    }

    Keyboard::Init();

    g_DefaultStyle = ImGui::GetStyle();
    g_BaseStyle = g_DefaultStyle;
    ConfigInit();
    selectedScale = ConfigGet<int>("selectedScale", selectedScale);
    if (selectedScale < 0 || selectedScale >= scaleFactors.size())
    {
        selectedScale = 3;
        ConfigSet("selectedScale", selectedScale);
    }
    selectedTheme = ConfigGet<int>("selectedTheme", selectedTheme);
    if (selectedTheme < 0 || selectedTheme >= possibleThemes.size())
    {
        selectedTheme = 0;
        ConfigSet("selectedTheme", selectedTheme);
    }
    selectedModernTheme = ConfigGet<int>("selectedModernTheme", selectedModernTheme);
    if (selectedModernTheme < 0 || selectedModernTheme >= modernThemes.size())
        selectedModernTheme = 0;
    maxFps = ConfigGet<int>("maxFps", maxFps);
    if (maxFps != 60 && maxFps != 90 && maxFps != 120) maxFps = 60;
    fpsIndex = maxFps == 120 ? 2 : (maxFps == 90 ? 1 : 0);
    g_Settings.language = ConfigGet<int>("language", g_Settings.language);
    if (g_Settings.language < 0 || g_Settings.language > 2) g_Settings.language = 0;
    doChangeTheme = true;
    doChangeScale = true;

    LOGD("HOOKING...");

#ifndef LIB_INPUT
    Unity::HookInput();
#endif

    auto *mainAssembly = Il2cpp::GetAssembly("Assembly-CSharp");
    if (!mainAssembly || !(g_Image = mainAssembly->getImage()))
    {
        LOGE("Runtime inspector unavailable: Assembly-CSharp image was not found");
        return;
    }
    auto images = Il2cpp::GetImages();
    if (images.empty())
    {
        LOGE("Runtime inspector unavailable: IL2CPP returned no images");
        return;
    }
    Tool::Init(g_Image, images);

    for (auto image : images)
    {
        for (auto klass : image->getClasses())
        {
            for (auto m : klass->getMethods())
            {
                if (!m->methodPointer)
                    continue;
                g_Methods.emplace_back(m);
            }
        }
    }
    LOGD("%zu methods", g_Methods.size());
    LOGD("SORTING");
    std::sort(g_Methods.begin(), g_Methods.end(),
              [](const auto &a, const auto &b) { return a->methodPointer < b->methodPointer; });
    if (!g_Methods.empty())
    {
        LOGPTR(g_Methods.front()->methodPointer);
        LOGPTR(g_Methods.back()->methodPointer);
    }
    LOGD("SORTED");
    LOGD("HOOKED!");
    runtimeReady = true;
}

// we will run our hacks in a new thread so our while loop doesn't block process main thread
bool useJava = false;
void *hack_thread(void *)
{
    logger::Clear();

    LOGI("pthread created");
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    LOGINT(useJava);
    if (!useJava)
        initModMenu((void *)draw_thread, (void *)on_init);
    return nullptr;
}

extern int glWidth;
extern int glHeight;
extern "C"
{
    JNIEXPORT void JNICALL Java_imgui_il2cpp_tool_NativeMethods_onDrawFrame(JNIEnv *env, jclass clazz)
    {
        internalDrawMenu(glWidth, glHeight);
    }

    JNIEXPORT void JNICALL Java_imgui_il2cpp_tool_NativeMethods_onSurfaceChanged(JNIEnv *env, jclass clazz, jint width,
                                                                                 jint height)
    {
        LOGD(__FUNCTION__);
        static bool once = true;
        if (once)
        {
            // once = false;
            glWidth = width;
            glHeight = height;
            initialScreenSize = ImVec2((float)width, (float)height);
            LOGD("glWidth = %d, glHeight = %d", glWidth, glHeight);
        }
        setupMenu();
    }

    JNIEXPORT void JNICALL Java_imgui_il2cpp_tool_NativeMethods_onSurfaceCreate(JNIEnv *env, jclass clazz)
    {
        LOGD(__FUNCTION__);
        initModMenu((void *)draw_thread, (void *)on_init, useJava);
    }

    JNIEXPORT void JNICALL Java_imgui_il2cpp_tool_NativeMethods_onTouchEvent(JNIEnv *env, jclass clazz, jint action,
                                                                              jfloat x, jint x_orig, jfloat y,
                                                                              jint y_orig)
    {
        handleInputEvent(action, x, y);
    }

    JNIEXPORT void JNICALL Java_imgui_il2cpp_tool_NativeMethods_onSurfaceCreated(JNIEnv *env, jclass clazz, jobject surface)
    {
        if (surface) {
            ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
            setNativeWindow(window);
        } else {
            setNativeWindow(nullptr);
        }
    }

    JNIEXPORT jstring JNICALL Java_imgui_il2cpp_tool_NativeMethods_getWindowRect(JNIEnv *env, jclass clazz)
    {
        return env->NewStringUTF(Tool::GetWindowRect().c_str());
    }
}
__attribute__((constructor)) void lib_main()
{
    // Create a new thread so it does not block the main thread, means the game would not freeze
    pthread_t ptid;
    pthread_create(&ptid, nullptr, hack_thread, nullptr);
}

JavaVM *g_vm = nullptr;
JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, [[maybe_unused]] void *reserved)
{
    g_vm = vm;
    JNIEnv *env;
    vm->GetEnv((void **)&env, JNI_VERSION_1_6);
    if (env->FindClass("imgui/il2cpp/tool/NativeMethods") == nullptr)
    {
        LOGE("Could not find class imgui/il2cpp/tool/NativeMethods");
        env->ExceptionClear();
    }
    else
    {
        useJava = true;
    }

    return JNI_VERSION_1_6;
}
