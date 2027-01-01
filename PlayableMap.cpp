#include "PlayableMap.h"
#include "HeroFactory.h"
#include "ItemFactory.h"
#include "DataList.h"
#include <algorithm>

PlayableMap::PlayableMap()
    :
	  map_(128, 128),
      localPlayer_(0),
      enemyPlayer_(1),
      redTeam_(2),
      greenTeam_(3),
      yellowTeam_(4),
      blueTeam_(5),
      selected_(0),
      minimapBuilt_(false),
      targetingMode_(TargetingMode::None),
      pendingAbilityIdx_(-1),
      pendingRange_(0.f),
      spawnTimer_(0.f),
      elapsedTime_(0.f),
      inputTime_(0.f),
      lastF1Time_(-10.f),
      pendingCenterCamera_(false), 
	  pendingFullscreen_(false),
	  fps_(0.f),
      showFps_(false),
	  minimapCallback_(),
      hasCameraTarget_(false),
      cameraTarget_(0.f, 0.f),
      burnTick_(0.f),
      heroNearShop_(false),
      shopPos_(0.f, 0.f),
      shopRadius_(350.f),
      heroPickDone_(false),
      heroPrice_(250),
      spherePos_(0.f, 0.f),
      sphereRadius_(130.f),
      sphereWasHeld_(false),
      fountainPlayer_(0.f, 0.f),
      fountainEnemy_(0.f, 0.f),
      fountainRadius_(220.f),
      fountainTick_(0.f),
      jungleCamps_(),
      neutralTeam_(11)

{
    for (int y = 1; y < 127; ++y)
    {
        for (int x = 1; x < 127; ++x)
        {
            int type = 0;
            if (x < 64 && y < 64)        type = 2;
            else if (x >= 64 && y < 64)  type = 5;
            else if (x < 64 && y >= 64)  type = 4;
            else                         type = 3;
            map_.SetTile(x, y, type);
        }
    }

    for (int y = 26; y <= 101; ++y)
        for (int x = 26; x <= 101; ++x)
            map_.SetTile(x, y, 6);

    for (int y = 60; y <= 67; ++y)
        for (int x = 60; x <= 67; ++x)
            map_.SetTile(x, y, 7);

    for (int x = 0; x < 128; ++x) { map_.SetWalkable(x, 0, false);   map_.SetWalkable(x, 127, false); }
    for (int y = 0; y < 128; ++y) { map_.SetWalkable(0, y, false);   map_.SetWalkable(127, y, false); }

    for (int x = 25; x <= 102; ++x)
        if (x < 58 || x > 69) map_.SetWalkable(x, 25, false);

    for (int x = 25; x <= 102; ++x)
        if (x < 58 || x > 69) map_.SetWalkable(x, 102, false);

    for (int y = 25; y <= 102; ++y)
        if (y < 58 || y > 69) map_.SetWalkable(25, y, false);

    for (int y = 25; y <= 102; ++y)
        if (y < 58 || y > 69) map_.SetWalkable(102, y, false);

    for (int x = 58; x <= 69; ++x)
    {
        map_.SetTile(x, 25, 0);  map_.SetWalkable(x, 25, true);
        map_.SetTile(x, 102, 0); map_.SetWalkable(x, 102, true);
    }
    for (int y = 58; y <= 69; ++y)
    {
        map_.SetTile(25, y, 0);  map_.SetWalkable(25, y, true);
        map_.SetTile(102, y, 0); map_.SetWalkable(102, y, true);
    }

    const int colX[4] = { 45, 81, 45, 81 };
    const int colY[4] = { 45, 45, 81, 81 };
    for (int c = 0; c < 4; ++c)
        for (int cy = 0; cy < 2; ++cy)
            for (int cx = 0; cx < 2; ++cx)
                map_.SetWalkable(colX[c] + cx, colY[c] + cy, false);

	shopPos_ = map_.TileToWorldCenter(sf::Vector2i(15, 62)); // лавка торговца у базы (левее спавна, не под героем)
	spherePos_ = map_.TileToWorldCenter(sf::Vector2i(63, 63)); // Золотая сфера в центре карты
	fountainPlayer_ = map_.TileToWorldCenter(sf::Vector2i(15, 66)); // фонтан у базы игрока
	fountainEnemy_  = map_.TileToWorldCenter(sf::Vector2i(27, 64)); // фонтан у базы врага

	// Каталог героев — из редактора объектов карты WC3 (31 герой)
	{
	    const std::vector<HeroesListEntry>& list = HeroesList::All();
	    heroCatalog_.reserve(list.size());
	    for (std::size_t i = 0; i < list.size(); ++i)
	        heroCatalog_.push_back(HeroFactory::MakeFromHeroesList(list[i], localPlayer_.Id(), heroPrice_));
	}

	// Лесные лагеря (нейтралы, id 11): по 3 крипа в лесу каждого квадранта
	const int jx[4] = { 40, 87, 40, 87 };
	const int jy[4] = { 40, 40, 87, 87 };
	for (int i = 0; i < 4; ++i)
	{
	    JungleCamp c;
	    c.pos = map_.TileToWorldCenter(sf::Vector2i(jx[i], jy[i]));
	    c.respawnIn_ = 0.f;
	    jungleCamps_.push_back(c);
	    SpawnJungleCamp(jungleCamps_[i]);
	}

	// Герой не создаётся: сначала экран покупки (клавиши обрабатываются в Update)

    localPlayer_.CreateUnit(
        map_.TileToWorldCenter(sf::Vector2i(18, 58)),
        sf::Color(70, 190, 100), 1);

    localPlayer_.CreateUnit(
        map_.TileToWorldCenter(sf::Vector2i(18, 66)),
        sf::Color(70, 190, 100), 1);

    enemyPlayer_.CreateUnit(
    map_.TileToWorldCenter(sf::Vector2i(24, 62)),
    sf::Color(150, 80, 200), 1);

	enemyPlayer_.CreateUnit(
    map_.TileToWorldCenter(sf::Vector2i(24, 66)),
    sf::Color(210, 90, 70), 2);

	itemCatalog_ = ItemFactory::MakeCatalog();
	ui_.SetShopCatalog(itemCatalog_);

	// Карточки героев для экрана покупки (описания — из карты WC3)
	{
	    std::vector<HeroCardInfo> cards;
	    const std::vector<HeroesListEntry>& list = HeroesList::All();
	    for (std::size_t i = 0; i < list.size(); ++i)
	    {
	        HeroCardInfo c;
	        c.name = list[i].name;
	        c.desc = list[i].desc;
	        c.primary = (list[i].primary == HeroesListPrimary::Strength) ? sf::String(L"Сила")
	                   : (list[i].primary == HeroesListPrimary::Intelligence) ? sf::String(L"Разум")
	                   : sf::String(L"Ловкость");
	        c.str = list[i].str;  c.agi = list[i].agi;  c.intel = list[i].intel;
	        c.attackRange = list[i].attackRange;
	        c.ranged = list[i].ranged;
	        c.price = heroPrice_;
	        c.color = oh::TeamColor(localPlayer_.Id());
	        cards.push_back(c);
	    }
	    ui_.SetHeroCards(cards);
	}

}

