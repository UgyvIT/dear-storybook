#include "dsb/mcp/supervisor.h"

#include <cstdint>
#include <format>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/log.h"
#include "dsb/mcp/line_peek.h"

#include "line_framing.h"
#include "pending_requests.h"
#include "rpc_errors.h"
#include "supervisor_replies.h"
#include "worker_link.h"

namespace dsb::mcp {
namespace {

constexpr std::string_view kLogCategory = "mcp";

}  // namespace

struct Supervisor::Impl {
  Impl(ServerInfo info, SupervisorOptions settings)
      : local(std::move(info)), options(std::move(settings)) {}

  // ---- the client's side, on Run's thread

  void HandleClientLine(const std::string& line) {
    const LinePeek peek = PeekLine(line);
    if (peek.kind == LinePeek::Kind::kRequest && RefusedForItsId(peek)) {
      return;  // nothing else: neither a tool of the supervisor's own, nor a new handshake
    }
    const bool local_call = peek.kind == LinePeek::Kind::kRequest && peek.method == "tools/call"
                            && local_tools.contains(peek.tool);
    if (peek.kind == LinePeek::Kind::kInvalid || local_call) {
      if (const std::optional<std::string> reply = local.HandleLine(line)) {
        WriteClient(*reply);
      }
      return;
    }
    const bool initialize = peek.kind == LinePeek::Kind::kRequest && peek.method == "initialize";
    const bool initialized =
        peek.kind == LinePeek::Kind::kNotification && peek.method == "notifications/initialized";
    if (initialize) {
      // A worker started for this line gets the line itself, not an older handshake before it.
      const std::scoped_lock lock(mutex);
      replay_initialize.reset();
      replay_initialized = false;
    }
    Forward(line, peek);
    // Recorded once sent, so that a worker started to take the line does not get it twice; the
    // next one started gets it replayed.
    if (initialize) {
      const std::scoped_lock lock(mutex);
      replay_initialize = ReplayLine(line);
    } else if (initialized) {
      const std::scoped_lock lock(mutex);
      replay_initialized = true;
    }
  }

  // Refuses request `peek` while the worker has not answered one with its id: the client could
  // not tell the two replies apart. Only Run's thread adds requests, so the id stays free.
  bool RefusedForItsId(const LinePeek& peek) {
    std::unique_lock lock(mutex);
    const PendingRequests::Request* pending = in_flight.Find(peek.id);
    if (pending == nullptr) {
      return false;
    }
    const std::string reply = IdInUseReply(peek.id, pending->what);
    lock.unlock();
    WriteClient(reply);
    return true;
  }

  void Forward(const std::string& line, const LinePeek& peek) {
    std::unique_lock lock(mutex);
    const bool request = peek.kind == LinePeek::Kind::kRequest;
    if (Expected<void> ready = EnsureWorker(lock); !ready) {
      lock.unlock();
      if (request) {
        WriteClient(UnstartedReply(peek.id, ready.error()));
      }
      return;
    }
    if (request) {
      in_flight.Add({.id = peek.id, .what = DescribeRequest(peek), .generation = generation});
    }
    worker->Send(line);  // queued: a worker that reads no more does not hold the client up
  }

  void WriteClient(std::string_view line) {
    const std::scoped_lock lock(write_mutex);
    if (client == nullptr || write_failure) {
      return;
    }
    if (Expected<void> written = client->Write(line); !written) {
      LogError(kLogCategory, "{}", written.error().message);
      write_failure = written.error();
    }
  }

  bool WriteFailed() {
    const std::scoped_lock lock(write_mutex);
    return write_failure.has_value();
  }

  // ---- the worker, under `mutex`

  Expected<void> EnsureWorker(std::unique_lock<std::mutex>& lock) {
    if (worker && alive) {
      return {};
    }
    StopWorker(lock);
    return StartWorker();
  }

  Expected<void> StartWorker() {
    const std::uint64_t id = ++generation;
    Expected<std::unique_ptr<WorkerLink>> link = WorkerLink::Start(
        options.worker, [this, id](std::string_view line) { OnWorkerLine(id, line); },
        [this, id](const WorkerExit& exit) { OnWorkerExit(id, exit); });
    if (!link) {
      LogError(kLogCategory, "Could not start the worker: {}", link.error().message);
      return Unexpected(std::move(link).error());
    }
    worker = std::move(link).value();
    alive = true;
    LogInfo(kLogCategory, "Started worker {} (pid {})", id, worker->Id());
    if (replay_initialize) {
      worker->Send(*replay_initialize);
      if (replay_initialized) {
        worker->Send(std::string(kInitializedLine));
      }
    }
    return {};
  }

