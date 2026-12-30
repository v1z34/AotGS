#pragma once
#include "Ability.h"
#include <vector>

class AbilityFactory
{
public:

    static Ability MakeStunShot();
    static Ability MakeEndurance();
    static Ability MakeCritStrike();
	static Ability MakeFireLeap();
	static Ability MakeStatPassive(const sf::String& name, const sf::String& desc,
    char iconLetter, sf::Color iconColor,
    const StatBonus& bonus);

    static Ability MakeDodgePassive(float pct);
    static Ability MakeLifestealPassive(float physPct, float magicPct);
    static Ability MakeStunPassive(float chance, float duration);
    static Ability MakeBurnPassive(float dps, float radius);
    static Ability MakeSlowAttackPassive(float pct, float duration);
    static Ability MakeResistPassive(float physPct, float magicPct);
    static Ability MakeAttributesPassive(float str, float agi, float intel);
    static Ability MakeAuraPassive(const sf::String& name, char iconLetter,
                                   sf::Color iconColor, float radius,
                                   const StatBonus& allyBonus);

    static std::vector<Ability> MakeMageSet();
};