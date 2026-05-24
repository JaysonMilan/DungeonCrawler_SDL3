#include "Application.h"
#include <algorithm>
#include <iostream>

namespace dungeon {

Application::Application(const std::string& title, int width, int height)
    : sdl_context_(SDL_INIT_VIDEO | SDL_INIT_AUDIO)
    , window_(sdl::createWindow(title.c_str(), width, height, SDL_WINDOW_RESIZABLE))
    , renderer_(sdl::createRenderer(window_.get()))
    , window_width_(width)
    , window_height_(height)
    , running_(true)
    , last_time_(Clock::now())
{
    std::cout << "Application initialized: " << title << " (" << width << "x" << height << ")\n";
    std::cout << "SDL3 Revision: " << SDL_GetRevision() << "\n";
    std::cout << "Renderer: " << SDL_GetRendererName(renderer_.get()) << "\n";
}

void Application::run() {
    float accumulator = 0.0f;
    last_time_ = Clock::now();

    while (running_) {
        auto current_time = Clock::now();
        Duration frame_time = current_time - last_time_;
        last_time_ = current_time;

        float frame_seconds = std::min(frame_time.count(), FIXED_DT * MAX_FRAME_SKIP);
        accumulator += frame_seconds;

        int update_count = 0;
        while (accumulator >= FIXED_DT && update_count < MAX_FRAME_SKIP) {
            handleEvents();
            update(FIXED_DT);
            accumulator -= FIXED_DT;
            ++update_count;
        }

        float alpha = accumulator / FIXED_DT;
        render(alpha);
    }
}

void Application::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        onEvent(event);
        if (event.type == SDL_EVENT_QUIT) {
            quit();
        } else if (event.type == SDL_EVENT_WINDOW_RESIZED) {
            window_width_ = event.window.data1;
            window_height_ = event.window.data2;
        }
    }
}

} // namespace dungeon
