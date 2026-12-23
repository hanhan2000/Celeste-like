#include "engine/audio/audio_mixer.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <utility>

namespace celeste::audio {

namespace {

constexpr std::size_t MAX_VOICES = 64;

enum class VoiceState : std::uint32_t {
  Free,
  Pending,
  Playing,
};

struct VoiceEnvelope {
  double value = 1.0;
  double step = 0.0;
  double target = 1.0;
  std::uint32_t remaining = 0;
  bool stopAfter = false;
};

struct VoiceSlot {
  std::atomic<VoiceState> state{VoiceState::Free};
  std::atomic<bool> paused{false};
  std::atomic<bool> stopRequested{false};
  std::atomic<float> volume{1.0f};
  std::atomic<float> pitch{1.0f};
  std::atomic<bool> looping{false};
  std::atomic<bool> fadeOutRequested{false};
  std::atomic<float> fadeOutSeconds{0.0f};
  std::atomic<float> lowPassCutoff{0.0f};

  std::shared_ptr<const AudioBuffer> buffer;
  AudioGroup group = AudioGroup::Gameplay;

  std::uint32_t generation = 0;

  double cursor = 0.0;

  float fadeInSeconds = 0.0f;

  double lowPassState[2] = {0.0, 0.0};

  VoiceEnvelope envelope;
  bool fadeOutHandled = false;
};

AudioHandle makeHandle(std::size_t slotIndex, std::uint32_t generation) {
  return (static_cast<std::uint64_t>(generation) << 32) |
         static_cast<std::uint64_t>(slotIndex + 1);
}

std::uint32_t groupMask(AudioGroup group) {
  return 1u << static_cast<std::uint32_t>(group);
}

void beginEnvelopeFade(VoiceEnvelope &envelope, double target, double seconds,
                       bool stopAfter, double sampleRate) {
  envelope.target = target;
  envelope.stopAfter = stopAfter;

  if (seconds <= 0.0) {
    envelope.value = target;
    envelope.step = 0.0;
    envelope.remaining = 0;
    return;
  }

  const double maxFrames =
      static_cast<double>(std::numeric_limits<std::uint32_t>::max());
  const auto frames = static_cast<std::uint32_t>(
      std::clamp(seconds * sampleRate, 1.0, maxFrames));

  envelope.step = (target - envelope.value) / static_cast<double>(frames);
  envelope.remaining = frames;
}

void advanceEnvelope(VoiceEnvelope &envelope, std::uint32_t frames) {
  if (envelope.remaining == 0)
    return;

  if (frames >= envelope.remaining) {
    envelope.value = envelope.target;
    envelope.remaining = 0;
    return;
  }

  envelope.value += envelope.step * static_cast<double>(frames);
  envelope.remaining -= frames;
}

void releaseVoice(VoiceSlot &slot) {
  slot.buffer.reset();
  slot.state.store(VoiceState::Free, std::memory_order_release);
}

void mixVoice(VoiceSlot &slot, const AudioOutputConfig &config, float *output,
              std::uint32_t frameCount, std::uint32_t pausedGroups) {
  const VoiceState state = slot.state.load(std::memory_order_acquire);
  if (state == VoiceState::Free)
    return;

  if (state == VoiceState::Pending) {
    slot.cursor = 0.0;
    slot.envelope = VoiceEnvelope{};
    slot.fadeOutHandled = false;
    slot.lowPassState[0] = 0.0;
    slot.lowPassState[1] = 0.0;

    if (slot.fadeInSeconds > 0.0f) {
      slot.envelope.value = 0.0;
      beginEnvelopeFade(slot.envelope, 1.0,
                        static_cast<double>(slot.fadeInSeconds), false,
                        static_cast<double>(config.sampleRate));
    }

    slot.state.store(VoiceState::Playing, std::memory_order_release);
  }

  if (slot.stopRequested.load(std::memory_order_acquire)) {
    releaseVoice(slot);
    return;
  }

  if (!slot.fadeOutHandled &&
      slot.fadeOutRequested.load(std::memory_order_acquire)) {
    slot.fadeOutHandled = true;

    const float seconds =
        slot.fadeOutSeconds.load(std::memory_order_relaxed);

    if (seconds <= 0.0f || slot.envelope.value <= 0.0) {
      releaseVoice(slot);
      return;
    }

    beginEnvelopeFade(slot.envelope, 0.0, static_cast<double>(seconds), true,
                      static_cast<double>(config.sampleRate));
  }

  if (slot.envelope.remaining == 0 && slot.envelope.stopAfter) {
    releaseVoice(slot);
    return;
  }

  if (slot.paused.load(std::memory_order_acquire) ||
      (pausedGroups & groupMask(slot.group)) != 0) {
    advanceEnvelope(slot.envelope, frameCount);

    if (slot.envelope.remaining == 0 && slot.envelope.stopAfter)
      releaseVoice(slot);

    return;
  }

  std::shared_ptr<const AudioBuffer> buffer = slot.buffer;
  if (buffer == nullptr || buffer->sampleRate == 0 ||
      buffer->getFrameCount() == 0) {
    releaseVoice(slot);
    return;
  }

  const std::uint64_t sourceFrames = buffer->getFrameCount();
  const std::uint32_t sourceChannels = buffer->channels;
  const std::uint32_t outputChannels = config.channels;
  const float volume = slot.volume.load(std::memory_order_relaxed);
  const float pitch = slot.pitch.load(std::memory_order_relaxed);
  const bool looping = slot.looping.load(std::memory_order_relaxed);
  const float lowPassCutoff =
      slot.lowPassCutoff.load(std::memory_order_relaxed);
  const bool lowPass = lowPassCutoff > 0.0f && std::isfinite(lowPassCutoff);
  const double lowPassAlpha =
      lowPass ? 1.0 - std::exp(-6.283185307179586 *
                               static_cast<double>(lowPassCutoff) /
                               static_cast<double>(config.sampleRate))
              : 1.0;

  if (!lowPass) {
    slot.lowPassState[0] = 0.0;
    slot.lowPassState[1] = 0.0;
  }

  const double step = static_cast<double>(pitch) *
                      static_cast<double>(buffer->sampleRate) /
                      static_cast<double>(config.sampleRate);

  for (std::uint32_t i = 0; i < frameCount; i++) {
    if (slot.envelope.remaining > 0) {
      advanceEnvelope(slot.envelope, 1);

      if (slot.envelope.remaining == 0 && slot.envelope.stopAfter) {
        releaseVoice(slot);
        return;
      }
    }

    if (slot.cursor >= static_cast<double>(sourceFrames)) {
      if (!looping) {
        releaseVoice(slot);
        return;
      }

      slot.cursor =
          std::fmod(slot.cursor, static_cast<double>(sourceFrames));
    }

    const std::uint64_t i0 = static_cast<std::uint64_t>(slot.cursor);
    const double frac = slot.cursor - static_cast<double>(i0);

    std::uint64_t i1 = i0 + 1;
    if (i1 >= sourceFrames)
      i1 = looping ? 0 : i0;

    const float gain = volume * static_cast<float>(slot.envelope.value);

    for (std::uint32_t ch = 0; ch < outputChannels; ch++) {
      const std::uint32_t sourceCh =
          sourceChannels == 1 ? 0 : std::min(ch, sourceChannels - 1);
      const float s0 = buffer->samples[i0 * sourceChannels + sourceCh];
      const float s1 = buffer->samples[i1 * sourceChannels + sourceCh];
      float sample = s0 + (s1 - s0) * static_cast<float>(frac);

      if (lowPass && ch < 2) {
        const double filtered =
            slot.lowPassState[ch] +
            lowPassAlpha *
                (static_cast<double>(sample) - slot.lowPassState[ch]);
        slot.lowPassState[ch] = filtered;
        sample = static_cast<float>(filtered);
      }

      output[i * outputChannels + ch] += sample * gain;
    }

    slot.cursor += step;
  }

  if (!looping && slot.cursor >= static_cast<double>(sourceFrames))
    releaseVoice(slot);
}

} // namespace

struct AudioMixer::Impl {
  AudioOutputConfig config;
  std::unique_ptr<VoiceSlot[]> voices;
  std::atomic<float> masterVolume{1.0f};
  std::atomic<std::uint32_t> pausedGroups{0};
  std::uint32_t nextGeneration = 1;

