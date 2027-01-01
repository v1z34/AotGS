#pragma once
#include "Components.h"
#include "Projectile.h"
#include "Ability.h"
#include "HeroBlueprint.h"
#include <vector>

class TileMap;

// ─────────────────────────────────────────────────────────────
//  Свечение героя: пульсирующее кольцо (видно на любом фоне)
//  + аддитивное сияние-блум (шейдер от gl_FragCoord, фолбэк — круги).
//  inline-функция: static-поля общие для всех единиц трансляции.
// ─────────────────────────────────────────────────────────────
inline void DrawHeroGlow(sf::RenderTarget& target, sf::Vector2f pos,
                         float radius, sf::Color color)
{
    static sf::Clock glowClock;
    static sf::Shader shader;
    static int state = 0;              // 0 — не проверяли, 1 — шейдер, 2 — фолбэк

    if (state == 0)
    {
        // GLSL без зависимости от текстурных координат: считаем расстояние
        // от gl_FragCoord (пиксели экрана) до центра свечения.
        static const char* SRC =
            "uniform vec2 center;\n"
            "uniform float radius_px;\n"
            "uniform vec3 glow_color;\n"
            "uniform float intensity;\n"
            "void main()\n"
            "{\n"
            "    float r = distance(gl_FragCoord.xy, center) / radius_px;\n"
            "    float a = clamp(1.0 - r, 0.0, 1.0);\n"
            "    a = a * a * intensity;\n"
            "    gl_FragColor = vec4(glow_color * a, 1.0);\n"
            "}\n";
        if (sf::Shader::isAvailable() && shader.loadFromMemory(SRC, sf::Shader::Fragment))
            state = 1;
        else
            state = 2;
    }

    float t = glowClock.getElapsedTime().asSeconds();
    float pulse = 0.5f + 0.5f * std::sin(t * 3.9f);   // 0..1, пульс ~1.6 сек
    float k = 0.60f + 0.40f * pulse;

    // ─── 1. Видимое кольцо под героем (обычный альфа-блендинг) ───
    // Тёмная подложка гарантирует видимость и на ярких тайлах.
    {
        float ringR = 30.f + 3.f * pulse; // 30..33

        sf::CircleShape dark(ringR + 3.f);
        dark.setOrigin(ringR + 3.f, ringR + 3.f);
        dark.setPosition(pos);
        dark.setFillColor(sf::Color::Transparent);
        dark.setOutlineColor(sf::Color(0, 0, 0, 190));
        dark.setOutlineThickness(4.f);
        target.draw(dark);

        sf::CircleShape ring(ringR);
        ring.setOrigin(ringR, ringR);
        ring.setPosition(pos);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineColor(sf::Color(color.r, color.g, color.b, 235));
        ring.setOutlineThickness(3.f);
        target.draw(ring);

        sf::CircleShape core(ringR * 0.72f);
        core.setOrigin(ringR * 0.72f, ringR * 0.72f);
        core.setPosition(pos);
        core.setFillColor(sf::Color::Transparent);
        core.setOutlineColor(sf::Color(255, 255, 255, (sf::Uint8)(70.f + 50.f * pulse)));
        core.setOutlineThickness(1.5f);
        target.draw(core);
    }

    // ─── 2. Аддитивное сияние (блум) ───
    if (state == 1)
    {
        // Центр героя в пикселях экрана; в GL ось Y идёт снизу вверх
        sf::Vector2i pix = target.mapCoordsToPixel(pos);
        sf::Vector2u sz = target.getSize();
        float cx = (float)pix.x + 0.5f;
        float cy = (float)sz.y - (float)pix.y - 0.5f;

        sf::Vector2i edge = target.mapCoordsToPixel(pos + sf::Vector2f(radius, 0.f));
        float dx = (float)(edge.x - pix.x);
        float rpx = (dx < 0.f) ? -dx : dx;
        if (rpx < 8.f) rpx = 8.f;

        shader.setUniform("center", sf::Glsl::Vec2(cx, cy));
        shader.setUniform("radius_px", rpx);
        shader.setUniform("glow_color", sf::Glsl::Vec3(
            (float)color.r / 255.f, (float)color.g / 255.f, (float)color.b / 255.f));
        shader.setUniform("intensity", k);

        sf::VertexArray quad(sf::TriangleStrip, 4);
        quad[0].position = sf::Vector2f(pos.x - radius, pos.y - radius);
        quad[1].position = sf::Vector2f(pos.x + radius, pos.y - radius);
        quad[2].position = sf::Vector2f(pos.x - radius, pos.y + radius);
        quad[3].position = sf::Vector2f(pos.x + radius, pos.y + radius);

        // Чистый аддитив: цвет уже промодулирован шейдером, альфу не трогаем
        sf::RenderStates states;
        states.shader = &shader;
        states.blendMode = sf::BlendMode(sf::BlendMode::One, sf::BlendMode::One);
        target.draw(quad, states);
    }
    else
    {
        // Фолбэк без шейдеров: стопка аддитивных кругов — мягкое сияние
        const float fracs[4]  = { 1.00f, 0.78f, 0.55f, 0.33f };
        const float alphas[4]  = { 55.f,  45.f,  35.f,  25.f };
        for (int i = 0; i < 4; ++i)
        {
            float rr = radius * fracs[i];
            sf::CircleShape c(rr);
            c.setOrigin(rr, rr);
            c.setPosition(pos);
            c.setFillColor(sf::Color(color.r, color.g, color.b,
                                      (sf::Uint8)(alphas[i] * k)));
            target.draw(c, sf::BlendAdd);
        }
    }
}


