#pragma once

#include "Types.hpp"

#include <cstdint>
#include <string_view>
#include <vector>

namespace PixelDesk {

// EN: Logical terrain classification for each 256x256 map cell
// ES: Clasificación lógica de terreno para cada celda del mapa 256x256
enum class MapTileKind : std::uint8_t {
    Blocked  = 0,
    Water    = 1,
    Building = 2,
    Park     = 3,
    Street   = 4,
    Avenue   = 5,
    Bridge   = 6
};

// EN: Return localized human-readable label for a logical tile kind
// ES: Retorna la etiqueta legible localizada para un tipo de celda lógica
[[nodiscard]] constexpr std::string_view GetMapTileKindLabel(
    const MapTileKind tileKind,
    const GameLanguage language = GameLanguage::Spanish) noexcept {
    if (language == GameLanguage::English) {
        switch (tileKind) {
            case MapTileKind::Blocked:  return "Blocked";
            case MapTileKind::Water:    return "Water";
            case MapTileKind::Building: return "Building";
            case MapTileKind::Park:     return "Park";
            case MapTileKind::Street:   return "Street";
            case MapTileKind::Avenue:   return "Avenue";
            case MapTileKind::Bridge:   return "Bridge";
        }
        return "Blocked";
    }
    switch (tileKind) {
        case MapTileKind::Blocked:  return "Bloqueado";
        case MapTileKind::Water:    return "Agua";
        case MapTileKind::Building: return "Edificio";
        case MapTileKind::Park:     return "Parque";
        case MapTileKind::Street:   return "Calle";
        case MapTileKind::Avenue:   return "Avenida";
        case MapTileKind::Bridge:   return "Puente";
    }
    return "Bloqueado";
}

// EN: Per-cell logical state decoupled from GPU visual representation
// ES: Estado lógico por celda desacoplado de la representación visual en GPU
struct MapTileData {
    MapTileKind tileKind{MapTileKind::Blocked};
    bool walkable{false};
    std::uint8_t moveCost{255};
    std::uint8_t rawLuminance{0};
};

// EN: Result of a 256x256 A* route calculation between two map cells
// ES: Resultado de un cálculo de ruta A* en 256x256 entre dos celdas del mapa
struct MapRouteResult {
    bool found{false};
    std::vector<PointInt> pathTiles;
    int totalSteps{0};
    int totalMoveCost{0};
    float euclideanDistance{0.0F};
};

// EN: 2D urban mapping engine managing PNG/RGBA loading, 256x256 logical grid, CSV I/O, and debug state
// ES: Motor de mapeo urbano 2D que gestiona carga PNG/RGBA, grilla lógica 256x256, CSV y depuración
class MapEngine {
public:
    static constexpr int kMapGridWidth = 256;
    static constexpr int kMapGridHeight = 256;
    static constexpr std::uint8_t kBlockedMoveCost = 255;

    MapEngine();

    // EN: Load grayscale/RGBA PNG reference image and build the 256x256 logical grid
    // ES: Carga una imagen PNG en escala de grises/RGBA y construye la grilla lógica 256x256
    [[nodiscard]] bool LoadFromPng(std::string_view pngFilePath);

    // EN: Decode any 8-bit PNG file into an RGBA8 pixel buffer without mutating MapEngine state
    // ES: Decodifica un archivo PNG de 8 bits a un buffer RGBA8 sin modificar el estado del MapEngine
    [[nodiscard]] static bool DecodePngFileRgba(std::string_view pngFilePath,
                                                int& outWidth,
                                                int& outHeight,
                                                std::vector<std::uint8_t>& outPixels);

    // EN: Load logical grid states from an editable CSV file (x,y,kind,walkable,cost)
    // ES: Carga estados de la grilla lógica desde un archivo CSV editable (x,y,kind,walkable,cost)
    [[nodiscard]] bool LoadLogicalGridCsv(std::string_view csvFilePath);

    // EN: Save current 256x256 logical grid states to an editable CSV file
    // ES: Guarda los estados actuales de la grilla lógica 256x256 en un archivo CSV editable
    [[nodiscard]] bool SaveLogicalGridCsv(std::string_view csvFilePath) const;

    // EN: Query or mutate a single logical tile at discrete grid coordinates (x, y)
    // ES: Consulta o modifica una celda lógica en coordenadas discretas (x, y)
    [[nodiscard]] MapTileData GetTile(int tilePosX, int tilePosY) const noexcept;
    bool SetTile(int tilePosX, int tilePosY, MapTileData tileData) noexcept;
    [[nodiscard]] bool IsWalkable(int tilePosX, int tilePosY) const noexcept;
    [[nodiscard]] std::uint8_t GetMoveCost(int tilePosX, int tilePosY) const noexcept;

