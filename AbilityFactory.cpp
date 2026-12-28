#include "AbilityFactory.h"

Ability AbilityFactory::MakeStunShot()
{
    Ability a;
    a.name        = L"Оглушающий выстрел";
    a.description = L"Выпускает снаряд в указанного врага.\n"
                    L"Наносит 40 урона и оглушает на 2 секунды.";
    a.iconLetter  = 'S';
    a.iconColor   = sf::Color(255, 220, 60);
    a.hotkeyLabel = L"Q";
    a.type        = AbilityType::Active;
    a.target      = AbilityTarget::Unit;
    a.range       = 700.f;
    a.manaCost    = 35;
    a.cooldown    = 6.f;
    a.effectId    = EffectId::StunShot;
    a.damage      = 40;
    a.stunDuration = 2.f;
	a.owner = AbilityOwner::Hero;
    return a;
}

Ability AbilityFactory::MakeEndurance()
{
    Ability a;
    a.name        = L"Выносливость";
    a.description = L"Пассивная: +10% к максимальному здоровью.";
    a.iconLetter  = 'E';
    a.iconColor   = sf::Color(80, 160, 80);
    a.type        = AbilityType::Passive;
	a.owner = AbilityOwner::Hero;
    return a;
}

Ability AbilityFactory::MakeCritStrike()
{
    Ability a;
    a.name        = L"Критический удар";
    a.description = L"Пассивная: с шансом 25% обычная атака\n"
                    L"наносит двойной урон.";
    a.iconLetter  = 'C';
    a.iconColor   = sf::Color(200, 50, 50);
    a.type        = AbilityType::PassiveChance;
    a.passiveChance = 0.25f;
	a.owner = AbilityOwner::Hero;
    return a;
}

Ability AbilityFactory::MakeFireLeap()
{
    Ability a;
    a.name        = L"Прыжок огня";
    a.description = L"Используя силы огня герой мгновенно перемещается в указанное место, "
                    L"обжигая противников рядом с героем, а также замедляет их.\n"
                    L"Дальность 400/500/600/700.";
    a.iconLetter  = 'W';
    a.iconColor   = sf::Color(220, 80, 40);
    a.hotkeyLabel = L"W";
    a.type        = AbilityType::Active;
    a.target      = AbilityTarget::Point;
    a.owner       = AbilityOwner::Hero;
    a.effectId    = EffectId::FireLeap;
    a.maxLevel    = 4;
    a.currentLevel = 1;
    a.radius      = 150.f;
    a.manaCost    = 50;
    a.slowDuration = 2.f;

    a.damageByLevel[0] = 30.f;  a.damageByLevel[1] = 60.f;
    a.damageByLevel[2] = 90.f;  a.damageByLevel[3] = 120.f;

    a.slowByLevel[0] = 0.20f;   a.slowByLevel[1] = 0.30f;
    a.slowByLevel[2] = 0.40f;   a.slowByLevel[3] = 0.50f;

    a.rangeByLevel[0] = 400.f;  a.rangeByLevel[1] = 500.f;
    a.rangeByLevel[2] = 600.f;  a.rangeByLevel[3] = 700.f;

    a.cooldownByLevel[0] = 24.f; a.cooldownByLevel[1] = 21.f;
    a.cooldownByLevel[2] = 18.f; a.cooldownByLevel[3] = 15.f;

    a.SetLevel(1);
    return a;
}

std::vector<Ability> AbilityFactory::MakeMageSet()
{
    std::vector<Ability> list;
    list.push_back(MakeStunShot());
    list.push_back(MakeEndurance());
    list.push_back(MakeCritStrike());
    return list;
}