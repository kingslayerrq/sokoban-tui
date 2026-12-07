#include "Level.h"
#include <algorithm>
#include <fstream>
#include <cstddef>
#include <cassert>
#include <sstream>
#include <filesystem>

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

bool Level::validate(const std::vector<std::string> &lines)
{
    std::size_t r = lines.size();
    std::size_t c = 0;
    if (r < 4)
        return false;

    int goalCount = 0;
    int boxCount = 0;
    int playerCount = 0;
    Position playerPos;

    for (size_t i = 0; i < r; ++i)
    {
        size_t len = lines[i].length();
        c = std::max(c, len);
        if (len < 4)
            return false;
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
                if (playerCount > 1) return false;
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
                return false;
            }
        }
    }

    if (playerCount != 1 || boxCount < 1 || boxCount != goalCount) return false;

    // floodfill from player
    assert(playerCount == 1);
    return floodfill(lines, static_cast<std::size_t>(playerPos.getRow()), static_cast<std::size_t>(playerPos.getCol()));
}

void floodfillHelper(const std::vector<std::string>& lines, std::size_t r, std::size_t c, int& floodfilledBoxCount, int& floodfilledGoalCount, bool& hasLeak) {
    if ( r >= lines.size() || c >= lines[0].size()) {
        return;
    }
    if (hasLeak) return;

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
        // ?? set hasLeak to true
        hasLeak = true;
        return;    
    }

    // flood 4 direction
    floodfillHelper(lines, r - 1, c, floodfilledBoxCount, floodfilledGoalCount, hasLeak);
    floodfillHelper(lines, r, c - 1, floodfilledBoxCount, floodfilledGoalCount, hasLeak);
    floodfillHelper(lines, r + 1, c, floodfilledBoxCount, floodfilledGoalCount, hasLeak);
    floodfillHelper(lines, r, c + 1, floodfilledBoxCount, floodfilledGoalCount, hasLeak);
    return;
}
bool Level::floodfill(const std::vector<std::string>& lines, std::size_t r, std::size_t c) {
    assert(lines[r][c] == '@' || lines[r][c] == '+');
    int ffBoxCount = 0;
    int ffGoalCount = 0;
    bool hasLeak = false;
    floodfillHelper(lines, r, c, ffBoxCount, ffGoalCount, hasLeak);

    return hasLeak;
}

bool Level::parse(const std::vector<std::string> &lines)
{
    resetLevel();

    if (lines.empty())
        return false;
    std::istringstream iss(lines[0]);
    int r, c;
    if (!(iss >> r >> c) || r <= 0 || c <= 0)
        return false;
    // header line + r rows
    const std::size_t expectedLines = static_cast<std::size_t>(r) + 1;
    if (lines.size() < expectedLines)
        return false;
    // anything after the last row must be blank, e.g. a trailing empty line
    for (std::size_t i = expectedLines; i < lines.size(); ++i)
    {
        if (lines[i].find_first_not_of(" \t") != std::string::npos)
            return false;
    }

    bool isValid = true;
    int playerCount = 0;
    int boxCount = 0;
    int goalCount = 0;

    // set dimension
    rows = r;
    cols = c;

    // init grid with Walls
    grid.assign(static_cast<std::size_t>(rows * cols), Tile::OOB);

    for (int i = 1; i <= rows; ++i)
    {
        const std::string &line = lines[static_cast<std::size_t>(i)];
        for (int j = 0; j < cols; ++j)
        {
            if (static_cast<std::size_t>(j) < line.size())
            {
                char ch = line[static_cast<std::size_t>(j)];
                Position pos(i - 1, j);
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
                    ++goalCount;
                    break;
                case '$':
                    grid[idx] = Tile::Floor;
                    boxPositions.push_back(pos);
                    ++boxCount;
                    break;
                case '*':
                    grid[idx] = Tile::Goal;
                    boxPositions.push_back(pos);
                    ++goalCount;
                    ++boxCount;
                    break;
                case '@':
                    grid[idx] = Tile::Floor;
                    playerPosition = pos;
                    ++playerCount;
                    break;
                case '+':
                    grid[idx] = Tile::Goal;
                    playerPosition = pos;
                    ++goalCount;
                    ++playerCount;
                    break;
                case 'X':
                    grid[idx] = Tile::OOB;
                    break;
                default:
                    // std::cout << "Symbol " << ch << " can't be processed." << std::endl;
                    isValid = false;
                    break;
                }
            }
        }
    }
    // 1 player, same box & goal, gt 1 boxes
    if (isValid && playerCount == 1 && boxCount > 0 && boxCount == goalCount)
    {
        return true;
    }
    else
    {
        resetLevel();
        return false;
    }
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
