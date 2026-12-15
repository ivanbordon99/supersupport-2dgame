#include "RoomLayoutEngine.hpp"

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace PixelDesk {

namespace {

[[nodiscard]] int ParseIntOrDefault(const std::string_view token, const int fallbackValue) noexcept {
    if (token.empty()) {
        return fallbackValue;
    }
    int parsedValue = fallbackValue;
    const auto [ptr, ec] = std::from_chars(token.data(), token.data() + token.size(), parsedValue);
    if (ec != std::errc{} || ptr != token.data() + token.size()) {
        return fallbackValue;
    }
    return parsedValue;
}

[[nodiscard]] std::string_view TrimAsciiWhitespace(std::string_view inputText) noexcept {
    while (!inputText.empty() && (inputText.front() == ' ' || inputText.front() == '\t' || inputText.front() == '\r')) {
        inputText.remove_prefix(1);
    }
    while (!inputText.empty() && (inputText.back() == ' ' || inputText.back() == '\t' || inputText.back() == '\r')) {
        inputText.remove_suffix(1);
    }
    return inputText;
}

void InitializeDefaultWalls(RoomPlaceDefinition& roomDef,
                            const WallpaperStyleKind backWallStyle,
                            const bool addFrontDoor) {
    for (int edgeIdx = 0; edgeIdx < kHomeWallEdgeLines; ++edgeIdx) {
        for (int spanIdx = 0; spanIdx < kMaxHomeGridTiles; ++spanIdx) {
            roomDef.wallsU[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)] = HomeWallSegment{};
            roomDef.wallsV[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)] = HomeWallSegment{};
        }
    }
    for (int spanIdx = 0; spanIdx < roomDef.gridWidth; ++spanIdx) {
        roomDef.wallsU[0][static_cast<std::size_t>(spanIdx)] = HomeWallSegment{WallSegmentKind::SolidWall, backWallStyle};
    }
    for (int spanIdx = 0; spanIdx < roomDef.gridDepth; ++spanIdx) {
        roomDef.wallsV[0][static_cast<std::size_t>(spanIdx)] = HomeWallSegment{WallSegmentKind::SolidWall, backWallStyle};
    }
    if (addFrontDoor && roomDef.gridDepth > 4) {
        roomDef.wallsV[0][4] = HomeWallSegment{WallSegmentKind::DoorWall, backWallStyle};
    }
}

void FillUniformFloorTiles(RoomPlaceDefinition& roomDef, const TileFloorKind tileStyle) {
    for (int tileV = 0; tileV < kMaxHomeGridTiles; ++tileV) {
        for (int tileU = 0; tileU < kMaxHomeGridTiles; ++tileU) {
            roomDef.tileFloors[static_cast<std::size_t>(tileV)][static_cast<std::size_t>(tileU)] = tileStyle;
        }
    }
}

} // namespace

std::string RoomLayoutEngine::BuildDefaultRoomPath(const CityLocationKind locationKind) {
    std::string_view fileName = "player_home.room";
    switch (locationKind) {
        case CityLocationKind::PlayerHome:     fileName = "player_home.room"; break;
        case CityLocationKind::Hospital:       fileName = "hospital.room"; break;
        case CityLocationKind::ZCorpTower:     fileName = "zcorp_tower.room"; break;
        case CityLocationKind::OldBasilica:    fileName = "old_basilica.room"; break;
        case CityLocationKind::DowntownCafe:   fileName = "downtown_cafe.room"; break;
        case CityLocationKind::SouthCathedral: fileName = "south_cathedral.room"; break;
        case CityLocationKind::CityStadium:    fileName = "city_stadium.room"; break;
    }
    return std::string(kDefaultRoomsDir) + "/" + std::string(fileName);
}

