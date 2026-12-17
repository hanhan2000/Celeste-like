#include "game/asset/map_asset.h"
#include "engine/asset/asset.h"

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

  float getFloat(const std::string &key, float fallback = 0.0f) const;

  bool getBool(const std::string &key, bool fallback = false) const;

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

float Element::getFloat(const std::string &key, float fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  if (const auto *value = std::get_if<float>(&it->second))
    return *value;
  if (const auto *value = std::get_if<int32_t>(&it->second))
    return static_cast<float>(*value);
  if (const auto *value = std::get_if<int16_t>(&it->second))
    return static_cast<float>(*value);
  if (const auto *value = std::get_if<uint8_t>(&it->second))
    return static_cast<float>(*value);

  return fallback;
}

bool Element::getBool(const std::string &key, bool fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  if (const auto *value = std::get_if<bool>(&it->second))
    return *value;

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

static std::vector<char> readCells(const Element *node, int cols, int rows) {
  std::vector<char> cells(static_cast<size_t>(cols) * rows, '0');
  if (node == nullptr)
    return cells;

  std::istringstream stream(node->getString("innerText"));
  std::string line;

  for (int row = 0; row < rows && std::getline(stream, line); ++row) {
    const int end = std::min(cols, static_cast<int>(line.size()));

    for (int col = 0; col < end; ++col)
      cells[static_cast<size_t>(row) * cols + col] = line[col];
  }

  return cells;
}

static SceneryLayerData readSceneryLayer(const Element *node, int cols,
                                         int rows) {
  if (node == nullptr)
    return {};

  const std::string text = node->getString("innerText");
  if (text.find_first_not_of(" \r\n\t") == std::string::npos)
    return {};

  SceneryLayerData layer;
  layer.cols = cols;
  layer.rows = rows;
  layer.tiles.assign(static_cast<size_t>(cols) * rows, -1);

  std::istringstream stream(text);
  std::string line;

  for (int row = 0; row < rows && std::getline(stream, line); ++row) {
    std::istringstream tokens(line);
    std::string token;
    int col = 0;

    while (col < cols && std::getline(tokens, token, ',')) {
      if (!token.empty())
        layer.tiles[static_cast<size_t>(row) * cols + col] = std::stoi(token);

      ++col;
    }
  }

  return layer;
}

static std::vector<DecalData> readDecals(const Element *node) {
  std::vector<DecalData> decals;
  if (node == nullptr)
    return decals;

  for (const auto &child : node->children) {
    if (child.name != "decal")
      continue;

    DecalData decal;
    decal.x = child.getFloat("x");
    decal.y = child.getFloat("y");
    decal.scaleX = child.getFloat("scaleX", 1.0f);
    decal.scaleY = child.getFloat("scaleY", 1.0f);
    decal.texture = child.getString("texture");

    if (decal.texture.empty())
      continue;

    decals.push_back(std::move(decal));
  }

  return decals;
}

static EntityData::AttributeValue convertEntityAttribute(
    const std::variant<bool, uint8_t, int16_t, int32_t, float, std::string>
        &value) {
  return std::visit(
      [](const auto &item) -> EntityData::AttributeValue {
        using T = std::decay_t<decltype(item)>;

        if constexpr (std::is_same_v<T, uint8_t> ||
                      std::is_same_v<T, int16_t> || std::is_same_v<T, int32_t>)
          return static_cast<int>(item);
        else
          return item;
      },
      value);
}

static std::vector<EntityData> readEntities(const Element *node) {
  std::vector<EntityData> entities;
  if (node == nullptr)
    return entities;

  for (const auto &child : node->children) {
    EntityData entity;
    entity.name = child.name;
    entity.x = child.getFloat("x");
    entity.y = child.getFloat("y");
    entity.width = child.getFloat("width");
    entity.height = child.getFloat("height");

    for (const auto &[key, value] : child.attributes)
      entity.attributes.emplace(key, convertEntityAttribute(value));

    for (const auto &nodeChild : child.children) {
      if (nodeChild.name != "node")
        continue;

      EntityNodeData entityNode;
      entityNode.x = nodeChild.getFloat("x");
      entityNode.y = nodeChild.getFloat("y");
      entity.nodes.push_back(entityNode);
    }

    entities.push_back(std::move(entity));
  }

  return entities;
}

bool EntityData::getBool(const std::string &key, bool fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  const auto *value = std::get_if<bool>(&it->second);
  return value != nullptr ? *value : fallback;
}

int EntityData::getInt(const std::string &key, int fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  if (const auto *value = std::get_if<int>(&it->second))
    return *value;
  if (const auto *value = std::get_if<float>(&it->second))
    return static_cast<int>(*value);

  return fallback;
}

float EntityData::getFloat(const std::string &key, float fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  if (const auto *value = std::get_if<float>(&it->second))
    return *value;
  if (const auto *value = std::get_if<int>(&it->second))
    return static_cast<float>(*value);

  return fallback;
}

std::string EntityData::getString(const std::string &key,
                                  const std::string &fallback) const {
  const auto it = this->attributes.find(key);
  if (it == this->attributes.end())
    return fallback;

  const auto *value = std::get_if<std::string>(&it->second);
  return value != nullptr ? *value : fallback;
}

static void readStyleLayers(const Element *section,
                            std::vector<StyleLayerData> &layers) {
  if (section == nullptr)
    return;

  for (const auto &node : section->children) {
    if (node.name != "parallax")
      continue;
    if (!node.getString("blendmode").empty())
      continue;
    if (node.getFloat("speedx") != 0.0f || node.getFloat("speedy") != 0.0f)
      continue;

    StyleLayerData layer;
    layer.texture = node.getString("texture");
    if (layer.texture.empty())
      continue;

    layer.x = node.getFloat("x");
    layer.y = node.getFloat("y");
    layer.scrollX = node.getFloat("scrollx");
    layer.scrollY = node.getFloat("scrolly");
    layer.alpha = node.getFloat("alpha", 1.0f);
    layer.loopX = node.getBool("loopx");
    layer.loopY = node.getBool("loopy");

    layers.push_back(std::move(layer));
  }
}

bool MapAsset::load(AssetManager &assetManager, const std::string &path) {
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

    level.resizeCells(level.getWidth() / 8, level.getHeight() / 8);
    level.resizeBackgroundCells(level.getWidth() / 8, level.getHeight() / 8);

    const std::vector<char> solidCells =
        readCells(node.find("solids"), level.getCols(), level.getRows());
    const std::vector<char> backgroundCells =
        readCells(node.find("bg"), level.getCols(), level.getRows());

    for (int row = 0; row < level.getRows(); ++row) {
      for (int col = 0; col < level.getCols(); ++col) {
        const size_t i = static_cast<size_t>(row) * level.getCols() + col;

        level.setCell(col, row, solidCells[i]);
        level.setBackgroundCell(col, row, backgroundCells[i]);
      }
    }

    level.setBackgroundScenery(readSceneryLayer(
        node.find("bgtiles"), level.getCols(), level.getRows()));
    level.setForegroundScenery(readSceneryLayer(
        node.find("fgtiles"), level.getCols(), level.getRows()));
    level.setBackgroundDecals(readDecals(node.find("bgdecals")));
    level.setForegroundDecals(readDecals(node.find("fgdecals")));
    level.setEntities(readEntities(node.find("entities")));

    this->levels.push_back(std::move(level));
  }

  const Element *styleNode = root.find("Style");
  if (styleNode != nullptr) {
    readStyleLayers(styleNode->find("Backgrounds"), this->styleBackgrounds);
    readStyleLayers(styleNode->find("Foregrounds"), this->styleForegrounds);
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
