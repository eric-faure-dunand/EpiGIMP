#ifndef UI_HPP
    #define UI_HPP

    #include <memory>
    #include <optional>
    #include <string>

    #include <glad/gl.h>
    #include <GLFW/glfw3.h>

    #include "imgui.h"
    #include "imgui_impl_glfw.h"
    #include "imgui_impl_opengl3.h"
    #include "nfd.h"
    #include "Error.hpp"
    #include "canvas.hpp"
    #include "document.hpp"
    #include "filter.hpp"
    #include "history.hpp"
    #include "iconLibrary.hpp"
    #include "palette.hpp"
    #include "theme.hpp"
    #include "tool.hpp"
    #include "widgets.hpp"

namespace gimp {

class UI {
    static constexpr float ToolIconSize = 24.0f;
    static constexpr int BrushSizeMin = 1;
    static constexpr int BrushSizeMax = 50;
    static constexpr std::size_t HistoryDepth = 15;
    static constexpr float ColorFieldWidth = 200.0f;
    static constexpr float SizeSliderWidth = 160.0f;
    static constexpr int GrainDensityMin = 1;
    static constexpr int GrainDensityMax = 100;
    static constexpr float GrainSliderWidth = 120.0f;
    static constexpr int ToleranceMin = 0;
    static constexpr int ToleranceMax = 100;
    static constexpr float ToleranceSliderWidth = 120.0f;
    static constexpr float ZoomMin = 12.5f;
    static constexpr float ZoomMax = 800.0f;
    static constexpr float ZoomSliderWidth = 120.0f;
    static constexpr float SwatchSize = 13.0f;
    static constexpr int MinSelectionSize = 5;
    static constexpr int ColorHistorySize = 10;
    static constexpr float SidePanelMinWidth = 200.0f;
    static constexpr float CanvasMinWidth = 200.0f;
    static constexpr float SplitterWidth = 6.0f;
    static constexpr ImVec2 StatusBarPadding = ImVec2(8.0f, 4.0f);
    static constexpr int DefaultWidth = 600;
    static constexpr int DefaultHeight = 800;
    static constexpr const char* UntitledProjectPath = "untitledProject.png";
    static constexpr const char* SavePopupTitle = "Sauvegarder le projet ?";
    static constexpr ImGuiWindowFlags PanelFlags = ImGuiWindowFlags_NoMove
                                                 | ImGuiWindowFlags_NoResize
                                                 | ImGuiWindowFlags_NoCollapse
                                                 | ImGuiWindowFlags_NoTitleBar
                                                 | ImGuiWindowFlags_NoBringToFrontOnFocus
                                                 | ImGuiWindowFlags_NoScrollbar
                                                 | ImGuiWindowFlags_NoScrollWithMouse;
    static constexpr ImGuiWindowFlags ToolbarFlags = (PanelFlags & ~(ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
                                                   | ImGuiWindowFlags_HorizontalScrollbar;

    GLFWwindow* Window = nullptr;
    bool ShouldClose = false;
    bool ToolbarScrolls = false;
    std::unique_ptr<Canvas> MyCanvas;
    std::unique_ptr<Document> MyDocument;
    std::unique_ptr<IconLibrary> Icons;

    char ExportPathBuffer[4096] = "";
    std::string StatusMessage;
    float SidePanelWidth = 260.0f;

    int FilterBrightness = 0;
    int FilterContrast = 0;
    bool OpenBrightnessPopup = false;
    int FilterVibrance = 0;
    int FilterSaturation = 0;
    int FilterHue = 0;
    bool OpenColorPopup = false;

    std::string PendingProjectPath;
    bool ClosePending = false;
    bool OpenSavePopup = false;

    bool MouseInCanvas = false;
    bool MouseDown = false;
    bool StrokeStarted = false;
    bool MouseDragging = false;
    int MousePixelX = 0;
    int MousePixelY = 0;
    int LastPixelX = 0;
    int LastPixelY = 0;

    float ZoomPercent = 100.0f;
    float AppliedZoomPercent = 100.0f;

    bool ResizingCanvas = false;
    int PreviewWidth = 0;
    int PreviewHeight = 0;

    int BrushColor[3] = {0, 0, 0};
    float BrushAlpha = 1.0f;
    Palette BasePalette = Palette::Base();
    Palette ColorHistory = Palette::Empty(ColorHistorySize, ColorHistorySize);
    int BrushSize = 4;
    int GrainDensity = 50;
    int FillTolerance = 0;
    Shape CurrentShape = Shape::Ellipse;
    bool ShapeDragging = false;
    int ShapeStartX = 0;
    int ShapeStartY = 0;
    std::vector<uint8_t> ShapeBase;
    bool SelectionMoving = false;
    int MoveStartX = 0;
    int MoveStartY = 0;
    int MoveFromX = 0;
    int MoveFromY = 0;
    std::vector<uint8_t> MoveBase;
    bool CreatingSelection = false;
    bool DrawingOutsideSelection = false;
    int GrabbedHandle = -1;
    int GrabStartX = 0;
    int GrabStartY = 0;
    int GrabFromMinX = 0;
    int GrabFromMinY = 0;
    int GrabFromMaxX = 0;
    int GrabFromMaxY = 0;
    ToolMode CurrentTool = ToolMode::Brush;
    bool EditingMask = false;
    bool PickingColor = false;
    bool ColorPickerWasOpen = false;

    int LayerCounter = 1;

    std::unique_ptr<History> MyHistory;

    bool HasSelection = false;
    int SelectionStartX = 0;
    int SelectionStartY = 0;
    int SelectionMinX = 0;
    int SelectionMinY = 0;
    int SelectionMaxX = 0;
    int SelectionMaxY = 0;

    uint8_t NormalizeColor(int value);
    uint8_t BrushAlphaByte() const;
    void LoadIcons();
    void HandleShortcuts();
    float ToolbarRowHeight() const;
    void RememberBrushColor();
    void UpdateResizeHandles(const ImVec2& origin);
    void DrawResizeOverlay(const ImVec2& origin);
    void ResizeCanvas(int width, int height);
    void SyncCanvasSize();
    void UpdateShape(const ImVec2& origin);
    bool PressedInSelection() const;
    void UpdateSelectionMove(const ImVec2& origin);
    bool MouseInSelection() const;
    ImVec2 PixelToScreen(const ImVec2& origin, int x, int y) const;
    int HoveredSelectionHandle(const ImVec2& origin) const;
    void UpdateSelectionResize(const ImVec2& origin, int handle);
    void UpdateSelectionCursor(int handle);
    void DrawSelectionHandles(const ImVec2& origin);
    void SelectAll();
    void DropTinySelection();
    bool IsDrawingOutsideSelection(const ImVec2& origin) const;
    void KeepCanvasCenterOnZoom();
    void DrawZoomControl();
    void StartProject(const std::string& imagePath);
    void ResolveSavePopup(bool save);
    std::optional<std::string> PickImage();

public:
    UI(const std::string& imagePath);
    ~UI();

    void DrawFrame();
    void DrawWorkspace();
    void DrawCanvas();
    void UpdateCanvasMouseInput();
    void DrawLayerPanel();
    void DrawExportPanel();
    void DrawToolbar();
    void DrawStatusBar();
    void DrawMenuBar();

    void SaveUndoSnapshot();

    bool open() {return !ShouldClose;};
};

}

#endif