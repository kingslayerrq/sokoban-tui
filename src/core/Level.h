#pragma once
#include <cstddef>
#include <vector>
#include <string>
#include <unordered_set>
#include "Position.h"
#include "Move.h"

enum class Tile {
    Floor,
    Wall,
    Goal,
    None
};

class Level {
    private:
        int rows;
        int cols;
        std::vector<Tile> grid;
        std::vector<Position> boxPositions;
        Position playerPosition;
        static const std::unordered_set<char> validChars;

    public:
        Level():rows(0), cols(0), playerPosition(Position()) {};
        explicit Level(const std::vector<std::string>& lines);

        bool loadFromFile(const std::string& path);

        bool tryMove(Direction dir, Move& out);
        void undo(const Move& move);

        int getRows() const { return rows; };
        int getCols() const { return cols; };
        Position getPlayerPos() const { return playerPosition; };

        bool isInBounds(const Position& pos) const;
        /// @brief Return Tile at specified position, return Wall for out-of-bounds positions
        /// @param pos reference to a Position constant
        /// @return Tile
        Tile getTileAt(const Position& pos) const;
        bool hasBoxAt(const Position& pos) const;
        bool isSolved() const;

    private:
        bool parse(const std::vector<std::string>& lines);
        /// @brief Take a position and convert to grid index
        /// @param pos reference to a Position constant
        /// @return size_t
        std::size_t index(const Position& pos) const;
};