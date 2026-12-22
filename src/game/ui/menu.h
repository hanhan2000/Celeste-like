#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace celeste::game::ui {

class Menu {
public:
  struct Item {
    std::string label;
    std::function<void()> onConfirm;
  };

private:
  std::vector<Item> items;
  std::size_t selected = 0;

public:
  void addItem(std::string label, std::function<void()> onConfirm = {});

  void moveUp();
  void moveDown();
  void confirm();
  void resetSelection() { this->selected = 0; }

  std::size_t getSelectedIndex() const { return this->selected; }

  const std::vector<Item> &getItems() const { return this->items; }
};

} // namespace celeste::game::ui
