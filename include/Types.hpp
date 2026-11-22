#pragma once

#include <array>
#include <cstdint>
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
inline constexpr int kWorkDaysPerWeek = 5;
inline constexpr float kTicketSlaDurationSeconds = 180.0F;
inline constexpr float kTicketRedAlertSeconds = 61.0F;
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
    PcDesktop = 14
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

// EN: Custom room-relative pixel coordinates for placing home objects
// ES: Coordenadas personalizadas en píxeles dentro de la habitación para colocar objetos
struct HomeObjectPlacement {
    int offsetX{0};
    int offsetY{0};
};

[[nodiscard]] constexpr std::array<HomeObjectPlacement, kHomeItemCount> GetDefaultHomePlacements() noexcept {
    return {{
        {112, 148}, // WovenRug
        {80,  56},  // NightWindow
        {190, 68},  // Bookshelf
        {114, 86},  // ProDeskPc (Desk + Laptop + Chair)
        {42,  132}, // CozyBed
        {198, 144}  // PottedPlant
    }};
}

struct HomeCatalogItem {
    HomeItemKind itemKind;
    std::string_view itemTitle;
    int priceDollars;
    std::string_view description;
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
    int priceDollars;
    std::string_view description;
};

// EN: Playable protagonists in Story Mode
// ES: Protagonistas jugables en el Modo Historia
enum class StoryCharacter : std::uint8_t {
    Laura = 0,
    Kevin = 1,
    Sergi = 2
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

// EN: 32-bit RGBA color representation (0xAABBGGRR or packed byte channels)
// ES: Representación de color RGBA de 32 bits
struct ColorRGBA {
    std::uint8_t red{0};
    std::uint8_t green{0};
    std::uint8_t blue{0};
    std::uint8_t alpha{255};

    [[nodiscard]] constexpr bool operator==(const ColorRGBA& other) const = default;
};

// EN: Integer 2D point for pixel coordinates
// ES: Punto entero 2D para coordenadas en píxeles
struct PointInt {
    int posX{0};
    int posY{0};
};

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
    ResetHomeLayoutBtn = 63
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
        {HomeItemKind::WovenRug,    "Alfombra Tejida",   80,  "Alfombra cálida para el centro"},
        {HomeItemKind::NightWindow, "Ventana Nocturna",  110, "Vista estrellada en pared izq."},
        {HomeItemKind::Bookshelf,   "Estantería Libros", 100, "Mueble de madera + lámpara"},
        {HomeItemKind::ProDeskPc,   "Escritorio + PC",   120, "Setup doble monitor + silla"},
        {HomeItemKind::CozyBed,     "Cama Acogedora",    150, "Cama de madera con colcha"},
        {HomeItemKind::PottedPlant, "Planta Monstera",   60,  "Maceta terracota con hojas"}
    }};
}

// EN: Static catalog of purchasable isometric floor styles
// ES: Catálogo estático de estilos de piso isométricos comprables
[[nodiscard]] constexpr std::array<FloorCatalogItem, kFloorStyleCount> GetFloorCatalog() noexcept {
    return {{
        {FloorStyleKind::DefaultGray,     "Piso Base",         0,   "Baldosa gris estándar"},
        {FloorStyleKind::WarmWood,        "Madera Cálida",     70,  "Tablones de roble miel"},
        {FloorStyleKind::CheckeredMarble, "Mármol Ajedrez",    90,  "Blanco y negro clásico"},
        {FloorStyleKind::Terracotta,      "Terracota Rústica", 75,  "Arcilla cálida con juntas"},
        {FloorStyleKind::OrnateAzulejo,   "Mosaico Azulejo",   130, "Cerámica azul y dorada"},
        {FloorStyleKind::Cobblestone,     "Piedra Noble",      110, "Adoquín gris texturizado"}
    }};
}

} // namespace PixelDesk
