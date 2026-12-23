#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace PixelDesk {

// EN: Core canvas and window dimensions for crisp 2x integer pixel-art scaling
// ES: Dimensiones base del lienzo y ventana para escalado entero 2x nítido en pixel art
inline constexpr int kCanvasWidth = 640;
inline constexpr int kCanvasHeight = 360;
inline constexpr int kWindowScale = 2;
inline constexpr int kWindowWidth = kCanvasWidth * kWindowScale;
inline constexpr int kWindowHeight = kCanvasHeight * kWindowScale;

// EN: Layout proportions inspired by the reference support desk GUI
// ES: Proporciones de diseño inspiradas en la interfaz gráfica de soporte de referencia
inline constexpr int kNavSidebarWidth = 28;
inline constexpr int kQueuePanelWidth = 104;
inline constexpr int kInspectorPanelWidth = 226;
inline constexpr int kChatPanelWidth = kCanvasWidth - kNavSidebarWidth - kQueuePanelWidth - kInspectorPanelWidth;
inline constexpr int kTopBarHeight = 20;

// EN: Gameplay timing and scoring constants
// ES: Constantes de tiempo y puntuación del juego
inline constexpr float kShiftDurationSeconds = 180.0F;
inline constexpr float kInGameMinutesPerDay = 1440.0F;
inline constexpr float kInGameMinutesPerRealSecond = 1.0F; // 24 real min = 24 in-game hours
inline constexpr float kDefaultDayStartMinutes = 480.0F;   // 08:00
inline constexpr int kWorkDaysPerWeek = 5;
inline constexpr float kTicketSlaDurationSeconds = 45.0F;
inline constexpr float kTicketRedAlertSeconds = 15.0F;
inline constexpr float kInitialSpawnDelaySeconds = 1.0F;
inline constexpr float kDemandChangeIntervalSeconds = 25.0F;
inline constexpr int kMaxConcurrentTickets = 3;
inline constexpr int kBaseCorrectScore = 150;
inline constexpr int kFastBonusScore = 75;
inline constexpr int kWrongActionPenalty = 80;
inline constexpr int kSlaTimeoutPenalty = 120;

// EN: Available emergency and logistics support verticals selectable by the player
// ES: Verticales de soporte de emergencia y logística disponibles para elegir
enum class ServiceVertical : std::uint8_t {
    DeliveryCare = 0,
    AmbulanceEms = 1,
    Emergency911 = 2,
    RideHailingBolt = 3
};

// EN: Supported UI and game text languages
// ES: Idiomas soportados para la interfaz y textos del juego
enum class GameLanguage : std::uint8_t {
    Spanish = 0,
    English = 1
};

// EN: Return localized Spanish or English text according to the active game language
// ES: Devuelve texto localizado en español o inglés según el idioma activo del juego
[[nodiscard]] constexpr std::string_view PickLangText(const GameLanguage language,
                                                      const std::string_view spanishText,
                                                      const std::string_view englishText) noexcept {
    return (language == GameLanguage::English) ? englishText : spanishText;
}

// EN: High-level game flow states
// ES: Estados principales del flujo de juego
enum class GameScreenState : std::uint8_t {
    TitleScreen = 0,
    FreeModeSetup = 1,
    StoryMode = 2,
    PlayingShift = 3,
    Paused = 4,
    ShiftSummary = 5,
    WeeklySummary = 6,
    PlayerHome = 7,
    LoGClockIn = 8,
    HomeShop = 9,
    SaveSlots = 10,
    NewGameMenu = 11,
    CreationMode = 12,
    OptionsMenu = 13,
    PcDesktop = 14,
    LoGDashboard = 15,
    PressAnyKey = 16,
    LanguageSelect = 17,
    VisualDialogue = 18,
    CityMap = 19,
    CityLocationView = 20,
    RoomBuilder = 21
};

// EN: Explicit top-level game modes separating menu, active play, standalone building, and pause
// ES: Modos principales explícitos que separan menú, partida activa, constructor independiente y pausa
enum class GameMode : std::uint8_t {
    MainMenu = 0,
    Playing = 1,
    Building = 2,
    Paused = 3
};

// EN: Explicit base source when initializing Room Builder mode (never coupled to save-slot loading)
// ES: Origen explícito de base al iniciar el modo Constructor (nunca acoplado a cargar una partida)
enum class BuilderBaseKind : std::uint8_t {
    EmptyMap = 0,
    CurrentSessionHome = 1,
    Template = 2
};

// EN: True when the active screen renders an isometric 3D room/place stage
// ES: Verdadero cuando la pantalla activa renderiza un escenario isométrico 3D
[[nodiscard]] constexpr bool IsIsoRoomScreenState(const GameScreenState screenState) noexcept {
    return screenState == GameScreenState::PlayerHome ||
           screenState == GameScreenState::CityLocationView ||
           screenState == GameScreenState::RoomBuilder;
}

// EN: Map any screen state to its explicit top-level GameMode
// ES: Mapea cualquier estado de pantalla a su GameMode explícito
[[nodiscard]] constexpr GameMode GetGameModeForScreen(const GameScreenState screenState,
                                                        const GameMode fallbackReturnMode = GameMode::MainMenu) noexcept {
    switch (screenState) {
        case GameScreenState::TitleScreen:
        case GameScreenState::PressAnyKey:
        case GameScreenState::LanguageSelect:
        case GameScreenState::NewGameMenu:
        case GameScreenState::CreationMode:
        case GameScreenState::FreeModeSetup:
        case GameScreenState::StoryMode:
            return GameMode::MainMenu;
        case GameScreenState::RoomBuilder:
            return GameMode::Building;
        case GameScreenState::Paused:
            return GameMode::Paused;
        case GameScreenState::SaveSlots:
        case GameScreenState::OptionsMenu:
            return fallbackReturnMode;
        case GameScreenState::PlayingShift:
        case GameScreenState::ShiftSummary:
        case GameScreenState::WeeklySummary:
        case GameScreenState::PlayerHome:
        case GameScreenState::CityLocationView:
        case GameScreenState::CityMap:
        case GameScreenState::LoGClockIn:
        case GameScreenState::LoGDashboard:
        case GameScreenState::HomeShop:
        case GameScreenState::PcDesktop:
        case GameScreenState::VisualDialogue:
            return GameMode::Playing;
    }
    return GameMode::MainMenu;
}

// EN: Window stacking classification for top-down dispatch and overlay rendering
// ES: Clasificación de apilamiento de ventanas para dispatch top-down y renderizado de capas
enum class WindowLayerKind : std::uint8_t {
    BaseView = 0,
    SubView = 1,
    ModalOverlay = 2,
    SystemOverlay = 3
};

// EN: Single active window frame stored inside the game's ordered window stack
// ES: Marco individual de ventana activa almacenado en la pila ordenada de ventanas
struct WindowStackEntry {
    GameScreenState screenState{GameScreenState::LanguageSelect};
    WindowLayerKind layerKind{WindowLayerKind::BaseView};
    bool blocksInputBelow{true};
    bool blocksUpdateBelow{true};
    bool transparentOverlay{false};
};

// EN: Build canonical window stacking properties for any GameScreenState
// ES: Construye las propiedades canónicas de apilamiento para cualquier GameScreenState
[[nodiscard]] constexpr WindowStackEntry MakeWindowStackEntry(const GameScreenState screenState) noexcept {
    switch (screenState) {
        case GameScreenState::Paused:
        case GameScreenState::ShiftSummary:
        case GameScreenState::WeeklySummary:
            return WindowStackEntry{screenState, WindowLayerKind::ModalOverlay, true, true, true};
        case GameScreenState::SaveSlots:
        case GameScreenState::HomeShop:
        case GameScreenState::OptionsMenu:
        case GameScreenState::VisualDialogue:
            return WindowStackEntry{screenState, WindowLayerKind::ModalOverlay, true, true, false};
        case GameScreenState::CityMap:
        case GameScreenState::CityLocationView:
        case GameScreenState::PcDesktop:
        case GameScreenState::LoGClockIn:
        case GameScreenState::LoGDashboard:
            return WindowStackEntry{screenState, WindowLayerKind::SubView, true, false, false};
        default:
            return WindowStackEntry{screenState, WindowLayerKind::BaseView, true, true, false};
    }
}

// EN: Three-phase event propagation pipeline (Capture -> Target -> Bubble) with cancellation
// ES: Pipeline de propagación de eventos en tres fases (Captura -> Objetivo -> Burbuja) con cancelación
enum class EventPropagationPhase : std::uint8_t {
    Capture = 0,
    Target = 1,
    Bubble = 2
};

// EN: Interactive buildings and landmarks visible on the city map when leaving home
// ES: Edificios y lugares interactivos visibles en el mapa de la ciudad al salir de casa
enum class CityLocationKind : std::uint8_t {
    PlayerHome = 0,
    Hospital = 1,
    ZCorpTower = 2,
    OldBasilica = 3,
    DowntownCafe = 4,
    SouthCathedral = 5,
    CityStadium = 6
};

// EN: Emotional expression of a character during a Visual Novel dialogue scene
// ES: Expresión emocional de un personaje durante una escena de diálogo estilo novela visual
enum class DialogueSpeakerMood : std::uint8_t {
    Neutral = 0,
    Friendly = 1,
    Serious = 2,
    Encouraging = 3,
    Urgent = 4
};

// EN: Story and encounter scenes supported by the Visual Novel Dialogue Engine
// ES: Escenas de historia y encuentros soportados por el Motor de Diálogos
enum class DialogueSceneKind : std::uint8_t {
    OnboardingTeamLeader = 0,
    WorkdayCheckIn = 1,
    WeeklyReview = 2
};

