#include "SaveSystem.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace PixelDesk {

namespace {

// EN: Escape newlines and backslashes so every field fits on a single line safely
// ES: Escapa saltos de línea y barras invertidas para guardar cada campo en una sola línea
[[nodiscard]] std::string EscapeFieldText(const std::string_view rawText) {
    std::string escapedText;
    escapedText.reserve(rawText.size());
    for (const char character : rawText) {
        if (character == '\\') {
            escapedText.append("\\\\");
        } else if (character == '\n') {
            escapedText.append("\\n");
        } else if (character == '\r') {
            escapedText.append("\\r");
        } else {
            escapedText.push_back(character);
        }
    }
    return escapedText;
}

// EN: Unescape field text restored from a snapshot line
// ES: Desescapa el texto de campo restaurado desde una línea de snapshot
[[nodiscard]] std::string UnescapeFieldText(const std::string_view escapedText) {
    std::string plainText;
    plainText.reserve(escapedText.size());
    for (std::size_t charIndex = 0; charIndex < escapedText.size(); ++charIndex) {
        const char currentChar = escapedText[charIndex];
        if (currentChar == '\\' && (charIndex + 1) < escapedText.size()) {
            const char nextChar = escapedText[charIndex + 1];
            if (nextChar == 'n') {
                plainText.push_back('\n');
                ++charIndex;
                continue;
            }
            if (nextChar == 'r') {
                plainText.push_back('\r');
                ++charIndex;
                continue;
            }
            if (nextChar == '\\') {
                plainText.push_back('\\');
                ++charIndex;
                continue;
            }
        }
        plainText.push_back(currentChar);
    }
    return plainText;
}

[[nodiscard]] int ParseIntSafe(const std::string_view textValue, const int fallbackValue) noexcept {
    int parsedInt = fallbackValue;
    const auto result = std::from_chars(textValue.data(), textValue.data() + textValue.size(), parsedInt);
    return (result.ec == std::errc{}) ? parsedInt : fallbackValue;
}

[[nodiscard]] float ParseFloatSafe(const std::string_view textValue, const float fallbackValue) noexcept {
    try {
        return std::stof(std::string(textValue));
    } catch (...) {
        return fallbackValue;
    }
}

void AppendTicketLines(std::ostringstream& outputStream,
                       const std::string_view prefixTag,
                       const std::vector<SupportTicket>& ticketList) {
    outputStream << prefixTag << "_COUNT=" << ticketList.size() << "\n";
    for (std::size_t ticketIndex = 0; ticketIndex < ticketList.size(); ++ticketIndex) {
        const SupportTicket& ticket = ticketList[ticketIndex];
        const std::string baseKey = std::string(prefixTag) + "_" + std::to_string(ticketIndex);
        outputStream << baseKey << "_ID=" << ticket.ticketId << "\n";
        outputStream << baseKey << "_ORDER=" << EscapeFieldText(ticket.orderCode) << "\n";
        outputStream << baseKey << "_CALLER=" << EscapeFieldText(ticket.callerName) << "\n";
        outputStream << baseKey << "_ROLE=" << EscapeFieldText(ticket.callerRole) << "\n";
        outputStream << baseKey << "_CAT=" << EscapeFieldText(ticket.verticalCategory) << "\n";
        outputStream << baseKey << "_UNIT=" << EscapeFieldText(ticket.unitIdentifier) << "\n";
        outputStream << baseKey << "_STATUS_LBL=" << EscapeFieldText(ticket.statusLabel) << "\n";
        outputStream << baseKey << "_EVENT=" << EscapeFieldText(ticket.eventLabel) << "\n";
        outputStream << baseKey << "_TAG1=" << EscapeFieldText(ticket.primaryTag) << "\n";
        outputStream << baseKey << "_TAG2=" << EscapeFieldText(ticket.secondaryTag) << "\n";
        outputStream << baseKey << "_LOC=" << EscapeFieldText(ticket.locationName) << "\n";
        outputStream << baseKey << "_PAY=" << EscapeFieldText(ticket.paymentOrSeverity) << "\n";
        outputStream << baseKey << "_DETAIL=" << EscapeFieldText(ticket.detailSummary) << "\n";
        outputStream << baseKey << "_UX=" << ticket.unitGridX << "\n";
        outputStream << baseKey << "_UY=" << ticket.unitGridY << "\n";
        outputStream << baseKey << "_TX=" << ticket.targetGridX << "\n";
        outputStream << baseKey << "_TY=" << ticket.targetGridY << "\n";
        outputStream << baseKey << "_DESYNC=" << (ticket.gpsDesynced ? 1 : 0) << "\n";
        outputStream << baseKey << "_REVEAL=" << (ticket.infoRevealed ? 1 : 0) << "\n";
        outputStream << baseKey << "_GREET=" << (ticket.greetedCaller ? 1 : 0) << "\n";
        outputStream << baseKey << "_REQ=" << static_cast<int>(ticket.requiredAction) << "\n";
        outputStream << baseKey << "_APP=" << static_cast<int>(ticket.appliedAction) << "\n";
        outputStream << baseKey << "_HASAPP=" << (ticket.hasAppliedAction ? 1 : 0) << "\n";
        outputStream << baseKey << "_TSTAT=" << static_cast<int>(ticket.status) << "\n";
        outputStream << baseKey << "_SLATOT=" << ticket.slaTotalSeconds << "\n";
        outputStream << baseKey << "_SLAREM=" << ticket.slaRemainingSeconds << "\n";
        outputStream << baseKey << "_WAIT=" << ticket.waitElapsedSeconds << "\n";
        outputStream << baseKey << "_FIRSTRESP=" << (ticket.hasFirstResponse ? 1 : 0) << "\n";
        outputStream << baseKey << "_FIRSTSEC=" << ticket.firstResponseSeconds << "\n";
        outputStream << baseKey << "_AVATAR=" << ticket.avatarVariant << "\n";
        outputStream << baseKey << "_MSGS=" << ticket.messages.size() << "\n";
        for (std::size_t msgIndex = 0; msgIndex < ticket.messages.size(); ++msgIndex) {
            const ChatMessage& chatMsg = ticket.messages[msgIndex];
            const std::string msgKey = baseKey + "_MSG_" + std::to_string(msgIndex);
            outputStream << msgKey << "_SND=" << static_cast<int>(chatMsg.sender) << "\n";
            outputStream << msgKey << "_AUTH=" << EscapeFieldText(chatMsg.senderName) << "\n";
            outputStream << msgKey << "_BODY=" << EscapeFieldText(chatMsg.bodyText) << "\n";
            outputStream << msgKey << "_TIME=" << EscapeFieldText(chatMsg.timestampText) << "\n";
        }
        outputStream << baseKey << "_LOGS=" << ticket.activityLog.size() << "\n";
        for (std::size_t logIndex = 0; logIndex < ticket.activityLog.size(); ++logIndex) {
            outputStream << baseKey << "_LOG_" << logIndex << "="
                         << EscapeFieldText(ticket.activityLog[logIndex]) << "\n";
        }
    }
}

void ParseTicketField(const std::string_view keyName,
                      const std::string_view rawValue,
                      const std::string_view prefixTag,
                      std::vector<SupportTicket>& ticketList) {
    if (keyName == std::string(prefixTag) + "_COUNT") {
        const std::size_t targetCount = static_cast<std::size_t>(std::max(0, ParseIntSafe(rawValue, 0)));
        ticketList.resize(std::min<std::size_t>(targetCount, 64U));
        return;
    }

    const std::string fullPrefix = std::string(prefixTag) + "_";
    if (!keyName.starts_with(fullPrefix)) {
        return;
    }

    const std::string_view afterPrefix = keyName.substr(fullPrefix.size());
    const std::size_t sepPos = afterPrefix.find('_');
    if (sepPos == std::string_view::npos) {
        return;
    }

    const int parsedIdx = ParseIntSafe(afterPrefix.substr(0, sepPos), -1);
    if (parsedIdx < 0 || static_cast<std::size_t>(parsedIdx) >= ticketList.size()) {
        return;
    }

    SupportTicket& ticket = ticketList[static_cast<std::size_t>(parsedIdx)];
    const std::string_view fieldTag = afterPrefix.substr(sepPos + 1);

    if (fieldTag == "ID") ticket.ticketId = ParseIntSafe(rawValue, 0);
    else if (fieldTag == "ORDER") ticket.orderCode = UnescapeFieldText(rawValue);
    else if (fieldTag == "CALLER") ticket.callerName = UnescapeFieldText(rawValue);
    else if (fieldTag == "ROLE") ticket.callerRole = UnescapeFieldText(rawValue);
    else if (fieldTag == "CAT") ticket.verticalCategory = UnescapeFieldText(rawValue);
    else if (fieldTag == "UNIT") ticket.unitIdentifier = UnescapeFieldText(rawValue);
    else if (fieldTag == "STATUS_LBL") ticket.statusLabel = UnescapeFieldText(rawValue);
    else if (fieldTag == "EVENT") ticket.eventLabel = UnescapeFieldText(rawValue);
    else if (fieldTag == "TAG1") ticket.primaryTag = UnescapeFieldText(rawValue);
    else if (fieldTag == "TAG2") ticket.secondaryTag = UnescapeFieldText(rawValue);
    else if (fieldTag == "LOC") ticket.locationName = UnescapeFieldText(rawValue);
    else if (fieldTag == "PAY") ticket.paymentOrSeverity = UnescapeFieldText(rawValue);
    else if (fieldTag == "DETAIL") ticket.detailSummary = UnescapeFieldText(rawValue);
    else if (fieldTag == "UX") ticket.unitGridX = ParseIntSafe(rawValue, 20);
    else if (fieldTag == "UY") ticket.unitGridY = ParseIntSafe(rawValue, 70);
    else if (fieldTag == "TX") ticket.targetGridX = ParseIntSafe(rawValue, 75);
    else if (fieldTag == "TY") ticket.targetGridY = ParseIntSafe(rawValue, 25);
    else if (fieldTag == "DESYNC") ticket.gpsDesynced = (ParseIntSafe(rawValue, 0) != 0);
    else if (fieldTag == "REVEAL") ticket.infoRevealed = (ParseIntSafe(rawValue, 0) != 0);
    else if (fieldTag == "GREET") ticket.greetedCaller = (ParseIntSafe(rawValue, 0) != 0);
    else if (fieldTag == "REQ") ticket.requiredAction = static_cast<SupportActionKind>(ParseIntSafe(rawValue, 0));
    else if (fieldTag == "APP") ticket.appliedAction = static_cast<SupportActionKind>(ParseIntSafe(rawValue, 4));
    else if (fieldTag == "HASAPP") ticket.hasAppliedAction = (ParseIntSafe(rawValue, 0) != 0);
    else if (fieldTag == "TSTAT") ticket.status = static_cast<TicketStatus>(ParseIntSafe(rawValue, 0));
    else if (fieldTag == "SLATOT") ticket.slaTotalSeconds = ParseFloatSafe(rawValue, 45.0F);
    else if (fieldTag == "SLAREM") ticket.slaRemainingSeconds = ParseFloatSafe(rawValue, 45.0F);
    else if (fieldTag == "WAIT") ticket.waitElapsedSeconds = ParseFloatSafe(rawValue, 0.0F);
    else if (fieldTag == "FIRSTRESP") ticket.hasFirstResponse = (ParseIntSafe(rawValue, 0) != 0);
    else if (fieldTag == "FIRSTSEC") ticket.firstResponseSeconds = ParseFloatSafe(rawValue, 0.0F);
    else if (fieldTag == "AVATAR") ticket.avatarVariant = ParseIntSafe(rawValue, 0);
    else if (fieldTag == "MSGS") {
        const std::size_t msgCount = static_cast<std::size_t>(std::max(0, ParseIntSafe(rawValue, 0)));
        ticket.messages.resize(std::min<std::size_t>(msgCount, 128U));
    } else if (fieldTag.starts_with("MSG_")) {
        const std::string_view msgTail = fieldTag.substr(4);
        const std::size_t msgSep = msgTail.find('_');
        if (msgSep == std::string_view::npos) return;
        const int msgIdx = ParseIntSafe(msgTail.substr(0, msgSep), -1);
        if (msgIdx < 0 || static_cast<std::size_t>(msgIdx) >= ticket.messages.size()) return;
        ChatMessage& chatMsg = ticket.messages[static_cast<std::size_t>(msgIdx)];
        const std::string_view msgProp = msgTail.substr(msgSep + 1);
        if (msgProp == "SND") chatMsg.sender = static_cast<MessageSender>(ParseIntSafe(rawValue, 0));
        else if (msgProp == "AUTH") chatMsg.senderName = UnescapeFieldText(rawValue);
        else if (msgProp == "BODY") chatMsg.bodyText = UnescapeFieldText(rawValue);
        else if (msgProp == "TIME") chatMsg.timestampText = UnescapeFieldText(rawValue);
    } else if (fieldTag == "LOGS") {
        const std::size_t logCount = static_cast<std::size_t>(std::max(0, ParseIntSafe(rawValue, 0)));
        ticket.activityLog.resize(std::min<std::size_t>(logCount, 128U));
    } else if (fieldTag.starts_with("LOG_")) {
        const int logIdx = ParseIntSafe(fieldTag.substr(4), -1);
        if (logIdx >= 0 && static_cast<std::size_t>(logIdx) < ticket.activityLog.size()) {
            ticket.activityLog[static_cast<std::size_t>(logIdx)] = UnescapeFieldText(rawValue);
        }
    }
}

[[nodiscard]] char EncodeBase36Digit(const int rawValue) noexcept {
    const int clamped = std::clamp(rawValue, 0, 35);
    return static_cast<char>(clamped < 10 ? ('0' + clamped) : ('A' + (clamped - 10)));
}

[[nodiscard]] int DecodeBase36Digit(const char rawCh) noexcept {
    if (rawCh >= '0' && rawCh <= '9') {
        return rawCh - '0';
    }
    if (rawCh >= 'A' && rawCh <= 'Z') {
        return 10 + (rawCh - 'A');
    }
    return 0;
}

} // namespace