  // Lets the worker finish and exit, killing it after the timeout; the lock is released while
  // waiting, so that the worker's reader can hand over its last replies.
  void StopWorker(std::unique_lock<std::mutex>& lock) {
    if (!worker) {
      return;
    }
    std::unique_ptr<WorkerLink> old = std::move(worker);
    stopping = generation;
    alive = false;
    lock.unlock();
    old->CloseInput();
    if (!old->Wait(options.stop_timeout)) {
      LogWarn(kLogCategory, "The worker (pid {}) did not stop within {} ms; killing it", old->Id(),
              options.stop_timeout.count());
    }
    old.reset();  // joins the reader, which answers what the worker left unanswered
    lock.lock();
  }

  // ---- the worker's reader thread

  void OnWorkerLine(std::uint64_t id, std::string_view line) {
    // A carriage return inside a line, from a worker that prints beside its protocol lines,
    // cannot go out as one line; written, the refusal would end every later write to the client.
    if (!CheckOutboundLine(line)) {
      LogWarn(kLogCategory, "Dropped a line of the worker's output with a line break inside it");
      return;
    }
    const LinePeek peek = PeekLine(line);
    if (peek.kind == LinePeek::Kind::kResponse) {
      const std::scoped_lock lock(mutex);
      if (!in_flight.Answer(peek.id, id)) {
        LogDebug(kLogCategory, "Dropped the worker's reply to {}", peek.id.dump());
        return;
      }
    }
    WriteClient(line);
  }

  void OnWorkerExit(std::uint64_t id, const WorkerExit& exit) {
    std::vector<PendingRequests::Request> orphans;
    bool asked = false;
    {
      const std::scoped_lock lock(mutex);
      asked = id == stopping;
      if (id == generation) {
        alive = false;
      }
      orphans = in_flight.TakeAll(id);
    }
    const std::string code = exit.exit_code ? std::to_string(*exit.exit_code) : "unknown";
    if (asked) {
      LogInfo(kLogCategory, "Worker {} stopped with exit code {}", id, code);
    } else {
      LogError(kLogCategory,
               "Worker {} exited unasked with exit code {}{}; the next message starts a new one",
               id, code,
               orphans.empty() ? "" : std::format(" while serving {}", orphans.front().what));
    }
    for (const PendingRequests::Request& orphan : orphans) {
      WriteClient(OrphanReply(orphan.id, orphan.what, exit, asked));
    }
  }

  Server local;
  std::set<std::string, std::less<>> local_tools;
  SupervisorOptions options;

  std::mutex write_mutex;  // guards client and write_failure
  Transport* client = nullptr;
  std::optional<Error> write_failure;

  std::mutex mutex;  // guards what follows, except that worker changes on Run's thread only
  std::uint64_t generation = 0;
  std::uint64_t stopping = 0;  // the generation stopped on purpose
  bool alive = false;
  PendingRequests in_flight;
  std::optional<std::string> replay_initialize;
  bool replay_initialized = false;
  std::unique_ptr<WorkerLink> worker;  // last: its reader calls into the members above
};

Supervisor::Supervisor(ServerInfo info, SupervisorOptions options)
    : impl_(std::make_unique<Impl>(std::move(info), std::move(options))) {}

Supervisor::~Supervisor() = default;

Expected<void> Supervisor::AddTool(Tool tool) {
  std::string name = tool.name;
  if (Expected<void> added = impl_->local.AddTool(std::move(tool)); !added) {
    return added;
  }
  impl_->local_tools.insert(std::move(name));
  return {};
}

Expected<void> Supervisor::RestartWorker() {
  std::unique_lock lock(impl_->mutex);
  impl_->StopWorker(lock);
  return impl_->StartWorker();
}

Expected<void> Supervisor::Run(Transport& client) {
  {
    const std::scoped_lock lock(impl_->write_mutex);
    impl_->client = &client;
  }
  {
    std::unique_lock lock(impl_->mutex);
    // Started early so that a broken worker shows in the log at once; a failure is retried
    // with the first message.
    static_cast<void>(impl_->EnsureWorker(lock));
  }
  for (ReadResult read = client.Read(); read.status != ReadStatus::kEnd && !impl_->WriteFailed();
       read = client.Read()) {
    if (read.status == ReadStatus::kOversized) {
      impl_->WriteClient(OversizedLineReply(read.limit));
    } else {
      impl_->HandleClientLine(read.line);
    }
  }
  LogInfo(kLogCategory, "Done serving the client; stopping the worker");
  {
    std::unique_lock lock(impl_->mutex);
    impl_->StopWorker(lock);
  }
  const std::scoped_lock lock(impl_->write_mutex);
  impl_->client = nullptr;
  if (impl_->write_failure) {
    return Unexpected(*impl_->write_failure);
  }
  return {};
}

}  // namespace dsb::mcp