// EN: Purchasable isometric home upgrade items
// ES: Artículos isométricos comprables para mejorar la casa del jugador
enum class HomeItemKind : std::uint8_t {
    WovenRug = 0,
    NightWindow = 1,
    Bookshelf = 2,
    ProDeskPc = 3,
    CozyBed = 4,
    PottedPlant = 5
};

inline constexpr std::size_t kHomeItemCount = 6;
inline constexpr std::size_t kHomePlacementCount = 9;
inline constexpr int kHomePlacementLaptop = 6;
inline constexpr int kHomePlacementChair = 7;
inline constexpr int kHomePlacementCharacter = 8;
inline constexpr int kMinHomeGridTiles = 4;
inline constexpr int kHomeGridTiles = 9;
inline constexpr int kMaxHomeGridTiles = 20;
inline constexpr int kHomeStageMarginPx = 180;
inline constexpr int kHomeStageCanvasSize = 280 + 2 * kHomeStageMarginPx;
inline constexpr int kHomeRoomPanelX = 0;
inline constexpr int kHomeRoomPanelY = 0;
inline constexpr int kHomeRoomPanelW = kCanvasWidth;
inline constexpr int kHomeRoomPanelH = kCanvasHeight;
inline constexpr int kHomeRoomOriginX = (kCanvasWidth - 280) / 2;
inline constexpr int kHomeRoomOriginY = 56;
inline constexpr int kHomeFloorCornerX = 140;
inline constexpr int kHomeFloorCornerY = 114;
inline constexpr double kHomeFloorHalfSpanX = 123.0;
inline constexpr double kHomeFloorHalfSpanY = 61.5;

// EN: Custom isometric tile coordinates, rotation, and layer priority for home objects
// ES: Coordenadas de baldosa isométrica, rotación y prioridad de capa para objetos en casa
struct HomeObjectPlacement {
    int tileU{0};
    int tileV{0};
    int rotationStep{0};
    int layerOffset{0};
};

// EN: Tile footprint dimensions (spanU x spanV) for multi-tile isometric home objects
// ES: Dimensiones en baldosas (spanU x spanV) para objetos isométricos del hogar
struct HomeFootprint {
    int spanU{1};
    int spanV{1};
};

// EN: Return tile footprint (spanU x spanV) for a home object and its rotation step (0..3)
// ES: Retorna el tamaño en baldosas (spanU x spanV) según el objeto y su rotación
[[nodiscard]] constexpr HomeFootprint GetHomeObjectFootprint(const int objectKind,
                                                             const int rotationStep) noexcept {
    const bool rotatedQuarter = ((rotationStep & 1) != 0);
    switch (objectKind) {
        case 0: // WovenRug
            return HomeFootprint{3, 3};
        case 1: // NightWindow
            return rotatedQuarter ? HomeFootprint{2, 1} : HomeFootprint{1, 2};
        case 2: // Bookshelf
            return rotatedQuarter ? HomeFootprint{1, 2} : HomeFootprint{2, 1};
        case 3: // ProDeskPc
            return rotatedQuarter ? HomeFootprint{2, 1} : HomeFootprint{1, 2};
        case 4: // CozyBed
            return rotatedQuarter ? HomeFootprint{3, 2} : HomeFootprint{2, 3};
        default: // PottedPlant, Laptop, OfficeChair, Character
            return HomeFootprint{1, 1};
    }
}

[[nodiscard]] constexpr std::array<HomeObjectPlacement, kHomePlacementCount> GetDefaultHomePlacements() noexcept {
    return {{
        {3, 3, 0}, // 0: WovenRug (3x3)
        {0, 3, 0}, // 1: NightWindow (1x2)
        {4, 0, 0}, // 2: Bookshelf (2x1 against V=0 wall)
        {1, 1, 0}, // 3: ProDeskPc (1x2)
        {1, 5, 1}, // 4: CozyBed (3x2)
        {6, 2, 0}, // 5: PottedPlant (1x1)
        {1, 2, 0}, // 6: Laptop (1x1, centered on desk)
        {2, 2, 0}, // 7: OfficeChair (1x1, in front of desk)
        {4, 3, 0}  // 8: Custom Character (1x1, standing in room)
    }};
}

struct HomeCatalogItem {
    HomeItemKind itemKind;
    std::string_view itemTitle;
    std::string_view itemTitleEn;
    int priceDollars;
    std::string_view description;
    std::string_view descriptionEn;
};

// EN: Purchasable isometric floor styles for the player's room
// ES: Estilos de pisos isométricos comprables para la habitación del jugador
enum class FloorStyleKind : std::uint8_t {
    DefaultGray = 0,
    WarmWood = 1,
    CheckeredMarble = 2,
    Terracotta = 3,
    OrnateAzulejo = 4,
    Cobblestone = 5
};

inline constexpr std::size_t kFloorStyleCount = 6;

struct FloorCatalogItem {
    FloorStyleKind floorStyle;
    std::string_view floorTitle;
    std::string_view floorTitleEn;
    int priceDollars;
    std::string_view description;
    std::string_view descriptionEn;
};

// EN: Wall segment types buildable on isometric grid edges in House Build Mode
// ES: Tipos de segmentos de pared construibles en los bordes de la cuadrícula en Modo Construcción
enum class WallSegmentKind : std::uint8_t {
    None = 0,
    SolidWall = 1,
    WindowWall = 2,
    DoorWall = 3,
    ArchWall = 4,
    HalfWall = 5,
    ColumnWall = 6,
    WindowArchedWall = 7,
    WindowRoundWall = 8,
    DoorGlassWall = 9,
    DoorArchWall = 10,
    FireplaceWall = 11
};

inline constexpr std::size_t kWallSegmentKindCount = 12;

// EN: True for wall-mounted openings/props (windows, doors, fireplace) that require an existing wall
// ES: Verdadero para aberturas o elementos montados en pared (ventanas, puertas, chimenea)
[[nodiscard]] constexpr bool IsWallMountedPropKind(const WallSegmentKind kind) noexcept {
    return kind == WallSegmentKind::WindowWall ||
           kind == WallSegmentKind::WindowArchedWall ||
           kind == WallSegmentKind::WindowRoundWall ||
           kind == WallSegmentKind::DoorWall ||
           kind == WallSegmentKind::DoorGlassWall ||
           kind == WallSegmentKind::DoorArchWall ||
           kind == WallSegmentKind::FireplaceWall;
}

// EN: Wallpaper styles applicable to any built wall segment
// ES: Estilos de papel tapiz aplicables a cualquier segmento de pared construido
enum class WallpaperStyleKind : std::uint8_t {
    CreamPlaster = 0,
    SkyStripes = 1,
    SageBotanical = 2,
    WarmBrick = 3,
    WoodPanel = 4,
    NightFloral = 5,
    PastelPolka = 6,
    HerringboneTile = 7,
    TerracottaTile = 8,
    EmeraldDamask = 9,
    NeonCyber = 10,
    SunsetGradient = 11,
    VintagePlaid = 12,
    StoneCastle = 13,
    LavenderStripes = 14,
    OfficePanel = 15
};

inline constexpr std::size_t kWallpaperStyleCount = 16;

// EN: Per-cell floor tile styles paintable in House Build Mode
// ES: Estilos de baldosa por celda pintables en el Modo Construcción de Casa
enum class TileFloorKind : std::uint8_t {
    InheritGlobal = 0,
    OakWood = 1,
    MarbleTile = 2,
    Terracotta = 3,
    Azulejo = 4,
    Cobblestone = 5,
    PlushCarpet = 6,
    GrassTurf = 7,
    StadiumTrack = 8,
    AsphaltRoad = 9,
    WaterPool = 10,
    EmptyVoid = 11,
    HerringboneParquet = 12,
    RedBrick = 13,
    DarkSlate = 14,
    TatamiMat = 15,
    NeonGrid = 16,
    EmeraldMosaic = 17,
    Sandstone = 18,
    CheckeredCafe = 19,
    MossyStone = 20,
    RoyalCarpet = 21,
    OfficeCarpet = 22
};

inline constexpr std::size_t kTileFloorKindCount = 23;

// EN: Active tool category in House Build Mode
// ES: Categoría de herramienta activa en el Modo Construcción de Casa
enum class HomeBuildCategory : std::uint8_t {
    Structure = 0,
    Wallpaper = 1,
    FloorTiles = 2,
    CustomSprites = 3
};

// EN: Target element kind when applying a custom image sprite in the Builder
// ES: Tipo de elemento destino al aplicar un sprite de imagen personalizada en el Constructor
enum class CustomSpriteApplyTarget : std::uint8_t {
    FreeObject = 0,
    FloorTile = 1,
    WallSegment = 2,
    WallpaperFace = 3,
    ReplaceHomeObject = 4
};

// EN: Active object/element manipulation tool in Edit Mode
// ES: Herramienta activa de edición de objetos y elementos en el Modo Editar
enum class BuilderEditTool : std::uint8_t {
    Move = 0,
    Eyedropper = 1,
    Rotate = 2,
    Delete = 3,
    ColorTint = 4,
    Pan = 5
};

// EN: 32-bit RGBA color representation (0xAABBGGRR or packed byte channels)
// ES: Representación de color RGBA de 32 bits
struct ColorRGBA {
    std::uint8_t red{0};
    std::uint8_t green{0};
    std::uint8_t blue{0};
    std::uint8_t alpha{255};

    [[nodiscard]] constexpr bool operator==(const ColorRGBA& other) const = default;
};