std::string SaveSystem::BuildSlotFilePath(const int slotIndex, const std::string_view saveDirectory) {
    const int clampedSlot = std::clamp(slotIndex, 0, kMaxSaveSlots - 1);
    return std::string(saveDirectory) + "/slot_" + std::to_string(clampedSlot + 1) + ".save";
}

std::string SaveSystem::FormatCurrentTimestamp() {
    const auto currentNow = std::chrono::system_clock::now();
    const std::time_t rawTime = std::chrono::system_clock::to_time_t(currentNow);
    std::tm localTime{};
#if defined(_WIN32)
    localtime_s(&localTime, &rawTime);
#else
    localtime_r(&rawTime, &localTime);
#endif
    char timeBuffer[32]{};
    if (std::strftime(timeBuffer, sizeof(timeBuffer), "%Y-%m-%d %H:%M", &localTime) > 0) {
        return std::string(timeBuffer);
    }
    return "2026-01-01 00:00";
}

std::string SaveSystem::SerializeSnapshot(const GameSnapshot& snapshot) {
    std::ostringstream outStream;
    outStream << "VERSION=" << snapshot.snapshotVersion << "\n";
    outStream << "SAVE_NAME=" << EscapeFieldText(snapshot.saveName) << "\n";
    outStream << "TIMESTAMP=" << EscapeFieldText(snapshot.savedTimestamp) << "\n";
    outStream << "SCREEN=" << static_cast<int>(snapshot.resumeScreenState) << "\n";
    outStream << "VERTICAL=" << static_cast<int>(snapshot.activeVertical) << "\n";
    outStream << "INSPECTOR=" << static_cast<int>(snapshot.activeInspectorTab) << "\n";
    outStream << "STORY_MODE=" << (snapshot.isStoryModeActive ? 1 : 0) << "\n";
    outStream << "STORY_CHAR=" << static_cast<int>(snapshot.activeStoryCharacter) << "\n";
    outStream << "FREE_NAME=" << EscapeFieldText(snapshot.freeSettings.agentName) << "\n";
    outStream << "FREE_AVATAR=" << snapshot.freeSettings.avatarVariant << "\n";
    outStream << "FREE_VERT=" << static_cast<int>(snapshot.freeSettings.vertical) << "\n";
    outStream << "FREE_DEMAND=" << snapshot.freeSettings.demandMode << "\n";
    outStream << "FREE_MAX_TKT=" << snapshot.freeSettings.maxConcurrentChats << "\n";
    outStream << "FREE_SHIFT_MIN=" << snapshot.freeSettings.shiftMinutes << "\n";
    outStream << "FREE_SLA_MIN=" << snapshot.freeSettings.ticketSlaMinutes << "\n";
    outStream << "FREE_DAYS=" << snapshot.freeSettings.workDays << "\n";
    outStream << "AGENT_NAME=" << EscapeFieldText(snapshot.activeAgentName) << "\n";
    outStream << "LOG_USER=" << EscapeFieldText(snapshot.expectedUsername) << "\n";
    outStream << "LOG_PIN=" << EscapeFieldText(snapshot.expectedPin) << "\n";
    outStream << "PENDING_SHIFT=" << (snapshot.pendingWorkShift ? 1 : 0) << "\n";
    outStream << "CLOCKED_IN=" << (snapshot.isClockedInToday ? 1 : 0) << "\n";
    outStream << "WORK_DAYS=" << snapshot.activeWorkDays << "\n";
    outStream << "MAX_CONCURRENT=" << snapshot.activeMaxConcurrentTickets << "\n";
    outStream << "SHIFT_DUR=" << snapshot.activeShiftDurationSeconds << "\n";
    outStream << "TICKET_SLA=" << snapshot.activeTicketSlaSeconds << "\n";
    outStream << "DYN_DEMAND=" << (snapshot.dynamicDemandEnabled ? 1 : 0) << "\n";
    outStream << "DAY_INDEX=" << snapshot.currentDayIndex << "\n";
    outStream << "WEEK_INDEX=" << snapshot.currentWeekIndex << "\n";
    outStream << "INGAME_MINUTES=" << snapshot.inGameMinutesOfDay << "\n";
    outStream << "WEEKLY_SCORE=" << snapshot.weeklyScore << "\n";
    outStream << "MONEY=" << snapshot.playerMoney << "\n";
    outStream << "EQUIPPED_FLOOR=" << static_cast<int>(snapshot.equippedFloor) << "\n";

    for (std::size_t itemIdx = 0; itemIdx < kHomeItemCount; ++itemIdx) {
        outStream << "HOME_ITEM_" << itemIdx << "=" << (snapshot.ownedHomeItems[itemIdx] ? 1 : 0) << "\n";
    }
    for (std::size_t floorIdx = 0; floorIdx < kFloorStyleCount; ++floorIdx) {
        outStream << "OWNED_FLOOR_" << floorIdx << "=" << (snapshot.ownedFloors[floorIdx] ? 1 : 0) << "\n";
    }
    for (std::size_t posIdx = 0; posIdx < kHomePlacementCount; ++posIdx) {
        outStream << "HOME_POS_" << posIdx << "_U=" << snapshot.homePlacements[posIdx].tileU << "\n";
        outStream << "HOME_POS_" << posIdx << "_V=" << snapshot.homePlacements[posIdx].tileV << "\n";
        outStream << "HOME_POS_" << posIdx << "_R=" << snapshot.homePlacements[posIdx].rotationStep << "\n";
        outStream << "HOME_POS_" << posIdx << "_L=" << snapshot.homePlacements[posIdx].layerOffset << "\n";
    }
    outStream << "HOME_CUSTOM_BUILD=" << (snapshot.hasCustomConstruction ? 1 : 0) << "\n";
    outStream << "HOME_GRID_WIDTH=" << snapshot.homeGridWidth << "\n";
    outStream << "HOME_GRID_DEPTH=" << snapshot.homeGridDepth << "\n";
    outStream << "HOME_OPEN_AREA=" << (snapshot.homeIsOpenArea ? 1 : 0) << "\n";
    outStream << "HOME_TILE_FLOORS=";
    for (int tileV = 0; tileV < kMaxHomeGridTiles; ++tileV) {
        for (int tileU = 0; tileU < kMaxHomeGridTiles; ++tileU) {
            const int floorVal = static_cast<int>(
                snapshot.homeTileFloors[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)]);
            outStream << EncodeBase36Digit(floorVal);
        }
    }
    outStream << "\n";
    auto writeWallRow = [&](const char* fieldKey, const char* colKey,
                            const std::array<std::array<HomeWallSegment, kMaxHomeGridTiles>, kHomeWallEdgeLines>& wallGrid) {
        outStream << fieldKey << "=";
        for (int edgeIdx = 0; edgeIdx < kHomeWallEdgeLines; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < kMaxHomeGridTiles; ++spanIdx) {
                const HomeWallSegment& seg =
                    wallGrid[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                outStream << EncodeBase36Digit(static_cast<int>(seg.kind))
                          << EncodeBase36Digit(static_cast<int>(seg.wallpaper));
            }
        }
        outStream << "\n";
        outStream << colKey << "=";
        for (int edgeIdx = 0; edgeIdx < kHomeWallEdgeLines; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < kMaxHomeGridTiles; ++spanIdx) {
                const HomeWallSegment& seg =
                    wallGrid[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                outStream << (seg.hasColumn ? '1' : '0');
            }
        }
        outStream << "\n";
    };
    writeWallRow("HOME_WALLS_U", "HOME_WALL_COLS_U", snapshot.homeWallsU);
    writeWallRow("HOME_WALLS_V", "HOME_WALL_COLS_V", snapshot.homeWallsV);

    outStream << "DEMAND=" << static_cast<int>(snapshot.currentDemandLevel) << "\n";
    outStream << "DKPI_RES=" << snapshot.dailyKpi.resolvedCount << "\n";
    outStream << "DKPI_FAIL=" << snapshot.dailyKpi.failedCount << "\n";
    outStream << "DKPI_HOLD=" << snapshot.dailyKpi.totalHandleSeconds << "\n";
    outStream << "DKPI_TALK=" << snapshot.dailyKpi.totalTalkResponseSeconds << "\n";
    outStream << "DKPI_TALK_N=" << snapshot.dailyKpi.talkResponseCount << "\n";
    outStream << "DKPI_WUT=" << snapshot.dailyKpi.totalWrapUpSeconds << "\n";
    outStream << "DKPI_ASAT=" << snapshot.dailyKpi.asatSum << "\n";
    outStream << "DKPI_ASAT_N=" << snapshot.dailyKpi.asatSamples << "\n";

    outStream << "WKPI_RES=" << snapshot.weeklyKpi.resolvedCount << "\n";
    outStream << "WKPI_FAIL=" << snapshot.weeklyKpi.failedCount << "\n";
    outStream << "WKPI_HOLD=" << snapshot.weeklyKpi.totalHandleSeconds << "\n";
    outStream << "WKPI_TALK=" << snapshot.weeklyKpi.totalTalkResponseSeconds << "\n";
    outStream << "WKPI_TALK_N=" << snapshot.weeklyKpi.talkResponseCount << "\n";
    outStream << "WKPI_WUT=" << snapshot.weeklyKpi.totalWrapUpSeconds << "\n";
    outStream << "WKPI_ASAT=" << snapshot.weeklyKpi.asatSum << "\n";
    outStream << "WKPI_ASAT_N=" << snapshot.weeklyKpi.asatSamples << "\n";

    outStream << "SELECTED_TKT=" << snapshot.selectedTicketIndex << "\n";
    outStream << "NEXT_TKT_ID=" << snapshot.nextTicketId << "\n";
    outStream << "SHIFT_REM=" << snapshot.shiftRemainingSeconds << "\n";
    outStream << "SPAWN_CD=" << snapshot.spawnCountdownSeconds << "\n";
    outStream << "DEMAND_TMR=" << snapshot.demandChangeTimerSeconds << "\n";
    outStream << "SCORE=" << snapshot.score << "\n";
    outStream << "COMBO=" << snapshot.comboCount << "\n";
    outStream << "RESOLVED=" << snapshot.resolvedCount << "\n";
    outStream << "FAILED=" << snapshot.failedCount << "\n";
    outStream << "CSAT=" << snapshot.csatPercent << "\n";

    AppendTicketLines(outStream, "ATKT", snapshot.activeTickets);
    AppendTicketLines(outStream, "ARCH", snapshot.archivedTickets);

    return outStream.str();
}

