#pragma once

enum class CullMode {
  None,
  Back,
  Front,
};

struct RenderState {
  bool depthTest = true;
  bool depthWrite = true;
  bool blend = false;
  CullMode cull = CullMode::Back;

  void apply() const;
};
