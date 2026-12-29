#include "PlayableMap.h"
#include "HeroFactory.h"
#include <algorithm>

PlayableMap::PlayableMap()
    : map_(128, 128),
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
      elapsedTime_(0.f)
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

	HeroBlueprint bp = HeroFactory::MakePyzhunets();
	Hero& hero = localPlayer_.CreateHero(bp, map_.TileToWorldCenter(sf::Vector2i(18, 62)));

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

    selected_ = &hero;
    ui_.Init((unsigned int)hero.AbilityCount());
    ui_.SetAbilities(hero.Abilities());

        std::vector<Item> items;
    Item it1; it1.name = L"Деревянный щит";     it1.description = L"+2 к защите.";
              it1.iconLetter = 'S'; it1.iconColor = sf::Color(150,110,70);  it1.stack = 1; items.push_back(it1);
    Item it2; it2.name = L"Перчатки скорости";  it2.description = L"+10% к скорости атаки.";
              it2.iconLetter = 'G'; it2.iconColor = sf::Color(180,160,60);  it2.stack = 1; items.push_back(it2);
    Item it3; it3.name = L"Стальной клинок";    it3.description = L"+15 к урону.";
              it3.iconLetter = 'W'; it3.iconColor = sf::Color(160,170,180); it3.stack = 1; items.push_back(it3);
    while (items.size() < 9) items.push_back(Item());
    ui_.SetItems(items);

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
        { &redTeam_,    34, 34, 58, 58, sf::Color(220, 70, 70),  L"Коготун", L"Джумбо" },
        { &greenTeam_,  93, 34, 70, 58, sf::Color(80, 200, 90),  L"Зиферд",  L"Галтус" },
        { &blueTeam_,   34, 93, 58, 70, sf::Color(80, 130, 230), L"Скелар",  L"Падший" },
        { &yellowTeam_, 93, 93, 70, 70, sf::Color(235, 200, 70), L"Марбок",  L"Шотран" }
    };

    for (int i = 0; i < 4; ++i)
    {
        Camp& c = camps[i];
        sf::Vector2f spawnPos = map_.TileToWorldCenter(sf::Vector2i(c.spawnX, c.spawnY));
        sf::Vector2f meetPos  = map_.TileToWorldCenter(sf::Vector2i(c.meetX, c.meetY));

        sf::Vector2f dir = oh::Normalize(meetPos - spawnPos);
        sf::Vector2f perp(-dir.y, dir.x);

        // 3 ближних впереди/по фронту
        sf::Vector2f meleePos[3] = {
            spawnPos + dir * 48.f,
            spawnPos + dir * 24.f - perp * 24.f,
            spawnPos + dir * 24.f + perp * 24.f
        };

        for (int m = 0; m < 3; ++m)
        {
            sf::Vector2i tile = map_.FindNearestWalkable(map_.WorldToTile(meleePos[m]));
            sf::Vector2f pos = map_.TileToWorldCenter(tile);

            Unit& u = c.team->CreateCreep(
                pos, c.color, sf::String(c.meleeName),
                400, 17, 21, 1.8f, 90.f, false, 280.f, 0.f);

            std::vector<sf::Vector2i> tp = map_.FindPath(
                tile, map_.FindNearestWalkable(sf::Vector2i(c.meetX, c.meetY)));
            if (!tp.empty())
            {
                std::vector<sf::Vector2f> sm = map_.SmoothPath(tp);
                if (!sm.empty()) { sm[0] = pos; u.SetPath(sm); }
            }
        }

        // 1 дальний — позади ближних
        sf::Vector2f rangedPos = spawnPos - dir * 36.f;
        sf::Vector2i rTile = map_.FindNearestWalkable(map_.WorldToTile(rangedPos));
        sf::Vector2f rPos = map_.TileToWorldCenter(rTile);

        sf::Color rangedColor(c.color.r, c.color.g, c.color.b); // можно чуть светлее
        rangedColor.r = (sf::Uint8)std::min(255, (int)rangedColor.r + 40);
        rangedColor.g = (sf::Uint8)std::min(255, (int)rangedColor.g + 40);
        rangedColor.b = (sf::Uint8)std::min(255, (int)rangedColor.b + 40);

        Unit& ru = c.team->CreateCreep(
            rPos, rangedColor, sf::String(c.rangedName),
            250, 25, 31, 2.0f, 500.f, true, 280.f, 750.f);

        std::vector<sf::Vector2i> rtp = map_.FindPath(
            rTile, map_.FindNearestWalkable(sf::Vector2i(c.meetX, c.meetY)));
        if (!rtp.empty())
        {
            std::vector<sf::Vector2f> sm = map_.SmoothPath(rtp);
            if (!sm.empty()) { sm[0] = rPos; ru.SetPath(sm); }
        }
    }
}

