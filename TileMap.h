#pragma once
#include "OverHead.h"
#pragma execution_character_set("utf-8")

class TileMap
{
public:
    TileMap(unsigned int width, unsigned int height);
	sf::Vector2i FindNearestWalkable(sf::Vector2i tile) const;
    unsigned int Width()    const { return width_; }
    unsigned int Height()   const { return height_; }
    unsigned int TileSize() const { return oh::TILE_SIZE; }

    void SetTile(int x, int y, int type);
    int  GetTile(int x, int y) const;

    void SetWalkable(int x, int y, bool walkable);
    bool IsWalkable(int x, int y) const;

    sf::Vector2i WorldToTile(sf::Vector2f world) const;
    sf::Vector2f TileToWorldCenter(sf::Vector2i tile) const;

    std::vector<sf::Vector2i> FindPath(sf::Vector2i start, sf::Vector2i goal) const;
    bool HasLineOfSight(sf::Vector2i from, sf::Vector2i to) const;
    std::vector<sf::Vector2f> SmoothPath(const std::vector<sf::Vector2i>& tilePath) const;

    void Render(sf::RenderTarget& target) const;

private:
    unsigned int width_;
    unsigned int height_;
    std::vector<int> tiles_;

    mutable sf::VertexArray va_;
    mutable bool va_dirty_;

    void RebuildVA() const;
};