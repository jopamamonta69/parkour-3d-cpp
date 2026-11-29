#include "entities/Player.hpp"
#include "raymath.h"
#include <cmath>

Player::Player(Vector3 spawnPos, float initialYaw)
    : position_(spawnPos), spawnPos_(spawnPos), yaw_(initialYaw)
{
    camera_.up = {0.0f, 1.0f, 0.0f};
    camera_.fovy = baseFov_;
    camera_.projection = CAMERA_PERSPECTIVE;
    UpdateLook();
}

void Player::Reset()
{
    position_ = spawnPos_;
    velocity_ = {0.0f, 0.0f, 0.0f};
    yaw_ = 0.0f;
    pitch_ = 0.0f;
    grounded_ = false;
    ignoreMouse_ = true;
    hitLaser_ = false;
    speedBoostTimer_ = 0.0f;
    stamina_ = kMaxStamina;
    isSprinting_ = false;
    exhausted_ = false;
    isSliding_ = false;
    slideTimer_ = 0.0f;
    currentHeight_ = kStandHeight;
    currentEyeHeight_ = kStandEyeHeight;
    wallRunning_ = false;
    wallNormalX_ = 0.0f;
    cameraRoll_ = 0.0f;
    wallCooldown_ = 0.0f;
    camera_.fovy = baseFov_;
    camera_.up = {0.0f, 1.0f, 0.0f};
}

void Player::Update(float dt, const std::vector<Platform> &platforms)
{
    if (dt > 0.05f)
        dt = 0.05f;

    if (speedBoostTimer_ > 0.0f)
        speedBoostTimer_ -= dt;
    if (wallCooldown_ > 0.0f)
        wallCooldown_ -= dt;

    UpdateLook();
    CheckWallRun(platforms);
    UpdateMovement(dt, platforms);
    IntegrateAndResolve(dt, platforms);

    // Плавное изменение высоты хитбокса и камеры при входе и выходе из подката
    float targetHeight = isSliding_ ? kSlideHeight : kStandHeight;
    float targetEyeHeight = isSliding_ ? kSlideEyeHeight : kStandEyeHeight;
    currentHeight_ = Lerp(currentHeight_, targetHeight, 16.0f * dt);
    currentEyeHeight_ = Lerp(currentEyeHeight_, targetEyeHeight, 16.0f * dt);

    // Плавный динамический FOV
    float targetFov = baseFov_;
    if (speedBoostTimer_ > 0.0f)
        targetFov = baseFov_ + 15.0f;
    else if (isSliding_)
        targetFov = baseFov_ + 12.0f;
    else if (wallRunning_)
        targetFov = baseFov_ + 10.0f;
    else if (isSprinting_)
        targetFov = baseFov_ + 6.0f;
    camera_.fovy = Lerp(camera_.fovy, targetFov, 10.0f * dt);

    // Наклон камеры при воллране или подкате
    float targetRoll = 0.0f;
    if (wallRunning_)
        targetRoll = -wallNormalX_ * 0.30f;
    else if (isSliding_)
        targetRoll = -0.08f; // Лёгкий боевой наклон в подкате
    cameraRoll_ = Lerp(cameraRoll_, targetRoll, 12.0f * dt);

    const Vector3 lookDir = {
        -std::sin(yaw_) * std::cos(pitch_),
        std::sin(pitch_),
        -std::cos(yaw_) * std::cos(pitch_)};
    const Vector3 rightVec = {std::cos(yaw_), 0.0f, -std::sin(yaw_)};

    camera_.position = {position_.x, position_.y + currentEyeHeight_, position_.z};
    camera_.target = Vector3Add(camera_.position, lookDir);
    camera_.up = Vector3Normalize(Vector3Add({0.0f, 1.0f, 0.0f}, Vector3Scale(rightVec, std::sin(cameraRoll_))));
}

void Player::UpdateLook()
{
    const Vector2 md = GetMouseDelta();
    if (ignoreMouse_)
    {
        ignoreMouse_ = false;
        return;
    }
    yaw_ -= md.x * mouseSens_;
    pitch_ -= md.y * mouseSens_;
    pitch_ = Clamp(pitch_, -1.45f, 1.45f);
}