  explicit Impl(const AudioOutputConfig &config)
      : config(config), voices(std::make_unique<VoiceSlot[]>(MAX_VOICES)) {}

  VoiceSlot *find(AudioHandle handle) {
    return const_cast<VoiceSlot *>(
        static_cast<const Impl *>(this)->find(handle));
  }

  const VoiceSlot *find(AudioHandle handle) const {
    if (handle == INVALID_AUDIO_HANDLE || this->voices == nullptr)
      return nullptr;

    const std::uint64_t low = handle & 0xffffffffull;
    if (low == 0)
      return nullptr;

    const std::size_t index = static_cast<std::size_t>(low - 1);
    if (index >= MAX_VOICES)
      return nullptr;

    const VoiceSlot &slot = this->voices[index];
    if (slot.generation != static_cast<std::uint32_t>(handle >> 32))
      return nullptr;

    if (slot.state.load(std::memory_order_acquire) == VoiceState::Free)
      return nullptr;

    return &slot;
  }
};

AudioMixer::AudioMixer(const AudioOutputConfig &config)
    : impl(std::make_unique<Impl>(config)) {}

AudioMixer::~AudioMixer() = default;

AudioHandle AudioMixer::play(std::shared_ptr<const AudioBuffer> buffer,
                             const AudioPlayOptions &options) {
  if (buffer == nullptr || buffer->sampleRate == 0 ||
      buffer->getFrameCount() == 0)
    return INVALID_AUDIO_HANDLE;

  for (std::size_t i = 0; i < MAX_VOICES; i++) {
    VoiceSlot &slot = this->impl->voices[i];

    if (slot.state.load(std::memory_order_acquire) != VoiceState::Free)
      continue;

    slot.generation = this->impl->nextGeneration++;
    if (slot.generation == 0)
      slot.generation = this->impl->nextGeneration++;

    slot.buffer = std::move(buffer);
    slot.group = options.group;
    slot.cursor = 0.0;
    slot.fadeInSeconds =
        std::isfinite(options.fadeInSeconds)
            ? std::max(options.fadeInSeconds, 0.0f)
            : 0.0f;

    slot.volume.store(std::max(options.volume, 0.0f),
                      std::memory_order_relaxed);
    slot.pitch.store(std::max(options.pitch, 0.01f),
                     std::memory_order_relaxed);
    slot.looping.store(options.loop, std::memory_order_relaxed);
    slot.paused.store(false, std::memory_order_relaxed);
    slot.stopRequested.store(false, std::memory_order_relaxed);
    slot.fadeOutRequested.store(false, std::memory_order_relaxed);
    slot.fadeOutSeconds.store(0.0f, std::memory_order_relaxed);
    slot.lowPassCutoff.store(0.0f, std::memory_order_relaxed);

    slot.state.store(VoiceState::Pending, std::memory_order_release);

    return makeHandle(i, slot.generation);
  }

  return INVALID_AUDIO_HANDLE;
}

void AudioMixer::stop(AudioHandle handle) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->stopRequested.store(true, std::memory_order_release);
}

