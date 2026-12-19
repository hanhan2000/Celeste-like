#include "engine/ui/screen_stack.h"

#include "engine/asset/asset_scope.h"
#include "engine/input/input_context.h"
#include "engine/render/canvas2d.h"
#include "engine/render/canvas_item.h"
#include "engine/render/render_space.h"
#include "engine/scenes/scene.h"
#include "engine/scenes/scene_context.h"
#include "engine/ui/screen_context.h"
#include "engine/ui/screen_fade.h"

#include <algorithm>
#include <utility>

constexpr int UI_LAYER = 1;
constexpr int UI_ORDER = 0;
constexpr int UI_FADE_ORDER = 1000;

class ScreenTransitionOverlay : public CanvasItem {
private:
  ScreenFade fade;

public:
  ScreenTransitionOverlay(float width, float height)
      : fade(width, height) {
    this->fade.setLayer(UI_LAYER);
    this->fade.setOrder(UI_FADE_ORDER);
  }

  ScreenFade &getFade() { return this->fade; }

  void draw(Canvas2D &canvas) override { this->fade.draw(canvas); }
};

class ScreenStackCanvasItem : public CanvasItem {
private:
  ScreenStack &stack;

public:
  explicit ScreenStackCanvasItem(ScreenStack &stack) : stack(stack) {
    this->setLayer(UI_LAYER);
    this->setOrder(UI_ORDER);
  }

  void draw(Canvas2D &canvas) override { this->stack.draw(canvas); }
};

ScreenStack::ScreenStack(Scene &scene, SceneContext &context)
    : scene(scene), inputRouter(context.getInputRouter()),
      assetManager(context.getAssets().getManager()) {
  const ViewportConfig config = this->scene.getViewportConfig();

  this->canvasItem = std::make_unique<ScreenStackCanvasItem>(*this);
  this->canvasItem->attach(this->scene.getRenderSpace());

  this->fade = std::make_unique<ScreenTransitionOverlay>(
      static_cast<float>(config.width), static_cast<float>(config.height));
  this->fade->getFade().setOrder(UI_FADE_ORDER);
  this->fade->getFade().setLayer(UI_LAYER);
  this->fade->attach(this->scene.getRenderSpace());
}

ScreenStack::~ScreenStack() {
  for (auto &instance : this->screens) {
    if (instance != nullptr && instance->input != nullptr)
      this->inputRouter.removeContext(*instance->input);
  }
  this->screens.clear();
}

std::unique_ptr<ScreenStack::ScreenInstance>
ScreenStack::createInstance(const ScreenFactory &factory) {
  std::unique_ptr<Screen> screen = factory();
  if (screen == nullptr)
    return nullptr;

  auto instance = std::make_unique<ScreenInstance>();
  instance->assets = std::make_unique<AssetScope>(this->assetManager);
  instance->input = std::make_unique<InputContext>();
  instance->context = std::make_unique<ScreenContext>(
      *this, *instance->input, *instance->assets);

  if (!screen->onLoad(*instance->context))
    return nullptr;

  instance->screen = std::move(screen);
  return instance;
}

void ScreenStack::activate(std::unique_ptr<ScreenInstance> instance,
                           bool modal) {
  Screen &screen = *instance->screen;
  this->inputRouter.pushContext(*instance->input, modal);
  this->screens.push_back(std::move(instance));
  screen.onEnter();
}

bool ScreenStack::push(ScreenFactory factory,
                       ScreenTransitionSpec transition, bool modal) {
  if (this->phase != Phase::Idle || !factory)
    return false;

  if (transition.fadeOutSeconds <= 0.0f &&
      transition.fadeInSeconds <= 0.0f) {
    std::unique_ptr<ScreenInstance> instance =
        this->createInstance(factory);
    if (instance == nullptr)
      return false;

    this->activate(std::move(instance), modal);
    return true;
  }

  this->pendingFactory = std::move(factory);
  this->pendingModal = modal;
  this->pendingOperation = PendingOperation::Push;
  this->transition = transition;
  this->phase = Phase::FadingOut;
  this->phaseTime = 0.0f;
  this->inputLock.emplace(this->inputRouter.lock());
  this->fade->getFade().fadeTo(1.0f, transition.fadeOutSeconds);
  return true;
}

