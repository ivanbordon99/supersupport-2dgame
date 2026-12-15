#pragma once

#include "Types.hpp"

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace PixelDesk {

inline constexpr int kMaxSaveSlots = 6;
inline constexpr int kSnapshotFormatVersion = 1;

// EN: Lightweight metadata summary displayed for each independent save slot card
// ES: Resumen ligero de metadatos mostrado en cada tarjeta de ranura independiente
struct SaveSlotSummary {
    int slotIndex{0};
    bool isOccupied{false};
    std::string saveName;
    std::string savedTimestamp;
    bool isStoryMode{false};
    StoryCharacter storyCharacter{StoryCharacter::Laura};
    ServiceVertical activeVertical{ServiceVertical::DeliveryCare};
    int currentDayIndex{1};
    int activeWorkDays{kWorkDaysPerWeek};
    int playerMoney{150};
    int score{0};
    int resolvedCount{0};
    int csatPercent{100};
    int ownedFurnitureCount{0};
    FloorStyleKind equippedFloor{FloorStyleKind::DefaultGray};
};

// EN: Complete serializable snapshot of an independent Story or Free Mode game session
// ES: Snapshot serializable completo de una partida independiente en Modo Historia o Libre
struct GameSnapshot {
    int snapshotVersion{kSnapshotFormatVersion};
    std::string saveName;
    std::string savedTimestamp;
    GameScreenState resumeScreenState{GameScreenState::PlayerHome};
    ServiceVertical activeVertical{ServiceVertical::DeliveryCare};
    InspectorTab activeInspectorTab{InspectorTab::Ticket};
    bool isStoryModeActive{false};
    StoryCharacter activeStoryCharacter{StoryCharacter::Laura};
    FreeModeSettings freeSettings{};
    std::string activeAgentName{"Laura"};
    std::string expectedUsername{"laura"};
    std::string expectedPin{"1024"};
    bool pendingWorkShift{false};
    bool isClockedInToday{false};
    int activeWorkDays{kWorkDaysPerWeek};
    int activeMaxConcurrentTickets{kMaxConcurrentTickets};
    float activeShiftDurationSeconds{kShiftDurationSeconds};
    float activeTicketSlaSeconds{kTicketSlaDurationSeconds};
    bool dynamicDemandEnabled{true};
    int currentDayIndex{1};
    int currentWeekIndex{0};
    float inGameMinutesOfDay{kDefaultDayStartMinutes};
    int weeklyScore{0};
    int playerMoney{150};
    FloorStyleKind equippedFloor{FloorStyleKind::DefaultGray};
    std::array<bool, kHomeItemCount> ownedHomeItems{};
    std::array<bool, kFloorStyleCount> ownedFloors{true, false, false, false, false, false};
    std::array<HomeObjectPlacement, kHomePlacementCount> homePlacements{GetDefaultHomePlacements()};
    int homeGridWidth{kHomeGridTiles};
    int homeGridDepth{kHomeGridTiles};
    bool homeIsOpenArea{false};
    std::array<std::array<TileFloorKind, kMaxHomeGridTiles>, kMaxHomeGridTiles> homeTileFloors{};
    std::array<std::array<HomeWallSegment, kMaxHomeGridTiles>, kHomeWallEdgeLines> homeWallsU{};
    std::array<std::array<HomeWallSegment, kMaxHomeGridTiles>, kHomeWallEdgeLines> homeWallsV{};
    bool hasCustomConstruction{false};
    DemandLevel currentDemandLevel{DemandLevel::Low};
    KpiMetrics dailyKpi{};
    KpiMetrics weeklyKpi{};
    std::vector<SupportTicket> activeTickets;
    std::vector<SupportTicket> archivedTickets;
    int selectedTicketIndex{0};
    int nextTicketId{1};
    float shiftRemainingSeconds{kShiftDurationSeconds};
    float spawnCountdownSeconds{kInitialSpawnDelaySeconds};
    float demandChangeTimerSeconds{kDemandChangeIntervalSeconds};
    int score{0};
    int comboCount{0};
    int resolvedCount{0};
    int failedCount{0};
    int csatPercent{100};
};

// EN: File-based independent save slot manager and snapshot serializer
// ES: Gestor de ranuras de guardado independientes en archivo y serializador de snapshots
class SaveSystem {
public:
    [[nodiscard]] static std::string BuildSlotFilePath(
        int slotIndex, std::string_view saveDirectory = "saves");

    [[nodiscard]] static bool WriteSnapshotToSlot(
        int slotIndex, const GameSnapshot& snapshot, std::string_view saveDirectory = "saves");

    [[nodiscard]] static bool ReadSnapshotFromSlot(
        int slotIndex, GameSnapshot& outSnapshot,
        std::string_view saveDirectory = "saves", bool summaryOnly = false);

    [[nodiscard]] static bool DeleteSlotFile(
        int slotIndex, std::string_view saveDirectory = "saves");

    [[nodiscard]] static std::array<SaveSlotSummary, kMaxSaveSlots> ListAllSlots(
        std::string_view saveDirectory = "saves");

    [[nodiscard]] static std::string FormatCurrentTimestamp();

    [[nodiscard]] static std::string SerializeSnapshot(const GameSnapshot& snapshot);

    [[nodiscard]] static bool DeserializeSnapshot(
        std::string_view serializedData, GameSnapshot& outSnapshot, bool summaryOnly = false);
};

} // namespace PixelDesk
