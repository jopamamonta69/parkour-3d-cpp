#pragma once
#include <string>
#include <unordered_map>

class Localization {
public:
    static const char* Get(const std::string& key, int lang) {
        // lang: 0 = EN, 1 = RU
        static const std::unordered_map<std::string, std::pair<std::string, std::string>> dict = {
            { "TITLE",        { "3D PARKOUR C++",       "3D ПАРКУР C++" } },
            { "BEST_SCORE",   { "Best Score: %d",       "Лучший счёт: %d" } },
            { "PLAY",         { "PLAY",                 "ИГРАТЬ" } },
            { "SETTINGS",     { "SETTINGS",             "НАСТРОЙКИ" } },
            { "EXIT",         { "EXIT",                 "ВЫХОД" } },
            { "SENSITIVITY",  { "Mouse Sensitivity: %.4f", "Чувствительность мыши: %.4f" } },
            { "FOV",          { "Field of View (FOV): %.0f", "Угол обзора (FOV): %.0f" } },
            { "LANGUAGE",     { "Language: ENGLISH",    "Язык: РУССКИЙ" } },
            { "RESET_SCORE",  { "RESET BEST SCORE",     "СБРОСИТЬ РЕКОРД" } },
            { "SAVE_BACK",    { "SAVE & BACK",          "СОХРАНИТЬ И НАЗАД" } },
            { "SCORE_HUD",    { "Score: %d  |  Best: %d", "Счёт: %d  |  Рекорд: %d" } },
            { "DIFFICULTY",   { "Difficulty: %d%%",     "Сложность: %d%%" } },
            { "CONTROLS",     { "WASD - Move | Space - Jump | R - Restart | ESC - Pause",
                                "WASD - Ходьба | Пробел - Прыжок | R - Рестарт | ESC - Пауза" } },
            { "PAUSED",       { "PAUSED",               "ПАУЗА" } },
            { "RESUME",       { "RESUME",               "ПРОДОЛЖИТЬ" } },
            { "RESTART",      { "RESTART",              "ЗАНОВО" } },
            { "MAIN_MENU",    { "MAIN MENU",            "ГЛАВНОЕ МЕНЮ" } },
            { "GAME_OVER",    { "YOU FELL!",            "ВЫ УПАЛИ!" } },
            { "TRY_AGAIN",    { "TRY AGAIN (Space)",    "ЕЩЁ РАЗ (Пробел)" } }
        };

        auto it = dict.find(key);
        if (it == dict.end()) return key.c_str();
        return (lang == 1) ? it->second.second.c_str() : it->second.first.c_str();
    }
};