#include "WindowX11GL.hpp"
#include "IsoSpriteBatch.hpp"
#include "PlatformGL.hpp"
#include "RuntimeLogger.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#ifdef _MSC_VER
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#endif
#else
#include <GL/glx.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace PixelDesk {

namespace {

// EN: Compute presentation viewport according to the selected video aspect scaling mode
// ES: Calcula el viewport de presentación según el modo de relación de aspecto elegido
[[nodiscard]] RectInt ComputeResponsiveViewport(const int windowWidth,
                                                const int windowHeight,
                                                const VideoAspectMode aspectMode) noexcept {
    const int safeWinW = std::max(1, windowWidth);
    const int safeWinH = std::max(1, windowHeight);
    if (aspectMode == VideoAspectMode::FillWindow) {
        return RectInt{0, 0, safeWinW, safeWinH};
    }
    if (aspectMode == VideoAspectMode::PixelPerfect) {
        const int intScale = std::max(1, std::min(safeWinW / kCanvasWidth, safeWinH / kCanvasHeight));
        const int viewW = std::min(safeWinW, kCanvasWidth * intScale);
        const int viewH = std::min(safeWinH, kCanvasHeight * intScale);
        return RectInt{(safeWinW - viewW) / 2, (safeWinH - viewH) / 2, viewW, viewH};
    }
    // Keep16x9
    const float targetAspect = static_cast<float>(kCanvasWidth) / static_cast<float>(kCanvasHeight);
    const float windowAspect = static_cast<float>(safeWinW) / static_cast<float>(safeWinH);
    int viewW = safeWinW;
    int viewH = safeWinH;
    if (windowAspect > targetAspect) {
        viewW = std::max(1, static_cast<int>(std::lround(static_cast<float>(safeWinH) * targetAspect)));
    } else {
        viewH = std::max(1, static_cast<int>(std::lround(static_cast<float>(safeWinW) / targetAspect)));
    }
    return RectInt{(safeWinW - viewW) / 2, (safeWinH - viewH) / 2, viewW, viewH};
}

#ifdef _WIN32
// EN: Translate Win32 virtual key codes into platform-independent KeyCode values
// ES: Traduce códigos virtuales de Win32 a valores KeyCode independientes de plataforma
[[nodiscard]] KeyCode TranslateVirtualKey(const WPARAM virtualKey) noexcept {
    switch (virtualKey) {
        case VK_ESCAPE: return KeyCode::Escape;
        case VK_RETURN: return KeyCode::Enter;
        case VK_BACK:   return KeyCode::Backspace;
        case VK_TAB:    return KeyCode::Tab;
        case VK_UP:     return KeyCode::Up;
        case VK_DOWN:   return KeyCode::Down;
        case '1':
        case VK_NUMPAD1: return KeyCode::Digit1;
        case '2':
        case VK_NUMPAD2: return KeyCode::Digit2;
        case '3':
        case VK_NUMPAD3: return KeyCode::Digit3;
        case '4':
        case VK_NUMPAD4: return KeyCode::Digit4;
        case '5':
        case VK_NUMPAD5: return KeyCode::Digit5;
        case '6':
        case VK_NUMPAD6: return KeyCode::Digit6;
        case VK_F3:     return KeyCode::F3;
        case VK_F4:     return KeyCode::F4;
        default:        return KeyCode::Unknown;
    }
}
#else
// EN: Translate X11 keysyms into platform-independent KeyCode values
// ES: Traduce keysyms de X11 a valores KeyCode independientes de plataforma
[[nodiscard]] KeyCode TranslateKeySym(const KeySym keySym) noexcept {
    switch (keySym) {
        case XK_Escape: return KeyCode::Escape;
        case XK_Return:
        case XK_KP_Enter: return KeyCode::Enter;
        case XK_BackSpace: return KeyCode::Backspace;
        case XK_Tab:    return KeyCode::Tab;
        case XK_space:  return KeyCode::Space;
        case XK_Up:     return KeyCode::Up;
        case XK_Down:   return KeyCode::Down;
        case XK_1:      return KeyCode::Digit1;
        case XK_2:      return KeyCode::Digit2;
        case XK_3:      return KeyCode::Digit3;
        case XK_4:      return KeyCode::Digit4;
        case XK_5:      return KeyCode::Digit5;
        case XK_6:      return KeyCode::Digit6;
        case XK_F3:     return KeyCode::F3;
        case XK_F4:     return KeyCode::F4;
        default:        return KeyCode::Unknown;
    }
}
#endif

} // namespace

struct WindowX11GL::NativeState {
#ifdef _WIN32
    HWND windowHandle{nullptr};
    HDC deviceContext{nullptr};
    HGLRC glContext{nullptr};
    HINSTANCE instanceHandle{nullptr};
    WINDOWPLACEMENT savedPlacement{sizeof(WINDOWPLACEMENT)};
    bool isFullscreen{false};
    WindowX11GL* ownerWindow{nullptr};
    std::vector<InputEvent> pendingEvents;
#else
    Display* display{nullptr};
    Window window{0};
    GLXContext glContext{nullptr};
    Atom wmDeleteAtom{0};
    Atom xdndAwareAtom{0};
    Atom xdndEnterAtom{0};
    Atom xdndPositionAtom{0};
    Atom xdndStatusAtom{0};
    Atom xdndDropAtom{0};
    Atom xdndSelectionAtom{0};
    Atom xdndFinishedAtom{0};
    Atom xdndTypeUriListAtom{0};
    Atom xdndTargetPropAtom{0};
    Window xdndSourceWindow{0};
#endif
    GLuint textureId{0};
    GLuint checkerboardTextureId_{0};
    PaletteShader paletteShader;
    IsoSpriteBatchGl isoSpriteBatch;
};

