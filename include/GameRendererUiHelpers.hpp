#pragma once

#include "PixelCanvas.hpp"
#include "Types.hpp"

#include <algorithm>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace PixelDesk::RendererUi {

// EN: Unified SNES blue-globe UI color palette shared across renderer modules
// ES: Paleta de colores unificada SNES del globo azul compartida entre módulos de renderizado
inline constexpr ColorRGBA kNavySidebar{22, 39, 81, 255};
inline constexpr ColorRGBA kNavyLight{48, 108, 184, 255};
inline constexpr ColorRGBA kActiveBlue{71, 171, 219, 255};
inline constexpr ColorRGBA kActiveBlueHover{96, 192, 234, 255};
inline constexpr ColorRGBA kSkyBubble{218, 244, 255, 255};
inline constexpr ColorRGBA kSkyPillBg{224, 242, 252, 255};
inline constexpr ColorRGBA kSkyPillBorder{96, 192, 234, 255};
inline constexpr ColorRGBA kPanelWhite{240, 248, 255, 255};
inline constexpr ColorRGBA kChatBg{214, 232, 248, 255};
inline constexpr ColorRGBA kBorderGray{96, 148, 204, 255};
inline constexpr ColorRGBA kTextDark{22, 39, 81, 255};
inline constexpr ColorRGBA kTextMuted{71, 98, 145, 255};
inline constexpr ColorRGBA kGreenOnline{78, 164, 78, 255};
inline constexpr ColorRGBA kAmberWarning{234, 152, 48, 255};
inline constexpr ColorRGBA kRedDanger{214, 68, 62, 255};
inline constexpr ColorRGBA kYellowWidget{248, 196, 72, 255};
inline constexpr ColorRGBA kWoodHighlight{176, 224, 240, 255};
inline constexpr ColorRGBA kWoodShadow{30, 68, 136, 255};

inline constexpr ColorRGBA kSnesGlobeOutline{22, 39, 81, 255};
inline constexpr ColorRGBA kSnesGlobeSpecular{176, 224, 240, 255};
inline constexpr ColorRGBA kSnesGlobeSkyLight{96, 192, 234, 255};
inline constexpr ColorRGBA kSnesGlobeSkyBase{71, 171, 219, 255};
inline constexpr ColorRGBA kSnesGlobeRoyalMid{48, 108, 184, 255};
inline constexpr ColorRGBA kSnesGlobeDeepShade{30, 68, 136, 255};
inline constexpr ColorRGBA kSnesGlobeHoverSpec{218, 244, 255, 255};
inline constexpr ColorRGBA kSnesGlobeHoverLight{126, 212, 246, 255};
inline constexpr ColorRGBA kSnesGlobeHoverBase{84, 186, 232, 255};
inline constexpr ColorRGBA kSnesGlobeHoverMid{56, 128, 204, 255};
inline constexpr ColorRGBA kSnesGlobeSlotFill{32, 68, 138, 255};
inline constexpr ColorRGBA kSnesGlobeSlotHover{48, 102, 178, 255};
inline constexpr ColorRGBA kSnesGlobeCardBg{224, 242, 252, 255};
inline constexpr ColorRGBA kSnesGlobeCardHover{192, 230, 248, 255};

inline void DrawCozyWoodFrame(PixelCanvas& canvas, const RectInt bounds, const ColorRGBA fillColor) {
    canvas.FillRoundedRect(bounds, fillColor);
    canvas.DrawRoundedRect(bounds, kWoodShadow);
    canvas.FillRect(RectInt{bounds.posX + 2, bounds.posY + 1, bounds.width - 4, 1}, kWoodHighlight);
    canvas.FillRect(RectInt{bounds.posX + 1, bounds.posY + 2, 1, bounds.height - 4}, kWoodHighlight);
    canvas.PutPixel(bounds.posX + 3, bounds.posY + 3, kYellowWidget);
    canvas.PutPixel(bounds.posX + bounds.width - 4, bounds.posY + 3, kYellowWidget);
    canvas.PutPixel(bounds.posX + 3, bounds.posY + bounds.height - 4, kYellowWidget);
    canvas.PutPixel(bounds.posX + bounds.width - 4, bounds.posY + bounds.height - 4, kYellowWidget);
}

