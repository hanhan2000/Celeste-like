#pragma once

#include "engine/audio/audio_output.h"

#include <array>
#include <cstdint>
#include <memory>

namespace celeste::game {

// 游戏主输出效果链：总增益 → 高架衰减（柔化听感）→ 软限幅。
class MasterOutput : public audio::AudioOutput {
private:
  struct FilterState {
    float x1 = 0.0f;
    float x2 = 0.0f;
    float y1 = 0.0f;
    float y2 = 0.0f;
  };

  std::unique_ptr<audio::AudioOutput> output;
  audio::AudioRenderCallback callback = nullptr;
  void *user = nullptr;
  std::uint32_t channels = 0;

  float b0 = 1.0f;
  float b1 = 0.0f;
  float b2 = 0.0f;
  float a1 = 0.0f;
  float a2 = 0.0f;
  std::array<FilterState, 2> filterStates{};

  void configureTone(std::uint32_t sampleRate);
  void process(float *samples, std::uint32_t frameCount);

  static void onRender(void *user, float *samples, std::uint32_t frameCount);

public:
  MasterOutput();
  ~MasterOutput() override;

  MasterOutput(const MasterOutput &) = delete;
  MasterOutput &operator=(const MasterOutput &) = delete;

  bool initialize(const audio::AudioOutputConfig &config,
                  audio::AudioRenderCallback callback, void *user) override;

  void shutdown() override;
};

} // namespace celeste::game
