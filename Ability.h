#pragma once
#include "OverHead.h"

enum class AbilityType
{
    Passive,
    PassiveChance,
    Active,
    Toggle,
    Channeled
};

enum class AbilityTarget
{
    None,
    Self,
    Unit,
    Point,
    Area
};

enum class EffectId
{
    None,
    StunShot
};

class Ability
{
public:
    Ability()
        : iconLetter('?')
        , iconColor(sf::Color(128, 128, 128))
        , type(AbilityType::Active)
        , target(AbilityTarget::None)
        , range(0.f)
        , radius(0.f)
        , manaCost(0)
        , cooldown(0.f)
        , passiveChance(0.f)
        , cooldownLeft(0.f)
        , toggled(false)
        , level(1)
        , effectId(EffectId::None)
        , damage(0)
        , stunDuration(0.f)
    {}

    // Данные
    sf::String  name;
    sf::String  description;
    char        iconLetter;
    sf::Color   iconColor;
    sf::String  hotkeyLabel;
    EffectId    effectId;
    int         damage;
    float       stunDuration;

    AbilityType   type;
    AbilityTarget target;
    float         range;
    float         radius;
    int           manaCost;
    float         cooldown;
    float         passiveChance;

    // Runtime
    float cooldownLeft;
    bool  toggled;
    int   level;

    void Update(float dt)
    {
        if (cooldownLeft > 0.f) cooldownLeft -= dt;
        if (cooldownLeft < 0.f) cooldownLeft = 0.f;
    }

    bool IsReady() const { return cooldownLeft <= 0.f; }
    void StartCooldown() { cooldownLeft = cooldown; }
    void Toggle()        { toggled = !toggled; }

    bool IsPassive() const
    {
        return type == AbilityType::Passive || type == AbilityType::PassiveChance;
    }
    bool IsClickable() const { return !IsPassive(); }

    static sf::String TypeName(AbilityType t)
    {
        switch (t)
        {
            case AbilityType::Passive:       return L"Пассивная";
            case AbilityType::PassiveChance: return L"Пассивная (шанс)";
            case AbilityType::Active:        return L"Активная";
            case AbilityType::Toggle:        return L"Переключаемая";
            case AbilityType::Channeled:     return L"Поддерживаемая";
        }
        return L"?";
    }

    static sf::String TargetName(AbilityTarget t)
    {
        switch (t)
        {
            case AbilityTarget::None:  return L"Без цели";
            case AbilityTarget::Self:  return L"На себя";
            case AbilityTarget::Unit:  return L"Цель-юнит";
            case AbilityTarget::Point: return L"Цель-точка";
            case AbilityTarget::Area:  return L"По области";
        }
        return L"?";
    }
};

class Item
{
public:
    Item()
        : iconLetter('?')
        , iconColor(sf::Color(128, 128, 128))
        , stack(0)
    {}

    sf::String name;
    sf::String description;
    char       iconLetter;
    sf::Color  iconColor;
    int        stack;

    bool Empty() const { return name.isEmpty(); }
};