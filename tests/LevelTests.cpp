#include "../src/core/Level.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <gtest/gtest.h>

TEST(LevelMapTest, Validate) {
    const std::filesystem::path dirPath = std::filesystem::path(SOKOBAN_LEVELS_DIR);
    ASSERT_TRUE(std::filesystem::exists(dirPath) && std::filesystem::is_directory(dirPath)) << "Invalid directory path: " << dirPath << "\n";

    for (const auto& entry:std::filesystem::directory_iterator(dirPath)) {
        SCOPED_TRACE(testing::Message() << "File: " << entry.path().filename());
        ASSERT_TRUE(entry.is_regular_file()) << "Irregular file: " << entry << "\n";
        if (!entry.is_regular_file()) continue;
        std::ifstream file(entry.path());
        ASSERT_TRUE(file.is_open()) << "Failed to open " << entry.path() << "\n";
        std::cout << "Validating " << entry.path() << "... \n";
        std::string line;
        std::vector<std::string> contents;
        while (std::getline(file, line))
        {
            if (!line.empty() && line.back() == '\r')
            {
                line.pop_back();
            }
            contents.push_back(std::move(line));
        }
        EXPECT_EQ(Level::validate(contents), LevelFileErrorCode::None);
    }
}