#include "SupportGame.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <utility>

namespace PixelDesk {

namespace {

// ES: Recorrido entero de línea Bresenham sobre celdas isométricas para trazos continuos sin huecos
template <typename VisitFn>
void ForEachGridTileOnLine(const PointInt fromTile, const PointInt toTile, VisitFn&& visit) {
    int x0 = fromTile.posX;
    int y0 = fromTile.posY;
    const int x1 = toTile.posX;
    const int y1 = toTile.posY;
    const int dx = std::abs(x1 - x0);
    const int sx = (x0 < x1) ? 1 : -1;
    const int dy = -std::abs(y1 - y0);
    const int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    while (true) {
        visit(x0, y0);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

} // namespace

void SupportGame::OpenPlayerHome() {
    if (screenState_ != GameScreenState::PlayerHome) {
        homeReturnState_ = screenState_;
        TransitionToScreen(GameScreenState::PlayerHome);
    }
}

void SupportGame::OpenCityLocationView(const CityLocationKind locationKind) {
    // EN: Restrict city-location entry strictly to Playing mode and avoid re-entering active view
    // ES: Restringe el ingreso a lugares al modo Playing y evita reactivar la vista ya abierta
    if (gameMode_ != GameMode::Playing) {
        return;
    }
    if (locationKind == CityLocationKind::PlayerHome) {
        CloseCityMapToHome();
        return;
    }
    if (screenState_ == GameScreenState::CityLocationView && activeRoomLocation_ == locationKind) {
        return;
    }
    TransitionToScreen(GameScreenState::CityLocationView);
    (void)LoadRoomFromLocation(locationKind);
}

void SupportGame::OpenRoomBuilderFromTitle(const BuilderBaseKind baseKind) {
    homeReturnState_ = GameScreenState::TitleScreen;
    TransitionToScreen(GameScreenState::RoomBuilder);
    switch (baseKind) {
        case BuilderBaseKind::CurrentSessionHome:
            ApplyRoomSceneData(playerHomeSceneData_);
            isHomeBuildMode_ = true;
            isHomeEditMode_ = false;
            isHomeObjectsDrawerOpen_ = false;
            creativeBuildFree_ = true;
            selectedEditObject_ = -1;
            break;
        case BuilderBaseKind::EmptyMap:
        case BuilderBaseKind::Template:
            NewStandaloneBuilderFile();
            break;
    }
}

void SupportGame::NewStandaloneBuilderFile() {
    // EN: Reset the standalone Room Builder to a clean blank file independent of any saved game
    // ES: Reinicia el Constructor independiente a un archivo nuevo en blanco sin relación con partidas
    activeRoomLocation_ = CityLocationKind::PlayerHome;
    activeRoomTitleEs_ = "Nuevo Lugar";
    activeRoomTitleEn_ = "New Place";
    homeGridWidth_ = kHomeGridTiles;
    homeGridDepth_ = kHomeGridTiles;
    isRoomOpenArea_ = true;
    builderRoomSetupOpen_ = true;
    equippedFloor_ = FloorStyleKind::DefaultGray;
    ownedHomeItems_.fill(false);
    builderShowLaptopChair_ = false;
    homePlacements_ = GetDefaultHomePlacements();
    ResetHomeConstruction();
    undoStack_.clear();
    redoStack_.clear();
    hasActivePaintStroke_ = false;
    builderSceneData_ = CaptureActiveRoomSceneData();
    isHomeBuildMode_ = true;
    isHomeEditMode_ = false;
    isHomeObjectsDrawerOpen_ = false;
    creativeBuildFree_ = true;
    selectedEditObject_ = -1;
    SetFeedback(std::string(PickLangText(language_,
        "Archivo nuevo en blanco: construye libremente o carga un .room!",
        "Blank new file: build freely or load a .room file!")), true);
}

void SupportGame::OpenCityMap() {
    if (gameMode_ != GameMode::Playing || screenState_ == GameScreenState::CityMap) {
        return;
    }
    hasHoveredCityLocation_ = false;
    cityArrivalMessage_.clear();
    TransitionToScreen(GameScreenState::CityMap);
    mapCamera_.ConfigureViewport(
        GetCityMapRect(),
        static_cast<float>(MapEngine::kMapGridWidth),
        static_cast<float>(MapEngine::kMapGridHeight));
    mapCamera_.ResetView();
}

void SupportGame::CloseCityMapToHome() {
    currentCityLocation_ = CityLocationKind::PlayerHome;
    hasHoveredCityLocation_ = false;
    cityArrivalMessage_.clear();
    mapCamera_.ConfigureViewport(
        GetInspectorMapRect(),
        static_cast<float>(MapEngine::kMapGridWidth),
        static_cast<float>(MapEngine::kMapGridHeight));
    mapCamera_.ResetView();
    TransitionToScreen(GameScreenState::PlayerHome);
}

void SupportGame::SelectCityLocation(const CityLocationKind locationKind) {
    selectedCityLocation_ = locationKind;
}

void SupportGame::TravelToCityLocation(const CityLocationKind locationKind) {
    // EN: Restrict city-map travel triggers strictly to Playing mode while CityMap is active
    // ES: Restringe los triggers de viaje del mapa al modo Playing mientras CityMap está activo
    if (gameMode_ != GameMode::Playing || screenState_ != GameScreenState::CityMap) {
        return;
    }
    selectedCityLocation_ = locationKind;
    const auto& cityLocations = GetCityLocations();
    const CityLocationInfo* targetInfo = nullptr;
    const CityLocationInfo* originInfo = nullptr;
    for (const CityLocationInfo& locEntry : cityLocations) {
        if (locEntry.locationKind == locationKind) {
            targetInfo = &locEntry;
        }
        if (locEntry.locationKind == currentCityLocation_) {
            originInfo = &locEntry;
        }
    }
    if (targetInfo == nullptr) {
        return;
    }

    if (locationKind == CityLocationKind::PlayerHome) {
        CloseCityMapToHome();
        SetFeedback(std::string(PickLangText(language_, "Regresaste a tu casa.", "Returned home.")), true);
        return;
    }

    // EN: Compute A* city route from current location to destination building
    // ES: Calcula la ruta A* en la ciudad desde la ubicación actual hasta el edificio destino
    const auto centerTileOf = [](const CityLocationInfo& loc) -> PointInt {
        const float centerU = loc.normMinX + loc.normWidth * 0.5F;
        const float centerV = loc.normMinY + loc.normHeight * 0.5F;
        return PointInt{
            std::clamp(static_cast<int>(centerU * static_cast<float>(MapEngine::kMapGridWidth)),
                       0, MapEngine::kMapGridWidth - 1),
            std::clamp(static_cast<int>(centerV * static_cast<float>(MapEngine::kMapGridHeight)),
                       0, MapEngine::kMapGridHeight - 1)};
    };

    const PointInt startTile = (originInfo != nullptr)
        ? centerTileOf(*originInfo)
        : centerTileOf(cityLocations[0]);
    const PointInt goalTile = centerTileOf(*targetInfo);
    const MapRouteResult primaryRoute = mapEngine_.ComputeRoute(startTile, goalTile, false);
    const MapRouteResult altRoute = mapEngine_.ComputeRoute(startTile, goalTile, true);
    mapEngine_.SetRouteDisplayState(startTile, goalTile, primaryRoute, altRoute, true, false);

    currentCityLocation_ = locationKind;
    inGameMinutesOfDay_ += 15.0F;
    if (inGameMinutesOfDay_ >= 1440.0F) {
        inGameMinutesOfDay_ -= 1440.0F;
    }

    const std::string_view locName = (language_ == GameLanguage::English) ? targetInfo->nameEn : targetInfo->nameEs;
    const std::string_view locEffect = (language_ == GameLanguage::English) ? targetInfo->effectEn : targetInfo->effectEs;
    cityArrivalMessage_ = std::string(PickLangText(language_, "Llegaste a: ", "Arrived at: ")) +
                          std::string(locName) + " (" + std::string(locEffect) + ")";
    SetFeedback(cityArrivalMessage_, true);
    phoneAudio_.PlayBubblePop();
}

bool SupportGame::LoadRoomFromLocation(const CityLocationKind locationKind) {
    const std::string roomPath = RoomLayoutEngine::BuildDefaultRoomPath(locationKind);
    RoomPlaceDefinition loadedRoom{};
    const bool loadedFromDisk = RoomLayoutEngine::LoadRoomFile(roomPath, loadedRoom);
    if (!loadedFromDisk) {
        loadedRoom = RoomLayoutEngine::CreatePresetRoom(locationKind);
        (void)RoomLayoutEngine::SaveRoomFile(roomPath, loadedRoom);
    }

    activeRoomLocation_ = locationKind;
    activeRoomTitleEs_ = loadedRoom.titleEs;
    activeRoomTitleEn_ = loadedRoom.titleEn;
    homeGridWidth_ = std::clamp(loadedRoom.gridWidth, kMinHomeGridTiles, kMaxHomeGridTiles);
    homeGridDepth_ = std::clamp(loadedRoom.gridDepth, kMinHomeGridTiles, kMaxHomeGridTiles);
    isRoomOpenArea_ = loadedRoom.isOpenArea;
    equippedFloor_ = loadedRoom.baseFloor;
    homeTileFloors_ = loadedRoom.tileFloors;
    for (auto& spriteCol : homeCustomTileSprites_) {
        spriteCol.fill(0);
    }
    for (auto& tintCol : homeTileTints_) {
        tintCol.fill(ColorRGBA{255, 255, 255, 255});
    }
    homeObjectCustomSprites_.fill(0);
    homeObjectTints_.fill(ColorRGBA{255, 255, 255, 255});
    customSpriteObjects_.clear();
    selectedCustomObjectIndex_ = -1;
    homeWallsU_ = loadedRoom.wallsU;
    homeWallsV_ = loadedRoom.wallsV;
    homePlacements_ = loadedRoom.placements;
    if (IsStandaloneBuilder() || locationKind != CityLocationKind::PlayerHome) {
        ownedHomeItems_ = loadedRoom.visibleOwnedItems;
        builderShowLaptopChair_ = true;
    }
    return loadedFromDisk;
}

bool SupportGame::SaveActiveRoomToExternalFile() {
    RoomPlaceDefinition roomDef{};
    const RoomPlaceDefinition preset = RoomLayoutEngine::CreatePresetRoom(activeRoomLocation_);
    roomDef.roomId = preset.roomId;
    roomDef.titleEs = activeRoomTitleEs_.empty() ? preset.titleEs : activeRoomTitleEs_;
    roomDef.titleEn = activeRoomTitleEn_.empty() ? preset.titleEn : activeRoomTitleEn_;
    roomDef.gridWidth = homeGridWidth_;
    roomDef.gridDepth = homeGridDepth_;
    roomDef.isOpenArea = isRoomOpenArea_;
    roomDef.baseFloor = equippedFloor_;
    roomDef.tileFloors = homeTileFloors_;
    roomDef.wallsU = homeWallsU_;
    roomDef.wallsV = homeWallsV_;
    roomDef.placements = homePlacements_;
    roomDef.visibleOwnedItems = ownedHomeItems_;

    const std::string roomPath = RoomLayoutEngine::BuildDefaultRoomPath(activeRoomLocation_);
    const bool savedOk = RoomLayoutEngine::SaveRoomFile(roomPath, roomDef);
    SetFeedback(savedOk
        ? (std::string(PickLangText(language_, "Guardado en ", "Saved to ")) + roomPath)
        : std::string(PickLangText(language_, "Error al guardar .room", "Failed to save .room")),
        savedOk);
    return savedOk;
}

bool SupportGame::ReloadActiveRoomFromExternalFile() {
    const bool reloaded = LoadRoomFromLocation(activeRoomLocation_);
    const std::string roomPath = RoomLayoutEngine::BuildDefaultRoomPath(activeRoomLocation_);
    SetFeedback(reloaded
        ? (std::string(PickLangText(language_, "Recargado ", "Reloaded ")) + roomPath)
        : std::string(PickLangText(language_, "No se pudo leer .room", "Failed to read .room")),
        reloaded);
    return reloaded;
}

void SupportGame::CycleActiveRoomLocation() {
    const int nextIndex = (static_cast<int>(activeRoomLocation_) + 1) % 7;
    const auto nextLocation = static_cast<CityLocationKind>(nextIndex);
    (void)LoadRoomFromLocation(nextLocation);
    SetFeedback(std::string(PickLangText(language_, "Lugar cargado: ", "Loaded place: ")) + GetActiveRoomTitle(), true);
}

std::string SupportGame::GetActiveRoomTitle() const {
    return (language_ == GameLanguage::English) ? activeRoomTitleEn_ : activeRoomTitleEs_;
}

void SupportGame::ClosePlayerHome() {
    isHomeEditMode_ = false;
    isHomeBuildMode_ = false;
    isHomeObjectsDrawerOpen_ = false;
    selectedEditObject_ = -1;
    if (screenState_ == GameScreenState::CityLocationView) {
        OpenCityMap();
        return;
    }
    if (screenState_ == GameScreenState::RoomBuilder) {
        ReturnToTitleScreen();
        return;
    }
    if (screenState_ == GameScreenState::PlayerHome) {
        if (homeReturnState_ == GameScreenState::TitleScreen) {
            ReturnToTitleScreen();
        } else {
            TransitionToScreen(homeReturnState_);
        }
    }
}

void SupportGame::ToggleObjectBoundsOverlay() {
    showObjectBoundsOverlay_ = !showObjectBoundsOverlay_;
    SetFeedback(std::string(showObjectBoundsOverlay_
        ? PickLangText(language_,
                       "Límites y aristas de objetos: ACTIVADOS (Ctrl+5)",
                       "Object bounds & edges: ON (Ctrl+5)")
        : PickLangText(language_,
                       "Límites y aristas de objetos: DESACTIVADOS (Ctrl+5)",
                       "Object bounds & edges: OFF (Ctrl+5)")), true);
}

void SupportGame::ToggleHomeEditMode() {
    if (screenState_ == GameScreenState::CityLocationView) {
        isHomeEditMode_ = false;
        return;
    }
    isHomeEditMode_ = !isHomeEditMode_;
    if (isHomeEditMode_) {
        isHomeBuildMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
        activeEditTool_ = BuilderEditTool::Move;
        ResetHomeStagePan();
    } else {
        ResetHomeStagePan();
    }
    selectedEditObject_ = -1;
    SetFeedback(std::string(isHomeEditMode_
        ? PickLangText(language_,
                       "Modo Edición activo: clic en un objeto para moverlo con el mouse!",
                       "Edit Mode active: click an object to move it with the mouse!")
        : PickLangText(language_, "Diseño de habitación guardado.", "Room layout saved.")), true);
}

void SupportGame::ToggleHomeObjectsDrawer() {
    if (screenState_ == GameScreenState::CityLocationView) {
        isHomeObjectsDrawerOpen_ = false;
        return;
    }
    isHomeObjectsDrawerOpen_ = !isHomeObjectsDrawerOpen_;
    if (isHomeObjectsDrawerOpen_) {
        isHomeEditMode_ = false;
        isHomeBuildMode_ = false;
        selectedEditObject_ = -1;
    }
}

void SupportGame::AdjustHomeZoom(const float deltaZoom) {
    homeZoomLevel_ = std::clamp(homeZoomLevel_ + deltaZoom, 0.75F, 2.0F);
}

void SupportGame::ResetHomePlacements() {
    homePlacements_ = GetDefaultHomePlacements();
    selectedEditObject_ = -1;
    if (isHomeBuildMode_) {
        ResetHomeConstruction();
        SetFeedback(std::string(PickLangText(language_,
            "Construcción de la casa restaurada.",
            "House construction reset to default.")), true);
    } else {
        SetFeedback(std::string(PickLangText(language_,
            "Posiciones originales restauradas.",
            "Original positions restored.")), true);
    }
}

void SupportGame::UpdateHomeEditCursor(const int roomOffsetX, const int roomOffsetY) {
    if (!isHomeEditMode_ || selectedEditObject_ < 0 ||
        static_cast<std::size_t>(selectedEditObject_) >= kHomePlacementCount) {
        return;
    }
    HomeObjectPlacement& placement = homePlacements_[static_cast<std::size_t>(selectedEditObject_)];
    const HomeFootprint footprint = GetHomeObjectFootprint(selectedEditObject_, placement.rotationStep);
    const PointInt cursorTile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const int centeredU = cursorTile.posX - (footprint.spanU - 1) / 2;
    const int centeredV = cursorTile.posY - (footprint.spanV - 1) / 2;
    placement.tileU = std::clamp(centeredU, 0, std::max(0, homeGridWidth_ - footprint.spanU));
    placement.tileV = std::clamp(centeredV, 0, std::max(0, homeGridDepth_ - footprint.spanV));
}

bool SupportGame::IsStandingHomeObjectVisible(const int objectKind) const noexcept {
    if (objectKind < 0 || static_cast<std::size_t>(objectKind) >= kHomePlacementCount) {
        return false;
    }
    if (objectKind < static_cast<int>(kHomeItemCount)) {
        return IsStandaloneBuilder()
            ? IsHomeItemOwned(static_cast<HomeItemKind>(objectKind))
            : CanUseHomeItemInRoom(static_cast<HomeItemKind>(objectKind));
    }
    if (objectKind == kHomePlacementCharacter) {
        return IsCharacterInHome();
    }
    return !IsStandaloneBuilder() || IsBuilderLaptopChairShown();
}

bool SupportGame::DoesObjectFootprintCollide(const int objectKind,
                                             const int tileU,
                                             const int tileV,
                                             const int rotationStep) const noexcept {
    const HomeFootprint foot = (objectKind >= 0)
        ? GetHomeObjectFootprint(objectKind, rotationStep)
        : HomeFootprint{1, 1};
    if (tileU < 0 || tileV < 0 ||
        tileU + foot.spanU > homeGridWidth_ ||
        tileV + foot.spanV > homeGridDepth_) {
        return true;
    }
    // EN: Floor rugs (WovenRug) sit under standing furniture and do not collide with them
    // ES: Las alfombras (WovenRug) van debajo de los muebles y no colisionan con ellos
    if (objectKind == static_cast<int>(HomeItemKind::WovenRug)) {
        return false;
    }
    // EN: Reject footprints that cross an interior wall segment
    // ES: Rechaza huellas que atraviesen una pared interior
    for (int u = tileU; u < tileU + foot.spanU; ++u) {
        for (int v = tileV + 1; v < tileV + foot.spanV; ++v) {
            if (GetHomeWallU(v, u).kind != WallSegmentKind::None) {
                return true;
            }
        }
    }
    for (int v = tileV; v < tileV + foot.spanV; ++v) {
        for (int u = tileU + 1; u < tileU + foot.spanU; ++u) {
            if (GetHomeWallV(u, v).kind != WallSegmentKind::None) {
                return true;
            }
        }
    }

    auto rectsOverlap = [](const int aU, const int aV, const int aSpanU, const int aSpanV,
                           const int bU, const int bV, const int bSpanU, const int bSpanV) noexcept -> bool {
        return aU < bU + bSpanU && aU + aSpanU > bU &&
               aV < bV + bSpanV && aV + aSpanV > bV;
    };

    for (int otherIdx = 0; otherIdx < static_cast<int>(kHomePlacementCount); ++otherIdx) {
        if (otherIdx == objectKind || !IsStandingHomeObjectVisible(otherIdx)) {
            continue;
        }
        if (otherIdx == static_cast<int>(HomeItemKind::WovenRug) ||
            otherIdx == static_cast<int>(HomeItemKind::NightWindow)) {
            continue;
        }
        // EN: Laptop is allowed to rest on top of ProDeskPc
        // ES: La laptop puede colocarse encima del escritorio ProDeskPc
        if ((objectKind == kHomePlacementLaptop && otherIdx == static_cast<int>(HomeItemKind::ProDeskPc)) ||
            (objectKind == static_cast<int>(HomeItemKind::ProDeskPc) && otherIdx == kHomePlacementLaptop)) {
            continue;
        }
        const HomeObjectPlacement& otherPos = homePlacements_[static_cast<std::size_t>(otherIdx)];
        const HomeFootprint otherFoot = GetHomeObjectFootprint(otherIdx, otherPos.rotationStep);
        if (rectsOverlap(tileU, tileV, foot.spanU, foot.spanV,
                         otherPos.tileU, otherPos.tileV, otherFoot.spanU, otherFoot.spanV)) {
            return true;
        }
    }
    for (std::size_t customIdx = 0; customIdx < customSpriteObjects_.size(); ++customIdx) {
        if (objectKind < 0 && static_cast<int>(customIdx) == selectedCustomObjectIndex_) {
            continue;
        }
        const CustomSpriteObjectPlacement& customObj = customSpriteObjects_[customIdx];
        if (rectsOverlap(tileU, tileV, foot.spanU, foot.spanV,
                         customObj.tileU, customObj.tileV, 1, 1)) {
            return true;
        }
    }
    return false;
}

bool SupportGame::DoesStructureEdgeCollide(const HomeWallEdgeTarget& edgeTarget,
                                           const WallSegmentKind wallKind) const noexcept {
    if (!edgeTarget.isValid || wallKind == WallSegmentKind::None) {
        return false;
    }
    if (wallKind == WallSegmentKind::ColumnWall) {
        const int tileU = edgeTarget.isVerticalV ? edgeTarget.edgeIndex : edgeTarget.spanIndex;
        const int tileV = edgeTarget.isVerticalV ? edgeTarget.spanIndex : edgeTarget.edgeIndex;
        return DoesObjectFootprintCollide(-1, tileU, tileV, 0);
    }
    auto tileOccupiedByStanding = [&](const int checkU, const int checkV) noexcept -> bool {
        if (checkU < 0 || checkU >= homeGridWidth_ || checkV < 0 || checkV >= homeGridDepth_) {
            return false;
        }
        for (int objIdx = 0; objIdx < static_cast<int>(kHomePlacementCount); ++objIdx) {
            if (!IsStandingHomeObjectVisible(objIdx) ||
                objIdx == static_cast<int>(HomeItemKind::WovenRug) ||
                objIdx == static_cast<int>(HomeItemKind::NightWindow)) {
                continue;
            }
            const HomeObjectPlacement& pos = homePlacements_[static_cast<std::size_t>(objIdx)];
            const HomeFootprint foot = GetHomeObjectFootprint(objIdx, pos.rotationStep);
            if (checkU >= pos.tileU && checkU < pos.tileU + foot.spanU &&
                checkV >= pos.tileV && checkV < pos.tileV + foot.spanV) {
                return true;
            }
        }
        for (const CustomSpriteObjectPlacement& customObj : customSpriteObjects_) {
            if (customObj.tileU == checkU && customObj.tileV == checkV) {
                return true;
            }
        }
        return false;
    };
    if (wallKind == WallSegmentKind::FireplaceWall) {
        const int fpU = edgeTarget.isVerticalV
            ? std::clamp(edgeTarget.edgeIndex, 0, homeGridWidth_ - 1)
            : edgeTarget.spanIndex;
        const int fpV = edgeTarget.isVerticalV
            ? edgeTarget.spanIndex
            : std::clamp(edgeTarget.edgeIndex, 0, homeGridDepth_ - 1);
        if (tileOccupiedByStanding(fpU, fpV)) {
            return true;
        }
    }
    // EN: Check if an interior wall edge cuts through any multi-tile standing object's footprint
    // ES: Verifica si una pared interior atraviesa la huella de algún objeto en el suelo
    const bool isInterior = edgeTarget.isVerticalV
        ? (edgeTarget.edgeIndex > 0 && edgeTarget.edgeIndex < homeGridWidth_)
        : (edgeTarget.edgeIndex > 0 && edgeTarget.edgeIndex < homeGridDepth_);
    if (!isInterior) {
        return false;
    }
    for (int objIdx = 0; objIdx < static_cast<int>(kHomePlacementCount); ++objIdx) {
        if (!IsStandingHomeObjectVisible(objIdx) ||
            objIdx == static_cast<int>(HomeItemKind::WovenRug) ||
            objIdx == static_cast<int>(HomeItemKind::NightWindow)) {
            continue;
        }
        const HomeObjectPlacement& pos = homePlacements_[static_cast<std::size_t>(objIdx)];
        const HomeFootprint foot = GetHomeObjectFootprint(objIdx, pos.rotationStep);
        if (edgeTarget.isVerticalV) {
            if (pos.tileU < edgeTarget.edgeIndex && pos.tileU + foot.spanU > edgeTarget.edgeIndex &&
                pos.tileV <= edgeTarget.spanIndex && pos.tileV + foot.spanV > edgeTarget.spanIndex) {
                return true;
            }
        } else {
            if (pos.tileV < edgeTarget.edgeIndex && pos.tileV + foot.spanV > edgeTarget.edgeIndex &&
                pos.tileU <= edgeTarget.spanIndex && pos.tileU + foot.spanU > edgeTarget.spanIndex) {
                return true;
            }
        }
    }
    return false;
}

void SupportGame::PlaceHeldHomeObject(const int roomOffsetX, const int roomOffsetY) {
    if (!isHomeEditMode_) {
        return;
    }
    if (!IsRoomOffsetInsideIsoGrid(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_)) {
        SetFeedback(std::string(PickLangText(language_,
            "No puedes colocar esto aquí.",
            "You cannot place this here.")), false);
        return;
    }
    if (selectedEditObject_ >= 0) {
        HomeObjectPlacement candidate = homePlacements_[static_cast<std::size_t>(selectedEditObject_)];
        const HomeFootprint footprint = GetHomeObjectFootprint(selectedEditObject_, candidate.rotationStep);
        const PointInt cursorTile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
        const int centeredU = cursorTile.posX - (footprint.spanU - 1) / 2;
        const int centeredV = cursorTile.posY - (footprint.spanV - 1) / 2;
        const int targetU = std::clamp(centeredU, 0, std::max(0, homeGridWidth_ - footprint.spanU));
        const int targetV = std::clamp(centeredV, 0, std::max(0, homeGridDepth_ - footprint.spanV));
        if (DoesObjectFootprintCollide(selectedEditObject_, targetU, targetV, candidate.rotationStep)) {
            SetFeedback(std::string(PickLangText(language_,
                "Espacio ocupado: no puedes colocar dos objetos en el mismo lugar.",
                "Space occupied: cannot place two objects in the same spot.")), false);
            return;
        }
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        UpdateHomeEditCursor(roomOffsetX, roomOffsetY);
        lastEditedObject_ = selectedEditObject_;
        selectedEditObject_ = -1;
        CommitImmediateRoomCommand(beforeState, "Move Object");
        SetFeedback(std::string(PickLangText(language_,
            "Objeto colocado! Presiona R para rotar o elige otro.",
            "Object placed! Press R to rotate or pick another.")), true);
        return;
    }
    if (selectedCustomObjectIndex_ >= 0 &&
        selectedCustomObjectIndex_ < static_cast<int>(customSpriteObjects_.size())) {
        const PointInt cursorTile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
        const int targetU = std::clamp(cursorTile.posX, 0, homeGridWidth_ - 1);
        const int targetV = std::clamp(cursorTile.posY, 0, homeGridDepth_ - 1);
        if (DoesObjectFootprintCollide(-1, targetU, targetV, 0)) {
            SetFeedback(std::string(PickLangText(language_,
                "Espacio ocupado: no puedes colocar dos objetos en el mismo lugar.",
                "Space occupied: cannot place two objects in the same spot.")), false);
            return;
        }
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        CustomSpriteObjectPlacement& customObj =
            customSpriteObjects_[static_cast<std::size_t>(selectedCustomObjectIndex_)];
        customObj.tileU = targetU;
        customObj.tileV = targetV;
        CommitImmediateRoomCommand(beforeState, "Move Sprite");
        SetFeedback(std::string(PickLangText(language_, "Sprite movido!", "Sprite moved!")), true);
    }
}

void SupportGame::RotateHeldHomeObject() {
    if (!isHomeEditMode_) {
        return;
    }
    if (selectedCustomObjectIndex_ >= 0 &&
        selectedCustomObjectIndex_ < static_cast<int>(customSpriteObjects_.size())) {
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        CustomSpriteObjectPlacement& customObj =
            customSpriteObjects_[static_cast<std::size_t>(selectedCustomObjectIndex_)];
        customObj.rotationStep = (customObj.rotationStep + 1) % 4;
        CommitImmediateRoomCommand(beforeState, "Rotate Sprite");
        SetFeedback(std::string(PickLangText(language_, "Sprite rotado!", "Sprite rotated!")), true);
        return;
    }
    const int targetIdx = (selectedEditObject_ >= 0) ? selectedEditObject_ : lastEditedObject_;
    if (targetIdx < 0 || static_cast<std::size_t>(targetIdx) >= kHomePlacementCount) {
        return;
    }
    HomeObjectPlacement& placement = homePlacements_[static_cast<std::size_t>(targetIdx)];
    const int nextRot = (placement.rotationStep + 1) % 4;
    const HomeFootprint footprint = GetHomeObjectFootprint(targetIdx, nextRot);
    const int nextU = std::clamp(placement.tileU, 0, std::max(0, homeGridWidth_ - footprint.spanU));
    const int nextV = std::clamp(placement.tileV, 0, std::max(0, homeGridDepth_ - footprint.spanV));
    if (selectedEditObject_ < 0 &&
        DoesObjectFootprintCollide(targetIdx, nextU, nextV, nextRot)) {
        SetFeedback(std::string(PickLangText(language_,
            "No hay espacio para rotar aquí.",
            "Not enough space to rotate here.")), false);
        return;
    }
    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
    placement.rotationStep = nextRot;
    placement.tileU = nextU;
    placement.tileV = nextV;
    CommitImmediateRoomCommand(beforeState, "Rotate Object");
    SetFeedback(std::string(PickLangText(language_, "Objeto rotado (", "Object rotated (")) +
                    std::to_string(placement.rotationStep * 90) + "°)!", true);
}

void SupportGame::AdjustHeldHomeObjectLayer(const int deltaLayer) {
    if (!isHomeEditMode_) {
        return;
    }
    if (selectedCustomObjectIndex_ >= 0 &&
        selectedCustomObjectIndex_ < static_cast<int>(customSpriteObjects_.size())) {
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        int& layerRef = customSpriteObjects_[static_cast<std::size_t>(selectedCustomObjectIndex_)].layerOffset;
        layerRef = std::clamp(layerRef + deltaLayer, -4, 4);
        CommitImmediateRoomCommand(beforeState, "Layer Sprite");
        SetFeedback(std::string(deltaLayer > 0
                            ? PickLangText(language_, "Capa adelante (", "Layer forward (")
                            : PickLangText(language_, "Capa atrás (", "Layer backward (")) +
                        std::to_string(layerRef) + ").", true);
        return;
    }
    const int targetIdx = (selectedEditObject_ >= 0) ? selectedEditObject_ : lastEditedObject_;
    if (targetIdx < 0 || static_cast<std::size_t>(targetIdx) >= kHomePlacementCount) {
        return;
    }
    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
    int& layerRef = homePlacements_[static_cast<std::size_t>(targetIdx)].layerOffset;
    layerRef = std::clamp(layerRef + deltaLayer, -4, 4);
    CommitImmediateRoomCommand(beforeState, "Layer Object");
    SetFeedback(std::string(deltaLayer > 0
                        ? PickLangText(language_, "Capa adelante (", "Layer forward (")
                        : PickLangText(language_, "Capa atrás (", "Layer backward (")) +
                    std::to_string(layerRef) + ").",
                true);
}

HomeObjectPlacement SupportGame::GetHomePlacementByIndex(const int placementIndex) const noexcept {
    if (placementIndex < 0 || static_cast<std::size_t>(placementIndex) >= kHomePlacementCount) {
        return HomeObjectPlacement{1, 1, 0};
    }
    return homePlacements_[static_cast<std::size_t>(placementIndex)];
}

HomeObjectPlacement SupportGame::GetHomeObjectPlacement(const HomeItemKind itemKind) const noexcept {
    return GetHomePlacementByIndex(static_cast<int>(itemKind));
}

void SupportGame::ResetHomeConstruction() {
    // EN: Reset all 9x9 floor tiles to inherit the global floor and build default back walls
    // ES: Reinicia las 81 baldosas al piso global y construye las paredes traseras por defecto
    for (auto& tileCol : homeTileFloors_) {
        tileCol.fill(TileFloorKind::InheritGlobal);
    }
    for (auto& spriteCol : homeCustomTileSprites_) {
        spriteCol.fill(0);
    }
    for (auto& tintCol : homeTileTints_) {
        tintCol.fill(ColorRGBA{255, 255, 255, 255});
    }
    homeObjectCustomSprites_.fill(0);
    homeObjectTints_.fill(ColorRGBA{255, 255, 255, 255});
    customSpriteObjects_.clear();
    selectedCustomObjectIndex_ = -1;
    for (auto& wallRow : homeWallsU_) {
        wallRow.fill(HomeWallSegment{WallSegmentKind::None, WallpaperStyleKind::CreamPlaster, 0, 0});
    }
    for (auto& wallRow : homeWallsV_) {
        wallRow.fill(HomeWallSegment{WallSegmentKind::None, WallpaperStyleKind::CreamPlaster, 0, 0});
    }
    if (!isRoomOpenArea_) {
        for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
            homeWallsU_[0][static_cast<std::size_t>(spanIdx)] =
                HomeWallSegment{WallSegmentKind::SolidWall, WallpaperStyleKind::CreamPlaster};
        }
        for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
            homeWallsV_[0][static_cast<std::size_t>(spanIdx)] =
                HomeWallSegment{WallSegmentKind::SolidWall, WallpaperStyleKind::CreamPlaster};
        }
    }
    hoveredBuildEdge_ = HomeWallEdgeTarget{};
    hoveredBuildTile_ = PointInt{0, 0};
}

void SupportGame::FocusBuilderGridInput(const BuilderGridInputField field) {
    if (builderGridFocusedField_ != BuilderGridInputField::None &&
        builderGridFocusedField_ != field) {
        CommitBuilderGridInput();
    }
    builderGridFocusedField_ = field;
    if (field == BuilderGridInputField::WidthX) {
        builderGridInputText_ = std::to_string(homeGridWidth_);
    } else if (field == BuilderGridInputField::DepthY) {
        builderGridInputText_ = std::to_string(homeGridDepth_);
    } else {
        builderGridInputText_.clear();
    }
}

void SupportGame::CommitBuilderGridInput() {
    if (builderGridFocusedField_ == BuilderGridInputField::None) {
        return;
    }
    const BuilderGridInputField field = builderGridFocusedField_;
    builderGridFocusedField_ = BuilderGridInputField::None;
    if (builderGridInputText_.empty()) {
        return;
    }
    int parsedValue = 0;
    for (const char digitChar : builderGridInputText_) {
        if (digitChar >= '0' && digitChar <= '9') {
            parsedValue = parsedValue * 10 + (digitChar - '0');
        }
    }
    builderGridInputText_.clear();
    if (parsedValue <= 0) {
        return;
    }
    if (field == BuilderGridInputField::WidthX) {
        SetRoomGridSize(parsedValue, homeGridDepth_);
    } else if (field == BuilderGridInputField::DepthY) {
        SetRoomGridSize(homeGridWidth_, parsedValue);
    }
}

void SupportGame::AppendBuilderGridInputChar(const char digitChar) {
    if (builderGridFocusedField_ == BuilderGridInputField::None ||
        digitChar < '0' || digitChar > '9') {
        return;
    }
    if (builderGridInputText_.size() < 2U) {
        builderGridInputText_.push_back(digitChar);
    }
}

void SupportGame::BackspaceBuilderGridInput() {
    if (builderGridFocusedField_ != BuilderGridInputField::None && !builderGridInputText_.empty()) {
        builderGridInputText_.pop_back();
    }
}

void SupportGame::SetRoomGridSize(const int newGridWidth, const int newGridDepth) {
    const int clampedW = std::clamp(newGridWidth, kMinHomeGridTiles, kMaxHomeGridTiles);
    const int clampedD = std::clamp(newGridDepth, kMinHomeGridTiles, kMaxHomeGridTiles);
    if (clampedW == homeGridWidth_ && clampedD == homeGridDepth_) {
        return;
    }
    const int oldW = homeGridWidth_;
    const int oldD = homeGridDepth_;
    homeGridWidth_ = clampedW;
    homeGridDepth_ = clampedD;

    // EN: Clear walls outside the new perimeter and extend back walls when expanding
    // ES: Limpia paredes fuera del nuevo perímetro y extiende paredes traseras al agrandar
    for (int edgeIdx = 0; edgeIdx < kHomeWallEdgeLines; ++edgeIdx) {
        for (int spanIdx = 0; spanIdx < kMaxHomeGridTiles; ++spanIdx) {
            if (edgeIdx > homeGridDepth_ || spanIdx >= homeGridWidth_) {
                homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)] =
                    HomeWallSegment{};
            }
            if (edgeIdx > homeGridWidth_ || spanIdx >= homeGridDepth_) {
                homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)] =
                    HomeWallSegment{};
            }
        }
    }
    if (!isRoomOpenArea_) {
        for (int spanIdx = oldW; spanIdx < homeGridWidth_; ++spanIdx) {
            auto& backU = homeWallsU_[0][static_cast<std::size_t>(spanIdx)];
            if (backU.kind == WallSegmentKind::None) {
                backU = HomeWallSegment{WallSegmentKind::SolidWall, selectedWallpaper_};
            }
        }
        for (int spanIdx = oldD; spanIdx < homeGridDepth_; ++spanIdx) {
            auto& backV = homeWallsV_[0][static_cast<std::size_t>(spanIdx)];
            if (backV.kind == WallSegmentKind::None) {
                backV = HomeWallSegment{WallSegmentKind::SolidWall, selectedWallpaper_};
            }
        }
    }

    // EN: Clamp all furniture placements within the new room dimensions
    // ES: Ajusta las posiciones de todos los muebles dentro de las nuevas dimensiones
    for (std::size_t objIdx = 0; objIdx < kHomePlacementCount; ++objIdx) {
        HomeObjectPlacement& placement = homePlacements_[objIdx];
        const HomeFootprint foot = GetHomeObjectFootprint(static_cast<int>(objIdx), placement.rotationStep);
        placement.tileU = std::clamp(placement.tileU, 0, std::max(0, homeGridWidth_ - foot.spanU));
        placement.tileV = std::clamp(placement.tileV, 0, std::max(0, homeGridDepth_ - foot.spanV));
    }

    hoveredBuildEdge_ = HomeWallEdgeTarget{};
    hoveredBuildTile_ = PointInt{0, 0};
    SetFeedback(std::string(PickLangText(language_, "Tamaño del lugar: ", "Room size: ")) +
                    std::to_string(homeGridWidth_) + "x" + std::to_string(homeGridDepth_),
                true);
}

