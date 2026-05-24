#pragma once

#include "Components/Core.h"
#include "Components/Tags.h"
#include "Components/GameState.h"
#include "Core/RAII_SDL.h"
#include "Utils/Constants.h"
#include <SDL3_ttf/SDL_ttf.h>
#include <entt/entt.hpp>
#include <string>

namespace dungeon {

class HUDSystem {
public:
    HUDSystem(SDL_Renderer* renderer, TTF_Font* font,
              SDL_Texture* heart_full, SDL_Texture* heart_half, SDL_Texture* heart_empty)
        : renderer_(renderer)
        , font_(font)
        , heart_full_(heart_full)
        , heart_half_(heart_half)
        , heart_empty_(heart_empty) {}

    void draw(entt::registry& reg, int level) {
        SDL_FRect panel = {0, 0, static_cast<float>(SCREEN_WIDTH), 50.0f};
        SDL_SetRenderDrawColor(renderer_, PANEL.r, PANEL.g, PANEL.b, PANEL.a);
        SDL_RenderFillRect(renderer_, &panel);

        SDL_SetRenderDrawColor(renderer_, WHITE.r, WHITE.g, WHITE.b, WHITE.a);
        SDL_RenderLine(renderer_, 0, 50, SCREEN_WIDTH, 50);

        auto view = reg.view<Health, PlayerTag>();
        int health = 100;
        int score = 0;
        for (auto entity : view) {
            health = view.get<Health>(entity).current;
            score = view.get<PlayerTag>(entity).score;
        }

        drawHearts(health);

        std::string level_text = "LEVEL: " + std::to_string(level);
        drawText(level_text.c_str(), SCREEN_WIDTH * 0.5f, 15.0f, WHITE);

        std::string score_text = "X" + std::to_string(score);
        drawText(score_text.c_str(), SCREEN_WIDTH - 100.0f, 15.0f, WHITE);
    }

    sdl::TexturePtr renderTextTexture(const char* text, SDL_Color color) {
        SDL_Surface* surface = TTF_RenderText_Blended(font_, text, 0, color);
        if (!surface) return nullptr;
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, surface);
        SDL_DestroySurface(surface);
        if (!tex) return nullptr;
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
        return sdl::TexturePtr(tex);
    }

private:
    void drawHearts(int health) {
        float hw = 0, hh = 0;
        SDL_GetTextureSize(heart_full_, &hw, &hh);
        float sw = hw * ITEM_SCALE;
        float sh = hh * ITEM_SCALE;

        bool half_drawn = false;
        for (int i = 0; i < 5; ++i) {
            SDL_Texture* tex;
            if (health >= (i + 1) * 20) {
                tex = heart_full_;
            } else if ((health % 20 > 0) && !half_drawn) {
                tex = heart_half_;
                half_drawn = true;
            } else {
                tex = heart_empty_;
            }

            SDL_FRect dst = {10.0f + i * 50.0f, 0.0f, sw, sh};
            SDL_RenderTexture(renderer_, tex, nullptr, &dst);
        }
    }

    void drawText(const char* text, float x, float y, SDL_Color color) {
        SDL_Surface* surface = TTF_RenderText_Blended(font_, text, 0, color);
        if (!surface) return;
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, surface);
        SDL_DestroySurface(surface);
        if (!tex) return;

        float tw = 0, th = 0;
        SDL_GetTextureSize(tex, &tw, &th);
        SDL_FRect dst = {x, y, tw, th};
        SDL_RenderTexture(renderer_, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }

    SDL_Renderer* renderer_;
    TTF_Font* font_;
    SDL_Texture* heart_full_;
    SDL_Texture* heart_half_;
    SDL_Texture* heart_empty_;
};

} // namespace dungeon
