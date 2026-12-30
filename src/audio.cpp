#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include "audio.hpp"

#include <iostream>

Audio game_audio;

bool Audio::initialize() {
  const ma_result result = ma_engine_init(nullptr, &engine);
  if (result != MA_SUCCESS) {
    std::cerr << "Failed to initialize audio engine: " << result << '\n';
    return false;
  }
  initialized = true;
  return true;
}

void Audio::play(const char* path, float volume) {
  if (!initialized) {
    return;
  }

  cleanup_finished_sounds();

  auto sound = std::make_unique<ma_sound>();

  // Initialize the sound from the file
  ma_result result = ma_sound_init_from_file(
      &engine, path, 0, nullptr, nullptr, sound.get());
  if (result != MA_SUCCESS) {
    std::cerr << "Failed to play sound '" << path << "': " << result << '\n';
    return;
  }

  ma_sound_set_volume(sound.get(), volume);
  result = ma_sound_start(sound.get());
  if (result != MA_SUCCESS) {
    std::cerr << "Failed to start sound '" << path << "': " << result << '\n';
    ma_sound_uninit(sound.get());
    return;
  }

  active_sounds.push_back(std::move(sound));
}

bool Audio::play_loop(const char* path, float volume) {
  if (!initialized) {
    return false;
  }

  // Stop any existing loop before starting a new one
  stop_loop();

  ma_result result = ma_sound_init_from_file(
      &engine, path, MA_SOUND_FLAG_STREAM, nullptr, nullptr, &loop_sound);
  if (result != MA_SUCCESS) {
    std::cerr << "Failed to load looping sound '" << path << "': " << result << '\n';
    return false;
  }

  loop_initialized = true;
  ma_sound_set_volume(&loop_sound, volume);
  ma_sound_set_looping(&loop_sound, MA_TRUE);

  result = ma_sound_start(&loop_sound);
  if (result != MA_SUCCESS) {
    std::cerr << "Failed to start looping sound '" << path << "': " << result << '\n';
    stop_loop();
    return false;
  }

  return true;
}

void Audio::stop_loop() {
  if (loop_initialized) {
    ma_sound_uninit(&loop_sound);
    loop_initialized = false;
  }
}

void Audio::cleanup_finished_sounds() {
  auto sound = active_sounds.begin();
  while (sound != active_sounds.end()) {
    if (!ma_sound_is_playing(sound->get())) {
      ma_sound_uninit(sound->get());
      sound = active_sounds.erase(sound);
    } else {
      ++sound;
    }
  }
}

void Audio::shutdown() {
  if (initialized) {
    stop_loop();
    for (const auto& sound : active_sounds) {
      ma_sound_uninit(sound.get());
    }
    active_sounds.clear();
    ma_engine_uninit(&engine);
    initialized = false;
  }
}