void SupportGame::ToggleRoomOpenArea() {
    isRoomOpenArea_ = !isRoomOpenArea_;
    if (isRoomOpenArea_) {
        // EN: Remove perimeter back walls so the place becomes open-air
        // ES: Quita las paredes perimetrales traseras para convertirlo en lugar abierto
        for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
            auto& wallU = homeWallsU_[0][static_cast<std::size_t>(spanIdx)];
            if (wallU.kind == WallSegmentKind::SolidWall) {
                wallU.kind = WallSegmentKind::None;
            }
        }
        for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
            auto& wallV = homeWallsV_[0][static_cast<std::size_t>(spanIdx)];
            if (wallV.kind == WallSegmentKind::SolidWall) {
                wallV.kind = WallSegmentKind::None;
            }
        }
    } else {
        for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
            auto& wallU = homeWallsU_[0][static_cast<std::size_t>(spanIdx)];
            if (wallU.kind == WallSegmentKind::None) {
                wallU = HomeWallSegment{WallSegmentKind::SolidWall, selectedWallpaper_};
            }
        }
        for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
            auto& wallV = homeWallsV_[0][static_cast<std::size_t>(spanIdx)];
            if (wallV.kind == WallSegmentKind::None) {
                wallV = HomeWallSegment{WallSegmentKind::SolidWall, selectedWallpaper_};
            }
        }
    }
    SetFeedback(std::string(isRoomOpenArea_
        ? PickLangText(language_, "Lugar Abierto activo (sin paredes cerradas).", "Open-Air Place active (no closed walls).")
        : PickLangText(language_, "Habitación Cerrada activa (con paredes traseras).", "Closed Room active (with back walls).")),
        true);
}

