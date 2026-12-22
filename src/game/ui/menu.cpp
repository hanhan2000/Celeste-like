#include "game/ui/menu.h"

#include <utility>

namespace celeste::game::ui {

void Menu::addItem(std::string label, std::function<void()> onConfirm) {
  this->items.push_back({std::move(label), std::move(onConfirm)});
}

void Menu::moveUp() {
  if (this->items.empty())
    return;

  this->selected =
      this->selected == 0 ? this->items.size() - 1 : this->selected - 1;
}

void Menu::moveDown() {
  if (this->items.empty())
    return;

  this->selected = (this->selected + 1) % this->items.size();
}

void Menu::confirm() {
  if (this->items.empty())
    return;

  const auto &onConfirm = this->items[this->selected].onConfirm;
  if (onConfirm)
    onConfirm();
}

} // namespace celeste::game::ui
