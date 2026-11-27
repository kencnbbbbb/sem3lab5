#include "game.h"

#include <filesystem>
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        std::filesystem::path assets;
        if (argc == 3 && std::string(argv[1]) == "--assets") assets = argv[2];
        else if (argc != 1) {
            std::cerr << "Usage: " << argv[0] << " [--assets directory]\n";
            return 1;
        } else {
            const auto executable = std::filesystem::absolute(argv[0]).parent_path();
            for (const auto& candidate : {executable.parent_path() / "Resources" / "assets",
                                          executable.parent_path() / "assets", executable / "assets",
                                          std::filesystem::current_path() / "assets"}) {
                if (std::filesystem::is_regular_file(candidate / "tiles.png")) { assets = candidate; break; }
            }
            if (assets.empty()) throw std::runtime_error("Assets not found. Run make run from the project directory.");
        }
        Game game(assets);
        game.run();
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