// EN: Curated 12-swatch Color Swap palette applicable to every builder element
// ES: Paleta curada de 12 colores para Color Swapping aplicable a cada elemento del constructor
inline constexpr std::array<ColorRGBA, 12> kBuilderColorSwatches = {{
    ColorRGBA{255, 255, 255, 255}, // 0: Original (no tint)
    ColorRGBA{235, 240, 248, 255}, // 1: Frost White
    ColorRGBA{96, 108, 128, 255},  // 2: Slate Obsidian
    ColorRGBA{88, 218, 245, 255},  // 3: Neon Cyan
    ColorRGBA{242, 118, 102, 255}, // 4: Coral Red
    ColorRGBA{104, 214, 138, 255}, // 5: Emerald Green
    ColorRGBA{248, 206, 88, 255},  // 6: Solar Amber
    ColorRGBA{186, 132, 245, 255}, // 7: Phase Violet
    ColorRGBA{214, 136, 94, 255},  // 8: Terracotta
    ColorRGBA{92, 146, 232, 255},  // 9: Royal Blue
    ColorRGBA{246, 152, 202, 255}, // 10: Pastel Rose
    ColorRGBA{245, 178, 72, 255}   // 11: Warm Gold
}};

// EN: Freely placed custom image sprite object on an isometric grid tile
// ES: Objeto de sprite de imagen personalizada colocado libremente en una baldosa isométrica
struct CustomSpriteObjectPlacement {
    int spriteId{1};
    int tileU{0};
    int tileV{0};
    int rotationStep{0};
    int layerOffset{0};
    int scalePercent{100};
    ColorRGBA tintColor{255, 255, 255, 255};
};

// EN: Stored state for one isometric wall segment (type + wallpaper + optional custom sprites + color swaps)
// ES: Estado guardado de un segmento de pared isométrica (tipo + papel tapiz + sprites + color swaps)
struct HomeWallSegment {
    WallSegmentKind kind{WallSegmentKind::None};
    WallpaperStyleKind wallpaper{WallpaperStyleKind::CreamPlaster};
    int customWallSpriteId{0};
    int customWallpaperSpriteId{0};
    ColorRGBA wallTint{255, 255, 255, 255};
    ColorRGBA wallpaperTint{255, 255, 255, 255};
    bool hasColumn{false};
};

// EN: Target isometric edge coordinate for building walls, doors, windows, or wallpaper
// ES: Coordenada de borde isométrico objetivo para construir paredes, puertas, ventanas o tapiz
struct HomeWallEdgeTarget {
    bool isVerticalV{false};
    int edgeIndex{0};
    int spanIndex{0};
    bool isValid{false};
};

inline constexpr int kHomeWallEdgeLines = kMaxHomeGridTiles + 1;
inline constexpr int kHomeWallHeightPx = 97;
inline constexpr int kHomeHalfWallHeightPx = 34;

// EN: Catalog entry for wall/window/door building tools
// ES: Entrada de catálogo para herramientas de construcción de paredes/ventanas/puertas
struct WallBuildCatalogItem {
    WallSegmentKind wallKind;
    std::string_view titleEs;
    std::string_view titleEn;
    int priceDollars;
};

// EN: Catalog entry for wallpaper styles
// ES: Entrada de catálogo para estilos de papel tapiz
struct WallpaperCatalogItem {
    WallpaperStyleKind wallpaperKind;
    std::string_view titleEs;
    std::string_view titleEn;
    int priceDollars;
};

// EN: Catalog entry for per-tile floor styles
// ES: Entrada de catálogo para estilos de baldosas por celda
struct TileFloorCatalogItem {
    TileFloorKind tileKind;
    std::string_view titleEs;
    std::string_view titleEn;
    int priceDollars;
};

[[nodiscard]] constexpr std::array<WallBuildCatalogItem, kWallSegmentKindCount> GetWallBuildCatalog() noexcept {
    return {{
        {WallSegmentKind::SolidWall,        "Pared",           "Wall",           15},
        {WallSegmentKind::WindowWall,       "Ventana Clásica", "Classic Window", 35},
        {WallSegmentKind::WindowArchedWall, "Ventana Arco",    "Arched Window",  45},
        {WallSegmentKind::WindowRoundWall,  "Ventana Redonda", "Round Window",   40},
        {WallSegmentKind::DoorWall,         "Puerta Roble",    "Oak Door",       40},
        {WallSegmentKind::DoorGlassWall,    "Puerta Cristal",  "Glass Door",     55},
        {WallSegmentKind::DoorArchWall,     "Puerta Arco",     "Arched Door",    50},
        {WallSegmentKind::FireplaceWall,    "Chimenea",        "Fireplace",      85},
        {WallSegmentKind::ArchWall,         "Arco",            "Archway",        25},
        {WallSegmentKind::HalfWall,         "Media Pared",     "Half Wall",      12},
        {WallSegmentKind::ColumnWall,       "Columna",         "Column",         20},
        {WallSegmentKind::None,             "Demoler",         "Demolish",        0}
    }};
}

[[nodiscard]] constexpr std::array<WallpaperCatalogItem, kWallpaperStyleCount> GetWallpaperCatalog() noexcept {
    return {{
        {WallpaperStyleKind::CreamPlaster,    "Yeso Crema",      "Cream",          10},
        {WallpaperStyleKind::SkyStripes,      "Rayas Celeste",   "Sky Stripes",    14},
        {WallpaperStyleKind::SageBotanical,   "Verde Salvia",    "Sage Leaf",      16},
        {WallpaperStyleKind::WarmBrick,       "Ladrillo",        "Brick",          18},
        {WallpaperStyleKind::WoodPanel,       "Panel Madera",    "Wood Panel",     20},
        {WallpaperStyleKind::NightFloral,     "Azul Noche",      "Midnight",       22},
        {WallpaperStyleKind::PastelPolka,     "Lunares Pastel",  "Pastel Polka",   15},
        {WallpaperStyleKind::HerringboneTile, "Espiga Blanca",   "White Chevron",  18},
        {WallpaperStyleKind::TerracottaTile,  "Muro Terracota",  "Terracotta",     17},
        {WallpaperStyleKind::EmeraldDamask,   "Damasco Verde",   "Emerald Damask", 24},
        {WallpaperStyleKind::NeonCyber,       "Neón Cyber",      "Neon Cyber",     25},
        {WallpaperStyleKind::SunsetGradient,  "Atardecer",       "Sunset Ombre",   16},
        {WallpaperStyleKind::VintagePlaid,    "Cuadros Retro",   "Vintage Plaid",  19},
        {WallpaperStyleKind::StoneCastle,     "Piedra Castillo", "Castle Stone",   21},
        {WallpaperStyleKind::LavenderStripes, "Rayas Lavanda",   "Lavender",       15},
        {WallpaperStyleKind::OfficePanel,     "Panel Oficina",   "Office Panel",   18}
    }};
}

[[nodiscard]] constexpr std::array<TileFloorCatalogItem, kTileFloorKindCount> GetTileFloorCatalog() noexcept {
    // EN: First 16 entries are sprite-based floor tiles shown in the UI selector
    // ES: Las primeras 16 entradas son baldosas con sprite mostradas en el selector
    return {{
        {TileFloorKind::OakWood,            "Madera Roble",    "Oak Wood",      8},
        {TileFloorKind::MarbleTile,         "Mármol",          "Marble",       12},
        {TileFloorKind::Terracotta,         "Terracota",       "Terracotta",    9},
        {TileFloorKind::Azulejo,            "Azulejo",         "Azulejo",      14},
        {TileFloorKind::Cobblestone,        "Piedra",          "Stone",        11},
        {TileFloorKind::HerringboneParquet, "Parqué Espiga",   "Herringbone",  13},
        {TileFloorKind::RedBrick,           "Ladrillo Rojo",   "Red Brick",    10},
        {TileFloorKind::DarkSlate,          "Pizarra",         "Dark Slate",   12},
        {TileFloorKind::TatamiMat,          "Tatami",          "Tatami Mat",   11},
        {TileFloorKind::NeonGrid,           "Grilla Neón",     "Neon Grid",    16},
        {TileFloorKind::EmeraldMosaic,      "Esmeralda",       "Emerald Tile", 15},
        {TileFloorKind::Sandstone,          "Arenisca",        "Sandstone",    10},
        {TileFloorKind::CheckeredCafe,      "Retro Menta",     "Retro Diner",  12},
        {TileFloorKind::MossyStone,         "Piedra Musgo",    "Mossy Stone",  13},
        {TileFloorKind::RoyalCarpet,        "Alfombra Real",   "Royal Velvet", 18},
        {TileFloorKind::OfficeCarpet,       "Moqueta Oficina", "Office Carpet",14},
        {TileFloorKind::PlushCarpet,        "Alfombra",        "Carpet",       10},
        {TileFloorKind::GrassTurf,          "Césped",          "Grass",        10},
        {TileFloorKind::StadiumTrack,       "Cancha/Pista",    "Track/Court",  18},
        {TileFloorKind::AsphaltRoad,        "Asfalto",         "Asphalt",      14},
        {TileFloorKind::WaterPool,          "Agua/Fuente",     "Water/Pool",   22},
        {TileFloorKind::InheritGlobal,      "Celda Piso",      "Floor Cell",    0},
        {TileFloorKind::EmptyVoid,          "Quitar Celda",    "Remove Cell",   0}
    }};
}

// EN: Playable protagonists in Story Mode
// ES: Protagonistas jugables en el Modo Historia
enum class StoryCharacter : std::uint8_t {
    Laura = 0,
    Kevin = 1,
    Sergi = 2
};

// EN: Customizable Hi-Bit pixel character appearance for Free Mode & Player Home
// ES: Apariencia personalizable del personaje pixel art para Modo Libre y Casa
struct CharacterAppearance {
    int gender{0};      // 0=Masculino, 1=Femenino, 2=Neutro
    int bodyShape{0};   // 0=Estándar, 1=Atlético, 2=Robusto
    int skinTone{1};    // 0..4
    int hairStyle{0};   // 0=Corto, 1=Largo, 2=Rulos, 3=Cola, 4=Rapado
    int hairColor{1};   // 0..5
    int outfitStyle{0}; // 0=Camisa, 1=Hoodie, 2=Blazer, 3=Chaleco
    int outfitColor{0}; // 0..5
    int pantsColor{0};  // 0..4
    int eyeColor{0};    // 0..4
};

