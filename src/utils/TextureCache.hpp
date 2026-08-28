#pragma once
#include <SFML/Graphics.hpp>
#include <unordered_map>
#include <string>
#include <stdexcept>
#include <filesystem>

class TextureCache
{
public:
    static sf::Texture& get(const std::string& path)
    {
        static std::unordered_map<std::string,sf::Texture> cache;
        auto it=cache.find(path);
        if(it!=cache.end()) return it->second;

        sf::Texture tex;
        if (!tex.loadFromFile(path)) {
        std::string abs = std::filesystem::absolute(path).string();
        throw std::runtime_error(
        "加载贴图失败: " + abs +
        "  (cwd=" + std::filesystem::current_path().string() + ")");
}
        auto [it2,ok]=cache.emplace(path,std::move(tex));
        return it2->second;
    }
};