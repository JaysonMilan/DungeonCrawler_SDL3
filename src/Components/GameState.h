#pragma once

#include <SDL3/SDL.h>
#include <vector>

namespace dungeon {

enum class GamePhase {
    Menu,
    Playing,
    Paused,
    Dead,
    Won
};

struct TileData {
    SDL_Texture* texture;
    float world_x;
    float world_y;
};

struct TileMap {
    std::vector<TileData> tiles;
    std::vector<SDL_FRect> obstacles;
    SDL_FRect exit_rect = {};
    bool has_exit = false;
};

struct Camera {
    float x = 0.0f;
    float y = 0.0f;
};

struct FadeState {
    int direction = 0;
    float counter = 0.0f;
    bool active = false;

    void start(int dir) {
        direction = dir;
        counter = 0.0f;
        active = true;
    }

    void reset() {
        counter = 0.0f;
        active = false;
    }
};

struct GameSession {
    GamePhase phase = GamePhase::Menu;
    int level = 1;
    Camera camera;
    TileMap tilemap;
    FadeState intro_fade;
    FadeState death_fade;
    bool level_complete = false;
};

} // namespace dungeon
