#pragma once
#pragma execution_character_set("utf-8")
#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstddef>
#include <vector>
#include <string>
#include <sstream>

namespace oh
{
    const unsigned int TILE_SIZE     = 64;
	const unsigned int SCREEN_WIDTH  = 1024;
	const unsigned int SCREEN_HEIGHT = 768;

    inline float Length(sf::Vector2f v)
    {
        return std::sqrt(v.x * v.x + v.y * v.y);
    }

    inline sf::Vector2f Normalize(sf::Vector2f v)
    {
        float l = Length(v);
        if (l < 0.0001f) return sf::Vector2f(0.f, 0.f);
        return sf::Vector2f(v.x / l, v.y / l);
    }

    inline float Clamp(float v, float lo, float hi)
    {
        if (v < lo) return lo;
        if (v > hi) return hi;
        return v;
    }

	template <typename T>
    inline std::string ToString(const T& v)
    {
        std::ostringstream oss;
        oss << v;
        return oss.str();
    }
}