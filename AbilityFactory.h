#pragma once
#include "Ability.h"
#include <vector>

class AbilityFactory
{
public:
    static Ability MakeStunShot();
    static Ability MakeEndurance();
    static Ability MakeCritStrike();

    static std::vector<Ability> MakeMageSet();
};