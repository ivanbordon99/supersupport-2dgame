#include "WindowX11GL.hpp"
#include "IsoSpriteBatch.hpp"

#include <GL/gl.h>
#include <GL/glx.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace PixelDesk {

namespace {

[[nodiscard]] KeyCode TranslateKeySym(const KeySym keySym) noexcept {
    switch (keySym) {
        case XK_Escape: return KeyCode::Escape;
        case XK_Return:
        case XK_KP_Enter: return KeyCode::Enter;
        case XK_BackSpace: return KeyCode::Backspace;
        case XK_Tab:    return KeyCode::Tab;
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

} // namespace

struct WindowX11GL::NativeState {
    Display* display{nullptr};
    Window window{0};
    GLXContext glContext{nullptr};
    Atom wmDeleteAtom{0};
    GLuint textureId{0};
    PaletteShader paletteShader;
    IsoSpriteBatchGl isoSpriteBatch;
};

WindowX11GL::WindowX11GL(const char* windowTitle, const int windowWidth, const int windowHeight)
    : native_(std::make_unique<NativeState>()),
      currentWidth_(windowWidth),
      currentHeight_(windowHeight) {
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
                            PointerMotionMask | StructureNotifyMask;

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
    (void)native_->paletteShader.InitializeGl();
    (void)native_->isoSpriteBatch.InitializeGl();
}

WindowX11GL::~WindowX11GL() {
    if (native_ && native_->display != nullptr) {
        native_->isoSpriteBatch.ShutdownGl();
        native_->paletteShader.ShutdownGl();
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
}

namespace {

// EN: Compute full-window viewport so there are never pillarbox or letterbox bars on resize
// ES: Calcula el viewport a ventana completa sin franjas laterales ni superiores al redimensionar
[[nodiscard]] RectInt ComputeResponsiveViewport(const int windowWidth, const int windowHeight) noexcept {
    return RectInt{0, 0, std::max(1, windowWidth), std::max(1, windowHeight)};
}

} // namespace

PointInt WindowX11GL::MapWindowToCanvas(const int windowX, const int windowY) const noexcept {
    const RectInt viewport = ComputeResponsiveViewport(currentWidth_, currentHeight_);
    const int safeWidth = std::max(1, viewport.width);
    const int safeHeight = std::max(1, viewport.height);
    const int localX = windowX - viewport.posX;
    const int localY = windowY - viewport.posY;
    const int canvasX = std::clamp((localX * kCanvasWidth) / safeWidth, 0, kCanvasWidth - 1);
    const int canvasY = std::clamp((localY * kCanvasHeight) / safeHeight, 0, kCanvasHeight - 1);
    return PointInt{canvasX, canvasY};
}

std::vector<InputEvent> WindowX11GL::PollEvents() {
    std::vector<InputEvent> events;
    while (XPending(native_->display) > 0) {
        XEvent xEvent{};
        XNextEvent(native_->display, &xEvent);

        switch (xEvent.type) {
            case ClientMessage:
                if (static_cast<Atom>(xEvent.xclient.data.l[0]) == native_->wmDeleteAtom) {
                    shouldClose_ = true;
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

            case KeyPress: {
                char textBuffer[8]{};
                KeySym keySym = NoSymbol;
                const int charCount = XLookupString(&xEvent.xkey, textBuffer,
                                                    sizeof(textBuffer), &keySym, nullptr);
                const bool isControlHeld = (xEvent.xkey.state & ControlMask) != 0;
                const KeyCode translatedCode = (isControlHeld && keySym == XK_F2)
                    ? KeyCode::ToggleCheatConsole
                    : TranslateKeySym(keySym);
                events.push_back(InputEvent{
                    InputEvent::Kind::KeyPressed, mouseCanvasPos_, 0,
                    translatedCode, 0});
                if (translatedCode != KeyCode::ToggleCheatConsole &&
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
}

void WindowX11GL::Present(const PixelCanvas& canvas,
                          const MapEngine* mapEngine,
                          const Camera2D* mapCamera,
                          const MapPaletteKind mapPalette,
                          const bool renderMapViewport,
                          const PixelCanvas* homeRoomHiRes,
                          const float homeZoomLevel) {
    // EN: Clear full window including letterbox margins, then blit native buffer responsively
    // ES: Limpia toda la ventana y proyecta el lienzo nativo de forma responsiva con GL_NEAREST
    glViewport(0, 0, std::max(1, currentWidth_), std::max(1, currentHeight_));
    glClear(GL_COLOR_BUFFER_BIT);

    const RectInt responsiveViewport = ComputeResponsiveViewport(currentWidth_, currentHeight_);
    glViewport(responsiveViewport.posX, responsiveViewport.posY,
               responsiveViewport.width, responsiveViewport.height);

    const bool useGpuHome = (homeRoomHiRes != nullptr && native_->isoSpriteBatch.IsGlReady());
    if (useGpuHome) {
        // EN: Render void checkerboard background, then 560x560 Hi-Bit room via analytical AA shader
        // ES: Renderiza el fondo ajedrezado y luego la casa 560x560 con shader analítico AA
        glDisable(GL_TEXTURE_2D);
        glBegin(GL_QUADS);
        constexpr int kCellPx = 8;
        for (int cellY = 0; cellY < kCanvasHeight; cellY += kCellPx) {
            const int rowParity = (cellY / kCellPx) & 1;
            const float ndcTop = 1.0F - (static_cast<float>(cellY) / static_cast<float>(kCanvasHeight)) * 2.0F;
            const float ndcBot = 1.0F - (static_cast<float>(cellY + kCellPx) / static_cast<float>(kCanvasHeight)) * 2.0F;
            for (int cellX = 0; cellX < kCanvasWidth; cellX += kCellPx) {
                const int colParity = (cellX / kCellPx) & 1;
                if ((rowParity ^ colParity) == 0) {
                    glColor3f(0.0706F, 0.1098F, 0.2118F);
                } else {
                    glColor3f(0.0941F, 0.1412F, 0.2667F);
                }
                const float ndcL = (static_cast<float>(cellX) / static_cast<float>(kCanvasWidth)) * 2.0F - 1.0F;
                const float ndcR = (static_cast<float>(cellX + kCellPx) / static_cast<float>(kCanvasWidth)) * 2.0F - 1.0F;
                glVertex2f(ndcL, ndcBot);
                glVertex2f(ndcR, ndcBot);
                glVertex2f(ndcR, ndcTop);
                glVertex2f(ndcL, ndcTop);
            }
        }
        glEnd();
        glColor4f(1.0F, 1.0F, 1.0F, 1.0F);
        glEnable(GL_TEXTURE_2D);

        native_->isoSpriteBatch.RenderCanvasHiRes(
            *homeRoomHiRes, responsiveViewport, homeZoomLevel,
            kHomeRoomOriginX + 140, kHomeRoomOriginY + 140);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    glBindTexture(GL_TEXTURE_2D, native_->textureId);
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

        native_->paletteShader.RenderMapQuad(
            *mapCamera, *mapEngine, mapPalette,
            RectInt{glMapX, glMapY, glMapW, glMapH});
    }

    glXSwapBuffers(native_->display, native_->window);
}

void WindowX11GL::SetFullscreen(const bool enabled) {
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
}

void WindowX11GL::SetWindowSize(const int windowWidth, const int windowHeight) {
    if (!native_ || native_->display == nullptr || native_->window == 0) {
        return;
    }
    const int safeW = std::max(kCanvasWidth / 2, windowWidth);
    const int safeH = std::max(kCanvasHeight / 2, windowHeight);
    XResizeWindow(native_->display, native_->window,
                  static_cast<unsigned int>(safeW),
                  static_cast<unsigned int>(safeH));
    XFlush(native_->display);
}

} // namespace PixelDesk
