#pragma once

#include <SDL3/SDL.h>

namespace dungeon {

constexpr int SCREEN_WIDTH  = 800;
constexpr int SCREEN_HEIGHT = 600;
constexpr int FPS           = 60;

constexpr float SCALE          = 3.0f;
constexpr float WEAPON_SCALE   = 1.5f;
constexpr float ITEM_SCALE     = 3.0f;
constexpr float POTION_SCALE   = 2.0f;
constexpr float FIREBALL_SCALE = 1.0f;
constexpr float BUTTON_SCALE   = 1.0f;

constexpr float SPEED          = 5.0f;
constexpr float ARROW_SPEED    = 10.0f;
constexpr float FIREBALL_SPEED = 4.0f;
constexpr float ENEMY_SPEED    = 4.0f;

constexpr float OFFSET    = 12.0f;
constexpr float TILE_SIZE = 16.0f * SCALE;
constexpr int   TILE_TYPES = 18;
constexpr int   ROWS = 150;
constexpr int   COLS = 150;

constexpr float SCROLL_THRESH = 200.0f;
constexpr float RANGE         = 50.0f;
constexpr float ATTACK_RANGE  = 60.0f;

constexpr float SHOT_COOLDOWN     = 0.3f;
constexpr float FIREBALL_COOLDOWN = 0.7f;
constexpr float HIT_COOLDOWN      = 1.0f;
constexpr float STUN_COOLDOWN     = 0.1f;
constexpr float ANIM_COOLDOWN     = 0.07f;
constexpr float ITEM_ANIM_COOLDOWN = 0.15f;
constexpr float DAMAGE_TEXT_LIFETIME = 0.5f;
constexpr float FADE_SPEED = 4.0f;

constexpr int   ARROW_DAMAGE_BASE = 10;
constexpr int   ARROW_DAMAGE_RANGE = 5;
constexpr int   MELEE_DAMAGE = 10;
constexpr int   FIREBALL_DAMAGE = 10;
constexpr int   POTION_HEAL = 10;
constexpr int   MAX_HEALTH = 100;
constexpr float BOSS_AGGRO_RANGE = 500.0f;

constexpr SDL_Color WHITE   = {255, 255, 255, 255};
constexpr SDL_Color BLACK   = {0, 0, 0, 255};
constexpr SDL_Color RED     = {255, 0, 0, 255};
constexpr SDL_Color PINK    = {235, 65, 54, 255};
constexpr SDL_Color BG      = {40, 25, 25, 255};
constexpr SDL_Color MENU_BG = {130, 0, 0, 255};
constexpr SDL_Color PANEL   = {50, 50, 50, 255};

constexpr int MAX_LEVELS = 4;

constexpr int TILE_WALL      = 7;
constexpr int TILE_EXIT      = 8;
constexpr int TILE_COIN      = 9;
constexpr int TILE_POTION    = 10;
constexpr int TILE_PLAYER    = 11;
constexpr int TILE_ENEMY_MIN = 12;
constexpr int TILE_ENEMY_MAX = 16;
constexpr int TILE_BOSS      = 17;

constexpr int NUM_MOB_TYPES = 7;
constexpr int FRAMES_PER_ANIM = 4;
constexpr int NUM_ACTIONS = 2;

inline const char* MOB_NAMES[] = {
    "elf", "imp", "skeleton", "goblin", "muddy", "tiny_zombie", "big_demon"
};

} // namespace dungeon
