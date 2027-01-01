// HeroesList.h — герои, перенесённые из карты Warcraft III «ArenaGS 1.28» (war3map.w3u)
// Сгенерировано scripts/gen_wc3_heroes.py. Имена, описания и статы — из редактора карты.
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

enum class HeroesListPrimary { Strength, Agility, Intelligence };

struct HeroesListEntry
{
    const wchar_t* name;
    const wchar_t* desc;        // описание из карты (Плюсы/Минусы/статы)
    HeroesListPrimary    primary;
    int   str, agi, intel;
    float strG, agiG, intG;    // прирост за уровень
    float attackRange;
    bool  ranged;
};

class HeroesList
{
public:
    static const std::vector<HeroesListEntry>& All();
};
