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

// Помощник: добавить строку «+X ...» к тултипу по широкому формату
static void AppendLine(sf::String& s, const wchar_t* fmt, float v)
{
    wchar_t buf[128];
    swprintf(buf, 128, fmt, v);
    if (!s.isEmpty()) s += L"\n";
    s += sf::String(buf);
}

// Краткая сводка бонусов StatBonus для тултипов предметов
static sf::String BonusSummary(const StatBonus& b)
{
    sf::String s;
    if (b.strFlat != 0.f)          AppendLine(s, L"+%.0f к силе", b.strFlat);
    if (b.agiFlat != 0.f)          AppendLine(s, L"+%.0f к ловкости", b.agiFlat);
    if (b.intFlat != 0.f)          AppendLine(s, L"+%.0f к разуму", b.intFlat);
    if (b.damageFlat != 0.f)       AppendLine(s, L"+%.0f к урону", b.damageFlat);
    if (b.damagePct != 0.f)       AppendLine(s, L"+%.0f%% к урону", b.damagePct);
    if (b.attackSpeedPct != 0.f)   AppendLine(s, L"+%.0f%% к скорости атаки", b.attackSpeedPct);
    if (b.hpFlat != 0.f)           AppendLine(s, L"+%.0f к здоровью", b.hpFlat);
    if (b.hpPct != 0.f)           AppendLine(s, L"+%.0f%% к здоровью", b.hpPct);
    if (b.hpRegenFlat != 0.f)     AppendLine(s, L"+%.0f реген. HP/с", b.hpRegenFlat);
    if (b.manaFlat != 0.f)         AppendLine(s, L"+%.0f к мане", b.manaFlat);
    if (b.manaPct != 0.f)         AppendLine(s, L"+%.0f%% к мане", b.manaPct);
    if (b.manaRegenFlat != 0.f)   AppendLine(s, L"+%.0f реген. маны/с", b.manaRegenFlat);
    if (b.moveSpeedFlat != 0.f)   AppendLine(s, L"+%.0f к скорости", b.moveSpeedFlat);
    if (b.moveSpeedPct != 0.f)    AppendLine(s, L"+%.0f%% к скорости", b.moveSpeedPct);
    if (b.armorFlat != 0.f)       AppendLine(s, L"+%.0f к броне", b.armorFlat);
    if (b.armorPct != 0.f)       AppendLine(s, L"+%.0f%% к броне", b.armorPct);
    if (b.physResistPct != 0.f)   AppendLine(s, L"+%.0f%% физ. сопр.", b.physResistPct);
    if (b.magicResistPct != 0.f)  AppendLine(s, L"+%.0f%% маг. сопр.", b.magicResistPct);
    if (b.lifestealPhysPct != 0.f) AppendLine(s, L"+%.0f%% вампиризма", b.lifestealPhysPct);
    if (b.dodgePct != 0.f)        AppendLine(s, L"+%.0f%% уклонения", b.dodgePct);
    if (b.critChancePct != 0.f)   AppendLine(s, L"+%.0f%% шанса крит. удара", b.critChancePct);
    if (b.critDamagePct != 0.f)   AppendLine(s, L"+%.0f%% урона крита", b.critDamagePct);
    if (b.stunChancePct != 0.f)   AppendLine(s, L"+%.0f%% шанса оглушения", b.stunChancePct);
    if (b.burnDps != 0.f)         AppendLine(s, L"%.0f урона горением/с", b.burnDps);
    if (b.slowOnHitPct != 0.f)    AppendLine(s, L"+%.0f%% замедления от атак", b.slowOnHitPct);
    return s;
}