void Player::UpdateMovement(float dt, const std::vector<Platform> &platforms)
{
    const Vector3 forward = {-std::sin(yaw_), 0.0f, -std::cos(yaw_)};
    const Vector3 right = {std::cos(yaw_), 0.0f, -std::sin(yaw_)};

    Vector3 wishDir{0.0f, 0.0f, 0.0f};
    if (IsKeyDown(KEY_W))
        wishDir = Vector3Add(wishDir, forward);
    if (IsKeyDown(KEY_S))
        wishDir = Vector3Subtract(wishDir, forward);
    if (IsKeyDown(KEY_D))
        wishDir = Vector3Add(wishDir, right);
    if (IsKeyDown(KEY_A))
        wishDir = Vector3Subtract(wishDir, right);

    bool hasMoveInput = (Vector3LengthSqr(wishDir) > 1e-6f);
    if (hasMoveInput)
    {
        wishDir = Vector3Normalize(wishDir);
    }

    bool crouchPressed = IsKeyPressed(KEY_LEFT_CONTROL) || IsKeyPressed(KEY_C);
    bool crouchHeld = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_C);

    // Запуск подката на земле
    if (crouchPressed && grounded_ && !isSliding_ && !wallRunning_)
    {
        isSliding_ = true;
        slideTimer_ = 0.75f;
        slideDir_ = hasMoveInput ? wishDir : forward;

        float horizSpeed = std::sqrt(velocity_.x * velocity_.x + velocity_.z * velocity_.z);
        float boost = (horizSpeed > 5.0f) ? kSlideSpeed : (kMoveSpeed * 1.15f);
        velocity_.x = slideDir_.x * boost;
        velocity_.z = slideDir_.z * boost;
    }

    if (isSliding_)
    {
        slideTimer_ -= dt;
        // Плавное замедление скольжения
        velocity_.x = Lerp(velocity_.x, slideDir_.x * 4.5f, 2.5f * dt);
        velocity_.z = Lerp(velocity_.z, slideDir_.z * 4.5f, 2.5f * dt);

        // Выход из подката, если вышло время или отпустили кнопку (и над головой нет лазера/потолка)
        if ((slideTimer_ <= 0.0f && !crouchHeld) || !grounded_)
        {
            if (CanStandUp(platforms))
            {
                isSliding_ = false;
            }
        }
    }
    else
    {
        // Обычный бег и спринт
        bool wantsSprint = IsKeyDown(KEY_LEFT_SHIFT) && hasMoveInput && !wallRunning_;
        if (wantsSprint && !exhausted_ && stamina_ > 0.0f)
        {
            isSprinting_ = true;
            stamina_ -= kStaminaDrain * dt;
            if (stamina_ <= 0.0f)
            {
                stamina_ = 0.0f;
                isSprinting_ = false;
                exhausted_ = true;
            }
        }
        else
        {
            isSprinting_ = false;
            stamina_ += kStaminaRegen * dt;
            if (stamina_ >= kMaxStamina)
                stamina_ = kMaxStamina;
            if (exhausted_ && stamina_ >= kMaxStamina * 0.25f)
                exhausted_ = false;
        }

        float currentMaxSpeed = kMoveSpeed;
        if (speedBoostTimer_ > 0.0f)
            currentMaxSpeed = kBoostSpeed;
        else if (wallRunning_)
            currentMaxSpeed = kWallRunSpeed;
        else if (isSprinting_)
            currentMaxSpeed = kSprintSpeed;

        const float accel = (grounded_ || wallRunning_) ? 22.0f : 8.0f;
        velocity_.x = Lerp(velocity_.x, wishDir.x * currentMaxSpeed, accel * dt);
        velocity_.z = Lerp(velocity_.z, wishDir.z * currentMaxSpeed, accel * dt);
    }

    if (wallRunning_)
    {
        velocity_.x = -wallNormalX_ * 3.0f;
        if (IsKeyDown(KEY_W))
        {
            velocity_.z = -kWallRunSpeed;
        }
    }

    // Прыжок (в том числе прыжок из подката, если над головой свободно!)
    if (IsKeyPressed(KEY_SPACE))
    {
        if (grounded_ && (!isSliding_ || CanStandUp(platforms)))
        {
            isSliding_ = false;
            velocity_.y = kJumpSpeed;
            grounded_ = false;
        }
        else if (wallRunning_)
        {
            velocity_.y = kWallJumpUp;
            velocity_.x = wallNormalX_ * kWallJumpSide;
            wallRunning_ = false;
            wallCooldown_ = 0.25f;
        }
    }
}
bool Player::CanStandUp(const std::vector<Platform> &platforms) const
{
    BoundingBox standBox{
        {position_.x - kHalfWidth, position_.y + 0.05f, position_.z - kHalfWidth},
        {position_.x + kHalfWidth, position_.y + kStandHeight, position_.z + kHalfWidth}};
    for (const auto &p : platforms)
    {
        if (CheckCollisionBoxes(standBox, p.GetBoundingBox()))
        {
            return false;
        }
    }
    return true;
}

