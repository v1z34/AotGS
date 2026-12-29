#pragma once
#include "Components.h"
#include "Projectile.h"
#include "Ability.h"
#include "HeroBlueprint.h"
#include <vector>

class TileMap;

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
    virtual bool TryCast(int abilityIdx, sf::Vector2f targetPos, Character* targetUnit) = 0;
    virtual int AbilityCount() const = 0;
    virtual const std::vector<Ability>& Abilities() const = 0;
	virtual void SetPosition(sf::Vector2f p) = 0;
virtual const sf::String& Name() const = 0;
};

class Hero : public Character
{
private:

    StatusEffects effects_;
    std::vector<Ability> abilities_;
    Health health_;
    Mana mana_;
    Regeneration hpRegen_, mpRegen_;
    Experience exp_;
    Physics physics_;
    SpriteRenderer renderer_;
    PathFollower follower_;
    Attack attack_;
    int ownerId_;
    sf::Vector2f spawn_;
    Character* target_;
    std::vector<Projectile> pending_;
    int level_;
    float armor_, moveSpeed_;
    int baseStr_, baseAgi_, baseInt_;
    float gainStr_, gainAgi_, gainInt_;
    PrimaryAttribute primary_;
    int baseHp_, baseMp_;
    float baseHpRegen_, baseMpRegen_;
    float baseArmor_, baseAttackSpeed_;
    int baseDmgMin_, baseDmgMax_;
    bool attackRanged_;
	float respawnTimer_;
	bool  waitingRespawn_;

public:
    Hero(const HeroBlueprint& bp, sf::Vector2f pos, int ownerId)
        : health_(1), mana_(0), physics_(pos, sf::Vector2f(24.f, 24.f)),
          renderer_(12.f, bp.color), follower_(),
          attack_(bp.attackRange, bp.damageMin, bp.damageMax, bp.baseAttackSpeed, bp.attackRanged),
          ownerId_(ownerId), spawn_(pos), target_(0),
          level_(1), armor_(0.f), moveSpeed_(bp.moveSpeed),
          baseStr_(bp.baseStr), baseAgi_(bp.baseAgi), baseInt_(bp.baseInt),
          gainStr_(bp.gainStr), gainAgi_(bp.gainAgi), gainInt_(bp.gainInt),
          primary_(bp.primary), baseHp_(bp.baseHp), baseMp_(bp.baseMp),
          baseHpRegen_(bp.baseHpRegen), baseMpRegen_(bp.baseMpRegen),
          baseArmor_(bp.baseArmor), baseAttackSpeed_(bp.baseAttackSpeed),
          baseDmgMin_(bp.damageMin), baseDmgMax_(bp.damageMax),
          attackRanged_(bp.attackRanged),
		  respawnTimer_(0.f),
		  waitingRespawn_(false),
		  name_(bp.name)
    {
        abilities_ = bp.abilities;
        for (std::size_t i = 0; i < abilities_.size(); ++i)
            abilities_[i].SetLevel(1);
        health_.SetMax(100); health_.FullHeal();
        mana_.SetMax(50); mana_.FullRestore();
        RecalculateStats();
        health_.FullHeal(); mana_.FullRestore();

    }

	sf::String name_;
	void SetPosition(sf::Vector2f p) { physics_.SetPosition(p); }
	const sf::String& Name() const { return name_; }
    sf::Vector2f Position() const { return physics_.Position(); }
    sf::FloatRect Bounds() const { return physics_.Bounds(); }
    void SetPath(const std::vector<sf::Vector2f>& path) { follower_.SetPath(path, physics_.Position()); }
    void SetTarget(Character* t) { target_ = t; }
    Character* Target() const { return target_; }
    int OwnerId() const { return ownerId_; }
    float AttackRange() const { return attack_.Range(); }
    void TakeDamage(int amount) { health_.TakeDamage(amount); }
    bool IsDead() const { return health_.IsDead(); }
    void ApplyStun(float d) { effects_.AddStun(d); }
    bool IsStunned() const { return effects_.HasStun(); }
    void ApplySlow(float p, float d) { effects_.AddSlow(p, d); }

	 std::vector<Projectile> TakePendingProjectiles()
    {
        std::vector<Projectile> out;
        out.swap(pending_);
        return out;
    }

    const std::vector<Ability>& Abilities() const { return abilities_; }
    int AbilityCount() const { return (int)abilities_.size(); }
    bool TryCast(int abilityIdx, sf::Vector2f targetPos, Character* targetUnit);

