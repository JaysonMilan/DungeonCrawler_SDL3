#pragma once

#include "Core/RAII_SDL.h"
#include <SDL3/SDL.h>
#include <string>
#include <unordered_map>

namespace dungeon {

std::string resolveAssetPath(const std::string& path);

class TextureLoader {
public:
    explicit TextureLoader(SDL_Renderer* renderer) : renderer_(renderer) {}

    SDL_Texture* load(const std::string& path);

    SDL_Texture* get(const std::string& path) const {
        auto it = cache_.find(path);
        return it == cache_.end() ? nullptr : it->second.get();
    }

private:
    SDL_Renderer* renderer_;
    std::unordered_map<std::string, sdl::TexturePtr> cache_;
};

} // namespace dungeon