void GameUI::ShowToast(const sf::String& text, float seconds)
{
    toastText_ = text;
    if (toastLeft_ < seconds) toastLeft_ = seconds;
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

    // FPS в правом верхнем углу — левый верх теперь занят панелью героя
    sf::FloatRect gb = t.getLocalBounds();
    float winW = (float)window.getSize().x;
    t.setPosition(winW - gb.width - 8.f, 8.f);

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
      pendingItem_(-1),
	  shopOpen_(false),
      shopCategory_(0),
      hoveredShopItem_(-1),
      pendingBuyId_(-1),
      toastLeft_(0.f)
{
    if (uiFont_.loadFromFile("Resources/Fonts/arialmt.ttf"))
        hasFont_ = true;
    else
        std::cout << "GameUI: не удалось загрузить шрифт arialmt.ttf\n";
}

void GameUI::SetShopCatalog(const std::vector<Item>& catalog)
{
    shopCatalog_ = catalog;
}

void GameUI::OpenShop()  { shopOpen_ = true; }
void GameUI::CloseShop() { shopOpen_ = false; hoveredShopItem_ = -1; }

int GameUI::ConsumeBuyRequest()
{
    int v = pendingBuyId_;
    pendingBuyId_ = -1;
    return v;
}

const Item* GameUI::FindCatalogItem(int id) const
{
    for (std::size_t i = 0; i < shopCatalog_.size(); ++i)
        if (shopCatalog_[i].id == id) return &shopCatalog_[i];
    return 0;
}

void GameUI::LayoutShop(sf::RenderWindow& window)
{
    shopRects_.clear();
    shopTabRects_.clear();
    shopSlotItemIds_.clear();
    if (!shopOpen_) return;

    const float px = 10.f;              // лавка у левого края
    const float py = 56.f;             // ниже таймера матча

    // Вкладки категорий
    const float tabW = 180.f, tabH = 28.f, tabGap = 6.f;
    for (int i = 0; i < 4; ++i)
    {
        shopTabRects_.push_back(sf::FloatRect(
            px + (float)i * (tabW + tabGap), py, tabW, tabH));
    }

    // Сетка слотов 48x48 (4 ряда по 14 — влезает весь каталог)
    const float slot = 48.f, gap = 6.f;
    const int   cols = 14, rows = 4;
    const float gridX = px;
    const float gridY = py + tabH + 10.f;

    int placed = 0;
    for (std::size_t i = 0; i < shopCatalog_.size(); ++i)
    {
        const Item& it = shopCatalog_[i];
        if (!it.shopItem && !it.IsRecipe()) continue;

        int cat = (int)it.category;
        if (it.IsRecipe()) cat = 3; // рецепты в "Прочее"
        if (cat != shopCategory_) continue;

        if (placed >= cols * rows) break;

        int col = placed % cols;
        int row = placed / cols;

        sf::FloatRect r(gridX + col * (slot + gap),
                        gridY + row * (slot + gap),
                        slot, slot);
        shopRects_.push_back(r);
        shopSlotItemIds_.push_back(it.id);
        ++placed;
    }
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
    if (toastLeft_ > 0.f)
    {
        toastLeft_ -= dt;
        if (toastLeft_ < 0.f) toastLeft_ = 0.f;
    }
    Layout(window);

    sf::Vector2i mp = sf::Mouse::getPosition(window);
    mousePx_ = sf::Vector2f((float)mp.x, (float)mp.y);
    hoveredAbility_ = AbilityAt(mousePx_);
    hoveredItem_    = ItemAt(mousePx_);

	LayoutShop(window);
    hoveredShopItem_ = -1;
    if (shopOpen_)
    {
        sf::Vector2f mp((float)mp.x, (float)mp.y);
        for (std::size_t i = 0; i < shopRects_.size(); ++i)
            if (shopRects_[i].contains(mp)) { hoveredShopItem_ = (int)i; break; }
    }
}

bool GameUI::TryClick(sf::Vector2i mousePx, sf::Mouse::Button btn)
{

	if (shopOpen_)
    {
        sf::Vector2f p((float)mousePx.x, (float)mousePx.y);

        // Вкладки
        for (int i = 0; i < (int)shopTabRects_.size(); ++i)
            if (shopTabRects_[i].contains(p)) { shopCategory_ = i; return true; }

        // Слоты
        for (std::size_t i = 0; i < shopRects_.size(); ++i)
        {
            if (shopRects_[i].contains(p))
            {
                const Item* it = FindCatalogItem(shopSlotItemIds_[i]);
                if (it != 0 && it->shopItem)
                    pendingBuyId_ = it->id;
                else if (it != 0 && it->IsRecipe())
                    ShowToast(L"Собирается из частей — купи части, сборка пройдёт сама");
                return true;
            }
        }

        // Клик мимо панели — закрыть
        CloseShop();
        return true;
    }

    if (btn != sf::Mouse::Left) return false;

    sf::Vector2f p((float)mousePx.x, (float)mousePx.y);

    int ai = AbilityAt(p);
    if (ai >= 0 && ai < (int)abilities_.size())
    {
        Ability& ab = abilities_[ai];
        if (ab.IsClickable() && ab.IsReady())
            pendingCast_ = ai;
        return true;
    }

    int ii = ItemAt(p);
    if (ii >= 0)
    {
        if (ii < (int)items_.size() && !items_[ii].Empty()) pendingItem_ = ii;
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
        // Круговая перезарядка (как дуга щита): сектор остатка, тает по кругу
        sf::Vector2f c(r.left + r.width * 0.5f, r.top + r.height * 0.5f);
        float rad = r.width * 0.5f - 2.f;
        if (rad < 4.f) rad = 4.f;
        const sf::Uint8 A = 165;
        if (cooldownFrac >= 0.999f)
        {
            sf::CircleShape full(rad);
            full.setOrigin(rad, rad);
            full.setPosition(c);
            full.setFillColor(sf::Color(0, 0, 0, A));
            window.draw(full);
        }
        else
        {
            const int SEG = 24;
            sf::VertexArray pie(sf::TriangleFan, SEG + 2);
            pie[0].position = c;
            pie[0].color = sf::Color(0, 0, 0, A);
            for (int i = 0; i <= SEG; ++i)
            {
                float a = -1.5708f + cooldownFrac * 6.28318f * ((float)i / (float)SEG);
                pie[i + 1].position = sf::Vector2f(
                    c.x + std::cos(a) * rad, c.y + std::sin(a) * rad);
                pie[i + 1].color = sf::Color(0, 0, 0, A);
            }
            window.draw(pie);
        }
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

    sf::String bs = BonusSummary(it.bonus);
    if (!bs.isEmpty()) { txt += L"\n\n"; txt += bs; }

    if (it.usable && it.maxCharges > 0)
    {
        wchar_t buf[64];
        swprintf(buf, 64, L"\nЗаряды: %d/%d", it.charges, it.maxCharges);
        txt += sf::String(buf);
    }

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
    for (std::size_t i = 0; i < abilityRects_.size() && i < abilities_.size(); ++i)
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

    for (std::size_t i = 0; i < itemRects_.size() && i < items_.size(); ++i)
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

    if (hoveredAbility_ >= 0 && hoveredAbility_ < (int)abilities_.size()
        && !abilities_[hoveredAbility_].name.isEmpty())
        RenderAbilityTooltip(window, hoveredAbility_);
    else if (hoveredItem_ >= 0 && hoveredItem_ < (int)items_.size()
        && !items_[hoveredItem_].Empty())
        RenderItemTooltip(window, hoveredItem_);

	    if (shopOpen_) RenderShop(window);

    // ─── Всплывающая подсказка (тост) ───
    if (toastLeft_ > 0.f && hasFont_)
    {
        sf::Text t;
        t.setFont(uiFont_);
        t.setCharacterSize(18);
        t.setString(toastText_);
        t.setFillColor(sf::Color::White);
        t.setOutlineColor(sf::Color::Black);
        t.setOutlineThickness(1.f);
        sf::FloatRect gb = t.getLocalBounds();
        t.setOrigin(gb.left + gb.width * 0.5f, gb.top + gb.height * 0.5f);

        float boxW = gb.width + 24.f, boxH = gb.height + 12.f;
        float cx = (float)window.getSize().x * 0.5f;
        float cy = 64.f;

        sf::RectangleShape bg(sf::Vector2f(boxW, boxH));
        bg.setPosition(cx - boxW * 0.5f, cy - boxH * 0.5f);
        bg.setFillColor(sf::Color(20, 20, 30, 220));
        bg.setOutlineColor(sf::Color(200, 180, 80));
        bg.setOutlineThickness(1.f);
        window.draw(bg);

        t.setPosition(cx, cy);
        window.draw(t);
    }
}

void GameUI::RenderShop(sf::RenderWindow& window)
{
    const float panelW = 820.f;
    const float px = 10.f;              // лавка у левого края
    const float py = 56.f;             // ниже таймера матча
    const float panelH = 28.f + 10.f + 4.f * (48.f + 6.f) + 12.f;

    sf::RectangleShape bg(sf::Vector2f(panelW, panelH));
    bg.setPosition(px, py);
    bg.setFillColor(sf::Color(20, 20, 30, 230));
    bg.setOutlineColor(sf::Color(200, 180, 80));
    bg.setOutlineThickness(2.f);
    window.draw(bg);

    // Вкладки
    const wchar_t* tabs[4] = { L"Сила", L"Разум", L"Ловкость", L"Прочее" };
    for (int i = 0; i < (int)shopTabRects_.size(); ++i)
    {
        const sf::FloatRect& r = shopTabRects_[i];
        sf::RectangleShape tab(sf::Vector2f(r.width, r.height));
        tab.setPosition(r.left, r.top);
        tab.setFillColor(i == shopCategory_ ? sf::Color(90, 80, 40)
                                            : sf::Color(40, 40, 50));
        window.draw(tab);

        if (hasFont_)
        {
            sf::Text t;
            t.setFont(uiFont_);
            t.setCharacterSize(16);
            t.setString(sf::String(tabs[i]));
            t.setFillColor(sf::Color::White);
            t.setPosition(r.left + 10.f, r.top + 4.f);
            window.draw(t);
        }
    }

    // Слоты
    for (std::size_t i = 0; i < shopRects_.size(); ++i)
    {
        const sf::FloatRect& r = shopRects_[i];
        const Item* it = FindCatalogItem(shopSlotItemIds_[i]);
        if (it == 0) continue;

        RenderSlot(window, r, it->iconLetter, it->iconColor,
                   (int)i == hoveredShopItem_, 0.f, false, false);

        // Цена мелко снизу
        if (hasFont_ && it->price > 0)
        {
            sf::Text t;
            t.setFont(uiFont_);
            t.setCharacterSize(10);
            t.setString(SfInt(it->price));
            t.setFillColor(sf::Color(255, 230, 120));
            t.setPosition(r.left + 3.f, r.top + r.height - 13.f);
            window.draw(t);
        }
    }

    // Тултип предмета в лавке
    if (hoveredShopItem_ >= 0 && hoveredShopItem_ < (int)shopSlotItemIds_.size() && hasFont_)
    {
        const Item* it = FindCatalogItem(shopSlotItemIds_[hoveredShopItem_]);
        if (it != 0)
        {
            sf::String txt;
            txt += it->name;
            txt += L"\n";
            txt += it->description;

            sf::String bs = BonusSummary(it->bonus);
            if (!bs.isEmpty()) { txt += L"\n\n"; txt += bs; }

            if (it->usable && it->maxCharges > 0)
            {
                wchar_t buf[64];
                swprintf(buf, 64, L"\nЗаряды: %d", it->maxCharges);
                txt += sf::String(buf);
            }

            if (it->IsRecipe())
            {
                txt += L"\n\nСостав: ";
                for (std::size_t c = 0; c < it->components.size(); ++c)
                {
                    const Item* comp = FindCatalogItem(it->components[c]);
                    if (comp != 0)
                    {
                        if (c > 0) txt += L", ";
                        txt += comp->name;
                    }
                }
            }

            if (it->price > 0)
            {
                wchar_t buf[64];
                swprintf(buf, 64, L"\nЦена: %d золота", it->price);
                txt += sf::String(buf);
            }
            else if (it->IsRecipe())
                txt += L"\nЦена: собирается из частей";

            sf::Text t;
            t.setFont(uiFont_);
            t.setCharacterSize(14);
            t.setString(txt);
            t.setFillColor(sf::Color::White);

            sf::FloatRect gb = t.getGlobalBounds();
            float padX = 10.f, padY = 8.f;
            float boxW = gb.width + 2.f * padX;
            float boxH = gb.height + 2.f * padY;

            const sf::FloatRect& r = shopRects_[hoveredShopItem_];
            float boxX = r.left;
            float boxY = r.top - boxH - 6.f;
            if (boxY < 4.f) boxY = r.top + r.height + 6.f;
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
    }
}

// ─── Панель героя: статы, опыт, золото ───
static void DrawHeroBar(sf::RenderWindow& window, const sf::Font& font,
                        float x, float y, float w, float h,
                        float frac, const sf::Color& fill, const sf::String& label)
{
    sf::RectangleShape bg(sf::Vector2f(w, h));
    bg.setPosition(x, y);
    bg.setFillColor(sf::Color(25, 25, 30, 230));
    bg.setOutlineColor(sf::Color::Black);
    bg.setOutlineThickness(1.f);
    window.draw(bg);

    if (frac < 0.f) frac = 0.f;
    if (frac > 1.f) frac = 1.f;
    if (frac > 0.f)
    {
        sf::RectangleShape bar(sf::Vector2f(w * frac, h));
        bar.setPosition(x, y);
        bar.setFillColor(fill);
        window.draw(bar);
    }

    sf::Text t;
    t.setFont(font);
    t.setCharacterSize((unsigned int)(h - 4.f));
    t.setString(label);
    t.setFillColor(sf::Color::White);
    t.setOutlineColor(sf::Color::Black);
    t.setOutlineThickness(1.f);
    sf::FloatRect gb = t.getLocalBounds();
    t.setOrigin(gb.left + gb.width * 0.5f, gb.top + gb.height * 0.5f);
    t.setPosition(x + w * 0.5f, y + h * 0.5f);
    window.draw(t);
}

static sf::String JoinInt(const wchar_t* prefix, int v)
{
    sf::String s = prefix;
    s += SfInt(v);
    return s;
}

static sf::String TwoInts(const wchar_t* prefix, int a, int b, const wchar_t* sep = L" / ")
{
    sf::String s = prefix;
    s += SfInt(a);
    s += sep;
    s += SfInt(b);
    return s;
}

void GameUI::RenderHeroPanel(sf::RenderWindow& window, const HeroPanelInfo& p)
{
    if (!hasFont_) return;

    const float x = 10.f, y = 10.f;
    const float w = 320.f, h = 168.f;

    // фон
    sf::RectangleShape bg(sf::Vector2f(w, h));
    bg.setPosition(x, y);
    bg.setFillColor(sf::Color(15, 15, 25, 215));
    bg.setOutlineColor(sf::Color(200, 180, 80, 140));
    bg.setOutlineThickness(1.f);
    window.draw(bg);

    // портрет — цвет героя с рамкой
    sf::CircleShape portrait(26.f);
    portrait.setOrigin(26.f, 26.f);
    portrait.setPosition(x + 38.f, y + 40.f);
    portrait.setFillColor(p.color);
    portrait.setOutlineColor(sf::Color::Black);
    portrait.setOutlineThickness(2.f);
    window.draw(portrait);

    // уровень на портрете
    sf::Text lv;
    lv.setFont(uiFont_);
    lv.setCharacterSize(12);
    lv.setString(JoinInt(L"", p.level));
    lv.setFillColor(sf::Color::White);
    lv.setOutlineColor(sf::Color::Black);
    lv.setOutlineThickness(1.f);
    sf::FloatRect lvgb = lv.getLocalBounds();
    lv.setOrigin(lvgb.left + lvgb.width * 0.5f, lvgb.top + lvgb.height * 0.5f);
    lv.setPosition(x + 38.f, y + 66.f);
    window.draw(lv);

    // имя
    sf::Text nm;
    nm.setFont(uiFont_);
    nm.setCharacterSize(16);
    sf::String nmStr = p.name;
    nmStr += L"  [Ур. ";
    nmStr += SfInt(p.level);
    nmStr += L"]";
    nm.setString(nmStr);
    nm.setFillColor(sf::Color::White);
    nm.setOutlineColor(sf::Color::Black);
    nm.setOutlineThickness(1.f);
    nm.setPosition(x + 74.f, y + 6.f);
    window.draw(nm);

    // HP / MP / XP
    float barX = x + 74.f, barW = w - 86.f;
    float hpFrac = (p.maxHp > 0) ? (float)p.hp / (float)p.maxHp : 0.f;
    float mpFrac = (p.maxMp > 0) ? (float)p.mp / (float)p.maxMp : 0.f;
    float xpFrac = (p.xpNext > 0) ? (float)p.xp / (float)p.xpNext : 0.f;

    DrawHeroBar(window, uiFont_, barX, y + 30.f, barW, 14.f, hpFrac,
                sf::Color(200, 55, 55), TwoInts(L"", p.hp, p.maxHp));
    DrawHeroBar(window, uiFont_, barX, y + 48.f, barW, 14.f, mpFrac,
                sf::Color(60, 120, 230), TwoInts(L"", p.mp, p.maxMp));
    DrawHeroBar(window, uiFont_, barX, y + 66.f, barW, 10.f, xpFrac,
                sf::Color(255, 215, 60), TwoInts(L"Опыт ", p.xp, p.xpNext));

    // золото
    sf::Text gd;
    gd.setFont(uiFont_);
    gd.setCharacterSize(14);
    gd.setString(JoinInt(L"Золото: ", p.gold));
    gd.setFillColor(sf::Color(255, 215, 80));
    gd.setOutlineColor(sf::Color::Black);
    gd.setOutlineThickness(1.f);
    gd.setPosition(x + 12.f, y + 88.f);
    window.draw(gd);

    // атрибуты
    wchar_t buf[160];
    swprintf(buf, 160, L"Сила %.0f    Ловкость %.0f    Разум %.0f",
             p.str, p.agi, p.intel);
    sf::Text attrs;
    attrs.setFont(uiFont_);
    attrs.setCharacterSize(13);
    attrs.setString(sf::String(buf));
    attrs.setFillColor(sf::Color(220, 220, 230));
    attrs.setOutlineColor(sf::Color::Black);
    attrs.setOutlineThickness(1.f);
    attrs.setPosition(x + 12.f, y + 114.f);
    window.draw(attrs);

    // боевые статы
    swprintf(buf, 160, L"Урон %d\u2013%d    Броня %.1f    Скор. %.0f    Ск.атк. %.2f/с",
             p.dmgMin, p.dmgMax, p.armor, p.moveSpeed, p.attackSpeed);
    sf::Text combat;
    combat.setFont(uiFont_);
    combat.setCharacterSize(13);
    combat.setString(sf::String(buf));
    combat.setFillColor(sf::Color(220, 220, 230));
    combat.setOutlineColor(sf::Color::Black);
    combat.setOutlineThickness(1.f);
    combat.setPosition(x + 12.f, y + 136.f);
    window.draw(combat);
}
// ─────────────────────────────────────────────────────────────
//  Экран выбора героя на старте (карточки из данных карты WC3)
// ─────────────────────────────────────────────────────────────
void GameUI::SetHeroCards(const std::vector<HeroCardInfo>& cards)
{
    heroCards_ = cards;
}

int GameUI::HeroPickAt(sf::Vector2i mousePx)
{
    sf::Vector2f p((float)mousePx.x, (float)mousePx.y);
    for (std::size_t i = 0; i < heroCardRects_.size(); ++i)
        if (heroCardRects_[i].contains(p)) return (int)i;
    return -1;
}

void GameUI::RenderHeroPick(sf::RenderWindow& window)
{
    // Сетка карточек: 8 колонок x 4 ряда, карточка 150x132
    const float cw = 150.f, ch = 132.f, gap = 6.f;
    const int cols = 8;

    sf::Vector2u ws = window.getSize();
    float totalW = (float)cols * cw + (float)(cols - 1) * gap;
    float gridX = ((float)ws.x - totalW) * 0.5f;
    float gridY = 64.f;

    sf::Color panelBg(15, 15, 25, 215);
    if (!hasFont_) return;

    // Заголовок
    sf::Text title;
    title.setFont(uiFont_);
    title.setCharacterSize(26);
    title.setString(L"Выбор героя — один герой на игрока");
    title.setFillColor(sf::Color::White);
    title.setOutlineColor(sf::Color::Black);
    title.setOutlineThickness(2.f);
    sf::FloatRect tb = title.getLocalBounds();
    title.setOrigin(tb.left + tb.width * 0.5f, tb.top);
    title.setPosition((float)ws.x * 0.5f, 16.f);
    window.draw(title);

    heroCardRects_.clear();
    hoveredHeroCard_ = -1;
    sf::Vector2i mp = sf::Mouse::getPosition(window);

    for (std::size_t i = 0; i < heroCards_.size() && i < 32; ++i)
    {
        int col = (int)i % cols;
        int row = (int)i / cols;
        float x = gridX + (float)col * (cw + gap);
        float y = gridY + (float)row * (ch + gap);
        sf::FloatRect r(x, y, cw, ch);
        heroCardRects_.push_back(r);

        bool hov = r.contains(sf::Vector2f((float)mp.x, (float)mp.y));
        if (hov) hoveredHeroCard_ = (int)i;

        // карточка
        sf::RectangleShape card(sf::Vector2f(cw, ch));
        card.setPosition(x, y);
        card.setFillColor(hov ? sf::Color(40, 42, 55, 235) : panelBg);
        card.setOutlineColor(hov ? sf::Color(255, 220, 60) : sf::Color(200, 180, 80, 120));
        card.setOutlineThickness(hov ? 2.f : 1.f);
        window.draw(card);

        // портрет
        sf::CircleShape portrait(24.f);
        portrait.setOrigin(24.f, 24.f);
        portrait.setPosition(x + 27.f, y + 30.f);
        portrait.setFillColor(heroCards_[i].color);
        portrait.setOutlineColor(sf::Color::Black);
        portrait.setOutlineThickness(2.f);
        window.draw(portrait);

        // имя
        sf::Text nm;
        nm.setFont(uiFont_);
        nm.setCharacterSize(12);
        nm.setString(heroCards_[i].name);
        nm.setFillColor(sf::Color::White);
        nm.setPosition(x + 56.f, y + 8.f);
        window.draw(nm);

        // основная характеристика
        sf::String p = heroCards_[i].primary;
        sf::Text pr;
        pr.setFont(uiFont_);
        pr.setCharacterSize(11);
        pr.setString(p);
        pr.setFillColor(sf::Color(200, 200, 210));
        pr.setPosition(x + 56.f, y + 26.f);
        window.draw(pr);

        // статы
        wchar_t buf[96];
        swprintf(buf, 96, L"Сила %d  Ловк %d  Разум %d",
                 heroCards_[i].str, heroCards_[i].agi, heroCards_[i].intel);
        sf::Text st;
        st.setFont(uiFont_);
        st.setCharacterSize(11);
        st.setString(sf::String(buf));
        st.setFillColor(sf::Color(180, 190, 200));
        st.setPosition(x + 8.f, y + 62.f);
        window.draw(st);

        swprintf(buf, 96, L"Дальность %.0f  %s",
                 heroCards_[i].attackRange,
                 heroCards_[i].ranged ? L"дальний" : L"ближний");
        sf::Text rg;
        rg.setFont(uiFont_);
        rg.setCharacterSize(11);
        rg.setString(sf::String(buf));
        rg.setFillColor(sf::Color(180, 190, 200));
        rg.setPosition(x + 8.f, y + 80.f);
        window.draw(rg);

        // цена
        sf::Text price;
        price.setFont(uiFont_);
        price.setCharacterSize(13);
        swprintf(buf, 96, L"%d золота", heroCards_[i].price);
        price.setString(sf::String(buf));
        price.setFillColor(sf::Color(255, 215, 80));
        price.setPosition(x + 8.f, y + ch - 22.f);
        window.draw(price);
    }

    // Тултип с описанием из карты
    if (hoveredHeroCard_ >= 0 && hoveredHeroCard_ < (int)heroCards_.size())
    {
        const HeroCardInfo& hc = heroCards_[hoveredHeroCard_];
        sf::Text t;
        t.setFont(uiFont_);
        t.setCharacterSize(13);
        t.setString(hc.desc);
        t.setFillColor(sf::Color::White);

        sf::FloatRect gb = t.getGlobalBounds();
        float padX = 10.f, padY = 8.f;
        float boxW = gb.width + 2.f * padX;
        float boxH = gb.height + 2.f * padY;

        const sf::FloatRect& cr = heroCardRects_[hoveredHeroCard_];
        float boxX = cr.left + cr.width * 0.5f - boxW * 0.5f;
        float boxY = cr.top - boxH - 6.f;
        if (boxY < 4.f) boxY = cr.top + cr.height + 6.f;
        if (boxX < 4.f) boxX = 4.f;
        if (boxX + boxW > (float)ws.x - 4.f) boxX = (float)ws.x - boxW - 4.f;

        sf::RectangleShape bg(sf::Vector2f(boxW, boxH));
        bg.setPosition(boxX, boxY);
        bg.setFillColor(sf::Color(20, 20, 30, 235));
        bg.setOutlineColor(sf::Color(200, 180, 80));
        bg.setOutlineThickness(1.f);
        window.draw(bg);

        t.setPosition(boxX + padX, boxY + padY);
        window.draw(t);
    }
}
