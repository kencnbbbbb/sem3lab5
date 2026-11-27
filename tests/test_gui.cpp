#include "board.h"

#include <SFML/Graphics.hpp>
#include <iostream>
#include <set>
#include <stdexcept>

int main() {
    try {
        sf::Font font("assets/NotoSans.ttf");
        if (!font.hasGlyph(U'Я') || !font.hasGlyph(U'ё')) throw std::runtime_error("Missing Cyrillic glyphs");
        sf::Texture texture("assets/tiles.png");
        if (texture.getSize() != sf::Vector2u(480, 32)) throw std::runtime_error("Invalid atlas size");
        const auto source = texture.copyToImage();
        std::set<std::uint64_t> hashes;
        for (int tile = 0; tile < static_cast<int>(Tile::Count); ++tile) {
            std::uint64_t hash = 14695981039346656037ULL;
            for (unsigned y = 0; y < 32; ++y)
                for (unsigned x = 0; x < 32; ++x) {
                    const auto pixel = source.getPixel({tile * 32 + x, y});
                    if (pixel.a != 255) throw std::runtime_error("Transparent tile pixel");
                    hash = (hash ^ pixel.toInteger()) * 1099511628211ULL;
                }
            hashes.insert(hash);
        }
        if (hashes.size() != static_cast<int>(Tile::Count)) throw std::runtime_error("Duplicate textures");
        sf::RenderTexture target({1040, 720});
        target.clear(sf::Color(17, 24, 39));
        for (int tile = 0; tile < static_cast<int>(Tile::Count); ++tile) {
            sf::Sprite sprite(texture, {{tile * 32, 0}, {32, 32}});
            sprite.setScale({1.5f, 1.5f}); sprite.setPosition({24.f + tile * 58.f, 64}); target.draw(sprite);
        }
        for (int level = 0; level < 3; ++level) {
            Board board(Settings::difficulty(level), 5); board.open(0, 0);
            const auto s = board.get_settings();
            for (int y = 0; y < s.height; ++y)
                for (int x = 0; x < s.width; ++x) {
                    const int tile = static_cast<int>(board.at(x, y).texture(true));
                    sf::Sprite sprite(texture, {{tile * 32, 0}, {32, 32}});
                    sprite.setScale({0.5f, 0.5f});
                    sprite.setPosition({24.f + level * 240.f + x * 16.f, 180.f + y * 16.f}); target.draw(sprite);
                }
        }
        sf::Text label(font, sf::String(U"Сапёр: 15 текстур, кириллица, три уровня"), 26);
        label.setPosition({24, 14}); target.draw(label); target.display();
        if (!target.getTexture().copyToImage().saveToFile("build/gui-check.png")) throw std::runtime_error("Cannot save render");
        std::cout << "PASS 15 distinct textures, Cyrillic font, GPU drawing, all difficulties (build/gui-check.png)\n";
    } catch (const std::exception& e) {
        std::cerr << "FAIL GUI: " << e.what() << '\n'; return 1;
    }
}