bool SaveSystem::DeserializeSnapshot(const std::string_view serializedData,
                                     GameSnapshot& outSnapshot,
                                     const bool summaryOnly) {
    if (serializedData.empty()) {
        return false;
    }

    GameSnapshot parsedSnapshot{};
    bool foundVersion = false;
    bool foundAgentName = false;

    std::size_t lineStart = 0;
    while (lineStart < serializedData.size()) {
        std::size_t lineEnd = serializedData.find('\n', lineStart);
        if (lineEnd == std::string_view::npos) {
            lineEnd = serializedData.size();
        }
        std::string_view lineView = serializedData.substr(lineStart, lineEnd - lineStart);
        if (!lineView.empty() && lineView.back() == '\r') {
            lineView.remove_suffix(1);
        }
        lineStart = lineEnd + 1;

        const std::size_t eqPos = lineView.find('=');
        if (eqPos == std::string_view::npos) {
            continue;
        }
        const std::string_view keyName = lineView.substr(0, eqPos);
        const std::string_view rawValue = lineView.substr(eqPos + 1);

        if (keyName == "VERSION") {
            parsedSnapshot.snapshotVersion = ParseIntSafe(rawValue, 0);
            if (parsedSnapshot.snapshotVersion <= 0 ||
                parsedSnapshot.snapshotVersion > kSnapshotFormatVersion) {
                return false;
            }
            foundVersion = true;
        } else if (keyName == "SAVE_NAME") parsedSnapshot.saveName = UnescapeFieldText(rawValue);
        else if (keyName == "TIMESTAMP") parsedSnapshot.savedTimestamp = UnescapeFieldText(rawValue);
        else if (keyName == "SCREEN") parsedSnapshot.resumeScreenState = static_cast<GameScreenState>(ParseIntSafe(rawValue, 7));
        else if (keyName == "VERTICAL") parsedSnapshot.activeVertical = static_cast<ServiceVertical>(ParseIntSafe(rawValue, 0));
        else if (keyName == "INSPECTOR") parsedSnapshot.activeInspectorTab = static_cast<InspectorTab>(ParseIntSafe(rawValue, 0));
        else if (keyName == "STORY_MODE") parsedSnapshot.isStoryModeActive = (ParseIntSafe(rawValue, 0) != 0);
        else if (keyName == "STORY_CHAR") parsedSnapshot.activeStoryCharacter = static_cast<StoryCharacter>(ParseIntSafe(rawValue, 0));
        else if (keyName == "FREE_NAME") parsedSnapshot.freeSettings.agentName = UnescapeFieldText(rawValue);
        else if (keyName == "FREE_AVATAR") parsedSnapshot.freeSettings.avatarVariant = ParseIntSafe(rawValue, 0);
        else if (keyName == "FREE_VERT") parsedSnapshot.freeSettings.vertical = static_cast<ServiceVertical>(ParseIntSafe(rawValue, 0));
        else if (keyName == "FREE_DEMAND") parsedSnapshot.freeSettings.demandMode = ParseIntSafe(rawValue, 4);
        else if (keyName == "FREE_MAX_TKT") parsedSnapshot.freeSettings.maxConcurrentChats = ParseIntSafe(rawValue, 3);
        else if (keyName == "FREE_SHIFT_MIN") parsedSnapshot.freeSettings.shiftMinutes = ParseIntSafe(rawValue, 3);
        else if (keyName == "FREE_SLA_MIN") parsedSnapshot.freeSettings.ticketSlaMinutes = ParseIntSafe(rawValue, 3);
        else if (keyName == "FREE_DAYS") parsedSnapshot.freeSettings.workDays = ParseIntSafe(rawValue, 5);
        else if (keyName == "AGENT_NAME") {
            parsedSnapshot.activeAgentName = UnescapeFieldText(rawValue);
            foundAgentName = true;
        }
        else if (keyName == "LOG_USER") parsedSnapshot.expectedUsername = UnescapeFieldText(rawValue);
        else if (keyName == "LOG_PIN") parsedSnapshot.expectedPin = UnescapeFieldText(rawValue);
        else if (keyName == "PENDING_SHIFT") parsedSnapshot.pendingWorkShift = (ParseIntSafe(rawValue, 0) != 0);
        else if (keyName == "CLOCKED_IN") parsedSnapshot.isClockedInToday = (ParseIntSafe(rawValue, 0) != 0);
        else if (keyName == "WORK_DAYS") parsedSnapshot.activeWorkDays = std::max(1, ParseIntSafe(rawValue, 5));
        else if (keyName == "MAX_CONCURRENT") parsedSnapshot.activeMaxConcurrentTickets = std::max(1, ParseIntSafe(rawValue, 5));
        else if (keyName == "SHIFT_DUR") parsedSnapshot.activeShiftDurationSeconds = ParseFloatSafe(rawValue, 90.0F);
        else if (keyName == "TICKET_SLA") parsedSnapshot.activeTicketSlaSeconds = ParseFloatSafe(rawValue, 45.0F);
        else if (keyName == "DYN_DEMAND") parsedSnapshot.dynamicDemandEnabled = (ParseIntSafe(rawValue, 1) != 0);
        else if (keyName == "DAY_INDEX") parsedSnapshot.currentDayIndex = std::max(1, ParseIntSafe(rawValue, 1));
        else if (keyName == "WEEK_INDEX") parsedSnapshot.currentWeekIndex = std::max(0, ParseIntSafe(rawValue, 0));
        else if (keyName == "INGAME_MINUTES") parsedSnapshot.inGameMinutesOfDay = std::clamp(ParseFloatSafe(rawValue, kDefaultDayStartMinutes), 0.0F, kInGameMinutesPerDay - 0.01F);
        else if (keyName == "WEEKLY_SCORE") parsedSnapshot.weeklyScore = ParseIntSafe(rawValue, 0);
        else if (keyName == "MONEY") parsedSnapshot.playerMoney = ParseIntSafe(rawValue, 150);
        else if (keyName == "EQUIPPED_FLOOR") parsedSnapshot.equippedFloor = static_cast<FloorStyleKind>(ParseIntSafe(rawValue, 0));
        else if (keyName.starts_with("HOME_ITEM_")) {
            const int itemIdx = ParseIntSafe(keyName.substr(10), -1);
            if (itemIdx >= 0 && static_cast<std::size_t>(itemIdx) < kHomeItemCount) {
                parsedSnapshot.ownedHomeItems[static_cast<std::size_t>(itemIdx)] = (ParseIntSafe(rawValue, 0) != 0);
            }
        } else if (keyName.starts_with("OWNED_FLOOR_")) {
            const int floorIdx = ParseIntSafe(keyName.substr(12), -1);
            if (floorIdx >= 0 && static_cast<std::size_t>(floorIdx) < kFloorStyleCount) {
                parsedSnapshot.ownedFloors[static_cast<std::size_t>(floorIdx)] = (ParseIntSafe(rawValue, 0) != 0);
            }
        } else if (keyName.starts_with("HOME_POS_")) {
            const std::string_view tail = keyName.substr(9);
            const std::size_t sep = tail.find('_');
            if (sep != std::string_view::npos) {
                const int posIdx = ParseIntSafe(tail.substr(0, sep), -1);
                if (posIdx >= 0 && static_cast<std::size_t>(posIdx) < kHomePlacementCount) {
                    const std::string_view axis = tail.substr(sep + 1);
                    if (axis == "U") {
                        parsedSnapshot.homePlacements[static_cast<std::size_t>(posIdx)].tileU =
                            std::clamp(ParseIntSafe(rawValue, 0), 0, kMaxHomeGridTiles - 1);
                    } else if (axis == "V") {
                        parsedSnapshot.homePlacements[static_cast<std::size_t>(posIdx)].tileV =
                            std::clamp(ParseIntSafe(rawValue, 0), 0, kMaxHomeGridTiles - 1);
                    } else if (axis == "R") {
                        parsedSnapshot.homePlacements[static_cast<std::size_t>(posIdx)].rotationStep =
                            std::clamp(ParseIntSafe(rawValue, 0), 0, 3);
                    } else if (axis == "L") {
                        parsedSnapshot.homePlacements[static_cast<std::size_t>(posIdx)].layerOffset =
                            std::clamp(ParseIntSafe(rawValue, 0), -4, 4);
                    }
                }
            }
        } else if (keyName == "HOME_CUSTOM_BUILD") {
            parsedSnapshot.hasCustomConstruction = (ParseIntSafe(rawValue, 0) != 0);
        } else if (keyName == "HOME_GRID_WIDTH") {
            parsedSnapshot.homeGridWidth = std::clamp(ParseIntSafe(rawValue, kHomeGridTiles),
                                                      kMinHomeGridTiles, kMaxHomeGridTiles);
        } else if (keyName == "HOME_GRID_DEPTH") {
            parsedSnapshot.homeGridDepth = std::clamp(ParseIntSafe(rawValue, kHomeGridTiles),
                                                      kMinHomeGridTiles, kMaxHomeGridTiles);
        } else if (keyName == "HOME_OPEN_AREA") {
            parsedSnapshot.homeIsOpenArea = (ParseIntSafe(rawValue, 0) != 0);
        } else if (keyName == "HOME_TILE_FLOORS") {
            if (summaryOnly) {
                continue;
            }
            const int savedGridSpan = (rawValue.size() == 81U) ? 9 : kMaxHomeGridTiles;
            int charCursor = 0;
            for (int tileV = 0; tileV < savedGridSpan; ++tileV) {
                for (int tileU = 0; tileU < savedGridSpan; ++tileU) {
                    if (charCursor < static_cast<int>(rawValue.size())) {
                        const int decodedVal = DecodeBase36Digit(rawValue[static_cast<std::size_t>(charCursor)]);
                        const int floorDigit = std::clamp(decodedVal, 0, static_cast<int>(kTileFloorKindCount) - 1);
                        parsedSnapshot.homeTileFloors[static_cast<std::size_t>(tileU)]
                                                     [static_cast<std::size_t>(tileV)] =
                            static_cast<TileFloorKind>(floorDigit);
                    }
                    ++charCursor;
                }
            }
        } else if (keyName == "HOME_WALLS_U" || keyName == "HOME_WALLS_V") {
            if (summaryOnly) {
                continue;
            }
            auto& targetGrid = (keyName == "HOME_WALLS_U") ? parsedSnapshot.homeWallsU : parsedSnapshot.homeWallsV;
            const int savedEdges = (rawValue.size() == 180U) ? 10 : kHomeWallEdgeLines;
            const int savedSpans = (rawValue.size() == 180U) ? 9 : kMaxHomeGridTiles;
            int charCursor = 0;
            for (int edgeIdx = 0; edgeIdx < savedEdges; ++edgeIdx) {
                for (int spanIdx = 0; spanIdx < savedSpans; ++spanIdx) {
                    if (charCursor + 1 < static_cast<int>(rawValue.size())) {
                        const int kindDigit = std::clamp(
                            DecodeBase36Digit(rawValue[static_cast<std::size_t>(charCursor)]),
                            0, static_cast<int>(kWallSegmentKindCount) - 1);
                        const int paperDigit = std::clamp(
                            DecodeBase36Digit(rawValue[static_cast<std::size_t>(charCursor + 1)]),
                            0, static_cast<int>(kWallpaperStyleCount) - 1);
                        HomeWallSegment& seg =
                            targetGrid[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                        seg.kind = static_cast<WallSegmentKind>(kindDigit);
                        seg.wallpaper = static_cast<WallpaperStyleKind>(paperDigit);
                    }
                    charCursor += 2;
                }
            }
        } else if (keyName == "HOME_WALL_COLS_U" || keyName == "HOME_WALL_COLS_V") {
            if (summaryOnly) {
                continue;
            }
            auto& targetGrid = (keyName == "HOME_WALL_COLS_U") ? parsedSnapshot.homeWallsU : parsedSnapshot.homeWallsV;
            int charCursor = 0;
            for (int edgeIdx = 0; edgeIdx < kHomeWallEdgeLines; ++edgeIdx) {
                for (int spanIdx = 0; spanIdx < kMaxHomeGridTiles; ++spanIdx) {
                    if (charCursor < static_cast<int>(rawValue.size())) {
                        targetGrid[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)].hasColumn =
                            (rawValue[static_cast<std::size_t>(charCursor)] == '1');
                    }
                    ++charCursor;
                }
            }
        } else if (keyName == "DEMAND") parsedSnapshot.currentDemandLevel = static_cast<DemandLevel>(ParseIntSafe(rawValue, 0));
        else if (keyName == "DKPI_RES") parsedSnapshot.dailyKpi.resolvedCount = ParseIntSafe(rawValue, 0);
        else if (keyName == "DKPI_FAIL") parsedSnapshot.dailyKpi.failedCount = ParseIntSafe(rawValue, 0);
        else if (keyName == "DKPI_HOLD") parsedSnapshot.dailyKpi.totalHandleSeconds = ParseFloatSafe(rawValue, 0.0F);
        else if (keyName == "DKPI_TALK") parsedSnapshot.dailyKpi.totalTalkResponseSeconds = ParseFloatSafe(rawValue, 0.0F);
        else if (keyName == "DKPI_TALK_N") parsedSnapshot.dailyKpi.talkResponseCount = ParseIntSafe(rawValue, 0);
        else if (keyName == "DKPI_WUT") parsedSnapshot.dailyKpi.totalWrapUpSeconds = ParseFloatSafe(rawValue, 0.0F);
        else if (keyName == "DKPI_ASAT") parsedSnapshot.dailyKpi.asatSum = ParseIntSafe(rawValue, 0);
        else if (keyName == "DKPI_ASAT_N") parsedSnapshot.dailyKpi.asatSamples = ParseIntSafe(rawValue, 0);
        else if (keyName == "WKPI_RES") parsedSnapshot.weeklyKpi.resolvedCount = ParseIntSafe(rawValue, 0);
        else if (keyName == "WKPI_FAIL") parsedSnapshot.weeklyKpi.failedCount = ParseIntSafe(rawValue, 0);
        else if (keyName == "WKPI_HOLD") parsedSnapshot.weeklyKpi.totalHandleSeconds = ParseFloatSafe(rawValue, 0.0F);
        else if (keyName == "WKPI_TALK") parsedSnapshot.weeklyKpi.totalTalkResponseSeconds = ParseFloatSafe(rawValue, 0.0F);
        else if (keyName == "WKPI_TALK_N") parsedSnapshot.weeklyKpi.talkResponseCount = ParseIntSafe(rawValue, 0);
        else if (keyName == "WKPI_WUT") parsedSnapshot.weeklyKpi.totalWrapUpSeconds = ParseFloatSafe(rawValue, 0.0F);
        else if (keyName == "WKPI_ASAT") parsedSnapshot.weeklyKpi.asatSum = ParseIntSafe(rawValue, 0);
        else if (keyName == "WKPI_ASAT_N") parsedSnapshot.weeklyKpi.asatSamples = ParseIntSafe(rawValue, 0);
        else if (keyName == "SELECTED_TKT") parsedSnapshot.selectedTicketIndex = ParseIntSafe(rawValue, 0);
        else if (keyName == "NEXT_TKT_ID") parsedSnapshot.nextTicketId = std::max(1, ParseIntSafe(rawValue, 1));
        else if (keyName == "SHIFT_REM") parsedSnapshot.shiftRemainingSeconds = ParseFloatSafe(rawValue, 90.0F);
        else if (keyName == "SPAWN_CD") parsedSnapshot.spawnCountdownSeconds = ParseFloatSafe(rawValue, 1.5F);
        else if (keyName == "DEMAND_TMR") parsedSnapshot.demandChangeTimerSeconds = ParseFloatSafe(rawValue, 15.0F);
        else if (keyName == "SCORE") parsedSnapshot.score = ParseIntSafe(rawValue, 0);
        else if (keyName == "COMBO") parsedSnapshot.comboCount = ParseIntSafe(rawValue, 0);
        else if (keyName == "RESOLVED") parsedSnapshot.resolvedCount = ParseIntSafe(rawValue, 0);
        else if (keyName == "FAILED") parsedSnapshot.failedCount = ParseIntSafe(rawValue, 0);
        else if (keyName == "CSAT") parsedSnapshot.csatPercent = std::clamp(ParseIntSafe(rawValue, 100), 0, 100);
        else if (keyName.starts_with("ATKT_")) {
            if (!summaryOnly) ParseTicketField(keyName, rawValue, "ATKT", parsedSnapshot.activeTickets);
        } else if (keyName.starts_with("ARCH_")) {
            if (!summaryOnly) ParseTicketField(keyName, rawValue, "ARCH", parsedSnapshot.archivedTickets);
        }
    }

    if (!foundVersion || !foundAgentName) {
        return false;
    }
    parsedSnapshot.ownedFloors[0] = true;
    outSnapshot = std::move(parsedSnapshot);
    return true;
}

