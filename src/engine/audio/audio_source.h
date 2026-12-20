#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>

namespace celeste::audio {

class AudioSource {
private:
  const std::uint8_t *data = nullptr;
  std::size_t size = 0;
  std::string key;
  std::shared_ptr<const void> owner;

public:
  AudioSource() = default;

  AudioSource(const std::uint8_t *data, std::size_t size, std::string key,
              std::shared_ptr<const void> owner = {})
      : data(data), size(size), key(std::move(key)),
        owner(std::move(owner)) {}

  const std::uint8_t *getData() const { return this->data; }

  std::size_t getSize() const { return this->size; }

  const std::string &getKey() const { return this->key; }

  const std::shared_ptr<const void> &getOwner() const { return this->owner; }
};

} // namespace celeste::audio
