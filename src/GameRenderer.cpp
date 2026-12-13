#include "GameRenderer.hpp"
#include "PixelSprites.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>

namespace PixelDesk {

namespace {

// EN: Unified SNES blue-globe UI color palette matching the main title menu
// ES: Paleta de colores unificada SNES del globo azul acorde al menú principal
constexpr ColorRGBA kNavySidebar{22, 39, 81, 255};
constexpr ColorRGBA kNavyLight{48, 108, 184, 255};
constexpr ColorRGBA kActiveBlue{71, 171, 219, 255};
constexpr ColorRGBA kActiveBlueHover{96, 192, 234, 255};
constexpr ColorRGBA kSkyBubble{218, 244, 255, 255};
constexpr ColorRGBA kSkyPillBg{224, 242, 252, 255};
constexpr ColorRGBA kSkyPillBorder{96, 192, 234, 255};
constexpr ColorRGBA kPanelWhite{240, 248, 255, 255};
constexpr ColorRGBA kChatBg{214, 232, 248, 255};
constexpr ColorRGBA kBorderGray{96, 148, 204, 255};
constexpr ColorRGBA kTextDark{22, 39, 81, 255};
constexpr ColorRGBA kTextMuted{71, 98, 145, 255};
constexpr ColorRGBA kGreenOnline{78, 164, 78, 255};
constexpr ColorRGBA kAmberWarning{234, 152, 48, 255};
constexpr ColorRGBA kRedDanger{214, 68, 62, 255};
constexpr ColorRGBA kYellowWidget{248, 196, 72, 255};
constexpr ColorRGBA kWoodHighlight{176, 224, 240, 255};
constexpr ColorRGBA kWoodShadow{30, 68, 136, 255};

// EN: Draw a crisp SNES blue-beveled frame around a card or panel
// ES: Dibuja un marco biselado azul SNES alrededor de una tarjeta o panel
void DrawCozyWoodFrame(PixelCanvas& canvas, const RectInt bounds, const ColorRGBA fillColor) {
    canvas.FillRoundedRect(bounds, fillColor);
    canvas.DrawRoundedRect(bounds, kWoodShadow);
    canvas.FillRect(RectInt{bounds.posX + 2, bounds.posY + 1, bounds.width - 4, 1}, kWoodHighlight);
    canvas.FillRect(RectInt{bounds.posX + 1, bounds.posY + 2, 1, bounds.height - 4}, kWoodHighlight);
    canvas.PutPixel(bounds.posX + 3, bounds.posY + 3, kYellowWidget);
    canvas.PutPixel(bounds.posX + bounds.width - 4, bounds.posY + 3, kYellowWidget);
    canvas.PutPixel(bounds.posX + 3, bounds.posY + bounds.height - 4, kYellowWidget);
    canvas.PutPixel(bounds.posX + bounds.width - 4, bounds.posY + bounds.height - 4, kYellowWidget);
}

// EN: Draw a crisp pixel-art "X" window close button with hover highlight
// ES: Dibuja un botón pixel art "X" para cerrar ventanas con resaltado al pasar el cursor
void DrawWindowCloseButton(PixelCanvas& canvas, const RectInt bounds, const PointInt mousePos) {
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

// EN: SNES 16-bit blue-globe palette and texture helpers shared by TitleScreen and PlayerHome UI
// ES: Paleta y textura pixel-art tipo SNES del globo azul compartidas entre menú principal y casa
constexpr ColorRGBA kSnesGlobeOutline{22, 39, 81, 255};
constexpr ColorRGBA kSnesGlobeSpecular{176, 224, 240, 255};
constexpr ColorRGBA kSnesGlobeSkyLight{96, 192, 234, 255};
constexpr ColorRGBA kSnesGlobeSkyBase{71, 171, 219, 255};
constexpr ColorRGBA kSnesGlobeRoyalMid{48, 108, 184, 255};
constexpr ColorRGBA kSnesGlobeDeepShade{30, 68, 136, 255};
constexpr ColorRGBA kSnesGlobeHoverSpec{218, 244, 255, 255};
constexpr ColorRGBA kSnesGlobeHoverLight{126, 212, 246, 255};
constexpr ColorRGBA kSnesGlobeHoverBase{84, 186, 232, 255};
constexpr ColorRGBA kSnesGlobeHoverMid{56, 128, 204, 255};
constexpr ColorRGBA kSnesGlobeSlotFill{32, 68, 138, 255};
constexpr ColorRGBA kSnesGlobeSlotHover{48, 102, 178, 255};
constexpr ColorRGBA kSnesGlobeCardBg{224, 242, 252, 255};
constexpr ColorRGBA kSnesGlobeCardHover{192, 230, 248, 255};

// EN: Derive a 5-tone SNES Hi-Bit shading ramp from any arbitrary base color
// ES: Deriva una rampa de sombreado SNES Hi-Bit de 5 tonos desde cualquier color base
[[nodiscard]] ColorRGBA AdjustSnesTone(const ColorRGBA baseColor, const float factor) noexcept {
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

[[nodiscard]] ColorRGBA SampleSnesRampPixel(const int posX, const int posY,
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

[[nodiscard]] ColorRGBA SampleSnesGlobePixel(const int posX, const int posY,
                                             const int innerLeft, const int innerTop,
                                             const int innerH, const bool isHovered) noexcept {
    const ColorRGBA specCol = isHovered ? kSnesGlobeHoverSpec : kSnesGlobeSpecular;
    const ColorRGBA lightCol = isHovered ? kSnesGlobeHoverLight : kSnesGlobeSkyLight;
    const ColorRGBA baseCol = isHovered ? kSnesGlobeHoverBase : kSnesGlobeSkyBase;
    const ColorRGBA midCol = isHovered ? kSnesGlobeHoverMid : kSnesGlobeRoyalMid;
    return SampleSnesRampPixel(posX, posY, innerLeft, innerTop, innerH,
                               specCol, lightCol, baseCol, midCol, kSnesGlobeDeepShade);
}

// EN: Draw a SNES textured panel/button using any custom base color (green, gold, red, etc.)
// ES: Dibuja un panel o botón con la textura SNES usando cualquier color base (verde, dorado, rojo, etc.)
void DrawSnesTintedPanel(PixelCanvas& canvas, const RectInt bounds,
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

void DrawSnesGlobePanel(PixelCanvas& canvas, const RectInt bounds, const bool isHovered) {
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

void DrawSnesShadowText(PixelCanvas& canvas, const int posX, const int posY,
                        const std::string_view text, const ColorRGBA textColor,
                        const int scale = 1) {
    canvas.DrawText(posX + 1, posY + 1, text, kSnesGlobeOutline, scale);
    canvas.DrawText(posX, posY, text, textColor, scale);
}

// EN: Shared SNES blue-globe top header bar with optional Back button for all game screens
// ES: Barra superior compartida SNES del globo azul con botón Volver para todas las pantallas
void DrawSnesHeaderBar(PixelCanvas& canvas,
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

// EN: Scale2x (EPX) 280x280 -> 560x560 blit that smooths diagonal pixel staircases without blur
// ES: Copia Scale2x (EPX) 280x280 -> 560x560 que suaviza diagonales sin difuminar
void BlitCanvasScale2x(PixelCanvas& dstCanvas, const int dstOriginX, const int dstOriginY,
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

// EN: Format remaining seconds as MM:SS
// ES: Formatea segundos restantes como MM:SS
[[nodiscard]] std::string FormatClockMmSs(const float seconds) {
    const int totalSec = std::max(0, static_cast<int>(seconds));
    const int mins = totalSec / 60;
    const int secs = totalSec % 60;
    char buf[16]{};
    std::snprintf(buf, sizeof(buf), "%02d:%02d", mins, secs);
    return std::string(buf);
}

// EN: Truncate a string to maxChars with "..." if needed
// ES: Trunca una cadena a maxChars con "..." si es necesario
[[nodiscard]] std::string TruncateLabel(const std::string_view text, const std::size_t maxChars) {
    if (text.size() <= maxChars) {
        return std::string(text);
    }
    if (maxChars <= 3) {
        return std::string(text.substr(0, maxChars));
    }
    return std::string(text.substr(0, maxChars - 2)) + "..";
}

} // namespace

GameRenderer::GameRenderer()
    : logoImage_(PixelCanvas::LoadFromPng("assets/images/logo.png")),
      lauraImage_(PixelCanvas::LoadFromPng("assets/images/laura.png")),
      kevinImage_(PixelCanvas::LoadFromPng("assets/images/kevin.png")),
      sergiImage_(PixelCanvas::LoadFromPng("assets/images/sergi.png")),
      titleBgImage_(PixelCanvas::LoadFromPng("assets/images/title_bg.png")),
      pressStartBgImage_(PixelCanvas::LoadFromPng("assets/images/press_start_bg.png")),
      cleanLogoImage_(PixelCanvas::LoadFromPng("assets/images/supersupport_logo_clean.png")),
      zCorpLogo24_(PixelCanvas::LoadFromPng("assets/images/z_corp_logo_24.png")),
      zCorpLogo48_(PixelCanvas::LoadFromPng("assets/images/z_corp_logo_48.png")),
      desktopWallpapers_{{
          PixelCanvas::LoadFromPng("assets/images/zita_os_wallpaper_0.png"),
          PixelCanvas::LoadFromPng("assets/images/zita_os_wallpaper_1.png")
      }},
      dockAppIcons_{{
          PixelCanvas::LoadFromPng("assets/images/dock_icon_cal.png"),
          PixelCanvas::LoadFromPng("assets/images/dock_icon_notes.png"),
          PixelCanvas::LoadFromPng("assets/images/dock_icon_calc.png"),
          PixelCanvas::LoadFromPng("assets/images/dock_icon_mail.png"),
          PixelCanvas::LoadFromPng("assets/images/dock_icon_browser.png")
      }},
      dockPowerIcon_(PixelCanvas::LoadFromPng("assets/images/dock_icon_power.png")),
      desktopFolderIcon_(PixelCanvas::LoadFromPng("assets/images/desktop_icon_folder.png")),
      desktopDiskIcon_(PixelCanvas::LoadFromPng("assets/images/desktop_icon_disk.png")),
      desktopTerminalIcon_(PixelCanvas::LoadFromPng("assets/images/desktop_icon_terminal.png")),
      logLogo36_(PixelCanvas::LoadFromPng("assets/images/log_logo_36.png")),
      logLogo22_(PixelCanvas::LoadFromPng("assets/images/log_logo_22.png")),
      roomEmptyImage_(PixelCanvas::LoadFromPng("assets/images/room_empty.png")),
      shopCartIcon_(PixelCanvas::LoadFromPng("assets/images/shop_icon_cart.png")),
      logoFood20_(PixelCanvas::LoadFromPng("assets/images/logo_food_20.png")),
      logoHealth20_(PixelCanvas::LoadFromPng("assets/images/logo_health_20.png")),
      logoGuard20_(PixelCanvas::LoadFromPng("assets/images/logo_guard_20.png")),
      logoVehicle20_(PixelCanvas::LoadFromPng("assets/images/logo_vehicle_20.png")),
      logoFood32_(PixelCanvas::LoadFromPng("assets/images/logo_food_32.png")),
      logoHealth32_(PixelCanvas::LoadFromPng("assets/images/logo_health_32.png")),
      logoGuard32_(PixelCanvas::LoadFromPng("assets/images/logo_guard_32.png")),
      logoVehicle32_(PixelCanvas::LoadFromPng("assets/images/logo_vehicle_32.png")),
      homeDeskFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_desk_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_desk_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_desk_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_desk_3.png")
      }},
      homeLaptopFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_laptop_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_laptop_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_laptop_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_laptop_3.png")
      }},
      homeChairFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_chair_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_chair_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_chair_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_chair_3.png")
      }},
      homeBedFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_bed_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bed_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bed_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bed_3.png")
      }},
      homeBookshelfFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_bookshelf_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bookshelf_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bookshelf_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bookshelf_3.png")
      }},
      homePlantFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_plant_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_plant_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_plant_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_plant_3.png")
      }},
      homeWallPanelU_(PixelCanvas::LoadFromPng("assets/images/home_wall_u.png")),
      homeWallPanelV_(PixelCanvas::LoadFromPng("assets/images/home_wall_v.png")),
      cityCarSprites_{{
          PixelCanvas::LoadFromPng("assets/images/car_red_left.png"),
          PixelCanvas::LoadFromPng("assets/images/car_police_left.png"),
          PixelCanvas::LoadFromPng("assets/images/car_police_right.png"),
          PixelCanvas::LoadFromPng("assets/images/car_ambulance_right.png"),
          PixelCanvas::LoadFromPng("assets/images/car_taxi_right.png"),
          PixelCanvas::LoadFromPng("assets/images/car_green_right.png")
      }},
      flagEnFrames_{{
          PixelCanvas::LoadFromPng("assets/images/flag_en_0.png"),
          PixelCanvas::LoadFromPng("assets/images/flag_en_1.png"),
          PixelCanvas::LoadFromPng("assets/images/flag_en_2.png")
      }},
      flagEsFrames_{{
          PixelCanvas::LoadFromPng("assets/images/flag_es_0.png"),
          PixelCanvas::LoadFromPng("assets/images/flag_es_1.png"),
          PixelCanvas::LoadFromPng("assets/images/flag_es_2.png")
      }},
      scratchOutlineCanvas_(kHomeStageCanvasSize, kHomeStageCanvasSize),
      homeRoomCanvas_(kHomeStageCanvasSize * 2, kHomeStageCanvasSize * 2) {
    gpuAtlasQuads_.reserve(128);

    // EN: Build 64x454 seamless wallpaper, window, door, and arch textures for unified GPU wall rendering
    // ES: Construye texturas 64x454 de tapices, ventana, puerta y arco para renderizado GPU unificado
    constexpr int kWallTexW = 64;
    constexpr int kWallTexH = 454;
    auto makeBlankWallTex = [&]() -> PixelImage {
        PixelImage img;
        img.imageWidth = kWallTexW;
        img.imageHeight = kWallTexH;
        img.pixelData.assign(static_cast<std::size_t>(kWallTexW * kWallTexH), ColorRGBA{0, 0, 0, 0});
        return img;
    };
    auto copyCrownAndBaseboard = [&](PixelImage& dst) {
        if (!homeWallPanelU_.IsValid() ||
            homeWallPanelU_.imageWidth < kWallTexW || homeWallPanelU_.imageHeight < kWallTexH) {
            return;
        }
        for (int row = 0; row < 10; ++row) {
            for (int col = 0; col < kWallTexW; ++col) {
                dst.pixelData[static_cast<std::size_t>(row * kWallTexW + col)] =
                    homeWallPanelU_.pixelData[static_cast<std::size_t>(row * homeWallPanelU_.imageWidth + col)];
            }
        }
        for (int row = kWallTexH - 10; row < kWallTexH; ++row) {
            for (int col = 0; col < kWallTexW; ++col) {
                dst.pixelData[static_cast<std::size_t>(row * kWallTexW + col)] =
                    homeWallPanelU_.pixelData[static_cast<std::size_t>(row * homeWallPanelU_.imageWidth + col)];
            }
        }
    };

    for (int wpIdx = 0; wpIdx < 5; ++wpIdx) {
        PixelImage wpImg = makeBlankWallTex();
        const WallpaperStyleKind wpKind = static_cast<WallpaperStyleKind>(wpIdx + 1);
        for (int row = 0; row < kWallTexH; ++row) {
            const int elevZ = ((kWallTexH - 1 - row) * kHomeWallHeightPx) / kWallTexH;
            for (int col = 0; col < kWallTexW; ++col) {
                const int stepIdx = (col * 16) / kWallTexW;
                ColorRGBA texel{230, 222, 206, 255};
                if (wpKind == WallpaperStyleKind::SkyStripes) {
                    const bool isStripe = ((col / 6) & 1) == 0;
                    texel = isStripe ? ColorRGBA{176, 208, 232, 255} : ColorRGBA{222, 234, 244, 255};
                } else if (wpKind == WallpaperStyleKind::SageBotanical) {
                    const bool isLeaf = ((col / 8 + row / 24) % 3 == 0) && ((col % 8) >= 2 && (col % 8) <= 5);
                    texel = isLeaf ? ColorRGBA{148, 178, 146, 255} : ColorRGBA{196, 214, 192, 255};
                } else if (wpKind == WallpaperStyleKind::WarmBrick) {
                    const int brickRow = elevZ / 6;
                    const int brickCol = (stepIdx + ((brickRow & 1) ? 2 : 0)) / 4;
                    const bool isMortar = (elevZ % 6 == 0) || ((stepIdx + ((brickRow & 1) ? 2 : 0)) % 4 == 0);
                    if (isMortar) {
                        texel = ColorRGBA{204, 196, 184, 255};
                    } else {
                        texel = ((brickRow + brickCol) & 1) ? ColorRGBA{176, 86, 66, 255} : ColorRGBA{156, 72, 54, 255};
                    }
                } else if (wpKind == WallpaperStyleKind::WoodPanel) {
                    const bool isGroove = (col % 8 == 0);
                    texel = isGroove ? ColorRGBA{112, 72, 42, 255} : ColorRGBA{156, 104, 62, 255};
                } else if (wpKind == WallpaperStyleKind::NightFloral) {
                    const bool isBlossom = ((col / 12 + row / 30) % 2 == 0) && ((col % 12) == 6) && ((row % 30) == 15);
                    texel = isBlossom ? ColorRGBA{218, 168, 224, 255} : ColorRGBA{46, 56, 98, 255};
                }
                wpImg.pixelData[static_cast<std::size_t>(row * kWallTexW + col)] = texel;
            }
        }
        copyCrownAndBaseboard(wpImg);
        homeWallpaperPanels_[static_cast<std::size_t>(wpIdx)] = std::move(wpImg);
    }

    // Window overlay (elevZ 24..50, x 8..56)
    homeWallWindowOverlay_ = makeBlankWallTex();
    for (int row = 0; row < kWallTexH; ++row) {
        const int elevZ = ((kWallTexH - 1 - row) * kHomeWallHeightPx) / kWallTexH;
        if (elevZ < 24 || elevZ > 54) {
            continue;
        }
        for (int col = 8; col <= 55; ++col) {
            const bool isOuterFrame = (col < 12 || col > 51 || elevZ <= 26 || elevZ >= 52);
            const bool isMullion = (std::abs(col - 32) <= 1 || elevZ == 39);
            ColorRGBA px{92, 168, 224, 255};
            if (isOuterFrame || isMullion) {
                px = (elevZ <= 26) ? ColorRGBA{148, 100, 62, 255} : ColorRGBA{96, 60, 36, 255};
            } else if (((col - 12) + (row / 4)) % 14 < 2) {
                px = ColorRGBA{186, 232, 252, 255};
            }
            homeWallWindowOverlay_.pixelData[static_cast<std::size_t>(row * kWallTexW + col)] = px;
        }
    }

    // Door overlay (elevZ 0..54, x 6..58)
    homeWallDoorOverlay_ = makeBlankWallTex();
    for (int row = 0; row < kWallTexH; ++row) {
        const int elevZ = ((kWallTexH - 1 - row) * kHomeWallHeightPx) / kWallTexH;
        if (elevZ > 54) {
            continue;
        }
        for (int col = 6; col <= 57; ++col) {
            const bool isOutline = (col == 6 || col == 57 || elevZ >= 53);
            const bool isFrame = (col <= 10 || col >= 53 || elevZ >= 50);
            const bool isWindow = (col >= 16 && col <= 47 && elevZ >= 34 && elevZ <= 45);
            const bool isKnob = (col >= 44 && col <= 47 && elevZ >= 22 && elevZ <= 25);
            ColorRGBA px{146, 92, 52, 255};
            if (isOutline) {
                px = ColorRGBA{44, 24, 14, 255};
            } else if (isFrame) {
                px = ColorRGBA{116, 70, 38, 255};
            } else if (isWindow) {
                const bool isWinRim = (col == 16 || col == 47 || elevZ == 34 || elevZ == 45);
                px = isWinRim ? ColorRGBA{72, 42, 24, 255} : ColorRGBA{148, 224, 182, 255};
            } else if (isKnob) {
                px = ColorRGBA{232, 176, 56, 255};
            } else if (col >= 16 && col <= 47 && elevZ >= 6 && elevZ <= 28) {
                const bool isBevel = (col == 16 || col == 47 || elevZ == 6 || elevZ == 28);
                px = isBevel ? ColorRGBA{118, 70, 38, 255} : ColorRGBA{164, 106, 62, 255};
            }
            homeWallDoorOverlay_.pixelData[static_cast<std::size_t>(row * kWallTexW + col)] = px;
        }
    }

    // Archway variants for every wallpaper style (interior transparent opening vs exterior black opening)
    // ES: Variantes de arco para cada estilo de tapiz (interior transparente vs exterior negro)
    auto buildArchWall = [&](const PixelImage& baseWallTex, const bool isExterior) -> PixelImage {
        PixelImage arch = baseWallTex.IsValid() ? baseWallTex : makeBlankWallTex();
        for (int row = 0; row < std::min(arch.imageHeight, kWallTexH); ++row) {
            const int elevZ = ((kWallTexH - 1 - row) * kHomeWallHeightPx) / kWallTexH;
            for (int col = 10; col <= 53; ++col) {
                const int dxStep = std::abs(col - 32) / 4;
                const int archTopZ = 68 - (dxStep * dxStep) / 2;
                if (elevZ < archTopZ) {
                    const bool isTrim = (elevZ >= archTopZ - 3 || col <= 12 || col >= 51);
                    if (isTrim) {
                        arch.pixelData[static_cast<std::size_t>(row * arch.imageWidth + col)] =
                            ColorRGBA{176, 160, 138, 255};
                    } else {
                        arch.pixelData[static_cast<std::size_t>(row * arch.imageWidth + col)] =
                            isExterior ? ColorRGBA{0, 0, 0, 255} : ColorRGBA{0, 0, 0, 0};
                    }
                }
            }
        }
        return arch;
    };
    homeWallArchInterior_[0] = buildArchWall(homeWallPanelU_, false);
    homeWallArchExterior_[0] = buildArchWall(homeWallPanelU_, true);
    for (std::size_t wpIdx = 0; wpIdx < 5; ++wpIdx) {
        homeWallArchInterior_[wpIdx + 1U] = buildArchWall(homeWallpaperPanels_[wpIdx], false);
        homeWallArchExterior_[wpIdx + 1U] = buildArchWall(homeWallpaperPanels_[wpIdx], true);
    }

    atlasSourceSprites_.reserve(45);
    for (const PixelImage& frame : homeDeskFrames_)       { atlasSourceSprites_.push_back(&frame); }
    for (const PixelImage& frame : homeLaptopFrames_)     { atlasSourceSprites_.push_back(&frame); }
    for (const PixelImage& frame : homeChairFrames_)      { atlasSourceSprites_.push_back(&frame); }
    for (const PixelImage& frame : homeBedFrames_)        { atlasSourceSprites_.push_back(&frame); }
    for (const PixelImage& frame : homeBookshelfFrames_)  { atlasSourceSprites_.push_back(&frame); }
    for (const PixelImage& frame : homePlantFrames_)      { atlasSourceSprites_.push_back(&frame); }

    // EN: Precompute each furniture frame's exact bottom floor-contact X anchor so sprites snap cleanly to grid corners
    // ES: Precalcula el ancla X inferior exacta de cada sprite para alinear sus patas con las celdas isométricas
    auto computeBottomFootNormX = [](const PixelImage& img) -> float {
        if (!img.IsValid() || img.imageWidth <= 0 || img.imageHeight <= 0) {
            return 0.5F;
        }
        int bottomY = -1;
        for (int row = img.imageHeight - 1; row >= 0; --row) {
            const std::size_t rowOff = static_cast<std::size_t>(row) * static_cast<std::size_t>(img.imageWidth);
            for (int col = 0; col < img.imageWidth; ++col) {
                if (img.pixelData[rowOff + static_cast<std::size_t>(col)].alpha > 24U) {
                    bottomY = row;
                    break;
                }
            }
            if (bottomY >= 0) {
                break;
            }
        }
        if (bottomY < 0) {
            return 0.5F;
        }
        const int minSampleRow = std::max(0, bottomY - 2);
        double sumX = 0.0;
        int sampleCount = 0;
        for (int row = minSampleRow; row <= bottomY; ++row) {
            const std::size_t rowOff = static_cast<std::size_t>(row) * static_cast<std::size_t>(img.imageWidth);
            for (int col = 0; col < img.imageWidth; ++col) {
                if (img.pixelData[rowOff + static_cast<std::size_t>(col)].alpha > 24U) {
                    sumX += static_cast<double>(col) + 0.5;
                    ++sampleCount;
                }
            }
        }
        if (sampleCount == 0) {
            return 0.5F;
        }
        return std::clamp(static_cast<float>((sumX / static_cast<double>(sampleCount)) /
                                             static_cast<double>(img.imageWidth)),
                          0.10F, 0.90F);
    };
    for (std::size_t rotIdx = 0; rotIdx < 4U; ++rotIdx) {
        homeDeskFootNormX_[rotIdx] = computeBottomFootNormX(homeDeskFrames_[rotIdx]);
        homeLaptopFootNormX_[rotIdx] = computeBottomFootNormX(homeLaptopFrames_[rotIdx]);
        homeChairFootNormX_[rotIdx] = computeBottomFootNormX(homeChairFrames_[rotIdx]);
        homeBedFootNormX_[rotIdx] = computeBottomFootNormX(homeBedFrames_[rotIdx]);
        homeBookshelfFootNormX_[rotIdx] = computeBottomFootNormX(homeBookshelfFrames_[rotIdx]);
        homePlantFootNormX_[rotIdx] = computeBottomFootNormX(homePlantFrames_[rotIdx]);
    }
    atlasSourceSprites_.push_back(&homeWallPanelU_);
    atlasSourceSprites_.push_back(&homeWallPanelV_);
    for (const PixelImage& wp : homeWallpaperPanels_)     { atlasSourceSprites_.push_back(&wp); }
    atlasSourceSprites_.push_back(&homeWallWindowOverlay_);
    atlasSourceSprites_.push_back(&homeWallDoorOverlay_);
    for (const PixelImage& arch : homeWallArchInterior_)  { atlasSourceSprites_.push_back(&arch); }
    for (const PixelImage& arch : homeWallArchExterior_)  { atlasSourceSprites_.push_back(&arch); }

    // EN: Precompute crisp aspect-preserving 24x24 area-averaged thumbnails once at startup
    // ES: Precalcula miniaturas nítidas 24x24 con promedio de área y proporción al iniciar
    auto buildCrispThumb = [](const PixelImage& srcImg) -> PixelImage {
        if (!srcImg.IsValid()) {
            return PixelImage{};
        }
        constexpr int kThumbBox = 24;
        const float scaleFactor = std::min(
            static_cast<float>(kThumbBox) / static_cast<float>(srcImg.imageWidth),
            static_cast<float>(kThumbBox) / static_cast<float>(srcImg.imageHeight));
        const int fitW = std::max(1, static_cast<int>(std::lround(static_cast<float>(srcImg.imageWidth) * scaleFactor)));
        const int fitH = std::max(1, static_cast<int>(std::lround(static_cast<float>(srcImg.imageHeight) * scaleFactor)));
        const int padX = (kThumbBox - fitW) / 2;
        const int padY = (kThumbBox - fitH) / 2;

        PixelImage thumb;
        thumb.imageWidth = kThumbBox;
        thumb.imageHeight = kThumbBox;
        thumb.pixelData.assign(static_cast<std::size_t>(kThumbBox * kThumbBox), ColorRGBA{0, 0, 0, 0});

        for (int dy = 0; dy < fitH; ++dy) {
            const int srcY0 = (dy * srcImg.imageHeight) / fitH;
            const int srcY1 = std::max(srcY0 + 1, ((dy + 1) * srcImg.imageHeight) / fitH);
            for (int dx = 0; dx < fitW; ++dx) {
                const int srcX0 = (dx * srcImg.imageWidth) / fitW;
                const int srcX1 = std::max(srcX0 + 1, ((dx + 1) * srcImg.imageWidth) / fitW);

                std::uint64_t sumR = 0U;
                std::uint64_t sumG = 0U;
                std::uint64_t sumB = 0U;
                std::uint64_t sumA = 0U;
                std::uint64_t sampleCount = 0U;
                for (int sy = srcY0; sy < srcY1; ++sy) {
                    const std::size_t rowOff = static_cast<std::size_t>(sy) * static_cast<std::size_t>(srcImg.imageWidth);
                    for (int sx = srcX0; sx < srcX1; ++sx) {
                        const ColorRGBA px = srcImg.pixelData[rowOff + static_cast<std::size_t>(sx)];
                        sumR += static_cast<std::uint64_t>(px.red) * static_cast<std::uint64_t>(px.alpha);
                        sumG += static_cast<std::uint64_t>(px.green) * static_cast<std::uint64_t>(px.alpha);
                        sumB += static_cast<std::uint64_t>(px.blue) * static_cast<std::uint64_t>(px.alpha);
                        sumA += static_cast<std::uint64_t>(px.alpha);
                        ++sampleCount;
                    }
                }
                if (sampleCount == 0U || sumA == 0U) {
                    continue;
                }
                const std::uint8_t outA = static_cast<std::uint8_t>(std::min<std::uint64_t>(255U, sumA / sampleCount));
                const std::uint8_t outR = static_cast<std::uint8_t>(std::min<std::uint64_t>(255U, sumR / sumA));
                const std::uint8_t outG = static_cast<std::uint8_t>(std::min<std::uint64_t>(255U, sumG / sumA));
                const std::uint8_t outB = static_cast<std::uint8_t>(std::min<std::uint64_t>(255U, sumB / sumA));
                thumb.pixelData[static_cast<std::size_t>((padY + dy) * kThumbBox + (padX + dx))] =
                    ColorRGBA{outR, outG, outB, outA};
            }
        }
        return thumb;
    };
    homeObjectThumbs_[0] = buildCrispThumb(homeDeskFrames_[0]);
    homeObjectThumbs_[1] = buildCrispThumb(homeLaptopFrames_[0]);
    homeObjectThumbs_[2] = buildCrispThumb(homeChairFrames_[0]);
    homeObjectThumbs_[3] = buildCrispThumb(homeBedFrames_[0]);
    homeObjectThumbs_[4] = buildCrispThumb(homeBookshelfFrames_[0]);
    homeObjectThumbs_[5] = buildCrispThumb(homePlantFrames_[0]);
}

const PixelImage& GameRenderer::GetCompanyLogo20(const ServiceVertical vertical) const noexcept {
    switch (vertical) {
        case ServiceVertical::DeliveryCare:    return logoFood20_;
        case ServiceVertical::AmbulanceEms:    return logoHealth20_;
        case ServiceVertical::Emergency911:    return logoGuard20_;
        case ServiceVertical::RideHailingBolt: return logoVehicle20_;
    }
    return logoFood20_;
}

const PixelImage& GameRenderer::GetCompanyLogo32(const ServiceVertical vertical) const noexcept {
    switch (vertical) {
        case ServiceVertical::DeliveryCare:    return logoFood32_;
        case ServiceVertical::AmbulanceEms:    return logoHealth32_;
        case ServiceVertical::Emergency911:    return logoGuard32_;
        case ServiceVertical::RideHailingBolt: return logoVehicle32_;
    }
    return logoFood32_;
}

std::vector<int> GameRenderer::GetSortedVisibleHomeObjects(const SupportGame& game,
                                                           const bool includeShopPreview) const {
    struct SortEntry {
        int objectKind;
        int layerGroup;
        int isoDepth;
        int subLayer;
    };

    std::vector<SortEntry> entries;
    entries.reserve(kHomePlacementCount);

    const HomeObjectPlacement deskPos = game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc);
    const HomeFootprint deskFootprint = GetHomeObjectFootprint(
        static_cast<int>(HomeItemKind::ProDeskPc), deskPos.rotationStep);

    auto addIfVisible = [&](const int objectKind, const int layerGroup, const int subLayer) {
        const HomeObjectPlacement pos = game.GetHomePlacementByIndex(objectKind);
        const HomeFootprint footprint = GetHomeObjectFootprint(objectKind, pos.rotationStep);
        // EN: Compute depth in half-tile units from footprint center (depth = 2 * (cx + cy))
        // ES: Calcula la profundidad en medias baldosas desde el centro de la huella
        int depthUnits = (pos.tileU * 2 + footprint.spanU) + (pos.tileV * 2 + footprint.spanV);
        if (objectKind == kHomePlacementLaptop) {
            const bool onDesk = (pos.tileU >= deskPos.tileU &&
                                 pos.tileU < deskPos.tileU + deskFootprint.spanU &&
                                 pos.tileV >= deskPos.tileV &&
                                 pos.tileV < deskPos.tileV + deskFootprint.spanV);
            if (onDesk) {
                depthUnits = (deskPos.tileU * 2 + deskFootprint.spanU) +
                             (deskPos.tileV * 2 + deskFootprint.spanV) +
                             deskPos.layerOffset * 4;
            }
        }
        if (objectKind != kHomePlacementLaptop ||
            !(pos.tileU >= deskPos.tileU && pos.tileU < deskPos.tileU + deskFootprint.spanU &&
              pos.tileV >= deskPos.tileV && pos.tileV < deskPos.tileV + deskFootprint.spanV)) {
            depthUnits += pos.layerOffset * 4;
        }
        entries.push_back(SortEntry{objectKind, layerGroup, depthUnits, subLayer});
    };

    // EN: Floor and wall layers always sit behind standing 3D furniture
    // ES: Las capas de suelo y pared siempre van detrás de los muebles 3D
    auto isItemShown = [&](const HomeItemKind itemKind) noexcept -> bool {
        if (game.IsStandaloneBuilder()) {
            return game.IsHomeItemOwned(itemKind);
        }
        return game.CanUseHomeItemInRoom(itemKind) ||
               (includeShopPreview && game.GetShopPreviewItemKind() == static_cast<int>(itemKind));
    };
    if (isItemShown(HomeItemKind::WovenRug)) {
        addIfVisible(static_cast<int>(HomeItemKind::WovenRug), 0, 0);
    }
    if (isItemShown(HomeItemKind::NightWindow)) {
        addIfVisible(static_cast<int>(HomeItemKind::NightWindow), 1, 0);
    }
    if (isItemShown(HomeItemKind::Bookshelf)) {
        addIfVisible(static_cast<int>(HomeItemKind::Bookshelf), 2, 0);
    }
    if (isItemShown(HomeItemKind::CozyBed)) {
        addIfVisible(static_cast<int>(HomeItemKind::CozyBed), 2, 0);
    }
    if (isItemShown(HomeItemKind::PottedPlant)) {
        addIfVisible(static_cast<int>(HomeItemKind::PottedPlant), 2, 0);
    }
    // EN: Desk, chair, laptop, and custom character sort by isometric depth (tileU + tileV), then sub-layer
    // ES: Escritorio, silla, laptop y personaje se ordenan por profundidad isométrica y subcapa
    if (!game.IsStandaloneBuilder() || game.IsHomeItemOwned(HomeItemKind::ProDeskPc)) {
        addIfVisible(static_cast<int>(HomeItemKind::ProDeskPc), 2, 1);
    }
    if (!game.IsStandaloneBuilder() || game.IsBuilderLaptopChairShown()) {
        addIfVisible(kHomePlacementChair, 2, 2);
        addIfVisible(kHomePlacementLaptop, 2, 3);
    }
    if (game.IsCharacterInHome()) {
        addIfVisible(kHomePlacementCharacter, 2, 2);
    }

    std::stable_sort(entries.begin(), entries.end(),
                     [](const SortEntry& lhs, const SortEntry& rhs) {
                         if (lhs.layerGroup != rhs.layerGroup) {
                             return lhs.layerGroup < rhs.layerGroup;
                         }
                         if (lhs.isoDepth != rhs.isoDepth) {
                             return lhs.isoDepth < rhs.isoDepth;
                         }
                         return lhs.subLayer < rhs.subLayer;
                     });

    std::vector<int> sortedKinds;
    sortedKinds.reserve(entries.size());
    for (const SortEntry& entry : entries) {
        sortedKinds.push_back(entry.objectKind);
    }
    return sortedKinds;
}

int GameRenderer::PickHomeObjectAtPixel(const SupportGame& game,
                                        const int roomOffsetX,
                                        const int roomOffsetY) const {
    const int scratchWidth = scratchOutlineCanvas_.GetWidth();
    const int scratchHeight = scratchOutlineCanvas_.GetHeight();
    const int sampleX = roomOffsetX + kHomeStageMarginPx;
    const int sampleY = roomOffsetY + kHomeStageMarginPx;
    if (sampleX < 0 || sampleX >= scratchWidth ||
        sampleY < 0 || sampleY >= scratchHeight) {
        return -1;
    }

    // EN: Test visible objects from front to back so the topmost opaque pixel wins
    // ES: Evalúa objetos visibles de adelante hacia atrás para que gane el píxel opaco frontal
    const std::vector<int> sortedKinds = GetSortedVisibleHomeObjects(game);
    const std::size_t pixelOffset =
        static_cast<std::size_t>((sampleY * scratchWidth + sampleX) * 4 + 3);
    const std::uint8_t* rawRgba = scratchOutlineCanvas_.GetRawRgbaData();

    for (auto it = sortedKinds.rbegin(); it != sortedKinds.rend(); ++it) {
        scratchOutlineCanvas_.Clear(ColorRGBA{0, 0, 0, 0});
        DrawSingleHomeObject(scratchOutlineCanvas_, kHomeStageMarginPx, kHomeStageMarginPx, game, *it);
        if (rawRgba[pixelOffset] > 0) {
            return *it;
        }
    }
    return -1;
}

void GameRenderer::DrawSingleHomeObject(PixelCanvas& canvas,
                                        const int roomOriginX,
                                        const int roomOriginY,
                                        const SupportGame& game,
                                        const int objectKind,
                                        const bool useHiRes,
                                        const bool includeShopPreview) const {
    if (objectKind < 0 || static_cast<std::size_t>(objectKind) >= kHomePlacementCount) {
        return;
    }

    const HomeObjectPlacement placement = game.GetHomePlacementByIndex(objectKind);
    const HomeFootprint footprint = GetHomeObjectFootprint(objectKind, placement.rotationStep);
    const int gridW = game.GetHomeGridWidth();
    const int gridD = game.GetHomeGridDepth();
    const PointInt centerPt = IsoFootprintToRoomCenter(placement.tileU, placement.tileV, footprint, gridW, gridD);
    const PointInt frontCornerPt = IsoFootprintToFrontCorner(placement.tileU, placement.tileV, footprint, gridW, gridD);
    const std::size_t frameIdx = static_cast<std::size_t>(placement.rotationStep & 3);
    const int hiScale = useHiRes ? 2 : 1;
    const ColorRGBA objectTint = game.GetHomeObjectTint(objectKind);

    if (const int customObjSpriteId = game.GetHomeObjectCustomSprite(objectKind); customObjSpriteId > 0) {
        if (const PixelImage* customImg = game.GetCustomSpriteImage(customObjSpriteId)) {
            const int maxSpan = std::max(footprint.spanU, footprint.spanV);
            const int destW = std::clamp(customImg->imageWidth, 24, 34 * maxSpan) * hiScale;
            const int destH = std::max(20 * hiScale,
                                       (destW * customImg->imageHeight) / std::max(1, customImg->imageWidth));
            canvas.BlitImageScaled(roomOriginX + centerPt.posX * hiScale - destW / 2,
                                   roomOriginY + frontCornerPt.posY * hiScale - destH,
                                   destW, destH, *customImg, (placement.rotationStep & 1) != 0, objectTint);
            return;
        }
    }

    // EN: Emit a full-resolution GPU atlas quad when GPU composite is active, or software-blit fallback
    // ES: Emite un quad del atlas GPU en resolución completa si está activo, o blit por software de respaldo
    auto computeIsoNdcZ = [](const float isoSum) noexcept -> float {
        const float rawZ = 0.85F - (isoSum / 64.0F);
        return (rawZ < -0.90F) ? -0.90F : ((rawZ > 0.90F) ? 0.90F : rawZ);
    };
    auto emitAtlasOrBlit = [&](const int atlasBaseId, const PixelImage& img,
                               const float destWLogical, const float destHLogical,
                               const float anchorXLogical, const float anchorYLogical,
                               const float anchorNormX) {
        const float leftLogical = anchorXLogical - destWLogical * anchorNormX;
        const float topLogical = anchorYLogical - destHLogical;
        if (useHiRes && gpuHomeComposite_) {
            const float laptopBias = (objectKind == kHomePlacementLaptop) ? 0.35F : 0.0F;
            const float isoSum = static_cast<float>(placement.tileU + placement.tileV) +
                                 0.5F * static_cast<float>(footprint.spanU + footprint.spanV) +
                                 0.25F * static_cast<float>(placement.layerOffset) + laptopBias;
            const float objNdcZ = computeIsoNdcZ(isoSum);
            gpuAtlasQuads_.push_back(GpuAtlasQuadCmd{
                atlasBaseId + static_cast<int>(frameIdx),
                leftLogical,
                topLogical,
                destWLogical,
                destHLogical,
                objectTint,
                false,
                0.0F,
                0.0F,
                objNdcZ,
                objNdcZ
            });
            return;
        }
        const int destW = std::max(1, static_cast<int>(std::lround(destWLogical * static_cast<float>(hiScale))));
        const int destH = std::max(1, static_cast<int>(std::lround(destHLogical * static_cast<float>(hiScale))));
        const int drawX = roomOriginX + static_cast<int>(std::lround(leftLogical * static_cast<float>(hiScale)));
        const int drawY = roomOriginY + static_cast<int>(std::lround(topLogical * static_cast<float>(hiScale)));
        canvas.BlitImageScaled(drawX, drawY, destW, destH, img, false, objectTint);
    };

    // EN: Fit 2:1 isometric sprite base cleanly onto the room's grid footprint corners using exact bottom-foot anchor
    // ES: Ajusta la base del sprite isométrico 2:1 a las esquinas de la huella usando su ancla inferior exacta
    const double tileStepX = kHomeFloorHalfSpanX / static_cast<double>(kHomeGridTiles);
    const double tileStepY = kHomeFloorHalfSpanY / static_cast<double>(kHomeGridTiles);
    const float isoYRatio = static_cast<float>((2.0 * tileStepY) / tileStepX);
    auto drawFootprintFittedSprite = [&](const int atlasBaseId, const PixelImage& img,
                                         const float footNormX, const float widthScale = 1.0F,
                                         const float verticalLiftPx = 0.0F) {
        const float destWLogical = static_cast<float>(
            static_cast<double>(footprint.spanU + footprint.spanV) * tileStepX) * widthScale;
        const float destHLogical = ((static_cast<float>(img.imageHeight) * destWLogical) /
                                    static_cast<float>(std::max(1, img.imageWidth))) * isoYRatio;
        emitAtlasOrBlit(atlasBaseId, img, destWLogical, destHLogical,
                        static_cast<float>(frontCornerPt.posX),
                        static_cast<float>(frontCornerPt.posY) - verticalLiftPx,
                        footNormX);
    };

    if (objectKind == static_cast<int>(HomeItemKind::ProDeskPc)) {
        const bool showProDesk = game.CanUseHomeItemInRoom(HomeItemKind::ProDeskPc) ||
                                 (includeShopPreview &&
                                  game.GetShopPreviewItemKind() == static_cast<int>(HomeItemKind::ProDeskPc));
        const PixelImage& img = homeDeskFrames_[frameIdx];
        if (img.IsValid()) {
            drawFootprintFittedSprite(0, img, homeDeskFootNormX_[frameIdx], 1.0F);
        } else if (showProDesk) {
            PixelSprites::DrawHomeFurnitureItem(canvas, roomOriginX, roomOriginY,
                                                HomeItemKind::ProDeskPc, game.GetAnimationClockSeconds());
        }
        return;
    }

    if (objectKind == static_cast<int>(HomeItemKind::CozyBed)) {
        const PixelImage& img = homeBedFrames_[frameIdx];
        if (img.IsValid()) {
            drawFootprintFittedSprite(12, img, homeBedFootNormX_[frameIdx], 1.0F);
            return;
        }
    }
    if (objectKind == static_cast<int>(HomeItemKind::Bookshelf)) {
        const PixelImage& img = homeBookshelfFrames_[frameIdx];
        if (img.IsValid()) {
            drawFootprintFittedSprite(16, img, homeBookshelfFootNormX_[frameIdx], 1.0F);
            return;
        }
    }
    if (objectKind == static_cast<int>(HomeItemKind::PottedPlant)) {
        const PixelImage& img = homePlantFrames_[frameIdx];
        if (img.IsValid()) {
            drawFootprintFittedSprite(20, img, homePlantFootNormX_[frameIdx], 0.90F, 1.0F);
            return;
        }
    }
    if (objectKind == kHomePlacementLaptop) {
        const PixelImage& img = homeLaptopFrames_[frameIdx];
        if (img.IsValid()) {
            const HomeObjectPlacement deskPos = game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc);
            const HomeFootprint deskFoot = GetHomeObjectFootprint(
                static_cast<int>(HomeItemKind::ProDeskPc), deskPos.rotationStep);
            const bool isOnDesk = (placement.tileU >= deskPos.tileU &&
                                   placement.tileU < deskPos.tileU + deskFoot.spanU &&
                                   placement.tileV >= deskPos.tileV &&
                                   placement.tileV < deskPos.tileV + deskFoot.spanV);
            const float destWLogical = 13.5F;
            const float destHLogical = ((static_cast<float>(img.imageHeight) * destWLogical) /
                                        static_cast<float>(std::max(1, img.imageWidth))) * isoYRatio;
            const float anchorY = isOnDesk
                ? static_cast<float>(centerPt.posY) - 19.0F
                : static_cast<float>(frontCornerPt.posY) - 2.0F;
            emitAtlasOrBlit(4, img, destWLogical, destHLogical,
                            static_cast<float>(centerPt.posX), anchorY, homeLaptopFootNormX_[frameIdx]);
        } else {
            PixelSprites::DrawStarterLaptop(canvas, roomOriginX, roomOriginY, game.GetAnimationClockSeconds());
        }
        return;
    }
    if (objectKind == kHomePlacementChair) {
        const PixelImage& img = homeChairFrames_[frameIdx];
        if (img.IsValid()) {
            const float destWLogical = static_cast<float>(1.42 * tileStepX);
            const float destHLogical = (static_cast<float>(img.imageHeight) * destWLogical) /
                                       static_cast<float>(std::max(1, img.imageWidth));
            emitAtlasOrBlit(8, img, destWLogical, destHLogical,
                            static_cast<float>(frontCornerPt.posX),
                            static_cast<float>(frontCornerPt.posY) - 2.0F,
                            homeChairFootNormX_[frameIdx]);
        }
        return;
    }
    if (objectKind == kHomePlacementCharacter) {
        PixelSprites::DrawCustomCharacter(
            canvas,
            roomOriginX + centerPt.posX * hiScale,
            roomOriginY + (centerPt.posY + 2) * hiScale,
            game.GetActiveCharacterAppearance(),
            hiScale,
            game.GetAnimationClockSeconds());
        return;
    }

    if (objectKind < static_cast<int>(kHomeItemCount)) {
        constexpr auto kDefaultPlacements = GetDefaultHomePlacements();
        const HomeObjectPlacement defaultPos = kDefaultPlacements[static_cast<std::size_t>(objectKind)];
        const PointInt defCenter = IsoFootprintToRoomCenter(defaultPos.tileU, defaultPos.tileV, footprint);
        if (hiScale == 2) {
            scratchOutlineCanvas_.Clear(ColorRGBA{0, 0, 0, 0});
            PixelSprites::DrawHomeFurnitureItem(
                scratchOutlineCanvas_,
                centerPt.posX - defCenter.posX,
                centerPt.posY - defCenter.posY,
                static_cast<HomeItemKind>(objectKind),
                game.GetAnimationClockSeconds());
            BlitCanvasScale2x(canvas, roomOriginX, roomOriginY, scratchOutlineCanvas_);
        } else {
            PixelSprites::DrawHomeFurnitureItem(
                canvas,
                roomOriginX + (centerPt.posX - defCenter.posX),
                roomOriginY + (centerPt.posY - defCenter.posY),
                static_cast<HomeItemKind>(objectKind),
                game.GetAnimationClockSeconds());
        }
    }
}

void GameRenderer::DrawSortedHomeObjects(PixelCanvas& canvas,
                                         const int roomOriginX,
                                         const int roomOriginY,
                                         const SupportGame& game,
                                         const int highlightedObjectKind,
                                         const bool useHiRes,
                                         const bool includeShopPreview) const {
    const HomeWallEdgeTarget hoveredEdge = game.IsHomeBuildMode()
        ? game.GetHoveredBuildEdge()
        : HomeWallEdgeTarget{};

    const int gridW = game.GetHomeGridWidth();
    const int gridD = game.GetHomeGridDepth();
    const bool isHiRes = useHiRes;
    auto blitScratch2x = [&]() {
        BlitCanvasScale2x(canvas, isHiRes ? 0 : roomOriginX, isHiRes ? 0 : roomOriginY, scratchOutlineCanvas_);
    };

    auto drawWallWithCustomSprites = [&](PixelCanvas& targetCanvas, const int originX, const int originY,
                                         const bool isVerticalV, const int edgeIdx, const int spanIdx,
                                         const HomeWallSegment& wallSeg, const bool isHovered) -> bool {
        if (wallSeg.kind == WallSegmentKind::None) {
            return false;
        }
        const double startU = isVerticalV ? static_cast<double>(edgeIdx) : static_cast<double>(spanIdx);
        const double startV = isVerticalV ? static_cast<double>(spanIdx) : static_cast<double>(edgeIdx);
        const double endU = isVerticalV ? static_cast<double>(edgeIdx) : static_cast<double>(spanIdx + 1);
        const double endV = isVerticalV ? static_cast<double>(spanIdx + 1) : static_cast<double>(edgeIdx);
        const PointInt botLeftOff = IsoGridEdgeToRoomOffset(startU, startV, gridW, gridD);
        const PointInt botRightOff = IsoGridEdgeToRoomOffset(endU, endV, gridW, gridD);

        const bool isAtlasPanelWall = (wallSeg.kind == WallSegmentKind::SolidWall ||
                                       wallSeg.kind == WallSegmentKind::HalfWall ||
                                       wallSeg.kind == WallSegmentKind::WindowWall ||
                                       wallSeg.kind == WallSegmentKind::DoorWall ||
                                       wallSeg.kind == WallSegmentKind::ArchWall);
        if (isHiRes && gpuHomeComposite_ && isAtlasPanelWall &&
            wallSeg.customWallSpriteId == 0 && wallSeg.customWallpaperSpriteId == 0) {
            const PixelImage& panelImg = isVerticalV ? homeWallPanelV_ : homeWallPanelU_;
            if (panelImg.IsValid()) {
                // EN: Render walls, half walls, wallpapers, windows, doors, and arches via sheared GPU quads
                // ES: Renderiza paredes, medias paredes, tapices, ventanas, puertas y arcos en quads GPU inclinados
                auto edgePointF = [&](const double uCoord, const double vCoord) -> std::pair<float, float> {
                    const double centeredU = uCoord - static_cast<double>(gridW) * 0.5;
                    const double centeredV = vCoord - static_cast<double>(gridD) * 0.5;
                    const double stepX = kHomeFloorHalfSpanX / static_cast<double>(kHomeGridTiles);
                    const double stepY = kHomeFloorHalfSpanY / static_cast<double>(kHomeGridTiles);
                    return {
                        static_cast<float>(static_cast<double>(kHomeFloorCornerX) + (centeredU - centeredV) * stepX),
                        static_cast<float>((static_cast<double>(kHomeFloorCornerY) + kHomeFloorHalfSpanY) +
                                           (centeredU + centeredV) * stepY)
                    };
                };
                const auto pA = edgePointF(startU, startV);
                const auto pB = edgePointF(endU, endV);
                const bool aIsLeft = (pA.first <= pB.first);
                const auto leftPt = aIsLeft ? pA : pB;
                const auto rightPt = aIsLeft ? pB : pA;
                const float kWallH = (wallSeg.kind == WallSegmentKind::HalfWall)
                    ? static_cast<float>(kHomeHalfWallHeightPx)
                    : static_cast<float>(kHomeWallHeightPx);

                auto wallNdcZ = [](const double uCoord, const double vCoord) noexcept -> float {
                    const float rawZ = 0.85F - (static_cast<float>(uCoord + vCoord) / 64.0F);
                    return (rawZ < -0.90F) ? -0.90F : ((rawZ > 0.90F) ? 0.90F : rawZ);
                };
                const float ndcZA = wallNdcZ(startU, startV);
                const float ndcZB = wallNdcZ(endU, endV);
                const float leftNdcZ = aIsLeft ? ndcZA : ndcZB;
                const float rightNdcZ = aIsLeft ? ndcZB : ndcZA;

                ColorRGBA finalTint = wallSeg.wallTint;
                if (wallSeg.wallpaper != WallpaperStyleKind::CreamPlaster && isVerticalV) {
                    finalTint.red = static_cast<std::uint8_t>((finalTint.red * 225) / 255);
                    finalTint.green = static_cast<std::uint8_t>((finalTint.green * 225) / 255);
                    finalTint.blue = static_cast<std::uint8_t>((finalTint.blue * 232) / 255);
                }
                if (isHovered) {
                    finalTint.red = static_cast<std::uint8_t>(std::min(255, finalTint.red + 40));
                    finalTint.green = static_cast<std::uint8_t>(std::min(255, finalTint.green + 30));
                    finalTint.blue = static_cast<std::uint8_t>(std::max(0, static_cast<int>(finalTint.blue) - 35));
                }

                int baseAtlasId = isVerticalV ? 25 : 24;
                if (wallSeg.kind == WallSegmentKind::ArchWall) {
                    const bool isExteriorWall = isVerticalV
                        ? (edgeIdx == 0 || edgeIdx == gridW)
                        : (edgeIdx == 0 || edgeIdx == gridD);
                    const int wpIndex = std::clamp(static_cast<int>(wallSeg.wallpaper),
                                                   0, static_cast<int>(kWallpaperStyleCount) - 1);
                    baseAtlasId = (isExteriorWall ? 39 : 33) + wpIndex;
                } else if (wallSeg.wallpaper != WallpaperStyleKind::CreamPlaster) {
                    baseAtlasId = 26 + (static_cast<int>(wallSeg.wallpaper) - 1);
                }

                gpuAtlasQuads_.push_back(GpuAtlasQuadCmd{
                    baseAtlasId,
                    leftPt.first,
                    leftPt.second - kWallH,
                    rightPt.first - leftPt.first,
                    kWallH,
                    finalTint,
                    true,
                    rightPt.second - leftPt.second,
                    kWallH,
                    leftNdcZ,
                    rightNdcZ
                });

                if (wallSeg.kind == WallSegmentKind::WindowWall || wallSeg.kind == WallSegmentKind::DoorWall) {
                    const int overlayAtlasId = (wallSeg.kind == WallSegmentKind::WindowWall) ? 31 : 32;
                    gpuAtlasQuads_.push_back(GpuAtlasQuadCmd{
                        overlayAtlasId,
                        leftPt.first,
                        leftPt.second - kWallH,
                        rightPt.first - leftPt.first,
                        kWallH,
                        isHovered ? finalTint : ColorRGBA{255, 255, 255, 255},
                        true,
                        rightPt.second - leftPt.second,
                        kWallH,
                        leftNdcZ - 0.0005F,
                        rightNdcZ - 0.0005F
                    });
                }

                // EN: Draw crisp vertical corner/end-cap edge only on exposed ends (not between colinear panels)
                // ES: Dibuja borde vertical nítido solo en extremos o esquinas expuestas (no entre paneles colineales)
                const int maxSpan = isVerticalV ? gridD : gridW;
                const auto neighborAt = [&](const int checkSpan) -> WallSegmentKind {
                    if (checkSpan < 0 || checkSpan >= maxSpan) {
                        return WallSegmentKind::None;
                    }
                    return isVerticalV ? game.GetHomeWallV(edgeIdx, checkSpan).kind
                                       : game.GetHomeWallU(edgeIdx, checkSpan).kind;
                };
                const bool hasPrevColinear = (neighborAt(spanIdx - 1) != WallSegmentKind::None);
                const bool hasNextColinear = (neighborAt(spanIdx + 1) != WallSegmentKind::None);
                constexpr ColorRGBA kExposedEdgeTint{138, 122, 102, 255};
                if (!hasPrevColinear) {
                    gpuAtlasQuads_.push_back(GpuAtlasQuadCmd{
                        isVerticalV ? 25 : 24,
                        pA.first - 0.45F,
                        pA.second - kWallH,
                        0.9F,
                        kWallH,
                        kExposedEdgeTint,
                        true,
                        0.0F,
                        kWallH,
                        ndcZA - 0.0002F,
                        ndcZA - 0.0002F
                    });
                }
                if (!hasNextColinear) {
                    gpuAtlasQuads_.push_back(GpuAtlasQuadCmd{
                        isVerticalV ? 25 : 24,
                        pB.first - 0.45F,
                        pB.second - kWallH,
                        0.9F,
                        kWallH,
                        kExposedEdgeTint,
                        true,
                        0.0F,
                        kWallH,
                        ndcZB - 0.0002F,
                        ndcZB - 0.0002F
                    });
                }
                return false;
            }
        }

        PixelSprites::DrawIsoWallSegment(
            targetCanvas, originX, originY, isVerticalV, edgeIdx, spanIdx,
            wallSeg, isHovered, gridW, gridD);
        const int wallH = (wallSeg.kind == WallSegmentKind::HalfWall) ? kHomeHalfWallHeightPx : kHomeWallHeightPx;
        const PointInt botLeft{originX + botLeftOff.posX, originY + botLeftOff.posY};
        const PointInt botRight{originX + botRightOff.posX, originY + botRightOff.posY};
        const PointInt topLeft{botLeft.posX, botLeft.posY - wallH};
        const PointInt topRight{botRight.posX, botRight.posY - wallH};
        const ColorRGBA activeTint = (wallSeg.customWallpaperSpriteId > 0)
            ? wallSeg.wallpaperTint
            : wallSeg.wallTint;
        const ColorRGBA wallTint{
            static_cast<std::uint8_t>((activeTint.red * (isVerticalV ? 225 : 255)) / 255),
            static_cast<std::uint8_t>((activeTint.green * (isVerticalV ? 225 : 255)) / 255),
            static_cast<std::uint8_t>((activeTint.blue * (isVerticalV ? 232 : 255)) / 255),
            activeTint.alpha
        };
        const int spriteId = (wallSeg.customWallpaperSpriteId > 0)
            ? wallSeg.customWallpaperSpriteId
            : wallSeg.customWallSpriteId;
        if (spriteId > 0) {
            if (const PixelImage* wallImg = game.GetCustomSpriteImage(spriteId)) {
                targetCanvas.BlitTexturedQuad(topLeft, topRight, botRight, botLeft, *wallImg, wallTint);
                return true;
            }
        }
        // EN: Apply Color Swap tint to procedural wall segment bounding box
        // ES: Aplica tinte de Color Swap al segmento de pared procedural
        if (activeTint.red != 255 || activeTint.green != 255 || activeTint.blue != 255) {
            const int minX = std::min(topLeft.posX, topRight.posX);
            const int maxX = std::max(botLeft.posX, botRight.posX);
            const int minY = std::min(topLeft.posY, topRight.posY);
            const int maxY = std::max(botLeft.posY, botRight.posY);
            targetCanvas.ApplyColorTintToRect(
                RectInt{minX, minY, maxX - minX + 1, maxY - minY + 1}, activeTint);
        }
        return true;
    };

    // EN: Draw back perimeter walls (v=0 and u=0) behind rugs, windows, and all furniture
    // ES: Dibuja las paredes traseras (v=0 y u=0) detrás de alfombras, ventanas y muebles
    bool drewBackWallSoftware = false;
    auto prepareBackWallTarget = [&](const HomeWallSegment& wallSeg) -> PixelCanvas& {
        if (!isHiRes) {
            return canvas;
        }
        const bool isGpuPanel = gpuHomeComposite_ &&
                                (wallSeg.kind == WallSegmentKind::SolidWall ||
                                 wallSeg.kind == WallSegmentKind::HalfWall ||
                                 wallSeg.kind == WallSegmentKind::WindowWall ||
                                 wallSeg.kind == WallSegmentKind::DoorWall ||
                                 wallSeg.kind == WallSegmentKind::ArchWall) &&
                                wallSeg.customWallSpriteId == 0 &&
                                wallSeg.customWallpaperSpriteId == 0;
        if (!isGpuPanel && !drewBackWallSoftware) {
            scratchOutlineCanvas_.Clear(ColorRGBA{0, 0, 0, 0});
        }
        return scratchOutlineCanvas_;
    };
    const int backWallOriginX = roomOriginX;
    const int backWallOriginY = roomOriginY;
    for (int spanIdx = 0; spanIdx < gridW; ++spanIdx) {
        const HomeWallSegment wallSeg = game.GetHomeWallU(0, spanIdx);
        const bool hoverBackU = hoveredEdge.isValid && !hoveredEdge.isVerticalV &&
                                hoveredEdge.edgeIndex == 0 && hoveredEdge.spanIndex == spanIdx;
        drewBackWallSoftware |= drawWallWithCustomSprites(
            prepareBackWallTarget(wallSeg), backWallOriginX, backWallOriginY,
            false, 0, spanIdx, wallSeg, hoverBackU);
    }
    for (int spanIdx = 0; spanIdx < gridD; ++spanIdx) {
        const HomeWallSegment wallSeg = game.GetHomeWallV(0, spanIdx);
        const bool hoverBackV = hoveredEdge.isValid && hoveredEdge.isVerticalV &&
                                hoveredEdge.edgeIndex == 0 && hoveredEdge.spanIndex == spanIdx;
        drewBackWallSoftware |= drawWallWithCustomSprites(
            prepareBackWallTarget(wallSeg), backWallOriginX, backWallOriginY,
            true, 0, spanIdx, wallSeg, hoverBackV);
    }
    if (isHiRes && drewBackWallSoftware) {
        blitScratch2x();
    }

    // EN: Build unified topological Painter's Algorithm list mixing furniture, custom sprites, and interior walls
    // ES: Construye lista topológica del algoritmo del pintor mezclando muebles, sprites y paredes interiores
    struct RenderDrawEntry {
        bool isWall{false};
        bool isVerticalV{false};
        int edgeIndex{0};
        int spanIndex{0};
        int objectKind{-1};
        int customSpriteObjectIndex{-1};
        int layerGroup{0};
        int isoDepth{0};
        int uMin{0};
        int uMax{0};
        int vMin{0};
        int vMax{0};
    };

    std::vector<RenderDrawEntry> drawQueue;
    const std::vector<int> sortedKinds = GetSortedVisibleHomeObjects(game, includeShopPreview);
    const auto& customObjects = game.GetCustomSpriteObjects();
    drawQueue.reserve(sortedKinds.size() + customObjects.size() + 32);

    for (const int objectKind : sortedKinds) {
        const HomeObjectPlacement placement = game.GetHomePlacementByIndex(objectKind);
        const HomeFootprint footprint = GetHomeObjectFootprint(objectKind, placement.rotationStep);
        const int depth = 2 * placement.tileU + 2 * placement.tileV +
                          footprint.spanU + footprint.spanV + 4 * placement.layerOffset;
        const int layerGroup = (objectKind == static_cast<int>(HomeItemKind::WovenRug))
            ? 0
            : (objectKind == static_cast<int>(HomeItemKind::NightWindow) ? 1 : 2);
        drawQueue.push_back(RenderDrawEntry{
            false, false, 0, 0, objectKind, -1, layerGroup, depth,
            placement.tileU, placement.tileU + footprint.spanU,
            placement.tileV, placement.tileV + footprint.spanV});
    }
    for (std::size_t customIdx = 0; customIdx < customObjects.size(); ++customIdx) {
        const CustomSpriteObjectPlacement& customObj = customObjects[customIdx];
        const int depth = 2 * customObj.tileU + 2 * customObj.tileV + 2 + 4 * customObj.layerOffset;
        drawQueue.push_back(RenderDrawEntry{
            false, false, 0, 0, -1, static_cast<int>(customIdx), 2, depth,
            customObj.tileU, customObj.tileU + 1,
            customObj.tileV, customObj.tileV + 1});
    }

    for (int edgeIdx = 1; edgeIdx <= gridD; ++edgeIdx) {
        for (int spanIdx = 0; spanIdx < gridW; ++spanIdx) {
            const HomeWallSegment wallU = game.GetHomeWallU(edgeIdx, spanIdx);
            if (wallU.kind != WallSegmentKind::None) {
                const int depth = 2 * spanIdx + 2 * edgeIdx + 1;
                drawQueue.push_back(RenderDrawEntry{
                    true, false, edgeIdx, spanIdx, -1, -1, 2, depth,
                    spanIdx, spanIdx + 1, edgeIdx, edgeIdx});
            }
        }
    }
    for (int edgeIdx = 1; edgeIdx <= gridW; ++edgeIdx) {
        for (int spanIdx = 0; spanIdx < gridD; ++spanIdx) {
            const HomeWallSegment wallV = game.GetHomeWallV(edgeIdx, spanIdx);
            if (wallV.kind != WallSegmentKind::None) {
                const int depth = 2 * edgeIdx + 2 * spanIdx + 1;
                drawQueue.push_back(RenderDrawEntry{
                    true, true, edgeIdx, spanIdx, -1, -1, 2, depth,
                    edgeIdx, edgeIdx, spanIdx, spanIdx + 1});
            }
        }
    }

    std::stable_sort(drawQueue.begin(), drawQueue.end(),
                     [](const RenderDrawEntry& lhs, const RenderDrawEntry& rhs) {
                         if (lhs.layerGroup != rhs.layerGroup) {
                             return lhs.layerGroup < rhs.layerGroup;
                         }
                         if (lhs.isoDepth != rhs.isoDepth) {
                             return lhs.isoDepth < rhs.isoDepth;
                         }
                         return lhs.isWall && !rhs.isWall;
                     });

    // EN: Topological occlusion pass (Kahn's algorithm) resolving 2D isometric separating axes
    // ES: Pasada topológica de oclusión (algoritmo de Kahn) resolviendo ejes separadores isométricos 2D
    const std::size_t entryCount = drawQueue.size();
    if (entryCount > 1U) {
        auto isStrictlyBehind = [](const RenderDrawEntry& behind, const RenderDrawEntry& front) noexcept -> bool {
            if (behind.layerGroup != front.layerGroup) {
                return behind.layerGroup < front.layerGroup;
            }
            const bool overlapU = (behind.uMin < front.uMax) && (front.uMin < behind.uMax);
            const bool overlapV = (behind.vMin < front.vMax) && (front.vMin < behind.vMax);
            // EN: Resolve 2D separating axes, including zero-thickness U/V walls meeting at corners
            // ES: Resuelve ejes separadores 2D, incluyendo paredes U/V de grosor cero en esquinas
            if (behind.uMax <= front.uMin && (overlapV || behind.vMax <= front.vMin)) {
                if (!(behind.uMax == front.uMin && behind.uMin == front.uMax && front.uMin == front.uMax)) {
                    return true;
                }
            }
            if (behind.vMax <= front.vMin && (overlapU || behind.uMax <= front.uMin)) {
                if (!(behind.vMax == front.vMin && behind.vMin == front.vMax && front.vMin == front.vMax)) {
                    return true;
                }
            }
            if (behind.isWall && front.isWall && behind.isVerticalV != front.isVerticalV) {
                const bool touchesCorner = (behind.uMax <= front.uMin && behind.vMax <= front.vMin);
                if (touchesCorner) {
                    return true;
                }
            }
            return false;
        };

        topoInDegreeScratch_.assign(entryCount, 0);
        topoEmittedScratch_.assign(entryCount, 0U);
        topoBehindMatrixScratch_.assign(entryCount * entryCount, 0U);
        for (std::size_t i = 0U; i < entryCount; ++i) {
            const std::size_t rowOffset = i * entryCount;
            for (std::size_t j = 0U; j < entryCount; ++j) {
                if (i != j && isStrictlyBehind(drawQueue[i], drawQueue[j])) {
                    topoBehindMatrixScratch_[rowOffset + j] = 1U;
                    ++topoInDegreeScratch_[j];
                }
            }
        }

        std::vector<RenderDrawEntry> topoSorted;
        topoSorted.reserve(entryCount);
        for (std::size_t step = 0U; step < entryCount; ++step) {
            std::size_t pickIdx = entryCount;
            for (std::size_t candidate = 0U; candidate < entryCount; ++candidate) {
                if (topoEmittedScratch_[candidate] == 0U && topoInDegreeScratch_[candidate] == 0) {
                    pickIdx = candidate;
                    break;
                }
            }
            if (pickIdx == entryCount) {
                // Break any cycle deterministically by remaining Painter's depth order
                for (std::size_t candidate = 0U; candidate < entryCount; ++candidate) {
                    if (topoEmittedScratch_[candidate] == 0U) {
                        pickIdx = candidate;
                        break;
                    }
                }
            }
            topoEmittedScratch_[pickIdx] = 1U;
            topoSorted.push_back(drawQueue[pickIdx]);
            const std::size_t rowOffset = pickIdx * entryCount;
            for (std::size_t nextIdx = 0U; nextIdx < entryCount; ++nextIdx) {
                if (topoBehindMatrixScratch_[rowOffset + nextIdx] != 0U) {
                    --topoInDegreeScratch_[nextIdx];
                }
            }
        }
        drawQueue.swap(topoSorted);
    }

    for (const RenderDrawEntry& entry : drawQueue) {
        if (entry.isWall) {
            const HomeWallSegment wallSeg = entry.isVerticalV
                ? game.GetHomeWallV(entry.edgeIndex, entry.spanIndex)
                : game.GetHomeWallU(entry.edgeIndex, entry.spanIndex);
            const bool isHovered = hoveredEdge.isValid &&
                                   hoveredEdge.isVerticalV == entry.isVerticalV &&
                                   hoveredEdge.edgeIndex == entry.edgeIndex &&
                                   hoveredEdge.spanIndex == entry.spanIndex;
            const bool isGpuPanel = isHiRes && gpuHomeComposite_ &&
                                    (wallSeg.kind == WallSegmentKind::SolidWall ||
                                     wallSeg.kind == WallSegmentKind::HalfWall ||
                                     wallSeg.kind == WallSegmentKind::WindowWall ||
                                     wallSeg.kind == WallSegmentKind::DoorWall ||
                                     wallSeg.kind == WallSegmentKind::ArchWall) &&
                                    wallSeg.customWallSpriteId == 0 &&
                                    wallSeg.customWallpaperSpriteId == 0;
            if (isGpuPanel) {
                (void)drawWallWithCustomSprites(scratchOutlineCanvas_, roomOriginX, roomOriginY,
                                                entry.isVerticalV, entry.edgeIndex, entry.spanIndex,
                                                wallSeg, isHovered);
            } else if (isHiRes) {
                scratchOutlineCanvas_.Clear(ColorRGBA{0, 0, 0, 0});
                if (drawWallWithCustomSprites(scratchOutlineCanvas_, roomOriginX, roomOriginY,
                                              entry.isVerticalV, entry.edgeIndex, entry.spanIndex,
                                              wallSeg, isHovered)) {
                    blitScratch2x();
                }
            } else {
                (void)drawWallWithCustomSprites(canvas, roomOriginX, roomOriginY,
                                                entry.isVerticalV, entry.edgeIndex, entry.spanIndex,
                                                wallSeg, isHovered);
            }
        } else if (entry.customSpriteObjectIndex >= 0) {
            const CustomSpriteObjectPlacement& customObj =
                customObjects[static_cast<std::size_t>(entry.customSpriteObjectIndex)];
            if (const PixelImage* customImg = game.GetCustomSpriteImage(customObj.spriteId)) {
                const int hiScale = isHiRes ? 2 : 1;
                const HomeFootprint singleTile{1, 1};
                const PointInt frontCornerPt = IsoFootprintToFrontCorner(
                    customObj.tileU, customObj.tileV, singleTile, gridW, gridD);
                const double tileStepX = kHomeFloorHalfSpanX / static_cast<double>(kHomeGridTiles);
                const float cellSpanW = static_cast<float>(2.0 * tileStepX);
                const float scaledW = std::clamp(
                    (cellSpanW * static_cast<float>(customObj.scalePercent)) / 100.0F, 14.0F, cellSpanW * 1.4F);
                const int destW = std::max(1, static_cast<int>(std::lround(scaledW * static_cast<float>(hiScale))));
                const int destH = std::max(1, (destW * customImg->imageHeight) / std::max(1, customImg->imageWidth));
                const int drawX = roomOriginX * hiScale + frontCornerPt.posX * hiScale - destW / 2;
                const int drawY = roomOriginY * hiScale + frontCornerPt.posY * hiScale - destH;
                canvas.BlitImageScaled(drawX, drawY, destW, destH, *customImg,
                                       (customObj.rotationStep & 1) != 0, customObj.tintColor);
                if (entry.customSpriteObjectIndex == game.GetSelectedCustomObjectIndex()) {
                    canvas.DrawRect(RectInt{drawX - 1, drawY - 1, destW + 2, destH + 2}, kSnesGlobeSpecular);
                }
            }
        } else {
            const int hiScale = isHiRes ? 2 : 1;
            DrawSingleHomeObject(canvas, roomOriginX * hiScale, roomOriginY * hiScale,
                                 game, entry.objectKind, isHiRes, includeShopPreview);
            // EN: Draw contour immediately after its object so foreground objects occlude hidden parts
            // ES: Dibuja el contorno justo tras el objeto para que objetos frontales oculten lo tapado
            if (entry.objectKind == highlightedObjectKind) {
                DrawSelectedObjectContour(canvas, roomOriginX * hiScale, roomOriginY * hiScale,
                                          game, entry.objectKind, isHiRes);
            }
        }
    }
}

void GameRenderer::DrawSelectedObjectContour(PixelCanvas& canvas,
                                             const int roomOriginX,
                                             const int roomOriginY,
                                             const SupportGame& game,
                                             const int objectKind,
                                             const bool useHiRes) const {
    if (objectKind < 0 || static_cast<std::size_t>(objectKind) >= kHomePlacementCount) {
        return;
    }

    // EN: Render only the selected object onto a transparent scratch buffer to extract its exact silhouette
    // ES: Renderiza solo el objeto seleccionado en un lienzo temporal para extraer su silueta exacta
    scratchOutlineCanvas_.Clear(ColorRGBA{0, 0, 0, 0});
    DrawSingleHomeObject(scratchOutlineCanvas_, kHomeStageMarginPx, kHomeStageMarginPx, game, objectKind);

    // EN: Draw a delicate half-alpha white 1px outer contour around every opaque pixel of the silhouette
    // ES: Dibuja un contorno blanco fino semitransparente alrededor de toda la silueta del objeto
    const int scratchWidth = scratchOutlineCanvas_.GetWidth();
    const int scratchHeight = scratchOutlineCanvas_.GetHeight();
    const std::uint8_t* rawRgba = scratchOutlineCanvas_.GetRawRgbaData();
    constexpr ColorRGBA kThinWhiteContour{255, 255, 255, 165};

    auto hasOpaqueAlpha = [&](const int checkX, const int checkY) noexcept -> bool {
        const std::size_t byteIdx = static_cast<std::size_t>((checkY * scratchWidth + checkX) * 4 + 3);
        return rawRgba[byteIdx] > 0;
    };

    const int hiScale = useHiRes ? 2 : 1;
    for (int pyY = 1; pyY < scratchHeight - 1; ++pyY) {
        for (int pyX = 1; pyX < scratchWidth - 1; ++pyX) {
            if (hasOpaqueAlpha(pyX, pyY)) {
                continue;
            }
            if (hasOpaqueAlpha(pyX - 1, pyY) || hasOpaqueAlpha(pyX + 1, pyY) ||
                hasOpaqueAlpha(pyX, pyY - 1) || hasOpaqueAlpha(pyX, pyY + 1)) {
                if (hiScale == 2) {
                    canvas.FillRect(
                        RectInt{roomOriginX + (pyX - kHomeStageMarginPx) * 2,
                                roomOriginY + (pyY - kHomeStageMarginPx) * 2, 2, 2},
                        kThinWhiteContour);
                } else {
                    canvas.PutPixel(roomOriginX + (pyX - kHomeStageMarginPx),
                                    roomOriginY + (pyY - kHomeStageMarginPx), kThinWhiteContour);
                }
            }
        }
    }
}

std::vector<UiHitBox> GameRenderer::Render(PixelCanvas& canvas,
                                           const SupportGame& game,
                                           const PointInt mouseCanvasPos) const {
    std::vector<UiHitBox> hitBoxes;
    const auto& stack = game.GetWindowStack();
    if (stack.empty()) {
        return hitBoxes;
    }

    // EN: Find the bottommost opaque window in the stack so transparent modals composite over it
    // ES: Busca la ventana opaca inferior en la pila para componer modales transparentes encima
    std::size_t startLayerIdx = stack.size() - 1;
    while (startLayerIdx > 0 && stack[startLayerIdx].transparentOverlay) {
        --startLayerIdx;
    }

    auto renderLayerScreen = [&](const GameScreenState screenToRender) {
        switch (screenToRender) {
            case GameScreenState::PressAnyKey:
                RenderPressAnyKey(canvas, game, hitBoxes);
                break;
            case GameScreenState::LanguageSelect:
                RenderLanguageSelect(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::TitleScreen:
                RenderTitleScreen(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::PlayerHome:
            case GameScreenState::CityLocationView:
            case GameScreenState::RoomBuilder:
                RenderPlayerHome(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::CityMap:
                RenderCityMap(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::HomeShop:
                RenderHomeShop(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::SaveSlots:
                RenderSaveSlots(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::NewGameMenu:
                RenderNewGameMenu(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::CreationMode:
                RenderCreationMode(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::OptionsMenu:
                RenderOptionsMenu(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::PcDesktop:
                RenderPcDesktop(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::LoGClockIn:
                RenderLoGClockIn(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::LoGDashboard:
                RenderLoGDashboard(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::FreeModeSetup:
                RenderFreeModeSetup(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::StoryMode:
                RenderStoryMode(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::VisualDialogue:
                RenderVisualDialogue(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::PlayingShift:
                RenderShiftWorkspace(canvas, game, mouseCanvasPos, hitBoxes);
                if (game.GetActiveNavTab() == 0 || game.GetActiveNavTab() == 2) {
                    RenderMetricsOverlay(canvas, game, mouseCanvasPos, hitBoxes);
                } else if (game.GetActiveNavTab() == 3) {
                    DrawSopFlowchartWindow(
                        canvas, game, mouseCanvasPos, hitBoxes,
                        RectInt{kNavSidebarWidth + 8, 22, 522, 286},
                        UiHitTargetKind::NavTab, 1);
                }
                break;
            case GameScreenState::Paused:
            case GameScreenState::ShiftSummary:
            case GameScreenState::WeeklySummary:
                RenderModalOverlay(canvas, game, mouseCanvasPos, hitBoxes);
                break;
        }
    };

    for (std::size_t layerIdx = startLayerIdx; layerIdx < stack.size(); ++layerIdx) {
        if (stack[layerIdx].blocksInputBelow) {
            // EN: Topmost blocking layer clears lower hitBoxes so clicks never bleed through
            // ES: La capa superior bloqueante limpia hitBoxes inferiores para evitar clics fantasmas
            hitBoxes.clear();
        }
        renderLayerScreen(stack[layerIdx].screenState);
    }

    RenderCheatConsoleOverlay(canvas, game);
    return hitBoxes;
}

void GameRenderer::RenderPressAnyKey(PixelCanvas& canvas, const SupportGame& game,
                                     std::vector<UiHitBox>& hitBoxes) const {
    // EN: Starry night gradient background matching the uploaded night sky asset
    // ES: Fondo de noche estrellada usando la imagen subida
    if (pressStartBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, pressStartBgImage_);
    } else if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
    } else {
        canvas.Clear(ColorRGBA{14, 16, 46, 255});
    }

    // EN: Centered SuperSupport pixel logo above the prompt with subtle floating animation
    // ES: Logo centrado de SuperSupport arriba del texto con flotación sutil
    const int bobOffset = (std::fmod(game.GetAnimationClockSeconds(), 1.6F) < 0.8F) ? 0 : 2;
    if (cleanLogoImage_.IsValid()) {
        const int logoX = (kCanvasWidth - cleanLogoImage_.imageWidth) / 2;
        const int logoY = 54 + bobOffset;
        canvas.BlitImage(logoX, logoY, cleanLogoImage_);
    } else {
        PixelSprites::DrawSuperSupportLogo(canvas, kCanvasWidth / 2, 72 + bobOffset,
                                           game.GetAnimationClockSeconds());
    }

    // EN: Centered blinking prompt localized to the language chosen on the first screen
    // ES: Texto centrado parpadeante en el idioma elegido en la primera pantalla
    const bool pulseBright = std::fmod(game.GetAnimationClockSeconds(), 1.2F) < 0.75F;
    const std::string_view promptText = PickLangText(
        game.GetLanguage(), "PRESIONA CUALQUIER TECLA", "PRESS ANY KEY");
    const int textWidth = canvas.MeasureTextWidth(promptText, 1);
    const int textX = (kCanvasWidth - textWidth) / 2;
    const int textY = 258;
    if (pulseBright) {
        canvas.DrawText(textX + 1, textY + 1, promptText, ColorRGBA{15, 10, 34, 220}, 1);
        canvas.DrawText(textX, textY, promptText, ColorRGBA{250, 204, 21, 255}, 1);
    } else {
        canvas.DrawText(textX + 1, textY + 1, promptText, ColorRGBA{15, 10, 34, 180}, 1);
        canvas.DrawText(textX, textY, promptText, ColorRGBA{226, 232, 240, 215}, 1);
    }

    hitBoxes.push_back(UiHitBox{RectInt{0, 0, kCanvasWidth, kCanvasHeight},
                                UiHitTargetKind::DismissPressAnyKey, 0});
}

void GameRenderer::RenderLanguageSelect(PixelCanvas& canvas, const SupportGame& game,
                                        const PointInt mousePos,
                                        std::vector<UiHitBox>& hitBoxes) const {
    // EN: Draw Omega City skyline background with moving vehicles behind language selection
    // ES: Dibuja el fondo de Omega City con vehículos en movimiento detrás del selector de idioma
    if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
        const float clockSec = game.GetAnimationClockSeconds();
        constexpr float kLoopSpan = static_cast<float>(kCanvasWidth + 140);
        struct LaneCarSpec {
            std::size_t spriteIdx;
            bool leftToRight;
            float speedPxPerSec;
            float phaseOffset;
            int wheelBaseY;
        };
        static constexpr std::array<LaneCarSpec, 6> kTraffic = {{
            {0, false, 58.0F,   0.0F, 333},
            {1, false, 72.0F, 360.0F, 333},
            {4, true,  62.0F,  20.0F, 353},
            {3, true,  54.0F, 210.0F, 353},
            {5, true,  68.0F, 410.0F, 353},
            {2, true,  78.0F, 590.0F, 353}
        }};
        for (const LaneCarSpec& car : kTraffic) {
            const PixelImage& carImg = cityCarSprites_[car.spriteIdx];
            if (!carImg.IsValid()) {
                continue;
            }
            const float travel = std::fmod(clockSec * car.speedPxPerSec + car.phaseOffset, kLoopSpan);
            const int carX = car.leftToRight
                ? (static_cast<int>(travel) - 70)
                : (kCanvasWidth + 20 - static_cast<int>(travel));
            const int carY = car.wheelBaseY - carImg.imageHeight;
            canvas.BlitImage(carX, carY, carImg);
        }
    } else {
        PixelSprites::DrawTitleBackdropScene(canvas, game.GetAnimationClockSeconds());
    }

    // EN: Only the two flags centered in the middle of the screen (no game logo)
    // ES: Solo las dos banderas centradas en el medio de la pantalla (sin el logo del juego)
    struct LanguageOption {
        std::string_view title;
        GameLanguage language;
    };
    static constexpr std::array<LanguageOption, 2> kLangOptions = {{
        {"ENGLISH", GameLanguage::English},
        {"ESPAÑOL", GameLanguage::Spanish}
    }};

    constexpr int kBtnW = 140;
    constexpr int kBtnH = 74;
    constexpr int kBtnGap = 36;
    constexpr int kTotalW = 2 * kBtnW + kBtnGap;
    constexpr int kStartX = (kCanvasWidth - kTotalW) / 2;
    constexpr int kBtnY = (kCanvasHeight - kBtnH) / 2;

    // EN: Ping-pong 4-step sequence (0 -> 1 -> 2 -> 1) for fluid waving when hovered
    // ES: Secuencia ping-pong de 4 pasos (0 -> 1 -> 2 -> 1) para ondeo fluido al pasar el cursor
    static constexpr std::array<std::size_t, 4> kFlagWaveCycle = {0, 1, 2, 1};
    const int waveStep = static_cast<int>(game.GetAnimationClockSeconds() * 6.0F) % 4;
    const std::size_t activeWaveFrame = kFlagWaveCycle[static_cast<std::size_t>(waveStep)];

    for (std::size_t idx = 0; idx < kLangOptions.size(); ++idx) {
        const LanguageOption& opt = kLangOptions[idx];
        const RectInt btnRect{kStartX + static_cast<int>(idx) * (kBtnW + kBtnGap), kBtnY, kBtnW, kBtnH};
        const bool isHovered = btnRect.Contains(mousePos.posX, mousePos.posY);

        const auto& flagFrames = (opt.language == GameLanguage::English) ? flagEnFrames_ : flagEsFrames_;
        const PixelImage& flagImg = flagFrames[isHovered ? activeWaveFrame : 0];
        if (flagImg.IsValid()) {
            const int flagX = btnRect.posX + (btnRect.width - flagImg.imageWidth) / 2;
            const int flagY = btnRect.posY + 4;
            canvas.BlitImage(flagX, flagY, flagImg);
        }

        const int titleW = canvas.MeasureTextWidth(opt.title, 1);
        const int labelX = btnRect.posX + (btnRect.width - titleW) / 2;
        const int labelY = btnRect.posY + 58;
        canvas.DrawText(labelX + 1, labelY + 1, opt.title, ColorRGBA{15, 10, 34, 235}, 1);
        canvas.DrawText(labelX, labelY, opt.title,
                        isHovered ? kYellowWidget : ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{btnRect, UiHitTargetKind::SelectLanguageBtn,
                                    static_cast<int>(opt.language)});
    }
}

void GameRenderer::RenderTitleScreen(PixelCanvas& canvas, const SupportGame& game,
                                     const PointInt mousePos,
                                     std::vector<UiHitBox>& hitBoxes) const {
    // EN: Draw Omega City skyline background and animate vehicles along its two road lanes
    // ES: Dibuja el fondo de Omega City y anima los vehículos circulando por sus dos carriles
    if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
        const float clockSec = game.GetAnimationClockSeconds();
        constexpr float kLoopSpan = static_cast<float>(kCanvasWidth + 140);

        struct LaneCarSpec {
            std::size_t spriteIdx;
            bool leftToRight;
            float speedPxPerSec;
            float phaseOffset;
            int wheelBaseY;
        };
        static constexpr std::array<LaneCarSpec, 6> kTraffic = {{
            {0, false, 58.0F,   0.0F, 333}, // Red car (upper lane, right-to-left)
            {1, false, 72.0F, 360.0F, 333}, // Police (upper lane, right-to-left)
            {4, true,  62.0F,  20.0F, 353}, // Taxi (lower lane, left-to-right)
            {3, true,  54.0F, 210.0F, 353}, // Ambulance (lower lane, left-to-right)
            {5, true,  68.0F, 410.0F, 353}, // Green car (lower lane, left-to-right)
            {2, true,  78.0F, 590.0F, 353}  // Police (lower lane, left-to-right)
        }};

        for (const LaneCarSpec& car : kTraffic) {
            const PixelImage& carImg = cityCarSprites_[car.spriteIdx];
            if (!carImg.IsValid()) {
                continue;
            }
            const float travel = std::fmod(clockSec * car.speedPxPerSec + car.phaseOffset, kLoopSpan);
            const int carX = car.leftToRight
                ? (static_cast<int>(travel) - 70)
                : (kCanvasWidth + 20 - static_cast<int>(travel));
            const int carY = car.wheelBaseY - carImg.imageHeight;
            canvas.BlitImage(carX, carY, carImg);
        }
    } else {
        PixelSprites::DrawTitleBackdropScene(canvas, game.GetAnimationClockSeconds());
    }

    constexpr int kMenuBaseX = 28;
    constexpr int kMenuBaseY = 66;
    constexpr int kCollapsedW = 172;
    constexpr int kExpandedW = 256;
    constexpr int kBtnH = 31;
    constexpr int kBtnGap = 6;
    constexpr int kMenuTotalH = 6 * kBtnH + 5 * kBtnGap;
    constexpr int kMenuCenterY = kMenuBaseY + kMenuTotalH / 2;

    // EN: Floating transparent SuperSupport logo to the right of options, vertically centered with them
    // ES: Logo flotante de SuperSupport a la derecha de las opciones, centrado en su mismo eje Y
    if (cleanLogoImage_.IsValid()) {
        canvas.BlitImage(356, kMenuCenterY - cleanLogoImage_.imageHeight / 2, cleanLogoImage_);
    } else if (logoImage_.IsValid()) {
        canvas.BlitImage(356, kMenuCenterY - logoImage_.imageHeight / 2, logoImage_);
    } else {
        PixelSprites::DrawSuperSupportLogo(canvas, 460, kMenuCenterY - 40, game.GetAnimationClockSeconds());
    }

    // EN: Left-aligned menu options styled with the SNES pixel-art blue-globe texture from the logo
    // ES: Opciones de menú con textura pixel-art tipo SNES del globo azul del logo
    struct TitleMenuOption {
        std::string_view spanishTitle;
        std::string_view englishTitle;
        std::string_view spanishSubtitle;
        std::string_view englishSubtitle;
        UiHitTargetKind targetKind;
    };
    static constexpr std::array<TitleMenuOption, 6> kMenuOptions = {{
        {"NUEVA PARTIDA",  "NEW GAME",       "Modo Libre o Modo Historia",     "Free Mode or Story Mode",      UiHitTargetKind::OpenNewGameMenu},
        {"CARGAR PARTIDA", "LOAD GAME",      "Elige entre tus snapshots",      "Choose from your snapshots",   UiHitTargetKind::OpenSaveSlots},
        {"CONSTRUCTOR",    "BUILDER",        "Crear lugares, parques y salas", "Build places, parks & rooms",  UiHitTargetKind::OpenRoomBuilder},
        {"MODO CREACIÓN",  "CREATION MODE",  "Mi Casa, Tienda y escenarios",   "Home, Shop and scenarios",     UiHitTargetKind::OpenCreationMode},
        {"OPCIONES",       "OPTIONS",        "Audio y ajustes del sistema",    "Audio and system settings",    UiHitTargetKind::OpenOptionsMenu},
        {"SALIR",          "QUIT",           "Cerrar SuperSupport",            "Close SuperSupport",           UiHitTargetKind::QuitGameBtn}
    }};

    const GameLanguage lang = game.GetLanguage();

    for (std::size_t idx = 0; idx < kMenuOptions.size(); ++idx) {
        const TitleMenuOption& opt = kMenuOptions[idx];
        const std::string_view titleText = PickLangText(lang, opt.spanishTitle, opt.englishTitle);
        const std::string_view subText = PickLangText(lang, opt.spanishSubtitle, opt.englishSubtitle);
        const int btnY = kMenuBaseY + static_cast<int>(idx) * (kBtnH + kBtnGap);
        const RectInt collapsedRect{kMenuBaseX, btnY, kCollapsedW, kBtnH};
        const RectInt expandedRect{kMenuBaseX, btnY, kExpandedW, kBtnH};
        const bool isHovered = expandedRect.Contains(mousePos.posX, mousePos.posY);
        const RectInt drawRect = isHovered ? expandedRect : collapsedRect;

        DrawSnesGlobePanel(canvas, drawRect, isHovered);

        constexpr int kCapHeight = 8;
        constexpr int kSubGap = 3;
        const int titleW = canvas.MeasureTextWidth(titleText, 1);
        const int titleX = drawRect.posX + (drawRect.width - titleW) / 2;
        if (isHovered) {
            constexpr int kHoverBlockH = kCapHeight * 2 + kSubGap;
            const int blockTopY = drawRect.posY + (drawRect.height - kHoverBlockH) / 2;
            const int subW = canvas.MeasureTextWidth(subText, 1);
            const int subX = drawRect.posX + (drawRect.width - subW) / 2;
            DrawSnesShadowText(canvas, titleX, blockTopY, titleText, ColorRGBA{255, 255, 255, 255});
            DrawSnesShadowText(canvas, subX, blockTopY + kCapHeight + kSubGap, subText, ColorRGBA{226, 244, 255, 255});
        } else {
            const int singleLineY = drawRect.posY + (drawRect.height - kCapHeight) / 2;
            DrawSnesShadowText(canvas, titleX, singleLineY, titleText, ColorRGBA{255, 255, 255, 255});
        }
        hitBoxes.push_back(UiHitBox{drawRect, opt.targetKind, 0});
    }
}

void GameRenderer::RenderFreeModeSetup(PixelCanvas& canvas, const SupportGame& game,
                                       const PointInt mousePos,
                                       std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    const GameLanguage lang = game.GetLanguage();
    DrawSnesHeaderBar(
        canvas,
        PickLangText(lang, "MODO LIBRE - CREA TU PERSONAJE Y REGLAS", "FREE MODE - CREATE CHARACTER & RULES"),
        PickLangText(lang, "Personaliza tu agente, servicio y parámetros de la partida.",
                     "Customize your agent, service vertical and match parameters."),
        mousePos, hitBoxes, UiHitTargetKind::BackToTitle, lang);

    const FreeModeSettings& cfg = game.GetFreeSettings();

    // EN: Left Column - Hi-Bit Character Creator & Service Vertical Selection
    // ES: Columna Izquierda - Creador de Personaje Hi-Bit y Selección de Servicio
    const RectInt leftCard{20, 58, 290, 246};
    canvas.FillRoundedRect(leftCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(leftCard, ColorRGBA{51, 65, 85, 255});
    canvas.DrawText(32, 66,
                    PickLangText(lang, "1. CREADOR DE PERSONAJE", "1. CHARACTER CREATOR"),
                    ColorRGBA{56, 189, 248, 255}, 1);

    // Live character preview pedestal
    const RectInt previewBox{30, 82, 66, 92};
    canvas.FillRoundedRect(previewBox, ColorRGBA{15, 23, 42, 255});
    canvas.DrawRoundedRect(previewBox, GetVerticalAccentColor(cfg.vertical));
    PixelSprites::DrawCustomCharacter(
        canvas, previewBox.posX + 33, previewBox.posY + 84,
        cfg.characterAppearance, 2, game.GetAnimationClockSeconds());

    const RectInt addHomeBtn{30, 178, 66, 20};
    canvas.FillRoundedRect(addHomeBtn, cfg.addCharacterToHome ? kGreenOnline : ColorRGBA{51, 65, 85, 255});
    canvas.DrawRoundedRect(addHomeBtn, cfg.addCharacterToHome ? ColorRGBA{134, 239, 172, 255} : kBorderGray);
    canvas.DrawText(addHomeBtn.posX + 5, addHomeBtn.posY + 6,
                    cfg.addCharacterToHome
                        ? PickLangText(lang, "En Casa:SI", "In Home:ON")
                        : PickLangText(lang, "En Casa:NO", "In Home:OFF"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{addHomeBtn, UiHitTargetKind::FreeToggleAddToHome, 0});

    static constexpr std::array<std::string_view, 3> kGenderEs = {"Masc", "Fem", "Neut"};
    static constexpr std::array<std::string_view, 3> kGenderEn = {"Male", "Fem", "Neut"};
    static constexpr std::array<std::string_view, 3> kShapeEs = {"Normal", "Atlet", "Robust"};
    static constexpr std::array<std::string_view, 3> kShapeEn = {"Normal", "Athlet", "Sturdy"};
    static constexpr std::array<std::string_view, 5> kHairEs = {"Corto", "Largo", "Rulos", "Cola", "Rapad"};
    static constexpr std::array<std::string_view, 5> kHairEn = {"Short", "Long", "Curly", "Pony", "Buzz"};
    static constexpr std::array<std::string_view, 4> kOutfitEs = {"Camisa", "Hoodie", "Blazer", "Chalec"};
    static constexpr std::array<std::string_view, 4> kOutfitEn = {"Shirt", "Hoodie", "Blazer", "Vest"};
    static constexpr std::array<std::string_view, 6> kColorEs = {"Neg/Az", "Cast/R", "Rub/Ve", "Roj/Vi", "Az/Nar", "Bla/Gr"};
    static constexpr std::array<std::string_view, 6> kColorEn = {"Blk/Bl", "Brn/Rd", "Bld/Gn", "Red/Vl", "Blu/Or", "Wht/Gy"};

    auto drawCharBtn = [&](const int bx, const int by, const int bw, const std::string& label,
                           const UiHitTargetKind target) {
        const RectInt btn{bx, by, bw, 18};
        canvas.FillRoundedRect(btn, btn.Contains(mousePos.posX, mousePos.posY) ? kNavyLight : ColorRGBA{15, 23, 42, 255});
        canvas.DrawRoundedRect(btn, ColorRGBA{71, 85, 105, 255});
        canvas.DrawText(btn.posX + 5, btn.posY + 5, label, ColorRGBA{248, 250, 252, 255}, 1);
        hitBoxes.push_back(UiHitBox{btn, target, 0});
    };

    const CharacterAppearance& app = cfg.characterAppearance;
    drawCharBtn(102, 82, 198, std::string(PickLangText(lang, "Nombre: ", "Name: ")) + cfg.agentName,
                UiHitTargetKind::FreeCycleName);
    drawCharBtn(102, 103, 96,
                std::string(PickLangText(lang, "Sexo: ", "Sex: ")) +
                    std::string((lang == GameLanguage::English ? kGenderEn : kGenderEs)[static_cast<std::size_t>(app.gender % 3)]),
                UiHitTargetKind::FreeCycleGender);
    drawCharBtn(204, 103, 96,
                std::string(PickLangText(lang, "Forma: ", "Body: ")) +
                    std::string((lang == GameLanguage::English ? kShapeEn : kShapeEs)[static_cast<std::size_t>(app.bodyShape % 3)]),
                UiHitTargetKind::FreeCycleBodyShape);
    drawCharBtn(102, 124, 96,
                std::string(PickLangText(lang, "Piel: #", "Skin: #")) + std::to_string(app.skinTone + 1),
                UiHitTargetKind::FreeCycleSkinTone);
    drawCharBtn(204, 124, 96,
                std::string(PickLangText(lang, "Pelo: ", "Hair: ")) +
                    std::string((lang == GameLanguage::English ? kHairEn : kHairEs)[static_cast<std::size_t>(app.hairStyle % 5)]),
                UiHitTargetKind::FreeCycleHairStyle);
    drawCharBtn(102, 145, 96,
                std::string(PickLangText(lang, "C.Pelo: ", "H.Col: ")) +
                    std::string((lang == GameLanguage::English ? kColorEn : kColorEs)[static_cast<std::size_t>(app.hairColor % 6)]),
                UiHitTargetKind::FreeCycleHairColor);
    drawCharBtn(204, 145, 96,
                std::string(PickLangText(lang, "Ropa: ", "Top: ")) +
                    std::string((lang == GameLanguage::English ? kOutfitEn : kOutfitEs)[static_cast<std::size_t>(app.outfitStyle % 4)]),
                UiHitTargetKind::FreeCycleOutfitStyle);
    drawCharBtn(102, 166, 96,
                std::string(PickLangText(lang, "C.Ropa: #", "T.Col: #")) + std::to_string(app.outfitColor + 1),
                UiHitTargetKind::FreeCycleOutfitColor);
    drawCharBtn(204, 166, 96,
                std::string(PickLangText(lang, "Pantalon: #", "Pants: #")) + std::to_string(app.pantsColor + 1),
                UiHitTargetKind::FreeCyclePantsColor);

    canvas.DrawText(32, 204, PickLangText(lang, "Centro de Soporte:", "Support Center:"),
                    ColorRGBA{148, 163, 184, 255}, 1);
    constexpr std::array<ServiceVertical, 4> kVerticals = {
        ServiceVertical::DeliveryCare, ServiceVertical::AmbulanceEms,
        ServiceVertical::Emergency911, ServiceVertical::RideHailingBolt
    };
    for (std::size_t idx = 0; idx < kVerticals.size(); ++idx) {
        const ServiceVertical vert = kVerticals[idx];
        const int col = static_cast<int>(idx % 2);
        const int row = static_cast<int>(idx / 2);
        const RectInt vBtn{32 + col * 134, 218 + row * 34, 128, 28};
        const bool selected = (cfg.vertical == vert);
        const ColorRGBA accent = GetVerticalAccentColor(vert);
        canvas.FillRoundedRect(vBtn, selected ? accent : ColorRGBA{15, 23, 42, 255});
        canvas.DrawRoundedRect(vBtn, selected ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{51, 65, 85, 255});
        const PixelImage& btnLogo20 = GetCompanyLogo20(vert);
        if (btnLogo20.IsValid()) {
            canvas.BlitImage(vBtn.posX + 5, vBtn.posY + 4, btnLogo20);
        }
        canvas.DrawText(vBtn.posX + 29, vBtn.posY + 10, GetVerticalTitle(vert),
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{vBtn, UiHitTargetKind::FreeSelectVertical, static_cast<int>(vert)});
    }

    // EN: Right Column - Modifiable Game Options
    // ES: Columna Derecha - Opciones de Juego Modificables
    const RectInt rightCard{324, 58, 296, 246};
    canvas.FillRoundedRect(rightCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(rightCard, ColorRGBA{51, 65, 85, 255});
    canvas.DrawText(336, 68, PickLangText(lang, "2. OPCIONES MODIFICABLES", "2. MATCH SETTINGS"),
                    ColorRGBA{250, 204, 21, 255}, 1);

    auto drawOptionRow = [&](const int rowY, const std::string& label, const std::string& value,
                             const UiHitTargetKind target) {
        const RectInt rowBtn{336, rowY, 272, 28};
        const bool hovered = rowBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(rowBtn, hovered ? kNavyLight : ColorRGBA{15, 23, 42, 255});
        canvas.DrawRoundedRect(rowBtn, hovered ? kActiveBlueHover : ColorRGBA{51, 65, 85, 255});
        canvas.DrawText(rowBtn.posX + 10, rowBtn.posY + 10, label, ColorRGBA{203, 213, 225, 255}, 1);
        const int valWidth = canvas.MeasureTextWidth(value);
        canvas.DrawText(rowBtn.posX + rowBtn.width - valWidth - 10, rowBtn.posY + 10,
                        value, ColorRGBA{56, 189, 248, 255}, 1);
        hitBoxes.push_back(UiHitBox{rowBtn, target, 0});
    };

    const std::string demandVal = (cfg.demandMode == 4)
        ? std::string(PickLangText(lang, "DINÁMICA", "DYNAMIC"))
        : std::string(GetDemandLabel(static_cast<DemandLevel>(cfg.demandMode)));
    drawOptionRow(88, std::string(PickLangText(lang, "Demanda:", "Demand:")), demandVal,
                  UiHitTargetKind::FreeCycleDemand);
    drawOptionRow(124, std::string(PickLangText(lang, "Máx. Chats Simultáneos:", "Max Concurrent Chats:")),
                  std::to_string(cfg.maxConcurrentChats), UiHitTargetKind::FreeCycleMaxChats);
    drawOptionRow(160, std::string(PickLangText(lang, "Duración por Día:", "Shift Duration:")),
                  std::to_string(cfg.shiftMinutes) + " min", UiHitTargetKind::FreeCycleShiftMinutes);
    drawOptionRow(196, std::string(PickLangText(lang, "Temporizador SLA Chat:", "Chat SLA Timer:")),
                  std::to_string(cfg.ticketSlaMinutes) + " min", UiHitTargetKind::FreeCycleSlaMinutes);
    drawOptionRow(232, std::string(PickLangText(lang, "Días de Trabajo:", "Work Days:")),
                  std::to_string(cfg.workDays) + std::string(PickLangText(lang, " días", " days")),
                  UiHitTargetKind::FreeCycleWorkDays);

    // EN: Start Free Mode Game button
    // ES: Botón para iniciar la partida en Modo Libre
    const RectInt startBtn{180, 314, 280, 32};
    canvas.FillRoundedRect(startBtn, startBtn.Contains(mousePos.posX, mousePos.posY) ? kGreenOnline : kActiveBlue);
    canvas.DrawRoundedRect(startBtn, ColorRGBA{255, 255, 255, 255});
    canvas.DrawText(startBtn.posX + 68, startBtn.posY + 12,
                    PickLangText(lang, "COMENZAR PARTIDA", "START MATCH"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{startBtn, UiHitTargetKind::FreeStartGame, 0});
}

void GameRenderer::RenderStoryMode(PixelCanvas& canvas, const SupportGame& game,
                                   const PointInt mousePos,
                                   std::vector<UiHitBox>& hitBoxes) const {
    if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
        PixelSprites::DrawTitleCityForeground(canvas, game.GetAnimationClockSeconds());
    } else {
        PixelSprites::DrawTitleBackdropScene(canvas, game.GetAnimationClockSeconds());
    }
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, ColorRGBA{10, 15, 36, 150});

    const GameLanguage lang = game.GetLanguage();
    DrawSnesHeaderBar(
        canvas,
        PickLangText(lang, "MODO HISTORIA - ELIGE TU PERSONAJE", "STORY MODE - CHOOSE YOUR CHARACTER"),
        PickLangText(lang, "Cada protagonista tiene su propia historia y motivación para trabajar.",
                     "Each protagonist has their own backstory and motivation to work."),
        mousePos, hitBoxes, UiHitTargetKind::BackToTitle, lang);

    struct StoryCharCard {
        StoryCharacter character;
        ServiceVertical vertical;
        std::string_view name;
        std::string_view roleTag;
        std::string_view startingMoneyLabel;
        std::string_view spanishMotivation;
        std::string_view englishMotivation;
    };

    constexpr std::array<StoryCharCard, 3> kCharacters = {{
        {StoryCharacter::Laura, ServiceVertical::AmbulanceEms, "LAURA", "HealthHere", "$200",
         "Ex-enfermera de guardia. Busca estabilidad sin perder su vocación por salvar vidas.",
         "Former ER nurse. Seeks stability without losing her calling to save lives."},
        {StoryCharacter::Kevin, ServiceVertical::DeliveryCare, "KEVIN", "FoodNow", "$150",
         "Estudiante de sistemas. Trabaja turnos largos para pagar su carrera y ayudar en casa.",
         "CS student. Works long shifts to pay tuition and support his family at home."},
        {StoryCharacter::Sergi, ServiceVertical::Emergency911, "SERGI", "GuardNow", "$1000",
         "Veterano de seguridad privada. Conoce cada avenida y mantiene la calma bajo presión.",
         "Private security veteran. Knows every avenue and stays calm under pressure."}
    }};

    const int cardWidth = 182;
    const int cardHeight = 276;
    const int cardGap = 18;
    const int totalWidth = cardWidth * 3 + cardGap * 2;
    const int startX = (kCanvasWidth - totalWidth) / 2;
    const int startY = 62;

    for (std::size_t idx = 0; idx < kCharacters.size(); ++idx) {
        const auto& ch = kCharacters[idx];
        const RectInt cardRect{startX + static_cast<int>(idx) * (cardWidth + cardGap),
                               startY, cardWidth, cardHeight};
        const bool isHovered = cardRect.Contains(mousePos.posX, mousePos.posY);
        const ColorRGBA accent = GetVerticalAccentColor(ch.vertical);

        canvas.FillRoundedRect(cardRect, isHovered ? ColorRGBA{26, 38, 70, 245} : ColorRGBA{16, 24, 48, 235});
        canvas.DrawRoundedRect(cardRect, isHovered ? accent : ColorRGBA{71, 85, 105, 255});
        canvas.FillRect(RectInt{cardRect.posX + 1, cardRect.posY + 1, cardRect.width - 2, 4}, accent);
        const PixelImage& cardLogo20 = GetCompanyLogo20(ch.vertical);
        if (cardLogo20.IsValid()) {
            canvas.BlitImage(cardRect.posX + cardRect.width - 28, cardRect.posY + 10, cardLogo20);
        }

        const int frameWidth = 150;
        const int frameHeight = 114;
        const int portraitBoxX = cardRect.posX + (cardWidth - frameWidth) / 2;
        const int portraitBoxY = cardRect.posY + 10;
        DrawCozyWoodFrame(canvas, RectInt{portraitBoxX, portraitBoxY, frameWidth, frameHeight},
                          ColorRGBA{32, 26, 46, 255});
        if (ch.character == StoryCharacter::Laura && lauraImage_.IsValid()) {
            canvas.BlitImage(portraitBoxX + 3, portraitBoxY + 3, lauraImage_);
        } else if (ch.character == StoryCharacter::Kevin && kevinImage_.IsValid()) {
            canvas.BlitImage(portraitBoxX + 3, portraitBoxY + 3, kevinImage_);
        } else if (ch.character == StoryCharacter::Sergi && sergiImage_.IsValid()) {
            canvas.BlitImage(portraitBoxX + 3, portraitBoxY + 3, sergiImage_);
        } else {
            PixelSprites::DrawStoryPortrait48(canvas, portraitBoxX + (frameWidth - 48) / 2,
                                              portraitBoxY + (frameHeight - 48) / 2, ch.character);
        }

        canvas.DrawText(cardRect.posX + 14, cardRect.posY + 132, ch.name, ColorRGBA{248, 250, 252, 255}, 2);
        canvas.DrawText(cardRect.posX + 14, cardRect.posY + 150, ch.roleTag, accent, 1);
        canvas.DrawText(cardRect.posX + cardWidth - 46, cardRect.posY + 150,
                        ch.startingMoneyLabel, kGreenOnline, 1);
        canvas.DrawWrappedText(cardRect.posX + 14, cardRect.posY + 164, cardWidth - 28,
                               PickLangText(lang, ch.spanishMotivation, ch.englishMotivation),
                               ColorRGBA{203, 213, 225, 255}, 2);

        const RectInt selectBtn{cardRect.posX + 16, cardRect.posY + cardHeight - 32, cardWidth - 32, 22};
        canvas.FillRoundedRect(selectBtn, isHovered ? accent : kActiveBlue);
        canvas.DrawText(selectBtn.posX + 46, selectBtn.posY + 7,
                        PickLangText(lang, "ELEGIR", "SELECT"),
                        ColorRGBA{255, 255, 255, 255}, 1);

        hitBoxes.push_back(UiHitBox{cardRect, UiHitTargetKind::StorySelectCharacter,
                                    static_cast<int>(ch.character)});
    }
}

void GameRenderer::RenderVisualDialogue(PixelCanvas& canvas, const SupportGame& game,
                                        const PointInt mousePos,
                                        std::vector<UiHitBox>& hitBoxes) const {
    const GameLanguage lang = game.GetLanguage();
    const DialogueEngine& engine = game.GetDialogueEngine();
    const DialogueNode* node = engine.GetCurrentNode();

    // EN: Render atmospheric backdrop behind the Visual Novel stage
    // ES: Renderiza el fondo atmosférico detrás de la escena de novela visual
    if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
    } else {
        canvas.Clear(ColorRGBA{18, 22, 42, 255});
    }
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, ColorRGBA{10, 14, 28, 170});

    // EN: Top bar with scene progress and Skip Entire Scene button
    // ES: Barra superior con progreso de la escena y botón para saltar toda la conversación
    const RectInt topBar{8, 4, kCanvasWidth - 16, 32};
    DrawSnesGlobePanel(canvas, topBar, false);
    const std::string progressText =
        std::string(PickLangText(lang, "HISTORIA  •  Diálogo ", "STORY  •  Dialogue ")) +
        std::to_string(engine.GetCurrentNodeNumber()) + "/" +
        std::to_string(engine.GetTotalNodes());
    DrawSnesShadowText(canvas, topBar.posX + 12, topBar.posY + 11, progressText, kYellowWidget);

    const RectInt skipAllBtn{topBar.posX + topBar.width - 104, topBar.posY + 5, 94, 22};
    const bool skipHover = skipAllBtn.Contains(mousePos.posX, mousePos.posY);
    DrawSnesTintedPanel(canvas, skipAllBtn, skipHover ? kRedDanger : kSnesGlobeSlotFill, skipHover);
    const std::string_view skipAllLabel = PickLangText(lang, "SALTAR >>", "SKIP >>");
    const int skipAllW = canvas.MeasureTextWidth(skipAllLabel, 1);
    DrawSnesShadowText(canvas, skipAllBtn.posX + (skipAllBtn.width - skipAllW) / 2, skipAllBtn.posY + 7,
                       skipAllLabel, ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{skipAllBtn, UiHitTargetKind::DialogueSkipAllBtn, 0});

    if (node == nullptr) {
        return;
    }

    // EN: Draw Hi-Bit Visual Novel portraits on left (Player) and right (Team Leader / NPC)
    // ES: Dibuja los retratos Hi-Bit a la izquierda (Jugador) y derecha (Team Leader / NPC)
    const bool playerSpeaking = node->isPlayerSpeaking;
    const int portraitBottomY = 232;
    PixelSprites::DrawDialoguePortrait(
        canvas, 118, portraitBottomY, true,
        game.GetActiveCharacterAppearance(),
        game.GetAssignedTeamLeader().leaderIndex,
        playerSpeaking ? node->speakerMood : DialogueSpeakerMood::Neutral,
        playerSpeaking, game.GetAnimationClockSeconds());
    PixelSprites::DrawDialoguePortrait(
        canvas, kCanvasWidth - 118, portraitBottomY, false,
        game.GetActiveCharacterAppearance(),
        game.GetAssignedTeamLeader().leaderIndex,
        !playerSpeaking ? node->speakerMood : DialogueSpeakerMood::Neutral,
        !playerSpeaking, game.GetAnimationClockSeconds());

    // EN: If the current node has reply choices and text is revealed, show interactive reply buttons
    // ES: Si el nodo actual tiene opciones de respuesta y el texto terminó, muestra los botones de respuesta
    const bool lineComplete = engine.IsCurrentLineFullyRevealed(lang);
    const bool hasChoices = !node->choices.empty();
    if (hasChoices && lineComplete) {
        const int choiceCount = static_cast<int>(node->choices.size());
        constexpr int kChoiceW = 360;
        constexpr int kChoiceH = 24;
        constexpr int kChoiceGap = 5;
        const int startChoiceY = 224 - choiceCount * (kChoiceH + kChoiceGap);
        const int choiceX = (kCanvasWidth - kChoiceW) / 2;

        for (int idx = 0; idx < choiceCount; ++idx) {
            const auto& opt = node->choices[static_cast<std::size_t>(idx)];
            const RectInt choiceRect{choiceX, startChoiceY + idx * (kChoiceH + kChoiceGap), kChoiceW, kChoiceH};
            const bool cHover = choiceRect.Contains(mousePos.posX, mousePos.posY);
            canvas.FillRoundedRect(choiceRect, cHover ? kActiveBlue : ColorRGBA{15, 23, 42, 235});
            canvas.DrawRoundedRect(choiceRect, cHover ? kYellowWidget : kSkyPillBorder);

            std::string choiceLabel = "[" + std::to_string(idx + 1) + "] " +
                std::string(PickLangText(lang, opt.textEs, opt.textEn));
            if (opt.moneyReward > 0) {
                choiceLabel += " (+$" + std::to_string(opt.moneyReward) + ")";
            }
            canvas.DrawText(choiceRect.posX + 10, choiceRect.posY + 8,
                            TruncateLabel(choiceLabel, 54),
                            ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{choiceRect, UiHitTargetKind::DialogueSelectChoice, idx});
        }
    }

    // EN: Visual Novel bottom dialogue box with speaker nameplate and Skip/Next button
    // ES: Caja inferior de diálogo estilo novela visual con etiqueta de hablante y botón Saltar/Siguiente
    const RectInt dialogBox{18, 232, kCanvasWidth - 36, 114};
    canvas.FillRoundedRect(dialogBox, ColorRGBA{15, 23, 42, 242});
    canvas.DrawRoundedRect(dialogBox, kYellowWidget);
    canvas.DrawRoundedRect(RectInt{dialogBox.posX + 2, dialogBox.posY + 2,
                                   dialogBox.width - 4, dialogBox.height - 4},
                           ColorRGBA{56, 189, 248, 120});

    // Speaker nameplate
    const std::string speakerBanner = node->speakerName + "  •  " +
        std::string(PickLangText(lang, node->roleEs, node->roleEn));
    const int nameW = std::max(140, canvas.MeasureTextWidth(speakerBanner, 1) + 24);
    const RectInt namePlate{dialogBox.posX + 14, dialogBox.posY - 12, nameW, 20};
    canvas.FillRoundedRect(namePlate, playerSpeaking ? kActiveBlue : ColorRGBA{180, 83, 9, 255});
    canvas.DrawRoundedRect(namePlate, kYellowWidget);
    canvas.DrawText(namePlate.posX + 12, namePlate.posY + 6, speakerBanner,
                    ColorRGBA{255, 255, 255, 255}, 1);

    // Revealed typewriter text
    const std::string revealedText = engine.GetRevealedText(lang);
    canvas.DrawWrappedText(dialogBox.posX + 16, dialogBox.posY + 18,
                           dialogBox.width - 32, revealedText,
                           ColorRGBA{248, 250, 252, 255}, 3);

    // Bottom-right Advance / Complete Line button
    if (!hasChoices || !lineComplete) {
        const RectInt nextBtn{dialogBox.posX + dialogBox.width - 134,
                              dialogBox.posY + dialogBox.height - 28, 120, 20};
        const bool nextHover = nextBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(nextBtn, nextHover ? kActiveBlueHover : kActiveBlue);
        canvas.DrawRoundedRect(nextBtn, kYellowWidget);
        const std::string_view nextLabel = !lineComplete
            ? PickLangText(lang, "Completar [Esp]", "Finish [Space]")
            : (node->nextNodeIndex < 0
                   ? PickLangText(lang, "Finalizar [Ent]", "Finish [Ent]")
                   : PickLangText(lang, "Siguiente >", "Next >"));
        const int nextW = canvas.MeasureTextWidth(nextLabel, 1);
        canvas.DrawText(nextBtn.posX + (nextBtn.width - nextW) / 2, nextBtn.posY + 6,
                        nextLabel, ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{dialogBox, UiHitTargetKind::DialogueAdvanceBtn, 0});
    } else {
        const std::string_view promptReply = PickLangText(
            lang, "Elige una respuesta arriba (1-3)...", "Choose a reply above (1-3)...");
        canvas.DrawText(dialogBox.posX + 16, dialogBox.posY + dialogBox.height - 20,
                        promptReply, kYellowWidget, 1);
    }
}

void GameRenderer::RenderPlayerHome(PixelCanvas& canvas, const SupportGame& game,
                                    const PointInt mousePos,
                                    std::vector<UiHitBox>& hitBoxes) const {
    const GameLanguage lang = game.GetLanguage();
    canvas.Clear(kChatBg);

    // EN: Deep-navy void checkerboard outside the house matching the SNES blue-globe UI outline
    // ES: Tablero azul marino oscuro fuera de la casa acorde al contorno del globo azul SNES
    constexpr ColorRGBA kSnesVoidBase{15, 23, 42, 255};
    constexpr ColorRGBA kSnesVoidTileA{18, 28, 54, 255};
    constexpr ColorRGBA kSnesVoidTileB{24, 36, 68, 255};

    // EN: Full-screen house stage with transparent-void checkerboard outside the room
    // ES: Escenario de casa a pantalla completa con espacio transparente fuera de la casa
    const RectInt roomPanel{kHomeRoomPanelX, kHomeRoomPanelY, kHomeRoomPanelW, kHomeRoomPanelH};
    if (gpuHomeComposite_) {
        canvas.Clear(ColorRGBA{0, 0, 0, 0});
    } else {
        canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, kSnesVoidBase);
        constexpr int kVoidCellSize = 8;
        for (int cellY = 0; cellY < kCanvasHeight; cellY += kVoidCellSize) {
            const int rowParity = (cellY / kVoidCellSize) & 1;
            for (int cellX = 0; cellX < kCanvasWidth; cellX += kVoidCellSize) {
                const int colParity = (cellX / kVoidCellSize) & 1;
                const ColorRGBA cellColor = ((rowParity ^ colParity) == 0) ? kSnesVoidTileA : kSnesVoidTileB;
                canvas.FillRect(RectInt{cellX, cellY, kVoidCellSize, kVoidCellSize}, cellColor);
            }
        }
    }
    gpuAtlasQuads_.clear();
    // EN: Render the room floor & grid directly at 2x Hi-Res into homeRoomCanvas_ for crisp 1px lines
    // ES: Renderiza el suelo y la grilla directo a 2x Hi-Res en homeRoomCanvas_ para líneas nítidas de 1px
    const float homeZoom = game.GetHomeZoomLevel();
    const int gridW = game.GetHomeGridWidth();
    const int gridD = game.GetHomeGridDepth();
    const int roomOriginX = kHomeStageMarginPx;
    const int roomOriginY = kHomeStageMarginPx;
    const int hiRoomOriginX = roomOriginX * 2;
    const int hiRoomOriginY = roomOriginY * 2;
    homeRoomCanvas_.Clear(ColorRGBA{0, 0, 0, 0});
    // EN: Always render the procedural isometric floor at 2x resolution and use GPU wall panels
    // ES: Renderiza siempre el suelo isométrico procedural a 2x de resolución y usa paneles de pared GPU
    PixelSprites::DrawCustomTileFloorGrid(homeRoomCanvas_, hiRoomOriginX, hiRoomOriginY,
                                          game.GetEquippedFloor(), game.GetHomeTileFloorGrid(),
                                          gridW, gridD, true, 2);

    auto isoVertexHiRes = [&](const int edgeU, const int edgeV) -> PointInt {
        const PointInt offset = IsoGridEdgeToRoomOffset(
            static_cast<double>(edgeU), static_cast<double>(edgeV), gridW, gridD);
        return PointInt{hiRoomOriginX + offset.posX * 2, hiRoomOriginY + offset.posY * 2};
    };

    // EN: Overlay any per-tile custom image sprites & Color Swap tints mapped onto the isometric floor diamonds
    // ES: Superpone sprites personalizados y tintes de Color Swap sobre los rombos isométricos del suelo
    for (int tileU = 0; tileU < gridW; ++tileU) {
        for (int tileV = 0; tileV < gridD; ++tileV) {
            if (game.GetHomeTileFloor(tileU, tileV) == TileFloorKind::EmptyVoid) {
                continue;
            }
            const int tileSpriteId = game.GetHomeCustomTileSprite(tileU, tileV);
            const ColorRGBA tileTint = game.GetHomeTileTint(tileU, tileV);
            const bool hasTint = (tileTint.red != 255 || tileTint.green != 255 || tileTint.blue != 255);
            if (tileSpriteId <= 0 && !hasTint) {
                continue;
            }
            const PointInt pTop = isoVertexHiRes(tileU, tileV);
            const PointInt pRight = isoVertexHiRes(tileU + 1, tileV);
            const PointInt pBot = isoVertexHiRes(tileU + 1, tileV + 1);
            const PointInt pLeft = isoVertexHiRes(tileU, tileV + 1);
            if (tileSpriteId > 0) {
                if (const PixelImage* tileImg = game.GetCustomSpriteImage(tileSpriteId)) {
                    homeRoomCanvas_.BlitTexturedQuad(pTop, pRight, pBot, pLeft, *tileImg, tileTint);
                    continue;
                }
            }
            if (hasTint) {
                const int minX = std::max(0, pLeft.posX);
                const int maxX = std::min(homeRoomCanvas_.GetWidth() - 1, pRight.posX);
                const int minY = std::max(0, pTop.posY);
                const int maxY = std::min(homeRoomCanvas_.GetHeight() - 1, pBot.posY);
                const float halfW = std::max(1.0F, static_cast<float>(pRight.posX - pLeft.posX) * 0.5F);
                const float halfH = std::max(1.0F, static_cast<float>(pBot.posY - pTop.posY) * 0.5F);
                const float centerX = static_cast<float>(pTop.posX);
                const float centerY = static_cast<float>(pLeft.posY);
                for (int py = minY; py <= maxY; ++py) {
                    for (int px = minX; px <= maxX; ++px) {
                        const float normDist = std::abs(static_cast<float>(px) - centerX) / halfW +
                                               std::abs(static_cast<float>(py) - centerY) / halfH;
                        if (normDist <= 1.02F) {
                            homeRoomCanvas_.ApplyColorTintToRect(RectInt{px, py, 1, 1}, tileTint);
                        }
                    }
                }
            }
        }
    }

    const bool editMode = game.IsHomeEditMode();
    const bool buildMode = game.IsHomeBuildMode();
    const int heldObject = game.GetSelectedEditObject();
    if (editMode || buildMode) {
        // EN: Render crisp 2x isometric tile grid on the floor beneath objects and highlight active tile/edge
        // ES: Renderiza la cuadrícula isométrica nítida a 2x sobre el suelo y resalta la celda o borde activo
        if (game.GetScreenState() != GameScreenState::RoomBuilder || game.IsBuilderGridVisible()) {
            // EN: Subtle reference grid across empty cells plus crisp outline over active floor cells
            // ES: Grilla de referencia sutil en celdas vacías y contorno nítido en celdas de piso activas
            for (int lineIdx = 0; lineIdx <= gridW; ++lineIdx) {
                const PointInt uStart = isoVertexHiRes(lineIdx, 0);
                const PointInt uEnd = isoVertexHiRes(lineIdx, gridD);
                homeRoomCanvas_.DrawLine(uStart.posX, uStart.posY, uEnd.posX, uEnd.posY, ColorRGBA{72, 138, 178, 65});
            }
            for (int lineIdx = 0; lineIdx <= gridD; ++lineIdx) {
                const PointInt vStart = isoVertexHiRes(0, lineIdx);
                const PointInt vEnd = isoVertexHiRes(gridW, lineIdx);
                homeRoomCanvas_.DrawLine(vStart.posX, vStart.posY, vEnd.posX, vEnd.posY, ColorRGBA{72, 138, 178, 65});
            }
            for (int tileU = 0; tileU < gridW; ++tileU) {
                for (int tileV = 0; tileV < gridD; ++tileV) {
                    if (game.GetHomeTileFloor(tileU, tileV) == TileFloorKind::EmptyVoid) {
                        continue;
                    }
                    const PointInt pTop = isoVertexHiRes(tileU, tileV);
                    const PointInt pRight = isoVertexHiRes(tileU + 1, tileV);
                    const PointInt pBot = isoVertexHiRes(tileU + 1, tileV + 1);
                    const PointInt pLeft = isoVertexHiRes(tileU, tileV + 1);
                    constexpr ColorRGBA kActiveCellGrid{96, 192, 234, 145};
                    homeRoomCanvas_.DrawLine(pTop.posX, pTop.posY, pRight.posX, pRight.posY, kActiveCellGrid);
                    homeRoomCanvas_.DrawLine(pRight.posX, pRight.posY, pBot.posX, pBot.posY, kActiveCellGrid);
                    homeRoomCanvas_.DrawLine(pBot.posX, pBot.posY, pLeft.posX, pLeft.posY, kActiveCellGrid);
                    homeRoomCanvas_.DrawLine(pLeft.posX, pLeft.posY, pTop.posX, pTop.posY, kActiveCellGrid);
                }
            }
        }
        if (editMode && heldObject >= 0) {
            // EN: Highlight the full multi-tile footprint occupied by the held object
            // ES: Resalta toda la huella de baldosas que ocupa el objeto seleccionado
            const HomeObjectPlacement heldPos = game.GetHomePlacementByIndex(heldObject);
            const HomeFootprint heldFoot = GetHomeObjectFootprint(heldObject, heldPos.rotationStep);
            const PointInt pTop = isoVertexHiRes(heldPos.tileU, heldPos.tileV);
            const PointInt pRight = isoVertexHiRes(heldPos.tileU + heldFoot.spanU, heldPos.tileV);
            const PointInt pBot = isoVertexHiRes(heldPos.tileU + heldFoot.spanU, heldPos.tileV + heldFoot.spanV);
            const PointInt pLeft = isoVertexHiRes(heldPos.tileU, heldPos.tileV + heldFoot.spanV);
            homeRoomCanvas_.DrawLine(pTop.posX, pTop.posY, pRight.posX, pRight.posY, kSnesGlobeSpecular);
            homeRoomCanvas_.DrawLine(pRight.posX, pRight.posY, pBot.posX, pBot.posY, kSnesGlobeSpecular);
            homeRoomCanvas_.DrawLine(pBot.posX, pBot.posY, pLeft.posX, pLeft.posY, kSnesGlobeSpecular);
            homeRoomCanvas_.DrawLine(pLeft.posX, pLeft.posY, pTop.posX, pTop.posY, kSnesGlobeSpecular);
        } else if (buildMode && roomPanel.Contains(mousePos.posX, mousePos.posY)) {
            const bool isTileTargeted =
                (game.GetHomeBuildCategory() == HomeBuildCategory::FloorTiles) ||
                (game.GetHomeBuildCategory() == HomeBuildCategory::CustomSprites &&
                 (game.GetSelectedCustomSpriteTarget() == CustomSpriteApplyTarget::FreeObject ||
                  game.GetSelectedCustomSpriteTarget() == CustomSpriteApplyTarget::FloorTile));
            if (isTileTargeted) {
                const PointInt hoveredTile = game.GetHoveredBuildTile();
                const PointInt pTop = isoVertexHiRes(hoveredTile.posX, hoveredTile.posY);
                const PointInt pRight = isoVertexHiRes(hoveredTile.posX + 1, hoveredTile.posY);
                const PointInt pBot = isoVertexHiRes(hoveredTile.posX + 1, hoveredTile.posY + 1);
                const PointInt pLeft = isoVertexHiRes(hoveredTile.posX, hoveredTile.posY + 1);
                ColorRGBA hoverOutline = kSnesGlobeSpecular;
                if (game.GetHomeBuildCategory() == HomeBuildCategory::FloorTiles) {
                    const TileFloorKind selTile = game.GetSelectedTileFloor();
                    const TileFloorKind curCell = game.GetHomeTileFloor(hoveredTile.posX, hoveredTile.posY);
                    if (selTile == TileFloorKind::InheritGlobal) {
                        hoverOutline = ColorRGBA{74, 222, 128, 255}; // Green: place floor cell
                    } else if (selTile == TileFloorKind::EmptyVoid) {
                        hoverOutline = ColorRGBA{248, 113, 113, 255}; // Red: remove floor cell
                    } else if (curCell == TileFloorKind::EmptyVoid) {
                        hoverOutline = ColorRGBA{239, 68, 68, 200}; // Red warning: needs floor cell first
                    }
                }
                homeRoomCanvas_.DrawLine(pTop.posX, pTop.posY, pRight.posX, pRight.posY, hoverOutline);
                homeRoomCanvas_.DrawLine(pRight.posX, pRight.posY, pBot.posX, pBot.posY, hoverOutline);
                homeRoomCanvas_.DrawLine(pBot.posX, pBot.posY, pLeft.posX, pLeft.posY, hoverOutline);
                homeRoomCanvas_.DrawLine(pLeft.posX, pLeft.posY, pTop.posX, pTop.posY, hoverOutline);
            } else if (game.HasWallDragLine()) {
                // EN: Render live orthogonal wall preview from point A to point B at 2x resolution
                // ES: Renderiza la vista previa ortogonal en vivo desde el punto A al punto B a 2x
                const std::vector<HomeWallEdgeTarget> previewEdges = game.GetWallDragPreviewEdges();
                const int previewWallHeight = ((game.GetSelectedWallTool() == WallSegmentKind::HalfWall)
                    ? kHomeHalfWallHeightPx
                    : kHomeWallHeightPx) * 2;
                const ColorRGBA previewGhostColor = (game.GetSelectedWallTool() == WallSegmentKind::None)
                    ? ColorRGBA{248, 113, 113, 255}
                    : ColorRGBA{56, 189, 248, 255};
                for (const HomeWallEdgeTarget& edge : previewEdges) {
                    const PointInt pStart = edge.isVerticalV
                        ? isoVertexHiRes(edge.edgeIndex, edge.spanIndex)
                        : isoVertexHiRes(edge.spanIndex, edge.edgeIndex);
                    const PointInt pEnd = edge.isVerticalV
                        ? isoVertexHiRes(edge.edgeIndex, edge.spanIndex + 1)
                        : isoVertexHiRes(edge.spanIndex + 1, edge.edgeIndex);
                    homeRoomCanvas_.DrawLine(pStart.posX, pStart.posY, pEnd.posX, pEnd.posY, kYellowWidget);
                    homeRoomCanvas_.DrawLine(pStart.posX, pStart.posY - 1, pEnd.posX, pEnd.posY - 1, kYellowWidget);
                    homeRoomCanvas_.DrawLine(
                        pStart.posX, pStart.posY - previewWallHeight,
                        pEnd.posX, pEnd.posY - previewWallHeight, previewGhostColor);
                    homeRoomCanvas_.DrawLine(
                        pStart.posX, pStart.posY, pStart.posX, pStart.posY - previewWallHeight, previewGhostColor);
                    homeRoomCanvas_.DrawLine(
                        pEnd.posX, pEnd.posY, pEnd.posX, pEnd.posY - previewWallHeight, previewGhostColor);
                    homeRoomCanvas_.FillCircle(pStart.posX, pStart.posY, 3, kYellowWidget);
                    homeRoomCanvas_.FillCircle(pEnd.posX, pEnd.posY, 3, kYellowWidget);
                }
                const PointInt startVertex = game.GetWallDragStartVertex();
                const PointInt endVertex = game.GetWallDragSnappedEndVertex();
                const PointInt startPt = isoVertexHiRes(startVertex.posX, startVertex.posY);
                const PointInt endPt = isoVertexHiRes(endVertex.posX, endVertex.posY);
                homeRoomCanvas_.FillCircle(startPt.posX, startPt.posY, 5, previewGhostColor);
                homeRoomCanvas_.FillCircle(endPt.posX, endPt.posY, 5, kYellowWidget);
            } else if (game.GetHoveredBuildEdge().isValid) {
                const HomeWallEdgeTarget edge = game.GetHoveredBuildEdge();
                const PointInt pStart = edge.isVerticalV
                    ? isoVertexHiRes(edge.edgeIndex, edge.spanIndex)
                    : isoVertexHiRes(edge.spanIndex, edge.edgeIndex);
                const PointInt pEnd = edge.isVerticalV
                    ? isoVertexHiRes(edge.edgeIndex, edge.spanIndex + 1)
                    : isoVertexHiRes(edge.spanIndex + 1, edge.edgeIndex);
                homeRoomCanvas_.DrawLine(pStart.posX, pStart.posY, pEnd.posX, pEnd.posY, kYellowWidget);
                homeRoomCanvas_.DrawLine(pStart.posX, pStart.posY - 1, pEnd.posX, pEnd.posY - 1, kYellowWidget);
                homeRoomCanvas_.FillCircle(pStart.posX, pStart.posY, 3, kYellowWidget);
                homeRoomCanvas_.FillCircle(pEnd.posX, pEnd.posY, 3, kYellowWidget);
            }
        } else if (roomPanel.Contains(mousePos.posX, mousePos.posY)) {
            const int roomShiftX = game.GetHomeRoomStageShiftX();
            const PointInt roomLocalMouse = CanvasToHomeRoomOffset(mousePos.posX, mousePos.posY, homeZoom, roomShiftX);
            const PointInt hoveredTile = RoomOffsetToIsoTile(roomLocalMouse.posX, roomLocalMouse.posY, gridW, gridD);
            const PointInt pTop = isoVertexHiRes(hoveredTile.posX, hoveredTile.posY);
            const PointInt pRight = isoVertexHiRes(hoveredTile.posX + 1, hoveredTile.posY);
            const PointInt pBot = isoVertexHiRes(hoveredTile.posX + 1, hoveredTile.posY + 1);
            const PointInt pLeft = isoVertexHiRes(hoveredTile.posX, hoveredTile.posY + 1);
            const ColorRGBA tileHighlight{125, 211, 252, 220};
            homeRoomCanvas_.DrawLine(pTop.posX, pTop.posY, pRight.posX, pRight.posY, tileHighlight);
            homeRoomCanvas_.DrawLine(pRight.posX, pRight.posY, pBot.posX, pBot.posY, tileHighlight);
            homeRoomCanvas_.DrawLine(pBot.posX, pBot.posY, pLeft.posX, pLeft.posY, tileHighlight);
            homeRoomCanvas_.DrawLine(pLeft.posX, pLeft.posY, pTop.posX, pTop.posY, tileHighlight);
        }
    }

    // EN: Draw all room objects sorted back-to-front by layer and isometric depth for proper occlusion
    // ES: Dibuja todos los objetos ordenados por capa y profundidad isométrica para ocultación correcta
    DrawSortedHomeObjects(homeRoomCanvas_, roomOriginX, roomOriginY, game, editMode ? heldObject : -1, true);

    if (editMode && heldObject >= 0) {
        // EN: Render base anchor dot at footprint center and Painter's Algorithm depth readout
        // ES: Muestra el punto ancla en el centro de la huella y su profundidad
        const HomeObjectPlacement heldPos = game.GetHomePlacementByIndex(heldObject);
        const HomeFootprint heldFoot = GetHomeObjectFootprint(heldObject, heldPos.rotationStep);
        const PointInt anchorPt = IsoFootprintToRoomCenter(heldPos.tileU, heldPos.tileV, heldFoot, gridW, gridD);
        homeRoomCanvas_.FillCircle((roomOriginX + anchorPt.posX) * 2, (roomOriginY + anchorPt.posY) * 2, 5, ColorRGBA{15, 23, 42, 220});
        homeRoomCanvas_.FillCircle((roomOriginX + anchorPt.posX) * 2, (roomOriginY + anchorPt.posY) * 2, 3, kYellowWidget);
    }

    // EN: Supersampled area-average CPU fallback (skipped when GPU Hi-Res shader composite is active)
    // ES: Copia CPU con supermuestreo (omitida cuando la composición GPU de alta resolución está activa)
    if (!gpuHomeComposite_) {
        const int srcW = homeRoomCanvas_.GetWidth();
        const int srcH = homeRoomCanvas_.GetHeight();
        const std::uint8_t* srcRgba = homeRoomCanvas_.GetRawRgbaData();
        const float effectiveZoom = homeZoom * 0.5F;
        const int dstSize = static_cast<int>(static_cast<float>(srcW) * 0.5F * homeZoom + 0.5F);
        const int dstOriginX = kHomeRoomOriginX + 140 - dstSize / 2;
        const int dstOriginY = kHomeRoomOriginY + 140 - dstSize / 2;
        const int minDstY = std::max(0, dstOriginY);
        const int maxDstY = std::min(kCanvasHeight, dstOriginY + dstSize);
        const int minDstX = std::max(0, dstOriginX);
        const int maxDstX = std::min(kCanvasWidth, dstOriginX + dstSize);

        if (effectiveZoom >= 0.99F) {
            for (int dstY = minDstY; dstY < maxDstY; ++dstY) {
                const int srcY = std::clamp(
                    static_cast<int>(static_cast<float>(dstY - dstOriginY) / effectiveZoom), 0, srcH - 1);
                for (int dstX = minDstX; dstX < maxDstX; ++dstX) {
                    const int srcX = std::clamp(
                        static_cast<int>(static_cast<float>(dstX - dstOriginX) / effectiveZoom), 0, srcW - 1);
                    const std::size_t off = static_cast<std::size_t>((srcY * srcW + srcX) * 4);
                    const std::uint8_t alpha = srcRgba[off + 3];
                    if (alpha > 0) {
                        canvas.PutPixel(dstX, dstY,
                                        ColorRGBA{srcRgba[off], srcRgba[off + 1], srcRgba[off + 2], alpha});
                    }
                }
            }
        } else {
            for (int dstY = minDstY; dstY < maxDstY; ++dstY) {
                const int srcY0 = std::clamp(
                    static_cast<int>(static_cast<float>(dstY - dstOriginY) / effectiveZoom), 0, srcH - 1);
                const int srcY1 = std::clamp(
                    static_cast<int>(static_cast<float>(dstY + 1 - dstOriginY) / effectiveZoom), srcY0, srcH - 1);
                for (int dstX = minDstX; dstX < maxDstX; ++dstX) {
                    const int srcX0 = std::clamp(
                        static_cast<int>(static_cast<float>(dstX - dstOriginX) / effectiveZoom), 0, srcW - 1);
                    const int srcX1 = std::clamp(
                        static_cast<int>(static_cast<float>(dstX + 1 - dstOriginX) / effectiveZoom), srcX0, srcW - 1);

                    int sumR = 0;
                    int sumG = 0;
                    int sumB = 0;
                    int sumA = 0;
                    int sampleCount = 0;
                    for (int sy = srcY0; sy <= srcY1; ++sy) {
                        for (int sx = srcX0; sx <= srcX1; ++sx) {
                            const std::size_t off = static_cast<std::size_t>((sy * srcW + sx) * 4);
                            const int a = srcRgba[off + 3];
                            sumR += srcRgba[off] * a;
                            sumG += srcRgba[off + 1] * a;
                            sumB += srcRgba[off + 2] * a;
                            sumA += a;
                            ++sampleCount;
                        }
                    }
                    if (sumA > 0 && sampleCount > 0) {
                        const std::uint8_t outA = static_cast<std::uint8_t>(sumA / sampleCount);
                        const std::uint8_t outR = static_cast<std::uint8_t>(sumR / sumA);
                        const std::uint8_t outG = static_cast<std::uint8_t>(sumG / sumA);
                        const std::uint8_t outB = static_cast<std::uint8_t>(sumB / sumA);
                        canvas.PutPixel(dstX, dstY, ColorRGBA{outR, outG, outB, outA});
                    }
                }
            }
        }
    }

    if (editMode && heldObject >= 0) {
        const HomeObjectPlacement heldPos = game.GetHomePlacementByIndex(heldObject);
        const HomeFootprint heldFoot = GetHomeObjectFootprint(heldObject, heldPos.rotationStep);

        std::string depthLabel = "Celda (" + std::to_string(heldPos.tileU) + "," +
                                 std::to_string(heldPos.tileV) + ") " +
                                 std::to_string(heldFoot.spanU) + "x" +
                                 std::to_string(heldFoot.spanV);
        if (heldPos.layerOffset != 0) {
            depthLabel += (heldPos.layerOffset > 0 ? " +" : " ") + std::to_string(heldPos.layerOffset);
        }
        const RectInt depthBadge{116, 16, 168, 18};
        DrawSnesGlobePanel(canvas, depthBadge, false);
        DrawSnesShadowText(canvas, depthBadge.posX + 6, depthBadge.posY + 5, depthLabel, ColorRGBA{255, 255, 255, 255});
    }

    // EN: Direct spatial hitboxes ordered back-to-front so frontmost visible objects win clicks
    // ES: Zonas clicables espaciales ordenadas de atrás hacia adelante para priorizar el frente
    if (buildMode) {
        hitBoxes.push_back(UiHitBox{roomPanel, UiHitTargetKind::HomeBuildApplyAt, 0});
    } else if (editMode && heldObject >= 0) {
        hitBoxes.push_back(UiHitBox{roomPanel, UiHitTargetKind::HomeEditPlaceAt, 0});
    } else {
        const auto posRug = game.GetHomeObjectPlacement(HomeItemKind::WovenRug);
        const auto posWin = game.GetHomeObjectPlacement(HomeItemKind::NightWindow);
        const auto posBook = game.GetHomeObjectPlacement(HomeItemKind::Bookshelf);
        const auto posBed = game.GetHomeObjectPlacement(HomeItemKind::CozyBed);
        const auto posPlant = game.GetHomeObjectPlacement(HomeItemKind::PottedPlant);
        const auto posDesk = game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc);
        const auto posLaptop = game.GetHomePlacementByIndex(kHomePlacementLaptop);
        const auto posChair = game.GetHomePlacementByIndex(kHomePlacementChair);
        const auto posChar = game.GetHomePlacementByIndex(kHomePlacementCharacter);
        const PointInt cRug = IsoFootprintToRoomCenter(posRug.tileU, posRug.tileV, GetHomeObjectFootprint(0, posRug.rotationStep));
        const PointInt cWin = IsoFootprintToRoomCenter(posWin.tileU, posWin.tileV, GetHomeObjectFootprint(1, posWin.rotationStep));
        const PointInt cBook = IsoFootprintToRoomCenter(posBook.tileU, posBook.tileV, GetHomeObjectFootprint(2, posBook.rotationStep));
        const PointInt cDesk = IsoFootprintToRoomCenter(posDesk.tileU, posDesk.tileV, GetHomeObjectFootprint(3, posDesk.rotationStep));
        const PointInt fDesk = IsoFootprintToFrontCorner(posDesk.tileU, posDesk.tileV, GetHomeObjectFootprint(3, posDesk.rotationStep));
        const PointInt cBed = IsoFootprintToRoomCenter(posBed.tileU, posBed.tileV, GetHomeObjectFootprint(4, posBed.rotationStep));
        const PointInt cPlant = IsoTileToRoomCenter(posPlant.tileU, posPlant.tileV);
        const PointInt cLaptop = IsoTileToRoomCenter(posLaptop.tileU, posLaptop.tileV);
        const PointInt cChair = IsoTileToRoomCenter(posChair.tileU, posChair.tileV);
        const PointInt cChar = IsoTileToRoomCenter(posChar.tileU, posChar.tileV);
        const std::array<RectInt, kHomePlacementCount> kZoneByKind = {{
            RectInt{roomOriginX + cRug.posX - 32,    roomOriginY + cRug.posY - 18, 66, 38}, // 0: WovenRug
            RectInt{roomOriginX + cWin.posX - 18,    roomOriginY + cWin.posY - 58, 38, 42}, // 1: NightWindow
            RectInt{roomOriginX + cBook.posX - 22,   roomOriginY + cBook.posY - 46, 46, 54}, // 2: Bookshelf
            RectInt{roomOriginX + cDesk.posX - 31,   roomOriginY + fDesk.posY - 54, 63, 54}, // 3: ProDeskPc
            RectInt{roomOriginX + cBed.posX - 32,    roomOriginY + cBed.posY - 30, 66, 54}, // 4: CozyBed
            RectInt{roomOriginX + cPlant.posX - 18,  roomOriginY + cPlant.posY - 34, 36, 42}, // 5: PottedPlant
            RectInt{roomOriginX + cLaptop.posX - 14, roomOriginY + cLaptop.posY - 38, 28, 28}, // 6: Laptop
            RectInt{roomOriginX + cChair.posX - 14,  roomOriginY + cChair.posY - 36, 28, 46}, // 7: OfficeChair
            RectInt{roomOriginX + cChar.posX - 10,   roomOriginY + cChar.posY - 28, 20, 32}  // 8: CustomCharacter
        }};
        const std::vector<int> sortedKinds = GetSortedVisibleHomeObjects(game);
        for (const int objectKind : sortedKinds) {
            hitBoxes.push_back(UiHitBox{
                kZoneByKind[static_cast<std::size_t>(objectKind)],
                UiHitTargetKind::HomeInteractObject,
                objectKind
            });
        }
    }

    // EN: Top-center phone-notch Clock (00:00) flush with top edge + Date (DD/MM/YY) & Work Week pill
    // ES: Reloj (00:00) en formato notch de celular pegado arriba al centro + píldora de Fecha y Semana
    constexpr int kNotchW = 132;
    constexpr int kNotchH = 28;
    constexpr int kNotchRadius = 10;
    const int notchLeft = (kCanvasWidth - kNotchW) / 2;

    auto isInsidePhoneNotch = [&](const int relX, const int relY, const int width, const int height, const int radius) -> bool {
        if (relX < 0 || relX >= width || relY < 0 || relY >= height) {
            return false;
        }
        if (relY < height - radius) {
            return true;
        }
        const int deltaY = relY - (height - 1 - radius);
        if (relX < radius) {
            const int deltaX = radius - relX;
            return (deltaX * deltaX + deltaY * deltaY) <= (radius * radius);
        }
        if (relX >= width - radius) {
            const int deltaX = relX - (width - 1 - radius);
            return (deltaX * deltaX + deltaY * deltaY) <= (radius * radius);
        }
        return true;
    };

    const GameScreenState activeView = game.GetScreenState();
    const bool isCityLocationView = (activeView == GameScreenState::CityLocationView);
    const bool isRoomBuilderView = (activeView == GameScreenState::RoomBuilder);

    if (isRoomBuilderView) {
        // EN: Render the Sims-inspired floating Build Mode HUD and return early
        // ES: Renderiza la interfaz flotante inspirada en Los Sims para el Constructor y retorna
        RenderSimsBuilderHud(canvas, game, mousePos, hitBoxes, gridW, gridD, homeZoom, heldObject);
        return;
    }

    if (!isRoomBuilderView) {
        // EN: Drop shadow and SNES blue-globe pixel texture clipped to the top-flush rounded-bottom notch
        // ES: Sombra proyectada y textura SNES del globo azul recortada a la forma redondeada del notch
        for (int relY = 0; relY < kNotchH; ++relY) {
            for (int relX = 0; relX < kNotchW; ++relX) {
                if (!isInsidePhoneNotch(relX, relY, kNotchW, kNotchH, kNotchRadius)) {
                    continue;
                }
                if (relY + 2 < kNotchH + 2 && !isInsidePhoneNotch(relX, relY + 2, kNotchW, kNotchH, kNotchRadius)) {
                    canvas.PutPixel(notchLeft + relX + 1, relY + 2, ColorRGBA{12, 20, 48, 165});
                }
                const bool isBorder = (relY > 0) && (
                    !isInsidePhoneNotch(relX - 1, relY, kNotchW, kNotchH, kNotchRadius) ||
                    !isInsidePhoneNotch(relX + 1, relY, kNotchW, kNotchH, kNotchRadius) ||
                    !isInsidePhoneNotch(relX, relY + 1, kNotchW, kNotchH, kNotchRadius));
                const ColorRGBA texCol = SampleSnesGlobePixel(notchLeft + relX, relY, notchLeft + 1, 0, kNotchH - 1, false);
                canvas.PutPixel(notchLeft + relX, relY, isBorder ? kSnesGlobeOutline : texCol);
            }
        }

        const std::string homeClockStr = game.GetFormattedInGameTime();
        const int clockTextW = canvas.MeasureTextWidth(homeClockStr, 2);
        DrawSnesShadowText(canvas, notchLeft + (kNotchW - clockTextW) / 2, 6,
                           homeClockStr, ColorRGBA{255, 255, 255, 255}, 2);
    }

    const std::string dateWeekText = isRoomBuilderView
        ? std::string(PickLangText(lang, "CONSTRUCTOR (.room)", "BUILDER (.room)"))
        : (game.GetFormattedInGameDate() + " | " +
           std::string(PickLangText(lang, "Sem ", "Wk ")) + std::to_string(game.GetCurrentWeekIndex()));
    const int dateBoxW = std::max(122, canvas.MeasureTextWidth(dateWeekText, 1) + 16);
    const RectInt dateBox{(kCanvasWidth - dateBoxW) / 2, isRoomBuilderView ? 10 : (kNotchH + 2), dateBoxW, 16};
    DrawSnesGlobePanel(canvas, dateBox, false);
    const int dateTextW = canvas.MeasureTextWidth(dateWeekText, 1);
    DrawSnesShadowText(canvas, dateBox.posX + (dateBox.width - dateTextW) / 2, dateBox.posY + 4,
                       dateWeekText, ColorRGBA{255, 255, 255, 255});

    // EN: Bottom-center player money pill (hidden in standalone Room Builder)
    // ES: Dinero del jugador abajo al centro (oculto en el Constructor independiente)
    if (!isRoomBuilderView) {
        const std::string moneyHudText = std::string(PickLangText(lang, "Dinero: $", "Money: $")) +
                                         std::to_string(game.GetPlayerMoney());
        const int moneyPillW = std::max(112, canvas.MeasureTextWidth(moneyHudText, 1) + 20);
        const RectInt moneyPill{(kCanvasWidth - moneyPillW) / 2, kCanvasHeight - 24, moneyPillW, 18};
        DrawSnesGlobePanel(canvas, moneyPill, false);
        const int moneyTextW = canvas.MeasureTextWidth(moneyHudText, 1);
        DrawSnesShadowText(canvas, moneyPill.posX + (moneyPill.width - moneyTextW) / 2, moneyPill.posY + 5,
                           moneyHudText, ColorRGBA{255, 255, 255, 255});
    }

    // EN: Left-side vertical tools dock sized to the active view (Home / City Location / Room Builder)
    // ES: Panel vertical izquierdo ajustado a la vista activa (Casa / Lugar de Ciudad / Constructor)
    const int leftDockHeight = isCityLocationView ? 98 : (isRoomBuilderView ? 228 : 272);
    const RectInt leftToolsPanel{12, 16, 96, leftDockHeight};
    DrawSnesGlobePanel(canvas, leftToolsPanel, false);
    const std::string_view toolsTitle = isCityLocationView
        ? PickLangText(lang, "LUGAR", "PLACE")
        : PickLangText(lang, "HERRAMIENTAS", "GAME TOOLS");
    const int toolsTitleW = canvas.MeasureTextWidth(toolsTitle, 1);
    DrawSnesShadowText(canvas, leftToolsPanel.posX + (leftToolsPanel.width - toolsTitleW) / 2, leftToolsPanel.posY + 6,
                       toolsTitle, ColorRGBA{255, 255, 255, 255});
    canvas.FillRect(RectInt{leftToolsPanel.posX + 6, leftToolsPanel.posY + 18, leftToolsPanel.width - 12, 1}, kSnesGlobeOutline);

    const int toolItemX = leftToolsPanel.posX + 6;
    const int toolItemW = leftToolsPanel.width - 12;
    int toolY = leftToolsPanel.posY + 22;

    const RectInt zoomOutBtn{toolItemX, toolY, 20, 18};
    canvas.FillRoundedRect(zoomOutBtn, zoomOutBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(zoomOutBtn, kSnesGlobeOutline);
    DrawSnesShadowText(canvas, zoomOutBtn.posX + 7, zoomOutBtn.posY + 5, "-", ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{zoomOutBtn, UiHitTargetKind::HomeZoomOutBtn, 0});

    const RectInt zoomReadout{toolItemX + 22, toolY, 40, 18};
    canvas.FillRoundedRect(zoomReadout, kSnesGlobeDeepShade);
    canvas.DrawRoundedRect(zoomReadout, kSnesGlobeOutline);
    const int zoomPct = static_cast<int>(homeZoom * 100.0F + 0.5F);
    const std::string zoomLabel = std::to_string(zoomPct / 100) + "." +
                                  std::to_string((zoomPct / 10) % 10) + "x";
    const int zoomW = canvas.MeasureTextWidth(zoomLabel, 1);
    DrawSnesShadowText(canvas, zoomReadout.posX + (zoomReadout.width - zoomW) / 2, zoomReadout.posY + 5,
                       zoomLabel, kSnesGlobeSpecular);

    const RectInt zoomInBtn{toolItemX + 64, toolY, 20, 18};
    canvas.FillRoundedRect(zoomInBtn, zoomInBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(zoomInBtn, kSnesGlobeOutline);
    DrawSnesShadowText(canvas, zoomInBtn.posX + 7, zoomInBtn.posY + 5, "+", ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{zoomInBtn, UiHitTargetKind::HomeZoomInBtn, 0});
    toolY += 23;

    const bool objectsDrawerOpen = game.IsHomeObjectsDrawerOpen();
    const bool anyDrawerOpen = (objectsDrawerOpen || editMode || buildMode);

    auto drawLeftToolButton = [&](const std::string_view label, const UiHitTargetKind targetKind,
                                  const bool isActive) {
        const RectInt btnRect{toolItemX, toolY, toolItemW, 21};
        const bool hovered = btnRect.Contains(mousePos.posX, mousePos.posY);
        if (isActive || hovered) {
            DrawSnesGlobePanel(canvas, btnRect, true);
        } else {
            canvas.FillRoundedRect(btnRect, kSnesGlobeSlotFill);
            canvas.DrawRoundedRect(btnRect, kSnesGlobeOutline);
            canvas.FillRect(RectInt{btnRect.posX + 2, btnRect.posY + 1, btnRect.width - 4, 1}, kSnesGlobeRoyalMid);
        }
        const int textW = canvas.MeasureTextWidth(label, 1);
        DrawSnesShadowText(canvas, btnRect.posX + (btnRect.width - textW) / 2, btnRect.posY + 7,
                           label, isActive ? kSnesGlobeHoverSpec : ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{btnRect, targetKind, 0});
        toolY += 24;
    };

    // EN: Left dock buttons separated strictly by view: CityLocationView (nav only), RoomBuilder (editor), PlayerHome (life sim)
    // ES: Botones del dock izquierdo separados estrictamente por vista: CityLocationView (solo navegación), RoomBuilder (editor), PlayerHome (casa)
    if (isCityLocationView) {
        drawLeftToolButton(PickLangText(lang, "< Mapa", "< Map"), UiHitTargetKind::LeaveHomeToCityMap, false);
        drawLeftToolButton(PickLangText(lang, "< Volver", "< Back"), UiHitTargetKind::BackFromHome, false);
    } else {
        drawLeftToolButton(
            objectsDrawerOpen ? PickLangText(lang, "OBJETOS ^", "OBJECTS ^")
                              : PickLangText(lang, "OBJETOS v", "OBJECTS v"),
            UiHitTargetKind::ToggleHomeObjectsDrawer, objectsDrawerOpen);

        drawLeftToolButton(
            editMode ? PickLangText(lang, "LISTO ^", "DONE ^")
                     : PickLangText(lang, "EDITAR v", "EDIT v"),
            UiHitTargetKind::ToggleHomeEditBtn, editMode);

        drawLeftToolButton(
            buildMode ? PickLangText(lang, "LISTO ^", "DONE ^")
                      : PickLangText(lang, "CONSTRUIR v", "BUILD v"),
            UiHitTargetKind::ToggleHomeBuildBtn, buildMode);

        canvas.FillRect(RectInt{toolItemX, toolY + 1, toolItemW, 1}, kSnesGlobeOutline);
        toolY += 6;

        if (isRoomBuilderView) {
            drawLeftToolButton(PickLangText(lang, "NUEVO", "NEW FILE"), UiHitTargetKind::NewBuilderFile, false);
            drawLeftToolButton(PickLangText(lang, "GUARDAR .RM", "SAVE .RM"), UiHitTargetKind::SaveExternalRoomFile, false);
            drawLeftToolButton(PickLangText(lang, "CARGAR .RM", "LOAD .RM"), UiHitTargetKind::ReloadExternalRoomFile, false);
            drawLeftToolButton(PickLangText(lang, "< Volver", "< Back"), UiHitTargetKind::BackFromHome, false);
        } else {
            {
                // EN: Shop button with centered custom pixel-art shopping cart icon
                // ES: Botón de tienda con icono pixel-art del carrito centrado
                const RectInt shopBtnRect{toolItemX, toolY, toolItemW, 21};
                const bool shopHovered = shopBtnRect.Contains(mousePos.posX, mousePos.posY);
                if (shopHovered) {
                    DrawSnesGlobePanel(canvas, shopBtnRect, true);
                } else {
                    canvas.FillRoundedRect(shopBtnRect, kSnesGlobeSlotFill);
                    canvas.DrawRoundedRect(shopBtnRect, kSnesGlobeOutline);
                    canvas.FillRect(RectInt{shopBtnRect.posX + 2, shopBtnRect.posY + 1, shopBtnRect.width - 4, 1}, kSnesGlobeRoyalMid);
                }
                if (shopCartIcon_.IsValid()) {
                    const int iconX = shopBtnRect.posX + (shopCartIcon_.imageWidth < shopBtnRect.width ? (shopBtnRect.width - shopCartIcon_.imageWidth) / 2 : 0);
                    const int iconY = shopBtnRect.posY + (shopBtnRect.height - shopCartIcon_.imageHeight) / 2;
                    canvas.BlitImage(iconX, iconY, shopCartIcon_);
                } else {
                    const std::string_view shopLabel = PickLangText(lang, "TIENDA", "SHOP");
                    const int shopTextW = canvas.MeasureTextWidth(shopLabel, 1);
                    DrawSnesShadowText(canvas, shopBtnRect.posX + (shopBtnRect.width - shopTextW) / 2, shopBtnRect.posY + 7,
                                       shopLabel, ColorRGBA{255, 255, 255, 255});
                }
                hitBoxes.push_back(UiHitBox{shopBtnRect, UiHitTargetKind::OpenHomeShop, 0});
                toolY += 24;
            }

            drawLeftToolButton(PickLangText(lang, "GUARDAR", "SAVE"), UiHitTargetKind::QuickSaveSnapshot, false);
            drawLeftToolButton(PickLangText(lang, "PARTIDAS", "SAVES"), UiHitTargetKind::OpenSaveSlots, false);

            // EN: Highlighted "Go Outside" button to open the interactive city map
            // ES: Botón destacado "Salir de Casa" para abrir el mapa interactivo de la ciudad
            {
                const RectInt leaveBtn{toolItemX, toolY, toolItemW, 21};
                const bool leaveHovered = leaveBtn.Contains(mousePos.posX, mousePos.posY);
                DrawSnesTintedPanel(canvas, leaveBtn, ColorRGBA{202, 138, 4, 255}, leaveHovered);
                const std::string_view leaveText = PickLangText(lang, "SALIR CASA", "GO OUTSIDE");
                const int leaveTextW = canvas.MeasureTextWidth(leaveText, 1);
                DrawSnesShadowText(canvas, leaveBtn.posX + (leaveBtn.width - leaveTextW) / 2, leaveBtn.posY + 7,
                                   leaveText, ColorRGBA{255, 255, 255, 255});
                hitBoxes.push_back(UiHitBox{leaveBtn, UiHitTargetKind::LeaveHomeToCityMap, 0});
                toolY += 24;
            }

            drawLeftToolButton(PickLangText(lang, "< Volver", "< Back"), UiHitTargetKind::BackFromHome, false);
        }
    }

    // EN: Top-right place badge (CityLocationView) or external .room toolbar (RoomBuilder only)
    // ES: Etiqueta superior derecha del lugar (CityLocationView) o barra .room (solo Constructor)
    if (isCityLocationView) {
        const RectInt locBadge{kCanvasWidth - 224, 10, 212, 22};
        DrawSnesGlobePanel(canvas, locBadge, false);
        const std::string locTitle = game.GetActiveRoomTitle();
        const int locW = canvas.MeasureTextWidth(locTitle, 1);
        DrawSnesShadowText(canvas, locBadge.posX + (locBadge.width - locW) / 2, locBadge.posY + 7,
                           TruncateLabel(locTitle, 30), kYellowWidget);
    } else if (isRoomBuilderView) {
        const RectInt undoBtn{114, 10, 60, 20};
        const bool canUndo = game.CanUndoRoomCommand();
        DrawSnesTintedPanel(canvas, undoBtn, canUndo ? kSnesGlobeSlotFill : kSnesGlobeCardBg,
                            canUndo && undoBtn.Contains(mousePos.posX, mousePos.posY));
        DrawSnesShadowText(canvas, undoBtn.posX + 8, undoBtn.posY + 6,
                           PickLangText(lang, "< UNDO", "< UNDO"),
                           canUndo ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{150, 160, 180, 255});
        hitBoxes.push_back(UiHitBox{undoBtn, UiHitTargetKind::BuilderUndo, 0});

        const RectInt redoBtn{178, 10, 60, 20};
        const bool canRedo = game.CanRedoRoomCommand();
        DrawSnesTintedPanel(canvas, redoBtn, canRedo ? kSnesGlobeSlotFill : kSnesGlobeCardBg,
                            canRedo && redoBtn.Contains(mousePos.posX, mousePos.posY));
        DrawSnesShadowText(canvas, redoBtn.posX + 8, redoBtn.posY + 6,
                           PickLangText(lang, "REDO >", "REDO >"),
                           canRedo ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{150, 160, 180, 255});
        hitBoxes.push_back(UiHitBox{redoBtn, UiHitTargetKind::BuilderRedo, 0});

        const RectInt roomBar{kCanvasWidth - 224, 10, 212, 22};
        DrawSnesGlobePanel(canvas, roomBar, false);
        DrawSnesShadowText(canvas, roomBar.posX + 8, roomBar.posY + 7,
                           TruncateLabel(game.GetActiveRoomTitle(), 17), kYellowWidget);

        const RectInt switchPlaceBtn{roomBar.posX + 118, roomBar.posY + 3, 28, 16};
        DrawSnesTintedPanel(canvas, switchPlaceBtn, kSnesGlobeSlotFill,
                            switchPlaceBtn.Contains(mousePos.posX, mousePos.posY));
        DrawSnesShadowText(canvas, switchPlaceBtn.posX + 8, switchPlaceBtn.posY + 4, "<>",
                           ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{switchPlaceBtn, UiHitTargetKind::CycleExternalRoomPlace, 0});

        const RectInt saveRoomBtn{roomBar.posX + 149, roomBar.posY + 3, 28, 16};
        DrawSnesTintedPanel(canvas, saveRoomBtn, kGreenOnline,
                            saveRoomBtn.Contains(mousePos.posX, mousePos.posY));
        DrawSnesShadowText(canvas, saveRoomBtn.posX + 4, saveRoomBtn.posY + 4, ".RM",
                           ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{saveRoomBtn, UiHitTargetKind::SaveExternalRoomFile, 0});

        const RectInt reloadRoomBtn{roomBar.posX + 180, roomBar.posY + 3, 26, 16};
        DrawSnesTintedPanel(canvas, reloadRoomBtn, ColorRGBA{202, 138, 4, 255},
                            reloadRoomBtn.Contains(mousePos.posX, mousePos.posY));
        DrawSnesShadowText(canvas, reloadRoomBtn.posX + 4, reloadRoomBtn.posY + 4, "LD",
                           ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{reloadRoomBtn, UiHitTargetKind::ReloadExternalRoomFile, 0});
    }

    auto drawRoomSizeControls = [&](const int panelX, const int startY) {
        // EN: Room size selector (Width x Depth in cells, 4..20) + quick square presets
        // ES: Selector de tamaño del lugar (Ancho x Largo en celdas, 4..20) + presets rápidos
        const std::string sizeLabel = std::string(PickLangText(lang, "CELDAS:", "CELLS:")) + " " +
                                      std::to_string(gridW) + "x" + std::to_string(gridD);
        DrawSnesShadowText(canvas, panelX + 12, startY + 4, sizeLabel, ColorRGBA{255, 255, 255, 255});

        auto drawStepBtn = [&](const int btnX, const int btnY, const int btnW,
                               const std::string_view text, const UiHitTargetKind target,
                               const int payload, const bool highlighted) {
            const RectInt btnRect{btnX, btnY, btnW, 16};
            canvas.FillRoundedRect(btnRect,
                                   highlighted ? kSnesGlobeSkyLight
                                               : (btnRect.Contains(mousePos.posX, mousePos.posY)
                                                      ? kSnesGlobeSlotHover
                                                      : kSnesGlobeSlotFill));
            canvas.DrawRoundedRect(btnRect, highlighted ? kSnesGlobeSpecular : kSnesGlobeOutline);
            const int txtW = canvas.MeasureTextWidth(text, 1);
            DrawSnesShadowText(canvas, btnRect.posX + (btnRect.width - txtW) / 2, btnRect.posY + 4,
                               text, ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(UiHitBox{btnRect, target, payload});
        };
        DrawSnesShadowText(canvas, panelX + 114, startY + 4, "U", ColorRGBA{186, 232, 252, 255});
        drawStepBtn(panelX + 124, startY, 18, "-", UiHitTargetKind::RoomSizeDecWidth, 0, false);
        drawStepBtn(panelX + 144, startY, 18, "+", UiHitTargetKind::RoomSizeIncWidth, 0, false);
        DrawSnesShadowText(canvas, panelX + 174, startY + 4, "V", ColorRGBA{186, 232, 252, 255});
        drawStepBtn(panelX + 184, startY, 18, "-", UiHitTargetKind::RoomSizeDecDepth, 0, false);
        drawStepBtn(panelX + 204, startY, 18, "+", UiHitTargetKind::RoomSizeIncDepth, 0, false);

        const int presetY = startY + 17;
        DrawSnesShadowText(canvas, panelX + 12, presetY + 4,
                           PickLangText(lang, "BASE:", "PRESET:"), ColorRGBA{186, 232, 252, 255});
        constexpr std::array<int, 5> kSizePresets = {5, 9, 12, 16, 20};
        for (int pIdx = 0; pIdx < 5; ++pIdx) {
            const int pVal = kSizePresets[static_cast<std::size_t>(pIdx)];
            const std::string pLabel = std::to_string(pVal);
            drawStepBtn(panelX + 66 + pIdx * 38, presetY, 34, pLabel,
                        UiHitTargetKind::RoomSizeSetPreset, pVal,
                        gridW == pVal && gridD == pVal);
        }

        // EN: Open-Air vs Closed toggle + quick venue templates (Park, Stadium, Cafeteria, Home)
        // ES: Botón Abierto/Cerrado + plantillas rápidas de lugares (Parque, Estadio, Café, Casa)
        const int openRowY = startY + 34;
        const bool isOpenNow = game.IsRoomOpenArea();
        drawStepBtn(panelX + 12, openRowY, 54,
                    isOpenNow ? PickLangText(lang, "ABIERTO", "OPEN")
                              : PickLangText(lang, "CERRADO", "CLOSED"),
                    UiHitTargetKind::ToggleRoomOpenArea, 0, isOpenNow);
        drawStepBtn(panelX + 70, openRowY, 46, PickLangText(lang, "PARQUE", "PARK"),
                    UiHitTargetKind::ApplyRoomTemplate, 1, false);
        drawStepBtn(panelX + 119, openRowY, 52, PickLangText(lang, "ESTADIO", "STADIUM"),
                    UiHitTargetKind::ApplyRoomTemplate, 2, false);
        drawStepBtn(panelX + 174, openRowY, 40, PickLangText(lang, "CAFÉ", "CAFE"),
                    UiHitTargetKind::ApplyRoomTemplate, 3, false);
        drawStepBtn(panelX + 217, openRowY, 40, PickLangText(lang, "CASA", "HOME"),
                    UiHitTargetKind::ApplyRoomTemplate, 0, false);
    };

    if (isCityLocationView || !anyDrawerOpen) {
        if (isRoomBuilderView) {
            // EN: Always expose room cell-size & open-place controls in standalone Room Builder
            // ES: Muestra siempre los controles de celdas y lugar abierto en el Constructor
            const RectInt sizeBar{kCanvasWidth - 280, 36, 268, 63};
            DrawSnesGlobePanel(canvas, sizeBar, false);
            drawRoomSizeControls(sizeBar.posX, sizeBar.posY + 5);
        }

        // EN: Show compact floating feedback/interaction banner at bottom-right when drawers are collapsed
        // ES: Muestra aviso flotante compacto abajo a la derecha cuando los paneles están cerrados
        const std::string_view floatingStatus = !game.GetFeedbackBanner().empty()
            ? std::string_view(game.GetFeedbackBanner())
            : std::string_view(game.GetHomeInteractionNote());
        if (!floatingStatus.empty()) {
            const RectInt toastPill{kCanvasWidth - 262, kCanvasHeight - 24, 250, 18};
            DrawSnesGlobePanel(canvas, toastPill, false);
            DrawSnesShadowText(canvas, toastPill.posX + 8, toastPill.posY + 5,
                               TruncateLabel(floatingStatus, 38), ColorRGBA{255, 255, 255, 255});
        }
        return;
    }

    const int panelTopY = isRoomBuilderView ? 34 : 14;
    const int panelHeight = kCanvasHeight - panelTopY - 4;
    const RectInt objPanel{kCanvasWidth - 280, panelTopY, 268, panelHeight};
    DrawSnesGlobePanel(canvas, objPanel, false);
    const std::string_view panelHeader = buildMode
        ? PickLangText(lang, "CONSTRUCCIÓN", "BUILD HOME")
        : (editMode ? PickLangText(lang, "EDITAR MUEBLES", "EDIT FURNITURE")
                    : PickLangText(lang, "OBJETOS EN CASA", "HOME OBJECTS"));
    DrawSnesShadowText(canvas, objPanel.posX + 12, objPanel.posY + 10,
                       panelHeader, ColorRGBA{255, 255, 255, 255});

    // EN: Creative / Free Construction toggle button
    // ES: Botón de Modo Creativo / Construcción Gratis
    const bool freeBuildOn = game.IsFreeConstructionActive();
    const RectInt creativeBtn{objPanel.posX + objPanel.width - 124, objPanel.posY + 6, 66, 16};
    canvas.FillRoundedRect(creativeBtn,
                           freeBuildOn ? kSnesGlobeSkyLight
                                       : (creativeBtn.Contains(mousePos.posX, mousePos.posY)
                                              ? kSnesGlobeSlotHover
                                              : kSnesGlobeSlotFill));
    canvas.DrawRoundedRect(creativeBtn, freeBuildOn ? kSnesGlobeSpecular : kSnesGlobeOutline);
    const std::string_view creativeLbl = freeBuildOn
        ? PickLangText(lang, "GRATIS:SI", "FREE:ON")
        : PickLangText(lang, "CREATIVO", "CREATIVE");
    const int creativeW = canvas.MeasureTextWidth(creativeLbl, 1);
    DrawSnesShadowText(canvas, creativeBtn.posX + (creativeBtn.width - creativeW) / 2, creativeBtn.posY + 4,
                       creativeLbl, ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{creativeBtn, UiHitTargetKind::ToggleCreativeBuildFree, 0});

    const RectInt resetBtn{objPanel.posX + objPanel.width - 54, objPanel.posY + 6, 44, 16};
    canvas.FillRoundedRect(resetBtn, resetBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(resetBtn, kSnesGlobeOutline);
    DrawSnesShadowText(canvas, resetBtn.posX + 6, resetBtn.posY + 4, "Reset", ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{resetBtn, UiHitTargetKind::ResetHomeLayoutBtn, 0});

    int listY = objPanel.posY + 25;
    if (isRoomBuilderView) {
        drawRoomSizeControls(objPanel.posX, listY);
        listY += 52;
    }
    if (buildMode) {
        // EN: Category tabs: Structure, Wallpaper, Floor Tiles, Custom Image Sprites
        // ES: Pestañas de categoría: Estructura, Tapiz, Baldosas, Sprites de Imagen
        const HomeBuildCategory activeCat = game.GetHomeBuildCategory();
        const std::array<std::pair<HomeBuildCategory, std::string_view>, 4> kBuildTabs = {{
            {HomeBuildCategory::Structure,     PickLangText(lang, "Pared",   "Wall")},
            {HomeBuildCategory::Wallpaper,     PickLangText(lang, "Tapiz",   "Paper")},
            {HomeBuildCategory::FloorTiles,    PickLangText(lang, "Suelo",   "Floor")},
            {HomeBuildCategory::CustomSprites, PickLangText(lang, "Sprites", "Sprites")}
        }};
        for (int tabIdx = 0; tabIdx < 4; ++tabIdx) {
            const RectInt tabRect{objPanel.posX + 8 + tabIdx * 63, listY, 60, 18};
            const bool isTabSel = (activeCat == kBuildTabs[static_cast<std::size_t>(tabIdx)].first);
            canvas.FillRoundedRect(tabRect, isTabSel ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
            canvas.DrawRoundedRect(tabRect, isTabSel ? kSnesGlobeSpecular : kSnesGlobeOutline);
            const std::string_view tabText = kBuildTabs[static_cast<std::size_t>(tabIdx)].second;
            const int tabTextW = canvas.MeasureTextWidth(tabText, 1);
            DrawSnesShadowText(canvas, tabRect.posX + (tabRect.width - tabTextW) / 2, tabRect.posY + 5,
                               tabText, isTabSel ? kSnesGlobeHoverSpec : ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(UiHitBox{tabRect, UiHitTargetKind::HomeBuildSelectCategory, tabIdx});
        }
        listY += 22;

        auto drawBuildToolCard = [&](const int toolIdx, const std::string_view title,
                                     const int priceDollars, const bool isSelected,
                                     const ColorRGBA swatchColor) {
            const RectInt cardRect{objPanel.posX + 10, listY, objPanel.width - 20, 15};
            const bool hovered = cardRect.Contains(mousePos.posX, mousePos.posY);
            canvas.FillRoundedRect(cardRect, isSelected ? kSnesGlobeSpecular : (hovered ? kSnesGlobeCardHover : kSnesGlobeCardBg));
            canvas.DrawRoundedRect(cardRect, isSelected ? kSnesGlobeOutline : kSnesGlobeRoyalMid);
            canvas.FillRoundedRect(RectInt{cardRect.posX + 5, cardRect.posY + 2, 11, 11}, swatchColor);
            canvas.DrawRoundedRect(RectInt{cardRect.posX + 5, cardRect.posY + 2, 11, 11}, kSnesGlobeOutline);
            canvas.DrawText(cardRect.posX + 22, cardRect.posY + 4, title, kSnesGlobeOutline, 1);
            const int effectivePrice = game.IsFreeConstructionActive() ? 0 : priceDollars;
            const std::string priceStr = (effectivePrice > 0)
                ? ("$" + std::to_string(effectivePrice))
                : std::string(PickLangText(lang, "Gratis", "Free"));
            const int priceW = canvas.MeasureTextWidth(priceStr, 1);
            canvas.DrawText(cardRect.posX + cardRect.width - priceW - 8, cardRect.posY + 4,
                            priceStr, effectivePrice > 0 ? kSnesGlobeDeepShade : kSnesGlobeRoyalMid, 1);
            hitBoxes.push_back(UiHitBox{cardRect, UiHitTargetKind::HomeBuildSelectTool, toolIdx});
            listY += 16;
        };

        if (activeCat == HomeBuildCategory::Structure) {
            const auto catalog = GetWallBuildCatalog();
            const std::array<ColorRGBA, kWallSegmentKindCount> kWallSwatches = {{
                ColorRGBA{226, 218, 200, 255}, // SolidWall
                ColorRGBA{92, 168, 224, 255},  // WindowWall
                ColorRGBA{148, 92, 52, 255},   // DoorWall
                ColorRGBA{196, 182, 162, 255}, // ArchWall
                ColorRGBA{168, 128, 88, 255},  // HalfWall
                ColorRGBA{214, 210, 204, 255}, // ColumnWall
                ColorRGBA{220, 68, 68, 255}    // Demolish
            }};
            for (std::size_t idx = 0; idx < catalog.size(); ++idx) {
                const auto& entry = catalog[idx];
                drawBuildToolCard(
                    static_cast<int>(idx),
                    PickLangText(lang, entry.titleEs, entry.titleEn),
                    entry.priceDollars,
                    game.GetSelectedWallTool() == entry.wallKind,
                    kWallSwatches[idx]);
            }
        } else if (activeCat == HomeBuildCategory::Wallpaper) {
            const auto catalog = GetWallpaperCatalog();
            const std::array<ColorRGBA, kWallpaperStyleCount> kPaperSwatches = {{
                ColorRGBA{236, 228, 212, 255},
                ColorRGBA{174, 212, 238, 255},
                ColorRGBA{168, 202, 168, 255},
                ColorRGBA{176, 86, 66, 255},
                ColorRGBA{152, 100, 62, 255},
                ColorRGBA{40, 48, 88, 255}
            }};
            for (std::size_t idx = 0; idx < catalog.size(); ++idx) {
                const auto& entry = catalog[idx];
                drawBuildToolCard(
                    static_cast<int>(idx),
                    PickLangText(lang, entry.titleEs, entry.titleEn),
                    entry.priceDollars,
                    game.GetSelectedWallpaper() == entry.wallpaperKind,
                    kPaperSwatches[idx]);
            }
            const RectInt fillAllBtn{objPanel.posX + 12, listY + 2, objPanel.width - 24, 20};
            canvas.FillRoundedRect(fillAllBtn, fillAllBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
            canvas.DrawRoundedRect(fillAllBtn, kSnesGlobeOutline);
            const std::string_view fillLabel = PickLangText(lang, "Aplicar a todas las paredes (50% dto)", "Apply to all walls (50% off)");
            const int fillW = canvas.MeasureTextWidth(fillLabel, 1);
            DrawSnesShadowText(canvas, fillAllBtn.posX + (fillAllBtn.width - fillW) / 2, fillAllBtn.posY + 6,
                               fillLabel, ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(UiHitBox{fillAllBtn, UiHitTargetKind::HomeBuildFillAll, 0});
        } else if (activeCat == HomeBuildCategory::FloorTiles) {
            const auto catalog = GetTileFloorCatalog();
            const std::array<ColorRGBA, kTileFloorKindCount> kTileSwatches = {{
                ColorRGBA{164, 110, 64, 255},  // OakWood
                ColorRGBA{236, 236, 242, 255}, // MarbleTile
                ColorRGBA{188, 98, 72, 255},   // Terracotta
                ColorRGBA{58, 108, 168, 255},  // Azulejo
                ColorRGBA{118, 124, 138, 255}, // Cobblestone
                ColorRGBA{168, 78, 96, 255},   // PlushCarpet
                ColorRGBA{74, 146, 58, 255},   // GrassTurf
                ColorRGBA{196, 84, 62, 255},   // StadiumTrack
                ColorRGBA{58, 62, 72, 255},    // AsphaltRoad
                ColorRGBA{56, 156, 214, 255},  // WaterPool
                ColorRGBA{140, 144, 152, 255}, // InheritGlobal (Floor Cell)
                ColorRGBA{220, 68, 68, 255}    // EmptyVoid (Remove Cell)
            }};
            // EN: 2-column compact tile grid so indoor & outdoor terrain tiles fit cleanly
            // ES: Grilla compacta de 2 columnas para que quepan baldosas de interior y exterior
            constexpr int kColWidth = 122;
            for (std::size_t idx = 0; idx < catalog.size(); ++idx) {
                const auto& entry = catalog[idx];
                const int colIdx = static_cast<int>(idx & 1U);
                const int rowIdx = static_cast<int>(idx / 2U);
                const RectInt cardRect{objPanel.posX + 10 + colIdx * (kColWidth + 4),
                                       listY + rowIdx * 17, kColWidth, 16};
                const bool isSelected = (game.GetSelectedTileFloor() == entry.tileKind);
                const bool hovered = cardRect.Contains(mousePos.posX, mousePos.posY);
                canvas.FillRoundedRect(cardRect, isSelected ? kSnesGlobeSpecular : (hovered ? kSnesGlobeCardHover : kSnesGlobeCardBg));
                canvas.DrawRoundedRect(cardRect, isSelected ? kSnesGlobeOutline : kSnesGlobeRoyalMid);
                canvas.FillRoundedRect(RectInt{cardRect.posX + 4, cardRect.posY + 2, 12, 12}, kTileSwatches[idx]);
                canvas.DrawRoundedRect(RectInt{cardRect.posX + 4, cardRect.posY + 2, 12, 12}, kSnesGlobeOutline);
                canvas.DrawText(cardRect.posX + 20, cardRect.posY + 4,
                                TruncateLabel(PickLangText(lang, entry.titleEs, entry.titleEn), 13),
                                kSnesGlobeOutline, 1);
                hitBoxes.push_back(UiHitBox{cardRect, UiHitTargetKind::HomeBuildSelectTool, static_cast<int>(idx)});
            }
            const int totalRows = static_cast<int>((catalog.size() + 1U) / 2U);
            listY += totalRows * 17;
            const RectInt fillAllBtn{objPanel.posX + 12, listY + 2, objPanel.width - 24, 20};
            canvas.FillRoundedRect(fillAllBtn, fillAllBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
            canvas.DrawRoundedRect(fillAllBtn, kSnesGlobeOutline);
            const std::string_view fillLabel = PickLangText(lang, "Cubrir todo el piso (50% dto)", "Tile entire floor (50% off)");
            const int fillW = canvas.MeasureTextWidth(fillLabel, 1);
            DrawSnesShadowText(canvas, fillAllBtn.posX + (fillAllBtn.width - fillW) / 2, fillAllBtn.posY + 6,
                               fillLabel, ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(UiHitBox{fillAllBtn, UiHitTargetKind::HomeBuildFillAll, 0});
        } else {
            // EN: Custom Image Sprites panel (import .png/.ppm, choose target, select sprite, apply/delete)
            // ES: Panel de Sprites Personalizados (importar .png/.ppm, elegir destino, seleccionar sprite)
            const RectInt importBtn{objPanel.posX + 10, listY, 122, 19};
            const RectInt refreshBtn{objPanel.posX + 136, listY, 122, 19};
            canvas.FillRoundedRect(importBtn, importBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : ColorRGBA{22, 118, 86, 255});
            canvas.DrawRoundedRect(importBtn, kSnesGlobeOutline);
            DrawSnesShadowText(canvas, importBtn.posX + 12, importBtn.posY + 6,
                               PickLangText(lang, "+ AGREGAR IMG", "+ ADD IMAGE"), ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(UiHitBox{importBtn, UiHitTargetKind::ImportCustomSpriteFile, 0});

            canvas.FillRoundedRect(refreshBtn, refreshBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
            canvas.DrawRoundedRect(refreshBtn, kSnesGlobeOutline);
            DrawSnesShadowText(canvas, refreshBtn.posX + 18, refreshBtn.posY + 6,
                               PickLangText(lang, "RECARGAR", "RESCAN"), ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(UiHitBox{refreshBtn, UiHitTargetKind::RefreshCustomSprites, 0});
            listY += 23;

            const CustomSpriteApplyTarget activeTarget = game.GetSelectedCustomSpriteTarget();
            const std::array<std::pair<CustomSpriteApplyTarget, std::string_view>, 5> kTargetPills = {{
                {CustomSpriteApplyTarget::FreeObject,        PickLangText(lang, "Obj",    "Obj")},
                {CustomSpriteApplyTarget::FloorTile,         PickLangText(lang, "Suelo",  "Floor")},
                {CustomSpriteApplyTarget::WallSegment,       PickLangText(lang, "Pared",  "Wall")},
                {CustomSpriteApplyTarget::WallpaperFace,     PickLangText(lang, "Tapiz",  "Paper")},
                {CustomSpriteApplyTarget::ReplaceHomeObject, PickLangText(lang, "Base",   "Base")}
            }};
            for (int pillIdx = 0; pillIdx < 5; ++pillIdx) {
                const RectInt pillRect{objPanel.posX + 8 + pillIdx * 51, listY, 49, 16};
                const bool isPillSel = (activeTarget == kTargetPills[static_cast<std::size_t>(pillIdx)].first);
                canvas.FillRoundedRect(pillRect, isPillSel ? kSnesGlobeSpecular : kSnesGlobeCardBg);
                canvas.DrawRoundedRect(pillRect, isPillSel ? kSnesGlobeOutline : kSnesGlobeRoyalMid);
                const std::string_view pillTxt = kTargetPills[static_cast<std::size_t>(pillIdx)].second;
                const int pillW = canvas.MeasureTextWidth(pillTxt, 1);
                canvas.DrawText(pillRect.posX + (pillRect.width - pillW) / 2, pillRect.posY + 4,
                                pillTxt, kSnesGlobeOutline, 1);
                hitBoxes.push_back(UiHitBox{pillRect, UiHitTargetKind::SelectCustomSpriteTarget, pillIdx});
            }
            listY += 20;

            // EN: Option 0 clears/restores the target back to procedural rendering
            // ES: La opción 0 limpia o restaura el destino al renderizado procedural
            {
                const RectInt clearCard{objPanel.posX + 10, listY, objPanel.width - 20, 16};
                const bool isClearSel = (game.GetSelectedCustomSpriteId() == 0);
                canvas.FillRoundedRect(clearCard, isClearSel ? kSnesGlobeSpecular : kSnesGlobeCardBg);
                canvas.DrawRoundedRect(clearCard, isClearSel ? kSnesGlobeOutline : kSnesGlobeRoyalMid);
                canvas.DrawText(clearCard.posX + 8, clearCard.posY + 4,
                                PickLangText(lang, "0: Limpiar / Por defecto", "0: Clear / Default"),
                                kSnesGlobeOutline, 1);
                hitBoxes.push_back(UiHitBox{clearCard, UiHitTargetKind::SelectCustomSpriteSlot, 0});
                listY += 18;
            }

            const int spriteCount = game.GetCustomSpriteCount();
            if (spriteCount == 0) {
                canvas.DrawText(objPanel.posX + 12, listY + 4,
                                PickLangText(lang, "Sin imagenes en assets/sprites/custom", "No images in assets/sprites/custom"),
                                kSnesGlobeDeepShade, 1);
                listY += 18;
            } else {
                const int maxVisible = std::min(spriteCount, 5);
                for (int slotIdx = 1; slotIdx <= maxVisible; ++slotIdx) {
                    const RectInt spriteCard{objPanel.posX + 10, listY, objPanel.width - 20, 16};
                    const bool isSpriteSel = (game.GetSelectedCustomSpriteId() == slotIdx);
                    const bool hovered = spriteCard.Contains(mousePos.posX, mousePos.posY);
                    canvas.FillRoundedRect(spriteCard, isSpriteSel ? kSnesGlobeSpecular : (hovered ? kSnesGlobeCardHover : kSnesGlobeCardBg));
                    canvas.DrawRoundedRect(spriteCard, isSpriteSel ? kSnesGlobeOutline : kSnesGlobeRoyalMid);
                    if (const PixelImage* thumb = game.GetCustomSpriteImage(slotIdx)) {
                        canvas.BlitImageScaled(spriteCard.posX + 4, spriteCard.posY + 2, 12, 12, *thumb);
                    }
                    canvas.DrawText(spriteCard.posX + 20, spriteCard.posY + 4,
                                    TruncateLabel(game.GetCustomSpriteName(slotIdx), 26),
                                    kSnesGlobeOutline, 1);
                    hitBoxes.push_back(UiHitBox{spriteCard, UiHitTargetKind::SelectCustomSpriteSlot, slotIdx});
                    listY += 17;
                }
            }

            if (activeTarget == CustomSpriteApplyTarget::FloorTile ||
                activeTarget == CustomSpriteApplyTarget::WallSegment ||
                activeTarget == CustomSpriteApplyTarget::WallpaperFace) {
                const RectInt fillAllBtn{objPanel.posX + 12, listY + 2, objPanel.width - 24, 18};
                canvas.FillRoundedRect(fillAllBtn, fillAllBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
                canvas.DrawRoundedRect(fillAllBtn, kSnesGlobeOutline);
                const std::string_view fillLabel = PickLangText(lang, "Aplicar sprite a todo", "Apply sprite to all");
                const int fillW = canvas.MeasureTextWidth(fillLabel, 1);
                DrawSnesShadowText(canvas, fillAllBtn.posX + (fillAllBtn.width - fillW) / 2, fillAllBtn.posY + 5,
                                   fillLabel, ColorRGBA{255, 255, 255, 255});
                hitBoxes.push_back(UiHitBox{fillAllBtn, UiHitTargetKind::HomeBuildFillAll, 0});
                listY += 22;
            } else if (game.GetSelectedCustomObjectIndex() >= 0) {
                const RectInt delBtn{objPanel.posX + 12, listY + 2, objPanel.width - 24, 18};
                canvas.FillRoundedRect(delBtn, ColorRGBA{176, 48, 56, 255});
                canvas.DrawRoundedRect(delBtn, kSnesGlobeOutline);
                const std::string_view delLabel = PickLangText(lang, "Eliminar sprite seleccionado", "Delete selected sprite");
                const int delW = canvas.MeasureTextWidth(delLabel, 1);
                DrawSnesShadowText(canvas, delBtn.posX + (delBtn.width - delW) / 2, delBtn.posY + 5,
                                   delLabel, ColorRGBA{255, 255, 255, 255});
                hitBoxes.push_back(UiHitBox{delBtn, UiHitTargetKind::DeleteCustomSpriteObject, 0});
            }
        }
    } else {
    const RectInt laptopBtn{objPanel.posX + 12, listY, objPanel.width - 24, 32};
    const bool laptopHover = laptopBtn.Contains(mousePos.posX, mousePos.posY);
    const bool laptopSelected = (editMode && heldObject == kHomePlacementLaptop);
    canvas.FillRoundedRect(laptopBtn, laptopSelected ? kSnesGlobeSkyLight : (laptopHover ? kSnesGlobeSlotHover : kSnesGlobeSlotFill));
    canvas.DrawRoundedRect(laptopBtn, laptopSelected ? kSnesGlobeSpecular : kSnesGlobeOutline);
    DrawSnesShadowText(canvas, laptopBtn.posX + 10, laptopBtn.posY + 6,
                       game.CanUseHomeItemInRoom(HomeItemKind::ProDeskPc)
                           ? PickLangText(lang, "Laptop Pro", "Pro Laptop")
                           : PickLangText(lang, "Laptop de Trabajo", "Work Laptop"),
                       ColorRGBA{255, 255, 255, 255});
    DrawSnesShadowText(canvas, laptopBtn.posX + 10, laptopBtn.posY + 18,
                       editMode ? PickLangText(lang, "Clic para mover Laptop", "Click to move Laptop")
                                : PickLangText(lang, "Abrir escritorio del PC", "Open PC Desktop"),
                       kSnesGlobeSpecular);
    hitBoxes.push_back(UiHitBox{laptopBtn, UiHitTargetKind::HomeInteractObject, kHomePlacementLaptop});
    listY += 36;

    if (editMode) {
        // EN: Edit tools row (Move, Eyedropper, Rotate, Delete, Color Swap)
        // ES: Fila de herramientas de edición (Mover, Gotero, Rotar, Eliminar, Color)
        const BuilderEditTool activeTool = game.GetBuilderEditTool();
        const std::array<std::pair<BuilderEditTool, std::string_view>, 5> kEditTools = {{
            {BuilderEditTool::Move,       PickLangText(lang, "Mover",  "Move")},
            {BuilderEditTool::Eyedropper, PickLangText(lang, "Gotero", "Pick")},
            {BuilderEditTool::Rotate,     PickLangText(lang, "Rotar",  "Rot")},
            {BuilderEditTool::Delete,     PickLangText(lang, "Borrar", "Del")},
            {BuilderEditTool::ColorTint,  PickLangText(lang, "Color",  "Tint")}
        }};
        for (int toolIdx = 0; toolIdx < 5; ++toolIdx) {
            const RectInt toolBtn{objPanel.posX + 8 + toolIdx * 51, listY, 49, 17};
            const bool isToolSel = (activeTool == kEditTools[static_cast<std::size_t>(toolIdx)].first);
            canvas.FillRoundedRect(toolBtn, isToolSel ? kSnesGlobeSpecular : (toolBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeCardHover : kSnesGlobeCardBg));
            canvas.DrawRoundedRect(toolBtn, isToolSel ? kSnesGlobeOutline : kSnesGlobeRoyalMid);
            const std::string_view tLabel = kEditTools[static_cast<std::size_t>(toolIdx)].second;
            const int tW = canvas.MeasureTextWidth(tLabel, 1);
            canvas.DrawText(toolBtn.posX + (toolBtn.width - tW) / 2, toolBtn.posY + 5, tLabel, kSnesGlobeOutline, 1);
            hitBoxes.push_back(UiHitBox{toolBtn, UiHitTargetKind::BuilderSelectEditTool, toolIdx});
        }
        listY += 20;

        // EN: Clipboard & duplication row (Copy, Paste, Duplicate)
        // ES: Fila de portapapeles y duplicación (Copiar, Pegar, Duplicar)
        const RectInt copyBtn{objPanel.posX + 10, listY, 80, 17};
        const RectInt pasteBtn{objPanel.posX + 94, listY, 80, 17};
        const RectInt dupBtn{objPanel.posX + 178, listY, 80, 17};
        auto drawMiniAction = [&](const RectInt& rect, const std::string_view label, const UiHitTargetKind target) {
            canvas.FillRoundedRect(rect, rect.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
            canvas.DrawRoundedRect(rect, kSnesGlobeOutline);
            const int lblW = canvas.MeasureTextWidth(label, 1);
            DrawSnesShadowText(canvas, rect.posX + (rect.width - lblW) / 2, rect.posY + 5, label, ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(UiHitBox{rect, target, 0});
        };
        drawMiniAction(copyBtn, PickLangText(lang, "Copiar", "Copy"), UiHitTargetKind::BuilderCopyObject);
        drawMiniAction(pasteBtn, PickLangText(lang, "Pegar", "Paste"), UiHitTargetKind::BuilderPasteObject);
        drawMiniAction(dupBtn, PickLangText(lang, "Duplicar", "Dup"), UiHitTargetKind::BuilderDuplicateObject);
        listY += 20;

        const RectInt deskBtn{objPanel.posX + 10, listY, 78, 20};
        const bool deskSel = (heldObject == static_cast<int>(HomeItemKind::ProDeskPc));
        canvas.FillRoundedRect(deskBtn, deskSel ? kSnesGlobeSpecular : (deskBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeCardHover : kSnesGlobeCardBg));
        canvas.DrawRoundedRect(deskBtn, kSnesGlobeOutline);
        canvas.DrawText(deskBtn.posX + 6, deskBtn.posY + 6, PickLangText(lang, "Escritorio", "Desk"), kSnesGlobeOutline, 1);
        hitBoxes.push_back(UiHitBox{deskBtn, UiHitTargetKind::HomeInteractObject, static_cast<int>(HomeItemKind::ProDeskPc)});

        const RectInt chairBtn{deskBtn.posX + deskBtn.width + 6, listY, 76, 20};
        const bool chairSel = (heldObject == kHomePlacementChair);
        canvas.FillRoundedRect(chairBtn, chairSel ? kSnesGlobeSpecular : (chairBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeCardHover : kSnesGlobeCardBg));
        canvas.DrawRoundedRect(chairBtn, kSnesGlobeOutline);
        canvas.DrawText(chairBtn.posX + 20, chairBtn.posY + 6, PickLangText(lang, "Silla", "Chair"), kSnesGlobeOutline, 1);
        hitBoxes.push_back(UiHitBox{chairBtn, UiHitTargetKind::HomeInteractObject, kHomePlacementChair});

        const RectInt rotateBtn{chairBtn.posX + chairBtn.width + 6, listY, 82, 20};
        canvas.FillRoundedRect(rotateBtn, rotateBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
        canvas.DrawRoundedRect(rotateBtn, kSnesGlobeOutline);
        DrawSnesShadowText(canvas, rotateBtn.posX + 10, rotateBtn.posY + 6, PickLangText(lang, "Rotar [R]", "Rotate [R]"),
                           ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{rotateBtn, UiHitTargetKind::RotateHeldHomeObject, 0});
        listY += 23;

        const RectInt backLayerBtn{objPanel.posX + 10, listY, 121, 19};
        canvas.FillRoundedRect(backLayerBtn, backLayerBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeCardHover : kSnesGlobeCardBg);
        canvas.DrawRoundedRect(backLayerBtn, kSnesGlobeOutline);
        canvas.DrawText(backLayerBtn.posX + 22, backLayerBtn.posY + 5, PickLangText(lang, "Atrás [Q]", "Back [Q]"), kSnesGlobeOutline, 1);
        hitBoxes.push_back(UiHitBox{backLayerBtn, UiHitTargetKind::SendHomeObjectBackward, 0});

        const RectInt fwdLayerBtn{backLayerBtn.posX + backLayerBtn.width + 6, listY, 121, 19};
        canvas.FillRoundedRect(fwdLayerBtn, fwdLayerBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeCardHover : kSnesGlobeCardBg);
        canvas.DrawRoundedRect(fwdLayerBtn, kSnesGlobeOutline);
        canvas.DrawText(fwdLayerBtn.posX + 16, fwdLayerBtn.posY + 5, PickLangText(lang, "Adelante [E]", "Forward [E]"), kSnesGlobeOutline, 1);
        hitBoxes.push_back(UiHitBox{fwdLayerBtn, UiHitTargetKind::BringHomeObjectForward, 0});
        listY += 22;
    }

    const auto catalog = GetHomeCatalog();
    const int itemRowH = editMode ? 20 : 28;
    const int itemRowStep = editMode ? 22 : 32;
    const int itemTextY = editMode ? 6 : 10;
    for (const HomeCatalogItem& item : catalog) {
        if (item.itemKind == HomeItemKind::ProDeskPc || !game.CanUseHomeItemInRoom(item.itemKind)) {
            continue;
        }
        const RectInt objBtn{objPanel.posX + 12, listY, objPanel.width - 24, itemRowH};
        const bool isHovered = objBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(objBtn, isHovered ? kSnesGlobeCardHover : kSnesGlobeCardBg);
        canvas.DrawRoundedRect(objBtn, isHovered ? kSnesGlobeSpecular : kSnesGlobeOutline);
        canvas.DrawText(objBtn.posX + 10, objBtn.posY + itemTextY,
                        PickLangText(lang, item.itemTitle, item.itemTitleEn), kSnesGlobeOutline, 1);
        canvas.DrawText(objBtn.posX + objBtn.width - 78, objBtn.posY + itemTextY,
                        PickLangText(lang, "Interactuar", "Interact"), kSnesGlobeDeepShade, 1);
        hitBoxes.push_back(UiHitBox{objBtn, UiHitTargetKind::HomeInteractObject,
                                    static_cast<int>(item.itemKind)});
        listY += itemRowStep;
    }
    }

    const int noteHeight = buildMode ? 24 : 30;
    if (buildMode || editMode) {
        // EN: 12-swatch Color Swapping palette bar above the bottom status box
        // ES: Barra de paleta de 12 colores para Color Swapping sobre el cuadro de estado inferior
        const int colorBarY = objPanel.posY + objPanel.height - noteHeight - 28;
        DrawSnesShadowText(canvas, objPanel.posX + 12, colorBarY - 10,
                           PickLangText(lang, "COLOR SWAP:", "COLOR SWAP:"), ColorRGBA{186, 232, 252, 255});
        const int selectedSwatch = game.GetSelectedBuilderColorIndex();
        for (std::size_t swIdx = 0; swIdx < kBuilderColorSwatches.size(); ++swIdx) {
            const RectInt swRect{objPanel.posX + 12 + static_cast<int>(swIdx) * 20, colorBarY, 18, 16};
            const bool isSwSel = (static_cast<int>(swIdx) == selectedSwatch);
            canvas.FillRoundedRect(swRect, kBuilderColorSwatches[swIdx]);
            canvas.DrawRoundedRect(swRect, isSwSel ? ColorRGBA{255, 255, 255, 255} : kSnesGlobeOutline);
            if (swIdx == 0) {
                canvas.DrawText(swRect.posX + 6, swRect.posY + 4, "0", kSnesGlobeOutline, 1);
            }
            hitBoxes.push_back(UiHitBox{swRect, UiHitTargetKind::BuilderSelectColorSwap, static_cast<int>(swIdx)});
        }
    }
    const RectInt noteBox{objPanel.posX + 12, objPanel.posY + objPanel.height - noteHeight - 6,
                          objPanel.width - 24, noteHeight};
    canvas.FillRoundedRect(noteBox, kSnesGlobeCardBg);
    canvas.DrawRoundedRect(noteBox, kSnesGlobeOutline);
    const std::string_view noteText = buildMode
        ? (game.GetFeedbackBanner().empty()
               ? PickLangText(lang, "Clic en el mapa para construir o pintar.", "Click on the room to build or paint.")
               : std::string_view(game.GetFeedbackBanner()))
        : std::string_view(game.GetHomeInteractionNote());
    canvas.DrawWrappedText(noteBox.posX + 8, noteBox.posY + 6, noteBox.width - 16,
                           noteText, kSnesGlobeOutline, 2);
}

void GameRenderer::RenderSimsBuilderHud(PixelCanvas& canvas, const SupportGame& game,
                                        const PointInt mousePos, std::vector<UiHitBox>& hitBoxes,
                                        const int gridW, const int gridD,
                                        const float homeZoom, const int heldObject) const {
    const GameLanguage lang = game.GetLanguage();
    const bool buildMode = game.IsHomeBuildMode();
    const bool editMode = game.IsHomeEditMode();
    const bool objectsDrawerOpen = game.IsHomeObjectsDrawerOpen();
    const bool showCatalog = (buildMode || editMode || objectsDrawerOpen);

    // EN: Sims-inspired frosted translucent palette with signature emerald-green build accents
    // ES: Paleta translúcida esmerilada estilo Los Sims con acentos verde esmeralda
    constexpr ColorRGBA kSimsPanelBg{244, 248, 253, 186};
    constexpr ColorRGBA kSimsPanelBorder{168, 188, 212, 220};
    constexpr ColorRGBA kSimsPanelInner{228, 237, 247, 196};
    constexpr ColorRGBA kSimsCardBg{255, 255, 255, 206};
    constexpr ColorRGBA kSimsCardHover{219, 236, 254, 224};
    constexpr ColorRGBA kSimsGreen{38, 176, 108, 240};
    constexpr ColorRGBA kSimsGreenLight{214, 247, 228, 224};
    constexpr ColorRGBA kSimsTextDark{34, 48, 68, 255};
    constexpr ColorRGBA kSimsTextMuted{92, 112, 138, 255};

    auto drawFrostedPill = [&](const RectInt& rect) {
        canvas.FillRoundedRect(RectInt{rect.posX + 1, rect.posY + 2, rect.width, rect.height},
                               ColorRGBA{10, 18, 32, 64});
        canvas.FillRoundedRect(rect, kSimsPanelBg);
        canvas.DrawRoundedRect(rect, kSimsPanelBorder);
        canvas.FillRect(RectInt{rect.posX + 2, rect.posY + 1, rect.width - 4, 1},
                        ColorRGBA{255, 255, 255, 170});
    };

    std::string hoveredTooltip;

    auto drawSimsBtn = [&](const RectInt& rect, const std::string_view label,
                           const UiHitTargetKind target, const int payload,
                           const bool active, const bool enabled = true,
                           const std::string_view tooltipText = {}) {
        const bool isPointInside = rect.Contains(mousePos.posX, mousePos.posY);
        if (isPointInside && !tooltipText.empty()) {
            hoveredTooltip = std::string(tooltipText);
        }
        const bool hovered = enabled && isPointInside;
        const ColorRGBA fillColor = !enabled
            ? kSimsPanelInner
            : (active ? kSimsGreenLight : (hovered ? kSimsCardHover : kSimsCardBg));
        const ColorRGBA borderColor = active ? kSimsGreen : kSimsPanelBorder;
        const ColorRGBA textColor = !enabled ? kSimsTextMuted : kSimsTextDark;
        canvas.FillRoundedRect(rect, fillColor);
        canvas.DrawRoundedRect(rect, borderColor);
        const int labelW = canvas.MeasureTextWidth(label, 1);
        canvas.DrawText(rect.posX + (rect.width - labelW) / 2,
                        rect.posY + (rect.height - 7) / 2,
                        label, textColor, 1);
        if (enabled) {
            hitBoxes.push_back(UiHitBox{rect, target, payload});
        }
    };

    auto drawSimsIconBtn = [&](const RectInt& rect, const PixelSprites::BuilderToolbarIconKind iconKind,
                               const UiHitTargetKind target, const int payload,
                               const bool active, const bool enabled = true,
                               const bool greenAccent = false,
                               const std::string_view tooltipText = {}) {
        const bool isPointInside = rect.Contains(mousePos.posX, mousePos.posY);
        if (isPointInside && !tooltipText.empty()) {
            hoveredTooltip = std::string(tooltipText);
        }
        const bool hovered = enabled && isPointInside;
        const ColorRGBA fillColor = !enabled
            ? kSimsPanelInner
            : (greenAccent ? (hovered ? ColorRGBA{52, 205, 130, 255} : kSimsGreen)
                           : (active ? kSimsGreenLight : (hovered ? kSimsCardHover : kSimsCardBg)));
        const ColorRGBA borderColor = greenAccent
            ? ColorRGBA{24, 128, 76, 255}
            : (active ? kSimsGreen : kSimsPanelBorder);
        const ColorRGBA iconInk = !enabled
            ? kSimsTextMuted
            : (greenAccent ? ColorRGBA{255, 255, 255, 255} : kSimsTextDark);
        canvas.FillRoundedRect(rect, fillColor);
        canvas.DrawRoundedRect(rect, borderColor);
        PixelSprites::DrawBuilderIcon12(
            canvas,
            rect.posX + (rect.width - 12) / 2,
            rect.posY + (rect.height - 12) / 2,
            iconKind,
            iconInk);
        if (enabled) {
            hitBoxes.push_back(UiHitBox{rect, target, payload});
        }
    };

    // EN: 1. Unified centered north toolbar (File | Tools | Undo/Redo | Clipboard | Camera | X/Y | Grid | Open Toggle)
    // ES: 1. Barra norte única centrada (Archivo | Herramientas | Deshacer | Portapapeles | Cámara | X/Y | Grilla | Abierto)
    const RectInt topBar{12, 6, 616, 22};
    drawFrostedPill(topBar);
    const int barBtnY = topBar.posY + 3;
    int barX = topBar.posX + 4;

    // EN: Left section: File dropdown + switch place icon
    // ES: Sección izquierda: desplegable Archivo + icono cambiar lugar
    const bool fileMenuOpen = game.IsBuilderFileMenuOpen();
    drawSimsBtn(RectInt{barX, barBtnY, 54, 16},
                fileMenuOpen ? PickLangText(lang, "Archivo ^", "File ^")
                             : PickLangText(lang, "Archivo v", "File v"),
                UiHitTargetKind::ToggleBuilderFileMenu, 0, fileMenuOpen, true,
                PickLangText(lang, "Menú Archivo", "File Menu"));
    barX += 56;
    drawSimsIconBtn(RectInt{barX, barBtnY, 18, 16},
                    PixelSprites::BuilderToolbarIconKind::SwitchPlace,
                    UiHitTargetKind::CycleExternalRoomPlace, 0, false, true, false,
                    PickLangText(lang, "Cambiar lugar", "Switch place"));
    barX += 19;
    canvas.FillRect(RectInt{barX + 1, barBtnY + 1, 1, 14}, kSimsPanelBorder);
    barX += 5;

    // EN: Center section: 2D pixel-art icons for Edit tools, Undo/Redo, Clipboard
    // ES: Sección central: iconos pixel-art 2D para herramientas, Deshacer/Rehacer, portapapeles
    const BuilderEditTool activeTool = game.GetBuilderEditTool();
    struct TopToolEntry {
        BuilderEditTool tool;
        PixelSprites::BuilderToolbarIconKind icon;
        std::string_view tipEs;
        std::string_view tipEn;
    };
    const std::array<TopToolEntry, 5> kTopTools = {{
        {BuilderEditTool::Move,       PixelSprites::BuilderToolbarIconKind::MoveArrows,   "Mover objeto",              "Move object"},
        {BuilderEditTool::Eyedropper, PixelSprites::BuilderToolbarIconKind::Eyedropper,   "Gotero (copiar estilo)",    "Eyedropper (pick style)"},
        {BuilderEditTool::Rotate,     PixelSprites::BuilderToolbarIconKind::RotateArrow,  "Rotar objeto [R]",          "Rotate object [R]"},
        {BuilderEditTool::Delete,     PixelSprites::BuilderToolbarIconKind::HammerDelete, "Demoler / Eliminar elemento", "Demolish / Delete element"},
        {BuilderEditTool::ColorTint,  PixelSprites::BuilderToolbarIconKind::ColorPalette, "Pintar color (Color Swap)", "Apply color (Color Swap)"}
    }};
    for (int toolIdx = 0; toolIdx < 5; ++toolIdx) {
        const auto& entry = kTopTools[static_cast<std::size_t>(toolIdx)];
        const bool isSel = (game.IsHomeEditMode() && activeTool == entry.tool);
        drawSimsIconBtn(RectInt{barX, barBtnY, 19, 16},
                        entry.icon,
                        UiHitTargetKind::BuilderSelectEditTool, toolIdx, isSel, true, false,
                        PickLangText(lang, entry.tipEs, entry.tipEn));
        barX += 20;
    }
    canvas.FillRect(RectInt{barX + 1, barBtnY + 1, 1, 14}, kSimsPanelBorder);
    barX += 5;

    drawSimsIconBtn(RectInt{barX, barBtnY, 18, 16},
                    PixelSprites::BuilderToolbarIconKind::UndoArrow,
                    UiHitTargetKind::BuilderUndo, 0, false, game.CanUndoRoomCommand(), false,
                    PickLangText(lang, "Deshacer [Ctrl+Z]", "Undo [Ctrl+Z]"));
    barX += 19;
    drawSimsIconBtn(RectInt{barX, barBtnY, 18, 16},
                    PixelSprites::BuilderToolbarIconKind::RedoArrow,
                    UiHitTargetKind::BuilderRedo, 0, false, game.CanRedoRoomCommand(), false,
                    PickLangText(lang, "Rehacer [Ctrl+Y]", "Redo [Ctrl+Y]"));
    barX += 19;
    canvas.FillRect(RectInt{barX + 1, barBtnY + 1, 1, 14}, kSimsPanelBorder);
    barX += 5;

    drawSimsIconBtn(RectInt{barX, barBtnY, 18, 16},
                    PixelSprites::BuilderToolbarIconKind::CopySheets,
                    UiHitTargetKind::BuilderCopyObject, 0, false, true, false,
                    PickLangText(lang, "Copiar [Ctrl+C]", "Copy [Ctrl+C]"));
    barX += 19;
    drawSimsIconBtn(RectInt{barX, barBtnY, 18, 16},
                    PixelSprites::BuilderToolbarIconKind::PasteBoard,
                    UiHitTargetKind::BuilderPasteObject, 0, false, true, false,
                    PickLangText(lang, "Pegar [Ctrl+V]", "Paste [Ctrl+V]"));
    barX += 19;
    drawSimsIconBtn(RectInt{barX, barBtnY, 18, 16},
                    PixelSprites::BuilderToolbarIconKind::DuplicatePlus,
                    UiHitTargetKind::BuilderDuplicateObject, 0, false, true, false,
                    PickLangText(lang, "Duplicar [Ctrl+D]", "Duplicate [Ctrl+D]"));
    barX += 19;
    canvas.FillRect(RectInt{barX + 1, barBtnY + 1, 1, 14}, kSimsPanelBorder);
    barX += 5;

    // EN: Camera zoom & Reset icon
    // ES: Zoom de cámara e icono de reiniciar
    drawSimsBtn(RectInt{barX, barBtnY, 15, 16}, "-",
                UiHitTargetKind::HomeZoomOutBtn, 0, false, true,
                PickLangText(lang, "Alejar cámara", "Zoom out"));
    barX += 16;
    const int zoomPct = static_cast<int>(homeZoom * 100.0F + 0.5F);
    const std::string zoomLabel = std::to_string(zoomPct / 100) + "." +
                                  std::to_string((zoomPct / 10) % 10) + "x";
    const int zoomW = canvas.MeasureTextWidth(zoomLabel, 1);
    canvas.DrawText(barX + (26 - zoomW) / 2, topBar.posY + 8,
                    zoomLabel, kSimsTextDark, 1);
    barX += 27;
    drawSimsBtn(RectInt{barX, barBtnY, 15, 16}, "+",
                UiHitTargetKind::HomeZoomInBtn, 0, false, true,
                PickLangText(lang, "Acercar cámara", "Zoom in"));
    barX += 18;
    drawSimsIconBtn(RectInt{barX, barBtnY, 19, 16},
                    PixelSprites::BuilderToolbarIconKind::ResetCycle,
                    UiHitTargetKind::ResetHomeLayoutBtn, 0, false, true, false,
                    PickLangText(lang, "Reiniciar objetos", "Reset objects"));
    barX += 20;
    canvas.FillRect(RectInt{barX + 1, barBtnY + 1, 1, 14}, kSimsPanelBorder);
    barX += 5;

    // EN: Grid Size text boxes (X, Y) + Grid Visibility checkbox + Open/Closed Toggle Switch
    // ES: Cajas de texto (X, Y) + checkbox Ver Grillas + Toggle Switch Abierto/Cerrado
    const auto focusedField = game.GetBuilderGridFocusedField();
    const bool blinkCursor = (std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.55F);
    auto drawGridTextBox = [&](const int boxX, const std::string_view prefix,
                               const int currentValue, const SupportGame::BuilderGridInputField field,
                               const UiHitTargetKind target) {
        canvas.DrawText(boxX, topBar.posY + 8, prefix, kSimsTextMuted, 1);
        const RectInt inputBox{boxX + 11, barBtnY, 21, 16};
        const bool isFocused = (focusedField == field);
        const bool hovered = inputBox.Contains(mousePos.posX, mousePos.posY);
        if (hovered) {
            hoveredTooltip = (field == SupportGame::BuilderGridInputField::WidthX)
                ? PickLangText(lang, "Ancho del mapa en celdas (X)", "Map width in cells (X)")
                : PickLangText(lang, "Largo del mapa en celdas (Y)", "Map depth in cells (Y)");
        }
        canvas.FillRoundedRect(inputBox, isFocused ? ColorRGBA{255, 255, 255, 255}
                                                   : (hovered ? kSimsCardHover : kSimsCardBg));
        canvas.DrawRoundedRect(inputBox, isFocused ? kSimsGreen : kSimsPanelBorder);
        std::string displayStr = isFocused
            ? game.GetBuilderGridInputText()
            : std::to_string(currentValue);
        if (isFocused && blinkCursor) {
            displayStr.push_back('_');
        }
        canvas.DrawText(inputBox.posX + 3, inputBox.posY + 5, displayStr, kSimsTextDark, 1);
        hitBoxes.push_back(UiHitBox{inputBox, target, 0});
    };

    drawGridTextBox(barX, "X:", gridW,
                    SupportGame::BuilderGridInputField::WidthX, UiHitTargetKind::FocusBuilderGridWidthX);
    barX += 35;
    drawGridTextBox(barX, "Y:", gridD,
                    SupportGame::BuilderGridInputField::DepthY, UiHitTargetKind::FocusBuilderGridDepthY);
    barX += 36;

    const bool gridVisible = game.IsBuilderGridVisible();
    const RectInt gridCheckHit{barX, barBtnY, 48, 16};
    if (gridCheckHit.Contains(mousePos.posX, mousePos.posY)) {
        hoveredTooltip = PickLangText(lang, "Mostrar u ocultar grillas", "Show or hide grid lines");
        canvas.FillRoundedRect(gridCheckHit, kSimsCardHover);
    }
    const RectInt gridCheckBox{gridCheckHit.posX + 2, gridCheckHit.posY + 3, 10, 10};
    canvas.FillRoundedRect(gridCheckBox, gridVisible ? kSimsGreen : kSimsCardBg);
    canvas.DrawRoundedRect(gridCheckBox, gridVisible ? ColorRGBA{24, 128, 76, 255} : kSimsPanelBorder);
    if (gridVisible) {
        constexpr ColorRGBA kCheckInk{255, 255, 255, 255};
        canvas.PutPixel(gridCheckBox.posX + 2, gridCheckBox.posY + 5, kCheckInk);
        canvas.PutPixel(gridCheckBox.posX + 3, gridCheckBox.posY + 6, kCheckInk);
        canvas.PutPixel(gridCheckBox.posX + 4, gridCheckBox.posY + 7, kCheckInk);
        canvas.PutPixel(gridCheckBox.posX + 5, gridCheckBox.posY + 6, kCheckInk);
        canvas.PutPixel(gridCheckBox.posX + 6, gridCheckBox.posY + 5, kCheckInk);
        canvas.PutPixel(gridCheckBox.posX + 7, gridCheckBox.posY + 4, kCheckInk);
        canvas.PutPixel(gridCheckBox.posX + 8, gridCheckBox.posY + 3, kCheckInk);
    }
    canvas.DrawText(gridCheckBox.posX + 13, gridCheckHit.posY + 5,
                    PickLangText(lang, "Grilla", "Grid"), kSimsTextDark, 1);
    hitBoxes.push_back(UiHitBox{gridCheckHit, UiHitTargetKind::ToggleBuilderGridVisible, 0});
    barX += 51;

    const bool isOpenNow = game.IsRoomOpenArea();
    const RectInt openSwitchHit{barX, barBtnY, 70, 16};
    const bool switchHovered = openSwitchHit.Contains(mousePos.posX, mousePos.posY);
    if (switchHovered) {
        hoveredTooltip = PickLangText(lang, "Alternar lugar Abierto / Cerrado", "Toggle Open / Closed area");
    }
    const RectInt switchTrack{openSwitchHit.posX + 1, openSwitchHit.posY + 2, 24, 12};
    canvas.FillRoundedRect(switchTrack,
                           isOpenNow ? kSimsGreen
                                     : (switchHovered ? ColorRGBA{162, 178, 198, 255}
                                                      : ColorRGBA{148, 163, 184, 255}));
    canvas.DrawRoundedRect(switchTrack,
                           isOpenNow ? ColorRGBA{24, 128, 76, 255} : ColorRGBA{116, 132, 154, 255});
    const RectInt switchKnob{isOpenNow ? (switchTrack.posX + 13) : (switchTrack.posX + 2),
                             switchTrack.posY + 2, 9, 8};
    canvas.FillRoundedRect(switchKnob, ColorRGBA{255, 255, 255, 255});
    canvas.DrawText(switchTrack.posX + 27, openSwitchHit.posY + 5,
                    isOpenNow ? PickLangText(lang, "Abierto", "Open")
                              : PickLangText(lang, "Cerrado", "Closed"),
                    kSimsTextDark, 1);
    hitBoxes.push_back(UiHitBox{openSwitchHit, UiHitTargetKind::ToggleRoomOpenArea, 0});

    // EN: 2. Left Sidebar Catalog with visual 20x20 thumbnails (Build & Objects)
    // ES: 2. Barra lateral izquierda de catálogo con miniaturas visuales 20x20 (Construir y Objetos)
    const int leftDockH = showCatalog ? 318 : 26;
    const RectInt leftCatalogDock{8, 34, 196, leftDockH};
    drawFrostedPill(leftCatalogDock);

    // EN: Top mode switcher tabs inside left sidebar (Build vs Objects)
    // ES: Pestañas superiores de modo en la barra lateral (Construir vs Objetos)
    drawSimsBtn(RectInt{leftCatalogDock.posX + 5, leftCatalogDock.posY + 4, 91, 18},
                PickLangText(lang, "CONSTR", "BUILD"),
                UiHitTargetKind::ToggleHomeBuildBtn, 0, buildMode, true,
                PickLangText(lang, "Modo Construir (paredes y suelo)", "Build Mode (walls & floor)"));
    drawSimsBtn(RectInt{leftCatalogDock.posX + 100, leftCatalogDock.posY + 4, 91, 18},
                PickLangText(lang, "OBJETOS", "OBJECTS"),
                UiHitTargetKind::ToggleHomeEditBtn, 0, editMode, true,
                PickLangText(lang, "Modo Objetos y Muebles", "Objects & Furniture Mode"));

    auto drawIsoDiamondThumb = [&](const int tx, const int ty, const ColorRGBA baseCol,
                                   const ColorRGBA hiCol, const ColorRGBA loCol,
                                   const int patternKind) {
        for (int ry = 0; ry < 20; ++ry) {
            for (int rx = 0; rx < 20; ++rx) {
                const int dx = std::abs(rx - 9);
                const int dy = std::abs(ry - 9);
                if (dx + dy * 2 > 18) {
                    continue;
                }
                ColorRGBA col = baseCol;
                if (patternKind == 1 && ((rx / 3 + ry / 2) & 1) == 0) {
                    col = hiCol; // Checker / Tile
                } else if (patternKind == 2 && (ry % 4 == 0)) {
                    col = loCol; // Planks / Track
                } else if (patternKind == 3 && ((rx * 3 + ry * 5) % 7 == 0)) {
                    col = hiCol; // Grass / Cobble speckle
                } else if (patternKind == 4 && (dx < 3 && dy < 2)) {
                    col = hiCol; // Center accent
                }
                canvas.PutPixel(tx + rx, ty + ry, col);
            }
        }
    };

    auto drawObjectThumb20 = [&](const int objPayload, const int tx, const int ty) {
        if (objPayload == kHomePlacementLaptop && homeObjectThumbs_[1].IsValid()) {
            canvas.BlitImage(tx - 2, ty - 2, homeObjectThumbs_[1]);
        } else if (objPayload == static_cast<int>(HomeItemKind::ProDeskPc) && homeObjectThumbs_[0].IsValid()) {
            canvas.BlitImage(tx - 2, ty - 2, homeObjectThumbs_[0]);
        } else if (objPayload == kHomePlacementChair && homeObjectThumbs_[2].IsValid()) {
            canvas.BlitImage(tx - 2, ty - 2, homeObjectThumbs_[2]);
        } else if (objPayload == static_cast<int>(HomeItemKind::CozyBed) && homeObjectThumbs_[3].IsValid()) {
            canvas.BlitImage(tx - 2, ty - 2, homeObjectThumbs_[3]);
        } else if (objPayload == static_cast<int>(HomeItemKind::WovenRug)) {
            drawIsoDiamondThumb(tx, ty, ColorRGBA{176, 78, 86, 255},
                                ColorRGBA{232, 194, 112, 255}, ColorRGBA{128, 48, 56, 255}, 4);
        } else if (objPayload == static_cast<int>(HomeItemKind::NightWindow)) {
            canvas.FillRect(RectInt{tx + 3, ty + 3, 14, 14}, ColorRGBA{24, 34, 68, 255});
            canvas.DrawRect(RectInt{tx + 3, ty + 3, 14, 14}, ColorRGBA{148, 92, 52, 255});
            canvas.PutPixel(tx + 6, ty + 6, ColorRGBA{252, 232, 132, 255});
            canvas.PutPixel(tx + 12, ty + 8, ColorRGBA{252, 232, 132, 255});
            canvas.PutPixel(tx + 9, ty + 12, ColorRGBA{252, 232, 132, 255});
        } else if (objPayload == static_cast<int>(HomeItemKind::Bookshelf) && homeObjectThumbs_[4].IsValid()) {
            canvas.BlitImage(tx - 2, ty - 2, homeObjectThumbs_[4]);
        } else if (objPayload == static_cast<int>(HomeItemKind::PottedPlant) && homeObjectThumbs_[5].IsValid()) {
            canvas.BlitImage(tx - 2, ty - 2, homeObjectThumbs_[5]);
        }
    };

    if (showCatalog) {
        const int catX = leftCatalogDock.posX + 8;
        const int catW = leftCatalogDock.width - 16;
        canvas.FillRect(RectInt{catX, leftCatalogDock.posY + 24, catW, 1}, kSimsPanelBorder);

        // EN: Helper to render a sprite-only catalog tile (43x30) with hover description tooltip
        // ES: Dibuja una tarjeta de catálogo solo con sprite (43x30) y descripción al pasar el cursor
        auto drawThumbCard = [&](const RectInt& cardRect,
                                 const std::string_view tooltip, const bool isSelected,
                                 const UiHitTargetKind target, const int payload,
                                 auto&& drawThumbFn) {
            const bool hovered = cardRect.Contains(mousePos.posX, mousePos.posY);
            if (hovered && !tooltip.empty()) {
                hoveredTooltip = std::string(tooltip);
            }
            canvas.FillRoundedRect(cardRect, isSelected ? kSimsGreenLight : (hovered ? kSimsCardHover : kSimsCardBg));
            canvas.DrawRoundedRect(cardRect, isSelected ? kSimsGreen : kSimsPanelBorder);
            drawThumbFn(cardRect.posX + (cardRect.width - 20) / 2,
                        cardRect.posY + (cardRect.height - 20) / 2);
            hitBoxes.push_back(UiHitBox{cardRect, target, payload});
        };

        if (buildMode) {
            const HomeBuildCategory activeCat = game.GetHomeBuildCategory();
            const std::array<std::pair<HomeBuildCategory, std::string_view>, 4> kBuildTabs = {{
                {HomeBuildCategory::Structure,     PickLangText(lang, "Pared",   "Wall")},
                {HomeBuildCategory::Wallpaper,     PickLangText(lang, "Tapiz",   "Paper")},
                {HomeBuildCategory::FloorTiles,    PickLangText(lang, "Suelo",   "Floor")},
                {HomeBuildCategory::CustomSprites, PickLangText(lang, "Sprites", "Sprites")}
            }};
            for (int tabIdx = 0; tabIdx < 4; ++tabIdx) {
                const bool isTabSel = (activeCat == kBuildTabs[static_cast<std::size_t>(tabIdx)].first);
                drawSimsBtn(RectInt{catX + tabIdx * 46, leftCatalogDock.posY + 28, 43, 15},
                            kBuildTabs[static_cast<std::size_t>(tabIdx)].second,
                            UiHitTargetKind::HomeBuildSelectCategory, tabIdx, isTabSel);
            }

            int gridTopY = leftCatalogDock.posY + 46;
            if (activeCat == HomeBuildCategory::Wallpaper ||
                activeCat == HomeBuildCategory::FloorTiles ||
                (activeCat == HomeBuildCategory::CustomSprites &&
                 (game.GetSelectedCustomSpriteTarget() == CustomSpriteApplyTarget::FloorTile ||
                  game.GetSelectedCustomSpriteTarget() == CustomSpriteApplyTarget::WallSegment ||
                  game.GetSelectedCustomSpriteTarget() == CustomSpriteApplyTarget::WallpaperFace))) {
                drawSimsBtn(RectInt{catX, gridTopY, catW, 14},
                            PickLangText(lang, "LLENAR TODO EL LUGAR", "FILL ENTIRE PLACE"),
                            UiHitTargetKind::HomeBuildFillAll, 0, false, true,
                            PickLangText(lang, "Aplicar estilo a toda el área", "Apply style to entire area"));
                gridTopY += 17;
            }

            if (activeCat == HomeBuildCategory::Structure) {
                const auto catalog = GetWallBuildCatalog();
                int cardSlotIdx = 0;
                for (std::size_t idx = 0; idx < catalog.size(); ++idx) {
                    const WallSegmentKind wKind = catalog[idx].wallKind;
                    if (wKind == WallSegmentKind::None) {
                        continue;
                    }
                    const int colIdx = cardSlotIdx % 4;
                    const int rowIdx = cardSlotIdx / 4;
                    ++cardSlotIdx;
                    const RectInt cardRect{catX + colIdx * 46, gridTopY + rowIdx * 33, 43, 30};
                    const std::string_view title = PickLangText(lang, catalog[idx].titleEs, catalog[idx].titleEn);
                    drawThumbCard(cardRect, title,
                                  game.GetSelectedWallTool() == wKind,
                                  UiHitTargetKind::HomeBuildSelectTool, static_cast<int>(idx),
                                  [&](const int tx, const int ty) {
                        constexpr ColorRGBA kWallFace{224, 214, 194, 255};
                        constexpr ColorRGBA kWallShade{178, 166, 148, 255};
                        constexpr ColorRGBA kWoodCol{148, 92, 52, 255};
                        if (wKind == WallSegmentKind::ColumnWall) {
                            canvas.FillRect(RectInt{tx + 7, ty + 2, 6, 16}, kWallFace);
                            canvas.FillRect(RectInt{tx + 6, ty + 2, 8, 2}, kWallShade);
                            canvas.FillRect(RectInt{tx + 6, ty + 16, 8, 2}, kWallShade);
                        } else if (wKind == WallSegmentKind::HalfWall) {
                            canvas.FillRect(RectInt{tx + 2, ty + 10, 16, 8}, kWallFace);
                            canvas.FillRect(RectInt{tx + 2, ty + 9, 16, 2}, kWoodCol);
                        } else {
                            canvas.FillRect(RectInt{tx + 2, ty + 3, 16, 15}, kWallFace);
                            canvas.FillRect(RectInt{tx + 2, ty + 3, 16, 2}, kWallShade);
                            if (wKind == WallSegmentKind::WindowWall) {
                                canvas.FillRect(RectInt{tx + 5, ty + 6, 10, 7}, ColorRGBA{96, 178, 232, 255});
                                canvas.DrawRect(RectInt{tx + 5, ty + 6, 10, 7}, kWoodCol);
                            } else if (wKind == WallSegmentKind::DoorWall) {
                                canvas.FillRect(RectInt{tx + 6, ty + 6, 8, 12}, kWoodCol);
                                canvas.PutPixel(tx + 12, ty + 12, ColorRGBA{234, 179, 8, 255});
                            } else if (wKind == WallSegmentKind::ArchWall) {
                                canvas.FillRect(RectInt{tx + 6, ty + 7, 8, 11}, ColorRGBA{46, 58, 78, 255});
                                canvas.FillRect(RectInt{tx + 7, ty + 6, 6, 1}, ColorRGBA{46, 58, 78, 255});
                            }
                        }
                    });
                }
            } else if (activeCat == HomeBuildCategory::Wallpaper) {
                const auto catalog = GetWallpaperCatalog();
                const std::array<std::array<ColorRGBA, 2>, kWallpaperStyleCount> kPaperColors = {{
                    {{ColorRGBA{236, 228, 212, 255}, ColorRGBA{214, 204, 188, 255}}},
                    {{ColorRGBA{174, 212, 238, 255}, ColorRGBA{138, 186, 222, 255}}},
                    {{ColorRGBA{168, 202, 168, 255}, ColorRGBA{128, 172, 132, 255}}},
                    {{ColorRGBA{176, 86, 66, 255},   ColorRGBA{214, 198, 182, 255}}},
                    {{ColorRGBA{152, 100, 62, 255},  ColorRGBA{118, 74, 44, 255}}},
                    {{ColorRGBA{40, 48, 88, 255},    ColorRGBA{86, 104, 164, 255}}}
                }};
                for (std::size_t idx = 0; idx < catalog.size(); ++idx) {
                    const int colIdx = static_cast<int>(idx % 4U);
                    const int rowIdx = static_cast<int>(idx / 4U);
                    const RectInt cardRect{catX + colIdx * 46, gridTopY + rowIdx * 33, 43, 30};
                    const std::string_view title = PickLangText(lang, catalog[idx].titleEs, catalog[idx].titleEn);
                    drawThumbCard(cardRect, title,
                                  game.GetSelectedWallpaper() == catalog[idx].wallpaperKind,
                                  UiHitTargetKind::HomeBuildSelectTool, static_cast<int>(idx),
                                  [&, idx](const int tx, const int ty) {
                        const ColorRGBA baseC = kPaperColors[idx][0];
                        const ColorRGBA accC = kPaperColors[idx][1];
                        canvas.FillRect(RectInt{tx + 2, ty + 2, 16, 16}, baseC);
                        for (int sy = 4; sy < 17; sy += 4) {
                            canvas.FillRect(RectInt{tx + 2, ty + sy, 16, 1}, accC);
                        }
                        canvas.FillRect(RectInt{tx + 2, ty + 16, 16, 2}, accC);
                    });
                }
            } else if (activeCat == HomeBuildCategory::FloorTiles) {
                // EN: Dedicated Floor Cell placement / removal bar directly above tile styles
                // ES: Barra dedicada para colocar / quitar celdas de piso arriba de las baldosas
                drawSimsBtn(RectInt{catX, gridTopY, 88, 15},
                            PickLangText(lang, "+ CELDA", "+ CELL"),
                            UiHitTargetKind::HomeBuildSelectTool, 10,
                            game.GetSelectedTileFloor() == TileFloorKind::InheritGlobal, true,
                            PickLangText(lang, "Colocar celdas de piso donde iran baldosas (clic largo)",
                                         "Place floor cells for tiles (long click)"));
                drawSimsBtn(RectInt{catX + 92, gridTopY, 88, 15},
                            PickLangText(lang, "- CELDA", "- CELL"),
                            UiHitTargetKind::HomeBuildSelectTool, 11,
                            game.GetSelectedTileFloor() == TileFloorKind::EmptyVoid, true,
                            PickLangText(lang, "Quitar celdas de piso (clic largo)",
                                         "Remove floor cells (long click)"));
                gridTopY += 18;

                const auto catalog = GetTileFloorCatalog();
                struct TileThumbSpec { ColorRGBA base; ColorRGBA hi; ColorRGBA lo; int pat; };
                const std::array<TileThumbSpec, kTileFloorKindCount> kTileSpecs = {{
                    {ColorRGBA{164, 110, 64, 255},  ColorRGBA{186, 130, 82, 255},  ColorRGBA{128, 82, 46, 255},  2},
                    {ColorRGBA{236, 236, 242, 255}, ColorRGBA{176, 184, 198, 255}, ColorRGBA{140, 148, 164, 255},1},
                    {ColorRGBA{188, 98, 72, 255},   ColorRGBA{210, 118, 90, 255},  ColorRGBA{150, 74, 52, 255},  1},
                    {ColorRGBA{58, 108, 168, 255},  ColorRGBA{232, 204, 112, 255}, ColorRGBA{38, 76, 124, 255},  4},
                    {ColorRGBA{118, 124, 138, 255}, ColorRGBA{148, 154, 168, 255}, ColorRGBA{88, 94, 108, 255},  3},
                    {ColorRGBA{168, 78, 96, 255},   ColorRGBA{194, 102, 122, 255}, ColorRGBA{136, 56, 74, 255},  4},
                    {ColorRGBA{74, 146, 58, 255},   ColorRGBA{104, 182, 78, 255},  ColorRGBA{54, 112, 42, 255},  3},
                    {ColorRGBA{196, 84, 62, 255},   ColorRGBA{242, 242, 242, 255}, ColorRGBA{156, 62, 46, 255},  2},
                    {ColorRGBA{58, 62, 72, 255},    ColorRGBA{234, 196, 64, 255},  ColorRGBA{40, 44, 52, 255},   4},
                    {ColorRGBA{56, 156, 214, 255},  ColorRGBA{136, 216, 248, 255}, ColorRGBA{38, 120, 176, 255}, 3},
                    {ColorRGBA{140, 144, 152, 255}, ColorRGBA{164, 168, 176, 255}, ColorRGBA{112, 116, 124, 255},1},
                    {ColorRGBA{36, 46, 72, 255},    ColorRGBA{248, 113, 113, 255}, ColorRGBA{22, 30, 50, 255},   0}
                }};
                for (std::size_t idx = 0; idx < catalog.size(); ++idx) {
                    const int colIdx = static_cast<int>(idx % 4U);
                    const int rowIdx = static_cast<int>(idx / 4U);
                    const RectInt cardRect{catX + colIdx * 46, gridTopY + rowIdx * 33, 43, 30};
                    const std::string_view title = PickLangText(lang, catalog[idx].titleEs, catalog[idx].titleEn);
                    const TileFloorKind tileKind = catalog[idx].tileKind;
                    drawThumbCard(cardRect, title,
                                  game.GetSelectedTileFloor() == tileKind,
                                  UiHitTargetKind::HomeBuildSelectTool, static_cast<int>(idx),
                                  [&, idx, tileKind](const int tx, const int ty) {
                        const auto& sp = kTileSpecs[idx];
                        drawIsoDiamondThumb(tx, ty, sp.base, sp.hi, sp.lo, sp.pat);
                        if (tileKind == TileFloorKind::InheritGlobal) {
                            canvas.FillRect(RectInt{tx + 8, ty + 5, 4, 10}, ColorRGBA{34, 197, 94, 255});
                            canvas.FillRect(RectInt{tx + 5, ty + 8, 10, 4}, ColorRGBA{34, 197, 94, 255});
                        } else if (tileKind == TileFloorKind::EmptyVoid) {
                            canvas.DrawLine(tx + 5, ty + 5, tx + 14, ty + 14, ColorRGBA{248, 113, 113, 255});
                            canvas.DrawLine(tx + 14, ty + 5, tx + 5, ty + 14, ColorRGBA{248, 113, 113, 255});
                        }
                    });
                }
            } else {
                // EN: Custom Image Sprites tab inside left sidebar with 20x20 thumbnails
                // ES: Pestaña de Sprites de Imagen en la barra lateral con miniaturas 20x20
                drawSimsBtn(RectInt{catX, gridTopY, 88, 15},
                            PickLangText(lang, "+ IMAGEN", "+ IMAGE"),
                            UiHitTargetKind::ImportCustomSpriteFile, 0, true, true,
                            PickLangText(lang, "Importar PNG personalizado", "Import custom PNG"));
                drawSimsBtn(RectInt{catX + 92, gridTopY, 88, 15},
                            PickLangText(lang, "RECARGAR", "RESCAN"),
                            UiHitTargetKind::RefreshCustomSprites, 0, false, true,
                            PickLangText(lang, "Recargar carpeta custom", "Rescan custom folder"));
                gridTopY += 18;

                const CustomSpriteApplyTarget activeTarget = game.GetSelectedCustomSpriteTarget();
                const std::array<std::pair<CustomSpriteApplyTarget, std::string_view>, 5> kTargetPills = {{
                    {CustomSpriteApplyTarget::FreeObject,        PickLangText(lang, "Obj",   "Obj")},
                    {CustomSpriteApplyTarget::FloorTile,         PickLangText(lang, "Suelo", "Flr")},
                    {CustomSpriteApplyTarget::WallSegment,       PickLangText(lang, "Pared", "Wal")},
                    {CustomSpriteApplyTarget::WallpaperFace,     PickLangText(lang, "Tapiz", "Pap")},
                    {CustomSpriteApplyTarget::ReplaceHomeObject, PickLangText(lang, "Base",  "Bas")}
                }};
                for (int pillIdx = 0; pillIdx < 5; ++pillIdx) {
                    const bool isPillSel = (activeTarget == kTargetPills[static_cast<std::size_t>(pillIdx)].first);
                    drawSimsBtn(RectInt{catX + pillIdx * 36, gridTopY, 34, 14},
                                kTargetPills[static_cast<std::size_t>(pillIdx)].second,
                                UiHitTargetKind::SelectCustomSpriteTarget, pillIdx, isPillSel);
                }
                gridTopY += 17;

                drawSimsBtn(RectInt{catX, gridTopY, game.GetSelectedCustomObjectIndex() >= 0 ? 88 : catW, 14},
                            PickLangText(lang, "0: Por defecto", "0: Default"),
                            UiHitTargetKind::SelectCustomSpriteSlot, 0,
                            game.GetSelectedCustomSpriteId() == 0);
                if (game.GetSelectedCustomObjectIndex() >= 0) {
                    drawSimsBtn(RectInt{catX + 92, gridTopY, 88, 14},
                                PickLangText(lang, "Eliminar", "Delete"),
                                UiHitTargetKind::DeleteCustomSpriteObject, 0, false);
                }
                gridTopY += 17;

                const int spriteCount = std::min(game.GetCustomSpriteCount(), 12);
                for (int slotIdx = 1; slotIdx <= spriteCount; ++slotIdx) {
                    const int cellIdx = slotIdx - 1;
                    const int colIdx = cellIdx % 4;
                    const int rowIdx = cellIdx / 4;
                    const RectInt spCard{catX + colIdx * 46, gridTopY + rowIdx * 33, 43, 30};
                    const std::string_view spName = game.GetCustomSpriteName(slotIdx);
                    drawThumbCard(spCard, spName,
                                  game.GetSelectedCustomSpriteId() == slotIdx,
                                  UiHitTargetKind::SelectCustomSpriteSlot, slotIdx,
                                  [&](const int tx, const int ty) {
                        if (const PixelImage* thumb = game.GetCustomSpriteImage(slotIdx)) {
                            canvas.BlitImageScaled(tx, ty, 20, 20, *thumb);
                        }
                    });
                }
            }
        } else {
            // EN: Objects & Placement catalog grouped by tags with 20x20 visual thumbnails
            // ES: Catálogo de Objetos agrupado por etiquetas con miniaturas visuales 20x20
            const auto activeObjCat = game.GetBuilderObjectCategory();
            const std::array<std::pair<SupportGame::BuilderObjectCategory, std::string_view>, 4> kObjTabs = {{
                {SupportGame::BuilderObjectCategory::All,         PickLangText(lang, "Todos",  "All")},
                {SupportGame::BuilderObjectCategory::Furniture,   PickLangText(lang, "Muebl.", "Furn.")},
                {SupportGame::BuilderObjectCategory::Electronics, PickLangText(lang, "Electr", "Elec.")},
                {SupportGame::BuilderObjectCategory::Decor,       PickLangText(lang, "Decor.", "Decor")}
            }};
            for (int tabIdx = 0; tabIdx < 4; ++tabIdx) {
                const bool isTabSel = (activeObjCat == kObjTabs[static_cast<std::size_t>(tabIdx)].first);
                drawSimsBtn(RectInt{catX + tabIdx * 46, leftCatalogDock.posY + 28, 43, 15},
                            kObjTabs[static_cast<std::size_t>(tabIdx)].second,
                            UiHitTargetKind::SelectBuilderObjectCategory, tabIdx, isTabSel);
            }

            auto matchesObjCategory = [&](const int payload) -> bool {
                if (activeObjCat == SupportGame::BuilderObjectCategory::All) {
                    return true;
                }
                if (payload == kHomePlacementLaptop) {
                    return activeObjCat == SupportGame::BuilderObjectCategory::Electronics;
                }
                if (payload == kHomePlacementChair ||
                    payload == static_cast<int>(HomeItemKind::ProDeskPc) ||
                    payload == static_cast<int>(HomeItemKind::Bookshelf) ||
                    payload == static_cast<int>(HomeItemKind::CozyBed)) {
                    return activeObjCat == SupportGame::BuilderObjectCategory::Furniture;
                }
                return activeObjCat == SupportGame::BuilderObjectCategory::Decor;
            };

            struct ObjectEntry {
                std::string tooltip;
                int payload;
            };
            std::vector<ObjectEntry> objEntries;
            if (matchesObjCategory(kHomePlacementLaptop)) {
                objEntries.push_back({std::string(PickLangText(lang, "Laptop: Abre el escritorio de trabajo", "Laptop: Opens work desktop")), kHomePlacementLaptop});
            }
            if (matchesObjCategory(static_cast<int>(HomeItemKind::ProDeskPc))) {
                objEntries.push_back({std::string(PickLangText(lang, "Escritorio + PC: Setup doble monitor", "Pro Desk & PC: Dual monitor setup")), static_cast<int>(HomeItemKind::ProDeskPc)});
            }
            if (matchesObjCategory(kHomePlacementChair)) {
                objEntries.push_back({std::string(PickLangText(lang, "Silla: Asiento ergonómico de oficina", "Chair: Ergonomic office seat")), kHomePlacementChair});
            }
            const auto catalog = GetHomeCatalog();
            for (const HomeCatalogItem& item : catalog) {
                if (item.itemKind == HomeItemKind::ProDeskPc || !game.CanUseHomeItemInRoom(item.itemKind)) {
                    continue;
                }
                const int itemPayload = static_cast<int>(item.itemKind);
                if (!matchesObjCategory(itemPayload)) {
                    continue;
                }
                const std::string itemTip = std::string(PickLangText(lang, item.itemTitle, item.itemTitleEn)) +
                                            ": " + std::string(PickLangText(lang, item.description, item.descriptionEn));
                objEntries.push_back({itemTip, itemPayload});
            }

            const int gridTopY = leftCatalogDock.posY + 47;
            const int maxObj = std::min<int>(static_cast<int>(objEntries.size()), 16);
            for (int idx = 0; idx < maxObj; ++idx) {
                const int colIdx = idx % 4;
                const int rowIdx = idx / 4;
                const RectInt cardRect{catX + colIdx * 46, gridTopY + rowIdx * 33, 43, 30};
                const int objPayload = objEntries[static_cast<std::size_t>(idx)].payload;
                const std::string_view objTip = objEntries[static_cast<std::size_t>(idx)].tooltip;
                drawThumbCard(cardRect, objTip, heldObject == objPayload,
                              UiHitTargetKind::BuilderSelectCatalogObject, objPayload,
                              [&](const int tx, const int ty) {
                    drawObjectThumb20(objPayload, tx, ty);
                });
            }
        }

        (void)catW;
    }

    // EN: Temporary feedback/error toast (only visible when an action/error message is active)
    // ES: Aviso temporal de error o estado (solo visible cuando hay un mensaje activo)
    if (!game.GetFeedbackBanner().empty()) {
        const std::string_view bannerText(game.GetFeedbackBanner());
        const bool isErrorMsg = (bannerText.rfind("Error:", 0) == 0);
        const int toastW = std::min(320, canvas.MeasureTextWidth(bannerText, 1) + 18);
        const RectInt toastRect{kCanvasWidth - toastW - 10, kCanvasHeight - 28, toastW, 20};
        drawFrostedPill(toastRect);
        canvas.DrawRoundedRect(toastRect, isErrorMsg ? ColorRGBA{220, 38, 38, 255} : kSimsGreen);
        canvas.DrawText(toastRect.posX + 8, toastRect.posY + 6,
                        TruncateLabel(bannerText, 48),
                        isErrorMsg ? ColorRGBA{185, 28, 28, 255} : kSimsTextDark, 1);
    }

    // EN: 5. Topmost File dropdown menu (New place, Load place, Save place, Exit)
    // ES: 5. Menú desplegable Archivo superior (Nuevo lugar, Cargar lugar, Guardar lugar, Salir)
    const RectInt fileMenuRect{topBar.posX, 30, 122, 74};
    if (fileMenuOpen) {
        drawFrostedPill(fileMenuRect);
        const std::array<std::pair<std::string_view, UiHitTargetKind>, 4> kFileMenuItems = {{
            {PickLangText(lang, "Nuevo lugar",   "New place"),  UiHitTargetKind::NewBuilderFile},
            {PickLangText(lang, "Cargar lugar",  "Load place"), UiHitTargetKind::ReloadExternalRoomFile},
            {PickLangText(lang, "Guardar lugar", "Save place"), UiHitTargetKind::SaveExternalRoomFile},
            {PickLangText(lang, "Salir",         "Exit"),       UiHitTargetKind::BackFromHome}
        }};
        for (int itemIdx = 0; itemIdx < 4; ++itemIdx) {
            const RectInt itemRect{fileMenuRect.posX + 4, fileMenuRect.posY + 4 + itemIdx * 17,
                                   fileMenuRect.width - 8, 15};
            drawSimsBtn(itemRect, kFileMenuItems[static_cast<std::size_t>(itemIdx)].first,
                        kFileMenuItems[static_cast<std::size_t>(itemIdx)].second, 0, false);
        }
    }

    // EN: 6. Context-sensitive pixel-art tool cursor when hovering over the build stage
    // ES: 6. Cursor pixel-art contextual según la herramienta activa sobre el escenario
    const bool overHudPanel = topBar.Contains(mousePos.posX, mousePos.posY) ||
                              leftCatalogDock.Contains(mousePos.posX, mousePos.posY) ||
                              (fileMenuOpen && fileMenuRect.Contains(mousePos.posX, mousePos.posY));
    const bool mouseOnCanvas = (mousePos.posX >= 0 && mousePos.posX < kCanvasWidth &&
                                mousePos.posY >= 0 && mousePos.posY < kCanvasHeight);
    if (mouseOnCanvas && editMode && heldObject >= 0) {
        // EN: Render the selected catalog object right next to the cursor until placed with a click
        // ES: Renderiza el objeto seleccionado del catálogo junto al cursor hasta colocarlo con clic
        constexpr ColorRGBA kReticleColor{255, 255, 255, 230};
        canvas.PutPixel(mousePos.posX - 2, mousePos.posY, kReticleColor);
        canvas.PutPixel(mousePos.posX + 2, mousePos.posY, kReticleColor);
        canvas.PutPixel(mousePos.posX, mousePos.posY - 2, kReticleColor);
        canvas.PutPixel(mousePos.posX, mousePos.posY + 2, kReticleColor);

        const int badgeX = std::clamp(mousePos.posX + 8, 2, kCanvasWidth - 26);
        const int badgeY = std::clamp(mousePos.posY + 8, 2, kCanvasHeight - 26);
        const RectInt badgeRect{badgeX, badgeY, 24, 24};
        canvas.FillRoundedRect(RectInt{badgeX + 1, badgeY + 1, 24, 24}, ColorRGBA{10, 18, 32, 90});
        canvas.FillRoundedRect(badgeRect, ColorRGBA{255, 255, 255, 235});
        canvas.DrawRoundedRect(badgeRect, kSimsGreen);
        drawObjectThumb20(heldObject, badgeX + 2, badgeY + 2);
    } else if (mouseOnCanvas && !overHudPanel && (buildMode || editMode)) {
        PixelSprites::BuilderToolbarIconKind cursorIcon = PixelSprites::BuilderToolbarIconKind::MoveArrows;
        ColorRGBA cursorInk = kSimsTextDark;
        if (buildMode) {
            const HomeBuildCategory activeCat = game.GetHomeBuildCategory();
            if (activeCat == HomeBuildCategory::Structure) {
                if (game.GetSelectedWallTool() == WallSegmentKind::None) {
                    cursorIcon = PixelSprites::BuilderToolbarIconKind::HammerDelete;
                    cursorInk = ColorRGBA{220, 38, 38, 255};
                } else {
                    cursorIcon = PixelSprites::BuilderToolbarIconKind::BuildWall;
                }
            } else {
                cursorIcon = PixelSprites::BuilderToolbarIconKind::PaintBrush;
            }
        } else {
            switch (activeTool) {
                case BuilderEditTool::Move:
                    cursorIcon = PixelSprites::BuilderToolbarIconKind::MoveArrows;
                    break;
                case BuilderEditTool::Eyedropper:
                    cursorIcon = PixelSprites::BuilderToolbarIconKind::Eyedropper;
                    break;
                case BuilderEditTool::Rotate:
                    cursorIcon = PixelSprites::BuilderToolbarIconKind::RotateArrow;
                    break;
                case BuilderEditTool::Delete:
                    cursorIcon = PixelSprites::BuilderToolbarIconKind::HammerDelete;
                    cursorInk = ColorRGBA{220, 38, 38, 255};
                    break;
                case BuilderEditTool::ColorTint:
                    cursorIcon = PixelSprites::BuilderToolbarIconKind::ColorPalette;
                    break;
            }
        }

        // EN: Crisp pixel crosshair at exact click point + 12x12 haloed tool icon badge
        // ES: Mira de píxeles en el punto exacto de clic + icono de herramienta 12x12 con halo
        constexpr ColorRGBA kReticleColor{255, 255, 255, 230};
        canvas.PutPixel(mousePos.posX - 2, mousePos.posY, kReticleColor);
        canvas.PutPixel(mousePos.posX + 2, mousePos.posY, kReticleColor);
        canvas.PutPixel(mousePos.posX, mousePos.posY - 2, kReticleColor);
        canvas.PutPixel(mousePos.posX, mousePos.posY + 2, kReticleColor);
        PixelSprites::DrawBuilderIcon12(
            canvas, mousePos.posX + 7, mousePos.posY + 7, cursorIcon, cursorInk, true);
    }

    // EN: 7. Floating Sims-style hover tooltip when cursor rests over any toolbar/catalog button
    // ES: 7. Tooltip flotante estilo Los Sims cuando el cursor se posa sobre cualquier botón
    if (!hoveredTooltip.empty()) {
        const int tipTextW = canvas.MeasureTextWidth(hoveredTooltip, 1);
        const int tipW = tipTextW + 12;
        constexpr int kTipH = 16;
        const int tipX = std::clamp(mousePos.posX + 8, 4, kCanvasWidth - tipW - 4);
        const int tipY = (mousePos.posY + 14 + kTipH <= kCanvasHeight - 4)
            ? (mousePos.posY + 14)
            : std::max(4, mousePos.posY - kTipH - 6);
        const RectInt tipRect{tipX, tipY, tipW, kTipH};
        canvas.FillRoundedRect(RectInt{tipRect.posX + 1, tipRect.posY + 1, tipRect.width, tipRect.height},
                               ColorRGBA{10, 18, 32, 90});
        canvas.FillRoundedRect(tipRect, ColorRGBA{255, 255, 255, 250});
        canvas.DrawRoundedRect(tipRect, kSimsGreen);
        canvas.DrawText(tipRect.posX + 6, tipRect.posY + 5, hoveredTooltip, kSimsTextDark, 1);
    }
}

void GameRenderer::RenderCityMap(PixelCanvas& canvas, const SupportGame& game,
                                 const PointInt mousePos,
                                 std::vector<UiHitBox>& hitBoxes) const {
    const GameLanguage lang = game.GetLanguage();
    constexpr ColorRGBA kSnesVoidBase{15, 23, 42, 255};
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, kSnesVoidBase);

    // EN: Top header bar with title and quick instruction
    // ES: Barra superior con título e instrucción rápida
    const RectInt headerBar{14, 8, kCanvasWidth - 28, 22};
    DrawSnesGlobePanel(canvas, headerBar, false);
    const std::string_view mapHeaderText = PickLangText(
        lang,
        "MAPA DE LA CIUDAD - HAZ CLIC EN UN EDIFICIO PARA IR",
        "CITY MAP - CLICK A HIGHLIGHTED BUILDING TO GO");
    DrawSnesShadowText(canvas, headerBar.posX + 10, headerBar.posY + 7,
                       mapHeaderText, ColorRGBA{255, 255, 255, 255});

    const std::string moneyText = "$" + std::to_string(game.GetPlayerMoney());
    const int moneyW = canvas.MeasureTextWidth(moneyText, 1);
    DrawSnesShadowText(canvas, headerBar.posX + headerBar.width - moneyW - 10, headerBar.posY + 7,
                       moneyText, kYellowWidget);

    // EN: Frame around the GPU-rendered city map viewport
    // ES: Marco alrededor del viewport del mapa renderizado en GPU
    const RectInt mapRect = game.GetCityMapRect();
    const RectInt mapFrame{mapRect.posX - 3, mapRect.posY - 3, mapRect.width + 6, mapRect.height + 6};
    DrawSnesGlobePanel(canvas, mapFrame, false);
    canvas.FillRect(mapRect, ColorRGBA{12, 18, 34, 255});

    // EN: Right-side destination inspector and quick-travel controls
    // ES: Panel derecho de información del destino y controles de viaje rápido
    const RectInt sidePanel{mapRect.posX + mapRect.width + 12, mapRect.posY - 3,
                            kCanvasWidth - (mapRect.posX + mapRect.width + 26), mapRect.height + 6};
    DrawSnesGlobePanel(canvas, sidePanel, false);

    const int sideX = sidePanel.posX + 8;
    const int sideW = sidePanel.width - 16;
    int cursorY = sidePanel.posY + 8;

    // EN: Map zoom, palette, debug, and Back Home buttons
    // ES: Botones de zoom, paleta, debug y Volver a Casa
    const RectInt zoomInBtn{sideX, cursorY, 20, 17};
    canvas.FillRoundedRect(zoomInBtn, zoomInBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(zoomInBtn, kSnesGlobeOutline);
    DrawSnesShadowText(canvas, zoomInBtn.posX + 7, zoomInBtn.posY + 5, "+", ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{zoomInBtn, UiHitTargetKind::MapZoomInBtn, 0});

    const RectInt zoomOutBtn{sideX + 23, cursorY, 20, 17};
    canvas.FillRoundedRect(zoomOutBtn, zoomOutBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(zoomOutBtn, kSnesGlobeOutline);
    DrawSnesShadowText(canvas, zoomOutBtn.posX + 7, zoomOutBtn.posY + 5, "-", ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{zoomOutBtn, UiHitTargetKind::MapZoomOutBtn, 0});

    const RectInt paletteBtn{sideX + 46, cursorY, 72, 17};
    canvas.FillRoundedRect(paletteBtn, paletteBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(paletteBtn, kSnesGlobeOutline);
    DrawSnesShadowText(canvas, paletteBtn.posX + 5, paletteBtn.posY + 5,
                       TruncateLabel(GetMapPaletteLabel(game.GetActiveMapPalette(), lang), 10),
                       ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{paletteBtn, UiHitTargetKind::MapCyclePaletteBtn, 0});

    const RectInt backHomeBtn{sideX + sideW - 104, cursorY, 104, 17};
    const bool backHovered = backHomeBtn.Contains(mousePos.posX, mousePos.posY);
    DrawSnesTintedPanel(canvas, backHomeBtn, ColorRGBA{176, 36, 36, 255}, backHovered);
    const std::string_view backLabel = PickLangText(lang, "< VOLVER CASA", "< BACK HOME");
    const int backW = canvas.MeasureTextWidth(backLabel, 1);
    DrawSnesShadowText(canvas, backHomeBtn.posX + (backHomeBtn.width - backW) / 2, backHomeBtn.posY + 5,
                       backLabel, ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{backHomeBtn, UiHitTargetKind::BackToHomeFromCityMap, 0});
    cursorY += 23;

    // EN: Active hovered or selected building card
    // ES: Tarjeta del edificio señalado o seleccionado
    const CityLocationKind focusedKind = game.HasHoveredCityLocation()
        ? game.GetHoveredCityLocation()
        : game.GetSelectedCityLocation();
    const auto& cityLocations = GetCityLocations();
    const CityLocationInfo* focusedInfo = &cityLocations[0];
    const CityLocationInfo* currentInfo = &cityLocations[0];
    for (const CityLocationInfo& locEntry : cityLocations) {
        if (locEntry.locationKind == focusedKind) {
            focusedInfo = &locEntry;
        }
        if (locEntry.locationKind == game.GetCurrentCityLocation()) {
            currentInfo = &locEntry;
        }
    }

    const RectInt focusCard{sideX, cursorY, sideW, 74};
    canvas.FillRoundedRect(focusCard, kSnesGlobeCardBg);
    canvas.DrawRoundedRect(focusCard, focusedInfo->accentColor);
    canvas.FillRect(RectInt{focusCard.posX + 4, focusCard.posY + 4, 8, 12}, focusedInfo->accentColor);
    const std::string_view focusName = (lang == GameLanguage::English) ? focusedInfo->nameEn : focusedInfo->nameEs;
    const std::string_view focusDesc = (lang == GameLanguage::English) ? focusedInfo->descEn : focusedInfo->descEs;
    const std::string_view focusEffect = (lang == GameLanguage::English) ? focusedInfo->effectEn : focusedInfo->effectEs;
    canvas.DrawText(focusCard.posX + 16, focusCard.posY + 6, TruncateLabel(focusName, 34), kSnesGlobeOutline, 1);
    canvas.DrawWrappedText(focusCard.posX + 8, focusCard.posY + 20, focusCard.width - 16,
                           focusDesc, ColorRGBA{51, 65, 85, 255}, 2);
    canvas.DrawText(focusCard.posX + 8, focusCard.posY + 44, TruncateLabel(focusEffect, 38),
                    ColorRGBA{21, 128, 61, 255}, 1);

    const RectInt goBtn{focusCard.posX + 8, focusCard.posY + 55, focusCard.width - 16, 15};
    const bool goHovered = goBtn.Contains(mousePos.posX, mousePos.posY);
    DrawSnesTintedPanel(canvas, goBtn, ColorRGBA{202, 138, 4, 255}, goHovered);
    const std::string_view goLabel = PickLangText(lang, "IR HASTA AQUI", "GO TO LOCATION");
    const int goW = canvas.MeasureTextWidth(goLabel, 1);
    DrawSnesShadowText(canvas, goBtn.posX + (goBtn.width - goW) / 2, goBtn.posY + 4,
                       goLabel, ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{goBtn, UiHitTargetKind::VisitCityLocation,
                                static_cast<int>(focusedInfo->locationKind)});
    cursorY += 80;

    // EN: Compact clickable list of all 7 city buildings
    // ES: Lista compacta clicable de los 7 edificios de la ciudad
    const std::string_view listTitle = PickLangText(lang, "LUGARES EN EL MAPA:", "PLACES ON THE MAP:");
    DrawSnesShadowText(canvas, sideX, cursorY, listTitle, kSnesGlobeSpecular);
    cursorY += 13;

    for (const CityLocationInfo& locEntry : cityLocations) {
        const RectInt rowBtn{sideX, cursorY, sideW, 18};
        const bool isRowHovered = rowBtn.Contains(mousePos.posX, mousePos.posY);
        const bool isRowSelected = (locEntry.locationKind == focusedKind);
        const bool isHere = (locEntry.locationKind == game.GetCurrentCityLocation());

        canvas.FillRoundedRect(
            rowBtn,
            isRowSelected ? kSnesGlobeSlotHover : (isRowHovered ? kSnesGlobeRoyalMid : kSnesGlobeSlotFill));
        canvas.DrawRoundedRect(rowBtn, isRowSelected ? locEntry.accentColor : kSnesGlobeOutline);
        canvas.FillRect(RectInt{rowBtn.posX + 4, rowBtn.posY + 4, 6, 10}, locEntry.accentColor);

        const std::string_view rowName = (lang == GameLanguage::English) ? locEntry.nameEn : locEntry.nameEs;
        DrawSnesShadowText(canvas, rowBtn.posX + 14, rowBtn.posY + 5,
                           TruncateLabel(rowName, 26), ColorRGBA{255, 255, 255, 255});
        if (isHere) {
            const std::string_view hereTag = PickLangText(lang, "AQUI", "HERE");
            const int hereW = canvas.MeasureTextWidth(hereTag, 1);
            DrawSnesShadowText(canvas, rowBtn.posX + rowBtn.width - hereW - 6, rowBtn.posY + 5,
                               hereTag, kYellowWidget);
        }
        hitBoxes.push_back(UiHitBox{rowBtn, UiHitTargetKind::CityMapSelectLocation,
                                    static_cast<int>(locEntry.locationKind)});
        cursorY += 20;
    }

    // EN: Contextual quick-action button when visiting city buildings
    // ES: Botón contextual rápido al visitar edificios de la ciudad
    if (game.GetCurrentCityLocation() == CityLocationKind::ZCorpTower) {
        const RectInt workBtn{sideX, cursorY + 2, sideW, 19};
        DrawSnesTintedPanel(canvas, workBtn, ColorRGBA{14, 128, 156, 255}, workBtn.Contains(mousePos.posX, mousePos.posY));
        const std::string_view workLabel = PickLangText(lang, "ENTRAR A OFICINAS LoG", "ENTER LoG OFFICES");
        const int workW = canvas.MeasureTextWidth(workLabel, 1);
        DrawSnesShadowText(canvas, workBtn.posX + (workBtn.width - workW) / 2, workBtn.posY + 6,
                           workLabel, ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{workBtn, UiHitTargetKind::OpenLoGFromHome, 0});
    } else if (game.GetCurrentCityLocation() == CityLocationKind::DowntownCafe) {
        const RectInt shopBtn{sideX, cursorY + 2, sideW, 19};
        DrawSnesTintedPanel(canvas, shopBtn, ColorRGBA{204, 82, 18, 255}, shopBtn.Contains(mousePos.posX, mousePos.posY));
        const std::string_view shopLabel = PickLangText(lang, "ABRIR TIENDA DEL HOGAR", "OPEN HOME SHOP");
        const int shopW = canvas.MeasureTextWidth(shopLabel, 1);
        DrawSnesShadowText(canvas, shopBtn.posX + (shopBtn.width - shopW) / 2, shopBtn.posY + 6,
                           shopLabel, ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{shopBtn, UiHitTargetKind::OpenHomeShop, 0});
    } else if (game.GetCurrentCityLocation() != CityLocationKind::PlayerHome) {
        const RectInt enterBtn{sideX, cursorY + 2, sideW, 19};
        DrawSnesTintedPanel(canvas, enterBtn, kGreenOnline, enterBtn.Contains(mousePos.posX, mousePos.posY));
        const std::string_view enterLabel = PickLangText(lang, "ENTRAR AL LUGAR", "ENTER PLACE");
        const int enterW = canvas.MeasureTextWidth(enterLabel, 1);
        DrawSnesShadowText(canvas, enterBtn.posX + (enterBtn.width - enterW) / 2, enterBtn.posY + 6,
                           enterLabel, ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{enterBtn, UiHitTargetKind::EnterCityLocationRoom, 0});
    } else {
        const std::string_view curName = (lang == GameLanguage::English) ? currentInfo->nameEn : currentInfo->nameEs;
        const std::string statusLine = !game.GetCityArrivalMessage().empty()
            ? game.GetCityArrivalMessage()
            : (std::string(PickLangText(lang, "Ubicacion actual: ", "Current place: ")) + std::string(curName));
        DrawSnesShadowText(canvas, sideX, cursorY + 6,
                           TruncateLabel(statusLine, 42), kSnesGlobeSpecular);
    }
}

void GameRenderer::RenderHomeShop(PixelCanvas& canvas, const SupportGame& game,
                                  const PointInt mousePos,
                                  std::vector<UiHitBox>& hitBoxes) const {
    const GameLanguage lang = game.GetLanguage();
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    DrawSnesHeaderBar(
        canvas,
        PickLangText(lang, "TIENDA DEL HOGAR", "HOME DECOR SHOP"),
        PickLangText(lang, "Compra muebles y pisos con el dinero ganado en soporte.",
                     "Buy furniture and floors with your support earnings."),
        mousePos, hitBoxes, UiHitTargetKind::BackFromHome, lang);

    const std::string moneyText =
        std::string(PickLangText(lang, "SALDO: $", "BAL: $")) + std::to_string(game.GetPlayerMoney());
    const RectInt moneyBadge{kCanvasWidth - 196, 13, 98, 22};
    canvas.FillRoundedRect(moneyBadge, kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(moneyBadge, kSnesGlobeSpecular);
    DrawSnesShadowText(canvas, moneyBadge.posX + 8, moneyBadge.posY + 7, moneyText, kYellowWidget);

    // EN: Left panel - Live room preview showing owned items + selected shop preview
    // ES: Panel izquierdo - Vista previa en vivo con objetos propios + selección de tienda
    const RectInt roomPanel{16, 54, 304, 294};
    DrawSnesGlobePanel(canvas, roomPanel, false);
    const int roomOriginX = roomPanel.posX + 12;
    const int roomOriginY = roomPanel.posY + 8;
    if (roomEmptyImage_.IsValid()) {
        canvas.BlitImage(roomOriginX, roomOriginY, roomEmptyImage_);
    }
    const FloorStyleKind previewFloor = (game.GetShopPreviewFloorStyle() >= 0)
        ? static_cast<FloorStyleKind>(game.GetShopPreviewFloorStyle())
        : game.GetEquippedFloor();
    PixelSprites::DrawCustomTileFloorGrid(canvas, roomOriginX, roomOriginY,
                                          previewFloor, game.GetHomeTileFloorGrid());

    DrawSortedHomeObjects(canvas, roomOriginX, roomOriginY, game, -1, false, true);

    if (game.GetShopPreviewItemKind() >= 0 || game.GetShopPreviewFloorStyle() >= 0) {
        const RectInt previewBadge{roomPanel.posX + 12, roomPanel.posY + 10, 96, 17};
        DrawSnesTintedPanel(canvas, previewBadge, ColorRGBA{202, 138, 4, 255}, false);
        const std::string_view prevText = PickLangText(lang, "VISTA PREVIA", "PREVIEW");
        const int prevW = canvas.MeasureTextWidth(prevText, 1);
        DrawSnesShadowText(canvas, previewBadge.posX + (previewBadge.width - prevW) / 2, previewBadge.posY + 5,
                           prevText, ColorRGBA{255, 255, 255, 255});
    }

    // EN: Right panel - Shop Catalog with Muebles / Pisos tabs
    // ES: Panel derecho - Catálogo de Tienda con pestañas Muebles / Pisos
    const RectInt shopPanel{332, 54, 292, 294};
    DrawSnesGlobePanel(canvas, shopPanel, false);

    const RectInt mueblesTab{shopPanel.posX + 12, shopPanel.posY + 8, 130, 18};
    const RectInt pisosTab{shopPanel.posX + 150, shopPanel.posY + 8, 130, 18};
    const bool onFloorsTab = (game.GetHomeShopTab() == 1);

    canvas.FillRoundedRect(mueblesTab, !onFloorsTab ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(mueblesTab, !onFloorsTab ? kSnesGlobeSpecular : kSnesGlobeOutline);
    DrawSnesShadowText(canvas, mueblesTab.posX + 38, mueblesTab.posY + 5,
                       PickLangText(lang, "MUEBLES", "FURNITURE"),
                       !onFloorsTab ? kSnesGlobeHoverSpec : ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{mueblesTab, UiHitTargetKind::HomeSelectShopTab, 0});

    canvas.FillRoundedRect(pisosTab, onFloorsTab ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(pisosTab, onFloorsTab ? kSnesGlobeSpecular : kSnesGlobeOutline);
    DrawSnesShadowText(canvas, pisosTab.posX + 46, pisosTab.posY + 5,
                       PickLangText(lang, "PISOS", "FLOORS"),
                       onFloorsTab ? kSnesGlobeHoverSpec : ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{pisosTab, UiHitTargetKind::HomeSelectShopTab, 1});

    if (!onFloorsTab) {
        const auto catalog = GetHomeCatalog();
        for (std::size_t idx = 0; idx < catalog.size(); ++idx) {
            const HomeCatalogItem& item = catalog[idx];
            const int cardY = shopPanel.posY + 32 + static_cast<int>(idx) * 42;
            const RectInt itemRect{shopPanel.posX + 12, cardY, shopPanel.width - 24, 36};
            const bool isOwned = game.IsHomeItemOwned(item.itemKind);
            const bool canAfford = game.GetPlayerMoney() >= item.priceDollars;
            const bool isPreviewed = (game.GetShopPreviewItemKind() == static_cast<int>(item.itemKind));
            const bool isHovered = itemRect.Contains(mousePos.posX, mousePos.posY);

            canvas.FillRoundedRect(itemRect, isOwned
                ? ColorRGBA{220, 244, 218, 255}
                : (isPreviewed ? ColorRGBA{254, 243, 199, 255} : (isHovered ? kSkyPillBg : kChatBg)));
            canvas.DrawRoundedRect(itemRect, isPreviewed ? kYellowWidget : (isOwned ? kGreenOnline : kBorderGray));

            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 7,
                            PickLangText(lang, item.itemTitle, item.itemTitleEn), kTextDark, 1);
            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 20,
                            PickLangText(lang, item.description, item.descriptionEn), kTextMuted, 1);

            // EN: Clicking the card previews the item in the room; clicking the price button purchases it
            // ES: Clic en la tarjeta previsualiza el objeto en la casa; clic en el botón del precio lo compra
            hitBoxes.push_back(UiHitBox{itemRect, UiHitTargetKind::ShopPreviewItem,
                                        static_cast<int>(item.itemKind)});

            const RectInt buyBadge{itemRect.posX + itemRect.width - 66, itemRect.posY + 8, 58, 20};
            const bool buyHovered = buyBadge.Contains(mousePos.posX, mousePos.posY);
            if (isOwned) {
                DrawSnesTintedPanel(canvas, buyBadge, kGreenOnline, false);
                DrawSnesShadowText(canvas, buyBadge.posX + 8, buyBadge.posY + 6,
                                   PickLangText(lang, "EN CASA", "OWNED"),
                                   ColorRGBA{255, 255, 255, 255});
            } else {
                const ColorRGBA priceCol = canAfford ? ColorRGBA{202, 138, 4, 255} : ColorRGBA{100, 116, 139, 255};
                DrawSnesTintedPanel(canvas, buyBadge, priceCol, buyHovered && canAfford);
                const std::string priceText = "$" + std::to_string(item.priceDollars);
                const int priceW = canvas.MeasureTextWidth(priceText, 1);
                DrawSnesShadowText(canvas, buyBadge.posX + (buyBadge.width - priceW) / 2, buyBadge.posY + 6,
                                   priceText, ColorRGBA{255, 255, 255, 255});
                hitBoxes.push_back(UiHitBox{buyBadge, UiHitTargetKind::BuyHomeItem,
                                            static_cast<int>(item.itemKind)});
            }
        }
    } else {
        const auto floorCatalog = GetFloorCatalog();
        for (std::size_t idx = 0; idx < floorCatalog.size(); ++idx) {
            const FloorCatalogItem& floorItem = floorCatalog[idx];
            const int cardY = shopPanel.posY + 32 + static_cast<int>(idx) * 42;
            const RectInt itemRect{shopPanel.posX + 12, cardY, shopPanel.width - 24, 36};
            const bool isOwned = game.IsFloorOwned(floorItem.floorStyle);
            const bool isEquipped = (game.GetEquippedFloor() == floorItem.floorStyle);
            const bool isPreviewed = (game.GetShopPreviewFloorStyle() == static_cast<int>(floorItem.floorStyle));
            const bool canAfford = game.GetPlayerMoney() >= floorItem.priceDollars;
            const bool isHovered = itemRect.Contains(mousePos.posX, mousePos.posY);

            canvas.FillRoundedRect(itemRect, isEquipped
                ? ColorRGBA{220, 244, 218, 255}
                : (isPreviewed ? ColorRGBA{254, 243, 199, 255} : (isHovered ? kSkyPillBg : kChatBg)));
            canvas.DrawRoundedRect(itemRect, isPreviewed ? kYellowWidget : (isEquipped ? kGreenOnline : kBorderGray));

            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 7,
                            PickLangText(lang, floorItem.floorTitle, floorItem.floorTitleEn), kTextDark, 1);
            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 20,
                            PickLangText(lang, floorItem.description, floorItem.descriptionEn), kTextMuted, 1);

            // EN: Clicking the card previews the floor in the room; clicking the price/equip button buys or equips it
            // ES: Clic en la tarjeta previsualiza el piso en la casa; clic en el botón del precio compra o equipa
            hitBoxes.push_back(UiHitBox{itemRect, UiHitTargetKind::ShopPreviewFloor,
                                        static_cast<int>(floorItem.floorStyle)});

            const RectInt badge{itemRect.posX + itemRect.width - 66, itemRect.posY + 8, 58, 20};
            const bool badgeHovered = badge.Contains(mousePos.posX, mousePos.posY);
            if (isEquipped) {
                DrawSnesTintedPanel(canvas, badge, kGreenOnline, false);
                DrawSnesShadowText(canvas, badge.posX + 10, badge.posY + 6,
                                   PickLangText(lang, "EN USO", "EQUIPPED"),
                                   ColorRGBA{255, 255, 255, 255});
            } else if (isOwned) {
                DrawSnesTintedPanel(canvas, badge, kAmberWarning, badgeHovered);
                DrawSnesShadowText(canvas, badge.posX + 10, badge.posY + 6,
                                   PickLangText(lang, "EQUIPAR", "EQUIP"),
                                   ColorRGBA{255, 255, 255, 255});
                hitBoxes.push_back(UiHitBox{badge, UiHitTargetKind::BuyOrEquipFloor,
                                            static_cast<int>(floorItem.floorStyle)});
            } else {
                const ColorRGBA priceCol = canAfford ? ColorRGBA{202, 138, 4, 255} : ColorRGBA{100, 116, 139, 255};
                DrawSnesTintedPanel(canvas, badge, priceCol, badgeHovered && canAfford);
                const std::string priceText = "$" + std::to_string(floorItem.priceDollars);
                const int priceW = canvas.MeasureTextWidth(priceText, 1);
                DrawSnesShadowText(canvas, badge.posX + (badge.width - priceW) / 2, badge.posY + 6,
                                   priceText, ColorRGBA{255, 255, 255, 255});
                hitBoxes.push_back(UiHitBox{badge, UiHitTargetKind::BuyOrEquipFloor,
                                            static_cast<int>(floorItem.floorStyle)});
            }
        }
    }

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? kGreenOnline : kRedDanger;
        const RectInt toastRect{roomPanel.posX + 20, kCanvasHeight - 26, 264, 16};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 10, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }
}

void GameRenderer::RenderSaveSlots(PixelCanvas& canvas, const SupportGame& game,
                                   const PointInt mousePos,
                                   std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    const GameLanguage lang = game.GetLanguage();
    const bool isLoadMenu = (game.GetSaveReturnState() == GameScreenState::TitleScreen);
    const std::string saveSubtitle = isLoadMenu
        ? std::string(PickLangText(lang, "Elige una partida guardada para continuar.",
                                   "Choose a saved game to continue."))
        : (std::string(PickLangText(lang, "Ranura activa #", "Active slot #")) +
           std::to_string(game.GetActiveSaveSlot() + 1) +
           std::string(PickLangText(lang, " | Guarda tu progreso en una ranura.",
                                    " | Save your progress into a slot.")));
    DrawSnesHeaderBar(
        canvas,
        isLoadMenu ? PickLangText(lang, "CARGAR PARTIDA", "LOAD GAME")
                   : PickLangText(lang, "GUARDAR / CARGAR PARTIDA", "SAVE / LOAD GAME"),
        saveSubtitle, mousePos, hitBoxes, UiHitTargetKind::BackFromHome, lang);

    const auto& slotSummaries = game.GetSaveSlotSummaries();
    constexpr int kCardWidth = 296;
    constexpr int kCardHeight = 88;
    constexpr int kStartX = 18;
    constexpr int kStartY = 56;
    constexpr int kGapX = 12;
    constexpr int kGapY = 10;

    int renderedCardIndex = 0;
    for (int slotIndex = 0; slotIndex < kMaxSaveSlots; ++slotIndex) {
        const SaveSlotSummary& slot = slotSummaries[static_cast<std::size_t>(slotIndex)];
        if (isLoadMenu && !slot.isOccupied) {
            continue;
        }
        const int displayIndex = isLoadMenu ? renderedCardIndex++ : slotIndex;
        const int colIndex = displayIndex % 2;
        const int rowIndex = displayIndex / 2;
        const int cardX = kStartX + colIndex * (kCardWidth + kGapX);
        const int cardY = kStartY + rowIndex * (kCardHeight + kGapY);
        const RectInt cardRect{cardX, cardY, kCardWidth, kCardHeight};
        const bool isActiveSlot = (slotIndex == game.GetActiveSaveSlot());

        canvas.FillRoundedRect(cardRect, isActiveSlot ? ColorRGBA{30, 41, 72, 255} : ColorRGBA{22, 32, 56, 255});
        canvas.DrawRoundedRect(cardRect, isActiveSlot ? kYellowWidget : ColorRGBA{71, 85, 105, 255});

        const std::string slotHeader =
            std::string(PickLangText(lang, "RANURA ", "SLOT ")) + std::to_string(slotIndex + 1);
        canvas.DrawText(cardX + 10, cardY + 8, slotHeader, kYellowWidget, 1);

        if (slot.isOccupied) {
            const RectInt modeBadge{cardX + 76, cardY + 6, 72, 14};
            canvas.FillRoundedRect(modeBadge, slot.isStoryMode ? ColorRGBA{186, 112, 34, 255} : kActiveBlue);
            canvas.DrawText(modeBadge.posX + 8, modeBadge.posY + 3,
                            slot.isStoryMode ? PickLangText(lang, "HISTORIA", "STORY")
                                             : PickLangText(lang, "LIBRE", "FREE"),
                            ColorRGBA{255, 255, 255, 255}, 1);
            canvas.DrawText(cardX + 156, cardY + 8, slot.savedTimestamp, ColorRGBA{148, 163, 184, 255}, 1);

            canvas.DrawText(cardX + 10, cardY + 25, slot.saveName, ColorRGBA{248, 250, 252, 255}, 1);
            const std::string statsLine =
                std::string(PickLangText(lang, "Dia ", "Day ")) + std::to_string(slot.currentDayIndex) + "/" +
                std::to_string(slot.activeWorkDays) +
                " | $" + std::to_string(slot.playerMoney) +
                " | Res:" + std::to_string(slot.resolvedCount) +
                std::string(PickLangText(lang, " | Muebles:", " | Decor:")) +
                std::to_string(slot.ownedFurnitureCount) + "/6";
            canvas.DrawText(cardX + 10, cardY + 41, statsLine, kSkyPillBg, 1);

            const RectInt loadBtn{cardX + 10, cardY + 60, isLoadMenu ? 132 : 84, 20};
            canvas.FillRoundedRect(loadBtn, loadBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{94, 184, 94, 255} : kGreenOnline);
            canvas.DrawText(loadBtn.posX + (isLoadMenu ? 44 : 20), loadBtn.posY + 6,
                            PickLangText(lang, "CARGAR", "LOAD"), ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{loadBtn, UiHitTargetKind::LoadFromSlot, slotIndex});

            if (!isLoadMenu && game.HasActiveSession()) {
                const RectInt saveBtn{cardX + 102, cardY + 60, 92, 20};
                canvas.FillRoundedRect(saveBtn, saveBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kActiveBlue);
                canvas.DrawText(saveBtn.posX + 20, saveBtn.posY + 6,
                                PickLangText(lang, "GUARDAR", "SAVE"), ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{saveBtn, UiHitTargetKind::SaveToSlot, slotIndex});
            }

            const RectInt deleteBtn{cardX + (isLoadMenu ? 154 : 202), cardY + 60, isLoadMenu ? 132 : 84, 20};
            canvas.FillRoundedRect(deleteBtn, deleteBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{220, 60, 60, 255} : kRedDanger);
            canvas.DrawText(deleteBtn.posX + (isLoadMenu ? 44 : 18), deleteBtn.posY + 6,
                            PickLangText(lang, "BORRAR", "DELETE"), ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{deleteBtn, UiHitTargetKind::DeleteSaveSlot, slotIndex});
        } else {
            canvas.DrawText(cardX + 82, cardY + 8, PickLangText(lang, "- VACÍA -", "- EMPTY -"),
                            ColorRGBA{148, 163, 184, 255}, 1);
            canvas.DrawText(cardX + 10, cardY + 28,
                            PickLangText(lang, "Ranura disponible para guardar.", "Slot available to save."),
                            ColorRGBA{148, 163, 184, 255}, 1);

            if (game.HasActiveSession()) {
                const RectInt saveHereBtn{cardX + 10, cardY + 58, 276, 22};
                canvas.FillRoundedRect(saveHereBtn, saveHereBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{94, 184, 94, 255} : kGreenOnline);
                const std::string_view saveHereLbl = PickLangText(lang, "GUARDAR PARTIDA AQUÍ", "SAVE GAME HERE");
                const int saveHereW = canvas.MeasureTextWidth(saveHereLbl, 1);
                canvas.DrawText(saveHereBtn.posX + (saveHereBtn.width - saveHereW) / 2, saveHereBtn.posY + 7,
                                saveHereLbl, ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{saveHereBtn, UiHitTargetKind::SaveToSlot, slotIndex});
            }
        }
    }

    if (isLoadMenu && renderedCardIndex == 0) {
        const RectInt emptyCard{110, 120, 420, 112};
        canvas.FillRoundedRect(emptyCard, ColorRGBA{22, 32, 56, 255});
        canvas.DrawRoundedRect(emptyCard, ColorRGBA{71, 85, 105, 255});
        const std::string_view emptyTitle = PickLangText(lang, "NO HAY PARTIDAS GUARDADAS", "NO SAVED GAMES YET");
        const std::string_view emptySub = PickLangText(lang, "Crea una nueva partida y usa GUARDAR para verla aquí.",
                                                       "Start a new game and use SAVE to see it here.");
        const int tW = canvas.MeasureTextWidth(emptyTitle, 1);
        const int sW = canvas.MeasureTextWidth(emptySub, 1);
        canvas.DrawText(emptyCard.posX + (emptyCard.width - tW) / 2, emptyCard.posY + 34,
                        emptyTitle, kYellowWidget, 1);
        canvas.DrawText(emptyCard.posX + (emptyCard.width - sW) / 2, emptyCard.posY + 58,
                        emptySub, kSkyPillBg, 1);
    }

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? kGreenOnline : kRedDanger;
        const RectInt toastRect{18, kCanvasHeight - 20, kCanvasWidth - 36, 15};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 10, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }
}

void GameRenderer::RenderNewGameMenu(PixelCanvas& canvas, const SupportGame& game,
                                     const PointInt mousePos,
                                     std::vector<UiHitBox>& hitBoxes) const {
    if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
    } else {
        canvas.Clear(ColorRGBA{15, 23, 42, 255});
    }
    const GameLanguage lang = game.GetLanguage();
    const std::string newGameSub =
        std::string(PickLangText(lang, "Ranura activa #", "Active slot #")) +
        std::to_string(game.GetActiveSaveSlot() + 1) +
        std::string(PickLangText(lang, " | Selecciona Modo Libre o Modo Historia.",
                                 " | Select Free Mode or Story Mode."));
    DrawSnesHeaderBar(
        canvas,
        PickLangText(lang, "NUEVA PARTIDA - ELIGE TU MODO", "NEW GAME - CHOOSE YOUR MODE"),
        newGameSub, mousePos, hitBoxes, UiHitTargetKind::BackToTitle, lang);

    // EN: Three mode cards across the New Game screen (Free Mode, Story Mode, Quick Match)
    // ES: Tres tarjetas de modo en Nueva Partida (Modo Libre, Modo Historia, Partida Rápida)
    constexpr int kCardW = 186;
    constexpr int kCardH = 196;
    constexpr int kCardGap = 14;
    constexpr int kStartX = (kCanvasWidth - (3 * kCardW + 2 * kCardGap)) / 2;
    constexpr int kCardY = 82;

    const RectInt freeCard{kStartX, kCardY, kCardW, kCardH};
    const bool freeHover = freeCard.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(freeCard, freeHover ? ColorRGBA{30, 58, 138, 240} : ColorRGBA{22, 32, 56, 235});
    canvas.DrawRoundedRect(freeCard, ColorRGBA{96, 165, 250, 255});
    const std::string_view freeTitle = PickLangText(lang, "MODO LIBRE", "FREE MODE");
    canvas.DrawText(freeCard.posX + (kCardW - canvas.MeasureTextWidth(freeTitle, 1)) / 2,
                    freeCard.posY + 22, freeTitle, ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawWrappedText(freeCard.posX + 14, freeCard.posY + 52, kCardW - 28,
                           PickLangText(lang, "Crea tu agente, elige servicio, demanda y días laborales.",
                                        "Create your agent, choose service, demand and work days."),
                           kSkyPillBg, 3);
    const RectInt freeAction{freeCard.posX + 16, freeCard.posY + 144, kCardW - 32, 32};
    DrawSnesTintedPanel(canvas, freeAction, kActiveBlue, freeHover);
    const std::string_view freeBtnLbl = PickLangText(lang, "Iniciar Modo Libre", "Start Free Mode");
    canvas.DrawText(freeAction.posX + (freeAction.width - canvas.MeasureTextWidth(freeBtnLbl, 1)) / 2,
                    freeAction.posY + 11, freeBtnLbl, ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{freeCard, UiHitTargetKind::TitleOpenFreeMode, 0});

    const RectInt storyCard{kStartX + kCardW + kCardGap, kCardY, kCardW, kCardH};
    const bool storyHover = storyCard.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(storyCard, storyHover ? ColorRGBA{118, 76, 48, 240} : ColorRGBA{34, 28, 48, 235});
    canvas.DrawRoundedRect(storyCard, kYellowWidget);
    const std::string_view storyTitle = PickLangText(lang, "MODO HISTORIA", "STORY MODE");
    canvas.DrawText(storyCard.posX + (kCardW - canvas.MeasureTextWidth(storyTitle, 1)) / 2,
                    storyCard.posY + 22, storyTitle, kYellowWidget, 1);
    canvas.DrawWrappedText(storyCard.posX + 14, storyCard.posY + 52, kCardW - 28,
                           PickLangText(lang, "Elige entre Laura, Kevin o Sergi y progresa día a día.",
                                        "Choose Laura, Kevin or Sergi and progress day by day."),
                           ColorRGBA{248, 236, 204, 255}, 3);
    const RectInt storyAction{storyCard.posX + 16, storyCard.posY + 144, kCardW - 32, 32};
    DrawSnesTintedPanel(canvas, storyAction, ColorRGBA{186, 112, 34, 255}, storyHover);
    const std::string_view storyBtnLbl = PickLangText(lang, "Iniciar Historia", "Start Story Mode");
    canvas.DrawText(storyAction.posX + (storyAction.width - canvas.MeasureTextWidth(storyBtnLbl, 1)) / 2,
                    storyAction.posY + 11, storyBtnLbl, ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{storyCard, UiHitTargetKind::TitleOpenStoryMode, 0});

    const RectInt quickCard{kStartX + 2 * (kCardW + kCardGap), kCardY, kCardW, kCardH};
    const bool quickHover = quickCard.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(quickCard, quickHover ? ColorRGBA{20, 83, 45, 240} : ColorRGBA{18, 44, 38, 235});
    canvas.DrawRoundedRect(quickCard, kGreenOnline);
    const std::string_view quickTitle = PickLangText(lang, "PARTIDA RÁPIDA", "QUICK MATCH");
    canvas.DrawText(quickCard.posX + (kCardW - canvas.MeasureTextWidth(quickTitle, 1)) / 2,
                    quickCard.posY + 22, quickTitle, ColorRGBA{134, 239, 172, 255}, 1);
    canvas.DrawWrappedText(quickCard.posX + 14, quickCard.posY + 52, kCardW - 28,
                           PickLangText(lang, "Entra directo al soporte sin personaje ni marcaje. Modo infinito.",
                                        "Jump straight into support without character or clock-in. Endless mode."),
                           ColorRGBA{220, 252, 231, 255}, 3);
    const RectInt quickAction{quickCard.posX + 16, quickCard.posY + 144, kCardW - 32, 32};
    DrawSnesTintedPanel(canvas, quickAction, kGreenOnline, quickHover);
    const std::string_view quickBtnLbl = PickLangText(lang, "Jugar Directo", "Play Now");
    canvas.DrawText(quickAction.posX + (quickAction.width - canvas.MeasureTextWidth(quickBtnLbl, 1)) / 2,
                    quickAction.posY + 11, quickBtnLbl, ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{quickCard, UiHitTargetKind::TitleStartQuickMatch, 0});
}

void GameRenderer::RenderCreationMode(PixelCanvas& canvas, const SupportGame& game,
                                      const PointInt mousePos,
                                      std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    const GameLanguage lang = game.GetLanguage();
    DrawSnesHeaderBar(
        canvas,
        PickLangText(lang, "MODO CREACIÓN - CASA Y ESCENARIOS", "CREATION MODE - HOME & SCENARIOS"),
        PickLangText(lang, "Decora tu habitación o diseña un caso de soporte personalizado.",
                     "Decorate your room or design a custom support case."),
        mousePos, hitBoxes, UiHitTargetKind::BackToTitle, lang);

    // EN: Left card - Home & Shop customization
    // ES: Tarjeta izquierda - Personalización de Mi Casa y Tienda
    const RectInt homeCard{24, 66, 286, 250};
    canvas.FillRoundedRect(homeCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(homeCard, kGreenOnline);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 14,
                    PickLangText(lang, "1. DISEÑAR MI CASA", "1. DESIGN MY HOME"),
                    ColorRGBA{134, 239, 172, 255}, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 34,
                    PickLangText(lang, "Explora tu habitación isométrica,", "Explore your isometric room,"), kSkyPillBg, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 48,
                    PickLangText(lang, "interactúa con tus objetos o compra", "interact with objects or buy"), kSkyPillBg, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 62,
                    PickLangText(lang, "muebles y pisos nuevos.", "new furniture and floors."), kSkyPillBg, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 90,
                    std::string(PickLangText(lang, "Saldo actual: $", "Current balance: $")) +
                        std::to_string(game.GetPlayerMoney()),
                    kYellowWidget, 1);

    const RectInt goHomeBtn{homeCard.posX + 20, homeCard.posY + 132, 246, 36};
    DrawSnesTintedPanel(canvas, goHomeBtn, kGreenOnline, goHomeBtn.Contains(mousePos.posX, mousePos.posY));
    canvas.DrawText(goHomeBtn.posX + 64, goHomeBtn.posY + 13,
                    PickLangText(lang, "ABRIR MI CASA", "OPEN MY HOME"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{goHomeBtn, UiHitTargetKind::OpenPlayerHome, 0});

    const RectInt goShopBtn{homeCard.posX + 20, homeCard.posY + 182, 246, 36};
    DrawSnesTintedPanel(canvas, goShopBtn, ColorRGBA{186, 112, 34, 255}, goShopBtn.Contains(mousePos.posX, mousePos.posY));
    canvas.DrawText(goShopBtn.posX + 66, goShopBtn.posY + 13,
                    PickLangText(lang, "ABRIR TIENDA", "OPEN SHOP"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{goShopBtn, UiHitTargetKind::OpenHomeShop, 0});

    // EN: Right card - Custom Support Scenario Builder
    // ES: Tarjeta derecha - Creador de Escenario de Soporte
    const RectInt scenarioCard{330, 66, 286, 250};
    canvas.FillRoundedRect(scenarioCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(scenarioCard, kActiveBlue);
    canvas.DrawText(scenarioCard.posX + 16, scenarioCard.posY + 14,
                    PickLangText(lang, "2. CREADOR DE CASOS", "2. CASE BUILDER"),
                    ColorRGBA{96, 165, 250, 255}, 1);

    const RectInt vertBtn{scenarioCard.posX + 18, scenarioCard.posY + 46, 250, 34};
    canvas.FillRoundedRect(vertBtn, vertBtn.Contains(mousePos.posX, mousePos.posY) ? kNavyLight : ColorRGBA{30, 41, 59, 255});
    canvas.DrawRoundedRect(vertBtn, ColorRGBA{71, 85, 105, 255});
    canvas.DrawText(vertBtn.posX + 10, vertBtn.posY + 6,
                    PickLangText(lang, "Vertical (clic para cambiar):", "Vertical (click to cycle):"),
                    ColorRGBA{148, 163, 184, 255}, 1);
    canvas.DrawText(vertBtn.posX + 10, vertBtn.posY + 18, GetVerticalTitle(game.GetCreationVertical()), ColorRGBA{248, 250, 252, 255}, 1);
    const PixelImage& creationLogo20 = GetCompanyLogo20(game.GetCreationVertical());
    if (creationLogo20.IsValid()) {
        canvas.BlitImage(vertBtn.posX + vertBtn.width - 26, vertBtn.posY + 7, creationLogo20);
    }
    hitBoxes.push_back(UiHitBox{vertBtn, UiHitTargetKind::CycleCreationVertical, 0});

    static constexpr std::array<std::string_view, 4> kScenarioLabelsEs = {
        "Pin GPS desincronizado",
        "Unidad varada / respaldo",
        "Cliente pide llamada directa",
        "Cargo duplicado / reembolso"
    };
    static constexpr std::array<std::string_view, 4> kScenarioLabelsEn = {
        "Out-of-sync GPS pin",
        "Stranded unit / backup",
        "Customer asks for live call",
        "Duplicate charge / refund"
    };
    const std::string_view scenarioName =
        (lang == GameLanguage::English ? kScenarioLabelsEn : kScenarioLabelsEs)
            [static_cast<std::size_t>(std::clamp(game.GetCreationScenarioIndex(), 0, 3))];
    const RectInt scenBtn{scenarioCard.posX + 18, scenarioCard.posY + 92, 250, 34};
    canvas.FillRoundedRect(scenBtn, scenBtn.Contains(mousePos.posX, mousePos.posY) ? kNavyLight : ColorRGBA{30, 41, 59, 255});
    canvas.DrawRoundedRect(scenBtn, ColorRGBA{71, 85, 105, 255});
    canvas.DrawText(scenBtn.posX + 10, scenBtn.posY + 6,
                    PickLangText(lang, "Incidente (clic para cambiar):", "Incident (click to cycle):"),
                    ColorRGBA{148, 163, 184, 255}, 1);
    canvas.DrawText(scenBtn.posX + 10, scenBtn.posY + 18, scenarioName, kYellowWidget, 1);
    hitBoxes.push_back(UiHitBox{scenBtn, UiHitTargetKind::CycleCreationScenario, 0});

    const RectInt launchBtn{scenarioCard.posX + 18, scenarioCard.posY + 182, 250, 36};
    canvas.FillRoundedRect(launchBtn, launchBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kActiveBlue);
    canvas.DrawText(launchBtn.posX + 44, launchBtn.posY + 13,
                    PickLangText(lang, "PROBAR CASO EN VIVO", "TEST LIVE CASE"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{launchBtn, UiHitTargetKind::LaunchCreationTest, 0});
}

void GameRenderer::RenderOptionsMenu(PixelCanvas& canvas, const SupportGame& game,
                                     const PointInt mousePos,
                                     std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    const GameLanguage lang = game.GetLanguage();
    DrawSnesHeaderBar(
        canvas,
        PickLangText(lang, "OPCIONES DEL SISTEMA", "SYSTEM OPTIONS"),
        PickLangText(lang, "Pantalla, Jugabilidad, Accesibilidad e Interfaz.",
                     "Display, Gameplay, Accessibility & Interface."),
        mousePos, hitBoxes, UiHitTargetKind::BackToTitle, lang);

    // EN: 4 Categorized option tabs across the top of the settings container
    // ES: 4 pestañas de categorías de opciones arriba del contenedor de ajustes
    constexpr int kPanelX = 64;
    constexpr int kPanelW = 512;
    const int activeTab = game.GetOptionsTab();
    const std::array<std::string_view, 4> kTabTitles = {{
        PickLangText(lang, "Pantalla/Video", "Display/Video"),
        PickLangText(lang, "Jugabilidad",    "Gameplay"),
        PickLangText(lang, "Accesibilidad",  "Accessibility"),
        PickLangText(lang, "Interfaz",       "Interface")
    }};
    constexpr int kTabGap = 6;
    constexpr int kTabW = (kPanelW - 3 * kTabGap) / 4;
    for (int tabIdx = 0; tabIdx < 4; ++tabIdx) {
        const RectInt tabRect{kPanelX + tabIdx * (kTabW + kTabGap), 54, kTabW, 24};
        const bool isSelected = (activeTab == tabIdx);
        const bool isHovered = tabRect.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(tabRect, isSelected ? kSnesGlobeSlotHover
                                                   : (isHovered ? kSnesGlobeRoyalMid : kSnesGlobeSlotFill));
        canvas.DrawRoundedRect(tabRect, isSelected ? kSnesGlobeSpecular : kSnesGlobeOutline);
        const std::string_view tabLabel = kTabTitles[static_cast<std::size_t>(tabIdx)];
        const int labelW = canvas.MeasureTextWidth(tabLabel, 1);
        DrawSnesShadowText(canvas, tabRect.posX + (tabRect.width - labelW) / 2, tabRect.posY + 8,
                           tabLabel, isSelected ? kSnesGlobeHoverSpec : ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{tabRect, UiHitTargetKind::OptionsTabBtn, tabIdx});
    }

    const RectInt panelRect{kPanelX, 84, kPanelW, 248};
    DrawSnesGlobePanel(canvas, panelRect, false);

    auto drawSettingRow = [&](const int rowIndex, const std::string_view labelText,
                              const std::string& valueText, const ColorRGBA btnColor,
                              const SystemOptionKind optionKind) {
        const int rowY = panelRect.posY + 12 + rowIndex * 38;
        const RectInt rowBox{panelRect.posX + 14, rowY, panelRect.width - 28, 32};
        canvas.FillRoundedRect(rowBox, kSnesGlobeDeepShade);
        canvas.DrawRoundedRect(rowBox, kSnesGlobeOutline);
        DrawSnesShadowText(canvas, rowBox.posX + 12, rowBox.posY + 12, labelText, ColorRGBA{255, 255, 255, 255});

        const RectInt valBtn{rowBox.posX + rowBox.width - 178, rowBox.posY + 4, 168, 24};
        const bool valHover = valBtn.Contains(mousePos.posX, mousePos.posY);
        DrawSnesTintedPanel(canvas, valBtn, btnColor, valHover);
        const int valW = canvas.MeasureTextWidth(valueText, 1);
        DrawSnesShadowText(canvas, valBtn.posX + (valBtn.width - valW) / 2, valBtn.posY + 8,
                           valueText, ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{valBtn, UiHitTargetKind::CycleSystemOption, static_cast<int>(optionKind)});
    };

    if (activeTab == 0) {
        // EN: Display & Video settings (Screen Mode, Window Scale, FPS, Aspect Ratio, Filter, VSync)
        // ES: Ajustes de Pantalla y Video (Modo, Escala, FPS, Relación de Aspecto, Filtro, VSync)
        const std::string fsVal = std::string(game.IsFullscreenEnabled()
            ? PickLangText(lang, "PANTALLA COMPLETA", "FULLSCREEN")
            : PickLangText(lang, "MODO VENTANA", "WINDOWED"));
        drawSettingRow(0, PickLangText(lang, "Modo de Pantalla:", "Screen Mode:"),
                       fsVal, game.IsFullscreenEnabled() ? kGreenOnline : kSnesGlobeSlotFill,
                       SystemOptionKind::FullscreenMode);

        const int scaleMult = game.GetWindowScaleMultiplier();
        const std::string scaleVal = std::to_string(scaleMult) + "x (" +
            std::to_string(kCanvasWidth * scaleMult) + "x" +
            std::to_string(kCanvasHeight * scaleMult) + ")";
        drawSettingRow(1, PickLangText(lang, "Resolución / Escala:", "Resolution / Scale:"),
                       scaleVal, kSnesGlobeSlotFill, SystemOptionKind::WindowScale);

        const std::string fpsVal = std::to_string(game.GetTargetFps()) + " FPS";
        drawSettingRow(2, PickLangText(lang, "Límite de FPS:", "FPS Limit:"),
                       fpsVal, kSnesGlobeSlotFill, SystemOptionKind::TargetFps);

        const VideoAspectMode aspect = game.GetVideoAspectMode();
        const std::string aspectVal = std::string(aspect == VideoAspectMode::Keep16x9
            ? PickLangText(lang, "Mantener 16:9", "Keep 16:9")
            : (aspect == VideoAspectMode::PixelPerfect
                ? PickLangText(lang, "Pixel Perfect 1:1", "Pixel Perfect 1:1")
                : PickLangText(lang, "Llenar Ventana", "Fill Window")));
        drawSettingRow(3, PickLangText(lang, "Relación de Aspecto:", "Aspect Ratio:"),
                       aspectVal, kSnesGlobeSlotFill, SystemOptionKind::VideoAspectMode);

        const std::string filterVal = std::string(game.IsSmoothVideoFilter()
            ? PickLangText(lang, "Suave (Bilineal)", "Smooth (Bilinear)")
            : PickLangText(lang, "Pixel-Art Nitido", "Crisp Pixel-Art"));
        drawSettingRow(4, PickLangText(lang, "Filtro de Video:", "Video Filter:"),
                       filterVal, game.IsSmoothVideoFilter() ? kAmberWarning : kSnesGlobeSlotFill,
                       SystemOptionKind::VideoFilterMode);

        const std::string vsyncVal = std::string(game.IsVsyncEnabled()
            ? PickLangText(lang, "ACTIVADO", "ENABLED")
            : PickLangText(lang, "DESACTIVADO", "DISABLED"));
        drawSettingRow(5, PickLangText(lang, "Sincronización VSync:", "VSync:"),
                       vsyncVal, game.IsVsyncEnabled() ? kGreenOnline : ColorRGBA{71, 85, 105, 255},
                       SystemOptionKind::VSyncEnabled);
    } else if (activeTab == 1) {
        // EN: Gameplay settings (Difficulty, Auto-save, Ticket closing mode)
        // ES: Ajustes de Jugabilidad (Dificultad, Auto-guardado, Cierre de tickets)
        const int diff = game.GetDifficultyLevel();
        const std::string diffVal = std::string(diff == 0
            ? PickLangText(lang, "Relajado (0.8x)", "Relaxed (0.8x)")
            : (diff == 2 ? PickLangText(lang, "Exigente (1.25x)", "Hardcore (1.25x)")
                         : PickLangText(lang, "Normal (1.0x)", "Normal (1.0x)")));
        drawSettingRow(0, PickLangText(lang, "Dificultad (SLA):", "Difficulty (SLA):"),
                       diffVal, diff == 2 ? kRedDanger : (diff == 0 ? kGreenOnline : kActiveBlue),
                       SystemOptionKind::DifficultyMode);

        drawSettingRow(1, PickLangText(lang, "Guardado Automático:", "Auto-Save:"),
                       std::string(game.IsAutoSaveEnabled()
                           ? PickLangText(lang, "ACTIVADO", "ENABLED")
                           : PickLangText(lang, "DESACTIVADO", "DISABLED")),
                       game.IsAutoSaveEnabled() ? kGreenOnline : ColorRGBA{71, 85, 105, 255},
                       SystemOptionKind::AutoSaveEnabled);

        drawSettingRow(2, PickLangText(lang, "Cierre de Tickets:", "Ticket Closing:"),
                       std::string(game.IsRequireActionToClose()
                           ? PickLangText(lang, "Requiere Acción", "Require Action")
                           : PickLangText(lang, "Directo", "Direct")),
                       game.IsRequireActionToClose() ? kAmberWarning : kActiveBlue,
                       SystemOptionKind::ConfirmTicketClose);
    } else if (activeTab == 2) {
        // EN: Accessibility settings (Language, Audio/TTS, Reduce Motion, High Contrast)
        // ES: Ajustes de Accesibilidad (Idioma, Audio/TTS, Reducir Movimiento, Alto Contraste)
        drawSettingRow(0, PickLangText(lang, "Idioma / Language:", "Language / Idioma:"),
                       (lang == GameLanguage::English) ? "ENGLISH" : "ESPAÑOL",
                       kActiveBlue, SystemOptionKind::LanguageSetting);

        const bool audioOn = game.IsAudioEnabled();
        drawSettingRow(1, PickLangText(lang, "Audio y Voz TTS:", "Audio & TTS Voice:"),
                       std::string(audioOn ? PickLangText(lang, "ACTIVADO", "ENABLED")
                                           : PickLangText(lang, "SILENCIADO", "MUTED")),
                       audioOn ? kGreenOnline : kRedDanger, SystemOptionKind::AudioTtsEnabled);

        drawSettingRow(2, PickLangText(lang, "Reducir Movimiento:", "Reduce Motion:"),
                       std::string(game.IsReduceMotion()
                           ? PickLangText(lang, "ACTIVADO", "ON")
                           : PickLangText(lang, "DESACTIVADO", "OFF")),
                       game.IsReduceMotion() ? kGreenOnline : ColorRGBA{71, 85, 105, 255},
                       SystemOptionKind::ReduceMotion);

        drawSettingRow(3, PickLangText(lang, "Alto Contraste UI:", "High Contrast UI:"),
                       std::string(game.IsHighContrastUi()
                           ? PickLangText(lang, "ACTIVADO", "ON")
                           : PickLangText(lang, "DESACTIVADO", "OFF")),
                       game.IsHighContrastUi() ? kGreenOnline : ColorRGBA{71, 85, 105, 255},
                       SystemOptionKind::HighContrastUi);
    } else {
        // EN: Interface & System settings (HUD detail, Toast alerts, AI engine, Save slots)
        // ES: Ajustes de Interfaz y Sistema (Detalle HUD, Alertas Toast, Motor IA, Ranuras)
        drawSettingRow(0, PickLangText(lang, "Detalle del HUD:", "HUD Detail:"),
                       std::string(game.IsCompactHud()
                           ? PickLangText(lang, "Compacto", "Compact")
                           : PickLangText(lang, "Detallado", "Detailed")),
                       kActiveBlue, SystemOptionKind::ShowHudKpis);

        drawSettingRow(1, PickLangText(lang, "Alertas Toast:", "Toast Alerts:"),
                       std::string(game.IsShowToastAlerts()
                           ? PickLangText(lang, "ACTIVADAS", "ON")
                           : PickLangText(lang, "SILENCIADAS", "OFF")),
                       game.IsShowToastAlerts() ? kGreenOnline : ColorRGBA{71, 85, 105, 255},
                       SystemOptionKind::ShowToastAlerts);

        const int aiRowY = panelRect.posY + 12 + 2 * 38;
        const RectInt aiBox{panelRect.posX + 14, aiRowY, panelRect.width - 28, 32};
        canvas.FillRoundedRect(aiBox, kSnesGlobeDeepShade);
        canvas.DrawRoundedRect(aiBox, kSnesGlobeOutline);
        DrawSnesShadowText(canvas, aiBox.posX + 12, aiBox.posY + 12,
                           PickLangText(lang, "Motor IA Local (Qwen2.5-0.5B):", "Local AI Engine (Qwen2.5-0.5B):"),
                           ColorRGBA{255, 255, 255, 255});
        DrawSnesShadowText(canvas, aiBox.posX + aiBox.width - 150, aiBox.posY + 12,
                           game.IsAiModelLoaded()
                               ? PickLangText(lang, "CARGADO (Offline)", "LOADED (Offline)")
                               : PickLangText(lang, "RESPALDO", "FALLBACK"),
                           game.IsAiModelLoaded() ? ColorRGBA{134, 239, 172, 255} : kAmberWarning);

        const RectInt slotsBtn{panelRect.posX + 16, panelRect.posY + 174, panelRect.width - 32, 36};
        canvas.FillRoundedRect(slotsBtn, slotsBtn.Contains(mousePos.posX, mousePos.posY)
            ? ColorRGBA{88, 66, 148, 255} : ColorRGBA{58, 42, 108, 255});
        canvas.DrawRoundedRect(slotsBtn, ColorRGBA{167, 139, 250, 255});
        const std::string slotsLabel = std::string(PickLangText(lang, "GESTIONAR PARTIDAS (Ranura #", "MANAGE SAVE SLOTS (Slot #")) +
                                       std::to_string(game.GetActiveSaveSlot() + 1) + ")";
        const int slotsW = canvas.MeasureTextWidth(slotsLabel, 1);
        canvas.DrawText(slotsBtn.posX + (slotsBtn.width - slotsW) / 2, slotsBtn.posY + 14,
                        slotsLabel, ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{slotsBtn, UiHitTargetKind::OpenSaveSlots, 0});
    }

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? kGreenOnline : kRedDanger;
        const RectInt toastRect{kPanelX, kCanvasHeight - 28, kPanelW, 16};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 10, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }
}

void GameRenderer::RenderPcDesktop(PixelCanvas& canvas, const SupportGame& game,
                                   const PointInt mousePos,
                                   std::vector<UiHitBox>& hitBoxes) const {
    // EN: Zita OS selectable wallpaper (0=Wave, 1=Dunes)
    // ES: Fondo de pantalla seleccionable de Zita OS (0=Ola, 1=Dunas)
    const int wpIdx = std::clamp(game.GetDesktopWallpaperIndex(), 0, 1);
    const PixelImage& activeWallpaper = desktopWallpapers_[static_cast<std::size_t>(wpIdx)];
    if (activeWallpaper.IsValid()) {
        canvas.BlitImage(0, 0, activeWallpaper);
    } else {
        for (int rowY = 0; rowY < kCanvasHeight; ++rowY) {
            const int ratio = (rowY * 100) / kCanvasHeight;
            canvas.FillRect(RectInt{0, rowY, kCanvasWidth, 1},
                            ColorRGBA{static_cast<std::uint8_t>(120 - ratio / 2),
                                      static_cast<std::uint8_t>(160 - ratio),
                                      static_cast<std::uint8_t>(240 - ratio / 3), 255});
        }
    }

    // EN: Register full-screen wallpaper click target first so icons/dock/windows take priority
    // ES: Registra primero el fondo completo para que íconos/dock/ventanas tengan prioridad
    hitBoxes.push_back(UiHitBox{RectInt{0, 0, kCanvasWidth, kCanvasHeight},
                                UiHitTargetKind::DesktopWallpaperClick, 0});

    const bool blinkColon = (static_cast<int>(game.GetAnimationClockSeconds() * 2.0F) % 2) == 0;
    const auto twoDigits = [](const int val) -> std::string {
        return (val < 10 ? "0" : "") + std::to_string(val);
    };
    const std::string liveTimeStr = twoDigits(game.GetInGameHour()) + (blinkColon ? ":" : " ") +
                                    twoDigits(game.GetInGameMinute());
    const std::string liveDateStr = "D" + std::to_string(game.GetCurrentDayIndex()) + "S" +
                                    std::to_string(game.GetCurrentWeekIndex());

    // EN: Left-side retro OS desktop shortcuts (Marcaje LoG, SuperSupport, Sistema_Zita)
    // ES: Accesos directos del escritorio izquierdo (Marcaje LoG, SuperSupport, Sistema_Zita)
    const bool clockedIn = game.IsClockedInToday();
    const RectInt logIconRect{16, 18, 76, 62};
    const bool logHover = logIconRect.Contains(mousePos.posX, mousePos.posY);
    if (logHover) {
        canvas.FillRoundedRect(logIconRect, ColorRGBA{255, 255, 255, 70});
        canvas.DrawRoundedRect(logIconRect, ColorRGBA{255, 255, 255, 180});
    }
    if (logLogo36_.IsValid()) {
        canvas.BlitImage(logIconRect.posX + (logIconRect.width - logLogo36_.imageWidth) / 2,
                         logIconRect.posY + 2, logLogo36_);
    } else {
        const RectInt logBox{logIconRect.posX + 20, logIconRect.posY + 6, 36, 30};
        canvas.FillRoundedRect(logBox, clockedIn ? kGreenOnline : ColorRGBA{108, 178, 232, 255});
        canvas.DrawRoundedRect(logBox, ColorRGBA{24, 34, 52, 255});
        canvas.FillRect(RectInt{logBox.posX + 2, logBox.posY + 2, 14, 4}, ColorRGBA{255, 255, 255, 180});
        canvas.DrawText(logBox.posX + 9, logBox.posY + 12, "LoG", ColorRGBA{255, 255, 255, 255}, 1);
    }
    canvas.DrawText(logIconRect.posX + 10, logIconRect.posY + 41, "Marcaje LoG", ColorRGBA{15, 23, 42, 220}, 1);
    canvas.DrawText(logIconRect.posX + 9, logIconRect.posY + 40, "Marcaje LoG", ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(logIconRect.posX + 12, logIconRect.posY + 51,
                    clockedIn ? "MARCADO" : "PENDIENTE",
                    clockedIn ? ColorRGBA{134, 239, 172, 255} : kYellowWidget, 1);
    hitBoxes.push_back(UiHitBox{logIconRect, UiHitTargetKind::DesktopOpenLoG, 0});

    const RectInt appIconRect{16, 100, 76, 62};
    const bool appHover = appIconRect.Contains(mousePos.posX, mousePos.posY);
    if (appHover) {
        canvas.FillRoundedRect(appIconRect, ColorRGBA{255, 255, 255, 70});
        canvas.DrawRoundedRect(appIconRect, ColorRGBA{255, 255, 255, 180});
    }
    const RectInt iconBox{appIconRect.posX + 18, appIconRect.posY + 4, 40, 34};
    canvas.FillRoundedRect(iconBox, clockedIn ? ColorRGBA{56, 189, 248, 220} : ColorRGBA{100, 116, 139, 210});
    canvas.DrawRoundedRect(iconBox, ColorRGBA{255, 255, 255, 255});
    const PixelImage& activeLogo32 = GetCompanyLogo32(game.GetActiveVertical());
    if (activeLogo32.IsValid()) {
        canvas.BlitImage(iconBox.posX + 4, iconBox.posY + 1, activeLogo32);
    } else {
        canvas.DrawText(iconBox.posX + 8, iconBox.posY + 11, "SS", ColorRGBA{255, 255, 255, 255}, 2);
    }
    canvas.DrawText(appIconRect.posX + 6, appIconRect.posY + 42, "SuperSupport", ColorRGBA{15, 23, 42, 220}, 1);
    canvas.DrawText(appIconRect.posX + 5, appIconRect.posY + 41, "SuperSupport", ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(appIconRect.posX + 14, appIconRect.posY + 51,
                    clockedIn ? PickLangText(game.GetLanguage(), "[Abrir]", "[Open]")
                              : PickLangText(game.GetLanguage(), "[Marca LoG]", "[Clock LoG]"),
                    clockedIn ? kYellowWidget : ColorRGBA{226, 232, 240, 255}, 1);
    hitBoxes.push_back(UiHitBox{appIconRect, UiHitTargetKind::DesktopOpenSuperSupport, 0});

    // Sistema_Zita hard drive icon + Desktop Documents folder icon
    if (desktopDiskIcon_.IsValid()) {
        canvas.BlitImage(34, 170, desktopDiskIcon_);
    } else {
        const RectInt zitaDisk{28, 174, 34, 28};
        canvas.FillRoundedRect(zitaDisk, ColorRGBA{203, 213, 225, 245});
        canvas.DrawRoundedRect(zitaDisk, ColorRGBA{51, 65, 85, 255});
    }
    canvas.DrawText(16, 207, "Sistema_Zita", ColorRGBA{15, 23, 42, 220}, 1);
    canvas.DrawText(15, 206, "Sistema_Zita", ColorRGBA{255, 255, 255, 255}, 1);

    if (desktopFolderIcon_.IsValid() && game.GetOpenDesktopApp() == DesktopAppKind::None) {
        canvas.BlitImage(108, 22, desktopFolderIcon_);
        const std::string_view folderLabel = PickLangText(game.GetLanguage(), "Carpetas", "Folders");
        canvas.DrawText(102, 57, folderLabel, ColorRGBA{15, 23, 42, 220}, 1);
        canvas.DrawText(101, 56, folderLabel, ColorRGBA{255, 255, 255, 255}, 1);
    }

    if (game.GetOpenDesktopApp() == DesktopAppKind::None) {
        // EN: Desktop Terminal shortcut icon for entering cheat commands (e.g. AMBITION)
        // ES: Ícono de Terminal en el escritorio para ingresar trucos (ej: AMBITION)
        const RectInt termHit{100, 92, 48, 48};
        const bool termHover = termHit.Contains(mousePos.posX, mousePos.posY);
        const int termY = termHover ? 94 : 96;
        if (desktopTerminalIcon_.IsValid()) {
            canvas.BlitImage(108, termY, desktopTerminalIcon_);
        } else {
            const RectInt termBox{108, termY, 32, 26};
            canvas.FillRoundedRect(termBox, termHover ? ColorRGBA{30, 41, 59, 255} : ColorRGBA{15, 23, 42, 245});
            canvas.DrawRoundedRect(termBox, termHover ? ColorRGBA{74, 222, 128, 255} : ColorRGBA{148, 163, 184, 255});
            canvas.FillRect(RectInt{termBox.posX + 1, termBox.posY + 1, termBox.width - 2, 6}, ColorRGBA{51, 65, 85, 255});
            canvas.DrawText(termBox.posX + 5, termBox.posY + 12, ">_", ColorRGBA{74, 222, 128, 255}, 1);
        }
        canvas.DrawText(103, 127, "Terminal", ColorRGBA{15, 23, 42, 220}, 1);
        canvas.DrawText(102, 126, "Terminal", termHover ? kYellowWidget : ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{termHit, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::Terminal)});

        // EN: Desktop SOP Flowcharts manual shortcut icon
        // ES: Ícono de escritorio para el Manual de SOPs con diagramas de flujo
        const RectInt sopHit{100, 152, 48, 48};
        const bool sopHover = sopHit.Contains(mousePos.posX, mousePos.posY);
        const int sopIconY = sopHover ? 154 : 156;
        const RectInt sopBox{108, sopIconY, 32, 26};
        canvas.FillRoundedRect(sopBox, sopHover ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
        canvas.DrawRoundedRect(sopBox, sopHover ? kSnesGlobeHoverSpec : kSnesGlobeSpecular);
        canvas.FillRect(RectInt{sopBox.posX + 5, sopBox.posY + 5, 10, 6}, ColorRGBA{56, 189, 248, 255});
        canvas.DrawLine(sopBox.posX + 10, sopBox.posY + 11, sopBox.posX + 10, sopBox.posY + 15, kYellowWidget);
        canvas.FillRect(RectInt{sopBox.posX + 14, sopBox.posY + 15, 12, 6}, ColorRGBA{74, 222, 128, 255});
        canvas.DrawLine(sopBox.posX + 10, sopBox.posY + 15, sopBox.posX + 14, sopBox.posY + 17, kYellowWidget);
        canvas.DrawText(109, 187, "SOPs", ColorRGBA{15, 23, 42, 220}, 1);
        canvas.DrawText(108, 186, "SOPs", sopHover ? kYellowWidget : ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{sopHit, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::SopManual)});
    }

    if (zCorpLogo48_.IsValid() && game.GetOpenDesktopApp() == DesktopAppKind::None) {
        canvas.BlitImage(28, 236, zCorpLogo48_);
        canvas.DrawText(18, 289, "Z CORP OS", ColorRGBA{15, 23, 42, 220}, 1);
        canvas.DrawText(17, 288, "Z CORP OS", ColorRGBA{255, 255, 255, 255}, 1);
    }

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? kGreenOnline : kRedDanger;
        const RectInt toastRect{140, 10, 360, 16};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 10, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }

    // EN: Frosted-glass Mac-style Bottom Floating Dock (Clock, Calendar, Notes, Calculator, Email, Zbrowser, Power)
    // ES: Dock flotante inferior estilo Mac translúcido (Reloj, Calendario, Notas, Calc, Correo, Zbrowser, Apagar)
    constexpr int kDockW = 395;
    constexpr int kDockH = 44;
    const int dockX = (kCanvasWidth - kDockW) / 2;
    const int dockY = kCanvasHeight - kDockH - 8;
    const RectInt dockRect{dockX, dockY, kDockW, kDockH};
    canvas.FillRoundedRect(RectInt{dockRect.posX + 2, dockRect.posY + 2, dockRect.width, dockRect.height},
                           ColorRGBA{15, 23, 42, 95});
    canvas.FillRoundedRect(dockRect, ColorRGBA{228, 232, 248, 215});
    canvas.DrawRoundedRect(dockRect, ColorRGBA{255, 255, 255, 240});

    // Live clock widget on the left of the bottom dock
    const RectInt dockClockBtn{dockX + 8, dockY + 5, 52, 34};
    canvas.FillRoundedRect(dockClockBtn, ColorRGBA{248, 250, 252, 235});
    canvas.DrawRoundedRect(dockClockBtn, ColorRGBA{148, 163, 184, 255});
    canvas.DrawText(dockClockBtn.posX + 11, dockClockBtn.posY + 6, liveTimeStr, ColorRGBA{15, 23, 42, 255}, 1);
    canvas.DrawText(dockClockBtn.posX + 11, dockClockBtn.posY + 19, liveDateStr, kActiveBlue, 1);
    hitBoxes.push_back(UiHitBox{dockClockBtn, UiHitTargetKind::DesktopOpenApp,
                                static_cast<int>(DesktopAppKind::Calendar)});

    const DesktopAppKind openApp = game.GetOpenDesktopApp();
    struct DockAppItem {
        DesktopAppKind kind;
        std::string_view label;
        ColorRGBA accent;
    };
    const std::array<DockAppItem, 5> kDockApps = {{
        {DesktopAppKind::Calendar,   "Cal",   ColorRGBA{56, 189, 248, 255}},
        {DesktopAppKind::Notes,      "Notas", ColorRGBA{250, 204, 21, 255}},
        {DesktopAppKind::Calculator, "Calc",  ColorRGBA{52, 211, 153, 255}},
        {DesktopAppKind::Email,      "Mail",  ColorRGBA{244, 63, 94, 255}},
        {DesktopAppKind::Browser,    "Web",   ColorRGBA{14, 165, 233, 255}}
    }};
    for (int idx = 0; idx < 5; ++idx) {
        const DockAppItem& item = kDockApps[static_cast<std::size_t>(idx)];
        const RectInt btn{dockX + 66 + idx * 52, dockY + 5, 46, 34};
        const bool isActive = (openApp == item.kind);
        const bool isHover = btn.Contains(mousePos.posX, mousePos.posY);
        if (idx < 5 && dockAppIcons_[static_cast<std::size_t>(idx)].IsValid()) {
            const PixelImage& appIcon = dockAppIcons_[static_cast<std::size_t>(idx)];
            const int iconX = btn.posX + (btn.width - appIcon.imageWidth) / 2;
            const int iconY = btn.posY + (btn.height - appIcon.imageHeight) / 2 - (isHover ? 2 : 0);
            canvas.BlitImage(iconX, iconY, appIcon);
            if (item.kind == DesktopAppKind::Email) {
                const int unread = game.GetUnreadEmailCount();
                if (unread > 0) {
                    canvas.FillCircle(iconX + appIcon.imageWidth - 2, iconY + 3, 5, ColorRGBA{220, 38, 38, 255});
                    canvas.DrawText(iconX + appIcon.imageWidth - 4, iconY, std::to_string(std::min(9, unread)),
                                    ColorRGBA{255, 255, 255, 255}, 1);
                }
            }
        } else if (item.kind == DesktopAppKind::Email) {
            // EN: Crisp hi-bit envelope icon for Z-Mail in the dock
            // ES: Ícono pixel art de sobre para Z-Mail en el dock
            const int envX = btn.posX + 11;
            const int envY = btn.posY + 7 - (isHover ? 2 : 0);
            canvas.FillRoundedRect(RectInt{envX, envY, 24, 18}, ColorRGBA{244, 63, 94, 255});
            canvas.FillRoundedRect(RectInt{envX + 2, envY + 2, 20, 14}, ColorRGBA{255, 255, 255, 255});
            canvas.DrawLine(envX + 2, envY + 3, envX + 12, envY + 10, ColorRGBA{225, 29, 72, 255});
            canvas.DrawLine(envX + 21, envY + 3, envX + 12, envY + 10, ColorRGBA{225, 29, 72, 255});
            const int unread = game.GetUnreadEmailCount();
            if (unread > 0) {
                canvas.FillCircle(envX + 22, envY + 2, 5, ColorRGBA{220, 38, 38, 255});
                canvas.DrawText(envX + 20, envY - 1, std::to_string(std::min(9, unread)),
                                ColorRGBA{255, 255, 255, 255}, 1);
            }
        } else if (item.kind == DesktopAppKind::Browser) {
            // EN: Crisp hi-bit globe icon for Zbrowser in the dock
            // ES: Ícono pixel art de globo para Zbrowser en el dock
            const int cx = btn.posX + 23;
            const int cy = btn.posY + 16 - (isHover ? 2 : 0);
            canvas.FillCircle(cx, cy, 11, ColorRGBA{14, 165, 233, 255});
            canvas.FillCircle(cx, cy, 9, ColorRGBA{56, 189, 248, 255});
            canvas.DrawLine(cx - 9, cy, cx + 9, cy, ColorRGBA{224, 242, 254, 255});
            canvas.DrawLine(cx, cy - 9, cx, cy + 9, ColorRGBA{224, 242, 254, 255});
            canvas.DrawText(cx - 3, cy - 4, "Z", ColorRGBA{15, 23, 42, 255}, 1);
        } else {
            canvas.FillRoundedRect(RectInt{btn.posX + 11, btn.posY + 5, 24, 24}, item.accent);
        }
        if (isActive) {
            canvas.FillCircle(btn.posX + btn.width / 2, btn.posY + btn.height - 1, 1, kActiveBlue);
        }
        hitBoxes.push_back(UiHitBox{btn, UiHitTargetKind::DesktopOpenApp, static_cast<int>(item.kind)});
    }

    // Vertical divider before Power Off button
    canvas.FillRect(RectInt{dockX + 328, dockY + 8, 1, kDockH - 16}, ColorRGBA{148, 163, 184, 255});

    // Power Off button on the right side of the bottom dock
    const RectInt dockPowerBtn{dockX + 335, dockY + 5, 52, 34};
    const bool dockPowerHover = dockPowerBtn.Contains(mousePos.posX, mousePos.posY);
    if (dockPowerIcon_.IsValid()) {
        if (dockPowerHover) {
            canvas.FillRoundedRect(dockPowerBtn, ColorRGBA{254, 202, 202, 120});
        }
        const int pwrX = dockPowerBtn.posX + (dockPowerBtn.width - dockPowerIcon_.imageWidth) / 2;
        const int pwrY = dockPowerBtn.posY + (dockPowerBtn.height - dockPowerIcon_.imageHeight) / 2 -
                         (dockPowerHover ? 2 : 0);
        canvas.BlitImage(pwrX, pwrY, dockPowerIcon_);
    } else {
        canvas.FillRoundedRect(dockPowerBtn, dockPowerHover ? ColorRGBA{220, 38, 38, 255} : kRedDanger);
        canvas.DrawRoundedRect(dockPowerBtn, ColorRGBA{254, 202, 202, 255});
        canvas.DrawText(dockPowerBtn.posX + 10, dockPowerBtn.posY + 13,
                        PickLangText(game.GetLanguage(), "Apagar", "Power"),
                        ColorRGBA{255, 255, 255, 255}, 1);
    }
    hitBoxes.push_back(UiHitBox{dockPowerBtn, UiHitTargetKind::DesktopPowerOffPc, 0});

    // EN: Render active floating desktop mini-application window
    // ES: Renderiza la ventana flotante de la miniaplicación activa en el escritorio
    if (openApp == DesktopAppKind::Calendar) {
        const RectInt winRect{144, 26, 422, 272};
        canvas.FillRoundedRect(winRect, ColorRGBA{248, 250, 252, 255});
        canvas.DrawRoundedRect(winRect, kActiveBlue);
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24}, kNavySidebar);
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9, "CALENDARIO Y EVENTOS",
                        ColorRGBA{255, 255, 255, 255}, 1);
        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        const int calY = game.GetCalendarYear();
        const int calM = game.GetCalendarMonth();
        const int calD = game.GetCalendarSelectedDay();
        static constexpr std::array<std::string_view, 12> kMonthNames = {
            "Ene", "Feb", "Mar", "Abr", "May", "Jun", "Jul", "Ago", "Sep", "Oct", "Nov", "Dic"
        };

        // Year & Month navigation bar
        const int navY = winRect.posY + 32;
        const RectInt prevYearBtn{winRect.posX + 10, navY, 22, 18};
        const RectInt nextYearBtn{winRect.posX + 78, navY, 22, 18};
        const RectInt prevMonthBtn{winRect.posX + 114, navY, 20, 18};
        const RectInt nextMonthBtn{winRect.posX + 178, navY, 20, 18};
        for (const auto& [btn, lbl, kind, delta] : {
                std::tuple{prevYearBtn, "<<", UiHitTargetKind::DesktopCalNavYear, -1},
                std::tuple{nextYearBtn, ">>", UiHitTargetKind::DesktopCalNavYear, 1},
                std::tuple{prevMonthBtn, "<", UiHitTargetKind::DesktopCalNavMonth, -1},
                std::tuple{nextMonthBtn, ">", UiHitTargetKind::DesktopCalNavMonth, 1}}) {
            canvas.FillRoundedRect(btn, btn.Contains(mousePos.posX, mousePos.posY) ? kSkyPillBg : kChatBg);
            canvas.DrawRoundedRect(btn, kBorderGray);
            canvas.DrawText(btn.posX + 5, btn.posY + 5, lbl, kTextDark, 1);
            hitBoxes.push_back(UiHitBox{btn, kind, delta});
        }
        canvas.DrawText(winRect.posX + 38, navY + 5, std::to_string(calY), kTextDark, 1);
        canvas.DrawText(winRect.posX + 144, navY + 5,
                        kMonthNames[static_cast<std::size_t>(std::clamp(calM, 1, 12) - 1)], kTextDark, 1);

        // 7x6 Gregorian calendar grid (Monday-first)
        static constexpr std::array<std::string_view, 7> kDayCols = {
            "Lu", "Ma", "Mi", "Ju", "Vi", "Sa", "Do"
        };
        const int gridX = winRect.posX + 10;
        const int gridY = navY + 26;
        for (int col = 0; col < 7; ++col) {
            canvas.DrawText(gridX + col * 27 + 6, gridY, kDayCols[static_cast<std::size_t>(col)], kTextMuted, 1);
        }
        auto daysInMonth = [](const int yr, const int mo) -> int {
            static constexpr std::array<int, 12> kMd = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            if (mo == 2) {
                const bool leap = ((yr % 4 == 0) && (yr % 100 != 0)) || (yr % 400 == 0);
                return leap ? 29 : 28;
            }
            return kMd[static_cast<std::size_t>(mo - 1)];
        };
        auto mondayFirstDow = [](int yr, const int mo, const int dy) -> int {
            static constexpr std::array<int, 12> kSak = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
            if (mo < 3) {
                yr -= 1;
            }
            const int sunZero = (yr + yr / 4 - yr / 100 + yr / 400 + kSak[static_cast<std::size_t>(mo - 1)] + dy) % 7;
            return (sunZero + 6) % 7;
        };
        const int firstOffset = mondayFirstDow(calY, calM, 1);
        const int monthDays = daysInMonth(calY, calM);
        const auto& calEvents = game.GetCalendarEvents();
        const std::time_t rawCalNow = std::time(nullptr);
        std::tm localNow{};
        if (const std::tm* tmPtr = std::localtime(&rawCalNow); tmPtr != nullptr) {
            localNow = *tmPtr;
        }
        for (int dayNum = 1; dayNum <= monthDays; ++dayNum) {
            const int slot = firstOffset + (dayNum - 1);
            const int col = slot % 7;
            const int row = slot / 7;
            const RectInt dayCell{gridX + col * 27, gridY + 14 + row * 28, 25, 25};
            const bool isSelected = (dayNum == calD);
            const bool isTodayReal = (calY == (localNow.tm_year + 1900) &&
                                      calM == (localNow.tm_mon + 1) &&
                                      dayNum == localNow.tm_mday);
            bool hasEvent = false;
            for (const auto& ev : calEvents) {
                if (ev.year == calY && ev.month == calM && ev.day == dayNum) {
                    hasEvent = true;
                    break;
                }
            }
            canvas.FillRoundedRect(dayCell, isSelected ? kActiveBlue
                                                       : (isTodayReal ? ColorRGBA{220, 252, 231, 255} : ColorRGBA{255, 255, 255, 255}));
            canvas.DrawRoundedRect(dayCell, isSelected ? kYellowWidget : (hasEvent ? kGreenOnline : kBorderGray));
            canvas.DrawText(dayCell.posX + (dayNum < 10 ? 9 : 6), dayCell.posY + 7,
                            std::to_string(dayNum),
                            isSelected ? ColorRGBA{255, 255, 255, 255} : kTextDark, 1);
            if (hasEvent) {
                canvas.FillCircle(dayCell.posX + 20, dayCell.posY + 5, 2, kYellowWidget);
            }
            hitBoxes.push_back(UiHitBox{dayCell, UiHitTargetKind::DesktopCalSelectDay, dayNum});
        }

        // Right-side Events panel for selected date
        const RectInt evPanel{winRect.posX + 208, navY, 204, 224};
        canvas.FillRoundedRect(evPanel, ColorRGBA{255, 255, 255, 255});
        canvas.DrawRoundedRect(evPanel, kBorderGray);
        const std::string selDateStr = twoDigits(calD) + "/" + twoDigits(calM) + "/" + std::to_string(calY);
        canvas.DrawText(evPanel.posX + 8, evPanel.posY + 8,
                        std::string(PickLangText(game.GetLanguage(), "Eventos ", "Events ")) + selDateStr, kTextDark, 1);

        const bool blink = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F;
        const RectInt evInput{evPanel.posX + 8, evPanel.posY + 24, 152, 20};
        canvas.FillRoundedRect(evInput, kChatBg);
        canvas.DrawRoundedRect(evInput, kActiveBlue);
        const std::string evDraftDisp = game.GetCalendarEventDraft().empty()
            ? (blink ? std::string("|") : std::string(PickLangText(game.GetLanguage(), "Nuevo evento...", "New event...")))
            : (game.GetCalendarEventDraft() + (blink ? "|" : ""));
        canvas.DrawText(evInput.posX + 5, evInput.posY + 6,
                        TruncateLabel(evDraftDisp, 22),
                        game.GetCalendarEventDraft().empty() ? kTextMuted : kTextDark, 1);

        const RectInt addEvBtn{evInput.posX + evInput.width + 4, evInput.posY, 32, 20};
        canvas.FillRoundedRect(addEvBtn, kGreenOnline);
        canvas.DrawText(addEvBtn.posX + 12, addEvBtn.posY + 6, "+", ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{addEvBtn, UiHitTargetKind::DesktopCalAddEvent, 0});

        int evRowY = evPanel.posY + 52;
        for (std::size_t evIdx = 0; evIdx < calEvents.size() && evRowY + 20 <= evPanel.posY + evPanel.height - 6; ++evIdx) {
            const auto& ev = calEvents[evIdx];
            if (ev.year != calY || ev.month != calM || ev.day != calD) {
                continue;
            }
            const RectInt rowBox{evPanel.posX + 8, evRowY, evPanel.width - 16, 20};
            canvas.FillRoundedRect(rowBox, kSkyPillBg);
            canvas.DrawText(rowBox.posX + 6, rowBox.posY + 6, TruncateLabel(ev.title, 22), kTextDark, 1);
            const RectInt delBtn{rowBox.posX + rowBox.width - 18, rowBox.posY + 2, 14, 16};
            canvas.FillRoundedRect(delBtn, kRedDanger);
            canvas.DrawText(delBtn.posX + 4, delBtn.posY + 4, "x", ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{delBtn, UiHitTargetKind::DesktopCalDeleteEvent, static_cast<int>(evIdx)});
            evRowY += 24;
        }
    } else if (openApp == DesktopAppKind::Notes) {
        const RectInt winRect{166, 48, 380, 254};
        canvas.FillRoundedRect(winRect, ColorRGBA{254, 252, 232, 255});
        canvas.DrawRoundedRect(winRect, kYellowWidget);
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24}, kNavySidebar);
        const GameLanguage lang = game.GetLanguage();
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9,
                        PickLangText(lang, "NOTAS DEL ESCRITORIO", "DESKTOP NOTES"),
                        ColorRGBA{255, 255, 255, 255}, 1);
        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        const bool blink = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F;
        const RectInt noteInput{winRect.posX + 12, winRect.posY + 34, 290, 22};
        canvas.FillRoundedRect(noteInput, ColorRGBA{255, 255, 255, 255});
        canvas.DrawRoundedRect(noteInput, kActiveBlue);
        const std::string noteDisp = game.GetDesktopNoteDraft().empty()
            ? (blink ? "|" : std::string(PickLangText(lang, "Escribe una nota y presiona Enter...", "Write a note and press Enter...")))
            : (game.GetDesktopNoteDraft() + (blink ? "|" : ""));
        canvas.DrawText(noteInput.posX + 6, noteInput.posY + 7,
                        TruncateLabel(noteDisp, 42),
                        game.GetDesktopNoteDraft().empty() ? kTextMuted : kTextDark, 1);

        const RectInt addNoteBtn{noteInput.posX + noteInput.width + 6, noteInput.posY, 60, 22};
        canvas.FillRoundedRect(addNoteBtn, kGreenOnline);
        canvas.DrawText(addNoteBtn.posX + 10, addNoteBtn.posY + 7,
                        PickLangText(lang, "Guardar", "Save"), ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{addNoteBtn, UiHitTargetKind::DesktopNoteAdd, 0});

        const auto& notes = game.GetDesktopNotes();
        int noteY = winRect.posY + 66;
        for (std::size_t noteIdx = 0; noteIdx < notes.size() && noteY + 22 <= winRect.posY + winRect.height - 8; ++noteIdx) {
            const RectInt rowBox{winRect.posX + 12, noteY, winRect.width - 24, 22};
            canvas.FillRoundedRect(rowBox, ColorRGBA{255, 255, 255, 255});
            canvas.DrawRoundedRect(rowBox, ColorRGBA{226, 232, 240, 255});
            canvas.DrawText(rowBox.posX + 8, rowBox.posY + 7, TruncateLabel(notes[noteIdx], 44), kTextDark, 1);
            const RectInt delBtn{rowBox.posX + rowBox.width - 20, rowBox.posY + 3, 16, 16};
            canvas.FillRoundedRect(delBtn, kRedDanger);
            canvas.DrawText(delBtn.posX + 5, delBtn.posY + 4, "x", ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{delBtn, UiHitTargetKind::DesktopNoteDelete, static_cast<int>(noteIdx)});
            noteY += 26;
        }
    } else if (openApp == DesktopAppKind::Calculator) {
        const RectInt winRect{252, 48, 212, 256};
        canvas.FillRoundedRect(winRect, ColorRGBA{30, 41, 59, 255});
        canvas.DrawRoundedRect(winRect, ColorRGBA{52, 211, 153, 255});
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24}, ColorRGBA{15, 23, 42, 255});
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9, "CALCULADORA", ColorRGBA{255, 255, 255, 255}, 1);
        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        const RectInt lcdRect{winRect.posX + 12, winRect.posY + 32, winRect.width - 24, 34};
        canvas.FillRoundedRect(lcdRect, ColorRGBA{15, 23, 42, 255});
        canvas.DrawRoundedRect(lcdRect, ColorRGBA{71, 85, 105, 255});
        const std::string& calcText = game.GetCalculatorDisplay();
        const int textW = canvas.MeasureTextWidth(calcText, 2);
        canvas.DrawText(lcdRect.posX + lcdRect.width - textW - 8, lcdRect.posY + 10,
                        calcText, ColorRGBA{110, 231, 183, 255}, 2);

        static constexpr std::array<std::array<char, 4>, 5> kKeys = {{
            {'C', 'B', '/', '*'},
            {'7', '8', '9', '-'},
            {'4', '5', '6', '+'},
            {'1', '2', '3', '='},
            {'0', '.', '=', ' '}
        }};
        for (int row = 0; row < 5; ++row) {
            for (int col = 0; col < 4; ++col) {
                const char key = kKeys[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
                if (key == ' ' || (row == 4 && col == 2)) {
                    continue;
                }
                const int w = (row == 4 && col == 0) ? 92 : 44;
                const int x = winRect.posX + 12 + col * 48;
                const int y = winRect.posY + 74 + row * 34;
                const RectInt keyRect{x, y, w, 30};
                const bool hover = keyRect.Contains(mousePos.posX, mousePos.posY);
                const bool isOp = (key == '+' || key == '-' || key == '*' || key == '/' || key == '=');
                const ColorRGBA bg = (key == 'C' || key == 'B')
                    ? (hover ? ColorRGBA{220, 38, 38, 255} : kRedDanger)
                    : (isOp ? (hover ? kActiveBlueHover : kActiveBlue)
                            : (hover ? ColorRGBA{71, 85, 105, 255} : ColorRGBA{51, 65, 85, 255}));
                canvas.FillRoundedRect(keyRect, bg);
                canvas.DrawRoundedRect(keyRect, ColorRGBA{100, 116, 139, 255});
                const std::string lbl = (key == 'B') ? "<-" : std::string(1, key);
                canvas.DrawText(keyRect.posX + (w / 2) - 4, keyRect.posY + 11, lbl,
                                ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{keyRect, UiHitTargetKind::DesktopCalcButton, static_cast<int>(key)});
            }
        }
    } else if (openApp == DesktopAppKind::Email) {
        // EN: Z-Mail desktop inbox window (payments, company notices, urban news)
        // ES: Ventana de correo Z-Mail (pagos, avisos de empresa y noticias urbanas)
        const GameLanguage lang = game.GetLanguage();
        const RectInt winRect{112, 24, 468, 274};
        canvas.FillRoundedRect(winRect, ColorRGBA{248, 250, 252, 255});
        canvas.DrawRoundedRect(winRect, ColorRGBA{225, 29, 72, 255});
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24},
                        ColorRGBA{136, 19, 55, 255});
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9,
                        PickLangText(lang, "Z-MAIL - BANDEJA DE ENTRADA", "Z-MAIL - INBOX"),
                        ColorRGBA{255, 255, 255, 255}, 1);
        const TeamLeaderProfile& teamLeader = game.GetAssignedTeamLeader();
        canvas.DrawText(winRect.posX + 205, winRect.posY + 9,
                        std::string("TL: ") + std::string(teamLeader.fullName),
                        ColorRGBA{254, 205, 211, 255}, 1);

        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        const int listW = 182;
        canvas.FillRect(RectInt{winRect.posX + listW, winRect.posY + 25, 1, winRect.height - 26},
                        kBorderGray);

        const auto& emails = game.GetInboxEmails();
        const int maxRows = 7;
        for (int idx = 0; idx < static_cast<int>(emails.size()) && idx < maxRows; ++idx) {
            const DesktopEmailMessage& mail = emails[static_cast<std::size_t>(idx)];
            const RectInt rowRect{winRect.posX + 4, winRect.posY + 29 + idx * 34, listW - 8, 32};
            const bool isSel = (game.GetSelectedEmailIndex() == idx);
            const bool hover = rowRect.Contains(mousePos.posX, mousePos.posY);

            canvas.FillRoundedRect(rowRect,
                                   isSel ? ColorRGBA{254, 226, 226, 255}
                                         : (hover ? ColorRGBA{241, 245, 249, 255}
                                                  : ColorRGBA{255, 255, 255, 255}));
            canvas.DrawRoundedRect(rowRect, isSel ? ColorRGBA{225, 29, 72, 255} : kBorderGray);

            if (!mail.isRead) {
                canvas.FillCircle(rowRect.posX + 7, rowRect.posY + 10, 3, ColorRGBA{225, 29, 72, 255});
            }
            const ColorRGBA catColor = (mail.category == EmailCategory::Payment)
                ? kGreenOnline
                : ((mail.category == EmailCategory::News) ? kAmberWarning : kActiveBlue);
            const std::string_view catTag = (mail.category == EmailCategory::Payment)
                ? "$"
                : ((mail.category == EmailCategory::News) ? "N" : "Z");
            canvas.FillRoundedRect(RectInt{rowRect.posX + rowRect.width - 16, rowRect.posY + 4, 12, 11}, catColor);
            canvas.DrawText(rowRect.posX + rowRect.width - 13, rowRect.posY + 6, catTag,
                            ColorRGBA{255, 255, 255, 255}, 1);

            canvas.DrawText(rowRect.posX + 14, rowRect.posY + 5,
                            TruncateLabel(mail.senderName, 20), kTextDark, 1);
            canvas.DrawText(rowRect.posX + 8, rowRect.posY + 18,
                            TruncateLabel(mail.subjectLine, 24), kTextMuted, 1);
            hitBoxes.push_back(UiHitBox{rowRect, UiHitTargetKind::EmailSelectMessage, idx});
        }

        const int bodyX = winRect.posX + listW + 10;
        const int bodyW = winRect.width - listW - 18;
        if (!emails.empty()) {
            const int selIdx = std::clamp(game.GetSelectedEmailIndex(), 0, static_cast<int>(emails.size()) - 1);
            const DesktopEmailMessage& mail = emails[static_cast<std::size_t>(selIdx)];
            canvas.DrawText(bodyX, winRect.posY + 34,
                            std::string(PickLangText(lang, "De: ", "From: ")) + mail.senderName +
                                " (" + mail.dateLabel + ")",
                            kTextMuted, 1);
            canvas.DrawText(bodyX, winRect.posY + 48, TruncateLabel(mail.subjectLine, 42), kTextDark, 1);
            canvas.FillRect(RectInt{bodyX, winRect.posY + 61, bodyW, 1}, kBorderGray);
            canvas.DrawWrappedText(bodyX, winRect.posY + 70, bodyW, mail.bodyText, kTextDark, 3);

            if (mail.paymentAmount > 0) {
                const RectInt payBtn{bodyX, winRect.posY + winRect.height - 36, 156, 24};
                if (mail.paymentClaimed) {
                    canvas.FillRoundedRect(payBtn, ColorRGBA{226, 232, 240, 255});
                    canvas.DrawRoundedRect(payBtn, kBorderGray);
                    canvas.DrawText(payBtn.posX + 12, payBtn.posY + 8,
                                    std::string(PickLangText(lang, "Pago cobrado ($", "Claimed ($")) +
                                        std::to_string(mail.paymentAmount) + ")",
                                    kTextMuted, 1);
                } else {
                    const bool payHover = payBtn.Contains(mousePos.posX, mousePos.posY);
                    canvas.FillRoundedRect(payBtn, payHover ? ColorRGBA{21, 128, 61, 255} : kGreenOnline);
                    canvas.DrawText(payBtn.posX + 18, payBtn.posY + 8,
                                    std::string(PickLangText(lang, "Cobrar $", "Claim $")) +
                                        std::to_string(mail.paymentAmount),
                                    ColorRGBA{255, 255, 255, 255}, 1);
                    hitBoxes.push_back(UiHitBox{payBtn, UiHitTargetKind::EmailClaimPayment, selIdx});
                }
            }
        }
    } else if (openApp == DesktopAppKind::Browser) {
        // EN: Zbrowser web browser window for city and Z-Corp company websites
        // ES: Ventana del navegador web Zbrowser para sitios de la ciudad y la empresa
        const GameLanguage lang = game.GetLanguage();
        const RectInt winRect{96, 22, 488, 278};
        canvas.FillRoundedRect(winRect, ColorRGBA{248, 250, 252, 255});
        canvas.DrawRoundedRect(winRect, ColorRGBA{14, 165, 233, 255});
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24},
                        ColorRGBA{12, 74, 110, 255});
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9,
                        "ZBROWSER - WEB", ColorRGBA{255, 255, 255, 255}, 1);

        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        const auto sites = GetZbrowserSites();
        const int selSite = std::clamp(
            game.GetSelectedBrowserSiteIndex(), 0, static_cast<int>(sites.size()) - 1);
        const BrowserSitePage& activeSite = sites[static_cast<std::size_t>(selSite)];

        // URL Address Bar
        const RectInt urlBar{winRect.posX + 8, winRect.posY + 29, winRect.width - 16, 18};
        canvas.FillRoundedRect(urlBar, ColorRGBA{226, 232, 240, 255});
        canvas.DrawRoundedRect(urlBar, kBorderGray);
        canvas.DrawText(urlBar.posX + 8, urlBar.posY + 5,
                        std::string("https://") + std::string(activeSite.urlAddress),
                        ColorRGBA{15, 23, 42, 255}, 1);

        // Left Bookmarks Sidebar
        const int navW = 132;
        canvas.FillRect(RectInt{winRect.posX + navW, winRect.posY + 51, 1, winRect.height - 52},
                        kBorderGray);
        for (int idx = 0; idx < static_cast<int>(sites.size()); ++idx) {
            const BrowserSitePage& siteItem = sites[static_cast<std::size_t>(idx)];
            const RectInt tabRect{winRect.posX + 6, winRect.posY + 55 + idx * 32, navW - 12, 28};
            const bool isSel = (idx == selSite);
            const bool hover = tabRect.Contains(mousePos.posX, mousePos.posY);
            canvas.FillRoundedRect(tabRect,
                                   isSel ? ColorRGBA{224, 242, 254, 255}
                                         : (hover ? ColorRGBA{241, 245, 249, 255}
                                                  : ColorRGBA{255, 255, 255, 255}));
            canvas.DrawRoundedRect(tabRect, isSel ? ColorRGBA{14, 165, 233, 255} : kBorderGray);
            canvas.FillRect(RectInt{tabRect.posX + 2, tabRect.posY + 4, 3, tabRect.height - 8},
                            siteItem.isCompanySite ? kActiveBlue : kGreenOnline);
            canvas.DrawText(tabRect.posX + 9, tabRect.posY + 5,
                            PickLangText(lang, siteItem.spanishTabLabel, siteItem.englishTabLabel),
                            kTextDark, 1);
            canvas.DrawText(tabRect.posX + 9, tabRect.posY + 16,
                            siteItem.isCompanySite
                                ? PickLangText(lang, "Empresa", "Company")
                                : PickLangText(lang, "Ciudad", "City"),
                            kTextMuted, 1);
            hitBoxes.push_back(UiHitBox{tabRect, UiHitTargetKind::BrowserSelectSite, idx});
        }

        // Main Website Viewport
        const int pageX = winRect.posX + navW + 12;
        const int pageW = winRect.width - navW - 22;
        const RectInt badgeRect{pageX, winRect.posY + 55, 62, 13};
        canvas.FillRoundedRect(badgeRect, activeSite.isCompanySite ? kActiveBlue : kGreenOnline);
        canvas.DrawText(badgeRect.posX + 8, badgeRect.posY + 3,
                        activeSite.isCompanySite
                            ? PickLangText(lang, "EMPRESA", "COMPANY")
                            : PickLangText(lang, "CIUDAD", "CITY"),
                        ColorRGBA{255, 255, 255, 255}, 1);

        canvas.DrawText(pageX, winRect.posY + 75,
                        PickLangText(lang, activeSite.spanishTitle, activeSite.englishTitle),
                        ColorRGBA{15, 23, 42, 255}, 1);
        canvas.FillRect(RectInt{pageX, winRect.posY + 89, pageW, 1}, kBorderGray);
        canvas.DrawWrappedText(pageX, winRect.posY + 98, pageW,
                               PickLangText(lang, activeSite.spanishBody, activeSite.englishBody),
                               kTextDark, 3);

        if (selSite == 1) {
            const TeamLeaderProfile& activeTl = game.GetAssignedTeamLeader();
            const RectInt tlCard{pageX, winRect.posY + 188, pageW, 38};
            canvas.FillRoundedRect(tlCard, ColorRGBA{224, 242, 254, 255});
            canvas.DrawRoundedRect(tlCard, ColorRGBA{14, 165, 233, 255});
            canvas.DrawText(tlCard.posX + 8, tlCard.posY + 7,
                            std::string(PickLangText(lang, "Tu Team Leader: ", "Your Team Leader: ")) +
                                std::string(activeTl.fullName),
                            kTextDark, 1);
            canvas.DrawText(tlCard.posX + 8, tlCard.posY + 21,
                            std::string(PickLangText(lang, "Especialidad: ", "Specialty: ")) +
                                std::string(PickLangText(lang, activeTl.spanishSpecialty, activeTl.englishSpecialty)),
                            kActiveBlue, 1);
        }
    }

    // EN: Floating wallpaper context menu opened by left-clicking on the desktop background
    // ES: Menú flotante del escritorio abierto al hacer clic izquierdo sobre el fondo de pantalla
    if (game.IsDesktopMenuOpen()) {
        const GameLanguage lang = game.GetLanguage();
        constexpr int kMenuW = 192;
        constexpr int kMenuH = 104;
        const PointInt rawPos = game.GetDesktopMenuPos();
        const int menuX = std::clamp(rawPos.posX, 8, kCanvasWidth - kMenuW - 8);
        const int menuY = std::clamp(rawPos.posY, 8, kCanvasHeight - kMenuH - 58);
        const RectInt menuRect{menuX, menuY, kMenuW, kMenuH};

        canvas.FillRoundedRect(RectInt{menuRect.posX + 2, menuRect.posY + 2, menuRect.width, menuRect.height},
                               ColorRGBA{15, 23, 42, 120});
        canvas.FillRoundedRect(menuRect, ColorRGBA{248, 250, 252, 245});
        canvas.DrawRoundedRect(menuRect, ColorRGBA{148, 163, 184, 255});
        canvas.FillRect(RectInt{menuRect.posX + 1, menuRect.posY + 1, menuRect.width - 2, 18}, kNavySidebar);
        canvas.DrawText(menuRect.posX + 8, menuRect.posY + 6,
                        PickLangText(lang, "Opciones de Fondo", "Wallpaper Options"),
                        ColorRGBA{255, 255, 255, 255}, 1);

        struct DesktopMenuOption {
            std::string_view label;
            UiHitTargetKind targetKind;
            int payloadValue;
            bool isSelected;
        };
        const int currentWp = game.GetDesktopWallpaperIndex();
        const std::array<DesktopMenuOption, 4> kMenuRows = {{
            {PickLangText(lang, "Fondo 1: Ola Azul-Rosa", "Wallpaper 1: Blue-Pink"),
             UiHitTargetKind::DesktopSelectWallpaper, 0, currentWp == 0},
            {PickLangText(lang, "Fondo 2: Dunas Neon", "Wallpaper 2: Neon Dunes"),
             UiHitTargetKind::DesktopSelectWallpaper, 1, currentWp == 1},
            {PickLangText(lang, "Abrir Notas", "Open Notes"),
             UiHitTargetKind::DesktopOpenApp, static_cast<int>(DesktopAppKind::Notes), false},
            {PickLangText(lang, "Abrir Calendario", "Open Calendar"),
             UiHitTargetKind::DesktopOpenApp, static_cast<int>(DesktopAppKind::Calendar), false}
        }};

        for (int rowIdx = 0; rowIdx < 4; ++rowIdx) {
            const DesktopMenuOption& opt = kMenuRows[static_cast<std::size_t>(rowIdx)];
            const RectInt rowRect{menuRect.posX + 4, menuRect.posY + 22 + rowIdx * 20, menuRect.width - 8, 18};
            const bool hover = rowRect.Contains(mousePos.posX, mousePos.posY);
            if (hover) {
                canvas.FillRoundedRect(rowRect, kActiveBlue);
            } else if (opt.isSelected) {
                canvas.FillRoundedRect(rowRect, ColorRGBA{219, 234, 254, 255});
            }
            if (opt.isSelected) {
                canvas.FillCircle(rowRect.posX + 8, rowRect.posY + 9, 2,
                                  hover ? ColorRGBA{255, 255, 255, 255} : kActiveBlue);
            }
            canvas.DrawText(rowRect.posX + 16, rowRect.posY + 5, opt.label,
                            hover ? ColorRGBA{255, 255, 255, 255} : kTextDark, 1);
            hitBoxes.push_back(UiHitBox{rowRect, opt.targetKind, opt.payloadValue});
        }
    } else if (openApp == DesktopAppKind::Terminal) {
        const GameLanguage lang = game.GetLanguage();
        const RectInt winRect{144, 34, 422, 256};
        canvas.FillRoundedRect(RectInt{winRect.posX + 3, winRect.posY + 3, winRect.width, winRect.height},
                               ColorRGBA{15, 23, 42, 130});
        canvas.FillRoundedRect(winRect, ColorRGBA{10, 14, 24, 248});
        canvas.DrawRoundedRect(winRect, ColorRGBA{74, 222, 128, 255});
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24},
                        ColorRGBA{30, 41, 59, 255});
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9, "ZitaOS TERMINAL",
                        ColorRGBA{74, 222, 128, 255}, 1);
        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        canvas.DrawText(winRect.posX + 12, winRect.posY + 34,
                        PickLangText(lang, "ZitaOS Shell v1.0 - Escribe un truco y presiona Enter",
                                     "ZitaOS Shell v1.0 - Type a cheat and press Enter"),
                        ColorRGBA{148, 163, 184, 255}, 1);
        canvas.DrawText(winRect.posX + 12, winRect.posY + 48,
                        PickLangText(lang, "Trucos disponibles: AMBITION (+1000$), realmode, clear",
                                     "Available cheats: AMBITION (+$1000), realmode, clear"),
                        ColorRGBA{250, 204, 21, 255}, 1);

        int lineY = winRect.posY + 70;
        const auto& history = game.GetTerminalHistory();
        const std::size_t maxVisible = 9;
        const std::size_t startIdx = (history.size() > maxVisible) ? (history.size() - maxVisible) : 0;
        for (std::size_t idx = startIdx; idx < history.size(); ++idx) {
            const std::string& entry = history[idx];
            const bool isCmd = entry.rfind("zita@pc:~$", 0) == 0;
            canvas.DrawText(winRect.posX + 12, lineY, TruncateLabel(entry, 62),
                            isCmd ? ColorRGBA{226, 232, 240, 255} : ColorRGBA{74, 222, 128, 255}, 1);
            lineY += 16;
        }

        const bool showCursor = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.55F;
        const std::string promptLine = "zita@pc:~$ " + game.GetTerminalInput() + (showCursor ? "_" : "");
        canvas.DrawText(winRect.posX + 12, winRect.posY + winRect.height - 24,
                        TruncateLabel(promptLine, 62), ColorRGBA{74, 222, 128, 255}, 1);
    } else if (openApp == DesktopAppKind::SopManual) {
        DrawSopFlowchartWindow(
            canvas, game, mousePos, hitBoxes,
            RectInt{102, 16, 522, 286},
            UiHitTargetKind::DesktopOpenApp,
            static_cast<int>(DesktopAppKind::None));
    }

    // EN: Confirmation pop-up dialog when clicking the PC Power Off button
    // ES: Ventana emergente de confirmación al presionar el botón de apagar el equipo
    if (game.IsPowerOffPromptOpen()) {
        const GameLanguage lang = game.GetLanguage();
        canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, ColorRGBA{15, 23, 42, 135});

        constexpr int kPopupW = 284;
        constexpr int kPopupH = 116;
        const RectInt popupRect{(kCanvasWidth - kPopupW) / 2, (kCanvasHeight - kPopupH) / 2 - 10,
                                kPopupW, kPopupH};
        canvas.FillRoundedRect(RectInt{popupRect.posX + 3, popupRect.posY + 3, popupRect.width, popupRect.height},
                               ColorRGBA{15, 23, 42, 140});
        canvas.FillRoundedRect(popupRect, kPanelWhite);
        canvas.DrawRoundedRect(popupRect, kNavySidebar);

        const RectInt titleBar{popupRect.posX + 1, popupRect.posY + 1, popupRect.width - 2, 22};
        canvas.FillRect(titleBar, kNavySidebar);
        canvas.DrawText(titleBar.posX + 10, titleBar.posY + 7,
                        PickLangText(lang, "APAGAR EQUIPO", "SHUT DOWN PC"),
                        ColorRGBA{255, 255, 255, 255}, 1);

        if (dockPowerIcon_.IsValid()) {
            canvas.BlitImage(popupRect.posX + 14, popupRect.posY + 34, dockPowerIcon_);
        }
        canvas.DrawWrappedText(popupRect.posX + 50, popupRect.posY + 36, popupRect.width - 62,
                               PickLangText(lang, "¿Seguro que quieres apagar el equipo?",
                                            "Are you sure you want to shut down the PC?"),
                               kTextDark, 2);

        const RectInt cancelBtn{popupRect.posX + 42, popupRect.posY + popupRect.height - 32, 92, 22};
        const bool cancelHover = cancelBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(cancelBtn, cancelHover ? kSkyPillBg : kChatBg);
        canvas.DrawRoundedRect(cancelBtn, kBorderGray);
        const std::string_view cancelLabel = PickLangText(lang, "Cancelar", "Cancel");
        const int cancelW = canvas.MeasureTextWidth(cancelLabel, 1);
        canvas.DrawText(cancelBtn.posX + (cancelBtn.width - cancelW) / 2, cancelBtn.posY + 7,
                        cancelLabel, kTextDark, 1);
        hitBoxes.push_back(UiHitBox{cancelBtn, UiHitTargetKind::DesktopCancelPowerOff, 0});

        const RectInt confirmBtn{popupRect.posX + 150, popupRect.posY + popupRect.height - 32, 92, 22};
        const bool confirmHover = confirmBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(confirmBtn, confirmHover ? ColorRGBA{220, 38, 38, 255} : kRedDanger);
        canvas.DrawRoundedRect(confirmBtn, ColorRGBA{254, 202, 202, 255});
        const std::string_view confirmLabel = PickLangText(lang, "Apagar", "Shut Down");
        const int confirmW = canvas.MeasureTextWidth(confirmLabel, 1);
        canvas.DrawText(confirmBtn.posX + (confirmBtn.width - confirmW) / 2, confirmBtn.posY + 7,
                        confirmLabel, ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{confirmBtn, UiHitTargetKind::DesktopConfirmPowerOff, 0});
    }
}

void GameRenderer::DrawSopFlowchartWindow(PixelCanvas& canvas,
                                          const SupportGame& game,
                                          const PointInt mousePos,
                                          std::vector<UiHitBox>& hitBoxes,
                                          const RectInt winRect,
                                          const UiHitTargetKind closeTarget,
                                          const int closePayload) const {
    const GameLanguage lang = game.GetLanguage();
    DrawSnesGlobePanel(canvas, winRect, false);
    DrawSnesShadowText(
        canvas, winRect.posX + 12, winRect.posY + 8,
        PickLangText(lang, "MANUAL SOPs - DIAGRAMAS DE FLUJO POR CASO", "SOP MANUAL - CASE FLOWCHARTS"),
        ColorRGBA{255, 255, 255, 255});
    const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
    DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
    hitBoxes.push_back(UiHitBox{closeAppBtn, closeTarget, closePayload});

        struct SopFlowEntry {
            std::string_view titleEs;
            std::string_view titleEn;
            std::string_view stepStartEs;
            std::string_view stepStartEn;
            std::string_view decisionEs;
            std::string_view decisionEn;
            std::string_view noBranchEs;
            std::string_view noBranchEn;
            std::string_view protocolEs;
            std::string_view protocolEn;
            std::string_view finalBtnEs;
            std::string_view finalBtnEn;
            ColorRGBA finalColor;
        };

        static constexpr std::array<SopFlowEntry, 10> kFoodNowSops = {{
            {"1. Cambio dir. entrega", "1. Drop-off addr change",
             "Rider reporta nueva direccion del cliente", "Rider reports new customer address",
             "Cliente confirmo en chat?", "Customer confirmed in chat?",
             "Contactar cliente antes", "Contact customer first",
             "Validar distancia y actualizar pin GPS", "Validate distance & update GPS pin",
             "ACCION: Corregir Pin GPS", "ACTION: Fix GPS Pin", ColorRGBA{56, 189, 248, 255}},
            {"2. Cambio dir. local", "2. Store addr change",
             "Local se mudo / punto retiro distinto", "Store moved / wrong pickup spot",
             "Coincide nombre del local?", "Does store name match?",
             "Rechazar si no existe", "Reject if store missing",
             "Ubicar sucursal real y ajustar pin GPS", "Locate real branch & adjust GPS pin",
             "ACCION: Corregir Pin GPS", "ACTION: Fix GPS Pin", ColorRGBA{56, 189, 248, 255}},
            {"3. No contacta usuario", "3. User unreachable",
             "Rider espera en puerta sin respuesta", "Rider waiting at gate with no answer",
             "Llamo 3+ veces al cliente?", "Called customer 3+ times?",
             "Pedir 2 llamadas mas", "Ask for 2 more calls",
             "Soporte llama y envia alerta en app", "Support places call & app alert",
             "ACCION: Contactar Cliente", "ACTION: Contact Customer", ColorRGBA{14, 165, 233, 255}},
            {"4. Error en productos", "4. Wrong items",
             "Faltan items o pedido equivocado", "Missing items or wrong combo",
             "Tiene foto o detalle claro?", "Photo or clear item detail?",
             "Pedir detalle de items", "Ask for item details",
             "Calcular diferencia y compensar saldo", "Calculate diff & issue compensation",
             "ACCION: Reembolsar", "ACTION: Refund", ColorRGBA{234, 152, 48, 255}},
            {"5. Accidente delivery", "5. Rider accident",
             "Rider sufrio choque o caida en ruta", "Rider had crash/fall on route",
             "Rider fuera de peligro?", "Is rider out of danger?",
             "Llamar emergencias 911", "Call 911 emergency",
             "Priorizar salud y liberar pedido ya", "Prioritize safety & reassign order",
             "ACCION: Reasignar Rider", "ACTION: Reassign Rider", ColorRGBA{168, 85, 247, 255}},
            {"6. Zona peligrosa", "6. Unsafe zone",
             "Calle sin luz o disturbios en destino", "Dark alley or street disturbance",
             "Riesgo fisico inmediato?", "Immediate physical risk?",
             "Acordar punto seguro", "Agree on safe handoff",
             "Proteger al rider y cerrar por seguridad", "Protect rider & cancel for safety",
             "ACCION: Rechazar Pedido", "ACTION: Reject Order", ColorRGBA{214, 68, 62, 255}},
            {"7. Local no prepara", "7. Store not preparing",
             "Comercio sin stock o tablet apagada", "Merchant out of stock / closed",
             "Local confirma que no sale?", "Store confirms no prep?",
             "Esperar 5 min max", "Wait 5 min max",
             "Registrar motivo y cancelar sin multa", "Log reason & cancel penalty-free",
             "ACCION: Rechazar Pedido", "ACTION: Reject Order", ColorRGBA{214, 68, 62, 255}},
            {"8. Robo al delivery", "8. Rider robbery",
             "Asalto y robo de mochila/pedido", "Mugging & stolen bag/order",
             "Rider ileso en zona segura?", "Rider safe in secure spot?",
             "Asistencia medica 911", "Medical/911 dispatch",
             "Levantar alerta de seguridad y cancelar", "File safety report & cancel order",
             "ACCION: Rechazar Pedido", "ACTION: Reject Order", ColorRGBA{214, 68, 62, 255}},
            {"9. Usuario rechaza", "9. User refuses order",
             "Cliente no quiere recibir ni pagar", "Customer refuses delivery/pay",
             "Pedido completo y en tiempo?", "Order complete & on time?",
             "Aplicar reembolso parcial", "Apply partial refund",
             "Registrar rechazo del cliente en puerta", "Log customer door refusal & close",
             "ACCION: Rechazar Pedido", "ACTION: Reject Order", ColorRGBA{214, 68, 62, 255}},
            {"10. Falla / Paquete danado", "10. Bike / Damage",
             "Pinchazo de moto o caldo volcado", "Flat tire or spilled order",
             "Pedido aun entregable?", "Is order still deliverable?",
             "Reasignar a otro rider", "Reassign to backup rider",
             "Si esta danado reembolsar; sino reasignar", "Refund if damaged; else reassign",
             "ACCION: Reembolsar/Reasignar", "ACTION: Refund/Reassign", ColorRGBA{78, 164, 78, 255}}
        }};

        static constexpr std::array<SopFlowEntry, 3> kHealthSops = {{
            {"1. Calle cortada / GPS", "1. Road blocked / GPS",
             "Ambulancia reporta corte vial", "Ambulance reports road closure",
             "Desvio confirmado en mapa?", "Detour confirmed on map?",
             "Consultar transito local", "Check local traffic",
             "Recalcular ruta mas rapida al hospital", "Recalculate fastest hospital route",
             "ACCION: Corregir Pin GPS", "ACTION: Fix GPS Pin", ColorRGBA{56, 189, 248, 255}},
            {"2. Multi-victima / Apoyo", "2. Multi-victim backup",
             "Escena supera capacidad ALS/BLS", "Scene exceeds unit capacity",
             "Mas de 1 paciente critico?", "More than 1 critical patient?",
             "Mantener unidad unica", "Keep single unit",
             "Despachar segunda ambulancia urgente", "Dispatch second ambulance ASAP",
             "ACCION: Enviar Apoyo", "ACTION: Dispatch Backup", ColorRGBA{168, 85, 247, 255}},
            {"3. Falsa alarma / Contacto", "3. Hoax / Contact",
             "Sin pacientes visibles al llegar", "No patient found on scene",
             "Reportante responde telefono?", "Caller answers phone?",
             "Marcar falsa alarma", "Flag false alarm",
             "Confirmar ubicacion exacta o cerrar", "Confirm exact spot or dismiss",
             "ACCION: Contactar / Baja", "ACTION: Contact / Dismiss", ColorRGBA{214, 68, 62, 255}}
        }};

        static constexpr std::array<SopFlowEntry, 3> kGuardSops = {{
            {"1. Persecucion / Apoyo", "1. Pursuit / Backup",
             "Patrulla pide refuerzos en ruta", "Patrol requests backup",
             "Sospechoso armado o multiple?", "Armed or multiple suspects?",
             "Monitoreo por radio", "Radio monitoring",
             "Despachar unidad de apoyo inmediata", "Dispatch backup patrol unit",
             "ACCION: Enviar Refuerzos", "ACTION: Dispatch Backup", ColorRGBA{168, 85, 247, 255}},
            {"2. Alerta sin contacto", "2. Silent alarm",
             "Sensor activado sin respuesta", "Alarm triggered, no answer",
             "Titular responde llamada?", "Owner answers call?",
             "Enviar patrulla preventiva", "Send preventive patrol",
             "Verificar codigo de seguridad", "Verify security passcode",
             "ACCION: Contactar Titular", "ACTION: Contact Owner", ColorRGBA{14, 165, 233, 255}},
            {"3. Ubicacion imprecisa", "3. Pin mismatch",
             "Celda telefonica fuera de rango", "Cell tower offset on map",
             "Referencia visual dada?", "Visual landmark provided?",
             "Solicitar esquina cercana", "Ask nearest intersection",
             "Fijar pin exacto para patrulla", "Lock exact patrol GPS pin",
             "ACCION: Corregir Pin GPS", "ACTION: Fix GPS Pin", ColorRGBA{56, 189, 248, 255}}
        }};

        static constexpr std::array<SopFlowEntry, 3> kVehicleSops = {{
            {"1. Punto de encuentro", "1. Pickup pin offset",
             "Pasajero no ve al conductor", "Passenger can't spot driver",
             "Hay desfase de GPS?", "Is there a GPS offset?",
             "Llamar al pasajero", "Call passenger",
             "Ajustar pin de recogida en avenida", "Adjust pickup pin on avenue",
             "ACCION: Corregir Pin GPS", "ACTION: Fix GPS Pin", ColorRGBA{56, 189, 248, 255}},
            {"2. Tarifa / Peaje extra", "2. Fare / Toll dispute",
             "Cobro mayor al estimado inicial", "Final fare higher than quote",
             "Hubo desvio justificado?", "Was detour justified?",
             "Mantener tarifa original", "Restore original fare",
             "Ajustar tarifa y notificar usuario", "Adjust fare & notify user",
             "ACCION: Ajustar Tarifa", "ACTION: Adjust Fare", ColorRGBA{234, 152, 48, 255}},
            {"3. Auto averiado", "3. Vehicle breakdown",
             "Conductor detenido con pasajero", "Driver stranded mid-trip",
             "Pasajero requiere otro auto?", "Passenger needs new ride?",
             "Cancelar sin cargo", "Cancel fee-free",
             "Reasignar vehiculo cercano gratis", "Dispatch nearest backup vehicle",
             "ACCION: Reasignar Auto", "ACTION: Dispatch Backup", ColorRGBA{168, 85, 247, 255}}
        }};

        // EN: Vertical selector tabs across top of SOP window
        // ES: Pestañas de empresa arriba de la ventana SOP
        const int selVert = std::clamp(game.GetSopSelectedVertical(), 0, 3);
        constexpr std::array<std::string_view, 4> kVertNames = {"FoodNow", "HealthHere", "GuardNow", "VehicleNow"};
        const int tabW = 120;
        for (int vIdx = 0; vIdx < 4; ++vIdx) {
            const RectInt vTab{winRect.posX + 10 + vIdx * (tabW + 7), winRect.posY + 26, tabW, 18};
            const bool isSel = (selVert == vIdx);
            const bool isHov = vTab.Contains(mousePos.posX, mousePos.posY);
            canvas.FillRoundedRect(vTab, isSel ? kSnesGlobeSlotHover : (isHov ? kSnesGlobeRoyalMid : kSnesGlobeSlotFill));
            canvas.DrawRoundedRect(vTab, isSel ? kYellowWidget : kSnesGlobeOutline);
            const int tw = canvas.MeasureTextWidth(kVertNames[static_cast<std::size_t>(vIdx)], 1);
            DrawSnesShadowText(canvas, vTab.posX + (vTab.width - tw) / 2, vTab.posY + 5,
                               kVertNames[static_cast<std::size_t>(vIdx)],
                               isSel ? kYellowWidget : ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(UiHitBox{vTab, UiHitTargetKind::DesktopSelectSopVertical, vIdx});
        }

        const SopFlowEntry* sopArray = kFoodNowSops.data();
        int sopCount = static_cast<int>(kFoodNowSops.size());
        if (selVert == 1) { sopArray = kHealthSops.data(); sopCount = static_cast<int>(kHealthSops.size()); }
        else if (selVert == 2) { sopArray = kGuardSops.data(); sopCount = static_cast<int>(kGuardSops.size()); }
        else if (selVert == 3) { sopArray = kVehicleSops.data(); sopCount = static_cast<int>(kVehicleSops.size()); }

        const int selCase = std::clamp(game.GetSopSelectedCase(), 0, sopCount - 1);

        // EN: Left column list of SOP cases
        // ES: Columna izquierda con la lista de casos SOP
        const RectInt listPanel{winRect.posX + 10, winRect.posY + 49, 174, 227};
        canvas.FillRoundedRect(listPanel, kSnesGlobeDeepShade);
        canvas.DrawRoundedRect(listPanel, kSnesGlobeOutline);
        for (int idx = 0; idx < sopCount; ++idx) {
            const SopFlowEntry& entry = sopArray[idx];
            const RectInt rowRect{listPanel.posX + 4, listPanel.posY + 4 + idx * 22, listPanel.width - 8, 20};
            const bool isSel = (idx == selCase);
            const bool isHov = rowRect.Contains(mousePos.posX, mousePos.posY);
            canvas.FillRoundedRect(rowRect, isSel ? kSnesGlobeSlotHover : (isHov ? kSnesGlobeRoyalMid : kSnesGlobeSlotFill));
            canvas.DrawRoundedRect(rowRect, isSel ? kYellowWidget : kSnesGlobeOutline);
            const std::string_view title = (lang == GameLanguage::English) ? entry.titleEn : entry.titleEs;
            DrawSnesShadowText(canvas, rowRect.posX + 5, rowRect.posY + 6,
                               TruncateLabel(title, 25),
                               isSel ? kYellowWidget : ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(UiHitBox{rowRect, UiHitTargetKind::DesktopSelectSopCase, idx});
        }

        // EN: Right column visual flowchart diagram with boxes, decision branch, arrows, and final action
        // ES: Columna derecha con diagrama de flujo visual: cajas, decisión, flechas y acción final
        const RectInt flowPanel{winRect.posX + 190, winRect.posY + 49, 322, 227};
        canvas.FillRoundedRect(flowPanel, ColorRGBA{14, 22, 44, 255});
        canvas.DrawRoundedRect(flowPanel, kSnesGlobeSpecular);

        const SopFlowEntry& activeSop = sopArray[selCase];
        const auto drawArrowDown = [&](const int arrowX, const int yStart, const int yEnd) {
            canvas.DrawLine(arrowX, yStart, arrowX, yEnd, kSnesGlobeSpecular);
            canvas.DrawLine(arrowX - 3, yEnd - 3, arrowX, yEnd, kSnesGlobeSpecular);
            canvas.DrawLine(arrowX + 3, yEnd - 3, arrowX, yEnd, kSnesGlobeSpecular);
        };

        const int centerFlowX = flowPanel.posX + 116;

        // Node 1: Trigger / Inicio
        const RectInt nodeStart{flowPanel.posX + 10, flowPanel.posY + 8, 212, 34};
        DrawSnesTintedPanel(canvas, nodeStart, kSnesGlobeRoyalMid, false);
        const std::string_view startTxt = (lang == GameLanguage::English) ? activeSop.stepStartEn : activeSop.stepStartEs;
        canvas.DrawWrappedText(nodeStart.posX + 6, nodeStart.posY + 6, nodeStart.width - 12,
                               startTxt, ColorRGBA{255, 255, 255, 255}, 2);
        drawArrowDown(centerFlowX, nodeStart.posY + nodeStart.height, nodeStart.posY + nodeStart.height + 12);

        // Node 2: Decision (amber) + Right NO branch
        const RectInt nodeDecision{flowPanel.posX + 10, nodeStart.posY + 47, 212, 34};
        DrawSnesTintedPanel(canvas, nodeDecision, ColorRGBA{186, 112, 34, 255}, false);
        const std::string_view decTxt = (lang == GameLanguage::English) ? activeSop.decisionEn : activeSop.decisionEs;
        canvas.DrawWrappedText(nodeDecision.posX + 6, nodeDecision.posY + 6, nodeDecision.width - 12,
                               decTxt, ColorRGBA{255, 255, 255, 255}, 2);

        // NO branch to the right
        const int branchY = nodeDecision.posY + 17;
        canvas.DrawLine(nodeDecision.posX + nodeDecision.width, branchY,
                        nodeDecision.posX + nodeDecision.width + 12, branchY, kRedDanger);
        DrawSnesShadowText(canvas, nodeDecision.posX + nodeDecision.width + 2, branchY - 10, "NO", kRedDanger);
        const RectInt nodeNo{nodeDecision.posX + nodeDecision.width + 13, nodeDecision.posY - 2, 80, 40};
        DrawSnesTintedPanel(canvas, nodeNo, ColorRGBA{153, 27, 27, 255}, false);
        const std::string_view noTxt = (lang == GameLanguage::English) ? activeSop.noBranchEn : activeSop.noBranchEs;
        canvas.DrawWrappedText(nodeNo.posX + 5, nodeNo.posY + 5, nodeNo.width - 10,
                               noTxt, ColorRGBA{255, 255, 255, 255}, 3);

        // YES branch downwards
        drawArrowDown(centerFlowX, nodeDecision.posY + nodeDecision.height, nodeDecision.posY + nodeDecision.height + 13);
        DrawSnesShadowText(canvas, centerFlowX + 5, nodeDecision.posY + nodeDecision.height + 2,
                           PickLangText(lang, "SI", "YES"), ColorRGBA{134, 239, 172, 255});

        // Node 3: Protocol step
        const RectInt nodeProto{flowPanel.posX + 10, nodeDecision.posY + 48, 298, 36};
        DrawSnesTintedPanel(canvas, nodeProto, kSnesGlobeSlotFill, false);
        const std::string_view protoTxt = (lang == GameLanguage::English) ? activeSop.protocolEn : activeSop.protocolEs;
        canvas.DrawWrappedText(nodeProto.posX + 8, nodeProto.posY + 7, nodeProto.width - 16,
                               protoTxt, ColorRGBA{255, 255, 255, 255}, 2);
        drawArrowDown(centerFlowX, nodeProto.posY + nodeProto.height, nodeProto.posY + nodeProto.height + 12);

        // Node 4: Final Resolution Action
        const RectInt nodeFinal{flowPanel.posX + 10, nodeProto.posY + 49, 298, 32};
        DrawSnesTintedPanel(canvas, nodeFinal, activeSop.finalColor, false);
        const std::string_view finalTxt = (lang == GameLanguage::English) ? activeSop.finalBtnEn : activeSop.finalBtnEs;
        const int finalW = canvas.MeasureTextWidth(finalTxt, 1);
        DrawSnesShadowText(canvas, nodeFinal.posX + (nodeFinal.width - finalW) / 2, nodeFinal.posY + 12,
                           finalTxt, ColorRGBA{255, 255, 255, 255});
}

void GameRenderer::RenderLoGClockIn(PixelCanvas& canvas, const SupportGame& game,
                                    const PointInt mousePos,
                                    std::vector<UiHitBox>& hitBoxes) const {
    // EN: Low-poly dark charcoal geometric background inspired by the corporate LoG portal
    // ES: Fondo geométrico low-poly carbón oscuro inspirado en el portal corporativo LoG
    canvas.Clear(ColorRGBA{46, 46, 48, 255});
    constexpr int kTriSize = 40;
    for (int rowIdx = 0; rowIdx < (kCanvasHeight / kTriSize) + 1; ++rowIdx) {
        for (int colIdx = 0; colIdx < (kCanvasWidth / kTriSize) + 1; ++colIdx) {
            const int baseX = colIdx * kTriSize;
            const int baseY = rowIdx * kTriSize;
            const std::uint8_t shadeA = static_cast<std::uint8_t>(42 + ((rowIdx * 7 + colIdx * 13) % 14));
            const std::uint8_t shadeB = static_cast<std::uint8_t>(36 + ((rowIdx * 11 + colIdx * 5) % 12));
            const std::uint8_t shadeAB = static_cast<std::uint8_t>(shadeA + 2);
            const std::uint8_t shadeBB = static_cast<std::uint8_t>(shadeB + 2);
            for (int dy = 0; dy < kTriSize; ++dy) {
                const int splitX = ((rowIdx + colIdx) % 2 == 0) ? dy : (kTriSize - dy);
                if (splitX > 0) {
                    canvas.FillRect(RectInt{baseX, baseY + dy, splitX, 1}, ColorRGBA{shadeA, shadeA, shadeAB, 255});
                }
                if (splitX < kTriSize) {
                    canvas.FillRect(RectInt{baseX + splitX, baseY + dy, kTriSize - splitX, 1},
                                    ColorRGBA{shadeB, shadeB, shadeBB, 255});
                }
            }
        }
    }

    auto drawMintHubLogo = [&](const int centerX, const int centerY, const int scale) {
        constexpr ColorRGBA kMintHub{22, 185, 141, 255};
        const int rNode = 3 * scale;
        const int topX = centerX;
        const int topY = centerY - 7 * scale;
        const int leftX = centerX - 7 * scale;
        const int leftY = centerY + 5 * scale;
        const int rightX = centerX + 7 * scale;
        const int rightY = centerY + 5 * scale;
        canvas.DrawLine(topX, topY, leftX, leftY, kMintHub);
        canvas.DrawLine(topX + 1, topY, leftX + 1, leftY, kMintHub);
        canvas.DrawLine(topX, topY, rightX, rightY, kMintHub);
        canvas.DrawLine(topX - 1, topY, rightX - 1, rightY, kMintHub);
        canvas.DrawLine(leftX, leftY, rightX, rightY, kMintHub);
        canvas.DrawLine(leftX, leftY - 1, rightX, rightY - 1, kMintHub);
        for (const PointInt node : {PointInt{topX, topY}, PointInt{leftX, leftY}, PointInt{rightX, rightY}}) {
            canvas.FillCircle(node.posX, node.posY, rNode, kMintHub);
            canvas.FillCircle(node.posX, node.posY, std::max(1, rNode - 2), ColorRGBA{255, 255, 255, 255});
        }
    };

    // EN: Top-left Z Corp software branding badge on the LoG login screen
    // ES: Insignia de software Z Corp en la esquina superior izquierda del login LoG
    if (zCorpLogo24_.IsValid()) {
        canvas.BlitImage(14, 12, zCorpLogo24_);
        canvas.DrawText(36, 20, "Z CORP", ColorRGBA{248, 113, 113, 255}, 1);
    }

    // EN: Centered crisp white login card with drop shadow
    // ES: Tarjeta blanca centrada de inicio de sesión con sombra sutil
    const RectInt loginCard{212, 56, 216, 242};
    canvas.FillRoundedRect(RectInt{loginCard.posX + 3, loginCard.posY + 4, loginCard.width, loginCard.height},
                           ColorRGBA{18, 18, 22, 160});
    canvas.FillRoundedRect(loginCard, ColorRGBA{255, 255, 255, 255});

    const RectInt loginCloseBtn{loginCard.posX + loginCard.width - 20, loginCard.posY + 6, 14, 14};
    DrawWindowCloseButton(canvas, loginCloseBtn, mousePos);
    hitBoxes.push_back(UiHitBox{loginCloseBtn, UiHitTargetKind::LoGBackToHome, 0});

    if (logLogo36_.IsValid()) {
        canvas.BlitImage(loginCard.posX + (loginCard.width - logLogo36_.imageWidth) / 2,
                         loginCard.posY + 16, logLogo36_);
    } else {
        drawMintHubLogo(loginCard.posX + loginCard.width / 2, loginCard.posY + 34, 2);
    }

    const bool cursorBlink = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F;
    const int focused = game.GetLoGFocusedField();
    constexpr ColorRGBA kMintFocus{22, 185, 141, 255};

    const GameLanguage lang = game.GetLanguage();
    // EN: Username input field
    // ES: Campo de usuario
    const RectInt userBox{loginCard.posX + 20, loginCard.posY + 68, 176, 24};
    canvas.FillRoundedRect(userBox, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(userBox, (focused == 0) ? kMintFocus : ColorRGBA{203, 213, 225, 255});
    if (game.GetLoGUsernameInput().empty() && focused != 0) {
        canvas.DrawText(userBox.posX + 8, userBox.posY + 8,
                        PickLangText(lang, "Usuario", "Username"), kTextMuted, 1);
    } else {
        const std::string userDisplay = game.GetLoGUsernameInput() +
            ((focused == 0 && cursorBlink) ? "|" : "");
        canvas.DrawText(userBox.posX + 8, userBox.posY + 8, userDisplay, kTextDark, 1);
    }
    hitBoxes.push_back(UiHitBox{userBox, UiHitTargetKind::LoGFocusField, 0});

    // EN: Password/PIN input field
    // ES: Campo de contraseña/PIN
    const RectInt pinBox{loginCard.posX + 20, loginCard.posY + 100, 176, 24};
    canvas.FillRoundedRect(pinBox, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(pinBox, (focused == 1) ? kMintFocus : ColorRGBA{203, 213, 225, 255});
    if (game.GetLoGPinInput().empty() && focused != 1) {
        canvas.DrawText(pinBox.posX + 8, pinBox.posY + 8,
                        PickLangText(lang, "Contraseña", "Password"), kTextMuted, 1);
    } else {
        std::string maskedPin(game.GetLoGPinInput().size(), '*');
        if (focused == 1 && cursorBlink) {
            maskedPin.push_back('|');
        }
        canvas.DrawText(pinBox.posX + 8, pinBox.posY + 8, maskedPin, kTextDark, 1);
    }
    hitBoxes.push_back(UiHitBox{pinBox, UiHitTargetKind::LoGFocusField, 1});

    // EN: Forgot password link showing assigned agent credentials
    // ES: Enlace de contraseña olvidada que muestra las credenciales asignadas
    const RectInt forgotLink{loginCard.posX + 34, loginCard.posY + 132, 148, 16};
    canvas.DrawText(forgotLink.posX + 4, forgotLink.posY + 4,
                    PickLangText(lang, "¿Olvidaste tu contraseña?", "Forgot your password?"),
                    forgotLink.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kActiveBlue, 1);
    hitBoxes.push_back(UiHitBox{forgotLink, UiHitTargetKind::LoGForgotPassword, 0});

    // EN: Primary full-width mint-emerald Ingresar button
    // ES: Botón principal Ingresar verde esmeralda
    const RectInt loginBtn{loginCard.posX + 20, loginCard.posY + 158, 176, 26};
    const bool loginHover = loginBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(loginBtn, loginHover ? ColorRGBA{16, 158, 118, 255} : kMintFocus);
    canvas.DrawText(loginBtn.posX + 64, loginBtn.posY + 9,
                    PickLangText(lang, "Ingresar", "Sign In"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{loginBtn, UiHitTargetKind::LoGSubmitLogin, 0});

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? ColorRGBA{220, 252, 231, 255} : ColorRGBA{254, 226, 226, 255};
        const ColorRGBA toastFg = game.IsFeedbackPositive() ? ColorRGBA{21, 128, 61, 255} : kRedDanger;
        const RectInt toastRect{loginCard.posX + 12, loginCard.posY + 190, 192, 20};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawWrappedText(toastRect.posX + 6, toastRect.posY + 4, toastRect.width - 12,
                               game.GetFeedbackBanner(), toastFg, 1);
    } else {
        canvas.DrawText(loginCard.posX + 24, loginCard.posY + 194,
                        "ID: " + game.GetExpectedUsername() + " | PIN: " + game.GetExpectedPin(),
                        kTextMuted, 1);
    }

    const RectInt backHomeBtn{loginCard.posX + 58, loginCard.posY + 216, 100, 18};
    canvas.FillRoundedRect(backHomeBtn,
                           backHomeBtn.Contains(mousePos.posX, mousePos.posY) ? kSkyPillBg : kChatBg);
    canvas.DrawRoundedRect(backHomeBtn, kBorderGray);
    canvas.DrawText(backHomeBtn.posX + 14, backHomeBtn.posY + 5, "< Escritorio", kTextDark, 1);
    hitBoxes.push_back(UiHitBox{backHomeBtn, UiHitTargetKind::LoGBackToHome, 0});
}

void GameRenderer::RenderLoGDashboard(PixelCanvas& canvas, const SupportGame& game,
                                      const PointInt mousePos,
                                      std::vector<UiHitBox>& hitBoxes) const {
    constexpr ColorRGBA kHubBg{238, 242, 246, 255};
    constexpr ColorRGBA kHubSidebar{18, 52, 70, 255};
    constexpr ColorRGBA kHubSidebarActive{28, 76, 98, 255};
    constexpr ColorRGBA kMintHub{22, 185, 141, 255};

    canvas.Clear(kHubBg);

    // EN: Left corporate HUB LoG navigation sidebar
    // ES: Barra lateral izquierda de navegación corporativa HUB LoG
    canvas.FillRect(RectInt{0, 0, 114, kCanvasHeight}, kHubSidebar);
    if (zCorpLogo24_.IsValid()) {
        canvas.BlitImage(12, 6, zCorpLogo24_);
    } else {
        canvas.FillCircle(20, 18, 7, kYellowWidget);
        canvas.FillCircle(20, 18, 4, kHubSidebar);
    }
    canvas.DrawText(34, 14, "Z Corp LoG", ColorRGBA{255, 255, 255, 255}, 1);
    canvas.FillRect(RectInt{10, 34, 94, 1}, ColorRGBA{36, 78, 98, 255});

    const GameLanguage lang = game.GetLanguage();
    const int activeTab = game.GetLoGDashboardTab();
    const std::array<std::string_view, 3> kTabLabels = {
        "Dashboard",
        PickLangText(lang, "Solicitudes", "Requests"),
        PickLangText(lang, "Horario", "Schedule")
    };
    for (int tabIdx = 0; tabIdx < 3; ++tabIdx) {
        const RectInt tabRect{0, 44 + tabIdx * 28, 114, 24};
        const bool isSelected = (activeTab == tabIdx);
        const bool isHover = tabRect.Contains(mousePos.posX, mousePos.posY);
        if (isSelected || isHover) {
            canvas.FillRect(tabRect, isSelected ? kHubSidebarActive : ColorRGBA{23, 64, 84, 255});
        }
        if (isSelected) {
            canvas.FillRect(RectInt{0, tabRect.posY, 3, tabRect.height}, kMintHub);
        }
        canvas.DrawText(16, tabRect.posY + 8, kTabLabels[static_cast<std::size_t>(tabIdx)],
                        isSelected ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{176, 198, 212, 255}, 1);
        hitBoxes.push_back(UiHitBox{tabRect, UiHitTargetKind::LoGDashboardTab, tabIdx});
    }

    const RectInt backDesktopBtn{10, kCanvasHeight - 30, 94, 20};
    canvas.FillRoundedRect(backDesktopBtn,
                           backDesktopBtn.Contains(mousePos.posX, mousePos.posY) ? kHubSidebarActive : ColorRGBA{12, 38, 52, 255});
    canvas.DrawRoundedRect(backDesktopBtn, ColorRGBA{64, 108, 128, 255});
    canvas.DrawText(backDesktopBtn.posX + 12, backDesktopBtn.posY + 6,
                    PickLangText(lang, "< Escritorio", "< Desktop"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backDesktopBtn, UiHitTargetKind::LoGBackToHome, 0});

    // EN: Top white header bar with Dashboard title and active agent badge
    // ES: Barra superior blanca con título Dashboard y credencial del asesor activo
    canvas.FillRect(RectInt{114, 0, kCanvasWidth - 114, 34}, ColorRGBA{255, 255, 255, 255});
    canvas.FillRect(RectInt{114, 34, kCanvasWidth - 114, 1}, ColorRGBA{218, 224, 232, 255});
    if (logLogo22_.IsValid()) {
        canvas.BlitImage(120, 6, logLogo22_);
    } else {
        canvas.FillCircle(130, 12, 3, kMintHub);
        canvas.FillCircle(124, 21, 3, kMintHub);
        canvas.FillCircle(136, 21, 3, kMintHub);
        canvas.DrawLine(130, 12, 124, 21, kMintHub);
        canvas.DrawLine(130, 12, 136, 21, kMintHub);
        canvas.DrawLine(124, 21, 136, 21, kMintHub);
    }
    canvas.DrawText(146, 13, "Dashboard", kTextDark, 1);

    const std::string agentUpper = game.GetActiveAgentName() + " | Asesor " +
                                   std::string(GetVerticalTitle(game.GetActiveVertical()));
    const int nameW = canvas.MeasureTextWidth(agentUpper, 1);
    canvas.DrawText(kCanvasWidth - nameW - 52, 13, agentUpper, kTextMuted, 1);
    canvas.FillCircle(kCanvasWidth - 36, 17, 9, ColorRGBA{203, 213, 225, 255});
    canvas.FillCircle(kCanvasWidth - 36, 15, 3, ColorRGBA{255, 255, 255, 255});

    const RectInt dashCloseBtn{kCanvasWidth - 22, 9, 16, 16};
    DrawWindowCloseButton(canvas, dashCloseBtn, mousePos);
    hitBoxes.push_back(UiHitBox{dashCloseBtn, UiHitTargetKind::LoGBackToHome, 0});

    const bool clockedIn = game.IsClockedInToday();

    // EN: Left column card: MI HORARIO HOY & interactive Clock-In / Clock-Out timeline
    // ES: Tarjeta izquierda: MI HORARIO HOY y botones de marcaje de Ingreso / Salida
    const RectInt scheduleCard{124, 44, 198, 304};
    canvas.FillRoundedRect(scheduleCard, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(scheduleCard, ColorRGBA{222, 228, 236, 255});
    canvas.DrawText(scheduleCard.posX + 46, scheduleCard.posY + 12,
                    PickLangText(lang, "MI HORARIO HOY", "MY SCHEDULE TODAY"),
                    ColorRGBA{71, 85, 105, 255}, 1);
    canvas.DrawText(scheduleCard.posX + 40, scheduleCard.posY + 24,
                    std::string(PickLangText(lang, "DIA ", "DAY ")) +
                        std::to_string(game.GetCurrentDayIndex()) +
                        std::string(PickLangText(lang, " - TURNO ACTIVO", " - ACTIVE SHIFT")),
                    kTextMuted, 1);

    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 46,
                    PickLangText(lang, "INICIO SHIFT", "SHIFT START"), kTextMuted, 1);
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 58, "09:00 hs.", kTextDark, 1);
    canvas.DrawText(scheduleCard.posX + 114, scheduleCard.posY + 46,
                    PickLangText(lang, "FINAL SHIFT", "SHIFT END"), kTextMuted, 1);
    canvas.DrawText(scheduleCard.posX + 114, scheduleCard.posY + 58, "17:00 hs.", kTextDark, 1);

    // EN: Vertical timeline connector between Ingreso and Salida punch buttons
    // ES: Conector vertical entre los botones de marcaje de Ingreso y Salida
    canvas.DrawLine(scheduleCard.posX + 62, scheduleCard.posY + 98,
                    scheduleCard.posX + 62, scheduleCard.posY + 140,
                    ColorRGBA{203, 213, 225, 255});

    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 86, "09:00", kTextMuted, 1);
    const RectInt punchInBtn{scheduleCard.posX + 52, scheduleCard.posY + 78, 132, 24};
    const bool inHover = punchInBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(punchInBtn,
                           clockedIn ? ColorRGBA{220, 252, 231, 255}
                                     : (inHover ? ColorRGBA{16, 158, 118, 255} : kMintHub));
    canvas.DrawRoundedRect(punchInBtn, clockedIn ? kGreenOnline : kMintHub);
    canvas.DrawText(punchInBtn.posX + 12, punchInBtn.posY + 8,
                    clockedIn ? PickLangText(lang, "Ingreso: MARCADO", "Clock In: LOGGED")
                              : PickLangText(lang, "Marcar Ingreso", "Clock In"),
                    clockedIn ? ColorRGBA{21, 128, 61, 255} : ColorRGBA{255, 255, 255, 255}, 1);
    if (!clockedIn) {
        hitBoxes.push_back(UiHitBox{punchInBtn, UiHitTargetKind::LoGTogglePunch, 0});
    }

    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 130, "17:00", kTextMuted, 1);
    const RectInt punchOutBtn{scheduleCard.posX + 52, scheduleCard.posY + 122, 132, 24};
    const bool outHover = punchOutBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(punchOutBtn,
                           clockedIn ? (outHover ? ColorRGBA{220, 38, 38, 255} : kRedDanger)
                                     : ColorRGBA{241, 245, 249, 255});
    canvas.DrawRoundedRect(punchOutBtn, clockedIn ? kRedDanger : ColorRGBA{203, 213, 225, 255});
    canvas.DrawText(punchOutBtn.posX + 14, punchOutBtn.posY + 8,
                    clockedIn ? PickLangText(lang, "Marcar Salida", "Clock Out")
                              : PickLangText(lang, "Salida: Pendiente", "Clock Out: Pending"),
                    clockedIn ? ColorRGBA{255, 255, 255, 255} : kTextMuted, 1);
    if (clockedIn) {
        hitBoxes.push_back(UiHitBox{punchOutBtn, UiHitTargetKind::LoGTogglePunch, 0});
    }

    canvas.FillRect(RectInt{scheduleCard.posX + 12, scheduleCard.posY + 166, scheduleCard.width - 24, 1},
                    ColorRGBA{226, 232, 240, 255});
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 178,
                    PickLangText(lang, "Estado actual:", "Current status:"), kTextMuted, 1);
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 190,
                    clockedIn ? PickLangText(lang, "JORNADA INICIADA", "SHIFT ACTIVE")
                              : PickLangText(lang, "SIN MARCAR ENTRADA", "NOT CLOCKED IN"),
                    clockedIn ? ColorRGBA{21, 128, 61, 255} : kAmberWarning, 1);

    canvas.FillRect(RectInt{scheduleCard.posX + 12, scheduleCard.posY + 216, scheduleCard.width - 24, 1},
                    ColorRGBA{226, 232, 240, 255});
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 228,
                    std::string(PickLangText(lang, "Mañana - Día ", "Tomorrow - Day ")) +
                        std::to_string(game.GetCurrentDayIndex() + 1),
                    kTextMuted, 1);
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 242,
                    PickLangText(lang, "INICIO 13:00  FINAL 19:00", "START 13:00  END 19:00"),
                    kTextDark, 1);
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 268,
                    PickLangText(lang, "Próximo descanso:", "Next day off:"), kTextMuted, 1);
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 280,
                    PickLangText(lang, "DÍA LIBRE", "DAY OFF"), kMintHub, 1);

    // EN: Right top card: AUSENTISMO: MES AL DIA with pixel-art timeline chart
    // ES: Tarjeta superior derecha: AUSENTISMO: MES AL DIA con gráfico pixel art
    const RectInt chartCard{332, 44, 296, 174};
    canvas.FillRoundedRect(chartCard, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(chartCard, ColorRGBA{222, 228, 236, 255});
    canvas.DrawText(chartCard.posX + 82, chartCard.posY + 10, "AUSENTISMO: MES AL DIA", ColorRGBA{71, 85, 105, 255}, 1);
    canvas.DrawText(chartCard.posX + 26, chartCard.posY + 26, "Ausentismo", kMintHub, 1);
    canvas.DrawText(chartCard.posX + 26, chartCard.posY + 40, "0 %", kTextDark, 2);
    canvas.DrawText(chartCard.posX + 76, chartCard.posY + 44, "v 20 %", kMintHub, 1);
    canvas.DrawText(chartCard.posX + 22, chartCard.posY + 60, "TARGET: 20 %", kTextMuted, 1);

    // Legend pills
    canvas.FillRect(RectInt{chartCard.posX + 114, chartCard.posY + 66, 12, 6}, ColorRGBA{6, 182, 212, 255});
    canvas.DrawText(chartCard.posX + 130, chartCard.posY + 66, "Aus.Pago", kTextMuted, 1);
    canvas.FillRect(RectInt{chartCard.posX + 186, chartCard.posY + 66, 12, 6}, ColorRGBA{236, 72, 153, 255});
    canvas.DrawText(chartCard.posX + 202, chartCard.posY + 66, "No Pago", kTextMuted, 1);

    const int axisY = chartCard.posY + 122;
    const int axisLeft = chartCard.posX + 28;
    const int axisRight = chartCard.posX + chartCard.width - 18;
    canvas.DrawText(chartCard.posX + 8, chartCard.posY + 86, "1.0", kTextMuted, 1);
    canvas.DrawText(chartCard.posX + 14, axisY - 3, "0", kTextMuted, 1);
    canvas.DrawText(chartCard.posX + 4, chartCard.posY + 150, "-1.0", kTextMuted, 1);
    canvas.DrawLine(axisLeft, chartCard.posY + 88, axisLeft, chartCard.posY + 156, ColorRGBA{203, 213, 225, 255});
    canvas.DrawLine(axisLeft, axisY, axisRight, axisY, ColorRGBA{245, 158, 11, 255});
    for (int nodeX = axisLeft + 10; nodeX <= axisRight - 8; nodeX += 24) {
        canvas.FillCircle(nodeX, axisY, 3, ColorRGBA{245, 158, 11, 255});
        canvas.FillCircle(nodeX, axisY, 1, ColorRGBA{255, 255, 255, 255});
    }

    // EN: Bottom right cards: NOVEDADES and SOLICITUDES: MES AL DIA
    // ES: Tarjetas inferiores derechas: NOVEDADES y SOLICITUDES: MES AL DIA
    const RectInt newsCard{332, 228, 144, 120};
    canvas.FillRoundedRect(newsCard, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(newsCard, ColorRGBA{222, 228, 236, 255});
    canvas.DrawText(newsCard.posX + 42, newsCard.posY + 12,
                    PickLangText(lang, "NOVEDADES", "NEWS"), ColorRGBA{71, 85, 105, 255}, 1);
    canvas.DrawWrappedText(newsCard.posX + 14, newsCard.posY + 46, newsCard.width - 28,
                           clockedIn ? PickLangText(lang, "Marcaje activo. Listo para abrir SuperSupport.",
                                                    "Clock-in active. Ready to open SuperSupport.")
                                     : PickLangText(lang, "NO EXISTEN NOVEDADES", "NO NEWS AVAILABLE"),
                           clockedIn ? ColorRGBA{21, 128, 61, 255} : kTextMuted, 2);

    const RectInt reqCard{484, 228, 144, 120};
    canvas.FillRoundedRect(reqCard, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(reqCard, ColorRGBA{222, 228, 236, 255});
    canvas.DrawText(reqCard.posX + 12, reqCard.posY + 12,
                    PickLangText(lang, "SOLICITUDES: MES", "REQUESTS: MONTH"), ColorRGBA{71, 85, 105, 255}, 1);
    canvas.DrawText(reqCard.posX + 44, reqCard.posY + 34,
                    PickLangText(lang, "LICENCIAS", "TIME OFF"), kTextDark, 1);
    canvas.DrawWrappedText(reqCard.posX + 14, reqCard.posY + 60, reqCard.width - 28,
                           PickLangText(lang, "AUN NO EXISTEN DATOS PARA ESTE PERIODO",
                                        "NO DATA FOR THIS PERIOD YET"),
                           kTextMuted, 2);

    if (!game.GetFeedbackBanner().empty()) {
        const RectInt toastRect{124, kCanvasHeight - 20, kCanvasWidth - 134, 16};
        canvas.FillRoundedRect(toastRect, game.IsFeedbackPositive() ? kMintHub : kRedDanger);
        canvas.DrawText(toastRect.posX + 8, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }
}

void GameRenderer::RenderShiftWorkspace(PixelCanvas& canvas, const SupportGame& game,
                                          const PointInt mousePos,
                                          std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(kChatBg);

    RenderNavSidebar(canvas, game, mousePos, hitBoxes);
    RenderChatQueue(canvas, game, mousePos, hitBoxes);
    RenderChatPanel(canvas, game, mousePos, hitBoxes);
    RenderInspectorPanel(canvas, game, mousePos, hitBoxes);
}

void GameRenderer::RenderNavSidebar(PixelCanvas& canvas, const SupportGame& game,
                                    const PointInt mousePos,
                                    std::vector<UiHitBox>& hitBoxes) const {
    canvas.FillRect(RectInt{0, 0, kNavSidebarWidth, kCanvasHeight}, kNavySidebar);

    // EN: Top brand badge showing the active company's 20x20 pixel logo
    // ES: Insignia superior mostrando el logo pixel art 20x20 de la empresa activa
    const ColorRGBA accent = GetVerticalAccentColor(game.GetActiveVertical());
    const PixelImage& navLogo20 = GetCompanyLogo20(game.GetActiveVertical());
    if (navLogo20.IsValid()) {
        canvas.BlitImage(4, 6, navLogo20);
    } else {
        canvas.FillRoundedRect(RectInt{4, 6, 20, 16}, accent);
        canvas.DrawText(8, 10, "SS", ColorRGBA{255, 255, 255, 255}, 1);
    }

    // EN: Vertical navigation icons (Metrics, Active Chats, Archive, SOPs Flowcharts)
    // ES: Íconos de navegación vertical (Métricas, Chats Activos, Archivo, SOPs Diagramas)
    for (int navIdx = 0; navIdx < 4; ++navIdx) {
        const RectInt navBtn{3, 38 + navIdx * 26, 22, 22};
        const bool isActive = (game.GetActiveNavTab() == navIdx);
        const bool isHovered = navBtn.Contains(mousePos.posX, mousePos.posY);

        if (isActive) {
            canvas.FillRoundedRect(navBtn, kActiveBlue);
        } else if (isHovered) {
            canvas.FillRoundedRect(navBtn, kNavyLight);
        }

        if (navIdx < 3) {
            PixelSprites::DrawNavIcon10(
                canvas, navBtn.posX + 6, navBtn.posY + 6, navIdx,
                isActive ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{148, 163, 184, 255});
        } else {
            const ColorRGBA sopStroke = isActive ? ColorRGBA{255, 255, 255, 255} : kYellowWidget;
            canvas.FillRect(RectInt{navBtn.posX + 4, navBtn.posY + 4, 7, 5}, ColorRGBA{56, 189, 248, 255});
            canvas.DrawLine(navBtn.posX + 7, navBtn.posY + 9, navBtn.posX + 7, navBtn.posY + 12, sopStroke);
            canvas.DrawLine(navBtn.posX + 7, navBtn.posY + 12, navBtn.posX + 11, navBtn.posY + 12, sopStroke);
            canvas.FillRect(RectInt{navBtn.posX + 11, navBtn.posY + 10, 7, 5}, ColorRGBA{74, 222, 128, 255});
            canvas.DrawText(navBtn.posX + 2, navBtn.posY + 15, "SOP", sopStroke, 1);
        }

        hitBoxes.push_back(UiHitBox{navBtn, UiHitTargetKind::NavTab, navIdx});
    }

    // EN: Z Corp software emblem above the bottom logout button
    // ES: Emblema del software Z Corp sobre el botón inferior de cerrar sesión
    if (zCorpLogo24_.IsValid()) {
        canvas.BlitImage(6, kCanvasHeight - 58, zCorpLogo24_);
    }

    // EN: Bottom yellow logout button to close the support session and return to Mi Casa
    // ES: Botón amarillo inferior para cerrar sesión del programa de soporte y volver a Mi Casa
    const RectInt logoutBtn{3, kCanvasHeight - 28, 22, 22};
    const bool logoutHover = logoutBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(logoutBtn, logoutHover ? kAmberWarning : kYellowWidget);
    PixelSprites::DrawNavIcon10(canvas, logoutBtn.posX + 6, logoutBtn.posY + 6, 3, kNavySidebar);
    hitBoxes.push_back(UiHitBox{logoutBtn, UiHitTargetKind::LogOutSupportBtn, 0});
}

void GameRenderer::RenderChatQueue(PixelCanvas& canvas, const SupportGame& game,
                                   const PointInt mousePos,
                                   std::vector<UiHitBox>& hitBoxes) const {
    const int queueX = kNavSidebarWidth;
    canvas.FillRect(RectInt{queueX, 0, kQueuePanelWidth, kCanvasHeight}, kPanelWhite);
    canvas.FillRect(RectInt{queueX + kQueuePanelWidth - 1, 0, 1, kCanvasHeight}, kBorderGray);

    // EN: Clickable Online / Offline status toggle header
    // ES: Encabezado clicable para alternar En línea / Fuera de línea
    canvas.FillRect(RectInt{queueX, 0, kQueuePanelWidth - 1, kTopBarHeight}, kPanelWhite);
    canvas.FillRect(RectInt{queueX, kTopBarHeight - 1, kQueuePanelWidth - 1, 1}, kBorderGray);
    const RectInt statusToggleBtn{queueX + 2, 2, kQueuePanelWidth - 5, kTopBarHeight - 4};
    const bool onlineActive = game.IsSupportOnline();
    if (statusToggleBtn.Contains(mousePos.posX, mousePos.posY)) {
        canvas.FillRoundedRect(statusToggleBtn, kSkyPillBg);
    }
    canvas.FillCircle(queueX + 9, 10, 3, onlineActive ? kGreenOnline : kRedDanger);
    canvas.DrawText(queueX + 16, 6,
                    onlineActive ? PickLangText(game.GetLanguage(), "En línea", "Online")
                                 : PickLangText(game.GetLanguage(), "Fuera línea", "Offline"),
                    onlineActive ? kTextDark : kRedDanger, 1);
    hitBoxes.push_back(UiHitBox{statusToggleBtn, UiHitTargetKind::ToggleSupportOnlineBtn, 0});

    const auto& tickets = game.GetActiveTickets();
    const int rowHeight = 48;
    for (std::size_t idx = 0; idx < tickets.size(); ++idx) {
        const SupportTicket& ticket = tickets[idx];
        const int rowY = kTopBarHeight + static_cast<int>(idx) * rowHeight;
        const RectInt rowRect{queueX, rowY, kQueuePanelWidth - 1, rowHeight};
        const bool isSelected = !game.IsViewingClosedTicket() &&
                                (static_cast<int>(idx) == game.GetSelectedTicketIndex());
        const bool isHovered = rowRect.Contains(mousePos.posX, mousePos.posY);

        if (isSelected) {
            canvas.FillRect(rowRect, ColorRGBA{239, 246, 255, 255});
            canvas.FillRect(RectInt{queueX, rowY, 3, rowHeight}, kActiveBlue);
        } else if (isHovered) {
            canvas.FillRect(rowRect, ColorRGBA{248, 250, 252, 255});
        }
        canvas.FillRect(RectInt{queueX, rowY + rowHeight - 1, kQueuePanelWidth - 1, 1},
                        ColorRGBA{226, 232, 240, 255});

        // EN: Circular SLA timer ring + 12x12 pixel-art avatar; turns red at <= 01:01 (61s)
        // ES: Anillo circular SLA + avatar 12x12; fondo rojo cuando quedan <= 01:01 (61s)
        const bool isRedAlert = (ticket.slaRemainingSeconds <= kTicketRedAlertSeconds);
        const float slaRatio = ticket.slaRemainingSeconds / std::max(1.0F, ticket.slaTotalSeconds);
        const ColorRGBA ringColor = isRedAlert ? kRedDanger
            : ((slaRatio > 0.55F) ? kGreenOnline : kAmberWarning);

        const int avatarCenterX = queueX + 18;
        const int avatarCenterY = rowY + 22;
        if (isRedAlert) {
            canvas.FillCircle(avatarCenterX, avatarCenterY, 11, kRedDanger);
        }
        canvas.DrawProgressRing(avatarCenterX, avatarCenterY, 11, slaRatio,
                                ringColor, ColorRGBA{226, 232, 240, 255});
        PixelSprites::DrawCallerAvatar16(canvas, avatarCenterX - 8, avatarCenterY - 8,
                                         game.GetActiveVertical(), ticket.avatarVariant);

        // EN: Caller name, role, and SLA countdown formatted as MM:SS
        // ES: Nombre del usuario, rol y cuenta regresiva SLA en formato MM:SS
        const std::string shortName = TruncateLabel(ticket.callerName, 11);
        canvas.DrawText(queueX + 32, rowY + 8, shortName, kTextDark, 1);
        canvas.DrawText(queueX + 32, rowY + 19, TruncateLabel(ticket.callerRole, 11), kTextMuted, 1);

        if (ticket.isClosedByCaller) {
            canvas.DesaturateAndBlurRect(rowRect);
            if (isSelected) {
                canvas.FillRect(RectInt{queueX, rowY, 3, rowHeight}, ColorRGBA{100, 116, 139, 255});
            }
            canvas.FillRect(RectInt{queueX, rowY + rowHeight - 1, kQueuePanelWidth - 1, 1},
                            ColorRGBA{180, 188, 198, 255});
            const RectInt closedBadge{queueX + 32, rowY + 30, 48, 11};
            canvas.FillRoundedRect(closedBadge, ColorRGBA{100, 116, 139, 255});
            canvas.DrawText(closedBadge.posX + 4, closedBadge.posY + 2,
                            PickLangText(game.GetLanguage(), "CERRADO", "CLOSED"),
                            ColorRGBA{241, 245, 249, 255}, 1);
        } else {
            const std::string slaText = FormatClockMmSs(ticket.slaRemainingSeconds);
            canvas.FillRoundedRect(RectInt{queueX + 32, rowY + 30, 36, 11}, ringColor);
            canvas.DrawText(queueX + 35, rowY + 32, slaText, ColorRGBA{255, 255, 255, 255}, 1);

            if (ticket.unreadCount > 0) {
                canvas.FillCircle(queueX + kQueuePanelWidth - 10, rowY + 35, 3, kRedDanger);
            }
        }

        hitBoxes.push_back(UiHitBox{rowRect, UiHitTargetKind::QueueTicket, static_cast<int>(idx)});
    }
}

void GameRenderer::RenderChatPanel(PixelCanvas& canvas, const SupportGame& game,
                                   const PointInt mousePos,
                                   std::vector<UiHitBox>& hitBoxes) const {
    const int chatX = kNavSidebarWidth + kQueuePanelWidth;

    // EN: Top HUD bar with vertical name, score, combo, CSAT, and shift clock
    // ES: Barra superior HUD con vertical, puntaje, combo, CSAT y reloj del turno
    canvas.FillRect(RectInt{chatX, 0, kChatPanelWidth, kTopBarHeight}, kPanelWhite);
    canvas.FillRect(RectInt{chatX, kTopBarHeight - 1, kChatPanelWidth, 1}, kBorderGray);

    const GameLanguage lang = game.GetLanguage();
    const std::string weekPrefix = std::string(PickLangText(lang, "S", "W")) +
                                   std::to_string(game.GetCurrentWeekIndex()) + " ";
    const std::string hudLeft = game.IsEndlessMode()
        ? (weekPrefix + "INF $" + std::to_string(game.GetPlayerMoney()))
        : (weekPrefix + "D" + std::to_string(game.GetCurrentDayIndex()) + "/" +
           std::to_string(game.GetActiveWorkDays()) + " $" + std::to_string(game.GetPlayerMoney()));
    canvas.DrawText(chatX + 6, 6, hudLeft, kTextDark, 1);

    // EN: Dynamic demand badge centered in HUD (pulses when Insane)
    // ES: Insignia de demanda dinámica centrada en el HUD (pulsa en Demencial)
    const DemandLevel demand = game.GetCurrentDemandLevel();
    const std::string demandStr = "DEM:" + std::string(GetDemandLabel(demand));
    const int demandWidth = canvas.MeasureTextWidth(demandStr) + 8;
    const int demandX = chatX + (kChatPanelWidth - demandWidth) / 2 - 4;
    const bool insanePulse = (demand == DemandLevel::Insane) &&
                             (std::fmod(game.GetAnimationClockSeconds(), 0.6F) < 0.3F);
    const ColorRGBA demandBg = insanePulse ? ColorRGBA{185, 28, 28, 255} : GetDemandColor(demand);
    canvas.FillRoundedRect(RectInt{demandX, 3, demandWidth, 13}, demandBg);
    canvas.DrawText(demandX + 4, 6, demandStr, ColorRGBA{255, 255, 255, 255}, 1);

    const std::string hudClock = game.GetFormattedInGameTime();
    const std::string hudRight = hudClock + " " + std::to_string(game.GetCsatPercent()) + "% " +
        FormatClockMmSs(game.GetShiftRemainingSeconds());
    const int rightWidth = canvas.MeasureTextWidth(hudRight);
    canvas.DrawText(chatX + kChatPanelWidth - rightWidth - 6, 6, hudRight, kActiveBlue, 1);

    const SupportTicket* ticketPtr = game.GetDisplayedTicket();
    if (ticketPtr == nullptr) {
        if (!game.IsSupportOnline()) {
            canvas.DrawText(chatX + 26, 110,
                            PickLangText(lang, "Estado: FUERA DE LÍNEA", "Status: OFFLINE"),
                            kRedDanger, 1);
            canvas.DrawText(chatX + 26, 128,
                            PickLangText(lang, "Haz clic en 'Fuera línea' arriba a la izquierda",
                                         "Click 'Offline' at the top left"),
                            kTextDark, 1);
            canvas.DrawText(chatX + 26, 142,
                            PickLangText(lang, "para ponerte En línea y empezar a trabajar.",
                                         "to go Online and start receiving tickets."),
                            kTextMuted, 1);
        } else {
            canvas.DrawText(chatX + 40, 120,
                            PickLangText(lang, "Esperando nuevos tickets...", "Waiting for new tickets..."),
                            kTextMuted, 1);
        }
        return;
    }

    // EN: Live AI phone call bar when the player is calling the active customer
    // ES: Barra de llamada telefónica en vivo con IA cuando el jugador llama al cliente
    const bool inLiveCall = game.IsPhoneCallActive() &&
                            (game.GetPhoneCallTicketId() == ticketPtr->ticketId);
    if (inLiveCall) {
        const RectInt callBanner{chatX + 4, kTopBarHeight + 2, kChatPanelWidth - 8, 20};
        canvas.FillRoundedRect(callBanner, ColorRGBA{21, 128, 61, 255});
        canvas.DrawRoundedRect(callBanner, ColorRGBA{134, 239, 172, 255});

        // EN: Animated 4-bar pixel audio waveform indicator
        // ES: Indicador animado de onda de audio pixel art de 4 barras
        const float wavePhase = game.GetAnimationClockSeconds() * 8.0F;
        for (int barIdx = 0; barIdx < 4; ++barIdx) {
            const int barHeight = 4 + static_cast<int>(
                (std::sin(wavePhase + static_cast<float>(barIdx) * 1.4F) * 0.5F + 0.5F) * 8.0F);
            canvas.FillRect(
                RectInt{callBanner.posX + 7 + barIdx * 4, callBanner.posY + 15 - barHeight, 2, barHeight},
                ColorRGBA{187, 247, 208, 255});
        }

        const std::string callLabel = game.IsRecordingMic()
            ? std::string(PickLangText(lang, "ESCUCHANDO...", "LISTENING..."))
            : (std::string(PickLangText(lang, "LLAMADA ", "CALL ")) + FormatClockMmSs(game.GetPhoneCallSeconds()));
        canvas.DrawText(callBanner.posX + 26, callBanner.posY + 6, callLabel,
                        ColorRGBA{255, 255, 255, 255}, 1);

        const RectInt micBtn{callBanner.posX + callBanner.width - 122, callBanner.posY + 2, 64, 16};
        const bool micActive = game.IsRecordingMic();
        canvas.FillRoundedRect(micBtn, micActive ? kAmberWarning : kActiveBlue);
        canvas.DrawText(micBtn.posX + (micActive ? 4 : 14), micBtn.posY + 4,
                        micActive ? PickLangText(lang, "Enviar Voz", "Send Voice")
                                  : PickLangText(lang, "Hablar", "Speak"),
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{micBtn, UiHitTargetKind::ToggleMicRecordBtn, 0});

        const RectInt hangupBtn{callBanner.posX + callBanner.width - 54, callBanner.posY + 2, 50, 16};
        canvas.FillRoundedRect(hangupBtn, hangupBtn.Contains(mousePos.posX, mousePos.posY)
            ? ColorRGBA{220, 38, 38, 255} : kRedDanger);
        canvas.DrawText(hangupBtn.posX + 7, hangupBtn.posY + 4,
                        PickLangText(lang, "Colgar", "Hang Up"),
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{hangupBtn, UiHitTargetKind::TogglePhoneCallBtn, 0});
    }

    // EN: Scrollable chat message area with auto-bottom anchor and pixel-art scrollbar
    // ES: Área desplazable de chat con anclaje inferior automático y barra de scroll
    const int messagesTopY = kTopBarHeight + (inLiveCall ? 25 : 4);
    const int quickReplyAreaY = kCanvasHeight - 84;
    const RectInt chatViewport{chatX + 4, messagesTopY, kChatPanelWidth - 16,
                               quickReplyAreaY - messagesTopY - 4};
    const int maxBubbleTextWidth = kChatPanelWidth - 62;

    int totalContentHeight = 8;
    for (const ChatMessage& msg : ticketPtr->messages) {
        if (msg.sender == MessageSender::System) {
            totalContentHeight += 22;
        } else {
            const int textHeight = canvas.MeasureWrappedHeight(maxBubbleTextWidth, msg.bodyText, 2);
            totalContentHeight += (textHeight + 14) + 13;
        }
    }

    const int maxScrollOffset = std::max(0, totalContentHeight - chatViewport.height);
    const int distanceFromBottom = std::clamp(game.GetChatScrollOffset(), 0, maxScrollOffset);
    int cursorY = messagesTopY + 4 - (maxScrollOffset - distanceFromBottom);

    canvas.SetClipRect(chatViewport);
    for (const ChatMessage& msg : ticketPtr->messages) {
        const int textHeight = canvas.MeasureWrappedHeight(maxBubbleTextWidth, msg.bodyText, 2);
        const int bubbleWidth = std::min(maxBubbleTextWidth + 12,
                                         std::max(84, canvas.MeasureTextWidth(msg.bodyText) + 14));
        const int bubbleHeight = textHeight + 14;

        if (msg.sender == MessageSender::System) {
            const int pillWidth = std::min(kChatPanelWidth - 24,
                                           canvas.MeasureTextWidth(msg.bodyText) + 14);
            const RectInt sysRect{chatX + (kChatPanelWidth - 8 - pillWidth) / 2, cursorY, pillWidth, 16};
            canvas.FillRoundedRect(sysRect, ColorRGBA{220, 252, 231, 255});
            canvas.DrawRoundedRect(sysRect, ColorRGBA{74, 222, 128, 255});
            canvas.DrawText(sysRect.posX + 7, sysRect.posY + 5, msg.bodyText, ColorRGBA{22, 101, 52, 255}, 1);
            cursorY += 22;
            continue;
        }

        const bool isAgent = (msg.sender == MessageSender::Agent);
        const int bubbleX = isAgent ? (chatX + kChatPanelWidth - bubbleWidth - 18) : (chatX + 8);
        const RectInt bubbleRect{bubbleX, cursorY, bubbleWidth, bubbleHeight};

        canvas.FillRoundedRect(bubbleRect, isAgent ? kSkyBubble : kPanelWhite);
        canvas.DrawRoundedRect(bubbleRect, isAgent ? ColorRGBA{125, 211, 252, 255} : kBorderGray);
        canvas.DrawWrappedText(bubbleX + 6, cursorY + 5, maxBubbleTextWidth, msg.bodyText, kTextDark, 2);

        const std::string metaLine = msg.senderName + " * " + msg.timestampText;
        canvas.DrawText(bubbleX + 2, cursorY + bubbleHeight + 2, metaLine, kTextMuted, 1);
        cursorY += bubbleHeight + 13;
    }

    canvas.ResetClipRect();

    // EN: Draw vertical pixel-art scrollbar with clickable Up/Down arrows
    // ES: Dibuja barra de scroll vertical pixel art con botones Arriba/Abajo clicables
    const int scrollBarX = chatX + kChatPanelWidth - 10;
    const RectInt scrollUpBtn{scrollBarX, messagesTopY, 8, 10};
    const RectInt scrollDownBtn{scrollBarX, quickReplyAreaY - 14, 8, 10};
    const int trackTopY = scrollUpBtn.posY + scrollUpBtn.height + 2;
    const int trackHeight = std::max(12, scrollDownBtn.posY - 2 - trackTopY);
    const RectInt trackRect{scrollBarX + 1, trackTopY, 6, trackHeight};

    canvas.FillRect(trackRect, ColorRGBA{226, 232, 240, 255});
    canvas.FillRoundedRect(scrollUpBtn, scrollUpBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlue : kBorderGray);
    canvas.FillRoundedRect(scrollDownBtn, scrollDownBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlue : kBorderGray);
    canvas.DrawText(scrollUpBtn.posX + 2, scrollUpBtn.posY + 2, "^", kTextDark, 1);
    canvas.DrawText(scrollDownBtn.posX + 2, scrollDownBtn.posY + 1, "v", kTextDark, 1);

    if (maxScrollOffset > 0) {
        const int thumbHeight = std::max(14, (trackHeight * chatViewport.height) / std::max(1, totalContentHeight));
        const int movableSpan = std::max(0, trackHeight - thumbHeight);
        const int fromTop = maxScrollOffset - distanceFromBottom;
        const int thumbY = trackTopY + (fromTop * movableSpan) / maxScrollOffset;
        canvas.FillRoundedRect(RectInt{scrollBarX + 1, thumbY, 6, thumbHeight}, kActiveBlue);
    } else {
        canvas.FillRoundedRect(RectInt{scrollBarX + 1, trackTopY, 6, trackHeight}, ColorRGBA{148, 163, 184, 255});
    }

    hitBoxes.push_back(UiHitBox{scrollUpBtn, UiHitTargetKind::ChatScrollUp, 0});
    hitBoxes.push_back(UiHitBox{scrollDownBtn, UiHitTargetKind::ChatScrollDown, 0});

    // EN: Feedback toast banner if active
    // ES: Aviso temporal de retroalimentación si está activo
    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive()
            ? ColorRGBA{22, 163, 74, 255} : ColorRGBA{220, 38, 38, 255};
        const RectInt toastRect{chatX + 12, kTopBarHeight + 4, kChatPanelWidth - 24, 15};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 8, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }

    // EN: Quick-reply macro tag pills matching the reference UI
    // ES: Etiquetas macro de respuesta rápida basadas en la UI de referencia
    canvas.FillRect(RectInt{chatX, quickReplyAreaY, kChatPanelWidth, kCanvasHeight - quickReplyAreaY},
                    kPanelWhite);
    canvas.FillRect(RectInt{chatX, quickReplyAreaY, kChatPanelWidth, 1}, kBorderGray);

    struct PillDef {
        QuickReplyKind kind;
        std::string_view spanishLabel;
        std::string_view englishLabel;
    };
    constexpr std::array<PillDef, 6> kPills = {{
        {QuickReplyKind::Greeting,       "1:Saludo",    "1:Greet"},
        {QuickReplyKind::NeedInfo,       "2:FaltaInfo", "2:NeedInfo"},
        {QuickReplyKind::HoldOn,         "3:Espera",    "3:HoldOn"},
        {QuickReplyKind::VerifyLocation, "4:VerGPS",    "4:ChkGPS"},
        {QuickReplyKind::Empathy,        "5:Empatía",   "5:Empathy"},
        {QuickReplyKind::Closing,        "6:Cierre",    "6:Close"}
    }};

    int pillCursorX = chatX + 6;
    int pillCursorY = quickReplyAreaY + 5;
    for (const auto& pill : kPills) {
        const std::string_view pillLabel = PickLangText(lang, pill.spanishLabel, pill.englishLabel);
        const int pillWidth = canvas.MeasureTextWidth(pillLabel) + 10;
        if (pillCursorX + pillWidth > chatX + kChatPanelWidth - 6) {
            pillCursorX = chatX + 6;
            pillCursorY += 16;
        }
        const RectInt pillRect{pillCursorX, pillCursorY, pillWidth, 13};
        const bool isHovered = pillRect.Contains(mousePos.posX, mousePos.posY);

        canvas.FillRoundedRect(pillRect, isHovered ? ColorRGBA{186, 230, 253, 255} : kSkyPillBg);
        canvas.DrawRoundedRect(pillRect, kSkyPillBorder);
        canvas.DrawText(pillRect.posX + 5, pillRect.posY + 3, pillLabel, ColorRGBA{3, 105, 161, 255}, 1);

        hitBoxes.push_back(UiHitBox{pillRect, UiHitTargetKind::QuickReply,
                                    static_cast<int>(pill.kind)});
        pillCursorX += pillWidth + 4;
    }

    // EN: AI typing indicator when CustomerAI is running inference in background
    // ES: Indicador de escritura cuando CustomerAI ejecuta inferencia en segundo plano
    if (game.IsAiThinking()) {
        canvas.DrawText(chatX + 10, quickReplyAreaY - 12,
                        PickLangText(lang, "Cliente escribiendo...", "Customer typing..."), kActiveBlue, 1);
    }

    // EN: Free-text chat input box and Send button
    // ES: Caja de texto libre para el chat y botón Enviar
    const int inputBoxY = kCanvasHeight - 44;
    const RectInt inputRect{chatX + 6, inputBoxY, kChatPanelWidth - 64, 18};
    canvas.FillRoundedRect(inputRect, ColorRGBA{248, 250, 252, 255});
    canvas.DrawRoundedRect(inputRect, kActiveBlue);

    const std::string& draftText = game.GetDraftChatMessage();
    const bool cursorBlink = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F;
    if (draftText.empty()) {
        canvas.DrawText(inputRect.posX + 5, inputRect.posY + 6,
                        cursorBlink ? PickLangText(lang, "Escribe respuesta...|", "Type reply...|")
                                    : PickLangText(lang, "Escribe respuesta...", "Type reply..."),
                        kTextMuted, 1);
    } else {
        const std::string visibleText = (draftText.size() > 32)
            ? draftText.substr(draftText.size() - 32)
            : draftText;
        canvas.DrawText(inputRect.posX + 5, inputRect.posY + 6,
                        cursorBlink ? (visibleText + "|") : visibleText,
                        kTextDark, 1);
    }

    const RectInt sendBtn{chatX + kChatPanelWidth - 54, inputBoxY, 48, 18};
    const bool sendHover = sendBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(sendBtn, sendHover ? kActiveBlueHover : kActiveBlue);
    canvas.DrawText(sendBtn.posX + 6, sendBtn.posY + 6,
                    PickLangText(lang, "Enviar", "Send"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{sendBtn, UiHitTargetKind::SendDraftBtn, 0});

    // EN: Bottom action bar ("Finalizar chat" & "Cerrar Ticket")
    // ES: Barra inferior ("Finalizar chat" y "Cerrar Ticket")
    const RectInt endChatBtn{chatX + 6, kCanvasHeight - 21, 86, 16};
    canvas.FillRoundedRect(endChatBtn, kPanelWhite);
    canvas.DrawRoundedRect(endChatBtn, kRedDanger);
    canvas.DrawText(endChatBtn.posX + 8, endChatBtn.posY + 5,
                    PickLangText(lang, "Finalizar", "End Chat"), kRedDanger, 1);
    hitBoxes.push_back(UiHitBox{endChatBtn, UiHitTargetKind::EndChatBtn, 0});

    const RectInt closeTicketBtn{chatX + kChatPanelWidth - 98, kCanvasHeight - 21, 92, 16};
    const bool closeHover = closeTicketBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(closeTicketBtn, closeHover ? kActiveBlueHover : kActiveBlue);
    canvas.DrawText(closeTicketBtn.posX + 8, closeTicketBtn.posY + 5,
                    PickLangText(lang, "Cerrar [Ent]", "Close [Ent]"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{closeTicketBtn, UiHitTargetKind::CloseTicketBtn, 0});

    if (game.IsViewingClosedTicket() || (ticketPtr != nullptr && ticketPtr->isClosedByCaller)) {
        canvas.DesaturateAndBlurRect(
            RectInt{chatX, kTopBarHeight, kChatPanelWidth, kCanvasHeight - kTopBarHeight - 24});
        const RectInt closedBanner{chatX + 54, kCanvasHeight - 44, kChatPanelWidth - 108, 18};
        canvas.FillRoundedRect(closedBanner, ColorRGBA{71, 85, 105, 240});
        canvas.DrawRoundedRect(closedBanner, ColorRGBA{148, 163, 184, 255});
        canvas.DrawText(closedBanner.posX + 18, closedBanner.posY + 5,
                        PickLangText(lang, "CHAT CERRADO", "CHAT CLOSED"),
                        ColorRGBA{241, 245, 249, 255}, 1);
    }
}

void GameRenderer::RenderInspectorPanel(PixelCanvas& canvas, const SupportGame& game,
                                        const PointInt mousePos,
                                        std::vector<UiHitBox>& hitBoxes) const {
    const int inspX = kNavSidebarWidth + kQueuePanelWidth + kChatPanelWidth;
    canvas.FillRect(RectInt{inspX, 0, kInspectorPanelWidth, kCanvasHeight}, kPanelWhite);
    canvas.FillRect(RectInt{inspX, 0, 1, kCanvasHeight}, kBorderGray);

    const GameLanguage lang = game.GetLanguage();
    const SupportTicket* ticketPtr = game.GetDisplayedTicket();
    if (ticketPtr == nullptr) {
        canvas.DrawText(inspX + 16, 40,
                        PickLangText(lang, "Sin ticket activo", "No active ticket"), kTextMuted, 1);
        return;
    }
    const SupportTicket& ticket = *ticketPtr;

    // EN: Inspector header card with avatar, caller name, role, Call and Close buttons
    // ES: Cabecera del inspector con avatar, nombre, rol y botones Llamar y Cerrar
    PixelSprites::DrawCallerAvatar16(canvas, inspX + 8, 6,
                                     game.GetActiveVertical(), ticket.avatarVariant);
    canvas.DrawText(inspX + 26, 7, TruncateLabel(ticket.callerName, 11), kTextDark, 1);
    canvas.DrawText(inspX + 26, 17, TruncateLabel(ticket.callerRole, 11), kTextMuted, 1);

    const bool callingThisTicket = game.IsPhoneCallActive() &&
                                   (game.GetPhoneCallTicketId() == ticket.ticketId);
    const RectInt callBtn{inspX + kInspectorPanelWidth - 126, 7, 50, 17};
    canvas.FillRoundedRect(callBtn, callingThisTicket ? kRedDanger : kGreenOnline);
    canvas.DrawText(callBtn.posX + 7, callBtn.posY + 5,
                    callingThisTicket ? PickLangText(lang, "Colgar", "HangUp")
                                      : PickLangText(lang, "Llamar", "Call"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{callBtn, UiHitTargetKind::TogglePhoneCallBtn, 0});

    const RectInt topCloseBtn{inspX + kInspectorPanelWidth - 72, 7, 48, 17};
    canvas.FillRoundedRect(topCloseBtn, kActiveBlue);
    canvas.DrawText(topCloseBtn.posX + 6, topCloseBtn.posY + 5,
                    PickLangText(lang, "Cerrar", "Close"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{topCloseBtn, UiHitTargetKind::CloseTicketBtn, 0});

    canvas.FillRect(RectInt{inspX + 1, 29, kInspectorPanelWidth - 1, 1}, kBorderGray);

    // EN: Metadata grid (Order/Case, Vertical, Event, Unit ID, Status, Tags)
    // ES: Cuadrícula de metadatos (Caso, Vertical, Evento, Unidad ID, Estado, Etiquetas)
    canvas.DrawText(inspX + 8, 35, PickLangText(lang, "Caso", "Case"), kTextMuted, 1);
    canvas.DrawText(inspX + 8, 45, ticket.orderCode, kTextDark, 1);

    canvas.DrawText(inspX + 76, 35, "Vertical", kTextMuted, 1);
    canvas.DrawText(inspX + 76, 45, TruncateLabel(ticket.verticalCategory, 11), kTextDark, 1);

    canvas.DrawText(inspX + 148, 35, PickLangText(lang, "Evento", "Event"), kTextMuted, 1);
    canvas.FillCircle(inspX + 151, 48, 2, kGreenOnline);
    canvas.DrawText(inspX + 156, 45, TruncateLabel(ticket.eventLabel, 11), kTextDark, 1);

    canvas.DrawText(inspX + 8, 59, PickLangText(lang, "Unidad ID", "Unit ID"), kTextMuted, 1);
    canvas.DrawText(inspX + 8, 69, ticket.unitIdentifier, kTextDark, 1);

    canvas.DrawText(inspX + 76, 59, PickLangText(lang, "Estado", "Status"), kTextMuted, 1);
    canvas.DrawText(inspX + 76, 69, TruncateLabel(ticket.statusLabel, 12), kTextDark, 1);

    // EN: Display contact mood pill in inspector header with semantic tint
    // ES: Mostrar píldora de humor del contacto en la cabecera del inspector con tinte semántico
    const std::string_view moodLabel = GetCustomerMoodLabel(ticket.mood, lang);
    ColorRGBA moodPillBg{241, 245, 249, 255};
    ColorRGBA moodTextCol = kTextDark;
    if (ticket.mood == CustomerMood::Spam) {
        moodPillBg = ColorRGBA{254, 243, 199, 255};
        moodTextCol = ColorRGBA{146, 64, 14, 255};
    } else if (ticket.mood == CustomerMood::Aggressive || ticket.mood == CustomerMood::Upset ||
               ticket.mood == CustomerMood::Scared) {
        moodPillBg = ColorRGBA{254, 226, 226, 255};
        moodTextCol = ColorRGBA{153, 27, 27, 255};
    }
    canvas.DrawText(inspX + 156, 59, PickLangText(lang, "Humor", "Mood"), kTextMuted, 1);
    canvas.FillRoundedRect(RectInt{inspX + 156, 67, 68, 11}, moodPillBg);
    canvas.DrawText(inspX + 160, 69, TruncateLabel(moodLabel, 10), moodTextCol, 1);

    // EN: 4 Inspector sub-tabs (Ticket, Mapa, Perfil, Actividad)
    // ES: 4 sub-pestañas del inspector (Ticket, Mapa, Perfil, Actividad)
    const int tabsY = 85;
    canvas.FillRect(RectInt{inspX + 1, tabsY + 15, kInspectorPanelWidth - 1, 1}, kBorderGray);

    struct TabDef {
        InspectorTab tab;
        std::string_view spanishLabel;
        std::string_view englishLabel;
    };
    constexpr std::array<TabDef, 4> kTabs = {{
        {InspectorTab::Ticket,      "Ticket", "Ticket"},
        {InspectorTab::MapDispatch, "Mapa",   "Map"},
        {InspectorTab::Profile,     "Perfil", "Profile"},
        {InspectorTab::Activity,    "Act.",   "Log"}
    }};

    const int tabWidth = (kInspectorPanelWidth - 8) / 4;
    for (std::size_t idx = 0; idx < kTabs.size(); ++idx) {
        const RectInt tabRect{inspX + 4 + static_cast<int>(idx) * tabWidth, tabsY, tabWidth, 15};
        const bool isActive = (game.GetActiveInspectorTab() == kTabs[idx].tab);
        canvas.DrawText(tabRect.posX + 8, tabRect.posY + 4,
                        PickLangText(lang, kTabs[idx].spanishLabel, kTabs[idx].englishLabel),
                        isActive ? kActiveBlue : kTextMuted, 1);
        if (isActive) {
            canvas.FillRect(RectInt{tabRect.posX + 2, tabsY + 14, tabWidth - 4, 2}, kActiveBlue);
        }
        hitBoxes.push_back(UiHitBox{tabRect, UiHitTargetKind::InspectorTabBtn,
                                    static_cast<int>(kTabs[idx].tab)});
    }

    const int bodyY = tabsY + 22;

    if (game.GetActiveInspectorTab() == InspectorTab::Ticket) {
        canvas.DrawText(inspX + 8, bodyY, ticket.orderCode + " - " + ticket.locationName, kTextDark, 1);
        canvas.DrawText(inspX + 8, bodyY + 11, ticket.paymentOrSeverity, kTextMuted, 1);
        canvas.DrawWrappedText(inspX + 8, bodyY + 25, kInspectorPanelWidth - 16,
                               ticket.detailSummary, kTextDark, 2);

        // EN: Operational action buttons grid (2 columns x 3 rows)
        // ES: Cuadrícula de botones de acción operativa (2 columnas x 3 filas)
        constexpr std::array<SupportActionKind, 6> kActions = {
            SupportActionKind::FixGpsPin,
            SupportActionKind::DispatchBackupUnit,
            SupportActionKind::ContactCustomer,
            SupportActionKind::EscalatePriority,
            SupportActionKind::AdjustOrRefund,
            SupportActionKind::RejectOrFlag
        };

        const int btnWidth = 102;
        const int btnHeight = 22;
        const int actionsStartY = bodyY + 72;

        for (std::size_t idx = 0; idx < kActions.size(); ++idx) {
            const int col = static_cast<int>(idx % 2);
            const int row = static_cast<int>(idx / 2);
            const RectInt btnRect{
                inspX + 8 + col * (btnWidth + 6),
                actionsStartY + row * (btnHeight + 6),
                btnWidth, btnHeight
            };

            const SupportActionKind kind = kActions[idx];
            const bool isApplied = ticket.hasAppliedAction && (ticket.appliedAction == kind);
            const bool isHovered = btnRect.Contains(mousePos.posX, mousePos.posY);

            ColorRGBA bgColor = ColorRGBA{241, 245, 249, 255};
            ColorRGBA borderColor = kBorderGray;
            ColorRGBA textColor = kTextDark;

            if (kind == SupportActionKind::RejectOrFlag) {
                bgColor = isApplied ? kRedDanger : ColorRGBA{254, 226, 226, 255};
                borderColor = kRedDanger;
                textColor = isApplied ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{185, 28, 28, 255};
            } else if (isApplied) {
                bgColor = kGreenOnline;
                borderColor = ColorRGBA{21, 128, 61, 255};
                textColor = ColorRGBA{255, 255, 255, 255};
            } else if (isHovered) {
                bgColor = kSkyPillBg;
                borderColor = kActiveBlue;
            }

            canvas.FillRoundedRect(btnRect, bgColor);
            canvas.DrawRoundedRect(btnRect, borderColor);
            const std::string_view label =
                CaseGenerator::GetActionButtonLabel(kind, game.GetActiveVertical(), game.GetLanguage());
            canvas.DrawText(btnRect.posX + 6, btnRect.posY + 7, label, textColor, 1);

            hitBoxes.push_back(UiHitBox{btnRect, UiHitTargetKind::ActionBtn, static_cast<int>(kind)});
        }

        if (ticket.hasAppliedAction) {
            canvas.FillRoundedRect(RectInt{inspX + 8, kCanvasHeight - 36, kInspectorPanelWidth - 16, 24},
                                   ColorRGBA{220, 252, 231, 255});
            canvas.DrawText(inspX + 14, kCanvasHeight - 28,
                            PickLangText(lang, "Acción lista! Presiona Cerrar Ticket",
                                         "Action ready! Press Close Ticket"),
                            ColorRGBA{22, 101, 52, 255}, 1);
        }
        return;
    }

    if (game.GetActiveInspectorTab() == InspectorTab::MapDispatch) {
        const RectInt mapRect{inspX + 8, bodyY, kInspectorPanelWidth - 16, 136};
        canvas.FillRect(mapRect, ColorRGBA{15, 23, 42, 255});
        canvas.DrawRoundedRect(mapRect, kBorderGray);

        // EN: Live tile telemetry under cursor or route distances
        // ES: Telemetría en vivo de la celda bajo el cursor o distancias de rutas
        const MapEngine& mapRef = game.GetMapEngine();
        const PointInt hoveredTile = mapRef.GetHoveredTile();
        std::string lineOneText;
        if (hoveredTile.posX >= 0 && hoveredTile.posY >= 0) {
            const MapTileData tileData = mapRef.GetTile(hoveredTile.posX, hoveredTile.posY);
            lineOneText = "T(" + std::to_string(hoveredTile.posX) + "," +
                          std::to_string(hoveredTile.posY) + ") " +
                          std::string(GetMapTileKindLabel(tileData.tileKind, lang)) +
                          (tileData.walkable
                              ? (" C:" + std::to_string(tileData.moveCost))
                              : " [Bloq]");
        } else {
            const int distInt = static_cast<int>(std::lround(mapRef.GetPrimaryRoute().euclideanDistance));
            const int zoomTenths = static_cast<int>(std::lround(game.GetMapCamera().GetZoomLevel() * 10.0F));
            lineOneText = "Dist:" + std::to_string(distInt) + " | Zoom:" +
                          std::to_string(zoomTenths / 10) + "." + std::to_string(zoomTenths % 10) + "x";
        }
        canvas.DrawText(inspX + 8, bodyY + 140, TruncateLabel(lineOneText, 34), kTextDark, 1);

        // EN: Zoom In (+), Zoom Out (-), Debug (F3), Palette (F4), and Routes/Compare buttons
        // ES: Botones Zoom (+), (-), Debug (F3), Paleta (F4) y Rutas/Comparar
        const RectInt zoomInBtn{inspX + 8, bodyY + 152, 20, 16};
        canvas.FillRoundedRect(zoomInBtn, ColorRGBA{30, 41, 59, 255});
        canvas.DrawText(zoomInBtn.posX + 7, zoomInBtn.posY + 4, "+", ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{zoomInBtn, UiHitTargetKind::MapZoomInBtn, 0});

        const RectInt zoomOutBtn{inspX + 30, bodyY + 152, 20, 16};
        canvas.FillRoundedRect(zoomOutBtn, ColorRGBA{30, 41, 59, 255});
        canvas.DrawText(zoomOutBtn.posX + 7, zoomOutBtn.posY + 4, "-", ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{zoomOutBtn, UiHitTargetKind::MapZoomOutBtn, 0});

        const RectInt debugBtn{inspX + 52, bodyY + 152, 48, 16};
        const bool debugOn = mapRef.IsDebugOverlayEnabled();
        canvas.FillRoundedRect(debugBtn, debugOn ? ColorRGBA{22, 163, 74, 255} : ColorRGBA{51, 65, 85, 255});
        canvas.DrawText(debugBtn.posX + 4, debugBtn.posY + 4,
                        debugOn ? "F3:ON" : "F3:OF", ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{debugBtn, UiHitTargetKind::MapToggleDebugBtn, 0});

        const RectInt paletteBtn{inspX + 102, bodyY + 152, 54, 16};
        canvas.FillRoundedRect(paletteBtn, ColorRGBA{30, 64, 175, 255});
        canvas.DrawText(paletteBtn.posX + 4, paletteBtn.posY + 4,
                        TruncateLabel(GetMapPaletteLabel(game.GetActiveMapPalette(), lang), 8),
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{paletteBtn, UiHitTargetKind::MapCyclePaletteBtn, 0});

        const RectInt routesBtn{inspX + 158, bodyY + 152, kInspectorPanelWidth - 166, 16};
        const bool routesOn = mapRef.IsRoutesVisible();
        const bool compareOn = mapRef.IsCompareRoutesEnabled();
        canvas.FillRoundedRect(routesBtn,
                               !routesOn ? ColorRGBA{71, 85, 105, 255}
                                         : (compareOn ? ColorRGBA{147, 51, 234, 255} : ColorRGBA{8, 145, 178, 255}));
        canvas.DrawText(routesBtn.posX + 4, routesBtn.posY + 4,
                        !routesOn ? "Rutas:0" : (compareOn ? "Comp:AB" : "Ruta:A"),
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{routesBtn, UiHitTargetKind::MapToggleRoutesBtn, 0});

        // EN: Route comparison summary line (Primary Route A vs Alternate Route B)
        // ES: Línea comparativa de rutas (Ruta Primaria A vs Ruta Alterna B)
        const MapRouteResult& routeA = mapRef.GetPrimaryRoute();
        const MapRouteResult& routeB = mapRef.GetAlternateRoute();
        std::string routeLine;
        if (routeA.found && routeB.found) {
            routeLine = "A:" + std::to_string(routeA.totalSteps) + "c($" + std::to_string(routeA.totalMoveCost) +
                        ") B:" + std::to_string(routeB.totalSteps) + "c($" + std::to_string(routeB.totalMoveCost) + ")";
        } else if (routeA.found) {
            routeLine = "Ruta A: " + std::to_string(routeA.totalSteps) + " celdas";
        } else {
            routeLine = std::string(PickLangText(lang, "Clic en mapa: marcar Pin GPS", "Click map: mark GPS Pin"));
        }
        canvas.DrawText(inspX + 8, bodyY + 173, TruncateLabel(routeLine, 34), kTextMuted, 1);

        const RectInt fixPinBtn{inspX + 8, bodyY + 191, kInspectorPanelWidth - 16, 21};
        canvas.FillRoundedRect(fixPinBtn, kActiveBlue);
        canvas.DrawText(fixPinBtn.posX + 42, fixPinBtn.posY + 7,
                        PickLangText(lang, "Corregir Pin GPS", "Fix GPS Pin"), ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{fixPinBtn, UiHitTargetKind::MapFixPinBtn, 0});
        return;
    }

    if (game.GetActiveInspectorTab() == InspectorTab::Profile) {
        canvas.DrawText(inspX + 8, bodyY,
                        PickLangText(lang, "Perfil de Usuario / Unidad", "User / Unit Profile"), kTextDark, 1);
        canvas.DrawText(inspX + 8, bodyY + 16,
                        std::string(PickLangText(lang, "Nombre: ", "Name: ")) + ticket.callerName, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 28,
                        std::string(PickLangText(lang, "Rol: ", "Role: ")) + ticket.callerRole, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 40, "ID: " + ticket.unitIdentifier, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 52,
                        std::string(PickLangText(lang, "Detalle: ", "Detail: ")) + ticket.paymentOrSeverity, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 64, "Tag: " + ticket.primaryTag + " / " + ticket.secondaryTag,
                        kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 76,
                        std::string(PickLangText(lang, "Humor: ", "Mood: ")) +
                        std::string(GetCustomerMoodLabel(ticket.mood, lang)),
                        kTextDark, 1);
        canvas.DrawText(inspX + 8, bodyY + 88,
                        std::string(PickLangText(lang, "Condicion: ", "Condition: ")) +
                        std::string(GetContactConditionLabel(ticket.condition, lang)),
                        kTextMuted, 1);
        return;
    }

    // EN: Activity log tab
    // ES: Pestaña de registro de actividad
    canvas.DrawText(inspX + 8, bodyY,
                    PickLangText(lang, "Registro de Actividad:", "Activity Log:"), kTextDark, 1);
    int logY = bodyY + 14;
    for (const std::string& entry : ticket.activityLog) {
        logY += canvas.DrawWrappedText(inspX + 8, logY, kInspectorPanelWidth - 16,
                                       "* " + entry, kTextMuted, 2) + 4;
    }
}

void GameRenderer::RenderMetricsOverlay(PixelCanvas& canvas, const SupportGame& game,
                                        const PointInt mousePos,
                                        std::vector<UiHitBox>& hitBoxes) const {
    const RectInt panel{kNavSidebarWidth + 12, 28, 290, 210};
    canvas.FillRoundedRect(panel, kPanelWhite);
    canvas.DrawRoundedRect(panel, kActiveBlue);
    canvas.FillRect(RectInt{panel.posX + 1, panel.posY + 1, panel.width - 2, 20}, kNavySidebar);

    const GameLanguage lang = game.GetLanguage();
    const bool isArchive = (game.GetActiveNavTab() == 2);
    canvas.DrawText(panel.posX + 10, panel.posY + 7,
                    isArchive ? PickLangText(lang, "HISTORIAL DE TICKETS", "TICKET HISTORY")
                              : PickLangText(lang, "MÉTRICAS DEL TURNO", "SHIFT METRICS"),
                    ColorRGBA{255, 255, 255, 255}, 1);

    // EN: Close X button returning to the main Chat view (NavTab 1)
    // ES: Botón X de cierre que regresa a la vista principal de Chats (NavTab 1)
    const RectInt closeOverlayBtn{panel.posX + panel.width - 18, panel.posY + 3, 14, 15};
    DrawWindowCloseButton(canvas, closeOverlayBtn, mousePos);
    hitBoxes.push_back(UiHitBox{closeOverlayBtn, UiHitTargetKind::NavTab, 1});

    if (!isArchive) {
        const KpiMetrics& daily = game.GetDailyKpi();
        canvas.DrawText(panel.posX + 12, panel.posY + 30,
                        std::string(PickLangText(lang, "Día ", "Day ")) + std::to_string(game.GetCurrentDayIndex()) + "/" +
                        std::to_string(game.GetActiveWorkDays()) +
                        std::string(PickLangText(lang, " | Puntaje: ", " | Score: ")) + std::to_string(game.GetScore()),
                        kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 46,
                        std::string(PickLangText(lang, "AHT (Manejo): ", "AHT (Handle): ")) + FormatClockMmSs(daily.GetAhtSeconds()), kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 60,
                        std::string(PickLangText(lang, "ATT (Respuesta): ", "ATT (Reply): ")) + FormatClockMmSs(daily.GetAttSeconds()), kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 74,
                        std::string(PickLangText(lang, "WUT (Cierre): ", "WUT (Wrap-up): ")) + FormatClockMmSs(daily.GetWutSeconds()), kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 88,
                        std::string(PickLangText(lang, "ASAT (Satisfacción): ", "ASAT (Satisfaction): ")) + std::to_string(game.GetCsatPercent()) + "%",
                        kGreenOnline, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 106,
                        std::string(PickLangText(lang, "Resueltos: ", "Resolved: ")) + std::to_string(game.GetResolvedCount()) +
                        std::string(PickLangText(lang, " | Fallidos: ", " | Failed: ")) + std::to_string(game.GetFailedCount()), kTextMuted, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 128,
                        PickLangText(lang, "Haz clic en el ícono de Chat para volver.", "Click the Chat icon to return."), kTextMuted, 1);
        return;
    }

    int rowY = panel.posY + 30;
    const auto& archived = game.GetArchivedTickets();
    if (archived.empty()) {
        canvas.DrawText(panel.posX + 12, rowY,
                        PickLangText(lang, "Aún no hay tickets cerrados.", "No closed tickets yet."), kTextMuted, 1);
        return;
    }
    const int maxRows = 10;
    int shown = 0;
    for (auto it = archived.rbegin(); it != archived.rend() && shown < maxRows; ++it, ++shown) {
        const bool ok = (it->status == TicketStatus::Resolved);
        canvas.DrawText(panel.posX + 12, rowY,
                        it->orderCode + " " + TruncateLabel(it->callerName, 14) +
                        std::string(ok ? " [OK]" : PickLangText(lang, " [FALLO]", " [FAIL]")),
                        ok ? kGreenOnline : kRedDanger, 1);
        rowY += 15;
    }
}

void GameRenderer::RenderModalOverlay(PixelCanvas& canvas, const SupportGame& game,
                                      const PointInt mousePos,
                                      std::vector<UiHitBox>& hitBoxes) const {
    // EN: Dim background with translucent dark overlay
    // ES: Oscurece el fondo con una capa oscura translúcida
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, ColorRGBA{15, 23, 42, 180});

    const RectInt modalRect{144, 62, 352, 224};
    DrawSnesGlobePanel(canvas, modalRect, false);
    const RectInt modalInner{modalRect.posX + 8, modalRect.posY + 30, modalRect.width - 16, modalRect.height - 38};
    canvas.FillRoundedRect(modalInner, kSnesGlobeCardBg);
    canvas.DrawRoundedRect(modalInner, kSnesGlobeOutline);

    const GameLanguage lang = game.GetLanguage();
    const bool isDaily = (game.GetScreenState() == GameScreenState::ShiftSummary);
    const bool isWeekly = (game.GetScreenState() == GameScreenState::WeeklySummary);

    std::string headerText = std::string(PickLangText(lang, "JUEGO EN PAUSA", "GAME PAUSED"));
    if (isDaily) {
        headerText = std::string(PickLangText(lang, "RESUMEN DÍA ", "DAY SUMMARY ")) +
            std::to_string(game.GetCurrentDayIndex()) + "/" +
            std::to_string(game.GetActiveWorkDays());
    } else if (isWeekly) {
        headerText = std::string(PickLangText(lang, "MÉTRICAS DE LA SEMANA (5 DÍAS)", "WEEKLY METRICS (5 DAYS)"));
    }
    DrawSnesShadowText(canvas, modalRect.posX + 14, modalRect.posY + 10, headerText,
                       ColorRGBA{255, 255, 255, 255});

    if (isDaily || isWeekly) {
        const KpiMetrics& kpi = isWeekly ? game.GetWeeklyKpi() : game.GetDailyKpi();
        const char grade = isWeekly ? game.ComputeWeeklyGrade() : game.ComputeShiftGrade();
        const int displayScore = isWeekly ? game.GetWeeklyScore() : game.GetScore();
        const int displayAsat = isWeekly ? kpi.GetAsatPercent() : game.GetCsatPercent();

        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 38,
                        std::string(PickLangText(lang, "CALIFICACIÓN: ", "GRADE: ")) + grade, kActiveBlue, 2);
        if (isWeekly) {
            canvas.DrawText(modalRect.posX + 190, modalRect.posY + 42,
                            std::string("TL: ") + std::string(game.GetAssignedTeamLeader().fullName),
                            kTextMuted, 1);
        }
        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 64,
                        std::string(isWeekly ? PickLangText(lang, "Puntaje Semanal: ", "Weekly Score: ")
                                             : PickLangText(lang, "Puntaje del Día: ", "Daily Score: ")) +
                        std::to_string(displayScore), kTextDark, 1);

        // EN: Display the 4 core KPIs (AHT, ATT, WUT, ASAT)
        // ES: Muestra los 4 KPIs principales (AHT, ATT, WUT, ASAT)
        canvas.FillRoundedRect(RectInt{modalRect.posX + 18, modalRect.posY + 80, 316, 62},
                               ColorRGBA{241, 245, 249, 255});
        canvas.DrawRoundedRect(RectInt{modalRect.posX + 18, modalRect.posY + 80, 316, 62}, kBorderGray);

        canvas.DrawText(modalRect.posX + 28, modalRect.posY + 88,
                        "AHT: " + FormatClockMmSs(kpi.GetAhtSeconds()), kTextDark, 1);
        canvas.DrawText(modalRect.posX + 184, modalRect.posY + 88,
                        "ATT: " + FormatClockMmSs(kpi.GetAttSeconds()), kTextDark, 1);
        canvas.DrawText(modalRect.posX + 28, modalRect.posY + 106,
                        "WUT: " + FormatClockMmSs(kpi.GetWutSeconds()), kTextDark, 1);
        canvas.DrawText(modalRect.posX + 184, modalRect.posY + 106,
                        "ASAT: " + std::to_string(displayAsat) + "%", kGreenOnline, 1);
        canvas.DrawText(modalRect.posX + 28, modalRect.posY + 124,
                        std::string(PickLangText(lang, "Resueltos: ", "Resolved: ")) + std::to_string(kpi.resolvedCount) +
                        std::string(PickLangText(lang, " | Fallidos: ", " | Failed: ")) + std::to_string(kpi.failedCount), kTextMuted, 1);
    } else {
        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 54,
                        std::string(PickLangText(lang, "Día ", "Day ")) + std::to_string(game.GetCurrentDayIndex()) + "/" +
                        std::to_string(game.GetActiveWorkDays()) +
                        std::string(PickLangText(lang, " pausado - ", " paused - ")) +
                        std::string(GetVerticalTitle(game.GetActiveVertical())),
                        kTextDark, 1);
        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 74,
                        PickLangText(lang, "Presiona Esc o el botón para continuar.",
                                     "Press Esc or the button to continue."),
                        kTextMuted, 1);
    }

    const RectInt snapBtn{modalRect.posX + 20, modalRect.posY + 148, 310, 24};
    const bool snapHover = snapBtn.Contains(mousePos.posX, mousePos.posY);
    DrawSnesTintedPanel(canvas, snapBtn, ColorRGBA{72, 54, 132, 255}, snapHover);
    canvas.DrawText(snapBtn.posX + 56, snapBtn.posY + 8,
                    std::string(PickLangText(lang, "Guardar Partida (Ranura ", "Save Game (Slot ")) +
                        std::to_string(game.GetActiveSaveSlot() + 1) + ")",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{snapBtn, UiHitTargetKind::QuickSaveSnapshot, 0});

    const RectInt primaryBtn{modalRect.posX + 20, modalRect.posY + 180, 145, 26};
    const bool primHover = primaryBtn.Contains(mousePos.posX, mousePos.posY);
    DrawSnesTintedPanel(canvas, primaryBtn, kActiveBlue, primHover);
    const std::string_view primaryLabel = isDaily ? PickLangText(lang, "Siguiente Día", "Next Day")
        : (isWeekly ? PickLangText(lang, "Nueva Semana", "New Week")
                    : PickLangText(lang, "Continuar", "Resume"));
    canvas.DrawText(primaryBtn.posX + 22, primaryBtn.posY + 9, primaryLabel,
                    ColorRGBA{255, 255, 255, 255}, 1);
    const UiHitTargetKind primaryTarget = isDaily ? UiHitTargetKind::StartNextDayBtn
        : (isWeekly ? UiHitTargetKind::RestartShiftBtn : UiHitTargetKind::PauseToggleBtn);
    hitBoxes.push_back(UiHitBox{primaryBtn, primaryTarget, 0});

    const RectInt menuBtn{modalRect.posX + 185, modalRect.posY + 180, 145, 26};
    const bool menuHover = menuBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(menuBtn, menuHover ? ColorRGBA{226, 232, 240, 255} : ColorRGBA{241, 245, 249, 255});
    canvas.DrawRoundedRect(menuBtn, kBorderGray);
    canvas.DrawText(menuBtn.posX + 22, menuBtn.posY + 9,
                    PickLangText(lang, "Elegir Servicio", "Choose Service"), kTextDark, 1);
    hitBoxes.push_back(UiHitBox{menuBtn, UiHitTargetKind::ReturnMenuBtn, 0});
}

void GameRenderer::RenderCheatConsoleOverlay(PixelCanvas& canvas, const SupportGame& game) const {
    if (game.IsRealModeEnabled() && !game.IsCheatConsoleOpen()) {
        const RectInt badge{kCanvasWidth - 68, 3, 64, 13};
        canvas.FillRoundedRect(badge, ColorRGBA{6, 78, 59, 230});
        canvas.DrawRoundedRect(badge, ColorRGBA{16, 185, 129, 255});
        canvas.DrawText(badge.posX + 6, badge.posY + 3, "REALMODE", ColorRGBA{167, 243, 208, 255}, 1);
    }

    if (!game.IsCheatConsoleOpen()) {
        return;
    }

    const RectInt consoleRect{110, 44, 420, 84};
    canvas.FillRoundedRect(consoleRect, ColorRGBA{15, 23, 42, 245});
    canvas.DrawRoundedRect(consoleRect, ColorRGBA{34, 211, 238, 255});
    canvas.FillRect(RectInt{consoleRect.posX + 1, consoleRect.posY + 1, consoleRect.width - 2, 18},
                    ColorRGBA{30, 41, 59, 255});
    canvas.DrawText(consoleRect.posX + 8, consoleRect.posY + 5,
                    "CHEAT CONSOLE [CTRL+F2]", ColorRGBA{103, 232, 249, 255}, 1);

    const ColorRGBA modeCol = game.IsRealModeEnabled()
        ? ColorRGBA{74, 222, 128, 255}
        : ColorRGBA{148, 163, 184, 255};
    canvas.DrawText(consoleRect.posX + 295, consoleRect.posY + 5,
                    game.IsRealModeEnabled() ? "[REALMODE: ON]" : "[REALMODE: OFF]", modeCol, 1);

    const RectInt inputBox{consoleRect.posX + 8, consoleRect.posY + 25, consoleRect.width - 16, 20};
    canvas.FillRoundedRect(inputBox, ColorRGBA{2, 6, 23, 255});
    canvas.DrawRoundedRect(inputBox, ColorRGBA{56, 189, 248, 255});
    const bool showCursor = (std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F);
    const std::string promptLine = "> " + game.GetCheatConsoleInput() + (showCursor ? "_" : "");
    canvas.DrawText(inputBox.posX + 6, inputBox.posY + 6, promptLine,
                    ColorRGBA{248, 250, 252, 255}, 1);

    if (!game.GetCheatConsoleStatus().empty()) {
        canvas.DrawText(consoleRect.posX + 10, consoleRect.posY + 52,
                        TruncateLabel(game.GetCheatConsoleStatus(), 66),
                        ColorRGBA{167, 243, 208, 255}, 1);
    }
    canvas.DrawText(consoleRect.posX + 10, consoleRect.posY + 68,
                    "Enter: Run | Esc: Close | Cmd: realmode",
                    ColorRGBA{148, 163, 184, 255}, 1);
}

} // namespace PixelDesk