void SupportGame::ApplyRoomPlaceTemplate(const int templateIndex) {
    for (auto& tileCol : homeTileFloors_) {
        tileCol.fill(TileFloorKind::InheritGlobal);
    }
    for (auto& spriteCol : homeCustomTileSprites_) {
        spriteCol.fill(0);
    }
    for (auto& tintCol : homeTileTints_) {
        tintCol.fill(ColorRGBA{255, 255, 255, 255});
    }
    homeObjectCustomSprites_.fill(0);
    homeObjectTints_.fill(ColorRGBA{255, 255, 255, 255});
    customSpriteObjects_.clear();
    selectedCustomObjectIndex_ = -1;
    for (auto& wallRow : homeWallsU_) {
        wallRow.fill(HomeWallSegment{WallSegmentKind::None, WallpaperStyleKind::CreamPlaster, 0, 0});
    }
    for (auto& wallRow : homeWallsV_) {
        wallRow.fill(HomeWallSegment{WallSegmentKind::None, WallpaperStyleKind::CreamPlaster, 0, 0});
    }

    if (templateIndex == 1) {
        // EN: Open Park template (12x12 grass lawn, stone paths, central fountain, corner columns)
        // ES: Plantilla Parque Abierto (12x12 césped, senderos de piedra, fuente central, columnas)
        isRoomOpenArea_ = true;
        homeGridWidth_ = 12;
        homeGridDepth_ = 12;
        for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
            for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                const bool isCrossPath = (tileU == 5 || tileU == 6 || tileV == 5 || tileV == 6);
                const bool isFountain = (tileU >= 5 && tileU <= 6 && tileV >= 5 && tileV <= 6);
                homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] =
                    isFountain ? TileFloorKind::WaterPool
                               : (isCrossPath ? TileFloorKind::Cobblestone : TileFloorKind::GrassTurf);
            }
        }
        homeWallsU_[0][0] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        homeWallsU_[0][homeGridWidth_ - 1] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        homeWallsV_[0][homeGridDepth_ - 1] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        SetFeedback(std::string(PickLangText(language_, "Plantilla Parque Abierto (12x12) aplicada!", "Open Park (12x12) template applied!")), true);
    } else if (templateIndex == 2) {
        // EN: Open Stadium template (16x14 turf pitch + perimeter running track + floodlight columns)
        // ES: Plantilla Estadio Abierto (16x14 cancha de césped + pista perimetral + columnas)
        isRoomOpenArea_ = true;
        homeGridWidth_ = 16;
        homeGridDepth_ = 14;
        for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
            for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                const bool isTrack = (tileU <= 1 || tileU >= homeGridWidth_ - 2 ||
                                      tileV <= 1 || tileV >= homeGridDepth_ - 2);
                homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] =
                    isTrack ? TileFloorKind::StadiumTrack : TileFloorKind::GrassTurf;
            }
        }
        homeWallsU_[0][0] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        homeWallsU_[0][homeGridWidth_ - 1] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        homeWallsU_[homeGridDepth_][0] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        homeWallsU_[homeGridDepth_][homeGridWidth_ - 1] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        SetFeedback(std::string(PickLangText(language_, "Plantilla Estadio Abierto (16x14) aplicada!", "Open Stadium (16x14) template applied!")), true);
    } else if (templateIndex == 3) {
        // EN: Open-Air Cafeteria Terrace template (10x10 terracotta/wood + low railings + archway)
        // ES: Plantilla Cafetería / Terraza Abierta (10x10 terracota/madera + barandas + arco)
        isRoomOpenArea_ = true;
        homeGridWidth_ = 10;
        homeGridDepth_ = 10;
        for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
            for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] =
                    (tileU < 3) ? TileFloorKind::OakWood : TileFloorKind::Terracotta;
            }
        }
        for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
            homeWallsU_[0][static_cast<std::size_t>(spanIdx)] =
                HomeWallSegment{(spanIdx == 4) ? WallSegmentKind::ArchWall : WallSegmentKind::HalfWall,
                                WallpaperStyleKind::WarmBrick};
        }
        for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
            homeWallsV_[0][static_cast<std::size_t>(spanIdx)] =
                HomeWallSegment{WallSegmentKind::HalfWall, WallpaperStyleKind::WarmBrick};
        }
        SetFeedback(std::string(PickLangText(language_, "Plantilla Cafetería Abierta (10x10) aplicada!", "Open Cafeteria (10x10) template applied!")), true);
    } else {
        // EN: Standard Closed Room template (9x9)
        // ES: Plantilla Habitación Cerrada estándar (9x9)
        isRoomOpenArea_ = false;
        homeGridWidth_ = kHomeGridTiles;
        homeGridDepth_ = kHomeGridTiles;
        ResetHomeConstruction();
        SetFeedback(std::string(PickLangText(language_, "Plantilla Habitación Cerrada (9x9) aplicada!", "Closed Room (9x9) template applied!")), true);
    }

    for (std::size_t objIdx = 0; objIdx < kHomePlacementCount; ++objIdx) {
        HomeObjectPlacement& placement = homePlacements_[objIdx];
        const HomeFootprint foot = GetHomeObjectFootprint(static_cast<int>(objIdx), placement.rotationStep);
        placement.tileU = std::clamp(placement.tileU, 0, std::max(0, homeGridWidth_ - foot.spanU));
        placement.tileV = std::clamp(placement.tileV, 0, std::max(0, homeGridDepth_ - foot.spanV));
    }
    hoveredBuildEdge_ = HomeWallEdgeTarget{};
    hoveredBuildTile_ = PointInt{0, 0};
}

void SupportGame::ToggleHomeBuildMode() {
    if (screenState_ == GameScreenState::CityLocationView) {
        isHomeBuildMode_ = false;
        return;
    }
    const bool wasEditingAny = isHomeEditMode_;
    isHomeBuildMode_ = !isHomeBuildMode_;
    if (isHomeBuildMode_) {
        isHomeEditMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
        selectedEditObject_ = -1;
        ResetHomeStagePan();
        if (!IsStandaloneBuilder() && !wasEditingAny) {
            homeEditLoadingSeconds_ = 0.70F;
        }
    } else {
        homeEditLoadingSeconds_ = 0.0F;
        ResetHomeStagePan();
    }
    SetFeedback(std::string(isHomeBuildMode_
        ? PickLangText(language_,
                       "Modo Construcción activo: agrega paredes, columnas, ventanas, puertas, tapiz y baldosas!",
                       "Build Mode active: add walls, columns, windows, doors, wallpaper, and floor tiles!")
        : PickLangText(language_, "Construcción guardada.", "Construction saved.")), true);
}

void SupportGame::ToggleCreativeBuildFree() {
    creativeBuildFree_ = !creativeBuildFree_;
    SetFeedback(std::string(creativeBuildFree_
        ? PickLangText(language_,
                       "Modo Creativo activo: construcción y objetos gratis y desbloqueados!",
                       "Creative Mode active: free construction and all objects unlocked!")
        : PickLangText(language_,
                       "Modo Creativo desactivado: costos normales de tienda.",
                       "Creative Mode off: standard shop pricing.")), true);
}

bool SupportGame::IsFreeConstructionActive() const noexcept {
    // EN: Always allow free construction in Room Builder, Creation Mode, or from Title Screen editor
    // ES: Permitir construcción libre en Constructor, Modo Creación o desde el Menú Principal
    return creativeBuildFree_ ||
           screenState_ == GameScreenState::RoomBuilder ||
           homeReturnState_ == GameScreenState::CreationMode ||
           homeReturnState_ == GameScreenState::TitleScreen;
}

bool SupportGame::CanUseHomeItemInRoom(const HomeItemKind itemKind) const noexcept {
    return IsFreeConstructionActive() || IsHomeItemOwned(itemKind);
}

void SupportGame::SelectHomeBuildCategory(const HomeBuildCategory buildCategory) {
    homeBuildCategory_ = buildCategory;
}

void SupportGame::SelectHomeBuildTool(const int toolIndex) {
    if (homeBuildCategory_ == HomeBuildCategory::Structure) {
        const auto catalog = GetWallBuildCatalog();
        if (toolIndex >= 0 && static_cast<std::size_t>(toolIndex) < catalog.size()) {
            selectedWallTool_ = catalog[static_cast<std::size_t>(toolIndex)].wallKind;
        }
    } else if (homeBuildCategory_ == HomeBuildCategory::Wallpaper) {
        const auto catalog = GetWallpaperCatalog();
        if (toolIndex >= 0 && static_cast<std::size_t>(toolIndex) < catalog.size()) {
            selectedWallpaper_ = catalog[static_cast<std::size_t>(toolIndex)].wallpaperKind;
        }
    } else if (homeBuildCategory_ == HomeBuildCategory::FloorTiles) {
        const auto catalog = GetTileFloorCatalog();
        if (toolIndex >= 0 && static_cast<std::size_t>(toolIndex) < catalog.size()) {
            selectedTileFloor_ = catalog[static_cast<std::size_t>(toolIndex)].tileKind;
        }
    } else {
        SelectCustomSpriteSlot(toolIndex);
    }
}

