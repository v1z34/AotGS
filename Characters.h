#pragma once
#include "Components.h"
#include "Projectile.h"
#include "Ability.h"
#include "HeroBlueprint.h"
#include <vector>

class TileMap;

// ─────────── Character ───────────
class Character
{
public:
    virtual ~Character() {}

    virtual sf::Vector2f Position() const = 0;
    virtual sf::FloatRect Bounds() const = 0;
    virtual void SetPath(const std::vector<sf::Vector2f>& path) = 0;
    virtual void Update(float dt, TileMap& map) = 0;
    virtual void Render(sf::RenderTarget& target) = 0;

    virtual void TakeDamage(int amount) = 0;
    virtual bool IsDead() const = 0;

    virtual void SetTarget(Character* t) = 0;
    virtual Character* Target() const = 0;

    virtual int OwnerId() const = 0;
    virtual float AttackRange() const = 0;

    virtual void ApplyStun(float duration) = 0;
    virtual bool IsStunned() const = 0;
    virtual void ApplySlow(float percent, float duration) = 0;

    virtual std::vector<Projectile> TakePendingProjectiles() = 0;

    // ─── Способности (для героев и юнитов) ───
    virtual bool TryCast(int abilityIdx, sf::Vector2f targetPos, Character* targetUnit) = 0;
    virtual int AbilityCount() const = 0;
    virtual const std::vector<Ability>& Abilities() const = 0;
};

// ─────────── Hero ───────────
class Hero : public Character
{
private:
    StatusEffects effects_;
    std::vector<Ability> abilities_;

    Health health_;
    Mana mana_;
    Regeneration hpRegen_;
    Regeneration mpRegen_;
    Experience exp_;
    Physics physics_;
    SpriteRenderer renderer_;
    PathFollower follower_;
    Attack attack_;

    int ownerId_;
    sf::Vector2f spawn_;
    Character* target_;
    std::vector<Projectile> pending_;

    // Blueprint / прогрессия
    int   level_;
    float armor_;
    float moveSpeed_;

    int   baseStr_, baseAgi_, baseInt_;
    float gainStr_, gainAgi_, gainInt_;
    PrimaryAttribute primary_;

    int   baseHp_, baseMp_;
    float baseHpRegen_, baseMpRegen_;
    float baseArmor_, baseAttackSpeed_;
    int   baseDmgMin_, baseDmgMax_;
    bool  attackRanged_;

public:
    Hero(const HeroBlueprint& bp, sf::Vector2f pos, int ownerId)
        : health_(1), mana_(0), hpRegen_(), mpRegen_(), exp_(),
          physics_(pos, sf::Vector2f(24.f, 24.f)),
          renderer_(12.f, bp.color),
          follower_(),
          attack_(bp.attackRange, bp.damageMin, bp.damageMax, bp.baseAttackSpeed, bp.attackRanged),
          ownerId_(ownerId), spawn_(pos), target_(0),
          level_(1), armor_(0.f), moveSpeed_(bp.moveSpeed),
          baseStr_(bp.baseStr), baseAgi_(bp.baseAgi), baseInt_(bp.baseInt),
          gainStr_(bp.gainStr), gainAgi_(bp.gainAgi), gainInt_(bp.gainInt),
          primary_(bp.primary),
          baseHp_(bp.baseHp), baseMp_(bp.baseMp),
          baseHpRegen_(bp.baseHpRegen), baseMpRegen_(bp.baseMpRegen),
          baseArmor_(bp.baseArmor), baseAttackSpeed_(bp.baseAttackSpeed),
          baseDmgMin_(bp.damageMin), baseDmgMax_(bp.damageMax),
          attackRanged_(bp.attackRanged)
    {
        abilities_ = bp.abilities;
        for (std::size_t i = 0; i < abilities_.size(); ++i)
            abilities_[i].SetLevel(1);

        health_.SetMax(100); health_.FullHeal();
        mana_.SetMax(50);    mana_.FullRestore();
        RecalculateStats();
        health_.FullHeal();
        mana_.FullRestore();
    }

    sf::Vector2f Position() const { return physics_.Position(); }
    sf::FloatRect Bounds() const { return physics_.Bounds(); }

    void SetPath(const std::vector<sf::Vector2f>& path)
    {
        follower_.SetPath(path, physics_.Position());
    }
    void SetTarget(Character* t) { target_ = t; }
    Character* Target() const { return target_; }

    int OwnerId() const { return ownerId_; }
    float AttackRange() const { return attack_.Range(); }