void Player::CheckWallRun(const std::vector<Platform> &platforms)
{
    wallRunning_ = false;
    wallNormalX_ = 0.0f;

    if (grounded_ || wallCooldown_ > 0.0f)
    {
        return;
    }

    BoundingBox leftSensor{
        {position_.x - kHalfWidth - 0.60f, position_.y - 0.2f, position_.z - kHalfWidth},
        {position_.x - kHalfWidth + 0.10f, position_.y + currentHeight_ + 0.2f, position_.z + kHalfWidth}};
    BoundingBox rightSensor{
        {position_.x + kHalfWidth - 0.10f, position_.y - 0.2f, position_.z - kHalfWidth},
        {position_.x + kHalfWidth + 0.60f, position_.y + currentHeight_ + 0.2f, position_.z + kHalfWidth}};

    for (const auto &p : platforms)
    {
        if (p.type != PlatformType::Wall)
            continue;
        BoundingBox pBox = p.GetBoundingBox();

        if (CheckCollisionBoxes(leftSensor, pBox))
        {
            wallRunning_ = true;
            wallNormalX_ = 1.0f;
            break;
        }
        if (CheckCollisionBoxes(rightSensor, pBox))
        {
            wallRunning_ = true;
            wallNormalX_ = -1.0f;
            break;
        }
    }

    if (wallRunning_ && velocity_.y < -0.5f)
    {
        velocity_.y = -0.5f;
    }
}

void Player::IntegrateAndResolve(float dt, const std::vector<Platform> &platforms)
{
    float activeGravity = wallRunning_ ? kWallGravity : kGravity;
    velocity_.y += activeGravity * dt;

    auto getWallCheckBox = [this]() -> BoundingBox
    {
        return BoundingBox{
            {position_.x - kHalfWidth, position_.y + 0.01f, position_.z - kHalfWidth},
            {position_.x + kHalfWidth, position_.y + currentHeight_, position_.z + kHalfWidth}};
    };

    position_.x += velocity_.x * dt;
    for (const auto &p : platforms)
    {
        if (CheckCollisionBoxes(getWallCheckBox(), p.GetBoundingBox()))
        {
            if (p.type == PlatformType::Laser)
            {
                hitLaser_ = true;
                return;
            }
            position_.x -= velocity_.x * dt;
            velocity_.x = 0.0f;

            if (!grounded_ && wallCooldown_ <= 0.0f && p.type == PlatformType::Wall)
            {
                wallRunning_ = true;
                wallNormalX_ = (position_.x > p.position.x) ? 1.0f : -1.0f;
                if (velocity_.y < -0.5f)
                    velocity_.y = -0.5f;
            }
            break;
        }
    }

    position_.z += velocity_.z * dt;
    for (const auto &p : platforms)
    {
        if (CheckCollisionBoxes(getWallCheckBox(), p.GetBoundingBox()))
        {
            if (p.type == PlatformType::Laser)
            {
                hitLaser_ = true;
                return;
            }
            position_.z -= velocity_.z * dt;
            velocity_.z = 0.0f;
            break;
        }
    }

    grounded_ = false;
    position_.y += velocity_.y * dt;
    for (const auto &p : platforms)
    {
        const BoundingBox pBox = p.GetBoundingBox();
        if (!CheckCollisionBoxes(GetBoundingBox(), pBox))
            continue;

        if (p.type == PlatformType::Laser)
        {
            hitLaser_ = true;
            return;
        }

        if (velocity_.y <= 0.0f)
        {
            position_.y = pBox.max.y;
            wallRunning_ = false;

            if (p.type == PlatformType::Bounce)
            {
                isSliding_ = false;
                velocity_.y = kBounceSpeed;
                grounded_ = false;
            }
            else
            {
                velocity_.y = 0.0f;
                grounded_ = true;

                if (p.type == PlatformType::Speed)
                {
                    speedBoostTimer_ = 1.2f;
                    const Vector3 forward = {-std::sin(yaw_), 0.0f, -std::cos(yaw_)};
                    velocity_.x = forward.x * kBoostSpeed;
                    velocity_.z = forward.z * kBoostSpeed;
                }
            }
        }
        else
        {
            position_.y = pBox.min.y - currentHeight_;
            velocity_.y = 0.0f;
        }
    }
}

BoundingBox Player::GetBoundingBox() const noexcept
{
    return BoundingBox{
        {position_.x - kHalfWidth, position_.y, position_.z - kHalfWidth},
        {position_.x + kHalfWidth, position_.y + currentHeight_, position_.z + kHalfWidth}};
}

void Player::ApplyCameraTo(Camera3D &camera) const
{
    camera = camera_;
}