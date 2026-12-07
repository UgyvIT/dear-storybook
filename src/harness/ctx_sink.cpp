#include "ctx_sink.h"

#include <string>
#include <string_view>

namespace dsb::harness {

void SessionSink::OnAction(std::string_view name, std::string_view payload) {
  actions_->Add({.name = std::string(name),
                 .payload = std::string(payload),
                 .frame = state_->frame,
                 .time = state_->time});
}

void SessionSink::OnLog(LogLevel level, std::string_view text) {
  logs_->Add(level, LogSource::kStory, std::string(text));
}

void SessionSink::OnMarkTarget() {
  forced_->MarkTarget();
}

}  // namespace dsb::harness
