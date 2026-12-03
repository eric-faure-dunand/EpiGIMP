#include <algorithm>
#include <catch2/catch_test_macros.hpp>

#include "helpers.hpp"
#include "layer.hpp"

using gimp::Layer;
using gimp::test::CountPainted;
using gimp::test::PixelAt;

TEST_CASE("Layer : creation avec buffer transparent et masque visible", "[layer]") {
    Layer layer(4, 3, "Calque");

    CHECK(layer.getWidth() == 4);
    CHECK(layer.getHeight() == 3);
    CHECK(layer.getName() == "Calque");
    CHECK(layer.isVisible());
    CHECK(layer.getBuffer().size() == 48);
    CHECK(CountPainted(layer.getBuffer()) == 0);
    CHECK(layer.getMask().size() == 12);
    CHECK(std::count(layer.getMask().begin(), layer.getMask().end(), 255) == 12);
}

TEST_CASE("Layer : SetPixel ecrit un pixel RGBA et ignore le hors-limites", "[layer]") {
    Layer layer(4, 3, "Calque");

    layer.SetPixel(1, 2, 10, 20, 30, 40);
    CHECK(PixelAt(layer.getBuffer(), 4, 1, 2) == "(10,20,30,40)");

    layer.SetPixel(-1, 0, 1, 1, 1, 1);
    layer.SetPixel(0, -1, 1, 1, 1, 1);
    layer.SetPixel(4, 0, 1, 1, 1, 1);
    layer.SetPixel(0, 3, 1, 1, 1, 1);
    CHECK(CountPainted(layer.getBuffer()) == 1);
}

TEST_CASE("Layer : pinceau en disque", "[layer]") {
    Layer layer(11, 11, "Calque");

    SECTION("rayon 2") {
        layer.DrawBrush(5, 5, 2, 255, 0, 0, 255);
        CHECK(CountPainted(layer.getBuffer()) == 13);
        CHECK(PixelAt(layer.getBuffer(), 11, 7, 5) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 11, 7, 7) == "(0,0,0,0)");
    }
    SECTION("rayon 0 ramene a 1") {
        layer.DrawBrush(5, 5, 0, 255, 0, 0, 255);
        CHECK(CountPainted(layer.getBuffer()) == 5);
    }
    SECTION("limite a la selection") {
        layer.DrawBrush(5, 5, 2, 255, 0, 0, 255, true, 5, 5, 10, 10);
        CHECK(CountPainted(layer.getBuffer()) == 6);
        CHECK(PixelAt(layer.getBuffer(), 11, 4, 5) == "(0,0,0,0)");
    }
}

TEST_CASE("Layer : trait de pinceau entre deux points", "[layer]") {
    Layer layer(12, 5, "Calque");

    layer.DrawBrushLine(1, 2, 10, 2, 1, 0, 0, 255, 255);
    CHECK(PixelAt(layer.getBuffer(), 12, 1, 2) == "(0,0,255,255)");
    CHECK(PixelAt(layer.getBuffer(), 12, 5, 2) == "(0,0,255,255)");
    CHECK(PixelAt(layer.getBuffer(), 12, 10, 2) == "(0,0,255,255)");
    CHECK(PixelAt(layer.getBuffer(), 12, 5, 4) == "(0,0,0,0)");
    CHECK(CountPainted(layer.getBuffer()) == 32);
}

TEST_CASE("Layer : stabilo en parallelogramme", "[layer]") {
    Layer layer(20, 20, "Calque");

    layer.DrawHighlighterLine(10, 10, 10, 10, 4, 0, 255, 0, 255);
    CHECK(CountPainted(layer.getBuffer()) == 20);
    CHECK(PixelAt(layer.getBuffer(), 20, 13, 8) == "(0,255,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 20, 6, 11) == "(0,255,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 20, 6, 8) == "(0,0,0,0)");
    CHECK(PixelAt(layer.getBuffer(), 20, 13, 11) == "(0,0,0,0)");
}

