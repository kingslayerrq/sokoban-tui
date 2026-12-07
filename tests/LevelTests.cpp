#include "../src/core/Level.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <gtest/gtest.h>

TEST(LevelMapTest, Validate) {
    const std::filesystem::path path = std::filesystem::path(SOKOBAN_LEVELS_DIR) / "level3.txt";
    std::ifstream file(path);

    EXPECT_TRUE(file.is_open()) << "Error: Could not open file: " << path;

    std::string line;
    std::vector<std::string> contents;
    while (std::getline(file, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        std::cout << line << std::endl;
        contents.push_back(std::move(line));
    }
    ASSERT_EQ(Level::validate(contents), LevelFileErrorCode::None);
}