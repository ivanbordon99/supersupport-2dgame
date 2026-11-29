#pragma once

#include "Types.hpp"

namespace PixelDesk {

// EN: Continuous 2D world coordinate in map pixel/world space
// ES: Coordenada continua 2D en el espacio del mundo del mapa
struct WorldPoint2D {
    float worldPosX{0.0F};
    float worldPosY{0.0F};
};

// EN: Normalized UV sub-rectangle visible inside the camera viewport
// ES: Sub-rectángulo UV normalizado visible dentro del viewport de la cámara
struct NormalizedUvRect {
    float uvMinX{0.0F};
    float uvMinY{0.0F};
    float uvMaxX{1.0F};
    float uvMaxY{1.0F};
};

// EN: 2D orthographic camera supporting pan, cursor-anchored zoom, and exact coordinate transforms
// ES: Cámara ortográfica 2D con desplazamiento (pan), zoom anclado al cursor y conversión exacta
class Camera2D {
public:
    static constexpr float kMinZoomLevel = 1.00F;
    static constexpr float kMaxZoomLevel = 16.00F;

    Camera2D() = default;

    // EN: Configure target viewport rectangle in canvas/screen coordinates and world dimensions
    // ES: Configura el rectángulo del viewport en pantalla y las dimensiones del mundo
    void ConfigureViewport(RectInt viewportRect, float worldWidth, float worldHeight) noexcept;

    // EN: Reset camera to fit the entire map centered inside the viewport
    // ES: Reinicia la cámara para encuadrar todo el mapa centrado en el viewport
    void ResetView() noexcept;

    // EN: Pan camera by a screen-space pixel delta (dragging)
    // ES: Desplaza la cámara según un delta en píxeles de pantalla (arrastre)
    void PanByScreenDelta(float deltaScreenX, float deltaScreenY) noexcept;

    // EN: Apply multiplicative zoom anchored at a specific screen-space coordinate
    // ES: Aplica zoom multiplicativo manteniendo fijo el punto del mundo bajo el cursor
    void ZoomAtScreenPoint(float zoomFactor, float screenPosX, float screenPosY) noexcept;

    // EN: Convert screen/canvas coordinates into world coordinates
    // ES: Convierte coordenadas de pantalla/lienzo a coordenadas del mundo
    [[nodiscard]] WorldPoint2D ScreenToWorld(float screenPosX, float screenPosY) const noexcept;

    // EN: Convert world coordinates into discrete grid tile indices (x, y)
    // ES: Convierte coordenadas del mundo a índices discretos de celda (x, y)
    [[nodiscard]] PointInt WorldToTile(float worldPosX, float worldPosY,
                                         int gridWidth, int gridHeight) const noexcept;

    // EN: Convenience helper converting screen coordinates directly to tile indices
    // ES: Atajo que convierte coordenadas de pantalla directamente a índices de celda
    [[nodiscard]] PointInt ScreenToTile(float screenPosX, float screenPosY,
                                          int gridWidth, int gridHeight) const noexcept;

    // EN: Compute UV bounds for rendering the visible portion of the map texture
    // ES: Calcula los límites UV para renderizar la porción visible de la textura del mapa
    [[nodiscard]] NormalizedUvRect ComputeVisibleUvRect() const noexcept;

    // EN: Check whether a screen coordinate lies inside the map viewport
    // ES: Verifica si una coordenada de pantalla está dentro del viewport del mapa
    [[nodiscard]] bool IsScreenPointInside(float screenPosX, float screenPosY) const noexcept;

    [[nodiscard]] RectInt GetViewportRect() const noexcept { return viewportRect_; }
    [[nodiscard]] float GetZoomLevel() const noexcept { return zoomLevel_; }
    [[nodiscard]] WorldPoint2D GetCenterWorld() const noexcept {
        return WorldPoint2D{centerWorldX_, centerWorldY_};
    }

private:
    void ClampCenterToWorld() noexcept;
    [[nodiscard]] float ComputeBaseScale() const noexcept;

    RectInt viewportRect_{0, 0, 200, 152};
    float worldWidth_{256.0F};
    float worldHeight_{256.0F};
    float centerWorldX_{128.0F};
    float centerWorldY_{128.0F};
    float zoomLevel_{1.0F};
};

} // namespace PixelDesk
