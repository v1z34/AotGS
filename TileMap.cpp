#include "TileMap.h"
#include <queue>
#include <algorithm>
#include <cstdlib>

namespace
{
    struct PathNode
    {
        sf::Vector2i pos;
        float g;
        float h;
        float f;
        int   parentIdx;

        PathNode()
            : g(1000000000.f), h(0.f), f(1000000000.f), parentIdx(-1)
        {}
    };

    struct PQItem
    {
        int   nodeIdx;
        float f;
        PQItem(int i, float fv) : nodeIdx(i), f(fv) {}
    };

    struct PQCmp
    {
        bool operator()(const PQItem& a, const PQItem& b) const
        {
            return a.f > b.f;
        }
    };

    int GetOrCreateNode(std::vector<PathNode>& nodes,
                        std::vector<int>& indexOf,
                        sf::Vector2i p, unsigned int w)
    {
        int idx = p.y * (int)w + p.x;
        if (indexOf[idx] == -1)
        {
            indexOf[idx] = (int)nodes.size();
            PathNode n;
            n.pos = p;
            nodes.push_back(n);
        }
        return indexOf[idx];
    }

    sf::Color TileColor(int t)
    {
        switch (t)
        {
            case 1: return sf::Color(45, 45, 55);
            case 2: return sf::Color(165, 195, 230);
            case 3: return sf::Color(225, 165, 135);
            case 4: return sf::Color(165, 215, 165);
            case 5: return sf::Color(190, 165, 215);
            case 6: return sf::Color(235, 220, 165);
            case 7: return sf::Color(255, 210, 80);
            default: return sf::Color(205, 200, 190);
        }
    }
}

TileMap::TileMap(unsigned int width, unsigned int height)
    : width_(width), height_(height),
      tiles_(width * height, 0),
      va_dirty_(true) {}

void TileMap::SetTile(int x, int y, int type)
{
    if (x < 0 || y < 0) return;
    if (x >= (int)width_ || y >= (int)height_) return;
    int& cell = tiles_[y * (int)width_ + x];
    if (cell != type) { cell = type; va_dirty_ = true; }
}

int TileMap::GetTile(int x, int y) const
{
    if (x < 0 || y < 0) return -1;
    if (x >= (int)width_ || y >= (int)height_) return -1;
    return tiles_[y * (int)width_ + x];
}

void TileMap::SetWalkable(int x, int y, bool walkable)
{
    if (x < 0 || y < 0) return;
    if (x >= (int)width_ || y >= (int)height_) return;
    int& cell = tiles_[y * (int)width_ + x];
    if (!walkable) { if (cell != 1) { cell = 1; va_dirty_ = true; } }
    else if (cell == 1) { cell = 0; va_dirty_ = true; }
}

bool TileMap::IsWalkable(int x, int y) const
{
    int t = GetTile(x, y);
    return (t != -1 && t != 1);
}

sf::Vector2i TileMap::WorldToTile(sf::Vector2f world) const
{
    return sf::Vector2i(
        (int)(world.x / (float)oh::TILE_SIZE),
        (int)(world.y / (float)oh::TILE_SIZE));
}

sf::Vector2f TileMap::TileToWorldCenter(sf::Vector2i tile) const
{
    return sf::Vector2f(
        ((float)tile.x + 0.5f) * (float)oh::TILE_SIZE,
        ((float)tile.y + 0.5f) * (float)oh::TILE_SIZE);
}

sf::Vector2i TileMap::FindNearestWalkable(sf::Vector2i tile) const
{
    if (IsWalkable(tile.x, tile.y)) return tile;

    for (int r = 1; r <= 4; ++r)
    {
        for (int dy = -r; dy <= r; ++dy)
        {
            for (int dx = -r; dx <= r; ++dx)
            {
                if (std::abs(dx) != r && std::abs(dy) != r) continue;
                sf::Vector2i t(tile.x + dx, tile.y + dy);
                if (IsWalkable(t.x, t.y)) return t;
            }
        }
    }
    return tile;
}

