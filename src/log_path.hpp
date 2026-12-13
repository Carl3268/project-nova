// SPDX-License-Identifier: MIT
#pragma once
#include <filesystem>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#endif

inline std::filesystem::path default_log_dir() {
#ifdef _WIN32
    wchar_t path[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_PERSONAL | CSIDL_FLAG_CREATE, nullptr, 0, path)))
        throw std::runtime_error("Khong tim thay Documents.");
    return std::filesystem::path(path) / L"NOVA" / L"Nhat-ky";
#else
    return "nhat-ky";
#endif
}
