#include "TextureLoader.h"
#include <stdexcept>

namespace dungeon {

std::string resolveAssetPath(const std::string& path) {
    if (!path.empty() && (path[0] == '/' || (path.size() > 1 && path[1] == ':')))
        return path;
    const char* base = SDL_GetBasePath();
    if (!base) return path;
    return std::string(base) + path;
}

SDL_Texture* TextureLoader::load(const std::string& path) {
    auto it = cache_.find(path);
    if (it != cache_.end())
        return it->second.get();

    std::string resolved = resolveAssetPath(path);
    auto tex = sdl::loadTexture(renderer_, resolved.c_str());
    SDL_Texture* raw = tex.get();
    cache_.emplace(path, std::move(tex));
    return raw;
}

} // namespace dungeon
