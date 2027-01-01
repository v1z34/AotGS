#pragma once
#include "TileMap.h"
#include "HeroesList.h"
#include "Player.h"
#include "Projectile.h"
#include "GameUI.h"
#include "ObjectPool.h"
#include <functional>

enum class TargetingMode
{
    None,        // обычный режим
    UnitTarget,  // ждём клик по врагу
    PointTarget  // ждём клик по земле
};

class PlayableMap
{
public:
    PlayableMap();

	typedef std::function<void(sf::Vector2f)> MinimapClickCallback;

    void SetMinimapClickCallback(const MinimapClickCallback& cb);
    void ClearMinimapClickCallback();
    bool ConsumeCameraTarget(sf::Vector2f& outTarget);

	void SetFps(float fps);
	bool ConsumeFullscreenRequest();
	bool ConsumeCenterCameraRequest();
	void RefreshUI(sf::RenderWindow& window);
    void Update(float dt, sf::RenderWindow& window);
    void Render(sf::RenderWindow& window);
	void SpawnCreeps();
	void CleanupDeadUnits();
	void ResolveCollisions(const std::vector<Character*>& all);
	void UpdateCreepAI(const std::vector<Character*>& all);
	Character* FindNearestEnemyFor(Character* self, float maxRange,
    const std::vector<Character*>& all);
	Character* FindNearestEnemy(sf::Vector2f pos, float maxRange,
    const std::vector<Character*>& all);
	bool IsInView(const sf::View& view, sf::Vector2f pos, float margin = 64.f) const;
	sf::Vector2f HeroPosition() const;

private:


    void HandleClick(sf::Mouse::Button button, sf::Vector2f worldPos);
    std::vector<Character*> AllCharacters();
    Character* FindCharacterAt(sf::Vector2f worldPos);

    sf::FloatRect GetMinimapRect(sf::RenderWindow& window) const;
    void RebuildMinimapTexture();
    void RenderMinimap(sf::RenderWindow& window, const sf::View& worldView);
    bool HandleMinimapClick(sf::Vector2i mousePx, sf::Mouse::Button button, sf::RenderWindow& window);

	std::vector<Character*> frameChars_;
	float inputTime_;
	float lastF1Time_;
	bool  pendingCenterCamera_;
	bool pendingFullscreen_;

	float fps_;
	bool  showFps_;
	
    TileMap map_;
    Player  localPlayer_;
    Player  enemyPlayer_;
    Character* selected_;
    ObjectPool<Projectile, 512> projectiles_;
	Player redTeam_;
	Player greenTeam_;
	Player yellowTeam_;
	Player blueTeam_;
	float spawnTimer_;
	float elapsedTime_;

	MinimapClickCallback minimapCallback_;
    bool                 hasCameraTarget_;
    sf::Vector2f         cameraTarget_;

    sf::Texture minimapTex_;
	GameUI ui_;
    bool minimapBuilt_;

	TargetingMode targetingMode_;
	int           pendingAbilityIdx_;
	float         pendingRange_;     // для отрисовки радиуса

	float burnTick_;
	bool heroNearShop_;
	std::vector<Item> itemCatalog_;

	sf::Vector2f shopPos_;      // где стоит лавка торговца
	float        shopRadius_;  // радиус, в пределах которого можно покупать

	// ─── Экран выбора героя на старте ───
	bool heroPickDone_;               // герой куплен — играем
	std::vector<HeroBlueprint> heroCatalog_; // каталог героев из карты WC3
	int  heroPrice_;                  // цена героя

	// ─── Золотая сфера (центр карты) ───
	sf::Vector2f spherePos_;
	float        sphereRadius_;      // радиус подбора
	bool         sphereWasHeld_;     // для тоста при первом подборе

	// ─── Фонтаны лечения ───
	sf::Vector2f fountainPlayer_, fountainEnemy_;
	float        fountainRadius_;
	float        fountainTick_;

	// ─── Лесные крипы (нейтральные лагеря) ───
	struct JungleCamp { sf::Vector2f pos; float respawnIn_; };
	std::vector<JungleCamp> jungleCamps_;
	Player neutralTeam_;              // владелец лесных крипов (id 11)

	void SpawnJungleCamp(JungleCamp& camp);
	void UpdateFountains(float dt);
	void UpdateSphere();
};