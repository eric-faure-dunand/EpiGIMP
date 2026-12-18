#include "UI.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>

namespace gimp {

namespace {

constexpr float ResizeHandleSize = 8.0f;
constexpr float ResizeHandleGap = 2.0f;
constexpr float SelectionDashLength = 4.0f;
constexpr float SelectionHandleSize = 7.0f;

struct ResizeHandle {
    const char* Id;
    bool ResizeWidth;
    bool ResizeHeight;
    ImGuiMouseCursor Cursor;
};

constexpr ResizeHandle ResizeHandles[] = {
    {"##resize_right", true, false, ImGuiMouseCursor_ResizeEW},
    {"##resize_bottom", false, true, ImGuiMouseCursor_ResizeNS},
    {"##resize_corner", true, true, ImGuiMouseCursor_ResizeNWSE},
};

struct SelectionHandle {
    int SideX;
    int SideY;
    ImGuiMouseCursor Cursor;
};

constexpr SelectionHandle SelectionHandles[] = {
    {-1, -1, ImGuiMouseCursor_ResizeNWSE},
    {1, -1, ImGuiMouseCursor_ResizeNESW},
    {-1, 1, ImGuiMouseCursor_ResizeNESW},
    {1, 1, ImGuiMouseCursor_ResizeNWSE},
    {0, -1, ImGuiMouseCursor_ResizeNS},
    {0, 1, ImGuiMouseCursor_ResizeNS},
    {-1, 0, ImGuiMouseCursor_ResizeEW},
    {1, 0, ImGuiMouseCursor_ResizeEW},
};

constexpr int SelectionHandleCount = static_cast<int>(std::size(SelectionHandles));

struct ShapeOption {
    Shape Kind;
    const char* IconName;
    const char* Label;
};

constexpr ShapeOption ShapeOptions[] = {
    {Shape::Line, "line", "Ligne"},
    {Shape::Ellipse, "ellipse", "Rond"},
    {Shape::Rectangle, "rectangle", "Rectangle"},
    {Shape::Triangle, "triangle", "Triangle"},
    {Shape::Pentagon, "pentagon", "Pentagone"},
    {Shape::Hexagon, "hexagon", "Hexagone"},
    {Shape::Arrow, "arrow", "Fleche"},
    {Shape::Star, "star", "Etoile"},
    {Shape::Heart, "heart", "Coeur"},
};

constexpr const char* LayerDragPayload = "calque";

constexpr float ZoomSteps[] = {12.5f, 25.0f, 50.0f, 100.0f, 200.0f, 300.0f, 400.0f, 500.0f, 600.0f, 700.0f, 800.0f};

const ShapeOption& GetShapeOption(Shape kind) {
    for (const ShapeOption& option : ShapeOptions) {
        if (option.Kind == kind)
            return option;
    }
    return ShapeOptions[0];
}

ImVec2 ResizeHandleMin(const ImVec2& origin, float width, float height, const ResizeHandle& handle) {
    const float half = ResizeHandleSize * 0.5f;
    const float centerX = handle.ResizeWidth ? width + half + ResizeHandleGap : width * 0.5f;
    const float centerY = handle.ResizeHeight ? height + half + ResizeHandleGap : height * 0.5f;
    return ImVec2(std::floor(origin.x + centerX - half), std::floor(origin.y + centerY - half));
}

void DrawSelectionOutline(ImDrawList* drawList, const ImVec2& rectMin, const ImVec2& rectMax) {
    const float left = std::floor(rectMin.x);
    const float top = std::floor(rectMin.y);
    const float right = std::max(left + 1.0f, std::floor(rectMax.x));
    const float bottom = std::max(top + 1.0f, std::floor(rectMax.y));

    drawList->AddRectFilled(ImVec2(left, top), ImVec2(right, top + 1.0f), IM_COL32_WHITE);
    drawList->AddRectFilled(ImVec2(left, bottom - 1.0f), ImVec2(right, bottom), IM_COL32_WHITE);
    drawList->AddRectFilled(ImVec2(left, top), ImVec2(left + 1.0f, bottom), IM_COL32_WHITE);
    drawList->AddRectFilled(ImVec2(right - 1.0f, top), ImVec2(right, bottom), IM_COL32_WHITE);
    for (float x = left; x < right; x += SelectionDashLength * 2.0f) {
        const float end = std::min(x + SelectionDashLength, right);
        drawList->AddRectFilled(ImVec2(x, top), ImVec2(end, top + 1.0f), IM_COL32_BLACK);
        drawList->AddRectFilled(ImVec2(x, bottom - 1.0f), ImVec2(end, bottom), IM_COL32_BLACK);
    }
    for (float y = top; y < bottom; y += SelectionDashLength * 2.0f) {
        const float end = std::min(y + SelectionDashLength, bottom);
        drawList->AddRectFilled(ImVec2(left, y), ImVec2(left + 1.0f, end), IM_COL32_BLACK);
        drawList->AddRectFilled(ImVec2(right - 1.0f, y), ImVec2(right, end), IM_COL32_BLACK);
    }
}

ImVec2 SelectionHandleMin(const ImVec2& rectMin, const ImVec2& rectMax, const ImVec2& imageMin, const ImVec2& imageMax,
    const SelectionHandle& handle) {
    const float half = std::floor(SelectionHandleSize * 0.5f);
    const float centerX = handle.SideX < 0 ? rectMin.x : handle.SideX > 0 ? rectMax.x : (rectMin.x + rectMax.x) * 0.5f;
    const float centerY = handle.SideY < 0 ? rectMin.y : handle.SideY > 0 ? rectMax.y : (rectMin.y + rectMax.y) * 0.5f;
    const float x = std::clamp(centerX - half, imageMin.x, std::max(imageMin.x, imageMax.x - SelectionHandleSize));
    const float y = std::clamp(centerY - half, imageMin.y, std::max(imageMin.y, imageMax.y - SelectionHandleSize));
    return ImVec2(std::floor(x), std::floor(y));
}

}

UI::UI(const std::string& imagePath) {
    if (!glfwInit())
        throw Error("Impossible d'initialiser GLFW");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    Window = glfwCreateWindow(1280, 720, "EpiGIMP", nullptr, nullptr);
    if (!Window) {
        glfwTerminate();
        throw Error("Impossible de creer la fenetre GLFW");
    }

    glfwMakeContextCurrent(Window);
    glfwSwapInterval(1);

    if (!gladLoadGL(glfwGetProcAddress))
        throw Error("Impossible de charger les fonctions OpenGL (glad)");

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    Theme::Apply();

    ImGui_ImplGlfw_InitForOpenGL(Window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    if (NFD_Init() != NFD_OKAY)
        throw Error(std::string("Impossible d'initialiser le selecteur de fichiers: ") + NFD_GetError());

    Icons = std::make_unique<IconLibrary>(EPIGIMP_ASSETS_DIR "/icons");
    LoadIcons();

    MyDocument = std::make_unique<Document>(1, 1);
    StartProject(imagePath);

    MyCanvas = std::make_unique<Canvas>(MyDocument->getWidth(), MyDocument->getHeight());
    MyCanvas->UpdateTexture(MyDocument->Composite());
}

UI::~UI() {
    NFD_Quit();
    MyCanvas.reset();
    Icons.reset();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    if (Window)
        glfwDestroyWindow(Window);
    glfwTerminate();
}

uint8_t UI::NormalizeColor(int value) {
    if (value < 0)
        return 0;
    if (value > 255)
        return 255;
    return static_cast<uint8_t>(value);
}

uint8_t UI::BrushAlphaByte() const {
    return static_cast<uint8_t>(std::lround(std::clamp(BrushAlpha, 0.0f, 1.0f) * 255.0f));
}

float UI::ToolbarRowHeight() const {
    const ImGuiStyle& style = ImGui::GetStyle();
    const int swatchRows = BasePalette.getRowCount() + ColorHistory.getRowCount();
    const float paletteHeight = swatchRows * SwatchSize + (swatchRows - 1) * style.ItemSpacing.y;
    const float colorHeight = ImGui::GetFrameHeight() * 2.0f + style.ItemSpacing.y;
    return std::max({ToolIconSize + style.FramePadding.y * 2.0f, paletteHeight, colorHeight});
}

void UI::RememberBrushColor() {
    uint8_t r = NormalizeColor(BrushColor[0]);
    uint8_t g = NormalizeColor(BrushColor[1]);
    uint8_t b = NormalizeColor(BrushColor[2]);
    if (!BasePalette.contains(r, g, b))
        ColorHistory.AddColor(r, g, b);
}

void UI::LoadIcons() {
    for (const ToolInfo& tool : GetTools())
        Icons->Load(tool.IconName, std::string(tool.IconName) + ".png");
    for (const ShapeOption& option : ShapeOptions) {
        if (!Icons->Get(option.IconName))
            Icons->Load(option.IconName, std::string(option.IconName) + ".png");
    }
    Icons->Load("mask", "mask.png");
    Icons->Load("deselect", "deselect.png");
    Icons->Load("undo", "undo.png");
    Icons->Load("redo", "redo.png");
    Icons->Load("visibility", "visibility.png");
    Icons->Load("visibility_off", "visibility_off.png");
}

void UI::HandleShortcuts() {
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantTextInput)
        return;

    for (const ToolInfo& tool : GetTools()) {
        if (GrabbedHandle < 0 && ImGui::IsKeyChordPressed(tool.Shortcut))
            CurrentTool = tool.Mode;
    }

    if (!ShapeDragging && !SelectionMoving && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z))
        MyHistory->Undo();
    if (!ShapeDragging && !SelectionMoving && ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Y))
        MyHistory->Redo();
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_A))
        HasSelection = false;
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_A))
        SelectAll();

    if (io.KeyMods == ImGuiMod_None) {
        if (ImGui::IsKeyPressed(ImGuiKey_LeftBracket) || ImGui::IsKeyPressed(ImGuiKey_KeypadSubtract))
            BrushSize = std::max(BrushSizeMin, BrushSize - 1);
        if (ImGui::IsKeyPressed(ImGuiKey_RightBracket) || ImGui::IsKeyPressed(ImGuiKey_KeypadAdd))
            BrushSize = std::min(BrushSizeMax, BrushSize + 1);
    }
}

