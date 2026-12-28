#pragma once
#pragma execution_character_set("utf-8")
#include "OverHead.h"

class Character;

class Projectile
{
public:
    Projectile(sf::Vector2f origin, Character* target, int damage,
               float stunDuration = 0.f);

    bool IsAlive() const { return alive_; }
    void Update(float dt);
    void Render(sf::RenderTarget& target);

private:
    sf::Vector2f    pos_;
    Character*      target_;
    int             damage_;
    float           stunDuration_;
    bool            alive_;
    sf::CircleShape shape_;
};