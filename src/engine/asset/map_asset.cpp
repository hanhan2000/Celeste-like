#include "map_asset.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <ios>
#include <sstream>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <variant>
#include <vector>

class BinaryReader {
private:
  std::vector<uint8_t> data;
  size_t position = 0;
  bool valid = true;

  std::vector<uint8_t> takeRaw(size_t count);

  uint64_t readVarLength();

public:
  bool load(const std::string &path);

  bool take(void *out, size_t count);

  uint8_t readU8();

  uint16_t readU16();
  int16_t readI16();

  int32_t readI32();

  float readF32();

  std::string readString();
  std::string readRLE();

  size_t getPosition() const { return this->position; }
  size_t getSize() const { return this->data.size(); }

  bool isValid() const { return this->valid; }
  bool isEnd() const { return this->position >= this->data.size(); }

  void invalidate() { this->valid = false; }
};

struct Element {
  std::string name;
  std::unordered_map<std::string, std::variant<bool, uint8_t, int16_t, int32_t,
                                               float, std::string>>
      attributes;
  std::vector<Element> children;

  bool has(const std::string &key) const {
    return this->attributes.find(key) != this->attributes.end();
  }

  int getInt(const std::string &key, int fallback = 0) const;

  std::string getString(const std::string &key,
                        const std::string &fallback = "") const;

  const Element *find(const std::string &name) const;
};

class BinaryPacker {
private:
  static const std::string &lookupAt(const std::vector<std::string> &lookup,
                                     size_t index);

  static std::variant<bool, uint8_t, int16_t, int32_t, float, std::string>
  readValue(BinaryReader &reader, uint8_t type,
            const std::vector<std::string> &lookup);

  static Element readElement(BinaryReader &reader,
                             const std::vector<std::string> &lookup);

public:
  static bool load(const std::string &path, Element &out);
};

std::vector<uint8_t> BinaryReader::takeRaw(size_t count) {
  if (!this->valid || this->position + count > this->data.size()) {
    this->valid = false;
    return {};
  }

  const auto begin =
      this->data.begin() + static_cast<ptrdiff_t>(this->position);
  const auto end = begin + static_cast<ptrdiff_t>(count);
  this->position += count;

  return std::vector<uint8_t>(begin, end);
}

uint64_t BinaryReader::readVarLength() {
  uint64_t result = 0;
  int shift = 0;

  while (true) {
    const uint8_t byte = this->readU8();
    result |= static_cast<uint64_t>(byte & 0x7f) << shift;

    if ((byte & 0x80) == 0)
      return result;

    shift += 7;
    if (shift >= 64) {
      this->valid = false;
      return result;
    }
  }
}

bool BinaryReader::load(const std::string &path) {
  std::ifstream file(path, std::ios::binary | std::ios::ate);
  if (!file.is_open())
    return false;

  const std::streamsize size = file.tellg();
  file.seekg(0, std::ios::beg);

  this->data.resize(static_cast<size_t>(size));
  if (!file.read(reinterpret_cast<char *>(this->data.data()), size)) {
    this->valid = false;
    return false;
  }

  this->position = 0;
  this->valid = true;

  return true;
}

bool BinaryReader::take(void *out, size_t count) {
  if (!this->valid || this->position + count > this->data.size()) {
    this->valid = false;
    return false;
  }

  std::memcpy(out, this->data.data() + this->position, count);
  this->position += count;

  return true;
}

uint8_t BinaryReader::readU8() {
  uint8_t value = 0;
  this->take(&value, 1);
  return value;
}

uint16_t BinaryReader::readU16() {
  uint8_t raw[2] = {};
  this->take(raw, 2);
  return static_cast<uint16_t>(raw[0] | (raw[1] << 8));
}

int16_t BinaryReader::readI16() {
  return static_cast<int16_t>(this->readU16());
}

int32_t BinaryReader::readI32() {
  uint8_t raw[4] = {};
  this->take(raw, 4);
  return static_cast<uint32_t>(static_cast<uint32_t>(raw[0]) |
                               static_cast<uint32_t>(raw[1] << 8) |
                               static_cast<uint32_t>(raw[2] << 16) |
                               static_cast<uint32_t>(raw[3] << 24));
}

