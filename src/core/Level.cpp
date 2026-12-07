#include "Level.h"
#include <algorithm>
#include <fstream>
#include <cstddef>
#include <cassert>
#include <sstream>
#include <filesystem>
#include <vector>

#pragma region Helpers

std::size_t Level::gridIndex(const Position &pos) const
{
    assert(isInBounds(pos));
    return static_cast<std::size_t>(pos.getRow() * cols + pos.getCol());
}

std::optional<std::size_t> Level::boxIndex(const Position &pos) const
{
    for (size_t i = 0; i < boxPositions.size(); ++i)
    {
        if (boxPositions[i] == pos)
            return i;
    }
    // Represents "not found"
    return std::nullopt;
}

void Level::resetLevel()
{
    rows = 0;
    cols = 0;
    grid.clear();
    boxPositions.clear();
    playerPosition = Position();
}



LevelFileErrorCode Level::validate(const std::vector<std::string> &lines)
{
    std::size_t r = lines.size();
    std::size_t c = 0;
    if (r < 4)
        return LevelFileErrorCode::RowCount;

    int goalCount = 0;
    int boxCount = 0;
    int playerCount = 0;
    Position playerPos;

    for (size_t i = 0; i < r; ++i)
    {
        size_t len = lines[i].length();
        c = std::max(c, len);
        if (len < 4)
            return LevelFileErrorCode::ColCount;
        for (size_t j = 0; j < len; ++j)
        {
            const auto& ch = lines[i][j];
            switch (ch)
            {
            case '.':
                ++goalCount;
                break;
            case '$':
                ++boxCount;
                break;
            case '*':
                ++goalCount;
                ++boxCount;
                break;
            case '@':
                ++playerCount;
                if (playerCount > 1) return LevelFileErrorCode::PlayerCount;
                playerPos = Position(i, j);
                break;
            case '+':
                ++goalCount;
                ++playerCount;
                break;
            case '#':
            case ' ':
            case 'X':
                break;
            default:
                return LevelFileErrorCode::InvalidChar;
            }
        }
    }

    if (playerCount != 1) return LevelFileErrorCode::PlayerCount;
    if (boxCount < 1) return LevelFileErrorCode::BoxCount;
    if (boxCount != goalCount) return LevelFileErrorCode::BoxGoalMismatch;

    // floodfill from player
    assert(playerCount == 1);
    return floodfill(lines, static_cast<std::size_t>(playerPos.getRow()), static_cast<std::size_t>(playerPos.getCol()), boxCount, goalCount);
}

void floodfillHelper(const std::vector<std::string>& lines, std::size_t r, std::size_t c, int& floodfilledBoxCount, int& floodfilledGoalCount, bool& hasLeak, std::vector<int>& visited) {
    if ( r >= lines.size() || c >= lines[0].size() || r == 0 || c == 0) {
        return;
    }
    if (hasLeak) return;
    if (visited[r * lines[0].size() + c]) return;

    visited[r * lines[0].size() + c] = 1;

    const char& ch = lines[r][c];
    switch (ch)
    {
    case '#':
        return;
    case '$':
        ++floodfilledBoxCount;
        break;
    case '.':
        ++floodfilledGoalCount;
        break;
    case '*':
        ++floodfilledBoxCount;
        ++floodfilledGoalCount;
        break;
    case '+':
        ++floodfilledGoalCount;
        break;
    case '@':
    case ' ':
        break;
    case 'X':
        hasLeak = true;
        break;
    default:
        hasLeak = true;
        return;    
    }

    // flood 4 direction
    floodfillHelper(lines, r - 1, c, floodfilledBoxCount, floodfilledGoalCount, hasLeak, visited);
    floodfillHelper(lines, r, c - 1, floodfilledBoxCount, floodfilledGoalCount, hasLeak, visited);
    floodfillHelper(lines, r + 1, c, floodfilledBoxCount, floodfilledGoalCount, hasLeak, visited);
    floodfillHelper(lines, r, c + 1, floodfilledBoxCount, floodfilledGoalCount, hasLeak, visited);
    return;
}
LevelFileErrorCode Level::floodfill(const std::vector<std::string>& lines, std::size_t r, std::size_t c, int totalBoxCount, int totalGoalCount) {
    assert(lines[r][c] == '@' || lines[r][c] == '+');
    int ffReachableBoxCount = 0;
    int ffReachableGoalCount = 0;
    bool hasLeak = false;
    int rows = lines.size();
    int cols = lines[0].size();
    std::vector<int> visited(rows * cols, 0);
    floodfillHelper(lines, r, c, ffReachableBoxCount, ffReachableGoalCount, hasLeak, visited);
    
    if (hasLeak) return LevelFileErrorCode::GridLeak;
    if (ffReachableBoxCount != totalBoxCount) return LevelFileErrorCode::UnreachableBox;
    if (ffReachableGoalCount != totalGoalCount) return LevelFileErrorCode::UnreachableGoal;
    return LevelFileErrorCode::None;
}