void PlayableMap::SpawnCreeps()
{
    struct Camp
    {
        Player* team;
        int spawnX, spawnY;
        int meetX, meetY;
        sf::Color color;
        const wchar_t* meleeName;
        const wchar_t* rangedName;
    };

    Camp camps[4] = {
        { &redTeam_,    34, 34, 64, 64, oh::TeamColor(2), L"Коготун", L"Джумбо" },
        { &greenTeam_,  93, 34, 64, 64, oh::TeamColor(6), L"Зиферд",  L"Галтус" },
        { &blueTeam_,   34, 93, 64, 64, oh::TeamColor(9), L"Скелар",  L"Падший" },
        { &yellowTeam_, 93, 93, 64, 64, oh::TeamColor(4), L"Марбок",  L"Шотран" }
    };

    for (int i = 0; i < 4; ++i)
    {
        Camp& c = camps[i];
        if (c.team->Units().size() >= 60) continue;

        sf::Vector2f spawnPos = map_.TileToWorldCenter(sf::Vector2i(c.spawnX, c.spawnY));
        sf::Vector2f meetPos  = map_.TileToWorldCenter(sf::Vector2i(c.meetX, c.meetY));

        sf::Vector2f dir = oh::Normalize(meetPos - spawnPos);
        sf::Vector2f perp(-dir.y, dir.x);

        // 3 ближних впереди/по фронту
        sf::Vector2f meleePos[3] = {
            spawnPos + dir * 74.f,
            spawnPos + dir * 38.f - perp * 38.f,
            spawnPos + dir * 38.f + perp * 38.f
        };

        for (int m = 0; m < 3; ++m)
        {
            sf::Vector2i tile = map_.FindNearestWalkable(map_.WorldToTile(meleePos[m]));
            sf::Vector2f pos = map_.TileToWorldCenter(tile);

            // Крип из ростера карты WC3 (по HP-тиру волны), фолбэк — старый
            const DataListCreep* entry = DataList::PickCreep(120, 340);
            sf::String meleeName = entry ? sf::String(entry->name) : sf::String(c.meleeName);
            int hp   = entry ? entry->hp : 400;
            int dMin = entry ? entry->dmgMin * 3 : 17;   // WC3-кости скейлим под игру
            int dMax = entry ? entry->dmgMax * 3 : 21;

            Unit& u = c.team->CreateCreep(
                pos, c.color, meleeName,
                hp, dMin, dMax, 1.8f, 90.f, false, 280.f, 0.f,
                30, 45);   // награда: золото, опыт

            std::vector<sf::Vector2i> tp = map_.FindPath(
                tile, map_.FindNearestWalkable(sf::Vector2i(c.meetX, c.meetY)));
            if (!tp.empty())
            {
                std::vector<sf::Vector2f> sm = map_.SmoothPath(tp);
                if (!sm.empty()) { sm[0] = pos; u.SetPath(sm); }
            }
        }

        // 1 дальний — позади ближних
        sf::Vector2f rangedPos = spawnPos - dir * 66.f;
        sf::Vector2i rTile = map_.FindNearestWalkable(map_.WorldToTile(rangedPos));
        sf::Vector2f rPos = map_.TileToWorldCenter(rTile);

        sf::Color rangedColor(c.color.r, c.color.g, c.color.b);
        rangedColor.r = (sf::Uint8)std::min(255, (int)rangedColor.r + 40);
        rangedColor.g = (sf::Uint8)std::min(255, (int)rangedColor.g + 40);
        rangedColor.b = (sf::Uint8)std::min(255, (int)rangedColor.b + 40);

        const DataListCreep* entryR = DataList::PickCreep(100, 220);
        sf::String rangedName = entryR ? sf::String(entryR->name) : sf::String(c.rangedName);
        int rhp   = entryR ? entryR->hp : 250;
        int rdMin = entryR ? entryR->dmgMin * 3 : 25;
        int rdMax = entryR ? entryR->dmgMax * 3 : 31;

        Unit& ru = c.team->CreateCreep(
            rPos, rangedColor, rangedName,
            rhp, rdMin, rdMax, 2.0f, 500.f, true, 280.f, 750.f,
            45, 65);  // дальний крип богаче

        std::vector<sf::Vector2i> rtp = map_.FindPath(
            rTile, map_.FindNearestWalkable(sf::Vector2i(c.meetX, c.meetY)));
        if (!rtp.empty())
        {
            std::vector<sf::Vector2f> sm = map_.SmoothPath(rtp);
            if (!sm.empty()) { sm[0] = rPos; ru.SetPath(sm); }
        }
    }
}

// ─── Лесной лагерь: 3 нейтральных крипа из ростера WC3 ───
void PlayableMap::SpawnJungleCamp(JungleCamp& camp)
{
    for (int i = 0; i < 3; ++i)
    {
        const DataListCreep* entry = DataList::PickCreep(350, 900);
        if (entry == 0) entry = DataList::PickCreep(120, 340);
        if (entry == 0) continue;

        sf::Vector2f off(60.f * (i - 1), 70.f * (i % 2 == 0 ? 1 : -1));
        sf::Vector2i tile = map_.FindNearestWalkable(
            map_.WorldToTile(camp.pos + off));

        Unit& u = neutralTeam_.CreateCreep(
            map_.TileToWorldCenter(tile), oh::TeamColor(11),
            sf::String(entry->name),
            entry->hp, entry->dmgMin * 4, entry->dmgMax * 4, 1.6f, 100.f, false, 220.f, 0.f,
            45, 70);   // лесные крипы богаче
        (void)u; // лагерь стоит на месте — путь не задаём
    }
    camp.respawnIn_ = 60.f;
}

