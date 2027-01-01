// DataList.h — данные, перенесённые из карты Warcraft III «ArenaGS 1.28»
// (редактор объектов: war3map.w3u / war3map.w3t, извлечено StormLib).
// Сгенерировано автоматически: scripts/parse_w3_objects.py + генератор ниже.
#pragma once
#include "OverHead.h"
#include <SFML/Graphics.hpp>
#include <vector>

// Крип из карты WC3 (урон: WC3-кости -> мин/макс)
struct DataListCreep
{
    const wchar_t* name;
    int hp;
    int dmgMin;
    int dmgMax;
    int level;
};

// Предмет из карты WC3 (имя и подсказка; статы в карте задавались триггерами)
struct DataListItem
{
    const wchar_t* name;
    const wchar_t* tooltip;
};

class DataList
{
public:
    static const std::vector<DataListCreep>& Creeps();
    static const std::vector<DataListItem>& Items();
    // Случайный крип с HP в диапазоне (враги волн)
    static const DataListCreep* PickCreep(int minHp, int maxHp);
};
