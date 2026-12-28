#pragma once
#pragma execution_character_set("utf-8")
#include "OverHead.h"
enum class AbilityType
{
    Passive,        // постоянная (всегда работает)
    PassiveChance,  // пассивная с шансом срабатывания
    Active,         // активная (нажал — сработала)
    Toggle,         // переключаемая (нажал — вкл/выкл)
    Channeled       // поддерживаемая (удерживаешь — работает)
};

enum class AbilityTarget
{
    None,   // без цели (мгновенная)
    Self,   // на себя
    Unit,   // цель-юнит
    Point,  // цель-точка
    Area    // по области (точка + радиус)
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
    std::string name;
    std::string description;
    char        iconLetter;
    sf::Color   iconColor;
    std::string hotkeyLabel;   // "Q", "W", ...
	EffectId effectId;
    int      damage;
    float    stunDuration;

    AbilityType   type;
    AbilityTarget target;
    float         range;
    float         radius;
    int           manaCost;
    float         cooldown;
    float         passiveChance;   // 0..1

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

    bool IsPassive()   const
    {
        return type == AbilityType::Passive || type == AbilityType::PassiveChance;
    }
    bool IsClickable() const { return !IsPassive(); }

    static const char* TypeName(AbilityType t)
    {
        switch (t)
        {
            case AbilityType::Passive:       return "Пассивная";
            case AbilityType::PassiveChance: return "Пассивная (шанс)";
            case AbilityType::Active:        return "Активная";
            case AbilityType::Toggle:        return "Переключаемая";
            case AbilityType::Channeled:     return "Поддерживаемая";
        }
        return "?";
    }

    static const char* TargetName(AbilityTarget t)
    {
        switch (t)
        {
            case AbilityTarget::None:  return "Без цели";
            case AbilityTarget::Self:  return "На себя";
            case AbilityTarget::Unit:  return "Цель-юнит";
            case AbilityTarget::Point: return "Цель-точка";
            case AbilityTarget::Area:  return "По области";
        }
        return "?";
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

    std::string name;
    std::string description;
    char        iconLetter;
    sf::Color   iconColor;
    int         stack;

    bool Empty() const { return name.empty(); }
};