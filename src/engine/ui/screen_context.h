#pragma once

class AssetScope;
class InputContext;
class ScreenStack;

class ScreenContext {
private:
  ScreenStack &stack;
  InputContext &input;
  AssetScope &assets;

public:
  ScreenContext(ScreenStack &stack, InputContext &input, AssetScope &assets)
      : stack(stack), input(input), assets(assets) {}

  ScreenStack &getStack() const { return this->stack; }

  InputContext &getInput() const { return this->input; }

  AssetScope &getAssets() const { return this->assets; }
};
