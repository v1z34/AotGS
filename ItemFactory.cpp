#include "ItemFactory.h"

namespace
{
    Item MakeBase(int id, const sf::String& name, const sf::String& desc,
                  char icon, sf::Color color, int price,
                  ItemCategory cat, const StatBonus& bonus,
                  bool shopItem = true, bool passive = true)
    {
        Item it;
        it.id = id;
        it.name = name;
        it.description = desc;
        it.iconLetter = icon;
        it.iconColor = color;
        it.price = price;
        it.category = cat;
        it.bonus = bonus;
        it.stack = 1;
        it.passive = passive;
        it.usable = !passive;
        it.shopItem = shopItem;
        return it;
    }

	Item MakeSimple(int id, const sf::String& name, const sf::String& desc,
                    char icon, sf::Color color, int price,
                    ItemCategory cat, const StatBonus& bonus)
    {
        Item it;
        it.id = id;
        it.name = name;
        it.description = desc;
        it.iconLetter = icon;
        it.iconColor = color;
        it.price = price;
        it.category = cat;
        it.bonus = bonus;
        it.stack = 1;
        it.passive = true;
        it.usable = false;
        it.shopItem = true;
        return it;
    }

    Item MakeRecipe(int id, const sf::String& name, const sf::String& desc,
                    char icon, sf::Color color,
                    ItemCategory cat, const StatBonus& bonus,
                    int c1, int c2, int c3 = -1, int c4 = -1)
    {
        Item it = MakeBase(id, name, desc, icon, color, 0, cat, bonus, false, true);
        it.components.push_back(c1);
        it.components.push_back(c2);
        if (c3 >= 0) it.components.push_back(c3);
        if (c4 >= 0) it.components.push_back(c4);
        return it;
    }

    Item MakeUsable(int id, const sf::String& name, const sf::String& desc,
                    char icon, sf::Color color, int price,
                    int charges, int useHp, int useMp,
                    ItemCategory cat = ItemCategory::Other,
                    float buffDur = 0.f, const StatBonus& buff = StatBonus(),
                    bool revive = false)
    {
        Item it;
        it.id = id;
        it.name = name;
        it.description = desc;
        it.iconLetter = icon;
        it.iconColor = color;
        it.price = price;
        it.category = cat;
        it.stack = 1;
        it.charges = charges;
        it.maxCharges = charges;
        it.usable = true;
        it.passive = false;
        it.shopItem = true;
        it.useHp = useHp;
        it.useMp = useMp;
        it.buffDuration = buffDur;
        it.useBuff = buff;
        it.revive = revive;
        return it;
    }

    // Уровневые предметы (Трезубец 1..5, Клинок опустошителя 1..3 и т.п.)
    void AddTiered(std::vector<Item>& list, int baseId, int levels,
                   const wchar_t* baseName, char icon, sf::Color color,
                   ItemCategory cat,
                   float baseDmg, float dmgStep,
                   float baseAgi, float agiStep,
                   int basePrice, int priceStep,
                   bool withLevelSuffix = true)
    {
        for (int lvl = 1; lvl <= levels; ++lvl)
        {
            StatBonus b;
            b.damageFlat = baseDmg + dmgStep * (lvl - 1);
            if (baseAgi > 0.f) b.agiFlat = baseAgi + agiStep * (lvl - 1);

            wchar_t nameBuf[128];
            if (withLevelSuffix)
                swprintf(nameBuf, 128, L"%ls (Уровень %d)", baseName, lvl);
            else
                swprintf(nameBuf, 128, L"%ls", baseName);

            wchar_t descBuf[256];
            swprintf(descBuf, 256, L"+%.0f к урону%s.", b.damageFlat,
                     b.agiFlat > 0.f ? L", бонус к ловкости" : L"");

            list.push_back(MakeBase(baseId + lvl, sf::String(nameBuf),
                sf::String(descBuf), icon, color,
                basePrice + priceStep * (lvl - 1), cat, b));
        }
    }
}

