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

TEST_CASE("Filtre : vibrance / saturation / teinte", "[filter]") {
    Layer layer(4, 1, "Calque");
    layer.SetPixel(0, 0, 255, 0, 0, 255);
    layer.SetPixel(1, 0, 120, 140, 160, 200);
    layer.SetPixel(2, 0, 90, 90, 90, 50);
    layer.SetPixel(3, 0, 12, 200, 77, 0);

    SECTION("reglages a zero : image inchangee") {
        const std::vector<uint8_t> before = layer.getBuffer();
        Filter::VibranceSaturationHue(layer, 0, 0, 0);
        CHECK(layer.getBuffer() == before);
    }
    SECTION("teinte : rotation des couleurs, alpha conserve") {
        Filter::VibranceSaturationHue(layer, 0, 0, 120);
        CHECK(PixelAt(layer.getBuffer(), 4, 0, 0) == "(0,255,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 4, 2, 0) == "(90,90,90,50)");
        Filter::VibranceSaturationHue(layer, 0, 0, -180);
        CHECK(PixelAt(layer.getBuffer(), 4, 0, 0) == "(255,0,255,255)");
    }
    SECTION("saturation -100 : niveaux de gris") {
        Filter::VibranceSaturationHue(layer, 0, -100, 0);
        CHECK(PixelAt(layer.getBuffer(), 4, 0, 0) == "(128,128,128,255)");
        CHECK(PixelAt(layer.getBuffer(), 4, 1, 0) == "(140,140,140,200)");
    }
    SECTION("saturation +100 : couleurs plus vives") {
        Filter::VibranceSaturationHue(layer, 0, 100, 0);
        CHECK(PixelAt(layer.getBuffer(), 4, 0, 0) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 4, 1, 0) == "(100,140,180,200)");
    }
    SECTION("vibrance : renforce les couleurs ternes, pas le gris ni les couleurs deja vives") {
        Filter::VibranceSaturationHue(layer, 100, 0, 0);
        CHECK(PixelAt(layer.getBuffer(), 4, 0, 0) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 4, 2, 0) == "(90,90,90,50)");
        const std::string dull = PixelAt(layer.getBuffer(), 4, 1, 0);
        CHECK(dull != "(120,140,160,200)");
        CHECK(dull == "(103,140,177,200)");
    }
}
