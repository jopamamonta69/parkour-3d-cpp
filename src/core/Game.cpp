#include "core/Game.hpp"
#include "raymath.h"
#include <cmath>
#include <vector>

Game::Game()
    : player_({ 0.0f, 1.0f, 4.0f })
{
    InitWindow(1280, 720, "3D Parkour C++");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    LoadCustomFont();

    saveData_ = SaveSystem::Load();
    ApplySettings();
    player_.ApplyCameraTo(camera_);
}

Game::~Game() {
    SaveSystem::Save(saveData_);
    if (hasCustomFont_) {
        UnloadFont(font_);
    }
    CloseWindow();
}

void Game::LoadCustomFont() {
    const char* fontPath = "assets/fonts/game_font.ttf";
    if (!FileExists(fontPath)) {
        font_ = GetFontDefault();
        hasCustomFont_ = false;
        return;
    }

    std::vector<int> codepoints;
    for (int i = 32; i <= 126; ++i) {
        codepoints.push_back(i);
    }
    for (int i = 0x0400; i <= 0x04FF; ++i) {
        codepoints.push_back(i);
    }

    font_ = LoadFontEx(fontPath, 64, codepoints.data(), static_cast<int>(codepoints.size()));
    SetTextureFilter(font_.texture, TEXTURE_FILTER_BILINEAR);
    hasCustomFont_ = true;
}

void Game::DrawUiText(const char* text, int x, int y, int fontSize, Color color) const {
    float spacing = hasCustomFont_ ? 1.5f : 2.0f;
    DrawTextEx(font_, text, { static_cast<float>(x), static_cast<float>(y) }, static_cast<float>(fontSize), spacing, color);
}

void Game::DrawCenteredText(const char* text, int y, int fontSize, Color color) const {
    float spacing = hasCustomFont_ ? 1.5f : 2.0f;
    Vector2 size = MeasureTextEx(font_, text, static_cast<float>(fontSize), spacing);
    int x = static_cast<int>((GetScreenWidth() - size.x) * 0.5f);
    DrawTextEx(font_, text, { static_cast<float>(x), static_cast<float>(y) }, static_cast<float>(fontSize), spacing, color);
}

void Game::ApplySettings() {
    player_.SetMouseSensitivity(saveData_.mouseSensitivity);
    player_.SetFov(saveData_.fov);
    camera_.fovy = saveData_.fov;
}

void Game::Run() {
    while (!WindowShouldClose() && !shouldExit_) {
        float dt = GetFrameTime();
        if (dt > 0.05f) dt = 0.05f;

        Update(dt);
        Draw();
    }
}

void Game::ChangeState(GameState newState) {
    previousState_ = state_;
    state_ = newState;
    if (state_ == GameState::Playing) {
        DisableCursor();
        player_.IgnoreNextMouseMove();
    } else {
        EnableCursor();
    }
}

void Game::StartNewRun() {
    player_.Reset();
    generator_.Reset();
    score_ = 0;
    ChangeState(GameState::Playing);
}
void Game::Update(float dt) {
    switch (state_) {
        case GameState::MainMenu: UpdateMainMenu();   break;
        case GameState::Settings: UpdateSettings();   break;
        case GameState::Playing:  UpdatePlaying(dt);  break;
        case GameState::Paused:   UpdatePaused();     break;
        case GameState::GameOver: UpdateGameOver();   break;
    }
}

void Game::Draw() {
    BeginDrawing();
    ClearBackground(SKYBLUE);

    BeginMode3D(camera_);
        for (const auto& p : generator_.GetPlatforms()) {
            p.Draw();
        }
    EndMode3D();

    switch (state_) {
        case GameState::MainMenu: DrawMainMenu(); break;
        case GameState::Settings: DrawSettings(); break;
        case GameState::Playing:  DrawPlaying();  break;
        case GameState::Paused:   DrawPaused();   break;
        case GameState::GameOver: DrawGameOver(); break;
    }

    EndDrawing();
}

