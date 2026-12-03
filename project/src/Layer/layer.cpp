#include "layer.hpp"

#include <algorithm>
#include <cstdlib>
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