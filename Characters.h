#pragma once
#include "OverHead.h"

class Health {
public:
    explicit Health(int maxHp = 100) : maxHp_(maxHp), hp_(maxHp) {}
    void TakeDamage(int amount) { hp_ -= amount; if (hp_ < 0) hp_ = 0; }
    void Heal(int amount) { hp_ += amount; if (hp_ > maxHp_) hp_ = maxHp_; }
    void SetMax(int newMax)
    {
        if (newMax < 1) newMax = 1;
        int missing = maxHp_ - hp_;
        maxHp_ = newMax;
        hp_ = maxHp_ - missing;
        if (hp_ > maxHp_) hp_ = maxHp_;
        if (hp_ < 1) hp_ = 1;
    }
    void FullHeal() { hp_ = maxHp_; }
    bool IsDead() const { return hp_ <= 0; }
    int Current() const { return hp_; }
    int Max() const { return maxHp_; }
private:
    int maxHp_, hp_;
};

class Mana {
public:
    explicit Mana(int maxMp = 50) : maxMp_(maxMp), mp_(maxMp) {}
    bool Spend(int amount) { if (mp_ < amount) return false; mp_ -= amount; return true; }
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
    int Max() const { return maxMp_; }
private:
    int maxMp_, mp_;
};

class Regeneration {
public:
    Regeneration() : rate_(0.f), acc_(0.f) {}
    explicit Regeneration(float ratePerSec) : rate_(ratePerSec), acc_(0.f) {}
    void SetRate(float r) { rate_ = r; }
    int Update(float dt)
    {
        if (rate_ <= 0.f) return 0;
        acc_ += dt * rate_;
        int amount = (int)acc_;
        if (amount > 0) acc_ -= (float)amount;
        return amount;
    }
private:
    float rate_, acc_;
};

class Experience { /* без изменений */ };

class Physics { /* без изменений */ };

class SpriteRenderer { /* без изменений */ };

class PathFollower { /* без изменений */ };

class Attack {
public:
    Attack(float range, int dmgMin, int dmgMax, float attackSpeed, bool ranged)
        : range_(range), dmgMin_(dmgMin), dmgMax_(dmgMax),
          attackSpeed_(attackSpeed), timer_(0.f), ranged_(ranged) {}
    void Update(float dt) { if (timer_ > 0.f) timer_ -= dt; }
    bool Ready() const { return timer_ <= 0.f; }
    float Range() const { return range_; }
    bool IsRanged() const { return ranged_; }
    void StartCooldown() { timer_ = (attackSpeed_ > 0.01f) ? (1.f / attackSpeed_) : 1.f; }
    int RollDamage() const {
        if (dmgMin_ >= dmgMax_) return dmgMin_;
        return dmgMin_ + (rand() % (dmgMax_ - dmgMin_ + 1));
    }
    void SetDamage(int minD, int maxD) { dmgMin_ = minD; dmgMax_ = maxD; }
    void SetAttackSpeed(float v) { attackSpeed_ = v; }
private:
    float range_; int dmgMin_, dmgMax_; float attackSpeed_; float timer_; bool ranged_;
};

class StatusEffects {
public:
    StatusEffects() : stunLeft_(0.f), slowPercent_(0.f), slowLeft_(0.f) {}
    void AddStun(float d) { if (d > stunLeft_) stunLeft_ = d; }
    void AddSlow(float percent, float duration) {
        if (percent > slowPercent_) slowPercent_ = percent;
        if (duration > slowLeft_) slowLeft_ = duration;
    }
    void Update(float dt) {
        if (stunLeft_ > 0.f) { stunLeft_ -= dt; if (stunLeft_ < 0.f) stunLeft_ = 0.f; }
        if (slowLeft_ > 0.f) {
            slowLeft_ -= dt;
            if (slowLeft_ < 0.f) { slowLeft_ = 0.f; slowPercent_ = 0.f; }
        }
    }
    bool HasStun() const { return stunLeft_ > 0.f; }
    bool HasSlow() const { return slowLeft_ > 0.f; }
    float SlowPercent() const { return slowPercent_; }
private:
    float stunLeft_, slowPercent_, slowLeft_;
};