RoomPlaceDefinition RoomLayoutEngine::CreatePresetRoom(const CityLocationKind locationKind) {
    RoomPlaceDefinition roomDef{};
    roomDef.placements = GetDefaultHomePlacements();
    roomDef.visibleOwnedItems.fill(false);

    switch (locationKind) {
        case CityLocationKind::PlayerHome:
            roomDef.roomId = "player_home";
            roomDef.titleEs = "Mi Casa";
            roomDef.titleEn = "My Home";
            roomDef.baseFloor = FloorStyleKind::DefaultGray;
            FillUniformFloorTiles(roomDef, TileFloorKind::InheritGlobal);
            InitializeDefaultWalls(roomDef, WallpaperStyleKind::CreamPlaster, true);
            break;

        case CityLocationKind::Hospital:
            roomDef.roomId = "hospital";
            roomDef.titleEs = "Hospital Central";
            roomDef.titleEn = "Central Hospital";
            roomDef.baseFloor = FloorStyleKind::CheckeredMarble;
            FillUniformFloorTiles(roomDef, TileFloorKind::MarbleTile);
            InitializeDefaultWalls(roomDef, WallpaperStyleKind::SkyStripes, true);
            roomDef.wallsU[0][3] = HomeWallSegment{WallSegmentKind::WindowWall, WallpaperStyleKind::SkyStripes};
            roomDef.wallsU[0][6] = HomeWallSegment{WallSegmentKind::WindowWall, WallpaperStyleKind::SkyStripes};
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::CozyBed)] = true;
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::PottedPlant)] = true;
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::ProDeskPc)] = true;
            break;

        case CityLocationKind::ZCorpTower:
            roomDef.roomId = "zcorp_tower";
            roomDef.titleEs = "Torre Z-Corp / LoG";
            roomDef.titleEn = "Z-Corp Tower / LoG";
            roomDef.baseFloor = FloorStyleKind::Cobblestone;
            FillUniformFloorTiles(roomDef, TileFloorKind::Azulejo);
            InitializeDefaultWalls(roomDef, WallpaperStyleKind::NightFloral, true);
            roomDef.wallsU[0][2] = HomeWallSegment{WallSegmentKind::WindowWall, WallpaperStyleKind::NightFloral};
            roomDef.wallsU[0][5] = HomeWallSegment{WallSegmentKind::WindowWall, WallpaperStyleKind::NightFloral};
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::ProDeskPc)] = true;
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::Bookshelf)] = true;
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::PottedPlant)] = true;
            break;

        case CityLocationKind::OldBasilica:
            roomDef.roomId = "old_basilica";
            roomDef.titleEs = "Basilica Historica";
            roomDef.titleEn = "Historic Basilica";
            roomDef.baseFloor = FloorStyleKind::OrnateAzulejo;
            FillUniformFloorTiles(roomDef, TileFloorKind::Cobblestone);
            InitializeDefaultWalls(roomDef, WallpaperStyleKind::WarmBrick, true);
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::WovenRug)] = true;
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::Bookshelf)] = true;
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::PottedPlant)] = true;
            break;

        case CityLocationKind::DowntownCafe:
            roomDef.roomId = "downtown_cafe";
            roomDef.titleEs = "Cafe & Tienda Centro";
            roomDef.titleEn = "Downtown Cafe & Shop";
            roomDef.baseFloor = FloorStyleKind::WarmWood;
            FillUniformFloorTiles(roomDef, TileFloorKind::OakWood);
            InitializeDefaultWalls(roomDef, WallpaperStyleKind::WoodPanel, true);
            roomDef.wallsU[0][4] = HomeWallSegment{WallSegmentKind::WindowWall, WallpaperStyleKind::WoodPanel};
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::WovenRug)] = true;
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::PottedPlant)] = true;
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::Bookshelf)] = true;
            break;

        case CityLocationKind::SouthCathedral:
            roomDef.roomId = "south_cathedral";
            roomDef.titleEs = "Catedral del Sur";
            roomDef.titleEn = "South Cathedral";
            roomDef.baseFloor = FloorStyleKind::CheckeredMarble;
            FillUniformFloorTiles(roomDef, TileFloorKind::MarbleTile);
            InitializeDefaultWalls(roomDef, WallpaperStyleKind::CreamPlaster, true);
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::WovenRug)] = true;
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::NightWindow)] = true;
            break;

        case CityLocationKind::CityStadium:
            roomDef.roomId = "city_stadium";
            roomDef.titleEs = "Estadio Municipal";
            roomDef.titleEn = "Municipal Stadium";
            roomDef.gridWidth = 16;
            roomDef.gridDepth = 14;
            roomDef.isOpenArea = true;
            roomDef.baseFloor = FloorStyleKind::Terracotta;
            for (int tileV = 0; tileV < roomDef.gridDepth; ++tileV) {
                for (int tileU = 0; tileU < roomDef.gridWidth; ++tileU) {
                    const bool isTrackRing = (tileU <= 1 || tileU >= roomDef.gridWidth - 2 ||
                                              tileV <= 1 || tileV >= roomDef.gridDepth - 2);
                    roomDef.tileFloors[static_cast<std::size_t>(tileV)][static_cast<std::size_t>(tileU)] =
                        isTrackRing ? TileFloorKind::StadiumTrack : TileFloorKind::GrassTurf;
                }
            }
            for (int edgeIdx = 0; edgeIdx < kHomeWallEdgeLines; ++edgeIdx) {
                for (int spanIdx = 0; spanIdx < kMaxHomeGridTiles; ++spanIdx) {
                    roomDef.wallsU[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)] = HomeWallSegment{};
                    roomDef.wallsV[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)] = HomeWallSegment{};
                }
            }
            roomDef.wallsU[0][0] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
            roomDef.wallsU[0][roomDef.gridWidth - 1] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
            roomDef.visibleOwnedItems[static_cast<std::size_t>(HomeItemKind::PottedPlant)] = true;
            break;
    }

    return roomDef;
}

