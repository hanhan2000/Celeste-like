#include "engine/audio/miniaudio_decoder.h"

#include "engine/audio/audio_source.h"

#include <cstddef>
#include <cstdio>
#include <utility>
#include <vector>

#include <miniaudio.h>

namespace celeste::audio {

bool MiniaudioDecoder::decode(const AudioSource &source, AudioBuffer &buffer) {
  if (source.getData() == nullptr || source.getSize() == 0)
    return false;

  ma_decoder_config config = ma_decoder_config_init(ma_format_f32, 0, 0);
  ma_decoder decoder;

  if (ma_decoder_init_memory(source.getData(), source.getSize(), &config,
                             &decoder) != MA_SUCCESS) {
    std::fprintf(stderr, "音频解码器初始化失败: %s\n",
                 source.getKey().c_str());
    return false;
  }

  ma_format format = ma_format_unknown;
  ma_uint32 channels = 0;
  ma_uint32 sampleRate = 0;
  ma_decoder_get_data_format(&decoder, &format, &channels, &sampleRate, nullptr,
                             0);

  if (format != ma_format_f32 || channels == 0 || sampleRate == 0) {
    std::fprintf(stderr, "音频格式不支持: %s\n",
                 source.getKey().c_str());
    ma_decoder_uninit(&decoder);
    return false;
  }

  std::vector<float> samples;
  ma_uint64 lengthFrames = 0;
  if (ma_decoder_get_length_in_pcm_frames(&decoder, &lengthFrames) == MA_SUCCESS)
    samples.reserve(static_cast<std::size_t>(lengthFrames) * channels);

  constexpr ma_uint64 CHUNK_FRAMES = 4096;
  std::vector<float> chunk(static_cast<std::size_t>(CHUNK_FRAMES) * channels);

  bool ok = true;

  for (;;) {
    ma_uint64 framesRead = 0;
    const ma_result result = ma_decoder_read_pcm_frames(
        &decoder, chunk.data(), CHUNK_FRAMES, &framesRead);

    if (framesRead > 0)
      samples.insert(
          samples.end(), chunk.begin(),
          chunk.begin() +
              static_cast<std::ptrdiff_t>(framesRead * channels));

    if (result != MA_SUCCESS && result != MA_AT_END) {
      ok = false;
      break;
    }

    if (framesRead < CHUNK_FRAMES)
      break;
  }

  ma_decoder_uninit(&decoder);

  if (!ok || samples.empty()) {
    std::fprintf(stderr, "音频解码失败: %s\n", source.getKey().c_str());
    return false;
  }

  AudioBuffer result;
  result.samples = std::move(samples);
  result.channels = channels;
  result.sampleRate = sampleRate;
  buffer = std::move(result);

  return true;
}

} // namespace celeste::audio
