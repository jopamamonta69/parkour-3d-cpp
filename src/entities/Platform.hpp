#pragma once
#include "raylib.h"
#include "raymath.h"

enum class PlatformType
{
    Normal,
    Bounce, // Батут (зелёный)
    Speed,  // Ускоряющая панель (синий)
    Wall,   // Вертикальная стена для воллрана (оранжевая)
    Laser   // Смертельная красная лазерная балка (нужно проскользить под ней или перепрыгнуть)
};

struct Platform
{
    Vector3 position;
    Vector3 size;
    Color color;
    PlatformType type = PlatformType::Normal;

    BoundingBox GetBoundingBox() const noexcept
    {
        Vector3 half = Vector3Scale(size, 0.5f);
        return BoundingBox{
            Vector3Subtract(position, half),
            Vector3Add(position, half)};
    }

    void Draw(const Model &cubeModel) const
    {
        if (type == PlatformType::Laser)
        {
            // Светящийся красный луч лазера
            DrawCubeV(position, size, Fade(RED, 0.85f));
            DrawCubeWiresV(position, size, MAROON);

            // Тёмные боковые излучатели по краям балки
            Vector3 leftEmitter = {position.x - size.x * 0.5f, position.y, position.z};
            Vector3 rightEmitter = {position.x + size.x * 0.5f, position.y, position.z};
            DrawCubeV(leftEmitter, {0.35f, size.y + 0.25f, size.z + 0.25f}, DARKGRAY);
            DrawCubeV(rightEmitter, {0.35f, size.y + 0.25f, size.z + 0.25f}, DARKGRAY);
            return;
        }

        // Обычные текстурированные блоки
        DrawModelEx(cubeModel, position, {0.0f, 1.0f, 0.0f}, 0.0f, size, color);
        DrawCubeWiresV(position, size, Fade(BLACK, 0.6f));

        if (type == PlatformType::Bounce)
        {
            Vector3 padPos = {position.x, position.y + size.y * 0.5f + 0.03f, position.z};
            Vector3 padSize = {size.x * 0.65f, 0.06f, size.z * 0.65f};
            DrawCubeV(padPos, padSize, GREEN);
        }
        else if (type == PlatformType::Speed)
        {
            Vector3 padPos = {position.x, position.y + size.y * 0.5f + 0.03f, position.z};
            Vector3 padSize = {size.x * 0.5f, 0.06f, size.z * 0.85f};
            DrawCubeV(padPos, padSize, SKYBLUE);
        }
        else if (type == PlatformType::Wall)
        {
            Vector3 stripePos = {position.x, position.y, position.z};
            Vector3 stripeSize = {size.x + 0.06f, 0.35f, size.z * 0.9f};
            DrawCubeV(stripePos, stripeSize, GOLD);
        }
    }
};
