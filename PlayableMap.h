#pragma once
#include "TileMap.h"
#include "Player.h"
#include "Projectile.h"
#include "GameUI.h"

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

    void Update(float dt, sf::RenderWindow& window);
    void Render(sf::RenderWindow& window);
	void SpawnCreeps();
	void ResolveCollisions();
	void UpdateCreepAI();
	void CleanupDeadUnits();
	Character* FindNearestEnemyFor(Character* self, float maxRange);
    sf::Vector2f HeroPosition() const;

private:
    void HandleClick(sf::Mouse::Button button, sf::Vector2f worldPos);
    std::vector<Character*> AllCharacters();
    Character* FindCharacterAt(sf::Vector2f worldPos);

    sf::FloatRect GetMinimapRect(sf::RenderWindow& window) const;
    void RebuildMinimapTexture();
    void RenderMinimap(sf::RenderWindow& window, const sf::View& worldView);
    bool HandleMinimapClick(sf::Vector2i mousePx, sf::Mouse::Button button, sf::RenderWindow& window);

	Character* FindNearestEnemy(sf::Vector2f pos, float maxRange);
    TileMap map_;
    Player  localPlayer_;
    Player  enemyPlayer_;
    Character* selected_;
    std::vector<Projectile> projectiles_;
	Player redTeam_;
	Player greenTeam_;
	Player yellowTeam_;
	Player blueTeam_;
	float spawnTimer_;
	float elapsedTime_;

    sf::Texture minimapTex_;
	GameUI ui_;
    bool minimapBuilt_;

	TargetingMode targetingMode_;
	int           pendingAbilityIdx_;
	float         pendingRange_;     // для отрисовки радиуса

};