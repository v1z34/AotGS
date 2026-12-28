#pragma execution_character_set("utf-8")
#include "AbilityFactory.h"

Ability AbilityFactory::MakeStunShot()
{
    Ability a;
    a.name        = "Оглушающий выстрел";
    a.description = "Выпускает снаряд в указанного врага.\n"
                    "Наносит 40 урона и оглушает на 2 секунды.";
    a.iconLetter  = 'S';
    a.iconColor   = sf::Color(255, 220, 60);
    a.hotkeyLabel = "Q";
    a.type        = AbilityType::Active;
    a.target      = AbilityTarget::Unit;
    a.range       = 700.f;
    a.manaCost    = 35;
    a.cooldown    = 6.f;
    a.effectId    = EffectId::StunShot;
    a.damage      = 40;
    a.stunDuration = 2.f;
    return a;
}

Ability AbilityFactory::MakeEndurance()
{
    Ability a;
    a.name        = "Выносливость";
    a.description = "Пассивная: +10% к максимальному здоровью.";
    a.iconLetter  = 'E';
    a.iconColor   = sf::Color(80, 160, 80);
    a.type        = AbilityType::Passive;
    return a;
}

Ability AbilityFactory::MakeCritStrike()
{
    Ability a;
    a.name        = "Критический удар";
    a.description = "Пассивная: с шансом 25% обычная атака\nнаносит двойной урон.";
    a.iconLetter  = 'C';
    a.iconColor   = sf::Color(200, 50, 50);
    a.type        = AbilityType::PassiveChance;
    a.passiveChance = 0.25f;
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