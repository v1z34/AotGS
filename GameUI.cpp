#define _CRT_SECURE_NO_WARNINGS
#include "GameUI.h"
#include <iostream>
#include <cstdio>

// Помощник: int → sf::String (цифры ASCII, so конвертация безопасна)
static sf::String SfInt(int v)
{
    char buf[24];
    sprintf(buf, "%d", v);
    return sf::String(buf);
}

void GameUI::RenderFPS(sf::RenderWindow& window, float fps)
{
    if (!hasFont_) return;

    char buf[32];
    sprintf(buf, "FPS: %.0f", fps);

    sf::Text t;
    t.setFont(uiFont_);
    t.setCharacterSize(18);
    t.setString(sf::String(buf));
    t.setFillColor(sf::Color::White);
    t.setOutlineColor(sf::Color::Black);
    t.setOutlineThickness(1.f);
    t.setPosition(8.f, 8.f);

    window.draw(t);
}

void GameUI::RenderTimer(sf::RenderWindow& window, float seconds)
{
    if (!hasFont_) return;

    int total = (int)seconds;
    if (total < 0) total = 0;

    int hrs  = total / 3600;
    int mins = (total % 3600) / 60;
    int secs = total % 60;

    char buf[32];
    if (hrs > 0)
        sprintf(buf, "%d:%02d:%02d", hrs, mins, secs);
    else
        sprintf(buf, "%02d:%02d", mins, secs);

    sf::Text t;
    t.setFont(uiFont_);
    t.setCharacterSize(28);
    t.setString(sf::String(buf));
    t.setFillColor(sf::Color::White);
    t.setOutlineColor(sf::Color::Black);
    t.setOutlineThickness(2.f);

    sf::FloatRect gb = t.getLocalBounds();
    t.setOrigin(gb.left + gb.width * 0.5f, gb.top);

    float winW = (float)window.getSize().x;
    t.setPosition(winW * 0.5f, 12.f);

    window.draw(t);
}

GameUI::GameUI()
    : abilityCount_(4),
      hoveredAbility_(-1),
      hoveredItem_(-1),
      mousePx_(0.f, 0.f),
      hasFont_(false),
      pendingCast_(-1),
      pendingItem_(-1)
{
    if (uiFont_.loadFromFile("Resources/Fonts/arialmt.ttf"))
        hasFont_ = true;
    else
        std::cout << "GameUI: не удалось загрузить шрифт arialmt.ttf\n";
}

void GameUI::Init(unsigned int abilityCount)
{
    if (abilityCount < 4) abilityCount = 4;
    if (abilityCount > 7) abilityCount = 7;
    abilityCount_ = abilityCount;
    while (abilities_.size() < abilityCount_)
        abilities_.push_back(Ability());
    if (abilities_.size() > abilityCount_)
        abilities_.resize(abilityCount_);
}

void GameUI::SetAbilities(const std::vector<Ability>& list)
{
    if (abilities_.size() < abilityCount_)
        abilities_.resize(abilityCount_);

    for (std::size_t i = 0; i < abilityCount_; ++i)
    {
        if (i < list.size()) abilities_[i] = list[i];
        else                 abilities_[i] = Ability();
    }
}

void GameUI::SetItems(const std::vector<Item>& list)
{
    items_ = list;
    if (items_.size() > 9) items_.resize(9);
    while (items_.size() < 9) items_.push_back(Item());
}

const sf::String& GameUI::AbilityName(int idx) const
{
    static sf::String empty;
    if (idx < 0 || idx >= (int)abilities_.size()) return empty;
    return abilities_[idx].name;
}