void AudioMixer::fadeOut(AudioHandle handle, float fadeOutSeconds) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  if (!std::isfinite(fadeOutSeconds) || fadeOutSeconds <= 0.0f) {
    this->stop(handle);
    return;
  }

  if (slot->fadeOutRequested.load(std::memory_order_acquire))
    return;

  slot->fadeOutSeconds.store(fadeOutSeconds, std::memory_order_relaxed);
  slot->fadeOutRequested.store(true, std::memory_order_release);
}

void AudioMixer::pause(AudioHandle handle) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->paused.store(true, std::memory_order_release);
}

void AudioMixer::resume(AudioHandle handle) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->paused.store(false, std::memory_order_release);
}

void AudioMixer::pauseGroup(AudioGroup group) {
  this->impl->pausedGroups.fetch_or(groupMask(group),
                                    std::memory_order_release);
}

void AudioMixer::resumeGroup(AudioGroup group) {
  this->impl->pausedGroups.fetch_and(~groupMask(group),
                                     std::memory_order_release);
}

void AudioMixer::setVolume(AudioHandle handle, float volume) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->volume.store(std::max(volume, 0.0f), std::memory_order_relaxed);
}

void AudioMixer::setPitch(AudioHandle handle, float pitch) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->pitch.store(std::max(pitch, 0.01f), std::memory_order_relaxed);
}

void AudioMixer::setLowPass(AudioHandle handle, float cutoffHz) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  const float maxCutoff =
      static_cast<float>(this->impl->config.sampleRate) * 0.45f;
  const float cutoff = std::isfinite(cutoffHz) && cutoffHz > 0.0f
                           ? std::min(cutoffHz, maxCutoff)
                           : 0.0f;
  slot->lowPassCutoff.store(cutoff, std::memory_order_relaxed);
}

void AudioMixer::setLooping(AudioHandle handle, bool loop) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->looping.store(loop, std::memory_order_relaxed);
}

bool AudioMixer::isPlaying(AudioHandle handle) const {
  const VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return false;

  if (slot->stopRequested.load(std::memory_order_acquire))
    return false;

  const VoiceState state = slot->state.load(std::memory_order_acquire);
  return state == VoiceState::Pending ||
         state == VoiceState::Playing;
}

void AudioMixer::setMasterVolume(float volume) {
  this->impl->masterVolume.store(std::clamp(volume, 0.0f, 1.0f),
                                 std::memory_order_relaxed);
}

void AudioMixer::render(float *output, std::uint32_t frameCount) {
  if (output == nullptr || frameCount == 0 ||
      this->impl->config.sampleRate == 0 || this->impl->config.channels == 0)
    return;

  const std::size_t sampleCount =
      static_cast<std::size_t>(frameCount) * this->impl->config.channels;

  std::fill(output, output + sampleCount, 0.0f);

  const std::uint32_t pausedGroups =
      this->impl->pausedGroups.load(std::memory_order_acquire);
  for (std::size_t i = 0; i < MAX_VOICES; i++)
    mixVoice(this->impl->voices[i], this->impl->config, output, frameCount,
             pausedGroups);

  const float master =
      this->impl->masterVolume.load(std::memory_order_relaxed);

  for (std::size_t i = 0; i < sampleCount; i++)
    output[i] *= master;
}

void AudioMixer::clear() {
  this->impl->voices = std::make_unique<VoiceSlot[]>(MAX_VOICES);
  this->impl->pausedGroups.store(0, std::memory_order_release);
}

} // namespace celeste::audio