HomeWallEdgeTarget SupportGame::FindBestWallEdgeAt(const int roomOffsetX,
                                                   const int roomOffsetY,
                                                   const bool requireExistingWall,
                                                   const bool targetFloorPlaneOnly) const {
    int bestDistSq = 32 * 32;
    HomeWallEdgeTarget bestEdge{};
    double bestFaceDepth = -1.0;
    HomeWallEdgeTarget bestFaceEdge{};

    auto evaluateEdge = [&](const bool isVerticalV, const int edgeIdx, const int spanIdx,
                            const HomeWallSegment& seg) {
        if (requireExistingWall && seg.kind == WallSegmentKind::None) {
            return;
        }
        const double startU = isVerticalV ? static_cast<double>(edgeIdx) : static_cast<double>(spanIdx);
        const double startV = isVerticalV ? static_cast<double>(spanIdx) : static_cast<double>(edgeIdx);
        const double endU = isVerticalV ? static_cast<double>(edgeIdx) : static_cast<double>(spanIdx + 1);
        const double endV = isVerticalV ? static_cast<double>(spanIdx + 1) : static_cast<double>(edgeIdx);
        const double midU = 0.5 * (startU + endU);
        const double midV = 0.5 * (startV + endV);

        // EN: Hit-test the actual rendered wall parallelogram and prioritize front-most depth
        // ES: Evalúa el paralelogramo real renderizado de la pared y prioriza la de mayor profundidad frontal
        if (!targetFloorPlaneOnly && seg.kind != WallSegmentKind::None) {
            const PointInt ptA = IsoGridEdgeToRoomOffset(startU, startV, homeGridWidth_, homeGridDepth_);
            const PointInt ptB = IsoGridEdgeToRoomOffset(endU, endV, homeGridWidth_, homeGridDepth_);
            const PointInt leftPt = (ptA.posX <= ptB.posX) ? ptA : ptB;
            const PointInt rightPt = (ptA.posX <= ptB.posX) ? ptB : ptA;
            if (roomOffsetX >= leftPt.posX && roomOffsetX <= rightPt.posX) {
                const int spanX = rightPt.posX - leftPt.posX;
                const double interpT = (spanX > 0)
                    ? static_cast<double>(roomOffsetX - leftPt.posX) / static_cast<double>(spanX)
                    : 0.0;
                const double baseY = static_cast<double>(leftPt.posY) +
                                     interpT * static_cast<double>(rightPt.posY - leftPt.posY);
                const int wallHeight = (seg.kind == WallSegmentKind::HalfWall)
                    ? kHomeHalfWallHeightPx
                    : kHomeWallHeightPx;
                if (static_cast<double>(roomOffsetY) >= (baseY - static_cast<double>(wallHeight)) &&
                    static_cast<double>(roomOffsetY) <= baseY) {
                    const double faceDepth = midU + midV;
                    if (faceDepth > bestFaceDepth) {
                        bestFaceDepth = faceDepth;
                        bestFaceEdge = HomeWallEdgeTarget{isVerticalV, edgeIdx, spanIdx, true};
                    }
                }
            }
        }

        const PointInt basePt = IsoGridEdgeToRoomOffset(midU, midV, homeGridWidth_, homeGridDepth_);
        const int targetHeight = (targetFloorPlaneOnly || seg.kind == WallSegmentKind::None)
            ? 0
            : (seg.kind == WallSegmentKind::HalfWall ? kHomeHalfWallHeightPx / 2 : kHomeWallHeightPx / 2);
        const int deltaX = roomOffsetX - basePt.posX;
        const int deltaY = roomOffsetY - (basePt.posY - targetHeight);
        const int distSq = deltaX * deltaX + deltaY * deltaY;
        if (distSq < bestDistSq) {
            bestDistSq = distSq;
            bestEdge = HomeWallEdgeTarget{isVerticalV, edgeIdx, spanIdx, true};
        }
    };

    const int maxEdgeU = (screenState_ == GameScreenState::PlayerHome) ? (homeGridDepth_ - 1) : homeGridDepth_;
    const int maxEdgeV = (screenState_ == GameScreenState::PlayerHome) ? (homeGridWidth_ - 1) : homeGridWidth_;
    for (int edgeIdx = 0; edgeIdx <= maxEdgeU; ++edgeIdx) {
        for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
            evaluateEdge(false, edgeIdx, spanIdx,
                         homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)]);
        }
    }
    for (int edgeIdx = 0; edgeIdx <= maxEdgeV; ++edgeIdx) {
        for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
            evaluateEdge(true, edgeIdx, spanIdx,
                         homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)]);
        }
    }
    return bestFaceEdge.isValid ? bestFaceEdge : bestEdge;
}

void SupportGame::UpdateHomeBuildCursor(const int roomOffsetX, const int roomOffsetY) {
    if (!isHomeBuildMode_) {
        return;
    }
    hoveredBuildTile_ = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);

    // EN: Find the nearest isometric wall edge; target wall mid-height only when editing existing walls
    // ES: Busca el borde más cercano; apunta a media altura solo al editar paredes existentes
    const bool requireExistingWall =
        (homeBuildCategory_ == HomeBuildCategory::Wallpaper) ||
        (homeBuildCategory_ == HomeBuildCategory::CustomSprites &&
         selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::WallpaperFace);
    const bool targetFloorPlaneOnly =
        (homeBuildCategory_ == HomeBuildCategory::Structure &&
         (selectedWallTool_ == WallSegmentKind::SolidWall ||
          selectedWallTool_ == WallSegmentKind::HalfWall ||
          selectedWallTool_ == WallSegmentKind::ColumnWall));
    hoveredBuildEdge_ = FindBestWallEdgeAt(roomOffsetX, roomOffsetY, requireExistingWall, targetFloorPlaneOnly);
}

void SupportGame::ApplyHomeBuildAt(const int roomOffsetX, const int roomOffsetY) {
    if (!isHomeBuildMode_) {
        return;
    }
    UpdateHomeBuildCursor(roomOffsetX, roomOffsetY);

    if (homeBuildCategory_ == HomeBuildCategory::CustomSprites) {
        if ((selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FreeObject ||
             selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FloorTile) &&
            !IsRoomOffsetInsideIsoGrid(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_)) {
            SetFeedback(std::string(PickLangText(language_,
                "No puedes colocar esto aquí.",
                "You cannot place this here.")), false);
            return;
        }
        const int tileU = std::clamp(hoveredBuildTile_.posX, 0, homeGridWidth_ - 1);
        const int tileV = std::clamp(hoveredBuildTile_.posY, 0, homeGridDepth_ - 1);
        auto commitCustomIfSingleClick = [&](const IsoRoomSceneData& beforeState, std::string label) {
            if (!hasActivePaintStroke_) {
                CommitImmediateRoomCommand(beforeState, std::move(label));
            }
        };
        if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FreeObject) {
            if (selectedCustomSpriteId_ <= 0) {
                SetFeedback(std::string(PickLangText(language_,
                    "Primero agrega o selecciona una imagen sprite.",
                    "Add or select a sprite image first.")), false);
                return;
            }
            const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
            for (std::size_t idx = 0; idx < customSpriteObjects_.size(); ++idx) {
                CustomSpriteObjectPlacement& existing = customSpriteObjects_[idx];
                if (existing.tileU == tileU && existing.tileV == tileV &&
                    existing.spriteId == selectedCustomSpriteId_) {
                    existing.tintColor = GetSelectedBuilderColor();
                    selectedCustomObjectIndex_ = static_cast<int>(idx);
                    commitCustomIfSingleClick(beforeState, "Tint Object Sprite");
                    SetFeedback(std::string(PickLangText(language_, "Sprite de objeto actualizado!", "Object sprite updated!")), true);
                    return;
                }
            }
            CustomSpriteObjectPlacement placement{};
            placement.spriteId = selectedCustomSpriteId_;
            placement.tileU = tileU;
            placement.tileV = tileV;
            placement.tintColor = GetSelectedBuilderColor();
            customSpriteObjects_.push_back(placement);
            selectedCustomObjectIndex_ = static_cast<int>(customSpriteObjects_.size()) - 1;
            commitCustomIfSingleClick(beforeState, "Place Object Sprite");
            SetFeedback(std::string(PickLangText(language_, "Sprite de objeto colocado!", "Object sprite placed!")), true);
            return;
        }
        if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FloorTile) {
            const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
            homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] = selectedCustomSpriteId_;
            homeTileTints_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] = GetSelectedBuilderColor();
            commitCustomIfSingleClick(beforeState, "Apply Floor Sprite");
            SetFeedback(std::string(PickLangText(language_,
                selectedCustomSpriteId_ > 0 ? "Sprite de suelo aplicado!" : "Sprite de suelo limpiado!",
                selectedCustomSpriteId_ > 0 ? "Floor sprite applied!" : "Floor sprite cleared!")), true);
            return;
        }
        if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::ReplaceHomeObject) {
            // EN: Find the front-most built-in object whose footprint covers the clicked cell
            // ES: Busca el objeto integrado más frontal cuya huella cubra la celda clicada
            int targetObj = -1;
            int bestDepth = -1;
            for (int objIdx = 0; objIdx < static_cast<int>(kHomePlacementCount); ++objIdx) {
                const bool visible = (objIdx < static_cast<int>(kHomeItemCount))
                    ? CanUseHomeItemInRoom(static_cast<HomeItemKind>(objIdx))
                    : ((objIdx == kHomePlacementCharacter)
                        ? IsCharacterInHome()
                        : (!IsStandaloneBuilder() || IsBuilderLaptopChairShown()));
                if (!visible) {
                    continue;
                }
                const HomeObjectPlacement& pos = homePlacements_[static_cast<std::size_t>(objIdx)];
                const HomeFootprint foot = GetHomeObjectFootprint(objIdx, pos.rotationStep);
                if (tileU >= pos.tileU && tileU < pos.tileU + foot.spanU &&
                    tileV >= pos.tileV && tileV < pos.tileV + foot.spanV) {
                    const int depthScore = 2 * (pos.tileU + pos.tileV) + foot.spanU + foot.spanV + 4 * pos.layerOffset;
                    if (depthScore >= bestDepth) {
                        bestDepth = depthScore;
                        targetObj = objIdx;
                    }
                }
            }
            if (targetObj < 0) {
                targetObj = (selectedEditObject_ >= 0) ? selectedEditObject_ : lastEditedObject_;
            }
            if (targetObj < 0 || targetObj >= static_cast<int>(kHomePlacementCount)) {
                SetFeedback(std::string(PickLangText(language_,
                    "Haz clic sobre un objeto para reemplazarlo.",
                    "Click on an object to replace it.")), false);
                return;
            }
            const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
            homeObjectCustomSprites_[static_cast<std::size_t>(targetObj)] = selectedCustomSpriteId_;
            commitCustomIfSingleClick(beforeState, "Replace Object Sprite");
            SetFeedback(std::string(PickLangText(language_,
                selectedCustomSpriteId_ > 0 ? "Sprite de objeto base reemplazado!" : "Objeto base restaurado!",
                selectedCustomSpriteId_ > 0 ? "Base object sprite replaced!" : "Base object restored!")), true);
            return;
        }
        if (!hoveredBuildEdge_.isValid) {
            SetFeedback(std::string(PickLangText(language_,
                "Haz clic sobre un borde de cuadrícula o pared.",
                "Click on a grid edge or wall.")), false);
            return;
        }
        auto& customWallGrid = hoveredBuildEdge_.isVerticalV ? homeWallsV_ : homeWallsU_;
        HomeWallSegment& customSegRef = customWallGrid[static_cast<std::size_t>(hoveredBuildEdge_.edgeIndex)]
                                                      [static_cast<std::size_t>(hoveredBuildEdge_.spanIndex)];
        if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::WallSegment) {
            const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
            if (customSegRef.kind == WallSegmentKind::None) {
                customSegRef.kind = WallSegmentKind::SolidWall;
            }
            customSegRef.customWallSpriteId = selectedCustomSpriteId_;
            customSegRef.wallTint = GetSelectedBuilderColor();
            commitCustomIfSingleClick(beforeState, "Apply Wall Sprite");
            SetFeedback(std::string(PickLangText(language_,
                selectedCustomSpriteId_ > 0 ? "Sprite de pared aplicado!" : "Sprite de pared quitado!",
                selectedCustomSpriteId_ > 0 ? "Wall sprite applied!" : "Wall sprite cleared!")), true);
            return;
        }
        // WallpaperFace
        if (customSegRef.kind == WallSegmentKind::None) {
            SetFeedback(std::string(PickLangText(language_,
                "No puedes colocar esto aquí.",
                "You cannot place this here.")), false);
            return;
        }
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        customSegRef.customWallpaperSpriteId = selectedCustomSpriteId_;
        customSegRef.wallpaperTint = GetSelectedBuilderColor();
        commitCustomIfSingleClick(beforeState, "Apply Wallpaper Sprite");
        SetFeedback(std::string(PickLangText(language_,
            selectedCustomSpriteId_ > 0 ? "Sprite de tapiz aplicado!" : "Sprite de tapiz quitado!",
            selectedCustomSpriteId_ > 0 ? "Wallpaper sprite applied!" : "Wallpaper sprite cleared!")), true);
        return;
    }

    if (homeBuildCategory_ == HomeBuildCategory::FloorTiles) {
        if (!IsRoomOffsetInsideIsoGrid(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_)) {
            SetFeedback(std::string(PickLangText(language_,
                "No puedes colocar esto aquí.",
                "You cannot place this here.")), false);
            return;
        }
        const int tileU = std::clamp(hoveredBuildTile_.posX, 0, homeGridWidth_ - 1);
        const int tileV = std::clamp(hoveredBuildTile_.posY, 0, homeGridDepth_ - 1);
        (void)ApplyHomeBuildToTile(tileU, tileV, false);
        return;
    }

    if (homeBuildCategory_ == HomeBuildCategory::Structure &&
        selectedWallTool_ == WallSegmentKind::ColumnWall) {
        if (!IsRoomOffsetInsideIsoGrid(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_)) {
            SetFeedback(std::string(PickLangText(language_,
                                                 "No puedes colocar esto aquí.",
                                                 "You cannot place this here.")),
                        false);
            return;
        }
        const int tileU = std::clamp(hoveredBuildTile_.posX, 0, homeGridWidth_ - 1);
        const int tileV = std::clamp(hoveredBuildTile_.posY, 0, homeGridDepth_ - 1);
        const HomeWallEdgeTarget cellEdge{false, tileV, tileU, true};
        (void)ApplyStructureToolToEdge(cellEdge, true);
        return;
    }

    if (!hoveredBuildEdge_.isValid) {
        SetFeedback(std::string(PickLangText(language_,
                                             "No puedes colocar esto aquí.",
                                             "You cannot place this here.")),
                    false);
        return;
    }

    auto& wallGrid = hoveredBuildEdge_.isVerticalV ? homeWallsV_ : homeWallsU_;
    HomeWallSegment& segRef = wallGrid[static_cast<std::size_t>(hoveredBuildEdge_.edgeIndex)]
                                      [static_cast<std::size_t>(hoveredBuildEdge_.spanIndex)];

    if (homeBuildCategory_ == HomeBuildCategory::Structure) {
        (void)ApplyStructureToolToEdge(hoveredBuildEdge_, true);
        return;
    }

    // EN: Wallpaper application on an existing wall segment
    // ES: Aplicación de papel tapiz sobre un segmento de pared existente
    if (segRef.kind == WallSegmentKind::None) {
        SetFeedback(std::string(PickLangText(language_,
                                             "No puedes colocar esto aquí.",
                                             "You cannot place this here.")),
                    false);
        return;
    }
    if (segRef.wallpaper == selectedWallpaper_ && segRef.customWallpaperSpriteId == 0) {
        return;
    }
    std::string_view paperTitle = "Tapiz";
    for (const auto& entry : GetWallpaperCatalog()) {
        if (entry.wallpaperKind == selectedWallpaper_) {
            paperTitle = PickLangText(language_, entry.titleEs, entry.titleEn);
            break;
        }
    }
    segRef.wallpaper = selectedWallpaper_;
    segRef.customWallpaperSpriteId = 0;
    segRef.wallpaperTint = GetSelectedBuilderColor();
    SetFeedback(std::string(paperTitle) +
                    std::string(PickLangText(language_, " aplicado!", " applied!")),
                true);
}

void SupportGame::ApplyHomeBuildFillAll() {
    if (!isHomeBuildMode_) {
        return;
    }
    if (homeBuildCategory_ == HomeBuildCategory::CustomSprites) {
        if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FloorTile) {
            for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
                for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                    homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] =
                        selectedCustomSpriteId_;
                }
            }
            SetFeedback(std::string(PickLangText(language_,
                "Sprite aplicado a todo el suelo!", "Sprite applied to entire floor!")), true);
        } else if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::WallpaperFace) {
            for (int edgeIdx = 0; edgeIdx <= homeGridDepth_; ++edgeIdx) {
                for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
                    auto& wallU = homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                    if (wallU.kind != WallSegmentKind::None) {
                        wallU.customWallpaperSpriteId = selectedCustomSpriteId_;
                    }
                }
            }
            for (int edgeIdx = 0; edgeIdx <= homeGridWidth_; ++edgeIdx) {
                for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
                    auto& wallV = homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                    if (wallV.kind != WallSegmentKind::None) {
                        wallV.customWallpaperSpriteId = selectedCustomSpriteId_;
                    }
                }
            }
            SetFeedback(std::string(PickLangText(language_,
                "Sprite de tapiz aplicado a todas las paredes!", "Wallpaper sprite applied to all walls!")), true);
        } else if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::WallSegment) {
            for (int edgeIdx = 0; edgeIdx <= homeGridDepth_; ++edgeIdx) {
                for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
                    auto& wallU = homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                    if (wallU.kind != WallSegmentKind::None) {
                        wallU.customWallSpriteId = selectedCustomSpriteId_;
                    }
                }
            }
            for (int edgeIdx = 0; edgeIdx <= homeGridWidth_; ++edgeIdx) {
                for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
                    auto& wallV = homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                    if (wallV.kind != WallSegmentKind::None) {
                        wallV.customWallSpriteId = selectedCustomSpriteId_;
                    }
                }
            }
            SetFeedback(std::string(PickLangText(language_,
                "Sprite de pared aplicado a todas las paredes!", "Wall sprite applied to all walls!")), true);
        }
        return;
    }
    if (homeBuildCategory_ == HomeBuildCategory::FloorTiles) {
        int changedCount = 0;
        for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
            for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                if (homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] != selectedTileFloor_) {
                    ++changedCount;
                }
            }
        }
        if (changedCount == 0) {
            return;
        }
        for (auto& tileCol : homeTileFloors_) {
            tileCol.fill(selectedTileFloor_);
        }
        SetFeedback(std::string(PickLangText(language_, "Piso completo renovado!", "Full floor tiled!")), true);
        return;
    }

    if (homeBuildCategory_ == HomeBuildCategory::Wallpaper) {
        int changedCount = 0;
        for (int edgeIdx = 0; edgeIdx <= homeGridDepth_; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
                const auto& wallU = homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                if (wallU.kind != WallSegmentKind::None && wallU.wallpaper != selectedWallpaper_) {
                    ++changedCount;
                }
            }
        }
        for (int edgeIdx = 0; edgeIdx <= homeGridWidth_; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
                const auto& wallV = homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                if (wallV.kind != WallSegmentKind::None && wallV.wallpaper != selectedWallpaper_) {
                    ++changedCount;
                }
            }
        }
        if (changedCount == 0) {
            return;
        }
        for (int edgeIdx = 0; edgeIdx <= homeGridDepth_; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
                auto& wallU = homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                if (wallU.kind != WallSegmentKind::None) {
                    wallU.wallpaper = selectedWallpaper_;
                }
            }
        }
        for (int edgeIdx = 0; edgeIdx <= homeGridWidth_; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
                auto& wallV = homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                if (wallV.kind != WallSegmentKind::None) {
                    wallV.wallpaper = selectedWallpaper_;
                }
            }
        }
        SetFeedback(std::string(PickLangText(language_, "Papel tapiz aplicado a todas las paredes!", "Wallpaper applied to all walls!")), true);
    }
}