void GameUI::Layout(sf::RenderWindow& window)
{
    const float abSize = 56.f;
    const float abGap  = 4.f;
    const float itSize = 40.f;
    const float itGap  = 4.f;
    const float margin = 12.f;

    sf::Vector2u ws = window.getSize();
    float w = (float)ws.x;
    float h = (float)ws.y;

    float barW = (float)abilityCount_ * abSize
               + (float)(abilityCount_ - 1) * abGap;
    float barX = (w - barW) * 0.5f;
    float barY = h - abSize - margin;

    abilityBarRect_ = sf::FloatRect(barX, barY, barW, abSize);
    abilityRects_.clear();
    for (unsigned int i = 0; i < abilityCount_; ++i)
    {
        float x = barX + (float)i * (abSize + abGap);
        abilityRects_.push_back(sf::FloatRect(x, barY, abSize, abSize));
    }

    float invW = 3.f * itSize + 2.f * itGap;
    float invH = invW;
    float invX = w - invW - margin;
    float invY = h - invH - margin;

    inventoryRect_ = sf::FloatRect(invX, invY, invW, invH);
    itemRects_.clear();
    for (int row = 0; row < 3; ++row)
    {
        for (int col = 0; col < 3; ++col)
        {
            float x = invX + (float)col * (itSize + itGap);
            float y = invY + (float)row * (itSize + itGap);
            itemRects_.push_back(sf::FloatRect(x, y, itSize, itSize));
        }
    }
}

int GameUI::AbilityAt(sf::Vector2f p) const
{
    for (std::size_t i = 0; i < abilityRects_.size(); ++i)
        if (abilityRects_[i].contains(p)) return (int)i;
    return -1;
}

int GameUI::ItemAt(sf::Vector2f p) const
{
    for (std::size_t i = 0; i < itemRects_.size(); ++i)
        if (itemRects_[i].contains(p)) return (int)i;
    return -1;
}

void GameUI::Update(float dt, sf::RenderWindow& window)
{
    (void)dt;
    Layout(window);

    sf::Vector2i mp = sf::Mouse::getPosition(window);
    mousePx_ = sf::Vector2f((float)mp.x, (float)mp.y);
    hoveredAbility_ = AbilityAt(mousePx_);
    hoveredItem_    = ItemAt(mousePx_);
}

bool GameUI::TryClick(sf::Vector2i mousePx, sf::Mouse::Button btn)
{
    if (btn != sf::Mouse::Left) return false;

    sf::Vector2f p((float)mousePx.x, (float)mousePx.y);

    int ai = AbilityAt(p);
    if (ai >= 0)
    {
        Ability& ab = abilities_[ai];
        if (ab.IsClickable() && ab.IsReady())
            pendingCast_ = ai;
        return true;
    }

    int ii = ItemAt(p);
    if (ii >= 0)
    {
        if (!items_[ii].Empty()) pendingItem_ = ii;
        return true;
    }

    return false;
}

bool GameUI::TryHotkey(sf::Keyboard::Key key)
{
    sf::Uint32 ch = 0;
    switch (key)
    {
        case sf::Keyboard::Q: ch = 'Q'; break;
        case sf::Keyboard::W: ch = 'W'; break;
        case sf::Keyboard::E: ch = 'E'; break;
        case sf::Keyboard::R: ch = 'R'; break;
        case sf::Keyboard::T: ch = 'T'; break;
        case sf::Keyboard::Y: ch = 'Y'; break;
        case sf::Keyboard::U: ch = 'U'; break;
        case sf::Keyboard::C: ch = 'C'; break;   // для CritStrike, если подпишешь
        default: return false;
    }

    for (std::size_t i = 0; i < abilities_.size(); ++i)
    {
        const Ability& ab = abilities_[i];
        if (ab.hotkeyLabel.isEmpty()) continue;
        if (ab.hotkeyLabel[0] != ch) continue;

        if (!ab.IsClickable() || !ab.IsReady()) return true;
        pendingCast_ = (int)i;
        return true;
    }
    return false;
}

int GameUI::ConsumeCastRequest()
{
    int v = pendingCast_;
    pendingCast_ = -1;
    return v;
}

int GameUI::ConsumeItemRequest()
{
    int v = pendingItem_;
    pendingItem_ = -1;
    return v;
}

