#include "engine/audio/default_audio_backend.h"

#include "engine/audio/audio_mixer.h"
#include "engine/audio/audio_source.h"
#include "engine/audio/miniaudio_decoder.h"
#include "engine/audio/miniaudio_output.h"

#include <cstdio>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

namespace celeste::audio {

struct DefaultAudioBackend::Impl {
  struct DecodedEntry {
    std::weak_ptr<const void> owner;
    std::shared_ptr<const AudioBuffer> buffer;
    bool trackedOwner = false;
  };

  AudioOutputConfig config;
  AudioMixer mixer;
  std::unique_ptr<AudioOutput> output;
  std::unique_ptr<AudioDecoder> decoder;
  std::unordered_map<std::string, DecodedEntry> decoded;
  bool initialized = false;

  Impl() : mixer(this->config) {}

  static bool isExpired(const DecodedEntry &entry) {
    return entry.trackedOwner && entry.owner.expired();
  }

  void pruneExpired() {
    for (auto it = this->decoded.begin(); it != this->decoded.end();) {
      if (Impl::isExpired(it->second))
        it = this->decoded.erase(it);
      else
        ++it;
    }
  }

  std::shared_ptr<const AudioBuffer> ensureDecoded(const AudioSource &source) {
    const bool cacheable = !source.getKey().empty();
    if (cacheable) {
      const auto it = this->decoded.find(source.getKey());
      if (it != this->decoded.end()) {
        if (!Impl::isExpired(it->second))
          return it->second.buffer;
        this->decoded.erase(it);
      }
    }

    std::shared_ptr<const AudioBuffer> result;
    if (this->decoder != nullptr) {
      auto buffer = std::make_shared<AudioBuffer>();
      if (this->decoder->decode(source, *buffer)) {
        if (buffer->channels != 1 && buffer->channels != 2)
          std::fprintf(stderr, "默认后端只支持单声道/立体声: %s\n",
                       source.getKey().c_str());
        else if (buffer->sampleRate == 0 || buffer->getFrameCount() == 0)
          std::fprintf(stderr, "音频数据为空: %s\n", source.getKey().c_str());
        else
          result = std::move(buffer);
      } else {
        std::fprintf(stderr, "音频解码失败: %s\n", source.getKey().c_str());
      }
    }

    if (cacheable) {
      const bool trackedOwner = source.getOwner() != nullptr;
      std::weak_ptr<const void> owner = source.getOwner();
      this->decoded.emplace(
          source.getKey(),
          DecodedEntry{std::move(owner), result, trackedOwner});
    }

    return result;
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

  if (!this->impl->output->initialize(
          this->impl->config, &DefaultAudioBackend::onRender, this)) {
    this->impl->mixer.clear();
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
  this->impl->mixer.clear();
  this->impl->decoded.clear();
}

bool DefaultAudioBackend::preload(const AudioSource &source) {
  if (!this->impl->initialized)
    return false;

  return this->impl->ensureDecoded(source) != nullptr;
}

AudioHandle DefaultAudioBackend::play(const AudioSource &source,
                                      const AudioPlayOptions &options) {
  if (!this->impl->initialized)
    return INVALID_AUDIO_HANDLE;

  std::shared_ptr<const AudioBuffer> buffer =
      this->impl->ensureDecoded(source);
  if (buffer == nullptr)
    return INVALID_AUDIO_HANDLE;

  return this->impl->mixer.play(std::move(buffer), options);
}

void DefaultAudioBackend::stop(AudioHandle handle) {
  this->impl->mixer.stop(handle);
}

void DefaultAudioBackend::fadeOut(AudioHandle handle, float fadeOutSeconds) {
  this->impl->mixer.fadeOut(handle, fadeOutSeconds);
}

void DefaultAudioBackend::pause(AudioHandle handle) {
  this->impl->mixer.pause(handle);
}

void DefaultAudioBackend::resume(AudioHandle handle) {
  this->impl->mixer.resume(handle);
}

void DefaultAudioBackend::pauseGroup(AudioGroup group) {
  this->impl->mixer.pauseGroup(group);
}

void DefaultAudioBackend::resumeGroup(AudioGroup group) {
  this->impl->mixer.resumeGroup(group);
}

void DefaultAudioBackend::setVolume(AudioHandle handle, float volume) {
  this->impl->mixer.setVolume(handle, volume);
}

void DefaultAudioBackend::setPitch(AudioHandle handle, float pitch) {
  this->impl->mixer.setPitch(handle, pitch);
}

void DefaultAudioBackend::setLowPass(AudioHandle handle, float cutoffHz) {
  this->impl->mixer.setLowPass(handle, cutoffHz);
}

void DefaultAudioBackend::setLooping(AudioHandle handle, bool loop) {
  this->impl->mixer.setLooping(handle, loop);
}

bool DefaultAudioBackend::isPlaying(AudioHandle handle) const {
  return this->impl->mixer.isPlaying(handle);
}

void DefaultAudioBackend::setMasterVolume(float volume) {
  this->impl->mixer.setMasterVolume(volume);
}

void DefaultAudioBackend::update() { this->impl->pruneExpired(); }

void DefaultAudioBackend::onRender(void *user, float *output,
                                   std::uint32_t frameCount) {
  static_cast<DefaultAudioBackend *>(user)->render(output, frameCount);
}

void DefaultAudioBackend::render(float *output, std::uint32_t frameCount) {
  this->impl->mixer.render(output, frameCount);
}

} // namespace celeste::audio