    // EN: Debug overlay controls for 256x256 grid alignment verification
    // ES: Controles de overlay de depuración para verificar alineación de la grilla 256x256
    void ToggleDebugOverlay() noexcept { debugOverlayEnabled_ = !debugOverlayEnabled_; }
    void SetDebugOverlayEnabled(const bool enabled) noexcept { debugOverlayEnabled_ = enabled; }
    [[nodiscard]] bool IsDebugOverlayEnabled() const noexcept { return debugOverlayEnabled_; }

    void SetHoveredTile(const PointInt tilePos) noexcept { hoveredTile_ = tilePos; }
    [[nodiscard]] PointInt GetHoveredTile() const noexcept { return hoveredTile_; }

    // EN: Build 256x256 RGBA8 overlay buffer visualizing walkable/blocked/water/avenue states
    // ES: Construye buffer RGBA8 256x256 visualizando estados transitables/bloqueados/agua/avenida
    [[nodiscard]] std::vector<std::uint8_t> BuildLogicalDebugRgba() const;

    // EN: Find nearest walkable cell around origin and compute A* route on 256x256 grid
    // ES: Busca la celda transitable más cercana y calcula ruta A* en la grilla 256x256
    [[nodiscard]] PointInt FindNearestWalkableTile(PointInt originTile, int maxRadius = 12) const noexcept;
    [[nodiscard]] MapRouteResult ComputeRoute(PointInt startTile,
                                              PointInt goalTile,
                                              bool allowParkShortcut = true) const;

    // EN: Route & GPS pin overlay state for GPU rendering
    // ES: Estado de rutas y pines GPS para renderizado en GPU
    void SetRouteDisplayState(PointInt unitTile,
                              PointInt markedPinTile,
                              MapRouteResult primaryRoute,
                              MapRouteResult alternateRoute,
                              bool showRoutes,
                              bool compareRoutes);
    [[nodiscard]] std::vector<std::uint8_t> BuildRouteOverlayRgba() const;
    [[nodiscard]] std::uint64_t GetRouteOverlayVersion() const noexcept { return routeOverlayVersion_; }
    [[nodiscard]] PointInt GetUnitTile() const noexcept { return unitTile_; }
    [[nodiscard]] PointInt GetMarkedPinTile() const noexcept { return markedPinTile_; }
    [[nodiscard]] const MapRouteResult& GetPrimaryRoute() const noexcept { return primaryRoute_; }
    [[nodiscard]] const MapRouteResult& GetAlternateRoute() const noexcept { return alternateRoute_; }
    [[nodiscard]] bool IsRoutesVisible() const noexcept { return showRoutes_; }
    [[nodiscard]] bool IsCompareRoutesEnabled() const noexcept { return compareRoutes_; }

    [[nodiscard]] bool IsLoaded() const noexcept { return imageLoaded_; }
    [[nodiscard]] int GetImageWidth() const noexcept { return imageWidth_; }
    [[nodiscard]] int GetImageHeight() const noexcept { return imageHeight_; }
    [[nodiscard]] const std::vector<std::uint8_t>& GetRgbaPixels() const noexcept { return rgbaPixels_; }
    [[nodiscard]] std::uint64_t GetTextureVersion() const noexcept { return textureVersion_; }
    [[nodiscard]] std::uint64_t GetLogicalGridVersion() const noexcept { return logicalGridVersion_; }

private:
    void BuildLogicalGridFromImage();
    [[nodiscard]] static MapTileData ClassifyLuminanceToTile(std::uint8_t luminanceValue) noexcept;
    [[nodiscard]] static bool IsValidTileCoord(int tilePosX, int tilePosY) noexcept;

    bool imageLoaded_{false};
    int imageWidth_{0};
    int imageHeight_{0};
    std::vector<std::uint8_t> rgbaPixels_;
    std::vector<MapTileData> logicalGrid_;
    bool debugOverlayEnabled_{false};
    PointInt hoveredTile_{-1, -1};
    std::uint64_t textureVersion_{0};
    std::uint64_t logicalGridVersion_{1};
    std::uint64_t routeOverlayVersion_{1};
    PointInt unitTile_{-1, -1};
    PointInt markedPinTile_{-1, -1};
    MapRouteResult primaryRoute_{};
    MapRouteResult alternateRoute_{};
    bool showRoutes_{true};
    bool compareRoutes_{false};
    mutable std::vector<int> pathGScore_;
    mutable std::vector<int> pathParentIdx_;
    mutable std::vector<std::uint8_t> pathClosedSet_;
};

} // namespace PixelDesk
