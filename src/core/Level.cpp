#include "Level.h"
#include <cstddef>
#include <cassert>
#include <sstream>

const std::unordered_set<char> Level::validChars{'#', ' ', 'G', 'b', 'B', 'p', 'P'};

#pragma region Private Helpers

std::size_t Level::index(const Position& pos) const {
    assert(isInBounds(pos));
    return static_cast<std::size_t>(pos.getRow() * cols + pos.getCol());
}

bool Level::parse(const std::vector<std::string>& lines) 
{
    if (lines.empty())
        return false;
    std::istringstream iss(lines[0]);
    int r, c;
    if (!(iss >> r >> c) || r <= 0 || c <= 0)
        return false;
    if (r + 1 != static_cast<int>(lines.size()))
        return false;
    
    int playerCount = 0;
    int boxCount = 0;
    int goalCount = 0;
    for (std::size_t i = 1; i <= static_cast<std::size_t>(r); ++i)
    {
        if (static_cast<int>(lines[i].size()) != c)
            return false;
        for (std::size_t j = 0; j < static_cast<std::size_t>(c); ++j) {
            char ch = lines[i][j];
            if (validChars.count(ch) <= 0)
                return false;
            if (ch == 'p' || ch == 'P') ++playerCount;
            if (ch == 'b' || ch == 'B') ++boxCount;
            if (ch == 'G' || ch == 'B' || ch == 'P') ++goalCount;
        }
    }
    // 1 player, same box & goal, gt 1 boxes
    return playerCount == 1 && boxCount > 0 && boxCount == goalCount;
}

#pragma endregion

#pragma region Constructors

Level::Level(const std::vector<std::string> &lines)
{
    if (!parse(lines)) {
        throw std::invalid_argument("Invalid level format");
    }
    // clear
    grid.clear();
    boxPositions.clear();
    // read first line
    std::istringstream iss(lines[0]);
    iss >> rows >> cols;
    // init grid
    grid.assign(static_cast<std::size_t>(rows * cols), Tile::None);

    for (int i = 1; i <= rows; ++i)
    {
        const std::string &line = lines[static_cast<std::size_t>(i)];
        for (int j = 0; j < cols; ++j)
        {
            char ch = line[static_cast<std::size_t>(j)];
            Position pos(i - 1, j);
            std::size_t idx = index(pos);

            switch (ch)
            {
            case '#':
                grid[idx] = Tile::Wall;
                break;
            case ' ':
                grid[idx] = Tile::Floor;
                break;
            case 'G':
                grid[idx] = Tile::Goal;
                break;
            case 'b':
                grid[idx] = Tile::Floor;
                boxPositions.push_back(pos);
                break;
            case 'B':
                grid[idx] = Tile::Goal;
                boxPositions.push_back(pos);
                break;
            case 'p':
                grid[idx] = Tile::Floor;
                playerPosition = pos;
                break;
            case 'P':
                grid[idx] = Tile::Goal;
                playerPosition = pos;
                break;
            default:
                std::cout << "Symbol " << ch << " can't be processed\n";
                break;
            }
        }
    }
}

#pragma endregion

#pragma region Const Queries

bool Level::isInBounds(const Position& pos) const {
    return pos.getRow() >= 0 && pos.getRow() < rows && pos.getCol() >= 0
     && pos.getCol() < cols;
}


Tile Level::getTileAt(const Position& pos) const {
    if (isInBounds(pos)) {
        std::size_t ind = index(pos);
        return grid[ind];
    }
    else {
        return Tile::Wall;
    }
}

bool Level::hasBoxAt(const Position& pos) const {
    for (std::size_t i = 0; i < boxPositions.size(); ++i) {
        if (pos == boxPositions[i]) 
            return true;
    }
    return false;
}

bool Level::isSolved() const {
    for (std::size_t i = 0; i < boxPositions.size(); ++i) {
        const Position& pos = boxPositions[i];
        if (getTileAt(pos) != Tile::Goal) 
            return false;
    }
    return true;
}

#pragma endregion

bool Level::loadFromFile(const std::string& path) {};

bool Level::tryMove(Direction dir, Move& out) {};

void Level::undo(const Move& move) {};

