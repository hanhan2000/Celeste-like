#pragma once

#include "engine/math/mat3.h"
#include "engine/math/mat4.h"
#include "engine/render/lighting.h"
#include "engine/render/render_view.h"
#include "engine/render/shader.h"
#include "engine/render/shadow_map.h"

#include <string>
#include <vector>

class Mesh;
class Material;
class Transform3D;

class Renderer3D {
private:
  struct DrawItem {
    const Mesh *mesh = nullptr;
    const Material *material = nullptr;
    Mat4 model;
    Mat3 normal;
    Vec3 worldCenter;
    float viewDepth = 0.0f;
    bool castShadow = true;
  };

  std::vector<DrawItem> items;
  RenderView view;
  RenderLighting lighting;

  Shader shadowShader;
  ShadowMap shadowMap;

  bool active = false;
  bool shadowEnabled = false;
  Mat4 lightSpaceMatrix;

  void renderShadowPass();
  void renderOpaquePass();
  void renderTransparentPass();

  void applyCommonUniforms(const Shader &shader) const;
  bool computeLightSpace(Mat4 &out) const;

public:
  bool create(const std::string &assetRoot);
  void destroy();

  void begin(const RenderView &view, const RenderLighting &lighting);
  void draw(const Mesh &mesh, const Material &material,
            const Transform3D &transform, bool castShadow = true);
  void end();
};