#ifdef _WIN32
namespace {

constexpr const char* kWin32ClassName = "SuperSupportPixelDeskWindowClass";

// EN: Win32 window procedure forwarding input and resize events into NativeState
// ES: Procedimiento de ventana Win32 que reenvía eventos de entrada y tamaño a NativeState
LRESULT CALLBACK Win32WindowProc(HWND windowHandle, UINT messageId, WPARAM wordParam, LPARAM longParam) {
    auto* ownerWindow = reinterpret_cast<WindowX11GL*>(GetWindowLongPtrA(windowHandle, GWLP_USERDATA));
    if (messageId == WM_NCCREATE) {
        const auto* createStruct = reinterpret_cast<CREATESTRUCTA*>(longParam);
        SetWindowLongPtrA(windowHandle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(createStruct->lpCreateParams));
        return DefWindowProcA(windowHandle, messageId, wordParam, longParam);
    }

    if (ownerWindow == nullptr) {
        return DefWindowProcA(windowHandle, messageId, wordParam, longParam);
    }

    switch (messageId) {
        case WM_CLOSE:
            ownerWindow->HandleWin32Close();
            return 0;

        case WM_GETMINMAXINFO: {
            auto* minMaxInfo = reinterpret_cast<MINMAXINFO*>(longParam);
            RECT minRect{0, 0, kCanvasWidth / 2, kCanvasHeight / 2};
            AdjustWindowRectEx(&minRect, WS_OVERLAPPEDWINDOW, FALSE, 0);
            minMaxInfo->ptMinTrackSize.x = minRect.right - minRect.left;
            minMaxInfo->ptMinTrackSize.y = minRect.bottom - minRect.top;
            return 0;
        }

        case WM_SIZE:
            ownerWindow->HandleWin32Resize(
                static_cast<int>(LOWORD(longParam)),
                static_cast<int>(HIWORD(longParam)));
            return 0;

        case WM_MOUSEMOVE:
            ownerWindow->HandleWin32MouseMove(
                GET_X_LPARAM(longParam),
                GET_Y_LPARAM(longParam),
                (wordParam & MK_LBUTTON) != 0);
            return 0;

        case WM_LBUTTONDOWN:
            SetCapture(windowHandle);
            ownerWindow->HandleWin32MouseButton(
                GET_X_LPARAM(longParam),
                GET_Y_LPARAM(longParam),
                false);
            return 0;

        case WM_LBUTTONUP:
            if (GetCapture() == windowHandle) {
                ReleaseCapture();
            }
            ownerWindow->HandleWin32MouseRelease(
                GET_X_LPARAM(longParam),
                GET_Y_LPARAM(longParam));
            return 0;

        case WM_CANCELMODE:
            if (GetCapture() == windowHandle) {
                ReleaseCapture();
            }
            ownerWindow->HandleWin32CancelMouseCapture();
            return 0;

        case WM_RBUTTONDOWN:
            ownerWindow->HandleWin32MouseButton(
                GET_X_LPARAM(longParam),
                GET_Y_LPARAM(longParam),
                true);
            return 0;

        case WM_MOUSEWHEEL: {
            POINT screenPoint{GET_X_LPARAM(longParam), GET_Y_LPARAM(longParam)};
            ScreenToClient(windowHandle, &screenPoint);
            const int rawDelta = GET_WHEEL_DELTA_WPARAM(wordParam);
            ownerWindow->HandleWin32MouseWheel(screenPoint.x, screenPoint.y, (rawDelta > 0) ? -14 : 14);
            return 0;
        }

        case WM_KEYDOWN: {
            const bool isCtrlHeld = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            const bool isShiftHeld = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            ownerWindow->HandleWin32KeyDown(wordParam, isCtrlHeld, isShiftHeld);
            return 0;
        }

        case WM_CHAR:
            ownerWindow->HandleWin32Char(static_cast<unsigned int>(wordParam));
            return 0;

        default:
            return DefWindowProcA(windowHandle, messageId, wordParam, longParam);
    }
}

} // namespace
#endif