TileFloorKind SupportGame::GetHomeTileFloor(const int tileU, const int tileV) const noexcept {
    if (tileU < 0 || tileU >= homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
        return TileFloorKind::InheritGlobal;
    }
    return homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
}

HomeWallSegment SupportGame::GetHomeWallU(const int edgeV, const int tileU) const noexcept {
    if (edgeV < 0 || edgeV > homeGridDepth_ || tileU < 0 || tileU >= homeGridWidth_) {
        return HomeWallSegment{};
    }
    return homeWallsU_[static_cast<std::size_t>(edgeV)][static_cast<std::size_t>(tileU)];
}

HomeWallSegment SupportGame::GetHomeWallV(const int edgeU, const int tileV) const noexcept {
    if (edgeU < 0 || edgeU > homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
        return HomeWallSegment{};
    }
    return homeWallsV_[static_cast<std::size_t>(edgeU)][static_cast<std::size_t>(tileV)];
}

void SupportGame::RefreshCustomSprites() {
    namespace fs = std::filesystem;
    const fs::path customDir{"assets/sprites/custom"};
    std::error_code fsErr;
    fs::create_directories(customDir, fsErr);

    std::vector<std::string> prevNames = std::move(customSpriteNames_);
    std::string selectedName;
    if (selectedCustomSpriteId_ >= 1 &&
        static_cast<std::size_t>(selectedCustomSpriteId_) <= prevNames.size()) {
        selectedName = prevNames[static_cast<std::size_t>(selectedCustomSpriteId_ - 1)];
    }

    customSpriteNames_.clear();
    customSpriteImages_.clear();
    customSpriteDirectionalFrames_.clear();

    std::vector<fs::path> discoveredPaths;
    for (const auto& dirEntry : fs::directory_iterator(customDir, fsErr)) {
        if (!dirEntry.is_regular_file(fsErr)) {
            continue;
        }
        std::string ext = dirEntry.path().extension().string();
        for (char& ch : ext) {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        if (ext == ".png") {
            discoveredPaths.push_back(dirEntry.path());
        }
    }
    std::sort(discoveredPaths.begin(), discoveredPaths.end());

    for (const fs::path& imgPath : discoveredPaths) {
        PixelImage loaded = PixelCanvas::LoadFromImageFile(imgPath.string());
        if (loaded.IsValid()) {
            const std::string stemName = imgPath.stem().string();
            std::array<PixelImage, 4> dirFrames{};
            for (int dirIdx = 0; dirIdx < 4; ++dirIdx) {
                const fs::path dirPath = fs::path("assets/images") /
                    (stemName + "_" + std::to_string(dirIdx) + ".png");
                if (fs::exists(dirPath, fsErr)) {
                    dirFrames[static_cast<std::size_t>(dirIdx)] =
                        PixelCanvas::LoadFromImageFile(dirPath.string());
                }
            }
            customSpriteNames_.push_back(imgPath.filename().string());
            customSpriteImages_.push_back(std::move(loaded));
            customSpriteDirectionalFrames_.push_back(std::move(dirFrames));
        }
    }

    if (!selectedName.empty()) {
        selectedCustomSpriteId_ = 0;
        for (std::size_t idx = 0; idx < customSpriteNames_.size(); ++idx) {
            if (customSpriteNames_[idx] == selectedName) {
                selectedCustomSpriteId_ = static_cast<int>(idx) + 1;
                break;
            }
        }
    }
    if (selectedCustomSpriteId_ <= 0 && !customSpriteNames_.empty()) {
        selectedCustomSpriteId_ = 1;
    } else if (selectedCustomSpriteId_ > static_cast<int>(customSpriteNames_.size())) {
        selectedCustomSpriteId_ = customSpriteNames_.empty() ? 0 : 1;
    }
}

bool SupportGame::RegisterCustomSpriteFromPath(const std::string_view sourceFilePath) {
    namespace fs = std::filesystem;
    if (sourceFilePath.empty()) {
        return false;
    }
    const fs::path srcPath{sourceFilePath};
    std::error_code fsErr;
    if (!fs::exists(srcPath, fsErr) || !fs::is_regular_file(srcPath, fsErr)) {
        SetFeedback(std::string(PickLangText(language_,
            "Archivo de imagen no encontrado.", "Image file not found.")), false);
        return false;
    }
    PixelImage probeImage = PixelCanvas::LoadFromImageFile(srcPath.string());
    if (!probeImage.IsValid()) {
        SetFeedback(std::string(PickLangText(language_,
            "Formato inválido: usa archivos .png.", "Invalid format: use .png files.")), false);
        return false;
    }

    const fs::path customDir{"assets/sprites/custom"};
    fs::create_directories(customDir, fsErr);
    const fs::path destPath = customDir / srcPath.filename();
    if (fs::weakly_canonical(srcPath, fsErr) != fs::weakly_canonical(destPath, fsErr)) {
        fs::copy_file(srcPath, destPath, fs::copy_options::overwrite_existing, fsErr);
        if (fsErr) {
            SetFeedback(std::string(PickLangText(language_,
                "No se pudo copiar la imagen.", "Could not copy image file.")), false);
            return false;
        }
    }

    RefreshCustomSprites();
    const std::string fileName = srcPath.filename().string();
    for (std::size_t idx = 0; idx < customSpriteNames_.size(); ++idx) {
        if (customSpriteNames_[idx] == fileName) {
            selectedCustomSpriteId_ = static_cast<int>(idx) + 1;
            break;
        }
    }
    SetFeedback(std::string(PickLangText(language_, "Sprite cargado: ", "Loaded sprite: ")) + fileName, true);
    return true;
}

bool SupportGame::ImportCustomSpriteWithDialog() {
    auto runPickerCommand = [](const char* commandLine) -> std::string {
        std::string result;
        FILE* pipe = popen(commandLine, "r");
        if (pipe == nullptr) {
            return result;
        }
        std::array<char, 512> buffer{};
        while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
            result += buffer.data();
        }
        pclose(pipe);
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) {
            result.pop_back();
        }
        return result;
    };

    std::string chosenPath = runPickerCommand(
        "zenity --file-selection --title=\"Seleccionar Sprite (.png)\" "
        "--file-filter=\"Imagenes PNG (*.png) | *.png *.PNG\" 2>/dev/null");
    if (chosenPath.empty()) {
        chosenPath = runPickerCommand(
            "kdialog --getopenfilename . \"*.png\" 2>/dev/null");
    }
    if (chosenPath.empty()) {
        return false;
    }
    return RegisterCustomSpriteFromPath(chosenPath);
}

void SupportGame::SelectCustomSpriteSlot(const int spriteId) noexcept {
    if (spriteId <= 0) {
        selectedCustomSpriteId_ = 0;
        return;
    }
    if (spriteId <= static_cast<int>(customSpriteNames_.size())) {
        selectedCustomSpriteId_ = spriteId;
    }
}

void SupportGame::SelectCustomSpriteTarget(const CustomSpriteApplyTarget targetKind) noexcept {
    selectedCustomSpriteTarget_ = targetKind;
}

void SupportGame::SelectPlacedCustomSpriteObject(const int objectIndex) noexcept {
    if (objectIndex >= 0 && objectIndex < static_cast<int>(customSpriteObjects_.size())) {
        selectedCustomObjectIndex_ = objectIndex;
    } else {
        selectedCustomObjectIndex_ = -1;
    }
}

void SupportGame::DeleteSelectedCustomSpriteObject() {
    if (selectedCustomObjectIndex_ < 0 ||
        selectedCustomObjectIndex_ >= static_cast<int>(customSpriteObjects_.size())) {
        return;
    }
    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
    customSpriteObjects_.erase(customSpriteObjects_.begin() + selectedCustomObjectIndex_);
    selectedCustomObjectIndex_ = -1;
    CommitImmediateRoomCommand(beforeState, "Delete Sprite");
    SetFeedback(std::string(PickLangText(language_, "Sprite de objeto eliminado.", "Sprite object deleted.")), true);
}

std::string_view SupportGame::GetCustomSpriteName(const int spriteId) const noexcept {
    if (spriteId >= 1 && static_cast<std::size_t>(spriteId) <= customSpriteNames_.size()) {
        return customSpriteNames_[static_cast<std::size_t>(spriteId - 1)];
    }
    return {};
}

const PixelImage* SupportGame::GetCustomSpriteImage(const int spriteId) const noexcept {
    if (spriteId >= 1 && static_cast<std::size_t>(spriteId) <= customSpriteImages_.size()) {
        return &customSpriteImages_[static_cast<std::size_t>(spriteId - 1)];
    }
    return nullptr;
}

const PixelImage* SupportGame::GetCustomSpriteImage(const int spriteId, const int rotationStep,
                                                     bool& outFlipHoriz) const noexcept {
    outFlipHoriz = false;
    if (spriteId >= 1 && static_cast<std::size_t>(spriteId) <= customSpriteImages_.size()) {
        const std::size_t idx = static_cast<std::size_t>(spriteId - 1);
        const std::size_t dirIdx = static_cast<std::size_t>((rotationStep % 4 + 4) % 4);
        if (idx < customSpriteDirectionalFrames_.size() &&
            customSpriteDirectionalFrames_[idx][dirIdx].IsValid()) {
            return &customSpriteDirectionalFrames_[idx][dirIdx];
        }
        outFlipHoriz = (rotationStep & 1) != 0;
        return &customSpriteImages_[idx];
    }
    return nullptr;
}

int SupportGame::GetHomeCustomTileSprite(const int tileU, const int tileV) const noexcept {
    if (tileU < 0 || tileU >= homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
        return 0;
    }
    return homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
}

int SupportGame::GetHomeObjectCustomSprite(const int objectKind) const noexcept {
    if (objectKind < 0 || static_cast<std::size_t>(objectKind) >= kHomePlacementCount) {
        return 0;
    }
    return homeObjectCustomSprites_[static_cast<std::size_t>(objectKind)];
}

ColorRGBA SupportGame::GetHomeTileTint(const int tileU, const int tileV) const noexcept {
    if (tileU < 0 || tileU >= homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
        return ColorRGBA{255, 255, 255, 255};
    }
    return homeTileTints_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
}

ColorRGBA SupportGame::GetHomeObjectTint(const int objectKind) const noexcept {
    if (objectKind < 0 || static_cast<std::size_t>(objectKind) >= kHomePlacementCount) {
        return ColorRGBA{255, 255, 255, 255};
    }
    return homeObjectTints_[static_cast<std::size_t>(objectKind)];
}

void SupportGame::CommitImmediateRoomCommand(const IsoRoomSceneData& beforeState, std::string label) {
    constexpr std::size_t kMaxUndoDepth = 64;
    RoomEditCommand cmd{};
    cmd.beforeState = beforeState;
    cmd.afterState = CaptureActiveRoomSceneData();
    cmd.label = std::move(label);
    undoStack_.push_back(std::move(cmd));
    if (undoStack_.size() > kMaxUndoDepth) {
        undoStack_.erase(undoStack_.begin());
    }
    redoStack_.clear();
}

bool SupportGame::IsOrthogonalWallDragToolActive() const noexcept {
    // EN: Orthogonal point-A-to-point-B row dragging applies to full walls, half walls, and wall removal
    // ES: El arrastre ortogonal de punto A a punto B aplica a paredes completas, medias paredes y quitar pared
    return isHomeBuildMode_ &&
           homeBuildCategory_ == HomeBuildCategory::Structure &&
           (selectedWallTool_ == WallSegmentKind::SolidWall ||
            selectedWallTool_ == WallSegmentKind::HalfWall ||
            selectedWallTool_ == WallSegmentKind::None);
}

PointInt SupportGame::GetWallDragSnappedEndVertex() const noexcept {
    if (!hasWallDragLine_) {
        return wallDragStartVertex_;
    }
    const int deltaU = wallDragEndVertex_.posX - wallDragStartVertex_.posX;
    const int deltaV = wallDragEndVertex_.posY - wallDragStartVertex_.posY;
    if (std::abs(deltaU) >= std::abs(deltaV)) {
        return PointInt{wallDragEndVertex_.posX, wallDragStartVertex_.posY};
    }
    return PointInt{wallDragStartVertex_.posX, wallDragEndVertex_.posY};
}

std::vector<HomeWallEdgeTarget> SupportGame::GetWallDragPreviewEdges() const {
    std::vector<HomeWallEdgeTarget> previewEdges;
    if (!hasWallDragLine_) {
        return previewEdges;
    }
    const int deltaU = wallDragEndVertex_.posX - wallDragStartVertex_.posX;
    const int deltaV = wallDragEndVertex_.posY - wallDragStartVertex_.posY;
    if (deltaU == 0 && deltaV == 0) {
        if (wallDragInitialEdge_.isValid) {
            previewEdges.push_back(wallDragInitialEdge_);
        }
        return previewEdges;
    }
    // EN: Lock the wall row to the dominant orthogonal axis (U or V) from start vertex to end vertex
    // ES: Bloquea la hilera de pared al eje ortogonal dominante (U o V) desde el vértice inicial al final
    const int maxEdgeU = (screenState_ == GameScreenState::PlayerHome) ? (homeGridDepth_ - 1) : homeGridDepth_;
    const int maxEdgeV = (screenState_ == GameScreenState::PlayerHome) ? (homeGridWidth_ - 1) : homeGridWidth_;
    if (std::abs(deltaU) >= std::abs(deltaV)) {
        const int fixedEdgeV = std::clamp(wallDragStartVertex_.posY, 0, maxEdgeU);
        const int minSpanU = std::clamp(std::min(wallDragStartVertex_.posX, wallDragEndVertex_.posX),
                                        0, homeGridWidth_);
        const int maxSpanU = std::clamp(std::max(wallDragStartVertex_.posX, wallDragEndVertex_.posX),
                                        0, homeGridWidth_);
        previewEdges.reserve(static_cast<std::size_t>(maxSpanU - minSpanU));
        for (int spanIdx = minSpanU; spanIdx < maxSpanU; ++spanIdx) {
            previewEdges.push_back(HomeWallEdgeTarget{false, fixedEdgeV, spanIdx, true});
        }
        return previewEdges;
    }
    const int fixedEdgeU = std::clamp(wallDragStartVertex_.posX, 0, maxEdgeV);
    const int minSpanV = std::clamp(std::min(wallDragStartVertex_.posY, wallDragEndVertex_.posY),
                                    0, homeGridDepth_);
    const int maxSpanV = std::clamp(std::max(wallDragStartVertex_.posY, wallDragEndVertex_.posY),
                                    0, homeGridDepth_);
    previewEdges.reserve(static_cast<std::size_t>(maxSpanV - minSpanV));
    for (int spanIdx = minSpanV; spanIdx < maxSpanV; ++spanIdx) {
        previewEdges.push_back(HomeWallEdgeTarget{true, fixedEdgeU, spanIdx, true});
    }
    return previewEdges;
}

