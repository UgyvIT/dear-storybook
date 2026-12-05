// Child processes on Windows: CreateProcessW with anonymous pipes inherited through an explicit
// handle list, PeekNamedPipe for timed reads, process handles for exit.

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <algorithm>
#include <array>
#include <filesystem>
#include <format>
#include <string>
#include <utility>
#include <vector>

#include <windows.h>

#include "process_native.h"

namespace dsb::process_native {
namespace {

// The exit code of a process this module killed.
constexpr UINT kKilledExitCode = 1;

Error SystemError(std::string_view what, DWORD code) {
  return Error{.code = ErrorCode::kIo, .message = std::format("{}: Windows error {}", what, code)};
}

std::wstring Wide(std::string_view utf8) {
  if (utf8.empty()) {
    return {};
  }
  const int size =
      ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
  std::wstring wide(static_cast<std::size_t>(size), L'\0');
  ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), wide.data(), size);
  return wide;
}

// Appends `arg` quoted so that CommandLineToArgvW and the C runtime read it back verbatim.
void AppendQuoted(std::wstring& line, const std::wstring& arg) {
  if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
    line += arg;
    return;
  }
  line += L'"';
  std::size_t backslashes = 0;
  for (const wchar_t c : arg) {
    if (c == L'\\') {
      ++backslashes;
      continue;
    }
    // Backslashes before a quote are doubled, and the quote is escaped.
    line.append(c == L'"' ? (backslashes * 2) + 1 : backslashes, L'\\');
    backslashes = 0;
    line += c;
  }
  line.append(backslashes * 2, L'\\');  // they precede the closing quote
  line += L'"';
}

std::wstring CommandLine(const ProcessSpec& spec) {
  std::wstring line;
  AppendQuoted(line, Wide(spec.program));
  for (const std::string& arg : spec.args) {
    line += L' ';
    AppendQuoted(line, Wide(arg));
  }
  return line;
}

// A handle closed on destruction.
class Handle {
 public:
  Handle() = default;
  explicit Handle(HANDLE handle) noexcept : handle_(handle) {}
  Handle(const Handle&) = delete;
  Handle& operator=(const Handle&) = delete;
  Handle(Handle&& other) noexcept : handle_(std::exchange(other.handle_, nullptr)) {}
  Handle& operator=(Handle&& other) noexcept {
    Reset(std::exchange(other.handle_, nullptr));
    return *this;
  }
  ~Handle() { Reset(); }

  [[nodiscard]] HANDLE Get() const noexcept { return handle_; }
  [[nodiscard]] bool Valid() const noexcept { return handle_ != nullptr; }
  void Reset(HANDLE handle = nullptr) noexcept {
    if (handle_ != nullptr) {
      ::CloseHandle(handle_);
    }
    handle_ = handle;
  }

 private:
  HANDLE handle_ = nullptr;
};

struct Pipe {
  Handle read;
  Handle write;
};

// A pipe with one end for the child, inheritable, and one for us: the read end is the child's
// when `child_reads`, else the write end.
Expected<Pipe> MakePipe(bool child_reads) {
  SECURITY_ATTRIBUTES security{.nLength = sizeof(SECURITY_ATTRIBUTES),
                               .lpSecurityDescriptor = nullptr,
                               .bInheritHandle = TRUE};
  HANDLE read = nullptr;
  HANDLE write = nullptr;
  if (::CreatePipe(&read, &write, &security, 0) == 0) {
    return Unexpected(SystemError("Cannot create a pipe", ::GetLastError()));
  }
  Pipe pipe{.read = Handle(read), .write = Handle(write)};
  ::SetHandleInformation(child_reads ? pipe.write.Get() : pipe.read.Get(), HANDLE_FLAG_INHERIT, 0);
  return pipe;
}

// The child's working directory for CreateProcessW: null keeps ours.
LPCWSTR Directory(const ProcessSpec& spec) {
  return spec.working_dir.empty() ? nullptr : spec.working_dir.c_str();
}

Error SpawnError(const ProcessSpec& spec, DWORD code) {
  const bool missing = code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND
                       || code == ERROR_ACCESS_DENIED || code == ERROR_BAD_EXE_FORMAT;
  return Error{.code = missing ? ErrorCode::kNotFound : ErrorCode::kIo,
               .message = std::format("Cannot run '{}': Windows error {}", spec.program, code),
               .context = spec.program};
}

class Win32Child final : public Child {
 public:
  Win32Child(PROCESS_INFORMATION info, Handle input, Handle output, Handle error) noexcept
      : process_(info.hProcess),
        id_(static_cast<int>(info.dwProcessId)),
        input_(std::move(input)),
        output_(std::move(output)),
        error_(std::move(error)) {
    ::CloseHandle(info.hThread);
  }

  [[nodiscard]] int Id() const noexcept override { return id_; }

