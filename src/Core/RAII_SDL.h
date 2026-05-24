#pragma once

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <memory>
#include <stdexcept>
#include <string>

namespace dungeon::sdl {

struct WindowDeleter {
    void operator()(SDL_Window* w) const { if (w) SDL_DestroyWindow(w); }
};
struct RendererDeleter {
    void operator()(SDL_Renderer* r) const { if (r) SDL_DestroyRenderer(r); }
};
struct TextureDeleter {
    void operator()(SDL_Texture* t) const { if (t) SDL_DestroyTexture(t); }
};
struct SurfaceDeleter {
    void operator()(SDL_Surface* s) const { if (s) SDL_DestroySurface(s); }
};
struct FontDeleter {
    void operator()(TTF_Font* f) const { if (f) TTF_CloseFont(f); }
};

using WindowPtr   = std::unique_ptr<SDL_Window, WindowDeleter>;
using RendererPtr = std::unique_ptr<SDL_Renderer, RendererDeleter>;
using TexturePtr  = std::unique_ptr<SDL_Texture, TextureDeleter>;
using SurfacePtr  = std::unique_ptr<SDL_Surface, SurfaceDeleter>;
using FontPtr     = std::unique_ptr<TTF_Font, FontDeleter>;

class SDLContext {
public:
    explicit SDLContext(SDL_InitFlags flags = SDL_INIT_VIDEO | SDL_INIT_AUDIO) {
        if (!SDL_Init(flags))
            throw std::runtime_error(std::string("SDL_Init failed: ") + SDL_GetError());
        if (!TTF_Init())
            throw std::runtime_error(std::string("TTF_Init failed: ") + SDL_GetError());
    }
    ~SDLContext() {
        TTF_Quit();
        SDL_Quit();
    }

    SDLContext(const SDLContext&) = delete;
    SDLContext& operator=(const SDLContext&) = delete;
    SDLContext(SDLContext&&) = delete;
    SDLContext& operator=(SDLContext&&) = delete;
};

inline WindowPtr createWindow(const char* title, int w, int h, SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE) {
    SDL_Window* window = SDL_CreateWindow(title, w, h, flags);
    if (!window)
        throw std::runtime_error(std::string("SDL_CreateWindow failed: ") + SDL_GetError());
    return WindowPtr(window);
}

inline RendererPtr createRenderer(SDL_Window* window) {
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer)
        throw std::runtime_error(std::string("SDL_CreateRenderer failed: ") + SDL_GetError());
    SDL_SetRenderVSync(renderer, 1);
    return RendererPtr(renderer);
}

inline SurfacePtr loadSurface(const char* path) {
    SDL_Surface* s = IMG_Load(path);
    if (!s)
        throw std::runtime_error(std::string("IMG_Load failed for ") + path + ": " + SDL_GetError());
    return SurfacePtr(s);
}

inline TexturePtr createTextureFromSurface(SDL_Renderer* r, SDL_Surface* s) {
    SDL_Texture* t = SDL_CreateTextureFromSurface(r, s);
    if (!t)
        throw std::runtime_error(std::string("SDL_CreateTextureFromSurface failed: ") + SDL_GetError());
    SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
    return TexturePtr(t);
}

inline TexturePtr loadTexture(SDL_Renderer* r, const char* path) {
    auto surface = loadSurface(path);
    return createTextureFromSurface(r, surface.get());
}

inline FontPtr loadFont(const char* path, float pt_size) {
    TTF_Font* f = TTF_OpenFont(path, pt_size);
    if (!f)
        throw std::runtime_error(std::string("TTF_OpenFont failed for ") + path + ": " + SDL_GetError());
    return FontPtr(f);
}

} // namespace dungeon::sdl