// EN: Modifiable game configuration for Free Mode
// ES: Configuración de juego modificable para el Modo Libre
struct FreeModeSettings {
    std::string agentName{"Alex"};
    int avatarVariant{0};
    ServiceVertical vertical{ServiceVertical::DeliveryCare};
    int maxConcurrentChats{3};
    int shiftMinutes{3};
    int ticketSlaMinutes{3};
    int workDays{5};
    int demandMode{4}; // 0=Low, 1=Medium, 2=High, 3=Insane, 4=Dynamic
    CharacterAppearance characterAppearance{};
    bool addCharacterToHome{true};
};

// EN: Right-hand inspector panel sub-tabs matching the reference UI
// ES: Pestañas del panel inspector derecho basadas en la interfaz de referencia
enum class InspectorTab : std::uint8_t {
    Ticket = 0,
    MapDispatch = 1,
    Profile = 2,
    Activity = 3
};

// EN: Lifecycle status of an individual support ticket
// ES: Estado del ciclo de vida de un ticket de soporte individual
enum class TicketStatus : std::uint8_t {
    Waiting = 0,
    InProgress = 1,
    ActionApplied = 2,
    Resolved = 3,
    Expired = 4
};

// EN: Author of a chat message bubble
// ES: Autor de una burbuja de mensaje en el chat
enum class MessageSender : std::uint8_t {
    Caller = 0,
    Agent = 1,
    System = 2
};

// EN: Quick-reply macro tags shown above the chat input box
// ES: Etiquetas macro de respuesta rápida mostradas sobre la caja de texto
enum class QuickReplyKind : std::uint8_t {
    Greeting = 0,
    NeedInfo = 1,
    HoldOn = 2,
    VerifyLocation = 3,
    Empathy = 4,
    Closing = 5
};

// EN: Psychological mood / behavior state of a support contact
// ES: Estado de humor o comportamiento de un contacto de soporte
enum class CustomerMood : std::uint8_t {
    Worried = 0,
    Hurried = 1,
    Nervous = 2,
    Upset = 3,
    Scared = 4,
    Aggressive = 5,
    Spam = 6
};

// EN: Return localized display label for a contact's mood
// ES: Retorna la etiqueta localizada del estado de humor del contacto
[[nodiscard]] constexpr std::string_view GetCustomerMoodLabel(const CustomerMood mood,
                                                              const GameLanguage language = GameLanguage::Spanish) noexcept {
    if (language == GameLanguage::English) {
        switch (mood) {
            case CustomerMood::Worried:    return "Worried";
            case CustomerMood::Hurried:    return "Hurried";
            case CustomerMood::Nervous:    return "Nervous";
            case CustomerMood::Upset:      return "Upset";
            case CustomerMood::Scared:     return "Scared";
            case CustomerMood::Aggressive: return "Aggressive";
            case CustomerMood::Spam:       return "Spam";
        }
        return "Worried";
    }
    switch (mood) {
        case CustomerMood::Worried:    return "Preocupado";
        case CustomerMood::Hurried:    return "Apurado";
        case CustomerMood::Nervous:    return "Nervioso";
        case CustomerMood::Upset:      return "Alterado";
        case CustomerMood::Scared:     return "Asustado";
        case CustomerMood::Aggressive: return "Agresivo";
        case CustomerMood::Spam:       return "Spam";
    }
    return "Preocupado";
}

// EN: Behavioral personality condition of a support contact (shapes mood probabilities and reactions)
// ES: Condición de personalidad de un contacto de soporte (condiciona probabilidades de humor y reacciones)
enum class ContactCondition : std::uint8_t {
    Docile      = 0,
    Violent     = 1,
    Intelligent = 2,
    Foolish     = 3,
    Grateful    = 4,
    Ungrateful  = 5,
    Liar        = 6,
    Honest      = 7,
    Pejorative  = 8,
    Polite      = 9
};

// EN: Return localized display label for a contact's behavioral condition
// ES: Retorna la etiqueta localizada de la condición de personalidad del contacto
[[nodiscard]] constexpr std::string_view GetContactConditionLabel(const ContactCondition condition,
                                                                     const GameLanguage language = GameLanguage::Spanish) noexcept {
    if (language == GameLanguage::English) {
        switch (condition) {
            case ContactCondition::Docile:      return "Docile";
            case ContactCondition::Violent:     return "Violent";
            case ContactCondition::Intelligent: return "Intelligent";
            case ContactCondition::Foolish:     return "Foolish";
            case ContactCondition::Grateful:    return "Grateful";
            case ContactCondition::Ungrateful:  return "Ungrateful";
            case ContactCondition::Liar:        return "Liar";
            case ContactCondition::Honest:      return "Honest";
            case ContactCondition::Pejorative:  return "Pejorative";
            case ContactCondition::Polite:      return "Polite";
        }
        return "Honest";
    }
    switch (condition) {
        case ContactCondition::Docile:      return "Docil";
        case ContactCondition::Violent:     return "Violento";
        case ContactCondition::Intelligent: return "Inteligente";
        case ContactCondition::Foolish:     return "Tonto";
        case ContactCondition::Grateful:    return "Agradecido";
        case ContactCondition::Ungrateful:  return "Malagradecido";
        case ContactCondition::Liar:        return "Mentiroso";
        case ContactCondition::Honest:      return "Honesto";
        case ContactCondition::Pejorative:  return "Peyorativo";
        case ContactCondition::Polite:      return "Educado";
    }
    return "Honesto";
}

// EN: Reason why a support contact closed the chat on their own
// ES: Motivo por el cual un contactador cerró el chat por cuenta propia
enum class ChatClosureReason : std::uint8_t {
    None            = 0,
    Impatience      = 1,
    Dissatisfaction = 2,
    Accidental      = 3
};

// EN: Operational actions available in the right-hand inspector
// ES: Acciones operativas disponibles en el panel inspector derecho
enum class SupportActionKind : std::uint8_t {
    FixGpsPin = 0,
    DispatchBackupUnit = 1,
    ContactCustomer = 2,
    EscalatePriority = 3,
    AdjustOrRefund = 4,
    RejectOrFlag = 5,
    CloseTicket = 6
};

// EN: Integer 2D point for pixel coordinates
// ES: Punto entero 2D para coordenadas en píxeles
struct PointInt {
    int posX{0};
    int posY{0};
};

// EN: Propagating UI/world input event carrying phase, coordinates, and cancellation flag
// ES: Evento propagable de entrada UI/mundo con fase, coordenadas y bandera de cancelación
struct UiDispatchEvent {
    EventPropagationPhase phase{EventPropagationPhase::Capture};
    PointInt canvasPos{};
    bool leftButtonDown{false};
    bool cancelled{false};
    bool handled{false};

    constexpr void Cancel() noexcept {
        cancelled = true;
    }

    constexpr void StopPropagation() noexcept {
        cancelled = true;
        handled = true;
    }
};

// EN: Convert canvas coordinates to 280x280 room-local coordinates accounting for home zoom
// ES: Convierte coordenadas del lienzo a coordenadas locales 280x280 considerando el zoom
[[nodiscard]] inline PointInt CanvasToHomeRoomOffset(const int canvasX, const int canvasY,
                                                   const float homeZoomLevel,
                                                   const int roomCenterOffsetX = 0,
                                                   const int roomCenterOffsetY = 0) noexcept {
    constexpr int kRoomHalf = 140;
    const float safeZoom = (homeZoomLevel > 0.1F) ? homeZoomLevel : 1.0F;
    const float localX = static_cast<float>(kRoomHalf) +
                         static_cast<float>(canvasX - (kHomeRoomOriginX + kRoomHalf + roomCenterOffsetX)) / safeZoom;
    const float localY = static_cast<float>(kRoomHalf) +
                         static_cast<float>(canvasY - (kHomeRoomOriginY + kRoomHalf + roomCenterOffsetY)) / safeZoom;
    return PointInt{
        static_cast<int>(localX + (localX >= 0.0F ? 0.5F : -0.5F)),
        static_cast<int>(localY + (localY >= 0.0F ? 0.5F : -0.5F))
    };
}

// EN: Project a fractional isometric floor grid coordinate to room pixel offset
// ES: Proyecta una coordenada fraccionaria de la cuadrícula del suelo a píxeles
[[nodiscard]] constexpr PointInt IsoGridEdgeToRoomOffset(
    const double edgeU, const double edgeV,
    const int gridTilesU = kHomeGridTiles,
    const int gridTilesV = kHomeGridTiles) noexcept {
    const double centeredU = edgeU - static_cast<double>(gridTilesU) * 0.5;
    const double centeredV = edgeV - static_cast<double>(gridTilesV) * 0.5;
    const double stepX = kHomeFloorHalfSpanX / static_cast<double>(kHomeGridTiles);
    const double stepY = kHomeFloorHalfSpanY / static_cast<double>(kHomeGridTiles);
    const double rawX = static_cast<double>(kHomeFloorCornerX) + (centeredU - centeredV) * stepX;
    const double rawY = (static_cast<double>(kHomeFloorCornerY) + kHomeFloorHalfSpanY) +
                        (centeredU + centeredV) * stepY;
    return PointInt{
        static_cast<int>(rawX + (rawX >= 0.0 ? 0.5 : -0.5)),
        static_cast<int>(rawY + (rawY >= 0.0 ? 0.5 : -0.5))
    };
}