// ─── Фонтаны: лечение своих в радиусе ───
void PlayableMap::UpdateFountains(float dt)
{
    fountainTick_ += dt;
    if (fountainTick_ < 0.5f) return;
    fountainTick_ = 0.f;

    for (std::size_t i = 0; i < frameChars_.size(); ++i)
    {
        Character* c = frameChars_[i];
        if (c->IsDead()) continue;

        const sf::Vector2f& fp = (c->OwnerId() == enemyPlayer_.Id()) ? fountainEnemy_ : fountainPlayer_;
        if (oh::Length(c->Position() - fp) > fountainRadius_) continue;

        // +1.5% макс. HP и маны каждые 0.5 сек (3% в секунду);
        // точная доля от максимума доступна герою, юнитам — фикс-хил
        Hero* h = dynamic_cast<Hero*>(c);
        if (h != 0)
        {
            h->Heal((int)(h->MaxHP() * 0.015f));
            h->RestoreMana((int)(h->MaxMP() * 0.015f));
        }
        else
        {
            c->Heal(12); // юнитам — фикс-хил
        }
    }
}

// ─── Золотая сфера: баф держащему герою ───
void PlayableMap::UpdateSphere()
{
    Hero* h = localPlayer_.GetHero();
    if (h == 0 || h->IsDead()) { if (h != 0) h->SetSphere(false); return; }

    bool holding = oh::Length(h->Position() - spherePos_) <= sphereRadius_;
    h->SetSphere(holding);

    if (holding && !sphereWasHeld_)
        ui_.ShowToast(L"Золотая сфера: вампиризм +15%, скорость -7%");
    sphereWasHeld_ = holding;
}

void PlayableMap::ResolveCollisions(const std::vector<Character*>& all)
{
    const float minDist = 40.f;

    for (std::size_t i = 0; i < all.size(); ++i)
    {
        if (all[i]->IsDead()) continue;
        for (std::size_t j = i + 1; j < all.size(); ++j)
        {
            if (all[j]->IsDead()) continue;

            sf::Vector2f p1 = all[i]->Position();
            sf::Vector2f p2 = all[j]->Position();
            sf::Vector2f d  = p2 - p1;
            float dist = oh::Length(d);
            if (dist >= minDist) continue;

            if (dist < 0.001f) { d = sf::Vector2f(1.f, 0.f); dist = 1.f; }
            sf::Vector2f n = d / dist;
            float push = (minDist - dist) * 0.5f;

            sf::Vector2f np1 = p1 - n * push;
            sf::Vector2f np2 = p2 + n * push;

            sf::Vector2i t1 = map_.WorldToTile(np1);
            sf::Vector2i t2 = map_.WorldToTile(np2);

            if (map_.IsWalkable(t1.x, t1.y)) all[i]->SetPosition(np1);
            if (map_.IsWalkable(t2.x, t2.y)) all[j]->SetPosition(np2);
        }
    }
}

sf::Vector2f PlayableMap::HeroPosition() const
{
    Hero* h = localPlayer_.GetHero();
    if (h != 0) return h->Position();
    return sf::Vector2f(4096.f, 4096.f);
}

Character* PlayableMap::FindCharacterAt(sf::Vector2f worldPos)
{
    std::vector<Character*> all = AllCharacters();
    for (int i = (int)all.size() - 1; i >= 0; --i)
    {
        if (!all[i]->IsDead() && all[i]->Bounds().contains(worldPos))
            return all[i];
    }
    return 0;
}

std::vector<Character*> PlayableMap::AllCharacters()
{
    std::vector<Character*> list;

    Hero* h = localPlayer_.GetHero();
    if (h != 0) list.push_back(h);

    Player* teams[7] = {
        &localPlayer_, &enemyPlayer_,
        &redTeam_, &greenTeam_,
        &yellowTeam_, &blueTeam_,
        &neutralTeam_
    };

    for (int t = 0; t < 7; ++t)
    {
        std::vector<std::unique_ptr<Unit> >& u = teams[t]->Units();
        for (std::size_t i = 0; i < u.size(); ++i)
            list.push_back(u[i].get());
    }

    return list;
}

void PlayableMap::HandleClick(sf::Mouse::Button button, sf::Vector2f worldPos)
{
	if (selected_ != 0 && selected_->IsDead())
		selected_ = 0;

    // ─── Режим выбора цели ───
    if (targetingMode_ != TargetingMode::None)
    {
        Hero* heroPtr = localPlayer_.GetHero();
        if (heroPtr == 0 || heroPtr->IsDead())
		{
		    targetingMode_ = TargetingMode::None;
		    pendingAbilityIdx_ = -1;
		    return;
		}

        if (button == sf::Mouse::Left)
        {
            if (targetingMode_ == TargetingMode::UnitTarget)
            {
                Character* hit = FindCharacterAt(worldPos);
                if (hit != 0 && hit->OwnerId() != localPlayer_.Id() && !hit->IsDead())
                {
                    if (oh::Length(hit->Position() - heroPtr->Position()) <= pendingRange_)
                        heroPtr->TryCast(pendingAbilityIdx_, hit->Position(), hit);
                }
                targetingMode_ = TargetingMode::None;
                pendingAbilityIdx_ = -1;
            }
            else if (targetingMode_ == TargetingMode::PointTarget)
            {
                if (oh::Length(worldPos - heroPtr->Position()) <= pendingRange_)
                {
                    if (heroPtr->TryCast(pendingAbilityIdx_, worldPos, 0))
                    {
                        const Ability& ab = heroPtr->Abilities()[pendingAbilityIdx_];
                        if (ab.effectId == EffectId::FireLeap)
                        {
                            std::vector<Character*> all = AllCharacters();
							int totalDmg = 0;
                            for (std::size_t i = 0; i < all.size(); ++i)
                            {
                                Character* c = all[i];
                                if (c->OwnerId() == localPlayer_.Id()) continue;
                                if (c->IsDead()) continue;
                                if (oh::Length(c->Position() - heroPtr->Position()) <= ab.radius)
                                {
                                    c->TakeDamage(ab.damage, DamageType::Magical);
                                    if (c->IsDead())
                                        heroPtr->CollectBounty(c);
									totalDmg += ab.damage;
                                    c->ApplySlow(ab.slowPercent, ab.slowDuration);
                                }
                            }
							if (totalDmg > 0)
								heroPtr->Heal((int)(totalDmg * heroPtr->MagicLifesteal() * 0.01f));
                        }
                    }
                }
                targetingMode_ = TargetingMode::None;
                pendingAbilityIdx_ = -1;
            }
        }
        else if (button == sf::Mouse::Right)
        {
            targetingMode_ = TargetingMode::None;
            pendingAbilityIdx_ = -1;
        }
        return;
    }

    // ─── Обычная логика ───
    if (button == sf::Mouse::Left)
    {
        Character* hit = FindCharacterAt(worldPos);
        if (hit != 0 && hit->OwnerId() == localPlayer_.Id())
            selected_ = hit;
        return;
    }

    if (button != sf::Mouse::Right) return;
    if (selected_ == 0) return;

    Character* hit = FindCharacterAt(worldPos);

    if (hit != 0 && hit != selected_ && hit->OwnerId() != selected_->OwnerId())
    {
        selected_->SetTarget(hit);

        sf::Vector2i fromTile = map_.FindNearestWalkable(map_.WorldToTile(selected_->Position()));
        sf::Vector2i toTile   = map_.FindNearestWalkable(map_.WorldToTile(hit->Position()));

        std::vector<sf::Vector2i> tilePath = map_.FindPath(fromTile, toTile);
        if (!tilePath.empty())
        {
            std::vector<sf::Vector2f> smooth = map_.SmoothPath(tilePath);
            if (!smooth.empty())
                smooth[0] = selected_->Position();
            selected_->SetPath(smooth);
        }
    }
    else
    {
        selected_->SetTarget(0);

        sf::Vector2i rawTile  = map_.WorldToTile(worldPos);
        sf::Vector2i fromTile = map_.FindNearestWalkable(map_.WorldToTile(selected_->Position()));
        sf::Vector2i toTile   = map_.FindNearestWalkable(rawTile);
        bool exactCursor      = (toTile == rawTile);

        std::vector<sf::Vector2i> tilePath = map_.FindPath(fromTile, toTile);
        if (!tilePath.empty())
        {
            std::vector<sf::Vector2f> smooth = map_.SmoothPath(tilePath);
            if (!smooth.empty())
            {
                smooth[0] = selected_->Position();
                if (exactCursor)
                    smooth.back() = worldPos;
            }
            selected_->SetPath(smooth);
        }
    }
}

