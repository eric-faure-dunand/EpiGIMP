#include "filter.hpp"

#include <algorithm>
#include <cmath>

namespace gimp {

namespace {

struct Hsl {
    float H;
    float S;
    float L;
};

Hsl RgbToHsl(float r, float g, float b) {
    const float high = std::max({r, g, b});
    const float low = std::min({r, g, b});
    const float lightness = (high + low) / 2.0f;
    if (high == low)
        return {0.0f, 0.0f, lightness};

    const float delta = high - low;
    const float saturation = lightness > 0.5f ? delta / (2.0f - high - low) : delta / (high + low);
    float hue = 0.0f;
    if (high == r)
        hue = (g - b) / delta + (g < b ? 6.0f : 0.0f);
    else if (high == g)
        hue = (b - r) / delta + 2.0f;
    else
        hue = (r - g) / delta + 4.0f;
    return {hue / 6.0f, saturation, lightness};
}

float HueToChannel(float p, float q, float t) {
    t -= std::floor(t);
    if (t < 1.0f / 6.0f)
        return p + (q - p) * 6.0f * t;
    if (t < 0.5f)
        return q;
    if (t < 2.0f / 3.0f)
        return p + (q - p) * (2.0f / 3.0f - t) * 6.0f;
    return p;
}

void HslToRgb(const Hsl& color, float& r, float& g, float& b) {
    if (color.S <= 0.0f) {
        r = g = b = color.L;
        return;
    }
    const float q = color.L < 0.5f ? color.L * (1.0f + color.S) : color.L + color.S - color.L * color.S;
    const float p = 2.0f * color.L - q;
    r = HueToChannel(p, q, color.H + 1.0f / 3.0f);
    g = HueToChannel(p, q, color.H);
    b = HueToChannel(p, q, color.H - 1.0f / 3.0f);
}

}

uint8_t Filter::ClampToByte(float value) {
    if (value < 0.0f)
        return 0;
    if (value > 255.0f)
        return 255;
    return static_cast<uint8_t>(value + 0.5f);
}

void Filter::Grayscale(Layer& layer) {
    std::vector<uint8_t> buffer = layer.getBuffer();

    for (size_t i = 0; i < buffer.size(); i += 4) {
        int gray = (299 * buffer[i] + 587 * buffer[i + 1] + 114 * buffer[i + 2]) / 1000;

        buffer[i + 0] = static_cast<uint8_t>(gray);
        buffer[i + 1] = static_cast<uint8_t>(gray);
        buffer[i + 2] = static_cast<uint8_t>(gray);
    }

    layer.setBuffer(buffer);
}

void Filter::Invert(Layer& layer) {
    std::vector<uint8_t> buffer = layer.getBuffer();

    for (size_t i = 0; i < buffer.size(); i += 4) {
        buffer[i + 0] = static_cast<uint8_t>(255 - buffer[i + 0]);
        buffer[i + 1] = static_cast<uint8_t>(255 - buffer[i + 1]);
        buffer[i + 2] = static_cast<uint8_t>(255 - buffer[i + 2]);
    }

    layer.setBuffer(buffer);
}

void Filter::BrightnessContrast(Layer& layer, int brightness, int contrast) {
    std::vector<uint8_t> buffer = layer.getBuffer();

    float offset = brightness * 255.0f / 100.0f;
    float c = contrast * 255.0f / 100.0f;
    float factor = (259.0f * (c + 255.0f)) / (255.0f * (259.0f - c));

    for (size_t i = 0; i < buffer.size(); i += 4) {
        for (int k = 0; k < 3; k++)
            buffer[i + k] = ClampToByte(factor * (buffer[i + k] - 128.0f) + 128.0f + offset);
    }

    layer.setBuffer(buffer);
}

void Filter::VibranceSaturationHue(Layer& layer, int vibrance, int saturation, int hue) {
    std::vector<uint8_t> buffer = layer.getBuffer();

    const float vibranceAmount = vibrance / 100.0f;
    const float saturationScale = 1.0f + saturation / 100.0f;
    const float hueShift = hue / 360.0f;

    for (size_t i = 0; i < buffer.size(); i += 4) {
        Hsl color = RgbToHsl(buffer[i] / 255.0f, buffer[i + 1] / 255.0f, buffer[i + 2] / 255.0f);
        color.S = std::clamp(color.S * (1.0f + vibranceAmount * (1.0f - color.S)), 0.0f, 1.0f);
        color.S = std::clamp(color.S * saturationScale, 0.0f, 1.0f);
        color.H += hueShift;

        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        HslToRgb(color, r, g, b);
        buffer[i + 0] = ClampToByte(r * 255.0f);
        buffer[i + 1] = ClampToByte(g * 255.0f);
        buffer[i + 2] = ClampToByte(b * 255.0f);
    }

    layer.setBuffer(buffer);
}

}