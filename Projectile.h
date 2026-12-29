#pragma once
#include "OverHead.h"

class Character;

class Projectile
{
public:
    Projectile(sf::Vector2f origin, Character* target, int damage,
           float stunDuration = 0.f, float speed = 600.f);

    bool IsAlive() const { return alive_; }
    void Update(float dt);
    void Render(sf::RenderTarget& target);
	bool Targets(Character* c) const { return target_ == c; }
private:
    sf::Vector2f    pos_;
    Character*      target_;
    int             damage_;
    float           stunDuration_;
    bool            alive_;
    sf::CircleShape shape_;
	float speed_;
};