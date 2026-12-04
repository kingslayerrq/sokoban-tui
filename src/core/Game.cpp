#include "Game.h"
#include "Level.h"
#include "Move.h"
#include <string>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <filesystem>
#include <system_error>

const std::string Game::GameTitle = "SOKOBAN";
std::filesystem::path Game::SavePath = "gamesave.txt";

#pragma region Level Control
void Game::setLevelsDir(const std::filesystem::path& dir) {
    levelsDir = dir;
}

bool Game::loadLevel(int index) {
    Level lvl = Level();
    if (lvl.loadFromFile(Level::levelPath(levelsDir, index))) {
        level = lvl;
        currentLvlIdx = index;
        moveHistory.clear();
        return true;
    }
    return false;
}

void Game::restart() {
    loadLevel(currentLvlIdx);
}

bool Game::nextLevel() {
    return loadLevel(currentLvlIdx+1);
}
#pragma endregion

#pragma region Play Func
bool Game::move(Direction dir) {
    // early return when level is solved
    if (isWon()) 
        return false;
    // !! create on stack
    Move move = Move {
        dir,
        false
    };
    bool didMove = level.tryMove(dir, move);
    if (didMove) {
        moveHistory.push(move);
    }
    return didMove;
}

bool Game::undo() {
    if (moveHistory.empty()) {
        return false;
    }
    level.undo(moveHistory.top());
    moveHistory.pop();
    return true;
}
#pragma endregion

#pragma region Const Queries
bool Game::hasSave() {
    std::error_code ec;
    return std::filesystem::exists(Game::SavePath, ec);
}
bool Game::hasNextLevel() const {
    std::error_code ec;
    return std::filesystem::exists(Level::levelPath(levelsDir, currentLvlIdx+1), ec);
}
bool Game::isWon() const {
    return level.isSolved();
}

int Game::moveCount() const {
    return static_cast<int>(moveHistory.getSize());
}

const Level& Game::getLevel() const {
    return level;
}

int Game::getLevelIdx() const {
    return currentLvlIdx;
}
#pragma endregion

#pragma region Save and Load
bool Game::save(const std::filesystem::path& path) const {
    std::ofstream file(path);

    if (!file.is_open()) 
        return false;

    // First line: level index
    file << currentLvlIdx << "\n";
    // Second line: move history(oldest-> newest)
    file << moveHistory << "\n";

    if (!file)
        return false;

    return true;
}

bool Game::load(const std::filesystem::path& path) {
    std::ifstream file(path);

    if (!file) 
        return false;
    
    // level index
    std::string line1;
    if (!std::getline(file, line1)) {
        return false;
    }

    // temp level idx before verified
    int loadedLvlIdx = 0;
    try {
        loadedLvlIdx = std::stoi(line1);
    } 
    catch (const std::exception&) {
        return false;
    }
  
    // load the level locally before assigning
    Game localGame;
    // the copy must read levels from the same folder as this game
    localGame.setLevelsDir(levelsDir);
    if (!localGame.loadLevel(loadedLvlIdx)) {
        return false;
    }

    // move history
    std::string line2;
    if (std::getline(file, line2)) {
        if (!line2.empty() && line2.back() == '\r') {
            line2.pop_back();
        }
        for (const char& c:line2) {
            bool replayedMove = localGame.move(toDirection(c));
            if (!replayedMove) {
                return false;
            }
        }
    }
    // assign when verified
    *this = localGame;
    return true;
}

bool Game::deleteSave(const std::filesystem::path& path) {
    std::error_code ec;
    return std::filesystem::remove(path, ec);
}

#pragma endregion