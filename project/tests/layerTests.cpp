#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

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

TEST_CASE("Layer : seau remplit la zone de meme couleur", "[layer]") {
    Layer layer(5, 3, "Calque");
    for (int y = 0; y < 3; y++)
        layer.SetPixel(2, y, 0, 0, 0, 255);

    layer.FloodFill(0, 0, 255, 0, 0, 255, 0);

    CHECK(CountPainted(layer.getBuffer()) == 9);
    CHECK(PixelAt(layer.getBuffer(), 5, 1, 2) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 5, 2, 1) == "(0,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 5, 3, 1) == "(0,0,0,0)");
}

TEST_CASE("Layer : seau ne passe pas en diagonale", "[layer]") {
    Layer layer(3, 3, "Calque");
    layer.SetPixel(1, 0, 0, 0, 0, 255);
    layer.SetPixel(0, 1, 0, 0, 0, 255);

    layer.FloodFill(0, 0, 255, 0, 0, 255, 0);

    CHECK(PixelAt(layer.getBuffer(), 3, 0, 0) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 3, 1, 1) == "(0,0,0,0)");
    CHECK(CountPainted(layer.getBuffer()) == 3);
}

TEST_CASE("Layer : tolerance du seau", "[layer]") {
    Layer layer(3, 1, "Calque");
    layer.SetPixel(0, 0, 100, 100, 100, 255);
    layer.SetPixel(1, 0, 110, 100, 100, 255);
    layer.SetPixel(2, 0, 200, 100, 100, 255);

    SECTION("0 % : uniquement la meme couleur") {
        layer.FloodFill(0, 0, 0, 0, 255, 255, 0);
        CHECK(PixelAt(layer.getBuffer(), 3, 0, 0) == "(0,0,255,255)");
        CHECK(PixelAt(layer.getBuffer(), 3, 1, 0) == "(110,100,100,255)");
    }
    SECTION("3 % : ecart de 10 refuse") {
        layer.FloodFill(0, 0, 0, 0, 255, 255, 3);
        CHECK(PixelAt(layer.getBuffer(), 3, 1, 0) == "(110,100,100,255)");
    }
    SECTION("4 % : ecart de 10 accepte, ecart de 90 refuse") {
        layer.FloodFill(0, 0, 0, 0, 255, 255, 4);
        CHECK(PixelAt(layer.getBuffer(), 3, 1, 0) == "(0,0,255,255)");
        CHECK(PixelAt(layer.getBuffer(), 3, 2, 0) == "(200,100,100,255)");
    }
    SECTION("100 % : tout est rempli") {
        layer.SetPixel(1, 0, 0, 0, 0, 0);
        layer.FloodFill(0, 0, 0, 0, 255, 255, 100);
        CHECK(PixelAt(layer.getBuffer(), 3, 1, 0) == "(0,0,255,255)");
        CHECK(PixelAt(layer.getBuffer(), 3, 2, 0) == "(0,0,255,255)");
    }
}

TEST_CASE("Layer : seau avec la couleur deja presente", "[layer]") {
    Layer layer(4, 4, "Calque");

    layer.FloodFill(1, 1, 0, 0, 0, 0, 100);

    CHECK(CountPainted(layer.getBuffer()) == 0);
}

TEST_CASE("Layer : seau limite a la selection et hors limites", "[layer]") {
    Layer layer(4, 4, "Calque");

    SECTION("clic dans la selection") {
        layer.FloodFill(1, 1, 255, 0, 0, 255, 0, true, 1, 1, 2, 2);
        CHECK(CountPainted(layer.getBuffer()) == 4);
        CHECK(PixelAt(layer.getBuffer(), 4, 0, 0) == "(0,0,0,0)");
        CHECK(PixelAt(layer.getBuffer(), 4, 2, 2) == "(255,0,0,255)");
    }
    SECTION("clic hors de la selection") {
        layer.FloodFill(0, 0, 255, 0, 0, 255, 0, true, 1, 1, 2, 2);
        CHECK(CountPainted(layer.getBuffer()) == 0);
    }
    SECTION("clic hors du calque") {
        layer.FloodFill(-1, 0, 255, 0, 0, 255, 100);
        layer.FloodFill(0, 4, 255, 0, 0, 255, 100);
        CHECK(CountPainted(layer.getBuffer()) == 0);
    }
}

