#pragma once
#include <random>

class Random
{
public:
    // 浮点范围 [min, max)
    static float range(float min, float max)
    {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(getEngine());
    }

    // 整数范围 [min, max]
    static int range(int min, int max)
    {
        std::uniform_int_distribution<int> dist(min, max);
        return dist(getEngine());
    }

private:
    static std::mt19937& getEngine()
    {
        static std::mt19937 engine(std::random_device{}());
        return engine;
    }
};
