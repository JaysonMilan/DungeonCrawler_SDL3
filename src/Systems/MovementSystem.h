#pragma once

#include "Components/Core.h"
#include "Components/Tags.h"
#include "Components/SpriteComponents.h"
#include "Components/GameState.h"
#include "Systems/InputSystem.h"
#include "Utils/Constants.h"
#include <entt/entt.hpp>
#include <cmath>

namespace dungeon {

class MovementSystem {
public:
    struct MoveResult {
        bool level_complete = false;
    };

    MoveResult updatePlayer(entt::registry& reg, const InputState& input,
                            GameSession& session) {
        MoveResult result;
        auto view = reg.view<Position, Hitbox, AnimatedSprite, PlayerTag, Health>();

        for (auto entity : view) {
            auto& pos = view.get<Position>(entity);
            auto& hbox = view.get<Hitbox>(entity);
            auto& sprite = view.get<AnimatedSprite>(entity);
            auto& hp = view.get<Health>(entity);

            if (!hp.alive) continue;

            float dx = 0.0f, dy = 0.0f;
            bool running = false;

            if (input.move_right) dx = SPEED;
            if (input.move_left)  dx = -SPEED;
            if (input.move_up)    dy = -SPEED;
            if (input.move_down)  dy = SPEED;

            if (dx != 0.0f || dy != 0.0f) running = true;
            if (dx < 0.0f) sprite.flip = true;
            if (dx > 0.0f) sprite.flip = false;

            if (dx != 0.0f && dy != 0.0f) {
                constexpr float diag = 0.70710678f;
                dx *= diag;
                dy *= diag;
            }

            moveWithCollision(pos, hbox, dx, dy, session.tilemap.obstacles);

            sprite.action = running ? 1 : 0;

            if (session.tilemap.has_exit) {
                SDL_FRect prect = hbox.rect(pos);
                SDL_FRect erect = session.tilemap.exit_rect;
                if (SDL_HasRectIntersectionFloat(&prect, &erect)) {
                    float dist = std::sqrt(
                        std::pow(pos.x - (erect.x + erect.w * 0.5f), 2.0f) +
                        std::pow(pos.y - (erect.y + erect.h * 0.5f), 2.0f));
                    if (dist < 20.0f) result.level_complete = true;
                }
            }

            updateCamera(pos, hbox, session.camera);
        }

        return result;
    }

private:
    void moveWithCollision(Position& pos, const Hitbox& hbox,
                           float dx, float dy,
                           const std::vector<SDL_FRect>& obstacles) {
        pos.x += dx;
        SDL_FRect prect = hbox.rect(pos);
        for (const auto& obs : obstacles) {
            if (SDL_HasRectIntersectionFloat(&prect, &obs)) {
                if (dx > 0) pos.x = obs.x - hbox.w * 0.5f;
                if (dx < 0) pos.x = obs.x + obs.w + hbox.w * 0.5f;
                prect = hbox.rect(pos);
            }
        }

        pos.y += dy;
        prect = hbox.rect(pos);
        for (const auto& obs : obstacles) {
            if (SDL_HasRectIntersectionFloat(&prect, &obs)) {
                if (dy > 0) pos.y = obs.y - hbox.h * 0.5f;
                if (dy < 0) pos.y = obs.y + obs.h + hbox.h * 0.5f;
                prect = hbox.rect(pos);
            }
        }
    }

    void updateCamera(const Position& player_pos, const Hitbox& hbox, Camera& cam) {
        float screen_x = player_pos.x - cam.x;
        float screen_y = player_pos.y - cam.y;
        float hw = hbox.w * 0.5f;
        float hh = hbox.h * 0.5f;

        if (screen_x + hw > SCREEN_WIDTH - SCROLL_THRESH)
            cam.x = player_pos.x + hw - (SCREEN_WIDTH - SCROLL_THRESH);
        if (screen_x - hw < SCROLL_THRESH)
            cam.x = player_pos.x - hw - SCROLL_THRESH;
        if (screen_y + hh > SCREEN_HEIGHT - SCROLL_THRESH)
            cam.y = player_pos.y + hh - (SCREEN_HEIGHT - SCROLL_THRESH);
        if (screen_y - hh < SCROLL_THRESH)
            cam.y = player_pos.y - hh - SCROLL_THRESH;
    }
};

} // namespace dungeon
