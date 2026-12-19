#include "engine/render/renderer3d.h"

#include "engine/core/transform.h"
#include "engine/render/material.h"
#include "engine/render/mesh.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <glad/gl.h>
#include <limits>

bool Renderer3D::create(const std::string &assetRoot) {
  this->destroy();

  if (!this->shadowShader.load(assetRoot + "/shaders/3d/shadow.vert",
                               assetRoot + "/shaders/3d/shadow.frag"))
    return false;

  if (!this->shadowMap.create(2048)) {
    this->shadowShader.destroy();
    return false;
  }

  return true;
}

void Renderer3D::destroy() {
  this->shadowMap.destroy();
  this->shadowShader.destroy();
  this->items.clear();
}

void Renderer3D::begin(const RenderView &view,
                       const RenderLighting &lighting) {
  this->view = view;
  this->lighting = lighting;
  this->items.clear();
  this->active = true;
  this->shadowEnabled = false;

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  glDepthMask(GL_TRUE);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glFrontFace(GL_CCW);
  glDisable(GL_BLEND);
}

void Renderer3D::draw(const Mesh &mesh, const Material &material,
                      const Transform3D &transform, bool castShadow) {
  if (!this->active)
    return;

  DrawItem item;
  item.mesh = &mesh;
  item.material = &material;
  item.model = transform.getModelMatrix();
  item.normal = Mat3::normalMatrix(item.model);
  item.worldCenter = item.model.transformPoint(mesh.getBoundsCenter());
  item.viewDepth = -this->view.view.transformPoint(item.worldCenter).z;
  item.castShadow = castShadow;
  this->items.push_back(item);
}

bool Renderer3D::computeLightSpace(Mat4 &out) const {
  Vec3 boundsMin{std::numeric_limits<float>::max(),
                 std::numeric_limits<float>::max(),
                 std::numeric_limits<float>::max()};
  Vec3 boundsMax{std::numeric_limits<float>::lowest(),
                 std::numeric_limits<float>::lowest(),
                 std::numeric_limits<float>::lowest()};
  bool hasBounds = false;

  for (const DrawItem &item : this->items) {
    if (item.mesh == nullptr)
      continue;

    const Vec3 &min = item.mesh->getBoundsMin();
    const Vec3 &max = item.mesh->getBoundsMax();

    for (int x = 0; x < 2; x++) {
      for (int y = 0; y < 2; y++) {
        for (int z = 0; z < 2; z++) {
          const Vec3 corner = item.model.transformPoint(
              {x == 0 ? min.x : max.x, y == 0 ? min.y : max.y,
               z == 0 ? min.z : max.z});
          boundsMin.x = std::min(boundsMin.x, corner.x);
          boundsMin.y = std::min(boundsMin.y, corner.y);
          boundsMin.z = std::min(boundsMin.z, corner.z);
          boundsMax.x = std::max(boundsMax.x, corner.x);
          boundsMax.y = std::max(boundsMax.y, corner.y);
          boundsMax.z = std::max(boundsMax.z, corner.z);
          hasBounds = true;
        }
      }
    }
  }

  if (!hasBounds)
    return false;

  const Vec3 center = (boundsMin + boundsMax) * 0.5f;
  const float radius =
      std::max((boundsMax - boundsMin).length() * 0.5f, 0.5f);

  Vec3 lightDirection = this->lighting.lightDirection.normalized();
  if (lightDirection.length() <= 0.0001f)
    lightDirection = {0.0f, -1.0f, 0.0f};

  Vec3 up{0.0f, 1.0f, 0.0f};
  if (std::abs(Vec3::dot(lightDirection, up)) > 0.99f)
    up = {0.0f, 0.0f, 1.0f};

  const float distance = radius * 2.0f + 1.0f;
  const Vec3 lightPosition = center - lightDirection * distance;
  const Mat4 lightView = Mat4::lookAt(lightPosition, center, up);
  const Mat4 lightProjection = Mat4::orthographic(
      -radius, radius, -radius, radius, 0.1f, radius * 4.0f + 10.0f);

  out = lightProjection * lightView;
  return true;
}

