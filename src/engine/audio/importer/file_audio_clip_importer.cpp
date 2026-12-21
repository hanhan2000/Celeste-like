#include "engine/audio/importer/file_audio_clip_importer.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <utility>
#include <vector>

namespace celeste::audio {

std::vector<std::string> FileAudioClipImporter::getExtensions() const {
  return {"ogg", "wav", "mp3", "flac"};
}

bool FileAudioClipImporter::import(asset::AssetManager &,
                                   const std::string &path,
                                   AudioClip &clip) const {
  if (!std::filesystem::is_regular_file(path)) {
    std::fprintf(stderr, "音频文件不存在: %s\n", path.c_str());
    return false;
  }

  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file.is_open()) {
    std::fprintf(stderr, "无法打开音频文件: %s\n", path.c_str());
    return false;
  }

  const std::streamsize size = file.tellg();
  if (size <= 0) {
    std::fprintf(stderr, "音频文件为空: %s\n", path.c_str());
    return false;
  }

  std::vector<std::uint8_t> data(static_cast<std::size_t>(size));
  file.seekg(0, std::ios::beg);

  if (!file.read(reinterpret_cast<char *>(data.data()), size)) {
    std::fprintf(stderr, "读取音频文件失败: %s\n", path.c_str());
    return false;
  }

  return clip.create(path, std::move(data));
}

} // namespace celeste::audio
