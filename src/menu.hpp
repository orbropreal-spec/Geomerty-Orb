#pragma once
#include <Geode/Geode.hpp>
#include <string_view>

struct Feature {
    int column;
    char const* key;
    char const* name;
    bool def;
};

inline constexpr char const* COLUMNS[] = { "Игра", "Визуал", "Информация", "Редактор", "Эффекты", "Интерфейс" };

inline constexpr Feature FEATURES[] = {
    { 0, "noclip", "Noclip", false },
    { 0, "inf-jump", "Бесконечный прыжок", false },
    { 0, "hitboxes", "Хитбоксы", false },
    { 0, "safe-mode", "Safe Mode (не сохранять)", false },
    { 0, "confirm-exit", "Подтверждать выход", false },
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
    { 4, "no-trail", "Без следа", false },
    { 4, "no-mirror", "Без анимации зеркала", false },
    { 4, "no-spawn", "Без эффекта появления", false },
    { 4, "no-spider", "Без эффекта паука", false },
    { 4, "no-lightning", "Без молний", false },
    { 4, "no-newbest", "Без окна New Best", false },
    { 2, "timer", "Время попытки", false },
    { 2, "session-time", "Время на уровне", false },
    { 2, "clock", "Часы", false },
    { 2, "jumps", "Прыжки", false },
    { 2, "best", "Лучший процент", false },
    { 2, "level-name", "Название уровня", false },
    { 4, "no-orb-circle", "Без кругов у орбов", false },
    { 4, "no-player-circle", "Без кругов у игрока", false },
    { 4, "no-bump", "Без эффекта батутов", false },
    { 5, "no-pause-btn", "Скрыть кнопку паузы", false },
    { 5, "no-progress-bar", "Скрыть полосу прогресса", false },
    { 5, "no-game-percent", "Скрыть проценты игры", false },
};

inline bool enabled(char const* key) {
    for (auto const& f : FEATURES) {
        if (std::string_view(f.key) == key)
            return geode::Mod::get()->getSavedValue<bool>(f.key, f.def);
    }
    return false;
}

inline double gameSpeed() {
    return geode::Mod::get()->getSavedValue<double>("speed", 1.0);
}

inline double hudValue(char const* key, double def) {
    return geode::Mod::get()->getSavedValue<double>(key, def);
}

void toggleModMenu();
