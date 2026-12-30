#pragma once
#include "OverHead.h"

enum class DamageType
{
    Physical,
    Magical,
    Pure
};

struct StatBonus
{
    // Атака
    float damageFlat, damagePct;
    // Скорость атаки
    float attackSpeedFlat, attackSpeedPct;
    // Здоровье
    float hpFlat, hpPct;
    float hpRegenFlat, hpRegenPct;
    // Мана
    float manaFlat, manaPct;
    float manaRegenFlat, manaRegenPct;
    // Скорость передвижения
    float moveSpeedFlat, moveSpeedPct;
    // Защита
    float armorFlat, armorPct;
    // Атрибуты
    float strFlat, strPct;
    float agiFlat, agiPct;
    float intFlat, intPct;
    // Сопротивления
    float physResistPct, magicResistPct;
    // Вампиризм
    float lifestealPhysPct, lifestealMagicPct;
    // Уклонение
    float dodgePct;
    // Крит
    float critChancePct, critDamagePct;
    // Оглушение от атаки
    float stunChancePct, stunDuration;
    // Горение
    float burnDps, burnRadius;
    // Замедляющие атаки
    float slowOnHitPct, slowOnHitDuration;

    StatBonus()
        : damageFlat(0.f), damagePct(0.f),
          attackSpeedFlat(0.f), attackSpeedPct(0.f),
          hpFlat(0.f), hpPct(0.f),
          hpRegenFlat(0.f), hpRegenPct(0.f),
          manaFlat(0.f), manaPct(0.f),
          manaRegenFlat(0.f), manaRegenPct(0.f),
          moveSpeedFlat(0.f), moveSpeedPct(0.f),
          armorFlat(0.f), armorPct(0.f),
          strFlat(0.f), strPct(0.f),
          agiFlat(0.f), agiPct(0.f),
          intFlat(0.f), intPct(0.f),
          physResistPct(0.f), magicResistPct(0.f),
          lifestealPhysPct(0.f), lifestealMagicPct(0.f),
          dodgePct(0.f),
          critChancePct(0.f), critDamagePct(0.f),
          stunChancePct(0.f), stunDuration(0.f),
          burnDps(0.f), burnRadius(0.f),
          slowOnHitPct(0.f), slowOnHitDuration(0.f)
    {}

    void Add(const StatBonus& o)
    {
        damageFlat += o.damageFlat; damagePct += o.damagePct;
        attackSpeedFlat += o.attackSpeedFlat; attackSpeedPct += o.attackSpeedPct;
        hpFlat += o.hpFlat; hpPct += o.hpPct;
        hpRegenFlat += o.hpRegenFlat; hpRegenPct += o.hpRegenPct;
        manaFlat += o.manaFlat; manaPct += o.manaPct;
        manaRegenFlat += o.manaRegenFlat; manaRegenPct += o.manaRegenPct;
        moveSpeedFlat += o.moveSpeedFlat; moveSpeedPct += o.moveSpeedPct;
        armorFlat += o.armorFlat; armorPct += o.armorPct;
        strFlat += o.strFlat; strPct += o.strPct;
        agiFlat += o.agiFlat; agiPct += o.agiPct;
        intFlat += o.intFlat; intPct += o.intPct;
        physResistPct += o.physResistPct; magicResistPct += o.magicResistPct;
        lifestealPhysPct += o.lifestealPhysPct; lifestealMagicPct += o.lifestealMagicPct;
        dodgePct += o.dodgePct;
        critChancePct += o.critChancePct; critDamagePct += o.critDamagePct;
        stunChancePct += o.stunChancePct; stunDuration += o.stunDuration;
        burnDps += o.burnDps; burnRadius += o.burnRadius;
        slowOnHitPct += o.slowOnHitPct; slowOnHitDuration += o.slowOnHitDuration;
    }
};