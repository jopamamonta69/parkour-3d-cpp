#include "core/Game.hpp"
#include "raymath.h"
#include <cmath>
#include <vector>

Game::Game()
    : player_({0.0f, 1.0f, 4.0f})
{
    // Загружаем настройки ДО InitWindow, чтобы применить флаг сглаживания MSAA 4x
    saveData_ = SaveSystem::Load();
    if (saveData_.msaa == 1)
    {
        SetConfigFlags(FLAG_MSAA_4X_HINT);
    }

    InitWindow(1280, 720, "3D Parkour C++");
    SetExitKey(KEY_NULL);

    LoadCustomFont();
    InitTextures();
    ApplySettings();
    player_.ApplyCameraTo(camera_);
}

Game::~Game()
{
    SaveSystem::Save(saveData_);
    UnloadModel(cubeModel_);
    UnloadTexture(blockTex_);
    if (hasCustomFont_)
    {
        UnloadFont(font_);
    }
    CloseWindow();
}

void Game::InitTextures()
{
    // Генерируем процедурную сетку 256x256 (в стиле Mirror's Edge / Portal)
    Image checkedImg = GenImageChecked(256, 256, 32, 32, WHITE, Color{210, 215, 225, 255});
    blockTex_ = LoadTextureFromImage(checkedImg);
    UnloadImage(checkedImg);

    SetTextureFilter(blockTex_, TEXTURE_FILTER_TRILINEAR);
    GenTextureMipmaps(&blockTex_);

    // Создаём 3D-модель куба и натягиваем на неё текстуру
    Mesh cubeMesh = GenMeshCube(1.0f, 1.0f, 1.0f);
    cubeModel_ = LoadModelFromMesh(cubeMesh);
    cubeModel_.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = blockTex_;
}

void Game::LoadCustomFont()
{
    const char *fontPath = "assets/fonts/game_font.ttf";
    if (!FileExists(fontPath))
    {
        font_ = GetFontDefault();
        hasCustomFont_ = false;
        return;
    }

    std::vector<int> codepoints;
    for (int i = 32; i <= 126; ++i)
    {
        codepoints.push_back(i);
    }
    for (int i = 0x0400; i <= 0x04FF; ++i)
    {
        codepoints.push_back(i);
    }

    font_ = LoadFontEx(fontPath, 64, codepoints.data(), static_cast<int>(codepoints.size()));
    SetTextureFilter(font_.texture, TEXTURE_FILTER_BILINEAR);
    hasCustomFont_ = true;
}

void Game::DrawUiText(const char *text, int x, int y, int fontSize, Color color) const
{
    float spacing = hasCustomFont_ ? 1.5f : 2.0f;
    DrawTextEx(font_, text, {static_cast<float>(x), static_cast<float>(y)}, static_cast<float>(fontSize), spacing, color);
}

void Game::DrawCenteredText(const char *text, int y, int fontSize, Color color) const
{
    float spacing = hasCustomFont_ ? 1.5f : 2.0f;
    Vector2 size = MeasureTextEx(font_, text, static_cast<float>(fontSize), spacing);
    int x = static_cast<int>((GetScreenWidth() - size.x) * 0.5f);
    DrawTextEx(font_, text, {static_cast<float>(x), static_cast<float>(y)}, static_cast<float>(fontSize), spacing, color);
}

void Game::ApplySettings()
{
    player_.SetMouseSensitivity(saveData_.mouseSensitivity);
    player_.SetFov(saveData_.fov);
    camera_.fovy = saveData_.fov;

    if (saveData_.vsync == 1)
    {
        SetWindowState(FLAG_VSYNC_HINT);
        SetTargetFPS(60);
    }
    else
    {
        ClearWindowState(FLAG_VSYNC_HINT);
        SetTargetFPS(0); // Разблокированный FPS
    }
}

void Game::Run()
{
    while (!WindowShouldClose() && !shouldExit_)
    {
        float dt = GetFrameTime();
        if (dt > 0.05f)
            dt = 0.05f;

        Update(dt);
        Draw();
    }
}

void Game::ChangeState(GameState newState)
{
    previousState_ = state_;
    state_ = newState;
    if (state_ == GameState::Playing)
    {
        DisableCursor();
        player_.IgnoreNextMouseMove();
    }
    else
    {
        EnableCursor();
    }
}

void Game::StartNewRun()
{
    player_.Reset();
    generator_.Reset();
    score_ = 0;
    ChangeState(GameState::Playing);
}
void Game::Update(float dt)
{
    switch (state_)
    {
    case GameState::MainMenu:
        UpdateMainMenu();
        break;
    case GameState::Settings:
        UpdateSettings();
        break;
    case GameState::Playing:
        UpdatePlaying(dt);
        break;
    case GameState::Paused:
        UpdatePaused();
        break;
    case GameState::GameOver:
        UpdateGameOver();
        break;
    }
}