void UI::DrawFrame() {
    if (glfwWindowShouldClose(Window)) {
        glfwSetWindowShouldClose(Window, GLFW_FALSE);
        ClosePending = true;
        OpenSavePopup = true;
    }

    glfwPollEvents();

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    DrawMenuBar();

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImGuiStyle& style = ImGui::GetStyle();
    const float toolbarHeight = ToolbarRowHeight() + ImGui::GetTextLineHeight()
                              + style.ItemSpacing.y + style.WindowPadding.y * 2.0f
                              + (ToolbarScrolls ? style.ScrollbarSize : 0.0f);
    const float statusBarHeight = ImGui::GetTextLineHeight() + StatusBarPadding.y * 2.0f;
    const ImVec2 origin = viewport->WorkPos;
    const ImVec2 size = viewport->WorkSize;

    ImGui::SetNextWindowPos(origin);
    ImGui::SetNextWindowSize(ImVec2(size.x, toolbarHeight));
    ImGui::Begin("Toolbar", nullptr, ToolbarFlags);
    DrawToolbar();
    ToolbarScrolls = ImGui::GetScrollMaxX() > 0.0f;
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(origin.x, origin.y + toolbarHeight));
    ImGui::SetNextWindowSize(ImVec2(size.x, size.y - toolbarHeight - statusBarHeight));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("Workspace", nullptr, PanelFlags);
    ImGui::PopStyleVar(2);
    DrawWorkspace();
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(origin.x, origin.y + size.y - statusBarHeight));
    ImGui::SetNextWindowSize(ImVec2(size.x, statusBarHeight));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, StatusBarPadding);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, Theme::BarBg);
    ImGui::Begin("StatusBar", nullptr, PanelFlags);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    DrawStatusBar();
    ImGui::End();

    HandleShortcuts();

    SyncCanvasSize();
    MyCanvas->UpdateTexture(MyDocument->Composite());

    ImGui::Render();

    int w, h;
    glfwGetFramebufferSize(Window, &w, &h);
    glViewport(0, 0, w, h);
    glClearColor(Theme::CanvasBg.x, Theme::CanvasBg.y, Theme::CanvasBg.z, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glfwSwapBuffers(Window);
}

void UI::DrawWorkspace() {
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float maxPanelWidth = std::max(SidePanelMinWidth, avail.x - SplitterWidth - CanvasMinWidth);
    SidePanelWidth = std::clamp(SidePanelWidth, SidePanelMinWidth, maxPanelWidth);

    ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::CanvasBg);
    ImGui::BeginChild("CanvasArea", ImVec2(avail.x - SidePanelWidth - SplitterWidth, avail.y),
        ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::PopStyleColor();
    DrawCanvas();
    ImGui::EndChild();

    ImGui::SameLine(0.0f, 0.0f);
    SidePanelWidth -= Widgets::VerticalSplitter("##side_panel_splitter", SplitterWidth, avail.y);

    ImGui::SameLine(0.0f, 0.0f);
    ImGui::BeginChild("SidePanel", ImVec2(0.0f, avail.y), ImGuiChildFlags_AlwaysUseWindowPadding);
    DrawLayerPanel();
    ImGui::Spacing();
    DrawExportPanel();
    ImGui::EndChild();
}

