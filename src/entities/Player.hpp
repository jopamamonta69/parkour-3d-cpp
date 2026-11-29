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
    bool IsOutOfBounds(float minY) const noexcept { return hitLaser_ || (position_.y < minY); }
    bool IsWallRunning() const noexcept { return wallRunning_; }
    bool IsSliding() const noexcept { return isSliding_; }

    float GetStaminaNormalized() const noexcept { return stamina_ / kMaxStamina; }
    bool IsExhausted() const noexcept { return exhausted_; }

private:
    Camera3D camera_{};
    Vector3  position_{};
    Vector3  velocity_{};
    Vector3  spawnPos_{};

    float yaw_   = 0.0f;
    float pitch_ = 0.0f;
    bool  grounded_ = false;
    bool  ignoreMouse_ = false;
    bool  hitLaser_ = false;

    float mouseSens_ = 0.0025f;
    float baseFov_   = 80.0f;
    float speedBoostTimer_ = 0.0f;

    // Спринт и выносливость
    float stamina_     = 100.0f;
    bool  isSprinting_ = false;
    bool  exhausted_   = false;

    // Подкат (Slide)
    bool    isSliding_        = false;
    float   slideTimer_       = 0.0f;
    Vector3 slideDir_         = { 0.0f, 0.0f, -1.0f };
    float   currentHeight_    = kStandHeight;
    float   currentEyeHeight_ = kStandEyeHeight;

    // Состояние бега по стене
    bool  wallRunning_  = false;
    float wallNormalX_  = 0.0f;
    float cameraRoll_   = 0.0f;
    float wallCooldown_ = 0.0f;

    static constexpr float kMaxStamina     = 100.0f;
    static constexpr float kStaminaDrain   =  32.0f;
    static constexpr float kStaminaRegen   =  22.0f;

    static constexpr float kGravity        = -26.0f;
    static constexpr float kWallGravity    = -2.5f;
    static constexpr float kJumpSpeed      =  9.5f;
    static constexpr float kWallJumpUp     =  10.5f;
    static constexpr float kWallJumpSide   =  11.0f;
    static constexpr float kBounceSpeed    =  17.5f;
    static constexpr float kMoveSpeed      =  8.5f;
    static constexpr float kSprintSpeed    =  12.5f;
    static constexpr float kSlideSpeed     =  15.0f; // Начальная скорость подката
    static constexpr float kWallRunSpeed   =  12.0f;
    static constexpr float kBoostSpeed     =  16.5f;

    static constexpr float kStandHeight    =  1.8f;
    static constexpr float kSlideHeight    =  0.85f; // Высота хитбокса в подкате
    static constexpr float kStandEyeHeight =  1.65f;
    static constexpr float kSlideEyeHeight =  0.75f; // Высота глаз в подкате
    static constexpr float kHalfWidth      =  0.35f;

    void UpdateLook();
    void UpdateMovement(float dt, const std::vector<Platform>& platforms);
    void IntegrateAndResolve(float dt, const std::vector<Platform>& platforms);
    void CheckWallRun(const std::vector<Platform>& platforms);
    bool CanStandUp(const std::vector<Platform>& platforms) const;

    BoundingBox GetBoundingBox() const noexcept;
};