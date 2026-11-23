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

// EN: Warm cozy UI color palette inspired by Stardew Valley + support desk layout
// ES: Paleta de colores cálida inspirada en Stardew Valley + interfaz de soporte
constexpr ColorRGBA kNavySidebar{68, 42, 28, 255};
constexpr ColorRGBA kNavyLight{98, 62, 40, 255};
constexpr ColorRGBA kActiveBlue{44, 118, 178, 255};
constexpr ColorRGBA kActiveBlueHover{66, 146, 206, 255};
constexpr ColorRGBA kSkyBubble{204, 238, 242, 255};
constexpr ColorRGBA kSkyPillBg{248, 236, 204, 255};
constexpr ColorRGBA kSkyPillBorder{196, 144, 72, 255};
constexpr ColorRGBA kPanelWhite{252, 246, 230, 255};
constexpr ColorRGBA kChatBg{238, 224, 196, 255};
constexpr ColorRGBA kBorderGray{182, 146, 108, 255};
constexpr ColorRGBA kTextDark{62, 38, 24, 255};
constexpr ColorRGBA kTextMuted{128, 96, 68, 255};
constexpr ColorRGBA kGreenOnline{78, 164, 78, 255};
constexpr ColorRGBA kAmberWarning{234, 152, 48, 255};
constexpr ColorRGBA kRedDanger{214, 68, 62, 255};
constexpr ColorRGBA kYellowWidget{248, 196, 72, 255};
constexpr ColorRGBA kWoodHighlight{222, 182, 134, 255};
constexpr ColorRGBA kWoodShadow{108, 68, 42, 255};

// EN: Draw a Stardew-inspired wooden beveled frame around a parchment or dark card
// ES: Dibuja un marco biselado de madera inspirado en Stardew alrededor de un panel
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
    : logoImage_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo.ppm", ColorRGBA{255, 0, 255, 255})),
      lauraImage_(PixelCanvas::LoadFromPpm("assets/images/laura.ppm")),
      kevinImage_(PixelCanvas::LoadFromPpm("assets/images/kevin.ppm")),
      sergiImage_(PixelCanvas::LoadFromPpm("assets/images/sergi.ppm")),
      titleBgImage_(PixelCanvas::LoadFromPpm("assets/images/title_bg.ppm")),
      pressStartBgImage_(PixelCanvas::LoadFromPpm("assets/images/press_start_bg.ppm")),
      cleanLogoImage_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/supersupport_logo_clean.ppm", ColorRGBA{255, 0, 255, 255})),
      zCorpLogo24_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/z_corp_logo_24.ppm", ColorRGBA{255, 0, 255, 255})),
      zCorpLogo48_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/z_corp_logo_48.ppm", ColorRGBA{255, 0, 255, 255})),
      desktopWallpapers_{{
          PixelCanvas::LoadFromPpm("assets/images/zita_os_wallpaper_0.ppm"),
          PixelCanvas::LoadFromPpm("assets/images/zita_os_wallpaper_1.ppm")
      }},
      dockAppIcons_{{
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/dock_icon_cal.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/dock_icon_notes.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/dock_icon_calc.ppm", ColorRGBA{255, 0, 255, 255})
      }},
      logLogo36_(PixelCanvas::LoadFromPpmWithChromaKey("assets/images/log_logo_36.ppm", ColorRGBA{255, 0, 255, 255})),
      logLogo22_(PixelCanvas::LoadFromPpmWithChromaKey("assets/images/log_logo_22.ppm", ColorRGBA{255, 0, 255, 255})),
      roomEmptyImage_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/room_empty.ppm", ColorRGBA{255, 0, 255, 255})),
      logoFood20_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_food_20.ppm", ColorRGBA{255, 0, 255, 255})),
      logoHealth20_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_health_20.ppm", ColorRGBA{255, 0, 255, 255})),
      logoGuard20_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_guard_20.ppm", ColorRGBA{255, 0, 255, 255})),
      logoVehicle20_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_vehicle_20.ppm", ColorRGBA{255, 0, 255, 255})),
      logoFood32_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_food_32.ppm", ColorRGBA{255, 0, 255, 255})),
      logoHealth32_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_health_32.ppm", ColorRGBA{255, 0, 255, 255})),
      logoGuard32_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_guard_32.ppm", ColorRGBA{255, 0, 255, 255})),
      logoVehicle32_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_vehicle_32.ppm", ColorRGBA{255, 0, 255, 255})),
      homeDeskFrames_{{
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_desk_0.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_desk_1.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_desk_2.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_desk_3.ppm", ColorRGBA{255, 0, 255, 255})
      }},
      homeLaptopFrames_{{
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_laptop_0.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_laptop_1.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_laptop_2.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_laptop_3.ppm", ColorRGBA{255, 0, 255, 255})
      }},
      homeChairFrames_{{
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_chair_0.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_chair_1.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_chair_2.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/home_chair_3.ppm", ColorRGBA{255, 0, 255, 255})
      }},
      cityCarSprites_{{
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/car_red_left.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/car_police_left.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/car_police_right.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/car_ambulance_right.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/car_taxi_right.ppm", ColorRGBA{255, 0, 255, 255}),
          PixelCanvas::LoadFromPpmWithChromaKey("assets/images/car_green_right.ppm", ColorRGBA{255, 0, 255, 255})
      }},
      scratchOutlineCanvas_(280, 280) {}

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

std::vector<int> GameRenderer::GetSortedVisibleHomeObjects(const SupportGame& game) const {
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
    if (game.IsHomeItemOwned(HomeItemKind::WovenRug)) {
        addIfVisible(static_cast<int>(HomeItemKind::WovenRug), 0, 0);
    }
    if (game.IsHomeItemOwned(HomeItemKind::NightWindow)) {
        addIfVisible(static_cast<int>(HomeItemKind::NightWindow), 1, 0);
    }
    if (game.IsHomeItemOwned(HomeItemKind::Bookshelf)) {
        addIfVisible(static_cast<int>(HomeItemKind::Bookshelf), 2, 0);
    }
    if (game.IsHomeItemOwned(HomeItemKind::CozyBed)) {
        addIfVisible(static_cast<int>(HomeItemKind::CozyBed), 2, 0);
    }
    if (game.IsHomeItemOwned(HomeItemKind::PottedPlant)) {
        addIfVisible(static_cast<int>(HomeItemKind::PottedPlant), 2, 0);
    }
    // EN: Desk, chair, laptop, and custom character sort by isometric depth (tileU + tileV), then sub-layer
    // ES: Escritorio, silla, laptop y personaje se ordenan por profundidad isométrica y subcapa
    addIfVisible(static_cast<int>(HomeItemKind::ProDeskPc), 2, 1);
    addIfVisible(kHomePlacementChair, 2, 2);
    if (game.IsCharacterInHome()) {
        addIfVisible(kHomePlacementCharacter, 2, 2);
    }
    addIfVisible(kHomePlacementLaptop, 2, 3);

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
    if (roomOffsetX < 0 || roomOffsetX >= scratchWidth ||
        roomOffsetY < 0 || roomOffsetY >= scratchHeight) {
        return -1;
    }

    // EN: Test visible objects from front to back so the topmost opaque pixel wins
    // ES: Evalúa objetos visibles de adelante hacia atrás para que gane el píxel opaco frontal
    const std::vector<int> sortedKinds = GetSortedVisibleHomeObjects(game);
    const std::size_t pixelOffset =
        static_cast<std::size_t>((roomOffsetY * scratchWidth + roomOffsetX) * 4 + 3);
    const std::uint8_t* rawRgba = scratchOutlineCanvas_.GetRawRgbaData();

    for (auto it = sortedKinds.rbegin(); it != sortedKinds.rend(); ++it) {
        scratchOutlineCanvas_.Clear(ColorRGBA{0, 0, 0, 0});
        DrawSingleHomeObject(scratchOutlineCanvas_, 0, 0, game, *it);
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
                                        const int objectKind) const {
    if (objectKind < 0 || static_cast<std::size_t>(objectKind) >= kHomePlacementCount) {
        return;
    }

    const HomeObjectPlacement placement = game.GetHomePlacementByIndex(objectKind);
    const HomeFootprint footprint = GetHomeObjectFootprint(objectKind, placement.rotationStep);
    const PointInt centerPt = IsoFootprintToRoomCenter(placement.tileU, placement.tileV, footprint);
    const PointInt frontCornerPt = IsoFootprintToFrontCorner(placement.tileU, placement.tileV, footprint);
    const std::size_t frameIdx = static_cast<std::size_t>(placement.rotationStep & 3);

    if (objectKind == static_cast<int>(HomeItemKind::ProDeskPc)) {
        const PixelImage& img = homeDeskFrames_[frameIdx];
        if (img.IsValid()) {
            canvas.BlitImage(roomOriginX + centerPt.posX - img.imageWidth / 2,
                             roomOriginY + frontCornerPt.posY - img.imageHeight, img);
        } else if (game.IsHomeItemOwned(HomeItemKind::ProDeskPc)) {
            PixelSprites::DrawHomeFurnitureItem(canvas, roomOriginX, roomOriginY,
                                                HomeItemKind::ProDeskPc, game.GetAnimationClockSeconds());
        }
        return;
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
            const int laptopOffsetY = isOnDesk ? -10 : 4;
            canvas.BlitImage(roomOriginX + centerPt.posX - img.imageWidth / 2,
                             roomOriginY + centerPt.posY - img.imageHeight + laptopOffsetY, img);
        } else {
            PixelSprites::DrawStarterLaptop(canvas, roomOriginX, roomOriginY, game.GetAnimationClockSeconds());
        }
        return;
    }
    if (objectKind == kHomePlacementChair) {
        const PixelImage& img = homeChairFrames_[frameIdx];
        if (img.IsValid()) {
            canvas.BlitImage(roomOriginX + centerPt.posX - img.imageWidth / 2,
                             roomOriginY + centerPt.posY - img.imageHeight + 4, img);
        }
        return;
    }
    if (objectKind == kHomePlacementCharacter) {
        PixelSprites::DrawCustomCharacter(
            canvas,
            roomOriginX + centerPt.posX,
            roomOriginY + centerPt.posY + 2,
            game.GetActiveCharacterAppearance(),
            1,
            game.GetAnimationClockSeconds());
        return;
    }

    if (objectKind < static_cast<int>(kHomeItemCount)) {
        constexpr auto kDefaultPlacements = GetDefaultHomePlacements();
        const HomeObjectPlacement defaultPos = kDefaultPlacements[static_cast<std::size_t>(objectKind)];
        const PointInt defCenter = IsoFootprintToRoomCenter(defaultPos.tileU, defaultPos.tileV, footprint);
        PixelSprites::DrawHomeFurnitureItem(
            canvas,
            roomOriginX + (centerPt.posX - defCenter.posX),
            roomOriginY + (centerPt.posY - defCenter.posY),
            static_cast<HomeItemKind>(objectKind),
            game.GetAnimationClockSeconds());
    }
}

