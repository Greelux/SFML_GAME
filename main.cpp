#include <SFML/Graphics.hpp>
#include <cmath>
#include <array>
#include <string>
#include <algorithm>
#include <cstdint> 

using namespace sf;
using std::uint8_t;

namespace rc {
    constexpr int SCREEN_W = 1440;
    constexpr int SCREEN_H = 1024;

    constexpr float FOV = 60.0f * 3.14159265f / 180.0f;
    constexpr float HALF_FOV = FOV / 2.0f;

    constexpr float MOVE_SPEED = 3.0f;
    constexpr float STRAFE_SPEED = 3.0f;
    constexpr float ROT_SPEED = 2.2f;

    constexpr int MAP_W = 16;
    constexpr int MAP_H = 16;

    static const std::array<std::string, MAP_H> MAP = {
        "1111111111111111",
        "1000000000000001",
        "1011011111101101",
        "1001000000000101",
        "1011110111110105",
        "1000010100010101",
        "1111010101010101",
        "1000010001010001",
        "1011111101011101",
        "1010000001000105",
        "1010111111010101",
        "1010100000010101",
        "1010110111010101",
        "1000000100000001",
        "1011111111111101",
        "1111111111111111"
    };

    inline bool isWall(int mx, int my) {
        if (mx < 0 || my < 0 || mx >= MAP_W || my >= MAP_H) return true;
		return MAP[my][mx] == '1'; // 1 - стены, 0  - пустота, 5 в процессе реализации выход(победа)
    }
    inline bool isGoal(int mx, int my) {
        if (mx < 0 || my < 0 || mx >= MAP_W || my >= MAP_H) return false;
        return MAP[my][mx] == '5'; // финиш
    }
}

struct Player {
    sf::Vector2f pos{ 1.5f, 1.5f };
    float ang = 0.0f;
};

inline sf::Vector2f mul(const sf::Vector2f& v, float s) { return sf::Vector2f(v.x * s, v.y * s); }
inline sf::Vector2f add(const sf::Vector2f& a, const sf::Vector2f& b) { return sf::Vector2f(a.x + b.x, a.y + b.y); }
inline sf::Vector2f sub(const sf::Vector2f& a, const sf::Vector2f& b) { return sf::Vector2f(a.x - b.x, a.y - b.y); }

