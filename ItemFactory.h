// ItemFactory.h
#pragma once
#include "Ability.h"
#include <vector>

class ItemFactory
{
public:
    static std::vector<Item> MakeCatalog();
};