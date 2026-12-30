#pragma once
#include "Ability.h"

class GameUI
{
public:
    GameUI();

	void RenderTimer(sf::RenderWindow& window, float seconds);
	void RenderFPS(sf::RenderWindow& window, float fps);

    void Init(unsigned int abilityCount);
    void SetAbilities(const std::vector<Ability>& list);
    void SetItems(const std::vector<Item>& list);

    void Update(float dt, sf::RenderWindow& window);

    bool TryClick(sf::Vector2i mousePx, sf::Mouse::Button btn);
    bool TryHotkey(sf::Keyboard::Key key);

    void Render(sf::RenderWindow& window);

    int ConsumeCastRequest();
    int ConsumeItemRequest();

    const sf::String& AbilityName(int idx) const;

private:
    void Layout(sf::RenderWindow& window);

    int AbilityAt(sf::Vector2f p) const;
    int ItemAt(sf::Vector2f p) const;

    void RenderSlot(sf::RenderWindow& window, const sf::FloatRect& r,
                    char letter, sf::Color color, bool hovered,
                    float cooldownFrac, bool toggled, bool passive);
    void RenderAbilityTooltip(sf::RenderWindow& window, int idx);
    void RenderItemTooltip(sf::RenderWindow& window, int idx);

private:
    unsigned int          abilityCount_;
    std::vector<Ability>  abilities_;
    std::vector<Item>     items_;

    std::vector<sf::FloatRect> abilityRects_;
    std::vector<sf::FloatRect> itemRects_;
    sf::FloatRect abilityBarRect_;
    sf::FloatRect inventoryRect_;

    int hoveredAbility_;
    int hoveredItem_;

    sf::Vector2f mousePx_;
    sf::Font     uiFont_;
    bool         hasFont_;

    int pendingCast_;
    int pendingItem_;
};