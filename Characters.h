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

	virtual void Heal(int amount) = 0;
    virtual void TakeDamage(int amount, DamageType type) = 0;

    virtual float PhysLifesteal() const = 0;
    virtual float MagicLifesteal() const = 0;
    virtual float BurnDps() const = 0;
    virtual float BurnRadius() const = 0;

    virtual bool  HasAura() const = 0;
    virtual float AuraRadius() const = 0;
    virtual const StatBonus& AuraBonus() const = 0;

    virtual void RecalculateStats() = 0;
    virtual void ClearExternalBonuses() = 0;
    virtual void AddExternalBonus(const StatBonus& b) = 0;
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
	float meleeAnim_;
	float hitFlash_;
	float baseMoveSpeed_;
    StatBonus combinedBonus_;
    StatBonus externalBonus_;
    bool hasAura_;
    StatBonus auraBonus_;
    float auraRadius_;

public:
    Hero(const HeroBlueprint& bp, sf::Vector2f pos, int ownerId)
        : health_(1), mana_(0), physics_(pos, sf::Vector2f(44.f, 44.f)),
		  renderer_(22.f, bp.color), follower_(),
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
		  name_(bp.name), 
		  meleeAnim_(0.f), 
		  hitFlash_(0.f),
		  baseMoveSpeed_(bp.moveSpeed),
          combinedBonus_(), externalBonus_(),
          hasAura_(false), auraBonus_(), auraRadius_(0.f)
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
    bool IsDead() const { return health_.IsDead(); }
    void ApplyStun(float d) { effects_.AddStun(d); }
    bool IsStunned() const { return effects_.HasStun(); }
    void ApplySlow(float p, float d) { effects_.AddSlow(p, d); }
	void Heal(int amount) override { if (!health_.IsDead()) health_.Heal(amount); }

	float PhysLifesteal() const override { return combinedBonus_.lifestealPhysPct; }
	float MagicLifesteal() const override { return combinedBonus_.lifestealMagicPct; }
	float BurnDps() const override { return combinedBonus_.burnDps; }
	float BurnRadius() const override { return combinedBonus_.burnRadius; }
	
	bool HasAura() const override { return hasAura_; }
	float AuraRadius() const override { return auraRadius_; }
	const StatBonus& AuraBonus() const override { return auraBonus_; }
	
	void ClearExternalBonuses() override { externalBonus_ = StatBonus(); }
	void AddExternalBonus(const StatBonus& b) override { externalBonus_.Add(b); }

	void TakeDamage(int amount) { TakeDamage(amount, DamageType::Physical); }

	void TakeDamage(int amount, DamageType type) override
	{
	    if (health_.IsDead()) return;
	
	    if (combinedBonus_.dodgePct > 0.f
	        && (rand() % 100) < (int)combinedBonus_.dodgePct)
	        return;
	
	    float resist = (type == DamageType::Magical)
	        ? combinedBonus_.magicResistPct
	        : combinedBonus_.physResistPct;
	
	    if (type != DamageType::Pure)
	        amount = (int)(amount * (1.f - resist * 0.01f));
	
	    if (amount < 0) amount = 0;
	
	    health_.TakeDamage(amount);
	    if (amount > 0 && !health_.IsDead())
	        hitFlash_ = 0.12f;
	}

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
    StatBonus total = externalBonus_;
    bool hasAura = false;
    StatBonus auraBonus;
    float auraRadius = 0.f;

    for (std::size_t i = 0; i < abilities_.size(); ++i)
    {
        const Ability& ab = abilities_[i];
        if (ab.type != AbilityType::Passive && ab.type != AbilityType::PassiveChance)
            continue;

        if (ab.isAura)
        {
            hasAura = true;
            auraBonus = ab.bonus;
            auraRadius = ab.auraRadius;
        }
        else
        {
            total.Add(ab.bonus);
        }
    }

    combinedBonus_ = total;
    hasAura_ = hasAura;
    auraBonus_ = auraBonus;
    auraRadius_ = auraRadius;

    float str = (float)baseStr_ + gainStr_ * (level_ - 1);
    float agi = (float)baseAgi_ + gainAgi_ * (level_ - 1);
    float intel = (float)baseInt_ + gainInt_ * (level_ - 1);

    str = (str + total.strFlat) * (1.f + total.strPct * 0.01f);
    agi = (agi + total.agiFlat) * (1.f + total.agiPct * 0.01f);
    intel = (intel + total.intFlat) * (1.f + total.intPct * 0.01f);

    int oldMaxHp = health_.Max();
    int newMaxHp = (int)((baseHp_ + str * oh::HP_PER_STR + total.hpFlat)
                         * (1.f + total.hpPct * 0.01f));
    if (newMaxHp < 1) newMaxHp = 1;
    health_.SetMax(newMaxHp);
    if (!health_.IsDead() && newMaxHp > oldMaxHp)
        health_.Heal(newMaxHp - oldMaxHp);

    int oldMaxMp = mana_.Max();
    int newMaxMp = (int)((baseMp_ + intel * oh::MP_PER_INT + total.manaFlat)
                         * (1.f + total.manaPct * 0.01f));
    if (newMaxMp < 0) newMaxMp = 0;
    mana_.SetMax(newMaxMp);
    if (newMaxMp > oldMaxMp)
        mana_.Add(newMaxMp - oldMaxMp);

    hpRegen_.SetRate((baseHpRegen_ + str * oh::HP_REGEN_PER_STR + total.hpRegenFlat)
                     * (1.f + total.hpRegenPct * 0.01f));
    mpRegen_.SetRate((baseMpRegen_ + intel * oh::MP_REGEN_PER_INT + total.manaRegenFlat)
                     * (1.f + total.manaRegenPct * 0.01f));

    armor_ = (baseArmor_ + agi * oh::ARMOR_PER_AGI + total.armorFlat)
             * (1.f + total.armorPct * 0.01f);

    float attackSpeed = (baseAttackSpeed_ + agi * oh::ATTACK_SPEED_PER_AGI + total.attackSpeedFlat)
                        * (1.f + total.attackSpeedPct * 0.01f);
    attack_.SetAttackSpeed(attackSpeed);

    moveSpeed_ = (baseMoveSpeed_ + total.moveSpeedFlat)
                 * (1.f + total.moveSpeedPct * 0.01f);

    float dmgBonus = 0.f;
    if (primary_ == PrimaryAttribute::Strength) dmgBonus = str * oh::DAMAGE_PER_PRIMARY;
    else if (primary_ == PrimaryAttribute::Agility) dmgBonus = agi * oh::DAMAGE_PER_PRIMARY;
    else dmgBonus = intel * oh::DAMAGE_PER_PRIMARY;

    float minD = (baseDmgMin_ + dmgBonus + total.damageFlat)
                 * (1.f + total.damagePct * 0.01f);
    float maxD = (baseDmgMax_ + dmgBonus + total.damageFlat)
                 * (1.f + total.damagePct * 0.01f);
    attack_.SetDamage((int)minD, (int)maxD);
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

		if (meleeAnim_ > 0.f) meleeAnim_ -= dt;
		if (hitFlash_ > 0.f) hitFlash_ -= dt;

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
				
				    if (combinedBonus_.critChancePct > 0.f
				        && (rand() % 100) < (int)combinedBonus_.critChancePct)
				        dmg = (int)(dmg * (1.f + combinedBonus_.critDamagePct * 0.01f));
				
				    if (attack_.IsRanged())
				    {
				        float stunDur = 0.f;
				        if (combinedBonus_.stunChancePct > 0.f
				            && (rand() % 100) < (int)combinedBonus_.stunChancePct)
				            stunDur = combinedBonus_.stunDuration;
				
				        pending_.push_back(Projectile(
				            physics_.Position(), target_, dmg, stunDur, 600.f,
				            DamageType::Physical,
				            combinedBonus_.slowOnHitPct,
				            combinedBonus_.slowOnHitDuration,
				            this));
				    }
				    else
				    {
				        target_->TakeDamage(dmg, DamageType::Physical);
				
				        if (combinedBonus_.lifestealPhysPct > 0.f)
				            health_.Heal((int)(dmg * combinedBonus_.lifestealPhysPct * 0.01f));
				
				        if (combinedBonus_.stunChancePct > 0.f
				            && (rand() % 100) < (int)combinedBonus_.stunChancePct)
				            target_->ApplyStun(combinedBonus_.stunDuration);
				
				        if (combinedBonus_.slowOnHitPct > 0.f)
				            target_->ApplySlow(combinedBonus_.slowOnHitPct,
				                               combinedBonus_.slowOnHitDuration);
				
				        meleeAnim_ = 0.25f;
				    }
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

	if (hitFlash_ > 0.f)
    {
        float r = physics_.Bounds().width * 0.5f;
        sf::CircleShape flash(r + 2.f);
        flash.setOrigin(r + 2.f, r + 2.f);
        flash.setPosition(physics_.Position());
        flash.setFillColor(sf::Color::Transparent);
        flash.setOutlineColor(sf::Color(255, 255, 180, 230));
        flash.setOutlineThickness(3.f);
        target.draw(flash);
    }
	
	    const sf::Vector2f pos = physics_.Position();
		const float w = 68.f, h = 8.f;
		const float x = pos.x - w * 0.5f;
		const float y = pos.y - 48.f;
	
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

		if (meleeAnim_ > 0.f && target_ != 0 && !target_->IsDead())
        {
            sf::Vector2f to = target_->Position() - physics_.Position();
            float len = oh::Length(to);
            if (len > 0.001f)
            {
                sf::Vector2f dir = to / len;
                float angleDeg = std::atan2(dir.y, dir.x) * 180.f / 3.14159265f;

                float radius = physics_.Bounds().width * 0.5f;

                // Анимация выпада: за 0.25 сек полоска чуть продвигается вперёд
                float progress = 1.f - (meleeAnim_ / 0.25f);
                if (progress < 0.f) progress = 0.f;
                if (progress > 1.f) progress = 1.f;

                const float startDist = radius + 2.f;
                const float slashLen  = 24.f;   // короткий выпад, а не на пол-экрана
                const float thickness = 7.f;

                sf::Vector2f start = physics_.Position() + dir * (startDist + 6.f * progress);

                // Чёрная подложка
                sf::RectangleShape outline(sf::Vector2f(slashLen + 4.f, thickness + 4.f));
                outline.setOrigin(0.f, (thickness + 4.f) * 0.5f);
                outline.setPosition(start);
                outline.setRotation(angleDeg);
                outline.setFillColor(sf::Color(0, 0, 0, 200));
                target.draw(outline);

                // Светлый выпад (чуть желтоватый, чтобы отличать от белого фона)
                sf::Uint8 alpha = (sf::Uint8)(255.f * (1.f - 0.35f * progress));
                sf::RectangleShape slash(sf::Vector2f(slashLen, thickness));
                slash.setOrigin(0.f, thickness * 0.5f);
                slash.setPosition(start);
                slash.setRotation(angleDeg);
                slash.setFillColor(sf::Color(255, 250, 210, alpha));
                target.draw(slash);
            }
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
	float meleeAnim_;
	sf::Color projColor_;
	float hitFlash_;

	float baseMoveSpeed_;
    StatBonus combinedBonus_;
    StatBonus externalBonus_;
    bool hasAura_;
    StatBonus auraBonus_;
    float auraRadius_;


public:
    Unit(sf::Vector2f pos, sf::Color color, int ownerId, int level = 1)
        : health_(60 + level * 10), physics_(pos, sf::Vector2f(40.f, 40.f)),
		  renderer_(20.f, color), follower_(),
          attack_(80.f, 10, 14, 1.2f, false),
          ownerId_(ownerId), spawn_(pos), target_(0),
          level_(level), armor_(0.f), moveSpeed_(150.f),
          baseHp_(60), hpPerLevel_(10), baseArmor_(0.f), armorPerLevel_(0.1f),
          baseDmgMin_(10), baseDmgMax_(14), dmgPerLevel_(2),
          baseAttackSpeed_(1.2f), attackRanged_(false),
		  name_(L"Юнит"), pending_(), projectileSpeed_(600.f), deathFade_(0.f),
		  meleeAnim_(0.f), projColor_(sf::Color(255, 200, 80)), hitFlash_(0.f),
		  baseMoveSpeed_(150.f),
          combinedBonus_(), externalBonus_(),
          hasAura_(false), auraBonus_(), auraRadius_(0.f)
    {
        RecalculateStats();
        health_.FullHeal();
    }

	float PhysLifesteal() const override { return combinedBonus_.lifestealPhysPct; }
	float MagicLifesteal() const override { return combinedBonus_.lifestealMagicPct; }
	float BurnDps() const override { return combinedBonus_.burnDps; }
	float BurnRadius() const override { return combinedBonus_.burnRadius; }
	
	bool HasAura() const override { return hasAura_; }
	float AuraRadius() const override { return auraRadius_; }
	const StatBonus& AuraBonus() const override { return auraBonus_; }
	
	void ClearExternalBonuses() override { externalBonus_ = StatBonus(); }
	void AddExternalBonus(const StatBonus& b) override { externalBonus_.Add(b); }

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
    bool IsDead() const { return health_.IsDead(); }

	void TakeDamage(int amount) { TakeDamage(amount, DamageType::Physical); }

	void TakeDamage(int amount, DamageType type) override
	{
	    if (health_.IsDead()) return;
	
	    if (combinedBonus_.dodgePct > 0.f
	        && (rand() % 100) < (int)combinedBonus_.dodgePct)
	        return;
	
	    float resist = (type == DamageType::Magical)
	        ? combinedBonus_.magicResistPct
	        : combinedBonus_.physResistPct;
	
	    if (type != DamageType::Pure)
	        amount = (int)(amount * (1.f - resist * 0.01f));
	
	    if (amount < 0) amount = 0;
	
	    health_.TakeDamage(amount);
	    if (amount > 0 && !health_.IsDead())
	        hitFlash_ = 0.12f;
	}

void Heal(int amount) override { if (!health_.IsDead()) health_.Heal(amount); }

    void SetAbilities(const std::vector<Ability>& list) { abilities_ = list; }
    const std::vector<Ability>& Abilities() const { return abilities_; }
    int AbilityCount() const { return (int)abilities_.size(); }
    bool TryCast(int abilityIdx, sf::Vector2f targetPos, Character* targetUnit);

void RecalculateStats() override
{
    StatBonus total = externalBonus_;
    bool hasAura = false;
    StatBonus auraBonus;
    float auraRadius = 0.f;

    for (std::size_t i = 0; i < abilities_.size(); ++i)
    {
        const Ability& ab = abilities_[i];
        if (ab.type != AbilityType::Passive && ab.type != AbilityType::PassiveChance)
            continue;
        if (ab.isAura)
        {
            hasAura = true;
            auraBonus = ab.bonus;
            auraRadius = ab.auraRadius;
        }
        else total.Add(ab.bonus);
    }

    combinedBonus_ = total;
    hasAura_ = hasAura;
    auraBonus_ = auraBonus;
    auraRadius_ = auraRadius;

    int oldMaxHp = health_.Max();
    float baseHp = (float)(baseHp_ + (level_ - 1) * hpPerLevel_);
    int newMaxHp = (int)((baseHp + total.hpFlat) * (1.f + total.hpPct * 0.01f));
    if (newMaxHp < 1) newMaxHp = 1;
    health_.SetMax(newMaxHp);
    if (!health_.IsDead() && newMaxHp > oldMaxHp)
        health_.Heal(newMaxHp - oldMaxHp);

    armor_ = (baseArmor_ + (level_ - 1) * armorPerLevel_ + total.armorFlat)
             * (1.f + total.armorPct * 0.01f);

    attack_.SetAttackSpeed((baseAttackSpeed_ + total.attackSpeedFlat)
                           * (1.f + total.attackSpeedPct * 0.01f));

    float minD = (baseDmgMin_ + (level_ - 1) * dmgPerLevel_ + total.damageFlat)
                 * (1.f + total.damagePct * 0.01f);
    float maxD = (baseDmgMax_ + (level_ - 1) * dmgPerLevel_ + total.damageFlat)
                 * (1.f + total.damagePct * 0.01f);
    attack_.SetDamage((int)minD, (int)maxD);

    moveSpeed_ = (baseMoveSpeed_ + total.moveSpeedFlat)
                 * (1.f + total.moveSpeedPct * 0.01f);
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
    baseMoveSpeed_ = moveSpeed;

    attack_.SetRange(attackRange);
    attack_.SetRanged(ranged);
    attack_.SetDamage(dmgMin, dmgMax);
    attack_.SetAttackSpeed(baseAttackSpeed_);
	switch (ownerId_)
	{
	    case 2: projColor_ = sf::Color(200, 40, 40);   break; // тёмно-красный
	    case 3: projColor_ = sf::Color(40, 160, 40);   break; // тёмно-зелёный
	    case 4: projColor_ = sf::Color(140, 60, 200);  break; // тёмно-фиолетовый
	    case 5: projColor_ = sf::Color(40, 100, 200);  break; // тёмно-синий
	    default: projColor_ = sf::Color(220, 160, 40); break;
	}
	RecalculateStats();
    health_.FullHeal();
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

		if (meleeAnim_ > 0.f) meleeAnim_ -= dt;
		if (hitFlash_ > 0.f) hitFlash_ -= dt;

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
{
    float stunDur = 0.f;
    if (combinedBonus_.stunChancePct > 0.f
        && (rand() % 100) < (int)combinedBonus_.stunChancePct)
        stunDur = combinedBonus_.stunDuration;

    Projectile p(physics_.Position(), target_, dmg, stunDur, projectileSpeed_,
                 DamageType::Physical,
                 combinedBonus_.slowOnHitPct,
                 combinedBonus_.slowOnHitDuration,
                 this);
    p.SetColor(projColor_);
    pending_.push_back(p);
}
		            else
		            {
		                target_->TakeDamage(dmg);
		                meleeAnim_ = 0.25f;
		            }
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

		if (hitFlash_ > 0.f)
		{
		    float r = physics_.Bounds().width * 0.5f;
		    sf::CircleShape flash(r + 2.f);
		    flash.setOrigin(r + 2.f, r + 2.f);
		    flash.setPosition(physics_.Position());
		    flash.setFillColor(sf::Color::Transparent);
		    flash.setOutlineColor(sf::Color(255, 255, 180, 230));
		    flash.setOutlineThickness(3.f);
		    target.draw(flash);
		}
	
	    const sf::Vector2f pos = physics_.Position();
		const float w = 46.f, h = 6.f;
		const float x = pos.x - w * 0.5f;
		const float y = pos.y - 36.f;
	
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

	    if (meleeAnim_ > 0.f && target_ != 0 && !target_->IsDead())
        {
            sf::Vector2f to = target_->Position() - physics_.Position();
            float len = oh::Length(to);
            if (len > 0.001f)
            {
                sf::Vector2f dir = to / len;
                float angleDeg = std::atan2(dir.y, dir.x) * 180.f / 3.14159265f;

                float radius = physics_.Bounds().width * 0.5f;

                // Анимация выпада: за 0.25 сек полоска чуть продвигается вперёд
                float progress = 1.f - (meleeAnim_ / 0.25f);
                if (progress < 0.f) progress = 0.f;
                if (progress > 1.f) progress = 1.f;

                const float startDist = radius + 2.f;
                const float slashLen  = 24.f;   // короткий выпад, а не на пол-экрана
                const float thickness = 7.f;

                sf::Vector2f start = physics_.Position() + dir * (startDist + 6.f * progress);

                // Чёрная подложка
                sf::RectangleShape outline(sf::Vector2f(slashLen + 4.f, thickness + 4.f));
                outline.setOrigin(0.f, (thickness + 4.f) * 0.5f);
                outline.setPosition(start);
                outline.setRotation(angleDeg);
                outline.setFillColor(sf::Color(0, 0, 0, 200));
                target.draw(outline);

                // Светлый выпад (чуть желтоватый, чтобы отличать от белого фона)
                sf::Uint8 alpha = (sf::Uint8)(255.f * (1.f - 0.35f * progress));
                sf::RectangleShape slash(sf::Vector2f(slashLen, thickness));
                slash.setOrigin(0.f, thickness * 0.5f);
                slash.setPosition(start);
                slash.setRotation(angleDeg);
                slash.setFillColor(sf::Color(255, 250, 210, alpha));
                target.draw(slash);
            }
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
        ab.toggled = !ab.toggled;
        ab.StartCooldown();
        return true;
    }

    // ─── Валидация ───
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

    // ─── Применение ───
    switch (ab.effectId)
    {
        case EffectId::StunShot:
            pending_.push_back(Projectile(
                physics_.Position(), targetUnit, ab.damage, ab.stunDuration,
                600.f, DamageType::Magical, 0.f, 0.f, this));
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