TEST_CASE("Layer : seau sur une grande image", "[layer]") {
    Layer layer(1000, 1000, "Calque");
    for (int y = 0; y < 999; y += 2) {
        for (int x = (y % 4 == 0) ? 0 : 1; x < ((y % 4 == 0) ? 999 : 1000); x++)
            layer.SetPixel(x, y, 0, 0, 0, 255);
    }

    layer.FloodFill(999, 1, 255, 0, 0, 255, 0);

    CHECK(CountPainted(layer.getBuffer()) == 1000 * 1000);
    CHECK(PixelAt(layer.getBuffer(), 1000, 5, 0) == "(0,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 1000, 0, 999) == "(255,0,0,255)");
}

TEST_CASE("Layer : seau en mode masque", "[layer]") {
    Layer layer(4, 1, "Calque");
    layer.SetMaskPixel(0, 0, 0);
    layer.SetMaskPixel(1, 0, 0);
    layer.SetMaskPixel(3, 0, 0);

    layer.FloodFillMask(0, 0, 255, 0);

    CHECK(layer.getMask()[0] == 255);
    CHECK(layer.getMask()[1] == 255);
    CHECK(layer.getMask()[3] == 0);
    CHECK(CountPainted(layer.getBuffer()) == 0);
}

TEST_CASE("Layer : forme reduite a un point", "[layer]") {
    Layer brush(11, 11, "Calque");
    brush.DrawBrush(5, 5, 2, 255, 0, 0, 255);

    const gimp::Shape shape = GENERATE(gimp::Shape::Ellipse, gimp::Shape::Rectangle, gimp::Shape::Triangle,
        gimp::Shape::Line, gimp::Shape::Pentagon, gimp::Shape::Hexagon, gimp::Shape::Arrow, gimp::Shape::Star,
        gimp::Shape::Heart);
    Layer layer(11, 11, "Calque");
    layer.DrawShape(shape, 5, 5, 5, 5, 2, 255, 0, 0, 255);

    CHECK(layer.getBuffer() == brush.getBuffer());
}

TEST_CASE("Layer : contour du rectangle", "[layer]") {
    Layer layer(12, 10, "Calque");
    layer.DrawShape(gimp::Shape::Rectangle, 2, 2, 9, 7, 1, 255, 0, 0, 255);

    CHECK(PixelAt(layer.getBuffer(), 12, 2, 2) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 12, 9, 7) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 12, 5, 2) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 12, 2, 4) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 12, 1, 4) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 12, 1, 1) == "(0,0,0,0)");
    CHECK(PixelAt(layer.getBuffer(), 12, 5, 4) == "(0,0,0,0)");
    CHECK(PixelAt(layer.getBuffer(), 12, 11, 9) == "(0,0,0,0)");

    Layer reversed(12, 10, "Calque");
    reversed.DrawShape(gimp::Shape::Rectangle, 9, 7, 2, 2, 1, 255, 0, 0, 255);
    CHECK(reversed.getBuffer() == layer.getBuffer());
}

TEST_CASE("Layer : epaisseur du contour suit la taille", "[layer]") {
    Layer layer(20, 20, "Calque");
    layer.DrawShape(gimp::Shape::Rectangle, 4, 4, 15, 15, 3, 255, 0, 0, 255);

    CHECK(PixelAt(layer.getBuffer(), 20, 10, 1) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 20, 10, 7) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 20, 10, 0) == "(0,0,0,0)");
    CHECK(PixelAt(layer.getBuffer(), 20, 10, 8) == "(0,0,0,0)");
}

TEST_CASE("Layer : contour du rond", "[layer]") {
    Layer layer(21, 15, "Calque");
    layer.DrawShape(gimp::Shape::Ellipse, 0, 0, 20, 14, 1, 255, 0, 0, 255);

    CHECK(PixelAt(layer.getBuffer(), 21, 10, 0) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 21, 10, 14) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 21, 0, 7) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 21, 20, 7) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 21, 10, 7) == "(0,0,0,0)");
    CHECK(PixelAt(layer.getBuffer(), 21, 0, 0) == "(0,0,0,0)");
    CHECK(PixelAt(layer.getBuffer(), 21, 20, 14) == "(0,0,0,0)");
}

TEST_CASE("Layer : contour du triangle", "[layer]") {
    Layer layer(21, 11, "Calque");
    layer.DrawShape(gimp::Shape::Triangle, 0, 0, 20, 10, 1, 255, 0, 0, 255);

    CHECK(PixelAt(layer.getBuffer(), 21, 10, 0) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 21, 0, 10) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 21, 20, 10) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 21, 10, 10) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 21, 0, 0) == "(0,0,0,0)");
    CHECK(PixelAt(layer.getBuffer(), 21, 20, 0) == "(0,0,0,0)");
    CHECK(PixelAt(layer.getBuffer(), 21, 10, 6) == "(0,0,0,0)");
}

