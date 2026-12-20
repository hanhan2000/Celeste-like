#pragma once

namespace celeste::asset {
class AssetScope;
}

namespace celeste::input {
class InputContext;
}

namespace celeste::scene {

class SceneLayerStack;

class SceneLayerContext {
private:
  SceneLayerStack &stack;
  input::InputContext &input;
  asset::AssetScope &assets;

public:
  SceneLayerContext(SceneLayerStack &stack, input::InputContext &input,
                    asset::AssetScope &assets)
      : stack(stack), input(input), assets(assets) {}

  SceneLayerStack &getStack() const { return this->stack; }

  input::InputContext &getInput() const { return this->input; }

  asset::AssetScope &getAssets() const { return this->assets; }
};

} // namespace celeste::scene