    void TakeDamage(int amount) { health_.TakeDamage(amount); }
    bool IsDead() const { return health_.IsDead(); }

    void ApplyStun(float duration) { effects_.AddStun(duration); }
    bool IsStunned() const { return effects_.HasStun(); }
    void ApplySlow(float percent, float duration) { effects_.AddSlow(percent, duration); }

    const std::vector<Ability>& Abilities() const { return abilities_; }
    int AbilityCount() const { return (int)abilities_.size(); }

    bool TryCast(int abilityIdx, sf::Vector2f targetPos, Character* targetUnit);

    void SetAbilities(const std::vector<Ability>& list)
    {
        abilities_ = list;
        for (std::size_t i = 0; i < abilities_.size(); ++i)
            abilities_[i].SetLevel(1);
    }

    Experience& GetExperience() { return exp_; }
    int Level() const { return level_; }
    float Armor() const { return armor_; }

    void GainLevel()
    {
        if (level_ >= 30) return;
        ++level_;
        RecalculateStats();
        for (std::size_t i = 0; i < abilities_.size(); ++i)
        {
            Ability& ab = abilities_[i];
            if (ab.maxLevel > 1 && ab.currentLevel < ab.maxLevel)
                ab.SetLevel(ab.currentLevel + 1);
        }
    }

    void RecalculateStats()
    {
        float str = (float)baseStr_ + gainStr_ * (level_ - 1);
        float agi = (float)baseAgi_ + gainAgi_ * (level_ - 1);
        float intel = (float)baseInt_ + gainInt_ * (level_ - 1);

        int maxHp = baseHp_ + (int)(str * oh::HP_PER_STR);
        int maxMp = baseMp_ + (int)(intel * oh::MP_PER_INT);

        health_.SetMax(maxHp);
        mana_.SetMax(maxMp);

        hpRegen_.SetRate(baseHpRegen_ + str * oh::HP_REGEN_PER_STR);
        mpRegen_.SetRate(baseMpRegen_ + intel * oh::MP_REGEN_PER_INT);

        armor_ = baseArmor_ + agi * oh::ARMOR_PER_AGI;

        float attackSpeed = baseAttackSpeed_ + agi * oh::ATTACK_SPEED_PER_AGI;
        attack_.SetAttackSpeed(attackSpeed);

        float dmgBonus = 0.f;
        if (primary_ == PrimaryAttribute::Strength) dmgBonus = str * oh::DAMAGE_PER_PRIMARY;
        else if (primary_ == PrimaryAttribute::Agility) dmgBonus = agi * oh::DAMAGE_PER_PRIMARY;
        else dmgBonus = intel * oh::DAMAGE_PER_PRIMARY;

        attack_.SetDamage(baseDmgMin_ + (int)dmgBonus,
                          baseDmgMax_ + (int)dmgBonus);
    }

    std::vector<Projectile> TakePendingProjectiles()
    {
        std::vector<Projectile> out;
        out.swap(pending_);
        return out;
    }

    void Update(float dt, TileMap& map) override
    {
        effects_.Update(dt);
        for (std::size_t ai = 0; ai < abilities_.size(); ++ai)
            abilities_[ai].Update(dt);

        if (effects_.HasStun())
        {
            follower_.Clear();
            physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
            physics_.Update(dt);
            return;
        }

        int hpGain = hpRegen_.Update(dt);
        if (hpGain > 0) health_.Heal(hpGain);
        int mpGain = mpRegen_.Update(dt);
        if (mpGain > 0) mana_.Add(mpGain);

        attack_.Update(dt);

        if (follower_.IsMoving())
        {
            float speed = moveSpeed_ * (1.f - effects_.SlowPercent());
            sf::Vector2f v = follower_.Update(physics_.Position(), speed);
            physics_.SetVelocity(v);
        }
        else
        {
            physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
        }
        physics_.Update(dt);

        if (target_ != 0 && !target_->IsDead())
        {
            sf::Vector2f to = target_->Position() - physics_.Position();
            float dist = oh::Length(to);

            if (dist <= attack_.Range())
            {
                follower_.Clear();
                physics_.SetVelocity(sf::Vector2f(0.f, 0.f));

                if (attack_.Ready())
                {
                    attack_.StartCooldown();
                    int dmg = attack_.RollDamage();
                    if (attack_.IsRanged())
                        pending_.push_back(Projectile(physics_.Position(), target_, dmg));
                    else
                        target_->TakeDamage(dmg);
                }
            }
        }
    }

