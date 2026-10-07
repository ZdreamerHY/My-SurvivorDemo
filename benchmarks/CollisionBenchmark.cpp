#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <SFML/OpenGL.hpp>
#include <systems/CollisionSystem.hpp>

using Clock = std::chrono::steady_clock;
double milliseconds(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
struct Samples {
    std::vector<double> values;
    double mean() const { double total = 0; for (double v : values) total += v; return total / values.size(); }
    double percentile(double q) const {
        auto sorted = values; std::sort(sorted.begin(), sorted.end());
        return sorted[static_cast<std::size_t>(q * (sorted.size() - 1))];
    }
};
struct Scene {
    entt::registry reg;
    EntityPool pool{reg};
    SpatialGrid grid{{4000, 4000}, 200};
    CollisionSystem collision;
    LifeTimeSystem life;
    AudioManager audio; // Unloaded sounds keep this benchmark silent.
    Scene(int enemies, int bullets, bool clustered, const sf::Texture& enemyTexture,
          const sf::Texture& bulletTexture) {
        std::mt19937 rng(20261007);
        std::uniform_real_distribution<float> spread(20.f, 3980.f), cluster(1850.f, 2150.f);
        const auto position = [&]() { return clustered ? sf::Vector2f{cluster(rng), cluster(rng)}
                                                      : sf::Vector2f{spread(rng), spread(rng)}; };
        for (int i = 0; i < enemies; ++i) pool.acquireEnemy(position(), enemyTexture);
        for (int i = 0; i < bullets; ++i) pool.acquireProjectile(position(), {0, 0}, 0, bulletTexture);
    }
    void tick() {
        collision.update(reg, 0.f, life, audio, grid);
        // Positions/lifetimes stay fixed and damage is zero: every sample has the
        // same workload. Deferred impact requests must not accumulate.
        life.reset();
    }
};

void poolBenchmark(const std::string& path, const sf::Texture& texture) {
    constexpr int batch = 256, cycles = 200;
    Samples plain, pooled;
    for (int trial = 0; trial < 5; ++trial) {
        // Alternate order to reduce systematic cache/thermal bias.
        for (int pass = 0; pass < 2; ++pass) {
            const bool usePool = ((pass + trial) % 2) != 0;
            entt::registry reg;
            EntityPool pool(reg);
            std::uint32_t nextId = 10000;
            std::vector<entt::entity> entities; entities.reserve(batch);
            if (usePool) pool.prewarm(PoolKind::Projectile, batch, texture);
            const auto runCycle = [&]() {
                for (int i = 0; i < batch; ++i) {
                    entt::entity e;
                    if (usePool) e = pool.acquireProjectile({100, 100}, {1, 0}, 50, texture);
                    else {
                        e = reg.create();
                        reg.emplace<Projectile>(e, 50, 3.f);
                        reg.emplace<Transform>(e, sf::Vector2f{100, 100}, sf::Vector2f{100, 100});
                        reg.emplace<Velocity>(e, sf::Vector2f{1, 0}, 2000.f);
                        reg.emplace<Collision>(e, 16.f);
                        reg.emplace<NetworkId>(e, nextId++);
                        auto& sprite = reg.emplace<Renderable>(e, texture).sprite;
                        const auto size = sprite.getLocalBounds().size;
                        sprite.setOrigin(size / 2.f); sprite.setScale({48.f / size.x, 48.f / size.y});
                    }
                    entities.push_back(e);
                }
                for (auto e : entities) { if (usePool) pool.release(e); else reg.destroy(e); }
                entities.clear();
            };
            for (int i = 0; i < 10; ++i) runCycle();
            const auto createdBefore = pool.stats().created;
            const auto reusedBefore = pool.stats().reused;
            auto start = Clock::now();
            for (int i = 0; i < cycles; ++i) runCycle();
            const auto duration = milliseconds(start);
            if (usePool) {
                if (pool.stats().created != createdBefore || pool.stats().reused - reusedBefore != batch * cycles)
                    throw std::runtime_error("pool failed to reuse warmed capacity");
                pooled.values.push_back(duration);
            } else plain.values.push_back(duration);
        }
    }
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write pool CSV");
    out << "mode,operations,trials,median_ms,mean_ms,new_entities_during_measurement\n";
    out << "create_destroy," << batch * cycles << ",5," << plain.percentile(.5) << ',' << plain.mean() << ',' << batch * cycles << '\n';
    out << "entity_pool," << batch * cycles << ",5," << pooled.percentile(.5) << ',' << pooled.mean() << ",0\n";
    std::cout << "Pool: create/destroy " << plain.percentile(.5) << " ms -> pooled "
              << pooled.percentile(.5) << " ms (51200 lifecycles, 5 trials)\n";
}

int main(int argc, char** argv) {
    try {
        int frames = 60;
        bool render = false;
        std::string output = "benchmark.csv";
        for (int i = 1; i < argc; ++i) {
            const std::string arg(argv[i]);
            if (arg == "--render") render = true;
            else if (arg == "--frames" && i + 1 < argc) frames = std::stoi(argv[++i]);
            else if (arg == "--output" && i + 1 < argc) output = argv[++i];
            else throw std::runtime_error("usage: SurvivorBenchmark [--render] [--frames N] [--output file.csv]");
        }
        if (frames < 10 || frames > 10000) throw std::runtime_error("frames must be 10..10000");
        std::ofstream out(output);
        if (!out) throw std::runtime_error("cannot write benchmark CSV");
        // Explicit lifetime: textures are released before the owning GL context.
        sf::Context assetContext;
        sf::Texture enemyTexture, bulletTexture, backgroundTexture;
        if (!enemyTexture.loadFromFile("assets/textures/enemy.png")
            || !bulletTexture.loadFromFile("assets/textures/ShockWave2.png")
            || !backgroundTexture.loadFromFile("assets/textures/bg.png"))
            throw std::runtime_error("benchmark assets missing; run from the project directory");
        std::unique_ptr<sf::RenderTexture> target;
        std::unique_ptr<sf::Sprite> background;
        if (render) {
            target = std::make_unique<sf::RenderTexture>(sf::Vector2u{1280, 720});
            target->setView(sf::View(sf::FloatRect({1360, 1640}, {1280, 720})));
            background = std::make_unique<sf::Sprite>(backgroundTexture);
            backgroundTexture.setRepeated(true);
            background->setTextureRect(sf::IntRect({0, 0}, {4000, 4000}));
            if (!target->setActive(true)) throw std::runtime_error("cannot activate GL context");
            std::cout << "GPU: " << glGetString(GL_RENDERER) << '\n';
        }
        std::cout << "Build: " << SURVIVOR_BUILD_TYPE << ", compiler: " << __VERSION__
                  << ", pipeline: " << (render ? "collision + offscreen render + glFinish" : "collision only")
                  << ", seed 20261007, 3 trials, " << frames << " measured frames/trial, 10 warmups\n";
        out << "scene,enemies,bullets,mode,pipeline,trials,frames_per_trial,candidates,hits,collision_mean_ms,collision_p95_ms,frame_mean_ms,frame_p95_ms,measured_fps\n";
        const std::array<CollisionSystem::Mode, 3> modes{CollisionSystem::Mode::Naive, CollisionSystem::Mode::LegacyGrid, CollisionSystem::Mode::Grid};
        const std::array<const char*, 3> names{"naive", "legacy_grid", "radius_grid"};
        for (int scene = 0; scene < 3; ++scene) {
            const int enemies = scene == 0 ? 1000 : 4000;
            const int bullets = scene == 0 ? 200 : 800;
            const bool clustered = scene == 2;
            Scene fixture(enemies, bullets, clustered, enemyTexture, bulletTexture);
            std::array<Samples, 3> collisionSamples, frameSamples;
            std::array<std::uint64_t, 3> candidates{}, hits{};
            std::uint64_t expectedHits = 0;
            for (int trial = 0; trial < 3; ++trial) {
                for (int order = 0; order < 3; ++order) {
                    const int mode = (order + trial) % 3;
                    fixture.collision.setMode(modes[mode]);
                    for (int sample = -10; sample < frames; ++sample) {
                        const auto start = Clock::now();
                        fixture.tick();
                        const double collisionMs = milliseconds(start);
                        if (render) {
                            target->clear(sf::Color(20, 20, 20));
                            target->draw(*background);
                            for (auto [e, transform, appearance] : fixture.reg.view<Transform, Renderable>(entt::exclude<Dormant>).each()) {
                                appearance.sprite.setPosition(transform.position);
                                target->draw(appearance.sprite);
                            }
                            target->display();
                            glFinish(); // Include completed GPU work in the measured frame.
                        }
                        const double frameMs = milliseconds(start);
                        if (sample >= 0) {
                            collisionSamples[mode].values.push_back(collisionMs);
                            frameSamples[mode].values.push_back(frameMs);
                        }
                    }
                    candidates[mode] = fixture.collision.stats().candidates;
                    hits[mode] = fixture.collision.stats().hits;
                    if (trial == 0 && mode == 0) expectedHits = hits[mode];
                    if (hits[mode] != expectedHits) throw std::runtime_error("grid/brute collision results differ");
                    std::cout << "scene " << scene << ", trial " << trial + 1 << ", " << names[mode]
                              << ": hits=" << hits[mode] << '\n' << std::flush;
                }
            }
            for (int mode = 0; mode < 3; ++mode) {
                const auto& c = collisionSamples[mode];
                const auto& f = frameSamples[mode];
                out << (clustered ? "clustered" : "uniform") << ',' << enemies << ',' << bullets << ',' << names[mode] << ','
                    << (render ? "offscreen_collision_render" : "collision_only") << ",3," << frames << ','
                    << candidates[mode] << ',' << hits[mode] << ',' << c.mean() << ',' << c.percentile(.95) << ','
                    << f.mean() << ',' << f.percentile(.95) << ',' << 1000. / f.mean() << '\n';
            }
            out.flush();
        }
        poolBenchmark(output + ".pool.csv", bulletTexture);
        std::cout << "Saved " << output << " and " << output << ".pool.csv\n" << std::flush;
        background.reset();
        if (target) {
            if (!target->setActive(false)) throw std::runtime_error("cannot deactivate GL context");
            target.reset();
        }
        std::cout << "Render resources released\n" << std::flush;
        return 0;
    } catch (const std::exception& e) { std::cerr << "FAIL " << e.what() << '\n'; return 1; }
}