void Game::Draw()
{
    BeginDrawing();
    ClearBackground(SKYBLUE);

    BeginMode3D(camera_);
    for (const auto &p : generator_.GetPlatforms())
    {
        p.Draw(cubeModel_);
    }
    EndMode3D();

    switch (state_)
    {
    case GameState::MainMenu:
        DrawMainMenu();
        break;
    case GameState::Settings:
        DrawSettings();
        break;
    case GameState::Playing:
        DrawPlaying();
        break;
    case GameState::Paused:
        DrawPaused();
        break;
    case GameState::GameOver:
        DrawGameOver();
        break;
    }

    EndDrawing();
}

void Game::UpdateMainMenu()
{
    float t = static_cast<float>(GetTime()) * 0.4f;
    camera_.position = {std::sin(t) * 10.0f, 5.0f, std::cos(t) * 10.0f};
    camera_.target = {0.0f, 1.0f, -8.0f};
}

void Game::DrawMainMenu()
{
    int lang = saveData_.language;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.45f));

    DrawCenteredText(Localization::Get("TITLE", lang), 110, 60, WHITE);

    if (saveData_.bestScore > 0)
    {
        const char *bestTxt = TextFormat(Localization::Get("BEST_SCORE", lang), saveData_.bestScore);
        DrawCenteredText(bestTxt, 185, 28, GOLD);
    }

    float btnW = 300.0f;
    float btnH = 55.0f;
    float centerX = (GetScreenWidth() - btnW) / 2.0f;

    if (DrawButton({centerX, 260, btnW, btnH}, Localization::Get("PLAY", lang)))
    {
        StartNewRun();
    }
    if (DrawButton({centerX, 335, btnW, btnH}, Localization::Get("SETTINGS", lang)))
    {
        ChangeState(GameState::Settings);
    }
    if (DrawButton({centerX, 410, btnW, btnH}, Localization::Get("EXIT", lang)))
    {
        shouldExit_ = true;
    }
}

void Game::UpdateSettings()
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        SaveSystem::Save(saveData_);
        ChangeState(previousState_);
    }
}

void Game::DrawSettings()
{
    int lang = saveData_.language;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.72f));

    DrawCenteredText(Localization::Get("SETTINGS", lang), 45, 46, WHITE);

    float panelW = 480.0f;
    float centerX = (GetScreenWidth() - panelW) / 2.0f;

    saveData_.mouseSensitivity = DrawSlider(
        {centerX, 145, panelW, 22},
        TextFormat(Localization::Get("SENSITIVITY", lang), saveData_.mouseSensitivity),
        saveData_.mouseSensitivity, 0.0005f, 0.0080f);

    saveData_.fov = DrawSlider(
        {centerX, 225, panelW, 22},
        TextFormat(Localization::Get("FOV", lang), saveData_.fov),
        saveData_.fov, 60.0f, 110.0f);

    // Сглаживание MSAA 4x
    const char *msaaKey = (saveData_.msaa == 1) ? "MSAA_ON" : "MSAA_OFF";
    if (DrawButton({centerX, 275, panelW, 46}, Localization::Get(msaaKey, lang), 21))
    {
        saveData_.msaa = (saveData_.msaa == 1) ? 0 : 1;
    }
    DrawCenteredText(Localization::Get("MSAA_HINT", lang), 325, 17, LIGHTGRAY);

    // V-Sync
    const char *vsyncKey = (saveData_.vsync == 1) ? "VSYNC_ON" : "VSYNC_OFF";
    if (DrawButton({centerX, 355, panelW, 46}, Localization::Get(vsyncKey, lang), 21))
    {
        saveData_.vsync = (saveData_.vsync == 1) ? 0 : 1;
    }

    ApplySettings();

    // Язык
    if (DrawButton({centerX, 415, panelW, 46}, Localization::Get("LANGUAGE", lang), 21))
    {
        saveData_.language = (saveData_.language == 0) ? 1 : 0;
    }

    // Сброс рекорда
    if (DrawButton({centerX, 475, panelW, 46}, Localization::Get("RESET_SCORE", lang), 21))
    {
        saveData_.bestScore = 0;
        SaveSystem::Save(saveData_);
    }

    // Сохранить и выйти
    if (DrawButton({centerX, 545, panelW, 52}, Localization::Get("SAVE_BACK", lang), 23))
    {
        SaveSystem::Save(saveData_);
        ChangeState(previousState_);
    }
}
void Game::UpdatePlaying(float dt)
{
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P))
    {
        ChangeState(GameState::Paused);
        return;
    }

    if (IsKeyPressed(KEY_R))
    {
        StartNewRun();
        return;
    }

    generator_.Update(player_.GetPosition().z);
    auto platforms = generator_.GetPlatforms();

    player_.Update(dt, platforms);
    player_.ApplyCameraTo(camera_);

    score_ = generator_.GetPassedBlocks(player_.GetPosition().z);
    if (score_ > saveData_.bestScore)
    {
        saveData_.bestScore = score_;
    }

    if (player_.IsOutOfBounds(generator_.GetDeathY()))
    {
        SaveSystem::Save(saveData_);
        ChangeState(GameState::GameOver);
    }
}

