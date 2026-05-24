#include "AudioSystem.h"
#include "Utils/TextureLoader.h"

#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace dungeon {

namespace {

bool endsWith(const std::string& s, const std::string& suffix) {
    if (s.size() < suffix.size()) return false;
    return std::equal(suffix.rbegin(), suffix.rend(), s.rbegin(),
                      [](char a, char b) { return std::tolower(a) == std::tolower(b); });
}

} // namespace

AudioSystem::~AudioSystem() {
    if (music_.stream) SDL_DestroyAudioStream(music_.stream);
    for (auto* s : oneshots_) {
        if (s) SDL_DestroyAudioStream(s);
    }
    if (device_) SDL_CloseAudioDevice(device_);
}

bool AudioSystem::init() {
    device_spec_.format = SDL_AUDIO_S16;
    device_spec_.channels = 2;
    device_spec_.freq = 44100;
    device_ = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &device_spec_);
    if (!device_) {
        std::cerr << "AudioSystem: SDL_OpenAudioDevice failed: " << SDL_GetError() << "\n";
        return false;
    }
    SDL_ResumeAudioDevice(device_);
    initialized_ = true;

    loadClipMp3("assets/audio/arrow_shot.mp3", sfx_shot_);
    loadClipWav("assets/audio/arrow_hit.wav", sfx_hit_);
    loadClipWav("assets/audio/coin.wav", sfx_coin_);
    loadClipWav("assets/audio/heal.wav", sfx_heal_);

    return true;
}

bool AudioSystem::loadClipWav(const std::string& path, Clip& out) {
    std::string resolved = resolveAssetPath(path);
    SDL_AudioSpec spec;
    Uint8* buf = nullptr;
    Uint32 len = 0;

    if (!SDL_LoadWAV(resolved.c_str(), &spec, &buf, &len)) {
        std::cerr << "AudioSystem: SDL_LoadWAV failed for " << resolved << ": " << SDL_GetError() << "\n";
        return false;
    }

    SDL_AudioSpec target_spec{};
    target_spec.format = SDL_AUDIO_S16;
    target_spec.channels = 2;
    target_spec.freq = 44100;

    Uint8* converted = nullptr;
    int converted_len = 0;

    if (!SDL_ConvertAudioSamples(&spec, buf, static_cast<int>(len),
                                  &target_spec, &converted, &converted_len)) {
        SDL_free(buf);
        std::cerr << "AudioSystem: conversion failed for " << resolved << "\n";
        return false;
    }

    out.channels = 2;
    out.sample_rate = 44100;
    size_t num_samples = static_cast<size_t>(converted_len) / sizeof(int16_t);
    out.samples.assign(reinterpret_cast<int16_t*>(converted),
                       reinterpret_cast<int16_t*>(converted) + num_samples);

    SDL_free(converted);
    SDL_free(buf);
    return true;
}

bool AudioSystem::loadClipMp3(const std::string& path, Clip& out) {
    std::string resolved = resolveAssetPath(path);
    drmp3_config cfg{};
    drmp3_uint64 frames = 0;
    drmp3_int16* data = drmp3_open_file_and_read_pcm_frames_s16(resolved.c_str(), &cfg, &frames, nullptr);
    if (!data) {
        std::cerr << "AudioSystem: failed to decode mp3 " << resolved << "\n";
        return false;
    }
    out.channels = static_cast<int>(cfg.channels);
    out.sample_rate = static_cast<int>(cfg.sampleRate);
    out.samples.assign(data, data + static_cast<size_t>(frames) * cfg.channels);
    drmp3_free(data, nullptr);
    return true;
}

