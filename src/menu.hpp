#pragma once
#include <Geode/Geode.hpp>
#include <string_view>

struct Feature {
    int column;
    char const* key;
    char const* name;
    bool def;
};

inline constexpr char const* COLUMNS[] = { "Игра", "Визуал", "Информация", "Редактор" };

inline constexpr Feature FEATURES[] = {
    { 0, "noclip", "Noclip (практика)", false },
    { 1, "no-shader", "Без шейдеров", false },
    { 1, "no-shake", "Без тряски экрана", false },
    { 1, "no-death", "Без эффекта смерти", false },
    { 1, "no-attempt", "Скрыть Attempt", false },
    { 1, "ldm", "Low Detail без ключей", false },
    { 2, "percent", "Проценты 0.00", true },
    { 2, "fps", "Счётчик FPS", false },
    { 2, "cps", "Счётчик CPS", false },
    { 2, "attempts", "Попытки за сессию", false },
    { 2, "rainbow", "Радужный HUD", false },
    { 3, "counter", "Счётчик объектов", true },
};

inline bool enabled(char const* key) {
    for (auto const& f : FEATURES) {
        if (std::string_view(f.key) == key)
            return geode::Mod::get()->getSavedValue<bool>(f.key, f.def);
    }
    return false;
}

inline double practiceSpeed() {
    return geode::Mod::get()->getSavedValue<double>("speed", 1.0);
}

void toggleModMenu();