  [[nodiscard]] Expected<ReadChunk> Read(Stream stream, std::span<char> buffer,
                                         std::chrono::milliseconds timeout) override {
    const HANDLE pipe = stream == Stream::kOut ? output_.Get() : error_.Get();
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (true) {
      DWORD available = 0;
      if (::PeekNamedPipe(pipe, nullptr, 0, nullptr, &available, nullptr) == 0) {
        const DWORD code = ::GetLastError();
        if (code == ERROR_BROKEN_PIPE) {
          return ReadChunk{.size = 0, .closed = true};
        }
        return Unexpected(SystemError("Cannot read the child's output", code));
      }
      if (available > 0) {
        DWORD size = 0;
        const DWORD wanted = std::min(available, static_cast<DWORD>(buffer.size()));
        if (::ReadFile(pipe, buffer.data(), wanted, &size, nullptr) == 0) {
          const DWORD code = ::GetLastError();
          if (code == ERROR_BROKEN_PIPE) {
            return ReadChunk{.size = 0, .closed = true};
          }
          return Unexpected(SystemError("Cannot read the child's output", code));
        }
        return ReadChunk{.size = size, .closed = false};
      }
      if (std::chrono::steady_clock::now() >= deadline) {
        return ReadChunk{};
      }
      ::Sleep(5);
    }
  }

  [[nodiscard]] Expected<void> Write(std::string_view bytes) override {
    if (!input_.Valid()) {
      return Unexpected(Error{.code = ErrorCode::kIo, .message = "The child's input is closed"});
    }
    while (!bytes.empty()) {
      DWORD written = 0;
      const DWORD size = static_cast<DWORD>(std::min<std::size_t>(bytes.size(), 1U << 20U));
      if (::WriteFile(input_.Get(), bytes.data(), size, &written, nullptr) == 0) {
        return Unexpected(SystemError("Cannot write to the child", ::GetLastError()));
      }
      bytes.remove_prefix(written);
    }
    return {};
  }

  void CloseInput() noexcept override { input_.Reset(); }

  [[nodiscard]] std::optional<int> TryWait() noexcept override {
    if (::WaitForSingleObject(process_.Get(), 0) != WAIT_OBJECT_0) {
      return std::nullopt;
    }
    DWORD code = 0;
    ::GetExitCodeProcess(process_.Get(), &code);
    return static_cast<int>(code);
  }

  void Kill() noexcept override { ::TerminateProcess(process_.Get(), kKilledExitCode); }

 private:
  Handle process_;
  int id_;
  Handle input_;
  Handle output_;
  Handle error_;
};

}  // namespace

Expected<std::unique_ptr<Child>> SpawnPiped(const ProcessSpec& spec) {
  Expected<Pipe> input = MakePipe(/*child_reads=*/true);
  Expected<Pipe> output = MakePipe(/*child_reads=*/false);
  Expected<Pipe> error = MakePipe(/*child_reads=*/false);
  for (const Expected<Pipe>* pipe : {&input, &output, &error}) {
    if (!*pipe) {
      return Unexpected(pipe->error());
    }
  }
  // Only these three handles are inherited, so a child spawned meanwhile on another thread
  // never holds our pipes open.
  std::array<HANDLE, 3> inherited{input->read.Get(), output->write.Get(), error->write.Get()};
  SIZE_T list_size = 0;
  ::InitializeProcThreadAttributeList(nullptr, 1, 0, &list_size);
  std::vector<char> list_storage(list_size);
  auto* const list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(list_storage.data());
  if (::InitializeProcThreadAttributeList(list, 1, 0, &list_size) == 0
      || ::UpdateProcThreadAttribute(list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherited.data(),
                                     sizeof(inherited), nullptr, nullptr)
             == 0) {
    return Unexpected(SystemError("Cannot prepare the child's handles", ::GetLastError()));
  }
  STARTUPINFOEXW startup{};
  startup.StartupInfo.cb = sizeof(startup);
  startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
  startup.StartupInfo.hStdInput = inherited[0];
  startup.StartupInfo.hStdOutput = inherited[1];
  startup.StartupInfo.hStdError = inherited[2];
  startup.lpAttributeList = list;
  std::wstring command = CommandLine(spec);
  PROCESS_INFORMATION info{};
  const BOOL started = ::CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE,
                                        CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT, nullptr,
                                        Directory(spec), &startup.StartupInfo, &info);
  const DWORD code = ::GetLastError();
  ::DeleteProcThreadAttributeList(list);
  if (started == 0) {
    return Unexpected(SpawnError(spec, code));
  }
  return std::make_unique<Win32Child>(info, std::move(input->write), std::move(output->read),
                                      std::move(error->read));
}

Expected<int> SpawnDetached(const ProcessSpec& spec) {
  STARTUPINFOW startup{};
  startup.cb = sizeof(startup);
  std::wstring command = CommandLine(spec);
  PROCESS_INFORMATION info{};
  if (::CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE,
                       DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP, nullptr, Directory(spec),
                       &startup, &info)
      == 0) {
    return Unexpected(SpawnError(spec, ::GetLastError()));
  }
  ::CloseHandle(info.hThread);
  ::CloseHandle(info.hProcess);
  return static_cast<int>(info.dwProcessId);
}

}  // namespace dsb::process_native

namespace dsb {

Expected<std::filesystem::path> CurrentExecutable() {
  std::wstring buffer(MAX_PATH, L'\0');
  while (true) {
    const DWORD size =
        ::GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (size == 0) {
      return Unexpected(
          process_native::SystemError("Cannot find this program's path", ::GetLastError()));
    }
    if (size < buffer.size()) {
      buffer.resize(size);
      return std::filesystem::path(buffer);
    }
    buffer.resize(buffer.size() * 2);  // truncated: try a larger buffer
  }
}

}  // namespace dsb
