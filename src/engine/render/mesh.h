#pragma once

#include "engine/asset/asset.h"
#include "engine/math/vec.h"
#include "engine/math/vec.h"

#include <cstdint>
#include <vector>

struct Vertex3D {
  Vec3 position;
  Vec3 normal;
  Vec2 uv;
};

struct MeshData {
  std::vector<Vertex3D> vertices;
  std::vector<uint32_t> indices;
  Vec3 boundsMin;
  Vec3 boundsMax;
};

class Mesh : public Asset {
public:
  static constexpr const char *TYPE_NAME = "mesh";

private:
  unsigned int vao = 0;
  unsigned int vbo = 0;
  unsigned int ebo = 0;
  uint32_t indexCount = 0;

  Vec3 boundsMin;
  Vec3 boundsMax;

public:
  Mesh() = default;
  ~Mesh() override;

  Mesh(const Mesh &) = delete;
  Mesh &operator=(const Mesh &) = delete;

  bool load(AssetManager &assetManager, const std::string &path) override;

  bool create(const MeshData &data);
  void destroy();

  void draw() const;

  uint32_t getIndexCount() const { return this->indexCount; }
  const Vec3 &getBoundsMin() const { return this->boundsMin; }
  const Vec3 &getBoundsMax() const { return this->boundsMax; }
  Vec3 getBoundsCenter() const {
    return (this->boundsMin + this->boundsMax) * 0.5f;
  }
};