void Renderer3D::renderShadowPass() {
  GLint previousFramebuffer = 0;
  GLint previousViewport[4] = {0, 0, 0, 0};
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);
  glGetIntegerv(GL_VIEWPORT, previousViewport);

  this->shadowMap.bind();

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  glDepthMask(GL_TRUE);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glFrontFace(GL_CCW);
  glDisable(GL_BLEND);
  glClear(GL_DEPTH_BUFFER_BIT);

  this->shadowShader.use();
  this->shadowShader.setMat4("uLightSpaceMatrix", this->lightSpaceMatrix);

  for (const DrawItem &item : this->items) {
    if (!item.castShadow || item.mesh == nullptr || item.material == nullptr)
      continue;
    if (item.material->getRenderState().blend)
      continue;

    this->shadowShader.setMat4("uModel", item.model);
    item.mesh->draw();
  }

  glBindFramebuffer(GL_FRAMEBUFFER, previousFramebuffer);
  glViewport(previousViewport[0], previousViewport[1], previousViewport[2],
             previousViewport[3]);
}

void Renderer3D::applyCommonUniforms(const Shader &shader) const {
  shader.setMat4("uViewProjection", this->view.projection * this->view.view);
  shader.setVec3("uCameraPosition", this->view.position);
  shader.setVec3("uLightDirection", this->lighting.lightDirection);
  shader.setVec3("uLightColor", this->lighting.hasDirectional
                                    ? this->lighting.lightColor
                                    : Vec3{});
  shader.setVec3("uAmbientColor", this->lighting.ambient);

  if (this->shadowEnabled) {
    shader.setInt("uHasShadow", 1);
    shader.setMat4("uLightSpaceMatrix", this->lightSpaceMatrix);
    shader.setInt("uShadowMap", 1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, this->shadowMap.getDepthTexture());
    glActiveTexture(GL_TEXTURE0);
  } else {
    shader.setInt("uHasShadow", 0);
  }
}

void Renderer3D::renderOpaquePass() {
  std::vector<const DrawItem *> opaque;
  for (const DrawItem &item : this->items) {
    if (item.material == nullptr || item.mesh == nullptr)
      continue;
    if (item.material->getRenderState().blend)
      continue;

    opaque.push_back(&item);
  }

  std::stable_sort(opaque.begin(), opaque.end(),
                   [](const DrawItem *a, const DrawItem *b) {
                     if (a->material != b->material)
                       return std::less<const Material *>{}(a->material,
                                                            b->material);
                     return a->viewDepth < b->viewDepth;
                   });

  const Material *current = nullptr;
  for (const DrawItem *item : opaque) {
    if (item->material != current) {
      current = item->material;
      current->bind();
      this->applyCommonUniforms(current->getShader());
    }

    const Shader &shader = current->getShader();
    shader.setMat4("uModel", item->model);
    shader.setMat3("uNormalMatrix", item->normal);
    item->mesh->draw();
  }
}

void Renderer3D::renderTransparentPass() {
  std::vector<const DrawItem *> transparent;
  for (const DrawItem &item : this->items) {
    if (item.material == nullptr || item.mesh == nullptr)
      continue;
    if (!item.material->getRenderState().blend)
      continue;

    transparent.push_back(&item);
  }

  std::stable_sort(transparent.begin(), transparent.end(),
                   [](const DrawItem *a, const DrawItem *b) {
                     return a->viewDepth > b->viewDepth;
                   });

  const Material *current = nullptr;
  for (const DrawItem *item : transparent) {
    if (item->material != current) {
      current = item->material;
      current->bind();
      this->applyCommonUniforms(current->getShader());

      glDepthMask(GL_FALSE);
      glEnable(GL_BLEND);
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    const Shader &shader = current->getShader();
    shader.setMat4("uModel", item->model);
    shader.setMat3("uNormalMatrix", item->normal);
    item->mesh->draw();
  }

  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
}

void Renderer3D::end() {
  if (!this->active)
    return;

  this->active = false;
  if (this->items.empty())
    return;

  this->shadowEnabled = this->lighting.hasDirectional &&
                        this->lighting.castShadow &&
                        this->computeLightSpace(this->lightSpaceMatrix);

  if (this->shadowEnabled)
    this->renderShadowPass();

  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  glDepthMask(GL_TRUE);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);
  glFrontFace(GL_CCW);
  glDisable(GL_BLEND);

  this->renderOpaquePass();
  this->renderTransparentPass();

  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
}
