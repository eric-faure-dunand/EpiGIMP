#include <catch2/catch_test_macros.hpp>

#include "filter.hpp"
#include "helpers.hpp"

using gimp::Filter;
using gimp::Layer;
using gimp::test::PixelAt;

TEST_CASE("Filtre : niveaux de gris", "[filter]") {
    Layer layer(1, 1, "Calque");
    layer.SetPixel(0, 0, 100, 150, 200, 77);

    Filter::Grayscale(layer);
    CHECK(PixelAt(layer.getBuffer(), 1, 0, 0) == "(140,140,140,77)");
}

TEST_CASE("Filtre : inversion des couleurs", "[filter]") {
    Layer layer(1, 1, "Calque");
    layer.SetPixel(0, 0, 10, 20, 250, 99);

    Filter::Invert(layer);
    CHECK(PixelAt(layer.getBuffer(), 1, 0, 0) == "(245,235,5,99)");
    Filter::Invert(layer);
    CHECK(PixelAt(layer.getBuffer(), 1, 0, 0) == "(10,20,250,99)");
}

TEST_CASE("Filtre : luminosite / contraste", "[filter]") {
    Layer layer(1, 1, "Calque");

    SECTION("valeurs neutres") {
        layer.SetPixel(0, 0, 10, 128, 250, 60);
        Filter::BrightnessContrast(layer, 0, 0);
        CHECK(PixelAt(layer.getBuffer(), 1, 0, 0) == "(10,128,250,60)");
    }
    SECTION("luminosite +100") {
        layer.SetPixel(0, 0, 10, 128, 250, 60);
        Filter::BrightnessContrast(layer, 100, 0);
        CHECK(PixelAt(layer.getBuffer(), 1, 0, 0) == "(255,255,255,60)");
    }
    SECTION("luminosite -100") {
        layer.SetPixel(0, 0, 10, 128, 250, 60);
        Filter::BrightnessContrast(layer, -100, 0);
        CHECK(PixelAt(layer.getBuffer(), 1, 0, 0) == "(0,0,0,60)");
    }
    SECTION("contraste +100") {
        layer.SetPixel(0, 0, 100, 128, 150, 60);
        Filter::BrightnessContrast(layer, 0, 100);
        CHECK(PixelAt(layer.getBuffer(), 1, 0, 0) == "(0,128,255,60)");
    }
    SECTION("contraste -100") {
        layer.SetPixel(0, 0, 10, 200, 250, 60);
        Filter::BrightnessContrast(layer, 0, -100);
        CHECK(PixelAt(layer.getBuffer(), 1, 0, 0) == "(128,128,128,60)");
    }
}
