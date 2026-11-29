#pragma once
#include <string>
#include <unordered_map>

class Localization
{
public:
    static const char *Get(const std::string &key, int lang)
    {
        static const std::unordered_map<std::string, std::pair<std::string, std::string>> dict = {
            {"TITLE", {"3D PARKOUR C++", "3D ПАРКУР C++"}},
            {"BEST_SCORE", {"Best Score: %d", "Лучший счёт: %d"}},
            {"PLAY", {"PLAY", "ИГРАТЬ"}},
            {"SETTINGS", {"SETTINGS", "НАСТРОЙКИ"}},
            {"EXIT", {"EXIT", "ВЫХОД"}},
            {"SENSITIVITY", {"Mouse Sensitivity: %.4f", "Чувствительность мыши: %.4f"}},
            {"FOV", {"Field of View (FOV): %.0f", "Угол обзора (FOV): %.0f"}},
            {"MSAA_ON", {"Anti-Aliasing (MSAA 4x): ON*", "Сглаживание (MSAA 4x): ВКЛ*"}},
            {"MSAA_OFF", {"Anti-Aliasing (MSAA 4x): OFF*", "Сглаживание (MSAA 4x): ВЫКЛ*"}},
            {"MSAA_HINT", {"*MSAA takes effect after restart", "*Сглаживание применится после перезапуска"}},
            {"VSYNC_ON", {"V-Sync: ON", "Вертикальная синхр. (V-Sync): ВКЛ"}},
            {"VSYNC_OFF", {"V-Sync: OFF (Uncapped FPS)", "Вертикальная синхр.: ВЫКЛ (Макс. FPS)"}},
            {"LANGUAGE", {"Language: ENGLISH", "Язык: РУССКИЙ"}},
            {"RESET_SCORE", {"RESET BEST SCORE", "СБРОСИТЬ РЕКОРД"}},
            {"SAVE_BACK", {"SAVE & BACK", "СОХРАНИТЬ И НАЗАД"}},
            {"SCORE_HUD", {"Score: %d  |  Best: %d", "Счёт: %d  |  Рекорд: %d"}},
            {"DIFFICULTY", {"Difficulty: %d%%", "Сложность: %d%%"}},
            {"STAMINA", {"STAMINA", "ВЫНОСЛИВОСТЬ"}},
            {"CONTROLS", {"WASD - Move | Shift - Sprint | Ctrl/C - Slide | Space - Jump | ESC - Pause", "WASD - Ходьба | Shift - Бег | Ctrl/C - Подкат | Пробел - Прыжок | ESC - Пауза"}},
            {"PAUSED", {"PAUSED", "ПАУЗА"}},
            {"RESUME", {"RESUME", "ПРОДОЛЖИТЬ"}},
            {"RESTART", {"RESTART", "ЗАНОВО"}},
            {"MAIN_MENU", {"MAIN MENU", "ГЛАВНОЕ МЕНЮ"}},
            {"GAME_OVER", {"YOU FELL!", "ВЫ ПОГИБЛИ!"}},
            {"TRY_AGAIN", {"TRY AGAIN (Space)", "ЕЩЁ РАЗ (Пробел)"}}};

        auto it = dict.find(key);
        if (it == dict.end())
            return key.c_str();
        return (lang == 1) ? it->second.second.c_str() : it->second.first.c_str();
    }
};