#include "OverHead.h"
#include "PlayableMap.h"

//Пример использования callback для телепорта на союзную башню/базу (когда сделаешь предмет/способность):
	// При активации способности:
//	game.SetMinimapClickCallback([this, &game](sf::Vector2f worldPos)
//{
//    // например, телепорт героя в worldPos или к ближайшей союзной башне
//    Hero* h = localPlayer.GetHero();
//    if (h) h->SetPosition(worldPos);
//    game.ClearMinimapClickCallback();
//});


int main()
{
    // Окно 1280x720 (16:9), чтобы view 1920x1080 не искажался
    const unsigned int WIN_W = 1280;
    const unsigned int WIN_H = 720;

    // View 1920x1080 (16:9)
	const float VIEW_W = 1280.f;
    const float VIEW_H = 720.f;

    // Ширина «краевой зоны» в пикселях экрана — насколько близко
    // нужно подвести мышь к краю, чтобы камера поехала.
    const float EDGE_PX = 30.f;

    // Скорость камеры в пикселях view-пространства в секунду.
    const float CAM_SPEED = 1000.f;

    // Размер карты в мировых пикселях (100x100 тайлов по 32 px)
    const float MAP_W = 128.f * (float)oh::TILE_SIZE;
	const float MAP_H = 128.f * (float)oh::TILE_SIZE;

    sf::RenderWindow window;
    window.create(sf::VideoMode(WIN_W, WIN_H),
                  "GAGAME — Arena of the Golden Sphere");


    PlayableMap game;

    sf::View view;
    view.reset(sf::FloatRect(0.f, 0.f, VIEW_W, VIEW_H));
    view.setCenter(game.HeroPosition());
    window.setView(view);

    sf::Clock clock;
	sf::Clock fpsClock;
    int frameCount = 0;
    float fps = 0.f;

	bool isFullscreen = false;

    while (window.isOpen())
    {
        
		float rawDt = clock.restart().asSeconds();
        frameCount++;
        if (fpsClock.getElapsedTime().asSeconds() >= 1.f)
        {
            float elapsed = fpsClock.restart().asSeconds();
            fps = (float)frameCount / elapsed;
            frameCount = 0;
        }

        float dt = rawDt;
        if (dt > 0.05f) dt = 0.05f;

        // ─── Краевой скролл камеры ───
		sf::Vector2f camDelta(0.f, 0.f);
		
		if (window.hasFocus())
		{
		    sf::Vector2i mp = sf::Mouse::getPosition(window);
		    sf::Vector2u ws = window.getSize();         // ← реальный размер окна
		    int winW = (int)ws.x;
		    int winH = (int)ws.y;
		
		    if (mp.x <  (int)EDGE_PX)        camDelta.x -= 1.f;
		    if (mp.x >  winW - (int)EDGE_PX) camDelta.x += 1.f;
		    if (mp.y <  (int)EDGE_PX)        camDelta.y -= 1.f;
		    if (mp.y >  winH - (int)EDGE_PX) camDelta.y += 1.f;
		
		    if (camDelta.x != 0.f && camDelta.y != 0.f)
		    {
		        camDelta.x *= 0.70710678f;
		        camDelta.y *= 0.70710678f;
		    }
		}

        if (camDelta.x != 0.f || camDelta.y != 0.f)
            view.move(camDelta * CAM_SPEED * dt);

        // ─── Ограничение камеры: за край можно выехать на пол-экрана ───
        // (базы в нижних углах карты больше не прячутся под UI)
        sf::Vector2f c = view.getCenter();
        sf::Vector2f half = view.getSize() / 2.f;
        if (c.x < half.x * 0.5f)          c.x = half.x * 0.5f;
        if (c.x > MAP_W - half.x * 0.5f)  c.x = MAP_W - half.x * 0.5f;
        if (c.y < half.y * 0.5f)          c.y = half.y * 0.5f;
        if (c.y > MAP_H - half.y * 0.5f)  c.y = MAP_H - half.y * 0.5f;
        view.setCenter(c);

        // View выставляем ДО Update — тогда mapPixelToCoords
        // в кликах мыши попадает в правильные мировые координаты
        window.setView(view);
		game.SetFps(fps);

        game.Update(dt, window);

		        if (game.ConsumeFullscreenRequest())
        {
            if (!isFullscreen)
            {
                sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
                window.create(desktop,
                              "GAGAME — Arena of the Golden Sphere",
                              sf::Style::Fullscreen);
                isFullscreen = true;
            }
            else
            {
                window.create(sf::VideoMode(WIN_W, WIN_H),
                              "GAGAME — Arena of the Golden Sphere",
                              sf::Style::Default);
                isFullscreen = false;
            }

            window.setView(view);
            game.RefreshUI(window);
        }

		//if (game.ConsumeCenterCameraRequest())
        //{
        //    view.setCenter(game.HeroPosition());
		//
        //    c = view.getCenter();
        //    half = view.getSize() / 2.f;
        //    if (c.x < half.x)          c.x = half.x;
        //    if (c.x > MAP_W - half.x)  c.x = MAP_W - half.x;
        //    if (c.y < half.y)          c.y = half.y;
        //    if (c.y > MAP_H - half.y)  c.y = MAP_H - half.y;
        //    view.setCenter(c);
		//
        //    window.setView(view);
        //}

		sf::Vector2f camTarget;
        bool hasCamTarget = game.ConsumeCameraTarget(camTarget);

        if (!hasCamTarget && game.ConsumeCenterCameraRequest())
        {
            camTarget = game.HeroPosition();
            hasCamTarget = true;
        }

        if (hasCamTarget)
        {
            view.setCenter(camTarget);

            c = view.getCenter();
            half = view.getSize() / 2.f;
            if (c.x < half.x * 0.5f)          c.x = half.x * 0.5f;
            if (c.x > MAP_W - half.x * 0.5f)  c.x = MAP_W - half.x * 0.5f;
            if (c.y < half.y * 0.5f)          c.y = half.y * 0.5f;
            if (c.y > MAP_H - half.y * 0.5f)  c.y = MAP_H - half.y * 0.5f;
            view.setCenter(c);

            window.setView(view);
        }

        window.clear(sf::Color(30, 30, 35));
        game.Render(window);
        window.display();
    }

    return 0;
}