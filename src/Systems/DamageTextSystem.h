#pragma once

#include "Components/Core.h"
#include "Components/Tags.h"
#include "Components/GameState.h"
#include "Utils/Constants.h"
#include <entt/entt.hpp>
#include <vector>

namespace dungeon {

class DamageTextSystem {
public:
    void update(entt::registry& reg, float dt) {
        std::vector<entt::entity> dead;

        auto view = reg.view<Position, DamageTextTag>();
        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            auto& tag = view.get<DamageTextTag>(entity);

            pos.y -= 60.0f * dt;
            tag.timer += dt;

            if (tag.timer >= DAMAGE_TEXT_LIFETIME) {
                dead.push_back(entity);
            }
        }

        for (auto e : dead) {
            if (reg.valid(e)) reg.destroy(e);
        }
    }

    void draw(entt::registry& reg, SDL_Renderer* renderer, const Camera& cam) {
        auto view = reg.view<Position, DamageTextTag>();
        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            auto& tag = view.get<DamageTextTag>(entity);

            if (!tag.texture) continue;

            float tw = 0, th = 0;
            SDL_GetTextureSize(tag.texture.get(), &tw, &th);

            float sx = pos.x - cam.x - tw * 0.5f;
            float sy = pos.y - cam.y;
            SDL_FRect dst = {sx, sy, tw, th};
            SDL_RenderTexture(renderer, tag.texture.get(), nullptr, &dst);
        }
    }
};

} // namespace dungeon