void GameUI::RenderSlot(sf::RenderWindow& window, const sf::FloatRect& r,
                        char letter, sf::Color color, bool hovered,
                        float cooldownFrac, bool toggled, bool passive)
{
    sf::RectangleShape bg(sf::Vector2f(r.width, r.height));
    bg.setPosition(r.left, r.top);
    bg.setFillColor(sf::Color(35, 35, 45));
    window.draw(bg);

    sf::RectangleShape icon(sf::Vector2f(r.width - 8.f, r.height - 8.f));
    icon.setPosition(r.left + 4.f, r.top + 4.f);
    sf::Uint8 alpha = passive ? (sf::Uint8)128 : (sf::Uint8)255;
    icon.setFillColor(sf::Color(color.r, color.g, color.b, alpha));
    window.draw(icon);

    if (hasFont_ && letter != ' ')
    {
        sf::Text t;
        t.setFont(uiFont_);
        t.setCharacterSize((unsigned int)(r.width * 0.5f));
        t.setString(std::string(1, letter));   // ASCII-буква, ок
        t.setFillColor(sf::Color(255, 255, 255, passive ? 160 : 255));
        sf::FloatRect gb = t.getLocalBounds();
        t.setOrigin(gb.left + gb.width / 2.f, gb.top + gb.height / 2.f);
        t.setPosition(r.left + r.width / 2.f, r.top + r.height / 2.f);
        window.draw(t);
    }

    if (cooldownFrac > 0.f)
    {
        sf::RectangleShape cd(sf::Vector2f(r.width, r.height * cooldownFrac));
        cd.setPosition(r.left, r.top);
        cd.setFillColor(sf::Color(0, 0, 0, 160));
        window.draw(cd);
    }

    sf::RectangleShape border(sf::Vector2f(r.width, r.height));
    border.setPosition(r.left, r.top);
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineThickness(2.f);
    if (hovered)
        border.setOutlineColor(sf::Color(255, 220, 60));
    else if (toggled)
        border.setOutlineColor(sf::Color(120, 255, 120));
    else
        border.setOutlineColor(sf::Color(120, 120, 120));
    window.draw(border);
}

void GameUI::RenderAbilityTooltip(sf::RenderWindow& window, int idx)
{
    const Ability& ab = abilities_[idx];
    const sf::FloatRect& r = abilityRects_[idx];

    sf::String txt;
    txt += ab.name;
    txt += L"\n";
    txt += ab.description;
    txt += L"\n\n";
    txt += L"Тип: ";  txt += Ability::TypeName(ab.type);    txt += L"\n";
    txt += L"Цель: "; txt += Ability::TargetName(ab.target); txt += L"\n";
    if (ab.manaCost > 0)
    {
        txt += L"Мана: "; txt += SfInt(ab.manaCost); txt += L"\n";
    }
    if (ab.cooldown > 0.f)
    {
        txt += L"КД: "; txt += SfInt((int)ab.cooldown); txt += L" с\n";
    }
    if (ab.range > 0.f)
    {
        txt += L"Дальность: "; txt += SfInt((int)ab.range); txt += L"\n";
    }
    if (ab.radius > 0.f)
    {
        txt += L"Радиус: "; txt += SfInt((int)ab.radius); txt += L"\n";
    }
    if (ab.passiveChance > 0.f)
    {
        txt += L"Шанс: "; txt += SfInt((int)(ab.passiveChance * 100.f)); txt += L"%\n";
    }
    if (ab.type == AbilityType::Toggle)
    {
        txt += L"Состояние: ";
        txt += (ab.toggled ? L"вкл" : L"выкл");
        txt += L"\n";
    }
    if (!ab.hotkeyLabel.isEmpty())
    {
        txt += L"Клавиша: ";
        txt += ab.hotkeyLabel;
        txt += L"\n";
    }

    if (!hasFont_) return;

    sf::Text t;
    t.setFont(uiFont_);
    t.setCharacterSize(14);
    t.setString(txt);
    t.setFillColor(sf::Color::White);

    sf::FloatRect gb = t.getGlobalBounds();
    float padX = 10.f, padY = 8.f;
    float boxW = gb.width + 2.f * padX;
    float boxH = gb.height + 2.f * padY;

    float boxX = r.left;
    float boxY = r.top - boxH - 4.f;
    if (boxY < 4.f) boxY = r.top + r.height + 4.f;

    float winW = (float)window.getSize().x;
    if (boxX + boxW > winW - 4.f) boxX = winW - boxW - 4.f;
    if (boxX < 4.f) boxX = 4.f;

    sf::RectangleShape bg(sf::Vector2f(boxW, boxH));
    bg.setPosition(boxX, boxY);
    bg.setFillColor(sf::Color(20, 20, 30, 235));
    bg.setOutlineColor(sf::Color(200, 180, 80));
    bg.setOutlineThickness(1.f);
    window.draw(bg);

    t.setPosition(boxX + padX, boxY + padY);
    window.draw(t);
}

