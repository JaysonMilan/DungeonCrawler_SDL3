#pragma once

#include "Components/Core.h"
#include "Components/Tags.h"
#include "Components/GameState.h"
#include "Entities/EntityFactory.h"
#include "Systems/InputSystem.h"
#include "Utils/Constants.h"
#include <entt/entt.hpp>
#include <cmath>

namespace dungeon {

class WeaponSystem {
public:
    void update(entt::registry& reg, EntityFactory& factory,
                const InputState& input, const Camera& cam, float dt) {
        auto view = reg.view<Position, PlayerTag, WeaponState, Health>();

        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            auto& weapon = view.get<WeaponState>(entity);
            auto& hp = view.get<Health>(entity);

            if (!hp.alive) continue;

            float screen_x = pos.x - cam.x;
            float screen_y = pos.y - cam.y;
            float x_dist = input.mouse_x - screen_x;
            float y_dist = -(input.mouse_y - screen_y);
            weapon.angle = std::atan2(y_dist, x_dist) * (180.0f / SDL_PI_F);

            weapon.shot_timer += dt;

            if (input.mouse_down && !weapon.fired && weapon.shot_timer >= SHOT_COOLDOWN) {
                factory.createArrow(pos.x, pos.y, weapon.angle, weapon.arrow_texture);
                weapon.fired = true;
                weapon.shot_timer = 0.0f;
                arrow_fired_ = true;
            }

            if (!input.mouse_down) {
                weapon.fired = false;
            }
        }
    }

    bool consumeArrowFired() {
        bool v = arrow_fired_;
        arrow_fired_ = false;
        return v;
    }

    void draw(entt::registry& reg, SDL_Renderer* renderer, const Camera& cam) {
        auto view = reg.view<Position, WeaponState, Health>();

        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            auto& weapon = view.get<WeaponState>(entity);
            auto& hp = view.get<Health>(entity);

            if (!hp.alive) continue;

            float screen_x = pos.x - cam.x;
            float screen_y = pos.y - cam.y;

            float tw = 0, th = 0;
            SDL_GetTextureSize(weapon.bow_texture, &tw, &th);
            float sw = tw * WEAPON_SCALE;
            float sh = th * WEAPON_SCALE;

            SDL_FRect dst = {screen_x - sw * 0.5f, screen_y - sh * 0.5f, sw, sh};
            SDL_RenderTextureRotated(renderer, weapon.bow_texture, nullptr, &dst,
                                     -weapon.angle, nullptr, SDL_FLIP_NONE);
        }
    }

private:
    bool arrow_fired_ = false;
};

} // namespace dungeon
