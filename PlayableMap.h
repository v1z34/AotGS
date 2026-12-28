#pragma once
#pragma execution_character_set("utf-8")
#include "TileMap.h"
#include "Player.h"
#include "Projectile.h"
#include "GameUI.h"

class PlayableMap
{
public:
    PlayableMap();

    void Update(float dt, sf::RenderWindow& window);
    void Render(sf::RenderWindow& window);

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

    sf::Texture minimapTex_;
	GameUI ui_;
    bool minimapBuilt_;
};