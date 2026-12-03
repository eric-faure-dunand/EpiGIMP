#ifndef HELPERS_HPP
    #define HELPERS_HPP

    #include <cstdint>
    #include <filesystem>
    #include <string>
    #include <vector>

namespace gimp::test {

std::string PixelAt(const std::vector<uint8_t>& buffer, int width, int x, int y);
int CountPainted(const std::vector<uint8_t>& buffer);

class TempDir {
    std::filesystem::path Path;

public:
    TempDir();
    ~TempDir();

    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    std::string File(const std::string& name) const {return (Path / name).string();};
};

}

#endif
