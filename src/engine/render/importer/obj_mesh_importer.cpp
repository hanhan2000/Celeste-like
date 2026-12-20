#include "engine/render/importer/obj_mesh_importer.h"

#include "engine/asset/asset.h"
#include "engine/render/mesh_data.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace celeste::render {

using namespace celeste::math;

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

std::vector<std::string> ObjMeshImporter::getExtensions() const {
  return {"obj"};
}

bool ObjMeshImporter::import(asset::AssetManager &assetManager,
                             const std::string &path, Mesh &mesh) const {
  MeshData data;
  if (!parseObj(path, data))
    return false;

  return mesh.create(assetManager.getDevice(), data);
}

} // namespace celeste::render
