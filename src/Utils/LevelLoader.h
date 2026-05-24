#pragma once

#include "Components/GameState.h"
#include "Utils/Constants.h"
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace dungeon {

struct LevelSpawn {
    float x, y;
    int tile_id;
};

struct LevelData {
    std::vector<TileData> tiles;
    std::vector<SDL_FRect> obstacles;
    SDL_FRect exit_rect = {};
    bool has_exit = false;
    std::vector<LevelSpawn> spawns;
};

inline LevelData loadLevel(const std::string& path, const std::vector<SDL_Texture*>& tile_textures) {
    std::string resolved = resolveAssetPath(path);
    std::ifstream file(resolved);
    if (!file.is_open())
        throw std::runtime_error("Failed to open level: " + resolved);

    LevelData level;
    std::string line;
    int row = 0;

    while (std::getline(file, line) && row < ROWS) {
        std::istringstream ss(line);
        std::string cell;
        int col = 0;

        while (std::getline(ss, cell, ',') && col < COLS) {
            int tile_id = std::stoi(cell);

            if (tile_id >= 0 && tile_id < static_cast<int>(tile_textures.size())) {
                float wx = col * TILE_SIZE;
                float wy = row * TILE_SIZE;

                SDL_Texture* tex = tile_textures[static_cast<size_t>(tile_id)];

                if (tile_id == TILE_WALL) {
                    level.tiles.push_back({tex, wx, wy});
                    SDL_FRect obs = {wx - TILE_SIZE * 0.5f, wy - TILE_SIZE * 0.5f, TILE_SIZE, TILE_SIZE};
                    level.obstacles.push_back(obs);
                } else if (tile_id == TILE_EXIT) {
                    level.tiles.push_back({tex, wx, wy});
                    level.exit_rect = {wx - TILE_SIZE * 0.5f, wy - TILE_SIZE * 0.5f, TILE_SIZE, TILE_SIZE};
                    level.has_exit = true;
                } else if (tile_id >= TILE_COIN) {
                    level.tiles.push_back({tile_textures[0], wx, wy});
                    level.spawns.push_back({wx, wy, tile_id});
                } else {
                    level.tiles.push_back({tex, wx, wy});
                }
            }

            ++col;
        }
        ++row;
    }

    return level;
}

} // namespace dungeon