inline void DrawWindowCloseButton(PixelCanvas& canvas, const RectInt bounds, const PointInt mousePos) {
    const bool hovered = bounds.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(bounds, hovered ? ColorRGBA{220, 38, 38, 255} : kRedDanger);
    canvas.DrawRoundedRect(bounds, ColorRGBA{127, 29, 29, 255});
    const int left = bounds.posX + 4;
    const int right = bounds.posX + bounds.width - 5;
    const int top = bounds.posY + 4;
    const int bottom = bounds.posY + bounds.height - 5;
    canvas.DrawLine(left, top, right, bottom, ColorRGBA{255, 255, 255, 255});
    canvas.DrawLine(right, top, left, bottom, ColorRGBA{255, 255, 255, 255});
}

[[nodiscard]] inline ColorRGBA AdjustSnesTone(const ColorRGBA baseColor, const float factor) noexcept {
    auto scaleChannel = [&](const std::uint8_t channel) noexcept -> std::uint8_t {
        if (factor >= 0.0F) {
            const float val = static_cast<float>(channel) + (255.0F - static_cast<float>(channel)) * factor;
            return static_cast<std::uint8_t>(std::clamp(static_cast<int>(val + 0.5F), 0, 255));
        }
        const float val = static_cast<float>(channel) * (1.0F + factor);
        return static_cast<std::uint8_t>(std::clamp(static_cast<int>(val + 0.5F), 0, 255));
    };
    return ColorRGBA{
        scaleChannel(baseColor.red),
        scaleChannel(baseColor.green),
        scaleChannel(baseColor.blue),
        baseColor.alpha
    };
}

[[nodiscard]] inline ColorRGBA SampleSnesRampPixel(const int posX, const int posY,
                                                   const int innerLeft, const int innerTop,
                                                   const int innerH,
                                                   const ColorRGBA specCol,
                                                   const ColorRGBA lightCol,
                                                   const ColorRGBA baseCol,
                                                   const ColorRGBA midCol,
                                                   const ColorRGBA deepCol) noexcept {
    const int relY = posY - innerTop;
    const float ratioY = static_cast<float>(relY) / static_cast<float>(std::max(1, innerH));
    const int ditherParity = (posX + posY) & 1;

    ColorRGBA pixelCol = baseCol;
    if (relY == 0) {
        pixelCol = specCol;
    } else if (relY == 1) {
        pixelCol = (ditherParity == 0) ? specCol : lightCol;
    } else if (relY == innerH - 1) {
        pixelCol = deepCol;
    } else if (relY == innerH - 2) {
        pixelCol = (ditherParity == 0) ? deepCol : midCol;
    } else if (ratioY < 0.28F) {
        pixelCol = lightCol;
    } else if (ratioY < 0.38F) {
        pixelCol = (ditherParity == 0) ? lightCol : baseCol;
    } else if (ratioY < 0.62F) {
        pixelCol = baseCol;
    } else if (ratioY < 0.74F) {
        pixelCol = (ditherParity == 0) ? baseCol : midCol;
    } else {
        pixelCol = midCol;
    }

    const int diagSum = (posX - innerLeft) + relY * 2;
    if (diagSum >= 12 && diagSum <= 16 && relY >= 2 && relY <= innerH - 4) {
        pixelCol = (ditherParity == 0) ? specCol : lightCol;
    }
    return pixelCol;
}

[[nodiscard]] inline ColorRGBA SampleSnesGlobePixel(const int posX, const int posY,
                                                    const int innerLeft, const int innerTop,
                                                    const int innerH, const bool isHovered) noexcept {
    const ColorRGBA specCol = isHovered ? kSnesGlobeHoverSpec : kSnesGlobeSpecular;
    const ColorRGBA lightCol = isHovered ? kSnesGlobeHoverLight : kSnesGlobeSkyLight;
    const ColorRGBA baseCol = isHovered ? kSnesGlobeHoverBase : kSnesGlobeSkyBase;
    const ColorRGBA midCol = isHovered ? kSnesGlobeHoverMid : kSnesGlobeRoyalMid;
    return SampleSnesRampPixel(posX, posY, innerLeft, innerTop, innerH,
                               specCol, lightCol, baseCol, midCol, kSnesGlobeDeepShade);
}

