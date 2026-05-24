#pragma once

#include "Components/Core.h"
#include "Components/SpriteComponents.h"
#include "Components/Tags.h"
#include "Components/GameState.h"
#include "Utils/Constants.h"
#include <entt/entt.hpp>
#include <vector>

namespace dungeon {

class EntityFactory {
public:
    EntityFactory(entt::registry& reg, const std::vector<CharacterAnims>& anims)
        : registry_(reg), mob_anims_(anims) {}

    entt::entity createPlayer(float x, float y) {
        auto e = registry_.create();
        registry_.emplace<Position>(e, x, y);
        registry_.emplace<Hitbox>(e, TILE_SIZE, TILE_SIZE);
        registry_.emplace<Health>(e, MAX_HEALTH, MAX_HEALTH, true, false, 0.0f);
        registry_.emplace<PlayerTag>(e);

        AnimatedSprite sprite;
        sprite.char_type = 0;
        sprite.scale = SCALE;
        sprite.frame_duration = ANIM_COOLDOWN;
        sprite.draw_offset_y = -SCALE * OFFSET;
        registry_.emplace<AnimatedSprite>(e, sprite);

        return e;
    }

    entt::entity createEnemy(float x, float y, int char_type, bool boss, float size) {
        auto e = registry_.create();
        registry_.emplace<Position>(e, x, y);
        registry_.emplace<Hitbox>(e, TILE_SIZE * size, TILE_SIZE * size);
        registry_.emplace<Health>(e, MAX_HEALTH, MAX_HEALTH, true, false, 0.0f);

        EnemyAI ai;
        ai.boss = boss;
        registry_.emplace<EnemyAI>(e, ai);

        AnimatedSprite sprite;
        sprite.char_type = char_type;
        sprite.scale = SCALE;
        sprite.frame_duration = ANIM_COOLDOWN;
        registry_.emplace<AnimatedSprite>(e, sprite);

        return e;
    }

    entt::entity createArrow(float x, float y, float angle, SDL_Texture* texture) {
        auto e = registry_.create();
        float dx = std::cos(angle * (SDL_PI_F / 180.0f)) * ARROW_SPEED;
        float dy = -std::sin(angle * (SDL_PI_F / 180.0f)) * ARROW_SPEED;
        registry_.emplace<Position>(e, x, y);
        registry_.emplace<Velocity>(e, dx, dy);
        registry_.emplace<ArrowTag>(e);

        StaticSprite sprite;
        sprite.texture = texture;
        sprite.scale = WEAPON_SCALE;
        sprite.angle = -(angle - 90.0f);
        registry_.emplace<StaticSprite>(e, sprite);

        return e;
    }

    entt::entity createFireball(float x, float y, float target_x, float target_y, SDL_Texture* texture) {
        auto e = registry_.create();
        float x_dist = target_x - x;
        float y_dist = -(target_y - y);
        float angle = std::atan2(y_dist, x_dist) * (180.0f / SDL_PI_F);
        float dx = std::cos(angle * (SDL_PI_F / 180.0f)) * FIREBALL_SPEED;
        float dy = -std::sin(angle * (SDL_PI_F / 180.0f)) * FIREBALL_SPEED;

        registry_.emplace<Position>(e, x, y);
        registry_.emplace<Velocity>(e, dx, dy);
        registry_.emplace<FireballTag>(e);

        StaticSprite sprite;
        sprite.texture = texture;
        sprite.scale = FIREBALL_SCALE;
        sprite.angle = -(angle - 90.0f);
        registry_.emplace<StaticSprite>(e, sprite);

        return e;
    }

    entt::entity createItem(float x, float y, int type, const std::vector<SDL_Texture*>& frames, bool dummy = false) {
        auto e = registry_.create();
        registry_.emplace<Position>(e, x, y);
        registry_.emplace<Hitbox>(e, TILE_SIZE * 0.5f, TILE_SIZE * 0.5f);

        ItemTag tag;
        tag.type = type;
        tag.dummy = dummy;
        registry_.emplace<ItemTag>(e, tag);

        ItemSprite sprite;
        sprite.frames = frames;
        sprite.frame_duration = ITEM_ANIM_COOLDOWN;
        registry_.emplace<ItemSprite>(e, sprite);

        return e;
    }

    entt::entity createDamageText(float x, float y, sdl::TexturePtr texture) {
        auto e = registry_.create();
        registry_.emplace<Position>(e, x, y);

        DamageTextTag tag;
        tag.texture = std::move(texture);
        registry_.emplace<DamageTextTag>(e, std::move(tag));

        return e;
    }

    const std::vector<CharacterAnims>& getMobAnims() const { return mob_anims_; }

private:
    entt::registry& registry_;
    const std::vector<CharacterAnims>& mob_anims_;
};

} // namespace dungeon
