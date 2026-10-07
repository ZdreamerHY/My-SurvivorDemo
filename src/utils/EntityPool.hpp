#pragma once
#include <array>
#include <limits>
#include <stdexcept>
#include <vector>
#include <components/Components.hpp>

enum class PoolKind { Enemy, Projectile };
struct PoolMember { PoolKind kind; bool active = true; };

// EnTT reuses sparse-set storage; this pool also retains entities and components.
class EntityPool {
public:
    struct Stats { std::size_t created = 0, reused = 0, released = 0, discarded = 0; };
private:
    entt::registry& m_reg;
    std::array<std::vector<entt::entity>, 2> m_free;
    std::array<std::size_t, 2> m_limits;
    std::uint32_t m_nextNetId = 10000;
    Stats m_stats;
    entt::entity acquire(PoolKind kind, const sf::Texture& texture) {
        if (m_nextNetId == std::numeric_limits<std::uint32_t>::max())
            throw std::overflow_error("network entity IDs exhausted");
        auto& free = m_free[static_cast<std::size_t>(kind)];
        entt::entity e;
        if (free.empty()) {
            e = m_reg.create();
            m_reg.emplace<PoolMember>(e, kind, true);
            m_reg.emplace<Transform>(e);
            m_reg.emplace<Velocity>(e);
            m_reg.emplace<Collision>(e, 16.f);
            m_reg.emplace<Renderable>(e, texture);
            if (kind == PoolKind::Enemy) {
                m_reg.emplace<EnemyTag>(e);
                m_reg.emplace<Health>(e, 100, 100, true);
            } else m_reg.emplace<Projectile>(e, 0, 0.f);
            ++m_stats.created;
        } else {
            e = free.back(); free.pop_back();
            m_reg.remove<Dormant>(e);
            m_reg.get<PoolMember>(e).active = true;
            ++m_stats.reused;
        }
        m_reg.get<Transform>(e) = Transform{};
        m_reg.get<Velocity>(e) = Velocity{};
        m_reg.get<Collision>(e) = Collision{16.f};
        m_reg.emplace_or_replace<NetworkId>(e, m_nextNetId++);
        auto& sprite = m_reg.get<Renderable>(e).sprite;
        sprite = sf::Sprite(texture);
        const auto size = sprite.getLocalBounds().size;
        sprite.setOrigin(size / 2.f);
        sprite.setScale({48.f / size.x, 48.f / size.y});
        return e;
    }
public:
    explicit EntityPool(entt::registry& reg, std::size_t enemyLimit = 512,
                        std::size_t projectileLimit = 1024)
        : m_reg(reg), m_limits{enemyLimit, projectileLimit} {
        m_free[0].reserve(enemyLimit); m_free[1].reserve(projectileLimit);
    }
    EntityPool(const EntityPool&) = delete;
    EntityPool& operator=(const EntityPool&) = delete;
    entt::entity acquireEnemy(sf::Vector2f pos, const sf::Texture& texture) {
        auto e = acquire(PoolKind::Enemy, texture);
        m_reg.get<Transform>(e) = Transform{pos, pos};
        m_reg.get<Velocity>(e) = Velocity{{0.f, 0.f}, 50.f};
        m_reg.get<Health>(e) = Health{100, 100, true};
        m_reg.get<EnemyTag>(e) = EnemyTag{};
        return e;
    }
    entt::entity acquireProjectile(sf::Vector2f pos, sf::Vector2f dir, int damage,
                                   const sf::Texture& texture) {
        auto e = acquire(PoolKind::Projectile, texture);
        m_reg.get<Transform>(e) = Transform{pos, pos};
        m_reg.get<Velocity>(e) = Velocity{dir, 2000.f};
        m_reg.get<Projectile>(e) = Projectile{damage, 3.f};
        return e;
    }
    bool release(entt::entity e) {
        if (!m_reg.valid(e) || !m_reg.all_of<PoolMember>(e)) return false;
        auto& member = m_reg.get<PoolMember>(e);
        if (!member.active) return true;
        member.active = false;
        const auto index = static_cast<std::size_t>(member.kind);
        ++m_stats.released;
        m_reg.remove<NetworkId>(e);
        if (m_free[index].size() < m_limits[index]) {
            m_reg.emplace<Dormant>(e);
            m_free[index].push_back(e);
        } else { m_reg.destroy(e); ++m_stats.discarded; }
        return true;
    }
    void prewarm(PoolKind kind, std::size_t count, const sf::Texture& texture) {
        count = std::min(count, m_limits[static_cast<std::size_t>(kind)]);
        std::vector<entt::entity> warm;
        warm.reserve(count);
        for (std::size_t i = 0; i < count; ++i) warm.push_back(acquire(kind, texture));
        for (auto e : warm) release(e);
    }
    // Call immediately before registry.clear(), with deferred destruction cleared.
    void reset() { for (auto& free : m_free) free.clear(); m_stats = {}; }
    std::size_t idle(PoolKind kind) const { return m_free[static_cast<std::size_t>(kind)].size(); }
    const Stats& stats() const { return m_stats; }
};
