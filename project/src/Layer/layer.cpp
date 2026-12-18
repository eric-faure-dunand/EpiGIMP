#include "layer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <utility>

namespace gimp {

namespace {

template <typename Stamp>
void WalkLine(int fromX, int fromY, int toX, int toY, Stamp stamp) {
    int dx = std::abs(toX - fromX);
    int dy = -std::abs(toY - fromY);
    int stepX = fromX < toX ? 1 : -1;
    int stepY = fromY < toY ? 1 : -1;
    int error = dx + dy;
    int x = fromX;
    int y = fromY;

    while (true) {
        stamp(x, y);
        if (x == toX && y == toY)
            break;

        int doubledError = 2 * error;
        if (doubledError >= dy) {
            error += dy;
            x += stepX;
        }
        if (doubledError <= dx) {
            error += dx;
            y += stepY;
        }
    }
}

int ToleranceThreshold(int tolerance) {
    return (std::clamp(tolerance, 0, 100) * 255 + 50) / 100;
}

template <typename Match, typename Paint>
void ScanlineFill(int width, int height, int x, int y, bool hasClip,
    int clipMinX, int clipMinY, int clipMaxX, int clipMaxY, Match matches, Paint paint) {
    const int minX = hasClip ? std::max(clipMinX, 0) : 0;
    const int minY = hasClip ? std::max(clipMinY, 0) : 0;
    const int maxX = hasClip ? std::min(clipMaxX, width - 1) : width - 1;
    const int maxY = hasClip ? std::min(clipMaxY, height - 1) : height - 1;
    if (x < minX || x > maxX || y < minY || y > maxY)
        return;

    std::vector<uint8_t> done(static_cast<size_t>(width) * height, 0);
    auto fillable = [&](int px, int py) {
        const size_t index = static_cast<size_t>(py) * width + px;
        return !done[index] && matches(index);
    };

    std::vector<std::pair<int, int>> pending = {{x, y}};
    while (!pending.empty()) {
        const auto [seedX, seedY] = pending.back();
        pending.pop_back();
        if (!fillable(seedX, seedY))
            continue;

        int left = seedX;
        while (left > minX && fillable(left - 1, seedY))
            left--;
        int right = seedX;
        while (right < maxX && fillable(right + 1, seedY))
            right++;

        for (int px = left; px <= right; px++) {
            const size_t index = static_cast<size_t>(seedY) * width + px;
            done[index] = 1;
            paint(index);
        }

        for (int rowY : {seedY - 1, seedY + 1}) {
            if (rowY < minY || rowY > maxY)
                continue;
            bool inSpan = false;
            for (int px = left; px <= right; px++) {
                const bool open = fillable(px, rowY);
                if (open && !inSpan)
                    pending.emplace_back(px, rowY);
                inSpan = open;
            }
        }
    }
}

struct Point {
    double X;
    double Y;
};

std::vector<Point> FitToBox(const std::vector<Point>& unit, double left, double top, double right, double bottom) {
    double minX = unit[0].X;
    double maxX = unit[0].X;
    double minY = unit[0].Y;
    double maxY = unit[0].Y;
    for (const Point& point : unit) {
        minX = std::min(minX, point.X);
        maxX = std::max(maxX, point.X);
        minY = std::min(minY, point.Y);
        maxY = std::max(maxY, point.Y);
    }

    std::vector<Point> points;
    points.reserve(unit.size());
    for (const Point& point : unit) {
        points.push_back({left + (point.X - minX) / (maxX - minX) * (right - left),
            top + (point.Y - minY) / (maxY - minY) * (bottom - top)});
    }
    return points;
}

std::vector<Point> RegularPolygon(int corners, double startAngle, double innerRatio) {
    const int count = innerRatio > 0.0 ? corners * 2 : corners;
    std::vector<Point> points;
    points.reserve(count);
    for (int i = 0; i < count; i++) {
        const double angle = startAngle + 2.0 * std::numbers::pi * i / count;
        const double length = i % 2 == 1 && innerRatio > 0.0 ? innerRatio : 1.0;
        points.push_back({length * std::cos(angle), length * std::sin(angle)});
    }
    return points;
}

int CurveSteps(double radiusX, double radiusY, int radius) {
    const double segmentLength = std::max(3.0, radius / 2.0);
    return (std::clamp(static_cast<int>(std::ceil(2.0 * std::numbers::pi * std::max(radiusX, radiusY) / segmentLength)), 12, 720) + 3) / 4 * 4;
}

std::vector<Point> ShapeOutline(Shape shape, int fromX, int fromY, int toX, int toY, int radius) {
    const double left = std::min(fromX, toX);
    const double right = std::max(fromX, toX);
    const double top = std::min(fromY, toY);
    const double bottom = std::max(fromY, toY);
    const double radiusX = (right - left) / 2.0;
    const double radiusY = (bottom - top) / 2.0;

    if (shape == Shape::Line) {
        if (std::pair(fromX, fromY) > std::pair(toX, toY)) {
            std::swap(fromX, toX);
            std::swap(fromY, toY);
        }
        return {{static_cast<double>(fromX), static_cast<double>(fromY)}, {static_cast<double>(toX), static_cast<double>(toY)}};
    }
    if (shape == Shape::Rectangle)
        return {{left, top}, {right, top}, {right, bottom}, {left, bottom}};
    if (shape == Shape::Triangle)
        return {{(left + right) / 2.0, top}, {right, bottom}, {left, bottom}};
    if (shape == Shape::Pentagon)
        return FitToBox(RegularPolygon(5, -std::numbers::pi / 2.0, 0.0), left, top, right, bottom);
    if (shape == Shape::Hexagon)
        return FitToBox(RegularPolygon(6, 0.0, 0.0), left, top, right, bottom);
    if (shape == Shape::Star)
        return FitToBox(RegularPolygon(5, -std::numbers::pi / 2.0, (3.0 - std::sqrt(5.0)) / 2.0), left, top, right, bottom);
    if (shape == Shape::Arrow) {
        return FitToBox({{0.0, 0.25}, {0.55, 0.25}, {0.55, 0.0}, {1.0, 0.5}, {0.55, 1.0}, {0.55, 0.75}, {0.0, 0.75}},
            left, top, right, bottom);
    }
    if (shape == Shape::Heart) {
        const int steps = CurveSteps(radiusX, radiusY, radius);
        std::vector<Point> unit;
        unit.reserve(steps);
        for (int i = 0; i < steps; i++) {
            const double t = 2.0 * std::numbers::pi * i / steps;
            unit.push_back({16.0 * std::pow(std::sin(t), 3.0),
                -(13.0 * std::cos(t) - 5.0 * std::cos(2.0 * t) - 2.0 * std::cos(3.0 * t) - std::cos(4.0 * t))});
        }
        return FitToBox(unit, left, top, right, bottom);
    }

    const double centerX = (left + right) / 2.0;
    const double centerY = (top + bottom) / 2.0;
    const int steps = CurveSteps(radiusX, radiusY, radius);

    std::vector<Point> points;
    points.reserve(steps);
    for (int i = 0; i < steps; i++) {
        const double angle = 2.0 * std::numbers::pi * i / steps;
        points.push_back({centerX + radiusX * std::cos(angle), centerY + radiusY * std::sin(angle)});
    }
    return points;
}

template <typename Plot>
void StampSegment(Point from, Point to, int radius, int minX, int minY, int maxX, int maxY, Plot plot) {
    const int left = std::max(minX, static_cast<int>(std::floor(std::min(from.X, to.X))) - radius);
    const int right = std::min(maxX, static_cast<int>(std::ceil(std::max(from.X, to.X))) + radius);
    const int top = std::max(minY, static_cast<int>(std::floor(std::min(from.Y, to.Y))) - radius);
    const int bottom = std::min(maxY, static_cast<int>(std::ceil(std::max(from.Y, to.Y))) + radius);
    const double dx = to.X - from.X;
    const double dy = to.Y - from.Y;
    const double lengthSquared = dx * dx + dy * dy;
    const double limit = static_cast<double>(radius) * radius;

    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++) {
            const double t = lengthSquared > 0.0 ? std::clamp(((x - from.X) * dx + (y - from.Y) * dy) / lengthSquared, 0.0, 1.0) : 0.0;
            const double ex = x - (from.X + t * dx);
            const double ey = y - (from.Y + t * dy);
            if (ex * ex + ey * ey <= limit)
                plot(x, y);
        }
    }
}