WindowX11GL::WindowX11GL(const char* windowTitle, const int windowWidth, const int windowHeight)
    : native_(std::make_unique<NativeState>()),
      currentWidth_(windowWidth),
      currentHeight_(windowHeight) {
#ifdef _WIN32
    native_->ownerWindow = this;
    native_->instanceHandle = GetModuleHandleA(nullptr);

    WNDCLASSEXA windowClass{};
    windowClass.cbSize = sizeof(WNDCLASSEXA);
    windowClass.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = Win32WindowProc;
    windowClass.hInstance = native_->instanceHandle;
    windowClass.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    windowClass.lpszClassName = kWin32ClassName;
    RegisterClassExA(&windowClass);

    RECT desiredRect{0, 0, windowWidth, windowHeight};
    AdjustWindowRectEx(&desiredRect, WS_OVERLAPPEDWINDOW, FALSE, 0);
    const int outerWidth = desiredRect.right - desiredRect.left;
    const int outerHeight = desiredRect.bottom - desiredRect.top;

    native_->windowHandle = CreateWindowExA(
        0,
        kWin32ClassName,
        windowTitle,
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        outerWidth,
        outerHeight,
        nullptr,
        nullptr,
        native_->instanceHandle,
        this);

    if (native_->windowHandle == nullptr) {
        throw std::runtime_error("Failed to create Win32 window");
    }

    native_->deviceContext = GetDC(native_->windowHandle);
    if (native_->deviceContext == nullptr) {
        DestroyWindow(native_->windowHandle);
        native_->windowHandle = nullptr;
        throw std::runtime_error("Failed to acquire Win32 device context");
    }

    PIXELFORMATDESCRIPTOR pixelFormatDesc{};
    pixelFormatDesc.nSize = sizeof(PIXELFORMATDESCRIPTOR);
    pixelFormatDesc.nVersion = 1;
    pixelFormatDesc.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pixelFormatDesc.iPixelType = PFD_TYPE_RGBA;
    pixelFormatDesc.cColorBits = 32;
    pixelFormatDesc.cDepthBits = 24;
    pixelFormatDesc.iLayerType = PFD_MAIN_PLANE;

    const int chosenFormat = ChoosePixelFormat(native_->deviceContext, &pixelFormatDesc);
    if (chosenFormat == 0 || SetPixelFormat(native_->deviceContext, chosenFormat, &pixelFormatDesc) == FALSE) {
        ReleaseDC(native_->windowHandle, native_->deviceContext);
        DestroyWindow(native_->windowHandle);
        native_->deviceContext = nullptr;
        native_->windowHandle = nullptr;
        throw std::runtime_error("Failed to configure Win32 OpenGL pixel format");
    }

    native_->glContext = wglCreateContext(native_->deviceContext);
    if (native_->glContext == nullptr || wglMakeCurrent(native_->deviceContext, native_->glContext) == FALSE) {
        if (native_->glContext != nullptr) {
            wglDeleteContext(native_->glContext);
            native_->glContext = nullptr;
        }
        ReleaseDC(native_->windowHandle, native_->deviceContext);
        DestroyWindow(native_->windowHandle);
        native_->deviceContext = nullptr;
        native_->windowHandle = nullptr;
        throw std::runtime_error("Failed to create WGL OpenGL context");
    }

    (void)InitializeOpenGLExtensions();
#else
    native_->display = XOpenDisplay(nullptr);
    if (native_->display == nullptr) {
        throw std::runtime_error("Failed to open X11 Display");
    }

    int visualAttribs[] = {
        GLX_RGBA,
        GLX_DEPTH_SIZE, 24,
        GLX_DOUBLEBUFFER,
        None
    };
    XVisualInfo* visualInfo = glXChooseVisual(
        native_->display, DefaultScreen(native_->display), visualAttribs);
    if (visualInfo == nullptr) {
        XCloseDisplay(native_->display);
        native_->display = nullptr;
        throw std::runtime_error("Failed to choose GLX visual");
    }

    Window rootWindow = DefaultRootWindow(native_->display);
    Colormap colorMap = XCreateColormap(native_->display, rootWindow, visualInfo->visual, AllocNone);

    XSetWindowAttributes setAttribs{};
    setAttribs.colormap = colorMap;
    setAttribs.event_mask = ExposureMask | KeyPressMask | ButtonPressMask |
                            ButtonReleaseMask | PointerMotionMask | StructureNotifyMask;

    native_->window = XCreateWindow(
        native_->display, rootWindow, 0, 0,
        static_cast<unsigned int>(windowWidth), static_cast<unsigned int>(windowHeight),
        0, visualInfo->depth, InputOutput, visualInfo->visual,
        CWColormap | CWEventMask, &setAttribs);

    XStoreName(native_->display, native_->window, windowTitle);
    XSizeHints sizeHints{};
    sizeHints.flags = PMinSize;
    sizeHints.min_width = kCanvasWidth / 2;
    sizeHints.min_height = kCanvasHeight / 2;
    XSetWMNormalHints(native_->display, native_->window, &sizeHints);
    native_->wmDeleteAtom = XInternAtom(native_->display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(native_->display, native_->window, &native_->wmDeleteAtom, 1);
    native_->xdndAwareAtom = XInternAtom(native_->display, "XdndAware", False);
    native_->xdndEnterAtom = XInternAtom(native_->display, "XdndEnter", False);
    native_->xdndPositionAtom = XInternAtom(native_->display, "XdndPosition", False);
    native_->xdndStatusAtom = XInternAtom(native_->display, "XdndStatus", False);
    native_->xdndDropAtom = XInternAtom(native_->display, "XdndDrop", False);
    native_->xdndSelectionAtom = XInternAtom(native_->display, "XdndSelection", False);
    native_->xdndFinishedAtom = XInternAtom(native_->display, "XdndFinished", False);
    native_->xdndTypeUriListAtom = XInternAtom(native_->display, "text/uri-list", False);
    native_->xdndTargetPropAtom = XInternAtom(native_->display, "PIXELDESK_XDND_DATA", False);
    const Atom xdndVersion = 5;
    XChangeProperty(native_->display, native_->window, native_->xdndAwareAtom,
                    XA_ATOM, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char*>(&xdndVersion), 1);
    XMapWindow(native_->display, native_->window);

    native_->glContext = glXCreateContext(native_->display, visualInfo, nullptr, GL_TRUE);
    XFree(visualInfo);

    if (native_->glContext == nullptr) {
        XDestroyWindow(native_->display, native_->window);
        XCloseDisplay(native_->display);
        native_->display = nullptr;
        throw std::runtime_error("Failed to create GLX context");
    }

    glXMakeCurrent(native_->display, native_->window, native_->glContext);
#endif

    // EN: Configure shared OpenGL canvas texture and shader pipelines
    // ES: Configura la textura compartida del lienzo OpenGL y los pipelines de shaders
    glEnable(GL_TEXTURE_2D);
    glClearColor(0.055F, 0.075F, 0.12F, 1.0F);
    glGenTextures(1, &native_->textureId);
    glBindTexture(GL_TEXTURE_2D, native_->textureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, kCanvasWidth, kCanvasHeight, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    // EN: Pre-build a 2x2 repeating texture for the void checkerboard background (1 quad instead of ~5000)
    // ES: Preconstruye textura repetible 2x2 para el fondo ajedrezado (1 quad en lugar de ~5000)
    constexpr std::uint8_t kCheckerRgba[16] = {
        18, 28, 54, 255,   24, 36, 68, 255,
        24, 36, 68, 255,   18, 28, 54, 255
    };
    glGenTextures(1, &native_->checkerboardTextureId_);
    glBindTexture(GL_TEXTURE_2D, native_->checkerboardTextureId_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, kCheckerRgba);

    (void)native_->paletteShader.InitializeGl();
    (void)native_->isoSpriteBatch.InitializeGl();
}

WindowX11GL::~WindowX11GL() {
#ifdef _WIN32
    if (native_ && native_->windowHandle != nullptr) {
        native_->isoSpriteBatch.ShutdownGl();
        native_->paletteShader.ShutdownGl();
        if (native_->checkerboardTextureId_ != 0) {
            glDeleteTextures(1, &native_->checkerboardTextureId_);
        }
        if (native_->textureId != 0) {
            glDeleteTextures(1, &native_->textureId);
        }
        if (native_->glContext != nullptr) {
            wglMakeCurrent(nullptr, nullptr);
            wglDeleteContext(native_->glContext);
        }
        if (native_->deviceContext != nullptr) {
            ReleaseDC(native_->windowHandle, native_->deviceContext);
        }
        DestroyWindow(native_->windowHandle);
    }
#else
    if (native_ && native_->display != nullptr) {
        native_->isoSpriteBatch.ShutdownGl();
        native_->paletteShader.ShutdownGl();
        if (native_->checkerboardTextureId_ != 0) {
            glDeleteTextures(1, &native_->checkerboardTextureId_);
        }
        if (native_->textureId != 0) {
            glDeleteTextures(1, &native_->textureId);
        }
        if (native_->glContext != nullptr) {
            glXMakeCurrent(native_->display, None, nullptr);
            glXDestroyContext(native_->display, native_->glContext);
        }
        if (native_->window != 0) {
            XDestroyWindow(native_->display, native_->window);
        }
        XCloseDisplay(native_->display);
    }
#endif
}

PointInt WindowX11GL::MapWindowToCanvas(const int windowX, const int windowY) const noexcept {
    const RectInt viewport = ComputeResponsiveViewport(currentWidth_, currentHeight_, aspectMode_);
    const int safeWidth = std::max(1, viewport.width);
    const int safeHeight = std::max(1, viewport.height);
    const int localX = windowX - viewport.posX;
    const int localY = windowY - viewport.posY;
    const int canvasX = std::clamp((localX * kCanvasWidth) / safeWidth, 0, kCanvasWidth - 1);
    const int canvasY = std::clamp((localY * kCanvasHeight) / safeHeight, 0, kCanvasHeight - 1);
    return PointInt{canvasX, canvasY};
}

#ifdef _WIN32
void WindowX11GL::HandleWin32Close() noexcept {
    shouldClose_ = true;
}

void WindowX11GL::HandleWin32Resize(const int clientWidth, const int clientHeight) noexcept {
    currentWidth_ = std::max(1, clientWidth);
    currentHeight_ = std::max(1, clientHeight);
}

void WindowX11GL::HandleWin32MouseMove(const int posX, const int posY, const bool leftButtonDown) {
    mouseCanvasPos_ = MapWindowToCanvas(posX, posY);
    native_->pendingEvents.push_back(InputEvent{
        InputEvent::Kind::MouseMoved, mouseCanvasPos_, 0, KeyCode::Unknown, 0, leftButtonDown});
}

void WindowX11GL::HandleWin32MouseButton(const int posX, const int posY, const bool isRightButton) {
    mouseCanvasPos_ = MapWindowToCanvas(posX, posY);
    native_->pendingEvents.push_back(InputEvent{
        isRightButton ? InputEvent::Kind::MouseRightClick : InputEvent::Kind::MouseClick,
        mouseCanvasPos_, 0, KeyCode::Unknown});
}

void WindowX11GL::HandleWin32MouseRelease(const int posX, const int posY) {
    mouseCanvasPos_ = MapWindowToCanvas(posX, posY);
    native_->pendingEvents.push_back(InputEvent{
        InputEvent::Kind::MouseRelease, mouseCanvasPos_, 0, KeyCode::Unknown});
}

void WindowX11GL::HandleWin32CancelMouseCapture() {
    native_->pendingEvents.push_back(InputEvent{
        InputEvent::Kind::MouseRelease, mouseCanvasPos_, 0, KeyCode::Unknown});
}

void WindowX11GL::HandleWin32MouseWheel(const int posX, const int posY, const int wheelDelta) {
    mouseCanvasPos_ = MapWindowToCanvas(posX, posY);
    native_->pendingEvents.push_back(InputEvent{
        InputEvent::Kind::MouseWheel, mouseCanvasPos_, wheelDelta, KeyCode::Unknown});
}

void WindowX11GL::HandleWin32KeyDown(const std::uintptr_t virtualKey,
                                     const bool isControlHeld,
                                     const bool isShiftHeld) {
    KeyCode translatedCode = TranslateVirtualKey(static_cast<WPARAM>(virtualKey));
    if (isControlHeld && virtualKey == VK_F2) {
        translatedCode = KeyCode::ToggleCheatConsole;
    } else if (isControlHeld && virtualKey == 'Z') {
        translatedCode = isShiftHeld ? KeyCode::Redo : KeyCode::Undo;
    } else if (isControlHeld && virtualKey == 'Y') {
        translatedCode = KeyCode::Redo;
    } else if (isControlHeld && virtualKey == 'C') {
        translatedCode = KeyCode::Copy;
    } else if (isControlHeld && virtualKey == 'V') {
        translatedCode = KeyCode::Paste;
    } else if (isControlHeld && virtualKey == 'D') {
        translatedCode = KeyCode::Duplicate;
    } else if (virtualKey == VK_DELETE) {
        translatedCode = KeyCode::Delete;
    }
    native_->pendingEvents.push_back(InputEvent{
        InputEvent::Kind::KeyPressed, mouseCanvasPos_, 0, translatedCode, 0});
}

void WindowX11GL::HandleWin32Char(const unsigned int charCode) {
    if (charCode >= 32U && charCode <= 126U) {
        native_->pendingEvents.push_back(InputEvent{
            InputEvent::Kind::TextInput, mouseCanvasPos_, 0,
            KeyCode::Unknown, static_cast<char>(charCode)});
    }
}
#endif

std::vector<InputEvent> WindowX11GL::PollEvents() {
#ifdef _WIN32
    MSG winMessage{};
    while (PeekMessageA(&winMessage, nullptr, 0, 0, PM_REMOVE) != FALSE) {
        TranslateMessage(&winMessage);
        DispatchMessageA(&winMessage);
    }
    std::vector<InputEvent> events;
    events.swap(native_->pendingEvents);
    return events;
#else
    std::vector<InputEvent> events;
    while (XPending(native_->display) > 0) {
        XEvent xEvent{};
        XNextEvent(native_->display, &xEvent);

        switch (xEvent.type) {
            case ClientMessage:
                if (static_cast<Atom>(xEvent.xclient.data.l[0]) == native_->wmDeleteAtom) {
                    shouldClose_ = true;
                } else if (xEvent.xclient.message_type == native_->xdndEnterAtom) {
                    native_->xdndSourceWindow = static_cast<Window>(xEvent.xclient.data.l[0]);
                } else if (xEvent.xclient.message_type == native_->xdndPositionAtom) {
                    const Window sourceWin = static_cast<Window>(xEvent.xclient.data.l[0]);
                    native_->xdndSourceWindow = sourceWin;
                    XEvent reply{};
                    reply.xclient.type = ClientMessage;
                    reply.xclient.display = native_->display;
                    reply.xclient.window = sourceWin;
                    reply.xclient.message_type = native_->xdndStatusAtom;
                    reply.xclient.format = 32;
                    reply.xclient.data.l[0] = static_cast<long>(native_->window);
                    reply.xclient.data.l[1] = 1;
                    reply.xclient.data.l[4] = static_cast<long>(XInternAtom(native_->display, "XdndActionCopy", False));
                    XSendEvent(native_->display, sourceWin, False, NoEventMask, &reply);
                    XFlush(native_->display);
                } else if (xEvent.xclient.message_type == native_->xdndDropAtom) {
                    const Window sourceWin = static_cast<Window>(xEvent.xclient.data.l[0]);
                    native_->xdndSourceWindow = sourceWin;
                    const Time dropTime = static_cast<Time>(xEvent.xclient.data.l[2]);
                    XConvertSelection(native_->display, native_->xdndSelectionAtom,
                                      native_->xdndTypeUriListAtom, native_->xdndTargetPropAtom,
                                      native_->window, dropTime);
                }
                break;

            case SelectionNotify:
                if (xEvent.xselection.selection == native_->xdndSelectionAtom &&
                    xEvent.xselection.property != None) {
                    Atom actualType = None;
                    int actualFormat = 0;
                    unsigned long itemCount = 0;
                    unsigned long bytesAfter = 0;
                    unsigned char* propData = nullptr;
                    if (XGetWindowProperty(native_->display, native_->window,
                                           native_->xdndTargetPropAtom, 0, 4096, True,
                                           AnyPropertyType, &actualType, &actualFormat,
                                           &itemCount, &bytesAfter, &propData) == Success &&
                        propData != nullptr) {
                        std::string uriText(reinterpret_cast<const char*>(propData), itemCount);
                        XFree(propData);
                        const std::size_t lineEnd = uriText.find_first_of("\r\n");
                        if (lineEnd != std::string::npos) {
                            uriText.resize(lineEnd);
                        }
                        if (uriText.starts_with("file://")) {
                            uriText = uriText.substr(7);
                        }
                        // EN: Decode percent-encoded bytes (e.g. %20) from file:// URI
                        // ES: Decodifica bytes codificados con % (ej. %20) de la URI file://
                        std::string decodedPath;
                        decodedPath.reserve(uriText.size());
                        for (std::size_t idx = 0; idx < uriText.size(); ++idx) {
                            if (uriText[idx] == '%' && idx + 2 < uriText.size()) {
                                auto hexVal = [](const char ch) noexcept -> int {
                                    if (ch >= '0' && ch <= '9') return ch - '0';
                                    if (ch >= 'a' && ch <= 'f') return 10 + (ch - 'a');
                                    if (ch >= 'A' && ch <= 'F') return 10 + (ch - 'A');
                                    return -1;
                                };
                                const int hi = hexVal(uriText[idx + 1]);
                                const int lo = hexVal(uriText[idx + 2]);
                                if (hi >= 0 && lo >= 0) {
                                    decodedPath.push_back(static_cast<char>((hi << 4) | lo));
                                    idx += 2;
                                    continue;
                                }
                            }
                            decodedPath.push_back(uriText[idx]);
                        }
                        if (!decodedPath.empty()) {
                            InputEvent dropEvt{};
                            dropEvt.kind = InputEvent::Kind::FileDrop;
                            dropEvt.canvasPos = mouseCanvasPos_;
                            dropEvt.droppedFilePath = std::move(decodedPath);
                            events.push_back(std::move(dropEvt));
                        }
                    }
                    if (native_->xdndSourceWindow != 0) {
                        XEvent finished{};
                        finished.xclient.type = ClientMessage;
                        finished.xclient.display = native_->display;
                        finished.xclient.window = native_->xdndSourceWindow;
                        finished.xclient.message_type = native_->xdndFinishedAtom;
                        finished.xclient.format = 32;
                        finished.xclient.data.l[0] = static_cast<long>(native_->window);
                        finished.xclient.data.l[1] = 1;
                        finished.xclient.data.l[2] = static_cast<long>(XInternAtom(native_->display, "XdndActionCopy", False));
                        XSendEvent(native_->display, native_->xdndSourceWindow, False, NoEventMask, &finished);
                        XFlush(native_->display);
                    }
                }
                break;

            case ConfigureNotify:
                currentWidth_ = xEvent.xconfigure.width;
                currentHeight_ = xEvent.xconfigure.height;
                break;

            case MotionNotify: {
                mouseCanvasPos_ = MapWindowToCanvas(xEvent.xmotion.x, xEvent.xmotion.y);
                const bool leftDown = (xEvent.xmotion.state & Button1Mask) != 0;
                events.push_back(InputEvent{
                    InputEvent::Kind::MouseMoved, mouseCanvasPos_, 0, KeyCode::Unknown, 0, leftDown});
                break;
            }

            case ButtonPress:
                mouseCanvasPos_ = MapWindowToCanvas(xEvent.xbutton.x, xEvent.xbutton.y);
                if (xEvent.xbutton.button == Button1) {
                    events.push_back(InputEvent{
                        InputEvent::Kind::MouseClick, mouseCanvasPos_, 0, KeyCode::Unknown});
                } else if (xEvent.xbutton.button == Button3) {
                    events.push_back(InputEvent{
                        InputEvent::Kind::MouseRightClick, mouseCanvasPos_, 0, KeyCode::Unknown});
                } else if (xEvent.xbutton.button == Button4) {
                    events.push_back(InputEvent{
                        InputEvent::Kind::MouseWheel, mouseCanvasPos_, -14, KeyCode::Unknown});
                } else if (xEvent.xbutton.button == Button5) {
                    events.push_back(InputEvent{
                        InputEvent::Kind::MouseWheel, mouseCanvasPos_, 14, KeyCode::Unknown});
                }
                break;

            case ButtonRelease:
                mouseCanvasPos_ = MapWindowToCanvas(xEvent.xbutton.x, xEvent.xbutton.y);
                if (xEvent.xbutton.button == Button1) {
                    events.push_back(InputEvent{
                        InputEvent::Kind::MouseRelease, mouseCanvasPos_, 0, KeyCode::Unknown});
                }
                break;

            case KeyPress: {
                char textBuffer[8]{};
                KeySym keySym = NoSymbol;
                const int charCount = XLookupString(&xEvent.xkey, textBuffer,
                                                    sizeof(textBuffer), &keySym, nullptr);
                const bool isControlHeld = (xEvent.xkey.state & ControlMask) != 0;
                const bool isShiftHeld = (xEvent.xkey.state & ShiftMask) != 0;
                KeyCode translatedCode = TranslateKeySym(keySym);
                const KeySym rawKeySym = XLookupKeysym(&xEvent.xkey, 0);
                if (isControlHeld && keySym == XK_F2) {
                    translatedCode = KeyCode::ToggleCheatConsole;
                } else if (isControlHeld && (keySym == XK_z || keySym == XK_Z)) {
                    translatedCode = isShiftHeld ? KeyCode::Redo : KeyCode::Undo;
                } else if (isControlHeld && (keySym == XK_y || keySym == XK_Y)) {
                    translatedCode = KeyCode::Redo;
                } else if (isControlHeld && (keySym == XK_c || keySym == XK_C)) {
                    translatedCode = KeyCode::Copy;
                } else if (isControlHeld && (keySym == XK_v || keySym == XK_V)) {
                    translatedCode = KeyCode::Paste;
                } else if (isControlHeld && (keySym == XK_d || keySym == XK_D)) {
                    translatedCode = KeyCode::Duplicate;
                } else if (isControlHeld && (keySym == XK_5 || keySym == XK_KP_5 ||
                                             rawKeySym == XK_5 || rawKeySym == XK_KP_5)) {
                    translatedCode = KeyCode::ToggleObjectBoundsOverlay;
                } else if (keySym == XK_F6 || rawKeySym == XK_F6) {
                    translatedCode = KeyCode::ToggleUiTheme;
                } else if (keySym == XK_Delete) {
                    translatedCode = KeyCode::Delete;
                } else if (!isControlHeld && (keySym == XK_r || keySym == XK_R)) {
                    translatedCode = KeyCode::RotateObject;
                } else if (!isControlHeld && (keySym == XK_m || keySym == XK_M)) {
                    translatedCode = KeyCode::ToolMove;
                } else if (!isControlHeld && (keySym == XK_h || keySym == XK_H)) {
                    translatedCode = KeyCode::ToolPan;
                } else if (!isControlHeld && (keySym == XK_q || keySym == XK_Q)) {
                    translatedCode = KeyCode::LayerDown;
                } else if (!isControlHeld && (keySym == XK_e || keySym == XK_E)) {
                    translatedCode = KeyCode::LayerUp;
                } else if (!isControlHeld && (keySym == XK_plus || keySym == XK_equal || keySym == XK_KP_Add)) {
                    translatedCode = KeyCode::ZoomIn;
                } else if (!isControlHeld && (keySym == XK_minus || keySym == XK_KP_Subtract)) {
                    translatedCode = KeyCode::ZoomOut;
                }
                events.push_back(InputEvent{
                    InputEvent::Kind::KeyPressed, mouseCanvasPos_, 0,
                    translatedCode, 0});
                if (!isControlHeld &&
                    translatedCode != KeyCode::ToggleCheatConsole &&
                    charCount == 1 && textBuffer[0] >= 32 && textBuffer[0] <= 126) {
                    events.push_back(InputEvent{
                        InputEvent::Kind::TextInput, mouseCanvasPos_, 0,
                        KeyCode::Unknown, textBuffer[0]});
                }
                break;
            }

            default:
                break;
        }
    }
    return events;
#endif
}

void WindowX11GL::Present(const PixelCanvas& canvas,
                          const MapEngine* mapEngine,
                          const Camera2D* mapCamera,
                          const MapPaletteKind mapPalette,
                          const bool renderMapViewport,
                          const PixelCanvas* homeRoomHiRes,
                          const float homeZoomLevel,
                          const CityMapOverlayState* cityMapOverlay,
                          const int roomCenterOffsetX,
                          const std::span<const GpuAtlasQuadCmd> gpuAtlasQuads,
                          const std::span<const PixelImage* const> atlasSourceSprites,
                          const bool forceAtlasRebuild,
                          const int roomCenterOffsetY,
                          const int roomClipLeftPx) {
    // EN: Clear full window including letterbox margins, then blit native buffer responsively
    // ES: Limpia toda la ventana y proyecta el lienzo nativo de forma responsiva con GL_NEAREST
    glViewport(0, 0, std::max(1, currentWidth_), std::max(1, currentHeight_));
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const RectInt responsiveViewport = ComputeResponsiveViewport(currentWidth_, currentHeight_, aspectMode_);
    glViewport(responsiveViewport.posX, responsiveViewport.posY,
               responsiveViewport.width, responsiveViewport.height);

    const bool useGpuHome = (homeRoomHiRes != nullptr && native_->isoSpriteBatch.IsGlReady());
    if (useGpuHome) {
        // EN: Render architectural sky-and-ground studio gradient backdrop, then Hi-Res room via AA shader
        // ES: Renderiza el fondo arquitectónico de cielo y suelo con degradado y luego la habitación Hi-Res
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_TEXTURE_2D);
        constexpr float kHorizonNdcY = 0.16F;
        glBegin(GL_QUADS);
        // Sky gradient (top clear sky blue -> pale horizon mist)
        glColor3f(0.557F, 0.769F, 0.933F); glVertex2f(-1.0F, 1.0F);
        glColor3f(0.557F, 0.769F, 0.933F); glVertex2f(1.0F, 1.0F);
        glColor3f(0.855F, 0.925F, 0.973F); glVertex2f(1.0F, kHorizonNdcY);
        glColor3f(0.855F, 0.925F, 0.973F); glVertex2f(-1.0F, kHorizonNdcY);
        // Ground gradient (pale sage horizon -> warm muted studio ground)
        glColor3f(0.800F, 0.831F, 0.753F); glVertex2f(-1.0F, kHorizonNdcY);
        glColor3f(0.800F, 0.831F, 0.753F); glVertex2f(1.0F, kHorizonNdcY);
        glColor3f(0.682F, 0.722F, 0.635F); glVertex2f(1.0F, -1.0F);
        glColor3f(0.682F, 0.722F, 0.635F); glVertex2f(-1.0F, -1.0F);
        glEnd();
        glEnable(GL_TEXTURE_2D);
        glColor4f(1.0F, 1.0F, 1.0F, 1.0F);

        if (roomClipLeftPx > 0) {
            const int scissorX = responsiveViewport.posX +
                (roomClipLeftPx * responsiveViewport.width) / kCanvasWidth;
            const int scissorW = std::max(1, responsiveViewport.posX + responsiveViewport.width - scissorX);
            glEnable(GL_SCISSOR_TEST);
            glScissor(scissorX, responsiveViewport.posY, scissorW, responsiveViewport.height);
        }

        native_->isoSpriteBatch.RenderCanvasHiRes(
            *homeRoomHiRes, responsiveViewport, homeZoomLevel,
            kHomeRoomOriginX + 140 + roomCenterOffsetX, kHomeRoomOriginY + 140 + roomCenterOffsetY);

        if (!gpuAtlasQuads.empty()) {
            if ((!native_->isoSpriteBatch.IsAtlasReady() || forceAtlasRebuild) && !atlasSourceSprites.empty()) {
                (void)native_->isoSpriteBatch.BuildSpriteAtlas(atlasSourceSprites);
            }
            if (native_->isoSpriteBatch.IsAtlasReady()) {
                native_->isoSpriteBatch.RenderAtlasBatch(
                    gpuAtlasQuads, homeZoomLevel,
                    kHomeRoomOriginX + 140 + roomCenterOffsetX, kHomeRoomOriginY + 140 + roomCenterOffsetY);
            }
        }

        if (roomClipLeftPx > 0) {
            glDisable(GL_SCISSOR_TEST);
        }

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    glBindTexture(GL_TEXTURE_2D, native_->textureId);
    const GLint activeTexFilter = smoothVideoFilter_ ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, activeTexFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, activeTexFilter);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, canvas.GetWidth(), canvas.GetHeight(),
                    GL_RGBA, GL_UNSIGNED_BYTE, canvas.GetRawRgbaData());

    // EN: Draw fullscreen textured quad with top-to-bottom UV orientation
    // ES: Dibuja un quad a pantalla completa con orientación UV de arriba a abajo
    glBegin(GL_QUADS);
    glTexCoord2f(0.0F, 1.0F); glVertex2f(-1.0F, -1.0F);
    glTexCoord2f(1.0F, 1.0F); glVertex2f( 1.0F, -1.0F);
    glTexCoord2f(1.0F, 0.0F); glVertex2f( 1.0F,  1.0F);
    glTexCoord2f(0.0F, 0.0F); glVertex2f(-1.0F,  1.0F);
    glEnd();
    if (useGpuHome) {
        glDisable(GL_BLEND);
        if (!gpuAtlasQuads.empty() && native_->isoSpriteBatch.IsAtlasReady()) {
            native_->isoSpriteBatch.RenderAtlasBatch(gpuAtlasQuads, homeZoomLevel, 0, 0, true);
        }
    }

    // EN: Render GPU palette-swapped urban map over the inspector map viewport when visible
    // ES: Renderiza en GPU el mapa urbano con palette swap sobre el viewport del mapa cuando es visible
    if (renderMapViewport && mapEngine != nullptr && mapCamera != nullptr &&
        mapEngine->IsLoaded() && native_->paletteShader.IsGlReady()) {
        native_->paletteShader.SyncFromMapEngine(*mapEngine);
        const RectInt canvasMapRect = mapCamera->GetViewportRect();
        const float scaleX = static_cast<float>(responsiveViewport.width) /
                             static_cast<float>(kCanvasWidth);
        const float scaleY = static_cast<float>(responsiveViewport.height) /
                             static_cast<float>(kCanvasHeight);
        const int glMapX = responsiveViewport.posX +
                           static_cast<int>(std::lround(static_cast<float>(canvasMapRect.posX) * scaleX));
        const int glMapW = std::max(1, static_cast<int>(std::lround(static_cast<float>(canvasMapRect.width) * scaleX)));
        const int glMapH = std::max(1, static_cast<int>(std::lround(static_cast<float>(canvasMapRect.height) * scaleY)));
        const int glMapY = responsiveViewport.posY + responsiveViewport.height -
                           static_cast<int>(std::lround(static_cast<float>(canvasMapRect.posY + canvasMapRect.height) * scaleY));

        const RectInt glMapViewport{glMapX, glMapY, glMapW, glMapH};
        const bool isCityMapMode = (cityMapOverlay != nullptr && cityMapOverlay->enabled);
        native_->paletteShader.RenderMapQuad(
            *mapCamera, *mapEngine, mapPalette, glMapViewport, isCityMapMode);

        if (isCityMapMode) {
            native_->paletteShader.RenderCityLocationHighlights(
                *mapCamera,
                glMapViewport,
                cityMapOverlay->selectedLocation,
                cityMapOverlay->hoveredLocation,
                cityMapOverlay->hasHoveredLocation,
                cityMapOverlay->animClockSeconds);
        }
    }

    const GLenum glErr = glGetError();
    if (glErr != GL_NO_ERROR) {
        static GLenum lastLoggedGlErr = GL_NO_ERROR;
        if (glErr != lastLoggedGlErr) {
            lastLoggedGlErr = glErr;
            RuntimeLogger::WriteLine(
                LogSeverity::Error, "OpenGL",
                "glGetError() reported code " + std::to_string(static_cast<unsigned int>(glErr)));
        }
    }

#ifdef _WIN32
    SwapBuffers(native_->deviceContext);
#else
    glXSwapBuffers(native_->display, native_->window);
#endif
}