void UI::SyncCanvasSize() {
    if (MyCanvas->getWidth() == MyDocument->getWidth() && MyCanvas->getHeight() == MyDocument->getHeight())
        return;

    MyCanvas->Resize(MyDocument->getWidth(), MyDocument->getHeight());
    MyCanvas->UpdateTexture(MyDocument->Composite());
    HasSelection = false;
}

void UI::StartProject(const std::string& imagePath) {
    if (imagePath.empty())
        MyDocument->NewBlank(DefaultWidth, DefaultHeight);
    else
        MyDocument->LoadBaseLayerFromFile(imagePath);

    std::snprintf(ExportPathBuffer, sizeof(ExportPathBuffer), "%s",
        imagePath.empty() ? UntitledProjectPath : imagePath.c_str());
    MyHistory = std::make_unique<History>(*MyDocument, HistoryDepth);
    LayerCounter = 1;
    HasSelection = false;
}

void UI::ResolveSavePopup(bool save) {
    try {
        if (save)
            MyDocument->SaveToFile(ExportPathBuffer);
        if (ClosePending) {
            ShouldClose = true;
            return;
        }
        StartProject(PendingProjectPath);
        StatusMessage = PendingProjectPath.empty() ? "Nouveau projet" : "Ouvert: " + PendingProjectPath;
    } catch (const IError& e) {
        StatusMessage = std::string("Erreur: ") + e.what();
    }
    ClosePending = false;
}

std::optional<std::string> UI::PickImage() {
    const nfdu8filteritem_t filter = {"Images", "png,jpg,jpeg,bmp,tga,gif,psd,hdr,pnm,ppm,pgm"};
    nfdu8char_t* outPath = nullptr;
    const nfdresult_t result = NFD_OpenDialogU8(&outPath, &filter, 1, nullptr);

    if (result == NFD_ERROR)
        StatusMessage = std::string("Erreur: ") + NFD_GetError();
    if (result != NFD_OKAY)
        return std::nullopt;

    std::string path = outPath;
    NFD_FreePathU8(outPath);
    return path;
}

void UI::ResizeCanvas(int width, int height) {
    MyHistory->RecordResize();
    MyDocument->Resize(width, height);
    SyncCanvasSize();
}

void UI::UpdateResizeHandles(const ImVec2& origin) {
    const int width = MyDocument->getWidth();
    const int height = MyDocument->getHeight();
    const float zoom = ZoomPercent / 100.0f;
    bool active = false;

    for (const ResizeHandle& handle : ResizeHandles) {
        ImGui::SetCursorScreenPos(ResizeHandleMin(origin, width * zoom, height * zoom, handle));
        ImGui::InvisibleButton(handle.Id, ImVec2(ResizeHandleSize, ResizeHandleSize));

        if (ImGui::IsItemHovered() || ImGui::IsItemActive())
            ImGui::SetMouseCursor(handle.Cursor);
        if (ImGui::IsItemActivated()) {
            PreviewWidth = width;
            PreviewHeight = height;
        }
        if (ImGui::IsItemActive()) {
            const ImVec2 drag = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left, 0.0f);
            if (handle.ResizeWidth)
                PreviewWidth = std::max(1, width + static_cast<int>(drag.x / zoom));
            if (handle.ResizeHeight)
                PreviewHeight = std::max(1, height + static_cast<int>(drag.y / zoom));
            active = true;
        }
        if (ImGui::IsItemDeactivated() && (PreviewWidth != width || PreviewHeight != height))
            ResizeCanvas(PreviewWidth, PreviewHeight);
    }
    ResizingCanvas = active;
}

void UI::DrawResizeOverlay(const ImVec2& origin) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const float zoom = ZoomPercent / 100.0f;
    const float width = static_cast<float>(MyDocument->getWidth());
    const float height = static_cast<float>(MyDocument->getHeight());
    float shownWidth = width;
    float shownHeight = height;

    if (ResizingCanvas) {
        const float newWidth = static_cast<float>(PreviewWidth);
        const float newHeight = static_cast<float>(PreviewHeight);
        const float sharedWidth = std::min(width, newWidth);
        const ImU32 white = IM_COL32(255, 255, 255, 255);
        const ImU32 background = ImGui::ColorConvertFloat4ToU32(Theme::CanvasBg);
        auto fill = [&](float minX, float minY, float maxX, float maxY, ImU32 color) {
            drawList->AddRectFilled(ImVec2(origin.x + minX * zoom, origin.y + minY * zoom),
                ImVec2(origin.x + maxX * zoom, origin.y + maxY * zoom), color);
        };

        if (newWidth > width)
            fill(width, 0.0f, newWidth, newHeight, white);
        if (newHeight > height)
            fill(0.0f, height, sharedWidth, newHeight, white);
        if (newWidth < width)
            fill(newWidth, 0.0f, width, height, background);
        if (newHeight < height)
            fill(0.0f, newHeight, sharedWidth, height, background);
        drawList->AddRect(origin, ImVec2(origin.x + newWidth * zoom, origin.y + newHeight * zoom), ImGui::GetColorU32(ImGuiCol_CheckMark));

        shownWidth = newWidth;
        shownHeight = newHeight;
    }

    for (const ResizeHandle& handle : ResizeHandles) {
        const ImVec2 min = ResizeHandleMin(origin, shownWidth * zoom, shownHeight * zoom, handle);
        drawList->AddRectFilled(min, ImVec2(min.x + ResizeHandleSize, min.y + ResizeHandleSize),
            ImGui::GetColorU32(ImGuiCol_CheckMark));
    }
}

void UI::KeepCanvasCenterOnZoom() {
    if (ZoomPercent == AppliedZoomPercent)
        return;

    const float ratio = ZoomPercent / AppliedZoomPercent;
    const ImVec2 half(ImGui::GetContentRegionAvail().x * 0.5f, ImGui::GetContentRegionAvail().y * 0.5f);
    ImGui::SetScrollX((ImGui::GetScrollX() + half.x) * ratio - half.x);
    ImGui::SetScrollY((ImGui::GetScrollY() + half.y) * ratio - half.y);
    AppliedZoomPercent = ZoomPercent;
}

