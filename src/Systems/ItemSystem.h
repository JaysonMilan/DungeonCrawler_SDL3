#pragma once

#include "Components/Core.h"
#include "Components/Tags.h"
#include "Components/SpriteComponents.h"
#include "Utils/Constants.h"
#include <entt/entt.hpp>
#include <vector>

namespace dungeon {

struct ItemCollectEvent {
    int type;
};

class ItemSystem {
public:
    std::vector<ItemCollectEvent> update(entt::registry& reg) {
        std::vector<ItemCollectEvent> events;
        std::vector<entt::entity> dead;

        auto player_view = reg.view<Position, Hitbox, Health, PlayerTag>();
        if (player_view.begin() == player_view.end()) return events;

        auto player = *player_view.begin();
        auto& ppos = reg.get<Position>(player);
        auto& phbox = reg.get<Hitbox>(player);
        auto& php = reg.get<Health>(player);
        auto& ptag = reg.get<PlayerTag>(player);

        SDL_FRect prect = phbox.rect(ppos);

        auto item_view = reg.view<Position, Hitbox, ItemTag>();
        for (auto entity : item_view) {
            auto& ipos = reg.get<Position>(entity);
            auto& ihbox = reg.get<Hitbox>(entity);
            auto& itag = reg.get<ItemTag>(entity);

            if (itag.dummy) continue;

            SDL_FRect irect = ihbox.rect(ipos);
            if (SDL_HasRectIntersectionFloat(&prect, &irect)) {
                if (itag.type == 0) {
                    ptag.score += 1;
                } else if (itag.type == 1) {
                    php.current += POTION_HEAL;
                    if (php.current > php.max_hp) php.current = php.max_hp;
                }
                events.push_back({itag.type});
                dead.push_back(entity);
            }
        }

        for (auto e : dead) {
            if (reg.valid(e)) reg.destroy(e);
        }

        return events;
    }
};

} // namespace dungeon
