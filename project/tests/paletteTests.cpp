#include <catch2/catch_test_macros.hpp>

#include "palette.hpp"

using gimp::ColorSwatch;
using gimp::Palette;

TEST_CASE("Palette : couleurs de base", "[palette]") {
    Palette palette = Palette::Base();

    CHECK(palette.getSwatchCount() == 20);
    CHECK(palette.getRowCount() == 2);
    CHECK(palette.contains(0x00, 0x00, 0x00));
    CHECK(palette.contains(0xED, 0x1C, 0x24));
    CHECK_FALSE(palette.contains(1, 2, 3));
}

TEST_CASE("Palette : historique sans doublon jusqu'a saturation", "[palette]") {
    Palette history = Palette::Empty(3, 3);

    CHECK(history.getSwatchCount() == 3);
    CHECK(history.getRowCount() == 1);
    CHECK_FALSE(history.getSwatch(0).hasColor());

    CHECK(history.AddColor(1, 2, 3));
    CHECK_FALSE(history.AddColor(1, 2, 3));
    CHECK(history.contains(1, 2, 3));
    CHECK(history.AddColor(4, 5, 6));
    CHECK(history.AddColor(7, 8, 9));
    CHECK_FALSE(history.AddColor(10, 11, 12));
    CHECK(history.getSwatch(2).matches(7, 8, 9));
}

TEST_CASE("Palette : pastille de couleur", "[palette]") {
    ColorSwatch swatch;
    CHECK_FALSE(swatch.hasColor());

    swatch.setColor(1, 2, 3);
    CHECK(swatch.hasColor());
    CHECK(swatch.matches(1, 2, 3));
    CHECK_FALSE(swatch.matches(3, 2, 1));

    swatch.clear();
    CHECK_FALSE(swatch.hasColor());
    CHECK(ColorSwatch(4, 5, 6).matches(4, 5, 6));
}
