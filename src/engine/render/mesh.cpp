#include "engine/render/mesh.h"

#include "engine/asset/asset.h"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <glad/gl.h>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::vector<std::string> split(const std::string &text, char delimiter) {
  std::vector<std::string> result;
  std::string part;

  std::istringstream stream(text);
  while (std::getline(stream, part, delimiter))
    result.push_back(part);

  return result;
}

int resolveIndex(const std::string &token, int count) {
  if (token.empty())
    return -1;

  const int value = std::stoi(token);
  if (value > 0)
    return value - 1;

  if (value < 0)
    return count + value;

  return -1;
}

bool parseObj(const std::string &path, MeshData &data) {
  std::ifstream file(path);
  if (!file.is_open())
    return false;

  std::vector<Vec3> positions;
  std::vector<Vec2> uvs;
  std::vector<Vec3> normals;

  std::string line;
  while (std::getline(file, line)) {
    if (line.empty() || line[0] == '#')
      continue;

    std::istringstream stream(line);
    std::string prefix;
    stream >> prefix;

    if (prefix == "v") {
      Vec3 position;
      stream >> position.x >> position.y >> position.z;
      positions.push_back(position);
      continue;
    }

    if (prefix == "vt") {
      float x = 0.0f;
      float y = 0.0f;
      stream >> x >> y;
      uvs.emplace_back(x, y);
      continue;
    }

    if (prefix == "vn") {
      Vec3 normal;
      stream >> normal.x >> normal.y >> normal.z;
      normals.push_back(normal);
      continue;
    }

    if (prefix != "f")
      continue;

    std::vector<std::string> corners;
    std::string corner;
    while (stream >> corner)
      corners.push_back(corner);

    if (corners.size() < 3)
      continue;

    std::vector<Vertex3D> faceVertices;
    faceVertices.reserve(corners.size());

    for (const std::string &cornerToken : corners) {
      const std::vector<std::string> parts = split(cornerToken, '/');
      const int positionIndex =
          parts.size() > 0 ? resolveIndex(parts[0], positions.size()) : -1;
      if (positionIndex < 0 ||
          positionIndex >= static_cast<int>(positions.size()))
        continue;

      Vertex3D vertex;
      vertex.position = positions[static_cast<std::size_t>(positionIndex)];

      if (parts.size() > 1) {
        const int uvIndex = resolveIndex(parts[1], uvs.size());
        if (uvIndex >= 0 && uvIndex < static_cast<int>(uvs.size()))
          vertex.uv = uvs[static_cast<std::size_t>(uvIndex)];
      }

      if (parts.size() > 2) {
        const int normalIndex = resolveIndex(parts[2], normals.size());
        if (normalIndex >= 0 && normalIndex < static_cast<int>(normals.size()))
          vertex.normal = normals[static_cast<std::size_t>(normalIndex)];
      }

      faceVertices.push_back(vertex);
    }

    if (faceVertices.size() < 3)
      continue;

    bool hasNormal = false;
    for (const Vertex3D &vertex : faceVertices) {
      if (vertex.normal.length() > 0.0001f) {
        hasNormal = true;
        break;
      }
    }

    if (!hasNormal) {
      const Vec3 edgeA = faceVertices[1].position - faceVertices[0].position;
      const Vec3 edgeB = faceVertices[2].position - faceVertices[0].position;
      const Vec3 faceNormal = Vec3::cross(edgeA, edgeB).normalized();
      for (Vertex3D &vertex : faceVertices)
        vertex.normal = faceNormal;
    }

    const uint32_t base = static_cast<uint32_t>(data.vertices.size());
    for (const Vertex3D &vertex : faceVertices)
      data.vertices.push_back(vertex);

    for (std::size_t i = 1; i + 1 < faceVertices.size(); i++) {
      data.indices.push_back(base);
      data.indices.push_back(base + static_cast<uint32_t>(i));
      data.indices.push_back(base + static_cast<uint32_t>(i + 1));
    }
  }

  if (data.vertices.empty() || data.indices.empty())
    return false;

  data.boundsMin = data.vertices.front().position;
  data.boundsMax = data.vertices.front().position;
  for (const Vertex3D &vertex : data.vertices) {
    data.boundsMin.x = std::min(data.boundsMin.x, vertex.position.x);
    data.boundsMin.y = std::min(data.boundsMin.y, vertex.position.y);
    data.boundsMin.z = std::min(data.boundsMin.z, vertex.position.z);
    data.boundsMax.x = std::max(data.boundsMax.x, vertex.position.x);
    data.boundsMax.y = std::max(data.boundsMax.y, vertex.position.y);
    data.boundsMax.z = std::max(data.boundsMax.z, vertex.position.z);
  }

  return true;
}

} // namespace

Mesh::~Mesh() { this->destroy(); }

bool Mesh::load(AssetManager &, const std::string &path) {
  MeshData data;
  if (!parseObj(path, data))
    return false;

  return this->create(data);
}

bool Mesh::create(const MeshData &data) {
  this->destroy();

  if (data.vertices.empty() || data.indices.empty())
    return false;

  glGenVertexArrays(1, &this->vao);
  glBindVertexArray(this->vao);

  glGenBuffers(1, &this->vbo);
  glBindBuffer(GL_ARRAY_BUFFER, this->vbo);
  glBufferData(GL_ARRAY_BUFFER, data.vertices.size() * sizeof(Vertex3D),
               data.vertices.data(), GL_STATIC_DRAW);

  glGenBuffers(1, &this->ebo);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->ebo);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               data.indices.size() * sizeof(uint32_t), data.indices.data(),
               GL_STATIC_DRAW);

  const int stride = sizeof(Vertex3D);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void *>(offsetof(Vertex3D, position)));
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void *>(offsetof(Vertex3D, normal)));
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride,
                        reinterpret_cast<const void *>(offsetof(Vertex3D, uv)));
  glEnableVertexAttribArray(2);

  glBindVertexArray(0);

  this->indexCount = static_cast<uint32_t>(data.indices.size());
  this->boundsMin = data.boundsMin;
  this->boundsMax = data.boundsMax;
  return true;
}

void Mesh::destroy() {
  if (this->ebo != 0) {
    glDeleteBuffers(1, &this->ebo);
    this->ebo = 0;
  }

  if (this->vbo != 0) {
    glDeleteBuffers(1, &this->vbo);
    this->vbo = 0;
  }

  if (this->vao != 0) {
    glDeleteVertexArrays(1, &this->vao);
    this->vao = 0;
  }

  this->indexCount = 0;
}

void Mesh::draw() const {
  if (this->vao == 0 || this->indexCount == 0)
    return;

  glBindVertexArray(this->vao);
  glDrawElements(GL_TRIANGLES, this->indexCount, GL_UNSIGNED_INT, nullptr);
}
