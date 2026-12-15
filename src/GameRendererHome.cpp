#include "GameRenderer.hpp"
#include "GameRendererUiHelpers.hpp"
#include "PixelSprites.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>

namespace PixelDesk {

using namespace PixelDesk::RendererUi;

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

    const int gridW = game.GetHomeGridWidth();
    const int gridD = game.GetHomeGridDepth();
    for (auto it = sortedKinds.rbegin(); it != sortedKinds.rend(); ++it) {
        // EN: Skip objects whose conservative projected bounds do not contain the cursor pixel
        // ES: Omite objetos cuya caja proyectada conservadora no contiene el píxel del cursor
        const HomeObjectPlacement placement = game.GetHomePlacementByIndex(*it);
        const HomeFootprint footprint = GetHomeObjectFootprint(*it, placement.rotationStep);
        const PointInt centerPt = IsoFootprintToRoomCenter(placement.tileU, placement.tileV, footprint, gridW, gridD);
        const PointInt frontPt = IsoFootprintToFrontCorner(placement.tileU, placement.tileV, footprint, gridW, gridD);
        const int halfBoundW = (footprint.spanU + footprint.spanV) * 20 + 24;
        if (roomOffsetX < centerPt.posX - halfBoundW || roomOffsetX > centerPt.posX + halfBoundW ||
            roomOffsetY < frontPt.posY - 128 || roomOffsetY > frontPt.posY + 24) {
            continue;
        }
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
                                        const bool includeShopPreview,
                                        const float overrideNdcZ) const {
    if (objectKind < 0 || static_cast<std::size_t>(objectKind) >= kHomePlacementCount) {
        return;
    }

    const HomeObjectPlacement placement = game.GetHomePlacementByIndex(objectKind);
    const HomeFootprint footprint = GetHomeObjectFootprint(objectKind, placement.rotationStep);
    const int gridW = game.GetHomeGridWidth();
    const int gridD = game.GetHomeGridDepth();
    const PointInt centerPt = IsoFootprintToRoomCenter(placement.tileU, placement.tileV, footprint, gridW, gridD);
    const std::size_t frameIdx = static_cast<std::size_t>(placement.rotationStep & 3);
    const int hiScale = useHiRes ? 2 : 1;
    const ColorRGBA objectTint = game.GetHomeObjectTint(objectKind);

    // EN: Compute exact floating-point isometric footprint center and front corner to avoid integer jitter
    // ES: Calcula el centro y esquina frontal exactos en punto flotante para evitar desfasajes por redondeo
    const int maxFootU = (gridW > footprint.spanU) ? (gridW - footprint.spanU) : 0;
    const int maxFootV = (gridD > footprint.spanV) ? (gridD - footprint.spanV) : 0;
    const int clampedFootU = std::clamp(placement.tileU, 0, maxFootU);
    const int clampedFootV = std::clamp(placement.tileV, 0, maxFootV);
    const double tileStepX = kHomeFloorHalfSpanX / static_cast<double>(kHomeGridTiles);
    const double tileStepY = kHomeFloorHalfSpanY / static_cast<double>(kHomeGridTiles);
    auto isoPointF = [&](const double uCoord, const double vCoord) noexcept -> std::pair<float, float> {
        const double centeredU = uCoord - static_cast<double>(gridW) * 0.5;
        const double centeredV = vCoord - static_cast<double>(gridD) * 0.5;
        return {
            static_cast<float>(static_cast<double>(kHomeFloorCornerX) + (centeredU - centeredV) * tileStepX),
            static_cast<float>((static_cast<double>(kHomeFloorCornerY) + kHomeFloorHalfSpanY) +
                               (centeredU + centeredV) * tileStepY)
        };
    };
    const auto exactCenterPt = isoPointF(static_cast<double>(clampedFootU) + 0.5 * static_cast<double>(footprint.spanU),
                                         static_cast<double>(clampedFootV) + 0.5 * static_cast<double>(footprint.spanV));
    const auto exactFrontPt = isoPointF(static_cast<double>(clampedFootU + footprint.spanU),
                                        static_cast<double>(clampedFootV + footprint.spanV));

    if (const int customObjSpriteId = game.GetHomeObjectCustomSprite(objectKind); customObjSpriteId > 0) {
        if (const PixelImage* customImg = game.GetCustomSpriteImage(customObjSpriteId)) {
            const float destWLogical = static_cast<float>(
                static_cast<double>(footprint.spanU + footprint.spanV) * tileStepX);
            const int destW = std::max(1, static_cast<int>(destWLogical * static_cast<float>(hiScale) + 0.5F));
            const int destH = std::max(1, (destW * customImg->imageHeight) / std::max(1, customImg->imageWidth));
            canvas.BlitImageScaled(
                roomOriginX + static_cast<int>(exactCenterPt.first * static_cast<float>(hiScale)) - destW / 2,
                roomOriginY + static_cast<int>(exactFrontPt.second * static_cast<float>(hiScale)) - destH,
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
                               const float anchorXLogical, const float anchorYLogical) {
        if (useHiRes && gpuHomeComposite_) {
            const float laptopBias = (objectKind == kHomePlacementLaptop) ? 0.35F : 0.0F;
            const float isoSum = static_cast<float>(placement.tileU + placement.tileV) +
                                 0.5F * static_cast<float>(footprint.spanU + footprint.spanV) +
                                 0.25F * static_cast<float>(placement.layerOffset) + laptopBias;
            const float objNdcZ = (overrideNdcZ >= -1.0F) ? overrideNdcZ : computeIsoNdcZ(isoSum);
            gpuAtlasQuads_.push_back(GpuAtlasQuadCmd{
                atlasBaseId + static_cast<int>(frameIdx),
                anchorXLogical,
                anchorYLogical - destHLogical,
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
        const int destW = static_cast<int>(destWLogical * static_cast<float>(hiScale) + 0.5F);
        const int destH = static_cast<int>(destHLogical * static_cast<float>(hiScale) + 0.5F);
        canvas.BlitImageScaled(roomOriginX + static_cast<int>(anchorXLogical * static_cast<float>(hiScale)),
                               roomOriginY + static_cast<int>(anchorYLogical * static_cast<float>(hiScale)) - destH,
                               destW, destH, img, false, objectTint);
    };

    // EN: Fit sprite width to the isometric footprint and match its base slope and front vertex to the grid
    // ES: Ajusta el sprite al rombo de celdas igualando su pendiente base y vértice frontal a la grilla
    auto drawFootprintFittedSprite = [&](const int atlasBaseId, const PixelImage& img,
                                         const float baseSlope, const float frontFracX) {
        const float gridSlope = static_cast<float>(tileStepY / tileStepX);
        const float slopeRatio = (baseSlope > 0.01F) ? (gridSlope / baseSlope) : 1.0F;
        const float destWLogical = static_cast<float>(
            static_cast<double>(footprint.spanU + footprint.spanV) * tileStepX);
        const float destHLogical = ((static_cast<float>(img.imageHeight) * destWLogical) /
                                    static_cast<float>(std::max(1, img.imageWidth))) * slopeRatio;
        const float quadX = (frontFracX > 0.01F)
            ? (exactFrontPt.first - frontFracX * destWLogical)
            : (exactCenterPt.first - destWLogical * 0.5F);
        const float bottomPad = (img.imageHeight > 0) ? (destHLogical / static_cast<float>(img.imageHeight)) : 0.0F;
        emitAtlasOrBlit(atlasBaseId, img, destWLogical, destHLogical, quadX, exactFrontPt.second + bottomPad);
    };

    if (objectKind == static_cast<int>(HomeItemKind::ProDeskPc)) {
        const bool showProDesk = game.CanUseHomeItemInRoom(HomeItemKind::ProDeskPc) ||
                                 (includeShopPreview &&
                                  game.GetShopPreviewItemKind() == static_cast<int>(HomeItemKind::ProDeskPc));
        const PixelImage& img = homeDeskFrames_[frameIdx];
        if (img.IsValid()) {
            const float deskFrontFrac = ((frameIdx & 1U) == 0U) ? 0.298F : 0.701F;
            drawFootprintFittedSprite(0, img, 0.487F, deskFrontFrac);
        } else if (showProDesk) {
            PixelSprites::DrawHomeFurnitureItem(canvas, roomOriginX, roomOriginY,
                                                HomeItemKind::ProDeskPc, game.GetAnimationClockSeconds());
        }
        return;
    }

    if (objectKind == static_cast<int>(HomeItemKind::CozyBed)) {
        const PixelImage& img = homeBedFrames_[frameIdx];
        if (img.IsValid()) {
            const float bedFrontFrac = ((frameIdx & 1U) == 0U) ? 0.413F : 0.584F;
            drawFootprintFittedSprite(12, img, static_cast<float>(tileStepY / tileStepX), bedFrontFrac);
            return;
        }
    }
    if (objectKind == static_cast<int>(HomeItemKind::Bookshelf)) {
        const PixelImage& img = homeBookshelfFrames_[frameIdx];
        if (img.IsValid()) {
            const float shelfFrontFrac = ((frameIdx & 1U) == 0U) ? 0.698F : 0.300F;
            drawFootprintFittedSprite(16, img, 0.508F, shelfFrontFrac);
            return;
        }
    }
    if (objectKind == static_cast<int>(HomeItemKind::PottedPlant)) {
        const PixelImage& img = homePlantFrames_[frameIdx];
        if (img.IsValid()) {
            drawFootprintFittedSprite(20, img, static_cast<float>(tileStepY / tileStepX), 0.50F);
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
            const float laptopOffsetY = isOnDesk ? -12.0F : 4.0F;
            const float destWLogical = 14.0F;
            const float destHLogical = (static_cast<float>(img.imageHeight) * destWLogical) /
                                       static_cast<float>(std::max(1, img.imageWidth));
            emitAtlasOrBlit(4, img, destWLogical, destHLogical,
                            exactCenterPt.first - destWLogical * 0.5F,
                            exactCenterPt.second + laptopOffsetY);
        } else {
            PixelSprites::DrawStarterLaptop(canvas, roomOriginX, roomOriginY, game.GetAnimationClockSeconds());
        }
        return;
    }
    if (objectKind == kHomePlacementChair) {
        const PixelImage& img = homeChairFrames_[frameIdx];
        if (img.IsValid()) {
            const float destWLogical = static_cast<float>(1.5 * tileStepX);
            const float destHLogical = (static_cast<float>(img.imageHeight) * destWLogical) /
                                       static_cast<float>(std::max(1, img.imageWidth));
            emitAtlasOrBlit(8, img, destWLogical, destHLogical,
                            exactFrontPt.first - destWLogical * 0.5F,
                            exactFrontPt.second);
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
                                         const HomeWallSegment& wallSeg, const bool isHovered,
                                         const float overrideNdcZ = -2.0F) -> bool {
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
                                       wallSeg.kind == WallSegmentKind::ArchWall ||
                                       wallSeg.kind == WallSegmentKind::ColumnWall);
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

                auto wallNdcZ = [&](const double uCoord, const double vCoord) noexcept -> float {
                    if (overrideNdcZ >= -1.0F) {
                        return overrideNdcZ;
                    }
                    const float rawZ = 0.85F - (static_cast<float>(uCoord + vCoord) / 64.0F);
                    return (rawZ < -0.90F) ? -0.90F : ((rawZ > 0.90F) ? 0.90F : rawZ);
                };
                const float ndcZA = wallNdcZ(startU, startV);
                const float ndcZB = wallNdcZ(endU, endV);
                const float leftNdcZ = aIsLeft ? ndcZA : ndcZB;
                const float rightNdcZ = aIsLeft ? ndcZB : ndcZA;

                if (wallSeg.kind == WallSegmentKind::ColumnWall || wallSeg.hasColumn) {
                    const bool useBrickCol = (wallSeg.wallpaper == WallpaperStyleKind::WarmBrick &&
                                              homeWallColumnBrickImg_.IsValid());
                    const int colAtlasId = useBrickCol ? 56 : 45;
                    const PixelImage& colImg = useBrickCol ? homeWallColumnBrickImg_ : homeWallColumnImg_;
                    const float stepX = static_cast<float>(kHomeFloorHalfSpanX / static_cast<double>(kHomeGridTiles));
                    const float stepY = static_cast<float>(kHomeFloorHalfSpanY / static_cast<double>(kHomeGridTiles));

                    // EN: Render all columns (standalone or attached to a wall) at full 1x1 cell size
                    // ES: Renderiza todas las columnas (libres o en pared) al tamaño completo de celda 1x1
                    const int cellU = isVerticalV
                        ? ((edgeIdx < gridW) ? edgeIdx : (gridW - 1))
                        : spanIdx;
                    const int cellV = isVerticalV
                        ? spanIdx
                        : ((edgeIdx < gridD) ? edgeIdx : (gridD - 1));
                    const auto cellCenterPt = edgePointF(static_cast<double>(cellU) + 0.5,
                                                         static_cast<double>(cellV) + 0.5);
                    const auto cellBottomPt = edgePointF(static_cast<double>(cellU) + 1.0,
                                                         static_cast<double>(cellV) + 1.0);
                    const float anchorCenterX = cellCenterPt.first;
                    const float colW = 2.0F * stepX * (206.0F / 203.0F);
                    const float spriteBaseSlope = useBrickCol ? 0.4729F : 0.4926F;
                    const float isoSlopeRatio = (stepY / stepX) / spriteBaseSlope;
                    const float colH = (colImg.IsValid() && colImg.imageWidth > 0)
                        ? colW * (static_cast<float>(colImg.imageHeight) / static_cast<float>(colImg.imageWidth)) * isoSlopeRatio
                        : static_cast<float>(kWallH);
                    const float anchorBottomY = cellBottomPt.second + (colH / 442.0F);
                    const float depthBias = (wallSeg.kind != WallSegmentKind::ColumnWall) ? -0.0003F : 0.0F;
                    const float colNdcZ = wallNdcZ(static_cast<double>(cellU) + 0.5,
                                                   static_cast<double>(cellV) + 0.5) + depthBias;
                    ColorRGBA colTint = wallSeg.wallTint;
                    if (isHovered) {
                        colTint.red = static_cast<std::uint8_t>(std::min(255, colTint.red + 40));
                        colTint.green = static_cast<std::uint8_t>(std::min(255, colTint.green + 30));
                        colTint.blue = static_cast<std::uint8_t>(std::max(0, static_cast<int>(colTint.blue) - 35));
                    }
                    gpuAtlasQuads_.push_back(GpuAtlasQuadCmd{
                        colAtlasId,
                        anchorCenterX - colW * 0.5F,
                        anchorBottomY - colH,
                        colW,
                        colH,
                        colTint,
                        false,
                        0.0F,
                        0.0F,
                        colNdcZ,
                        colNdcZ
                    });
                    if (wallSeg.kind == WallSegmentKind::ColumnWall) {
                        return false;
                    }
                }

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
                                 wallSeg.kind == WallSegmentKind::ArchWall ||
                                 wallSeg.kind == WallSegmentKind::ColumnWall) &&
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
            false, 0, spanIdx, wallSeg, hoverBackU, 0.88F);
    }
    for (int spanIdx = 0; spanIdx < gridD; ++spanIdx) {
        const HomeWallSegment wallSeg = game.GetHomeWallV(0, spanIdx);
        const bool hoverBackV = hoveredEdge.isValid && hoveredEdge.isVerticalV &&
                                hoveredEdge.edgeIndex == 0 && hoveredEdge.spanIndex == spanIdx;
        drewBackWallSoftware |= drawWallWithCustomSprites(
            prepareBackWallTarget(wallSeg), backWallOriginX, backWallOriginY,
            true, 0, spanIdx, wallSeg, hoverBackV, 0.88F);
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
            if (wallU.kind != WallSegmentKind::None || wallU.hasColumn) {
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
            if (wallV.kind != WallSegmentKind::None || wallV.hasColumn) {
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

    for (std::size_t queueIdx = 0U; queueIdx < drawQueue.size(); ++queueIdx) {
        const RenderDrawEntry& entry = drawQueue[queueIdx];
        const float queueNdcZ = std::max(-0.90F, 0.85F - static_cast<float>(queueIdx) * 0.002F);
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
                                     wallSeg.kind == WallSegmentKind::ArchWall ||
                                     wallSeg.kind == WallSegmentKind::ColumnWall) &&
                                    wallSeg.customWallSpriteId == 0 &&
                                    wallSeg.customWallpaperSpriteId == 0;
            if (isGpuPanel) {
                (void)drawWallWithCustomSprites(scratchOutlineCanvas_, roomOriginX, roomOriginY,
                                                entry.isVerticalV, entry.edgeIndex, entry.spanIndex,
                                                wallSeg, isHovered, queueNdcZ);
            } else if (isHiRes) {
                scratchOutlineCanvas_.Clear(ColorRGBA{0, 0, 0, 0});
                if (drawWallWithCustomSprites(scratchOutlineCanvas_, roomOriginX, roomOriginY,
                                              entry.isVerticalV, entry.edgeIndex, entry.spanIndex,
                                              wallSeg, isHovered, queueNdcZ)) {
                    blitScratch2x();
                }
            } else {
                (void)drawWallWithCustomSprites(canvas, roomOriginX, roomOriginY,
                                                entry.isVerticalV, entry.edgeIndex, entry.spanIndex,
                                                wallSeg, isHovered, queueNdcZ);
            }
        } else if (entry.customSpriteObjectIndex >= 0) {
            const CustomSpriteObjectPlacement& customObj =
                customObjects[static_cast<std::size_t>(entry.customSpriteObjectIndex)];
            if (const PixelImage* customImg = game.GetCustomSpriteImage(customObj.spriteId)) {
                const int hiScale = isHiRes ? 2 : 1;
                const HomeFootprint singleTile{1, 1};
                const PointInt centerPt = IsoFootprintToRoomCenter(
                    customObj.tileU, customObj.tileV, singleTile, gridW, gridD);
                const PointInt frontCornerPt = IsoFootprintToFrontCorner(
                    customObj.tileU, customObj.tileV, singleTile, gridW, gridD);
                const int destW = std::clamp(
                    (customImg->imageWidth * customObj.scalePercent) / 100, 18, 48) * hiScale;
                const int destH = std::max(18 * hiScale,
                    (destW * customImg->imageHeight) / std::max(1, customImg->imageWidth));
                const int drawX = roomOriginX * hiScale + centerPt.posX * hiScale - destW / 2;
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
                                 game, entry.objectKind, isHiRes, includeShopPreview, queueNdcZ);
            (void)highlightedObjectKind;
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
    const bool isBuilderScreen = (game.GetScreenState() == GameScreenState::RoomBuilder);
    if (!isBuilderScreen || !gpuHomeComposite_) {
        // EN: Render procedural isometric floor for in-game rooms or CPU fallback
        // ES: Renderiza el suelo isométrico procedural para la casa en juego o respaldo CPU
        PixelSprites::DrawCustomTileFloorGrid(homeRoomCanvas_, hiRoomOriginX, hiRoomOriginY,
                                              game.GetEquippedFloor(), game.GetHomeTileFloorGrid(),
                                              gridW, gridD, !isBuilderScreen, 2);
    } else {
        // EN: Render painted floor tiles as GPU atlas sprites; unpainted cells stay open showing the grid
        // ES: Renderiza baldosas pintadas como sprites del atlas GPU; celdas vacías muestran solo la grilla
        auto mapGlobalFloor = [](const FloorStyleKind style) noexcept -> TileFloorKind {
            switch (style) {
                case FloorStyleKind::WarmWood:        return TileFloorKind::OakWood;
                case FloorStyleKind::CheckeredMarble: return TileFloorKind::MarbleTile;
                case FloorStyleKind::Terracotta:      return TileFloorKind::Terracotta;
                case FloorStyleKind::OrnateAzulejo:   return TileFloorKind::Azulejo;
                case FloorStyleKind::Cobblestone:     return TileFloorKind::Cobblestone;
                case FloorStyleKind::DefaultGray:     return TileFloorKind::InheritGlobal;
            }
            return TileFloorKind::InheritGlobal;
        };
        const TileFloorKind globalFallback = mapGlobalFloor(game.GetEquippedFloor());
        const auto& floorGrid = game.GetHomeTileFloorGrid();
        for (int tileU = 0; tileU < gridW; ++tileU) {
            for (int tileV = 0; tileV < gridD; ++tileV) {
                TileFloorKind activeKind = floorGrid[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
                if (activeKind == TileFloorKind::InheritGlobal) {
                    activeKind = globalFallback;
                }
                if (activeKind == TileFloorKind::InheritGlobal) {
                    continue;
                }
                const PointInt offTop = IsoGridEdgeToRoomOffset(static_cast<double>(tileU), static_cast<double>(tileV), gridW, gridD);
                const PointInt offRight = IsoGridEdgeToRoomOffset(static_cast<double>(tileU + 1), static_cast<double>(tileV), gridW, gridD);
                const PointInt offBot = IsoGridEdgeToRoomOffset(static_cast<double>(tileU + 1), static_cast<double>(tileV + 1), gridW, gridD);
                const PointInt offLeft = IsoGridEdgeToRoomOffset(static_cast<double>(tileU), static_cast<double>(tileV + 1), gridW, gridD);
                const int atlasId = 46 + (static_cast<int>(activeKind) - 1);
                gpuAtlasQuads_.push_back(GpuAtlasQuadCmd{
                    atlasId,
                    static_cast<float>(offLeft.posX),
                    static_cast<float>(offTop.posY),
                    static_cast<float>(offRight.posX - offLeft.posX),
                    static_cast<float>(offBot.posY - offTop.posY),
                    game.GetHomeTileTint(tileU, tileV),
                    false,
                    0.0F,
                    0.0F,
                    0.93F,
                    0.93F
                });
            }
        }
    }

    auto isoVertexHiRes = [&](const int edgeU, const int edgeV) -> PointInt {
        const PointInt offset = IsoGridEdgeToRoomOffset(
            static_cast<double>(edgeU), static_cast<double>(edgeV), gridW, gridD);
        return PointInt{hiRoomOriginX + offset.posX * 2, hiRoomOriginY + offset.posY * 2};
    };

    // EN: Overlay any per-tile custom image sprites & Color Swap tints mapped onto the isometric floor diamonds
    // ES: Superpone sprites personalizados y tintes de Color Swap sobre los rombos isométricos del suelo
    for (int tileU = 0; tileU < gridW; ++tileU) {
        for (int tileV = 0; tileV < gridD; ++tileV) {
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
    const bool showIsoGrid = isBuilderScreen
        ? game.IsBuilderGridVisible()
        : (editMode || buildMode);
    if (showIsoGrid) {
        // EN: Render crisp 2x greyish isometric grid of the configured room size
        // ES: Renderiza la grilla isométrica grisácea nítida a 2x con el tamaño configurado
        const ColorRGBA gridLineCol = isBuilderScreen
            ? ColorRGBA{144, 152, 168, 175}
            : ColorRGBA{96, 192, 234, 130};
        for (int lineIdx = 0; lineIdx <= gridW; ++lineIdx) {
            const PointInt uStart = isoVertexHiRes(lineIdx, 0);
            const PointInt uEnd = isoVertexHiRes(lineIdx, gridD);
            homeRoomCanvas_.DrawLine(uStart.posX, uStart.posY, uEnd.posX, uEnd.posY, gridLineCol);
        }
        for (int lineIdx = 0; lineIdx <= gridD; ++lineIdx) {
            const PointInt vStart = isoVertexHiRes(0, lineIdx);
            const PointInt vEnd = isoVertexHiRes(gridW, lineIdx);
            homeRoomCanvas_.DrawLine(vStart.posX, vStart.posY, vEnd.posX, vEnd.posY, gridLineCol);
        }
    }
    if (editMode || buildMode) {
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
                (game.GetHomeBuildCategory() == HomeBuildCategory::Structure &&
                 game.GetSelectedWallTool() == WallSegmentKind::ColumnWall) ||
                (game.GetHomeBuildCategory() == HomeBuildCategory::CustomSprites &&
                 (game.GetSelectedCustomSpriteTarget() == CustomSpriteApplyTarget::FreeObject ||
                  game.GetSelectedCustomSpriteTarget() == CustomSpriteApplyTarget::FloorTile ||
                  game.GetSelectedCustomSpriteTarget() == CustomSpriteApplyTarget::ReplaceHomeObject));
            if (isTileTargeted) {
                const PointInt hoveredTile = game.GetHoveredBuildTile();
                const PointInt pTop = isoVertexHiRes(hoveredTile.posX, hoveredTile.posY);
                const PointInt pRight = isoVertexHiRes(hoveredTile.posX + 1, hoveredTile.posY);
                const PointInt pBot = isoVertexHiRes(hoveredTile.posX + 1, hoveredTile.posY + 1);
                const PointInt pLeft = isoVertexHiRes(hoveredTile.posX, hoveredTile.posY + 1);
                // EN: Highlight the hovered 1x1 cell with translucent yellow fill and yellow outline
                // ES: Ilumina la celda 1x1 bajo el cursor con relleno amarillo translúcido y borde amarillo
                constexpr ColorRGBA kCellFillYellow{250, 204, 21, 72};
                const int totalH = std::max(2, pBot.posY - pTop.posY);
                const int halfH = std::max(1, totalH / 2);
                const int halfSpanX = std::max(1, pRight.posX - pTop.posX);
                for (int rowOffset = 0; rowOffset <= totalH; ++rowOffset) {
                    const float tSpan = (rowOffset <= halfH)
                        ? (static_cast<float>(rowOffset) / static_cast<float>(halfH))
                        : (static_cast<float>(totalH - rowOffset) / static_cast<float>(std::max(1, totalH - halfH)));
                    const int halfW = static_cast<int>(tSpan * static_cast<float>(halfSpanX) + 0.5F);
                    if (halfW > 0) {
                        homeRoomCanvas_.FillRect(
                            RectInt{pTop.posX - halfW, pTop.posY + rowOffset, halfW * 2 + 1, 1},
                            kCellFillYellow);
                    }
                }
                homeRoomCanvas_.DrawLine(pTop.posX, pTop.posY, pRight.posX, pRight.posY, kYellowWidget);
                homeRoomCanvas_.DrawLine(pRight.posX, pRight.posY, pBot.posX, pBot.posY, kYellowWidget);
                homeRoomCanvas_.DrawLine(pBot.posX, pBot.posY, pLeft.posX, pLeft.posY, kYellowWidget);
                homeRoomCanvas_.DrawLine(pLeft.posX, pLeft.posY, pTop.posX, pTop.posY, kYellowWidget);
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
                ColorRGBA{140, 144, 152, 255}  // InheritGlobal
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

    auto emitUiAtlasThumb = [&](const int atlasId, const int tx, const int ty,
                                const PixelImage& fallbackThumb) {
        if (gpuHomeComposite_ && atlasId >= 0 &&
            static_cast<std::size_t>(atlasId) < atlasSourceSprites_.size() &&
            atlasSourceSprites_[static_cast<std::size_t>(atlasId)] != nullptr &&
            atlasSourceSprites_[static_cast<std::size_t>(atlasId)]->IsValid()) {
            const PixelImage& srcImg = *atlasSourceSprites_[static_cast<std::size_t>(atlasId)];
            constexpr float kThumbSpan = 26.0F;
            const float scaleFactor = std::min(
                kThumbSpan / static_cast<float>(srcImg.imageWidth),
                kThumbSpan / static_cast<float>(srcImg.imageHeight));
            const float fitW = static_cast<float>(srcImg.imageWidth) * scaleFactor;
            const float fitH = static_cast<float>(srcImg.imageHeight) * scaleFactor;
            const float quadX = static_cast<float>(tx) + (20.0F - fitW) * 0.5F;
            const float quadY = static_cast<float>(ty) + (20.0F - fitH) * 0.5F;
            gpuAtlasQuads_.push_back(GpuAtlasQuadCmd{
                atlasId,
                quadX,
                quadY,
                fitW,
                fitH,
                ColorRGBA{255, 255, 255, 255},
                false,
                0.0F,
                0.0F,
                0.0F,
                0.0F,
                true
            });
            return;
        }
        if (fallbackThumb.IsValid()) {
            canvas.BlitImage(tx - 3, ty - 3, fallbackThumb);
        }
    };

    auto drawObjectThumb20 = [&](const int objPayload, const int tx, const int ty) {
        if (objPayload == kHomePlacementLaptop) {
            emitUiAtlasThumb(4, tx, ty, homeObjectThumbs_[1]);
        } else if (objPayload == static_cast<int>(HomeItemKind::ProDeskPc)) {
            emitUiAtlasThumb(0, tx, ty, homeObjectThumbs_[0]);
        } else if (objPayload == kHomePlacementChair) {
            emitUiAtlasThumb(8, tx, ty, homeObjectThumbs_[2]);
        } else if (objPayload == static_cast<int>(HomeItemKind::CozyBed)) {
            emitUiAtlasThumb(12, tx, ty, homeObjectThumbs_[3]);
        } else if (objPayload == static_cast<int>(HomeItemKind::WovenRug)) {
            drawIsoDiamondThumb(tx, ty, ColorRGBA{176, 78, 86, 255},
                                ColorRGBA{232, 194, 112, 255}, ColorRGBA{128, 48, 56, 255}, 4);
        } else if (objPayload == static_cast<int>(HomeItemKind::NightWindow)) {
            canvas.FillRect(RectInt{tx + 3, ty + 3, 14, 14}, ColorRGBA{24, 34, 68, 255});
            canvas.DrawRect(RectInt{tx + 3, ty + 3, 14, 14}, ColorRGBA{148, 92, 52, 255});
            canvas.PutPixel(tx + 6, ty + 6, ColorRGBA{252, 232, 132, 255});
            canvas.PutPixel(tx + 12, ty + 8, ColorRGBA{252, 232, 132, 255});
            canvas.PutPixel(tx + 9, ty + 12, ColorRGBA{252, 232, 132, 255});
        } else if (objPayload == static_cast<int>(HomeItemKind::Bookshelf)) {
            emitUiAtlasThumb(16, tx, ty, homeObjectThumbs_[4]);
        } else if (objPayload == static_cast<int>(HomeItemKind::PottedPlant)) {
            emitUiAtlasThumb(20, tx, ty, homeObjectThumbs_[5]);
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
            canvas.FillRoundedRect(cardRect, isSelected ? kSimsGreenLight : (hovered ? kSimsCardHover : kSimsCardBg), 5);
            canvas.DrawRoundedRect(cardRect, isSelected ? kSimsGreen : kSimsPanelBorder, 5);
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
                    {ColorRGBA{140, 144, 152, 255}, ColorRGBA{164, 168, 176, 255}, ColorRGBA{112, 116, 124, 255},1}
                }};
                for (std::size_t idx = 0; idx < catalog.size(); ++idx) {
                    const int colIdx = static_cast<int>(idx % 4U);
                    const int rowIdx = static_cast<int>(idx / 4U);
                    const RectInt cardRect{catX + colIdx * 46, gridTopY + rowIdx * 33, 43, 30};
                    const std::string_view title = PickLangText(lang, catalog[idx].titleEs, catalog[idx].titleEn);
                    drawThumbCard(cardRect, title,
                                  game.GetSelectedTileFloor() == catalog[idx].tileKind,
                                  UiHitTargetKind::HomeBuildSelectTool, static_cast<int>(idx),
                                  [&, idx](const int tx, const int ty) {
                        const auto& sp = kTileSpecs[idx];
                        drawIsoDiamondThumb(tx, ty, sp.base, sp.hi, sp.lo, sp.pat);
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

    // EN: 6b. Startup Room Setup modal asking for grid dimensions when entering the editor
    // ES: 6b. Modal inicial de configuración para elegir el tamaño de la habitación al entrar al editor
    if (game.IsBuilderRoomSetupOpen()) {
        canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, ColorRGBA{8, 14, 28, 128});
        const RectInt setupModal{(kCanvasWidth - 224) / 2, (kCanvasHeight - 128) / 2, 224, 128};
        drawFrostedPill(setupModal);
        const std::string_view setupTitle = PickLangText(lang, "CONFIGURAR HABITACION", "ROOM SETUP");
        const int titleW = canvas.MeasureTextWidth(setupTitle, 1);
        canvas.DrawText(setupModal.posX + (setupModal.width - titleW) / 2, setupModal.posY + 10,
                        setupTitle, kSimsTextDark, 1);
        canvas.FillRect(RectInt{setupModal.posX + 12, setupModal.posY + 23, setupModal.width - 24, 1},
                        kSimsPanelBorder);

        const int row1Y = setupModal.posY + 32;
        canvas.DrawText(setupModal.posX + 16, row1Y + 4,
                        PickLangText(lang, "Ancho (X):", "Width (X):"), kSimsTextDark, 1);
        drawSimsBtn(RectInt{setupModal.posX + 128, row1Y, 18, 16}, "-", UiHitTargetKind::RoomSizeDecWidth, 0, false);
        const std::string wStr = std::to_string(gridW);
        canvas.DrawText(setupModal.posX + 158 - canvas.MeasureTextWidth(wStr, 1) / 2, row1Y + 4, wStr, kSimsTextDark, 1);
        drawSimsBtn(RectInt{setupModal.posX + 174, row1Y, 18, 16}, "+", UiHitTargetKind::RoomSizeIncWidth, 0, false);

        const int row2Y = setupModal.posY + 54;
        canvas.DrawText(setupModal.posX + 16, row2Y + 4,
                        PickLangText(lang, "Largo (Y):", "Depth (Y):"), kSimsTextDark, 1);
        drawSimsBtn(RectInt{setupModal.posX + 128, row2Y, 18, 16}, "-", UiHitTargetKind::RoomSizeDecDepth, 0, false);
        const std::string dStr = std::to_string(gridD);
        canvas.DrawText(setupModal.posX + 158 - canvas.MeasureTextWidth(dStr, 1) / 2, row2Y + 4, dStr, kSimsTextDark, 1);
        drawSimsBtn(RectInt{setupModal.posX + 174, row2Y, 18, 16}, "+", UiHitTargetKind::RoomSizeIncDepth, 0, false);

        const int presetY = setupModal.posY + 78;
        const std::array<int, 4> kPresets = {6, 9, 12, 16};
        for (int pIdx = 0; pIdx < 4; ++pIdx) {
            const int pSize = kPresets[static_cast<std::size_t>(pIdx)];
            const std::string pLabel = std::to_string(pSize) + "x" + std::to_string(pSize);
            drawSimsBtn(RectInt{setupModal.posX + 16 + pIdx * 49, presetY, 45, 16}, pLabel,
                        UiHitTargetKind::RoomSizeSetPreset, pSize, (gridW == pSize && gridD == pSize));
        }

        drawSimsBtn(RectInt{setupModal.posX + 52, setupModal.posY + 102, 120, 18},
                    PickLangText(lang, "Crear Grilla", "Create Grid"),
                    UiHitTargetKind::ConfirmBuilderRoomSetup, 0, true);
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


} // namespace PixelDesk
