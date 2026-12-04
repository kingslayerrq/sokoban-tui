#pragma once
#include "Level.h"
#include "LinkedStack.h"
#include "Move.h"
#include <filesystem>
#include <string>

class Game
{
private:
    Level level;
    LinkedStack<Move> moveHistory;
    int currentLvlIdx;
    /// folder the level files are read from
    std::filesystem::path levelsDir;

public:
    static const std::string GameTitle;
    /// @brief where the save file lives. Defaults to "gamesave.txt" in the
    /// current directory; main() points it at the per-user data folder.
    static std::filesystem::path SavePath;
    Game():currentLvlIdx(0), levelsDir("levels") {};
    /// @brief sets the level index, not loading the level
    /// @param lvlIdx
    explicit Game(int lvlIdx):currentLvlIdx(lvlIdx), levelsDir("levels") {};

    /// @brief sets the folder levels are loaded from, not loading a level.
    /// Defaults to "levels" in the current directory.
    /// @param dir
    void setLevelsDir(const std::filesystem::path& dir);


#pragma region Level Control
    /// @brief try to load the level locally then assign to member if succeeded
    /// @param index
    /// @return success/failure
    bool loadLevel(int index);
    /// @brief calls loadLevel(currentLvlIdx)
    void restart();
    /// @brief calls loadLevel(currentLvlIdx + 1)
    /// @return false if no more levels -> Game is done
    bool nextLevel();
#pragma endregion

#pragma region Play Func
    /// @brief creates a new local move to pass to level.tryMove(), if true push to history
    /// @param dir
    /// @return level.tryMove() results
    bool move(Direction dir);
    /// @brief copy top of history locally, then pop, pass into level.undo()
    /// @return level.undo() results or false if empty history
    bool undo();
#pragma endregion

#pragma region Const Queries
    static bool hasSave();
    bool hasNextLevel() const;
    /// @brief Calls level.isSolved()
    /// @return whether the level is solved
    bool isWon() const;
    int moveCount() const;
    /// @brief It's a reference so drawing doesn't copy the grid every frame,
    /// and const so the UI can read but never change it.
    /// @return const Level&.
    const Level& getLevel() const;
    int getLevelIdx() const;
#pragma endregion

#pragma region Save and Load
    /// @brief Open the file for writing; return false if it didn't open.
    /// Write the level index on the first line.
    /// Write the moves on the second line, oldest first.
    /// @param path 
    /// @return whether the stream is still in a good state.
    bool save(const std::filesystem::path& path) const;
    /// @brief Open the file; return false if it didn't open.
    /// Read the index and the move line. A missing or empty second line means zero moves, not an error.
    /// Call loadLevel(index), then call move for each letter.
    /// @param path 
    /// @return If a letter is unknown or any move returns false, the save is corrupt: return false.
    bool load(const std::filesystem::path& path);
    static bool deleteSave(const std::filesystem::path& path);
#pragma endregion
};

