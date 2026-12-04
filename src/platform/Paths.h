#pragma once
#include <filesystem>

/// Where the game's files live on this machine. This is the only code that
/// asks the operating system, so src/core stays platform-independent.
namespace paths {

/// @brief folder that holds the running executable
/// @return empty path if the operating system could not tell
std::filesystem::path executableDir();

/// @brief finds the levels folder without relying on the current directory.
/// Looks next to the executable (a release zip), then one folder up
/// (bin/sokoban in the repository), then in the current directory.
/// @return the first folder that exists, or "levels" if none does
std::filesystem::path findLevelsDir();

/// @brief save file inside the per-user data folder, which is created if missing:
///   Windows  %APPDATA%\sokoban-tui
///   macOS    ~/Library/Application Support/sokoban-tui
///   Linux    $XDG_DATA_HOME/sokoban-tui, or ~/.local/share/sokoban-tui
/// @return "gamesave.txt" in the current directory if that folder is unusable
std::filesystem::path saveFilePath();

}