bool Level::parse(const std::vector<std::string> &lines)
{
    resetLevel();

    if (lines.empty())
        return false;
    
    LevelFileErrorCode err =  validate(lines);

    if (err != LevelFileErrorCode::None) {
        return false;
    }

    // set dimension
    rows = static_cast<int>(lines.size());
    cols = static_cast<int>(lines[0].size());

    // init grid with OOB
    grid.assign(static_cast<std::size_t>(rows * cols), Tile::OOB);

    // map each char into the grid
    for (int i = 0; i < rows; ++i)
    {
        const std::string &line = lines[static_cast<std::size_t>(i)];
        for (int j = 0; j < cols; ++j)
        {
            char ch = line[static_cast<std::size_t>(j)];
                Position pos(i, j);
                std::size_t idx = gridIndex(pos);

                switch (ch)
                {
                case '#':
                    grid[idx] = Tile::Wall;
                    break;
                case ' ':
                    grid[idx] = Tile::Floor;
                    break;
                case '.':
                    grid[idx] = Tile::Goal;
                    break;
                case '$':
                    grid[idx] = Tile::Floor;
                    boxPositions.push_back(pos);
                    break;
                case '*':
                    grid[idx] = Tile::Goal;
                    boxPositions.push_back(pos);
                    break;
                case '@':
                    grid[idx] = Tile::Floor;
                    playerPosition = pos;
                    break;
                case '+':
                    grid[idx] = Tile::Goal;
                    playerPosition = pos;
                    break;
                case 'X':
                    grid[idx] = Tile::OOB;
                    break;
                default:
                    break;
                }
        }
    }
    return true;
}

#pragma endregion

#pragma region Constructors

Level::Level(const std::vector<std::string> &lines)
{
    bool isValid = parse(lines);
    assert(isValid);
    // silences the unused-variable warning in Release
    (void)isValid;
}

#pragma endregion

#pragma region Const Queries

bool Level::isInBounds(const Position &pos) const
{
    return pos.getRow() >= 0 && pos.getRow() < rows && pos.getCol() >= 0 && pos.getCol() < cols;
}

Tile Level::getTileAt(const Position &pos) const
{
    if (isInBounds(pos))
    {
        std::size_t ind = gridIndex(pos);
        return grid[ind];
    }
    else
    {
        return Tile::OOB;
    }
}

bool Level::hasBoxAt(const Position &pos) const
{
    if (boxIndex(pos))
        return true;
    return false;
}

bool Level::isSolved() const
{
    // false on empty level
    if (boxPositions.size() < 1)
        return false;
    for (std::size_t i = 0; i < boxPositions.size(); ++i)
    {
        const Position &pos = boxPositions[i];
        if (getTileAt(pos) != Tile::Goal)
            return false;
    }
    return true;
}

#pragma endregion

bool Level::loadFromFile(const std::filesystem::path &path)
{
    std::ifstream file(path);

    if (!file.is_open())
    {
        // std::cerr << "Error: Could not open file: " << path << '\n';
        return false;
    }

    std::string line;
    std::vector<std::string> contents;
    while (std::getline(file, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        //! Using std::move(line) transfers line's internal character buffer directly
        //! into the vector without allocating or copying memory
        contents.push_back(std::move(line));
    }

    bool isValid = parse(contents);
    return isValid;
};

// !! omit static
std::filesystem::path Level::levelPath(const std::filesystem::path &dir, int idx)
{
    return dir / ("level" + std::to_string(idx) + ".txt");
}

bool Level::tryMove(Direction dir, Move &out)
{
    if (dir == Direction::None)
        return false;

    Position moveIntoPosition = playerPosition + toDelta(dir);
    Tile targetTile = getTileAt(moveIntoPosition);

    // the pos after the position that the player moves into
    Position nextPosition = moveIntoPosition + toDelta(dir);
    Tile nextTile = getTileAt(nextPosition);

    switch (targetTile)
    {
    // Falls through
    case Tile::Goal:
    case Tile::Floor:
    {
        auto boxIdx = boxIndex(moveIntoPosition);
        if (boxIdx)
        {
            // can push the box
            if (!hasBoxAt(nextPosition) && nextTile != Tile::Wall)
            {
                playerPosition += toDelta(dir);
                boxPositions[*boxIdx] += toDelta(dir);
                out.boxPushed = true;
                out.direction = dir;
                return true;
            }
            return false;
        }
        playerPosition += toDelta(dir);
        out.direction = dir;
        out.boxPushed = false;
        return true;
    }
    case Tile::Wall:
        return false;
    default:
        // std::cout << "Trying to move to " << targetTile << " at " << moveIntoPosition << std::endl;
        return false;
    }
};

void Level::undo(const Move &move)
{
    if (move.boxPushed)
    {
        Position currBoxPosition = playerPosition + toDelta(move.direction);
        auto boxIdx = boxIndex(currBoxPosition);
        assert(boxIdx);
        boxPositions[*boxIdx] = playerPosition;
    }
    playerPosition -= toDelta(move.direction);
};