int main() {
    using namespace rc;

    sf::RenderWindow window(sf::VideoMode::getDesktopMode(), "(SFML)");
    window.setVerticalSyncEnabled(true);
    window.setFramerateLimit(120);

    Player player;
    sf::Clock clock;
    bool won = false;
    
    sf::RectangleShape col(sf::Vector2f(1.f, 1.f));

    // Потолок, пол
    sf::RectangleShape top(sf::Vector2f((float)SCREEN_W, (float)SCREEN_H / 2.f));
    top.setPosition(sf::Vector2f(0.f, 0.f));
    top.setFillColor(sf::Color(35, 38, 47)); // тёмный потолок

    sf::RectangleShape bottom(sf::Vector2f((float)SCREEN_W, (float)SCREEN_H / 2.f));
    bottom.setPosition(sf::Vector2f(0.f, (float)SCREEN_H / 2.f));
    bottom.setFillColor(sf::Color(60, 56, 46)); // тёмный пол


    // ПРицел
    sf::RectangleShape crossH(sf::Vector2f(16.f, 1.f));
    sf::RectangleShape crossV(sf::Vector2f(1.f, 16.f));
    crossH.setFillColor(sf::Color(200, 200, 200));
    crossV.setFillColor(sf::Color(200, 200, 200));
    crossH.setOrigin(sf::Vector2f(8.f, 0.5f));   // центрируем по середине
    crossV.setOrigin(sf::Vector2f(0.5f, 8.f));

    auto updateCross = [&]() {
        sf::Vector2f c(static_cast<float>(SCREEN_W) / 2.f, static_cast<float>(SCREEN_H) / 2.f);
        crossH.setPosition(c);
        crossV.setPosition(c);
        };
    updateCross();   // сразу выставляем прицел в центр

    auto handleInput = [&](float dt) {
        const float moveStep = MOVE_SPEED * dt;
        const float strafeStep = STRAFE_SPEED * dt;
        const float rotStep = ROT_SPEED * dt;

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
            player.ang -= rotStep;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
            player.ang += rotStep;

        if (player.ang < -3.14159265f) player.ang += 6.2831853f;
        if (player.ang > 3.14159265f) player.ang -= 6.2831853f;

        sf::Vector2f forward(std::cos(player.ang), std::sin(player.ang));
        sf::Vector2f right(-std::sin(player.ang), std::cos(player.ang));

        sf::Vector2f delta(0.f, 0.f);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) delta = add(delta, mul(forward, moveStep));
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) delta = sub(delta, mul(forward, moveStep));
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) delta = add(delta, mul(right, strafeStep));
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) delta = sub(delta, mul(right, strafeStep));

        sf::Vector2f tryPos = player.pos;
        sf::Vector2f tryPosX = add(tryPos, sf::Vector2f(delta.x, 0.f));
        if (!isWall((int)std::floor(tryPosX.x), (int)std::floor(tryPosX.y))) tryPos.x = tryPosX.x;

        sf::Vector2f tryPosY = add(tryPos, sf::Vector2f(0.f, delta.y));
        if (!isWall((int)std::floor(tryPosY.x), (int)std::floor(tryPosY.y))) tryPos.y = tryPosY.y;

        player.pos = tryPos;

        int cx = (int)std::floor(player.pos.x);
        int cy = (int)std::floor(player.pos.y);
        if (isGoal(cx, cy)) won = true;
        };

    auto castAndRender = [&]() {
        window.clear(sf::Color(10, 10, 14));   //чистим тёмным цветом

        // Потолок, пол
        window.draw(top);
        window.draw(bottom);

        sf::RectangleShape diag(sf::Vector2f(80.f, 40.f));
        diag.setOrigin(sf::Vector2f(40.f, 20.f));
        diag.setPosition(sf::Vector2f((float)rc::SCREEN_W / 2.f, (float)rc::SCREEN_H / 2.f));
        diag.setFillColor(sf::Color(0, 180, 120, 160));
        window.draw(diag);


        for (int x = 0; x < SCREEN_W; ++x) {
            float camX = (2.0f * x / static_cast<float>(SCREEN_W)) - 1.0f;
            float rayAngle = player.ang + std::atan(camX * std::tan(HALF_FOV));
            float rayDirX = std::cos(rayAngle);
            float rayDirY = std::sin(rayAngle);

            int mapX = (int)std::floor(player.pos.x);
            int mapY = (int)std::floor(player.pos.y);

            float sideDistX;
            float sideDistY;

            float deltaDistX = (rayDirX == 0) ? 1e30f : std::fabs(1.0f / rayDirX);
            float deltaDistY = (rayDirY == 0) ? 1e30f : std::fabs(1.0f / rayDirY);
            int stepX;
            int stepY;

            if (rayDirX < 0) { stepX = -1; sideDistX = (player.pos.x - mapX) * deltaDistX; }
            else { stepX = 1; sideDistX = (mapX + 1.0f - player.pos.x) * deltaDistX; }
            if (rayDirY < 0) { stepY = -1; sideDistY = (player.pos.y - mapY) * deltaDistY; }
            else { stepY = 1; sideDistY = (mapY + 1.0f - player.pos.y) * deltaDistY; }

            bool hit = false;
            int side = 0;

            for (int i = 0; i < 1024; ++i) {
                if (sideDistX < sideDistY) {
                    sideDistX += deltaDistX; mapX += stepX; side = 0;
                }
                else {
                    sideDistY += deltaDistY; mapY += stepY; side = 1;
                }
                if (isWall(mapX, mapY)) { hit = true; break; }
            }
            if (!hit) continue;

            float perpWallDist = (side == 0) ? (sideDistX - deltaDistX) : (sideDistY - deltaDistY);
            if (perpWallDist < 1e-3f) perpWallDist = 1e-3f;

            float lineHeight = static_cast<float>(SCREEN_H) / perpWallDist;

            int drawStart = (int)(SCREEN_H / 2 - lineHeight / 2);
            int drawEnd = (int)(SCREEN_H / 2 + lineHeight / 2);
            if (drawStart < 0) drawStart = 0;
            if (drawEnd >= SCREEN_H) drawEnd = SCREEN_H - 1;

            float shade = 1.0f / (1.0f + 0.06f * perpWallDist * perpWallDist);
            if (side == 1) shade *= 0.75f;

            const std::uint8_t baseR = 220, baseG = 210, baseB = 200;
            sf::Color colWall(
                (uint8_t)std::clamp<int>((int)(baseR * shade), 0, 255),
                (uint8_t)std::clamp<int>((int)(baseG * shade), 0, 255),
                (uint8_t)std::clamp<int>((int)(baseB * shade), 0, 255)
            );

            col.setSize(sf::Vector2f(1.f, static_cast<float>(drawEnd - drawStart + 1)));
            col.setPosition(sf::Vector2f(static_cast<float>(x), static_cast<float>(drawStart)));
            col.setFillColor(colWall);
            window.draw(col);
        }

        // Минимапа
        const int CELL = 10;
        sf::RectangleShape cellShape(sf::Vector2f((float)CELL - 1.f, (float)CELL - 1.f));
        for (int my = 0; my < MAP_H; ++my) {
            for (int mx = 0; mx < MAP_W; ++mx) {
                bool wall = isWall(mx, my);
                cellShape.setPosition(sf::Vector2f((float)mx * CELL + 8.f, (float)my * CELL + 8.f));
                cellShape.setFillColor(wall ? sf::Color(40, 40, 40) : sf::Color(150, 150, 150));
                window.draw(cellShape);
            }
        }

        sf::CircleShape pDot(3.f);
        pDot.setOrigin(sf::Vector2f(3.f, 3.f));
        pDot.setPosition(sf::Vector2f(player.pos.x * CELL + 8.f, player.pos.y * CELL + 8.f));
        pDot.setFillColor(sf::Color::Red);
        window.draw(pDot);

        // Линия направления на миникарте — узкий прямоугольник
        sf::RectangleShape dir(sf::Vector2f(10.f, 1.f));
        dir.setOrigin(sf::Vector2f(0.f, 0.5f));
        dir.setPosition(sf::Vector2f(player.pos.x * CELL + 8.f, player.pos.y * CELL + 8.f));
        dir.setRotation(sf::degrees(player.ang * 180.f / 3.14159265f));
        dir.setFillColor(sf::Color::Red);
        window.draw(dir);

        // Крестик
        window.draw(crossH);
        window.draw(crossV);

        window.display();
        };

        while (window.isOpen()) {
            while (const std::optional event = window.pollEvent()) {
                if (event->is<sf::Event::Closed>()) window.close();
            }

            // 2) логика
            float dt = clock.restart().asSeconds();
            handleInput(dt);

            // 3) рендер
            castAndRender();
        }

    float dt = clock.restart().asSeconds();
    handleInput(dt);
    castAndRender();
}
