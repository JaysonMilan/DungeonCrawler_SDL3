#include "Core/Application.h"
#include "Utils/Constants.h"
#include "Utils/TextureLoader.h"
#include "Utils/LevelLoader.h"
#include "Audio/AudioSystem.h"

#include "Components/Core.h"
#include "Components/SpriteComponents.h"
#include "Components/Tags.h"
#include "Components/GameState.h"

#include "Entities/EntityFactory.h"

#include "Systems/InputSystem.h"
#include "Systems/MovementSystem.h"
#include "Systems/EnemyAISystem.h"
#include "Systems/WeaponSystem.h"
#include "Systems/ProjectileSystem.h"
#include "Systems/ItemSystem.h"
#include "Systems/AnimationSystem.h"
#include "Systems/DamageTextSystem.h"
#include "Systems/RenderSystem.h"
#include "Systems/HUDSystem.h"

#include <entt/entt.hpp>
#include <iostream>
#include <string>

class DungeonCrawlerGame : public dungeon::Application {
public:
    DungeonCrawlerGame()
        : Application("Dungeon Crawler", dungeon::SCREEN_WIDTH, dungeon::SCREEN_HEIGHT)
        , textures_(getRenderer())
        , factory_(registry_, mob_anims_)
        , render_system_(getRenderer())
        , hud_system_(nullptr)
    {
        loadAssets();
        loadCurrentLevel();

        if (audio_.init()) {
            audio_.playMusic("assets/audio/music.wav", 0.3f);
        }
    }

protected:
    void onEvent(const SDL_Event& event) override {
        switch (event.type) {
            case SDL_EVENT_KEY_DOWN:
                if (!event.key.repeat) {
                    input_.onKeyDown(event.key.key);
                }
                break;
            case SDL_EVENT_KEY_UP:
                input_.onKeyUp(event.key.key);
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if (event.button.button == SDL_BUTTON_LEFT)
                    input_.onMouseButton(true);
                break;
            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (event.button.button == SDL_BUTTON_LEFT)
                    input_.onMouseButton(false);
                break;
            case SDL_EVENT_MOUSE_MOTION:
                input_.onMouseMotion(event.motion.x, event.motion.y);
                break;
            default:
                break;
        }
    }

    void update(float dt) override {
        audio_.update();

        switch (session_.phase) {
            case dungeon::GamePhase::Menu:
                updateMenu();
                break;
            case dungeon::GamePhase::Playing:
                updatePlaying(dt);
                break;
            case dungeon::GamePhase::Paused:
                updatePaused();
                break;
            case dungeon::GamePhase::Dead:
                updateDead(dt);
                break;
            case dungeon::GamePhase::Won:
                updateWon();
                break;
        }

        input_.clearFrameEvents();
    }

    void render(float /*alpha*/) override {
        switch (session_.phase) {
            case dungeon::GamePhase::Menu:
                renderMenu();
                break;
            case dungeon::GamePhase::Playing:
                renderGame();
                break;
            case dungeon::GamePhase::Paused:
                renderPaused();
                break;
            case dungeon::GamePhase::Dead:
                renderGame();
                renderDeathOverlay();
                break;
            case dungeon::GamePhase::Won:
                renderWon();
                break;
        }

        SDL_RenderPresent(getRenderer());
    }

private:
    void loadAssets() {
        font_ = dungeon::sdl::loadFont(
            dungeon::resolveAssetPath("assets/fonts/AtariClassic.ttf").c_str(), 20.0f);

        for (int t = 0; t < dungeon::TILE_TYPES; ++t) {
            std::string path = "assets/images/tiles/" + std::to_string(t) + ".png";
            tile_textures_.push_back(textures_.load(path));
        }

        for (int m = 0; m < dungeon::NUM_MOB_TYPES; ++m) {
            dungeon::CharacterAnims anims;
            const char* action_names[] = {"idle", "run"};
            for (int a = 0; a < dungeon::NUM_ACTIONS; ++a) {
                std::vector<SDL_Texture*> frames;
                for (int f = 0; f < dungeon::FRAMES_PER_ANIM; ++f) {
                    std::string path = std::string("assets/images/characters/")
                        + dungeon::MOB_NAMES[m] + "/" + action_names[a] + "/"
                        + std::to_string(f) + ".png";
                    frames.push_back(textures_.load(path));
                }
                anims.clips.push_back(std::move(frames));
            }
            mob_anims_.push_back(std::move(anims));
        }

        bow_texture_ = textures_.load("assets/images/weapons/bow.png");
        arrow_texture_ = textures_.load("assets/images/weapons/arrow.png");
        fireball_texture_ = textures_.load("assets/images/weapons/fireball.png");

        heart_full_ = textures_.load("assets/images/items/heart_full.png");
        heart_half_ = textures_.load("assets/images/items/heart_half.png");
        heart_empty_ = textures_.load("assets/images/items/heart_empty.png");

        for (int i = 0; i < 4; ++i) {
            std::string path = "assets/images/items/coin_f" + std::to_string(i) + ".png";
            coin_frames_.push_back(textures_.load(path));
        }

        potion_texture_ = textures_.load("assets/images/items/potion_red.png");

        start_button_ = textures_.load("assets/images/buttons/button_start.png");
        exit_button_ = textures_.load("assets/images/buttons/button_exit.png");
        restart_button_ = textures_.load("assets/images/buttons/button_restart.png");
        resume_button_ = textures_.load("assets/images/buttons/button_resume.png");

        hud_system_ = std::make_unique<dungeon::HUDSystem>(
            getRenderer(), font_.get(), heart_full_, heart_half_, heart_empty_);
    }

