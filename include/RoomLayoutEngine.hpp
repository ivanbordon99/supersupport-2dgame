#pragma once

#include "Types.hpp"

#include <array>
#include <string>
#include <string_view>

namespace PixelDesk {

// EN: Externalized isometric room/place blueprint loaded from and saved to .room files
// ES: Plano externo de habitación o lugar isométrico cargado y guardado en archivos .room
struct RoomPlaceDefinition {
    std::string roomId{"player_home"};
    std::string titleEs{"Mi Casa"};
    std::string titleEn{"My Home"};
    int gridWidth{kHomeGridTiles};
    int gridDepth{kHomeGridTiles};
    bool isOpenArea{false};
    FloorStyleKind baseFloor{FloorStyleKind::DefaultGray};
    std::array<std::array<TileFloorKind, kMaxHomeGridTiles>, kMaxHomeGridTiles> tileFloors{};
    std::array<std::array<HomeWallSegment, kMaxHomeGridTiles>, kHomeWallEdgeLines> wallsU{};
    std::array<std::array<HomeWallSegment, kMaxHomeGridTiles>, kHomeWallEdgeLines> wallsV{};
    std::array<HomeObjectPlacement, kHomePlacementCount> placements{GetDefaultHomePlacements()};
    std::array<bool, kHomeItemCount> visibleOwnedItems{};
};

// EN: Engine for reading, writing, and managing external room/place layout files (assets/rooms/*.room)
// ES: Motor para leer, escribir y gestionar archivos externos de habitaciones y lugares (assets/rooms/*.room)
class RoomLayoutEngine {
public:
    static constexpr std::string_view kDefaultRoomsDir = "assets/rooms";

    // EN: Load a room/place definition from an external text layout file
    // ES: Carga la definición de una habitación o lugar desde un archivo de texto externo
    [[nodiscard]] static bool LoadRoomFile(std::string_view filePath, RoomPlaceDefinition& outRoom);

    // EN: Write a room/place definition to an external text layout file
    // ES: Escribe la definición de una habitación o lugar en un archivo de texto externo
    [[nodiscard]] static bool SaveRoomFile(std::string_view filePath, const RoomPlaceDefinition& roomDef);

    // EN: Build the canonical file path for a city location or player home
    // ES: Construye la ruta de archivo estándar para un lugar de la ciudad o la casa del jugador
    [[nodiscard]] static std::string BuildDefaultRoomPath(CityLocationKind locationKind);

    // EN: Generate a preset layout tailored to a specific city location or player home
    // ES: Genera una plantilla predefinida adaptada a un lugar de la ciudad o la casa del jugador
    [[nodiscard]] static RoomPlaceDefinition CreatePresetRoom(CityLocationKind locationKind);

    // EN: Ensure all default .room files exist in assets/rooms/ without overwriting user edits
    // ES: Garantiza que existan los archivos .room iniciales en assets/rooms/ sin sobrescribir cambios
    static void EnsureDefaultRoomFilesExist();
};

} // namespace PixelDesk