void Game::DrawPlaying() const
{
    int lang = saveData_.language;
    int diffPercent = static_cast<int>(generator_.GetCurrentDifficulty() * 100.0f);

    DrawFPS(10, 10);
    DrawUiText(TextFormat(Localization::Get("SCORE_HUD", lang), score_, saveData_.bestScore), 10, 38, 26, DARKBLUE);
    DrawUiText(TextFormat(Localization::Get("DIFFICULTY", lang), diffPercent), 10, 70, 22, MAROON);

    // Шкала выносливости (Stamina Bar) над подсказкой управления
    float staminaRatio = player_.GetStaminaNormalized();
    int barX = 10;
    int barY = 635;
    int barW = 240;
    int barH = 18;

    DrawUiText(Localization::Get("STAMINA", lang), barX, barY - 24, 19, DARKBLUE);
    DrawRectangle(barX, barY, barW, barH, Fade(BLACK, 0.55f));

    Color barColor = player_.IsExhausted() ? RED : GOLD;
    DrawRectangle(barX, barY, static_cast<int>(barW * staminaRatio), barH, barColor);
    DrawRectangleLines(barX, barY, barW, barH, WHITE);

    DrawUiText(Localization::Get("CONTROLS", lang), 10, 685, 21, DARKGRAY);
}

void Game::UpdatePaused()
{
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P))
    {
        ChangeState(GameState::Playing);
    }
}

void Game::DrawPaused()
{
    int lang = saveData_.language;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.55f));

    DrawCenteredText(Localization::Get("PAUSED", lang), 130, 50, WHITE);

    float btnW = 300.0f;
    float btnH = 55.0f;
    float centerX = (GetScreenWidth() - btnW) / 2.0f;

    if (DrawButton({centerX, 230, btnW, btnH}, Localization::Get("RESUME", lang)))
    {
        ChangeState(GameState::Playing);
    }
    if (DrawButton({centerX, 305, btnW, btnH}, Localization::Get("SETTINGS", lang)))
    {
        ChangeState(GameState::Settings);
    }
    if (DrawButton({centerX, 380, btnW, btnH}, Localization::Get("RESTART", lang)))
    {
        StartNewRun();
    }
    if (DrawButton({centerX, 455, btnW, btnH}, Localization::Get("MAIN_MENU", lang)))
    {
        SaveSystem::Save(saveData_);
        ChangeState(GameState::MainMenu);
    }
}

void Game::UpdateGameOver()
{
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_R))
    {
        StartNewRun();
    }
}

void Game::DrawGameOver()
{
    int lang = saveData_.language;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(MAROON, 0.45f));

    DrawCenteredText(Localization::Get("GAME_OVER", lang), 150, 56, WHITE);

    const char *scoreTxt = TextFormat(Localization::Get("SCORE_HUD", lang), score_, saveData_.bestScore);
    DrawCenteredText(scoreTxt, 225, 30, GOLD);

    float btnW = 300.0f;
    float btnH = 55.0f;
    float centerX = (GetScreenWidth() - btnW) / 2.0f;

    if (DrawButton({centerX, 300, btnW, btnH}, Localization::Get("TRY_AGAIN", lang)))
    {
        StartNewRun();
    }
    if (DrawButton({centerX, 375, btnW, btnH}, Localization::Get("MAIN_MENU", lang)))
    {
        ChangeState(GameState::MainMenu);
    }
}

bool Game::DrawButton(Rectangle bounds, const char *text, int fontSize) const
{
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

float Game::DrawSlider(Rectangle bounds, const char *label, float value, float minVal, float maxVal) const
{
    DrawUiText(label, static_cast<int>(bounds.x), static_cast<int>(bounds.y - 28), 21, WHITE);

    DrawRectangleRec(bounds, DARKGRAY);
    DrawRectangleLinesEx(bounds, 2.0f, WHITE);

    float ratio = Clamp((value - minVal) / (maxVal - minVal), 0.0f, 1.0f);
    DrawRectangle(
        static_cast<int>(bounds.x),
        static_cast<int>(bounds.y),
        static_cast<int>(bounds.width * ratio),
        static_cast<int>(bounds.height),
        GOLD);

    Vector2 mouse = GetMousePosition();
    Rectangle hitBox = {bounds.x - 10, bounds.y - 8, bounds.width + 20, bounds.height + 16};
    if (CheckCollisionPointRec(mouse, hitBox) && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    {
        float newRatio = Clamp((mouse.x - bounds.x) / bounds.width, 0.0f, 1.0f);
        value = Lerp(minVal, maxVal, newRatio);
    }

    return value;
}