#include "main.hpp"

static bool fileExists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}

int main(int argc, char** argv) {
    const std::string imagePath = argc >= 2 ? argv[1] : "";

    if (!imagePath.empty() && !fileExists(imagePath)) {
        FileNotFound err(imagePath);
        std::cerr << err;
        return err.code();
    }

    try {
        gimp::Core core(imagePath);
        core.run();
    } catch (const IError& e) {
        std::cerr << e;
        return e.code();
    }

    return 0;
}