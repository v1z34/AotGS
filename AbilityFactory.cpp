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
    a.name = L"Выносливость";
    a.description = L"Пассивная: +10% к максимальному здоровью.";
    a.iconLetter = 'E';
    a.iconColor = sf::Color(80, 160, 80);
    a.type = AbilityType::Passive;
    a.owner = AbilityOwner::Hero;
    a.bonus.hpPct = 10.f;
    return a;
}

Ability AbilityFactory::MakeCritStrike()
{
    Ability a;
    a.name = L"Критический удар";
    a.description = L"Пассивная: с шансом 25% обычная атака наносит двойной урон.";
    a.iconLetter = 'C';
    a.iconColor = sf::Color(200, 50, 50);
    a.type = AbilityType::PassiveChance;
    a.passiveChance = 0.25f;
    a.owner = AbilityOwner::Hero;
    a.hotkeyLabel = L"C";
    a.bonus.critChancePct = 25.f;
    a.bonus.critDamagePct = 100.f;
    return a;
}

Ability AbilityFactory::MakeFireLeap()
{
    Ability a;
    a.name = L"Прыжок огня";
    a.description = L"Используя силы огня герой мгновенно перемещается в указанное место, "
                    L"обжигая противников рядом с героем, а также замедляет их.\n"
                    L"Дальность 400/500/600/700.";
    a.iconLetter = 'W'; a.iconColor = sf::Color(220, 80, 40);
    a.hotkeyLabel = L"W"; a.type = AbilityType::Active;
    a.target = AbilityTarget::Point; a.owner = AbilityOwner::Hero;
    a.effectId = EffectId::FireLeap;
    a.maxLevel = 4; a.radius = 150.f; a.manaCost = 50; a.slowDuration = 2.f;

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

Ability AbilityFactory::MakeStatPassive(const sf::String& name, const sf::String& desc,
                                        char iconLetter, sf::Color iconColor,
                                        const StatBonus& bonus)
{
    Ability a;
    a.name = name;
    a.description = desc;
    a.iconLetter = iconLetter;
    a.iconColor = iconColor;
    a.type = AbilityType::Passive;
    a.owner = AbilityOwner::Hero;
    a.bonus = bonus;
    return a;
}

Ability AbilityFactory::MakeDodgePassive(float pct)
{
    StatBonus b; b.dodgePct = pct;
    return MakeStatPassive(L"Уклонение", L"Шанс уклониться от атаки.",
                           'D', sf::Color(120, 200, 120), b);
}

Ability AbilityFactory::MakeLifestealPassive(float physPct, float magicPct)
{
    StatBonus b; b.lifestealPhysPct = physPct; b.lifestealMagicPct = magicPct;
    return MakeStatPassive(L"Вампиризм", L"Часть урона возвращается здоровьем.",
                           'V', sf::Color(180, 60, 80), b);
}

Ability AbilityFactory::MakeStunPassive(float chance, float duration)
{
    StatBonus b; b.stunChancePct = chance; b.stunDuration = duration;
    return MakeStatPassive(L"Оглушающий удар", L"Атака может оглушить цель.",
                           'O', sf::Color(255, 220, 80), b);
}

Ability AbilityFactory::MakeBurnPassive(float dps, float radius)
{
    StatBonus b; b.burnDps = dps; b.burnRadius = radius;
    return MakeStatPassive(L"Горение", L"Периодически обжигает врагов рядом.",
                           'B', sf::Color(255, 120, 40), b);
}

Ability AbilityFactory::MakeSlowAttackPassive(float pct, float duration)
{
    StatBonus b; b.slowOnHitPct = pct; b.slowOnHitDuration = duration;
    return MakeStatPassive(L"Ледяные атаки", L"Атаки замедляют цель.",
                           'S', sf::Color(140, 200, 255), b);
}

Ability AbilityFactory::MakeResistPassive(float physPct, float magicPct)
{
    StatBonus b; b.physResistPct = physPct; b.magicResistPct = magicPct;
    return MakeStatPassive(L"Стойкость", L"Сопротивление физ. и маг. урону.",
                           'R', sf::Color(160, 160, 180), b);
}

Ability AbilityFactory::MakeAttributesPassive(float str, float agi, float intel)
{
    StatBonus b; b.strFlat = str; b.agiFlat = agi; b.intFlat = intel;
    return MakeStatPassive(L"Комплекс характеристик", L"+Сила, +Ловкость, +Разум.",
                           'T', sf::Color(200, 180, 80), b);
}

Ability AbilityFactory::MakeAuraPassive(const sf::String& name, char iconLetter,
                                        sf::Color iconColor, float radius,
                                        const StatBonus& allyBonus)
{
    Ability a;
    a.name = name;
    a.description = L"Аура: усиливает союзников в радиусе.";
    a.iconLetter = iconLetter;
    a.iconColor = iconColor;
    a.type = AbilityType::Passive;
    a.owner = AbilityOwner::Hero;
    a.isAura = true;
    a.auraRadius = radius;
    a.bonus = allyBonus;
    return a;
}