void Game::UpdateMainMenu() {
    float t = static_cast<float>(GetTime()) * 0.4f;
    camera_.position = { std::sin(t) * 10.0f, 5.0f, std::cos(t) * 10.0f };
    camera_.target   = { 0.0f, 1.0f, -8.0f };
}

void Game::DrawMainMenu() {
    int lang = saveData_.language;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.45f));

    DrawCenteredText(Localization::Get("TITLE", lang), 110, 60, WHITE);

    if (saveData_.bestScore > 0) {
        const char* bestTxt = TextFormat(Localization::Get("BEST_SCORE", lang), saveData_.bestScore);
        DrawCenteredText(bestTxt, 185, 28, GOLD);
    }

    float btnW = 300.0f;
    float btnH = 55.0f;
    float centerX = (GetScreenWidth() - btnW) / 2.0f;

    if (DrawButton({ centerX, 260, btnW, btnH }, Localization::Get("PLAY", lang))) {
        StartNewRun();
    }
    if (DrawButton({ centerX, 335, btnW, btnH }, Localization::Get("SETTINGS", lang))) {
        ChangeState(GameState::Settings);
    }
    if (DrawButton({ centerX, 410, btnW, btnH }, Localization::Get("EXIT", lang))) {
        shouldExit_ = true;
    }
}

void Game::UpdateSettings() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        SaveSystem::Save(saveData_);
        ChangeState(previousState_);
    }
}

void Game::DrawSettings() {
    int lang = saveData_.language;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.7f));

    DrawCenteredText(Localization::Get("SETTINGS", lang), 85, 50, WHITE);

    float panelW = 460.0f;
    float centerX = (GetScreenWidth() - panelW) / 2.0f;

    saveData_.mouseSensitivity = DrawSlider(
        { centerX, 200, panelW, 24 },
        TextFormat(Localization::Get("SENSITIVITY", lang), saveData_.mouseSensitivity),
        saveData_.mouseSensitivity, 0.0005f, 0.0080f
    );

    saveData_.fov = DrawSlider(
        { centerX, 290, panelW, 24 },
        TextFormat(Localization::Get("FOV", lang), saveData_.fov),
        saveData_.fov, 60.0f, 110.0f
    );

    ApplySettings();

    if (DrawButton({ centerX, 360, panelW, 50 }, Localization::Get("LANGUAGE", lang), 22)) {
        saveData_.language = (saveData_.language == 0) ? 1 : 0;
    }

    if (DrawButton({ centerX, 430, panelW, 50 }, Localization::Get("RESET_SCORE", lang), 22)) {
        saveData_.bestScore = 0;
        SaveSystem::Save(saveData_);
    }

    if (DrawButton({ centerX, 515, panelW, 55 }, Localization::Get("SAVE_BACK", lang), 24)) {
        SaveSystem::Save(saveData_);
        ChangeState(previousState_);
    }
}
void Game::UpdatePlaying(float dt) {
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) {
        ChangeState(GameState::Paused);
        return;
    }

    if (IsKeyPressed(KEY_R)) {
        StartNewRun();
        return;
    }

    generator_.Update(player_.GetPosition().z);
    auto platforms = generator_.GetPlatforms();

    player_.Update(dt, platforms);
    player_.ApplyCameraTo(camera_);

    score_ = generator_.GetPassedBlocks(player_.GetPosition().z);
    if (score_ > saveData_.bestScore) {
        saveData_.bestScore = score_;
    }

    if (player_.IsOutOfBounds(generator_.GetDeathY())) {
        SaveSystem::Save(saveData_);
        ChangeState(GameState::GameOver);
    }
}

void Game::DrawPlaying() const {
    int lang = saveData_.language;
    int diffPercent = static_cast<int>(generator_.GetCurrentDifficulty() * 100.0f);

    DrawFPS(10, 10);
    DrawUiText(TextFormat(Localization::Get("SCORE_HUD", lang), score_, saveData_.bestScore), 10, 38, 26, DARKBLUE);
    DrawUiText(TextFormat(Localization::Get("DIFFICULTY", lang), diffPercent), 10, 70, 22, MAROON);
    DrawUiText(Localization::Get("CONTROLS", lang), 10, 685, 22, DARKGRAY);
}