void GameUI::RenderItemTooltip(sf::RenderWindow& window, int idx)
{
    const Item& it = items_[idx];
    const sf::FloatRect& r = itemRects_[idx];

    sf::String txt;
    txt += it.name;
    txt += L"\n";
    txt += it.description;
    if (it.stack > 1)
    {
        txt += L"\n";
        txt += L"Количество: "; txt += SfInt(it.stack);
    }

    if (!hasFont_) return;

    sf::Text t;
    t.setFont(uiFont_);
    t.setCharacterSize(14);
    t.setString(txt);
    t.setFillColor(sf::Color::White);

    sf::FloatRect gb = t.getGlobalBounds();
    float padX = 10.f, padY = 8.f;
    float boxW = gb.width + 2.f * padX;
    float boxH = gb.height + 2.f * padY;

    float boxX = r.left - boxW + r.width;
    float boxY = r.top - boxH - 4.f;
    if (boxY < 4.f) boxY = r.top + r.height + 4.f;
    if (boxX < 4.f) boxX = 4.f;

    sf::RectangleShape bg(sf::Vector2f(boxW, boxH));
    bg.setPosition(boxX, boxY);
    bg.setFillColor(sf::Color(20, 30, 20, 235));
    bg.setOutlineColor(sf::Color(180, 160, 100));
    bg.setOutlineThickness(1.f);
    window.draw(bg);

    t.setPosition(boxX + padX, boxY + padY);
    window.draw(t);
}

void GameUI::Render(sf::RenderWindow& window)
{
    for (std::size_t i = 0; i < abilityRects_.size(); ++i)
    {
        const Ability& ab = abilities_[i];
        bool empty = ab.name.isEmpty();

        float cdFrac = 0.f;
        if (ab.cooldown > 0.f && ab.cooldownLeft > 0.f)
            cdFrac = ab.cooldownLeft / ab.cooldown;

        sf::Color col = empty ? sf::Color(50, 50, 60) : ab.iconColor;
        RenderSlot(window, abilityRects_[i],
                   empty ? ' ' : ab.iconLetter, col,
                   (int)i == hoveredAbility_ && !empty,
                   cdFrac, ab.toggled, ab.IsPassive() || empty);

        if (hasFont_ && !empty && !ab.hotkeyLabel.isEmpty())
        {
            sf::Text hk;
            hk.setFont(uiFont_);
            hk.setCharacterSize(10);
            hk.setString(ab.hotkeyLabel);
            hk.setFillColor(sf::Color(220, 220, 220));
            hk.setPosition(abilityRects_[i].left + 4.f, abilityRects_[i].top + 2.f);
            window.draw(hk);
        }

        if (hasFont_ && cdFrac > 0.f)
        {
            int secs = (int)std::ceil(ab.cooldownLeft);
            sf::Text ct;
            ct.setFont(uiFont_);
            ct.setCharacterSize(18);
            ct.setString(SfInt(secs));
            ct.setFillColor(sf::Color::White);
            sf::FloatRect gb = ct.getLocalBounds();
            ct.setOrigin(gb.left + gb.width / 2.f, gb.top + gb.height / 2.f);
            ct.setPosition(abilityRects_[i].left + abilityRects_[i].width / 2.f,
                           abilityRects_[i].top + abilityRects_[i].height / 2.f);
            window.draw(ct);
        }
    }

    for (std::size_t i = 0; i < itemRects_.size(); ++i)
    {
        const Item& it = items_[i];
        if (it.Empty())
        {
            RenderSlot(window, itemRects_[i], ' ', sf::Color(45, 45, 55),
                       false, 0.f, false, true);
        }
        else
        {
            RenderSlot(window, itemRects_[i], it.iconLetter, it.iconColor,
                       (int)i == hoveredItem_, 0.f, false, false);
        }
    }

    if (hoveredAbility_ >= 0 && !abilities_[hoveredAbility_].name.isEmpty())
        RenderAbilityTooltip(window, hoveredAbility_);
    else if (hoveredItem_ >= 0 && !items_[hoveredItem_].Empty())
        RenderItemTooltip(window, hoveredItem_);
}