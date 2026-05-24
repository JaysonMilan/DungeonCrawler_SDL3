#pragma once

#include <SDL3/SDL.h>

namespace dungeon {

struct InputState {
    bool move_left = false;
    bool move_right = false;
    bool move_up = false;
    bool move_down = false;
    bool mouse_down = false;
    bool mouse_clicked = false;
    float mouse_x = 0.0f;
    float mouse_y = 0.0f;
    bool escape_pressed = false;
};

class InputSystem {
public:
    void onKeyDown(SDL_Keycode key) {
        switch (key) {
            case SDLK_A: state_.move_left = true; break;
            case SDLK_D: state_.move_right = true; break;
            case SDLK_W: state_.move_up = true; break;
            case SDLK_S: state_.move_down = true; break;
            case SDLK_ESCAPE: state_.escape_pressed = true; break;
            default: break;
        }
    }

    void onKeyUp(SDL_Keycode key) {
        switch (key) {
            case SDLK_A: state_.move_left = false; break;
            case SDLK_D: state_.move_right = false; break;
            case SDLK_W: state_.move_up = false; break;
            case SDLK_S: state_.move_down = false; break;
            default: break;
        }
    }

    void onMouseButton(bool down) {
        if (down && !state_.mouse_down)
            state_.mouse_clicked = true;
        state_.mouse_down = down;
    }

    void onMouseMotion(float x, float y) {
        state_.mouse_x = x;
        state_.mouse_y = y;
    }

    void clearFrameEvents() {
        state_.escape_pressed = false;
        state_.mouse_clicked = false;
    }

    const InputState& get() const { return state_; }

private:
    InputState state_;
};

} // namespace dungeon