bool ScreenStack::replace(ScreenFactory factory,
                          ScreenTransitionSpec transition) {
  if (this->phase != Phase::Idle || this->screens.empty() || !factory)
    return false;

  this->pendingFactory = std::move(factory);
  this->pendingModal = true;
  this->pendingOperation = PendingOperation::Replace;
  this->transition = transition;
  this->phase = Phase::FadingOut;
  this->phaseTime = 0.0f;
  this->inputLock.emplace(this->inputRouter.lock());

  this->screens.back()->screen->onExit();
  this->fade->getFade().fadeTo(1.0f, transition.fadeOutSeconds);
  return true;
}

void ScreenStack::removeTopScreen() {
  if (this->screens.empty())
    return;

  std::unique_ptr<ScreenInstance> top = std::move(this->screens.back());
  this->screens.pop_back();

  this->inputRouter.removeContext(*top->input);
}

bool ScreenStack::pop(ScreenTransitionSpec transition) {
  if (this->phase != Phase::Idle || this->screens.size() <= 1)
    return false;

  if (transition.fadeOutSeconds <= 0.0f &&
      transition.fadeInSeconds <= 0.0f) {
    std::unique_ptr<ScreenInstance> top = std::move(this->screens.back());
    this->screens.pop_back();

    top->screen->onExit();
    this->inputRouter.removeContext(*top->input);
    return true;
  }

  this->pendingFactory = nullptr;
  this->pendingOperation = PendingOperation::Pop;
  this->transition = transition;
  this->phase = Phase::FadingOut;
  this->phaseTime = 0.0f;
  this->inputLock.emplace(this->inputRouter.lock());

  this->screens.back()->screen->onExit();
  this->fade->getFade().fadeTo(1.0f, transition.fadeOutSeconds);
  return true;
}

void ScreenStack::update(double dt) {
  if (!this->screens.empty())
    this->screens.back()->screen->update(dt);

  this->fade->getFade().update(static_cast<float>(dt));

  if (this->phase == Phase::FadingOut) {
    this->phaseTime += static_cast<float>(dt);

    const float duration = this->transition.fadeOutSeconds;
    const float fadeAlpha =
        duration > 0.0f
            ? std::min(1.0f, this->phaseTime / duration)
            : 1.0f;

    if (fadeAlpha < 1.0f)
      return;

    const PendingOperation operation = this->pendingOperation;
    this->pendingOperation = PendingOperation::None;

    if (operation == PendingOperation::Replace ||
        operation == PendingOperation::Push) {
      std::unique_ptr<ScreenInstance> next =
          this->createInstance(this->pendingFactory);
      this->pendingFactory = nullptr;

      if (next == nullptr) {
        if (operation == PendingOperation::Replace &&
            !this->screens.empty())
          this->screens.back()->screen->onEnter();

        this->pendingModal = true;
        this->phase = Phase::FadingIn;
        this->phaseTime = 0.0f;
        this->fade->getFade().fadeTo(0.0f, this->transition.fadeInSeconds);
        return;
      }

      if (operation == PendingOperation::Replace)
        this->removeTopScreen();

      this->activate(std::move(next), operation == PendingOperation::Replace
                                          ? true
                                          : this->pendingModal);
    } else if (operation == PendingOperation::Pop) {
      this->removeTopScreen();
    } else {
      this->phase = Phase::Idle;
      this->fade->getFade().snapTo(0.0f);
      this->inputLock.reset();
      return;
    }

    this->pendingModal = true;
    this->phase = Phase::FadingIn;
    this->phaseTime = 0.0f;
    this->fade->getFade().fadeTo(0.0f, this->transition.fadeInSeconds);
    return;
  }

  if (this->phase == Phase::FadingIn) {
    this->phaseTime += static_cast<float>(dt);

    const float duration = this->transition.fadeInSeconds;
    const float progress =
        duration > 0.0f
            ? std::min(1.0f, this->phaseTime / duration)
            : 1.0f;

    if (progress >= 1.0f) {
      this->phase = Phase::Idle;
      this->fade->getFade().snapTo(0.0f);
      this->inputLock.reset();
    }
  }
}

void ScreenStack::draw(Canvas2D &canvas) const {
  for (const auto &instance : this->screens) {
    if (instance != nullptr && instance->screen != nullptr)
      instance->screen->draw(canvas);
  }
}

Screen *ScreenStack::getTopScreen() const {
  if (this->screens.empty())
    return nullptr;

  return this->screens.back()->screen.get();
}
