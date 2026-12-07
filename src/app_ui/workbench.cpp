#include "dsb/app_ui/workbench.h"

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include "settings.h"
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

void Workbench::Touch(const TouchPoint& point) {
  ui_->Touch(point);
}

bool Workbench::WantsKeyboard() const {
  return ui_->WantsKeyboard();
}

void Workbench::Save() {
  ui_->Save();
}

void Workbench::Shutdown() {
  ui_->Shutdown();
}

std::string Workbench::StateJson() const {
  return ui_->StateJson();
}

WindowSize Workbench::SavedWindowSize() const {
  return ui_->SavedWindowSize();
}

std::filesystem::path Workbench::DefaultSettingsDirectory(std::string_view program) {
  return SettingsDirectory(program);
}

}  // namespace dsb::app_ui