inline void DrawSnesTintedPanel(PixelCanvas& canvas, const RectInt bounds,
                                const ColorRGBA baseColor, const bool isHovered) {
    if (bounds.width < 4 || bounds.height < 4) {
        canvas.FillRoundedRect(bounds, baseColor);
        return;
    }
    const ColorRGBA lifted = isHovered ? AdjustSnesTone(baseColor, 0.16F) : baseColor;
    const ColorRGBA specCol = AdjustSnesTone(lifted, 0.58F);
    const ColorRGBA lightCol = AdjustSnesTone(lifted, 0.28F);
    const ColorRGBA midCol = AdjustSnesTone(lifted, -0.26F);
    const ColorRGBA deepCol = AdjustSnesTone(lifted, -0.52F);
    const ColorRGBA outlineCol = AdjustSnesTone(baseColor, -0.64F);

    canvas.FillRoundedRect(RectInt{bounds.posX + 2, bounds.posY + 2, bounds.width, bounds.height},
                           ColorRGBA{12, 20, 48, 155});
    const int innerLeft = bounds.posX + 1;
    const int innerRight = bounds.posX + bounds.width - 1;
    const int innerTop = bounds.posY + 1;
    const int innerBottom = bounds.posY + bounds.height - 1;
    const int innerH = std::max(1, innerBottom - innerTop);

    for (int posY = innerTop; posY < innerBottom; ++posY) {
        for (int posX = innerLeft; posX < innerRight; ++posX) {
            const bool isCornerInset = ((posY == innerTop || posY == innerBottom - 1) &&
                                        (posX == innerLeft || posX == innerRight - 1));
            if (isCornerInset) {
                continue;
            }
            canvas.PutPixel(posX, posY,
                            SampleSnesRampPixel(posX, posY, innerLeft, innerTop, innerH,
                                                specCol, lightCol, lifted, midCol, deepCol));
        }
    }
    canvas.DrawRoundedRect(bounds, isHovered ? specCol : outlineCol);
    canvas.PutPixel(bounds.posX + 2, bounds.posY + 2, ColorRGBA{255, 255, 255, 220});
    canvas.PutPixel(bounds.posX + 3, bounds.posY + 2, specCol);
}

inline void DrawSnesGlobePanel(PixelCanvas& canvas, const RectInt bounds, const bool isHovered) {
    canvas.FillRoundedRect(RectInt{bounds.posX + 2, bounds.posY + 2, bounds.width, bounds.height},
                           ColorRGBA{12, 20, 48, 165});
    const int innerLeft = bounds.posX + 1;
    const int innerRight = bounds.posX + bounds.width - 1;
    const int innerTop = bounds.posY + 1;
    const int innerBottom = bounds.posY + bounds.height - 1;
    const int innerH = std::max(1, innerBottom - innerTop);

    for (int posY = innerTop; posY < innerBottom; ++posY) {
        for (int posX = innerLeft; posX < innerRight; ++posX) {
            const bool isCornerInset = ((posY == innerTop || posY == innerBottom - 1) &&
                                        (posX == innerLeft || posX == innerRight - 1));
            if (isCornerInset) {
                continue;
            }
            canvas.PutPixel(posX, posY, SampleSnesGlobePixel(posX, posY, innerLeft, innerTop, innerH, isHovered));
        }
    }
    canvas.DrawRoundedRect(bounds, isHovered ? kSnesGlobeSpecular : kSnesGlobeOutline);
    canvas.PutPixel(bounds.posX + 2, bounds.posY + 2, ColorRGBA{255, 255, 255, 220});
    canvas.PutPixel(bounds.posX + 3, bounds.posY + 2, isHovered ? kSnesGlobeHoverSpec : kSnesGlobeSpecular);
}

inline void DrawSnesShadowText(PixelCanvas& canvas, const int posX, const int posY,
                               const std::string_view text, const ColorRGBA textColor,
                               const int scale = 1) {
    canvas.DrawText(posX + 1, posY + 1, text, kSnesGlobeOutline, scale);
    canvas.DrawText(posX, posY, text, textColor, scale);
}

