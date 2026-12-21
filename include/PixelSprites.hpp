#pragma once

#include "PixelCanvas.hpp"
#include "Types.hpp"

namespace PixelDesk::PixelSprites {

// EN: Draw a high-density 32x32 Hi-Bit pixel-art service icon with multi-tone shading
// ES: Dibuja un ícono de servicio Hi-Bit pixel art de 32x32 con sombreado multitono
void DrawServiceIcon32(PixelCanvas& canvas, int originPosX, int originPosY,
                       ServiceVertical vertical);

// EN: Draw a 16x16 Hi-Bit expressive pixel-art avatar portrait per vertical and variant
// ES: Dibuja un retrato avatar expresivo Hi-Bit de 16x16 según vertical y variante
void DrawCallerAvatar16(PixelCanvas& canvas, int originPosX, int originPosY,
                        ServiceVertical vertical, int variantIndex);

// EN: Draw a 48x48 Hi-Bit detailed character portrait for Story Mode (Laura, Kevin, Sergi)
// ES: Dibuja un retrato detallado Hi-Bit de 48x48 para el Modo Historia (Laura, Kevin, Sergi)
void DrawStoryPortrait48(PixelCanvas& canvas, int originPosX, int originPosY,
                         StoryCharacter character);

// EN: Draw small 10x10 sidebar navigation icons
// ES: Dibuja pequeños íconos de navegación de 10x10 para la barra lateral
void DrawNavIcon10(PixelCanvas& canvas, int originPosX, int originPosY,
                   int iconIndex, ColorRGBA iconColor);

// EN: Draw a Hi-Bit 2D pixel-art city mini-map with textured blocks, trees, and GPS route
// ES: Dibuja un mini-mapa de ciudad Hi-Bit 2D con manzanas texturizadas, árboles y ruta GPS
void DrawCityMiniMap(PixelCanvas& canvas, RectInt mapBounds,
                     ServiceVertical vertical, const SupportTicket& ticket,
                     float animationClockSeconds);

// EN: Draw the animated Hi-Bit 2D night city & dispatch backdrop for the Title Screen
// ES: Dibuja el fondo animado Hi-Bit 2D de ciudad nocturna para la pantalla principal
void DrawTitleBackdropScene(PixelCanvas& canvas, float animationClockSeconds);

// EN: Draw only the city skyline, hills, street, and animated vehicles over an existing sky
// ES: Dibuja solo la silueta de la ciudad, colinas, calle y vehículos sobre un cielo existente
void DrawTitleCityForeground(PixelCanvas& canvas, float animationClockSeconds);

// EN: Draw the Super Support Hi-Bit pixel-art emblem and title logo
// ES: Dibuja el emblema Hi-Bit pixel art y el logotipo de Super Support
void DrawSuperSupportLogo(PixelCanvas& canvas, int centerPosX, int topPosY,
                          float animationClockSeconds);

// EN: Draw a purchased isometric Hi-Bit furniture sprite inside the 280x280 empty room
// ES: Dibuja un mueble isométrico Hi-Bit comprado dentro de la habitación vacía de 280x280
void DrawHomeFurnitureItem(PixelCanvas& canvas, int roomOriginX, int roomOriginY,
                           HomeItemKind itemKind, float animationClockSeconds);

// EN: Draw a custom purchasable isometric floor style over the 280x280 room floor
// ES: Dibuja un estilo de piso isométrico comprado sobre el suelo de la habitación
void DrawRoomFloorOverlay(PixelCanvas& canvas, int roomOriginX, int roomOriginY,
                          FloorStyleKind floorStyle);

// EN: Draw per-cell customized isometric floor tiles over the room grid
// ES: Dibuja baldosas isométricas personalizadas por celda sobre la cuadrícula de la habitación
void DrawCustomTileFloorGrid(
    PixelCanvas& canvas, int roomOriginX, int roomOriginY, FloorStyleKind globalFloor,
    const std::array<std::array<TileFloorKind, kMaxHomeGridTiles>, kMaxHomeGridTiles>& tileFloors,
    int gridTilesU = kHomeGridTiles, int gridTilesV = kHomeGridTiles, bool drawBaseSlab = false,
    int resolutionScale = 1);

// EN: Draw a single isometric wall, window, door, archway, column, or half-wall with wallpaper
// ES: Dibuja un segmento isométrico de pared, ventana, puerta, arco, columna o media pared con papel tapiz
void DrawIsoWallSegment(PixelCanvas& canvas, int roomOriginX, int roomOriginY,
                        bool isVerticalV, int edgeIndex, int spanIndex,
                        const HomeWallSegment& segment, bool isHoveredPreview = false,
                        int gridTilesU = kHomeGridTiles, int gridTilesV = kHomeGridTiles);

// EN: Draw the starter isometric laptop table in the player's room to launch LoG
// ES: Dibuja la mesa con laptop inicial en la habitación para abrir el sistema LoG
void DrawStarterLaptop(PixelCanvas& canvas, int roomOriginX, int roomOriginY,
                       float animationClockSeconds);

// EN: Draw a Hi-Bit customizable character sprite anchored at (footCenterX, footCenterY)
// ES: Dibuja un personaje Hi-Bit personalizable anclado en (footCenterX, footCenterY)
void DrawCustomCharacter(PixelCanvas& canvas, int footCenterX, int footCenterY,
                         const CharacterAppearance& appearance, int scale,
                         float animationClockSeconds);

// EN: Draw a large Hi-Bit Visual Novel bust portrait for a dialogue speaker
// ES: Dibuja un retrato busto Hi-Bit grande para un hablante en la novela visual
void DrawDialoguePortrait(PixelCanvas& canvas, int centerX, int bottomY,
                          bool isPlayer, const CharacterAppearance& playerAppearance,
                          int teamLeaderIndex, DialogueSpeakerMood mood,
                          bool isSpeaking, float animationClockSeconds);

// EN: Crisp 12x12 2D pixel-art icon types for the Sims-style Place Builder toolbar
// ES: Iconos pixel-art 2D de 12x12 para la barra de herramientas del Constructor
enum class BuilderToolbarIconKind : std::uint8_t {
    MoveArrows = 0,
    Eyedropper = 1,
    RotateArrow = 2,
    HammerDelete = 3,
    ColorPalette = 4,
    UndoArrow = 5,
    RedoArrow = 6,
    CopySheets = 7,
    PasteBoard = 8,
    DuplicatePlus = 9,
    SaveDisk = 10,
    LoadFolder = 11,
    SwitchPlace = 12,
    ResetCycle = 13,
    CloseCross = 14,
    BuildWall = 15,
    PaintBrush = 16,
    PanHand = 17
};

// EN: Draw a 12x12 2D pixel-art toolbar icon using a primary ink color and optional accent tones
// ES: Dibuja un icono pixel-art 2D de 12x12 usando un color principal y tonos de acento opcionales
void DrawBuilderIcon12(PixelCanvas& canvas, int originPosX, int originPosY,
                       BuilderToolbarIconKind iconKind, ColorRGBA inkColor,
                       bool drawHalo = false);

// EN: Render a crisp 9-slice pixel-art silver metallic beveled panel without stretching corners
// ES: Renderiza un panel metálico plateado biselado estilo 9-slice pixel art sin deformar esquinas
void DrawMetallicBevelPanel(PixelCanvas& canvas, RectInt panelRect,
                            ColorRGBA interiorFill, bool highlightCyanEdge = false);

// EN: Render a crisp 9-slice beveled metallic menu button for Normal, HoverSelected, or Pressed states
// ES: Renderiza un botón metálico biselado 9-slice para los estados Normal, HoverSelected o Pressed
void DrawMetallicBevelButton(PixelCanvas& canvas, RectInt buttonRect,
                             bool isHoverSelected, bool isPressed);

} // namespace PixelDesk::PixelSprites
