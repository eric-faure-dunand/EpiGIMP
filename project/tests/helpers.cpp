#include "helpers.hpp"

namespace gimp::test {

std::string PixelAt(const std::vector<uint8_t>& buffer, int width, int x, int y) {
    const std::size_t idx = (static_cast<std::size_t>(y) * width + x) * 4;
    return "(" + std::to_string(buffer[idx]) + "," + std::to_string(buffer[idx + 1]) + ","
        + std::to_string(buffer[idx + 2]) + "," + std::to_string(buffer[idx + 3]) + ")";
}

int CountPainted(const std::vector<uint8_t>& buffer) {
    int count = 0;
    for (std::size_t i = 3; i < buffer.size(); i += 4) {
        if (buffer[i] != 0)
            count++;
    }
    return count;
}

TempDir::TempDir() : Path(std::filesystem::temp_directory_path() / "epigimp_tests") {
    std::filesystem::create_directories(Path);
}

TempDir::~TempDir() {
    std::error_code error;
    std::filesystem::remove_all(Path, error);
}

}