std::vector<sf::Vector2i> TileMap::FindPath(sf::Vector2i start, sf::Vector2i goal) const
{
    if (!IsWalkable(start.x, start.y)) return std::vector<sf::Vector2i>();
    if (!IsWalkable(goal.x, goal.y))   return std::vector<sf::Vector2i>();

    if (start == goal)
    {
        std::vector<sf::Vector2i> only;
        only.push_back(start);
        return only;
    }

    if (HasLineOfSight(start, goal))
    {
        std::vector<sf::Vector2i> direct;
        direct.push_back(start);
        direct.push_back(goal);
        return direct;
    }

    const int total = (int)(width_ * height_);
    std::vector<PathNode> nodes;
    nodes.reserve((std::size_t)total);
    std::vector<int>  indexOf((std::size_t)total, -1);
    std::vector<char> closed((std::size_t)total, 0);

    auto heuristic = [&](sf::Vector2i p) -> float
    {
        int ddx = std::abs(goal.x - p.x);
        int ddy = std::abs(goal.y - p.y);
        int mn = std::min(ddx, ddy);
        int mx = std::max(ddx, ddy);
        return 1.414f * (float)mn + (float)(mx - mn);
    };

    std::priority_queue<PQItem, std::vector<PQItem>, PQCmp> open;

    int startIdx = GetOrCreateNode(nodes, indexOf, start, width_);
    nodes[startIdx].g = 0.f;
    nodes[startIdx].h = heuristic(start);
    nodes[startIdx].f = nodes[startIdx].h;
    open.push(PQItem(startIdx, nodes[startIdx].f));

    const int   dx[8]   = { 0, 1, 0, -1,  1,  1, -1, -1 };
    const int   dy[8]   = { -1, 0, 1,  0, -1,  1,  1, -1 };
    const float cost[8] = { 1.f, 1.f, 1.f, 1.f, 1.414f, 1.414f, 1.414f, 1.414f };

    while (!open.empty())
    {
        PQItem item = open.top();
        open.pop();

        const PathNode& current = nodes[item.nodeIdx];
        if (item.f > current.f + 0.001f) continue;

        int curFlat = current.pos.y * (int)width_ + current.pos.x;
        if (closed[curFlat]) continue;
        closed[curFlat] = 1;

        if (current.pos == goal)
        {
            std::vector<sf::Vector2i> path;
            int idx = item.nodeIdx;
            while (idx != -1)
            {
                path.push_back(nodes[idx].pos);
                idx = nodes[idx].parentIdx;
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        for (int i = 0; i < 8; ++i)
        {
            sf::Vector2i nb(current.pos.x + dx[i], current.pos.y + dy[i]);
            if (!IsWalkable(nb.x, nb.y)) continue;

            if (i >= 4)
            {
                if (!IsWalkable(current.pos.x + dx[i], current.pos.y)) continue;
                if (!IsWalkable(current.pos.x, current.pos.y + dy[i])) continue;
            }

            int nbFlat = nb.y * (int)width_ + nb.x;
            if (closed[nbFlat]) continue;

            int nbIdx = GetOrCreateNode(nodes, indexOf, nb, width_);
            float newG = current.g + cost[i];
            if (newG < nodes[nbIdx].g)
            {
                nodes[nbIdx].g = newG;
                nodes[nbIdx].h = heuristic(nb);
                nodes[nbIdx].f = nodes[nbIdx].g + nodes[nbIdx].h;
                nodes[nbIdx].parentIdx = item.nodeIdx;
                open.push(PQItem(nbIdx, nodes[nbIdx].f));
            }
        }
    }
    return std::vector<sf::Vector2i>();
}

std::vector<sf::Vector2f> TileMap::SmoothPath(const std::vector<sf::Vector2i>& tilePath) const
{
    std::vector<sf::Vector2f> result;
    if (tilePath.empty()) return result;

    result.push_back(TileToWorldCenter(tilePath[0]));

    if (tilePath.size() == 2)
    {
        result.push_back(TileToWorldCenter(tilePath[1]));
        return result;
    }

    const std::size_t MAX_LOOKAHEAD = 24;

    std::size_t i = 0;
    while (i + 1 < tilePath.size())
    {
        std::size_t farthest = i + 1;
        std::size_t maxJ = i + MAX_LOOKAHEAD;
        if (maxJ > tilePath.size() - 1) maxJ = tilePath.size() - 1;

        std::size_t j = i + 2;
        while (j <= maxJ)
        {
            if (HasLineOfSight(tilePath[i], tilePath[j]))
                farthest = j;
            ++j;
        }
        result.push_back(TileToWorldCenter(tilePath[farthest]));
        i = farthest;
    }
    return result;
}

bool TileMap::HasLineOfSight(sf::Vector2i from, sf::Vector2i to) const
{
    int x0 = from.x, y0 = from.y;
    int x1 = to.x, y1 = to.y;

    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    while (true)
    {
        if (!IsWalkable(x0, y0)) return false;
        if (x0 == x1 && y0 == y1) return true;

        int e2 = 2 * err;
        int nx = x0, ny = y0;
        bool movedX = false, movedY = false;

        if (e2 > -dy) { err -= dy; nx += sx; movedX = true; }
        if (e2 <  dx) { err += dx; ny += sy; movedY = true; }

        if (movedX && movedY)
        {
            if (!IsWalkable(nx, y0)) return false;
            if (!IsWalkable(x0, ny)) return false;
        }

        x0 = nx;
        y0 = ny;
    }
}

void TileMap::RebuildVA() const
{
    va_ = sf::VertexArray(sf::Quads, width_ * height_ * 4);
    const float inset = 1.f;

    for (unsigned int y = 0; y < height_; ++y)
    {
        for (unsigned int x = 0; x < width_; ++x)
        {
            sf::Vertex* q = &va_[(y * width_ + x) * 4];
            float px = (float)(x * oh::TILE_SIZE);
            float py = (float)(y * oh::TILE_SIZE);

            sf::Color c = TileColor(tiles_[y * width_ + x]);

            q[0].position = sf::Vector2f(px + inset, py + inset);
            q[1].position = sf::Vector2f(px + (float)oh::TILE_SIZE - inset, py + inset);
            q[2].position = sf::Vector2f(px + (float)oh::TILE_SIZE - inset, py + (float)oh::TILE_SIZE - inset);
            q[3].position = sf::Vector2f(px + inset, py + (float)oh::TILE_SIZE - inset);
            q[0].color = c; q[1].color = c; q[2].color = c; q[3].color = c;
        }
    }
    va_dirty_ = false;
}

void TileMap::Render(sf::RenderTarget& target) const
{
    if (va_dirty_ || va_.getVertexCount() == 0)
        RebuildVA();

    sf::View v = target.getView();
    sf::Vector2f c = v.getCenter();
    sf::Vector2f s = v.getSize();
    float top    = c.y - s.y * 0.5f;
    float bottom = c.y + s.y * 0.5f;

    int y0 = (int)(top / (float)oh::TILE_SIZE) - 1;
    int y1 = (int)(bottom / (float)oh::TILE_SIZE) + 1;
    if (y0 < 0) y0 = 0;
    if (y1 >= (int)height_) y1 = (int)height_ - 1;
    if (y0 > y1) return;

    int start = y0 * (int)width_ * 4;
    int count = (y1 - y0 + 1) * (int)width_ * 4;
    target.draw(&va_[start], (std::size_t)count, sf::Quads);
}