void WindowX11GL::SetFullscreen(const bool enabled) {
#ifdef _WIN32
    if (!native_ || native_->windowHandle == nullptr || native_->isFullscreen == enabled) {
        return;
    }
    const LONG currentStyle = GetWindowLongA(native_->windowHandle, GWL_STYLE);
    if (enabled) {
        MONITORINFO monitorInfo{};
        monitorInfo.cbSize = sizeof(MONITORINFO);
        if (GetWindowPlacement(native_->windowHandle, &native_->savedPlacement) != FALSE &&
            GetMonitorInfoA(MonitorFromWindow(native_->windowHandle, MONITOR_DEFAULTTOPRIMARY), &monitorInfo) != FALSE) {
            SetWindowLongA(native_->windowHandle, GWL_STYLE, currentStyle & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(
                native_->windowHandle,
                HWND_TOP,
                monitorInfo.rcMonitor.left,
                monitorInfo.rcMonitor.top,
                monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left,
                monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top,
                SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            native_->isFullscreen = true;
        }
    } else {
        SetWindowLongA(native_->windowHandle, GWL_STYLE, currentStyle | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(native_->windowHandle, &native_->savedPlacement);
        SetWindowPos(
            native_->windowHandle,
            nullptr,
            0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        native_->isFullscreen = false;
    }
#else
    if (!native_ || native_->display == nullptr || native_->window == 0) {
        return;
    }
    const Atom wmState = XInternAtom(native_->display, "_NET_WM_STATE", False);
    const Atom fullscreenAtom = XInternAtom(native_->display, "_NET_WM_STATE_FULLSCREEN", False);
    XEvent xev{};
    xev.type = ClientMessage;
    xev.xclient.window = native_->window;
    xev.xclient.message_type = wmState;
    xev.xclient.format = 32;
    xev.xclient.data.l[0] = enabled ? 1L : 0L;
    xev.xclient.data.l[1] = static_cast<long>(fullscreenAtom);
    xev.xclient.data.l[2] = 0L;
    xev.xclient.data.l[3] = 1L;
    XSendEvent(native_->display, DefaultRootWindow(native_->display), False,
               SubstructureRedirectMask | SubstructureNotifyMask, &xev);
    XFlush(native_->display);
#endif
}

void WindowX11GL::SetWindowSize(const int windowWidth, const int windowHeight) {
    const int safeW = std::max(kCanvasWidth / 2, windowWidth);
    const int safeH = std::max(kCanvasHeight / 2, windowHeight);
#ifdef _WIN32
    if (!native_ || native_->windowHandle == nullptr) {
        return;
    }
    if (native_->isFullscreen) {
        SetFullscreen(false);
    }
    RECT targetRect{0, 0, safeW, safeH};
    AdjustWindowRectEx(&targetRect, WS_OVERLAPPEDWINDOW, FALSE, 0);
    SetWindowPos(
        native_->windowHandle,
        nullptr,
        0, 0,
        targetRect.right - targetRect.left,
        targetRect.bottom - targetRect.top,
        SWP_NOMOVE | SWP_NOZORDER);
#else
    if (!native_ || native_->display == nullptr || native_->window == 0) {
        return;
    }
    XResizeWindow(native_->display, native_->window,
                  static_cast<unsigned int>(safeW),
                  static_cast<unsigned int>(safeH));
    XFlush(native_->display);
#endif
}

void WindowX11GL::SetVideoSettings(const VideoAspectMode aspectMode,
                                   const bool smoothFilter,
                                   const bool vsyncEnabled) {
    aspectMode_ = aspectMode;
    smoothVideoFilter_ = smoothFilter;
    if (vsyncEnabled_ != vsyncEnabled) {
        vsyncEnabled_ = vsyncEnabled;
        const int interval = vsyncEnabled ? 1 : 0;
#ifdef _WIN32
        using PfnWglSwapIntervalExt = BOOL(WINAPI*)(int);
        auto swapIntervalFn = reinterpret_cast<PfnWglSwapIntervalExt>(wglGetProcAddress("wglSwapIntervalEXT"));
        if (swapIntervalFn != nullptr) {
            swapIntervalFn(interval);
        }
#else
        if (native_ && native_->display != nullptr && native_->window != 0) {
            const char* glxExts = glXQueryExtensionsString(
                native_->display, DefaultScreen(native_->display));
            if (glxExts != nullptr && std::strstr(glxExts, "GLX_EXT_swap_control") != nullptr) {
                using PfnGlxSwapIntervalExt = void(*)(Display*, GLXDrawable, int);
                auto swapIntervalExt = reinterpret_cast<PfnGlxSwapIntervalExt>(
                    glXGetProcAddressARB(reinterpret_cast<const GLubyte*>("glXSwapIntervalEXT")));
                if (swapIntervalExt != nullptr) {
                    swapIntervalExt(native_->display, native_->window, interval);
                }
            } else if (glxExts != nullptr && std::strstr(glxExts, "GLX_MESA_swap_control") != nullptr) {
                using PfnGlxSwapIntervalMesa = int(*)(unsigned int);
                auto swapIntervalMesa = reinterpret_cast<PfnGlxSwapIntervalMesa>(
                    glXGetProcAddressARB(reinterpret_cast<const GLubyte*>("glXSwapIntervalMESA")));
                if (swapIntervalMesa != nullptr) {
                    swapIntervalMesa(static_cast<unsigned int>(interval));
                }
            }
        }
#endif
    }
}

} // namespace PixelDesk