TEST_CASE("Layer : ligne du point de depart au curseur", "[layer]") {
    Layer layer(12, 10, "Calque");
    layer.DrawShape(gimp::Shape::Line, 1, 1, 9, 7, 1, 255, 0, 0, 255);

    CHECK(PixelAt(layer.getBuffer(), 12, 1, 1) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 12, 9, 7) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 12, 5, 4) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 12, 9, 1) == "(0,0,0,0)");
    CHECK(PixelAt(layer.getBuffer(), 12, 1, 7) == "(0,0,0,0)");

    Layer reversed(12, 10, "Calque");
    reversed.DrawShape(gimp::Shape::Line, 9, 7, 1, 1, 1, 255, 0, 0, 255);
    CHECK(reversed.getBuffer() == layer.getBuffer());
}

TEST_CASE("Layer : nouvelles formes dans leur cadre et vides au centre", "[layer]") {
    const gimp::Shape shape = GENERATE(gimp::Shape::Pentagon, gimp::Shape::Hexagon, gimp::Shape::Arrow,
        gimp::Shape::Star, gimp::Shape::Heart);
    Layer layer(31, 31, "Calque");
    layer.DrawShape(shape, 5, 5, 25, 25, 1, 255, 0, 0, 255);

    int outside = 0;
    for (int y = 0; y < 31; y++) {
        for (int x = 0; x < 31; x++) {
            const bool inFrame = x >= 4 && x <= 26 && y >= 4 && y <= 26;
            if (!inFrame && layer.getBuffer()[(static_cast<size_t>(y) * 31 + x) * 4 + 3] != 0)
                outside++;
        }
    }
    CHECK(CountPainted(layer.getBuffer()) > 0);
    CHECK(outside == 0);
    CHECK(PixelAt(layer.getBuffer(), 31, 15, 15) == "(0,0,0,0)");
}

TEST_CASE("Layer : sommets des nouvelles formes", "[layer]") {
    Layer layer(31, 31, "Calque");

    SECTION("pentagone : pointe en haut, base en bas") {
        layer.DrawShape(gimp::Shape::Pentagon, 5, 5, 25, 25, 1, 255, 0, 0, 255);
        CHECK(PixelAt(layer.getBuffer(), 31, 15, 5) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 31, 15, 25) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 31, 9, 5) == "(0,0,0,0)");
        CHECK(PixelAt(layer.getBuffer(), 31, 5, 5) == "(0,0,0,0)");
    }
    SECTION("hexagone : pointes a gauche et a droite, plat en haut et en bas") {
        layer.DrawShape(gimp::Shape::Hexagon, 5, 5, 25, 15, 1, 255, 0, 0, 255);
        CHECK(PixelAt(layer.getBuffer(), 31, 5, 10) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 31, 25, 10) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 31, 15, 5) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 31, 15, 15) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 31, 5, 7) == "(0,0,0,0)");
        CHECK(PixelAt(layer.getBuffer(), 31, 5, 5) == "(0,0,0,0)");
    }
    SECTION("fleche : pointe a droite") {
        layer.DrawShape(gimp::Shape::Arrow, 5, 5, 25, 15, 1, 255, 0, 0, 255);
        CHECK(PixelAt(layer.getBuffer(), 31, 25, 10) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 31, 5, 10) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 31, 16, 5) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 31, 14, 5) == "(0,0,0,0)");
        CHECK(PixelAt(layer.getBuffer(), 31, 25, 5) == "(0,0,0,0)");
    }
    SECTION("etoile : pointe en haut") {
        layer.DrawShape(gimp::Shape::Star, 5, 5, 25, 25, 1, 255, 0, 0, 255);
        CHECK(PixelAt(layer.getBuffer(), 31, 15, 5) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 31, 5, 5) == "(0,0,0,0)");
    }
    SECTION("coeur : pointe en bas, creux en haut") {
        layer.DrawShape(gimp::Shape::Heart, 5, 5, 25, 25, 1, 255, 0, 0, 255);
        CHECK(PixelAt(layer.getBuffer(), 31, 15, 25) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 31, 15, 5) == "(0,0,0,0)");
    }
}

TEST_CASE("Layer : forme limitee a la selection et hors du calque", "[layer]") {
    Layer layer(12, 10, "Calque");

    SECTION("selection") {
        layer.DrawShape(gimp::Shape::Rectangle, 2, 2, 9, 7, 1, 255, 0, 0, 255, true, 0, 0, 5, 9);
        CHECK(PixelAt(layer.getBuffer(), 12, 2, 4) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 12, 9, 4) == "(0,0,0,0)");
    }
    SECTION("forme qui depasse du calque") {
        layer.DrawShape(gimp::Shape::Rectangle, -10, -10, 5, 5, 1, 255, 0, 0, 255);
        CHECK(PixelAt(layer.getBuffer(), 12, 5, 0) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 12, 0, 5) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 12, 8, 8) == "(0,0,0,0)");
    }
    SECTION("forme tres loin du calque") {
        layer.DrawShape(gimp::Shape::Ellipse, -5000, -5000, 5000, 5000, 50, 255, 0, 0, 255);
        CHECK(CountPainted(layer.getBuffer()) == 0);
    }
}

