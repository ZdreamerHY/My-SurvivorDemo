#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <unordered_map>
#include <vector>
#include <components/Components.hpp>

// Baseline retained for reproducible comparison with the original 3x3 query.
class LegacySpatialGrid {
    int m_cols = 21;
    float m_cellSize = 200.f;
    std::unordered_map<int, std::vector<entt::entity>> m_cells;
    int hash(sf::Vector2f p) const {
        return static_cast<int>(std::floor(p.x / m_cellSize))
             + static_cast<int>(std::floor(p.y / m_cellSize)) * m_cols;
    }
public:
    void clear() { m_cells.clear(); }
    void insert(entt::registry& reg) {
        for (auto [e, enemy, t] : reg.view<EnemyTag, Transform>(entt::exclude<Dormant>).each())
            m_cells[hash(t.position)].push_back(e);
    }
    void searchNeighbors(sf::Vector2f p, std::vector<entt::entity>& result) const {
        result.clear();
        const int center = hash(p);
        for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) {
            auto it = m_cells.find(center + y * m_cols + x);
            if (it != m_cells.end()) result.insert(result.end(), it->second.begin(), it->second.end());
        }
    }
};

class SpatialGrid {
    float m_cellSize;
    float m_maxEnemyRadius = 0.f;
    std::unordered_map<std::uint64_t, std::vector<entt::entity>> m_cells;
    static std::uint64_t key(int x, int y) {
        return (std::uint64_t(static_cast<std::uint32_t>(x)) << 32)
             | static_cast<std::uint32_t>(y);
    }
    int cell(float value) const { return static_cast<int>(std::floor(value / m_cellSize)); }
public:
    SpatialGrid(sf::Vector2f /*worldSize*/, float cellSize) : m_cellSize(cellSize) {
        if (!(cellSize > 0.f) || !std::isfinite(cellSize))
            throw std::invalid_argument("cellSize must be finite and positive");
    }
    void clear() { m_cells.clear(); m_maxEnemyRadius = 0.f; }
    void insert(entt::registry& reg) {
        for (auto [e, enemy, t, c] : reg.view<EnemyTag, Transform, Collision>(entt::exclude<Dormant>).each()) {
            m_cells[key(cell(t.position.x), cell(t.position.y))].push_back(e);
            m_maxEnemyRadius = std::max(m_maxEnemyRadius, c.radius);
        }
    }
    void searchNeighbors(sf::Vector2f pos, std::vector<entt::entity>& result,
                         float projectileRadius = 16.f) const {
        result.clear();
        const float reach = projectileRadius + m_maxEnemyRadius;
        for (int y = cell(pos.y - reach); y <= cell(pos.y + reach); ++y) {
            for (int x = cell(pos.x - reach); x <= cell(pos.x + reach); ++x) {
                auto it = m_cells.find(key(x, y));
                if (it != m_cells.end()) result.insert(result.end(), it->second.begin(), it->second.end());
            }
        }
    }
};
