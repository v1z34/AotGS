#pragma once
#include "OverHead.h"

enum class AbilityType
{
    Passive, PassiveChance, Active, Toggle, Channeled
};

enum class AbilityTarget
{
    None, Self, Unit, Point, Area
};

enum class EffectId
{
    None,
    StunShot,
    FireLeap
};

enum class AbilityOwner
{
    Hero,
    Unit,
    Item
};

class Ability
{
public:
    Ability()
        : iconLetter('?')
        , iconColor(sf::Color(128, 128, 128))
        , type(AbilityType::Active)
        , target(AbilityTarget::None)
        , owner(AbilityOwner::Hero)
        , maxLevel(1)
        , currentLevel(1)
        , range(0.f)
        , radius(0.f)
        , manaCost(0)
        , cooldown(0.f)
        , passiveChance(0.f)
        , cooldownLeft(0.f)
        , toggled(false)
        , effectId(EffectId::None)
        , damage(0)
        , stunDuration(0.f)
        , slowPercent(0.f)
        , slowDuration(0.f)
    {
        for (int i = 0; i < 4; ++i)
        {
            damageByLevel[i] = 0.f;
            slowByLevel[i] = 0.f;
            rangeByLevel[i] = 0.f;
            cooldownByLevel[i] = 0.f;
        }
    }

    // Данные
    sf::String    name;
    sf::String    description;
    char          iconLetter;
    sf::Color     iconColor;
    sf::String    hotkeyLabel;
    EffectId      effectId;
    AbilityType   type;
    AbilityTarget target;
    AbilityOwner  owner;

    int           maxLevel;
    int           currentLevel;

    // Параметры по уровням (для геройских способностей)
    float damageByLevel[4];
    float slowByLevel[4];
    float rangeByLevel[4];
    float cooldownByLevel[4];

    // Текущие параметры (из уровня)
    float range;
    float radius;
    int   manaCost;
    float cooldown;
    float passiveChance;
    int   damage;
    float stunDuration;
    float slowPercent;
    float slowDuration;

    // Runtime
    float cooldownLeft;
    bool  toggled;

    void SetLevel(int lvl)
    {
        if (lvl < 1) lvl = 1;
        if (lvl > maxLevel) lvl = maxLevel;
        currentLevel = lvl;

        if (maxLevel > 1)
        {
            int idx = lvl - 1;
            damage = (int)damageByLevel[idx];
            slowPercent = slowByLevel[idx];
            range = rangeByLevel[idx];
            cooldown = cooldownByLevel[idx];
        }
    }

    void Update(float dt)
    {
        if (cooldownLeft > 0.f) cooldownLeft -= dt;
        if (cooldownLeft < 0.f) cooldownLeft = 0.f;
    }

    bool IsReady() const { return cooldownLeft <= 0.f; }
    void StartCooldown() { cooldownLeft = cooldown; }
    void Toggle() { toggled = !toggled; }

    bool IsPassive() const
    {
        return type == AbilityType::Passive || type == AbilityType::PassiveChance;
    }
    bool IsClickable() const { return !IsPassive(); }

    static sf::String TypeName(AbilityType t) { /* как было */ }
    static sf::String TargetName(AbilityTarget t) { /* как было */ }
};

class Item { /* без изменений */ };