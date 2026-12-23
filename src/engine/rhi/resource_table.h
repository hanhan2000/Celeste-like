#pragma once

#include "engine/rhi/types.h"

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace celeste::rhi {

template <typename T, typename Tag> class ResourceTable {
private:
  struct Slot {
    T value{};
    std::uint32_t generation = 0;
    bool alive = false;
  };

  std::vector<Slot> slots;
  std::vector<std::uint32_t> freeSlots;

  std::uint32_t indexOf(Handle<Tag> handle) const {
    return static_cast<std::uint32_t>(handle.id) - 1;
  }

  std::uint32_t generationOf(Handle<Tag> handle) const {
    return static_cast<std::uint32_t>(handle.id >> 32);
  }

  const Slot *findSlot(Handle<Tag> handle) const {
    if (static_cast<std::uint32_t>(handle.id) == 0)
      return nullptr;

    const std::uint32_t index = this->indexOf(handle);
    if (index >= this->slots.size())
      return nullptr;

    const Slot &slot = this->slots[index];
    if (!slot.alive || slot.generation != this->generationOf(handle))
      return nullptr;

    return &slot;
  }

public:
  Handle<Tag> create(T value) {
    std::uint32_t index = 0;

    if (!this->freeSlots.empty()) {
      index = this->freeSlots.back();
      this->freeSlots.pop_back();
    } else {
      index = static_cast<std::uint32_t>(this->slots.size());
      this->slots.emplace_back();
    }

    Slot &slot = this->slots[index];
    ++slot.generation;
    if (slot.generation == 0)
      ++slot.generation;

    slot.value = std::move(value);
    slot.alive = true;

    return Handle<Tag>{
        (static_cast<std::uint64_t>(slot.generation) << 32) |
        (static_cast<std::uint64_t>(index) + 1)};
  }

  T *find(Handle<Tag> handle) {
    const Slot *slot = this->findSlot(handle);
    return slot == nullptr ? nullptr : &const_cast<Slot *>(slot)->value;
  }

  const T *find(Handle<Tag> handle) const {
    const Slot *slot = this->findSlot(handle);
    return slot == nullptr ? nullptr : &slot->value;
  }

  std::optional<T> erase(Handle<Tag> handle) {
    Slot *slot = const_cast<Slot *>(this->findSlot(handle));
    if (slot == nullptr)
      return std::nullopt;

    T value = std::move(slot->value);
    slot->value = T{};
    slot->alive = false;
    this->freeSlots.push_back(this->indexOf(handle));

    return value;
  }

  template <typename Fn> void forEach(Fn &&fn) {
    for (Slot &slot : this->slots) {
      if (slot.alive)
        fn(slot.value);
    }
  }
};

} // namespace celeste::rhi