    void loadCurrentLevel() {
        registry_.clear();

        std::string path = "levels/level" + std::to_string(session_.level) + "_data.csv";
        auto level_data = dungeon::loadLevel(path, tile_textures_);

        session_.tilemap.tiles = std::move(level_data.tiles);
        session_.tilemap.obstacles = std::move(level_data.obstacles);
        session_.tilemap.exit_rect = level_data.exit_rect;
        session_.tilemap.has_exit = level_data.has_exit;
        session_.camera = {};

        entt::entity player_entity = entt::null;

        for (const auto& spawn : level_data.spawns) {
            if (spawn.tile_id == dungeon::TILE_COIN) {
                factory_.createItem(spawn.x, spawn.y, 0, coin_frames_);
            } else if (spawn.tile_id == dungeon::TILE_POTION) {
                factory_.createItem(spawn.x, spawn.y, 1, {potion_texture_});
            } else if (spawn.tile_id == dungeon::TILE_PLAYER) {
                player_entity = factory_.createPlayer(spawn.x, spawn.y);
            } else if (spawn.tile_id >= dungeon::TILE_ENEMY_MIN && spawn.tile_id <= dungeon::TILE_ENEMY_MAX) {
                int char_type = spawn.tile_id - dungeon::TILE_PLAYER;
                factory_.createEnemy(spawn.x, spawn.y, char_type, false, 1.0f);
            } else if (spawn.tile_id == dungeon::TILE_BOSS) {
                factory_.createEnemy(spawn.x, spawn.y, 6, true, 2.0f);
            }
        }

        if (player_entity != entt::null) {
            dungeon::WeaponState weapon;
            weapon.bow_texture = bow_texture_;
            weapon.arrow_texture = arrow_texture_;
            registry_.emplace<dungeon::WeaponState>(player_entity, weapon);

            if (preserved_hp_ >= 0) {
                registry_.get<dungeon::Health>(player_entity).current = preserved_hp_;
            }
            if (preserved_score_ >= 0) {
                registry_.get<dungeon::PlayerTag>(player_entity).score = preserved_score_;
            }

            auto& player_pos = registry_.get<dungeon::Position>(player_entity);
            session_.camera.x = player_pos.x - dungeon::SCREEN_WIDTH * 0.5f;
            session_.camera.y = player_pos.y - dungeon::SCREEN_HEIGHT * 0.5f;
        }

        factory_.createItem(
            static_cast<float>(dungeon::SCREEN_WIDTH) - 115.0f, 23.0f,
            0, coin_frames_, true);

        session_.intro_fade.start(1);
    }

    // --- Menu ---
    void updateMenu() {
        if (checkButton(start_button_,
                        dungeon::SCREEN_WIDTH / 2.0f - 145.0f,
                        dungeon::SCREEN_HEIGHT / 2.0f - 150.0f)) {
            session_.phase = dungeon::GamePhase::Playing;
            session_.level = 1;
            preserved_hp_ = -1;
            preserved_score_ = -1;
            loadCurrentLevel();
        }
        if (checkButton(exit_button_,
                        dungeon::SCREEN_WIDTH / 2.0f - 110.0f,
                        dungeon::SCREEN_HEIGHT / 2.0f + 50.0f)) {
            quit();
        }
    }