// ─────────────────────────────────────────────────────────────
//  Командное кольцо под персонажем: свой/чужой + цвет команды.
//  Свой  — гладкое кольцо цвета команды с белым ядром.
//  Чужой — «рваное» кольцо с шипами (агрессивный узор).
// ─────────────────────────────────────────────────────────────
inline void DrawTeamRing(sf::RenderTarget& target, sf::Vector2f pos,
                         float radius, sf::Color color, bool ally)
{
    if (ally)
    {
        sf::CircleShape ring(radius);
        ring.setOrigin(radius, radius);
        ring.setPosition(pos);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineColor(sf::Color(color.r, color.g, color.b, 200));
        ring.setOutlineThickness(2.5f);
        target.draw(ring);

        sf::CircleShape core(radius * 0.55f);
        core.setOrigin(radius * 0.55f, radius * 0.55f);
        core.setPosition(pos);
        core.setFillColor(sf::Color::Transparent);
        core.setOutlineColor(sf::Color(255, 255, 255, 120));
        core.setOutlineThickness(1.5f);
        target.draw(core);
    }
    else
    {
        sf::CircleShape ring(radius);
        ring.setOrigin(radius, radius);
        ring.setPosition(pos);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineColor(sf::Color(color.r, color.g, color.b, 200));
        ring.setOutlineThickness(2.5f);
        target.draw(ring);

        // 8 шипов вокруг кольца — «враждебный» узор
        for (int i = 0; i < 8; ++i)
        {
            float a = (float)i * (3.14159265f * 2.f / 8.f);
            sf::Vector2f dir(std::cos(a), std::sin(a));
            sf::RectangleShape spike(sf::Vector2f(9.f, 3.f));
            spike.setOrigin(0.f, 1.5f);
            spike.setPosition(pos + dir * radius);
            spike.setRotation(a * 57.295779f);
            spike.setFillColor(sf::Color(color.r, color.g, color.b, 220));
            target.draw(spike);
        }
    }
}

