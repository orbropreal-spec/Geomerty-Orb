#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <imgui-cocos.hpp>
#include <algorithm>
#include <filesystem>
#include <string>
#include "menu.hpp"

using namespace geode::prelude;

static bool s_open = false;
static float s_anim = 0.f;

void toggleModMenu() {
    auto& gui = ImGuiCocos::get();
    s_open = !s_open;

    if (s_open) {
        gui.setVisible(true);
        PlatformToolbox::showCursor();
        return;
    }
    // hide the cursor again if we are in the middle of a level
    auto play = PlayLayer::get();
    if (play && !play->m_isPaused && !GameManager::get()->getGameVariable("0024"))
        PlatformToolbox::hideCursor();
}

static void setupStyle() {
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;

    // the default ImGui font has no Cyrillic
    std::error_code ec;
    if (std::filesystem::exists("C:/Windows/Fonts/segoeui.ttf", ec))
        io.FontDefault = io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/segoeui.ttf", 17.f);

    auto& style = ImGui::GetStyle();
    style.WindowRounding = 0.f;
    style.FrameRounding = 2.f;
    style.WindowTitleAlign = { .5f, .5f };
    ImVec4 accent = { .12f, .55f, .36f, 1.f };
    style.Colors[ImGuiCol_TitleBg] = accent;
    style.Colors[ImGuiCol_TitleBgActive] = accent;
    style.Colors[ImGuiCol_TitleBgCollapsed] = accent;
    style.Colors[ImGuiCol_CheckMark] = { .3f, .95f, .6f, 1.f };
    style.Colors[ImGuiCol_WindowBg] = { .09f, .09f, .1f, .95f };
}

static void drawColumn(int column) {
    static ImVec2 positions[std::size(COLUMNS)];
    static bool placed[std::size(COLUMNS)] = {};
    if (!placed[column]) {
        int perRow = std::max(1, static_cast<int>(ImGui::GetIO().DisplaySize.x / 250.f));
        positions[column] = { 10.f + (column % perRow) * 250.f, 10.f + (column / perRow) * 360.f };
        placed[column] = true;
    }

    // each window starts a bit later than the previous one
    float t = std::clamp(s_anim * 1.6f - column * .1f, 0.f, 1.f);
    float ease = 1.f - (1.f - t) * (1.f - t) * (1.f - t);
    bool moving = s_anim < 1.f;

    ImGui::SetNextWindowPos(
        { positions[column].x, positions[column].y - (1.f - ease) * 60.f },
        moving ? ImGuiCond_Always : ImGuiCond_FirstUseEver
    );
    ImGui::SetNextWindowSize({ 240.f, 0.f }, ImGuiCond_FirstUseEver);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ease);
    ImGui::Begin(COLUMNS[column], nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    if (!moving) positions[column] = ImGui::GetWindowPos();

    for (auto const& f : FEATURES) {
        if (f.column != column) continue;
        bool value = enabled(f.key);
        if (ImGui::Checkbox(f.name, &value))
            Mod::get()->setSavedValue<bool>(f.key, value);
    }

    if (column == 0) {
        float speed = static_cast<float>(gameSpeed());
        ImGui::Text("Скорость игры");
        ImGui::SetNextItemWidth(200.f);
        if (ImGui::SliderFloat("##speed", &speed, .1f, 6.f, "%.1fx"))
            Mod::get()->setSavedValue<double>("speed", speed);
        if (ImGui::Button("Сбросить скорость"))
            Mod::get()->setSavedValue<double>("speed", 1.0);
    }
    if (column == 2) {
        float size = static_cast<float>(hudValue("hud-size", .3));
        ImGui::SetNextItemWidth(130.f);
        if (ImGui::SliderFloat("Размер", &size, .15f, .8f, "%.2f"))
            Mod::get()->setSavedValue<double>("hud-size", size);

        float alpha = static_cast<float>(hudValue("hud-alpha", .7));
        ImGui::SetNextItemWidth(130.f);
        if (ImGui::SliderFloat("Яркость", &alpha, .1f, 1.f, "%.2f"))
            Mod::get()->setSavedValue<double>("hud-alpha", alpha);

        int corner = static_cast<int>(hudValue("hud-corner", 0));
        ImGui::SetNextItemWidth(130.f);
        if (ImGui::Combo("Угол", &corner, "Сверху слева\0Сверху справа\0Снизу слева\0Снизу справа\0"))
            Mod::get()->setSavedValue<double>("hud-corner", corner);
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

$on_mod(Loaded) {
    ImGuiCocos::get().setup(setupStyle).draw([] {
        float step = ImGui::GetIO().DeltaTime * 4.f;
        s_anim = std::clamp(s_anim + (s_open ? step : -step), 0.f, 1.f);
        if (!s_open && s_anim == 0.f) {
            ImGuiCocos::get().setVisible(false);
            return;
        }
        for (int i = 0; i < static_cast<int>(std::size(COLUMNS)); i++)
            drawColumn(i);
    });
    ImGuiCocos::get().setVisible(false);

    listenForKeybindSettingPresses("toggle-menu", [](Keybind const&, bool down, bool repeat, double) {
        if (down && !repeat) toggleModMenu();
    });
}
