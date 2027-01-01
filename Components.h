#pragma once
#include "OverHead.h"

// ─────────── Health ───────────
class Health
{
public:
    explicit Health(int maxHp = 100) : maxHp_(maxHp), hp_(maxHp) {}

    void TakeDamage(int amount) { hp_ -= amount; if (hp_ < 0) hp_ = 0; }
    void Heal(int amount)
	{
	    if (hp_ <= 0) return; // мёртвых не лечим
	    hp_ += amount;
	    if (hp_ > maxHp_) hp_ = maxHp_;
	}
	
	void SetMax(int newMax)
	{
	    if (newMax < 1) newMax = 1;
	
	    bool wasDead = (hp_ <= 0);
	    if (wasDead)
	    {
	        maxHp_ = newMax;
	        hp_ = 0;
	        return;
	    }
	
	    int missing = maxHp_ - hp_;
	    maxHp_ = newMax;
	    hp_ = maxHp_ - missing;
	    if (hp_ > maxHp_) hp_ = maxHp_;
	    if (hp_ < 1) hp_ = 1;
	}

    void FullHeal() { hp_ = maxHp_; }

    bool IsDead()  const { return hp_ <= 0; }
    int  Current() const { return hp_; }
    int  Max()     const { return maxHp_; }

private:
    int maxHp_;
    int hp_;
};

// ─────────── Mana ───────────
class Mana
{
public:
    explicit Mana(int maxMp = 50) : maxMp_(maxMp), mp_(maxMp) {}

    bool Spend(int amount)
    {
        if (mp_ < amount) return false;
        mp_ -= amount;
        return true;
    }

    void Add(int amount) { mp_ += amount; if (mp_ > maxMp_) mp_ = maxMp_; }

    void SetMax(int newMax)
    {
        if (newMax < 0) newMax = 0;
        int missing = maxMp_ - mp_;
        maxMp_ = newMax;
        mp_ = maxMp_ - missing;
        if (mp_ > maxMp_) mp_ = maxMp_;
        if (mp_ < 0) mp_ = 0;
    }

    void FullRestore() { mp_ = maxMp_; }

    int Current() const { return mp_; }
    int Max()     const { return maxMp_; }

private:
    int maxMp_;
    int mp_;
};

// ─────────── Regeneration ───────────
class Regeneration
{
public:
    Regeneration() : rate_(0.f), acc_(0.f) {}
    explicit Regeneration(float ratePerSec) : rate_(ratePerSec), acc_(0.f) {}

    void SetRate(float r) { rate_ = r; }
    float Rate() const    { return rate_; }

    // Возвращает целое число единиц, накопленных за этот кадр.
    int Update(float dt)
    {
        if (rate_ <= 0.f) return 0;
        acc_ += dt * rate_;
        int amount = (int)acc_;
        if (amount > 0) acc_ -= (float)amount;
        return amount;
    }

private:
    float rate_;
    float acc_;
};

// ─────────── Experience ───────────
class Experience
{
public:
    Experience() : exp_(0), level_(1), expForNext_(100) {}

    void AddExp(int amount)
    {
        if (level_ >= 30) return; // потолок уровня
        exp_ += amount;
        while (exp_ >= expForNext_ && level_ < 30)
        {
            exp_ -= expForNext_;
            ++level_;
            expForNext_ = 100 + (level_ - 1) * 50;
        }
    }

    int Level()   const { return level_; }
    int Current() const { return exp_; }
    int ForNext() const { return expForNext_; }

private:
    int exp_;
    int level_;
    int expForNext_;
};

// ─────────── Physics ───────────
class Physics
{
public:
    Physics(sf::Vector2f pos, sf::Vector2f size)
        : position_(pos), velocity_(0.f, 0.f), size_(size) {}

    void Update(float dt) { position_ = position_ + velocity_ * dt; }

    sf::Vector2f Position() const    { return position_; }
    void SetPosition(sf::Vector2f p) { position_ = p; }

    sf::Vector2f Velocity() const    { return velocity_; }
    void SetVelocity(sf::Vector2f v) { velocity_ = v; }

    sf::FloatRect Bounds() const
    {
        return sf::FloatRect(
            position_.x - size_.x * 0.5f,
            position_.y - size_.y * 0.5f,
            size_.x,
            size_.y);
    }

private:
    sf::Vector2f position_;
    sf::Vector2f velocity_;
    sf::Vector2f size_;
};

// ─────────── SpriteRenderer ───────────
class SpriteRenderer
{
public:
    SpriteRenderer(float radius, sf::Color color)
        : shape_(radius), baseColor_(color)
    {
        shape_.setOrigin(radius, radius);
        shape_.setFillColor(color);
        shape_.setOutlineColor(sf::Color::Black);
        shape_.setOutlineThickness(2.f);
    }

