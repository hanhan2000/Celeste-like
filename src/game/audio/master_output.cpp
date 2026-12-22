#include "game/audio/master_output.h"

#include "engine/audio/miniaudio_output.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace celeste::game {

using namespace celeste::audio;

namespace {

constexpr float MASTER_GAIN = 0.8f;
constexpr float TONE_FREQUENCY = 8000.0f;
constexpr float TONE_GAIN_DB = -2.0f;
constexpr float TONE_SLOPE = 1.0f;
constexpr float LIMITER_THRESHOLD = 0.9f;
constexpr float LIMITER_RANGE = 1.0f - LIMITER_THRESHOLD;

float softLimit(float sample) {
  const float magnitude = std::fabs(sample);
  if (magnitude <= LIMITER_THRESHOLD)
    return sample;

  const float excess = (magnitude - LIMITER_THRESHOLD) / LIMITER_RANGE;
  const float limited = LIMITER_THRESHOLD + LIMITER_RANGE * std::tanh(excess);
  return std::copysign(limited, sample);
}

} // namespace

MasterOutput::MasterOutput()
    : output(std::make_unique<MiniaudioOutput>()) {}

MasterOutput::~MasterOutput() { this->shutdown(); }

bool MasterOutput::initialize(const AudioOutputConfig &config,
                              AudioRenderCallback callback, void *user) {
  this->channels = config.channels;
  this->callback = callback;
  this->user = user;
  this->filterStates = {};
  this->configureTone(config.sampleRate);
  return this->output->initialize(config, &MasterOutput::onRender, this);
}

void MasterOutput::shutdown() {
  this->output->shutdown();
  this->callback = nullptr;
  this->user = nullptr;
  this->channels = 0;
  this->filterStates = {};
}

void MasterOutput::configureTone(std::uint32_t sampleRate) {
  if (sampleRate == 0) {
    this->b0 = 1.0f;
    this->b1 = 0.0f;
    this->b2 = 0.0f;
    this->a1 = 0.0f;
    this->a2 = 0.0f;
    return;
  }

  const float A = std::pow(10.0f, TONE_GAIN_DB / 40.0f);
  const float w0 = 2.0f * 3.14159265358979323846f * TONE_FREQUENCY /
                   static_cast<float>(sampleRate);
  const float cosW0 = std::cos(w0);
  const float sinW0 = std::sin(w0);
  const float alpha =
      sinW0 * 0.5f *
      std::sqrt((A + 1.0f / A) * (1.0f / TONE_SLOPE - 1.0f) + 2.0f);
  const float sqrtA = std::sqrt(A);

  const float a0 =
      (A + 1.0f) - (A - 1.0f) * cosW0 + 2.0f * sqrtA * alpha;
  this->b0 =
      A * ((A + 1.0f) + (A - 1.0f) * cosW0 + 2.0f * sqrtA * alpha) / a0;
  this->b1 = -2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosW0) / a0;
  this->b2 =
      A * ((A + 1.0f) + (A - 1.0f) * cosW0 - 2.0f * sqrtA * alpha) / a0;
  this->a1 = 2.0f * ((A - 1.0f) - (A + 1.0f) * cosW0) / a0;
  this->a2 =
      ((A + 1.0f) - (A - 1.0f) * cosW0 - 2.0f * sqrtA * alpha) / a0;
}

void MasterOutput::process(float *samples, std::uint32_t frameCount) {
  for (std::uint32_t frame = 0; frame < frameCount; frame++) {
    for (std::uint32_t channel = 0; channel < this->channels; channel++) {
      const std::size_t index =
          static_cast<std::size_t>(frame) * this->channels + channel;
      const std::size_t stateIndex =
          std::min<std::size_t>(channel, this->filterStates.size() - 1);
      FilterState &state = this->filterStates[stateIndex];

      const float input = samples[index] * MASTER_GAIN;
      const float filtered = this->b0 * input + this->b1 * state.x1 +
                             this->b2 * state.x2 - this->a1 * state.y1 -
                             this->a2 * state.y2;

      state.x2 = state.x1;
      state.x1 = input;
      state.y2 = state.y1;
      state.y1 = filtered;

      samples[index] = softLimit(filtered);
    }
  }
}

void MasterOutput::onRender(void *user, float *samples,
                            std::uint32_t frameCount) {
  auto *self = static_cast<MasterOutput *>(user);
  if (self == nullptr || samples == nullptr)
    return;

  if (self->callback != nullptr)
    self->callback(self->user, samples, frameCount);

  self->process(samples, frameCount);
}

} // namespace celeste::game
