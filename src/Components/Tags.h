#pragma once

#include "Core/RAII_SDL.h"

namespace dungeon {

struct PlayerTag {
    int score = 0;
};

struct EnemyAI {
    bool stunned = false;
    float stun_timer = 0.0f;
    float attack_timer = 0.0f;
    bool boss = false;
};

struct ArrowTag {};

struct FireballTag {};

struct ItemTag {
    int type = 0;
    bool dummy = false;
};

struct DamageTextTag {
    float timer = 0.0f;
    sdl::TexturePtr texture;
};

struct WeaponState {
    SDL_Texture* bow_texture = nullptr;
    SDL_Texture* arrow_texture = nullptr;
    float angle = 0.0f;
    bool fired = false;
    float shot_timer = 0.0f;
};

} // namespace dungeon
