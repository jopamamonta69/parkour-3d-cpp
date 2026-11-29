#pragma once
#include "raylib.h"
#include "entities/Player.hpp"
#include "world/LevelGenerator.hpp"
#include "core/SaveSystem.hpp"
#include "core/Localization.hpp"

enum class GameState {
    MainMenu,
    Settings,
    Playing,
    Paused,
    GameOver
};

class Game {
public:
    Game();
    ~Game();

    void Run();

private:
    GameState state_ = GameState::MainMenu;
    GameState previousState_ = GameState::MainMenu;
    bool shouldExit_ = false;

    Font font_{};
    bool hasCustomFont_ = false;

    Texture2D blockTex_{};
    Model cubeModel_{};

    Camera3D camera_{};
    Player player_;
    LevelGenerator generator_;
    SaveData saveData_;

    int score_ = 0;

    void LoadCustomFont();
    void InitTextures();
    void DrawUiText(const char* text, int x, int y, int fontSize, Color color) const;
    void DrawCenteredText(const char* text, int y, int fontSize, Color color) const;

    void Update(float dt);
    void Draw();

    void UpdateMainMenu();
    void DrawMainMenu();

    void UpdateSettings();
    void DrawSettings();

    void UpdatePlaying(float dt);
    void DrawPlaying() const;

    void UpdatePaused();
    void DrawPaused();

    void UpdateGameOver();
    void DrawGameOver();

    void StartNewRun();
    void ChangeState(GameState newState);
    void ApplySettings();

    bool DrawButton(Rectangle bounds, const char* text, int fontSize = 24) const;
    float DrawSlider(Rectangle bounds, const char* label, float value, float minVal, float maxVal) const;
};