template <typename Plot>
void TraceShape(Shape shape, int fromX, int fromY, int toX, int toY, int radius, int width, int height,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY, Plot plot) {
    radius = std::max(radius, 1);
    const int minX = hasClip ? std::max(clipMinX, 0) : 0;
    const int minY = hasClip ? std::max(clipMinY, 0) : 0;
    const int maxX = hasClip ? std::min(clipMaxX, width - 1) : width - 1;
    const int maxY = hasClip ? std::min(clipMaxY, height - 1) : height - 1;

    const std::vector<Point> outline = ShapeOutline(shape, fromX, fromY, toX, toY, radius);
    const size_t segments = shape == Shape::Line ? 1 : outline.size();
    for (size_t i = 0; i < segments; i++)
        StampSegment(outline[i], outline[(i + 1) % outline.size()], radius, minX, minY, maxX, maxY, plot);
}

template <typename Plot>
void StampHighlighter(int centerX, int centerY, int size, bool hasClip,
    int clipMinX, int clipMinY, int clipMaxX, int clipMaxY, Plot plot) {
    if (size < 1)
        size = 1;

    int left = centerX - size;
    int top = centerY - size / 2;

    for (int row = 0; row < size; row++) {
        int y = top + row;
        if (hasClip && (y < clipMinY || y > clipMaxY))
            continue;

        int start = left + size - 1 - row;
        for (int x = start; x <= start + size; x++) {
            if (hasClip && (x < clipMinX || x > clipMaxX))
                continue;

            plot(x, y);
        }
    }
}

