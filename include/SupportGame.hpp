#pragma once

#include "CaseGenerator.hpp"
#include "CustomerAI.hpp"
#include "PhoneAudio.hpp"
#include "SaveSystem.hpp"
#include "Types.hpp"

#include <random>
#include <string>
#include <vector>

namespace PixelDesk {

// EN: Central game state machine for the 2D Pixel-Art Support Desk simulator
// ES: Máquina de estados central del simulador de soporte técnico 2D pixel art
class SupportGame {
public:
    explicit SupportGame(std::uint32_t randomSeed = 1337U);

    // EN: Start a fresh 5-day workweek for the chosen service vertical
    // ES: Inicia una semana laboral de 5 días para la vertical elegida
    void StartShift(ServiceVertical vertical);

    // EN: Advance from daily summary to the next workday (Days 2..5)
    // ES: Avanza desde el resumen diario al siguiente día laboral (Días 2..5)
    void AdvanceToNextDay();

    // EN: Advance shift clock, SLA timers, and ticket spawning by deltaSeconds
    // ES: Avanza el reloj del turno, temporizadores SLA y aparición de tickets
    void Update(float deltaSeconds);

    // EN: Select an active ticket from the left-hand chat queue
    // ES: Selecciona un ticket activo de la cola de chats izquierda
    void SelectTicketByIndex(int queueIndex);
    void SelectTicketOffset(int indexDelta);

    // EN: Switch active inspector tab (Ticket, Map, Profile, Activity)
    // ES: Cambia la pestaña activa del inspector (Ticket, Mapa, Perfil, Actividad)
    void SetInspectorTab(InspectorTab tab);

    // EN: Switch left sidebar navigation view (0=Metrics, 1=Chats, 2=Archive)
    // ES: Cambia la vista de navegación lateral (0=Métricas, 1=Chats, 2=Archivo)
    void SetNavTab(int navTabIndex);

    // EN: Send a quick-reply macro message to the currently selected ticket
    // ES: Envía un mensaje macro de respuesta rápida al ticket seleccionado
    void SendQuickReply(QuickReplyKind replyKind);

    // EN: Free-text chat input buffer & asynchronous CustomerAI dispatch
    // ES: Buffer de texto libre en chat y envío asíncrono a CustomerAI
    void AppendDraftCharacter(char typedChar);
    void BackspaceDraftCharacter();
    void SubmitDraftMessage();
    void SendFreeTextMessage(std::string_view messageText);

    // EN: Apply an operational support action (GPS fix, dispatch, refund, reject)
    // ES: Aplica una acción operativa de soporte (GPS, despacho, reembolso, rechazar)
    void ApplySupportAction(SupportActionKind actionKind);

    // EN: Close/finalize the currently selected ticket and evaluate resolution accuracy
    // ES: Cierra/finaliza el ticket seleccionado y evalúa la precisión de resolución
    void CloseSelectedTicket();

    // EN: Navigate between Title Screen, New Game, Creation Mode, Options, and Player Home
    // ES: Navega entre Pantalla Principal, Nueva Partida, Modo Creación, Opciones y Mi Casa
    void OpenNewGameMenu();
    void OpenCreationMode();
    void OpenOptionsMenu();
    void LogOutSupportSession();
    void RequestQuit() noexcept { quitRequested_ = true; }
    [[nodiscard]] bool IsQuitRequested() const noexcept { return quitRequested_; }
    void ToggleAudioEnabled();
    [[nodiscard]] bool IsAudioEnabled() const noexcept { return phoneAudio_.IsAudioEnabled(); }
    [[nodiscard]] bool IsAiModelLoaded() const noexcept { return customerAi_.IsModelLoaded(); }
    void CycleCreationVertical();
    void CycleCreationScenario();
    void LaunchCreationScenario();
    [[nodiscard]] ServiceVertical GetCreationVertical() const noexcept { return creationVertical_; }
    [[nodiscard]] int GetCreationScenarioIndex() const noexcept { return creationScenarioIndex_; }
    void OpenFreeModeSetup();
    void OpenStoryMode();
    void ReturnToTitleScreen();
    void OpenPlayerHome();
    void ClosePlayerHome();
    void OpenHomeShop();
    void CloseHomeShop();
    void InteractWithHomeObject(int objectKind);
    void ToggleHomeEditMode();
    void ResetHomePlacements();
    void UpdateHomeEditCursor(int roomOffsetX, int roomOffsetY);
    void PlaceHeldHomeObject(int roomOffsetX, int roomOffsetY);
    [[nodiscard]] bool IsHomeEditMode() const noexcept { return isHomeEditMode_; }
    [[nodiscard]] int GetSelectedEditObject() const noexcept { return selectedEditObject_; }
    [[nodiscard]] HomeObjectPlacement GetHomeObjectPlacement(HomeItemKind itemKind) const noexcept;
    [[nodiscard]] bool BuyHomeItem(HomeItemKind itemKind);
    void SetHomeShopTab(int tabIndex);
    [[nodiscard]] bool BuyOrEquipFloor(FloorStyleKind floorStyle);