bool SaveSystem::WriteSnapshotToSlot(const int slotIndex,
                                     const GameSnapshot& snapshot,
                                     const std::string_view saveDirectory) {
    if (slotIndex < 0 || slotIndex >= kMaxSaveSlots) {
        return false;
    }
    std::error_code fsError;
    std::filesystem::create_directories(std::filesystem::path(saveDirectory), fsError);
    if (fsError) {
        return false;
    }

    const std::string filePath = BuildSlotFilePath(slotIndex, saveDirectory);
    const std::filesystem::path targetPath(filePath);
    const std::filesystem::path tempPath(filePath + ".tmp");
    const std::filesystem::path backupPath(filePath + ".bak");
    std::ofstream outFile(tempPath, std::ios::binary | std::ios::trunc);
    if (!outFile.is_open()) {
        return false;
    }
    const std::string payloadText = SerializeSnapshot(snapshot);
    outFile.write(payloadText.data(), static_cast<std::streamsize>(payloadText.size()));
    outFile.flush();
    const bool writeOk = outFile.good();
    outFile.close();
    if (!writeOk) {
        std::filesystem::remove(tempPath, fsError);
        return false;
    }
    // EN: Atomically rotate previous save slot to .bak before promoting .tmp
    // ES: Rota atómicamente la partida previa a .bak antes de promover el archivo .tmp
    if (std::filesystem::exists(targetPath, fsError)) {
        std::filesystem::rename(targetPath, backupPath, fsError);
    }
    std::filesystem::rename(tempPath, targetPath, fsError);
    return !fsError;
}