sf::FloatRect PlayableMap::GetMinimapRect(sf::RenderWindow& window) const
{
    sf::Vector2u ws = window.getSize();
    const float size = 200.f;
    const float margin = 10.f;
    return sf::FloatRect(margin, (float)ws.y - size - margin, size, size);
}

void PlayableMap::RebuildMinimapTexture()
{
    sf::Image img;
    img.create(map_.Width(), map_.Height(), sf::Color::Black);

    for (unsigned int y = 0; y < map_.Height(); ++y)
    {
        for (unsigned int x = 0; x < map_.Width(); ++x)
        {
            int t = map_.GetTile((int)x, (int)y);
            sf::Color c;
            switch (t)
            {
                case 1: c = sf::Color(45, 45, 55);    break;
                case 2: c = sf::Color(165, 195, 230); break;
                case 3: c = sf::Color(225, 165, 135); break;
                case 4: c = sf::Color(165, 215, 165); break;
                case 5: c = sf::Color(190, 165, 215); break;
                case 6: c = sf::Color(235, 220, 165); break;
                case 7: c = sf::Color(255, 210, 80);  break;
                default: c = sf::Color(205, 200, 190); break;
            }
            img.setPixel(x, y, c);
        }
    }

    minimapTex_.loadFromImage(img);
    minimapBuilt_ = true;
}

bool PlayableMap::HandleMinimapClick(sf::Vector2i mousePx, sf::Mouse::Button button, sf::RenderWindow& window)
{
    if (button != sf::Mouse::Left && button != sf::Mouse::Right) return false;

    sf::FloatRect r = GetMinimapRect(window);
    sf::Vector2f mp((float)mousePx.x, (float)mousePx.y);

    if (!r.contains(mp)) return false;

    float fx = (mp.x - r.left) / r.width;
    float fy = (mp.y - r.top)  / r.height;

    float mapPxW = (float)map_.Width()  * (float)oh::TILE_SIZE;
    float mapPxH = (float)map_.Height() * (float)oh::TILE_SIZE;

    sf::Vector2f worldPos(fx * mapPxW, fy * mapPxH);

    if (button == sf::Mouse::Left)
    {
        // Если активна способность/предмет с кликом по миникарте — отдаём ему
        if (minimapCallback_)
        {
            minimapCallback_(worldPos);
            return true;
        }

        // Иначе просто перемещаем камеру в точку клика
        cameraTarget_ = worldPos;
        hasCameraTarget_ = true;
        return true;
    }

    // ПКМ — как раньше: приказ идти в точку на миникарте
    sf::Vector2i tile = map_.FindNearestWalkable(map_.WorldToTile(worldPos));
    worldPos = map_.TileToWorldCenter(tile);
    HandleClick(sf::Mouse::Right, worldPos);
    return true;
}

void PlayableMap::SetMinimapClickCallback(const MinimapClickCallback& cb)
{
    minimapCallback_ = cb;
}

void PlayableMap::ClearMinimapClickCallback()
{
    minimapCallback_ = MinimapClickCallback();
}

bool PlayableMap::ConsumeCameraTarget(sf::Vector2f& outTarget)
{
    if (!hasCameraTarget_) return false;
    outTarget = cameraTarget_;
    hasCameraTarget_ = false;
    return true;
}

