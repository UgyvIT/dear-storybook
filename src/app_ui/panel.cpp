#include "panel.h"

#include <string>

#include "dsb/assets/icons.h"

namespace dsb::app_ui {

std::string WindowName(const Panel& panel) {
  std::string name = assets::IconUtf8(panel.Icon());
  name += "  ";
  name += panel.Title();
  name += "###";
  name += panel.Id();
  return name;
}

}  // namespace dsb::app_ui