TEST_CASE("Layer : forme en mode masque", "[layer]") {
    Layer layer(8, 8, "Calque");
    layer.DrawMaskShape(gimp::Shape::Rectangle, 1, 1, 6, 6, 1, 0);

    CHECK(layer.getMask()[1 * 8 + 1] == 0);
    CHECK(layer.getMask()[3 * 8 + 3] == 255);
    CHECK(CountPainted(layer.getBuffer()) == 0);
}

TEST_CASE("Layer : deplacement d'une zone vers un endroit libre", "[layer]") {
    Layer layer(6, 4, "Calque");
    layer.SetPixel(1, 1, 255, 0, 0, 255);
    layer.SetPixel(2, 1, 0, 255, 0, 255);
    layer.MoveRegion(1, 1, 2, 2, 2, 1, 0, 0, 0, 0);

    CHECK(PixelAt(layer.getBuffer(), 6, 3, 2) == "(255,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 6, 4, 2) == "(0,255,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 6, 1, 1) == "(0,0,0,0)");
    CHECK(PixelAt(layer.getBuffer(), 6, 2, 1) == "(0,0,0,0)");
    CHECK(CountPainted(layer.getBuffer()) == 2);
}

TEST_CASE("Layer : deplacement remplit la zone videe avec la couleur donnee", "[layer]") {
    Layer layer(5, 5, "Background");
    layer.SetPixel(0, 0, 10, 20, 30, 255);
    layer.MoveRegion(0, 0, 1, 1, 3, 3, 255, 255, 255, 255);

    CHECK(PixelAt(layer.getBuffer(), 5, 3, 3) == "(10,20,30,255)");
    CHECK(PixelAt(layer.getBuffer(), 5, 0, 0) == "(255,255,255,255)");
    CHECK(PixelAt(layer.getBuffer(), 5, 1, 1) == "(255,255,255,255)");
    CHECK(PixelAt(layer.getBuffer(), 5, 2, 2) == "(0,0,0,0)");
}

TEST_CASE("Layer : deplacement qui chevauche la zone de depart", "[layer]") {
    Layer layer(5, 1, "Calque");
    for (int x = 0; x < 3; x++)
        layer.SetPixel(x, 0, static_cast<uint8_t>(10 * (x + 1)), 0, 0, 255);
    layer.MoveRegion(0, 0, 2, 0, 1, 0, 0, 0, 0, 0);

    CHECK(PixelAt(layer.getBuffer(), 5, 0, 0) == "(0,0,0,0)");
    CHECK(PixelAt(layer.getBuffer(), 5, 1, 0) == "(10,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 5, 2, 0) == "(20,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 5, 3, 0) == "(30,0,0,255)");
    CHECK(PixelAt(layer.getBuffer(), 5, 4, 0) == "(0,0,0,0)");
}

TEST_CASE("Layer : deplacement hors du calque", "[layer]") {
    Layer layer(4, 4, "Calque");
    for (int y = 0; y < 2; y++)
        for (int x = 0; x < 2; x++)
            layer.SetPixel(x, y, 255, 0, 0, 255);

    SECTION("en partie dehors : seule la partie dans le calque reste") {
        layer.MoveRegion(0, 0, 1, 1, 3, -1, 0, 0, 0, 0);
        CHECK(PixelAt(layer.getBuffer(), 4, 3, 0) == "(255,0,0,255)");
        CHECK(CountPainted(layer.getBuffer()) == 1);
    }
    SECTION("entierement dehors : la zone est perdue") {
        layer.MoveRegion(0, 0, 1, 1, -5, 0, 0, 0, 0, 0);
        CHECK(CountPainted(layer.getBuffer()) == 0);
    }
}

TEST_CASE("Layer : deplacement du masque", "[layer]") {
    Layer layer(4, 4, "Calque");
    layer.SetMaskPixel(0, 0, 0);
    layer.MoveMaskRegion(0, 0, 1, 1, 2, 2, 255);

    CHECK(layer.getMask()[2 * 4 + 2] == 0);
    CHECK(layer.getMask()[0] == 255);
    CHECK(std::count(layer.getMask().begin(), layer.getMask().end(), 0) == 1);
    CHECK(CountPainted(layer.getBuffer()) == 0);
}