float BinaryReader::readF32() {
  const int32_t bits = this->readI32();
  float value = 0.0f;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

std::string BinaryReader::readString() {
  const auto bytes = this->takeRaw(static_cast<size_t>(this->readVarLength()));
  return std::string(bytes.begin(), bytes.end());
}

std::string BinaryReader::readRLE() {
  const auto bytes = this->takeRaw(this->readU16());

  std::string result;
  result.reserve(bytes.size());

  for (size_t i = 0; i + 1 < bytes.size(); i += 2)
    result.append(bytes[i], static_cast<char>(bytes[i + 1]));

  return result;
}

bool BinaryPacker::load(const std::string &path, Element &out) {
  BinaryReader reader;
  if (!reader.load(path))
    return false;

  if (reader.readString() != "CELESTE MAP")
    return false;

  const std::string package = reader.readString();

  const uint16_t lookupCountForReal = reader.readU16();
  std::vector<std::string> lookup(lookupCountForReal);
  for (auto &item : lookup)
    item = reader.readString();

  out = BinaryPacker::readElement(reader, lookup);
  out.attributes.emplace("package", package);

  return reader.isValid() && reader.isEnd();
}

std::variant<bool, uint8_t, int16_t, int32_t, float, std::string>
BinaryPacker::readValue(BinaryReader &reader, uint8_t type,
                        const std::vector<std::string> &lookup) {
  switch (type) {
  case 0:
    return reader.readU8() != 0;
  case 1:
    return reader.readU8();
  case 2:
    return reader.readI16();
  case 3:
    return reader.readI32();
  case 4:
    return reader.readF32();
  case 5:
    return BinaryPacker::lookupAt(lookup, reader.readU16());
  case 6:
    return reader.readString();
  case 7:
    return reader.readRLE();
  default:
    reader.invalidate(); // 加个方法，让上层能察觉
    return std::string();
  }
}

Element BinaryPacker::readElement(BinaryReader &reader,
                                  const std::vector<std::string> &lookup) {
  Element element;
  element.name = BinaryPacker::lookupAt(lookup, reader.readU16());

  const uint8_t attributeCount = reader.readU8();
  for (uint8_t i = 0; i < attributeCount; ++i) {
    const std::string key = BinaryPacker::lookupAt(lookup, reader.readU16());
    const uint8_t type = reader.readU8();
    element.attributes.emplace(key,
                               BinaryPacker::readValue(reader, type, lookup));
  }

  const uint16_t childCount = reader.readU16();
  element.children.reserve(childCount);
  for (uint16_t i = 0; i < childCount; ++i)
    element.children.push_back(BinaryPacker::readElement(reader, lookup));

  return element;
}

const Element *Element::find(const std::string &name) const {
  for (const auto &child : this->children)
    if (child.name == name)
      return &child;

  return nullptr;
}

std::string Element::getString(const std::string &key,
                               const std::string &fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  if (const auto *value = std::get_if<std::string>(&it->second))
    return *value;

  return fallback;
}

int Element::getInt(const std::string &key, int fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  if (const auto *value = std::get_if<int32_t>(&it->second))
    return static_cast<int>(*value);
  if (const auto *value = std::get_if<int16_t>(&it->second))
    return static_cast<int>(*value);
  if (const auto *value = std::get_if<uint8_t>(&it->second))
    return static_cast<int>(*value);

  return fallback;
}

const std::string &
BinaryPacker::lookupAt(const std::vector<std::string> &lookup, size_t index) {
  static const std::string EMPTY;

  if (index >= lookup.size())
    return EMPTY;

  return lookup[index];
}

static void dumpElement(const Element &element, int depth) {
  const std::string pad(static_cast<size_t>(depth) * 2, ' ');

  std::printf("%s<%s", pad.c_str(), element.name.c_str());

  for (const auto &[key, value] : element.attributes) {
    std::visit(
        [&](const auto &v) {
          using T = std::decay_t<decltype(v)>;

          if constexpr (std::is_same_v<T, std::string>) {
            if (v.size() > 60)
              std::printf(" %s=<%zu chars>", key.c_str(), v.size());
            else
              std::printf(" %s=\"%s\"", key.c_str(), v.c_str());
          } else if constexpr (std::is_same_v<T, bool>) {
            std::printf(" %s=%s", key.c_str(), v ? "true" : "false");
          } else if constexpr (std::is_same_v<T, float>) {
            std::printf(" %s=%g", key.c_str(), static_cast<double>(v));
          } else {
            std::printf(" %s=%lld", key.c_str(), static_cast<long long>(v));
          }
        },
        value);
  }

  if (element.children.empty()) {
    std::printf("/>\n");
    return;
  }

  std::printf(">\n");

  for (const auto &child : element.children)
    dumpElement(child, depth + 1);

  std::printf("%s</%s>\n", pad.c_str(), element.name.c_str());
}

bool MapAsset::load(const std::string &path) {
  Element root;
  if (!BinaryPacker::load(path, root))
    return false;

  dumpElement(root, 0);

  const Element *levelsNode = root.find("levels");
  if (levelsNode == nullptr)
    return false;

  for (const auto &node : levelsNode->children) {
    Level level;
    level.setName(node.getString("name"));
    level.setX(node.getInt("x"));
    level.setY(node.getInt("y"));
    level.setWidth(node.getInt("width"));
    level.setHeight(node.getInt("height"));

    level.setCols(level.getWidth() / 8);
    level.setRows(level.getHeight() / 8);

    const Element *solidNode = node.find("solids");
    if (solidNode == nullptr)
      continue;

    level.getCells().assign(
        static_cast<size_t>(level.getCols() * level.getRows()), '0');

    std::istringstream stream(solidNode->getString("innerText"));
    std::string line;

    for (int row = 0; row < level.getRows() && std::getline(stream, line);
         ++row) {
      const int end = std::min(level.getCols(), static_cast<int>(line.size()));

      for (int col = 0; col < end; ++col) {
        level.getCells()[static_cast<size_t>(row) * level.getCols() + col] =
            line[col];
      }
    }

    this->levels.push_back(std::move(level));
  }

  return !this->levels.empty();
}

bool Level::isSolid(int col, int row) const {
  if (col < 0 || row < 0 || col >= this->cols || row >= this->rows)
    return true;

  return this->cells[static_cast<size_t>(row) * this->cols + col] != '0';
}

bool Level::isSolidAt(int worldX, int worldY) const {
  return this->isSolid(static_cast<int>(std::floor((worldX - this->x) / 8.0f)),
                       static_cast<int>(std::floor((worldY - this->y) / 8.0f)));
}

bool Level::isSolidRect(float x, float y, float width, float height) const {
  const int left = static_cast<int>(std::floor((x - this->x) / 8.0f));
  const int right =
      static_cast<int>(std::floor((x + width - 1.0f - this->x) / 8.0f));

  const int top = static_cast<int>(std::floor((y - this->y) / 8.0f));
  const int bottom =
      static_cast<int>(std::floor((y + height - 1.0f - this->y) / 8.0f));

  for (int row = top; row <= bottom; row++) {
    for (int col = left; col <= right; col++) {
      if (!this->isSolid(col, row))
        continue;

      return true;
    }
  }

  return false;
}
