#ifndef LAYER_HPP
    #define LAYER_HPP

    #include <cstdint>
    #include <string>
    #include <vector>

    #include "FileNotFound.hpp"
    #include "stb_image.h"

namespace gimp {

enum class Shape {
    Ellipse,
    Rectangle,
    Triangle,
    Line,
    Pentagon,
    Hexagon,
    Arrow,
    Star,
    Heart
};

class Layer {
    int Width;
    int Height;
    std::vector<uint8_t> Buffer;
    std::vector<uint8_t> Mask;
    bool Visible = true;
    std::string Name;

public:
    Layer(int width, int height, const std::string& name);

    void SetPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a);
    void DrawBrush(int centerX, int centerY, int radius, uint8_t r, uint8_t g, uint8_t b, uint8_t a,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);

    void DrawBrushLine(int fromX, int fromY, int toX, int toY, int radius, uint8_t r, uint8_t g, uint8_t b, uint8_t a,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);

    void DrawHighlighterLine(int fromX, int fromY, int toX, int toY, int size, uint8_t r, uint8_t g, uint8_t b, uint8_t a,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);

    void DrawPencilLine(int fromX, int fromY, int toX, int toY, int radius, int density, uint8_t r, uint8_t g, uint8_t b, uint8_t a,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);

    void FloodFill(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a, int tolerance,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);

    void DrawShape(Shape shape, int fromX, int fromY, int toX, int toY, int radius, uint8_t r, uint8_t g, uint8_t b, uint8_t a,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);

    void SetMaskPixel(int x, int y, uint8_t value);
    void DrawMaskBrush(int centerX, int centerY, int radius, uint8_t value,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);
    void DrawMaskBrushLine(int fromX, int fromY, int toX, int toY, int radius, uint8_t value,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);
    void DrawMaskHighlighterLine(int fromX, int fromY, int toX, int toY, int size, uint8_t value,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);
    void DrawMaskPencilLine(int fromX, int fromY, int toX, int toY, int radius, int density, uint8_t value,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);
    void FloodFillMask(int x, int y, uint8_t value, int tolerance,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);
    void DrawMaskShape(Shape shape, int fromX, int fromY, int toX, int toY, int radius, uint8_t value,
        bool hasClip = false, int clipMinX = 0, int clipMinY = 0, int clipMaxX = 0, int clipMaxY = 0);

    void MoveRegion(int minX, int minY, int maxX, int maxY, int offsetX, int offsetY,
        uint8_t r, uint8_t g, uint8_t b, uint8_t a);
    void MoveMaskRegion(int minX, int minY, int maxX, int maxY, int offsetX, int offsetY, uint8_t value);

    void LoadFromFile(const std::string& path);
    void Resize(int width, int height, bool fillWhite);

    int getWidth() const {return Width;};
    int getHeight() const {return Height;};
    void setSize(int width, int height) {Width = width; Height = height;};
    bool isVisible() const {return Visible;};
    void setVisible(bool visible) {Visible = visible;};
    const std::string& getName() const {return Name;};
    void setName(const std::string& name) {Name = name;};

    const std::vector<uint8_t>& getBuffer() const {return Buffer;};
    void setBuffer(const std::vector<uint8_t>& buffer) {Buffer = buffer;};

    const std::vector<uint8_t>& getMask() const {return Mask;};
    void setMask(const std::vector<uint8_t>& mask) {Mask = mask;};

};

}

#endif