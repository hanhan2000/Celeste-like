#pragma once

#include "engine/audio/audio_backend.h"
#include "engine/audio/audio_types.h"
#include "engine/service/service.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace celeste::audio {

class AudioClip;

class AudioManager : public service::Service {
private:
  struct GroupedVoice {
    AudioHandle handle = INVALID_AUDIO_HANDLE;
    AudioGroup group = AudioGroup::Gameplay;
  };

  AudioBackendFactory factory;

  std::unique_ptr<AudioBackend> backend;

  std::vector<GroupedVoice> voices;
  std::uint32_t pausedGroups = 0;

  bool available = false;

  static std::uint32_t groupMask(AudioGroup group);

public:
  explicit AudioManager(AudioBackendFactory factory = {});
  ~AudioManager() override;

  AudioManager(const AudioManager &) = delete;
  AudioManager &operator=(const AudioManager &) = delete;

  bool initialize(service::ServiceHost &host) override;
  void shutdown() override;

  bool preload(const AudioClip &clip);

  AudioHandle play(const AudioClip &clip,
                   const AudioPlayOptions &options = {});

  void stop(AudioHandle handle);
  void fadeOut(AudioHandle handle, float fadeOutSeconds);

  void pause(AudioHandle handle);
  void resume(AudioHandle handle);

  void setVolume(AudioHandle handle, float volume);
  void setPitch(AudioHandle handle, float pitch);
  void setLowPass(AudioHandle handle, float cutoffHz);
  void setLooping(AudioHandle handle, bool loop);

  void pauseGroup(AudioGroup group);
  void resumeGroup(AudioGroup group);

  bool isPlaying(AudioHandle handle) const;

  void setMasterVolume(float volume);

  bool isAvailable() const;

  void update();
};

} // namespace celeste::audio
