#include "engine/audio/default_audio_backend.h"

#include "engine/audio/audio_clip.h"
#include "engine/audio/miniaudio_decoder.h"
#include "engine/audio/miniaudio_output.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>
#include <unordered_map>
#include <utility>

namespace {

constexpr std::uint32_t OUTPUT_SAMPLE_RATE = 48000;
constexpr std::uint32_t OUTPUT_CHANNELS = 2;
constexpr std::uint32_t MAX_VOICES = 64;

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

  const AudioBuffer *buffer = nullptr;

  std::uint32_t generation = 0;

  double cursor = 0.0;

  float fadeInSeconds = 0.0f;

  VoiceEnvelope envelope;
  bool fadeOutHandled = false;
};

AudioHandle makeHandle(std::size_t slotIndex, std::uint32_t generation) {
  return (static_cast<std::uint64_t>(generation) << 32) |
         static_cast<std::uint64_t>(slotIndex + 1);
}

void beginEnvelopeFade(VoiceEnvelope &envelope, double target, double seconds,
                       bool stopAfter) {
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
  const auto frames = static_cast<std::uint32_t>(std::clamp(
      seconds * static_cast<double>(OUTPUT_SAMPLE_RATE), 1.0, maxFrames));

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

void mixVoice(VoiceSlot &slot, float *output, std::uint32_t frameCount) {
  const VoiceState state = slot.state.load(std::memory_order_acquire);
  if (state == VoiceState::Free)
    return;

  if (state == VoiceState::Pending) {
    slot.cursor = 0.0;
    slot.envelope = VoiceEnvelope{};
    slot.fadeOutHandled = false;

    if (slot.fadeInSeconds > 0.0f) {
      slot.envelope.value = 0.0;
      beginEnvelopeFade(slot.envelope, 1.0,
                        static_cast<double>(slot.fadeInSeconds), false);
    }

    slot.state.store(VoiceState::Playing, std::memory_order_release);
  }

  if (slot.stopRequested.load(std::memory_order_acquire)) {
    slot.state.store(VoiceState::Free, std::memory_order_release);
    return;
  }

  if (!slot.fadeOutHandled &&
      slot.fadeOutRequested.load(std::memory_order_acquire)) {
    slot.fadeOutHandled = true;

    const float seconds =
        slot.fadeOutSeconds.load(std::memory_order_relaxed);

    if (seconds <= 0.0f || slot.envelope.value <= 0.0) {
      slot.state.store(VoiceState::Free, std::memory_order_release);
      return;
    }

    beginEnvelopeFade(slot.envelope, 0.0, static_cast<double>(seconds), true);
  }

  if (slot.envelope.remaining == 0 && slot.envelope.stopAfter) {
    slot.state.store(VoiceState::Free, std::memory_order_release);
    return;
  }

  if (slot.paused.load(std::memory_order_acquire)) {
    advanceEnvelope(slot.envelope, frameCount);

    if (slot.envelope.remaining == 0 && slot.envelope.stopAfter)
      slot.state.store(VoiceState::Free, std::memory_order_release);

    return;
  }

  const AudioBuffer *buffer = slot.buffer;
  if (buffer == nullptr || buffer->sampleRate == 0 ||
      buffer->getFrameCount() == 0) {
    slot.state.store(VoiceState::Free, std::memory_order_release);
    return;
  }

  const std::uint64_t sourceFrames = buffer->getFrameCount();
  const std::uint32_t sourceChannels = buffer->channels;
  const float volume = slot.volume.load(std::memory_order_relaxed);
  const float pitch = slot.pitch.load(std::memory_order_relaxed);
  const bool looping = slot.looping.load(std::memory_order_relaxed);

  const double step = static_cast<double>(pitch) *
                      static_cast<double>(buffer->sampleRate) /
                      static_cast<double>(OUTPUT_SAMPLE_RATE);

  for (std::uint32_t i = 0; i < frameCount; i++) {
    if (slot.envelope.remaining > 0) {
      advanceEnvelope(slot.envelope, 1);

      if (slot.envelope.remaining == 0 && slot.envelope.stopAfter) {
        slot.state.store(VoiceState::Free, std::memory_order_release);
        return;
      }
    }

    if (slot.cursor >= static_cast<double>(sourceFrames)) {
      if (!looping) {
        slot.state.store(VoiceState::Free, std::memory_order_release);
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

    for (std::uint32_t ch = 0; ch < OUTPUT_CHANNELS; ch++) {
      const std::uint32_t sourceCh = sourceChannels == 1 ? 0 : ch;
      const float s0 = buffer->samples[i0 * sourceChannels + sourceCh];
      const float s1 = buffer->samples[i1 * sourceChannels + sourceCh];

      output[i * OUTPUT_CHANNELS + ch] +=
          (s0 + (s1 - s0) * static_cast<float>(frac)) * gain;
    }

    slot.cursor += step;
  }

  if (!looping && slot.cursor >= static_cast<double>(sourceFrames))
    slot.state.store(VoiceState::Free, std::memory_order_release);
}

} // namespace

struct DefaultAudioBackend::Impl {
  std::unique_ptr<AudioOutput> output;
  std::unique_ptr<AudioDecoder> decoder;

  std::unique_ptr<VoiceSlot[]> voices;

  std::unordered_map<const AudioClip *, std::unique_ptr<AudioBuffer>> decoded;

  std::atomic<float> masterVolume{1.0f};

  std::uint32_t nextGeneration = 1;

  bool initialized = false;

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

  const AudioBuffer *ensureDecoded(const AudioClip &clip) {
    const auto it = this->decoded.find(&clip);
    if (it != this->decoded.end())
      return it->second.get();

    if (this->decoder == nullptr) {
      this->decoded.emplace(&clip, nullptr);
      return nullptr;
    }

    auto buffer = std::make_unique<AudioBuffer>();
    if (!this->decoder->decode(clip, *buffer)) {
      std::fprintf(stderr, "音频解码失败: %s\n",
                   clip.getSourcePath().c_str());
      this->decoded.emplace(&clip, nullptr);
      return nullptr;
    }

    if (buffer->channels != 1 && buffer->channels != 2) {
      std::fprintf(stderr, "默认后端只支持单声道/立体声: %s\n",
                   clip.getSourcePath().c_str());
      this->decoded.emplace(&clip, nullptr);
      return nullptr;
    }

    if (buffer->sampleRate == 0 || buffer->getFrameCount() == 0) {
      std::fprintf(stderr, "音频数据为空: %s\n",
                   clip.getSourcePath().c_str());
      this->decoded.emplace(&clip, nullptr);
      return nullptr;
    }

    const AudioBuffer *raw = buffer.get();
    this->decoded.emplace(&clip, std::move(buffer));
    return raw;
  }
};

DefaultAudioBackend::DefaultAudioBackend(std::unique_ptr<AudioOutput> output,
                                         std::unique_ptr<AudioDecoder> decoder)
    : impl(std::make_unique<Impl>()) {
  this->impl->output = std::move(output);
  this->impl->decoder = std::move(decoder);
}

DefaultAudioBackend::~DefaultAudioBackend() { this->shutdown(); }

bool DefaultAudioBackend::initialize() {
  if (this->impl->initialized)
    return true;

  if (this->impl->output == nullptr)
    this->impl->output = std::make_unique<MiniaudioOutput>();

  if (this->impl->decoder == nullptr)
    this->impl->decoder = std::make_unique<MiniaudioDecoder>();

  this->impl->voices = std::make_unique<VoiceSlot[]>(MAX_VOICES);

  const AudioOutputConfig config{OUTPUT_SAMPLE_RATE, OUTPUT_CHANNELS};
  if (!this->impl->output->initialize(
          config, &DefaultAudioBackend::onRender, this)) {
    this->impl->voices.reset();
    return false;
  }

  this->impl->initialized = true;
  return true;
}

void DefaultAudioBackend::shutdown() {
  if (this->impl == nullptr)
    return;

  if (this->impl->output != nullptr)
    this->impl->output->shutdown();

  this->impl->initialized = false;
  this->impl->voices.reset();
  this->impl->decoded.clear();
}

bool DefaultAudioBackend::preload(const AudioClip &clip) {
  if (!this->impl->initialized)
    return false;

  return this->impl->ensureDecoded(clip) != nullptr;
}

AudioHandle DefaultAudioBackend::play(const AudioClip &clip,
                                      const AudioPlayOptions &options) {
  if (!this->impl->initialized)
    return INVALID_AUDIO_HANDLE;

  const AudioBuffer *buffer = this->impl->ensureDecoded(clip);
  if (buffer == nullptr)
    return INVALID_AUDIO_HANDLE;

  for (std::size_t i = 0; i < MAX_VOICES; i++) {
    VoiceSlot &slot = this->impl->voices[i];

    if (slot.state.load(std::memory_order_acquire) != VoiceState::Free)
      continue;

    slot.generation = this->impl->nextGeneration++;
    if (slot.generation == 0)
      slot.generation = this->impl->nextGeneration++;

    slot.buffer = buffer;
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

    slot.state.store(VoiceState::Pending, std::memory_order_release);

    return makeHandle(i, slot.generation);
  }

  return INVALID_AUDIO_HANDLE;
}

void DefaultAudioBackend::stop(AudioHandle handle) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->stopRequested.store(true, std::memory_order_release);
}

void DefaultAudioBackend::fadeOut(AudioHandle handle, float fadeOutSeconds) {
  if (!this->impl->initialized)
    return;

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

void DefaultAudioBackend::pause(AudioHandle handle) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->paused.store(true, std::memory_order_release);
}

void DefaultAudioBackend::resume(AudioHandle handle) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->paused.store(false, std::memory_order_release);
}

