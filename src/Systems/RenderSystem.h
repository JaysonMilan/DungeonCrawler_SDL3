#pragma once

#include "Components/Core.h"
#include "Components/SpriteComponents.h"
#include "Components/Tags.h"
#include "Components/GameState.h"
#include "Utils/Constants.h"
#include <entt/entt.hpp>
#include <vector>

namespace dungeon {

class RenderSystem {
public:
    explicit RenderSystem(SDL_Renderer* renderer) : renderer_(renderer) {}

    void drawTiles(const TileMap& tilemap, const Camera& cam) {
        for (const auto& tile : tilemap.tiles) {
            float sx = tile.world_x - cam.x;
            float sy = tile.world_y - cam.y;

            if (sx < -TILE_SIZE || sx > SCREEN_WIDTH + TILE_SIZE ||
                sy < -TILE_SIZE || sy > SCREEN_HEIGHT + TILE_SIZE)
                continue;

            SDL_FRect dst = {sx - TILE_SIZE * 0.5f, sy - TILE_SIZE * 0.5f, TILE_SIZE, TILE_SIZE};
            SDL_RenderTexture(renderer_, tile.texture, nullptr, &dst);
        }
    }

    void drawCharacters(entt::registry& reg, const std::vector<CharacterAnims>& mob_anims,
                        const Camera& cam) {
        auto view = reg.view<Position, AnimatedSprite, Health, Hitbox>();
        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            auto& sprite = view.get<AnimatedSprite>(entity);
            auto& hp = view.get<Health>(entity);
            auto& hbox = view.get<Hitbox>(entity);

            if (!hp.alive && !reg.all_of<PlayerTag>(entity)) continue;

            if (sprite.char_type < 0 ||
                static_cast<size_t>(sprite.char_type) >= mob_anims.size()) continue;

            const auto& anims = mob_anims[static_cast<size_t>(sprite.char_type)];
            SDL_Texture* tex = anims.clips[static_cast<size_t>(sprite.action)]
                                          [static_cast<size_t>(sprite.frame)];

            float tw = 0, th = 0;
            SDL_GetTextureSize(tex, &tw, &th);
            float sw = tw * sprite.scale;
            float sh = th * sprite.scale;

            float sx = pos.x - cam.x - hbox.w * 0.5f;
            float sy = pos.y - cam.y - hbox.h * 0.5f + sprite.draw_offset_y;

            SDL_FRect dst = {sx, sy, sw, sh};
            SDL_FlipMode flip = sprite.flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderTextureRotated(renderer_, tex, nullptr, &dst, 0.0, nullptr, flip);
        }
    }

    void drawProjectiles(entt::registry& reg, const Camera& cam) {
        auto arrow_view = reg.view<Position, StaticSprite, ArrowTag>();
        for (auto entity : arrow_view) {
            drawStaticSprite(reg.get<Position>(entity), reg.get<StaticSprite>(entity), cam);
        }

        auto fb_view = reg.view<Position, StaticSprite, FireballTag>();
        for (auto entity : fb_view) {
            drawStaticSprite(reg.get<Position>(entity), reg.get<StaticSprite>(entity), cam);
        }
    }

    void drawItems(entt::registry& reg, const Camera& cam) {
        auto view = reg.view<Position, ItemSprite, ItemTag>();
        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            auto& sprite = view.get<ItemSprite>(entity);
            auto& tag = view.get<ItemTag>(entity);

            SDL_Texture* tex = sprite.frames[static_cast<size_t>(sprite.frame)];
            float tw = 0, th = 0;
            SDL_GetTextureSize(tex, &tw, &th);

            float scale = (tag.type == 0) ? ITEM_SCALE : POTION_SCALE;
            float sw = tw * scale;
            float sh = th * scale;

            float sx, sy;
            if (tag.dummy) {
                sx = pos.x - sw * 0.5f;
                sy = pos.y - sh * 0.5f;
            } else {
                sx = pos.x - cam.x - sw * 0.5f;
                sy = pos.y - cam.y - sh * 0.5f;
            }

            SDL_FRect dst = {sx, sy, sw, sh};
            SDL_RenderTexture(renderer_, tex, nullptr, &dst);
        }
    }

private:
    void drawStaticSprite(const Position& pos, const StaticSprite& sprite, const Camera& cam) {
        if (!sprite.texture) return;
        float tw = 0, th = 0;
        SDL_GetTextureSize(sprite.texture, &tw, &th);
        float sw = tw * sprite.scale;
        float sh = th * sprite.scale;

        float sx = pos.x - cam.x - sw * 0.5f;
        float sy = pos.y - cam.y - sh * 0.5f;

        SDL_FRect dst = {sx, sy, sw, sh};
        SDL_RenderTextureRotated(renderer_, sprite.texture, nullptr, &dst,
                                 sprite.angle, nullptr, SDL_FLIP_NONE);
    }

    SDL_Renderer* renderer_;
};

} // namespace dungeon
