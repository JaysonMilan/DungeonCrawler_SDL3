#pragma once

#include "RAII_SDL.h"
#include <SDL3/SDL.h>
#include <chrono>
#include <string>

namespace dungeon {

class Application {
public:
    Application(const std::string& title, int width, int height);
    virtual ~Application() = default;

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void run();
    void quit() { running_ = false; }
    bool isRunning() const { return running_; }

    SDL_Renderer* getRenderer() const { return renderer_.get(); }
    SDL_Window* getWindow() const { return window_.get(); }

    void getWindowSize(int& w, int& h) const {
        SDL_GetWindowSize(window_.get(), &w, &h);
    }

protected:
    virtual void handleEvents();
    virtual void onEvent(const SDL_Event& event) { (void)event; }
    virtual void update(float dt) { (void)dt; }
    virtual void render(float alpha) { (void)alpha; }

    sdl::SDLContext sdl_context_;
    sdl::WindowPtr window_;
    sdl::RendererPtr renderer_;

    int window_width_;
    int window_height_;
    bool running_;

    static constexpr float FIXED_DT = 1.0f / 60.0f;
    static constexpr int MAX_FRAME_SKIP = 5;

    using Clock = std::chrono::steady_clock;
    using Duration = std::chrono::duration<float>;
    Clock::time_point last_time_;
};

} // namespace dungeon
