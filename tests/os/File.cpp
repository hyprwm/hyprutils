#include <hyprutils/os/File.hpp>

#include <filesystem>
#include <format>
#include <fstream>
#include <gtest/gtest.h>
#include <unistd.h>

using namespace Hyprutils;

class FileTest : public ::testing::Test {
  protected:
    void SetUp() override {
        m_dir = std::filesystem::temp_directory_path() / std::format("hyprutils-file-test-{}", getpid());
        std::filesystem::create_directories(m_dir);
    }

    void TearDown() override {
        std::error_code ec;
        std::filesystem::remove_all(m_dir, ec);
    }

    std::filesystem::path m_dir;
};

TEST_F(FileTest, ReadsFileContents) {
    const auto  path     = m_dir / "file.txt";
    std::string contents = std::string{"hello\nworld\0!", 13};

    std::ofstream{path, std::ios::binary} << contents;

    auto result = File::readFileAsString(path.string());
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, contents);
}

TEST_F(FileTest, MissingFileFails) {
    EXPECT_FALSE(File::readFileAsString((m_dir / "missing").string()).has_value());
}

TEST_F(FileTest, DirectoryFails) {
    EXPECT_FALSE(File::readFileAsString(m_dir.string()).has_value());
}
