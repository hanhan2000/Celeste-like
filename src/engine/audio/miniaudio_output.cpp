#include "engine/audio/miniaudio_output.h"

#include <cstdio>
#include <memory>

#include <miniaudio.h>

namespace celeste::audio {

struct MiniaudioOutput::Impl {
  ma_device device{};
  bool initialized = false;

  AudioRenderCallback callback = nullptr;
  void *user = nullptr;

  static void onData(ma_device *device, void *output, const void *,
                     ma_uint32 frameCount) {
    auto *impl = static_cast<Impl *>(device->pUserData);
    if (impl == nullptr || impl->callback == nullptr)
      return;

    impl->callback(impl->user, static_cast<float *>(output), frameCount);
  }
};

MiniaudioOutput::MiniaudioOutput() : impl(std::make_unique<Impl>()) {}

MiniaudioOutput::~MiniaudioOutput() { this->shutdown(); }

bool MiniaudioOutput::initialize(const AudioOutputConfig &outputConfig,
                                 AudioRenderCallback callback, void *user) {
  if (this->impl->initialized)
    return true;

  if (callback == nullptr)
    return false;

  this->impl->callback = callback;
  this->impl->user = user;

  ma_device_config config = ma_device_config_init(ma_device_type_playback);
  config.sampleRate = outputConfig.sampleRate;
  config.playback.format = ma_format_f32;
  config.playback.channels = outputConfig.channels;
  config.dataCallback = &Impl::onData;
  config.pUserData = this->impl.get();

  if (ma_device_init(nullptr, &config, &this->impl->device) != MA_SUCCESS) {
    std::fprintf(stderr, "音频设备初始化失败\n");
    return false;
  }

  if (ma_device_start(&this->impl->device) != MA_SUCCESS) {
    std::fprintf(stderr, "音频设备启动失败\n");
    ma_device_uninit(&this->impl->device);
    return false;
  }

  this->impl->initialized = true;
  return true;
}

void MiniaudioOutput::shutdown() {
  if (!this->impl->initialized)
    return;

  ma_device_uninit(&this->impl->device);
  this->impl->initialized = false;
  this->impl->callback = nullptr;
  this->impl->user = nullptr;
}

} // namespace celeste::audio