    void Render(sf::RenderTarget& target) override
    {
        renderer_.Render(target, physics_.Position());
        sf::Vector2f p = physics_.Position();

        sf::RectangleShape bg(sf::Vector2f(28.f, 4.f));
        bg.setPosition(p.x - 14.f, p.y - 22.f);
        bg.setFillColor(sf::Color(40, 40, 40));
        target.draw(bg);

        float hpFrac = (float)health_.Current() / (float)health_.Max();
        sf::RectangleShape hpBar(sf::Vector2f(28.f * hpFrac, 2.f));
        hpBar.setPosition(bg.getPosition());
        hpBar.setFillColor(sf::Color(200, 60, 60));
        target.draw(hpBar);

        float mpFrac = (float)mana_.Current() / (float)mana_.Max();
        sf::RectangleShape mpBar(sf::Vector2f(28.f * mpFrac, 2.f));
        mpBar.setPosition(bg.getPosition().x, bg.getPosition().y + 2.f);
        mpBar.setFillColor(sf::Color(80, 120, 220));
        target.draw(mpBar);

        if (effects_.HasStun())
        {
            sf::CircleShape ring(16.f);
            ring.setOrigin(16.f, 16.f);
            ring.setPosition(p);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineColor(sf::Color(255, 255, 100));
            ring.setOutlineThickness(2.f);
            target.draw(ring);
        }
    }
};

// ─────────── Unit ───────────
class Unit : public Character
{
private:
    StatusEffects effects_;
    std::vector<Ability> abilities_;

    Health health_;
    Physics physics_;
    SpriteRenderer renderer_;
    PathFollower follower_;
    Attack attack_;
    int ownerId_;
    sf::Vector2f spawn_;
    Character* target_;

    int level_;
    float armor_;
    float moveSpeed_;

    int baseHp_, hpPerLevel_;
    float baseArmor_, armorPerLevel_;
    int baseDmgMin_, baseDmgMax_, dmgPerLevel_;
    float baseAttackSpeed_;
    bool attackRanged_;

public:
    Unit(sf::Vector2f pos, sf::Color color, int ownerId, int level = 1)
        : health_(60 + level * 10),
          physics_(pos, sf::Vector2f(24.f, 24.f)),
          renderer_(12.f, color),
          follower_(),
          attack_(80.f, 10 + level * 2, 1.2f, false),
          ownerId_(ownerId), spawn_(pos), target_(0),
          level_(level), armor_(0.f), moveSpeed_(150.f),
          baseHp_(60), hpPerLevel_(10),
          baseArmor_(0.f), armorPerLevel_(0.1f),
          baseDmgMin_(10), baseDmgMax_(14), dmgPerLevel_(2),
          baseAttackSpeed_(1.2f), attackRanged_(false)
    {
        RecalculateStats();
        health_.FullHeal();
    }

    void ApplyStun(float duration) { effects_.AddStun(duration); }
    bool IsStunned() const { return effects_.HasStun(); }
    void ApplySlow(float percent, float duration) { effects_.AddSlow(percent, duration); }

    sf::Vector2f Position() const { return physics_.Position(); }
    sf::FloatRect Bounds() const { return physics_.Bounds(); }

    void SetPath(const std::vector<sf::Vector2f>& path)
    {
        follower_.SetPath(path, physics_.Position());
    }
    void SetTarget(Character* t) { target_ = t; }
    Character* Target() const { return target_; }

    int OwnerId() const { return ownerId_; }
    float AttackRange() const { return attack_.Range(); }
    int Level() const { return level_; }
    float Armor() const { return armor_; }

    void TakeDamage(int amount) { health_.TakeDamage(amount); }
    bool IsDead() const { return health_.IsDead(); }

    void SetAbilities(const std::vector<Ability>& list) { abilities_ = list; }
    const std::vector<Ability>& Abilities() const { return abilities_; }
    int AbilityCount() const { return (int)abilities_.size(); }

    bool TryCast(int abilityIdx, sf::Vector2f targetPos, Character* targetUnit);

    void RecalculateStats()
    {
        int maxHp = baseHp_ + (level_ - 1) * hpPerLevel_;
        health_.SetMax(maxHp);
        armor_ = baseArmor_ + (level_ - 1) * armorPerLevel_;
        attack_.SetAttackSpeed(baseAttackSpeed_);
        attack_.SetDamage(baseDmgMin_ + (level_ - 1) * dmgPerLevel_,
                          baseDmgMax_ + (level_ - 1) * dmgPerLevel_);
    }