bool SupportGame::ApplyStructureToolToEdge(const HomeWallEdgeTarget& edgeTarget, const bool showFeedback) {
    if (!edgeTarget.isValid) {
        return false;
    }
    const int maxEdgeIndex = edgeTarget.isVerticalV ? homeGridWidth_ : homeGridDepth_;
    const int maxSpanIndex = edgeTarget.isVerticalV ? homeGridDepth_ : homeGridWidth_;
    if (edgeTarget.edgeIndex < 0 || edgeTarget.edgeIndex > maxEdgeIndex ||
        edgeTarget.spanIndex < 0 || edgeTarget.spanIndex >= maxSpanIndex) {
        return false;
    }
    const bool isFrontPerimeter = edgeTarget.isVerticalV
        ? (edgeTarget.edgeIndex == homeGridWidth_)
        : (edgeTarget.edgeIndex == homeGridDepth_);
    if (isFrontPerimeter && screenState_ == GameScreenState::PlayerHome) {
        if (showFeedback) {
            SetFeedback(std::string(PickLangText(
                language_,
                "Las paredes delanteras no se pueden editar.",
                "Front walls cannot be edited.")), false);
        }
        return false;
    }
    if (DoesStructureEdgeCollide(edgeTarget, selectedWallTool_)) {
        if (showFeedback) {
            SetFeedback(std::string(PickLangText(
                language_,
                "Espacio ocupado por un objeto.",
                "Space occupied by an object.")), false);
        }
        return false;
    }
    auto& wallGrid = edgeTarget.isVerticalV ? homeWallsV_ : homeWallsU_;
    HomeWallSegment& segRef = wallGrid[static_cast<std::size_t>(edgeTarget.edgeIndex)]
                                      [static_cast<std::size_t>(edgeTarget.spanIndex)];
    const bool requiresExistingWall = (IsWallMountedPropKind(selectedWallTool_) ||
                                       selectedWallTool_ == WallSegmentKind::ArchWall);
    const bool hadExistingWall = (segRef.kind != WallSegmentKind::None &&
                                  segRef.kind != WallSegmentKind::ColumnWall);
    if (requiresExistingWall && !hadExistingWall) {
        if (showFeedback) {
            SetFeedback(std::string(PickLangText(
                language_,
                "Debes colocarlo sobre una pared existente.",
                "Must be placed on an existing wall.")), false);
        }
        return false;
    }
    const bool preserveWallpaper = hadExistingWall && requiresExistingWall;
    if (selectedWallTool_ == WallSegmentKind::ColumnWall) {
        if (segRef.hasColumn || segRef.kind == WallSegmentKind::ColumnWall) {
            return false;
        }
    } else if (segRef.kind == selectedWallTool_) {
        return false;
    }
    std::string_view buildTitle = "Pared";
    for (const auto& entry : GetWallBuildCatalog()) {
        if (entry.wallKind == selectedWallTool_) {
            buildTitle = PickLangText(language_, entry.titleEs, entry.titleEn);
            break;
        }
    }
    if (selectedWallTool_ == WallSegmentKind::ColumnWall) {
        segRef.hasColumn = true;
        if (segRef.kind == WallSegmentKind::None) {
            segRef.kind = WallSegmentKind::ColumnWall;
            segRef.customWallSpriteId = 0;
            segRef.wallTint = GetSelectedBuilderColor();
        }
    } else {
        segRef.kind = selectedWallTool_;
        segRef.customWallSpriteId = 0;
        segRef.wallTint = GetSelectedBuilderColor();
        if (segRef.kind != WallSegmentKind::None) {
            // EN: Preserve existing wallpaper when inserting a window, door, fireplace, or arch into an existing wall
            // ES: Conserva el papel tapiz existente al insertar ventana, puerta, chimenea o arco en una pared ya construida
            if (!preserveWallpaper) {
                segRef.wallpaper = selectedWallpaper_;
                segRef.wallpaperTint = GetSelectedBuilderColor();
            }
        } else {
            segRef.hasColumn = false;
            segRef.customWallpaperSpriteId = 0;
            segRef.wallpaperTint = ColorRGBA{255, 255, 255, 255};
        }
    }
    if (showFeedback) {
        SetFeedback(std::string(buildTitle) +
                        std::string(PickLangText(language_, " aplicada!", " applied!")),
                    true);
    }
    return true;
}

void SupportGame::BeginPaintStroke() {
    if (!isHomeBuildMode_) {
        return;
    }
    hasActivePaintStroke_ = true;
    paintStrokeBeforeState_ = CaptureActiveRoomSceneData();
    lastStrokeTile_ = PointInt{-1, -1};
    lastStrokeEdge_ = HomeWallEdgeTarget{};
    hasWallDragLine_ = false;
    wallDragInitialEdge_ = HomeWallEdgeTarget{};
}

bool SupportGame::ApplyHomeBuildToTile(const int tileU, const int tileV,
                                         const bool isDragContinuation) {
    if (tileU < 0 || tileU >= homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
        return false;
    }
    TileFloorKind& cellRef = homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
    int& customTileRef = homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
    if (cellRef == selectedTileFloor_ && customTileRef == 0) {
        return false;
    }
    std::string_view tileTitle = "Baldosa";
    for (const auto& entry : GetTileFloorCatalog()) {
        if (entry.tileKind == selectedTileFloor_) {
            tileTitle = PickLangText(language_, entry.titleEs, entry.titleEn);
            break;
        }
    }
    cellRef = selectedTileFloor_;
    customTileRef = 0;
    homeTileTints_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] = GetSelectedBuilderColor();
    if (!isDragContinuation) {
        SetFeedback(std::string(tileTitle) +
                        std::string(PickLangText(language_, " colocada!", " placed!")),
                    true);
    }
    return true;
}

void SupportGame::ContinuePaintStrokeAt(const int roomOffsetX, const int roomOffsetY) {
    if (!hasActivePaintStroke_ || !isHomeBuildMode_) {
        return;
    }
    UpdateHomeBuildCursor(roomOffsetX, roomOffsetY);
    if (IsOrthogonalWallDragToolActive()) {
        const PointInt cursorVertex = RoomOffsetToIsoVertex(
            roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
        if (!hasWallDragLine_) {
            hasWallDragLine_ = true;
            wallDragStartVertex_ = cursorVertex;
            wallDragEndVertex_ = cursorVertex;
            wallDragInitialEdge_ = hoveredBuildEdge_;
        } else {
            wallDragEndVertex_ = cursorVertex;
        }
        return;
    }
    const bool isTileTarget =
        (homeBuildCategory_ == HomeBuildCategory::FloorTiles) ||
        (homeBuildCategory_ == HomeBuildCategory::Structure &&
         selectedWallTool_ == WallSegmentKind::ColumnWall) ||
        (homeBuildCategory_ == HomeBuildCategory::CustomSprites &&
         (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FreeObject ||
          selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FloorTile));
    if (isTileTarget) {
        if (hoveredBuildTile_.posX == lastStrokeTile_.posX &&
            hoveredBuildTile_.posY == lastStrokeTile_.posY) {
            return;
        }
        if (homeBuildCategory_ == HomeBuildCategory::FloorTiles &&
            IsRoomOffsetInsideIsoGrid(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_)) {
            if (lastStrokeTile_.posX < 0 || lastStrokeTile_.posY < 0) {
                lastStrokeTile_ = hoveredBuildTile_;
                (void)ApplyHomeBuildToTile(hoveredBuildTile_.posX, hoveredBuildTile_.posY, false);
                return;
            }
            // EN: Interpolate every intermediate tile along the drag path so fast mouse movement never leaves gaps
            // ES: Interpola cada baldosa intermedia en el trazo para no dejar huecos al arrastrar rápido
            const int deltaU = hoveredBuildTile_.posX - lastStrokeTile_.posX;
            const int deltaV = hoveredBuildTile_.posY - lastStrokeTile_.posY;
            const int stepCount = std::max(std::abs(deltaU), std::abs(deltaV));
            for (int stepIdx = 1; stepIdx <= stepCount; ++stepIdx) {
                const int interpU = lastStrokeTile_.posX + (deltaU * stepIdx) / stepCount;
                const int interpV = lastStrokeTile_.posY + (deltaV * stepIdx) / stepCount;
                (void)ApplyHomeBuildToTile(interpU, interpV, stepIdx < stepCount);
            }
            lastStrokeTile_ = hoveredBuildTile_;
            return;
        }
        lastStrokeTile_ = hoveredBuildTile_;
        ApplyHomeBuildAt(roomOffsetX, roomOffsetY);
        return;
    }
    if (!hoveredBuildEdge_.isValid) {
        return;
    }
    if (lastStrokeEdge_.isValid &&
        hoveredBuildEdge_.isVerticalV == lastStrokeEdge_.isVerticalV &&
        hoveredBuildEdge_.edgeIndex == lastStrokeEdge_.edgeIndex &&
        hoveredBuildEdge_.spanIndex == lastStrokeEdge_.spanIndex) {
        return;
    }
    lastStrokeEdge_ = hoveredBuildEdge_;
    ApplyHomeBuildAt(roomOffsetX, roomOffsetY);
}

void SupportGame::EndPaintStroke() {
    if (!hasActivePaintStroke_) {
        return;
    }
    if (hasWallDragLine_) {
        const std::vector<HomeWallEdgeTarget> dragEdges = GetWallDragPreviewEdges();
        hasWallDragLine_ = false;
        int appliedCount = 0;
        for (const HomeWallEdgeTarget& edgeTarget : dragEdges) {
            if (ApplyStructureToolToEdge(edgeTarget, dragEdges.size() == 1)) {
                ++appliedCount;
            }
        }
        if (appliedCount > 1) {
            SetFeedback(std::string(PickLangText(language_,
                "Hilera recta aplicada (",
                "Straight wall row applied (")) + std::to_string(appliedCount) + ").", true);
        }
    }
    hasActivePaintStroke_ = false;
    CommitImmediateRoomCommand(paintStrokeBeforeState_, "Paint Stroke");
}

bool SupportGame::UndoRoomCommand() {
    if (undoStack_.empty()) {
        SetFeedback(std::string(PickLangText(language_, "Nada que deshacer.", "Nothing to undo.")), false);
        return false;
    }
    RoomEditCommand cmd = std::move(undoStack_.back());
    undoStack_.pop_back();
    ApplyRoomSceneData(cmd.beforeState);
    redoStack_.push_back(std::move(cmd));
    SetFeedback(std::string(PickLangText(language_, "Deshacer aplicado.", "Undo applied.")), true);
    return true;
}

bool SupportGame::RedoRoomCommand() {
    if (redoStack_.empty()) {
        SetFeedback(std::string(PickLangText(language_, "Nada que rehacer.", "Nothing to redo.")), false);
        return false;
    }
    RoomEditCommand cmd = std::move(redoStack_.back());
    redoStack_.pop_back();
    ApplyRoomSceneData(cmd.afterState);
    undoStack_.push_back(std::move(cmd));
    SetFeedback(std::string(PickLangText(language_, "Rehacer aplicado.", "Redo applied.")), true);
    return true;
}

void SupportGame::SelectBuilderEditTool(const BuilderEditTool editTool) noexcept {
    activeEditTool_ = editTool;
    if (screenState_ == GameScreenState::RoomBuilder) {
        isHomeEditMode_ = true;
        isHomeBuildMode_ = false;
        selectedEditObject_ = -1;
        hasWallDragLine_ = false;
        hasActivePaintStroke_ = false;
    } else if (IsIsoRoomScreenState(screenState_) && editTool != BuilderEditTool::Pan) {
        isHomeEditMode_ = true;
        isHomeBuildMode_ = false;
        hasWallDragLine_ = false;
        hasActivePaintStroke_ = false;
    }
}

void SupportGame::SelectBuilderColorSwatch(const int swatchIndex) noexcept {
    selectedColorSwatchIndex_ = std::clamp(
        swatchIndex, 0, static_cast<int>(kBuilderColorSwatches.size()) - 1);
}

int SupportGame::FindCustomSpriteObjectAtTile(const int tileU, const int tileV) const noexcept {
    for (int idx = static_cast<int>(customSpriteObjects_.size()) - 1; idx >= 0; --idx) {
        const CustomSpriteObjectPlacement& entry = customSpriteObjects_[static_cast<std::size_t>(idx)];
        if (entry.tileU == tileU && entry.tileV == tileV) {
            return idx;
        }
    }
    return -1;
}

void SupportGame::SampleEyedropperAt(const int roomOffsetX, const int roomOffsetY,
                                     const int pickedBuiltInObjectKind) {
    const PointInt tile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const int customIdx = FindCustomSpriteObjectAtTile(tile.posX, tile.posY);
    auto matchSwatchIndex = [&](const ColorRGBA targetColor) {
        selectedColorSwatchIndex_ = 0;
        for (std::size_t idx = 0; idx < kBuilderColorSwatches.size(); ++idx) {
            const ColorRGBA sw = kBuilderColorSwatches[idx];
            if (sw.red == targetColor.red && sw.green == targetColor.green &&
                sw.blue == targetColor.blue && sw.alpha == targetColor.alpha) {
                selectedColorSwatchIndex_ = static_cast<int>(idx);
                break;
            }
        }
    };

    if (customIdx >= 0) {
        const CustomSpriteObjectPlacement& obj = customSpriteObjects_[static_cast<std::size_t>(customIdx)];
        selectedCustomObjectIndex_ = customIdx;
        selectedCustomSpriteId_ = obj.spriteId;
        selectedCustomSpriteTarget_ = CustomSpriteApplyTarget::FreeObject;
        homeBuildCategory_ = HomeBuildCategory::CustomSprites;
        matchSwatchIndex(obj.tintColor);
        SetFeedback(std::string(PickLangText(language_, "Gotero: Sprite de objeto copiado!", "Eyedropper: Sprite object sampled!")), true);
        return;
    }

    if (pickedBuiltInObjectKind >= 0 && static_cast<std::size_t>(pickedBuiltInObjectKind) < kHomePlacementCount) {
        lastEditedObject_ = pickedBuiltInObjectKind;
        matchSwatchIndex(homeObjectTints_[static_cast<std::size_t>(pickedBuiltInObjectKind)]);
        const int objSprite = homeObjectCustomSprites_[static_cast<std::size_t>(pickedBuiltInObjectKind)];
        if (objSprite > 0) {
            selectedCustomSpriteId_ = objSprite;
            selectedCustomSpriteTarget_ = CustomSpriteApplyTarget::ReplaceHomeObject;
            homeBuildCategory_ = HomeBuildCategory::CustomSprites;
        }
        SetFeedback(std::string(PickLangText(language_, "Gotero: Color/sprite de objeto copiado!", "Eyedropper: Object color/sprite sampled!")), true);
        return;
    }

    // Check floor tile sprite/material + tint
    const int tileU = std::clamp(tile.posX, 0, homeGridWidth_ - 1);
    const int tileV = std::clamp(tile.posY, 0, homeGridDepth_ - 1);
    matchSwatchIndex(homeTileTints_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)]);
    const int tileSprite = homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
    if (tileSprite > 0) {
        selectedCustomSpriteId_ = tileSprite;
        selectedCustomSpriteTarget_ = CustomSpriteApplyTarget::FloorTile;
        homeBuildCategory_ = HomeBuildCategory::CustomSprites;
    } else {
        selectedTileFloor_ = homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
        homeBuildCategory_ = HomeBuildCategory::FloorTiles;
    }
    SetFeedback(std::string(PickLangText(language_, "Gotero: Baldosa y color copiados!", "Eyedropper: Tile & color sampled!")), true);
}

void SupportGame::ApplyColorToBuilderElementAt(const int roomOffsetX, const int roomOffsetY,
                                               const int pickedBuiltInObjectKind) {
    const ColorRGBA activeTint = GetSelectedBuilderColor();
    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
    const PointInt tile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const int customIdx = FindCustomSpriteObjectAtTile(tile.posX, tile.posY);

    if (customIdx >= 0) {
        customSpriteObjects_[static_cast<std::size_t>(customIdx)].tintColor = activeTint;
        selectedCustomObjectIndex_ = customIdx;
        CommitImmediateRoomCommand(beforeState, "Color Sprite");
        SetFeedback(std::string(PickLangText(language_, "Color aplicado al sprite!", "Color applied to sprite!")), true);
        return;
    }
    if (pickedBuiltInObjectKind >= 0 && static_cast<std::size_t>(pickedBuiltInObjectKind) < kHomePlacementCount) {
        homeObjectTints_[static_cast<std::size_t>(pickedBuiltInObjectKind)] = activeTint;
        lastEditedObject_ = pickedBuiltInObjectKind;
        CommitImmediateRoomCommand(beforeState, "Color Object");
        SetFeedback(std::string(PickLangText(language_, "Color aplicado al objeto!", "Color applied to object!")), true);
        return;
    }

    // Check nearest existing wall edge within 24px before falling back to floor tile
    UpdateHomeBuildCursor(roomOffsetX, roomOffsetY);
    if (hoveredBuildEdge_.isValid) {
        auto& wallGrid = hoveredBuildEdge_.isVerticalV ? homeWallsV_ : homeWallsU_;
        HomeWallSegment& segRef = wallGrid[static_cast<std::size_t>(hoveredBuildEdge_.edgeIndex)]
                                          [static_cast<std::size_t>(hoveredBuildEdge_.spanIndex)];
        if (segRef.kind != WallSegmentKind::None) {
            segRef.wallTint = activeTint;
            segRef.wallpaperTint = activeTint;
            CommitImmediateRoomCommand(beforeState, "Color Wall");
            SetFeedback(std::string(PickLangText(language_, "Color aplicado a la pared!", "Color applied to wall!")), true);
            return;
        }
    }

    const int tileU = std::clamp(tile.posX, 0, homeGridWidth_ - 1);
    const int tileV = std::clamp(tile.posY, 0, homeGridDepth_ - 1);
    homeTileTints_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] = activeTint;
    CommitImmediateRoomCommand(beforeState, "Color Tile");
    SetFeedback(std::string(PickLangText(language_, "Color aplicado al suelo!", "Color applied to floor!")), true);
}