std::vector<Item> ItemFactory::MakeCatalog()
{
    std::vector<Item> list;

    // ═════════════════════════════════════════════════════════
    //  СИЛА / ТАНК (1000+)
    // ═════════════════════════════════════════════════════════
    {
        StatBonus b; b.armorFlat = 2.f;
        list.push_back(MakeBase(1001, L"Защитные наручи", L"+2 к защите.",
            'H', sf::Color(150, 150, 170), 150, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.armorFlat = 3.f; b.hpFlat = 40.f;
        list.push_back(MakeBase(1002, L"Защитный плащ", L"+3 брони, +40 HP.",
            'P', sf::Color(120, 140, 160), 220, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.armorFlat = 3.f;
        list.push_back(MakeBase(1003, L"Неудобный щит", L"+3 к защите.",
            'U', sf::Color(140, 140, 130), 180, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.armorFlat = 4.f; b.dodgePct = 5.f;
        list.push_back(MakeBase(1004, L"Скользкий щит", L"+4 брони, +5% уклонения.",
            'C', sf::Color(130, 200, 210), 320, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.armorFlat = 2.f; b.hpFlat = 50.f;
        list.push_back(MakeBase(1005, L"Щит всадника", L"+2 брони, +50 HP.",
            'V', sf::Color(160, 150, 120), 260, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.armorFlat = 1.f; b.hpFlat = 25.f;
        list.push_back(MakeBase(1006, L"Щит крестьянина", L"+1 брони, +25 HP.",
            'K', sf::Color(170, 160, 130), 100, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.armorFlat = 3.f;
        list.push_back(MakeBase(1007, L"Скользкий щит", L"+3 брони.",
            'U', sf::Color(140, 190, 200), 200, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.armorFlat = 5.f; b.hpFlat = 100.f;
        list.push_back(MakeBase(1008, L"Морозный щит", L"+5 брони, +100 HP.",
            'M', sf::Color(140, 200, 240), 420, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.armorFlat = 4.f; b.physResistPct = 10.f;
        list.push_back(MakeBase(1009, L"Обжигающий щит", L"+4 брони, +10% физ. сопр.",
            'O', sf::Color(240, 120, 50), 380, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.hpFlat = 120.f; b.hpPct = 5.f; b.armorFlat = 3.f;
        list.push_back(MakeBase(1010, L"Щит грома", L"+120 HP, +5% HP, +3 брони.",
            'G', sf::Color(200, 200, 100), 480, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.hpFlat = 150.f; b.armorFlat = 5.f; b.magicResistPct = 15.f;
        list.push_back(MakeBase(1011, L"Щит Н. Тесла", L"+150 HP, +5 брони, +15% маг. сопр.",
            'T', sf::Color(120, 180, 255), 550, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.hpPct = 15.f; b.armorFlat = 5.f; b.physResistPct = 15.f;
        list.push_back(MakeBase(1012, L"Щит непобедимого", L"+15% HP, +5 брони, +15% физ. сопр.",
            'H', sf::Color(230, 210, 120), 800, ItemCategory::Strength, b, false));
    }
    {
        StatBonus b; b.armorFlat = 4.f; b.strFlat = 4.f;
        list.push_back(MakeBase(1013, L"Доспех рыцаря", L"+4 брони, +4 силы.",
            'D', sf::Color(160, 170, 190), 450, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.strFlat = 5.f; b.hpFlat = 80.f;
        list.push_back(MakeBase(1014, L"Кираса боли", L"+5 силы, +80 HP.",
            'K', sf::Color(180, 60, 60), 350, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.strFlat = 6.f; b.hpPct = 5.f;
        list.push_back(MakeBase(1015, L"Наплечье огра", L"+6 силы, +5% HP.",
            'O', sf::Color(160, 130, 90), 420, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.strFlat = 8.f; b.armorFlat = 2.f;
        list.push_back(MakeBase(1016, L"Наплечье разорителя", L"+8 силы, +2 брони.",
            'R', sf::Color(200, 80, 80), 520, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.hpRegenFlat = 4.f; b.hpPct = 10.f;
        list.push_back(MakeBase(1017, L"Печать выносливости", L"+4 регена HP, +10% HP.",
            'V', sf::Color(100, 180, 100), 380, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.hpFlat = 120.f; b.hpRegenFlat = 3.f;
        list.push_back(MakeBase(1018, L"Шлем плотояда", L"+120 HP, +3 регена HP.",
            'W', sf::Color(160, 80, 80), 400, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.hpFlat = 100.f; b.strFlat = 4.f;
        list.push_back(MakeBase(1019, L"Шлем завоевания", L"+100 HP, +4 силы.",
            'Z', sf::Color(180, 140, 90), 420, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.hpFlat = 150.f; b.armorFlat = 3.f;
        list.push_back(MakeBase(1020, L"Панцирь неруба", L"+150 HP, +3 брони.",
            'P', sf::Color(120, 140, 120), 480, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.strFlat = 7.f; b.hpFlat = 100.f; b.hpRegenFlat = 2.f;
        list.push_back(MakeBase(1021, L"Каменное лицо", L"+7 силы, +100 HP, +2 регена.",
            'K', sf::Color(140, 140, 150), 500, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.hpPct = 8.f; b.hpRegenFlat = 2.f;
        list.push_back(MakeBase(1022, L"Подкова единорога", L"+8% HP, +2 регена HP.",
            'P', sf::Color(220, 200, 230), 360, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.moveSpeedFlat = 20.f; b.armorFlat = 2.f;
        list.push_back(MakeBase(1023, L"Сапоги уверенности", L"+20 скорости, +2 брони.",
            'C', sf::Color(140, 140, 160), 300, ItemCategory::Strength, b));
    }
    {
        StatBonus b; b.armorFlat = 3.f; b.physResistPct = 8.f;
        list.push_back(MakeBase(1024, L"Каменный доспех", L"+3 брони, +8% физ. сопр.",
            'K', sf::Color(150, 150, 130), 350, ItemCategory::Strength, b));
    }

    // ═════════════════════════════════════════════════════════
    //  ЛОВКОСТЬ / ФИЗ. УРОН (2000+)
    // ═════════════════════════════════════════════════════════
    {
        StatBonus b; b.agiFlat = 2.f;
        list.push_back(MakeBase(2001, L"Тапок", L"+2 к ловкости.",
            'T', sf::Color(120, 180, 120), 150, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.attackSpeedPct = 10.f;
        list.push_back(MakeBase(2002, L"Магический шнурок", L"+10% к скорости атаки.",
            'M', sf::Color(180, 160, 60), 200, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.strFlat = 5.f;
        list.push_back(MakeBase(2003, L"Жопа медведя", L"+5 к силе.",
            'J', sf::Color(160, 100, 60), 250, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.agiFlat = 2.f; b.attackSpeedPct = 5.f;
        list.push_back(MakeBase(2004, L"Амулет скорости", L"+2 ловкости, +5% ск. атаки.",
            'A', sf::Color(140, 200, 160), 220, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 10.f;
        list.push_back(MakeBase(2005, L"Железный меч", L"+10 к урону.",
            'J', sf::Color(170, 170, 180), 200, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 15.f;
        list.push_back(MakeBase(2006, L"Золотой меч", L"+15 к урону.",
            'Z', sf::Color(230, 200, 90), 320, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 12.f; b.critChancePct = 8.f;
        list.push_back(MakeBase(2007, L"Меч справедливости", L"+12 урона, +8% крита.",
            'C', sf::Color(200, 180, 120), 350, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 8.f; b.critChancePct = 5.f;
        list.push_back(MakeBase(2008, L"Острое лезвие", L"+8 урона, +5% крита.",
            'O', sf::Color(200, 210, 220), 240, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.attackSpeedPct = 8.f; b.damageFlat = 6.f;
        list.push_back(MakeBase(2009, L"Заточка вора", L"+8% ск. атаки, +6 урона.",
            'Z', sf::Color(140, 140, 100), 260, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.dodgePct = 10.f; b.agiFlat = 3.f;
        list.push_back(MakeBase(2010, L"Когти убийцы", L"+10% уклонения, +3 ловкости.",
            'K', sf::Color(180, 80, 100), 380, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 14.f; b.attackSpeedPct = 6.f;
        list.push_back(MakeBase(2011, L"Клинок мастера", L"+14 урона, +6% ск. атаки.",
            'K', sf::Color(190, 210, 230), 420, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 16.f; b.attackSpeedPct = 8.f;
        list.push_back(MakeBase(2012, L"Большое копьё", L"+16 урона, +8% ск. атаки.",
            'B', sf::Color(160, 180, 200), 450, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 10.f; b.attackSpeedPct = 10.f;
        list.push_back(MakeBase(2013, L"Счастливая руна", L"+10 урона, +10% ск. атаки.",
            'R', sf::Color(200, 200, 100), 300, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 12.f; b.armorFlat = 1.f;
        list.push_back(MakeBase(2014, L"Топор гладиатора", L"+12 урона, +1 брони.",
            'T', sf::Color(180, 140, 100), 380, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 8.f; b.agiFlat = 2.f;
        list.push_back(MakeBase(2015, L"Топор лесоруба", L"+8 урона, +2 ловкости.",
            'L', sf::Color(150, 120, 80), 220, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 18.f; b.strFlat = 3.f;
        list.push_back(MakeBase(2016, L"Секира великана", L"+18 урона, +3 силы.",
            'C', sf::Color(200, 100, 60), 520, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 20.f; b.critDamagePct = 25.f;
        list.push_back(MakeBase(2017, L"Огненная секира", L"+20 урона, +25% крит. урона.",
            'O', sf::Color(255, 100, 40), 620, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 10.f; b.attackSpeedPct = 5.f;
        list.push_back(MakeBase(2018, L"Зеркальный клинок", L"+10 урона, +5% ск. атаки.",
            'Z', sf::Color(200, 220, 240), 380, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 15.f; b.lifestealPhysPct = 10.f;
        list.push_back(MakeBase(2019, L"Кровавый губитель", L"+15 урона, +10% физ. вампиризма.",
            'V', sf::Color(180, 40, 60), 600, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 20.f; b.lifestealPhysPct = 15.f;
        list.push_back(MakeBase(2020, L"Кровавый губитель'", L"+20 урона, +15% физ. вампиризма.",
            'V', sf::Color(200, 30, 50), 0, ItemCategory::Agility, b, false));
    }
    {
        StatBonus b; b.attackSpeedPct = 15.f; b.damageFlat = 5.f;
        list.push_back(MakeBase(2021, L"Лапа вурдалака", L"+15% ск. атаки, +5 урона.",
            'L', sf::Color(140, 160, 100), 420, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.attackSpeedPct = 20.f;
        list.push_back(MakeBase(2022, L"Меч бешенства", L"+20% к скорости атаки.",
            'B', sf::Color(255, 140, 60), 500, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 12.f; b.armorFlat = 2.f;
        list.push_back(MakeBase(2023, L"Меч бронерез", L"+12 урона, +2 брони.",
            'B', sf::Color(200, 160, 100), 440, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 14.f; b.critChancePct = 10.f;
        list.push_back(MakeBase(2024, L"Меч потрошителя", L"+14 урона, +10% крита.",
            'P', sf::Color(200, 80, 80), 520, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.attackSpeedPct = 18.f; b.agiFlat = 3.f;
        list.push_back(MakeBase(2025, L"Перчатки Соньки", L"+18% ск. атаки, +3 ловкости.",
            'P', sf::Color(200, 150, 180), 460, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.dodgePct = 15.f; b.moveSpeedPct = 5.f;
        list.push_back(MakeBase(2026, L"Кольцо Гудини", L"+15% уклонения, +5% скорости.",
            'K', sf::Color(120, 200, 180), 450, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.moveSpeedFlat = 25.f; b.agiFlat = 2.f;
        list.push_back(MakeBase(2027, L"Обувь Блинкера Реджи", L"+25 скорости, +2 ловкости.",
            'O', sf::Color(120, 200, 200), 400, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.moveSpeedFlat = 15.f; b.attackSpeedPct = 8.f;
        list.push_back(MakeBase(2028, L"Нога шустрика", L"+15 скорости, +8% ск. атаки.",
            'H', sf::Color(160, 200, 140), 320, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.moveSpeedFlat = 25.f; b.attackSpeedPct = 12.f;
        list.push_back(MakeBase(2029, L"Нога шустрика'", L"+25 скорости, +12% ск. атаки.",
            'H', sf::Color(180, 220, 160), 0, ItemCategory::Agility, b, false));
    }
    {
        StatBonus b; b.moveSpeedPct = 12.f; b.attackSpeedPct = 10.f;
        list.push_back(MakeBase(2030, L"Скороходы", L"+12% скорости, +10% ск. атаки.",
            'C', sf::Color(160, 210, 210), 360, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.moveSpeedFlat = 20.f;
        list.push_back(MakeBase(2031, L"Бегунок", L"+20 скорости.",
            'B', sf::Color(140, 200, 140), 180, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.attackSpeedPct = 12.f; b.dodgePct = 5.f;
        list.push_back(MakeBase(2032, L"Сгусток скорости", L"+12% ск. атаки, +5% уклонения.",
            'C', sf::Color(140, 220, 200), 340, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 10.f; b.damagePct = 5.f;
        list.push_back(MakeBase(2033, L"Печать воров", L"+10 урона, +5% урона.",
            'P', sf::Color(140, 140, 100), 340, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 16.f; b.damagePct = 5.f;
        list.push_back(MakeBase(2034, L"Рассекатель беды", L"+16 урона, +5% урона.",
            'R', sf::Color(220, 180, 120), 560, ItemCategory::Agility, b));
    }
    // Трезубцы 1..5 генерируются через AddTiered ниже (id 2101..2105)
    {
        StatBonus b; b.damageFlat = 20.f; b.strFlat = 6.f;
        list.push_back(MakeBase(2036, L"Молот Валуева", L"+20 урона, +6 силы.",
            'M', sf::Color(180, 160, 140), 500, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 25.f; b.strFlat = 8.f;
        list.push_back(MakeBase(2037, L"Молот Валуева'", L"+25 урона, +8 силы.",
            'M', sf::Color(200, 180, 160), 0, ItemCategory::Agility, b, false));
    }
    {
        StatBonus b; b.damageFlat = 12.f; b.agiFlat = 2.f;
        list.push_back(MakeBase(2038, L"Лук охотника", L"+12 урона, +2 ловкости.",
            'L', sf::Color(180, 160, 100), 360, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 10.f; b.critChancePct = 10.f;
        list.push_back(MakeBase(2039, L"Ключ крови", L"+10 урона, +10% крита.",
            'K', sf::Color(200, 60, 80), 420, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.critChancePct = 12.f; b.damageFlat = 8.f;
        list.push_back(MakeBase(2040, L"Тайна смерти", L"+12% крита, +8 урона.",
            'T', sf::Color(140, 100, 160), 500, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.damageFlat = 22.f; b.attackSpeedPct = 10.f;
        list.push_back(MakeBase(2041, L"Собиратель крови", L"+22 урона, +10% ск. атаки.",
            'C', sf::Color(180, 50, 50), 620, ItemCategory::Agility, b));
    }
    {
        StatBonus b; b.attackSpeedPct = 10.f; b.moveSpeedPct = 8.f;
        list.push_back(MakeBase(2042, L"Медаль стремления", L"+10% ск. атаки, +8% скорости.",
            'M', sf::Color(220, 200, 100), 450, ItemCategory::Agility, b));
    }

    // ═════════════════════════════════════════════════════════
    //  РАЗУМ / МАГИЯ (3000+)
    // ═════════════════════════════════════════════════════════
    {
        StatBonus b; b.intFlat = 3.f; b.manaRegenFlat = 1.f;
        list.push_back(MakeBase(3001, L"Амулет повторения", L"+3 разума, +1 реген маны.",
            'A', sf::Color(100, 140, 220), 260, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 5.f; b.manaPct = 10.f;
        list.push_back(MakeBase(3002, L"Амулет превращения", L"+5 разума, +10% маны.",
            'A', sf::Color(140, 100, 220), 380, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 7.f; b.manaFlat = 120.f;
        list.push_back(MakeBase(3003, L"Амулет прилива знаний", L"+7 разума, +120 маны.",
            'A', sf::Color(80, 160, 255), 480, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 10.f; b.manaRegenPct = 20.f;
        list.push_back(MakeBase(3004, L"Глаз Зевса", L"+10 разума, +20% регена маны.",
            'G', sf::Color(255, 220, 100), 650, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.magicResistPct = 20.f; b.dodgePct = 5.f;
        list.push_back(MakeBase(3005, L"Жезл неприкосновенности", L"+20% маг. сопр., +5% уклонения.",
            'J', sf::Color(200, 200, 255), 520, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 8.f; b.magicResistPct = 10.f;
        list.push_back(MakeBase(3006, L"Зеркальный скипетр", L"+8 разума, +10% маг. сопр.",
            'Z', sf::Color(180, 220, 240), 500, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 4.f; b.manaRegenFlat = 2.f;
        list.push_back(MakeBase(3007, L"Магический кубок", L"+4 разума, +2 регена маны.",
            'M', sf::Color(100, 180, 240), 320, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.hpRegenFlat = 6.f; b.manaRegenFlat = 4.f;
        list.push_back(MakeBase(3008, L"Мгновенный исцелитель", L"+6 регена HP, +4 регена маны.",
            'N', sf::Color(140, 240, 160), 550, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 5.f; b.manaFlat = 80.f;
        list.push_back(MakeBase(3009, L"Ключ магии", L"+5 разума, +80 маны.",
            'K', sf::Color(100, 160, 230), 320, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 6.f; b.manaPct = 8.f;
        list.push_back(MakeBase(3010, L"Посох всевиденья", L"+6 разума, +8% маны.",
            'P', sf::Color(160, 200, 255), 420, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 8.f; b.magicResistPct = 8.f;
        list.push_back(MakeBase(3011, L"Посох нордскола", L"+8 разума, +8% маг. сопр.",
            'P', sf::Color(120, 180, 220), 460, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 9.f; b.slowOnHitPct = 15.f; b.slowOnHitDuration = 1.5f;
        list.push_back(MakeBase(3012, L"Посох паралича", L"+9 разума, атаки замедляют на 15%.",
            'P', sf::Color(160, 120, 240), 560, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 7.f; b.moveSpeedPct = 8.f;
        list.push_back(MakeBase(3013, L"Посох спасения ветра", L"+7 разума, +8% скорости.",
            'P', sf::Color(140, 220, 180), 440, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 4.f; b.manaPct = 5.f;
        list.push_back(MakeBase(3014, L"Печать колдовства", L"+4 разума, +5% маны.",
            'P', sf::Color(140, 120, 220), 300, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.manaFlat = 150.f; b.manaRegenPct = 15.f;
        list.push_back(MakeBase(3015, L"Хранители маны", L"+150 маны, +15% регена маны.",
            'X', sf::Color(80, 140, 255), 480, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 5.f; b.manaRegenFlat = 3.f;
        list.push_back(MakeBase(3016, L"Трость уверенности", L"+5 разума, +3 регена маны.",
            'T', sf::Color(180, 180, 100), 340, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 5.f; b.manaFlat = 60.f;
        list.push_back(MakeBase(3017, L"Трость мага", L"+5 разума, +60 маны.",
            'T', sf::Color(140, 160, 220), 260, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 6.f; b.manaPct = 10.f;
        list.push_back(MakeBase(3018, L"Волшебные ключи", L"+6 разума, +10% маны.",
            'V', sf::Color(200, 180, 120), 400, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 5.f; b.magicResistPct = 10.f; b.hpFlat = 60.f;
        list.push_back(MakeBase(3019, L"Радужный камень", L"+5 разума, +10% маг. сопр., +60 HP.",
            'R', sf::Color(255, 160, 220), 470, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 5.f; b.manaRegenFlat = 1.f;
        list.push_back(MakeBase(3020, L"Книга медика", L"+5 разума, +1 реген маны.",
            'K', sf::Color(120, 200, 120), 280, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 5.f; b.magicResistPct = 12.f;
        list.push_back(MakeBase(3021, L"Осколки магии", L"+5 разума, +12% маг. сопр.",
            'O', sf::Color(180, 150, 230), 360, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 6.f; b.manaRegenPct = 10.f;
        list.push_back(MakeBase(3022, L"Осколок льда", L"+6 разума, +10% регена маны.",
            'O', sf::Color(140, 210, 250), 380, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 4.f; b.manaRegenFlat = 2.f;
        list.push_back(MakeBase(3023, L"Лесной изумруд", L"+4 разума, +2 регена маны.",
            'L', sf::Color(100, 200, 140), 300, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 7.f; b.magicResistPct = 15.f;
        list.push_back(MakeBase(3024, L"Небесный сапфир", L"+7 разума, +15% маг. сопр.",
            'C', sf::Color(120, 180, 255), 440, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 6.f; b.manaPct = 10.f;
        list.push_back(MakeBase(3025, L"Лунный камень", L"+6 разума, +10% маны.",
            'L', sf::Color(180, 200, 240), 360, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 5.f; b.manaPct = 8.f;
        list.push_back(MakeBase(3026, L"Сумрачный камень", L"+5 разума, +8% маны.",
            'C', sf::Color(120, 100, 160), 340, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 7.f; b.magicResistPct = 10.f;
        list.push_back(MakeBase(3027, L"Кукла колдуна", L"+7 разума, +10% маг. сопр.",
            'K', sf::Color(180, 140, 200), 420, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 8.f; b.magicResistPct = 8.f;
        list.push_back(MakeBase(3028, L"Посох воли", L"+8 разума, +8% маг. сопр.",
            'P', sf::Color(140, 180, 220), 460, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 9.f; b.manaRegenPct = 15.f;
        list.push_back(MakeBase(3029, L"Посох мудреца", L"+9 разума, +15% регена маны.",
            'P', sf::Color(160, 200, 180), 540, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 6.f; b.manaFlat = 80.f;
        list.push_back(MakeBase(3030, L"Чаша богов", L"+6 разума, +80 маны.",
            'C', sf::Color(220, 200, 100), 400, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 10.f; b.manaRegenPct = 20.f;
        list.push_back(MakeBase(3031, L"Чародел Моисея", L"+10 разума, +20% регена маны.",
            'C', sf::Color(160, 140, 255), 680, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 4.f; b.manaRegenFlat = 1.f;
        list.push_back(MakeBase(3032, L"Камень надежды", L"+4 разума, +1 реген маны.",
            'K', sf::Color(160, 220, 200), 260, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 5.f; b.manaPct = 6.f;
        list.push_back(MakeBase(3033, L"Камень судьбы", L"+5 разума, +6% маны.",
            'K', sf::Color(200, 180, 140), 300, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 6.f; b.magicResistPct = 6.f;
        list.push_back(MakeBase(3034, L"Камень ясновиденья", L"+6 разума, +6% маг. сопр.",
            'K', sf::Color(140, 180, 240), 340, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 5.f; b.magicResistPct = 6.f;
        list.push_back(MakeBase(3035, L"Нефритовые шары", L"+5 разума, +6% маг. сопр.",
            'H', sf::Color(100, 200, 160), 320, ItemCategory::Intellect, b));
    }
    {
        StatBonus b; b.intFlat = 7.f; b.manaPct = 12.f;
        list.push_back(MakeBase(3036, L"Кольцо провидца", L"+7 разума, +12% маны.",
            'K', sf::Color(160, 160, 240), 420, ItemCategory::Intellect, b));
    }

    // ═════════════════════════════════════════════════════════
    //  ПРОЧЕЕ / УНИКАЛЬНОЕ / СБОРНОЕ (4000+)
    // ═════════════════════════════════════════════════════════
    {
        StatBonus b; b.hpFlat = 50.f; b.manaFlat = 50.f;
        list.push_back(MakeBase(4001, L"Барабан духа войны", L"+50 HP, +50 маны.",
            'B', sf::Color(200, 120, 80), 300, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.hpFlat = 60.f;
        list.push_back(MakeBase(4002, L"Север", L"+60 HP.",
            'C', sf::Color(120, 160, 220), 200, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.intFlat = 4.f;
        list.push_back(MakeBase(4003, L"Северный череп", L"+4 разума.",
            'C', sf::Color(180, 200, 220), 250, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.agiFlat = 4.f;
        list.push_back(MakeBase(4004, L"Севрюгеры", L"+4 ловкости.",
            'C', sf::Color(160, 200, 160), 250, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.moveSpeedFlat = 20.f;
        list.push_back(MakeBase(4005, L"ЮГ", L"+20 скорости.",
            'U', sf::Color(220, 180, 120), 200, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.strFlat = 5.f; b.hpFlat = 80.f;
        list.push_back(MakeBase(4006, L"Медвежья лапа", L"+5 силы, +80 HP.",
            'M', sf::Color(160, 120, 80), 340, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.strFlat = 6.f; b.attackSpeedPct = 8.f;
        list.push_back(MakeBase(4007, L"Бешеный крот", L"+6 силы, +8% ск. атаки.",
            'B', sf::Color(180, 100, 80), 380, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.hpRegenFlat = 3.f; b.manaRegenFlat = 3.f;
        list.push_back(MakeBase(4008, L"Бодрящая кола", L"+3 регена HP, +3 регена маны.",
            'B', sf::Color(200, 100, 60), 300, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.hpPct = 8.f; b.manaPct = 8.f;
        list.push_back(MakeBase(4009, L"Глоток плазмы", L"+8% HP, +8% маны.",
            'G', sf::Color(80, 200, 255), 450, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.damageFlat = 12.f; b.critChancePct = 6.f;
        list.push_back(MakeBase(4010, L"Загадочный жезл", L"+12 урона, +6% крита.",
            'Z', sf::Color(160, 120, 240), 400, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.armorFlat = 2.f; b.hpFlat = 70.f;
        list.push_back(MakeBase(4011, L"Ржавая кирка", L"+2 брони, +70 HP.",
            'R', sf::Color(140, 120, 100), 240, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.intFlat = 5.f; b.damageFlat = 5.f;
        list.push_back(MakeBase(4012, L"Связка костей", L"+5 разума, +5 урона.",
            'C', sf::Color(200, 200, 190), 320, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.agiFlat = 3.f; b.moveSpeedFlat = 10.f;
        list.push_back(MakeBase(4013, L"Сорняк", L"+3 ловкости, +10 скорости.",
            'C', sf::Color(120, 180, 100), 200, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.critChancePct = 10.f; b.critDamagePct = 20.f;
        list.push_back(MakeBase(4014, L"Осколки магии", L"+10% крита, +20% крит. урона.",
            'O', sf::Color(180, 150, 230), 420, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.strFlat = 6.f; b.armorFlat = 4.f;
        list.push_back(MakeBase(4015, L"Костолом", L"+6 силы, +4 брони.",
            'K', sf::Color(180, 150, 120), 480, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.dodgePct = 8.f; b.hpFlat = 80.f;
        list.push_back(MakeBase(4016, L"Череп вампира", L"+8% уклонения, +80 HP.",
            'C', sf::Color(180, 80, 100), 420, ItemCategory::Other, b));
    }
    {
        StatBonus b; b.hpFlat = 100.f; b.hpRegenFlat = 2.f;
        list.push_back(MakeBase(4017, L"Щит крестьянина", L"+100 HP, +2 регена HP.",
            'U', sf::Color(170, 160, 130), 260, ItemCategory::Other, b));
    }

    // Сборные/улучшенные (shopItem = false, components заданы)
    {
        StatBonus b; b.hpPct = 15.f; b.armorFlat = 5.f; b.physResistPct = 15.f;
        list.push_back(MakeRecipe(9001, L"Щит непобедимого",
            L"Сборка: Щит грома + Щит Н. Тесла.\n+15% HP, +5 брони, +15% физ. сопр.",
            'H', sf::Color(230, 210, 120), ItemCategory::Strength, b,
            1010, 1011));
    }
    {
        StatBonus b; b.damageFlat = 30.f; b.lifestealPhysPct = 20.f;
        list.push_back(MakeRecipe(9002, L"Кровавый губитель'",
            L"Сборка: Кровавый губитель + Ключ крови.\n+30 урона, +20% физ. вампиризма.",
            'V', sf::Color(200, 30, 50), ItemCategory::Agility, b,
            2019, 2039));
    }
    {
        StatBonus b; b.damageFlat = 30.f; b.strFlat = 10.f;
        list.push_back(MakeRecipe(9003, L"Молот Валуева'",
            L"Сборка: Молот Валуева + Каменное лицо.\n+30 урона, +10 силы.",
            'M', sf::Color(200, 180, 160), ItemCategory::Agility, b,
            2036, 1021));
    }
    {
        StatBonus b; b.moveSpeedFlat = 35.f; b.attackSpeedPct = 18.f;
        list.push_back(MakeRecipe(9004, L"Нога шустрика'",
            L"Сборка: Нога шустрика + Скороходы.\n+35 скорости, +18% ск. атаки.",
            'H', sf::Color(180, 220, 160), ItemCategory::Agility, b,
            2028, 2030));
    }

    // ═════════════════════════════════════════════════════════
    //  УРОВНЕВЫЕ ПРЕДМЕТЫ (AddTiered)
    // ═════════════════════════════════════════════════════════
    // Трезубец 1..5
    AddTiered(list, 2100, 5, L"Трезубец", 'T', sf::Color(100, 180, 220),
              ItemCategory::Agility,
              14.f, 4.f, 3.f, 1.f, 300, 120, true);
    // Клинок опустошителя 1..3
    AddTiered(list, 2200, 3, L"Клинок опустошителя", 'K', sf::Color(220, 100, 100),
              ItemCategory::Agility,
              16.f, 8.f, 0.f, 0.f, 350, 200, true);

    // ═════════════════════════════════════════════════════════
    //  ЮЗАБЕЛЬНЫЕ / РАСХОДНИКИ (5000+)
    // ═════════════════════════════════════════════════════════
    // Временные баффы для напитков
    StatBonus hasteBuff; hasteBuff.moveSpeedPct = 40.f;
    StatBonus furyBuff;  furyBuff.attackSpeedPct = 25.f;
    StatBonus skinBuff;  skinBuff.armorFlat = 5.f;

    list.push_back(MakeUsable(5001, L"Свиток лечения", L"Восстанавливает 150 HP. Заряды: 3.",
        'C', sf::Color(220, 90, 90), 200, 3, 150, 0));
    list.push_back(MakeUsable(5002, L"Дух исцеления", L"Восстанавливает 300 HP. Заряды: 2.",
        'D', sf::Color(140, 240, 160), 350, 2, 300, 0));
    list.push_back(MakeUsable(5003, L"Реинкарнатор", L"Если герой пал — мгновенно возрождает его. Иначе лечит 500 HP. Заряды: 1.",
        'R', sf::Color(180, 120, 255), 600, 1, 500, 0, ItemCategory::Other, 0.f, StatBonus(), true));
    list.push_back(MakeUsable(5004, L"Зелье просветления", L"Восстанавливает 150 маны. Заряды: 3.",
        'Z', sf::Color(100, 160, 255), 200, 3, 0, 150));
    list.push_back(MakeUsable(5005, L"Прозрачный напиток", L"Ускоряет героя на 40% на 5 сек. Заряды: 2.",
        'P', sf::Color(180, 220, 240), 250, 2, 0, 0, ItemCategory::Other, 5.f, hasteBuff));
    list.push_back(MakeUsable(5006, L"Эликсир молодости", L"Лечит 200 HP и 100 маны. Заряды: 2.",
        'E', sf::Color(160, 240, 120), 300, 2, 200, 100));
    list.push_back(MakeUsable(5007, L"Пыль прозрения", L"Обостряет рефлексы: +25% ск. атаки на 6 сек. Заряды: 2.",
        'P', sf::Color(220, 220, 200), 180, 2, 0, 0, ItemCategory::Other, 6.f, furyBuff));
    list.push_back(MakeUsable(5008, L"Супер глаз", L"Твёрдый взгляд: +5 брони на 8 сек. Заряды: 2.",
        'C', sf::Color(200, 240, 220), 150, 2, 0, 0, ItemCategory::Other, 8.f, skinBuff));
    list.push_back(MakeUsable(5009, L"Подглядыватель", L"Бодрит: восстанавливает 80 HP и 80 маны. Заряды: 3.",
        'P', sf::Color(180, 200, 160), 160, 3, 80, 80));

    // Грозовой щит: ответная молния первому атакующему (id 4100)
    {
        StatBonus b; b.magicResistPct = 8.f; b.hpFlat = 90.f;
        Item it = MakeBase(4100, L"Грозовой щит",
            L"Первого ударившего атакующего поражает разряд молнии (150 маг. урона). "
            L"После этого щит перезаряжается 8 сек. +8% маг. сопр., +90 HP.",
            'L', sf::Color(120, 170, 255), 900, ItemCategory::Other, b);
        list.push_back(it);
    }

    return list;
}