void AudioSystem::startVoice(Voice& voice, Clip clip, float volume) {
    if (!initialized_) return;

    if (voice.stream) {
        SDL_DestroyAudioStream(voice.stream);
        voice.stream = nullptr;
    }
    voice.clip = std::move(clip);
    voice.cursor = 0;
    voice.looping = true;
    voice.volume = std::clamp(volume, 0.0f, 1.0f);

    SDL_AudioSpec src_spec{};
    src_spec.format = SDL_AUDIO_S16;
    src_spec.channels = voice.clip.channels;
    src_spec.freq = voice.clip.sample_rate;

    voice.stream = SDL_CreateAudioStream(&src_spec, &device_spec_);
    if (!voice.stream) return;
    SDL_SetAudioStreamGain(voice.stream, voice.volume);
    if (!SDL_BindAudioStream(device_, voice.stream)) {
        SDL_DestroyAudioStream(voice.stream);
        voice.stream = nullptr;
        return;
    }
    pumpVoice(voice);
}

void AudioSystem::pumpVoice(Voice& voice) {
    if (!voice.stream || voice.clip.samples.empty()) return;

    const int bytes_per_frame = voice.clip.channels * static_cast<int>(sizeof(int16_t));
    const int target_bytes = voice.clip.sample_rate * bytes_per_frame;

    while (SDL_GetAudioStreamQueued(voice.stream) < target_bytes) {
        const size_t remaining = voice.clip.samples.size() - voice.cursor;
        if (remaining == 0) {
            if (!voice.looping) return;
            voice.cursor = 0;
            continue;
        }
        const size_t chunk = std::min<size_t>(remaining, 4096);
        SDL_PutAudioStreamData(voice.stream,
                               voice.clip.samples.data() + voice.cursor,
                               static_cast<int>(chunk * sizeof(int16_t)));
        voice.cursor += chunk;
        if (voice.cursor >= voice.clip.samples.size() && voice.looping)
            voice.cursor = 0;
    }
}

void AudioSystem::playOneshot(const Clip& clip, float volume) {
    if (!initialized_ || clip.samples.empty()) return;

    SDL_AudioSpec src_spec{};
    src_spec.format = SDL_AUDIO_S16;
    src_spec.channels = clip.channels;
    src_spec.freq = clip.sample_rate;

    SDL_AudioStream* stream = SDL_CreateAudioStream(&src_spec, &device_spec_);
    if (!stream) return;
    SDL_SetAudioStreamGain(stream, std::clamp(volume, 0.0f, 1.0f));
    if (!SDL_BindAudioStream(device_, stream)) {
        SDL_DestroyAudioStream(stream);
        return;
    }
    SDL_PutAudioStreamData(stream, clip.samples.data(),
                           static_cast<int>(clip.samples.size() * sizeof(int16_t)));
    SDL_FlushAudioStream(stream);
    oneshots_.push_back(stream);
}

void AudioSystem::playMusic(const std::string& path, float volume) {
    Clip clip;
    if (endsWith(path, ".wav")) {
        if (!loadClipWav(path, clip)) return;
    } else if (endsWith(path, ".mp3")) {
        if (!loadClipMp3(path, clip)) return;
    } else {
        return;
    }
    startVoice(music_, std::move(clip), volume);
}

void AudioSystem::playShotSfx() { playOneshot(sfx_shot_, 0.5f); }
void AudioSystem::playHitSfx()  { playOneshot(sfx_hit_, 0.5f); }
void AudioSystem::playCoinSfx() { playOneshot(sfx_coin_, 0.5f); }
void AudioSystem::playHealSfx() { playOneshot(sfx_heal_, 0.5f); }

void AudioSystem::update() {
    pumpVoice(music_);

    for (auto it = oneshots_.begin(); it != oneshots_.end();) {
        SDL_AudioStream* s = *it;
        if (!s || SDL_GetAudioStreamQueued(s) == 0) {
            if (s) SDL_DestroyAudioStream(s);
            it = oneshots_.erase(it);
        } else {
            ++it;
        }
    }
}

void AudioSystem::stopAll() {
    if (music_.stream) SDL_ClearAudioStream(music_.stream);
}

} // namespace dungeon