bool SupportGame::DispatchBuilderUiHitTarget(const UiHitBox& hitBox, const PointInt canvasPos) {
    // EN: Centralize all room/place builder hit-target actions to eliminate duplication between entrypoints
    // ES: Centraliza las acciones de hit-target del constructor para evitar duplicación entre ejecutables
    switch (hitBox.targetKind) {
        case UiHitTargetKind::FocusBuilderGridWidthX:
            FocusBuilderGridInput(BuilderGridInputField::WidthX);
            return true;
        case UiHitTargetKind::FocusBuilderGridDepthY:
            FocusBuilderGridInput(BuilderGridInputField::DepthY);
            return true;
        case UiHitTargetKind::SelectBuilderObjectCategory:
            SelectBuilderObjectCategory(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::ToggleBuilderGridVisible:
            ToggleBuilderGridVisible();
            return true;
        case UiHitTargetKind::ConfirmBuilderRoomSetup:
            ConfirmBuilderRoomSetup();
            return true;
        case UiHitTargetKind::ToggleBuilderFileMenu:
            ToggleBuilderFileMenu();
            return true;
        case UiHitTargetKind::NewBuilderFile:
            CloseBuilderFileMenu();
            NewStandaloneBuilderFile();
            return true;
        case UiHitTargetKind::SaveExternalRoomFile:
            CloseBuilderFileMenu();
            (void)SaveActiveRoomToExternalFile();
            return true;
        case UiHitTargetKind::ReloadExternalRoomFile:
            CloseBuilderFileMenu();
            (void)ReloadActiveRoomFromExternalFile();
            return true;
        case UiHitTargetKind::CycleExternalRoomPlace:
            CycleActiveRoomLocation();
            return true;
        case UiHitTargetKind::ToggleHomeEditBtn:
            ToggleHomeEditMode();
            return true;
        case UiHitTargetKind::ToggleHomeObjectsDrawer:
            ToggleHomeObjectsDrawer();
            return true;
        case UiHitTargetKind::ToggleHomeBuildBtn:
            CloseHomeHudModal();
            ToggleHomeBuildMode();
            return true;
        case UiHitTargetKind::ToggleCreativeBuildFree:
            ToggleCreativeBuildFree();
            return true;
        case UiHitTargetKind::HomeZoomInBtn:
            AdjustHomeZoom(0.25F);
            return true;
        case UiHitTargetKind::HomeZoomOutBtn:
            AdjustHomeZoom(-0.25F);
            return true;
        case UiHitTargetKind::RoomSizeDecWidth:
            SetRoomGridSize(homeGridWidth_ - 1, homeGridDepth_);
            return true;
        case UiHitTargetKind::RoomSizeIncWidth:
            SetRoomGridSize(homeGridWidth_ + 1, homeGridDepth_);
            return true;
        case UiHitTargetKind::RoomSizeDecDepth:
            SetRoomGridSize(homeGridWidth_, homeGridDepth_ - 1);
            return true;
        case UiHitTargetKind::RoomSizeIncDepth:
            SetRoomGridSize(homeGridWidth_, homeGridDepth_ + 1);
            return true;
        case UiHitTargetKind::RoomSizeSetPreset:
            SetRoomGridSize(hitBox.payloadValue, hitBox.payloadValue);
            return true;
        case UiHitTargetKind::ToggleRoomOpenArea:
            ToggleRoomOpenArea();
            return true;
        case UiHitTargetKind::ApplyRoomTemplate:
            ApplyRoomPlaceTemplate(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::HomeBuildSelectCategory:
            SelectHomeBuildCategory(static_cast<HomeBuildCategory>(hitBox.payloadValue));
            return true;
        case UiHitTargetKind::HomeBuildSelectTool:
            SelectHomeBuildTool(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::HomeBuildApplyAt: {
            const PointInt roomPoint = CanvasToHomeRoomOffset(
                canvasPos.posX, canvasPos.posY, homeZoomLevel_,
                GetHomeRoomStageShiftX(), GetHomeRoomStageShiftY());
            BeginPaintStroke();
            ContinuePaintStrokeAt(roomPoint.posX, roomPoint.posY);
            return true;
        }
        case UiHitTargetKind::HomeBuildFillAll:
            ApplyHomeBuildFillAll();
            return true;
        case UiHitTargetKind::ImportCustomSpriteFile:
            (void)ImportCustomSpriteWithDialog();
            return true;
        case UiHitTargetKind::RefreshCustomSprites:
            RefreshCustomSprites();
            return true;
        case UiHitTargetKind::SelectCustomSpriteSlot:
            SelectCustomSpriteSlot(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::SelectCustomSpriteTarget:
            SelectCustomSpriteTarget(static_cast<CustomSpriteApplyTarget>(hitBox.payloadValue));
            return true;
        case UiHitTargetKind::SelectPlacedCustomSpriteObject:
            SelectPlacedCustomSpriteObject(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::DeleteCustomSpriteObject:
            DeleteSelectedCustomSpriteObject();
            return true;
        case UiHitTargetKind::BuilderUndo:
            (void)UndoRoomCommand();
            return true;
        case UiHitTargetKind::BuilderRedo:
            (void)RedoRoomCommand();
            return true;
        case UiHitTargetKind::BuilderSelectEditTool:
            SelectBuilderEditTool(static_cast<BuilderEditTool>(hitBox.payloadValue));
            return true;
        case UiHitTargetKind::BuilderSelectColorSwap:
            SelectBuilderColorSwatch(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::BuilderCopyObject:
            (void)CopySelectedObject();
            return true;
        case UiHitTargetKind::BuilderPasteObject:
            (void)PasteCopiedObject();
            return true;
        case UiHitTargetKind::BuilderDuplicateObject:
            (void)DuplicateSelectedObject();
            return true;
        case UiHitTargetKind::ResetHomeLayoutBtn:
            ResetHomePlacements();
            return true;
        case UiHitTargetKind::BuilderSelectCatalogObject:
            if (hitBox.payloadValue >= 1000) {
                const int spriteId = hitBox.payloadValue - 1000;
                SelectCustomSpriteSlot(spriteId);
                SelectCustomSpriteTarget(CustomSpriteApplyTarget::FreeObject);
                isHomeEditMode_ = true;
                isHomeBuildMode_ = true;
                homeBuildCategory_ = HomeBuildCategory::CustomSprites;
                SetFeedback(std::string(PickLangText(language_,
                    "Sprite seleccionado: haz clic en el suelo para colocar.",
                    "Sprite selected: click on the floor to place.")), true);
                return true;
            }
            InteractWithHomeObject(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::HomeInteractObject:
            InteractWithHomeObject(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::HomeEditPlaceAt: {
            const PointInt roomPoint = CanvasToHomeRoomOffset(
                canvasPos.posX, canvasPos.posY, homeZoomLevel_,
                GetHomeRoomStageShiftX(), GetHomeRoomStageShiftY());
            PlaceHeldHomeObject(roomPoint.posX, roomPoint.posY);
            return true;
        }
        case UiHitTargetKind::RotateHeldHomeObject:
            RotateHeldHomeObject();
            return true;
        case UiHitTargetKind::BringHomeObjectForward:
            AdjustHeldHomeObjectLayer(1);
            return true;
        case UiHitTargetKind::SendHomeObjectBackward:
            AdjustHeldHomeObjectLayer(-1);
            return true;
        default:
            return false;
    }
}

bool SupportGame::DeleteBuiltInHomeObject(const int objectKind) {
    // EN: Remove a built-in furniture item or laptop/chair pair with Undo support
    // ES: Elimina un mueble integrado o el par laptop/silla con soporte de Deshacer
    if (objectKind >= 0 && static_cast<std::size_t>(objectKind) < kHomeItemCount) {
        const std::size_t itemIdx = static_cast<std::size_t>(objectKind);
        if (!ownedHomeItems_[itemIdx]) {
            return false;
        }
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        ownedHomeItems_[itemIdx] = false;
        if (selectedEditObject_ == objectKind) {
            selectedEditObject_ = -1;
        }
        CommitImmediateRoomCommand(beforeState, "Delete Built-in Object");
        SetFeedback(std::string(PickLangText(language_, "Objeto eliminado.", "Object deleted.")), true);
        return true;
    }
    if ((objectKind == kHomePlacementChair || objectKind == kHomePlacementLaptop) &&
        builderShowLaptopChair_) {
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        builderShowLaptopChair_ = false;
        if (selectedEditObject_ == kHomePlacementChair || selectedEditObject_ == kHomePlacementLaptop) {
            selectedEditObject_ = -1;
        }
        CommitImmediateRoomCommand(beforeState, "Delete Laptop & Chair");
        SetFeedback(std::string(PickLangText(language_, "Laptop y silla eliminadas.", "Laptop & chair deleted.")), true);
        return true;
    }
    return false;
}

void SupportGame::ApplyBuilderEditToolAt(const int roomOffsetX, const int roomOffsetY,
                                         const int pickedBuiltInObjectKind) {
    const PointInt tile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const int customIdx = FindCustomSpriteObjectAtTile(tile.posX, tile.posY);

    switch (activeEditTool_) {
        case BuilderEditTool::Eyedropper:
            SampleEyedropperAt(roomOffsetX, roomOffsetY, pickedBuiltInObjectKind);
            return;
        case BuilderEditTool::ColorTint:
            ApplyColorToBuilderElementAt(roomOffsetX, roomOffsetY, pickedBuiltInObjectKind);
            return;
        case BuilderEditTool::Rotate:
            if (customIdx >= 0) {
                selectedCustomObjectIndex_ = customIdx;
                selectedEditObject_ = -1;
                RotateHeldHomeObject();
            } else if (pickedBuiltInObjectKind >= 0) {
                selectedEditObject_ = pickedBuiltInObjectKind;
                selectedCustomObjectIndex_ = -1;
                RotateHeldHomeObject();
                selectedEditObject_ = -1;
            }
            return;
        case BuilderEditTool::Delete: {
            if (customIdx >= 0) {
                selectedCustomObjectIndex_ = customIdx;
                DeleteSelectedCustomSpriteObject();
                return;
            }
            if (pickedBuiltInObjectKind >= 0 && DeleteBuiltInHomeObject(pickedBuiltInObjectKind)) {
                return;
            }
            if (tile.posX >= 0 && tile.posX < homeGridWidth_ &&
                tile.posY >= 0 && tile.posY < homeGridDepth_) {
                const auto colTileU = static_cast<std::size_t>(tile.posX);
                const auto colTileV = static_cast<std::size_t>(tile.posY);
                if (colTileV < homeWallsU_.size() && colTileU < homeWallsU_[colTileV].size() &&
                    homeWallsU_[colTileV][colTileU].kind == WallSegmentKind::ColumnWall) {
                    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
                    homeWallsU_[colTileV][colTileU] = HomeWallSegment{};
                    CommitImmediateRoomCommand(beforeState, "Delete Column");
                    SetFeedback(std::string(PickLangText(language_, "Columna eliminada.", "Column deleted.")), true);
                    return;
                }
            }
            const HomeWallEdgeTarget targetWall = FindBestWallEdgeAt(roomOffsetX, roomOffsetY, true, false);
            if (targetWall.isValid && targetWall.edgeIndex >= 0 && targetWall.spanIndex >= 0) {
                auto& wallGrid = targetWall.isVerticalV ? homeWallsV_ : homeWallsU_;
                const auto edgeIdx = static_cast<std::size_t>(targetWall.edgeIndex);
                const auto spanIdx = static_cast<std::size_t>(targetWall.spanIndex);
                if (edgeIdx < wallGrid.size() && spanIdx < wallGrid[edgeIdx].size()) {
                    HomeWallSegment& segRef = wallGrid[edgeIdx][spanIdx];
                    if (segRef.kind != WallSegmentKind::None || segRef.hasColumn) {
                        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
                        if (segRef.hasColumn && segRef.kind != WallSegmentKind::None &&
                            segRef.kind != WallSegmentKind::ColumnWall) {
                            segRef.hasColumn = false;
                            CommitImmediateRoomCommand(beforeState, "Delete Column");
                            SetFeedback(std::string(PickLangText(language_, "Columna eliminada.", "Column deleted.")), true);
                        } else {
                            segRef = HomeWallSegment{};
                            CommitImmediateRoomCommand(beforeState, "Delete Wall");
                            SetFeedback(std::string(PickLangText(language_, "Pared demolida.", "Wall demolished.")), true);
                        }
                        return;
                    }
                }
            }
            if (tile.posX >= 0 && tile.posX < homeGridWidth_ &&
                tile.posY >= 0 && tile.posY < homeGridDepth_) {
                const auto tileU = static_cast<std::size_t>(tile.posX);
                const auto tileV = static_cast<std::size_t>(tile.posY);
                if (homeTileFloors_[tileU][tileV] != TileFloorKind::InheritGlobal ||
                    homeCustomTileSprites_[tileU][tileV] != 0) {
                    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
                    homeTileFloors_[tileU][tileV] = TileFloorKind::InheritGlobal;
                    homeCustomTileSprites_[tileU][tileV] = 0;
                    CommitImmediateRoomCommand(beforeState, "Clear Floor Tile");
                    SetFeedback(std::string(PickLangText(language_, "Baldosa eliminada.", "Floor tile cleared.")), true);
                }
            }
            return;
        }
        case BuilderEditTool::Move:
            if (selectedEditObject_ >= 0 || selectedCustomObjectIndex_ >= 0) {
                PlaceHeldHomeObject(roomOffsetX, roomOffsetY);
                selectedCustomObjectIndex_ = -1;
            } else if (customIdx >= 0) {
                selectedCustomObjectIndex_ = customIdx;
                SetFeedback(std::string(PickLangText(language_,
                    "Sprite seleccionado: haz clic en otra celda para moverlo.",
                    "Sprite selected: click another tile to move it.")), true);
            } else if (pickedBuiltInObjectKind >= 0) {
                InteractWithHomeObject(pickedBuiltInObjectKind);
            }
            return;
        case BuilderEditTool::Pan:
            return;
    }
}

bool SupportGame::CopySelectedObject() {
    if (selectedCustomObjectIndex_ >= 0 &&
        selectedCustomObjectIndex_ < static_cast<int>(customSpriteObjects_.size())) {
        objectClipboard_ = ObjectClipboardEntry{};
        objectClipboard_.valid = true;
        objectClipboard_.isCustomSprite = true;
        objectClipboard_.customData = customSpriteObjects_[static_cast<std::size_t>(selectedCustomObjectIndex_)];
        SetFeedback(std::string(PickLangText(language_, "Sprite copiado al portapapeles!", "Sprite copied to clipboard!")), true);
        return true;
    }
    const int targetIdx = (selectedEditObject_ >= 0) ? selectedEditObject_ : lastEditedObject_;
    if (targetIdx >= 0 && static_cast<std::size_t>(targetIdx) < kHomePlacementCount) {
        const int customSprite = homeObjectCustomSprites_[static_cast<std::size_t>(targetIdx)];
        if (customSprite > 0) {
            objectClipboard_ = ObjectClipboardEntry{};
            objectClipboard_.valid = true;
            objectClipboard_.isCustomSprite = true;
            objectClipboard_.customData.spriteId = customSprite;
            objectClipboard_.customData.tileU = homePlacements_[static_cast<std::size_t>(targetIdx)].tileU;
            objectClipboard_.customData.tileV = homePlacements_[static_cast<std::size_t>(targetIdx)].tileV;
            objectClipboard_.customData.rotationStep = homePlacements_[static_cast<std::size_t>(targetIdx)].rotationStep;
            objectClipboard_.customData.tintColor = homeObjectTints_[static_cast<std::size_t>(targetIdx)];
            SetFeedback(std::string(PickLangText(language_, "Objeto copiado!", "Object copied!")), true);
            return true;
        }
    }
    SetFeedback(std::string(PickLangText(language_,
        "Selecciona un sprite u objeto para copiar.",
        "Select a sprite or object to copy.")), false);
    return false;
}

bool SupportGame::PasteCopiedObject() {
    if (!objectClipboard_.valid || !objectClipboard_.isCustomSprite) {
        SetFeedback(std::string(PickLangText(language_, "Portapapeles vacío.", "Clipboard empty.")), false);
        return false;
    }
    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
    CustomSpriteObjectPlacement pasted = objectClipboard_.customData;
    pasted.tileU = std::clamp(pasted.tileU + 1, 0, homeGridWidth_ - 1);
    pasted.tileV = std::clamp(pasted.tileV, 0, homeGridDepth_ - 1);
    customSpriteObjects_.push_back(pasted);
    selectedCustomObjectIndex_ = static_cast<int>(customSpriteObjects_.size()) - 1;
    CommitImmediateRoomCommand(beforeState, "Paste Object");
    SetFeedback(std::string(PickLangText(language_, "Objeto pegado!", "Object pasted!")), true);
    return true;
}

bool SupportGame::DuplicateSelectedObject() {
    if (!CopySelectedObject()) {
        return false;
    }
    return PasteCopiedObject();
}


void SupportGame::BeginEditToolStroke() {
    if (!isHomeEditMode_ || !IsDragCapableEditTool()) {
        return;
    }
    hasActiveEditToolStroke_ = true;
    editStrokeTarget_ = EditStrokeTargetKind::None;
    editStrokeAppliedCount_ = 0;
    paintStrokeBeforeState_ = CaptureActiveRoomSceneData();
    lastStrokeTile_ = PointInt{-1, -1};
    lastStrokeEdge_ = HomeWallEdgeTarget{};
}

bool SupportGame::DeleteBuilderElementAtTileOrWall(const int roomOffsetX,
                                                   const int roomOffsetY,
                                                   const bool isDragContinuation) {
    const PointInt tile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const PointInt clampedTile{
        std::clamp(tile.posX, 0, homeGridWidth_ - 1),
        std::clamp(tile.posY, 0, homeGridDepth_ - 1)};

    auto deleteCustomSpriteAtTile = [&](const int tileU, const int tileV) -> bool {
        bool removedAny = false;
        int customIdx = FindCustomSpriteObjectAtTile(tileU, tileV);
        while (customIdx >= 0) {
            customSpriteObjects_.erase(customSpriteObjects_.begin() + customIdx);
            if (selectedCustomObjectIndex_ == customIdx) {
                selectedCustomObjectIndex_ = -1;
            } else if (selectedCustomObjectIndex_ > customIdx) {
                --selectedCustomObjectIndex_;
            }
            ++editStrokeAppliedCount_;
            removedAny = true;
            if (!isDragContinuation) {
                break;
            }
            customIdx = FindCustomSpriteObjectAtTile(tileU, tileV);
        }
        return removedAny;
    };

    auto deleteWallAtCursor = [&]() -> bool {
        const HomeWallEdgeTarget targetWall = FindBestWallEdgeAt(roomOffsetX, roomOffsetY, true, false);
        if (!targetWall.isValid || targetWall.edgeIndex < 0 || targetWall.spanIndex < 0) {
            return false;
        }
        auto& wallGrid = targetWall.isVerticalV ? homeWallsV_ : homeWallsU_;
        const auto edgeIdx = static_cast<std::size_t>(targetWall.edgeIndex);
        const auto spanIdx = static_cast<std::size_t>(targetWall.spanIndex);
        if (edgeIdx >= wallGrid.size() || spanIdx >= wallGrid[edgeIdx].size()) {
            return false;
        }
        HomeWallSegment& segRef = wallGrid[edgeIdx][spanIdx];
        if (segRef.kind == WallSegmentKind::None) {
            return false;
        }
        segRef = HomeWallSegment{};
        lastStrokeEdge_ = targetWall;
        ++editStrokeAppliedCount_;
        return true;
    };

    auto clearFloorTileAt = [&](const int tileU, const int tileV) -> bool {
        if (tileU < 0 || tileU >= homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
            return false;
        }
        const auto u = static_cast<std::size_t>(tileU);
        const auto v = static_cast<std::size_t>(tileV);
        if (homeTileFloors_[u][v] == TileFloorKind::EmptyVoid ||
            (homeTileFloors_[u][v] == TileFloorKind::InheritGlobal &&
             homeCustomTileSprites_[u][v] == 0)) {
            return false;
        }
        homeTileFloors_[u][v] = TileFloorKind::InheritGlobal;
        homeCustomTileSprites_[u][v] = 0;
        homeTileTints_[u][v] = ColorRGBA{255, 255, 255, 255};
        ++editStrokeAppliedCount_;
        return true;
    };

    auto removeFloorCellAt = [&](const int tileU, const int tileV) -> bool {
        if (tileU < 0 || tileU >= homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
            return false;
        }
        const auto u = static_cast<std::size_t>(tileU);
        const auto v = static_cast<std::size_t>(tileV);
        if (homeTileFloors_[u][v] == TileFloorKind::EmptyVoid) {
            return false;
        }
        homeTileFloors_[u][v] = TileFloorKind::EmptyVoid;
        homeCustomTileSprites_[u][v] = 0;
        homeTileTints_[u][v] = ColorRGBA{255, 255, 255, 255};
        ++editStrokeAppliedCount_;
        return true;
    };

    if (editStrokeTarget_ == EditStrokeTargetKind::None) {
        if (deleteCustomSpriteAtTile(tile.posX, tile.posY)) {
            editStrokeTarget_ = EditStrokeTargetKind::CustomSprite;
            lastStrokeTile_ = clampedTile;
            SetFeedback(std::string(PickLangText(language_, "Sprite eliminado.", "Sprite deleted.")), true);
            return true;
        }
        if (deleteWallAtCursor()) {
            editStrokeTarget_ = EditStrokeTargetKind::Wall;
            SetFeedback(std::string(PickLangText(language_, "Pared demolida.", "Wall demolished.")), true);
            return true;
        }
        if (clearFloorTileAt(tile.posX, tile.posY)) {
            editStrokeTarget_ = EditStrokeTargetKind::FloorTile;
            lastStrokeTile_ = clampedTile;
            SetFeedback(std::string(PickLangText(language_, "Baldosa eliminada.", "Floor tile cleared.")), true);
            return true;
        }
        if (removeFloorCellAt(tile.posX, tile.posY)) {
            editStrokeTarget_ = EditStrokeTargetKind::FloorCell;
            lastStrokeTile_ = clampedTile;
            SetFeedback(std::string(PickLangText(language_, "Celda de piso quitada.", "Floor cell removed.")), true);
            return true;
        }
        return false;
    }

    if (editStrokeTarget_ == EditStrokeTargetKind::Wall) {
        if (deleteWallAtCursor()) {
            SetFeedback(std::string(PickLangText(language_, "Pared demolida.", "Wall demolished.")), true);
            return true;
        }
        return false;
    }

    if (editStrokeTarget_ == EditStrokeTargetKind::CustomSprite) {
        const PointInt prevTile = (lastStrokeTile_.posX >= 0) ? lastStrokeTile_ : clampedTile;
        lastStrokeTile_ = clampedTile;
        bool changed = false;
        ForEachGridTileOnLine(prevTile, clampedTile, [&](const int tileU, const int tileV) {
            if (deleteCustomSpriteAtTile(tileU, tileV)) {
                changed = true;
            }
        });
        if (changed) {
            SetFeedback(std::string(PickLangText(language_, "Sprite eliminado.", "Sprite deleted.")), true);
        }
        return changed;
    }

    if (editStrokeTarget_ == EditStrokeTargetKind::FloorTile) {
        const PointInt prevTile = (lastStrokeTile_.posX >= 0) ? lastStrokeTile_ : clampedTile;
        lastStrokeTile_ = clampedTile;
        bool changed = false;
        ForEachGridTileOnLine(prevTile, clampedTile, [&](const int tileU, const int tileV) {
            if (clearFloorTileAt(tileU, tileV)) {
                changed = true;
            }
        });
        if (changed) {
            SetFeedback(std::string(PickLangText(language_, "Baldosa eliminada.", "Floor tile cleared.")), true);
        }
        return changed;
    }

    if (editStrokeTarget_ == EditStrokeTargetKind::FloorCell) {
        const PointInt prevTile = (lastStrokeTile_.posX >= 0) ? lastStrokeTile_ : clampedTile;
        lastStrokeTile_ = clampedTile;
        bool changed = false;
        ForEachGridTileOnLine(prevTile, clampedTile, [&](const int tileU, const int tileV) {
            if (removeFloorCellAt(tileU, tileV)) {
                changed = true;
            }
        });
        if (changed) {
            SetFeedback(std::string(PickLangText(language_, "Celda de piso quitada.", "Floor cell removed.")), true);
        }
        return changed;
    }

    return false;
}

bool SupportGame::ColorBuilderElementAt(const int roomOffsetX,
                                        const int roomOffsetY,
                                        const int pickedBuiltInObjectKind,
                                        const bool isDragContinuation) {
    const ColorRGBA activeTint = GetSelectedBuilderColor();
    const PointInt tile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const PointInt clampedTile{
        std::clamp(tile.posX, 0, homeGridWidth_ - 1),
        std::clamp(tile.posY, 0, homeGridDepth_ - 1)};

    auto colorsEqual = [](const ColorRGBA lhs, const ColorRGBA rhs) noexcept {
        return lhs.red == rhs.red && lhs.green == rhs.green &&
               lhs.blue == rhs.blue && lhs.alpha == rhs.alpha;
    };

    auto tintCustomSpriteAtTile = [&](const int tileU, const int tileV) -> bool {
        const int customIdx = FindCustomSpriteObjectAtTile(tileU, tileV);
        if (customIdx < 0) {
            return false;
        }
        auto& spriteRef = customSpriteObjects_[static_cast<std::size_t>(customIdx)];
        if (colorsEqual(spriteRef.tintColor, activeTint)) {
            return false;
        }
        spriteRef.tintColor = activeTint;
        selectedCustomObjectIndex_ = customIdx;
        ++editStrokeAppliedCount_;
        return true;
    };

    auto tintBuiltInObject = [&]() -> bool {
        if (pickedBuiltInObjectKind < 0 ||
            static_cast<std::size_t>(pickedBuiltInObjectKind) >= kHomePlacementCount) {
            return false;
        }
        ColorRGBA& tintRef = homeObjectTints_[static_cast<std::size_t>(pickedBuiltInObjectKind)];
        if (colorsEqual(tintRef, activeTint)) {
            return false;
        }
        tintRef = activeTint;
        lastEditedObject_ = pickedBuiltInObjectKind;
        ++editStrokeAppliedCount_;
        return true;
    };

    auto tintWallAtCursor = [&]() -> bool {
        const HomeWallEdgeTarget targetWall = FindBestWallEdgeAt(roomOffsetX, roomOffsetY, true, false);
        if (!targetWall.isValid || targetWall.edgeIndex < 0 || targetWall.spanIndex < 0) {
            return false;
        }
        auto& wallGrid = targetWall.isVerticalV ? homeWallsV_ : homeWallsU_;
        const auto edgeIdx = static_cast<std::size_t>(targetWall.edgeIndex);
        const auto spanIdx = static_cast<std::size_t>(targetWall.spanIndex);
        if (edgeIdx >= wallGrid.size() || spanIdx >= wallGrid[edgeIdx].size()) {
            return false;
        }
        HomeWallSegment& segRef = wallGrid[edgeIdx][spanIdx];
        if (segRef.kind == WallSegmentKind::None) {
            return false;
        }
        if (colorsEqual(segRef.wallTint, activeTint) && colorsEqual(segRef.wallpaperTint, activeTint)) {
            return false;
        }
        segRef.wallTint = activeTint;
        segRef.wallpaperTint = activeTint;
        lastStrokeEdge_ = targetWall;
        ++editStrokeAppliedCount_;
        return true;
    };

    auto tintFloorTileAt = [&](const int tileU, const int tileV) -> bool {
        const auto u = static_cast<std::size_t>(std::clamp(tileU, 0, homeGridWidth_ - 1));
        const auto v = static_cast<std::size_t>(std::clamp(tileV, 0, homeGridDepth_ - 1));
        if (colorsEqual(homeTileTints_[u][v], activeTint)) {
            return false;
        }
        homeTileTints_[u][v] = activeTint;
        ++editStrokeAppliedCount_;
        return true;
    };

    if (editStrokeTarget_ == EditStrokeTargetKind::None) {
        if (FindCustomSpriteObjectAtTile(tile.posX, tile.posY) >= 0) {
            editStrokeTarget_ = EditStrokeTargetKind::CustomSprite;
            lastStrokeTile_ = clampedTile;
            if (tintCustomSpriteAtTile(tile.posX, tile.posY)) {
                SetFeedback(std::string(PickLangText(language_, "Color aplicado al sprite!", "Color applied to sprite!")), true);
                return true;
            }
            return false;
        }
        if (pickedBuiltInObjectKind >= 0 &&
            static_cast<std::size_t>(pickedBuiltInObjectKind) < kHomePlacementCount) {
            editStrokeTarget_ = EditStrokeTargetKind::BuiltInObject;
            if (tintBuiltInObject()) {
                SetFeedback(std::string(PickLangText(language_, "Color aplicado al objeto!", "Color applied to object!")), true);
                return true;
            }
            return false;
        }
        const HomeWallEdgeTarget hitWall = FindBestWallEdgeAt(roomOffsetX, roomOffsetY, true, false);
        if (hitWall.isValid) {
            editStrokeTarget_ = EditStrokeTargetKind::Wall;
            if (tintWallAtCursor()) {
                SetFeedback(std::string(PickLangText(language_, "Color aplicado a la pared!", "Color applied to wall!")), true);
                return true;
            }
            return false;
        }
        editStrokeTarget_ = EditStrokeTargetKind::FloorTile;
        lastStrokeTile_ = clampedTile;
        if (tintFloorTileAt(clampedTile.posX, clampedTile.posY)) {
            SetFeedback(std::string(PickLangText(language_, "Color aplicado al suelo!", "Color applied to floor!")), true);
            return true;
        }
        return false;
    }

    (void)isDragContinuation;
    if (editStrokeTarget_ == EditStrokeTargetKind::Wall) {
        if (tintWallAtCursor()) {
            SetFeedback(std::string(PickLangText(language_, "Color aplicado a la pared!", "Color applied to wall!")), true);
            return true;
        }
        return false;
    }
    if (editStrokeTarget_ == EditStrokeTargetKind::BuiltInObject) {
        if (tintBuiltInObject()) {
            SetFeedback(std::string(PickLangText(language_, "Color aplicado al objeto!", "Color applied to object!")), true);
            return true;
        }
        return false;
    }
    if (editStrokeTarget_ == EditStrokeTargetKind::CustomSprite) {
        const PointInt prevTile = (lastStrokeTile_.posX >= 0) ? lastStrokeTile_ : clampedTile;
        lastStrokeTile_ = clampedTile;
        bool changed = false;
        ForEachGridTileOnLine(prevTile, clampedTile, [&](const int tileU, const int tileV) {
            if (tintCustomSpriteAtTile(tileU, tileV)) {
                changed = true;
            }
        });
        if (changed) {
            SetFeedback(std::string(PickLangText(language_, "Color aplicado al sprite!", "Color applied to sprite!")), true);
        }
        return changed;
    }
    if (editStrokeTarget_ == EditStrokeTargetKind::FloorTile) {
        const PointInt prevTile = (lastStrokeTile_.posX >= 0) ? lastStrokeTile_ : clampedTile;
        lastStrokeTile_ = clampedTile;
        bool changed = false;
        ForEachGridTileOnLine(prevTile, clampedTile, [&](const int tileU, const int tileV) {
            if (tintFloorTileAt(tileU, tileV)) {
                changed = true;
            }
        });
        if (changed) {
            SetFeedback(std::string(PickLangText(language_, "Color aplicado al suelo!", "Color applied to floor!")), true);
        }
        return changed;
    }
    return false;
}

void SupportGame::ContinueEditToolStrokeAt(const int roomOffsetX,
                                           const int roomOffsetY,
                                           const int pickedBuiltInObjectKind) {
    if (!hasActiveEditToolStroke_ || !isHomeEditMode_) {
        return;
    }
    const bool isDragContinuation = (editStrokeTarget_ != EditStrokeTargetKind::None);
    if (activeEditTool_ == BuilderEditTool::Delete) {
        (void)DeleteBuilderElementAtTileOrWall(roomOffsetX, roomOffsetY, isDragContinuation);
    } else if (activeEditTool_ == BuilderEditTool::ColorTint) {
        (void)ColorBuilderElementAt(roomOffsetX, roomOffsetY, pickedBuiltInObjectKind, isDragContinuation);
    }
}

void SupportGame::EndEditToolStroke() {
    if (!hasActiveEditToolStroke_) {
        return;
    }
    const int appliedCount = editStrokeAppliedCount_;
    const EditStrokeTargetKind targetKind = editStrokeTarget_;
    hasActiveEditToolStroke_ = false;
    editStrokeTarget_ = EditStrokeTargetKind::None;
    editStrokeAppliedCount_ = 0;

    if (appliedCount > 0) {
        if (activeEditTool_ == BuilderEditTool::Delete) {
            CommitImmediateRoomCommand(paintStrokeBeforeState_, "Delete Stroke");
            if (appliedCount > 1) {
                if (targetKind == EditStrokeTargetKind::Wall) {
                    SetFeedback(std::to_string(appliedCount) +
                                    std::string(PickLangText(language_, " paredes demolidas.", " walls demolished.")),
                                true);
                } else if (targetKind == EditStrokeTargetKind::FloorTile) {
                    SetFeedback(std::to_string(appliedCount) +
                                    std::string(PickLangText(language_, " baldosas eliminadas.", " floor tiles cleared.")),
                                true);
                } else if (targetKind == EditStrokeTargetKind::FloorCell) {
                    SetFeedback(std::to_string(appliedCount) +
                                    std::string(PickLangText(language_, " celdas quitadas.", " floor cells removed.")),
                                true);
                } else if (targetKind == EditStrokeTargetKind::CustomSprite) {
                    SetFeedback(std::to_string(appliedCount) +
                                    std::string(PickLangText(language_, " sprites eliminados.", " sprites deleted.")),
                                true);
                }
            }
        } else if (activeEditTool_ == BuilderEditTool::ColorTint) {
            CommitImmediateRoomCommand(paintStrokeBeforeState_, "Color Stroke");
            if (appliedCount > 1) {
                SetFeedback(std::string(PickLangText(language_, "Color aplicado (", "Color applied (")) +
                                std::to_string(appliedCount) + ").",
                            true);
            }
        }
    }
}


} // namespace PixelDesk
