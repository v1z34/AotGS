#pragma once
#include "OverHead.h"
#include "PassiveStats.h"

enum class AbilityType { Passive, PassiveChance, Active, Toggle, Channeled };
enum class AbilityTarget { None, Self, Unit, Point, Area };
enum class EffectId { None, StunShot, FireLeap };
enum class AbilityOwner { Hero, Unit, Item };

class Ability
{
public:
    Ability()
        : iconLetter('?'), iconColor(sf::Color(128, 128, 128)),
          type(AbilityType::Active), target(AbilityTarget::None),
          owner(AbilityOwner::Hero), maxLevel(1), currentLevel(1),
          range(0.f), radius(0.f), manaCost(0), cooldown(0.f),
          passiveChance(0.f), cooldownLeft(0.f), toggled(false),
          effectId(EffectId::None), damage(0), stunDuration(0.f),
          slowPercent(0.f), slowDuration(0.f),
		  bonus(), isAura(false), auraRadius(0.f)
    {
        for (int i = 0; i < 4; ++i)
        {
            damageByLevel[i] = 0.f;
            slowByLevel[i] = 0.f;
            rangeByLevel[i] = 0.f;
            cooldownByLevel[i] = 0.f;
        }
    }

    sf::String name, description;
    char       iconLetter;
    sf::Color  iconColor;
    sf::String hotkeyLabel;
    EffectId   effectId;
    AbilityType   type;
    AbilityTarget target;
    AbilityOwner  owner;
	StatBonus bonus;
    bool      isAura;
    float     auraRadius;

    int   maxLevel, currentLevel;
    float damageByLevel[4], slowByLevel[4], rangeByLevel[4], cooldownByLevel[4];

    float range, radius, cooldown, passiveChance, stunDuration, slowPercent, slowDuration;
    int   manaCost, damage;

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

    bool IsPassive() const { return type == AbilityType::Passive || type == AbilityType::PassiveChance; }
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

enum class ItemCategory
{
    Strength,   // силачи / танки
    Intellect,  // разум / маг. урон
    Agility,    // ловкачи / физ. урон / криты
    Other       // расходники, сборные, разное
};

class Item
{
public:
    Item()
        : id(-1),
          iconLetter('?'), iconColor(sf::Color(128, 128, 128)),
          stack(0), price(0),
          charges(0), maxCharges(0),
          category(ItemCategory::Other),
          usable(false), passive(false), shopItem(false),
          bonus(),
          useHp(0), useMp(0), revive(false),
          useBuff(), buffDuration(0.f)
    {}

    int        id;
    sf::String name;
    sf::String description;
    char       iconLetter;
    sf::Color  iconColor;
    int        stack;

    int        price;
    int        charges;
    int        maxCharges;
    ItemCategory category;
    bool       usable;     // кликабельный (юзабельный, с зарядами)
    bool       passive;    // всегда действует, не кликается
    bool       shopItem;   // продаётся в магазине
    StatBonus  bonus;      // бонусы, пока предмет в инвентаре

    // ─── Эффекты расходников (при использовании) ───
    int        useHp;          // сколько HP восстановит
    int        useMp;          // сколько маны восстановит
    bool       revive;         // возрождает павшего героя
    StatBonus  useBuff;        // временный бонус при использовании
    float      buffDuration;   // длительность временного бонуса (сек)

    std::vector<int> components; // id ингредиентов для сборки (пусто — обычный)

    bool Empty() const { return name.isEmpty(); }
    bool IsRecipe() const { return !components.empty(); }
};