    // EN: PC Desktop screen and LoG corporate clock-in system before entering support desk
    // ES: Pantalla de escritorio del PC y sistema LoG antes de entrar al puesto de soporte
    void OpenPcDesktop();
    void PowerOffPcToHome();
    void OpenSuperSupportFromDesktop();
    void OpenLoGFromHome();
    [[nodiscard]] bool IsClockedInToday() const noexcept { return isClockedInToday_; }
    void CloseLoGToHome();
    void SetLoGFocusedField(int fieldIndex);
    void AppendLoGCharacter(char typedChar);
    void BackspaceLoGCharacter();
    [[nodiscard]] bool SubmitLoGClockIn();

    // EN: Independent save slots and full snapshot management (Story & Free Mode)
    // ES: Ranuras de guardado independientes y gestión completa de snapshots
    void OpenSaveSlots();
    void CloseSaveSlots();
    void RefreshSaveSlotSummaries();
    [[nodiscard]] GameSnapshot CaptureSnapshot(std::string_view customSaveName = "") const;
    void RestoreSnapshot(const GameSnapshot& snapshot);
    [[nodiscard]] bool SaveCurrentGameToSlot(int slotIndex, std::string_view customSaveName = "");
    [[nodiscard]] bool LoadGameFromSlot(int slotIndex);
    [[nodiscard]] bool DeleteSaveSlot(int slotIndex);
    void StartNewGameInSlot(int slotIndex);
    [[nodiscard]] bool SaveQuickSnapshot();
    void SetSaveDirectoryForTests(std::string saveDirectory);

    // EN: Launch Story Mode with one of the three protagonists (Laura, Kevin, Sergi)
    // ES: Inicia Modo Historia con uno de los tres protagonistas (Laura, Kevin, Sergi)
    void StartStoryCharacter(StoryCharacter character);

    // EN: Free Mode character creator and modifiable game rule controls
    // ES: Creador de personaje y opciones modificables del Modo Libre
    void CycleFreeName();
    void CycleFreeAvatar();
    void SetFreeVertical(ServiceVertical vertical);
    void CycleFreeDemand();
    void CycleFreeMaxChats();
    void CycleFreeShiftMinutes();
    void CycleFreeSlaMinutes();
    void CycleFreeWorkDays();
    void StartFreeModeGame();

    // EN: Toggle pause or return to the service selection menu
    // ES: Alterna pausa o regresa al menú de selección de servicio
    void TogglePause();
    void ReturnToMainMenu();

    // EN: Adjust vertical scroll offset in the chat message viewport
    // ES: Ajusta el desplazamiento vertical en el área de mensajes del chat
    void ScrollChat(int scrollDeltaPixels);

    // EN: Read-only accessors for rendering and testing
    // ES: Accesores de solo lectura para renderizado y pruebas
    [[nodiscard]] GameScreenState GetScreenState() const noexcept { return screenState_; }
    [[nodiscard]] ServiceVertical GetActiveVertical() const noexcept { return activeVertical_; }
    [[nodiscard]] InspectorTab GetActiveInspectorTab() const noexcept { return activeInspectorTab_; }
    [[nodiscard]] int GetActiveNavTab() const noexcept { return activeNavTab_; }
    [[nodiscard]] const std::vector<SupportTicket>& GetActiveTickets() const noexcept { return activeTickets_; }
    [[nodiscard]] const std::vector<SupportTicket>& GetArchivedTickets() const noexcept { return archivedTickets_; }
    [[nodiscard]] const SupportTicket* GetSelectedTicket() const noexcept;
    [[nodiscard]] int GetSelectedTicketIndex() const noexcept { return selectedTicketIndex_; }
    [[nodiscard]] int GetChatScrollOffset() const noexcept { return chatScrollOffset_; }

