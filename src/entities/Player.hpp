#pragma once
#include "raylib.h"
#include "entities/Platform.hpp"
#include <vector>

class Player {
public:
    Player(Vector3 spawnPos, float initialYaw = 0.0f);

    void Update(float dt, const std::vector<Platform>& platforms);
    void ApplyCameraTo(Camera3D& camera) const;
    void Reset();
    void IgnoreNextMouseMove() noexcept { ignoreMouse_ = true; }

    void SetMouseSensitivity(float sens) noexcept { mouseSens_ = sens; }
    void SetFov(float fov) noexcept { baseFov_ = fov; }

    Vector3 GetPosition() const noexcept { return position_; }
    bool IsOutOfBounds(float minY) const noexcept { return position_.y < minY; }

private:
    Camera3D camera_{};
    Vector3  position_{};
    Vector3  velocity_{};
    Vector3  spawnPos_{};

    float yaw_   = 0.0f;
    float pitch_ = 0.0f;
    bool  grounded_ = false;
    bool  ignoreMouse_ = false;

    float mouseSens_ = 0.0025f;
    float baseFov_   = 80.0f;
    float speedBoostTimer_ = 0.0f;

    static constexpr float kGravity      = -26.0f;
    static constexpr float kJumpSpeed    =  9.5f;
    static constexpr float kBounceSpeed  =  17.5f; // Сила батута
    static constexpr float kMoveSpeed    =  8.5f;
    static constexpr float kBoostSpeed   =  16.5f; // Скорость на панели ускорения
    static constexpr float kHeight       =  1.8f;
    static constexpr float kEyeHeight    =  1.65f;
    static constexpr float kHalfWidth    =  0.35f;

    void UpdateLook();
    void UpdateMovement(float dt);
    void IntegrateAndResolve(float dt, const std::vector<Platform>& platforms);

    BoundingBox GetBoundingBox() const noexcept;
};