    void renderMenu() {
        SDL_SetRenderDrawColor(getRenderer(),
            dungeon::MENU_BG.r, dungeon::MENU_BG.g, dungeon::MENU_BG.b, 255);
        SDL_RenderClear(getRenderer());

        drawButton(start_button_,
                   dungeon::SCREEN_WIDTH / 2.0f - 145.0f,
                   dungeon::SCREEN_HEIGHT / 2.0f - 150.0f);
        drawButton(exit_button_,
                   dungeon::SCREEN_WIDTH / 2.0f - 110.0f,
                   dungeon::SCREEN_HEIGHT / 2.0f + 50.0f);
    }

    // --- Paused ---
    void updatePaused() {
        if (checkButton(resume_button_,
                        dungeon::SCREEN_WIDTH / 2.0f - 175.0f,
                        dungeon::SCREEN_HEIGHT / 2.0f - 150.0f)) {
            session_.phase = dungeon::GamePhase::Playing;
        }
        if (checkButton(start_button_,
                        dungeon::SCREEN_WIDTH / 2.0f - 145.0f,
                        dungeon::SCREEN_HEIGHT / 2.0f - 50.0f)) {
            session_.level = 1;
            preserved_hp_ = -1;
            preserved_score_ = -1;
            session_.phase = dungeon::GamePhase::Menu;
        }
        if (checkButton(exit_button_,
                        dungeon::SCREEN_WIDTH / 2.0f - 110.0f,
                        dungeon::SCREEN_HEIGHT / 2.0f + 50.0f)) {
            quit();
        }
    }

