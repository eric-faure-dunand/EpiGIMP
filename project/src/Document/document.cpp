#include "document.hpp"

#include <algorithm>

namespace gimp {

Document::Document(int width, int height) : Width(width), Height(height) {
    AddLayer("Layer 1");
}

void Document::NewBlank(int width, int height) {
    auto layer = std::make_unique<Layer>(width, height, BackgroundName);
    layer->setBuffer(std::vector<uint8_t>(static_cast<size_t>(width) * height * 4, 255));

    Width = width;
    Height = height;

    Layers.clear();
    Layers.push_back(std::move(layer));
    ActiveLayerIndex = 0;
}

void Document::LoadBaseLayerFromFile(const std::string& path) {
    auto layer = std::make_unique<Layer>(1, 1, BackgroundName);
    layer->LoadFromFile(path);

    Width = layer->getWidth();
    Height = layer->getHeight();

    Layers.clear();
    Layers.push_back(std::move(layer));
    ActiveLayerIndex = 0;
}

Layer& Document::ImportLayerFromFile(const std::string& path) {
    auto layer = std::make_unique<Layer>(1, 1, path.substr(path.find_last_of("/\\") + 1));
    layer->LoadFromFile(path);
    layer->Resize(Width, Height, false);

    Layers.push_back(std::move(layer));
    ActiveLayerIndex = static_cast<int>(Layers.size()) - 1;
    return *Layers[ActiveLayerIndex];
}

Layer& Document::AddLayer(const std::string& name) {
    Layers.push_back(std::make_unique<Layer>(Width, Height, name));
    ActiveLayerIndex = static_cast<int>(Layers.size()) - 1;
    return *Layers[ActiveLayerIndex];
}

void Document::RemoveLayer(int index) {
    if (index < 0 || index >= static_cast<int>(Layers.size()))
        return;

    Layers.erase(Layers.begin() + index);

    if (Layers.empty()) {
        ActiveLayerIndex = -1;
        return;
    }
    if (ActiveLayerIndex >= static_cast<int>(Layers.size()))
        ActiveLayerIndex = static_cast<int>(Layers.size()) - 1;
}

void Document::MoveLayer(int from, int to) {
    const int count = static_cast<int>(Layers.size());
    if (from < 0 || from >= count || to < 0 || to >= count || from == to)
        return;

    if (from < to)
        std::rotate(Layers.begin() + from, Layers.begin() + from + 1, Layers.begin() + to + 1);
    else
        std::rotate(Layers.begin() + to, Layers.begin() + from, Layers.begin() + from + 1);
    ActiveLayerIndex = MovedIndex(ActiveLayerIndex, from, to);
}

int Document::MovedIndex(int index, int from, int to) {
    if (index == from)
        return to;
    if (from < to && index > from && index <= to)
        return index - 1;
    if (from > to && index >= to && index < from)
        return index + 1;
    return index;
}

void Document::Resize(int width, int height) {
    for (const auto& layerPtr : Layers)
        layerPtr->Resize(width, height, layerPtr->getName() == BackgroundName);

    Width = width;
    Height = height;
}

std::vector<uint8_t> Document::Composite() const {
    std::vector<uint8_t> result(static_cast<size_t>(Width) * Height * 4, 0);

    for (const auto& layerPtr : Layers) {
        if (!layerPtr->isVisible())
            continue;

        const std::vector<uint8_t>& src = layerPtr->getBuffer();
        const std::vector<uint8_t>& mask = layerPtr->getMask();

        size_t pixelCount = static_cast<size_t>(Width) * Height;
        for (size_t p = 0; p < pixelCount; p++) {
            size_t bufIdx = p * 4;

            uint8_t srcA = src[bufIdx + 3];
            uint8_t maskValue = mask[p];

            if (srcA == 0 || maskValue == 0)
                continue;
            float alpha = (srcA / 255.0f) * (maskValue / 255.0f);

            for (int c = 0; c < 3; c++) {
                float srcC = src[bufIdx + c];
                float dstC = result[bufIdx + c];
                result[bufIdx + c] = static_cast<uint8_t>(srcC * alpha + dstC * (1.0f - alpha));
            }
            float dstA = result[bufIdx + 3] / 255.0f;
            float outA = alpha + dstA * (1.0f - alpha);
            result[bufIdx + 3] = static_cast<uint8_t>(outA * 255.0f);
        }
    }

    return result;
}

static std::string toLowerExt(const std::string& path) {
    size_t dot = path.find_last_of('.');
    if (dot == std::string::npos)
        return "";
    std::string ext = path.substr(dot + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext;
}

void Document::SaveToFile(const std::string& path) const {
    std::vector<uint8_t> flat = Composite();
    std::string ext = toLowerExt(path);
    int stride = Width * 4;
    int ok = 0;

    if (ext == "png")
        ok = stbi_write_png(path.c_str(), Width, Height, 4, flat.data(), stride);
    else if (ext == "bmp")
        ok = stbi_write_bmp(path.c_str(), Width, Height, 4, flat.data());
    else if (ext == "jpg" || ext == "jpeg")
        ok = stbi_write_jpg(path.c_str(), Width, Height, 4, flat.data(), 90);
    else
        throw Error("Format d'export non supporte (extension attendue: .png, .bmp, .jpg): " + path);

    if (!ok)
        throw Error("Echec de l'ecriture du fichier: " + path);
}

Layer* Document::getActiveLayer() {
    if (ActiveLayerIndex < 0 || ActiveLayerIndex >= static_cast<int>(Layers.size()))
        return nullptr;
    return Layers[ActiveLayerIndex].get();
}

}