void UI::DrawCanvas() {
    SyncCanvasSize();
    KeepCanvasCenterOnZoom();

    const float zoom = ZoomPercent / 100.0f;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    UpdateResizeHandles(origin);
    ImGui::SetCursorScreenPos(origin);

    ImGui::Image(
        (ImTextureID)(intptr_t)MyCanvas->getTextureId(),
        ImVec2(MyCanvas->getWidth() * zoom, MyCanvas->getHeight() * zoom)
    );
    DrawResizeOverlay(origin);

    if (HasSelection) {
        DrawSelectionOutline(ImGui::GetWindowDrawList(), PixelToScreen(origin, SelectionMinX, SelectionMinY),
            PixelToScreen(origin, SelectionMaxX + 1, SelectionMaxY + 1));
        DrawSelectionHandles(origin);
    }

    UpdateCanvasMouseInput();
    const int handle = HoveredSelectionHandle(origin);
    UpdateSelectionCursor(handle);

    if ((CurrentTool == ToolMode::Shape && !SelectionMoving) || ShapeDragging) {
        UpdateShape(origin);
    } else if (GrabbedHandle >= 0 || (StrokeStarted && handle >= 0)) {
        UpdateSelectionResize(origin, handle);
    } else if (SelectionMoving || PressedInSelection()) {
        UpdateSelectionMove(origin);
    } else if (MouseInCanvas && (MouseDown || MouseDragging)) {
        if (CurrentTool == ToolMode::Selection) {
            if (StrokeStarted) {
                SelectionStartX = MousePixelX;
                SelectionStartY = MousePixelY;
                HasSelection = true;
                CreatingSelection = true;
            }
            if (HasSelection) {
                SelectionMinX = std::min(SelectionStartX, MousePixelX);
                SelectionMaxX = std::max(SelectionStartX, MousePixelX);
                SelectionMinY = std::min(SelectionStartY, MousePixelY);
                SelectionMaxY = std::max(SelectionStartY, MousePixelY);
            }
        } else {
            Layer* active = MyDocument->getActiveLayer();
            if (active) {
                if (StrokeStarted && CurrentTool != ToolMode::Picker)
                    SaveUndoSnapshot();
                const int fromX = StrokeStarted ? MousePixelX : LastPixelX;
                const int fromY = StrokeStarted ? MousePixelY : LastPixelY;
                if (EditingMask) {
                    if (CurrentTool == ToolMode::Brush) {
                        active->DrawMaskBrushLine(fromX, fromY, MousePixelX, MousePixelY, BrushSize, 255,
                            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
                    } else if (CurrentTool == ToolMode::Highlighter) {
                        active->DrawMaskHighlighterLine(fromX, fromY, MousePixelX, MousePixelY, BrushSize, 255,
                            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
                    } else if (CurrentTool == ToolMode::Pencil) {
                        active->DrawMaskPencilLine(fromX, fromY, MousePixelX, MousePixelY, BrushSize, GrainDensity, 255,
                            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
                    } else if (CurrentTool == ToolMode::Eraser) {
                        active->DrawMaskBrushLine(fromX, fromY, MousePixelX, MousePixelY, BrushSize, 0,
                            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
                    } else if (CurrentTool == ToolMode::Bucket && StrokeStarted) {
                        active->FloodFillMask(MousePixelX, MousePixelY, 255, FillTolerance,
                            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
                    }
                } else {
                    if (CurrentTool == ToolMode::Brush) {
                        uint8_t r = NormalizeColor(BrushColor[0]);
                        uint8_t g = NormalizeColor(BrushColor[1]);
                        uint8_t b = NormalizeColor(BrushColor[2]);
                        active->DrawBrushLine(fromX, fromY, MousePixelX, MousePixelY, BrushSize, r, g, b, BrushAlphaByte(),
                            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
                    } else if (CurrentTool == ToolMode::Highlighter) {
                        uint8_t r = NormalizeColor(BrushColor[0]);
                        uint8_t g = NormalizeColor(BrushColor[1]);
                        uint8_t b = NormalizeColor(BrushColor[2]);
                        active->DrawHighlighterLine(fromX, fromY, MousePixelX, MousePixelY, BrushSize, r, g, b, BrushAlphaByte(),
                            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
                    } else if (CurrentTool == ToolMode::Pencil) {
                        uint8_t r = NormalizeColor(BrushColor[0]);
                        uint8_t g = NormalizeColor(BrushColor[1]);
                        uint8_t b = NormalizeColor(BrushColor[2]);
                        active->DrawPencilLine(fromX, fromY, MousePixelX, MousePixelY, BrushSize, GrainDensity, r, g, b, BrushAlphaByte(),
                            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
                    } else if (CurrentTool == ToolMode::Eraser) {
                        active->DrawBrushLine(fromX, fromY, MousePixelX, MousePixelY, BrushSize, 0, 0, 0, 0,
                            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
                    } else if (CurrentTool == ToolMode::Bucket && StrokeStarted) {
                        active->FloodFill(MousePixelX, MousePixelY, NormalizeColor(BrushColor[0]), NormalizeColor(BrushColor[1]),
                            NormalizeColor(BrushColor[2]), BrushAlphaByte(), FillTolerance,
                            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
                    } else if (CurrentTool == ToolMode::Picker) {
                        std::vector<uint8_t> flat = MyDocument->Composite();
                        size_t idx = (static_cast<size_t>(MousePixelY) * MyDocument->getWidth() + MousePixelX) * 4;
                        BrushColor[0] = flat[idx + 0];
                        BrushColor[1] = flat[idx + 1];
                        BrushColor[2] = flat[idx + 2];
                        BrushAlpha = flat[idx + 3] / 255.0f;
                        PickingColor = true;
                    }
                }
                LastPixelX = MousePixelX;
                LastPixelY = MousePixelY;
            }
        }
    }

    if (PickingColor && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        PickingColor = false;
        RememberBrushColor();
    }

    if (CreatingSelection && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        CreatingSelection = false;
        DropTinySelection();
    }
    DrawingOutsideSelection = IsDrawingOutsideSelection(origin);
}

void UI::UpdateShape(const ImVec2& origin) {
    Layer* active = MyDocument->getActiveLayer();
    if (!active)
        return;

    if (!ShapeDragging) {
        if (!MouseInCanvas || !StrokeStarted)
            return;
        SaveUndoSnapshot();
        ShapeBase = EditingMask ? active->getMask() : active->getBuffer();
        ShapeStartX = MousePixelX;
        ShapeStartY = MousePixelY;
        ShapeDragging = true;
    }

    const ImVec2 mouse = ImGui::GetMousePos();
    const float zoom = ZoomPercent / 100.0f;
    const int endX = static_cast<int>(std::floor((mouse.x - origin.x) / zoom));
    const int endY = static_cast<int>(std::floor((mouse.y - origin.y) / zoom));

    if (EditingMask) {
        active->setMask(ShapeBase);
        active->DrawMaskShape(CurrentShape, ShapeStartX, ShapeStartY, endX, endY, BrushSize, 255,
            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
    } else {
        active->setBuffer(ShapeBase);
        active->DrawShape(CurrentShape, ShapeStartX, ShapeStartY, endX, endY, BrushSize,
            NormalizeColor(BrushColor[0]), NormalizeColor(BrushColor[1]), NormalizeColor(BrushColor[2]), BrushAlphaByte(),
            HasSelection, SelectionMinX, SelectionMinY, SelectionMaxX, SelectionMaxY);
    }

    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        ShapeDragging = false;
        ShapeBase.clear();
    }
}

bool UI::MouseInSelection() const {
    return CurrentTool == ToolMode::Selection && HasSelection && MouseInCanvas
        && MousePixelX >= SelectionMinX && MousePixelX <= SelectionMaxX
        && MousePixelY >= SelectionMinY && MousePixelY <= SelectionMaxY;
}

bool UI::PressedInSelection() const {
    return StrokeStarted && MouseInSelection();
}

ImVec2 UI::PixelToScreen(const ImVec2& origin, int x, int y) const {
    const float zoom = ZoomPercent / 100.0f;
    return ImVec2(origin.x + x * zoom, origin.y + y * zoom);
}

int UI::HoveredSelectionHandle(const ImVec2& origin) const {
    if (CurrentTool != ToolMode::Selection || !HasSelection || !MouseInCanvas || SelectionMoving)
        return -1;

    const ImVec2 rectMin = PixelToScreen(origin, SelectionMinX, SelectionMinY);
    const ImVec2 rectMax = PixelToScreen(origin, SelectionMaxX + 1, SelectionMaxY + 1);
    const ImVec2 imageMax = PixelToScreen(origin, MyDocument->getWidth(), MyDocument->getHeight());
    const ImVec2 mouse = ImGui::GetMousePos();
    for (int i = 0; i < SelectionHandleCount; i++) {
        const ImVec2 min = SelectionHandleMin(rectMin, rectMax, origin, imageMax, SelectionHandles[i]);
        if (mouse.x >= min.x && mouse.x < min.x + SelectionHandleSize && mouse.y >= min.y && mouse.y < min.y + SelectionHandleSize)
            return i;
    }
    return -1;
}

void UI::UpdateSelectionResize(const ImVec2& origin, int handle) {
    const ImVec2 mouse = ImGui::GetMousePos();
    const float zoom = ZoomPercent / 100.0f;
    const int mouseX = static_cast<int>(std::floor((mouse.x - origin.x) / zoom));
    const int mouseY = static_cast<int>(std::floor((mouse.y - origin.y) / zoom));

    if (GrabbedHandle < 0) {
        GrabbedHandle = handle;
        GrabStartX = mouseX;
        GrabStartY = mouseY;
        GrabFromMinX = SelectionMinX;
        GrabFromMinY = SelectionMinY;
        GrabFromMaxX = SelectionMaxX;
        GrabFromMaxY = SelectionMaxY;
    }

    const SelectionHandle& grabbed = SelectionHandles[GrabbedHandle];
    int minX = GrabFromMinX;
    int maxX = GrabFromMaxX;
    int minY = GrabFromMinY;
    int maxY = GrabFromMaxY;
    if (grabbed.SideX < 0)
        minX += mouseX - GrabStartX;
    if (grabbed.SideX > 0)
        maxX += mouseX - GrabStartX;
    if (grabbed.SideY < 0)
        minY += mouseY - GrabStartY;
    if (grabbed.SideY > 0)
        maxY += mouseY - GrabStartY;

    const int lastX = MyDocument->getWidth() - 1;
    const int lastY = MyDocument->getHeight() - 1;
    SelectionMinX = std::clamp(std::min(minX, maxX), 0, lastX);
    SelectionMaxX = std::clamp(std::max(minX, maxX), 0, lastX);
    SelectionMinY = std::clamp(std::min(minY, maxY), 0, lastY);
    SelectionMaxY = std::clamp(std::max(minY, maxY), 0, lastY);

    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        GrabbedHandle = -1;
        DropTinySelection();
    }
}

void UI::UpdateSelectionCursor(int handle) {
    if (GrabbedHandle >= 0)
        ImGui::SetMouseCursor(SelectionHandles[GrabbedHandle].Cursor);
    else if (SelectionMoving || (handle < 0 && MouseInSelection()))
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
    else if (handle >= 0)
        ImGui::SetMouseCursor(SelectionHandles[handle].Cursor);
}

void UI::DrawSelectionHandles(const ImVec2& origin) {
    if (CurrentTool != ToolMode::Selection && GrabbedHandle < 0)
        return;

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 rectMin = PixelToScreen(origin, SelectionMinX, SelectionMinY);
    const ImVec2 rectMax = PixelToScreen(origin, SelectionMaxX + 1, SelectionMaxY + 1);
    const ImVec2 imageMax = PixelToScreen(origin, MyDocument->getWidth(), MyDocument->getHeight());
    for (const SelectionHandle& handle : SelectionHandles) {
        const ImVec2 min = SelectionHandleMin(rectMin, rectMax, origin, imageMax, handle);
        const ImVec2 max(min.x + SelectionHandleSize, min.y + SelectionHandleSize);
        drawList->AddRectFilled(min, max, IM_COL32_WHITE);
        drawList->AddRect(min, max, IM_COL32_BLACK);
    }
}

void UI::DropTinySelection() {
    if (SelectionMaxX - SelectionMinX + 1 < MinSelectionSize && SelectionMaxY - SelectionMinY + 1 < MinSelectionSize)
        HasSelection = false;
}

bool UI::IsDrawingOutsideSelection(const ImVec2& origin) const {
    if (!HasSelection || !ImGui::IsMouseDown(ImGuiMouseButton_Left))
        return false;
    const bool drawing = ShapeDragging || (MouseInCanvas && MouseDown && CurrentTool != ToolMode::Selection
        && CurrentTool != ToolMode::Picker && CurrentTool != ToolMode::Shape);
    if (!drawing)
        return false;

    const ImVec2 mouse = ImGui::GetMousePos();
    const float zoom = ZoomPercent / 100.0f;
    const int x = static_cast<int>(std::floor((mouse.x - origin.x) / zoom));
    const int y = static_cast<int>(std::floor((mouse.y - origin.y) / zoom));
    return x < SelectionMinX || x > SelectionMaxX || y < SelectionMinY || y > SelectionMaxY;
}

void UI::SelectAll() {
    if (SelectionMoving || GrabbedHandle >= 0)
        return;
    HasSelection = true;
    SelectionMinX = 0;
    SelectionMinY = 0;
    SelectionMaxX = MyDocument->getWidth() - 1;
    SelectionMaxY = MyDocument->getHeight() - 1;
}

void UI::UpdateSelectionMove(const ImVec2& origin) {
    Layer* active = MyDocument->getActiveLayer();
    if (!active)
        return;

    const ImVec2 mouse = ImGui::GetMousePos();
    const float zoom = ZoomPercent / 100.0f;
    const int mouseX = static_cast<int>(std::floor((mouse.x - origin.x) / zoom));
    const int mouseY = static_cast<int>(std::floor((mouse.y - origin.y) / zoom));

    if (!SelectionMoving) {
        SaveUndoSnapshot();
        MoveBase = EditingMask ? active->getMask() : active->getBuffer();
        MoveStartX = mouseX;
        MoveStartY = mouseY;
        MoveFromX = SelectionMinX;
        MoveFromY = SelectionMinY;
        SelectionMoving = true;
    }

    const int width = SelectionMaxX - SelectionMinX;
    const int height = SelectionMaxY - SelectionMinY;
    const int offsetX = mouseX - MoveStartX;
    const int offsetY = mouseY - MoveStartY;

    if (EditingMask) {
        active->setMask(MoveBase);
        active->MoveMaskRegion(MoveFromX, MoveFromY, MoveFromX + width, MoveFromY + height, offsetX, offsetY, 255);
    } else {
        const uint8_t fill = MyDocument->getActiveLayerIndex() == 0 ? 255 : 0;
        active->setBuffer(MoveBase);
        active->MoveRegion(MoveFromX, MoveFromY, MoveFromX + width, MoveFromY + height, offsetX, offsetY,
            fill, fill, fill, fill);
    }
    SelectionMinX = MoveFromX + offsetX;
    SelectionMinY = MoveFromY + offsetY;
    SelectionMaxX = SelectionMinX + width;
    SelectionMaxY = SelectionMinY + height;

    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        SelectionMoving = false;
        MoveBase.clear();
        SelectionMinX = std::max(SelectionMinX, 0);
        SelectionMinY = std::max(SelectionMinY, 0);
        SelectionMaxX = std::min(SelectionMaxX, MyDocument->getWidth() - 1);
        SelectionMaxY = std::min(SelectionMaxY, MyDocument->getHeight() - 1);
        if (SelectionMinX > SelectionMaxX || SelectionMinY > SelectionMaxY)
            HasSelection = false;
        DropTinySelection();
    }
}

void UI::UpdateCanvasMouseInput() {
    bool hovered = ImGui::IsItemHovered();
    MouseInCanvas = hovered;
    StrokeStarted = false;

    if (!hovered) {
        MouseDown = false;
        MouseDragging = false;
        return;
    }

    ImVec2 imageOrigin = ImGui::GetItemRectMin();
    ImVec2 mousePos = ImGui::GetMousePos();

    const float zoom = ZoomPercent / 100.0f;
    float localX = (mousePos.x - imageOrigin.x) / zoom;
    float localY = (mousePos.y - imageOrigin.y) / zoom;

    if (localX < 0.0f) localX = 0.0f;
    if (localY < 0.0f) localY = 0.0f;
    if (localX >= (float)MyCanvas->getWidth())  localX = (float)MyCanvas->getWidth() - 1.0f;
    if (localY >= (float)MyCanvas->getHeight()) localY = (float)MyCanvas->getHeight() - 1.0f;

    MousePixelX = (int)localX;
    MousePixelY = (int)localY;

    bool leftDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    StrokeStarted = leftDown && !MouseDown;
    MouseDragging = leftDown && MouseDown;
    MouseDown = leftDown;
}

void UI::DrawLayerPanel() {
    ImGui::SeparatorText("Calques");

    const float buttonWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    if (ImGui::Button("+ Ajouter", ImVec2(buttonWidth, 0.0f))) {
        LayerCounter++;
        MyDocument->AddLayer("Layer " + std::to_string(LayerCounter));
    }
    ImGui::SameLine();
    if (ImGui::Button("- Supprimer", ImVec2(buttonWidth, 0.0f))) {
        if (MyDocument->getLayerCount() > 1) {
            int index = MyDocument->getActiveLayerIndex();
            MyDocument->RemoveLayer(index);
            MyHistory->ForgetLayer(index);
        }
    }

    int moveFrom = -1;
    int moveTo = -1;
    for (int i = MyDocument->getLayerCount() - 1; i >= 0; i--) {
        Layer& layer = MyDocument->getLayer(i);
        ImGui::PushID(i);

        const bool visible = layer.isVisible();
        if (Widgets::IconButton("visible", Icons->Get(visible ? "visibility" : "visibility_off"),
                visible ? "Visible" : "Cache", ImGui::GetTextLineHeight()))
            layer.setVisible(!visible);
        Widgets::RichTooltip(visible ? "Masquer le calque" : "Afficher le calque");

        ImGui::SameLine();

        bool isActive = (i == MyDocument->getActiveLayerIndex());
        if (ImGui::Selectable(layer.getName().c_str(), isActive))
            MyDocument->setActiveLayerIndex(i);
        if (i > 0 && ImGui::BeginDragDropSource()) {
            ImGui::SetDragDropPayload(LayerDragPayload, &i, sizeof(i));
            ImGui::TextUnformatted(layer.getName().c_str());
            ImGui::EndDragDropSource();
        }
        if (i > 0 && ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(LayerDragPayload)) {
                moveFrom = *static_cast<const int*>(payload->Data);
                moveTo = i;
            }
            ImGui::EndDragDropTarget();
        }

        ImGui::PopID();
    }

    if (moveFrom >= 0 && moveFrom != moveTo) {
        MyDocument->MoveLayer(moveFrom, moveTo);
        MyHistory->MoveLayer(moveFrom, moveTo);
    }
    Widgets::Hint("Glissez un calque sur un autre pour le deplacer. Le fond (calque du bas) reste en dessous.");
}

void UI::DrawExportPanel() {
    ImGui::SeparatorText("Export");

    ImGui::TextDisabled("Export path");
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputText("##export_path", ExportPathBuffer, sizeof(ExportPathBuffer));
    if (ImGui::Button("Export", ImVec2(-FLT_MIN, 0.0f))) {
        try {
            MyDocument->SaveToFile(ExportPathBuffer);
            StatusMessage = "Exporte: " + std::string(ExportPathBuffer);
        } catch (const IError& e) {
            StatusMessage = std::string("Erreur: ") + e.what();
        }
    }
}

void UI::DrawToolbar() {
    const ToolInfo& current = GetToolInfo(CurrentTool);
    const ImGuiStyle& style = ImGui::GetStyle();
    const float rowHeight = ToolbarRowHeight();
    const float groupHeight = rowHeight + style.ItemSpacing.y + ImGui::GetTextLineHeight();
    const float frameOffset = std::floor((rowHeight - ImGui::GetFrameHeight()) * 0.5f);
    const float iconOffset = std::floor((rowHeight - ToolIconSize - style.FramePadding.y * 2.0f) * 0.5f);

    Widgets::BeginRibbonGroup(iconOffset);
    bool first = true;
    for (const ToolInfo& tool : GetTools()) {
        if (!first)
            ImGui::SameLine();
        first = false;
        const bool shapes = tool.Mode == ToolMode::Shape;
        const char* iconName = shapes ? GetShapeOption(CurrentShape).IconName : tool.IconName;
        if (Widgets::IconButton(tool.IconName, Icons->Get(iconName), tool.Label, ToolIconSize, tool.Mode == CurrentTool)) {
            CurrentTool = tool.Mode;
            if (shapes)
                ImGui::OpenPopup("##formes");
        }
        const ImVec2 menuPos(ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y);
        Widgets::RichTooltip(tool.Label, tool.ShortcutLabel, tool.Description);

        if (shapes) {
            ImGui::SetNextWindowPos(menuPos);
            if (ImGui::BeginPopup("##formes")) {
                bool firstShape = true;
                for (const ShapeOption& option : ShapeOptions) {
                    if (!firstShape)
                        ImGui::SameLine();
                    firstShape = false;
                    if (Widgets::IconButton(option.IconName, Icons->Get(option.IconName), option.Label, ToolIconSize,
                            option.Kind == CurrentShape)) {
                        CurrentShape = option.Kind;
                        ImGui::CloseCurrentPopup();
                    }
                    Widgets::RichTooltip(option.Label);
                }
                ImGui::EndPopup();
            }
        }
    }
    Widgets::EndRibbonGroup("Outils", rowHeight);

    Widgets::VerticalSeparator(groupHeight);
    Widgets::BeginRibbonGroup(iconOffset);
    if (Widgets::IconButton("mask", Icons->Get("mask"), "Masque", ToolIconSize, EditingMask))
        EditingMask = !EditingMask;
    Widgets::RichTooltip(EditingMask ? "Edition du masque : activee" : "Edition du masque : desactivee", nullptr,
        "Le pinceau et la gomme modifient le masque du calque actif au lieu de ses pixels.");

    ImGui::SameLine();
    ImGui::BeginDisabled(!HasSelection);
    if (Widgets::IconButton("deselect", Icons->Get("deselect"), "Deselectionner", ToolIconSize))
        HasSelection = false;
    ImGui::EndDisabled();
    Widgets::RichTooltip("Deselectionner", "Ctrl+Shift+A",
        HasSelection ? "Supprime la selection : les outils agissent de nouveau sur tout le calque." : "Aucune selection active.");
    Widgets::EndRibbonGroup("Masque", rowHeight);

    Widgets::VerticalSeparator(groupHeight);
    Widgets::BeginRibbonGroup(iconOffset);
    ImGui::BeginDisabled(!MyHistory->canUndo());
    if (Widgets::IconButton("undo", Icons->Get("undo"), "Annuler", ToolIconSize))
        MyHistory->Undo();
    ImGui::EndDisabled();
    Widgets::RichTooltip("Annuler", "Ctrl+Z", "Annule la derniere modification.");

    ImGui::SameLine();
    ImGui::BeginDisabled(!MyHistory->canRedo());
    if (Widgets::IconButton("redo", Icons->Get("redo"), "Retablir", ToolIconSize))
        MyHistory->Redo();
    ImGui::EndDisabled();
    Widgets::RichTooltip("Retablir", "Ctrl+Y", "Retablit la derniere modification annulee.");
    Widgets::EndRibbonGroup("Historique", rowHeight);

    Widgets::VerticalSeparator(groupHeight);
    Widgets::BeginRibbonGroup(std::floor((rowHeight - ImGui::GetFrameHeight() * 2.0f - style.ItemSpacing.y) * 0.5f));
    float color[3] = {BrushColor[0] / 255.0f, BrushColor[1] / 255.0f, BrushColor[2] / 255.0f};
    ImGui::SetNextItemWidth(ColorFieldWidth);
    if (ImGui::ColorEdit3("##couleur", color, ImGuiColorEditFlags_Uint8 | ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_InputRGB)) {
        for (int i = 0; i < 3; i++)
            BrushColor[i] = NormalizeColor(static_cast<int>(color[i] * 255.0f + 0.5f));
    }
    const bool colorEdited = ImGui::IsItemDeactivatedAfterEdit();
    ImGui::PushID("##couleur");
    const bool pickerOpen = ImGui::IsPopupOpen("picker");
    ImGui::PopID();
    if ((colorEdited && !pickerOpen) || (ColorPickerWasOpen && !pickerOpen))
        RememberBrushColor();
    ColorPickerWasOpen = pickerOpen;
    Widgets::AlphaSlider("##alpha", &BrushAlpha,
        IM_COL32(NormalizeColor(BrushColor[0]), NormalizeColor(BrushColor[1]), NormalizeColor(BrushColor[2]), 255), ColorFieldWidth);
    Widgets::RichTooltip("Alpha", nullptr,
        "Opacite de la couleur, de 0 (transparent) a 1 (opaque). Le pinceau, le stabilo, le crayon, le seau et les formes ecrivent cet alpha tel quel.");
    Widgets::EndRibbonGroup("Couleur", rowHeight);

    Widgets::VerticalSeparator(groupHeight);
    Widgets::BeginRibbonGroup();
    BasePalette.Draw("base_palette", SwatchSize, style.ItemSpacing.y, BrushColor);
    ColorHistory.Draw("color_history", SwatchSize, style.ItemSpacing.y, BrushColor);
    Widgets::EndRibbonGroup("Palette", rowHeight);

    if (current.UsesSize) {
        Widgets::VerticalSeparator(groupHeight);
        Widgets::BeginRibbonGroup(frameOffset);
        ImGui::SetNextItemWidth(SizeSliderWidth);
        ImGui::SliderInt("##taille", &BrushSize, BrushSizeMin, BrushSizeMax, "%d px", ImGuiSliderFlags_AlwaysClamp);
        Widgets::RichTooltip("Taille du pinceau", "[ / ]",
            "Rayon du pinceau, de la gomme, du crayon et du contour des formes, hauteur du stabilo (largeur double), en pixels. Aussi : - / + du pave numerique.");
        Widgets::EndRibbonGroup("Taille", rowHeight);
    }

    if (CurrentTool == ToolMode::Pencil) {
        Widgets::VerticalSeparator(groupHeight);
        Widgets::BeginRibbonGroup(frameOffset);
        ImGui::SetNextItemWidth(GrainSliderWidth);
        ImGui::SliderInt("##grain", &GrainDensity, GrainDensityMin, GrainDensityMax, "%d %%", ImGuiSliderFlags_AlwaysClamp);
        Widgets::RichTooltip("Grain du crayon", nullptr,
            "Part des pixels peints par le crayon : 100 % peint tout, une valeur basse laisse plus de pixels non peints.");
        Widgets::EndRibbonGroup("Grain", rowHeight);
    }

    if (CurrentTool == ToolMode::Bucket) {
        Widgets::VerticalSeparator(groupHeight);
        Widgets::BeginRibbonGroup(frameOffset);
        ImGui::SetNextItemWidth(ToleranceSliderWidth);
        ImGui::SliderInt("##tolerance", &FillTolerance, ToleranceMin, ToleranceMax, "%d %%", ImGuiSliderFlags_AlwaysClamp);
        Widgets::RichTooltip("Tolerance du seau", nullptr,
            "0 % : ne remplit que la couleur exacte du pixel clique. Plus la valeur monte, plus les couleurs proches sont remplies ; 100 % remplit tout.");
        Widgets::EndRibbonGroup("Tolerance", rowHeight);
    }
}

void UI::DrawStatusBar() {
    const ToolInfo& current = GetToolInfo(CurrentTool);

    ImGui::Text("%s [%s]", current.Label, current.ShortcutLabel);
    if (EditingMask) {
        ImGui::SameLine();
        ImGui::TextColored(Theme::MaskWarning, "- mode masque");
    }
    if (HasSelection) {
        ImGui::SameLine();
        ImGui::TextDisabled("- selection %dx%d px",
            SelectionMaxX - SelectionMinX + 1, SelectionMaxY - SelectionMinY + 1);
    }
    if (DrawingOutsideSelection) {
        ImGui::SameLine();
        ImGui::TextColored(Theme::OutsideWarning, "- hors du cadre");
    }
    if (!StatusMessage.empty()) {
        Widgets::VerticalSeparator(ImGui::GetTextLineHeight());
        ImGui::TextUnformatted(StatusMessage.c_str());
    }
    DrawZoomControl();
}

void UI::DrawZoomControl() {
    const ImGuiStyle& style = ImGui::GetStyle();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, 0.0f));

    const float width = ImGui::CalcTextSize("-").x + ImGui::CalcTextSize("+").x + style.FramePadding.x * 4.0f
        + ZoomSliderWidth + style.ItemSpacing.x * 2.0f;
    ImGui::SameLine();
    const float avail = ImGui::GetContentRegionAvail().x;
    if (avail > width)
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail - width);

    if (ImGui::Button("-")) {
        for (auto step = std::rbegin(ZoomSteps); step != std::rend(ZoomSteps); ++step) {
            if (*step < ZoomPercent) {
                ZoomPercent = *step;
                break;
            }
        }
    }
    Widgets::RichTooltip("Zoom arriere");

    ImGui::SameLine();
    ImGui::SetNextItemWidth(ZoomSliderWidth);
    ImGui::SliderFloat("##zoom", &ZoomPercent, ZoomMin, ZoomMax, "%.0f %%",
        ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_NoRoundToFormat | ImGuiSliderFlags_AlwaysClamp);
    Widgets::RichTooltip("Zoom", nullptr, "Agrandit ou reduit l'affichage de l'image, de 12,5 % a 800 %.");

    ImGui::SameLine();
    if (ImGui::Button("+")) {
        for (float step : ZoomSteps) {
            if (step > ZoomPercent) {
                ZoomPercent = step;
                break;
            }
        }
    }
    Widgets::RichTooltip("Zoom avant");

    ImGui::PopStyleVar();
}

void UI::DrawMenuBar() {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("Fichier")) {
            if (ImGui::MenuItem("Nouveau")) {
                PendingProjectPath.clear();
                ClosePending = false;
                OpenSavePopup = true;
            }
            if (ImGui::MenuItem("Nouveau depuis un fichier...")) {
                if (std::optional<std::string> path = PickImage()) {
                    PendingProjectPath = *path;
                    ClosePending = false;
                    OpenSavePopup = true;
                }
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Importer...")) {
                if (std::optional<std::string> path = PickImage()) {
                    try {
                        StatusMessage = "Importe: " + MyDocument->ImportLayerFromFile(*path).getName();
                    } catch (const IError& e) {
                        StatusMessage = std::string("Erreur: ") + e.what();
                    }
                }
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Selection")) {
            if (ImGui::MenuItem("Tout selectionner", "Ctrl+A"))
                SelectAll();
            if (ImGui::MenuItem("Deselectionner", "Ctrl+Shift+A", false, HasSelection))
                HasSelection = false;
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Filtres")) {
            Layer* active = MyDocument->getActiveLayer();

            if (ImGui::MenuItem("Niveaux de gris") && active) {
                SaveUndoSnapshot();
                Filter::Grayscale(*active);
                StatusMessage = "Niveaux de gris applique sur: " + active->getName();
            }
            if (ImGui::MenuItem("Inversion") && active) {
                SaveUndoSnapshot();
                Filter::Invert(*active);
                StatusMessage = "Inversion appliquee sur: " + active->getName();
            }
            if (ImGui::MenuItem("Luminosite / Contraste..."))
                OpenBrightnessPopup = true;
            if (ImGui::MenuItem("Vibrance / Saturation / Teinte..."))
                OpenColorPopup = true;

            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }

    if (OpenSavePopup) {
        ImGui::OpenPopup(SavePopupTitle);
        OpenSavePopup = false;
    }

    if (ImGui::BeginPopupModal(SavePopupTitle, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Sauvegarder le projet actuel dans %s ?", ExportPathBuffer);

        if (ImGui::Button("Oui")) {
            ResolveSavePopup(true);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Non")) {
            ResolveSavePopup(false);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Annuler")) {
            ClosePending = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (OpenBrightnessPopup) {
        ImGui::OpenPopup("Luminosite / Contraste");
        OpenBrightnessPopup = false;
    }

    if (ImGui::BeginPopupModal("Luminosite / Contraste", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::SliderInt("Luminosite", &FilterBrightness, -100, 100);
        ImGui::SliderInt("Contraste", &FilterContrast, -100, 100);

        if (ImGui::Button("Appliquer")) {
            Layer* active = MyDocument->getActiveLayer();
            if (active) {
                SaveUndoSnapshot();
                Filter::BrightnessContrast(*active, FilterBrightness, FilterContrast);
                StatusMessage = "Luminosite/contraste applique sur: " + active->getName();
            }
            FilterBrightness = 0;
            FilterContrast = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Annuler")) {
            FilterBrightness = 0;
            FilterContrast = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (OpenColorPopup) {
        ImGui::OpenPopup("Vibrance / Saturation / Teinte");
        OpenColorPopup = false;
    }

    if (ImGui::BeginPopupModal("Vibrance / Saturation / Teinte", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::SliderInt("Vibrance", &FilterVibrance, -100, 100, "%d %%");
        ImGui::SliderInt("Saturation", &FilterSaturation, -100, 100, "%d %%");
        ImGui::SliderInt("Teinte", &FilterHue, -180, 180, "%d deg");

        if (ImGui::Button("Appliquer")) {
            Layer* active = MyDocument->getActiveLayer();
            if (active) {
                SaveUndoSnapshot();
                Filter::VibranceSaturationHue(*active, FilterVibrance, FilterSaturation, FilterHue);
                StatusMessage = "Vibrance/saturation/teinte applique sur: " + active->getName();
            }
            FilterVibrance = 0;
            FilterSaturation = 0;
            FilterHue = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Annuler")) {
            FilterVibrance = 0;
            FilterSaturation = 0;
            FilterHue = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void UI::SaveUndoSnapshot() {
    if (MyDocument->getActiveLayer())
        MyHistory->RecordPixels(MyDocument->getActiveLayerIndex());
}

}
