#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <imgui-cocos.hpp>
#include <filesystem>
#include <string>
#include "menu.hpp"

using namespace geode::prelude;

void toggleModMenu() {
    auto& gui = ImGuiCocos::get();
    gui.toggle();

    if (gui.isVisible()) {
        PlatformToolbox::showCursor();
        return;
    }
    // hide the cursor again if we are in the middle of a level
    auto play = PlayLayer::get();
    if (play && !play->m_isPaused && !GameManager::get()->getGameVariable("0024"))
        PlatformToolbox::hideCursor();
}

static void setupStyle() {
    static std::string ini = [] {
        auto u8 = (Mod::get()->getSaveDir() / "windows.ini").u8string();
        return std::string(u8.begin(), u8.end());
    }();
    auto& io = ImGui::GetIO();
    io.IniFilename = ini.c_str();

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
    ImGui::SetNextWindowPos({ 10.f + column * 235.f, 10.f }, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({ 225.f, 0.f }, ImGuiCond_FirstUseEver);
    ImGui::Begin(COLUMNS[column], nullptr, ImGuiWindowFlags_AlwaysAutoResize);

    for (auto const& f : FEATURES) {
        if (f.column != column) continue;
        bool value = enabled(f.key);
        if (ImGui::Checkbox(f.name, &value))
            Mod::get()->setSavedValue<bool>(f.key, value);
    }

    if (column == 0) {
        float speed = static_cast<float>(practiceSpeed());
        ImGui::Text("Скорость в практике");
        ImGui::SetNextItemWidth(200.f);
        if (ImGui::SliderFloat("##speed", &speed, .1f, 6.f, "%.1fx"))
            Mod::get()->setSavedValue<double>("speed", speed);
        if (ImGui::Button("Сбросить скорость"))
            Mod::get()->setSavedValue<double>("speed", 1.0);
    }
    ImGui::End();
}

$on_mod(Loaded) {
    ImGuiCocos::get().setup(setupStyle).draw([] {
        for (int i = 0; i < static_cast<int>(std::size(COLUMNS)); i++)
            drawColumn(i);
    });
    ImGuiCocos::get().setVisible(false);

    listenForKeybindSettingPresses("toggle-menu", [](Keybind const&, bool down, bool repeat, double) {
        if (down && !repeat) toggleModMenu();
    });
}