// EN: Project an isometric floor tile to its center pixel offset inside the room
// ES: Proyecta una baldosa isométrica a su centro en píxeles en la habitación
[[nodiscard]] constexpr PointInt IsoTileToRoomCenter(
    const int tileU, const int tileV,
    const int gridTilesU = kHomeGridTiles,
    const int gridTilesV = kHomeGridTiles) noexcept {
    const int clampedU = (tileU < 0) ? 0 : ((tileU >= gridTilesU) ? (gridTilesU - 1) : tileU);
    const int clampedV = (tileV < 0) ? 0 : ((tileV >= gridTilesV) ? (gridTilesV - 1) : tileV);
    return IsoGridEdgeToRoomOffset(static_cast<double>(clampedU) + 0.5,
                                   static_cast<double>(clampedV) + 0.5,
                                   gridTilesU, gridTilesV);
}

// EN: Project a multi-tile footprint (tileU, tileV, spanU x spanV) to its center pixel offset
// ES: Proyecta una huella multi-baldosa al centro en píxeles dentro de la habitación
[[nodiscard]] constexpr PointInt IsoFootprintToRoomCenter(
    const int tileU, const int tileV, const HomeFootprint footprint,
    const int gridTilesU = kHomeGridTiles,
    const int gridTilesV = kHomeGridTiles) noexcept {
    const int maxU = (gridTilesU > footprint.spanU) ? (gridTilesU - footprint.spanU) : 0;
    const int maxV = (gridTilesV > footprint.spanV) ? (gridTilesV - footprint.spanV) : 0;
    const int clampedU = (tileU < 0) ? 0 : ((tileU > maxU) ? maxU : tileU);
    const int clampedV = (tileV < 0) ? 0 : ((tileV > maxV) ? maxV : tileV);
    return IsoGridEdgeToRoomOffset(
        static_cast<double>(clampedU) + static_cast<double>(footprint.spanU) * 0.5,
        static_cast<double>(clampedV) + static_cast<double>(footprint.spanV) * 0.5,
        gridTilesU, gridTilesV);
}

// EN: Project a multi-tile footprint to its bottom-most front floor corner in room pixels
// ES: Proyecta la esquina frontal inferior de una huella multi-baldosa sobre el suelo
[[nodiscard]] constexpr PointInt IsoFootprintToFrontCorner(
    const int tileU, const int tileV, const HomeFootprint footprint,
    const int gridTilesU = kHomeGridTiles,
    const int gridTilesV = kHomeGridTiles) noexcept {
    const int maxU = (gridTilesU > footprint.spanU) ? (gridTilesU - footprint.spanU) : 0;
    const int maxV = (gridTilesV > footprint.spanV) ? (gridTilesV - footprint.spanV) : 0;
    const int clampedU = (tileU < 0) ? 0 : ((tileU > maxU) ? maxU : tileU);
    const int clampedV = (tileV < 0) ? 0 : ((tileV > maxV) ? maxV : tileV);
    return IsoGridEdgeToRoomOffset(
        static_cast<double>(clampedU + footprint.spanU),
        static_cast<double>(clampedV + footprint.spanV),
        gridTilesU, gridTilesV);
}

[[nodiscard]] constexpr bool IsRoomOffsetInsideIsoGrid(
    const int roomOffsetX, const int roomOffsetY,
    const int gridTilesU = kHomeGridTiles,
    const int gridTilesV = kHomeGridTiles) noexcept {
    const double deltaX = static_cast<double>(roomOffsetX - kHomeFloorCornerX);
    const double deltaY = static_cast<double>(roomOffsetY) -
                          (static_cast<double>(kHomeFloorCornerY) + kHomeFloorHalfSpanY);
    const double normUminusV = (deltaX * static_cast<double>(kHomeGridTiles)) / kHomeFloorHalfSpanX;
    const double normUplusV = (deltaY * static_cast<double>(kHomeGridTiles)) / kHomeFloorHalfSpanY;
    const double floatU = 0.5 * (normUplusV + normUminusV) + static_cast<double>(gridTilesU) * 0.5;
    const double floatV = 0.5 * (normUplusV - normUminusV) + static_cast<double>(gridTilesV) * 0.5;
    return floatU >= 0.0 && floatU < static_cast<double>(gridTilesU) &&
           floatV >= 0.0 && floatV < static_cast<double>(gridTilesV);
}

// EN: Convert a room-relative cursor position to the nearest isometric floor tile
// ES: Convierte una posición del cursor en la habitación a la baldosa isométrica más cercana
[[nodiscard]] constexpr PointInt RoomOffsetToIsoTile(
    const int roomOffsetX, const int roomOffsetY,
    const int gridTilesU = kHomeGridTiles,
    const int gridTilesV = kHomeGridTiles) noexcept {
    const double deltaX = static_cast<double>(roomOffsetX - kHomeFloorCornerX);
    const double deltaY = static_cast<double>(roomOffsetY) -
                          (static_cast<double>(kHomeFloorCornerY) + kHomeFloorHalfSpanY);
    const double normUminusV = (deltaX * static_cast<double>(kHomeGridTiles)) / kHomeFloorHalfSpanX;
    const double normUplusV = (deltaY * static_cast<double>(kHomeGridTiles)) / kHomeFloorHalfSpanY;
    const double floatU = 0.5 * (normUplusV + normUminusV) + static_cast<double>(gridTilesU) * 0.5;
    const double floatV = 0.5 * (normUplusV - normUminusV) + static_cast<double>(gridTilesV) * 0.5;
    const int rawU = (floatU >= 0.0) ? static_cast<int>(floatU) : 0;
    const int rawV = (floatV >= 0.0) ? static_cast<int>(floatV) : 0;
    return PointInt{
        (rawU < 0) ? 0 : ((rawU >= gridTilesU) ? (gridTilesU - 1) : rawU),
        (rawV < 0) ? 0 : ((rawV >= gridTilesV) ? (gridTilesV - 1) : rawV)
    };
}

// EN: Convert a room-relative cursor position to the nearest isometric grid corner vertex
// ES: Convierte una posición del cursor en la habitación al vértice de esquina más cercano de la cuadrícula
[[nodiscard]] constexpr PointInt RoomOffsetToIsoVertex(
    const int roomOffsetX, const int roomOffsetY,
    const int gridTilesU = kHomeGridTiles,
    const int gridTilesV = kHomeGridTiles) noexcept {
    const double deltaX = static_cast<double>(roomOffsetX - kHomeFloorCornerX);
    const double deltaY = static_cast<double>(roomOffsetY) -
                          (static_cast<double>(kHomeFloorCornerY) + kHomeFloorHalfSpanY);
    const double normUminusV = (deltaX * static_cast<double>(kHomeGridTiles)) / kHomeFloorHalfSpanX;
    const double normUplusV = (deltaY * static_cast<double>(kHomeGridTiles)) / kHomeFloorHalfSpanY;
    const double floatU = 0.5 * (normUplusV + normUminusV) + static_cast<double>(gridTilesU) * 0.5;
    const double floatV = 0.5 * (normUplusV - normUminusV) + static_cast<double>(gridTilesV) * 0.5;
    const int roundedU = static_cast<int>(floatU + (floatU >= 0.0 ? 0.5 : -0.5));
    const int roundedV = static_cast<int>(floatV + (floatV >= 0.0 ? 0.5 : -0.5));
    return PointInt{
        (roundedU < 0) ? 0 : ((roundedU > gridTilesU) ? gridTilesU : roundedU),
        (roundedV < 0) ? 0 : ((roundedV > gridTilesV) ? gridTilesV : roundedV)
    };
}

// EN: Integer axis-aligned bounding rectangle
// ES: Rectángulo delimitador entero alineado a los ejes
struct RectInt {
    int posX{0};
    int posY{0};
    int width{0};
    int height{0};

    // EN: Check whether a pixel coordinate lies inside this rectangle
    // ES: Verifica si una coordenada en píxeles está dentro de este rectángulo
    [[nodiscard]] constexpr bool Contains(const int queryX, const int queryY) const noexcept {
        return queryX >= posX && queryX < (posX + width) &&
               queryY >= posY && queryY < (posY + height);
    }
};

// EN: Single chat message entry within a ticket conversation
// ES: Entrada individual de mensaje dentro de la conversación de un ticket
struct ChatMessage {
    MessageSender sender{MessageSender::Caller};
    std::string senderName;
    std::string bodyText;
    std::string timestampText;
};

// EN: Complete active or archived support ticket
// ES: Ticket de soporte completo, activo o archivado
struct SupportTicket {
    int ticketId{0};
    std::string orderCode;
    std::string callerName;
    std::string callerRole;
    std::string verticalCategory;
    std::string unitIdentifier;
    std::string statusLabel;
    std::string eventLabel;
    std::string primaryTag;
    std::string secondaryTag;
    std::string locationName;
    std::string paymentOrSeverity;
    std::string detailSummary;

    // EN: Pixel-art mini-map coordinates (0..100 normalized grid)
    // ES: Coordenadas del mini-mapa pixel art (cuadrícula normalizada 0..100)
    int unitGridX{20};
    int unitGridY{70};
    int targetGridX{75};
    int targetGridY{25};
    bool gpsDesynced{false};
    bool infoRevealed{false};
    bool greetedCaller{false};

    SupportActionKind requiredAction{SupportActionKind::FixGpsPin};
    SupportActionKind appliedAction{SupportActionKind::CloseTicket};
    bool hasAppliedAction{false};

    TicketStatus status{TicketStatus::Waiting};
    float slaTotalSeconds{45.0F};
    float slaRemainingSeconds{45.0F};
    float waitElapsedSeconds{0.0F};
    float handleElapsedSeconds{0.0F};
    float firstResponseSeconds{0.0F};
    bool hasFirstResponse{false};
    float wrapUpElapsedSeconds{0.0F};
    int unreadCount{1};
    int avatarVariant{0};
    CustomerMood mood{CustomerMood::Worried};
    ContactCondition condition{ContactCondition::Honest};
    std::uint8_t spamSubKind{0};
    bool isClosedByCaller{false};

    std::vector<ChatMessage> messages;
    std::vector<std::string> followUpHints;
    std::vector<std::string> activityLog;
};