    void renderPaused() {
        renderGame();

        SDL_SetRenderDrawBlendMode(getRenderer(), SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(getRenderer(), 0, 0, 0, 150);
        SDL_FRect overlay = {0, 0, static_cast<float>(dungeon::SCREEN_WIDTH),
                             static_cast<float>(dungeon::SCREEN_HEIGHT)};
        SDL_RenderFillRect(getRenderer(), &overlay);
        SDL_SetRenderDrawBlendMode(getRenderer(), SDL_BLENDMODE_NONE);

        drawButton(resume_button_,
                   dungeon::SCREEN_WIDTH / 2.0f - 175.0f,
                   dungeon::SCREEN_HEIGHT / 2.0f - 150.0f);
        drawButton(start_button_,
                   dungeon::SCREEN_WIDTH / 2.0f - 145.0f,
                   dungeon::SCREEN_HEIGHT / 2.0f - 50.0f);
        drawButton(exit_button_,
                   dungeon::SCREEN_WIDTH / 2.0f - 110.0f,
                   dungeon::SCREEN_HEIGHT / 2.0f + 50.0f);
    }

    // --- Playing ---
    void updatePlaying(float dt) {
        if (input_.get().escape_pressed) {
            session_.phase = dungeon::GamePhase::Paused;
            return;
        }

        auto player_view = registry_.view<dungeon::Health, dungeon::PlayerTag>();
        bool player_alive = false;
        for (auto e : player_view) {
            player_alive = player_view.get<dungeon::Health>(e).alive;
        }

        if (player_alive) {
            auto move_result = movement_system_.updatePlayer(registry_, input_.get(), session_);
            weapon_system_.update(registry_, factory_, input_.get(), session_.camera, dt);

            if (weapon_system_.consumeArrowFired()) {
                audio_.playShotSfx();
            }

            enemy_ai_system_.update(registry_, factory_, session_, fireball_texture_, dt);

            auto hits = projectile_system_.update(registry_, session_);
            for (const auto& hit : hits) {
                std::string dmg_str = std::to_string(hit.damage);
                auto tex = hud_system_->renderTextTexture(dmg_str.c_str(), dungeon::RED);
                if (tex) {
                    factory_.createDamageText(hit.x, hit.y, std::move(tex));
                }
                audio_.playHitSfx();
            }

            auto item_events = item_system_.update(registry_);
            for (const auto& evt : item_events) {
                if (evt.type == 0) audio_.playCoinSfx();
                else audio_.playHealSfx();
            }

            animation_system_.update(registry_, mob_anims_, dt);
            animation_system_.updateHitCooldowns(registry_, dt);
            damage_text_system_.update(registry_, dt);

            if (move_result.level_complete) {
                preservePlayerState();
                if (session_.level >= dungeon::MAX_LEVELS) {
                    session_.phase = dungeon::GamePhase::Won;
                    return;
                }
                session_.level++;
                loadCurrentLevel();
            }
        } else {
            session_.phase = dungeon::GamePhase::Dead;
            session_.death_fade.start(2);
        }

        if (session_.intro_fade.active) {
            session_.intro_fade.counter += dungeon::FADE_SPEED;
            if (session_.intro_fade.counter >= dungeon::SCREEN_WIDTH) {
                session_.intro_fade.reset();
            }
        }
    }

    void renderGame() {
        SDL_SetRenderDrawColor(getRenderer(),
            dungeon::BG.r, dungeon::BG.g, dungeon::BG.b, 255);
        SDL_RenderClear(getRenderer());

        render_system_.drawTiles(session_.tilemap, session_.camera);
        render_system_.drawCharacters(registry_, mob_anims_, session_.camera);
        weapon_system_.draw(registry_, getRenderer(), session_.camera);
        render_system_.drawProjectiles(registry_, session_.camera);
        render_system_.drawItems(registry_, session_.camera);
        damage_text_system_.draw(registry_, getRenderer(), session_.camera);
        hud_system_->draw(registry_, session_.level);

        if (session_.intro_fade.active) {
            drawIntroFade();
        }
    }

    // --- Dead ---
    void updateDead(float dt) {
        if (session_.death_fade.active) {
            session_.death_fade.counter += dungeon::FADE_SPEED;
            if (session_.death_fade.counter >= dungeon::SCREEN_WIDTH) {
                session_.death_fade.active = false;
            }
        }

        if (!session_.death_fade.active) {
            if (checkButton(restart_button_,
                            dungeon::SCREEN_WIDTH / 2.0f - 175.0f,
                            dungeon::SCREEN_HEIGHT / 2.0f - 50.0f)) {
                preserveScoreOnly();
                loadCurrentLevel();
                session_.phase = dungeon::GamePhase::Playing;
            }
        }

        animation_system_.update(registry_, mob_anims_, dt);
    }

    void renderDeathOverlay() {
        float fc = session_.death_fade.counter;
        if (fc > 0) {
            SDL_SetRenderDrawColor(getRenderer(),
                dungeon::PINK.r, dungeon::PINK.g, dungeon::PINK.b, 255);
            SDL_FRect full = {0, 0, static_cast<float>(dungeon::SCREEN_WIDTH), fc};
            SDL_RenderFillRect(getRenderer(), &full);
        }

        if (!session_.death_fade.active) {
            drawButton(restart_button_,
                       dungeon::SCREEN_WIDTH / 2.0f - 175.0f,
                       dungeon::SCREEN_HEIGHT / 2.0f - 50.0f);
        }
    }

    // --- Won ---
    void updateWon() {
        if (checkButton(restart_button_,
                        dungeon::SCREEN_WIDTH / 2.0f - 175.0f,
                        dungeon::SCREEN_HEIGHT / 2.0f + 30.0f)) {
            session_.level = 1;
            preserved_hp_ = -1;
            preserved_score_ = -1;
            session_.phase = dungeon::GamePhase::Menu;
        }
    }

    void renderWon() {
        SDL_SetRenderDrawColor(getRenderer(),
            dungeon::MENU_BG.r, dungeon::MENU_BG.g, dungeon::MENU_BG.b, 255);
        SDL_RenderClear(getRenderer());

        drawText("YOU WIN!", dungeon::SCREEN_WIDTH / 2.0f - 80.0f, dungeon::SCREEN_HEIGHT / 2.0f - 80.0f, dungeon::WHITE);

        int final_score = 0;
        if (preserved_score_ >= 0) final_score = preserved_score_;
        std::string score_text = "SCORE: " + std::to_string(final_score);
        drawText(score_text.c_str(), dungeon::SCREEN_WIDTH / 2.0f - 80.0f, dungeon::SCREEN_HEIGHT / 2.0f - 30.0f, dungeon::WHITE);

        drawButton(restart_button_,
                   dungeon::SCREEN_WIDTH / 2.0f - 175.0f,
                   dungeon::SCREEN_HEIGHT / 2.0f + 30.0f);
    }

    // --- Fade effects ---
    void drawIntroFade() {
        float fc = session_.intro_fade.counter;
        SDL_SetRenderDrawColor(getRenderer(), 0, 0, 0, 255);

        float hw = dungeon::SCREEN_WIDTH * 0.5f;
        float hh = dungeon::SCREEN_HEIGHT * 0.5f;

        SDL_FRect left = {0 - fc, 0, hw, static_cast<float>(dungeon::SCREEN_HEIGHT)};
        SDL_FRect right = {hw + fc, 0, hw, static_cast<float>(dungeon::SCREEN_HEIGHT)};
        SDL_FRect top = {0, 0 - fc, static_cast<float>(dungeon::SCREEN_WIDTH), hh};
        SDL_FRect bottom = {0, hh + fc, static_cast<float>(dungeon::SCREEN_WIDTH), hh};

        SDL_RenderFillRect(getRenderer(), &left);
        SDL_RenderFillRect(getRenderer(), &right);
        SDL_RenderFillRect(getRenderer(), &top);
        SDL_RenderFillRect(getRenderer(), &bottom);
    }

    // --- Button helpers ---
    bool checkButton(SDL_Texture* tex, float x, float y) {
        float tw = 0, th = 0;
        SDL_GetTextureSize(tex, &tw, &th);
        float sw = tw * dungeon::BUTTON_SCALE;
        float sh = th * dungeon::BUTTON_SCALE;
        SDL_FRect rect = {x, y, sw, sh};

        float mx = input_.get().mouse_x;
        float my = input_.get().mouse_y;
        SDL_FPoint pt = {mx, my};

        return input_.get().mouse_clicked && SDL_PointInRectFloat(&pt, &rect);
    }

    void drawText(const char* text, float x, float y, SDL_Color color) {
        SDL_Surface* surface = TTF_RenderText_Blended(font_.get(), text, 0, color);
        if (!surface) return;
        SDL_Texture* tex = SDL_CreateTextureFromSurface(getRenderer(), surface);
        SDL_DestroySurface(surface);
        if (!tex) return;
        float tw = 0, th = 0;
        SDL_GetTextureSize(tex, &tw, &th);
        SDL_FRect dst = {x, y, tw, th};
        SDL_RenderTexture(getRenderer(), tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }

    void drawButton(SDL_Texture* tex, float x, float y) {
        float tw = 0, th = 0;
        SDL_GetTextureSize(tex, &tw, &th);
        float sw = tw * dungeon::BUTTON_SCALE;
        float sh = th * dungeon::BUTTON_SCALE;
        SDL_FRect dst = {x, y, sw, sh};
        SDL_RenderTexture(getRenderer(), tex, nullptr, &dst);
    }

    void preservePlayerState() {
        auto view = registry_.view<dungeon::Health, dungeon::PlayerTag>();
        for (auto e : view) {
            preserved_hp_ = view.get<dungeon::Health>(e).current;
            preserved_score_ = view.get<dungeon::PlayerTag>(e).score;
        }
    }

    void preserveScoreOnly() {
        auto view = registry_.view<dungeon::PlayerTag>();
        for (auto e : view) {
            preserved_score_ = view.get<dungeon::PlayerTag>(e).score;
        }
        preserved_hp_ = -1;
    }

    // --- Data ---
    entt::registry registry_;
    dungeon::TextureLoader textures_;
    std::vector<dungeon::CharacterAnims> mob_anims_;
    dungeon::EntityFactory factory_;
    dungeon::GameSession session_;

    dungeon::sdl::FontPtr font_;
    std::unique_ptr<dungeon::HUDSystem> hud_system_;
    dungeon::RenderSystem render_system_;
    dungeon::AudioSystem audio_;

    dungeon::InputSystem input_;
    dungeon::MovementSystem movement_system_;
    dungeon::EnemyAISystem enemy_ai_system_;
    dungeon::WeaponSystem weapon_system_;
    dungeon::ProjectileSystem projectile_system_;
    dungeon::ItemSystem item_system_;
    dungeon::AnimationSystem animation_system_;
    dungeon::DamageTextSystem damage_text_system_;

    std::vector<SDL_Texture*> tile_textures_;
    SDL_Texture* bow_texture_ = nullptr;
    SDL_Texture* arrow_texture_ = nullptr;
    SDL_Texture* fireball_texture_ = nullptr;
    SDL_Texture* heart_full_ = nullptr;
    SDL_Texture* heart_half_ = nullptr;
    SDL_Texture* heart_empty_ = nullptr;
    std::vector<SDL_Texture*> coin_frames_;
    SDL_Texture* potion_texture_ = nullptr;
    SDL_Texture* start_button_ = nullptr;
    SDL_Texture* exit_button_ = nullptr;
    SDL_Texture* restart_button_ = nullptr;
    SDL_Texture* resume_button_ = nullptr;

    int preserved_hp_ = -1;
    int preserved_score_ = -1;
};

int main(int argc, char* argv[]) {
    (void)argc; (void)argv;
    try {
        DungeonCrawlerGame game;
        game.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