// ─────────────────────────────────────────────────────────────
//  Грозовой щит (шейдер): мягкое электрическое кольцо ВОКРУГ героя.
//  Готов — дышит мягкими волнами; на кд — растущая дуга заряда.
//  Всё жёстко умножается на band → никаких квадратов и покрытия героя.
// ─────────────────────────────────────────────────────────────
inline void DrawStormShield(sf::RenderTarget& target, sf::Vector2f pos,
                            float radius, float charge)
{
    static sf::Clock stormClock;
    static sf::Shader shieldShader;
    static int state = 0;
    if (state == 0)
    {
        static const char* SRC =
            "uniform vec2 center;\n"
            "uniform float radius_px;\n"
            "uniform float charge;\n"
            "uniform float time;\n"
            "void main()\n"
            "{\n"
            "    vec2 d = gl_FragCoord.xy - center;\n"
            "    float r = length(d) / radius_px;\n"
            // мягкое кольцо: плавный вход и выход (никогда не квадрат)
            "    float band = smoothstep(0.80, 0.98, r) * (1.0 - smoothstep(1.02, 1.20, r));\n"
            // плавные бегущие волны по углу+времени (вместо резкого шума)
            "    float ang = atan(d.y, d.x);\n"
            "    float w = 0.5 + 0.25 * sin(ang * 5.0 + time * 2.1)\n"
            "              + 0.15 * sin(ang * 9.0 - time * 1.6)\n"
            "              + 0.10 * sin(ang * 15.0 + time * 2.8);\n"
            // дуга заряда растёт от верха по часовой; мягкий передний фронт
            "    float a0 = fract((ang + 3.14159) / 6.28318);\n"
            "    float inArc = smoothstep(a0, a0 + 0.03, charge + 0.03) ;\n"
            "    float ready = step(0.999, charge);\n"
            "    float breathe = 0.5 + 0.5 * sin(time * 1.4);\n"
            "    float a = band * (0.30 + 0.30 * w) * ready * (0.8 + 0.2 * breathe)\n"
            "            + band * (0.12 + 0.10 * w) * (1.0 - ready)\n"
            "            + band * inArc * 0.45 * (1.0 - ready);\n"
            "    vec3 col = vec3(0.30, 0.55, 1.0);\n"
            "    gl_FragColor = vec4(col * a, 1.0);\n"
            "}\n";
        if (sf::Shader::isAvailable() && shieldShader.loadFromMemory(SRC, sf::Shader::Fragment))
            state = 1;
        else
            state = 2;
    }

    float t = stormClock.getElapsedTime().asSeconds();

    if (state == 1)
    {
        sf::Vector2i pix = target.mapCoordsToPixel(pos);
        sf::Vector2u sz = target.getSize();
        float cx = (float)pix.x + 0.5f;
        float cy = (float)sz.y - (float)pix.y - 0.5f;
        sf::Vector2i edge = target.mapCoordsToPixel(pos + sf::Vector2f(radius, 0.f));
        float dx = (float)(edge.x - pix.x);
        float rpx = (dx < 0.f) ? -dx : dx;
        if (rpx < 8.f) rpx = 8.f;

        shieldShader.setUniform("center", sf::Glsl::Vec2(cx, cy));
        shieldShader.setUniform("radius_px", rpx);
        shieldShader.setUniform("charge", charge);
        shieldShader.setUniform("time", t);

        sf::VertexArray quad(sf::TriangleStrip, 4);
        quad[0].position = sf::Vector2f(pos.x - radius * 1.25f, pos.y - radius * 1.25f);
        quad[1].position = sf::Vector2f(pos.x + radius * 1.25f, pos.y - radius * 1.25f);
        quad[2].position = sf::Vector2f(pos.x - radius * 1.25f, pos.y + radius * 1.25f);
        quad[3].position = sf::Vector2f(pos.x + radius * 1.25f, pos.y + radius * 1.25f);

        sf::RenderStates states;
        states.shader = &shieldShader;
        states.blendMode = sf::BlendMode(sf::BlendMode::One, sf::BlendMode::One);
        target.draw(quad, states);
    }
    else
    {
        // фолбэк: мягкое кольцо + растущие точки-дуги
        float rr = radius * 0.85f;
        sf::CircleShape ring(rr);
        ring.setOrigin(rr, rr);
        ring.setPosition(pos);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineColor(sf::Color(90, 150, 255, (sf::Uint8)(50 + 90.f * charge)));
        ring.setOutlineThickness(2.f);
        target.draw(ring);

        int dots = (int)(20.f * charge);
        for (int i = 0; i < dots; ++i)
        {
            float a = (float)i * (6.2831f / 20.f) - 1.5708f; // от верха по часовой
            sf::CircleShape dot(2.f);
            dot.setOrigin(2.f, 2.f);
            dot.setPosition(pos + sf::Vector2f(std::cos(a), std::sin(a)) * rr);
            dot.setFillColor(sf::Color(180, 220, 255));
            target.draw(dot);
        }
    }
}