    std::vector<Projectile> TakePendingProjectiles()
    {
        return std::vector<Projectile>();
    }

    void Update(float dt, TileMap& map) override
    {
        effects_.Update(dt);
        for (std::size_t ai = 0; ai < abilities_.size(); ++ai)
            abilities_[ai].Update(dt);

        if (effects_.HasStun())
        {
            follower_.Clear();
            physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
            physics_.Update(dt);
            return;
        }

        attack_.Update(dt);

        if (follower_.IsMoving())
        {
            float speed = moveSpeed_ * (1.f - effects_.SlowPercent());
            sf::Vector2f v = follower_.Update(physics_.Position(), speed);
            physics_.SetVelocity(v);
        }
        else
        {
            physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
        }
        physics_.Update(dt);

        if (target_ != 0 && !target_->IsDead())
        {
            sf::Vector2f to = target_->Position() - physics_.Position();
            float dist = oh::Length(to);
            if (dist <= attack_.Range())
            {
                follower_.Clear();
                physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
                if (attack_.Ready())
                {
                    attack_.StartCooldown();
                    target_->TakeDamage(attack_.RollDamage());
                }
            }
        }
    }

    void Render(sf::RenderTarget& target) override
    {
        renderer_.Render(target, physics_.Position());
        sf::Vector2f p = physics_.Position();

        sf::RectangleShape bg(sf::Vector2f(24.f, 3.f));
        bg.setPosition(p.x - 12.f, p.y - 20.f);
        bg.setFillColor(sf::Color(40, 40, 40));
        target.draw(bg);

        float hpFrac = (float)health_.Current() / (float)health_.Max();
        sf::RectangleShape hpBar(sf::Vector2f(24.f * hpFrac, 3.f));
        hpBar.setPosition(bg.getPosition());
        hpBar.setFillColor(sf::Color(200, 60, 60));
        target.draw(hpBar);

        if (effects_.HasStun())
        {
            sf::CircleShape ring(16.f);
            ring.setOrigin(16.f, 16.f);
            ring.setPosition(p);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineColor(sf::Color(255, 255, 100));
            ring.setOutlineThickness(2.f);
            target.draw(ring);
        }
    }
};

// ─── Реализация TryCast ───
inline bool Hero::TryCast(int abilityIdx, sf::Vector2f targetPos, Character* targetUnit)
{
    if (abilityIdx < 0 || abilityIdx >= (int)abilities_.size()) return false;
    Ability& ab = abilities_[abilityIdx];
    if (!ab.IsReady()) return false;

    if (ab.type == AbilityType::Toggle)
    {
        if (!mana_.Spend(ab.manaCost)) return false;
        ab.toggled = !ab.toggled;
        ab.StartCooldown();
        return true;
    }

    switch (ab.effectId)
    {
        case EffectId::StunShot:
            if (targetUnit == 0 || targetUnit->IsDead()) return false;
            if (targetUnit->OwnerId() == ownerId_) return false;
            if (oh::Length(targetUnit->Position() - physics_.Position()) > ab.range) return false;
            break;
        case EffectId::FireLeap:
            if (oh::Length(targetPos - physics_.Position()) > ab.range) return false;
            break;
        default:
            return false;
    }

    if (!mana_.Spend(ab.manaCost)) return false;
    ab.StartCooldown();

    switch (ab.effectId)
    {
        case EffectId::StunShot:
            pending_.push_back(Projectile(physics_.Position(), targetUnit, ab.damage, ab.stunDuration));
            break;
        case EffectId::FireLeap:
            physics_.SetPosition(targetPos);
            break;
    }
    return true;
}

inline bool Unit::TryCast(int abilityIdx, sf::Vector2f targetPos, Character* targetUnit)
{
    if (abilityIdx < 0 || abilityIdx >= (int)abilities_.size()) return false;
    Ability& ab = abilities_[abilityIdx];
    if (!ab.IsReady()) return false;

    switch (ab.effectId)
    {
        case EffectId::StunShot:
            if (targetUnit == 0 || targetUnit->IsDead()) return false;
            if (targetUnit->OwnerId() == ownerId_) return false;
            if (oh::Length(targetUnit->Position() - physics_.Position()) > ab.range) return false;
            break;
        default:
            return false;
    }

    ab.StartCooldown();
    // у юнитов пока нет pending_ — можно добавить позже, если нужно
    return true;
}