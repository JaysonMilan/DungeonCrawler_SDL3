#pragma once

#include <SDL3/SDL.h>

namespace dungeon {

struct Position {
    float x = 0.0f;
    float y = 0.0f;
};

struct Velocity {
    float dx = 0.0f;
    float dy = 0.0f;
};

struct Hitbox {
    float w;
    float h;

    SDL_FRect rect(const Position& pos) const {
        return {pos.x - w * 0.5f, pos.y - h * 0.5f, w, h};
    }
};

struct Health {
    int current = 100;
    int max_hp = 100;
    bool alive = true;
    bool hit = false;
    float hit_timer = 0.0f;
};

} // namespace dungeon