int GrainAt(int x, int y) {
    uint32_t value = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u;
    value = (value ^ (value >> 13)) * 1274126177u;
    value ^= value >> 16;
    return static_cast<int>(value % 100);
}

template <typename Plot>
void StampPencil(int centerX, int centerY, int radius, int density, bool hasClip,
    int clipMinX, int clipMinY, int clipMaxX, int clipMaxY, Plot plot) {
    if (radius < 1)
        radius = 1;

    int rSquared = radius * radius;

    for (int y = centerY - radius; y <= centerY + radius; y++) {
        if (hasClip && (y < clipMinY || y > clipMaxY))
            continue;

        for (int x = centerX - radius; x <= centerX + radius; x++) {
            if (hasClip && (x < clipMinX || x > clipMaxX))
                continue;

            int dx = x - centerX;
            int dy = y - centerY;
            if (dx * dx + dy * dy <= rSquared && GrainAt(x, y) < density)
                plot(x, y);
        }
    }
}

void MoveBlock(std::vector<uint8_t>& pixels, int width, int height, int channels,
    int minX, int minY, int maxX, int maxY, int offsetX, int offsetY, const uint8_t* fill) {
    minX = std::max(minX, 0);
    minY = std::max(minY, 0);
    maxX = std::min(maxX, width - 1);
    maxY = std::min(maxY, height - 1);
    if (minX > maxX || minY > maxY)
        return;

    const size_t rowSize = static_cast<size_t>(maxX - minX + 1) * channels;
    std::vector<uint8_t> block(rowSize * (maxY - minY + 1));
    for (int y = minY; y <= maxY; y++) {
        const auto row = pixels.begin() + (static_cast<size_t>(y) * width + minX) * channels;
        std::copy_n(row, rowSize, block.begin() + (y - minY) * rowSize);
        for (size_t i = 0; i < rowSize; i++)
            row[i] = fill[i % channels];
    }

    const int fromX = std::max(minX, -offsetX);
    const int toX = std::min(maxX, width - 1 - offsetX);
    if (fromX > toX)
        return;
    for (int y = std::max(minY, -offsetY); y <= std::min(maxY, height - 1 - offsetY); y++) {
        std::copy_n(block.begin() + (y - minY) * rowSize + static_cast<size_t>(fromX - minX) * channels,
            static_cast<size_t>(toX - fromX + 1) * channels,
            pixels.begin() + (static_cast<size_t>(y + offsetY) * width + fromX + offsetX) * channels);
    }
}

}

Layer::Layer(int width, int height, const std::string& name) : Width(width), Height(height), Name(name) {
    Buffer.resize(static_cast<size_t>(Width) * Height * 4, 0);
    Mask.resize(static_cast<size_t>(Width) * Height, 255);   // entierement visible par defaut
}

void Layer::SetPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (x < 0 || y < 0 || x >= Width || y >= Height)
        return;

    size_t idx = (static_cast<size_t>(y) * Width + x) * 4;
    Buffer[idx + 0] = r;
    Buffer[idx + 1] = g;
    Buffer[idx + 2] = b;
    Buffer[idx + 3] = a;
}