inline void DrawSnesHeaderBar(PixelCanvas& canvas,
                              const std::string_view titleText,
                              const std::string_view subtitleText,
                              const PointInt mousePos,
                              std::vector<UiHitBox>& hitBoxes,
                              const UiHitTargetKind backTarget,
                              const GameLanguage lang) {
    const RectInt headerBar{8, 4, kCanvasWidth - 16, 40};
    DrawSnesGlobePanel(canvas, headerBar, false);
    DrawSnesShadowText(canvas, headerBar.posX + 12, headerBar.posY + 7,
                       titleText, ColorRGBA{255, 255, 255, 255});
    if (!subtitleText.empty()) {
        DrawSnesShadowText(canvas, headerBar.posX + 12, headerBar.posY + 22,
                           subtitleText, kSnesGlobeSpecular);
    }
    if (backTarget != UiHitTargetKind::None) {
        const RectInt backBtn{headerBar.posX + headerBar.width - 78, headerBar.posY + 9, 68, 22};
        const bool hovered = backBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(backBtn, hovered ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
        canvas.DrawRoundedRect(backBtn, hovered ? kSnesGlobeSpecular : kSnesGlobeOutline);
        const std::string_view backLabel = PickLangText(lang, "< Volver", "< Back");
        const int labelW = canvas.MeasureTextWidth(backLabel, 1);
        DrawSnesShadowText(canvas, backBtn.posX + (backBtn.width - labelW) / 2, backBtn.posY + 7,
                           backLabel, ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{backBtn, backTarget, 0});
    }
}

inline void BlitCanvasScale2x(PixelCanvas& dstCanvas, const int dstOriginX, const int dstOriginY,
                              const PixelCanvas& srcCanvas) {
    const int srcW = srcCanvas.GetWidth();
    const int srcH = srcCanvas.GetHeight();
    const std::uint8_t* rawRgba = srcCanvas.GetRawRgbaData();

    auto readPx = [&](const int sx, const int sy) noexcept -> ColorRGBA {
        const int cx = std::clamp(sx, 0, srcW - 1);
        const int cy = std::clamp(sy, 0, srcH - 1);
        const std::size_t off = static_cast<std::size_t>((cy * srcW + cx) * 4);
        return ColorRGBA{rawRgba[off], rawRgba[off + 1], rawRgba[off + 2], rawRgba[off + 3]};
    };

    for (int sy = 0; sy < srcH; ++sy) {
        for (int sx = 0; sx < srcW; ++sx) {
            const ColorRGBA centerCol = readPx(sx, sy);
            const ColorRGBA upCol = readPx(sx, sy - 1);
            const ColorRGBA rightCol = readPx(sx + 1, sy);
            const ColorRGBA leftCol = readPx(sx - 1, sy);
            const ColorRGBA downCol = readPx(sx, sy + 1);

            const ColorRGBA tlCol = (leftCol == upCol && leftCol != downCol && upCol != rightCol) ? upCol : centerCol;
            const ColorRGBA trCol = (upCol == rightCol && upCol != leftCol && rightCol != downCol) ? rightCol : centerCol;
            const ColorRGBA blCol = (downCol == leftCol && downCol != rightCol && leftCol != upCol) ? leftCol : centerCol;
            const ColorRGBA brCol = (rightCol == downCol && rightCol != upCol && downCol != leftCol) ? downCol : centerCol;

            const int dx = dstOriginX + sx * 2;
            const int dy = dstOriginY + sy * 2;
            if (tlCol.alpha > 0) dstCanvas.PutPixel(dx, dy, tlCol);
            if (trCol.alpha > 0) dstCanvas.PutPixel(dx + 1, dy, trCol);
            if (blCol.alpha > 0) dstCanvas.PutPixel(dx, dy + 1, blCol);
            if (brCol.alpha > 0) dstCanvas.PutPixel(dx + 1, dy + 1, brCol);
        }
    }
}

[[nodiscard]] inline std::string FormatClockMmSs(const float seconds) {
    const int totalSec = std::max(0, static_cast<int>(seconds));
    const int mins = totalSec / 60;
    const int secs = totalSec % 60;
    char buf[16]{};
    std::snprintf(buf, sizeof(buf), "%02d:%02d", mins, secs);
    return std::string(buf);
}

[[nodiscard]] inline std::string TruncateLabel(const std::string_view text, const std::size_t maxChars) {
    if (text.size() <= maxChars) {
        return std::string(text);
    }
    if (maxChars <= 3) {
        return std::string(text.substr(0, maxChars));
    }
    return std::string(text.substr(0, maxChars - 2)) + "..";
}

} // namespace PixelDesk::RendererUi
