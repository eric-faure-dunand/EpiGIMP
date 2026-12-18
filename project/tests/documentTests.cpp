#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "document.hpp"
#include "helpers.hpp"

using Catch::Matchers::WithinAbs;
using gimp::Document;
using gimp::test::CountPainted;
using gimp::test::PixelAt;

TEST_CASE("Document : creation avec un calque actif", "[document]") {
    Document doc(4, 3);

    CHECK(doc.getWidth() == 4);
    CHECK(doc.getHeight() == 3);
    CHECK(doc.getLayerCount() == 1);
    CHECK(doc.getActiveLayerIndex() == 0);
    REQUIRE(doc.getActiveLayer() != nullptr);
    CHECK(doc.getActiveLayer()->getName() == "Layer 1");
    CHECK(doc.getActiveLayer()->getWidth() == 4);
    CHECK(doc.getActiveLayer()->getHeight() == 3);
}

TEST_CASE("Document : ajout et suppression de calques", "[document]") {
    Document doc(4, 3);

    doc.AddLayer("A");
    doc.AddLayer("B");
    CHECK(doc.getLayerCount() == 3);
    CHECK(doc.getActiveLayerIndex() == 2);
    CHECK(doc.getActiveLayer()->getName() == "B");

    doc.RemoveLayer(-1);
    doc.RemoveLayer(3);
    CHECK(doc.getLayerCount() == 3);

    doc.RemoveLayer(2);
    CHECK(doc.getLayerCount() == 2);
    CHECK(doc.getActiveLayerIndex() == 1);

    doc.setActiveLayerIndex(0);
    doc.RemoveLayer(0);
    CHECK(doc.getLayerCount() == 1);
    CHECK(doc.getActiveLayerIndex() == 0);
    CHECK(doc.getLayer(0).getName() == "A");

    doc.RemoveLayer(0);
    CHECK(doc.getLayerCount() == 0);
    CHECK(doc.getActiveLayerIndex() == -1);
    CHECK(doc.getActiveLayer() == nullptr);
}

TEST_CASE("Document : composition des calques", "[document]") {
    Document doc(2, 1);
    doc.getLayer(0).SetPixel(0, 0, 255, 0, 0, 255);
    gimp::Layer& top = doc.AddLayer("Dessus");

    SECTION("calque du dessus opaque") {
        top.SetPixel(0, 0, 0, 0, 255, 255);
        CHECK(PixelAt(doc.Composite(), 2, 0, 0) == "(0,0,255,255)");
        CHECK(PixelAt(doc.Composite(), 2, 1, 0) == "(0,0,0,0)");
    }
    SECTION("calque du dessus cache") {
        top.SetPixel(0, 0, 0, 0, 255, 255);
        top.setVisible(false);
        CHECK(PixelAt(doc.Composite(), 2, 0, 0) == "(255,0,0,255)");
    }
    SECTION("calque du dessus masque") {
        top.SetPixel(0, 0, 0, 0, 255, 255);
        top.SetMaskPixel(0, 0, 0);
        CHECK(PixelAt(doc.Composite(), 2, 0, 0) == "(255,0,0,255)");
    }
    SECTION("calque du dessus semi-transparent") {
        top.SetPixel(0, 0, 0, 0, 255, 128);
        const std::vector<uint8_t> result = doc.Composite();
        CHECK_THAT(static_cast<double>(result[0]), WithinAbs(127.0, 1.0));
        CHECK(static_cast<int>(result[1]) == 0);
        CHECK_THAT(static_cast<double>(result[2]), WithinAbs(128.0, 1.0));
        CHECK_THAT(static_cast<double>(result[3]), WithinAbs(255.0, 1.0));
    }
}

TEST_CASE("Document : redimensionnement des calques", "[document]") {
    Document doc(2, 2);

    doc.Resize(4, 3);
    CHECK(doc.getWidth() == 4);
    CHECK(doc.getHeight() == 3);
    CHECK(doc.getLayer(0).getWidth() == 4);
    CHECK(doc.getLayer(0).getHeight() == 3);
    CHECK(doc.getLayer(0).getBuffer().size() == 48);
    CHECK(CountPainted(doc.getLayer(0).getBuffer()) == 0);
}

TEST_CASE("Document : nouveau projet vierge", "[document]") {
    Document doc(4, 3);
    doc.AddLayer("Dessus");
    doc.NewBlank(5, 2);

    CHECK(doc.getWidth() == 5);
    CHECK(doc.getHeight() == 2);
    REQUIRE(doc.getLayerCount() == 1);
    CHECK(doc.getActiveLayerIndex() == 0);
    CHECK(doc.getLayer(0).getName() == "Background");
    CHECK(doc.getLayer(0).getWidth() == 5);
    CHECK(CountPainted(doc.Composite()) == 10);
    CHECK(PixelAt(doc.Composite(), 5, 4, 1) == "(255,255,255,255)");
}

TEST_CASE("Document : fond du projet vierge reste blanc au redimensionnement", "[document]") {
    Document doc(1, 1);
    doc.NewBlank(2, 2);
    doc.Resize(3, 3);

    CHECK(PixelAt(doc.Composite(), 3, 2, 2) == "(255,255,255,255)");
}

TEST_CASE("Document : deplacement de calques", "[document]") {
    Document doc(2, 2);
    doc.AddLayer("A");
    doc.AddLayer("B");

    SECTION("le calque prend la place visee et le calque actif le suit") {
        doc.MoveLayer(2, 0);
        CHECK(doc.getLayer(0).getName() == "B");
        CHECK(doc.getLayer(1).getName() == "Layer 1");
        CHECK(doc.getLayer(2).getName() == "A");
        CHECK(doc.getActiveLayer()->getName() == "B");

        doc.MoveLayer(0, 2);
        CHECK(doc.getLayer(0).getName() == "Layer 1");
        CHECK(doc.getLayer(1).getName() == "A");
        CHECK(doc.getLayer(2).getName() == "B");
        CHECK(doc.getActiveLayer()->getName() == "B");
    }
    SECTION("le calque actif reste le meme quand un autre bouge") {
        doc.setActiveLayerIndex(1);
        doc.MoveLayer(2, 0);
        CHECK(doc.getActiveLayerIndex() == 2);
        CHECK(doc.getActiveLayer()->getName() == "A");
    }
    SECTION("index invalides sans effet") {
        doc.MoveLayer(-1, 0);
        doc.MoveLayer(0, 3);
        doc.MoveLayer(1, 1);
        CHECK(doc.getLayer(0).getName() == "Layer 1");
        CHECK(doc.getLayer(1).getName() == "A");
        CHECK(doc.getLayer(2).getName() == "B");
        CHECK(doc.getActiveLayerIndex() == 2);
    }
    SECTION("l'ordre change la composition") {
        doc.getLayer(1).SetPixel(0, 0, 255, 0, 0, 255);
        doc.getLayer(2).SetPixel(0, 0, 0, 0, 255, 255);
        CHECK(PixelAt(doc.Composite(), 2, 0, 0) == "(0,0,255,255)");
        doc.MoveLayer(2, 1);
        CHECK(PixelAt(doc.Composite(), 2, 0, 0) == "(255,0,0,255)");
    }
}
