#pragma once

#include "Components/Core.h"
#include "Components/SpriteComponents.h"
#include "Components/Tags.h"
#include "Utils/Constants.h"
#include <algorithm>
#include <entt/entt.hpp>
#include <vector>

namespace dungeon {

class AnimationSystem {
public:
    void update(entt::registry& reg, const std::vector<CharacterAnims>& mob_anims, float dt) {
        auto char_view = reg.view<AnimatedSprite, Health>();
        for (auto entity : char_view) {
            auto& sprite = char_view.get<AnimatedSprite>(entity);
            auto& hp = char_view.get<Health>(entity);

            if (hp.current <= 0) {
                hp.current = 0;
                hp.alive = false;
            }

            if (!hp.alive && !reg.all_of<PlayerTag>(entity)) continue;

            if (sprite.char_type < 0 ||
                static_cast<size_t>(sprite.char_type) >= mob_anims.size()) continue;

            sprite.timer += dt;
            if (sprite.timer >= sprite.frame_duration) {
                sprite.timer -= sprite.frame_duration;
                sprite.frame++;

                const auto& anims = mob_anims[static_cast<size_t>(sprite.char_type)];
                int action = std::clamp(sprite.action, 0, static_cast<int>(anims.clips.size()) - 1);
                int num_frames = static_cast<int>(anims.clips[static_cast<size_t>(action)].size());
                if (sprite.frame >= num_frames) {
                    sprite.frame = 0;
                }
            }
        }

        auto item_view = reg.view<ItemSprite>();
        for (auto entity : item_view) {
            auto& sprite = item_view.get<ItemSprite>(entity);
            sprite.timer += dt;
            if (sprite.timer >= sprite.frame_duration) {
                sprite.timer -= sprite.frame_duration;
                sprite.frame++;
                if (sprite.frame >= static_cast<int>(sprite.frames.size())) {
                    sprite.frame = 0;
                }
            }
        }
    }

    void updateHitCooldowns(entt::registry& reg, float dt) {
        auto player_view = reg.view<Health, PlayerTag>();
        for (auto entity : player_view) {
            auto& hp = player_view.get<Health>(entity);
            if (hp.hit) {
                hp.hit_timer += dt;
                if (hp.hit_timer >= HIT_COOLDOWN) {
                    hp.hit = false;
                    hp.hit_timer = 0.0f;
                }
            }
        }
    }
};

} // namespace dungeon