void GameRenderer::DrawSortedHomeObjects(PixelCanvas& canvas,
                                         const int roomOriginX,
                                         const int roomOriginY,
                                         const SupportGame& game,
                                         const int highlightedObjectKind) const {
    const std::vector<int> sortedKinds = GetSortedVisibleHomeObjects(game);
    for (const int objectKind : sortedKinds) {
        DrawSingleHomeObject(canvas, roomOriginX, roomOriginY, game, objectKind);
        // EN: Draw contour immediately after its object so foreground objects occlude hidden parts
        // ES: Dibuja el contorno justo tras el objeto para que objetos frontales oculten lo tapado
        if (objectKind == highlightedObjectKind) {
            DrawSelectedObjectContour(canvas, roomOriginX, roomOriginY, game, objectKind);
        }
    }
}

void GameRenderer::DrawSelectedObjectContour(PixelCanvas& canvas,
                                             const int roomOriginX,
                                             const int roomOriginY,
                                             const SupportGame& game,
                                             const int objectKind) const {
    if (objectKind < 0 || static_cast<std::size_t>(objectKind) >= kHomePlacementCount) {
        return;
    }

    // EN: Render only the selected object onto a transparent scratch buffer to extract its exact silhouette
    // ES: Renderiza solo el objeto seleccionado en un lienzo temporal para extraer su silueta exacta
    scratchOutlineCanvas_.Clear(ColorRGBA{0, 0, 0, 0});
    DrawSingleHomeObject(scratchOutlineCanvas_, 0, 0, game, objectKind);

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

    for (int pyY = 1; pyY < scratchHeight - 1; ++pyY) {
        for (int pyX = 1; pyX < scratchWidth - 1; ++pyX) {
            if (hasOpaqueAlpha(pyX, pyY)) {
                continue;
            }
            if (hasOpaqueAlpha(pyX - 1, pyY) || hasOpaqueAlpha(pyX + 1, pyY) ||
                hasOpaqueAlpha(pyX, pyY - 1) || hasOpaqueAlpha(pyX, pyY + 1)) {
                canvas.PutPixel(roomOriginX + pyX, roomOriginY + pyY, kThinWhiteContour);
            }
        }
    }
}