    void SetColor(sf::Color c) { shape_.setFillColor(c); }
    void ResetColor()          { shape_.setFillColor(baseColor_); }
    sf::Color BaseColor() const { return baseColor_; }   // цвет героя для свечения/панели

    void Render(sf::RenderTarget& target, sf::Vector2f pos)
    {
        shape_.setPosition(pos);
        target.draw(shape_);
    }
	void RenderFaded(sf::RenderTarget& target, sf::Vector2f pos, sf::Uint8 alpha)
	{
	    sf::CircleShape tmp = shape_;
	    sf::Color c = baseColor_;
	    c.a = alpha;
	    tmp.setFillColor(c);
	
	    sf::Color oc = tmp.getOutlineColor();
	    oc.a = alpha;
	    tmp.setOutlineColor(oc);
	
	    tmp.setPosition(pos);
	    target.draw(tmp);
	}

private:
    sf::CircleShape shape_;
    sf::Color baseColor_;
};

// ─────────── PathFollower ───────────
class PathFollower
{
public:
    PathFollower() : index_(0) {}

    void SetPath(const std::vector<sf::Vector2f>& path, sf::Vector2f currentPos)
	{
	    path_ = path;
	    if (path_.empty()) { index_ = 0; return; }
	    // Если первая точка пути рядом с текущей позицией — пропускаем её,
	    // как и раньше. Если далеко (character в углу тайла) — идём сначала к ней.
	    if (oh::Length(path_[0] - currentPos) < 8.f) index_ = 1;
	    else                                          index_ = 0;
	}

    void Clear() { path_.clear(); index_ = 0; }

    bool IsMoving() const { return index_ < path_.size(); }

    sf::Vector2f Update(sf::Vector2f currentPos, float speed)
    {
        if (!IsMoving()) return sf::Vector2f(0.f, 0.f);

        sf::Vector2f target = path_[index_];
        sf::Vector2f to = target - currentPos;
        float dist = oh::Length(to);

        if (dist < 4.f)
        {
            ++index_;
            if (!IsMoving()) return sf::Vector2f(0.f, 0.f);
            return Update(currentPos, speed);
        }

        return (to / dist) * speed;
    }

private:
    std::vector<sf::Vector2f> path_;
    std::size_t index_;
};

// ─────────── Attack ───────────
class Attack
{
public:
    Attack(float range, int dmgMin, int dmgMax, float attackSpeed, bool ranged)
        : range_(range), dmgMin_(dmgMin), dmgMax_(dmgMax),
          attackSpeed_(attackSpeed), timer_(0.f), ranged_(ranged) {}

    void Update(float dt) { if (timer_ > 0.f) timer_ -= dt; }
    bool Ready() const { return timer_ <= 0.f; }
    float Range() const { return range_; }
    bool IsRanged() const { return ranged_; }
    int   DmgMin() const { return dmgMin_; }
    int   DmgMax() const { return dmgMax_; }
    float Speed() const  { return attackSpeed_; }
    void StartCooldown() { timer_ = (attackSpeed_ > 0.01f) ? (1.f / attackSpeed_) : 1.f; }
	void SetRange(float r) { range_ = r; }
	void SetRanged(bool r) { ranged_ = r; }
    int RollDamage() const
    {
        if (dmgMin_ >= dmgMax_) return dmgMin_;
        return dmgMin_ + oh::Rng::Instance().NextInt(dmgMax_ - dmgMin_ + 1);
    }

    void SetDamage(int minD, int maxD) { dmgMin_ = minD; dmgMax_ = maxD; }
    void SetAttackSpeed(float v) { attackSpeed_ = v; }

private:
    float range_;
    int dmgMin_, dmgMax_;
    float attackSpeed_;
    float timer_;
    bool ranged_;
};

// ─────────── StatusEffect ───────────
class StatusEffects
{
public:
    StatusEffects() : stunLeft_(0.f), slowPercent_(0.f), slowLeft_(0.f) {}

    void AddStun(float d) { if (d > stunLeft_) stunLeft_ = d; }
    void AddSlow(float percent, float duration)
    {
        if (percent > slowPercent_) slowPercent_ = percent;
        if (duration > slowLeft_) slowLeft_ = duration;
    }

    void Update(float dt)
    {
        if (stunLeft_ > 0.f) { stunLeft_ -= dt; if (stunLeft_ < 0.f) stunLeft_ = 0.f; }
        if (slowLeft_ > 0.f)
        {
            slowLeft_ -= dt;
            if (slowLeft_ < 0.f) { slowLeft_ = 0.f; slowPercent_ = 0.f; }
        }
    }

	void Clear()
	{
	    stunLeft_ = 0.f;
	    slowPercent_ = 0.f;
	    slowLeft_ = 0.f;
	}

    bool HasStun() const { return stunLeft_ > 0.f; }
    bool HasSlow() const { return slowLeft_ > 0.f; }
    float SlowPercent() const { return slowPercent_; }



private:
    float stunLeft_, slowPercent_, slowLeft_;
};