    [[nodiscard]] int GetScore() const noexcept { return score_; }
    [[nodiscard]] int GetComboCount() const noexcept { return comboCount_; }
    [[nodiscard]] int GetResolvedCount() const noexcept { return resolvedCount_; }
    [[nodiscard]] int GetFailedCount() const noexcept { return failedCount_; }
    [[nodiscard]] int GetCsatPercent() const noexcept { return csatPercent_; }
    [[nodiscard]] float GetShiftRemainingSeconds() const noexcept { return shiftRemainingSeconds_; }
    [[nodiscard]] float GetActiveShiftDurationSeconds() const noexcept { return activeShiftDurationSeconds_; }
    [[nodiscard]] float GetAnimationClockSeconds() const noexcept { return animationClockSeconds_; }
    [[nodiscard]] const std::string& GetFeedbackBanner() const noexcept { return feedbackBanner_; }
    [[nodiscard]] bool IsFeedbackPositive() const noexcept { return feedbackPositive_; }
    [[nodiscard]] int GetCurrentDayIndex() const noexcept { return currentDayIndex_; }
    [[nodiscard]] int GetActiveWorkDays() const noexcept { return activeWorkDays_; }
    [[nodiscard]] int GetWeeklyScore() const noexcept { return weeklyScore_; }
    [[nodiscard]] DemandLevel GetCurrentDemandLevel() const noexcept { return currentDemandLevel_; }
    [[nodiscard]] const std::string& GetActiveAgentName() const noexcept { return activeAgentName_; }
    [[nodiscard]] const std::string& GetDraftChatMessage() const noexcept { return draftChatMessage_; }
    [[nodiscard]] bool IsAiThinking() const noexcept { return customerAi_.IsInferencePending(); }
    [[nodiscard]] const FreeModeSettings& GetFreeSettings() const noexcept { return freeSettings_; }
    [[nodiscard]] bool IsStoryModeActive() const noexcept { return isStoryModeActive_; }
    [[nodiscard]] const KpiMetrics& GetDailyKpi() const noexcept { return dailyKpi_; }
    [[nodiscard]] const KpiMetrics& GetWeeklyKpi() const noexcept { return weeklyKpi_; }
    [[nodiscard]] int GetPlayerMoney() const noexcept { return playerMoney_; }
    [[nodiscard]] bool IsHomeItemOwned(HomeItemKind itemKind) const noexcept;
    [[nodiscard]] int GetHomeShopTab() const noexcept { return homeShopTab_; }
    [[nodiscard]] FloorStyleKind GetEquippedFloor() const noexcept { return equippedFloor_; }
    [[nodiscard]] bool IsFloorOwned(FloorStyleKind floorStyle) const noexcept;
    [[nodiscard]] const std::string& GetExpectedUsername() const noexcept { return expectedUsername_; }
    [[nodiscard]] const std::string& GetExpectedPin() const noexcept { return expectedPin_; }
    [[nodiscard]] const std::string& GetLoGUsernameInput() const noexcept { return logUsernameInput_; }
    [[nodiscard]] const std::string& GetLoGPinInput() const noexcept { return logPinInput_; }
    [[nodiscard]] int GetLoGFocusedField() const noexcept { return logFocusedField_; }
    [[nodiscard]] const std::string& GetHomeInteractionNote() const noexcept { return homeInteractionNote_; }
    [[nodiscard]] int GetActiveSaveSlot() const noexcept { return activeSaveSlot_; }
    [[nodiscard]] bool HasActiveSession() const noexcept { return hasActiveSession_; }
    [[nodiscard]] const std::array<SaveSlotSummary, kMaxSaveSlots>& GetSaveSlotSummaries() const noexcept {
        return saveSlotSummaries_;
    }
    // EN: Simulated live AI phone call controls for the selected ticket
    // ES: Controles de llamada telefónica simulada con IA para el ticket seleccionado
    void StartPhoneCall();
    void EndPhoneCall();
    void TogglePhoneCall();
    void ToggleMicRecording();
    void ToggleSupportOnline();

    [[nodiscard]] bool IsSupportOnline() const noexcept { return isSupportOnline_; }