void Layer::DrawBrush(int centerX, int centerY, int radius, uint8_t r, uint8_t g, uint8_t b, uint8_t a,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    if (radius < 1)
        radius = 1;

    int rSquared = radius * radius;

    for (int y = centerY - radius; y <= centerY + radius; y++) {
        if (hasClip && (y < clipMinY || y > clipMaxY))
            continue;

        for (int x = centerX - radius; x <= centerX + radius; x++) {
            if (hasClip && (x < clipMinX || x > clipMaxX))
                continue;

            int dx = x - centerX;
            int dy = y - centerY;
            if (dx * dx + dy * dy <= rSquared)
                SetPixel(x, y, r, g, b, a);
        }
    }
}

void Layer::DrawBrushLine(int fromX, int fromY, int toX, int toY, int radius, uint8_t r, uint8_t g, uint8_t b, uint8_t a,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    WalkLine(fromX, fromY, toX, toY, [&](int x, int y) {
        DrawBrush(x, y, radius, r, g, b, a, hasClip, clipMinX, clipMinY, clipMaxX, clipMaxY);
    });
}

void Layer::DrawHighlighterLine(int fromX, int fromY, int toX, int toY, int size, uint8_t r, uint8_t g, uint8_t b, uint8_t a,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    WalkLine(fromX, fromY, toX, toY, [&](int x, int y) {
        StampHighlighter(x, y, size, hasClip, clipMinX, clipMinY, clipMaxX, clipMaxY,
            [&](int pixelX, int pixelY) { SetPixel(pixelX, pixelY, r, g, b, a); });
    });
}

void Layer::DrawPencilLine(int fromX, int fromY, int toX, int toY, int radius, int density, uint8_t r, uint8_t g, uint8_t b, uint8_t a,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    WalkLine(fromX, fromY, toX, toY, [&](int x, int y) {
        StampPencil(x, y, radius, density, hasClip, clipMinX, clipMinY, clipMaxX, clipMaxY,
            [&](int pixelX, int pixelY) { SetPixel(pixelX, pixelY, r, g, b, a); });
    });
}

void Layer::SetMaskPixel(int x, int y, uint8_t value) {
    if (x < 0 || y < 0 || x >= Width || y >= Height)
        return;

    Mask[static_cast<size_t>(y) * Width + x] = value;
}

void Layer::DrawMaskBrush(int centerX, int centerY, int radius, uint8_t value,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    if (radius < 1)
        radius = 1;

    int rSquared = radius * radius;

    for (int y = centerY - radius; y <= centerY + radius; y++) {
        if (hasClip && (y < clipMinY || y > clipMaxY))
            continue;

        for (int x = centerX - radius; x <= centerX + radius; x++) {
            if (hasClip && (x < clipMinX || x > clipMaxX))
                continue;

            int dx = x - centerX;
            int dy = y - centerY;
            if (dx * dx + dy * dy <= rSquared)
                SetMaskPixel(x, y, value);
        }
    }
}

void Layer::DrawMaskBrushLine(int fromX, int fromY, int toX, int toY, int radius, uint8_t value,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    WalkLine(fromX, fromY, toX, toY, [&](int x, int y) {
        DrawMaskBrush(x, y, radius, value, hasClip, clipMinX, clipMinY, clipMaxX, clipMaxY);
    });
}

void Layer::DrawMaskHighlighterLine(int fromX, int fromY, int toX, int toY, int size, uint8_t value,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    WalkLine(fromX, fromY, toX, toY, [&](int x, int y) {
        StampHighlighter(x, y, size, hasClip, clipMinX, clipMinY, clipMaxX, clipMaxY,
            [&](int pixelX, int pixelY) { SetMaskPixel(pixelX, pixelY, value); });
    });
}

void Layer::DrawMaskPencilLine(int fromX, int fromY, int toX, int toY, int radius, int density, uint8_t value,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    WalkLine(fromX, fromY, toX, toY, [&](int x, int y) {
        StampPencil(x, y, radius, density, hasClip, clipMinX, clipMinY, clipMaxX, clipMaxY,
            [&](int pixelX, int pixelY) { SetMaskPixel(pixelX, pixelY, value); });
    });
}

