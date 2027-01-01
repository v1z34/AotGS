#pragma once
#include "Ability.h"

// ─── Данные для панели героя (заполняет PlayableMap в Render) ───
struct HeroPanelInfo
{
    sf::String name;
    sf::Color  color;      // цвет героя (портрет)
    int  level;
    int  hp, maxHp;
    int  mp, maxMp;
    int  xp, xpNext;
    int  gold;
    float str, agi, intel;
    int  dmgMin, dmgMax;
    float armor, moveSpeed, attackSpeed;

    HeroPanelInfo()
        : level(1), hp(0), maxHp(1), mp(0), maxMp(1),
          xp(0), xpNext(1), gold(0),
          str(0.f), agi(0.f), intel(0.f),
          dmgMin(0), dmgMax(0),
          armor(0.f), moveSpeed(0.f), attackSpeed(0.f) {}
};

// ─── Карточка героя для экрана покупки на старте ───
struct HeroCardInfo
{
    sf::String name;
    sf::String desc;          // описание из карты (Плюсы/Минусы/статы)
    sf::String primary;       // «Сила/Ловкость/Разум»
    int  str, agi, intel;
    float attackRange;
    bool ranged;
    int  price;
    sf::Color color;

    HeroCardInfo() : str(0), agi(0), intel(0), attackRange(0.f),
                     ranged(false), price(0), color(128, 128, 128) {}
};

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

    void RenderHeroPanel(sf::RenderWindow& window, const HeroPanelInfo& info);

    // ─── Экран выбора героя на старте ───
    void SetHeroCards(const std::vector<HeroCardInfo>& cards);
    int  HeroPickAt(sf::Vector2i mousePx);           // индекс карточки под мышью (-1)
    int  HoveredHeroCard() const { return hoveredHeroCard_; }
    void RenderHeroPick(sf::RenderWindow& window);

    int ConsumeCastRequest();
    int ConsumeItemRequest();

    const sf::String& AbilityName(int idx) const;

	void SetShopCatalog(const std::vector<Item>& catalog);
    void OpenShop();
    void CloseShop();
    bool IsShopOpen() const { return shopOpen_; }
    int  ConsumeBuyRequest();
    const Item* FindCatalogItem(int id) const;

	void ShowToast(const sf::String& text, float seconds = 2.5f); // всплывающая подсказка сверху

private:
    void Layout(sf::RenderWindow& window);

    int AbilityAt(sf::Vector2f p) const;
    int ItemAt(sf::Vector2f p) const;

    void RenderSlot(sf::RenderWindow& window, const sf::FloatRect& r,
                    char letter, sf::Color color, bool hovered,
                    float cooldownFrac, bool toggled, bool passive);
    void RenderAbilityTooltip(sf::RenderWindow& window, int idx);
    void RenderItemTooltip(sf::RenderWindow& window, int idx);

	void LayoutShop(sf::RenderWindow& window);
    void RenderShop(sf::RenderWindow& window);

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

	bool               shopOpen_;
    int                shopCategory_;       // 0..3
    std::vector<Item>  shopCatalog_;
    std::vector<sf::FloatRect> shopRects_;
    std::vector<sf::FloatRect> shopTabRects_;
    std::vector<int>   shopSlotItemIds_;    // id предмета в слоте
    int                hoveredShopItem_;
    int                pendingBuyId_;

    std::vector<HeroCardInfo> heroCards_;
    std::vector<sf::FloatRect> heroCardRects_;
    int                hoveredHeroCard_;

    sf::String         toastText_;    // текст всплывающей подсказки
    float              toastLeft_;   // сколько ещё показывать (сек)
};