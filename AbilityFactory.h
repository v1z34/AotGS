#pragma once
#pragma execution_character_set("utf-8")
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