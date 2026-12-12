#pragma once

#include "Camera2D.hpp"
#include "MapEngine.hpp"
#include "Types.hpp"

#include <cstdint>
#include <string_view>

namespace PixelDesk {

// EN: Real-time GPU color palettes for the grayscale urban map
// ES: Paletas de color en GPU intercambiables en tiempo real para el mapa urbano
enum class MapPaletteKind : std::uint8_t {
    DaylightUrban   = 0,
    NightNeon       = 1,
    TacticalThermal = 2
};

// EN: Return localized display name for the active GPU map palette
// ES: Retorna el nombre localizado de la paleta GPU activa del mapa
[[nodiscard]] constexpr std::string_view GetMapPaletteLabel(
    const MapPaletteKind paletteKind,
    const GameLanguage language = GameLanguage::Spanish) noexcept {
    if (language == GameLanguage::English) {
        switch (paletteKind) {
            case MapPaletteKind::DaylightUrban:   return "Daylight";
            case MapPaletteKind::NightNeon:       return "Night Neon";
            case MapPaletteKind::TacticalThermal: return "Tactical";
        }
        return "Daylight";
    }
    switch (paletteKind) {
        case MapPaletteKind::DaylightUrban:   return "Dia Urbano";
        case MapPaletteKind::NightNeon:       return "Noche Neon";
        case MapPaletteKind::TacticalThermal: return "Tactico";
    }
    return "Dia Urbano";
}

// EN: OpenGL fragment shader & texture manager for GL_NEAREST palette-swapped map rendering
// ES: Gestor de fragment shader OpenGL y texturas GL_NEAREST para palette swapping del mapa
class PaletteShader {
public:
    PaletteShader() = default;
    ~PaletteShader();

    PaletteShader(const PaletteShader&) = delete;
    PaletteShader& operator=(const PaletteShader&) = delete;

    // EN: Initialize GLSL shaders, palette LUT texture, and GL_NEAREST map/debug textures
    // ES: Inicializa shaders GLSL, textura LUT de paletas y texturas GL_NEAREST del mapa
    [[nodiscard]] bool InitializeGl();

    // EN: Release GPU shader program and textures
    // ES: Libera el programa shader y texturas en GPU
    void ShutdownGl() noexcept;

    // EN: Sync CPU MapEngine RGBA/logical textures to GPU if their version changed
    // ES: Sincroniza texturas RGBA/lógicas del MapEngine a GPU si cambió su versión
    void SyncFromMapEngine(const MapEngine& mapEngine);

    // EN: Render the palette-swapped map (and optional 256x256 debug overlay) inside glViewport
    // ES: Renderiza el mapa con palette swap (y overlay de depuración 256x256) en el viewport GL
    void RenderMapQuad(const Camera2D& camera,
                       const MapEngine& mapEngine,
                       MapPaletteKind activePalette,
                       const RectInt& glViewportRect,
                       bool useDirectColorMap = false) const;

    // EN: Draw animated high-contrast borders over clickable city buildings in the map viewport
    // ES: Dibuja bordes llamativos animados sobre los edificios clicables en el viewport del mapa
    void RenderCityLocationHighlights(const Camera2D& camera,
                                      const RectInt& glViewportRect,
                                      CityLocationKind selectedLocation,
                                      CityLocationKind hoveredLocation,
                                      bool hasHoveredLocation,
                                      float animClockSeconds) const;

    [[nodiscard]] bool IsGlReady() const noexcept { return glInitialized_; }

private:
    struct GlHandles;

    bool glInitialized_{false};
    unsigned int shaderProgram_{0};
    unsigned int vertexShader_{0};
    unsigned int fragmentShader_{0};
    unsigned int mapTextureId_{0};
    unsigned int colorMapTextureId_{0};
    unsigned int paletteLutTextureId_{0};
    unsigned int debugOverlayTextureId_{0};
    unsigned int routeOverlayTextureId_{0};
    std::uint64_t uploadedMapVersion_{0};
    std::uint64_t uploadedLogicVersion_{0};
    std::uint64_t uploadedRouteVersion_{0};

    int locMapTexture_{-1};
    int locUseDirectColor_{-1};
    int locPaletteLut_{-1};
    int locDebugTexture_{-1};
    int locRouteTexture_{-1};
    int locPaletteRow_{-1};
    int locDebugEnabled_{-1};
    int locHoveredTile_{-1};
    int locGridSize_{-1};
    int locZoomLevel_{-1};
};

} // namespace PixelDesk