void PlayableMap::ResolveCollisions()
{
    std::vector<Character*> all = AllCharacters();
    const float minDist = 24.f; // 12 + 12 радиусы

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

    Player* teams[6] = {
        &localPlayer_, &enemyPlayer_,
        &redTeam_, &greenTeam_,
        &yellowTeam_, &blueTeam_
    };

    for (int t = 0; t < 6; ++t)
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
                            for (std::size_t i = 0; i < all.size(); ++i)
                            {
                                Character* c = all[i];
                                if (c->OwnerId() == localPlayer_.Id()) continue;
                                if (c->IsDead()) continue;
                                if (oh::Length(c->Position() - heroPtr->Position()) <= ab.radius)
                                {
                                    c->TakeDamage(ab.damage);
                                    c->ApplySlow(ab.slowPercent, ab.slowDuration);
                                }
                            }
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
    if (button != sf::Mouse::Right) return false;

    sf::FloatRect r = GetMinimapRect(window);
    sf::Vector2f mp((float)mousePx.x, (float)mousePx.y);

    if (!r.contains(mp)) return false;

    float fx = (mp.x - r.left) / r.width;
    float fy = (mp.y - r.top)  / r.height;

    float mapPxW = (float)map_.Width()  * (float)oh::TILE_SIZE;
    float mapPxH = (float)map_.Height() * (float)oh::TILE_SIZE;

    sf::Vector2f worldPos(fx * mapPxW, fy * mapPxH);
    sf::Vector2i tile = map_.FindNearestWalkable(map_.WorldToTile(worldPos));
    worldPos = map_.TileToWorldCenter(tile);

    HandleClick(sf::Mouse::Right, worldPos);
    return true;
}

void PlayableMap::Update(float dt, sf::RenderWindow& window)
{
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

            if (ui_.TryClick(mp, e.mouseButton.button))
                continue;

            if (HandleMinimapClick(mp, e.mouseButton.button, window))
                continue;

            sf::Vector2f worldPos = window.mapPixelToCoords(mp);
            HandleClick(e.mouseButton.button, worldPos);
        }
        else if (e.type == sf::Event::KeyPressed)
        {
            if (ui_.TryHotkey(e.key.code))
                continue;
        }
    }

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
                    // Self / None — кастуем сразу
                    Character* target = heroPtr->Target();
                    if (target == 0 || target->IsDead())
                        target = FindNearestEnemy(heroPtr->Position(), ab.range);
                    sf::Vector2f tpos = target ? target->Position() : heroPtr->Position();
                    heroPtr->TryCast(castIdx, tpos, target);
                }
            }
        }
    }

    // Персонажи: тикают кулдауны, двигаются, стреляют
    std::vector<Character*> all = AllCharacters();
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        Character* c = all[i];
        c->Update(dt, map_);

        std::vector<Projectile> spawned = c->TakePendingProjectiles();
        for (std::size_t j = 0; j < spawned.size(); ++j)
            projectiles_.push_back(spawned[j]);
    }

    for (std::size_t i = 0; i < projectiles_.size(); ++i)
        projectiles_[i].Update(dt);

    std::vector<Projectile> alive;
    alive.reserve(projectiles_.size());
    for (std::size_t i = 0; i < projectiles_.size(); ++i)
        if (projectiles_[i].IsAlive()) alive.push_back(projectiles_[i]);
    projectiles_.swap(alive);

	CleanupDeadUnits();

    if (selected_ != 0 && selected_->IsDead())
        selected_ = 0;

    // Синхронизация: UI = зеркало Hero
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

    ui_.Update(dt, window);

    // ─── Спавн крипов ───
    const float FIRST_SPAWN_DELAY = 5.f;    // для теста; потом поменяешь на 90.f
    const float SPAWN_INTERVAL    = 30.f;

    elapsedTime_ += dt;
    if (elapsedTime_ >= FIRST_SPAWN_DELAY && spawnTimer_ <= 0.f)
    {
        SpawnCreeps();
        spawnTimer_ = SPAWN_INTERVAL;
    }
    if (spawnTimer_ > 0.f) spawnTimer_ -= dt;

    ResolveCollisions();
    UpdateCreepAI();
}

