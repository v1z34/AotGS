#pragma once
#include "HeroBlueprint.h"
#include "AbilityFactory.h"

class HeroFactory
{
public:
    static HeroBlueprint MakePyzhunets()
    {
        HeroBlueprint bp;
        bp.name  = L"Прыгунец";
        bp.color = sf::Color(210, 90, 70);
        bp.primary = PrimaryAttribute::Agility;

        bp.baseStr = 17;  bp.baseAgi = 19;  bp.baseInt = 16;
        bp.gainStr = 2.0f; bp.gainAgi = 2.5f; bp.gainInt = 1.5f;

        bp.baseHp = 218;   // 218 + 17*14 = 456 HP
        bp.baseMp = 0;     // 0 + 16*14 = 224 MP
        bp.baseHpRegen = 0.5f;
        bp.baseMpRegen = 0.5f;
        bp.baseArmor = 0.f;
        bp.baseAttackSpeed = 1.0f;
        bp.moveSpeed = 200.f;
        bp.attackRange = 100.f;
        bp.damageMin = 25;
        bp.damageMax = 35;
        bp.attackRanged = false;

        bp.abilities.push_back(AbilityFactory::MakeStunShot());   // idx 0, Q
		bp.abilities.push_back(AbilityFactory::MakeFireLeap());   // idx 1, W
		bp.abilities.push_back(AbilityFactory::MakeEndurance());  // idx 2, E
		bp.abilities.push_back(AbilityFactory::MakeCritStrike()); // idx 3, R
        return bp;
    }
};