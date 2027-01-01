#pragma once
#include "Ability.h"

enum class PrimaryAttribute
{
    Strength,
    Agility,
    Intelligence
};

struct HeroBlueprint
{
    sf::String name;
    sf::Color  color;
    PrimaryAttribute primary;

    int   baseStr, baseAgi, baseInt;
    float gainStr, gainAgi, gainInt;

    int   baseHp, baseMp;
    float baseHpRegen, baseMpRegen;
    float baseArmor, baseAttackSpeed;
    float moveSpeed, attackRange;
    int   damageMin, damageMax;
    bool  attackRanged;

    std::vector<Ability> abilities;
    int price;   // стоимость покупки на старте (экран выбора героя)

    HeroBlueprint()
        : primary(PrimaryAttribute::Agility),
          baseStr(16), baseAgi(16), baseInt(16),
          gainStr(2.f), gainAgi(2.f), gainInt(2.f),
          baseHp(100), baseMp(0),
          baseHpRegen(0.5f), baseMpRegen(0.5f),
          baseArmor(0.f), baseAttackSpeed(1.f),
          moveSpeed(200.f), attackRange(100.f),
          damageMin(25), damageMax(35),
          attackRanged(false),
          price(0)
    {}
};