bool PlayableMap::ConsumeCenterCameraRequest()
{
    bool v = pendingCenterCamera_;
    pendingCenterCamera_ = false;
    return v;
}
void PlayableMap::Update(float dt, sf::RenderWindow& window)
{
    inputTime_ += dt;

    sf::Event e;
    while (window.pollEvent(e))
    {
        if (e.type == sf::Event::Closed)
        {
            window.close();
        }
        else if (e.type == sf::Event::MouseButtonPressed)
        {
            sf::Vector2i mp(e.mouseButton.x, e.mouseButton.y);

            // ─── Экран выбора героя: покупка на старте ───
            if (!heroPickDone_)
            {
                if (e.mouseButton.button == sf::Mouse::Left)
                {
                    int card = ui_.HeroPickAt(mp);
                    if (card >= 0 && card < (int)heroCatalog_.size())
                    {
                        // один герой на игрока: создаём и списываем цену
                        Hero& hero = localPlayer_.CreateHero(
                            heroCatalog_[card],
                            map_.TileToWorldCenter(sf::Vector2i(18, 62)));
                        hero.SpendGold(heroPrice_);   // стартовые 500 - 250
                        heroPickDone_ = true;
                        selected_ = &hero;
                        ui_.Init((unsigned int)hero.AbilityCount());
                        ui_.SetAbilities(hero.Abilities());
                        ui_.SetItems(hero.Inventory());

                        sf::String msg = L"Герой куплен: ";
                        msg += hero.Name();
                        ui_.ShowToast(msg, 3.f);
                    }
                }
                continue;   // пока герой не куплен — остальной ввод не нужен
            }

            if (ui_.TryClick(mp, e.mouseButton.button)) continue;
            if (HandleMinimapClick(mp, e.mouseButton.button, window)) continue;

            sf::Vector2f worldPos = window.mapPixelToCoords(mp);
            HandleClick(e.mouseButton.button, worldPos);
        }
                else if (e.type == sf::Event::KeyPressed)
        {
            if (e.key.code == sf::Keyboard::F1)
            {
                Hero* h = localPlayer_.GetHero();
                if (h != 0)
                {
                    if (!h->IsDead()) selected_ = h;
                    if (inputTime_ - lastF1Time_ <= 0.35f) pendingCenterCamera_ = true;
                    lastF1Time_ = inputTime_;
                }
                continue;
            }

            if (e.key.code == sf::Keyboard::W && e.key.alt)
            {
                pendingFullscreen_ = true;
                continue;
            }

            if (e.key.code == sf::Keyboard::F11)      // ← добавили
            {
                showFps_ = !showFps_;
                continue;
            }

            if (e.key.code == sf::Keyboard::B)        // лавка торговца
            {
                if (ui_.IsShopOpen())
                    ui_.CloseShop();
                else if (heroNearShop_)
                    ui_.OpenShop();
                else
                    ui_.ShowToast(L"Торговец далеко — лавка у базы (клавиша B)");
                continue;
            }

            if (e.key.code == sf::Keyboard::Escape && ui_.IsShopOpen())
            {
                ui_.CloseShop();
                continue;
            }

            if (ui_.TryHotkey(e.key.code)) continue;
        }
    }

    // ─── Лавка торговца: близость героя и синхронизация UI ───
    Hero* hero0 = localPlayer_.GetHero();
    heroNearShop_ = (hero0 != 0 && !hero0->IsDead() &&
                     oh::Length(hero0->Position() - shopPos_) <= shopRadius_);
    if (hero0 != 0)
    {
        ui_.SetItems(hero0->Inventory());
    }

    // ─── Спавн крипов ───
    const float FIRST_SPAWN_DELAY = 5.f;
    const float SPAWN_INTERVAL    = 30.f;

    elapsedTime_ += dt;
    if (elapsedTime_ >= FIRST_SPAWN_DELAY && spawnTimer_ <= 0.f)
    {
        SpawnCreeps();
        spawnTimer_ = SPAWN_INTERVAL;
    }
    if (spawnTimer_ > 0.f) spawnTimer_ -= dt;

    CleanupDeadUnits();

    // ─── Пересборка списка ДО использования: Cleanup удаляет юнитов,
    //     прошлый frameChars_ уже держит висячие указатели ───
    frameChars_ = AllCharacters();

    // ─── Фонтаны, сфера, респавн лесных лагерей ───
    if (heroPickDone_)
    {
        UpdateSphere();
        UpdateFountains(dt);
    }

    for (std::size_t i = 0; i < jungleCamps_.size(); ++i)
    {
        JungleCamp& camp = jungleCamps_[i];
        bool alive = false;
        std::vector<std::unique_ptr<Unit> >& us = neutralTeam_.Units();
        for (std::size_t u = 0; u < us.size(); ++u)
        {
            if (!us[u]->IsDead() && oh::Length(us[u]->Position() - camp.pos) < 320.f)
            {
                alive = true;
                break;
            }
        }
        if (alive) camp.respawnIn_ = 60.f;          // лагерь жив — таймер взводится
        else
        {
            camp.respawnIn_ -= dt;                   // выбит — тикает респавн
            if (camp.respawnIn_ <= 0.f)
                SpawnJungleCamp(camp);
        }
    }

    // (frameChars_ пересобран выше — сразу после CleanupDeadUnits)

    // ─── Обработка заявки на каст ───
    int castIdx = ui_.ConsumeCastRequest();
    if (castIdx >= 0)
    {
        Hero* heroPtr = localPlayer_.GetHero();
        if (heroPtr != 0 && !heroPtr->IsDead())
        {
            const std::vector<Ability>& abs = heroPtr->Abilities();
            if (castIdx < (int)abs.size())
            {
                const Ability& ab = abs[castIdx];
                if (ab.target == AbilityTarget::Unit)
                {
                    targetingMode_ = TargetingMode::UnitTarget;
                    pendingAbilityIdx_ = castIdx;
                    pendingRange_ = ab.range;
                }
                else if (ab.target == AbilityTarget::Point)
                {
                    targetingMode_ = TargetingMode::PointTarget;
                    pendingAbilityIdx_ = castIdx;
                    pendingRange_ = ab.range;
                }
                else
                {
                    Character* target = heroPtr->Target();
                    if (target == 0 || target->IsDead())
                        target = FindNearestEnemy(heroPtr->Position(), ab.range, frameChars_);
                    sf::Vector2f tpos = target ? target->Position() : heroPtr->Position();
                    heroPtr->TryCast(castIdx, tpos, target);
                }
            }
        }
    }

	int buyId = ui_.ConsumeBuyRequest();
    if (buyId > 0)
    {
        Hero* h = localPlayer_.GetHero();
        if (h != 0 && !h->IsDead() && heroNearShop_)
        {
            const Item* def = ui_.FindCatalogItem(buyId);
            if (def != 0 && def->shopItem)
            {
                if (h->Gold() < def->price)
                    ui_.ShowToast(L"Не хватает золота");
                else if (!h->CanAddItem(*def))
                    ui_.ShowToast(L"Инвентарь полон");
                else if (h->SpendGold(def->price))
                {
                    h->AddItem(*def);
                    h->TryCombineRecipes(itemCatalog_); // авто-сборка рецептов
                    h->RecalculateStats();

                    sf::String msg = L"Куплено: ";
                    msg += def->name;
                    ui_.ShowToast(msg);
                }
            }
        }
        else if (h != 0 && !h->IsDead() && !heroNearShop_)
            ui_.ShowToast(L"Торговец далеко — лавка у базы (клавиша B)");
    }

    // ─── Использование расходника из инвентаря ───
    int useIdx = ui_.ConsumeItemRequest();
    if (useIdx >= 0)
    {
        Hero* h = localPlayer_.GetHero();
        if (h != 0)
            h->UseItem(useIdx);
    }

    // ─── Обновление персонажей + сбор снарядов в пул ───
    for (std::size_t i = 0; i < frameChars_.size(); ++i)
    {
        Character* c = frameChars_[i];
        c->Update(dt, map_);

        std::vector<Projectile> spawned = c->TakePendingProjectiles();
        for (std::size_t j = 0; j < spawned.size(); ++j)
        {
            Projectile* p = projectiles_.Allocate();
            if (p != 0) *p = spawned[j];
        }
    }

    // ─── Обновление пула снарядов ───
    for (std::size_t i = 0; i < projectiles_.Capacity(); ++i)
    {
        if (!projectiles_.IsAlive(i)) continue;
        projectiles_[i].Update(dt);
        if (!projectiles_[i].IsAlive())
            projectiles_.ReleaseAt(i);
    }



    // ─── ИИ и коллизии ───
    UpdateCreepAI(frameChars_);
    ResolveCollisions(frameChars_);

    if (selected_ != 0 && selected_->IsDead())
        selected_ = 0;

    // ─── UI ───
    Hero* heroSync = localPlayer_.GetHero();
    if (heroSync != 0)
    {
        if (heroSync->IsDead() && targetingMode_ != TargetingMode::None)
        {
            targetingMode_ = TargetingMode::None;
            pendingAbilityIdx_ = -1;
        }
        ui_.SetAbilities(heroSync->Abilities());
    }

	burnTick_ += dt;
	if (burnTick_ >= 0.5f)
	{
    burnTick_ = 0.f;

    // Горение
    for (std::size_t i = 0; i < frameChars_.size(); ++i)
    {
        Character* c = frameChars_[i];
        if (c->IsDead()) continue;
        float dps = c->BurnDps();
        if (dps <= 0.f) continue;
        float rad = c->BurnRadius();

        for (std::size_t j = 0; j < frameChars_.size(); ++j)
        {
            Character* o = frameChars_[j];
            if (o == c || o->IsDead()) continue;
            if (o->OwnerId() == c->OwnerId()) continue;
            if (oh::Length(o->Position() - c->Position()) <= rad)
                o->TakeDamage((int)(dps * 0.5f), DamageType::Magical);
        }
    }

    // Ауры: сброс и раздача
    for (std::size_t i = 0; i < frameChars_.size(); ++i)
        frameChars_[i]->ClearExternalBonuses();

    for (std::size_t i = 0; i < frameChars_.size(); ++i)
    {
        Character* c = frameChars_[i];
        if (!c->HasAura()) continue;
        float rad = c->AuraRadius();
        const StatBonus& b = c->AuraBonus();

        for (std::size_t j = 0; j < frameChars_.size(); ++j)
        {
            Character* ally = frameChars_[j];
            if (ally == c || ally->IsDead()) continue;
            if (ally->OwnerId() != c->OwnerId()) continue;
            if (oh::Length(ally->Position() - c->Position()) <= rad)
                ally->AddExternalBonus(b);
        }
    }

    // Пересчёт статов с учётом аур
    for (std::size_t i = 0; i < frameChars_.size(); ++i)
        frameChars_[i]->RecalculateStats();
	}

    ui_.Update(dt, window);
}
bool PlayableMap::ConsumeFullscreenRequest()
{
    bool v = pendingFullscreen_;
    pendingFullscreen_ = false;
    return v;
}