//  Разряд молнии: зигзаг от неба в цель + вспышка удара.
// ─────────────────────────────────────────────────────────────
inline void DrawLightningBolt(sf::RenderTarget& target, sf::Vector2f to,
                              float seed)
{
    sf::Vector2f from(to.x + std::sin(seed * 13.7f) * 40.f, to.y - 150.f);

    const int N = 7;
    sf::Vertex line[N];
    for (int i = 0; i < N; ++i)
    {
        float t = (float)i / (float)(N - 1);
        sf::Vector2f p = from + (to - from) * t;
        if (i > 0 && i < N - 1)
            p.x += std::sin(seed * 91.f + (float)i * 5.3f) * 14.f;
        line[i].position = p;
        line[i].color = sf::Color(220, 235, 255);
    }
    target.draw(line, N, sf::LineStrip);
    target.draw(line, N, sf::LineStrip);

    // вспышка в точке удара
    sf::CircleShape flash(14.f);
    flash.setOrigin(14.f, 14.f);
    flash.setPosition(to);
    flash.setFillColor(sf::Color(180, 210, 255, 90));
    flash.setOutlineColor(sf::Color(240, 250, 255, 200));
    flash.setOutlineThickness(2.f);
    target.draw(flash);
}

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
    // атакующий передаётся для ответных эффектов (Грозовой щит); allowProc=false — сам ответ
    virtual void TakeDamage(int amount, DamageType type, Character* attacker = 0, bool allowProc = true) = 0;

	// ─── Награды за убийство ───
	virtual int  GoldReward() const { return 0; } // жертва отдаёт убийце столько золота
	virtual int  XPReward() const { return 0; }   // ...и столько опыта
	virtual void CollectBounty(Character* victim) { (void)victim; } // убийца собирает награду

    virtual float PhysLifesteal() const = 0;
    virtual float MagicLifesteal() const = 0;
    virtual float BurnDps() const = 0;
    virtual float BurnRadius() const = 0;

    virtual bool  HasAura() const = 0;
    virtual float AuraRadius() const = 0;
    virtual const StatBonus& AuraBonus() const = 0;

    virtual int  EntId() const = 0;   // идентификатор сущности (сеть/реплеи)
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
	int gold_;
    int entId_;
    std::vector<Item> inventory_;

    // Последние рассчитанные атрибуты (для панели героя)
    float lastStr_, lastAgi_, lastInt_;

    // Временные бонусы от эликсиров (тикают в Update)
    struct Buff { StatBonus bonus; float left; };
    std::vector<Buff> buffs_;

    // ─── Золотая сфера (центр карты) ───
    bool  sphereActive_;     // герой держит сферу

    // ─── Грозовой щит (предмет) ───
    bool  stormHas_;          // предмет в инвентаре
    float stormCdLeft_;        // сколько осталось перезарядки
    float stormCdMax_;        // длительность перезарядки
    int   stormDmg_;           // урон разряда
    float lightningT_;         // таймер визуального разряда
    sf::Vector2f lightningTo_; // куда ударила молния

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
          hasAura_(false), auraBonus_(), auraRadius_(0.f),
		  gold_(500), entId_(oh::NextEntityId()), inventory_(),
		  lastStr_(0.f), lastAgi_(0.f), lastInt_(0.f),
		  buffs_(),
		  sphereActive_(false),
		  stormHas_(false), stormCdLeft_(0.f), stormCdMax_(8.f),
		  stormDmg_(150), lightningT_(0.f), lightningTo_(0.f, 0.f)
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

	int EntId() const override { return entId_; }
	int Gold() const { return gold_; }

	// Золотая сфера: баф из карты WC3 (вампиризм +15%, скорость -7%)
	void SetSphere(bool on)
	{
	    if (sphereActive_ == on) return;
	    sphereActive_ = on;
	    RecalculateStats();
	}
	bool HasSphere() const { return sphereActive_; }

	// фонтан: восстановление маны (доля от максимума)
	void RestoreMana(int amount) { if (amount > 0) mana_.Add(amount); }
    void AddGold(int v) { if (v > 0) gold_ += v; }
    bool SpendGold(int v) { if (v < 0 || gold_ < v) return false; gold_ -= v; return true; }

    // ─── Данные для панели героя ───
    int   HP() const  { return health_.Current(); }
    int   MaxHP() const { return health_.Max(); }
    int   MP() const  { return mana_.Current(); }
    int   MaxMP() const { return mana_.Max(); }
    int   XP() const { return exp_.Current(); }
    int   XPNext() const { return exp_.ForNext(); }
    int   DamageMin() const { return attack_.DmgMin(); }
    int   DamageMax() const { return attack_.DmgMax(); }
    float AttackSpeedValue() const { return attack_.Speed(); }
    float MoveSpeed() const { return moveSpeed_; }
    float Str() const   { return lastStr_; }
    float Agi() const   { return lastAgi_; }
    float Intel() const { return lastInt_; }
    sf::Color Color() const { return renderer_.BaseColor(); }

    // Награда за убийство: герой собирает золото и опыт жертвы
    int  GoldReward() const override { return 0; } // с героя награда не положена
    void CollectBounty(Character* victim) override;
    void AddExp(int xp);

    // Временный бонус (эликсиры): добавляется к статам на duration секунд
    void AddTimedBuff(const StatBonus& bonus, float duration)
    {
        Buff b; b.bonus = bonus; b.left = duration;
        buffs_.push_back(b);
    }

    // Использовать расходник из инвентаря (по индексу)
    bool UseItem(int idx);

    // Влезет ли предмет в инвентарь (для проверки до оплаты в магазине)
    bool CanAddItem(const Item& item, int maxSlots = 9) const
    {
        if (item.usable && item.maxCharges > 0)
        {
            for (std::size_t i = 0; i < inventory_.size(); ++i)
                if (inventory_[i].id == item.id && inventory_[i].charges < inventory_[i].maxCharges)
                    return true;
        }
        return (int)inventory_.size() < maxSlots;
    }

    const std::vector<Item>& Inventory() const { return inventory_; }

    bool AddItem(const Item& item, int maxSlots = 9)
    {
        // если юзабельный — стакаем заряды в существующий
        if (item.usable && item.maxCharges > 0)
        {
            for (std::size_t i = 0; i < inventory_.size(); ++i)
            {
                if (inventory_[i].id == item.id && inventory_[i].charges < inventory_[i].maxCharges)
                {
                    inventory_[i].charges += item.charges;
                    if (inventory_[i].charges > inventory_[i].maxCharges)
                        inventory_[i].charges = inventory_[i].maxCharges;
                    return true;
                }
            }
        }

        if ((int)inventory_.size() >= maxSlots) return false;
        inventory_.push_back(item);
        return true;
    }

    bool RemoveItemById(int id)
    {
        for (std::size_t i = 0; i < inventory_.size(); ++i)
        {
            if (inventory_[i].id == id)
            {
                inventory_.erase(inventory_.begin() + i);
                return true;
            }
        }
        return false;
    }

    int CountItemById(int id) const
    {
        int c = 0;
        for (std::size_t i = 0; i < inventory_.size(); ++i)
            if (inventory_[i].id == id) ++c;
        return c;
    }

    bool HasAllComponents(const Item& recipe) const
    {
        if (recipe.components.empty()) return false;
        for (std::size_t i = 0; i < recipe.components.size(); ++i)
            if (CountItemById(recipe.components[i]) == 0) return false;
        return true;
    }

    // Попытка собрать сеты из имеющихся предметов
    bool TryCombineRecipes(const std::vector<Item>& catalog)
    {
        for (std::size_t r = 0; r < catalog.size(); ++r)
        {
            const Item& rec = catalog[r];
            if (!rec.IsRecipe()) continue;
            if (!HasAllComponents(rec)) continue;

            for (std::size_t c = 0; c < rec.components.size(); ++c)
                RemoveItemById(rec.components[c]);

            AddItem(rec);
            RecalculateStats();
            return true;
        }
        return false;
    }

	void TakeDamage(int amount, DamageType type, Character* attacker = 0, bool allowProc = true) override
	{
	    if (health_.IsDead()) return;
	
	    if (combinedBonus_.dodgePct > 0.f
	        && (oh::Rng::Instance().NextInt(100)) < (int)combinedBonus_.dodgePct)
	        return;
	
	    float resist = (type == DamageType::Magical)
	        ? combinedBonus_.magicResistPct
	        : combinedBonus_.physResistPct;
	
	    if (type != DamageType::Pure)
	    {
	        float mult = 1.f - resist * 0.01f;
	        if (type == DamageType::Physical)
	            mult *= 1.f / (1.f + 0.06f * armor_); // классика: броня режет физ. урон
	        amount = (int)(amount * mult);
	    }
	
	    if (amount < 0) amount = 0;
	
	    health_.TakeDamage(amount);
	    if (amount > 0 && !health_.IsDead())
	        hitFlash_ = 0.12f;

	    // ─── Грозовой щит: первого ударившего поражает разряд молнии ───
	    if (allowProc && stormHas_ && !health_.IsDead()
	        && attacker != 0 && attacker != this && !attacker->IsDead()
	        && attacker->OwnerId() != ownerId_
	        && stormCdLeft_ <= 0.f)
	    {
	        stormCdLeft_ = stormCdMax_;
	        lightningTo_ = attacker->Position();
	        lightningT_ = 0.35f;
	        attacker->TakeDamage(stormDmg_, DamageType::Magical, this, false);
	        if (attacker->IsDead())          // награда за добивание молнией
	            CollectBounty(attacker);
	    }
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
	    buffs_.clear();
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

    // временные бонусы (эликсиры)
    for (std::size_t i = 0; i < buffs_.size(); ++i)
        total.Add(buffs_[i].bonus);

    // Золотая сфера (баф из карты: вампиризм, замедление носителя)
    if (sphereActive_)
    {
        total.lifestealPhysPct += 15.f;
        total.moveSpeedPct    -= 7.f;
    }

	stormHas_ = false;
	for (std::size_t i = 0; i < inventory_.size(); ++i)
        {
            if (inventory_[i].Empty()) continue;
            total.Add(inventory_[i].bonus);
            if (inventory_[i].id == oh::ITEM_ID_STORM_SHIELD)
                stormHas_ = true;
        }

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

    lastStr_ = str; lastAgi_ = agi; lastInt_ = intel; // для панели героя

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
		if (stormCdLeft_ > 0.f) stormCdLeft_ -= dt;
		if (lightningT_ > 0.f) lightningT_ -= dt;

	    if (effects_.HasStun())
	    {
	        follower_.Clear();
	        physics_.SetVelocity(sf::Vector2f(0.f, 0.f));
	        physics_.Update(dt);
	        return;
	    }

	    // ─── Тикающие бонусы (эликсиры) ───
	    if (!buffs_.empty())
	    {
	        bool expired = false;
	        for (std::size_t i = 0; i < buffs_.size(); )
	        {
	            buffs_[i].left -= dt;
	            if (buffs_[i].left <= 0.f) { buffs_.erase(buffs_.begin() + i); expired = true; }
	            else ++i;
	        }
	        if (expired) RecalculateStats();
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
				        && (oh::Rng::Instance().NextInt(100)) < (int)combinedBonus_.critChancePct)
				        dmg = (int)(dmg * (1.f + combinedBonus_.critDamagePct * 0.01f));
				
				    if (attack_.IsRanged())
				    {
				        float stunDur = 0.f;
				        if (combinedBonus_.stunChancePct > 0.f
				            && (oh::Rng::Instance().NextInt(100)) < (int)combinedBonus_.stunChancePct)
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
				        target_->TakeDamage(dmg, DamageType::Physical, this);

				        if (target_->IsDead())
				            CollectBounty(target_);
				
				        if (combinedBonus_.lifestealPhysPct > 0.f)
				            health_.Heal((int)(dmg * combinedBonus_.lifestealPhysPct * 0.01f));
				
				        if (combinedBonus_.stunChancePct > 0.f
				            && (oh::Rng::Instance().NextInt(100)) < (int)combinedBonus_.stunChancePct)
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
	
	// ─── Свечение героя (шейдер): золотой ореол, чтобы отличать от крипов ───
	sf::Color glowColor = renderer_.BaseColor();
	if (sphereActive_) glowColor = sf::Color(255, 210, 60); // носитель сферы светится золотом
	if (effects_.HasStun())       glowColor = sf::Color(170, 190, 210); // стан — ледяной
	else if (effects_.HasSlow())  glowColor = sf::Color(140, 200, 255); // слоу — синий
	DrawHeroGlow(target, physics_.Position(), 58.f, glowColor);

	// Грозовой щит: электрическое кольцо (готов) или дуга заряда (кд)
	if (stormHas_)
	{
		float charge = (stormCdMax_ > 0.f) ? 1.f - stormCdLeft_ / stormCdMax_ : 1.f;
		if (charge < 0.f) charge = 0.f;
		if (charge > 1.f) charge = 1.f;
		DrawStormShield(target, physics_.Position(), 44.f, charge);
	}

	// Визуальный разряд молнии
	if (lightningT_ > 0.f)
		DrawLightningBolt(target, lightningTo_, lightningT_ * 30.f);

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

    // Награда за убийство этого крипа
    int goldReward_, xpReward_;
    int entId_;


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
          hasAura_(false), auraBonus_(), auraRadius_(0.f),
          goldReward_(30), xpReward_(45), entId_(oh::NextEntityId())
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

	int EntId() const override { return entId_; }
	// Награда за убийство крипа
	int  GoldReward() const override { return goldReward_; }
	int  XPReward()  const override { return xpReward_; }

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

	void TakeDamage(int amount, DamageType type, Character* attacker = 0, bool allowProc = true) override
	{
	    if (health_.IsDead()) return;
	
	    if (combinedBonus_.dodgePct > 0.f
	        && (oh::Rng::Instance().NextInt(100)) < (int)combinedBonus_.dodgePct)
	        return;
	
	    float resist = (type == DamageType::Magical)
	        ? combinedBonus_.magicResistPct
	        : combinedBonus_.physResistPct;
	
	    if (type != DamageType::Pure)
	    {
	        float mult = 1.f - resist * 0.01f;
	        if (type == DamageType::Physical)
	            mult *= 1.f / (1.f + 0.06f * armor_); // классика: броня режет физ. урон
	        amount = (int)(amount * mult);
	    }
	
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

void ConfigureCreep(const sf::String& name,int hp, int dmgMin, int dmgMax, float attackInterval, float attackRange, bool ranged, float moveSpeed, float projSpeed, int goldReward = 30, int xpReward = 45)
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

    goldReward_ = goldReward;
    xpReward_ = xpReward;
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
        && (oh::Rng::Instance().NextInt(100)) < (int)combinedBonus_.stunChancePct)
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
		                target_->TakeDamage(dmg, DamageType::Physical, this);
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

inline void Hero::CollectBounty(Character* victim)
{
    if (victim == 0) return;
    AddGold(victim->GoldReward());
    AddExp(victim->XPReward());
}

inline void Hero::AddExp(int xp)
{
    if (xp <= 0) return;
    exp_.AddExp(xp);
    while (level_ < exp_.Level()) // Experience не выше 30 — см. Components.h
        GainLevel();
}

inline bool Hero::UseItem(int idx)
{
    if (idx < 0 || idx >= (int)inventory_.size()) return false;
    Item& it = inventory_[idx];
    if (!it.usable || it.charges <= 0) return false;

    bool dead = health_.IsDead();
    if (dead && !it.revive) return false; // мёртвым можно только реаниматор

    if (dead)
        Respawn();
    else
    {
        if (it.useHp > 0) health_.Heal(it.useHp);
        if (it.useMp > 0) mana_.Add(it.useMp);
        if (it.buffDuration > 0.f) AddTimedBuff(it.useBuff, it.buffDuration);
    }

    --it.charges;
    if (it.charges <= 0)
        inventory_.erase(inventory_.begin() + idx);
    RecalculateStats();
    return true;
}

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