bool RoomLayoutEngine::SaveRoomFile(const std::string_view filePath, const RoomPlaceDefinition& roomDef) {
    std::error_code fsError;
    const std::filesystem::path targetPath(filePath);
    if (targetPath.has_parent_path()) {
        std::filesystem::create_directories(targetPath.parent_path(), fsError);
    }

    const std::filesystem::path tempPath(targetPath.string() + ".tmp");
    const std::filesystem::path backupPath(targetPath.string() + ".bak");
    std::ofstream outStream(tempPath, std::ios::trunc);
    if (!outStream.is_open()) {
        return false;
    }

    const int safeGridW = std::clamp(roomDef.gridWidth, kMinHomeGridTiles, kMaxHomeGridTiles);
    const int safeGridD = std::clamp(roomDef.gridDepth, kMinHomeGridTiles, kMaxHomeGridTiles);

    outStream << "# SuperSupport External Room/Place Layout v1\n";
    outStream << "ROOM_ID=" << roomDef.roomId << "\n";
    outStream << "TITLE_ES=" << roomDef.titleEs << "\n";
    outStream << "TITLE_EN=" << roomDef.titleEn << "\n";
    outStream << "GRID_WIDTH=" << safeGridW << "\n";
    outStream << "GRID_DEPTH=" << safeGridD << "\n";
    outStream << "OPEN_AREA=" << (roomDef.isOpenArea ? 1 : 0) << "\n";
    outStream << "BASE_FLOOR=" << static_cast<int>(roomDef.baseFloor) << "\n";

    outStream << "OWNED_ITEMS=";
    for (int itemIdx = 0; itemIdx < static_cast<int>(kHomeItemCount); ++itemIdx) {
        if (itemIdx > 0) {
            outStream << ",";
        }
        outStream << (roomDef.visibleOwnedItems[static_cast<std::size_t>(itemIdx)] ? 1 : 0);
    }
    outStream << "\n";

    // EN: Write floor tile grid row by row
    // ES: Escribe la grilla de baldosas fila por fila
    for (int tileV = 0; tileV < safeGridD; ++tileV) {
        outStream << "FLOOR_ROW_" << tileV << "=";
        for (int tileU = 0; tileU < safeGridW; ++tileU) {
            if (tileU > 0) {
                outStream << ",";
            }
            outStream << static_cast<int>(
                roomDef.tileFloors[static_cast<std::size_t>(tileV)][static_cast<std::size_t>(tileU)]);
        }
        outStream << "\n";
    }

    // EN: Write U-edge and V-edge wall segments (kind:style)
    // ES: Escribe segmentos de pared en ejes U y V (tipo:estilo)
    auto writeWallEdges = [&](const char* prefix, const int edgeCount, const int spanCount,
                              const std::array<std::array<HomeWallSegment, kMaxHomeGridTiles>, kHomeWallEdgeLines>& grid) {
        for (int edgeIdx = 0; edgeIdx < edgeCount; ++edgeIdx) {
            outStream << prefix << edgeIdx << "=";
            for (int spanIdx = 0; spanIdx < spanCount; ++spanIdx) {
                if (spanIdx > 0) {
                    outStream << ",";
                }
                const HomeWallSegment seg = grid[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                outStream << static_cast<int>(seg.kind) << ":" << static_cast<int>(seg.wallpaper);
            }
            outStream << "\n";
        }
    };
    writeWallEdges("WALL_U_", safeGridD + 1, safeGridW, roomDef.wallsU);
    writeWallEdges("WALL_V_", safeGridW + 1, safeGridD, roomDef.wallsV);

    // EN: Write furniture/object placements (index,tileU,tileV,rotationStep,layerOffset)
    // ES: Escribe posiciones de muebles y objetos (indice,tileU,tileV,rotacion,capa)
    for (int objIdx = 0; objIdx < static_cast<int>(kHomePlacementCount); ++objIdx) {
        const HomeObjectPlacement& pos = roomDef.placements[static_cast<std::size_t>(objIdx)];
        outStream << "OBJECT_" << objIdx << "="
                  << pos.tileU << "," << pos.tileV << ","
                  << pos.rotationStep << "," << pos.layerOffset << "\n";
    }

    outStream.flush();
    const bool writeOk = outStream.good();
    outStream.close();
    if (!writeOk) {
        std::filesystem::remove(tempPath, fsError);
        return false;
    }
    // EN: Atomically rotate previous room layout to .bak before promoting .tmp
    // ES: Rota atómicamente el diseño previo a .bak antes de promover el archivo .tmp
    if (std::filesystem::exists(targetPath, fsError)) {
        std::filesystem::rename(targetPath, backupPath, fsError);
    }
    std::filesystem::rename(tempPath, targetPath, fsError);
    return !fsError;
}

namespace {

bool LoadRoomFileSingle(const std::filesystem::path& sourcePath, RoomPlaceDefinition& outRoom) {
    std::ifstream inStream{sourcePath};
    if (!inStream.is_open()) {
        return false;
    }

    RoomPlaceDefinition parsedRoom = RoomLayoutEngine::CreatePresetRoom(CityLocationKind::PlayerHome);
    std::string rawLine;
    bool parsedAnyField = false;

    while (std::getline(inStream, rawLine)) {
        const std::string_view lineView = TrimAsciiWhitespace(rawLine);
        if (lineView.empty() || lineView.front() == '#') {
            continue;
        }
        const std::size_t eqPos = lineView.find('=');
        if (eqPos == std::string_view::npos) {
            continue;
        }
        const std::string_view keyName = TrimAsciiWhitespace(lineView.substr(0, eqPos));
        const std::string_view valText = TrimAsciiWhitespace(lineView.substr(eqPos + 1U));
        parsedAnyField = true;

        if (keyName == "ROOM_ID") {
            parsedRoom.roomId = std::string(valText);
        } else if (keyName == "TITLE_ES") {
            parsedRoom.titleEs = std::string(valText);
        } else if (keyName == "TITLE_EN") {
            parsedRoom.titleEn = std::string(valText);
        } else if (keyName == "GRID_WIDTH") {
            parsedRoom.gridWidth = std::clamp(ParseIntOrDefault(valText, kHomeGridTiles),
                                              kMinHomeGridTiles, kMaxHomeGridTiles);
        } else if (keyName == "GRID_DEPTH") {
            parsedRoom.gridDepth = std::clamp(ParseIntOrDefault(valText, kHomeGridTiles),
                                              kMinHomeGridTiles, kMaxHomeGridTiles);
        } else if (keyName == "OPEN_AREA") {
            parsedRoom.isOpenArea = (ParseIntOrDefault(valText, 0) != 0);
        } else if (keyName == "BASE_FLOOR") {
            const int floorCode = std::clamp(ParseIntOrDefault(valText, 0), 0, static_cast<int>(kFloorStyleCount) - 1);
            parsedRoom.baseFloor = static_cast<FloorStyleKind>(floorCode);
        } else if (keyName == "OWNED_ITEMS") {
            std::stringstream rowStream{std::string(valText)};
            std::string tok;
            int idx = 0;
            while (idx < static_cast<int>(kHomeItemCount) && std::getline(rowStream, tok, ',')) {
                parsedRoom.visibleOwnedItems[static_cast<std::size_t>(idx)] =
                    (ParseIntOrDefault(TrimAsciiWhitespace(tok), 0) != 0);
                ++idx;
            }
        } else if (keyName.starts_with("FLOOR_ROW_")) {
            const int rowIdx = ParseIntOrDefault(keyName.substr(10), -1);
            if (rowIdx >= 0 && rowIdx < kMaxHomeGridTiles) {
                std::stringstream rowStream{std::string(valText)};
                std::string tok;
                int colIdx = 0;
                while (colIdx < kMaxHomeGridTiles && std::getline(rowStream, tok, ',')) {
                    const int styleVal = std::clamp(ParseIntOrDefault(TrimAsciiWhitespace(tok), 0),
                                                    0, static_cast<int>(kTileFloorKindCount) - 1);
                    parsedRoom.tileFloors[static_cast<std::size_t>(rowIdx)][static_cast<std::size_t>(colIdx)] =
                        static_cast<TileFloorKind>(styleVal);
                    ++colIdx;
                }
            }
        } else if (keyName.starts_with("WALL_U_") || keyName.starts_with("WALL_V_")) {
            const bool isWallV = keyName.starts_with("WALL_V_");
            const int edgeIdx = ParseIntOrDefault(keyName.substr(7), -1);
            if (edgeIdx >= 0 && edgeIdx < kHomeWallEdgeLines) {
                auto& targetGrid = isWallV ? parsedRoom.wallsV : parsedRoom.wallsU;
                std::stringstream rowStream{std::string(valText)};
                std::string tok;
                int spanIdx = 0;
                while (spanIdx < kMaxHomeGridTiles && std::getline(rowStream, tok, ',')) {
                    const std::string_view cellView = TrimAsciiWhitespace(tok);
                    const std::size_t colonPos = cellView.find(':');
                    if (colonPos != std::string_view::npos) {
                        const int kindVal = std::clamp(
                            ParseIntOrDefault(cellView.substr(0, colonPos), 0),
                            0, static_cast<int>(kWallSegmentKindCount) - 1);
                        const int styleVal = std::clamp(
                            ParseIntOrDefault(cellView.substr(colonPos + 1U), 0),
                            0, static_cast<int>(kWallpaperStyleCount) - 1);
                        targetGrid[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)] =
                            HomeWallSegment{static_cast<WallSegmentKind>(kindVal),
                                            static_cast<WallpaperStyleKind>(styleVal)};
                    }
                    ++spanIdx;
                }
            }
        } else if (keyName.starts_with("OBJECT_")) {
            const int objIdx = ParseIntOrDefault(keyName.substr(7), -1);
            if (objIdx >= 0 && objIdx < static_cast<int>(kHomePlacementCount)) {
                std::stringstream rowStream{std::string(valText)};
                std::string tok;
                std::array<int, 4> fields{};
                int fIdx = 0;
                while (fIdx < 4 && std::getline(rowStream, tok, ',')) {
                    fields[static_cast<std::size_t>(fIdx)] =
                        ParseIntOrDefault(TrimAsciiWhitespace(tok), 0);
                    ++fIdx;
                }
                if (fIdx >= 2) {
                    HomeObjectPlacement& pos = parsedRoom.placements[static_cast<std::size_t>(objIdx)];
                    pos.tileU = std::clamp(fields[0], 0, parsedRoom.gridWidth - 1);
                    pos.tileV = std::clamp(fields[1], 0, parsedRoom.gridDepth - 1);
                    pos.rotationStep = ((fields[2] % 4) + 4) % 4;
                    pos.layerOffset = std::clamp(fields[3], -2, 2);
                }
            }
        }
    }

    if (!parsedAnyField) {
        return false;
    }
    outRoom = std::move(parsedRoom);
    return true;
}

} // namespace