// EN: Aggregated support KPI metrics (AHT, ATT, WUT, ASAT)
// ES: Métricas KPI agregadas de soporte (AHT, ATT, WUT, ASAT)
struct KpiMetrics {
    int handledCount{0};
    int resolvedCount{0};
    int failedCount{0};
    float totalHandleSeconds{0.0F};
    float totalTalkResponseSeconds{0.0F};
    int talkResponseCount{0};
    float totalWrapUpSeconds{0.0F};
    int wrapUpCount{0};
    int asatSum{0};
    int asatSamples{0};

    // EN: Average Handle Time (seconds per handled ticket)
    // ES: Tiempo promedio de manejo (segundos por ticket atendido)
    [[nodiscard]] float GetAhtSeconds() const noexcept {
        return handledCount > 0 ? (totalHandleSeconds / static_cast<float>(handledCount)) : 0.0F;
    }

    // EN: Average Talk/Response Time (seconds until first reply)
    // ES: Tiempo promedio de respuesta/conversación (segundos hasta primer respuesta)
    [[nodiscard]] float GetAttSeconds() const noexcept {
        return talkResponseCount > 0 ? (totalTalkResponseSeconds / static_cast<float>(talkResponseCount)) : 0.0F;
    }

    // EN: Average Wrap-Up Time (seconds between action applied and ticket closed)
    // ES: Tiempo promedio de cierre (segundos entre aplicar acción y cerrar ticket)
    [[nodiscard]] float GetWutSeconds() const noexcept {
        return wrapUpCount > 0 ? (totalWrapUpSeconds / static_cast<float>(wrapUpCount)) : 0.0F;
    }

    // EN: Average Satisfaction percentage (ASAT)
    // ES: Porcentaje promedio de satisfacción (ASAT)
    [[nodiscard]] int GetAsatPercent() const noexcept {
        return asatSamples > 0 ? (asatSum / asatSamples) : 100;
    }
};

// EN: Interactive UI hit-box registered during rendering for clean mouse dispatch
// ES: Zona interactiva registrada durante el renderizado para manejo limpio del ratón
enum class UiHitTargetKind : std::uint8_t {
    None = 0,
    TitleOpenFreeMode = 1,
    TitleOpenStoryMode = 2,
    BackToTitle = 3,
    StorySelectCharacter = 4,
    FreeCycleName = 5,
    FreeCycleAvatar = 6,
    FreeSelectVertical = 7,
    FreeCycleDemand = 8,
    FreeCycleMaxChats = 9,
    FreeCycleShiftMinutes = 10,
    FreeCycleSlaMinutes = 11,
    FreeCycleWorkDays = 12,
    FreeStartGame = 13,
    NavTab = 14,
    QueueTicket = 15,
    QuickReply = 16,
    InspectorTabBtn = 17,
    ActionBtn = 18,
    CloseTicketBtn = 19,
    EndChatBtn = 20,
    MapFixPinBtn = 21,
    PauseToggleBtn = 22,
    ReturnMenuBtn = 23,
    RestartShiftBtn = 24,
    StartNextDayBtn = 25,
    SendDraftBtn = 26,
    ChatScrollUp = 27,
    ChatScrollDown = 28,
    OpenPlayerHome = 29,
    BuyHomeItem = 30,
    BackFromHome = 31,
    HomeSelectShopTab = 32,
    BuyOrEquipFloor = 33,
    OpenLoGFromHome = 34,
    LoGFocusField = 35,
    LoGSubmitClockIn = 36,
    LoGBackToHome = 37,
    OpenHomeShop = 38,
    HomeInteractObject = 39,
    OpenSaveSlots = 40,
    SaveToSlot = 41,
    LoadFromSlot = 42,
    DeleteSaveSlot = 43,
    QuickSaveSnapshot = 44,
    NewGameInSlot = 45,
    TogglePhoneCallBtn = 46,
    ToggleMicRecordBtn = 47,
    OpenNewGameMenu = 48,
    OpenCreationMode = 49,
    OpenOptionsMenu = 50,
    QuitGameBtn = 51,
    ToggleAudioOption = 52,
    CycleCreationVertical = 53,
    CycleCreationScenario = 54,
    LaunchCreationTest = 55,
    LogOutSupportBtn = 56,
    DesktopOpenSuperSupport = 57,
    DesktopPowerOffPc = 58,
    DesktopOpenLoG = 59,
    ToggleSupportOnlineBtn = 60,
    ToggleHomeEditBtn = 61,
    HomeEditPlaceAt = 62,
    ResetHomeLayoutBtn = 63,
    RotateHeldHomeObject = 64,
    BringHomeObjectForward = 65,
    SendHomeObjectBackward = 66,
    LoGSubmitLogin = 67,
    LoGForgotPassword = 68,
    LoGTogglePunch = 69,
    LoGDashboardTab = 70,
    DesktopOpenApp = 71,
    DesktopCalNavMonth = 72,
    DesktopCalNavYear = 73,
    DesktopCalSelectDay = 74,
    DesktopCalAddEvent = 75,
    DesktopCalDeleteEvent = 76,
    DesktopNoteAdd = 77,
    DesktopNoteDelete = 78,
    DesktopCalcButton = 79,
    FreeCycleGender = 80,
    FreeCycleBodyShape = 81,
    FreeCycleSkinTone = 82,
    FreeCycleHairStyle = 83,
    FreeCycleHairColor = 84,
    FreeCycleOutfitStyle = 85,
    FreeCycleOutfitColor = 86,
    FreeCyclePantsColor = 87,
    FreeToggleAddToHome = 88,
    DismissPressAnyKey = 89,
    DesktopCycleWallpaper = 90,
    SelectLanguageBtn = 91,
    OptionsTabBtn = 92,
    CycleSystemOption = 93,
    DesktopWallpaperClick = 94,
    DesktopSelectWallpaper = 95,
    TitleStartQuickMatch = 96,
    MapToggleDebugBtn = 97,
    MapCyclePaletteBtn = 98,
    MapZoomInBtn = 99,
    MapZoomOutBtn = 100,
    MapToggleRoutesBtn = 101,
    ArchivedTicket = 102,
    EmailSelectMessage = 103,
    EmailClaimPayment = 104,
    BrowserSelectSite = 105,
    ToggleHomeBuildBtn = 106,
    HomeBuildSelectCategory = 107,
    HomeBuildSelectTool = 108,
    HomeBuildApplyAt = 109,
    HomeBuildFillAll = 110,
    DialogueAdvanceBtn = 111,
    DialogueSkipAllBtn = 112,
    DialogueSelectChoice = 113,
    OpenStoryDialogueBtn = 114,
    DesktopConfirmPowerOff = 115,
    DesktopCancelPowerOff = 116,
    ToggleHomeObjectsDrawer = 117,
    HomeZoomInBtn = 118,
    HomeZoomOutBtn = 119,
    LeaveHomeToCityMap = 120,
    BackToHomeFromCityMap = 121,
    VisitCityLocation = 122,
    CityMapSelectLocation = 123,
    ShopPreviewItem = 124,
    ShopPreviewFloor = 125,
    DesktopSelectSopVertical = 126,
    DesktopSelectSopCase = 127,
    SaveExternalRoomFile = 128,
    ReloadExternalRoomFile = 129,
    CycleExternalRoomPlace = 130,
    EnterCityLocationRoom = 131,
    ToggleCreativeBuildFree = 132,
    RoomSizeDecWidth = 133,
    RoomSizeIncWidth = 134,
    RoomSizeDecDepth = 135,
    RoomSizeIncDepth = 136,
    RoomSizeSetPreset = 137,
    ToggleRoomOpenArea = 138,
    ApplyRoomTemplate = 139,
    OpenRoomBuilder = 140,
    NewBuilderFile = 141,
    ImportCustomSpriteFile = 142,
    RefreshCustomSprites = 143,
    SelectCustomSpriteSlot = 144,
    SelectCustomSpriteTarget = 145,
    SelectPlacedCustomSpriteObject = 146,
    DeleteCustomSpriteObject = 147,
    BuilderUndo = 148,
    BuilderRedo = 149,
    BuilderSelectEditTool = 150,
    BuilderSelectColorSwap = 151,
    BuilderCopyObject = 152,
    BuilderPasteObject = 153,
    BuilderDuplicateObject = 154,
    ToggleBuilderFileMenu = 155,
    FocusBuilderGridWidthX = 156,
    FocusBuilderGridDepthY = 157,
    SelectBuilderObjectCategory = 158,
    ToggleBuilderGridVisible = 159,
    BuilderSelectCatalogObject = 160,
    ConfirmBuilderRoomSetup = 161,
    FreeCycleEyeColor = 162,
    FreeSetupNextStep = 163,
    FreeSetupPrevStep = 164,
    OpenHomeMissionsModal = 165,
    OpenHomeCharacterModal = 166,
    OpenHomeMatchModal = 167,
    CloseHomeHudModal = 168
};

// EN: Centered modal subwindows opened from the South HUD dock in Play Mode
// ES: Subventanas modales centradas abiertas desde el panel sur en Modo Jugar
enum class HomeHudModal : std::uint8_t {
    None = 0,
    Missions = 1,
    Character = 2,
    MatchOptions = 3
};

// EN: Categorized system settings adjustable in the Options Menu
// ES: Ajustes del sistema por categoría configurables en el Menú de Opciones
enum class SystemOptionKind : std::uint8_t {
    FullscreenMode = 0,
    WindowScale = 1,
    TargetFps = 2,
    DifficultyMode = 3,
    AutoSaveEnabled = 4,
    ConfirmTicketClose = 5,
    LanguageSetting = 6,
    AudioTtsEnabled = 7,
    ReduceMotion = 8,
    HighContrastUi = 9,
    ShowHudKpis = 10,
    ShowToastAlerts = 11,
    VideoAspectMode = 12,
    VideoFilterMode = 13,
    VSyncEnabled = 14,
    UiThemeStyle = 15
};

