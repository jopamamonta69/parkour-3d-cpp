#include "entities/Player.hpp"
#include "raymath.h"
#include <cmath>

Player::Player(Vector3 spawnPos, float initialYaw)
    : position_(spawnPos), spawnPos_(spawnPos), yaw_(initialYaw)
{
    camera_.up         = { 0.0f, 1.0f, 0.0f };
    camera_.fovy       = baseFov_;
    camera_.projection = CAMERA_PERSPECTIVE;
    UpdateLook();
}

void Player::Reset() {
    position_        = spawnPos_;
    velocity_        = { 0.0f, 0.0f, 0.0f };
    yaw_             = 0.0f;
    pitch_           = 0.0f;
    grounded_        = false;
    ignoreMouse_     = true;
    speedBoostTimer_ = 0.0f;
    camera_.fovy     = baseFov_;
}

void Player::Update(float dt, const std::vector<Platform>& platforms) {
    if (dt > 0.05f) dt = 0.05f;

    if (speedBoostTimer_ > 0.0f) {
        speedBoostTimer_ -= dt;
    }

    UpdateLook();
    UpdateMovement(dt);
    IntegrateAndResolve(dt, platforms);

    // Плавный динамический FOV при ускорении
    float targetFov = (speedBoostTimer_ > 0.0f) ? (baseFov_ + 15.0f) : baseFov_;
    camera_.fovy = Lerp(camera_.fovy, targetFov, 10.0f * dt);

    const Vector3 lookDir = {
        -std::sin(yaw_) * std::cos(pitch_),
         std::sin(pitch_),
        -std::cos(yaw_) * std::cos(pitch_)
    };
    camera_.position = { position_.x, position_.y + kEyeHeight, position_.z };
    camera_.target   = Vector3Add(camera_.position, lookDir);
}

void Player::UpdateLook() {
    const Vector2 md = GetMouseDelta();
    if (ignoreMouse_) {
        ignoreMouse_ = false;
        return;
    }
    yaw_   -= md.x * mouseSens_;
    pitch_ -= md.y * mouseSens_;
    pitch_  = Clamp(pitch_, -1.45f, 1.45f);
}

void Player::UpdateMovement(float dt) {
    const Vector3 forward = { -std::sin(yaw_), 0.0f, -std::cos(yaw_) };
    const Vector3 right   = {  std::cos(yaw_), 0.0f, -std::sin(yaw_) };

    Vector3 wishDir{ 0.0f, 0.0f, 0.0f };
    if (IsKeyDown(KEY_W)) wishDir = Vector3Add(wishDir, forward);
    if (IsKeyDown(KEY_S)) wishDir = Vector3Subtract(wishDir, forward);
    if (IsKeyDown(KEY_D)) wishDir = Vector3Add(wishDir, right);
    if (IsKeyDown(KEY_A)) wishDir = Vector3Subtract(wishDir, right);

    if (Vector3LengthSqr(wishDir) > 1e-6f) {
        wishDir = Vector3Normalize(wishDir);
    }

    float currentMaxSpeed = (speedBoostTimer_ > 0.0f) ? kBoostSpeed : kMoveSpeed;
    const float accel = grounded_ ? 22.0f : 6.0f;

    velocity_.x = Lerp(velocity_.x, wishDir.x * currentMaxSpeed, accel * dt);
    velocity_.z = Lerp(velocity_.z, wishDir.z * currentMaxSpeed, accel * dt);

    if (IsKeyPressed(KEY_SPACE) && grounded_) {
        velocity_.y = kJumpSpeed;
        grounded_   = false;
    }
}

void Player::IntegrateAndResolve(float dt, const std::vector<Platform>& platforms) {
    velocity_.y += kGravity * dt;

    auto getWallCheckBox = [this]() -> BoundingBox {
        return BoundingBox{
            { position_.x - kHalfWidth, position_.y + 0.01f,   position_.z - kHalfWidth },
            { position_.x + kHalfWidth, position_.y + kHeight, position_.z + kHalfWidth }
        };
    };

    position_.x += velocity_.x * dt;
    for (const auto& p : platforms) {
        if (CheckCollisionBoxes(getWallCheckBox(), p.GetBoundingBox())) {
            position_.x -= velocity_.x * dt;
            velocity_.x = 0.0f;
            break;
        }
    }

    position_.z += velocity_.z * dt;
    for (const auto& p : platforms) {
        if (CheckCollisionBoxes(getWallCheckBox(), p.GetBoundingBox())) {
            position_.z -= velocity_.z * dt;
            velocity_.z = 0.0f;
            break;
        }
    }

    grounded_ = false;
    position_.y += velocity_.y * dt;
    for (const auto& p : platforms) {
        const BoundingBox pBox = p.GetBoundingBox();
        if (!CheckCollisionBoxes(GetBoundingBox(), pBox)) continue;

        if (velocity_.y <= 0.0f) {
            position_.y = pBox.max.y;

            if (p.type == PlatformType::Bounce) {
                // Батут мгновенно подбрасывает вверх
                velocity_.y = kBounceSpeed;
                grounded_   = false;
            } else {
                velocity_.y = 0.0f;
                grounded_   = true;

                if (p.type == PlatformType::Speed) {
                    // Включаем ускорение на 1.2 секунды и даём стартовый импульс вперёд
                    speedBoostTimer_ = 1.2f;
                    const Vector3 forward = { -std::sin(yaw_), 0.0f, -std::cos(yaw_) };
                    velocity_.x = forward.x * kBoostSpeed;
                    velocity_.z = forward.z * kBoostSpeed;
                }
            }
        } else {
            position_.y = pBox.min.y - kHeight;
            velocity_.y = 0.0f;
        }
    }
}

BoundingBox Player::GetBoundingBox() const noexcept {
    return BoundingBox{
        { position_.x - kHalfWidth, position_.y,           position_.z - kHalfWidth },
        { position_.x + kHalfWidth, position_.y + kHeight, position_.z + kHalfWidth }
    };
}

void Player::ApplyCameraTo(Camera3D& camera) const {
    camera = camera_;
}