void PlayableMap::SetFps(float fps)
{
    fps_ = fps;
}

void PlayableMap::RefreshUI(sf::RenderWindow& window)
{
    ui_.Update(0.f, window);
}

void PlayableMap::CleanupDeadUnits()
{
    Player* teams[7] = {
        &localPlayer_, &enemyPlayer_,
        &redTeam_, &greenTeam_,
        &yellowTeam_, &blueTeam_,
        &neutralTeam_
    };

    std::vector<Unit*> toRemove;
    for (int t = 0; t < 7; ++t)
    {
        std::vector<std::unique_ptr<Unit> >& us = teams[t]->Units();
        for (std::size_t i = 0; i < us.size(); ++i)
        {
            if (us[i]->IsRemovable())
                toRemove.push_back(us[i].get());
        }
    }

    if (toRemove.empty()) return;

    // Сброс selected_, если он указывает на удаляемого крипа
    if (selected_ != 0)
    {
        for (std::size_t i = 0; i < toRemove.size(); ++i)
        {
            if (selected_ == toRemove[i])
            {
                selected_ = 0;
                break;
            }
        }
    }

    // Сброс target_ у всех, кто целился в удаляемых
    std::vector<Character*> all = AllCharacters();
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        Character* target = all[i]->Target();
        if (target == 0) continue;

        for (std::size_t j = 0; j < toRemove.size(); ++j)
        {
            if (target == toRemove[j])
            {
                all[i]->SetTarget(0);
                break;
            }
        }
    }

        // Удаляем снаряды, летящие в удаляемых
    for (std::size_t i = 0; i < projectiles_.Capacity(); ++i)
    {
        if (!projectiles_.IsAlive(i)) continue;
        bool hit = false;
        for (std::size_t j = 0; j < toRemove.size(); ++j)
        {
            if (projectiles_[i].Targets(toRemove[j]))
            {
                hit = true;
                break;
            }
        }
        if (hit) projectiles_.ReleaseAt(i);
    }

    // Удаляем самих крипов из векторов
    for (int t = 0; t < 7; ++t)
    {
        std::vector<std::unique_ptr<Unit> >& us = teams[t]->Units();
        for (std::size_t i = 0; i < us.size(); )
        {
            if (us[i]->IsRemovable())
                us.erase(us.begin() + i);
            else
                ++i;
        }
    }
}

void PlayableMap::UpdateCreepAI(const std::vector<Character*>& all)
{
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        Character* c = all[i];
        if (c->IsDead()) continue;
        if (c->OwnerId() < 2) continue;

        Character* enemy = FindNearestEnemyFor(c, 550.f, all);
        if (enemy != 0)
        {
            c->SetTarget(enemy);

            float dist = oh::Length(enemy->Position() - c->Position());
            if (dist > c->AttackRange() && !((Unit*)c)->IsMoving())
            {
                sf::Vector2i from = map_.FindNearestWalkable(map_.WorldToTile(c->Position()));
                sf::Vector2i to   = map_.FindNearestWalkable(map_.WorldToTile(enemy->Position()));
                std::vector<sf::Vector2i> tp = map_.FindPath(from, to);
                if (!tp.empty())
                {
                    std::vector<sf::Vector2f> sm = map_.SmoothPath(tp);
                    if (!sm.empty()) { sm[0] = c->Position(); c->SetPath(sm); }
                }
            }
        }
        else
        {
            c->SetTarget(0);
        }
    }
}

