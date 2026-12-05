#include "dsb/app_ui/workbench.h"

#include <utility>

#include "workbench_ui.h"

namespace dsb::app_ui {

Workbench::Workbench(const services::WorkbenchService& service, WorkbenchOptions options)
    : ui_(std::make_unique<WorkbenchUi>(service, std::move(options))) {}

Workbench::Workbench(Workbench&&) noexcept = default;
Workbench& Workbench::operator=(Workbench&&) noexcept = default;
Workbench::~Workbench() = default;

void Workbench::Setup(float content_scale) {
  ui_->Setup(content_scale);
}

void Workbench::Frame() {
  ui_->Frame();
}

bool Workbench::WantsContinuousFrames() const {
  return ui_->WantsContinuousFrames();
}

}  // namespace dsb::app_ui