void DefaultAudioBackend::setVolume(AudioHandle handle, float volume) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->volume.store(std::max(volume, 0.0f), std::memory_order_relaxed);
}

void DefaultAudioBackend::setPitch(AudioHandle handle, float pitch) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->pitch.store(std::max(pitch, 0.01f), std::memory_order_relaxed);
}

void DefaultAudioBackend::setLooping(AudioHandle handle, bool loop) {
  VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return;

  slot->looping.store(loop, std::memory_order_relaxed);
}

bool DefaultAudioBackend::isPlaying(AudioHandle handle) const {
  const VoiceSlot *slot = this->impl->find(handle);
  if (slot == nullptr)
    return false;

  if (slot->stopRequested.load(std::memory_order_acquire))
    return false;

  if (slot->paused.load(std::memory_order_acquire))
    return false;

  const VoiceState state = slot->state.load(std::memory_order_acquire);
  return state == VoiceState::Pending || state == VoiceState::Playing;
}

void DefaultAudioBackend::setMasterVolume(float volume) {
  this->impl->masterVolume.store(std::clamp(volume, 0.0f, 1.0f),
                                 std::memory_order_relaxed);
}

void DefaultAudioBackend::update() {}

void DefaultAudioBackend::onRender(void *user, float *output,
                                   std::uint32_t frameCount) {
  static_cast<DefaultAudioBackend *>(user)->render(output, frameCount);
}

void DefaultAudioBackend::render(float *output, std::uint32_t frameCount) {
  const std::size_t sampleCount =
      static_cast<std::size_t>(frameCount) * OUTPUT_CHANNELS;

  std::fill(output, output + sampleCount, 0.0f);

  for (std::size_t i = 0; i < MAX_VOICES; i++)
    mixVoice(this->impl->voices[i], output, frameCount);

  const float master =
      this->impl->masterVolume.load(std::memory_order_relaxed);

  for (std::size_t i = 0; i < sampleCount; i++)
    output[i] = std::clamp(output[i] * master, -1.0f, 1.0f);
}