void PlayableMap::CleanupDeadUnits()
{
    Player* teams[6] = {
        &localPlayer_, &enemyPlayer_,
        &redTeam_, &greenTeam_,
        &yellowTeam_, &blueTeam_
    };

    std::vector<Unit*> toRemove;
    for (int t = 0; t < 6; ++t)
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
    std::vector<Projectile> kept;
    kept.reserve(projectiles_.size());
    for (std::size_t i = 0; i < projectiles_.size(); ++i)
    {
        bool hit = false;
        for (std::size_t j = 0; j < toRemove.size(); ++j)
        {
            if (projectiles_[i].Targets(toRemove[j]))
            {
                hit = true;
                break;
            }
        }
        if (!hit) kept.push_back(projectiles_[i]);
    }
    projectiles_.swap(kept);

    // Удаляем самих крипов из векторов
    for (int t = 0; t < 6; ++t)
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

Character* PlayableMap::FindNearestEnemyFor(Character* self, float maxRange)
{
    Character* best = 0;
    float bestSq = maxRange * maxRange;

    std::vector<Character*> all = AllCharacters();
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

void PlayableMap::UpdateCreepAI()
{
    std::vector<Character*> all = AllCharacters();
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        Character* c = all[i];
        if (c->IsDead()) continue;
        if (c->OwnerId() < 2) continue; // только крипы (id 2..5)

        Character* enemy = FindNearestEnemyFor(c, 550.f);
        if (enemy != 0)
        {
            c->SetTarget(enemy);

            // Если враг вне радиуса атаки и крип стоит — строим путь к врагу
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

    std::vector<Character*> all = AllCharacters();
    for (std::size_t i = 0; i < all.size(); ++i)
    {
        sf::Vector2f pos = all[i]->Position();
        float mx = r.left + (pos.x / mapPxW) * r.width;
        float my = r.top  + (pos.y / mapPxH) * r.height;

        sf::CircleShape dot(3.f);
        dot.setOrigin(3.f, 3.f);
        dot.setPosition(mx, my);

        if (all[i]->OwnerId() == localPlayer_.Id())
            dot.setFillColor(sf::Color(80, 180, 255));
        else
            dot.setFillColor(sf::Color(255, 80, 80));

        if (all[i] == selected_)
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
}

void PlayableMap::Render(sf::RenderWindow& window)
{
    map_.Render(window);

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

    std::vector<Character*> all = AllCharacters();
    for (std::size_t i = 0; i < all.size(); ++i) all[i]->Render(window);

        for (std::size_t i = 0; i < projectiles_.size(); ++i)
        projectiles_[i].Render(window);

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

    sf::View worldView = window.getView();
    sf::Vector2u ws = window.getSize();
    sf::View screenView(sf::FloatRect(0.f, 0.f, (float)ws.x, (float)ws.y));
    window.setView(screenView);

    if (!minimapBuilt_) RebuildMinimapTexture();
    RenderMinimap(window, worldView);
    ui_.Render(window);

    window.setView(worldView);
}

Character* PlayableMap::FindNearestEnemy(sf::Vector2f pos, float maxRange)
{
    Character* best = 0;
    float bestDistSq = maxRange * maxRange;

    std::vector<Character*> all = AllCharacters();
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