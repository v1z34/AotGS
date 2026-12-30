#pragma once
#include "OverHead.h"
#include "PassiveStats.h"

class Character;

class Projectile
{
public:
    Projectile();

    Projectile(sf::Vector2f origin, Character* target, int damage,
           float stunDuration = 0.f, float speed = 600.f,
           DamageType type = DamageType::Physical,
           float slowPct = 0.f, float slowDur = 0.f,
           Character* owner = 0);

	void Init(sf::Vector2f origin, Character* target, int damage,
          float stunDuration = 0.f, float speed = 600.f,
          DamageType type = DamageType::Physical,
          float slowPct = 0.f, float slowDur = 0.f,
          Character* owner = 0);

    bool IsAlive() const { return alive_; }
    sf::Vector2f Position() const { return pos_; }
    void Update(float dt);
    void Render(sf::RenderTarget& target);
    bool Targets(Character* c) const { return target_ == c; }
	void SetColor(sf::Color c) { shape_.setFillColor(c); }

private:
    sf::Vector2f    pos_;
    Character*      target_;
    int             damage_;
    float           stunDuration_;
    bool            alive_;
    sf::CircleShape shape_;
    float           speed_;
	DamageType type_;
	float slowPct_, slowDur_;
	Character* owner_;
};