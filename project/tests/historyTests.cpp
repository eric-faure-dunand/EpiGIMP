#include <catch2/catch_test_macros.hpp>

#include "helpers.hpp"
#include "history.hpp"

using gimp::Document;
using gimp::History;
using gimp::test::PixelAt;

TEST_CASE("Historique : annuler / retablir un trait", "[history]") {
    Document doc(4, 4);
    History history(doc, 5);
    CHECK_FALSE(history.canUndo());
    CHECK_FALSE(history.canRedo());

    history.RecordPixels(0);
    doc.getLayer(0).SetPixel(1, 1, 9, 9, 9, 255);
    CHECK(history.canUndo());

    history.Undo();
    CHECK(PixelAt(doc.getLayer(0).getBuffer(), 4, 1, 1) == "(0,0,0,0)");
    CHECK_FALSE(history.canUndo());
    CHECK(history.canRedo());

    history.Redo();
    CHECK(PixelAt(doc.getLayer(0).getBuffer(), 4, 1, 1) == "(9,9,9,255)");
    CHECK(history.canUndo());
    CHECK_FALSE(history.canRedo());
}

TEST_CASE("Historique : piles vides sans effet", "[history]") {
    Document doc(2, 2);
    History history(doc, 5);

    history.Undo();
    history.Redo();
    CHECK(PixelAt(doc.getLayer(0).getBuffer(), 2, 0, 0) == "(0,0,0,0)");
    CHECK_FALSE(history.canUndo());
    CHECK_FALSE(history.canRedo());
}

TEST_CASE("Historique : profondeur limitee", "[history]") {
    Document doc(1, 1);
    History history(doc, 2);

    for (uint8_t value = 1; value <= 3; value++) {
        history.RecordPixels(0);
        doc.getLayer(0).SetPixel(0, 0, value, 0, 0, 255);
    }
    history.Undo();
    history.Undo();
    CHECK(PixelAt(doc.getLayer(0).getBuffer(), 1, 0, 0) == "(1,0,0,255)");
    CHECK_FALSE(history.canUndo());
}

TEST_CASE("Historique : nouvelle action apres annulation vide le retablir", "[history]") {
    Document doc(2, 2);
    History history(doc, 5);

    history.RecordPixels(0);
    doc.getLayer(0).SetPixel(0, 0, 1, 1, 1, 255);
    history.Undo();
    CHECK(history.canRedo());

    history.RecordPixels(0);
    CHECK_FALSE(history.canRedo());
}

TEST_CASE("Historique : annuler / retablir un redimensionnement", "[history]") {
    Document doc(2, 2);
    History history(doc, 5);
    doc.getLayer(0).SetPixel(1, 1, 5, 6, 7, 255);

    history.RecordResize();
    doc.Resize(4, 3);

    history.Undo();
    CHECK(doc.getWidth() == 2);
    CHECK(doc.getHeight() == 2);
    CHECK(doc.getLayer(0).getWidth() == 2);
    CHECK(doc.getLayer(0).getBuffer().size() == 16);
    CHECK(PixelAt(doc.getLayer(0).getBuffer(), 2, 1, 1) == "(5,6,7,255)");

    history.Redo();
    CHECK(doc.getWidth() == 4);
    CHECK(doc.getHeight() == 3);
    CHECK(doc.getLayer(0).getBuffer().size() == 48);
    CHECK(PixelAt(doc.getLayer(0).getBuffer(), 4, 1, 1) == "(5,6,7,255)");
}

TEST_CASE("Historique : suppression de calque", "[history]") {
    Document doc(2, 2);
    History history(doc, 5);
    doc.AddLayer("Dessus");

    SECTION("les index suivants sont decales") {
        history.RecordPixels(1);
        doc.getLayer(1).SetPixel(0, 0, 1, 1, 1, 255);
        doc.RemoveLayer(0);
        history.ForgetLayer(0);
        REQUIRE(history.canUndo());
        history.Undo();
        CHECK(doc.getLayer(0).getName() == "Dessus");
        CHECK(PixelAt(doc.getLayer(0).getBuffer(), 2, 0, 0) == "(0,0,0,0)");
    }
    SECTION("les actions du calque supprime sont oubliees") {
        history.RecordPixels(1);
        doc.RemoveLayer(1);
        history.ForgetLayer(1);
        CHECK_FALSE(history.canUndo());
    }
}

TEST_CASE("Historique : deplacement de calque", "[history]") {
    Document doc(2, 2);
    History history(doc, 5);
    doc.AddLayer("Dessus");

    SECTION("annuler un trait suit le calque deplace") {
        history.RecordPixels(1);
        doc.getLayer(1).SetPixel(0, 0, 1, 1, 1, 255);
        doc.MoveLayer(1, 0);
        history.MoveLayer(1, 0);

        history.Undo();
        CHECK(doc.getLayer(0).getName() == "Dessus");
        CHECK(PixelAt(doc.getLayer(0).getBuffer(), 2, 0, 0) == "(0,0,0,0)");
        history.Redo();
        CHECK(PixelAt(doc.getLayer(0).getBuffer(), 2, 0, 0) == "(1,1,1,255)");
        CHECK(PixelAt(doc.getLayer(1).getBuffer(), 2, 0, 0) == "(0,0,0,0)");
    }
    SECTION("annuler un redimensionnement apres ajout et deplacement d'un calque") {
        doc.getLayer(0).SetPixel(1, 1, 5, 5, 5, 255);
        history.RecordResize();
        doc.Resize(3, 3);
        doc.AddLayer("Nouveau");
        doc.MoveLayer(2, 0);
        history.MoveLayer(2, 0);

        history.Undo();
        CHECK(doc.getWidth() == 2);
        CHECK(doc.getLayer(0).getName() == "Nouveau");
        CHECK(doc.getLayer(0).getBuffer().size() == 16);
        CHECK(doc.getLayer(1).getName() == "Layer 1");
        CHECK(PixelAt(doc.getLayer(1).getBuffer(), 2, 1, 1) == "(5,5,5,255)");
        CHECK(doc.getLayer(2).getBuffer().size() == 16);
    }
}
