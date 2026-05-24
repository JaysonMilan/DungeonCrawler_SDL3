#pragma once

#include "Components/Core.h"
#include "Components/Tags.h"
#include "Components/SpriteComponents.h"
#include "Components/GameState.h"
#include "Entities/EntityFactory.h"
#include "Utils/Constants.h"
#include <entt/entt.hpp>
#include <random>
#include <vector>

namespace dungeon {

struct HitEvent {
    float x, y;
    int damage;
};

class ProjectileSystem {
public:
    ProjectileSystem() : rng_(std::random_device{}()) {}

    std::vector<HitEvent> update(entt::registry& reg, const GameSession& session) {
        std::vector<HitEvent> hits;
        std::vector<entt::entity> dead;

        updateArrows(reg, session, hits, dead);
        updateFireballs(reg, session, dead);

        for (auto e : dead) {
            if (reg.valid(e)) reg.destroy(e);
        }

        return hits;
    }

private:
    void updateArrows(entt::registry& reg, const GameSession& session,
                      std::vector<HitEvent>& hits, std::vector<entt::entity>& dead) {
        auto arrow_view = reg.view<Position, Velocity, ArrowTag>();

        for (auto entity : arrow_view) {
            auto& pos = reg.get<Position>(entity);
            auto& vel = reg.get<Velocity>(entity);

            pos.x += vel.dx;
            pos.y += vel.dy;

            float sx = pos.x - session.camera.x;
            float sy = pos.y - session.camera.y;
            if (sx < 0 || sx > SCREEN_WIDTH || sy < 0 || sy > SCREEN_HEIGHT) {
                dead.push_back(entity);
                continue;
            }

            bool hit_wall = false;
            SDL_FRect arrow_rect = {pos.x - 4, pos.y - 4, 8, 8};
            for (const auto& obs : session.tilemap.obstacles) {
                if (SDL_HasRectIntersectionFloat(&arrow_rect, &obs)) {
                    hit_wall = true;
                    break;
                }
            }
            if (hit_wall) {
                dead.push_back(entity);
                continue;
            }

            auto enemy_view = reg.view<Position, Hitbox, Health, EnemyAI>();
            for (auto enemy : enemy_view) {
                auto& epos = reg.get<Position>(enemy);
                auto& ehbox = reg.get<Hitbox>(enemy);
                auto& ehp = reg.get<Health>(enemy);

                if (!ehp.alive) continue;

                SDL_FRect erect = ehbox.rect(epos);
                if (SDL_HasRectIntersectionFloat(&arrow_rect, &erect)) {
                    std::uniform_int_distribution<int> dist(-ARROW_DAMAGE_RANGE, ARROW_DAMAGE_RANGE);
                    int damage = ARROW_DAMAGE_BASE + dist(rng_);
                    ehp.current -= damage;
                    ehp.hit = true;
                    hits.push_back({erect.x + erect.w * 0.5f, erect.y, damage});
                    dead.push_back(entity);
                    break;
                }
            }
        }
    }

    void updateFireballs(entt::registry& reg, const GameSession& session,
                         std::vector<entt::entity>& dead) {
        auto fb_view = reg.view<Position, Velocity, FireballTag>();

        auto player_view = reg.view<Position, Hitbox, Health, PlayerTag>();
        if (player_view.begin() == player_view.end()) return;

        auto player = *player_view.begin();
        auto& ppos = reg.get<Position>(player);
        auto& phbox = reg.get<Hitbox>(player);
        auto& php = reg.get<Health>(player);

        for (auto entity : fb_view) {
            auto& pos = reg.get<Position>(entity);
            auto& vel = reg.get<Velocity>(entity);

            pos.x += vel.dx;
            pos.y += vel.dy;

            float sx = pos.x - session.camera.x;
            float sy = pos.y - session.camera.y;
            if (sx < 0 || sx > SCREEN_WIDTH || sy < 0 || sy > SCREEN_HEIGHT) {
                dead.push_back(entity);
                continue;
            }

            SDL_FRect fb_rect = {pos.x - 4, pos.y - 4, 8, 8};
            SDL_FRect prect = phbox.rect(ppos);

            if (SDL_HasRectIntersectionFloat(&fb_rect, &prect) && !php.hit && php.alive) {
                php.hit = true;
                php.hit_timer = 0.0f;
                php.current -= FIREBALL_DAMAGE;
                dead.push_back(entity);
            }
        }
    }

    std::mt19937 rng_;
};

} // namespace dungeon
