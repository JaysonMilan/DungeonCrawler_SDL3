#pragma once

#include <SDL3/SDL.h>
#include <cstdint>
#include <string>
#include <vector>

namespace dungeon {

class AudioSystem {
public:
    AudioSystem() = default;
    ~AudioSystem();

    AudioSystem(const AudioSystem&) = delete;
    AudioSystem& operator=(const AudioSystem&) = delete;

    bool init();

    void playMusic(const std::string& path, float volume = 0.3f);
    void playShotSfx();
    void playHitSfx();
    void playCoinSfx();
    void playHealSfx();

    void update();
    void stopAll();

    struct Clip {
        std::vector<int16_t> samples;
        int channels = 0;
        int sample_rate = 0;
    };

private:
    struct Voice {
        SDL_AudioStream* stream = nullptr;
        Clip clip;
        size_t cursor = 0;
        bool looping = false;
        float volume = 1.0f;
    };

    bool loadClipWav(const std::string& path, Clip& out);
    bool loadClipMp3(const std::string& path, Clip& out);
    void startVoice(Voice& voice, Clip clip, float volume);
    void pumpVoice(Voice& voice);
    void playOneshot(const Clip& clip, float volume);

    SDL_AudioDeviceID device_ = 0;
    SDL_AudioSpec device_spec_{};
    Voice music_;
    std::vector<SDL_AudioStream*> oneshots_;

    Clip sfx_shot_;
    Clip sfx_hit_;
    Clip sfx_coin_;
    Clip sfx_heal_;
    bool initialized_ = false;
};

} // namespace dungeon
