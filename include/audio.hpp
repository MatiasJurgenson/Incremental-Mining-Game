#pragma once

#include "miniaudio.h"

#include <memory>
#include <vector>

class Audio {
public:
  bool initialize();
  void play(const char* path, float volume);
  bool play_loop(const char* path, float volume);
  void stop_loop();
  void shutdown();

private:
  void cleanup_finished_sounds();

  ma_engine engine{};
  ma_sound loop_sound{};
  bool initialized = false;
  bool loop_initialized = false;
  std::vector<std::unique_ptr<ma_sound>> active_sounds;
};

// global
extern Audio game_audio;