    [[nodiscard]] bool IsPhoneCallActive() const noexcept { return isPhoneCallActive_; }
    [[nodiscard]] int GetPhoneCallTicketId() const noexcept { return phoneCallTicketId_; }
    [[nodiscard]] float GetPhoneCallSeconds() const noexcept { return phoneCallSeconds_; }
    [[nodiscard]] bool IsRecordingMic() const noexcept { return phoneAudio_.IsRecordingMic(); }
    void SetAudioEnabled(const bool enabled) noexcept { phoneAudio_.SetAudioEnabled(enabled); }
    [[nodiscard]] char ComputeShiftGrade() const noexcept;
    [[nodiscard]] char ComputeWeeklyGrade() const noexcept;

private:
    GameScreenState screenState_{GameScreenState::TitleScreen};
    GameScreenState homeReturnState_{GameScreenState::TitleScreen};
    GameScreenState shopReturnState_{GameScreenState::TitleScreen};
    GameScreenState saveReturnState_{GameScreenState::TitleScreen};
    int activeSaveSlot_{0};
    bool hasActiveSession_{false};
    std::string saveDirectory_{"saves"};
    std::array<SaveSlotSummary, kMaxSaveSlots> saveSlotSummaries_{};
    std::string homeInteractionNote_{"Haz clic en un objeto de tu habitación para interactuar."};
    ServiceVertical activeVertical_{ServiceVertical::DeliveryCare};
    InspectorTab activeInspectorTab_{InspectorTab::Ticket};
    int activeNavTab_{1};
    bool isStoryModeActive_{false};
    StoryCharacter activeStoryCharacter_{StoryCharacter::Laura};
    FreeModeSettings freeSettings_{};
    std::string activeAgentName_{"Alex"};
    std::string expectedUsername_{"alex"};
    std::string expectedPin_{"1234"};
    std::string logUsernameInput_;
    std::string logPinInput_;
    int logFocusedField_{0};
    bool pendingWorkShift_{false};
    bool isClockedInToday_{false};
    bool isSupportOnline_{false};
    int activeWorkDays_{kWorkDaysPerWeek};
    int activeMaxConcurrentTickets_{kMaxConcurrentTickets};
    float activeShiftDurationSeconds_{kShiftDurationSeconds};
    float activeTicketSlaSeconds_{kTicketSlaDurationSeconds};
    bool dynamicDemandEnabled_{true};
    int currentDayIndex_{1};
    int weeklyScore_{0};
    int playerMoney_{150};
    int homeShopTab_{0};
    FloorStyleKind equippedFloor_{FloorStyleKind::DefaultGray};
    std::array<bool, kHomeItemCount> ownedHomeItems_{};
    std::array<bool, kFloorStyleCount> ownedFloors_{true, false, false, false, false, false};
    std::array<HomeObjectPlacement, kHomeItemCount> homePlacements_{GetDefaultHomePlacements()};
    bool isHomeEditMode_{false};
    int selectedEditObject_{-1};
    DemandLevel currentDemandLevel_{DemandLevel::Low};
    KpiMetrics dailyKpi_{};
    KpiMetrics weeklyKpi_{};

    CaseGenerator caseGenerator_;
    CustomerAI customerAi_{"assets/ai/qwen2.5-0.5b-instruct-q4_k_m.gguf"};
    PhoneAudio phoneAudio_{true};
    std::string draftChatMessage_;
    std::mt19937 demandRng_;
    std::vector<SupportTicket> activeTickets_;
    std::vector<SupportTicket> archivedTickets_;
    int selectedTicketIndex_{0};
    int nextTicketId_{1};
    int chatScrollOffset_{0};

    float shiftRemainingSeconds_{kShiftDurationSeconds};
    float spawnCountdownSeconds_{kInitialSpawnDelaySeconds};
    float demandChangeTimerSeconds_{kDemandChangeIntervalSeconds};
    float animationClockSeconds_{0.0F};
    float feedbackTimerSeconds_{0.0F};

    int score_{0};
    int comboCount_{0};
    int resolvedCount_{0};
    int failedCount_{0};
    int csatPercent_{100};
    std::string feedbackBanner_;
    bool feedbackPositive_{true};
    bool isPhoneCallActive_{false};
    int phoneCallTicketId_{-1};
    float phoneCallSeconds_{0.0F};
    bool quitRequested_{false};
    ServiceVertical creationVertical_{ServiceVertical::DeliveryCare};
    int creationScenarioIndex_{0};

    // EN: Build dynamic CustomerProfileContext for chat or live phone calls
    // ES: Construye el perfil CustomerProfileContext para chat o llamada telefónica
    [[nodiscard]] CustomerProfileContext BuildCustomerProfileContext(
        const SupportTicket& ticket,
        bool isPhoneCall,
        bool isCallPickup) const;

    // EN: Spawn a new ticket if queue capacity allows
    // ES: Genera un nuevo ticket si la capacidad de la cola lo permite
    void SpawnTicketIfRoom();

    // EN: Update dynamic demand level periodically based on day and rush waves
    // ES: Actualiza dinámicamente el nivel de demanda según el día y picos horarios
    void UpdateDynamicDemand(float deltaSeconds);

    // EN: Record a toast feedback banner for the player
    // ES: Registra un aviso temporal de retroalimentación para el jugador
    void SetFeedback(std::string message, bool isPositive);
};

} // namespace PixelDesk