std::vector<UiHitBox> GameRenderer::Render(PixelCanvas& canvas,
                                           const SupportGame& game,
                                           const PointInt mouseCanvasPos) const {
    std::vector<UiHitBox> hitBoxes;

    if (game.GetScreenState() == GameScreenState::PressAnyKey) {
        RenderPressAnyKey(canvas, game, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::LanguageSelect) {
        RenderLanguageSelect(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::TitleScreen) {
        RenderTitleScreen(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::PlayerHome) {
        RenderPlayerHome(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::HomeShop) {
        RenderHomeShop(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::SaveSlots) {
        RenderSaveSlots(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::NewGameMenu) {
        RenderNewGameMenu(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::CreationMode) {
        RenderCreationMode(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::OptionsMenu) {
        RenderOptionsMenu(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::PcDesktop) {
        RenderPcDesktop(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::LoGClockIn) {
        RenderLoGClockIn(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::LoGDashboard) {
        RenderLoGDashboard(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::FreeModeSetup) {
        RenderFreeModeSetup(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::StoryMode) {
        RenderStoryMode(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    RenderShiftWorkspace(canvas, game, mouseCanvasPos, hitBoxes);

    if (game.GetActiveNavTab() == 0 || game.GetActiveNavTab() == 2) {
        RenderMetricsOverlay(canvas, game);
    }

    if (game.GetScreenState() == GameScreenState::Paused ||
        game.GetScreenState() == GameScreenState::ShiftSummary ||
        game.GetScreenState() == GameScreenState::WeeklySummary) {
        RenderModalOverlay(canvas, game, mouseCanvasPos, hitBoxes);
    }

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

    // EN: Centered blinking bilingual prompt before language selection
    // ES: Texto centrado parpadeante bilingüe antes de elegir idioma
    const bool pulseBright = std::fmod(game.GetAnimationClockSeconds(), 1.2F) < 0.75F;
    constexpr std::string_view kPromptText = "PRESS ANY KEY / PRESIONA CUALQUIER TECLA";
    const int textWidth = canvas.MeasureTextWidth(kPromptText, 1);
    const int textX = (kCanvasWidth - textWidth) / 2;
    const int textY = 258;
    if (pulseBright) {
        canvas.DrawText(textX + 1, textY + 1, kPromptText, ColorRGBA{15, 10, 34, 220}, 1);
        canvas.DrawText(textX, textY, kPromptText, ColorRGBA{250, 204, 21, 255}, 1);
    } else {
        canvas.DrawText(textX + 1, textY + 1, kPromptText, ColorRGBA{15, 10, 34, 180}, 1);
        canvas.DrawText(textX, textY, kPromptText, ColorRGBA{226, 232, 240, 215}, 1);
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

    // EN: Centered SuperSupport logo above the language buttons
    // ES: Logo centrado de SuperSupport arriba de los botones de idioma
    if (cleanLogoImage_.IsValid()) {
        const int logoX = (kCanvasWidth - cleanLogoImage_.imageWidth) / 2;
        canvas.BlitImage(logoX, 38, cleanLogoImage_);
    } else {
        PixelSprites::DrawSuperSupportLogo(canvas, kCanvasWidth / 2, 54,
                                           game.GetAnimationClockSeconds());
    }

    constexpr std::string_view kHeaderPrompt = "SELECT LANGUAGE / SELECCIONA TU IDIOMA";
    const int promptW = canvas.MeasureTextWidth(kHeaderPrompt, 1);
    const int promptX = (kCanvasWidth - promptW) / 2;
    canvas.DrawText(promptX + 1, 185, kHeaderPrompt, ColorRGBA{15, 10, 34, 220}, 1);
    canvas.DrawText(promptX, 184, kHeaderPrompt, ColorRGBA{250, 204, 21, 255}, 1);

    struct LanguageOption {
        std::string_view title;
        std::string_view subtitle;
        GameLanguage language;
    };
    static constexpr std::array<LanguageOption, 2> kLangOptions = {{
        {"ENGLISH", "Play in English",  GameLanguage::English},
        {"ESPAÑOL", "Jugar en Español", GameLanguage::Spanish}
    }};

    constexpr ColorRGBA kLogoCeleste{42, 164, 224, 255};
    constexpr ColorRGBA kLogoCelesteBorder{125, 211, 252, 255};
    constexpr ColorRGBA kHoverGray{71, 85, 105, 255};
    constexpr ColorRGBA kHoverGrayBorder{203, 213, 225, 255};
    constexpr int kBtnW = 196;
    constexpr int kBtnH = 38;
    constexpr int kBtnGap = 16;
    constexpr int kTotalW = 2 * kBtnW + kBtnGap;
    constexpr int kStartX = (kCanvasWidth - kTotalW) / 2;
    constexpr int kBtnY = 208;

    for (std::size_t idx = 0; idx < kLangOptions.size(); ++idx) {
        const LanguageOption& opt = kLangOptions[idx];
        const RectInt btnRect{kStartX + static_cast<int>(idx) * (kBtnW + kBtnGap), kBtnY, kBtnW, kBtnH};
        const bool isHovered = btnRect.Contains(mousePos.posX, mousePos.posY);

        canvas.FillRoundedRect(btnRect, isHovered ? kHoverGray : kLogoCeleste);
        canvas.DrawRoundedRect(btnRect, isHovered ? kHoverGrayBorder : kLogoCelesteBorder);

        constexpr int kLineHeight = 8;
        constexpr int kLineGap = 4;
        constexpr int kBlockHeight = kLineHeight * 2 + kLineGap;
        const int blockTopY = btnRect.posY + (btnRect.height - kBlockHeight) / 2;
        const int titleW = canvas.MeasureTextWidth(opt.title, 1);
        const int subW = canvas.MeasureTextWidth(opt.subtitle, 1);
        canvas.DrawText(btnRect.posX + (btnRect.width - titleW) / 2, blockTopY,
                        opt.title, ColorRGBA{255, 255, 255, 255}, 1);
        canvas.DrawText(btnRect.posX + (btnRect.width - subW) / 2, blockTopY + kLineHeight + kLineGap,
                        opt.subtitle, ColorRGBA{226, 232, 240, 255}, 1);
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
    constexpr int kMenuBaseY = 79;
    constexpr int kCollapsedW = 172;
    constexpr int kExpandedW = 256;
    constexpr int kBtnH = 34;
    constexpr int kBtnGap = 8;
    constexpr int kMenuTotalH = 5 * kBtnH + 4 * kBtnGap;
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

    // EN: Left-aligned menu options in logo sky-blue that expand and turn gray on hover
    // ES: Opciones de menú en celeste del logo que se expanden y se ponen grises al pasar el cursor
    struct TitleMenuOption {
        std::string_view spanishTitle;
        std::string_view englishTitle;
        std::string_view spanishSubtitle;
        std::string_view englishSubtitle;
        UiHitTargetKind targetKind;
    };
    static constexpr std::array<TitleMenuOption, 5> kMenuOptions = {{
        {"NUEVA PARTIDA",  "NEW GAME",       "Modo Libre o Modo Historia",   "Free Mode or Story Mode",      UiHitTargetKind::OpenNewGameMenu},
        {"CARGAR PARTIDA", "LOAD GAME",      "Elige entre tus snapshots",    "Choose from your snapshots",   UiHitTargetKind::OpenSaveSlots},
        {"MODO CREACIÓN",  "CREATION MODE",  "Mi Casa, Tienda y escenarios", "Home, Shop and scenarios",     UiHitTargetKind::OpenCreationMode},
        {"OPCIONES",       "OPTIONS",        "Audio y ajustes del sistema",  "Audio and system settings",    UiHitTargetKind::OpenOptionsMenu},
        {"SALIR",          "QUIT",           "Cerrar SuperSupport",          "Close SuperSupport",           UiHitTargetKind::QuitGameBtn}
    }};

    constexpr ColorRGBA kLogoCeleste{42, 164, 224, 255};
    constexpr ColorRGBA kLogoCelesteBorder{125, 211, 252, 255};
    constexpr ColorRGBA kHoverGray{71, 85, 105, 255};
    constexpr ColorRGBA kHoverGrayBorder{203, 213, 225, 255};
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

        canvas.FillRoundedRect(drawRect, isHovered ? kHoverGray : kLogoCeleste);
        canvas.DrawRoundedRect(drawRect, isHovered ? kHoverGrayBorder : kLogoCelesteBorder);

        constexpr int kCapHeight = 8;
        constexpr int kSubGap = 3;
        const int titleW = canvas.MeasureTextWidth(titleText, 1);
        const int titleX = drawRect.posX + (drawRect.width - titleW) / 2;
        if (isHovered) {
            constexpr int kHoverBlockH = kCapHeight * 2 + kSubGap;
            const int blockTopY = drawRect.posY + (drawRect.height - kHoverBlockH) / 2;
            const int subW = canvas.MeasureTextWidth(subText, 1);
            const int subX = drawRect.posX + (drawRect.width - subW) / 2;
            canvas.DrawText(titleX, blockTopY, titleText,
                            ColorRGBA{255, 255, 255, 255}, 1);
            canvas.DrawText(subX, blockTopY + kCapHeight + kSubGap, subText,
                            ColorRGBA{226, 232, 240, 255}, 1);
        } else {
            const int singleLineY = drawRect.posY + (drawRect.height - kCapHeight) / 2;
            canvas.DrawText(titleX, singleLineY, titleText,
                            ColorRGBA{255, 255, 255, 255}, 1);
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
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 46}, kNavySidebar);
    canvas.FillRect(RectInt{0, 46, kCanvasWidth, 2}, kActiveBlue);
    canvas.DrawText(20, 10,
                    PickLangText(lang, "MODO LIBRE - CREA TU PERSONAJE Y REGLAS", "FREE MODE - CREATE CHARACTER & RULES"),
                    ColorRGBA{248, 250, 252, 255}, 1);
    canvas.DrawText(20, 26,
                    PickLangText(lang, "Personaliza tu agente, servicio y parámetros de la partida.",
                                 "Customize your agent, service vertical and match parameters."),
                    ColorRGBA{148, 163, 184, 255}, 1);

    const RectInt backBtn{kCanvasWidth - 84, 12, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, ColorRGBA{148, 163, 184, 255});
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7,
                    PickLangText(lang, "< Volver", "< Back"), ColorRGBA{248, 250, 252, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackToTitle, 0});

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
        canvas, previewBox.posX + 33, previewBox.posY + 74,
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
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 50}, kNavySidebar);
    canvas.FillRect(RectInt{0, 50, kCanvasWidth, 2}, kYellowWidget);
    canvas.DrawText(24, 12, PickLangText(lang, "MODO HISTORIA - ELIGE TU PERSONAJE", "STORY MODE - CHOOSE YOUR CHARACTER"),
                    kYellowWidget, 1);
    canvas.DrawText(24, 28,
                    PickLangText(lang, "Cada protagonista tiene su propia historia y motivación para trabajar.",
                                 "Each protagonist has their own backstory and motivation to work."),
                    ColorRGBA{203, 213, 225, 255}, 1);

    const RectInt backBtn{kCanvasWidth - 88, 14, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, ColorRGBA{148, 163, 184, 255});
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7,
                    PickLangText(lang, "< Volver", "< Back"), ColorRGBA{248, 250, 252, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackToTitle, 0});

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

void GameRenderer::RenderPlayerHome(PixelCanvas& canvas, const SupportGame& game,
                                    const PointInt mousePos,
                                    std::vector<UiHitBox>& hitBoxes) const {
    const GameLanguage lang = game.GetLanguage();
    canvas.Clear(kChatBg);

    // EN: Top header bar for Mi Casa (view house & interact with objects)
    // ES: Barra superior de Mi Casa (ver habitación e interactuar con objetos)
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, kYellowWidget);
    canvas.DrawText(20, 10, PickLangText(lang, "MI CASA - HABITACIÓN", "MY HOME - ROOM"), kYellowWidget, 1);
    canvas.DrawText(20, 25,
                    PickLangText(lang, "Haz clic en los objetos de tu casa para interactuar.",
                                 "Click objects in your room to interact."),
                    kSkyPillBg, 1);

    const RectInt saveNowBtn{kCanvasWidth - 360, 11, 64, 22};
    canvas.FillRoundedRect(saveNowBtn, saveNowBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{94, 184, 94, 255} : kGreenOnline);
    canvas.DrawRoundedRect(saveNowBtn, ColorRGBA{134, 239, 172, 255});
    const std::string_view saveNowLabel = PickLangText(lang, "GUARDAR", "SAVE");
    const int saveNowW = canvas.MeasureTextWidth(saveNowLabel, 1);
    canvas.DrawText(saveNowBtn.posX + (saveNowBtn.width - saveNowW) / 2, saveNowBtn.posY + 7,
                    saveNowLabel, ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{saveNowBtn, UiHitTargetKind::QuickSaveSnapshot, 0});

    const RectInt savesBtn{kCanvasWidth - 288, 11, 74, 22};
    canvas.FillRoundedRect(savesBtn, savesBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{88, 66, 148, 255} : ColorRGBA{58, 42, 108, 255});
    canvas.DrawRoundedRect(savesBtn, ColorRGBA{196, 181, 253, 255});
    canvas.DrawText(savesBtn.posX + 10, savesBtn.posY + 7,
                    PickLangText(lang, "PARTIDAS", "SAVES"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{savesBtn, UiHitTargetKind::OpenSaveSlots, 0});

    const RectInt openShopBtn{kCanvasWidth - 206, 11, 108, 22};
    canvas.FillRoundedRect(openShopBtn, openShopBtn.Contains(mousePos.posX, mousePos.posY) ? kAmberWarning : ColorRGBA{186, 112, 34, 255});
    canvas.DrawRoundedRect(openShopBtn, kYellowWidget);
    canvas.DrawText(openShopBtn.posX + 10, openShopBtn.posY + 7,
                    std::string(PickLangText(lang, "TIENDA ($", "SHOP ($")) + std::to_string(game.GetPlayerMoney()) + ")",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{openShopBtn, UiHitTargetKind::OpenHomeShop, 0});

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7,
                    PickLangText(lang, "< Volver", "< Back"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackFromHome, 0});

    // EN: Left panel - Isometric room with interactive object hitboxes
    // ES: Panel izquierdo - Habitación isométrica con zonas interactivas por objeto
    const RectInt roomPanel{16, 54, 304, 294};
    DrawCozyWoodFrame(canvas, roomPanel, kPanelWhite);
    const int roomOriginX = roomPanel.posX + 12;
    const int roomOriginY = roomPanel.posY + 8;
    if (roomEmptyImage_.IsValid()) {
        canvas.BlitImage(roomOriginX, roomOriginY, roomEmptyImage_);
    }
    PixelSprites::DrawRoomFloorOverlay(canvas, roomOriginX, roomOriginY, game.GetEquippedFloor());

    const bool editMode = game.IsHomeEditMode();
    const int heldObject = game.GetSelectedEditObject();
    if (editMode) {
        // EN: Render strict 9x9 isometric tile grid on the floor beneath objects and highlight active tile
        // ES: Renderiza la cuadrícula isométrica 9x9 sobre el suelo bajo los objetos y resalta la celda activa
        auto isoVertex = [&](const int edgeU, const int edgeV) -> PointInt {
            const PointInt offset = IsoGridEdgeToRoomOffset(
                static_cast<double>(edgeU), static_cast<double>(edgeV));
            return PointInt{roomOriginX + offset.posX, roomOriginY + offset.posY};
        };
        for (int lineIdx = 0; lineIdx <= kHomeGridTiles; ++lineIdx) {
            const PointInt uStart = isoVertex(lineIdx, 0);
            const PointInt uEnd = isoVertex(lineIdx, kHomeGridTiles);
            canvas.DrawLine(uStart.posX, uStart.posY, uEnd.posX, uEnd.posY, ColorRGBA{56, 189, 248, 95});
            const PointInt vStart = isoVertex(0, lineIdx);
            const PointInt vEnd = isoVertex(kHomeGridTiles, lineIdx);
            canvas.DrawLine(vStart.posX, vStart.posY, vEnd.posX, vEnd.posY, ColorRGBA{56, 189, 248, 95});
        }
        if (heldObject >= 0) {
            // EN: Highlight the full multi-tile footprint occupied by the held object
            // ES: Resalta toda la huella de baldosas que ocupa el objeto seleccionado
            const HomeObjectPlacement heldPos = game.GetHomePlacementByIndex(heldObject);
            const HomeFootprint heldFoot = GetHomeObjectFootprint(heldObject, heldPos.rotationStep);
            const PointInt pTop = isoVertex(heldPos.tileU, heldPos.tileV);
            const PointInt pRight = isoVertex(heldPos.tileU + heldFoot.spanU, heldPos.tileV);
            const PointInt pBot = isoVertex(heldPos.tileU + heldFoot.spanU, heldPos.tileV + heldFoot.spanV);
            const PointInt pLeft = isoVertex(heldPos.tileU, heldPos.tileV + heldFoot.spanV);
            canvas.DrawLine(pTop.posX, pTop.posY, pRight.posX, pRight.posY, kYellowWidget);
            canvas.DrawLine(pRight.posX, pRight.posY, pBot.posX, pBot.posY, kYellowWidget);
            canvas.DrawLine(pBot.posX, pBot.posY, pLeft.posX, pLeft.posY, kYellowWidget);
            canvas.DrawLine(pLeft.posX, pLeft.posY, pTop.posX, pTop.posY, kYellowWidget);
        } else if (roomPanel.Contains(mousePos.posX, mousePos.posY)) {
            const PointInt hoveredTile = RoomOffsetToIsoTile(
                mousePos.posX - roomOriginX, mousePos.posY - roomOriginY);
            const PointInt pTop = isoVertex(hoveredTile.posX, hoveredTile.posY);
            const PointInt pRight = isoVertex(hoveredTile.posX + 1, hoveredTile.posY);
            const PointInt pBot = isoVertex(hoveredTile.posX + 1, hoveredTile.posY + 1);
            const PointInt pLeft = isoVertex(hoveredTile.posX, hoveredTile.posY + 1);
            const ColorRGBA tileHighlight{125, 211, 252, 220};
            canvas.DrawLine(pTop.posX, pTop.posY, pRight.posX, pRight.posY, tileHighlight);
            canvas.DrawLine(pRight.posX, pRight.posY, pBot.posX, pBot.posY, tileHighlight);
            canvas.DrawLine(pBot.posX, pBot.posY, pLeft.posX, pLeft.posY, tileHighlight);
            canvas.DrawLine(pLeft.posX, pLeft.posY, pTop.posX, pTop.posY, tileHighlight);
        }
    }

    // EN: Draw all room objects sorted back-to-front by layer and isometric depth for proper occlusion
    // ES: Dibuja todos los objetos ordenados por capa y profundidad isométrica para ocultación correcta
    DrawSortedHomeObjects(canvas, roomOriginX, roomOriginY, game, editMode ? heldObject : -1);

    if (editMode && heldObject >= 0) {
        // EN: Render base anchor dot at footprint center and Painter's Algorithm depth readout
        // ES: Muestra el punto ancla en el centro de la huella y su profundidad
        const HomeObjectPlacement heldPos = game.GetHomePlacementByIndex(heldObject);
        const HomeFootprint heldFoot = GetHomeObjectFootprint(heldObject, heldPos.rotationStep);
        const PointInt anchorPt = IsoFootprintToRoomCenter(heldPos.tileU, heldPos.tileV, heldFoot);
        canvas.FillCircle(roomOriginX + anchorPt.posX, roomOriginY + anchorPt.posY, 3, ColorRGBA{15, 23, 42, 220});
        canvas.FillCircle(roomOriginX + anchorPt.posX, roomOriginY + anchorPt.posY, 2, kYellowWidget);

        std::string depthLabel = "Celda (" + std::to_string(heldPos.tileU) + "," +
                                 std::to_string(heldPos.tileV) + ") " +
                                 std::to_string(heldFoot.spanU) + "x" +
                                 std::to_string(heldFoot.spanV);
        if (heldPos.layerOffset != 0) {
            depthLabel += (heldPos.layerOffset > 0 ? " +" : " ") + std::to_string(heldPos.layerOffset);
        }
        const RectInt depthBadge{roomPanel.posX + 10, roomPanel.posY + 10, 168, 18};
        canvas.FillRoundedRect(depthBadge, ColorRGBA{15, 23, 42, 215});
        canvas.DrawRoundedRect(depthBadge, kYellowWidget);
        canvas.DrawText(depthBadge.posX + 6, depthBadge.posY + 5, depthLabel, kYellowWidget, 1);
    }

    // EN: Direct spatial hitboxes ordered back-to-front so frontmost visible objects win clicks
    // ES: Zonas clicables espaciales ordenadas de atrás hacia adelante para priorizar el frente
    if (editMode && heldObject >= 0) {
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

    // EN: Right panel - Interactive Objects in Your House & Home Edit Mode toggle
    // ES: Panel derecho - Objetos en Tu Casa y botón de Modo Edición de Casa
    const RectInt objPanel{332, 54, 292, 294};
    DrawCozyWoodFrame(canvas, objPanel, kPanelWhite);
    canvas.DrawText(objPanel.posX + 14, objPanel.posY + 12,
                    editMode ? PickLangText(lang, "EDITANDO CASA", "EDITING HOME")
                             : PickLangText(lang, "OBJETOS EN TU CASA", "OBJECTS IN HOME"),
                    editMode ? kActiveBlue : kTextDark, 1);

    const RectInt editBtn{objPanel.posX + 148, objPanel.posY + 7, 68, 18};
    canvas.FillRoundedRect(editBtn, editMode ? kGreenOnline : kActiveBlue);
    canvas.DrawText(editBtn.posX + (editMode ? 18 : 14), editBtn.posY + 5,
                    editMode ? PickLangText(lang, "LISTO", "DONE")
                             : PickLangText(lang, "EDITAR", "EDIT"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{editBtn, UiHitTargetKind::ToggleHomeEditBtn, 0});

    const RectInt resetBtn{objPanel.posX + 220, objPanel.posY + 7, 60, 18};
    canvas.FillRoundedRect(resetBtn, resetBtn.Contains(mousePos.posX, mousePos.posY) ? kAmberWarning : kChatBg);
    canvas.DrawRoundedRect(resetBtn, kBorderGray);
    canvas.DrawText(resetBtn.posX + 6, resetBtn.posY + 5, "Reset", kTextDark, 1);
    hitBoxes.push_back(UiHitBox{resetBtn, UiHitTargetKind::ResetHomeLayoutBtn, 0});

    int listY = objPanel.posY + 30;
    const RectInt laptopBtn{objPanel.posX + 12, listY, objPanel.width - 24, 32};
    const bool laptopHover = laptopBtn.Contains(mousePos.posX, mousePos.posY);
    const bool laptopSelected = (editMode && heldObject == kHomePlacementLaptop);
    canvas.FillRoundedRect(laptopBtn, laptopSelected ? kAmberWarning : (laptopHover ? kActiveBlueHover : kActiveBlue));
    canvas.DrawRoundedRect(laptopBtn, kYellowWidget);
    canvas.DrawText(laptopBtn.posX + 10, laptopBtn.posY + 6,
                    game.IsHomeItemOwned(HomeItemKind::ProDeskPc)
                        ? PickLangText(lang, "Laptop Pro", "Pro Laptop")
                        : PickLangText(lang, "Laptop de Trabajo", "Work Laptop"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(laptopBtn.posX + 10, laptopBtn.posY + 18,
                    editMode ? PickLangText(lang, "Clic para mover Laptop", "Click to move Laptop")
                             : PickLangText(lang, "Abrir escritorio del PC", "Open PC Desktop"),
                    ColorRGBA{219, 234, 254, 255}, 1);
    hitBoxes.push_back(UiHitBox{laptopBtn, UiHitTargetKind::HomeInteractObject, kHomePlacementLaptop});
    listY += 36;

    if (editMode) {
        const RectInt deskBtn{objPanel.posX + 12, listY, 84, 24};
        const bool deskSel = (heldObject == static_cast<int>(HomeItemKind::ProDeskPc));
        canvas.FillRoundedRect(deskBtn, deskSel ? kAmberWarning : (deskBtn.Contains(mousePos.posX, mousePos.posY) ? kSkyPillBg : kChatBg));
        canvas.DrawRoundedRect(deskBtn, kBorderGray);
        canvas.DrawText(deskBtn.posX + 8, deskBtn.posY + 8, PickLangText(lang, "Escritorio", "Desk"), kTextDark, 1);
        hitBoxes.push_back(UiHitBox{deskBtn, UiHitTargetKind::HomeInteractObject, static_cast<int>(HomeItemKind::ProDeskPc)});

        const RectInt chairBtn{deskBtn.posX + deskBtn.width + 6, listY, 84, 24};
        const bool chairSel = (heldObject == kHomePlacementChair);
        canvas.FillRoundedRect(chairBtn, chairSel ? kAmberWarning : (chairBtn.Contains(mousePos.posX, mousePos.posY) ? kSkyPillBg : kChatBg));
        canvas.DrawRoundedRect(chairBtn, kBorderGray);
        canvas.DrawText(chairBtn.posX + 24, chairBtn.posY + 8, PickLangText(lang, "Silla", "Chair"), kTextDark, 1);
        hitBoxes.push_back(UiHitBox{chairBtn, UiHitTargetKind::HomeInteractObject, kHomePlacementChair});

        const RectInt rotateBtn{chairBtn.posX + chairBtn.width + 6, listY, 88, 24};
        canvas.FillRoundedRect(rotateBtn, rotateBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kActiveBlue);
        canvas.DrawRoundedRect(rotateBtn, kYellowWidget);
        canvas.DrawText(rotateBtn.posX + 12, rotateBtn.posY + 8, PickLangText(lang, "Rotar [R]", "Rotate [R]"),
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{rotateBtn, UiHitTargetKind::RotateHeldHomeObject, 0});
        listY += 28;

        const RectInt backLayerBtn{objPanel.posX + 12, listY, 131, 22};
        canvas.FillRoundedRect(backLayerBtn, backLayerBtn.Contains(mousePos.posX, mousePos.posY) ? kSkyPillBg : kChatBg);
        canvas.DrawRoundedRect(backLayerBtn, kBorderGray);
        canvas.DrawText(backLayerBtn.posX + 26, backLayerBtn.posY + 7, PickLangText(lang, "Atrás [Q]", "Back [Q]"), kTextDark, 1);
        hitBoxes.push_back(UiHitBox{backLayerBtn, UiHitTargetKind::SendHomeObjectBackward, 0});

        const RectInt fwdLayerBtn{backLayerBtn.posX + backLayerBtn.width + 6, listY, 131, 22};
        canvas.FillRoundedRect(fwdLayerBtn, fwdLayerBtn.Contains(mousePos.posX, mousePos.posY) ? kSkyPillBg : kChatBg);
        canvas.DrawRoundedRect(fwdLayerBtn, kBorderGray);
        canvas.DrawText(fwdLayerBtn.posX + 20, fwdLayerBtn.posY + 7, PickLangText(lang, "Adelante [E]", "Forward [E]"), kTextDark, 1);
        hitBoxes.push_back(UiHitBox{fwdLayerBtn, UiHitTargetKind::BringHomeObjectForward, 0});
        listY += 26;
    }

    const auto catalog = GetHomeCatalog();
    for (const HomeCatalogItem& item : catalog) {
        if (item.itemKind == HomeItemKind::ProDeskPc || !game.IsHomeItemOwned(item.itemKind)) {
            continue;
        }
        const RectInt objBtn{objPanel.posX + 12, listY, objPanel.width - 24, 28};
        const bool isHovered = objBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(objBtn, isHovered ? kSkyPillBg : kChatBg);
        canvas.DrawRoundedRect(objBtn, isHovered ? kActiveBlue : kBorderGray);
        canvas.DrawText(objBtn.posX + 10, objBtn.posY + 10, item.itemTitle, kTextDark, 1);
        canvas.DrawText(objBtn.posX + objBtn.width - 78, objBtn.posY + 10,
                        PickLangText(lang, "Interactuar", "Interact"), kActiveBlue, 1);
        hitBoxes.push_back(UiHitBox{objBtn, UiHitTargetKind::HomeInteractObject,
                                    static_cast<int>(item.itemKind)});
        listY += 32;
    }

    const RectInt noteBox{objPanel.posX + 12, objPanel.posY + objPanel.height - 54,
                          objPanel.width - 24, 42};
    canvas.FillRoundedRect(noteBox, kSkyPillBg);
    canvas.DrawRoundedRect(noteBox, kSkyPillBorder);
    canvas.DrawWrappedText(noteBox.posX + 8, noteBox.posY + 7, noteBox.width - 16,
                           game.GetHomeInteractionNote(), kTextDark, 2);
}

void GameRenderer::RenderHomeShop(PixelCanvas& canvas, const SupportGame& game,
                                  const PointInt mousePos,
                                  std::vector<UiHitBox>& hitBoxes) const {
    const GameLanguage lang = game.GetLanguage();
    canvas.Clear(kChatBg);

    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, kYellowWidget);
    canvas.DrawText(20, 10, PickLangText(lang, "TIENDA DEL HOGAR", "HOME DECOR SHOP"), kYellowWidget, 1);
    canvas.DrawText(20, 25,
                    PickLangText(lang, "Compra muebles y pisos con el dinero ganado en soporte.",
                                 "Buy furniture and floors with your support earnings."),
                    kSkyPillBg, 1);

    const std::string moneyText =
        std::string(PickLangText(lang, "SALDO: $", "BAL: $")) + std::to_string(game.GetPlayerMoney());
    canvas.FillRoundedRect(RectInt{kCanvasWidth - 196, 11, 98, 22}, kGreenOnline);
    canvas.DrawText(kCanvasWidth - 188, 18, moneyText, ColorRGBA{255, 255, 255, 255}, 1);

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7,
                    PickLangText(lang, "< Volver", "< Back"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackFromHome, 0});

    // EN: Left panel - Live room preview showing purchased items & floor
    // ES: Panel izquierdo - Vista previa en vivo de la habitación
    const RectInt roomPanel{16, 54, 304, 294};
    DrawCozyWoodFrame(canvas, roomPanel, kPanelWhite);
    const int roomOriginX = roomPanel.posX + 12;
    const int roomOriginY = roomPanel.posY + 8;
    if (roomEmptyImage_.IsValid()) {
        canvas.BlitImage(roomOriginX, roomOriginY, roomEmptyImage_);
    }
    PixelSprites::DrawRoomFloorOverlay(canvas, roomOriginX, roomOriginY, game.GetEquippedFloor());

    DrawSortedHomeObjects(canvas, roomOriginX, roomOriginY, game, -1);

    // EN: Right panel - Shop Catalog with Muebles / Pisos tabs
    // ES: Panel derecho - Catálogo de Tienda con pestañas Muebles / Pisos
    const RectInt shopPanel{332, 54, 292, 294};
    DrawCozyWoodFrame(canvas, shopPanel, kPanelWhite);

    const RectInt mueblesTab{shopPanel.posX + 12, shopPanel.posY + 8, 130, 18};
    const RectInt pisosTab{shopPanel.posX + 150, shopPanel.posY + 8, 130, 18};
    const bool onFloorsTab = (game.GetHomeShopTab() == 1);

    canvas.FillRoundedRect(mueblesTab, !onFloorsTab ? kActiveBlue : kChatBg);
    canvas.DrawRoundedRect(mueblesTab, !onFloorsTab ? kActiveBlue : kBorderGray);
    canvas.DrawText(mueblesTab.posX + 38, mueblesTab.posY + 5,
                    PickLangText(lang, "MUEBLES", "FURNITURE"),
                    !onFloorsTab ? ColorRGBA{255, 255, 255, 255} : kTextDark, 1);
    hitBoxes.push_back(UiHitBox{mueblesTab, UiHitTargetKind::HomeSelectShopTab, 0});

    canvas.FillRoundedRect(pisosTab, onFloorsTab ? kActiveBlue : kChatBg);
    canvas.DrawRoundedRect(pisosTab, onFloorsTab ? kActiveBlue : kBorderGray);
    canvas.DrawText(pisosTab.posX + 46, pisosTab.posY + 5,
                    PickLangText(lang, "PISOS", "FLOORS"),
                    onFloorsTab ? ColorRGBA{255, 255, 255, 255} : kTextDark, 1);
    hitBoxes.push_back(UiHitBox{pisosTab, UiHitTargetKind::HomeSelectShopTab, 1});

    if (!onFloorsTab) {
        const auto catalog = GetHomeCatalog();
        for (std::size_t idx = 0; idx < catalog.size(); ++idx) {
            const HomeCatalogItem& item = catalog[idx];
            const int cardY = shopPanel.posY + 32 + static_cast<int>(idx) * 42;
            const RectInt itemRect{shopPanel.posX + 12, cardY, shopPanel.width - 24, 36};
            const bool isOwned = game.IsHomeItemOwned(item.itemKind);
            const bool canAfford = game.GetPlayerMoney() >= item.priceDollars;
            const bool isHovered = itemRect.Contains(mousePos.posX, mousePos.posY);

            canvas.FillRoundedRect(itemRect, isOwned
                ? ColorRGBA{220, 244, 218, 255}
                : (isHovered ? kSkyPillBg : kChatBg));
            canvas.DrawRoundedRect(itemRect, isOwned ? kGreenOnline : kBorderGray);

            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 7, item.itemTitle, kTextDark, 1);
            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 20, item.description, kTextMuted, 1);

            const RectInt buyBadge{itemRect.posX + itemRect.width - 66, itemRect.posY + 8, 58, 20};
            if (isOwned) {
                canvas.FillRoundedRect(buyBadge, kGreenOnline);
                canvas.DrawText(buyBadge.posX + 8, buyBadge.posY + 6,
                                PickLangText(lang, "EN CASA", "OWNED"),
                                ColorRGBA{255, 255, 255, 255}, 1);
            } else {
                canvas.FillRoundedRect(buyBadge, canAfford ? kActiveBlue : kTextMuted);
                canvas.DrawText(buyBadge.posX + 12, buyBadge.posY + 6,
                                "$" + std::to_string(item.priceDollars),
                                ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{itemRect, UiHitTargetKind::BuyHomeItem,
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
            const bool canAfford = game.GetPlayerMoney() >= floorItem.priceDollars;
            const bool isHovered = itemRect.Contains(mousePos.posX, mousePos.posY);

            canvas.FillRoundedRect(itemRect, isEquipped
                ? ColorRGBA{220, 244, 218, 255}
                : (isHovered ? kSkyPillBg : kChatBg));
            canvas.DrawRoundedRect(itemRect, isEquipped ? kGreenOnline : kBorderGray);

            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 7, floorItem.floorTitle, kTextDark, 1);
            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 20, floorItem.description, kTextMuted, 1);

            const RectInt badge{itemRect.posX + itemRect.width - 66, itemRect.posY + 8, 58, 20};
            if (isEquipped) {
                canvas.FillRoundedRect(badge, kGreenOnline);
                canvas.DrawText(badge.posX + 10, badge.posY + 6,
                                PickLangText(lang, "EN USO", "EQUIPPED"),
                                ColorRGBA{255, 255, 255, 255}, 1);
            } else if (isOwned) {
                canvas.FillRoundedRect(badge, kAmberWarning);
                canvas.DrawText(badge.posX + 10, badge.posY + 6,
                                PickLangText(lang, "EQUIPAR", "EQUIP"),
                                ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{itemRect, UiHitTargetKind::BuyOrEquipFloor,
                                            static_cast<int>(floorItem.floorStyle)});
            } else {
                canvas.FillRoundedRect(badge, canAfford ? kActiveBlue : kTextMuted);
                canvas.DrawText(badge.posX + 12, badge.posY + 6,
                                "$" + std::to_string(floorItem.priceDollars),
                                ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{itemRect, UiHitTargetKind::BuyOrEquipFloor,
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
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, ColorRGBA{167, 139, 250, 255});
    canvas.DrawText(20, 10,
                    isLoadMenu
                        ? PickLangText(lang, "CARGAR PARTIDA", "LOAD GAME")
                        : PickLangText(lang, "GUARDAR / CARGAR PARTIDA", "SAVE / LOAD GAME"),
                    ColorRGBA{221, 214, 254, 255}, 1);
    canvas.DrawText(20, 25,
                    isLoadMenu
                        ? PickLangText(lang, "Elige una partida guardada para continuar.",
                                       "Choose a saved game to continue.")
                        : (std::string(PickLangText(lang, "Ranura activa #", "Active slot #")) +
                           std::to_string(game.GetActiveSaveSlot() + 1) +
                           std::string(PickLangText(lang, " | Guarda tu progreso en una ranura.",
                                                    " | Save your progress into a slot."))),
                    kSkyPillBg, 1);

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7,
                    PickLangText(lang, "< Volver", "< Back"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackFromHome, 0});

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
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, kActiveBlue);
    canvas.DrawText(20, 10, PickLangText(lang, "NUEVA PARTIDA - ELIGE TU MODO", "NEW GAME - CHOOSE YOUR MODE"),
                    ColorRGBA{248, 250, 252, 255}, 1);
    canvas.DrawText(20, 25,
                    std::string(PickLangText(lang, "Ranura activa #", "Active slot #")) +
                        std::to_string(game.GetActiveSaveSlot() + 1) +
                        std::string(PickLangText(lang, " | Selecciona Modo Libre o Modo Historia.",
                                                 " | Select Free Mode or Story Mode.")),
                    kSkyPillBg, 1);

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7,
                    PickLangText(lang, "< Volver", "< Back"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackToTitle, 0});

    const RectInt freeCard{44, 86, 260, 184};
    const bool freeHover = freeCard.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(freeCard, freeHover ? ColorRGBA{30, 58, 138, 240} : ColorRGBA{22, 32, 56, 235});
    canvas.DrawRoundedRect(freeCard, ColorRGBA{96, 165, 250, 255});
    canvas.DrawText(freeCard.posX + 68, freeCard.posY + 26,
                    PickLangText(lang, "MODO LIBRE", "FREE MODE"), ColorRGBA{255, 255, 255, 255}, 2);
    canvas.DrawText(freeCard.posX + 24, freeCard.posY + 64,
                    PickLangText(lang, "Crea tu propio agente,", "Create your own agent,"), kSkyPillBg, 1);
    canvas.DrawText(freeCard.posX + 24, freeCard.posY + 80,
                    PickLangText(lang, "elige servicio, demanda,", "choose service, demand,"), kSkyPillBg, 1);
    canvas.DrawText(freeCard.posX + 24, freeCard.posY + 96,
                    PickLangText(lang, "duración y días laborales.", "duration and work days."), kSkyPillBg, 1);
    const RectInt freeAction{freeCard.posX + 36, freeCard.posY + 132, 188, 32};
    canvas.FillRoundedRect(freeAction, freeHover ? kActiveBlueHover : kActiveBlue);
    canvas.DrawText(freeAction.posX + 38, freeAction.posY + 11,
                    PickLangText(lang, "Iniciar Modo Libre", "Start Free Mode"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{freeCard, UiHitTargetKind::TitleOpenFreeMode, 0});

    const RectInt storyCard{336, 86, 260, 184};
    const bool storyHover = storyCard.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(storyCard, storyHover ? ColorRGBA{118, 76, 48, 240} : ColorRGBA{34, 28, 48, 235});
    canvas.DrawRoundedRect(storyCard, kYellowWidget);
    canvas.DrawText(storyCard.posX + 54, storyCard.posY + 26,
                    PickLangText(lang, "MODO HISTORIA", "STORY MODE"), kYellowWidget, 2);
    canvas.DrawText(storyCard.posX + 24, storyCard.posY + 64,
                    PickLangText(lang, "Elige entre Laura ($200),", "Choose Laura ($200),"), ColorRGBA{248, 236, 204, 255}, 1);
    canvas.DrawText(storyCard.posX + 24, storyCard.posY + 80,
                    PickLangText(lang, "Kevin ($150) o Sergi ($1000)", "Kevin ($150) or Sergi ($1000)"), ColorRGBA{248, 236, 204, 255}, 1);
    canvas.DrawText(storyCard.posX + 24, storyCard.posY + 96,
                    PickLangText(lang, "y progresa día a día.", "and progress day by day."), ColorRGBA{248, 236, 204, 255}, 1);
    const RectInt storyAction{storyCard.posX + 36, storyCard.posY + 132, 188, 32};
    canvas.FillRoundedRect(storyAction, storyHover ? kAmberWarning : ColorRGBA{186, 112, 34, 255});
    canvas.DrawText(storyAction.posX + 32, storyAction.posY + 11,
                    PickLangText(lang, "Iniciar Modo Historia", "Start Story Mode"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{storyCard, UiHitTargetKind::TitleOpenStoryMode, 0});
}

void GameRenderer::RenderCreationMode(PixelCanvas& canvas, const SupportGame& game,
                                      const PointInt mousePos,
                                      std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    const GameLanguage lang = game.GetLanguage();
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, kGreenOnline);
    canvas.DrawText(20, 10, PickLangText(lang, "MODO CREACIÓN - CASA Y ESCENARIOS", "CREATION MODE - HOME & SCENARIOS"),
                    ColorRGBA{220, 252, 231, 255}, 1);
    canvas.DrawText(20, 25,
                    PickLangText(lang, "Decora tu habitación o diseña un caso de soporte personalizado.",
                                 "Decorate your room or design a custom support case."),
                    kSkyPillBg, 1);

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7,
                    PickLangText(lang, "< Volver", "< Back"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackToTitle, 0});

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
    canvas.FillRoundedRect(goHomeBtn, goHomeBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{94, 184, 94, 255} : kGreenOnline);
    canvas.DrawText(goHomeBtn.posX + 64, goHomeBtn.posY + 13,
                    PickLangText(lang, "ABRIR MI CASA", "OPEN MY HOME"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{goHomeBtn, UiHitTargetKind::OpenPlayerHome, 0});

    const RectInt goShopBtn{homeCard.posX + 20, homeCard.posY + 182, 246, 36};
    canvas.FillRoundedRect(goShopBtn, goShopBtn.Contains(mousePos.posX, mousePos.posY) ? kAmberWarning : ColorRGBA{186, 112, 34, 255});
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
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, kYellowWidget);
    canvas.DrawText(20, 10, PickLangText(lang, "OPCIONES DEL SISTEMA", "SYSTEM OPTIONS"), kYellowWidget, 1);
    canvas.DrawText(20, 25,
                    PickLangText(lang, "Pantalla, Jugabilidad, Accesibilidad e Interfaz.",
                                 "Display, Gameplay, Accessibility & Interface."),
                    kSkyPillBg, 1);

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7,
                    PickLangText(lang, "< Volver", "< Back"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackToTitle, 0});

    // EN: 4 Categorized option tabs across the top of the settings container
    // ES: 4 pestañas de categorías de opciones arriba del contenedor de ajustes
    constexpr int kPanelX = 64;
    constexpr int kPanelW = 512;
    const int activeTab = game.GetOptionsTab();
    const std::array<std::string_view, 4> kTabTitles = {{
        PickLangText(lang, "Pantalla",      "Display"),
        PickLangText(lang, "Jugabilidad",   "Gameplay"),
        PickLangText(lang, "Accesibilidad", "Accessibility"),
        PickLangText(lang, "Interfaz",      "Interface")
    }};
    constexpr int kTabGap = 6;
    constexpr int kTabW = (kPanelW - 3 * kTabGap) / 4;
    for (int tabIdx = 0; tabIdx < 4; ++tabIdx) {
        const RectInt tabRect{kPanelX + tabIdx * (kTabW + kTabGap), 56, kTabW, 26};
        const bool isSelected = (activeTab == tabIdx);
        const bool isHovered = tabRect.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(tabRect, isSelected ? kActiveBlue
                                                   : (isHovered ? ColorRGBA{51, 65, 85, 255} : ColorRGBA{22, 32, 56, 255}));
        canvas.DrawRoundedRect(tabRect, isSelected ? kYellowWidget : ColorRGBA{71, 85, 105, 255});
        const std::string_view tabLabel = kTabTitles[static_cast<std::size_t>(tabIdx)];
        const int labelW = canvas.MeasureTextWidth(tabLabel, 1);
        canvas.DrawText(tabRect.posX + (tabRect.width - labelW) / 2, tabRect.posY + 9,
                        tabLabel, ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{tabRect, UiHitTargetKind::OptionsTabBtn, tabIdx});
    }

    const RectInt panelRect{kPanelX, 90, kPanelW, 232};
    canvas.FillRoundedRect(panelRect, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(panelRect, game.IsHighContrastUi() ? ColorRGBA{255, 255, 255, 255}
                                                              : ColorRGBA{71, 85, 105, 255});

    auto drawSettingRow = [&](const int rowIndex, const std::string_view labelText,
                              const std::string& valueText, const ColorRGBA btnColor,
                              const SystemOptionKind optionKind) {
        const int rowY = panelRect.posY + 16 + rowIndex * 48;
        const RectInt rowBox{panelRect.posX + 16, rowY, panelRect.width - 32, 36};
        canvas.FillRoundedRect(rowBox, ColorRGBA{15, 23, 42, 220});
        canvas.DrawRoundedRect(rowBox, ColorRGBA{51, 65, 85, 255});
        canvas.DrawText(rowBox.posX + 12, rowBox.posY + 14, labelText, ColorRGBA{248, 250, 252, 255}, 1);

        const RectInt valBtn{rowBox.posX + rowBox.width - 172, rowBox.posY + 5, 162, 26};
        const bool valHover = valBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(valBtn, valHover ? kActiveBlueHover : btnColor);
        canvas.DrawRoundedRect(valBtn, ColorRGBA{203, 213, 225, 180});
        const int valW = canvas.MeasureTextWidth(valueText, 1);
        canvas.DrawText(valBtn.posX + (valBtn.width - valW) / 2, valBtn.posY + 9,
                        valueText, ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{valBtn, UiHitTargetKind::CycleSystemOption, static_cast<int>(optionKind)});
    };

    if (activeTab == 0) {
        // EN: Display settings (Fullscreen, Window Scale, FPS)
        // ES: Ajustes de Pantalla (Pantalla Completa, Escala, FPS)
        const std::string fsVal = std::string(game.IsFullscreenEnabled()
            ? PickLangText(lang, "PANTALLA COMPLETA", "FULLSCREEN")
            : PickLangText(lang, "MODO VENTANA", "WINDOWED"));
        drawSettingRow(0, PickLangText(lang, "Modo de Pantalla:", "Screen Mode:"),
                       fsVal, game.IsFullscreenEnabled() ? kGreenOnline : kActiveBlue,
                       SystemOptionKind::FullscreenMode);

        const int scaleMult = game.GetWindowScaleMultiplier();
        const std::string scaleVal = std::to_string(scaleMult) + "x (" +
            std::to_string(kCanvasWidth * scaleMult) + "x" +
            std::to_string(kCanvasHeight * scaleMult) + ")";
        drawSettingRow(1, PickLangText(lang, "Escala de Ventana:", "Window Scale:"),
                       scaleVal, kActiveBlue, SystemOptionKind::WindowScale);

        const std::string fpsVal = std::to_string(game.GetTargetFps()) + " FPS";
        drawSettingRow(2, PickLangText(lang, "Límite de FPS:", "FPS Limit:"),
                       fpsVal, kActiveBlue, SystemOptionKind::TargetFps);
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

        const int aiRowY = panelRect.posY + 16 + 2 * 48;
        const RectInt aiBox{panelRect.posX + 16, aiRowY, panelRect.width - 32, 36};
        canvas.FillRoundedRect(aiBox, ColorRGBA{15, 23, 42, 220});
        canvas.DrawRoundedRect(aiBox, ColorRGBA{51, 65, 85, 255});
        canvas.DrawText(aiBox.posX + 12, aiBox.posY + 14,
                        PickLangText(lang, "Motor IA Local (Qwen2.5-0.5B):", "Local AI Engine (Qwen2.5-0.5B):"),
                        ColorRGBA{248, 250, 252, 255}, 1);
        canvas.DrawText(aiBox.posX + aiBox.width - 150, aiBox.posY + 14,
                        game.IsAiModelLoaded()
                            ? PickLangText(lang, "CARGADO (Offline)", "LOADED (Offline)")
                            : PickLangText(lang, "RESPALDO", "FALLBACK"),
                        game.IsAiModelLoaded() ? ColorRGBA{134, 239, 172, 255} : kAmberWarning, 1);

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

    const std::time_t rawNow = std::time(nullptr);
    std::tm localNow{};
    if (const std::tm* tmPtr = std::localtime(&rawNow); tmPtr != nullptr) {
        localNow = *tmPtr;
    }
    const bool blinkColon = (localNow.tm_sec % 2) == 0;
    const auto twoDigits = [](const int val) -> std::string {
        return (val < 10 ? "0" : "") + std::to_string(val);
    };
    const std::string liveTimeStr = twoDigits(localNow.tm_hour) + (blinkColon ? ":" : " ") + twoDigits(localNow.tm_min);
    const std::string liveDateStr = twoDigits(localNow.tm_mday) + "/" + twoDigits(localNow.tm_mon + 1);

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
                    clockedIn ? "[Abrir]" : "[Marca LoG]",
                    clockedIn ? kYellowWidget : ColorRGBA{226, 232, 240, 255}, 1);
    hitBoxes.push_back(UiHitBox{appIconRect, UiHitTargetKind::DesktopOpenSuperSupport, 0});

    // Decorative Sistema_Zita disk icon matching the retro OS style
    const RectInt zitaDisk{28, 174, 34, 28};
    canvas.FillRoundedRect(zitaDisk, ColorRGBA{203, 213, 225, 245});
    canvas.DrawRoundedRect(zitaDisk, ColorRGBA{51, 65, 85, 255});
    canvas.FillRect(RectInt{zitaDisk.posX + 6, zitaDisk.posY + 18, 22, 4}, ColorRGBA{71, 85, 105, 255});
    canvas.PutPixel(zitaDisk.posX + 26, zitaDisk.posY + 23, kGreenOnline);
    canvas.DrawText(16, 207, "Sistema_Zita", ColorRGBA{15, 23, 42, 220}, 1);
    canvas.DrawText(15, 206, "Sistema_Zita", ColorRGBA{255, 255, 255, 255}, 1);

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

    // EN: Frosted-glass Mac-style Bottom Floating Dock (Clock, Calendar, Notes, Calculator, Power)
    // ES: Dock flotante inferior estilo Mac translúcido (Reloj, Calendario, Notas, Calculadora, Apagar)
    constexpr int kDockW = 291;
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
    const std::array<DockAppItem, 3> kDockApps = {{
        {DesktopAppKind::Calendar,   "Cal",   ColorRGBA{56, 189, 248, 255}},
        {DesktopAppKind::Notes,      "Notas", ColorRGBA{250, 204, 21, 255}},
        {DesktopAppKind::Calculator, "Calc",  ColorRGBA{52, 211, 153, 255}}
    }};
    for (int idx = 0; idx < 3; ++idx) {
        const DockAppItem& item = kDockApps[static_cast<std::size_t>(idx)];
        const RectInt btn{dockX + 66 + idx * 52, dockY + 5, 46, 34};
        const bool isActive = (openApp == item.kind);
        const bool isHover = btn.Contains(mousePos.posX, mousePos.posY);
        const PixelImage& appIcon = dockAppIcons_[static_cast<std::size_t>(idx)];
        if (appIcon.IsValid()) {
            const int iconX = btn.posX + (btn.width - appIcon.imageWidth) / 2;
            const int iconY = btn.posY + (btn.height - appIcon.imageHeight) / 2 - (isHover ? 2 : 0);
            canvas.BlitImage(iconX, iconY, appIcon);
        } else {
            canvas.FillRoundedRect(RectInt{btn.posX + 11, btn.posY + 5, 24, 24}, item.accent);
        }
        if (isActive) {
            canvas.FillCircle(btn.posX + btn.width / 2, btn.posY + btn.height - 1, 1, kActiveBlue);
        }
        hitBoxes.push_back(UiHitBox{btn, UiHitTargetKind::DesktopOpenApp, static_cast<int>(item.kind)});
    }

    // Vertical divider before Power Off button
    canvas.FillRect(RectInt{dockX + 224, dockY + 8, 1, kDockH - 16}, ColorRGBA{148, 163, 184, 255});

    // Power Off button on the right side of the bottom dock
    const RectInt dockPowerBtn{dockX + 231, dockY + 5, 52, 34};
    const bool dockPowerHover = dockPowerBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(dockPowerBtn, dockPowerHover ? ColorRGBA{220, 38, 38, 255} : kRedDanger);
    canvas.DrawRoundedRect(dockPowerBtn, ColorRGBA{254, 202, 202, 255});
    canvas.DrawText(dockPowerBtn.posX + 10, dockPowerBtn.posY + 13, "Apagar",
                    ColorRGBA{255, 255, 255, 255}, 1);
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
        canvas.DrawText(evPanel.posX + 8, evPanel.posY + 8, "Eventos " + selDateStr, kTextDark, 1);

        const bool blink = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F;
        const RectInt evInput{evPanel.posX + 8, evPanel.posY + 24, 152, 20};
        canvas.FillRoundedRect(evInput, kChatBg);
        canvas.DrawRoundedRect(evInput, kActiveBlue);
        const std::string evDraftDisp = game.GetCalendarEventDraft().empty()
            ? (blink ? "|" : "Nuevo evento...")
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
    }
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

    // EN: Vertical navigation icons (Metrics, Active Chats, Archive)
    // ES: Íconos de navegación vertical (Métricas, Chats Activos, Archivo)
    for (int navIdx = 0; navIdx < 3; ++navIdx) {
        const RectInt navBtn{3, 38 + navIdx * 26, 22, 22};
        const bool isActive = (game.GetActiveNavTab() == navIdx);
        const bool isHovered = navBtn.Contains(mousePos.posX, mousePos.posY);

        if (isActive) {
            canvas.FillRoundedRect(navBtn, kActiveBlue);
        } else if (isHovered) {
            canvas.FillRoundedRect(navBtn, kNavyLight);
        }

        PixelSprites::DrawNavIcon10(
            canvas, navBtn.posX + 6, navBtn.posY + 6, navIdx,
            isActive ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{148, 163, 184, 255});

        hitBoxes.push_back(UiHitBox{navBtn, UiHitTargetKind::NavTab, navIdx});
    }

    // EN: House / Shop button in left sidebar
    // ES: Botón de Mi Casa / Tienda en la barra lateral izquierda
    const RectInt homeSideBtn{3, 38 + 3 * 26, 22, 22};
    canvas.FillRoundedRect(homeSideBtn,
                           homeSideBtn.Contains(mousePos.posX, mousePos.posY) ? kGreenOnline : kNavyLight);
    canvas.DrawText(homeSideBtn.posX + 8, homeSideBtn.posY + 7, "$", kYellowWidget, 1);
    hitBoxes.push_back(UiHitBox{homeSideBtn, UiHitTargetKind::OpenPlayerHome, 0});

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
        const bool isSelected = (static_cast<int>(idx) == game.GetSelectedTicketIndex());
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

        const std::string slaText = FormatClockMmSs(ticket.slaRemainingSeconds);
        canvas.FillRoundedRect(RectInt{queueX + 32, rowY + 30, 36, 11}, ringColor);
        canvas.DrawText(queueX + 35, rowY + 32, slaText, ColorRGBA{255, 255, 255, 255}, 1);

        if (ticket.unreadCount > 0) {
            canvas.FillCircle(queueX + kQueuePanelWidth - 10, rowY + 35, 3, kRedDanger);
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

    const std::string hudLeft = "D" + std::to_string(game.GetCurrentDayIndex()) + "/" +
        std::to_string(game.GetActiveWorkDays()) + " $" + std::to_string(game.GetPlayerMoney());
    canvas.DrawText(chatX + 6, 6, hudLeft, kTextDark, 1);

    // EN: Dynamic demand badge centered in HUD (pulses when Insane)
    // ES: Insignia de demanda dinámica centrada en el HUD (pulsa en Demencial)
    const DemandLevel demand = game.GetCurrentDemandLevel();
    const std::string demandStr = "DEM:" + std::string(GetDemandLabel(demand));
    const int demandWidth = canvas.MeasureTextWidth(demandStr) + 8;
    const int demandX = chatX + (kChatPanelWidth - demandWidth) / 2 - 8;
    const bool insanePulse = (demand == DemandLevel::Insane) &&
                             (std::fmod(game.GetAnimationClockSeconds(), 0.6F) < 0.3F);
    const ColorRGBA demandBg = insanePulse ? ColorRGBA{185, 28, 28, 255} : GetDemandColor(demand);
    canvas.FillRoundedRect(RectInt{demandX, 3, demandWidth, 13}, demandBg);
    canvas.DrawText(demandX + 4, 6, demandStr, ColorRGBA{255, 255, 255, 255}, 1);

    const std::string hudRight = "ASAT:" + std::to_string(game.GetCsatPercent()) + "% " +
        FormatClockMmSs(game.GetShiftRemainingSeconds());
    const int rightWidth = canvas.MeasureTextWidth(hudRight);
    canvas.DrawText(chatX + kChatPanelWidth - rightWidth - 6, 6, hudRight, kActiveBlue, 1);

    const GameLanguage lang = game.GetLanguage();
    const SupportTicket* ticketPtr = game.GetSelectedTicket();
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
}

void GameRenderer::RenderInspectorPanel(PixelCanvas& canvas, const SupportGame& game,
                                        const PointInt mousePos,
                                        std::vector<UiHitBox>& hitBoxes) const {
    const int inspX = kNavSidebarWidth + kQueuePanelWidth + kChatPanelWidth;
    canvas.FillRect(RectInt{inspX, 0, kInspectorPanelWidth, kCanvasHeight}, kPanelWhite);
    canvas.FillRect(RectInt{inspX, 0, 1, kCanvasHeight}, kBorderGray);

    const RectInt appCloseBtn{kCanvasWidth - 21, 7, 15, 17};
    DrawWindowCloseButton(canvas, appCloseBtn, mousePos);
    hitBoxes.push_back(UiHitBox{appCloseBtn, UiHitTargetKind::LogOutSupportBtn, 0});

    const GameLanguage lang = game.GetLanguage();
    const SupportTicket* ticketPtr = game.GetSelectedTicket();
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

    canvas.DrawText(inspX + 156, 59, "Tags", kTextMuted, 1);
    canvas.FillRoundedRect(RectInt{inspX + 156, 67, 56, 11}, ColorRGBA{241, 245, 249, 255});
    canvas.DrawText(inspX + 160, 69, TruncateLabel(ticket.primaryTag, 8), kTextDark, 1);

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
        const RectInt mapRect{inspX + 8, bodyY, kInspectorPanelWidth - 16, 152};
        PixelSprites::DrawCityMiniMap(canvas, mapRect, game.GetActiveVertical(),
                                      ticket, game.GetAnimationClockSeconds());

        const std::string_view gpsState = ticket.gpsDesynced
            ? PickLangText(lang, "GPS: DESINCRONIZADO (Corregir Pin)", "GPS: OUT OF SYNC (Fix Pin)")
            : PickLangText(lang, "GPS: SINCRONIZADO EN RUTA", "GPS: SYNCED ON ROUTE");
        canvas.DrawText(inspX + 8, bodyY + 160, gpsState,
                        ticket.gpsDesynced ? kRedDanger : kGreenOnline, 1);
        canvas.DrawText(inspX + 8, bodyY + 172,
                        std::string(PickLangText(lang, "Destino: ", "Destination: ")) + ticket.locationName,
                        kTextDark, 1);

        const RectInt fixPinBtn{inspX + 8, bodyY + 190, kInspectorPanelWidth - 16, 22};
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

void GameRenderer::RenderMetricsOverlay(PixelCanvas& canvas, const SupportGame& game) const {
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
    DrawCozyWoodFrame(canvas, modalRect, kPanelWhite);
    canvas.FillRect(RectInt{modalRect.posX + 2, modalRect.posY + 2, modalRect.width - 4, 26},
                    kNavySidebar);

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
    canvas.DrawText(modalRect.posX + 14, modalRect.posY + 10, headerText,
                    ColorRGBA{255, 255, 255, 255}, 1);

    if (isDaily || isWeekly) {
        const KpiMetrics& kpi = isWeekly ? game.GetWeeklyKpi() : game.GetDailyKpi();
        const char grade = isWeekly ? game.ComputeWeeklyGrade() : game.ComputeShiftGrade();
        const int displayScore = isWeekly ? game.GetWeeklyScore() : game.GetScore();
        const int displayAsat = isWeekly ? kpi.GetAsatPercent() : game.GetCsatPercent();

        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 38,
                        std::string(PickLangText(lang, "CALIFICACIÓN: ", "GRADE: ")) + grade, kActiveBlue, 2);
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
    canvas.FillRoundedRect(snapBtn, snapHover ? ColorRGBA{88, 66, 148, 255} : ColorRGBA{58, 42, 108, 255});
    canvas.DrawRoundedRect(snapBtn, ColorRGBA{196, 181, 253, 255});
    canvas.DrawText(snapBtn.posX + 56, snapBtn.posY + 8,
                    std::string(PickLangText(lang, "Guardar Partida (Ranura ", "Save Game (Slot ")) +
                        std::to_string(game.GetActiveSaveSlot() + 1) + ")",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{snapBtn, UiHitTargetKind::QuickSaveSnapshot, 0});

    const RectInt primaryBtn{modalRect.posX + 20, modalRect.posY + 180, 145, 26};
    const bool primHover = primaryBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(primaryBtn, primHover ? kActiveBlueHover : kActiveBlue);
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

} // namespace PixelDesk
