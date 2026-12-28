#pragma execution_character_set("utf-8")
#include "Projectile.h"
#include "Characters.h"

Projectile::Projectile(sf::Vector2f origin, Character* target, int damage,
                       float stunDuration)
    : pos_(origin),
      target_(target),
      damage_(damage),
      stunDuration_(stunDuration),
      alive_(true)
{
    shape_.setRadius(4.f);
    shape_.setOrigin(4.f, 4.f);
    shape_.setFillColor(stunDuration_ > 0.f ? sf::Color(255, 240, 120)
                                            : sf::Color(255, 200, 80));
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

    if (dist < 10.f)
    {
        target_->TakeDamage(damage_);
        if (stunDuration_ > 0.f)
            target_->ApplyStun(stunDuration_);
        alive_ = false;
        return;
    }

    pos_ = pos_ + (to / dist) * 600.f * dt;
}

void Projectile::Render(sf::RenderTarget& target)
{
    shape_.setPosition(pos_);
    target.draw(shape_);
}