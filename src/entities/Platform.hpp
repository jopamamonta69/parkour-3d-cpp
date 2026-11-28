#pragma once
#include "raylib.h"
#include "raymath.h"

enum class PlatformType {
    Normal,
    Bounce, // Батут (ярко-зелёный / лаймовый)
    Speed   // Ускоряющая панель (ярко-голубой / циановый)
};

struct Platform {
    Vector3 position;
    Vector3 size;
    Color color;
    PlatformType type = PlatformType::Normal;

    BoundingBox GetBoundingBox() const noexcept {
        Vector3 half = Vector3Scale(size, 0.5f);
        return BoundingBox{
            Vector3Subtract(position, half),
            Vector3Add(position, half)
        };
    }

    void Draw() const {
        DrawCubeV(position, size, color);
        DrawCubeWiresV(position, size, BLACK);

        // Визуальный индикатор сверху для особых блоков
        if (type == PlatformType::Bounce) {
            Vector3 padPos = { position.x, position.y + size.y * 0.5f + 0.03f, position.z };
            Vector3 padSize = { size.x * 0.65f, 0.06f, size.z * 0.65f };
            DrawCubeV(padPos, padSize, GREEN);
        } else if (type == PlatformType::Speed) {
            Vector3 padPos = { position.x, position.y + size.y * 0.5f + 0.03f, position.z };
            Vector3 padSize = { size.x * 0.5f, 0.06f, size.z * 0.85f };
            DrawCubeV(padPos, padSize, SKYBLUE);
        }
    }
};