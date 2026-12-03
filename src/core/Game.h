#pragma once
#include "Level.h"
#include "LinkedStack.h"
#include "Move.h"
#include <string>

class Game
{
private:
    Level level;
    LinkedStack<Move> moveHistory;
    int currentLvlIdx;

public:
    static const std::string GameTitle;
    static const std::string SavePath;
    Game():currentLvlIdx(0) {};
    /// @brief sets the level index, not loading the level
    /// @param lvlIdx 
    explicit Game(int lvlIdx):currentLvlIdx(lvlIdx) {};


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
    bool save(const std::string& path) const;
    /// @brief Open the file; return false if it didn't open.
    /// Read the index and the move line. A missing or empty second line means zero moves, not an error.
    /// Call loadLevel(index), then call move for each letter.
    /// @param path 
    /// @return If a letter is unknown or any move returns false, the save is corrupt: return false.
    bool load(const std::string& path);
    static bool deleteSave(const std::string& path);
#pragma endregion
};

