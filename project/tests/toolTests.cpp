#include <catch2/catch_test_macros.hpp>
#include <string>

#include "tool.hpp"

using gimp::GetToolInfo;
using gimp::GetTools;
using gimp::ToolMode;

TEST_CASE("Outils : liste des outils", "[tool]") {
    const auto& tools = GetTools();

    for (std::size_t i = 0; i < tools.size(); i++) {
        CAPTURE(tools[i].Label);
        CHECK(std::string(tools[i].IconName).size() > 0);
        CHECK(std::string(tools[i].Label).size() > 0);
        CHECK(GetToolInfo(tools[i].Mode).Mode == tools[i].Mode);
        for (std::size_t j = i + 1; j < tools.size(); j++) {
            CAPTURE(tools[j].Label);
            CHECK(tools[i].Mode != tools[j].Mode);
            CHECK(tools[i].Shortcut != tools[j].Shortcut);
        }
    }
}

TEST_CASE("Outils : informations d'un outil", "[tool]") {
    CHECK(std::string(GetToolInfo(ToolMode::Eraser).Label) == "Gomme");
    CHECK(GetToolInfo(ToolMode::Brush).Shortcut == ImGuiKey_P);
    CHECK(GetToolInfo(ToolMode::Brush).UsesSize);
    CHECK_FALSE(GetToolInfo(ToolMode::Picker).UsesSize);
    CHECK_FALSE(GetToolInfo(ToolMode::Selection).UsesSize);
    CHECK(GetToolInfo(ToolMode::Bucket).Shortcut == (ImGuiMod_Shift | ImGuiKey_B));
    CHECK_FALSE(GetToolInfo(ToolMode::Bucket).UsesSize);
    CHECK(GetToolInfo(ToolMode::Shape).Shortcut == ImGuiKey_U);
    CHECK(GetToolInfo(ToolMode::Shape).UsesSize);
}
