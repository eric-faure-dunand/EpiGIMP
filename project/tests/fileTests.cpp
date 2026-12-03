#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <filesystem>
#include <fstream>

#include "document.hpp"
#include "helpers.hpp"

using Catch::Matchers::WithinAbs;
using gimp::Document;
using gimp::test::CountPainted;
using gimp::test::PixelAt;
using gimp::test::TempDir;

namespace {

Document SampleDocument() {
    Document doc(3, 2);
    gimp::Layer& layer = doc.getLayer(0);
    layer.SetPixel(0, 0, 255, 0, 0, 255);
    layer.SetPixel(1, 0, 0, 255, 0, 255);
    layer.SetPixel(2, 0, 0, 0, 255, 255);
    layer.SetPixel(0, 1, 10, 20, 30, 255);
    layer.SetPixel(1, 1, 200, 100, 50, 128);
    layer.SetPixel(2, 1, 255, 255, 255, 255);
    return doc;
}

}

TEST_CASE("Fichiers : export puis reimport sans perte", "[file]") {
    TempDir dir;
    Document source = SampleDocument();
    const std::string name = GENERATE(std::string("image.png"), std::string("image.bmp"), std::string("IMAGE.PNG"));
    const std::string path = dir.File(name);
    CAPTURE(path);

    source.SaveToFile(path);
    REQUIRE(std::filesystem::exists(path));

    Document loaded(1, 1);
    loaded.LoadBaseLayerFromFile(path);
    CHECK(loaded.getWidth() == 3);
    CHECK(loaded.getHeight() == 2);
    CHECK(loaded.getLayerCount() == 1);
    CHECK(loaded.getActiveLayerIndex() == 0);
    CHECK(loaded.getLayer(0).getName() == "Background");
    CHECK(PixelAt(loaded.getLayer(0).getBuffer(), 3, 1, 0) == "(0,255,0,255)");
    CHECK(loaded.getLayer(0).getBuffer() == source.Composite());
}

TEST_CASE("Fichiers : export puis reimport JPG avec perte", "[file]") {
    TempDir dir;
    const std::string path = dir.File("image.jpg");
    Document source(8, 8);
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++)
            source.getLayer(0).SetPixel(x, y, 200, 100, 50, 255);
    }

    source.SaveToFile(path);
    REQUIRE(std::filesystem::exists(path));

    Document loaded(1, 1);
    loaded.LoadBaseLayerFromFile(path);
    const std::vector<uint8_t>& buffer = loaded.getLayer(0).getBuffer();
    CHECK(loaded.getWidth() == 8);
    CHECK(loaded.getHeight() == 8);
    CHECK_THAT(static_cast<double>(buffer[0]), WithinAbs(200.0, 8.0));
    CHECK_THAT(static_cast<double>(buffer[1]), WithinAbs(100.0, 8.0));
    CHECK_THAT(static_cast<double>(buffer[2]), WithinAbs(50.0, 8.0));
    CHECK(static_cast<int>(buffer[3]) == 255);
}

TEST_CASE("Fichiers : export refuse", "[file]") {
    TempDir dir;
    Document doc = SampleDocument();

    CHECK_THROWS_AS(doc.SaveToFile(dir.File("image.txt")), Error);
    CHECK_FALSE(std::filesystem::exists(dir.File("image.txt")));
    CHECK_THROWS_AS(doc.SaveToFile(dir.File("sans_extension")), Error);
    CHECK_THROWS_AS(doc.SaveToFile(dir.File("absent/image.png")), Error);
}

TEST_CASE("Fichiers : import refuse sans modifier le document", "[file]") {
    TempDir dir;
    Document doc(3, 2);

    SECTION("fichier introuvable") {
        CHECK_THROWS_AS(doc.LoadBaseLayerFromFile(dir.File("absent.png")), FileNotFound);
    }
    SECTION("fichier qui n'est pas une image") {
        std::ofstream(dir.File("faux.png")) << "pas une image";
        CHECK_THROWS_AS(doc.LoadBaseLayerFromFile(dir.File("faux.png")), FileNotFound);
    }
    CHECK(doc.getWidth() == 3);
    CHECK(doc.getLayerCount() == 1);
    CHECK(doc.getLayer(0).getName() == "Layer 1");
}

TEST_CASE("Fichiers : redimensionnement apres import", "[file]") {
    TempDir dir;
    const std::string path = dir.File("image.png");
    SampleDocument().SaveToFile(path);

    Document doc(1, 1);
    doc.LoadBaseLayerFromFile(path);
    doc.AddLayer("Dessus");
    doc.Resize(5, 4);

    CHECK(PixelAt(doc.getLayer(0).getBuffer(), 5, 0, 0) == "(255,0,0,255)");
    CHECK(PixelAt(doc.getLayer(0).getBuffer(), 5, 4, 3) == "(255,255,255,255)");
    CHECK(PixelAt(doc.getLayer(1).getBuffer(), 5, 4, 3) == "(0,0,0,0)");
}

TEST_CASE("Fichiers : importer ajoute un calque au-dessus", "[file]") {
    TempDir dir;
    const std::string path = dir.File("image.png");
    SampleDocument().SaveToFile(path);

    SECTION("image plus petite que le document") {
        Document doc(5, 4);
        gimp::Layer& layer = doc.ImportLayerFromFile(path);

        CHECK(doc.getWidth() == 5);
        CHECK(doc.getHeight() == 4);
        REQUIRE(doc.getLayerCount() == 2);
        CHECK(doc.getActiveLayerIndex() == 1);
        CHECK(&layer == &doc.getLayer(1));
        CHECK(layer.getName() == "image.png");
        CHECK(layer.getWidth() == 5);
        CHECK(layer.getMask().size() == 20);
        CHECK(PixelAt(layer.getBuffer(), 5, 0, 0) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 5, 2, 1) == "(255,255,255,255)");
        CHECK(PixelAt(layer.getBuffer(), 5, 3, 0) == "(0,0,0,0)");
        CHECK(PixelAt(layer.getBuffer(), 5, 0, 2) == "(0,0,0,0)");
        CHECK(CountPainted(layer.getBuffer()) == 6);
    }
    SECTION("image plus grande que le document") {
        Document doc(2, 1);
        gimp::Layer& layer = doc.ImportLayerFromFile(path);

        CHECK(doc.getWidth() == 2);
        CHECK(doc.getHeight() == 1);
        CHECK(layer.getBuffer().size() == 8);
        CHECK(PixelAt(layer.getBuffer(), 2, 0, 0) == "(255,0,0,255)");
        CHECK(PixelAt(layer.getBuffer(), 2, 1, 0) == "(0,255,0,255)");
    }
}

TEST_CASE("Fichiers : importer refuse sans modifier le document", "[file]") {
    TempDir dir;
    Document doc(3, 2);

    SECTION("fichier introuvable") {
        CHECK_THROWS_AS(doc.ImportLayerFromFile(dir.File("absent.png")), FileNotFound);
    }
    SECTION("fichier qui n'est pas une image") {
        std::ofstream(dir.File("faux.png")) << "pas une image";
        CHECK_THROWS_AS(doc.ImportLayerFromFile(dir.File("faux.png")), FileNotFound);
    }
    CHECK(doc.getLayerCount() == 1);
    CHECK(doc.getActiveLayerIndex() == 0);
}