bool RoomLayoutEngine::LoadRoomFile(const std::string_view filePath, RoomPlaceDefinition& outRoom) {
    // EN: Try primary room file first, then fall back to .bak if missing or corrupted
    // ES: Intenta cargar el archivo principal primero y recurre a .bak si falta o está corrupto
    const std::filesystem::path primaryPath(filePath);
    if (LoadRoomFileSingle(primaryPath, outRoom)) {
        return true;
    }
    const std::filesystem::path backupPath(primaryPath.string() + ".bak");
    return LoadRoomFileSingle(backupPath, outRoom);
}

void RoomLayoutEngine::EnsureDefaultRoomFilesExist() {
    static constexpr std::array<CityLocationKind, 7> kAllLocations = {{
        CityLocationKind::PlayerHome,
        CityLocationKind::Hospital,
        CityLocationKind::ZCorpTower,
        CityLocationKind::OldBasilica,
        CityLocationKind::DowntownCafe,
        CityLocationKind::SouthCathedral,
        CityLocationKind::CityStadium
    }};

    std::error_code fsError;
    for (const CityLocationKind locKind : kAllLocations) {
        const std::string filePath = BuildDefaultRoomPath(locKind);
        if (!std::filesystem::exists(filePath, fsError)) {
            const RoomPlaceDefinition preset = CreatePresetRoom(locKind);
            (void)SaveRoomFile(filePath, preset);
        }
    }
}

} // namespace PixelDesk
