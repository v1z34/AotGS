#include "Projectile.h"
#include "Characters.h"

Projectile::Projectile()
    : pos_(0.f, 0.f),
      target_(0),
      damage_(0),
      stunDuration_(0.f),
      alive_(false),
      speed_(600.f),
      type_(DamageType::Physical),
      slowPct_(0.f),
      slowDur_(0.f),
      owner_(0)
{
    shape_.setRadius(4.f);
    shape_.setOrigin(4.f, 4.f);
    shape_.setFillColor(sf::Color(255, 200, 80));
    shape_.setOutlineColor(sf::Color::Black);
    shape_.setOutlineThickness(1.f);
}

Projectile::Projectile(sf::Vector2f origin, Character* target, int damage,
                       float stunDuration, float speed,
                       DamageType type, float slowPct, float slowDur, Character* owner)
{
    Init(origin, target, damage, stunDuration, speed, type, slowPct, slowDur, owner);
}

void Projectile::Init(sf::Vector2f origin, Character* target, int damage,
                      float stunDuration, float speed,
                      DamageType type, float slowPct, float slowDur, Character* owner)
{
    pos_ = origin;
    target_ = target;
    damage_ = damage;
    stunDuration_ = stunDuration;
    speed_ = speed;
    type_ = type;
    slowPct_ = slowPct;
    slowDur_ = slowDur;
    owner_ = owner;
    alive_ = true;

    shape_.setRadius(5.f);
    shape_.setOrigin(5.f, 5.f);
    shape_.setFillColor(stunDuration_ > 0.f ? sf::Color(255, 240, 120)
                                            : sf::Color(255, 200, 80));
    shape_.setOutlineColor(sf::Color::Black);
    shape_.setOutlineThickness(1.f);
}

void Projectile::Update(float dt)
{
    if (!alive_) return;

    if (target_ == 0 || target_->IsDead())
    {
        alive_ = false;
        return;
    }

    sf::Vector2f to = target_->Position() - pos_;
    float dist = oh::Length(to);
    float step = speed_ * dt;

    if (dist <= step + 10.f)
    {
        target_->TakeDamage(damage_, type_, owner_);

        // Награда убийце, если жертва пала от этого выстрела
        if (target_->IsDead() && owner_ != 0)
            owner_->CollectBounty(target_);

        if (stunDuration_ > 0.f)
            target_->ApplyStun(stunDuration_);

        if (slowPct_ > 0.f)
            target_->ApplySlow(slowPct_, slowDur_);

        if (owner_ != 0)
        {
            float ls = (type_ == DamageType::Magical)
                ? owner_->MagicLifesteal()
                : owner_->PhysLifesteal();
            if (ls > 0.f)
                owner_->Heal((int)(damage_ * ls * 0.01f));
        }

        alive_ = false;
        return;
    }

    if (dist > 0.001f)
        pos_ = pos_ + (to / dist) * step;
}

void Projectile::Render(sf::RenderTarget& target)
{
    shape_.setPosition(pos_);
    target.draw(shape_);
}