    void SetAbilities(const std::vector<Ability>& list)
    {
        abilities_ = list;
        for (std::size_t i = 0; i < abilities_.size(); ++i)
            abilities_[i].SetLevel(1);
    }

	void Respawn()
	{
	    physics_.SetPosition(spawn_);
	    physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
	    follower_.Clear();
	    effects_.Clear();
	    health_.FullHeal();
	    mana_.FullRestore();
	    target_ = 0;
	    waitingRespawn_ = false;
	    respawnTimer_ = 0.f;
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

        health_.SetMax(baseHp_ + (int)(str * oh::HP_PER_STR));
        mana_.SetMax(baseMp_ + (int)(intel * oh::MP_PER_INT));
        hpRegen_.SetRate(baseHpRegen_ + str * oh::HP_REGEN_PER_STR);
        mpRegen_.SetRate(baseMpRegen_ + intel * oh::MP_REGEN_PER_INT);
        armor_ = baseArmor_ + agi * oh::ARMOR_PER_AGI;
        attack_.SetAttackSpeed(baseAttackSpeed_ + agi * oh::ATTACK_SPEED_PER_AGI);

        float dmgBonus = 0.f;
        if (primary_ == PrimaryAttribute::Strength) dmgBonus = str * oh::DAMAGE_PER_PRIMARY;
        else if (primary_ == PrimaryAttribute::Agility) dmgBonus = agi * oh::DAMAGE_PER_PRIMARY;
        else dmgBonus = intel * oh::DAMAGE_PER_PRIMARY;

        attack_.SetDamage(baseDmgMin_ + (int)dmgBonus, baseDmgMax_ + (int)dmgBonus);
    }

	void Update(float dt, TileMap& map) override
	{
	    effects_.Update(dt);
	    for (std::size_t ai = 0; ai < abilities_.size(); ++ai)
	        abilities_[ai].Update(dt);
	
	    // ─── Мёртвый герой: ждём респавна ───
	    if (health_.IsDead())
	    {
	        follower_.Clear();
	        physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
	
	        if (!waitingRespawn_)
	        {
	            waitingRespawn_ = true;
	            respawnTimer_ = (float)level_ * 3.5f;
	        }
	        else
	        {
	            respawnTimer_ -= dt;
	            if (respawnTimer_ <= 0.f)
	                Respawn();
	        }
	        return;
	    }
	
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
	        physics_.SetVelocity(follower_.Update(physics_.Position(), speed));
	    }
	    else
	    {
	        physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
	    }
	
	    physics_.Update(dt);
	
	    if (target_ != 0 && !target_->IsDead())
	    {
	        sf::Vector2f to = target_->Position() - physics_.Position();
	        if (oh::Length(to) <= attack_.Range())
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
		if (health_.IsDead())
		{
		    renderer_.RenderFaded(target, physics_.Position(), 80);
		    return;
		}
	    // Перекраска в зависимости от эффектов
	    if (effects_.HasStun())
	        renderer_.SetColor(sf::Color(170, 190, 210)); // серо-голубой
	    else if (effects_.HasSlow())
	        renderer_.SetColor(sf::Color(140, 200, 255)); // голубоватый
	    else
	        renderer_.ResetColor();
	
	    renderer_.Render(target, physics_.Position());
	
	    const sf::Vector2f pos = physics_.Position();
	    const float w = 44.f, h = 6.f;
	    const float x = pos.x - w * 0.5f;
	    const float y = pos.y - 30.f;
	
	    // HP
	    sf::RectangleShape hpBg(sf::Vector2f(w, h));
	    hpBg.setPosition(x, y);
	    hpBg.setFillColor(sf::Color(30, 30, 30, 220));
	    hpBg.setOutlineColor(sf::Color::Black);
	    hpBg.setOutlineThickness(1.f);
	    target.draw(hpBg);
	
	    float hpFrac = (health_.Max() > 0)
	        ? (float)health_.Current() / (float)health_.Max() : 0.f;
	    sf::RectangleShape hpBar(sf::Vector2f(w * hpFrac, h));
	    hpBar.setPosition(x, y);
	    hpBar.setFillColor(sf::Color(210, 50, 50));
	    target.draw(hpBar);
	
	    // MP
	    sf::RectangleShape mpBg(sf::Vector2f(w, h));
	    mpBg.setPosition(x, y - h - 2.f);
	    mpBg.setFillColor(sf::Color(30, 30, 30, 220));
	    mpBg.setOutlineColor(sf::Color::Black);
	    mpBg.setOutlineThickness(1.f);
	    target.draw(mpBg);
	
	    float mpFrac = (mana_.Max() > 0)
	        ? (float)mana_.Current() / (float)mana_.Max() : 0.f;
	    sf::RectangleShape mpBar(sf::Vector2f(w * mpFrac, h));
	    mpBar.setPosition(x, y - h - 2.f);
	    mpBar.setFillColor(sf::Color(60, 120, 230));
	    target.draw(mpBar);
	
	    // Индикатор стана/замедления — кружочек над полосками
	    float dotY = y - h - 2.f - 10.f;
	    if (effects_.HasStun())
	    {
	        sf::CircleShape dot(4.f);
	        dot.setOrigin(4.f, 4.f);
	        dot.setPosition(pos.x, dotY);
	        dot.setFillColor(sf::Color(255, 240, 80)); // жёлтый — стан
	        dot.setOutlineColor(sf::Color::Black);
	        dot.setOutlineThickness(1.f);
	        target.draw(dot);
	    }
	    else if (effects_.HasSlow())
	    {
	        sf::CircleShape dot(4.f);
	        dot.setOrigin(4.f, 4.f);
	        dot.setPosition(pos.x, dotY);
	        dot.setFillColor(sf::Color(120, 200, 255)); // голубой — слоу
	        dot.setOutlineColor(sf::Color::Black);
	        dot.setOutlineThickness(1.f);
	        target.draw(dot);
	    }
	}
};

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
    float armor_, moveSpeed_;
    int baseHp_, hpPerLevel_;
    float baseArmor_, armorPerLevel_;
    int baseDmgMin_, baseDmgMax_, dmgPerLevel_;
    float baseAttackSpeed_;
    bool attackRanged_;
	sf::String name_;
	std::vector<Projectile> pending_;
	float projectileSpeed_;
	float deathFade_;