TEST_CASE("Layer : crayon avec grain", "[layer]") {
    SECTION("densite 100 identique au pinceau") {
        Layer pencil(21, 21, "Crayon");
        Layer brush(21, 21, "Pinceau");
        pencil.DrawPencilLine(10, 10, 10, 10, 5, 100, 255, 0, 0, 255);
        brush.DrawBrush(10, 10, 5, 255, 0, 0, 255);
        CHECK(CountPainted(pencil.getBuffer()) == CountPainted(brush.getBuffer()));
        CHECK(pencil.getBuffer() == brush.getBuffer());
    }
    SECTION("densite 50 partielle et deterministe") {
        Layer first(41, 41, "Crayon 1");
        Layer second(41, 41, "Crayon 2");
        Layer brush(41, 41, "Pinceau");
        first.DrawPencilLine(20, 20, 20, 20, 15, 50, 255, 0, 0, 255);
        second.DrawPencilLine(20, 20, 20, 20, 15, 50, 255, 0, 0, 255);
        brush.DrawBrush(20, 20, 15, 255, 0, 0, 255);
        CHECK(CountPainted(first.getBuffer()) > 0);
        CHECK(CountPainted(first.getBuffer()) < CountPainted(brush.getBuffer()));
        CHECK(first.getBuffer() == second.getBuffer());
    }
}

TEST_CASE("Layer : gomme remet les pixels en transparent", "[layer]") {
    Layer layer(11, 11, "Calque");

    layer.DrawBrush(5, 5, 3, 255, 255, 255, 255);
    CHECK(CountPainted(layer.getBuffer()) > 0);
    layer.DrawBrushLine(5, 5, 5, 5, 3, 0, 0, 0, 0);
    CHECK(CountPainted(layer.getBuffer()) == 0);
}

TEST_CASE("Layer : edition du masque", "[layer]") {
    Layer layer(20, 20, "Calque");
    const std::vector<uint8_t>& mask = layer.getMask();

    SECTION("pixel et hors-limites") {
        layer.SetMaskPixel(0, 0, 0);
        layer.SetMaskPixel(-1, 0, 0);
        layer.SetMaskPixel(20, 0, 0);
        CHECK(std::count(mask.begin(), mask.end(), 0) == 1);
    }
    SECTION("pinceau cache puis rend visible") {
        layer.DrawMaskBrushLine(10, 10, 10, 10, 1, 0);
        CHECK(std::count(mask.begin(), mask.end(), 0) == 5);
        layer.DrawMaskBrush(10, 10, 1, 255);
        CHECK(std::count(mask.begin(), mask.end(), 0) == 0);
    }
    SECTION("stabilo") {
        layer.DrawMaskHighlighterLine(10, 10, 10, 10, 4, 0);
        CHECK(std::count(mask.begin(), mask.end(), 0) == 20);
    }
    SECTION("crayon densite 100") {
        layer.DrawMaskPencilLine(10, 10, 10, 10, 2, 100, 0);
        CHECK(std::count(mask.begin(), mask.end(), 0) == 13);
    }
    CHECK(CountPainted(layer.getBuffer()) == 0);
}

TEST_CASE("Layer : redimensionnement", "[layer]") {
    SECTION("agrandir en blanc conserve le contenu") {
        Layer layer(2, 2, "Background");
        layer.SetPixel(1, 1, 10, 20, 30, 255);
        layer.SetMaskPixel(1, 1, 7);
        layer.Resize(3, 3, true);
        CHECK(layer.getWidth() == 3);
        CHECK(layer.getHeight() == 3);
        CHECK(layer.getBuffer().size() == 36);
        CHECK(PixelAt(layer.getBuffer(), 3, 1, 1) == "(10,20,30,255)");
        CHECK(PixelAt(layer.getBuffer(), 3, 0, 0) == "(0,0,0,0)");
        CHECK(PixelAt(layer.getBuffer(), 3, 2, 2) == "(255,255,255,255)");
        CHECK(static_cast<int>(layer.getMask()[4]) == 7);
        CHECK(static_cast<int>(layer.getMask()[8]) == 255);
    }
    SECTION("agrandir en transparent puis reduire") {
        Layer layer(2, 2, "Calque");
        layer.SetPixel(0, 0, 1, 2, 3, 4);
        layer.Resize(3, 2, false);
        CHECK(PixelAt(layer.getBuffer(), 3, 2, 0) == "(0,0,0,0)");
        layer.Resize(1, 1, false);
        CHECK(layer.getBuffer().size() == 4);
        CHECK(layer.getMask().size() == 1);
        CHECK(PixelAt(layer.getBuffer(), 1, 0, 0) == "(1,2,3,4)");
    }
}