void Layer::FloodFill(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a, int tolerance,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    if (x < 0 || x >= Width || y < 0 || y >= Height)
        return;

    const size_t seedIndex = (static_cast<size_t>(y) * Width + x) * 4;
    const uint8_t seed[4] = {Buffer[seedIndex], Buffer[seedIndex + 1], Buffer[seedIndex + 2], Buffer[seedIndex + 3]};
    const uint8_t color[4] = {r, g, b, a};
    const int threshold = ToleranceThreshold(tolerance);

    ScanlineFill(Width, Height, x, y, hasClip, clipMinX, clipMinY, clipMaxX, clipMaxY,
        [&](size_t index) {
            for (int c = 0; c < 4; c++) {
                if (std::abs(Buffer[index * 4 + c] - seed[c]) > threshold)
                    return false;
            }
            return true;
        },
        [&](size_t index) {
            std::copy_n(color, 4, Buffer.begin() + index * 4);
        });
}

void Layer::DrawShape(Shape shape, int fromX, int fromY, int toX, int toY, int radius, uint8_t r, uint8_t g, uint8_t b, uint8_t a,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    TraceShape(shape, fromX, fromY, toX, toY, radius, Width, Height, hasClip, clipMinX, clipMinY, clipMaxX, clipMaxY,
        [&](int x, int y) { SetPixel(x, y, r, g, b, a); });
}

void Layer::DrawMaskShape(Shape shape, int fromX, int fromY, int toX, int toY, int radius, uint8_t value,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    TraceShape(shape, fromX, fromY, toX, toY, radius, Width, Height, hasClip, clipMinX, clipMinY, clipMaxX, clipMaxY,
        [&](int x, int y) { SetMaskPixel(x, y, value); });
}

void Layer::FloodFillMask(int x, int y, uint8_t value, int tolerance,
    bool hasClip, int clipMinX, int clipMinY, int clipMaxX, int clipMaxY) {
    if (x < 0 || x >= Width || y < 0 || y >= Height)
        return;

    const uint8_t seed = Mask[static_cast<size_t>(y) * Width + x];
    const int threshold = ToleranceThreshold(tolerance);

    ScanlineFill(Width, Height, x, y, hasClip, clipMinX, clipMinY, clipMaxX, clipMaxY,
        [&](size_t index) {
            return std::abs(Mask[index] - seed) <= threshold;
        },
        [&](size_t index) {
            Mask[index] = value;
        });
}

void Layer::MoveRegion(int minX, int minY, int maxX, int maxY, int offsetX, int offsetY,
    uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    const uint8_t fill[4] = {r, g, b, a};
    MoveBlock(Buffer, Width, Height, 4, minX, minY, maxX, maxY, offsetX, offsetY, fill);
}

void Layer::MoveMaskRegion(int minX, int minY, int maxX, int maxY, int offsetX, int offsetY, uint8_t value) {
    MoveBlock(Mask, Width, Height, 1, minX, minY, maxX, maxY, offsetX, offsetY, &value);
}

void Layer::LoadFromFile(const std::string& path) {
    int w, h, channels;
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &channels, 4);

    if (!data)
        throw FileNotFound(path);

    Width = w;
    Height = h;
    Buffer.assign(data, data + (static_cast<size_t>(w) * h * 4));
    stbi_image_free(data);

    Mask.assign(static_cast<size_t>(Width) * Height, 255);   // re-init masque a la taille de la nouvelle image
}

void Layer::Resize(int width, int height, bool fillWhite) {
    std::vector<uint8_t> buffer(static_cast<size_t>(width) * height * 4, static_cast<uint8_t>(fillWhite ? 255 : 0));
    std::vector<uint8_t> mask(static_cast<size_t>(width) * height, 255);

    const int copyWidth = std::min(Width, width);
    const int copyHeight = std::min(Height, height);
    for (int y = 0; y < copyHeight; y++) {
        std::copy_n(Buffer.begin() + static_cast<size_t>(y) * Width * 4, static_cast<size_t>(copyWidth) * 4,
            buffer.begin() + static_cast<size_t>(y) * width * 4);
        std::copy_n(Mask.begin() + static_cast<size_t>(y) * Width, copyWidth,
            mask.begin() + static_cast<size_t>(y) * width);
    }

    Width = width;
    Height = height;
    Buffer = std::move(buffer);
    Mask = std::move(mask);
}

}