// EN: Selectable UI visual theme styles (SNES Globe vs Glassmorphism 2.0)
// ES: Estilos visuales de interfaz seleccionables (SNES Globo vs Glassmorphism 2.0)
enum class UiThemeStyle : std::uint8_t {
    SnesGlobe = 0,
    Glassmorphism2 = 1
};

// EN: Video aspect-ratio scaling modes applied to the OpenGL presentation viewport
// ES: Modos de relación de aspecto y escalado de video aplicados al viewport OpenGL
enum class VideoAspectMode : std::uint8_t {
    FillWindow = 0,
    Keep16x9 = 1,
    PixelPerfect = 2
};

// EN: Floating mini-applications available from the PcDesktop side dock
// ES: Miniaplicaciones flotantes disponibles desde el dock lateral del escritorio PC
enum class DesktopAppKind : std::uint8_t {
    None = 0,
    Calendar = 1,
    Notes = 2,
    Calculator = 3,
    Email = 4,
    Browser = 5,
    Terminal = 6,
    SopManual = 7
};

// EN: Static website entry accessible inside the Zbrowser desktop web browser
// ES: Sitio web accesible dentro del navegador Zbrowser del escritorio
struct BrowserSitePage {
    int siteIndex{0};
    std::string_view urlAddress;
    std::string_view spanishTabLabel;
    std::string_view englishTabLabel;
    std::string_view spanishTitle;
    std::string_view englishTitle;
    std::string_view spanishBody;
    std::string_view englishBody;
    bool isCompanySite{true};
};

// EN: Return all city and Z-Corp company websites available in Zbrowser
// ES: Retorna todos los sitios web de la ciudad y la empresa disponibles en Zbrowser
[[nodiscard]] inline std::span<const BrowserSitePage> GetZbrowserSites() noexcept {
    static constexpr std::array<BrowserSitePage, 5> kSites = {{
        {0, "zcorp.int/portal",
         "Z-Corp Manual", "Z-Corp Manual",
         "Portal Z-Corp - Manual del Operador", "Z-Corp Portal - Operator Handbook",
         "Bienvenido a Z-Corp. Metas KPI: ATT < 15s, ASAT >= 85%, AHT < 55s. "
         "Recuerda: 15% de los tickets entrantes son Spam; usa Rechazar/Marcar para no perder tiempo.",
         "Welcome to Z-Corp. KPI targets: ATT < 15s, ASAT >= 85%, AHT < 55s. "
         "Remember: 15% of incoming tickets are Spam; use Reject/Flag to save time.",
         true},
        {1, "zcorp.int/leaders",
         "Team Leaders", "Team Leaders",
         "Estructura de Team Leaders Z-Corp", "Z-Corp Team Leader Directory",
         "Cada empleado cuenta con un Team Leader asignado al ingresar: "
         "FoodNow (4 lideres), VehicleNow (6 lideres), Healthere (4 lideres) y GuardNow (4 lideres). "
         "Cada fin de semana laboral tu TL envia tu reporte de metricas y consejos en Z-Mail.",
         "Every operator is assigned a Team Leader upon joining: "
         "FoodNow (4 leaders), VehicleNow (6 leaders), Healthere (4 leaders), and GuardNow (4 leaders). "
         "Every workweek end, your TL sends your KPI report and coaching tips in Z-Mail.",
         true},
        {2, "ciudad.gov/trafico",
         "Trafico Vial", "City Traffic",
         "Centro de Transito Urbano - Mapa 256x256", "Urban Traffic Center - 256x256 Map",
         "Estado vial: Avenidas centrales despejadas (costo 1). Puentes sobre el rio habilitados "
         "con flujo moderado. Evita desviar vehiculos por zonas de agua o edificios bloqueados.",
         "Road status: Central avenues clear (cost 1). River bridges open with moderate flow. "
         "Avoid routing vehicles through water or blocked building tiles.",
         false},
        {3, "ciudad.gov/noticias",
         "Noticias Hoy", "City News",
         "Diario Metropolitano - Boletin del Dia", "Metro Daily - Today's Bulletin",
         "Ultima hora: Alta demanda de repartos FoodNow en zona centro y traslados VehicleNow "
         "cerca de la terminal. Unidades Healthere y GuardNow mantienen prioridad maxima en emergencias.",
         "Breaking: High FoodNow delivery demand downtown and VehicleNow pickups near the terminal. "
         "Healthere and GuardNow units maintain top priority on emergencies.",
         false},
        {4, "zcorp.int/pagos",
         "Pagos y Casa", "Pay & Home",
         "Z-Corp Finanzas - Pagos y Beneficios", "Z-Corp Finance - Payouts & Perks",
         "Tus liquidaciones por turno llegan a Z-Mail al finalizar cada dia. "
         "Usa tus ganancias para decorar tu habitacion o cambiar pisos en la Tienda del Hogar.",
         "Your shift payouts arrive in Z-Mail at the end of each day. "
         "Spend earnings to furnish your room or upgrade floors in the Home Shop.",
         true}
    }};
    return kSites;
}

// EN: Category of an email message in the Z-Mail desktop inbox
// ES: Categoría de un correo electrónico en la bandeja Z-Mail del escritorio
enum class EmailCategory : std::uint8_t {
    Payment = 0,
    Company = 1,
    News    = 2
};

// EN: Single email message stored in the player's Z-Mail desktop inbox
// ES: Mensaje de correo electrónico almacenado en la bandeja Z-Mail del jugador
struct DesktopEmailMessage {
    int emailId{0};
    EmailCategory category{EmailCategory::Company};
    std::string senderName;
    std::string subjectLine;
    std::string bodyText;
    std::string dateLabel;
    int paymentAmount{0};
    bool isRead{false};
    bool paymentClaimed{false};
};

// EN: Assigned Team Leader who trains, guides weekly, and sends KPI reports
// ES: Team Leader asignado que entrena, guía semanalmente y envía reportes de métricas
struct TeamLeaderProfile {
    int leaderIndex{0};
    std::string_view fullName;
    std::string_view spanishSpecialty;
    std::string_view englishSpecialty;
};

// EN: Return the roster of Team Leaders for each vertical (FoodNow=4, VehicleNow=6, Healthere=4, GuardNow=4)
// ES: Retorna la lista de Team Leaders por vertical (FoodNow=4, VehicleNow=6, Healthere=4, GuardNow=4)
[[nodiscard]] inline std::span<const TeamLeaderProfile> GetTeamLeadersForVertical(
    const ServiceVertical vertical) noexcept {
    static constexpr std::array<TeamLeaderProfile, 4> kFoodNowLeaders = {{
        {0, "Valeria Rojas",   "Velocidad ATT y Saludo",  "ATT Speed & Greeting"},
        {1, "Mateo Quiroga",   "Precision GPS y Rutas",   "GPS & Route Accuracy"},
        {2, "Camila Navarro",  "Empatia y ASAT",          "Empathy & ASAT"},
        {3, "Tomas Villalba",  "Gestion de Cola y Spam",  "Queue & Spam Control"}
    }};
    static constexpr std::array<TeamLeaderProfile, 6> kVehicleNowLeaders = {{
        {0, "Lucia Benitez",   "Despacho y Rutas Rapidas", "Dispatch & Fast Routes"},
        {1, "Diego Peralta",   "Rescate de Choferes",      "Driver Support & Recovery"},
        {2, "Florencia Sosa",  "Calidad y ASAT",           "Quality & ASAT"},
        {3, "Martin Acosta",   "Tarifas y Reembolsos",     "Fares & Refunds"},
        {4, "Agustina Vera",   "Tiempos AHT/WUT",          "AHT & WUT Pacing"},
        {5, "Nicolas Gimenez", "Control de Incidencias",   "Incident Control"}
    }};
    static constexpr std::array<TeamLeaderProfile, 4> kHealthereLeaders = {{
        {0, "Dra. Sofia Mendez",  "Prioridad Medica",       "Medical Priority"},
        {1, "Lic. Javier Ortega", "Despacho Ambulancias",   "Ambulance Dispatch"},
        {2, "Enf. Paula Castro",  "Contencion en Crisis",   "Crisis De-escalation"},
        {3, "Dr. Andres Paredes", "Protocolo Clinico",      "Clinical Protocol"}
    }};
    static constexpr std::array<TeamLeaderProfile, 4> kGuardNowLeaders = {{
        {0, "Cmdte. Raul Torres",  "Respuesta 911 Critica", "Critical 911 Response"},
        {1, "Sup. Elena Vargas",   "Triangulacion GPS",     "GPS Triangulation"},
        {2, "Of. Marcos Herrera",  "Coordinacion Patrullas","Patrol Coordination"},
        {3, "Sup. Natalia Silva",  "Filtro de Falsas",      "False Alarm Triage"}
    }};

    switch (vertical) {
        case ServiceVertical::DeliveryCare:    return kFoodNowLeaders;
        case ServiceVertical::RideHailingBolt: return kVehicleNowLeaders;
        case ServiceVertical::AmbulanceEms:    return kHealthereLeaders;
        case ServiceVertical::Emergency911:    return kGuardNowLeaders;
    }
    return kFoodNowLeaders;
}

// EN: Scheduled event entry on a specific calendar date (YYYY-MM-DD)
// ES: Evento programado en una fecha específica del calendario (AAAA-MM-DD)
struct DesktopCalendarEvent {
    int year{2026};
    int month{1};
    int day{1};
    std::string title;
};

struct UiHitBox {
    RectInt bounds{};
    UiHitTargetKind targetKind{UiHitTargetKind::None};
    int payloadValue{0};
};

