// paths.cpp - see paths.hpp
#include "paths.hpp"
#include <filesystem>
#include <system_error>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX // stop windows.h defining min/max macros
#include <windows.h>
#elif defined(__APPLE__)
#include <climits>
#include <cstdint>
#include <mach-o/dyld.h>
#endif

namespace fs = std::filesystem;

namespace {

// finds the exe
fs::path executable_path() {
#if defined(_WIN32)
  wchar_t buffer[MAX_PATH];
  const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
  if (length == 0 || length == MAX_PATH) return {};
  return fs::path(std::wstring(buffer, length));
#elif defined(__APPLE__)
  char buffer[PATH_MAX];
  uint32_t size = sizeof(buffer);
  if (_NSGetExecutablePath(buffer, &size) != 0) return {};
  std::error_code ec;
  const fs::path p = fs::canonical(buffer, ec);
  return ec ? fs::path{} : p;
#else
  // Linux: /proc/self/exe is a link to the running program.
  std::error_code ec;
  const fs::path p = fs::read_symlink("/proc/self/exe", ec);
  return ec ? fs::path{} : p;
#endif
}

} // namespace

bool Paths::use_executable_directory() {
  const fs::path exe = executable_path();
  if (exe.empty()) return false;

  const fs::path folder = exe.parent_path();
  std::error_code ec;
  // Only move if the resources really are next to the program; otherwise
  // leave the working directory alone (e.g. a custom IDE setup).
  if (!fs::is_directory(folder / "resources", ec)) return false;

  fs::current_path(folder, ec);
  return !ec;
}