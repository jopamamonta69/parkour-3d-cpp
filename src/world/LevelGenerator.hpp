#pragma once
#include "entities/Platform.hpp"
#include <deque>
#include <vector>
#include <random>
#include <algorithm>

class LevelGenerator
{
public:
    LevelGenerator() : rng_(std::random_device{}())
    {
        Reset();
    }

    void Reset()
    {
        platforms_.clear();
        generatedCount_ = 0;

        Platform start{{0.0f, 0.0f, 0.0f}, {6.0f, 1.0f, 12.0f}, DARKGRAY, PlatformType::Normal};
        platforms_.push_back(start);

        lastZ_ = -6.0f;
        lastY_ = 0.0f;
        lastX_ = 0.0f;
        lastType_ = PlatformType::Normal;

        for (int i = 0; i < 20; ++i)
        {
            SpawnNext();
        }
    }

    void Update(float playerZ)
    {
        while (lastZ_ > playerZ - 140.0f)
        {
            SpawnNext();
        }

        while (!platforms_.empty())
        {
            const auto &oldest = platforms_.front();
            float backEdgeZ = oldest.position.z + oldest.size.z * 0.5f;
            if (backEdgeZ > playerZ + 25.0f)
            {
                platforms_.pop_front();
            }
            else
            {
                break;
            }
        }
    }

    std::vector<Platform> GetPlatforms() const
    {
        return {platforms_.begin(), platforms_.end()};
    }

    float GetDeathY() const
    {
        if (platforms_.empty())
            return -15.0f;
        float lowestY = platforms_.front().position.y;
        for (const auto &p : platforms_)
        {
            if (p.position.y < lowestY)
            {
                lowestY = p.position.y;
            }
        }
        return lowestY - 12.0f;
    }

    int GetPassedBlocks(float playerZ) const
    {
        return std::max(0, static_cast<int>(-playerZ / 10.0f));
    }

    float GetCurrentDifficulty() const
    {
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

    float RandRange(float minVal, float maxVal)
    {
        std::uniform_real_distribution<float> dist(minVal, maxVal);
        return dist(rng_);
    }

    void SpawnNext()
    {
        generatedCount_++;
        float diff = GetCurrentDifficulty();

        if (generatedCount_ > 2 && lastType_ == PlatformType::Normal && RandRange(0.0f, 1.0f) < 0.25f)
        {
            SpawnWallrunSection(diff);
            return;
        }

        float minGap = Lerp(2.0f, 4.5f, diff);
        float maxGap = Lerp(3.5f, 6.8f, diff);
        float minYOffset = -0.8f;
        float maxYOffset = 1.1f;

        if (lastType_ == PlatformType::Bounce)
        {
            minYOffset = 2.8f;
            maxYOffset = 4.5f;
            minGap += 1.0f;
            maxGap += 2.0f;
        }
        else if (lastType_ == PlatformType::Speed)
        {
            minGap += 4.5f;
            maxGap += 6.5f;
        }

        float gap = RandRange(minGap, maxGap);
        float width = RandRange(Lerp(4.5f, 2.8f, diff), Lerp(6.5f, 4.2f, diff));
        float length = RandRange(Lerp(6.5f, 5.0f, diff), Lerp(11.0f, 7.5f, diff));
        float height = 1.0f;

        float maxOffsetX = Lerp(2.5f, 4.5f, diff);
        float nextX = Clamp(lastX_ + RandRange(-maxOffsetX, maxOffsetX), -14.0f, 14.0f);
        float nextY = lastY_ + RandRange(minYOffset, maxYOffset);
        float nextZ = lastZ_ - gap - (length * 0.5f);

        PlatformType nextType = PlatformType::Normal;
        Color col = DARKBLUE;
        if (diff > 0.7f)
            col = MAROON;
        else if (diff > 0.35f)
            col = DARKGREEN;

        if (generatedCount_ > 2)
        {
            float roll = RandRange(0.0f, 1.0f);
            if (roll < 0.18f)
            {
                nextType = PlatformType::Bounce;
                col = LIME;
            }
            else if (roll < 0.36f)
            {
                nextType = PlatformType::Speed;
                col = BLUE;
            }
        }

        platforms_.push_back(Platform{{nextX, nextY, nextZ}, {width, height, length}, col, nextType});

        // Если это длинная обычная платформа, ставим поперёк неё лазерную балку для подката!
        if (nextType == PlatformType::Normal && length >= 7.5f && generatedCount_ > 2 && RandRange(0.0f, 1.0f) < 0.40f)
        {
            float platformTopY = nextY + height * 0.5f;
            // Нижний край лазера на высоте 1.10 от пола платформы (игрок в подкате 0.85 пролетает легко)
            float laserHeight = 0.45f;
            float laserCenterY = platformTopY + 1.10f + laserHeight * 0.5f;

            platforms_.push_back(Platform{
                {nextX, laserCenterY, nextZ},
                {width + 0.2f, laserHeight, 0.35f},
                RED,
                PlatformType::Laser});
        }

        lastX_ = nextX;
        lastY_ = nextY;
        lastZ_ = nextZ - (length * 0.5f);
        lastType_ = nextType;
    }

    void SpawnWallrunSection(float diff)
    {
        float side = (RandRange(0.0f, 1.0f) < 0.5f) ? -1.0f : 1.0f;

        float wallLength = RandRange(12.0f, 16.0f);
        float wallHeight = 5.5f;
        float wallThick = 0.8f;

        float wallX = Clamp(lastX_ + side * 2.1f, -15.0f, 15.0f);
        float wallY = lastY_ + 1.8f;
        float wallZ = lastZ_ - 1.0f - (wallLength * 0.5f);

        platforms_.push_back(Platform{
            {wallX, wallY, wallZ},
            {wallThick, wallHeight, wallLength},
            ORANGE,
            PlatformType::Wall});

        float landWidth = Lerp(5.5f, 3.8f, diff);
        float landLength = RandRange(8.0f, 11.0f);
        float landX = Clamp(wallX - side * 2.2f, -14.0f, 14.0f);
        float landY = lastY_ + 0.3f;
        float landZ = wallZ - (wallLength * 0.5f) - 1.8f - (landLength * 0.5f);

        platforms_.push_back(Platform{
            {landX, landY, landZ},
            {landWidth, 1.0f, landLength},
            DARKBLUE,
            PlatformType::Normal});

        lastX_ = landX;
        lastY_ = landY;
        lastZ_ = landZ - (landLength * 0.5f);
        lastType_ = PlatformType::Normal;
    }
};