void PlayableMap::RenderMinimap(sf::RenderWindow& window, const sf::View& worldView)
{
    sf::FloatRect r = GetMinimapRect(window);

    sf::Sprite spr;
    spr.setTexture(minimapTex_);
    spr.setPosition(r.left, r.top);
    spr.setScale(r.width  / (float)minimapTex_.getSize().x,
                 r.height / (float)minimapTex_.getSize().y);
    window.draw(spr);

    sf::RectangleShape border(sf::Vector2f(r.width, r.height));
    border.setPosition(r.left, r.top);
    border.setFillColor(sf::Color::Transparent);
    border.setOutlineColor(sf::Color::White);
    border.setOutlineThickness(2.f);
    window.draw(border);

    float mapPxW = (float)map_.Width()  * (float)oh::TILE_SIZE;
    float mapPxH = (float)map_.Height() * (float)oh::TILE_SIZE;

    for (std::size_t i = 0; i < frameChars_.size(); ++i)
    {
        Character* ch = frameChars_[i];
        if (ch->IsDead() && ch->OwnerId() >= 2) continue;

        sf::Vector2f pos = ch->Position();
        float mx = r.left + (pos.x / mapPxW) * r.width;
        float my = r.top  + (pos.y / mapPxH) * r.height;

        sf::CircleShape dot(3.f);
        dot.setOrigin(3.f, 3.f);
        dot.setPosition(mx, my);

        if (ch->OwnerId() == localPlayer_.Id())
            dot.setFillColor(sf::Color(80, 180, 255));
        else
            dot.setFillColor(sf::Color(255, 80, 80));

        if (ch == selected_)
        {
            dot.setOutlineColor(sf::Color::Yellow);
            dot.setOutlineThickness(1.f);
        }

        window.draw(dot);
    }

    sf::Vector2f vc = worldView.getCenter();
    sf::Vector2f vs = worldView.getSize();
    sf::Vector2f tl = vc - vs / 2.f;

    float vx = r.left + (tl.x / mapPxW) * r.width;
    float vy = r.top  + (tl.y / mapPxH) * r.height;
    float vw = (vs.x / mapPxW) * r.width;
    float vh = (vs.y / mapPxH) * r.height;

    sf::RectangleShape vr(sf::Vector2f(vw, vh));
    vr.setPosition(vx, vy);
    vr.setFillColor(sf::Color::Transparent);
    vr.setOutlineColor(sf::Color::Yellow);
    vr.setOutlineThickness(1.f);
    window.draw(vr);

    // Лавка торговца на миникарте
    {
        float sx = r.left + (shopPos_.x / mapPxW) * r.width;
        float sy = r.top  + (shopPos_.y / mapPxH) * r.height;
        sf::RectangleShape shop(sf::Vector2f(8.f, 8.f));
        shop.setPosition(sx - 4.f, sy - 4.f);
        shop.setFillColor(sf::Color(255, 210, 60));
        shop.setOutlineColor(sf::Color::Black);
        shop.setOutlineThickness(1.f);
        window.draw(shop);
    }
}

