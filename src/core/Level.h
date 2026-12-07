#pragma once
#include <cstddef>
#include <filesystem>
#include <vector>
#include <optional>
#include <string>
#include "Position.h"
#include "Move.h"

enum class Tile {
    Floor,
    Wall,
    Goal,
    OOB
};

inline std::ostream& operator<<(std::ostream& os, Tile tile) {
    switch (tile) {
        case Tile::Floor: 
            return os << "Floor";
        case Tile::Wall:  
            return os << "Wall";
        case Tile::Goal:  
            return os << "Goal";
        case Tile::OOB:
            return os << "Out of Bounds";
        default:          
            return os << "Unknown";
    }
}

class Level {
    private:
        int rows;
        int cols;
        std::vector<Tile> grid;
        std::vector<Position> boxPositions;
        Position playerPosition;

    public:
        Level():rows(0), cols(0), playerPosition(Position()) {};
        explicit Level(const std::vector<std::string>& lines);

        bool loadFromFile(const std::filesystem::path& path);
        /// @brief form a level filepath given the levels folder and an index
        /// @param dir folder that holds the level files
        /// @param idx
        /// @return filepath
        static std::filesystem::path levelPath(const std::filesystem::path& dir, int idx);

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

        static bool validate(const std::vector<std::string>& lines);
        /// @brief floodfill algo to find leaks
        /// @param lines 
        /// @param r 
        /// @param c 
        /// @return whether there is a leak
        static bool floodfill(const std::vector<std::string>& lines, std::size_t r, std::size_t c);

    private:
        /// @brief Validate and builds the level, called by constructor
        /// @param lines 
        /// @return if the input is valid level and builds it
        bool parse(const std::vector<std::string>& lines);
        /// @brief set rows, cols = 0, clear grid, boxPositions, playerPosition
        void resetLevel();
        /// @brief Take a position and convert to grid index
        /// @param pos reference to a Position constant
        /// @return size_t
        std::size_t gridIndex(const Position& pos) const;
        /// @brief Take a position and return the index in boxPositions if matches a box position
        /// @param pos 
        /// @return std::optional<std::size_t>
        std::optional<std::size_t> boxIndex(const Position& pos) const;
};