// EN: Dynamic incoming ticket demand levels affecting spawn frequency
// ES: Niveles dinámicos de demanda de tickets que afectan la frecuencia de llegada
enum class DemandLevel : std::uint8_t {
    Low = 0,
    Medium = 1,
    High = 2,
    Insane = 3
};

// EN: Helper to get localized label for a demand level
// ES: Auxiliar para obtener la etiqueta localizada de un nivel de demanda
[[nodiscard]] constexpr std::string_view GetDemandLabel(const DemandLevel level) noexcept {
    switch (level) {
        case DemandLevel::Low:    return "BAJA";
        case DemandLevel::Medium: return "MEDIA";
        case DemandLevel::High:   return "ALTA";
        case DemandLevel::Insane: return "DEMENCIAL";
    }
    return "MEDIA";
}

// EN: Helper to get spawn interval in seconds for a demand level
// ES: Auxiliar para obtener el intervalo de aparición en segundos según demanda
[[nodiscard]] constexpr float GetDemandSpawnInterval(const DemandLevel level) noexcept {
    switch (level) {
        case DemandLevel::Low:    return 16.0F;
        case DemandLevel::Medium: return 10.0F;
        case DemandLevel::High:   return 6.0F;
        case DemandLevel::Insane: return 3.0F;
    }
    return 10.0F;
}

// EN: Helper to get indicator color for a demand level
// ES: Auxiliar para obtener el color indicador de un nivel de demanda
[[nodiscard]] constexpr ColorRGBA GetDemandColor(const DemandLevel level) noexcept {
    switch (level) {
        case DemandLevel::Low:    return ColorRGBA{34, 197, 94, 255};
        case DemandLevel::Medium: return ColorRGBA{245, 158, 11, 255};
        case DemandLevel::High:   return ColorRGBA{249, 115, 22, 255};
        case DemandLevel::Insane: return ColorRGBA{239, 68, 68, 255};
    }
    return ColorRGBA{245, 158, 11, 255};
}

// EN: Helper to get a human-readable title for each service vertical
// ES: Auxiliar para obtener el título legible de cada vertical de servicio
[[nodiscard]] constexpr std::string_view GetVerticalTitle(const ServiceVertical vertical) noexcept {
    switch (vertical) {
        case ServiceVertical::DeliveryCare:    return "FoodNow";
        case ServiceVertical::AmbulanceEms:    return "HealthHere";
        case ServiceVertical::Emergency911:    return "GuardNow";
        case ServiceVertical::RideHailingBolt: return "Vehicle Now";
    }
    return "SuperSupport";
}

// EN: Helper to get the primary accent color for each service vertical
// ES: Auxiliar para obtener el color de acento principal de cada vertical
[[nodiscard]] constexpr ColorRGBA GetVerticalAccentColor(const ServiceVertical vertical) noexcept {
    switch (vertical) {
        case ServiceVertical::DeliveryCare:    return ColorRGBA{235, 64, 88, 255};
        case ServiceVertical::AmbulanceEms:    return ColorRGBA{22, 163, 128, 255};
        case ServiceVertical::Emergency911:    return ColorRGBA{37, 99, 235, 255};
        case ServiceVertical::RideHailingBolt: return ColorRGBA{34, 197, 94, 255};
    }
    return ColorRGBA{37, 99, 235, 255};
}

// EN: Static catalog of purchasable isometric furniture items for the player's room
// ES: Catálogo estático de muebles isométricos comprables para la habitación del jugador
[[nodiscard]] constexpr std::array<HomeCatalogItem, kHomeItemCount> GetHomeCatalog() noexcept {
    return {{
        {HomeItemKind::WovenRug,    "Alfombra Tejida",   "Woven Rug",       80,  "Alfombra cálida para el centro",   "Warm center room rug"},
        {HomeItemKind::NightWindow, "Ventana Nocturna",  "Night Window",    110, "Vista estrellada en pared izq.",    "Starry view on left wall"},
        {HomeItemKind::Bookshelf,   "Estantería Libros", "Bookshelf",       100, "Mueble de madera + lámpara",        "Wooden shelf + warm lamp"},
        {HomeItemKind::ProDeskPc,   "Escritorio + PC",   "Pro Desk & PC",   120, "Setup doble monitor + silla",       "Dual monitor setup + chair"},
        {HomeItemKind::CozyBed,     "Cama Acogedora",    "Cozy Bed",        150, "Cama de madera con colcha",         "Wooden bed with warm quilt"},
        {HomeItemKind::PottedPlant, "Planta Monstera",   "Monstera Plant",  60,  "Maceta terracota con hojas",        "Terracotta pot with leaves"}
    }};
}

// EN: Static catalog of purchasable isometric floor styles
// ES: Catálogo estático de estilos de piso isométricos comprables
[[nodiscard]] constexpr std::array<FloorCatalogItem, kFloorStyleCount> GetFloorCatalog() noexcept {
    return {{
        {FloorStyleKind::DefaultGray,     "Piso Base",         "Base Floor",        0,   "Baldosa gris estándar",    "Standard gray tile"},
        {FloorStyleKind::WarmWood,        "Madera Cálida",     "Warm Wood",         70,  "Tablones de roble miel",   "Honey oak planks"},
        {FloorStyleKind::CheckeredMarble, "Mármol Ajedrez",    "Checkered Marble",  90,  "Blanco y negro clásico",   "Classic black and white"},
        {FloorStyleKind::Terracotta,      "Terracota Rústica", "Rustic Terracotta", 75,  "Arcilla cálida con juntas","Warm clay with grout"},
        {FloorStyleKind::OrnateAzulejo,   "Mosaico Azulejo",   "Ornate Azulejo",    130, "Cerámica azul y dorada",   "Blue and gold ceramic"},
        {FloorStyleKind::Cobblestone,     "Piedra Noble",      "Cobblestone",       110, "Adoquín gris texturizado", "Textured gray stone"}
    }};
}

// EN: Normalized bounding box and metadata for a clickable city map building
// ES: Rectángulo normalizado y metadatos de un edificio clicable en el mapa de la ciudad
struct CityLocationInfo {
    CityLocationKind locationKind{CityLocationKind::PlayerHome};
    float normMinX{0.0F};
    float normMinY{0.0F};
    float normWidth{0.04F};
    float normHeight{0.04F};
    std::string_view nameEs;
    std::string_view nameEn;
    std::string_view descEs;
    std::string_view descEn;
    std::string_view effectEs;
    std::string_view effectEn;
    ColorRGBA accentColor{250, 204, 21, 255};
};

// EN: Static catalog of interactive city buildings calibrated to city_map_gray.png (1024x1024)
// ES: Catálogo estático de edificios interactivos calibrados sobre city_map_gray.png (1024x1024)
[[nodiscard]] inline const std::array<CityLocationInfo, 7>& GetCityLocations() noexcept {
    static constexpr std::array<CityLocationInfo, 7> kLocations = {{
        {
            CityLocationKind::PlayerHome,
            0.278F, 0.328F, 0.044F, 0.046F,
            "Tu Casa", "Your Home",
            "Tu departamento residencial cerca de la avenida oeste.",
            "Your residential apartment near the west avenue.",
            "Volver a descansar o usar tu PC", "Return home to rest or use PC",
            ColorRGBA{56, 189, 248, 255}
        },
        {
            CityLocationKind::Hospital,
            0.586F, 0.122F, 0.052F, 0.054F,
            "Hospital Central", "Central Hospital",
            "Centro medico de urgencias en el distrito norte.",
            "Emergency medical center in the northern district.",
            "Chequeo medico (+Salud / +Energia)", "Medical checkup (+Health / +Energy)",
            ColorRGBA{248, 113, 113, 255}
        },
        {
            CityLocationKind::ZCorpTower,
            0.501F, 0.498F, 0.036F, 0.094F,
            "Torre Z-Corp / LoG", "Z-Corp Tower / LoG",
            "Rascacielos central donde operan Z-Corp y LoG.",
            "Central skyscraper where Z-Corp and LoG operate.",
            "Entrar a Oficinas LoG / Turno", "Enter LoG Offices / Shift",
            ColorRGBA{34, 211, 238, 255}
        },
        {
            CityLocationKind::OldBasilica,
            0.454F, 0.518F, 0.042F, 0.072F,
            "Basilica Historica", "Historic Basilica",
            "Edificio historico y plaza arbolada junto a la avenida.",
            "Historic building and leafy plaza along the avenue.",
            "Paseo tranquilo (+Animo)", "Peaceful walk (+Mood)",
            ColorRGBA{250, 204, 21, 255}
        },
        {
            CityLocationKind::DowntownCafe,
            0.540F, 0.524F, 0.048F, 0.064F,
            "Cafe & Tienda Centro", "Downtown Cafe & Shop",
            "Cafeteria y galerias comerciales del centro urbano.",
            "Coffee house and commercial galleries downtown.",
            "Abrir Tienda del Hogar / Cafe", "Open Home Shop / Coffee",
            ColorRGBA{251, 146, 60, 255}
        },
        {
            CityLocationKind::SouthCathedral,
            0.550F, 0.674F, 0.060F, 0.082F,
            "Catedral del Sur", "South Cathedral",
            "Gran catedral de dos torres en el corazon del sur.",
            "Grand twin-tower cathedral in the southern heart.",
            "Visitar mirador (+Calma)", "Visit lookout (+Calm)",
            ColorRGBA{192, 132, 252, 255}
        },
        {
            CityLocationKind::CityStadium,
            0.940F, 0.830F, 0.054F, 0.088F,
            "Estadio Municipal", "Municipal Stadium",
            "Cancha deportiva en la isla este cruzando el puente.",
            "Sports field on the east island across the bridge.",
            "Entrenar al aire libre (+Energia)", "Outdoor workout (+Energy)",
            ColorRGBA{74, 222, 128, 255}
        }
    }};
    return kLocations;
}

} // namespace PixelDesk
