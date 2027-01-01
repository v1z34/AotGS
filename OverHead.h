#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstddef>
#include <vector>
#include <string>
#include <sstream>

namespace oh
{
    // Идентификатор предмета «Грозовой щит» (см. ItemFactory.cpp)
    const int ITEM_ID_STORM_SHIELD = 4100;

    // ─── Детерминированный ГПСЧ (основа для мультиплеера/реплеев) ───
    // Один seeded-генератор на симуляцию вместо глобального rand():
    // клиенты/сервер при одинаковом сиде получают одинаковую последовательность.
    class Rng
    {
    public:
        static Rng& Instance() { static Rng r; return r; }
        void Seed(unsigned s) { state_ = (s != 0u) ? s : 1u; }
        unsigned Next()        // xorshift32
        {
            state_ ^= state_ << 13;
            state_ ^= state_ >> 17;
            state_ ^= state_ << 5;
            return state_;
        }
        int NextInt(int n) { return (n > 0) ? (int)(Next() % (unsigned)n) : 0; }
        float NextFloat()    { return (float)(Next() & 0x00FFFFFF) / (float)0x01000000; }
    private:
        Rng() : state_(0x9E3779B9u) {}
        unsigned state_;
    };

    // Идентификаторы сущностей (для сети: команды ссылаются на id, не на указатели)
    inline int NextEntityId() { static int counter = 1; return counter++; }

    // ─── Цветовая схема на 12 игроков (в духе WC3) ───
    inline sf::Color TeamColor(int id)
    {
        static const sf::Color kPalette[12] =
        {
            sf::Color(255, 20, 20),    // 0 красный
            sf::Color(20, 60, 255),    // 1 синий
            sf::Color(20, 210, 200),   // 2 бирюзовый
            sf::Color(130, 20, 200),   // 3 фиолетовый
            sf::Color(255, 230, 20),   // 4 жёлтый
            sf::Color(255, 140, 10),   // 5 оранжевый
            sf::Color(30, 200, 30),    // 6 зелёный
            sf::Color(255, 90, 180),   // 7 розовый
            sf::Color(160, 170, 160),  // 8 серый
            sf::Color(90, 170, 255),   // 9 голубой
            sf::Color(10, 140, 60),    // 10 тёмно-зелёный
            sf::Color(180, 110, 40)    // 11 коричневый
        };
        if (id < 0) id = 0;
        return kPalette[id % 12];
    }

    // затемнение цвета (для снарядов и подложек)
    inline sf::Color Darken(const sf::Color& c, float f)
    {
        if (f < 0.f) f = 0.f;
        if (f > 1.f) f = 1.f;
        return sf::Color(
            (sf::Uint8)(c.r * f), (sf::Uint8)(c.g * f), (sf::Uint8)(c.b * f));
    }

    const unsigned int TILE_SIZE     = 64;
	const unsigned int SCREEN_WIDTH  = 1024;
	const unsigned int SCREEN_HEIGHT = 768;

	    // ─── Характеристики ───
    const float HP_PER_STR           = 14.f;
    const float HP_REGEN_PER_STR     = 0.1f;
    const float MP_PER_INT           = 14.f;
    const float MP_REGEN_PER_INT     = 0.05f;
    const float ARMOR_PER_AGI        = 0.14f;
    const float ATTACK_SPEED_PER_AGI = 0.02f;
    const float DAMAGE_PER_PRIMARY   = 0.85f;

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