void Game::UpdatePaused() {
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) {
        ChangeState(GameState::Playing);
    }
}

void Game::DrawPaused() {
    int lang = saveData_.language;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.55f));

    DrawCenteredText(Localization::Get("PAUSED", lang), 130, 50, WHITE);

    float btnW = 300.0f;
    float btnH = 55.0f;
    float centerX = (GetScreenWidth() - btnW) / 2.0f;

    if (DrawButton({ centerX, 230, btnW, btnH }, Localization::Get("RESUME", lang))) {
        ChangeState(GameState::Playing);
    }
    if (DrawButton({ centerX, 305, btnW, btnH }, Localization::Get("SETTINGS", lang))) {
        ChangeState(GameState::Settings);
    }
    if (DrawButton({ centerX, 380, btnW, btnH }, Localization::Get("RESTART", lang))) {
        StartNewRun();
    }
    if (DrawButton({ centerX, 455, btnW, btnH }, Localization::Get("MAIN_MENU", lang))) {
        SaveSystem::Save(saveData_);
        ChangeState(GameState::MainMenu);
    }
}

void Game::UpdateGameOver() {
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_R)) {
        StartNewRun();
    }
}

void Game::DrawGameOver() {
    int lang = saveData_.language;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(MAROON, 0.45f));

    DrawCenteredText(Localization::Get("GAME_OVER", lang), 150, 56, WHITE);

    const char* scoreTxt = TextFormat(Localization::Get("SCORE_HUD", lang), score_, saveData_.bestScore);
    DrawCenteredText(scoreTxt, 225, 30, GOLD);

    float btnW = 300.0f;
    float btnH = 55.0f;
    float centerX = (GetScreenWidth() - btnW) / 2.0f;

    if (DrawButton({ centerX, 300, btnW, btnH }, Localization::Get("TRY_AGAIN", lang))) {
        StartNewRun();
    }
    if (DrawButton({ centerX, 375, btnW, btnH }, Localization::Get("MAIN_MENU", lang))) {
        ChangeState(GameState::MainMenu);
    }
}

bool Game::DrawButton(Rectangle bounds, const char* text, int fontSize) const {
    Vector2 mouse = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mouse, bounds);

    Color bgColor = hovered ? DARKBLUE : Fade(BLACK, 0.75f);
    Color borderColor = hovered ? GOLD : WHITE;

    DrawRectangleRec(bounds, bgColor);
    DrawRectangleLinesEx(bounds, 2.0f, borderColor);

    float spacing = hasCustomFont_ ? 1.5f : 2.0f;
    Vector2 textSize = MeasureTextEx(font_, text, static_cast<float>(fontSize), spacing);
    int textX = static_cast<int>(bounds.x + (bounds.width - textSize.x) * 0.5f);
    int textY = static_cast<int>(bounds.y + (bounds.height - textSize.y) * 0.5f);
    DrawUiText(text, textX, textY, fontSize, WHITE);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

float Game::DrawSlider(Rectangle bounds, const char* label, float value, float minVal, float maxVal) const {
    DrawUiText(label, static_cast<int>(bounds.x), static_cast<int>(bounds.y - 30), 22, WHITE);

    DrawRectangleRec(bounds, DARKGRAY);
    DrawRectangleLinesEx(bounds, 2.0f, WHITE);

    float ratio = Clamp((value - minVal) / (maxVal - minVal), 0.0f, 1.0f);
    DrawRectangle(
        static_cast<int>(bounds.x),
        static_cast<int>(bounds.y),
        static_cast<int>(bounds.width * ratio),
        static_cast<int>(bounds.height),
        GOLD
    );

    Vector2 mouse = GetMousePosition();
    Rectangle hitBox = { bounds.x - 10, bounds.y - 8, bounds.width + 20, bounds.height + 16 };
    if (CheckCollisionPointRec(mouse, hitBox) && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        float newRatio = Clamp((mouse.x - bounds.x) / bounds.width, 0.0f, 1.0f);
        value = Lerp(minVal, maxVal, newRatio);
    }

    return value;
}