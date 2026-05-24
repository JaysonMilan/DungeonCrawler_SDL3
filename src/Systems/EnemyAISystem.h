#pragma once

#include "Components/Core.h"
#include "Components/Tags.h"
#include "Components/SpriteComponents.h"
#include "Components/GameState.h"
#include "Entities/EntityFactory.h"
#include "Utils/Constants.h"
#include <entt/entt.hpp>
#include <cmath>

namespace dungeon {

class EnemyAISystem {
public:
    void update(entt::registry& reg, EntityFactory& factory,
                const GameSession& session, SDL_Texture* fireball_tex, float dt) {

        auto player_view = reg.view<Position, Hitbox, Health, PlayerTag>();
        if (player_view.begin() == player_view.end()) return;

        auto player_entity = *player_view.begin();
        auto& player_pos = reg.get<Position>(player_entity);
        auto& player_hp = reg.get<Health>(player_entity);

        auto enemy_view = reg.view<Position, Hitbox, Health, EnemyAI, AnimatedSprite>();
        for (auto entity : enemy_view) {
            auto& pos = enemy_view.get<Position>(entity);
            auto& hbox = enemy_view.get<Hitbox>(entity);
            auto& hp = enemy_view.get<Health>(entity);
            auto& ai = enemy_view.get<EnemyAI>(entity);
            auto& sprite = enemy_view.get<AnimatedSprite>(entity);

            if (!hp.alive) continue;

            float dist = std::sqrt(
                std::pow(pos.x - player_pos.x, 2.0f) +
                std::pow(pos.y - player_pos.y, 2.0f));

            bool line_blocked = isLineBlocked(pos, player_pos, session.tilemap.obstacles);

            float ai_dx = 0.0f, ai_dy = 0.0f;

            if (!line_blocked && dist > RANGE) {
                if (pos.x > player_pos.x) ai_dx = -ENEMY_SPEED;
                if (pos.x < player_pos.x) ai_dx = ENEMY_SPEED;
                if (pos.y > player_pos.y) ai_dy = -ENEMY_SPEED;
                if (pos.y < player_pos.y) ai_dy = ENEMY_SPEED;
            }

            if (!ai.stunned) {
                bool running = (ai_dx != 0.0f || ai_dy != 0.0f);
                if (ai_dx < 0) sprite.flip = true;
                if (ai_dx > 0) sprite.flip = false;

                if (ai_dx != 0.0f && ai_dy != 0.0f) {
                    constexpr float diag = 0.70710678f;
                    ai_dx *= diag;
                    ai_dy *= diag;
                }

                pos.x += ai_dx;
                SDL_FRect erect = hbox.rect(pos);
                for (const auto& obs : session.tilemap.obstacles) {
                    if (SDL_HasRectIntersectionFloat(&erect, &obs)) {
                        if (ai_dx > 0) pos.x = obs.x - hbox.w * 0.5f;
                        if (ai_dx < 0) pos.x = obs.x + obs.w + hbox.w * 0.5f;
                        erect = hbox.rect(pos);
                    }
                }
                pos.y += ai_dy;
                erect = hbox.rect(pos);
                for (const auto& obs : session.tilemap.obstacles) {
                    if (SDL_HasRectIntersectionFloat(&erect, &obs)) {
                        if (ai_dy > 0) pos.y = obs.y - hbox.h * 0.5f;
                        if (ai_dy < 0) pos.y = obs.y + obs.h + hbox.h * 0.5f;
                        erect = hbox.rect(pos);
                    }
                }

                sprite.action = running ? 1 : 0;

                if (dist < ATTACK_RANGE && !player_hp.hit && player_hp.alive) {
                    player_hp.current -= MELEE_DAMAGE;
                    player_hp.hit = true;
                    player_hp.hit_timer = 0.0f;
                }

                if (ai.boss && dist < BOSS_AGGRO_RANGE) {
                    ai.attack_timer += dt;
                    if (ai.attack_timer >= FIREBALL_COOLDOWN) {
                        factory.createFireball(pos.x, pos.y,
                                               player_pos.x, player_pos.y,
                                               fireball_tex);
                        ai.attack_timer = 0.0f;
                    }
                }
            }

            if (hp.hit) {
                hp.hit = false;
                ai.stunned = true;
                ai.stun_timer = 0.0f;
                sprite.action = 0;
            }

            if (ai.stunned) {
                ai.stun_timer += dt;
                if (ai.stun_timer >= STUN_COOLDOWN)
                    ai.stunned = false;
            }
        }
    }

private:
    bool isLineBlocked(const Position& from, const Position& to,
                       const std::vector<SDL_FRect>& obstacles) {
        for (const auto& obs : obstacles) {
            float x1, y1, x2, y2;
            x1 = static_cast<float>(from.x); y1 = static_cast<float>(from.y);
            x2 = static_cast<float>(to.x);   y2 = static_cast<float>(to.y);
            if (SDL_GetRectAndLineIntersectionFloat(&obs, &x1, &y1, &x2, &y2))
                return true;
        }
        return false;
    }
};

} // namespace dungeon