void PlayableMap::Render(sf::RenderWindow& window)
{
    map_.Render(window);

    // ─── Золотая сфера в центре карты ───
    {
        // зона подбора
        sf::CircleShape zone(sphereRadius_);
        zone.setOrigin(sphereRadius_, sphereRadius_);
        zone.setPosition(spherePos_);
        zone.setFillColor(sf::Color(255, 210, 60, 20));
        zone.setOutlineColor(sf::Color(255, 210, 60, 120));
        zone.setOutlineThickness(2.f);
        window.draw(zone);

        // пульсирующее золотое свечение (шейдер DrawHeroGlow)
        float pulse = 0.5f + 0.5f * std::sin(elapsedTime_ * 2.2f);
        sf::Color gold(255, 200 + (sf::Uint8)(40 * pulse), 40);
        DrawHeroGlow(window, spherePos_, 54.f, gold);

        // ядро сферы
        sf::CircleShape orb(22.f);
        orb.setOrigin(22.f, 22.f);
        orb.setPosition(spherePos_);
        orb.setFillColor(sf::Color(255, 225, 90));
        orb.setOutlineColor(sf::Color(120, 90, 20));
        orb.setOutlineThickness(3.f);
        window.draw(orb);

        // блик
        sf::CircleShape glint(7.f);
        glint.setOrigin(7.f, 7.f);
        glint.setPosition(spherePos_ + sf::Vector2f(-7.f, -8.f));
        glint.setFillColor(sf::Color(255, 255, 220, 220));
        window.draw(glint);
    }

    // ─── Фонтаны лечения ───
    {
        const sf::Vector2f* fountains[2] = { &fountainPlayer_, &fountainEnemy_ };
        for (int i = 0; i < 2; ++i)
        {
            const sf::Vector2f& fp = *fountains[i];

            sf::CircleShape zone(fountainRadius_);
            zone.setOrigin(fountainRadius_, fountainRadius_);
            zone.setPosition(fp);
            zone.setFillColor(sf::Color(90, 200, 255, 18));
            zone.setOutlineColor(sf::Color(90, 200, 255, 110));
            zone.setOutlineThickness(2.f);
            window.draw(zone);

            // расходящиеся кольца
            for (int k = 0; k < 3; ++k)
            {
                float ph = elapsedTime_ * 0.5f + (float)k / 3.f;
                ph -= std::floor(ph);
                float rr = 30.f + ph * (fountainRadius_ - 34.f);
                sf::Uint8 a = (sf::Uint8)(140 * (1.f - ph));
                sf::CircleShape ring(rr);
                ring.setOrigin(rr, rr);
                ring.setPosition(fp);
                ring.setFillColor(sf::Color::Transparent);
                ring.setOutlineColor(sf::Color(140, 220, 255, a));
                ring.setOutlineThickness(2.f);
                window.draw(ring);
            }

            // чаша фонтана
            sf::CircleShape bowl(38.f);
            bowl.setOrigin(38.f, 38.f);
            bowl.setPosition(fp);
            bowl.setFillColor(sf::Color(60, 140, 200));
            bowl.setOutlineColor(sf::Color(20, 60, 100));
            bowl.setOutlineThickness(3.f);
            window.draw(bowl);

            sf::CircleShape water(30.f);
            water.setOrigin(30.f, 30.f);
            water.setPosition(fp);
            water.setFillColor(sf::Color(120, 210, 255));
            window.draw(water);
        }
    }

    // ─── Лавка торговца у базы ───
    {
        sf::CircleShape zone(shopRadius_);
        zone.setOrigin(shopRadius_, shopRadius_);
        zone.setPosition(shopPos_);
        zone.setFillColor(sf::Color(255, 200, 60, 26));
        zone.setOutlineColor(sf::Color(255, 200, 60, 90));
        zone.setOutlineThickness(2.f);
        window.draw(zone);

        sf::CircleShape tent(64.f);
        tent.setOrigin(64.f, 64.f);
        tent.setPosition(shopPos_);
        tent.setFillColor(sf::Color(200, 150, 40));
        tent.setOutlineColor(sf::Color(80, 50, 10));
        tent.setOutlineThickness(3.f);
        window.draw(tent);

        sf::CircleShape coin(16.f);
        coin.setOrigin(16.f, 16.f);
        coin.setPosition(shopPos_ + sf::Vector2f(0.f, -88.f));
        coin.setFillColor(sf::Color(255, 230, 90));
        coin.setOutlineColor(sf::Color(120, 90, 20));
        coin.setOutlineThickness(2.f);
        window.draw(coin);
    }

    if (selected_ != 0)
    {
        sf::CircleShape ring(14.f);
        ring.setOrigin(14.f, 14.f);
        ring.setPosition(selected_->Position());
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineColor(sf::Color(255, 220, 60));
        ring.setOutlineThickness(2.f);
        window.draw(ring);
    }

    sf::View worldView = window.getView();

    // ─── Командные кольца «свой/чужой» под каждым персонажем ───
    for (std::size_t i = 0; i < frameChars_.size(); ++i)
    {
        Character* c = frameChars_[i];
        if (c->IsDead()) continue;
        if (!IsInView(worldView, c->Position(), 64.f)) continue;

        bool ally = (c->OwnerId() == localPlayer_.Id());
        bool hero = (localPlayer_.GetHero() != 0 && c == localPlayer_.GetHero());

        if (!hero)   // у героя уже есть большое свечение DrawHeroGlow
            DrawTeamRing(window, c->Position(), 28.f,
                         oh::TeamColor(c->OwnerId()), ally);
    }

    for (std::size_t i = 0; i < frameChars_.size(); ++i)
    {
        Character* c = frameChars_[i];
        if (!IsInView(worldView, c->Position(), 64.f)) continue;
        c->Render(window);
    }

    for (std::size_t i = 0; i < projectiles_.Capacity(); ++i)
    {
        if (!projectiles_.IsAlive(i)) continue;
        if (!IsInView(worldView, projectiles_[i].Position(), 64.f)) continue;
        projectiles_[i].Render(window);
    }

    // ─── Индикатор targeting mode — рисуем В МИРЕ, до переключения на screen-view ───
    if (targetingMode_ != TargetingMode::None)
    {
        Hero* heroPtr = localPlayer_.GetHero();
        if (heroPtr != 0)
        {
            sf::Vector2f heroPos = heroPtr->Position();

            // Круг радиуса действия способности
            sf::CircleShape rangeCircle(pendingRange_);
            rangeCircle.setOrigin(pendingRange_, pendingRange_);
            rangeCircle.setPosition(heroPos);
            rangeCircle.setFillColor(sf::Color::Transparent);
            rangeCircle.setOutlineColor(sf::Color(255, 255, 100, 120));
            rangeCircle.setOutlineThickness(2.f);
            window.draw(rangeCircle);

            // Линия к курсору (в мировых координатах)
            sf::Vector2i mp = sf::Mouse::getPosition(window);
            sf::Vector2f mouseWorld = window.mapPixelToCoords(mp, window.getView());

            sf::Vertex line[2];
            line[0].position = heroPos;
            line[0].color = sf::Color(255, 255, 100, 200);
            line[1].position = mouseWorld;
            line[1].color = sf::Color(255, 255, 100, 200);
            window.draw(line, 2, sf::Lines);
        }
    }

    sf::Vector2u ws = window.getSize();
    sf::View screenView(sf::FloatRect(0.f, 0.f, (float)ws.x, (float)ws.y));

    window.setView(screenView);
	ui_.RenderTimer(window, elapsedTime_);
	if (showFps_) ui_.RenderFPS(window, fps_);

    if (!minimapBuilt_) RebuildMinimapTexture();
    RenderMinimap(window, worldView);
    ui_.Render(window);

    // Экран выбора героя (поверх всего)
    if (!heroPickDone_)
        ui_.RenderHeroPick(window);

    // ─── Панель героя: статы, опыт, золото ───
    Hero* heroPtr = localPlayer_.GetHero();
    if (heroPtr != 0 && !ui_.IsShopOpen())
    {
        HeroPanelInfo pi;
        pi.name   = heroPtr->Name();
        pi.color  = heroPtr->Color();
        pi.level  = heroPtr->Level();
        pi.hp     = heroPtr->HP();
        pi.maxHp  = heroPtr->MaxHP();
        pi.mp     = heroPtr->MP();
        pi.maxMp  = heroPtr->MaxMP();
        pi.xp     = heroPtr->XP();
        pi.xpNext = heroPtr->XPNext();
        pi.gold   = heroPtr->Gold();
        pi.str    = heroPtr->Str();
        pi.agi    = heroPtr->Agi();
        pi.intel  = heroPtr->Intel();
        pi.dmgMin = heroPtr->DamageMin();
        pi.dmgMax = heroPtr->DamageMax();
        pi.armor  = heroPtr->Armor();
        pi.moveSpeed = heroPtr->MoveSpeed();
        pi.attackSpeed = heroPtr->AttackSpeedValue();
        ui_.RenderHeroPanel(window, pi);
    }

    window.setView(worldView);
}

bool PlayableMap::IsInView(const sf::View& view, sf::Vector2f pos, float margin) const
{
    sf::Vector2f c = view.getCenter();
    sf::Vector2f s = view.getSize();
    float left   = c.x - s.x * 0.5f - margin;
    float right  = c.x + s.x * 0.5f + margin;
    float top    = c.y - s.y * 0.5f - margin;
    float bottom = c.y + s.y * 0.5f + margin;
    return pos.x >= left && pos.x <= right &&
           pos.y >= top  && pos.y <= bottom;
}

Character* PlayableMap::FindNearestEnemy(sf::Vector2f pos, float maxRange,
                                         const std::vector<Character*>& all)
{
    Character* best = 0;
    float bestDistSq = maxRange * maxRange;

    for (std::size_t i = 0; i < all.size(); ++i)
    {
        Character* c = all[i];
        if (c->OwnerId() == localPlayer_.Id()) continue;
        if (c->IsDead()) continue;

        sf::Vector2f d = c->Position() - pos;
        float dsq = d.x * d.x + d.y * d.y;
        if (dsq < bestDistSq)
        {
            bestDistSq = dsq;
            best = c;
        }
    }
    return best;
}

Character* PlayableMap::FindNearestEnemyFor(Character* self, float maxRange,
                                            const std::vector<Character*>& all)
{
    Character* best = 0;
    float bestSq = maxRange * maxRange;

    for (std::size_t i = 0; i < all.size(); ++i)
    {
        Character* c = all[i];
        if (c == self || c->IsDead()) continue;
        if (c->OwnerId() == self->OwnerId()) continue;

        sf::Vector2f d = c->Position() - self->Position();
        float dsq = d.x * d.x + d.y * d.y;
        if (dsq < bestSq) { bestSq = dsq; best = c; }
    }
    return best;
}