public:
    Unit(sf::Vector2f pos, sf::Color color, int ownerId, int level = 1)
        : health_(60 + level * 10), physics_(pos, sf::Vector2f(24.f, 24.f)),
          renderer_(12.f, color), follower_(),
          attack_(80.f, 10, 14, 1.2f, false),
          ownerId_(ownerId), spawn_(pos), target_(0),
          level_(level), armor_(0.f), moveSpeed_(150.f),
          baseHp_(60), hpPerLevel_(10), baseArmor_(0.f), armorPerLevel_(0.1f),
          baseDmgMin_(10), baseDmgMax_(14), dmgPerLevel_(2),
          baseAttackSpeed_(1.2f), attackRanged_(false),
		  name_(L"Юнит"), pending_(), projectileSpeed_(600.f), deathFade_(0.f)
    {
        RecalculateStats();
        health_.FullHeal();
    }

	void SetPosition(sf::Vector2f p) { physics_.SetPosition(p); }
	const sf::String& Name() const { return name_; }
	bool IsMoving() const { return follower_.IsMoving(); }

    void ApplyStun(float d) { effects_.AddStun(d); }
    bool IsStunned() const { return effects_.HasStun(); }
    void ApplySlow(float p, float d) { effects_.AddSlow(p, d); }

    std::vector<Projectile> TakePendingProjectiles()
    {
        std::vector<Projectile> out;
        out.swap(pending_);
        return out;
    }

    sf::Vector2f Position() const { return physics_.Position(); }
    sf::FloatRect Bounds() const { return physics_.Bounds(); }
    void SetPath(const std::vector<sf::Vector2f>& path) { follower_.SetPath(path, physics_.Position()); }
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
        health_.SetMax(baseHp_ + (level_ - 1) * hpPerLevel_);
        armor_ = baseArmor_ + (level_ - 1) * armorPerLevel_;
        attack_.SetAttackSpeed(baseAttackSpeed_);
        attack_.SetDamage(baseDmgMin_ + (level_ - 1) * dmgPerLevel_,
                          baseDmgMax_ + (level_ - 1) * dmgPerLevel_);
    }

	void ConfigureCreep(const sf::String& name,int hp, int dmgMin, int dmgMax, float attackInterval, float attackRange, bool ranged, float moveSpeed, float projSpeed)
	{
	    name_ = name;
	    baseHp_ = hp; hpPerLevel_ = 0;
	    health_.SetMax(hp); health_.FullHeal();
	
	    baseArmor_ = 0.f; armorPerLevel_ = 0.f; armor_ = 0.f;
	
	    baseDmgMin_ = dmgMin; baseDmgMax_ = dmgMax; dmgPerLevel_ = 0;
	    baseAttackSpeed_ = (attackInterval > 0.001f) ? (1.f / attackInterval) : 1.f;
	    attackRanged_ = ranged;
	    moveSpeed_ = moveSpeed;
	    projectileSpeed_ = projSpeed;
	
	    attack_.SetRange(attackRange);
	    attack_.SetRanged(ranged);
	    attack_.SetDamage(dmgMin, dmgMax);
	    attack_.SetAttackSpeed(baseAttackSpeed_);
	}


	void Update(float dt, TileMap& map) override
	{
	    // ─── Мёртвый крип: плавное исчезновение ───
	    if (health_.IsDead())
	    {
	        deathFade_ += dt;
	        follower_.Clear();
	        physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
	        return;
	    }
	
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
	        physics_.SetVelocity(follower_.Update(physics_.Position(), speed));
	    }
	    else
	    {
	        physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
	    }
	
	    physics_.Update(dt);
	
	    if (target_ != 0 && !target_->IsDead())
	    {
	        sf::Vector2f to = target_->Position() - physics_.Position();
	        if (oh::Length(to) <= attack_.Range())
	        {
	            follower_.Clear();
	            physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
	
	            if (attack_.Ready())
	            {
	                attack_.StartCooldown();
	                int dmg = attack_.RollDamage();
	                if (attack_.IsRanged())
	                    pending_.push_back(Projectile(physics_.Position(), target_, dmg, 0.f, projectileSpeed_));
	                else
	                    target_->TakeDamage(dmg);
	            }
	        }
	    }
	}

	bool IsRemovable() const
	{
	    return health_.IsDead() && deathFade_ >= 6.f; // 6 секунд плавного исчезновения
	}

    void Render(sf::RenderTarget& target) override
	{
		if (health_.IsDead())
		{
		    float t = deathFade_ / 6.f;
		    if (t < 0.f) t = 0.f;
		    if (t > 1.f) t = 1.f;
		    sf::Uint8 alpha = (sf::Uint8)(255.f * (1.f - t));
		    renderer_.RenderFaded(target, physics_.Position(), alpha);
		    return;
		}

	    if (effects_.HasStun())
	        renderer_.SetColor(sf::Color(170, 190, 210));
	    else if (effects_.HasSlow())
	        renderer_.SetColor(sf::Color(140, 200, 255));
	    else
	        renderer_.ResetColor();
	
	    renderer_.Render(target, physics_.Position());
	
	    const sf::Vector2f pos = physics_.Position();
	    const float w = 36.f, h = 5.f;
	    const float x = pos.x - w * 0.5f;
	    const float y = pos.y - 26.f;
	
	    sf::RectangleShape bg(sf::Vector2f(w, h));
	    bg.setPosition(x, y);
	    bg.setFillColor(sf::Color(30, 30, 30, 220));
	    bg.setOutlineColor(sf::Color::Black);
	    bg.setOutlineThickness(1.f);
	    target.draw(bg);
	
	    float frac = (health_.Max() > 0)
	        ? (float)health_.Current() / (float)health_.Max() : 0.f;
	    sf::RectangleShape bar(sf::Vector2f(w * frac, h));
	    bar.setPosition(x, y);
	    bar.setFillColor(sf::Color(210, 50, 50));
	    target.draw(bar);
	
	    float dotY = y - 10.f;
	    if (effects_.HasStun())
	    {
	        sf::CircleShape dot(4.f);
	        dot.setOrigin(4.f, 4.f);
	        dot.setPosition(pos.x, dotY);
	        dot.setFillColor(sf::Color(255, 240, 80));
	        dot.setOutlineColor(sf::Color::Black);
	        dot.setOutlineThickness(1.f);
	        target.draw(dot);
	    }
	    else if (effects_.HasSlow())
	    {
	        sf::CircleShape dot(4.f);
	        dot.setOrigin(4.f, 4.f);
	        dot.setPosition(pos.x, dotY);
	        dot.setFillColor(sf::Color(120, 200, 255));
	        dot.setOutlineColor(sf::Color::Black);
	        dot.setOutlineThickness(1.f);
	        target.draw(dot);
	    }
	}
};

inline bool Hero::TryCast(int abilityIdx, sf::Vector2f targetPos, Character* targetUnit)
{
	if (health_.IsDead()) return false;
    if (abilityIdx < 0 || abilityIdx >= (int)abilities_.size()) return false;
    Ability& ab = abilities_[abilityIdx];
    if (!ab.IsReady()) return false;

    if (ab.type == AbilityType::Toggle)
    {
        if (!mana_.Spend(ab.manaCost)) return false;
        ab.toggled = !ab.toggled; ab.StartCooldown(); return true;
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

        default: return false;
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
			follower_.Clear();
			physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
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
        default: return false;
    }
    ab.StartCooldown();
    return true;
}