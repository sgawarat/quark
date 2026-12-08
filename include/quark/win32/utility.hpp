// SPDX-FileCopyrightText: 2026 sgawarat <sgawarat@gmail.com>
// SPDX-License-Identifier: GPL-2.0-or-later

/**
 * @file utility.hpp
 * @brief 便利機能
 */
#pragma once

#include <shlobj.h>
#include <windows.h>

#include <filesystem>
#include <string>
#include <system_error>
#include <type_traits>

#include "quark/handle.hpp"

namespace quark::inline win32 {
namespace detail {
inline void close_handle(HANDLE h) noexcept {
  if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
};
}  // namespace detail

using Handle = UniqueHandle<HANDLE, detail::close_handle>;
using Hook = UniqueHandle<HHOOK, UnhookWindowsHookEx>;
using LocalMemory = UniqueHandle<HLOCAL, LocalFree>;

/**
 * @brief Win32のシステムエラーを表す例外クラス
 */
class Win32Error : public std::system_error {
public:
  explicit Win32Error(const char* what)
    : system_error{HRESULT_FROM_WIN32(GetLastError()), std::system_category(), what} {}

  explicit Win32Error(DWORD ev, const char* what)
    : system_error{HRESULT_FROM_WIN32(ev), std::system_category(), what} {}
};

/**
 * @brief モジュール自身のファイルパスを取得する
 */
inline std::filesystem::path get_current_module_path() {
  constexpr size_t MAX_PATH_LENGTH = 32768;
  std::wstring out;
  out.resize_and_overwrite(MAX_PATH_LENGTH, [](wchar_t* data, size_t size) {
    const auto ret = GetModuleFileNameW(nullptr, data, static_cast<DWORD>(size));
    if (ret == 0 || ret >= size) throw Win32Error("Failed to GetModuleFileName");
    return ret;
  });
  return out;
}

/**
 * @brief ログファイルを置くためのディレクトリへのパスを取得する
 *
 * @return ディレクトリパス。なければ、空を返す。
 */
inline std::filesystem::path get_local_state_path() {
  PWSTR appdata_local{};
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &appdata_local)) &&
      appdata_local) {
    const UniqueHandle<PWSTR, CoTaskMemFree> appdata_local_ptr{appdata_local};
    std::filesystem::path path{appdata_local};
    if (std::filesystem::is_directory(path)) return path;
  }

  return {};
}

/**
 * @brief ログファイルへのパスを取得する
 */
inline std::filesystem::path get_log_path(std::wstring_view filename) {
  const std::filesystem::path local_state = get_local_state_path();
  if (!local_state.empty()) {
    const auto dir = local_state / L"quark";
    std::filesystem::create_directories(dir);
    std::filesystem::permissions(
        dir, std::filesystem::perms::owner_all, std::filesystem::perm_options::replace);
    return dir / filename;
  }

  return get_current_module_path() / filename;
}
}  // namespace quark::inline win32
