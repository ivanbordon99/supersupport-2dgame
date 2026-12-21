#pragma once

#include "PixelCanvas.hpp"
#include "Types.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

namespace PixelDesk::RendererUi {

// EN: Active UI theme style synced from SupportGame each frame
// ES: Estilo de interfaz activo sincronizado desde SupportGame en cada frame
inline UiThemeStyle gActiveUiThemeStyle{UiThemeStyle::Glassmorphism2};

// EN: Draw a rich aurora gradient backdrop (indigo -> teal -> warm coral) for Glassmorphism 2.0 menus
// ES: Dibuja un fondo aurora degradado (índigo -> turquesa -> coral cálido) para menús Glassmorphism 2.0
inline void DrawAuroraGlassBackdrop(PixelCanvas& canvas) {
    const int w = canvas.GetWidth();
    const int h = canvas.GetHeight();
    for (int py = 0; py < h; ++py) {
        const float ty = static_cast<float>(py) / static_cast<float>(std::max(1, h - 1));
        for (int px = 0; px < w; ++px) {
            const float tx = static_cast<float>(px) / static_cast<float>(std::max(1, w - 1));
            // Smooth multi-stop aurora blend: deep indigo-violet + cyan-teal center + warm coral-amber right
            const float tealGlow = std::max(0.0F, 1.0F - std::abs(tx - 0.56F) * 2.2F) * (1.0F - ty * 0.55F);
            const float coralGlow = std::max(0.0F, (tx - 0.45F) * 1.8F) * std::max(0.0F, (ty - 0.15F) * 1.2F);
            const float redF = 24.0F + tx * 34.0F + ty * 28.0F + coralGlow * 165.0F + tealGlow * 18.0F;
            const float greenF = 26.0F + tealGlow * 125.0F + coralGlow * 86.0F + (1.0F - ty) * 22.0F;
            const float blueF = 68.0F + (1.0F - tx) * 48.0F + tealGlow * 96.0F - coralGlow * 18.0F;
            canvas.PutPixel(px, py, ColorRGBA{
                static_cast<std::uint8_t>(std::clamp(static_cast<int>(redF), 0, 255)),
                static_cast<std::uint8_t>(std::clamp(static_cast<int>(greenF), 0, 255)),
                static_cast<std::uint8_t>(std::clamp(static_cast<int>(blueF), 0, 255)),
                255
            });
        }
    }
}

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

// EN: Glassmorphism 2.0 frosted translucent panel combining NES/SNES dithered texture with glass transparency
// ES: Panel translúcido Glassmorphism 2.0 que combina la textura tramada NES/SNES con transparencia cristal
inline void DrawGlass2Panel(PixelCanvas& canvas, const RectInt bounds,
                            const ColorRGBA tintColor, const bool hasTint,
                            const bool isHovered) {
    if (bounds.width < 4 || bounds.height < 4) {
        canvas.FillRoundedRect(bounds, hasTint ? tintColor : ColorRGBA{71, 171, 219, 165});
        return;
    }
    // Soft ambient shadow
    canvas.FillRoundedRect(RectInt{bounds.posX + 2, bounds.posY + 2, bounds.width, bounds.height},
                           ColorRGBA{10, 14, 28, 72});

    const int innerLeft = bounds.posX + 1;
    const int innerRight = bounds.posX + bounds.width - 1;
    const int innerTop = bounds.posY + 1;
    const int innerBottom = bounds.posY + bounds.height - 1;
    const int innerH = std::max(1, innerBottom - innerTop);

    const ColorRGBA lifted = isHovered ? AdjustSnesTone(tintColor, 0.16F) : tintColor;
    const ColorRGBA specCol = AdjustSnesTone(lifted, 0.58F);
    const ColorRGBA lightCol = AdjustSnesTone(lifted, 0.28F);
    const ColorRGBA midCol = AdjustSnesTone(lifted, -0.26F);
    const ColorRGBA deepCol = AdjustSnesTone(lifted, -0.52F);

    for (int posY = innerTop; posY < innerBottom; ++posY) {
        for (int posX = innerLeft; posX < innerRight; ++posX) {
            if ((posY == innerTop || posY == innerBottom - 1) &&
                (posX == innerLeft || posX == innerRight - 1)) {
                continue;
            }
            ColorRGBA texCol = hasTint
                ? SampleSnesRampPixel(posX, posY, innerLeft, innerTop, innerH,
                                      specCol, lightCol, lifted, midCol, deepCol)
                : SampleSnesGlobePixel(posX, posY, innerLeft, innerTop, innerH, isHovered);
            texCol.alpha = isHovered ? 202 : 168;
            canvas.PutPixel(posX, posY, texCol);
        }
    }
    // Refractive inner rim highlight (top & left edge)
    const ColorRGBA rimBright{255, 255, 255, isHovered ? static_cast<std::uint8_t>(185) : static_cast<std::uint8_t>(135)};
    canvas.DrawLine(bounds.posX + 2, bounds.posY + 1, bounds.posX + bounds.width - 3, bounds.posY + 1, rimBright);
    canvas.DrawLine(bounds.posX + 1, bounds.posY + 2, bounds.posX + 1, bounds.posY + bounds.height - 3, rimBright);
    // Outer translucent glass border
    const ColorRGBA borderCol = isHovered
        ? ColorRGBA{255, 255, 255, 225}
        : ColorRGBA{218, 244, 255, 165};
    canvas.DrawRoundedRect(bounds, borderCol);
}

inline void DrawSnesTintedPanel(PixelCanvas& canvas, const RectInt bounds,
                                const ColorRGBA baseColor, const bool isHovered) {
    if (gActiveUiThemeStyle == UiThemeStyle::Glassmorphism2) {
        DrawGlass2Panel(canvas, bounds, baseColor, true, isHovered);
        return;
    }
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
    if (gActiveUiThemeStyle == UiThemeStyle::Glassmorphism2) {
        DrawGlass2Panel(canvas, bounds, ColorRGBA{255, 255, 255, 255}, false, isHovered);
        return;
    }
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

// EN: Scanline-fill and stroke a 4-point convex quad for stylized angled dialogue frames
// ES: Rellena por líneas y traza un cuadrilátero convexo de 4 puntos para marcos de diálogo estilizados
inline void FillConvexQuad(PixelCanvas& canvas,
                           const PointInt p0,
                           const PointInt p1,
                           const PointInt p2,
                           const PointInt p3,
                           const ColorRGBA fillColor) {
    const std::array<PointInt, 4> pts = {{p0, p1, p2, p3}};
    int minY = pts[0].posY;
    int maxY = pts[0].posY;
    for (const PointInt pt : pts) {
        minY = std::min(minY, pt.posY);
        maxY = std::max(maxY, pt.posY);
    }
    for (int scanY = minY; scanY <= maxY; ++scanY) {
        int leftX = 100000;
        int rightX = -100000;
        for (std::size_t edgeIdx = 0U; edgeIdx < 4U; ++edgeIdx) {
            const PointInt aPt = pts[edgeIdx];
            const PointInt bPt = pts[(edgeIdx + 1U) % 4U];
            if ((aPt.posY <= scanY && bPt.posY > scanY) ||
                (bPt.posY <= scanY && aPt.posY > scanY)) {
                const float t = static_cast<float>(scanY - aPt.posY) /
                                static_cast<float>(bPt.posY - aPt.posY);
                const int hitX = aPt.posX +
                    static_cast<int>(std::round(t * static_cast<float>(bPt.posX - aPt.posX)));
                leftX = std::min(leftX, hitX);
                rightX = std::max(rightX, hitX);
            }
        }
        if (leftX <= rightX) {
            canvas.FillRect(RectInt{leftX, scanY, rightX - leftX + 1, 1}, fillColor);
        }
    }
}

inline void StrokeConvexQuad(PixelCanvas& canvas,
                             const PointInt p0,
                             const PointInt p1,
                             const PointInt p2,
                             const PointInt p3,
                             const ColorRGBA borderColor) {
    canvas.DrawLine(p0.posX, p0.posY, p1.posX, p1.posY, borderColor);
    canvas.DrawLine(p1.posX, p1.posY, p2.posX, p2.posY, borderColor);
    canvas.DrawLine(p2.posX, p2.posY, p3.posX, p3.posY, borderColor);
    canvas.DrawLine(p3.posX, p3.posY, p0.posX, p0.posY, borderColor);
}

// EN: Render Hades-style angled parchment dialogue box with gold filigree border and speaker crest plaque
// ES: Renderiza la caja de diálogo estilo Hades con pergamino angulado, borde dorado y placa del hablante
inline void DrawHadesDialogueBox(PixelCanvas& canvas,
                                 const RectInt boxRect,
                                 const std::string_view speakerName,
                                 const std::string_view speakerRole,
                                 const bool showAdvanceTriangle) {
    constexpr ColorRGBA kObsidianFrame{24, 22, 26, 246};
    constexpr ColorRGBA kBrassGold{198, 170, 78, 255};
    constexpr ColorRGBA kBrassDim{118, 98, 44, 255};
    constexpr ColorRGBA kParchmentFill{236, 233, 222, 255};
    constexpr ColorRGBA kParchmentCrack{212, 207, 194, 255};
    constexpr ColorRGBA kPlaqueFill{38, 35, 44, 252};
    constexpr ColorRGBA kCrimsonAccent{196, 48, 34, 255};
    constexpr ColorRGBA kRoleCoral{214, 108, 72, 255};

    const int x = boxRect.posX;
    const int y = boxRect.posY;
    const int w = boxRect.width;
    const int h = boxRect.height;

    // EN: Outer angled dark-bronze frame + double brass filigree outline
    // ES: Marco exterior angulado bronce oscuro + doble borde dorado
    const PointInt op0{x + 2, y};
    const PointInt op1{x + w, y + 3};
    const PointInt op2{x + w - 12, y + h};
    const PointInt op3{x + 8, y + h - 2};
    FillConvexQuad(canvas, op0, op1, op2, op3, kObsidianFrame);
    StrokeConvexQuad(canvas, op0, op1, op2, op3, kBrassGold);
    StrokeConvexQuad(canvas,
                     PointInt{op0.posX + 2, op0.posY + 2},
                     PointInt{op1.posX - 2, op1.posY + 2},
                     PointInt{op2.posX - 2, op2.posY - 2},
                     PointInt{op3.posX + 2, op3.posY - 2},
                     kBrassDim);

    // EN: Inner parchment text surface with subtle marble crack accents
    // ES: Superficie interior de pergamino con grietas sutiles de mármol
    const PointInt ip0{x + 8, y + 7};
    const PointInt ip1{x + w - 7, y + 9};
    const PointInt ip2{x + w - 17, y + h - 6};
    const PointInt ip3{x + 13, y + h - 7};
    FillConvexQuad(canvas, ip0, ip1, ip2, ip3, kParchmentFill);
    canvas.DrawLine(ip1.posX - 42, ip1.posY + 2, ip1.posX - 66, ip1.posY + 28, kParchmentCrack);
    canvas.DrawLine(ip1.posX - 66, ip1.posY + 28, ip1.posX - 58, ip1.posY + 46, kParchmentCrack);
    canvas.DrawLine(ip2.posX - 36, ip2.posY - 2, ip2.posX - 54, ip2.posY - 22, kParchmentCrack);
    StrokeConvexQuad(canvas, ip0, ip1, ip2, ip3, ColorRGBA{38, 34, 32, 255});

    // EN: Protruding top-left angled speaker nameplate with crimson/gold corner crest
    // ES: Placa superior izquierda del hablante con borde dorado y emblema carmesí/dorado
    const int nameW = canvas.MeasureTextWidth(speakerName, 1);
    const int roleW = canvas.MeasureTextWidth(speakerRole, 1);
    const int plaqueW = std::min(w - 28, std::max(132, std::max(nameW, roleW) + 42));
    const int px = x + 14;
    const int py = y - 16;
    const int ph = 24;
    const PointInt np0{px, py};
    const PointInt np1{px + plaqueW, py};
    const PointInt np2{px + plaqueW - 10, py + ph};
    const PointInt np3{px + 4, py + ph};
    FillConvexQuad(canvas, np0, np1, np2, np3, kPlaqueFill);
    StrokeConvexQuad(canvas, np0, np1, np2, np3, kBrassGold);

    // Decorative corner crest leaves on top-left of plaque
    canvas.FillRoundedRect(RectInt{px - 4, py - 3, 8, 8}, kCrimsonAccent);
    canvas.FillRoundedRect(RectInt{px + 2, py - 5, 6, 6}, kBrassGold);
    canvas.FillRoundedRect(RectInt{px - 6, py + 4, 6, 6}, kCrimsonAccent);

    const int textCenterX = px + (plaqueW - 6) / 2;
    DrawSnesShadowText(canvas, textCenterX - nameW / 2, py + 4,
                       speakerName, ColorRGBA{248, 244, 232, 255});
    if (!speakerRole.empty()) {
        canvas.DrawText(textCenterX - roleW / 2, py + 14, speakerRole, kRoleCoral, 1);
    }

    // EN: Bottom-right advance indicator triangle
    // ES: Triángulo indicador de avance en la esquina inferior derecha
    if (showAdvanceTriangle) {
        const int tx = x + w - 34;
        const int ty = y + h - 18;
        for (int row = 0; row < 7; ++row) {
            const int half = 6 - row;
            canvas.DrawLine(tx - half, ty + row, tx + half, ty + row, kPlaqueFill);
        }
        canvas.DrawLine(tx - 6, ty, tx + 6, ty, kBrassGold);
        canvas.DrawLine(tx - 6, ty, tx, ty + 6, kBrassGold);
        canvas.DrawLine(tx + 6, ty, tx, ty + 6, kBrassGold);
    }
}

} // namespace PixelDesk::RendererUi
