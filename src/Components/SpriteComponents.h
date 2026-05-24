#pragma once

#include <SDL3/SDL.h>
#include <vector>

namespace dungeon {

struct CharacterAnims {
    std::vector<std::vector<SDL_Texture*>> clips; // [action][frame]
};

struct AnimatedSprite {
    int char_type = 0;
    int action = 0;
    int frame = 0;
    float timer = 0.0f;
    float frame_duration = 0.07f;
    bool flip = false;
    float scale = 1.0f;
    float draw_offset_y = 0.0f;
};

struct ItemSprite {
    std::vector<SDL_Texture*> frames;
    int frame = 0;
    float timer = 0.0f;
    float frame_duration = 0.15f;
};

struct StaticSprite {
    SDL_Texture* texture = nullptr;
    float scale = 1.0f;
    float angle = 0.0f;
};

} // namespace dungeon