bool SaveSystem::ReadSnapshotFromSlot(const int slotIndex,
                                      GameSnapshot& outSnapshot,
                                      const std::string_view saveDirectory,
                                      const bool summaryOnly) {
    if (slotIndex < 0 || slotIndex >= kMaxSaveSlots) {
        return false;
    }
    const std::string filePath = BuildSlotFilePath(slotIndex, saveDirectory);
    const std::string backupPath = filePath + ".bak";
    for (const std::string& candidatePath : {filePath, backupPath}) {
        std::ifstream inFile(candidatePath, std::ios::binary);
        if (!inFile.is_open()) {
            continue;
        }
        std::ostringstream bufferStream;
        bufferStream << inFile.rdbuf();
        if (DeserializeSnapshot(bufferStream.str(), outSnapshot, summaryOnly)) {
            return true;
        }
    }
    return false;
}

bool SaveSystem::DeleteSlotFile(const int slotIndex, const std::string_view saveDirectory) {
    if (slotIndex < 0 || slotIndex >= kMaxSaveSlots) {
        return false;
    }
    std::error_code fsError;
    const std::string filePath = BuildSlotFilePath(slotIndex, saveDirectory);
    const bool removedMain = std::filesystem::remove(std::filesystem::path(filePath), fsError);
    const bool removedBak = std::filesystem::remove(std::filesystem::path(filePath + ".bak"), fsError);
    return removedMain || removedBak;
}

