#include "Paths.h"
#include <cstdlib>
#include <system_error>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <cstdint>
#include <vector>
#endif

namespace fs = std::filesystem;

namespace {

const char* const AppDirName = "sokoban-tui";
const char* const LevelsDirName = "levels";
const char* const SaveFileName = "gamesave.txt";

/// Full path of the running executable, empty if unknown.
fs::path executablePath() {
#if defined(_WIN32)
    // Wide characters, so a user name outside the ANSI code page still works.
    // The call truncates when the buffer is too small, so grow until it fits.
    std::wstring buffer(MAX_PATH, L'\0');
    while (true) {
        DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0) {
            return fs::path();
        }
        if (length < buffer.size()) {
            buffer.resize(length);
            return fs::path(buffer);
        }
        // 32767 characters is the longest path Windows allows
        if (buffer.size() > 32767) {
            return fs::path();
        }
        buffer.resize(buffer.size() * 2);
    }
#elif defined(__APPLE__)
    // The first call fails on purpose and reports the size it needs.
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> buffer(size);
    if (_NSGetExecutablePath(buffer.data(), &size) != 0) {
        return fs::path();
    }
    // The result may still contain symlinks or "./"
    std::error_code ec;
    fs::path resolved = fs::canonical(fs::path(buffer.data()), ec);
    return ec ? fs::path() : resolved;
#elif defined(__linux__)
    std::error_code ec;
    fs::path resolved = fs::read_symlink("/proc/self/exe", ec);
    return ec ? fs::path() : resolved;
#else
    return fs::path();
#endif
}

/// Folder the operating system sets aside for per-user application data,
/// empty if the environment does not say.
fs::path userDataDir() {
#if defined(_WIN32)
    const wchar_t* appData = _wgetenv(L"APPDATA");
    if (appData == nullptr || *appData == L'\0') {
        return fs::path();
    }
    return fs::path(appData);
#else
    const char* home = std::getenv("HOME");
#if defined(__APPLE__)
    if (home == nullptr || *home == '\0') {
        return fs::path();
    }
    return fs::path(home) / "Library" / "Application Support";
#else
    // The XDG spec says to ignore a relative XDG_DATA_HOME.
    const char* xdg = std::getenv("XDG_DATA_HOME");
    if (xdg != nullptr && fs::path(xdg).is_absolute()) {
        return fs::path(xdg);
    }
    if (home == nullptr || *home == '\0') {
        return fs::path();
    }
    return fs::path(home) / ".local" / "share";
#endif
#endif
}

}

namespace paths {

fs::path executableDir() {
    return executablePath().parent_path();
}

fs::path findLevelsDir() {
    std::error_code ec;
    const fs::path exeDir = executableDir();
    if (!exeDir.empty()) {
        // release zip: sokoban and levels/ side by side
        fs::path besideExe = exeDir / LevelsDirName;
        if (fs::is_directory(besideExe, ec)) {
            return besideExe;
        }
        // repository: bin/sokoban with levels/ one folder up
        fs::path aboveExe = exeDir.parent_path() / LevelsDirName;
        if (fs::is_directory(aboveExe, ec)) {
            return aboveExe;
        }
    }
    return fs::path(LevelsDirName);
}

fs::path saveFilePath() {
    const fs::path base = userDataDir();
    if (!base.empty()) {
        std::error_code ec;
        fs::path dir = base / AppDirName;
        fs::create_directories(dir, ec);
        if (!ec) {
            return dir / SaveFileName;
        }
    }
    return fs::path(SaveFileName);
}

}
