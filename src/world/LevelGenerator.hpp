#pragma once
#include "entities/Platform.hpp"
#include <deque>
#include <vector>
#include <random>
#include <algorithm>

class LevelGenerator {
public:
    LevelGenerator() : rng_(std::random_device{}()) {
        Reset();
    }

    void Reset() {
        platforms_.clear();
        generatedCount_ = 0;

        Platform start{ { 0.0f, 0.0f, 0.0f }, { 6.0f, 1.0f, 12.0f }, DARKGRAY, PlatformType::Normal };
        platforms_.push_back(start);

        lastZ_ = -6.0f;
        lastY_ = 0.0f;
        lastX_ = 0.0f;
        lastType_ = PlatformType::Normal;

        for (int i = 0; i < 20; ++i) {
            SpawnNext();
        }
    }

    void Update(float playerZ) {
        while (lastZ_ > playerZ - 140.0f) {
            SpawnNext();
        }

        while (!platforms_.empty()) {
            const auto& oldest = platforms_.front();
            float backEdgeZ = oldest.position.z + oldest.size.z * 0.5f;
            if (backEdgeZ > playerZ + 25.0f) {
                platforms_.pop_front();
            } else {
                break;
            }
        }
    }

    std::vector<Platform> GetPlatforms() const {
        return { platforms_.begin(), platforms_.end() };
    }

    float GetDeathY() const {
        if (platforms_.empty()) return -15.0f;
        float lowestY = platforms_.front().position.y;
        for (const auto& p : platforms_) {
            if (p.position.y < lowestY) {
                lowestY = p.position.y;
            }
        }
        return lowestY - 12.0f;
    }

    int GetPassedBlocks(float playerZ) const {
        return std::max(0, static_cast<int>(-playerZ / 10.0f));
    }

    float GetCurrentDifficulty() const {
        return std::min(1.0f, generatedCount_ / 50.0f);
    }

private:
    std::deque<Platform> platforms_;
    std::mt19937 rng_;
    int generatedCount_ = 0;

    float lastX_ = 0.0f;
    float lastY_ = 0.0f;
    float lastZ_ = 0.0f;
    PlatformType lastType_ = PlatformType::Normal;

    float RandRange(float minVal, float maxVal) {
        std::uniform_real_distribution<float> dist(minVal, maxVal);
        return dist(rng_);
    }

    void SpawnNext() {
        generatedCount_++;
        float diff = GetCurrentDifficulty();

        // Учитываем, какой была предыдущая платформа!
        float minGap = Lerp(2.0f, 4.5f, diff);
        float maxGap = Lerp(3.5f, 6.8f, diff);
        float minYOffset = -0.8f;
        float maxYOffset = 1.1f;

        if (lastType_ == PlatformType::Bounce) {
            // После батута ставим платформу высоко наверху
            minYOffset = 2.8f;
            maxYOffset = 4.5f;
            minGap += 1.0f;
            maxGap += 2.0f;
        } else if (lastType_ == PlatformType::Speed) {
            // После ускорителя делаем длинный полёт вперёд
            minGap += 4.5f;
            maxGap += 6.5f;
        }

        float gap = RandRange(minGap, maxGap);
        float width  = RandRange(Lerp(4.5f, 2.5f, diff), Lerp(6.5f, 4.0f, diff));
        float length = RandRange(Lerp(6.0f, 4.0f, diff), Lerp(10.0f, 6.5f, diff));
        float height = 1.0f;

        float maxOffsetX = Lerp(2.5f, 4.5f, diff);
        float nextX = Clamp(lastX_ + RandRange(-maxOffsetX, maxOffsetX), -14.0f, 14.0f);
        float nextY = lastY_ + RandRange(minYOffset, maxYOffset);
        float nextZ = lastZ_ - gap - (length * 0.5f);

        // Выбираем тип новой платформы (первые 2 блока всегда обычные)
        PlatformType nextType = PlatformType::Normal;
        Color col = DARKBLUE;
        if (diff > 0.7f) col = MAROON;
        else if (diff > 0.35f) col = DARKGREEN;

        if (generatedCount_ > 2) {
            float roll = RandRange(0.0f, 1.0f);
            if (roll < 0.20f) {
                nextType = PlatformType::Bounce;
                col = LIME;
            } else if (roll < 0.40f) {
                nextType = PlatformType::Speed;
                col = BLUE;
            }
        }

        platforms_.push_back(Platform{ { nextX, nextY, nextZ }, { width, height, length }, col, nextType });

        lastX_ = nextX;
        lastY_ = nextY;
        lastZ_ = nextZ - (length * 0.5f);
        lastType_ = nextType;
    }
};