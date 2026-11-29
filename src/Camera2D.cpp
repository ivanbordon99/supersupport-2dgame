#include "Camera2D.hpp"

#include <algorithm>
#include <cmath>

namespace PixelDesk {

void Camera2D::ConfigureViewport(const RectInt viewportRect,
                                 const float worldWidth,
                                 const float worldHeight) noexcept {
    viewportRect_ = viewportRect;
    worldWidth_ = std::max(1.0F, worldWidth);
    worldHeight_ = std::max(1.0F, worldHeight);
    ClampCenterToWorld();
}

void Camera2D::ResetView() noexcept {
    zoomLevel_ = 1.0F;
    centerWorldX_ = worldWidth_ * 0.5F;
    centerWorldY_ = worldHeight_ * 0.5F;
}

float Camera2D::ComputeBaseScale() const noexcept {
    const float safeVpWidth = static_cast<float>(std::max(1, viewportRect_.width));
    const float safeVpHeight = static_cast<float>(std::max(1, viewportRect_.height));
    // EN: Cover-fit the map across the full viewport so there are never empty side bars
    // ES: Ajusta el mapa cubriendo todo el viewport para que nunca queden franjas vacías
    return std::max(safeVpWidth / worldWidth_, safeVpHeight / worldHeight_);
}

void Camera2D::ClampCenterToWorld() noexcept {
    const float pixelsPerWorldUnit = std::max(0.0001F, ComputeBaseScale() * zoomLevel_);
    const float halfVisW = (static_cast<float>(viewportRect_.width) * 0.5F) / pixelsPerWorldUnit;
    const float halfVisH = (static_cast<float>(viewportRect_.height) * 0.5F) / pixelsPerWorldUnit;

    if (halfVisW * 2.0F >= worldWidth_) {
        centerWorldX_ = worldWidth_ * 0.5F;
    } else {
        centerWorldX_ = std::clamp(centerWorldX_, halfVisW, worldWidth_ - halfVisW);
    }
    if (halfVisH * 2.0F >= worldHeight_) {
        centerWorldY_ = worldHeight_ * 0.5F;
    } else {
        centerWorldY_ = std::clamp(centerWorldY_, halfVisH, worldHeight_ - halfVisH);
    }
}

void Camera2D::PanByScreenDelta(const float deltaScreenX, const float deltaScreenY) noexcept {
    const float pixelsPerWorldUnit = std::max(0.0001F, ComputeBaseScale() * zoomLevel_);
    centerWorldX_ -= deltaScreenX / pixelsPerWorldUnit;
    centerWorldY_ -= deltaScreenY / pixelsPerWorldUnit;
    ClampCenterToWorld();
}

void Camera2D::ZoomAtScreenPoint(const float zoomFactor,
                                 const float screenPosX,
                                 const float screenPosY) noexcept {
    if (zoomFactor <= 0.0F) {
        return;
    }

    // EN: Capture world point under cursor before zoom so it stays anchored afterward
    // ES: Captura el punto del mundo bajo el cursor antes del zoom para mantenerlo anclado
    const WorldPoint2D anchorWorld = ScreenToWorld(screenPosX, screenPosY);
    const float newZoom = std::clamp(zoomLevel_ * zoomFactor, kMinZoomLevel, kMaxZoomLevel);
    zoomLevel_ = newZoom;

    const float pixelsPerWorldUnit = std::max(0.0001F, ComputeBaseScale() * zoomLevel_);
    const float vpCenterX = static_cast<float>(viewportRect_.posX) +
                            static_cast<float>(viewportRect_.width) * 0.5F;
    const float vpCenterY = static_cast<float>(viewportRect_.posY) +
                            static_cast<float>(viewportRect_.height) * 0.5F;

    centerWorldX_ = anchorWorld.worldPosX - (screenPosX - vpCenterX) / pixelsPerWorldUnit;
    centerWorldY_ = anchorWorld.worldPosY - (screenPosY - vpCenterY) / pixelsPerWorldUnit;
    ClampCenterToWorld();
}

WorldPoint2D Camera2D::ScreenToWorld(const float screenPosX,
                                     const float screenPosY) const noexcept {
    const float pixelsPerWorldUnit = std::max(0.0001F, ComputeBaseScale() * zoomLevel_);
    const float vpCenterX = static_cast<float>(viewportRect_.posX) +
                            static_cast<float>(viewportRect_.width) * 0.5F;
    const float vpCenterY = static_cast<float>(viewportRect_.posY) +
                            static_cast<float>(viewportRect_.height) * 0.5F;

    return WorldPoint2D{
        centerWorldX_ + (screenPosX - vpCenterX) / pixelsPerWorldUnit,
        centerWorldY_ + (screenPosY - vpCenterY) / pixelsPerWorldUnit
    };
}

PointInt Camera2D::WorldToTile(const float worldPosX,
                               const float worldPosY,
                               const int gridWidth,
                               const int gridHeight) const noexcept {
    if (gridWidth <= 0 || gridHeight <= 0) {
        return PointInt{-1, -1};
    }
    const float tileWidth = worldWidth_ / static_cast<float>(gridWidth);
    const float tileHeight = worldHeight_ / static_cast<float>(gridHeight);
    const int tilePosX = static_cast<int>(std::floor(worldPosX / std::max(0.0001F, tileWidth)));
    const int tilePosY = static_cast<int>(std::floor(worldPosY / std::max(0.0001F, tileHeight)));
    if (tilePosX < 0 || tilePosX >= gridWidth || tilePosY < 0 || tilePosY >= gridHeight) {
        return PointInt{-1, -1};
    }
    return PointInt{tilePosX, tilePosY};
}

PointInt Camera2D::ScreenToTile(const float screenPosX,
                                const float screenPosY,
                                const int gridWidth,
                                const int gridHeight) const noexcept {
    const WorldPoint2D worldPos = ScreenToWorld(screenPosX, screenPosY);
    return WorldToTile(worldPos.worldPosX, worldPos.worldPosY, gridWidth, gridHeight);
}

NormalizedUvRect Camera2D::ComputeVisibleUvRect() const noexcept {
    const WorldPoint2D topLeftWorld = ScreenToWorld(
        static_cast<float>(viewportRect_.posX),
        static_cast<float>(viewportRect_.posY));
    const WorldPoint2D bottomRightWorld = ScreenToWorld(
        static_cast<float>(viewportRect_.posX + viewportRect_.width),
        static_cast<float>(viewportRect_.posY + viewportRect_.height));

    return NormalizedUvRect{
        topLeftWorld.worldPosX / worldWidth_,
        topLeftWorld.worldPosY / worldHeight_,
        bottomRightWorld.worldPosX / worldWidth_,
        bottomRightWorld.worldPosY / worldHeight_
    };
}

bool Camera2D::IsScreenPointInside(const float screenPosX,
                                   const float screenPosY) const noexcept {
    return screenPosX >= static_cast<float>(viewportRect_.posX) &&
           screenPosX < static_cast<float>(viewportRect_.posX + viewportRect_.width) &&
           screenPosY >= static_cast<float>(viewportRect_.posY) &&
           screenPosY < static_cast<float>(viewportRect_.posY + viewportRect_.height);
}

} // namespace PixelDesk
