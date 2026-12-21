#pragma once

#include "IsoSpriteBatch.hpp"
#include "PaletteShader.hpp"
#include "PixelCanvas.hpp"
#include "Types.hpp"

#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace PixelDesk {

// EN: Platform-independent key codes mapped from X11 keysyms
// ES: Códigos de tecla independientes de plataforma mapeados desde X11
enum class KeyCode : std::uint8_t {
    Unknown = 0,
    Escape,
    Enter,
    Backspace,
    Tab,
    Up,
    Down,
    Digit1,
    Digit2,
    Digit3,
    Digit4,
    Digit5,
    Digit6,
    F3,
    F4,
    ToggleCheatConsole,
    Delete,
    Undo,
    Redo,
    Copy,
    Paste,
    Duplicate,
    RotateObject,
    LayerDown,
    LayerUp,
    ZoomIn,
    ZoomOut,
    Space,
    ToolMove,
    ToolPan,
    ToggleObjectBoundsOverlay,
    ToggleUiTheme
};

// EN: Input event translated from X11 to canvas coordinates
// ES: Evento de entrada traducido de X11 a coordenadas del lienzo
struct InputEvent {
    enum class Kind : std::uint8_t {
        MouseClick = 0,
        MouseWheel = 1,
        KeyPressed = 2,
        TextInput = 3,
        MouseRightClick = 4,
        MouseMoved = 5,
        MouseRelease = 6,
        FileDrop = 7
    };
    Kind kind{Kind::MouseClick};
    PointInt canvasPos{};
    int wheelDelta{0};
    KeyCode keyCode{KeyCode::Unknown};
    char typedChar{0};
    bool leftButtonDown{false};
    std::string droppedFilePath{};
};

// EN: Optional overlay parameters for highlighting clickable buildings on the city map
// ES: Parámetros opcionales para resaltar edificios clicables en el mapa de la ciudad
struct CityMapOverlayState {
    bool enabled{false};
    CityLocationKind selectedLocation{CityLocationKind::Hospital};
    CityLocationKind hoveredLocation{CityLocationKind::Hospital};
    bool hasHoveredLocation{false};
    float animClockSeconds{0.0F};
};

// EN: RAII wrapper around an X11 + OpenGL window with nearest-neighbor pixel-art presentation
// ES: Envoltorio RAII para ventana X11 + OpenGL con presentación pixel art nearest-neighbor
class WindowX11GL {
public:
    WindowX11GL(const char* windowTitle, int windowWidth, int windowHeight);
    ~WindowX11GL();

    WindowX11GL(const WindowX11GL&) = delete;
    WindowX11GL& operator=(const WindowX11GL&) = delete;

    // EN: Poll X11 events, update mouse position, and return translated input events
    // ES: Procesa eventos X11, actualiza posición del ratón y retorna eventos traducidos
    [[nodiscard]] std::vector<InputEvent> PollEvents();

    // EN: Upload PixelCanvas RGBA data, optionally render GPU map shader, and swap OpenGL buffers
    // ES: Sube PixelCanvas RGBA, renderiza opcionalmente el shader GPU del mapa e intercambia buffers
    void Present(const PixelCanvas& canvas,
                 const MapEngine* mapEngine = nullptr,
                 const Camera2D* mapCamera = nullptr,
                 MapPaletteKind mapPalette = MapPaletteKind::DaylightUrban,
                 bool renderMapViewport = false,
                 const PixelCanvas* homeRoomHiRes = nullptr,
                 float homeZoomLevel = 1.0F,
                 const CityMapOverlayState* cityMapOverlay = nullptr,
                 int roomCenterOffsetX = 0,
                 std::span<const GpuAtlasQuadCmd> gpuAtlasQuads = {},
                 std::span<const PixelImage* const> atlasSourceSprites = {},
                 bool forceAtlasRebuild = false,
                 int roomCenterOffsetY = 0,
                 int roomClipLeftPx = 0);

    // EN: Toggle EWMH fullscreen state or resize the X11 window dynamically
    // ES: Alterna pantalla completa EWMH o redimensiona la ventana X11 dinámicamente
    void SetFullscreen(bool enabled);
    void SetWindowSize(int windowWidth, int windowHeight);
    void SetVideoSettings(VideoAspectMode aspectMode, bool smoothFilter, bool vsyncEnabled);

    [[nodiscard]] bool ShouldClose() const noexcept { return shouldClose_; }
    [[nodiscard]] PointInt GetMouseCanvasPos() const noexcept { return mouseCanvasPos_; }

#ifdef _WIN32
    // EN: Internal Win32 window-procedure callbacks forwarded from Win32WindowProc
    // ES: Callbacks internos del procedimiento de ventana Win32 desde Win32WindowProc
    void HandleWin32Close() noexcept;
    void HandleWin32Resize(int clientWidth, int clientHeight) noexcept;
    void HandleWin32MouseMove(int posX, int posY, bool leftButtonDown);
    void HandleWin32MouseButton(int posX, int posY, bool isRightButton);
    void HandleWin32MouseRelease(int posX, int posY);
    void HandleWin32CancelMouseCapture();
    void HandleWin32MouseWheel(int posX, int posY, int wheelDelta);
    void HandleWin32KeyDown(std::uintptr_t virtualKey, bool isControlHeld, bool isShiftHeld);
    void HandleWin32Char(unsigned int charCode);
#endif

private:
    struct NativeState;
    std::unique_ptr<NativeState> native_;

    int currentWidth_{0};
    int currentHeight_{0};
    bool shouldClose_{false};
    VideoAspectMode aspectMode_{VideoAspectMode::FillWindow};
    bool smoothVideoFilter_{false};
    bool vsyncEnabled_{true};
    PointInt mouseCanvasPos_{};

    [[nodiscard]] PointInt MapWindowToCanvas(int windowX, int windowY) const noexcept;
};

} // namespace PixelDesk