std::array<SaveSlotSummary, kMaxSaveSlots> SaveSystem::ListAllSlots(
    const std::string_view saveDirectory) {
    std::array<SaveSlotSummary, kMaxSaveSlots> slotSummaries{};
    for (int slotIndex = 0; slotIndex < kMaxSaveSlots; ++slotIndex) {
        SaveSlotSummary& summary = slotSummaries[static_cast<std::size_t>(slotIndex)];
        summary.slotIndex = slotIndex;

        GameSnapshot snapshot{};
        if (ReadSnapshotFromSlot(slotIndex, snapshot, saveDirectory, true)) {
            summary.isOccupied = true;
            summary.saveName = snapshot.saveName;
            summary.savedTimestamp = snapshot.savedTimestamp;
            summary.isStoryMode = snapshot.isStoryModeActive;
            summary.storyCharacter = snapshot.activeStoryCharacter;
            summary.activeVertical = snapshot.activeVertical;
            summary.currentDayIndex = snapshot.currentDayIndex;
            summary.activeWorkDays = snapshot.activeWorkDays;
            summary.playerMoney = snapshot.playerMoney;
            summary.score = snapshot.score;
            summary.resolvedCount = snapshot.resolvedCount;
            summary.csatPercent = snapshot.csatPercent;
            summary.equippedFloor = snapshot.equippedFloor;
            summary.ownedFurnitureCount = static_cast<int>(
                std::ranges::count(snapshot.ownedHomeItems, true));
        }
    }
    return slotSummaries;
}

} // namespace PixelDesk
