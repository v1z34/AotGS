#pragma once
#include "Components.h"
#include "Projectile.h"
#include "Ability.h"
#include <vector>


class TileMap;


// ─────────── Тонкий интерфейс ───────────
class Character
{
public:
    virtual ~Character() {}

    virtual sf::Vector2f Position() const = 0;
    virtual sf::FloatRect Bounds()  const = 0;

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

    virtual std::vector<Projectile> TakePendingProjectiles() = 0;
};

// ─────────── Hero ───────────
class Hero : public Character
{
private:
    StatusEffects        effects_;
    std::vector<Ability> abilities_;

public:
    Hero(sf::Vector2f pos, sf::Color color, int ownerId)
        : health_(100),
          mana_(50),
          regen_(5.f),
          exp_(),
          physics_(pos, sf::Vector2f(24.f, 24.f)),
          renderer_(12.f, color),
          follower_(),
          attack_(200.f, 25, 1.0f, true),
          ownerId_(ownerId),
          spawn_(pos),
          target_(0)
    {}

    sf::Vector2f Position() const { return physics_.Position(); }
    sf::FloatRect Bounds() const  { return physics_.Bounds(); }

    void SetPath(const std::vector<sf::Vector2f>& path)
    {
        follower_.SetPath(path, physics_.Position());
    }

    void SetTarget(Character* t) { target_ = t; }
    Character* Target() const    { return target_; }

    int OwnerId() const          { return ownerId_; }
    float AttackRange() const    { return attack_.Range(); }

    void TakeDamage(int amount)  { health_.TakeDamage(amount); }
    bool IsDead() const          { return health_.IsDead(); }

    void ApplyStun(float duration) { effects_.AddStun(duration); }
    bool IsStunned() const         { return effects_.HasStun(); }

    void SetAbilities(const std::vector<Ability>& list) { abilities_ = list; }
    const std::vector<Ability>& Abilities() const { return abilities_; }
    int AbilityCount() const { return (int)abilities_.size(); }

    bool TryCast(int abilityIdx, sf::Vector2f targetPos, Character* targetUnit);

    std::vector<Projectile> TakePendingProjectiles()
    {
        std::vector<Projectile> out;
        out.swap(pending_);
        return out;
    }

    Experience& GetExperience()  { return exp_; }

    void Update(float dt, TileMap& map)
    {
        regen_.Update(dt, mana_);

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
            sf::Vector2f v = follower_.Update(physics_.Position(), 200.f);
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

                    if (attack_.IsRanged())
                    {
                        pending_.push_back(
                            Projectile(physics_.Position(), target_, attack_.Damage()));
                    }
                    else
                    {
                        target_->TakeDamage(attack_.Damage());
                    }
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

private:
    Health         health_;
    Mana           mana_;
    Regeneration   regen_;
    Experience     exp_;
    Physics        physics_;
    SpriteRenderer renderer_;
    PathFollower   follower_;
    Attack         attack_;
    int            ownerId_;
    sf::Vector2f   spawn_;
    Character*     target_;
    std::vector<Projectile> pending_;
};

// ─────────── Unit ───────────
class Unit : public Character
{
public:
    Unit(sf::Vector2f pos, sf::Color color, int ownerId, int level = 1)
        : health_(60 + level * 10),
          physics_(pos, sf::Vector2f(24.f, 24.f)),
          renderer_(12.f, color),
          follower_(),
          attack_(80.f, 10 + level * 2, 1.2f, false),
          ownerId_(ownerId),
          spawn_(pos),
          level_(level),
          target_(0)
    {}

    void ApplyStun(float duration) { effects_.AddStun(duration); }
    bool IsStunned() const         { return effects_.HasStun(); }

    sf::Vector2f Position() const { return physics_.Position(); }
    sf::FloatRect Bounds() const  { return physics_.Bounds(); }

    void SetPath(const std::vector<sf::Vector2f>& path)
    {
        follower_.SetPath(path, physics_.Position());
    }

    void SetTarget(Character* t) { target_ = t; }
    Character* Target() const    { return target_; }

    int OwnerId() const          { return ownerId_; }
    float AttackRange() const    { return attack_.Range(); }

    void TakeDamage(int amount)  { health_.TakeDamage(amount); }
    bool IsDead() const          { return health_.IsDead(); }

    std::vector<Projectile> TakePendingProjectiles()
    {
        return std::vector<Projectile>();
    }

    void Update(float dt, TileMap& map)
    {
        effects_.Update(dt);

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
            sf::Vector2f v = follower_.Update(physics_.Position(), 150.f);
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
                    target_->TakeDamage(attack_.Damage());
                }
            }
        }
    }

    void Render(sf::RenderTarget& target)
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

private:
    Health         health_;
    Physics        physics_;
    SpriteRenderer renderer_;
    PathFollower   follower_;
    Attack         attack_;
    int            ownerId_;
    sf::Vector2f   spawn_;
    int            level_;
    Character*     target_;
    StatusEffects  effects_;
};

inline bool Hero::TryCast(int abilityIdx, sf::Vector2f targetPos, Character* targetUnit)
{
    (void)targetPos;

    if (abilityIdx < 0 || abilityIdx >= (int)abilities_.size()) return false;

    Ability& ab = abilities_[abilityIdx];
    if (!ab.IsReady()) return false;

    // Toggle — без цели, только мана и переключение
    if (ab.type == AbilityType::Toggle)
    {
        if (!mana_.Spend(ab.manaCost)) return false;
        ab.toggled = !ab.toggled;
        ab.StartCooldown();
        return true;
    }

    // Валидация цели до списания маны и запуска кд
    switch (ab.effectId)
    {
        case EffectId::StunShot:
			if (targetUnit == 0 || targetUnit->IsDead()) return false;
			if (targetUnit->OwnerId() == ownerId_)       return false;
			if (oh::Length(targetUnit->Position() - physics_.Position()) > ab.range) return false;
		break;
        default:
            return false;
    }

    if (!mana_.Spend(ab.manaCost)) return false;
    ab.StartCooldown();

    switch (ab.effectId)
    {
        case EffectId::StunShot:
            pending_.push_back(Projectile(
                physics_.Position(),
                targetUnit,
                ab.damage,
                ab.stunDuration));
            break;
        default:
            break;
    }
    return true;
}