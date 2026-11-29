#pragma once

#include "Camera2D.hpp"
#include "CaseGenerator.hpp"
#include "CustomerAI.hpp"
#include "DialogueEngine.hpp"
#include "MapEngine.hpp"
#include "PaletteShader.hpp"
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

    // EN: Dismiss initial "Press Any Key" splash screen into the language selection screen
    // ES: Avanza desde la pantalla inicial "Presione cualquier tecla" a la selección de idioma
    void DismissPressAnyKey();

    // EN: Select active UI language and advance to PressAnyKey when on LanguageSelect
    // ES: Selecciona el idioma activo y avanza a la pantalla de presionar tecla si está en LanguageSelect
    void SelectLanguage(GameLanguage language);

    // EN: Start a fresh 5-day workweek for the chosen service vertical
    // ES: Inicia una semana laboral de 5 días para la vertical elegida
    void StartShift(ServiceVertical vertical);
    void StartNextWorkWeek();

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
    void SelectArchivedTicket(int archivedIndex);
    [[nodiscard]] int GetSelectedArchivedIndex() const noexcept { return selectedArchivedIndex_; }
    [[nodiscard]] bool IsViewingClosedTicket() const noexcept {
        return selectedArchivedIndex_ >= 0 &&
               selectedArchivedIndex_ < static_cast<int>(archivedTickets_.size());
    }
    [[nodiscard]] const SupportTicket* GetDisplayedTicket() const noexcept;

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
    void StartQuickMatch();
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
    void ToggleHomeObjectsDrawer();
    void AdjustHomeZoom(float deltaZoom);
    void ResetHomePlacements();
    void UpdateHomeEditCursor(int roomOffsetX, int roomOffsetY);
    void PlaceHeldHomeObject(int roomOffsetX, int roomOffsetY);
    void RotateHeldHomeObject();
    void AdjustHeldHomeObjectLayer(int deltaLayer);
    [[nodiscard]] bool IsHomeEditMode() const noexcept { return isHomeEditMode_; }
    [[nodiscard]] bool IsHomeObjectsDrawerOpen() const noexcept { return isHomeObjectsDrawerOpen_; }
    [[nodiscard]] float GetHomeZoomLevel() const noexcept { return homeZoomLevel_; }
    [[nodiscard]] int GetSelectedEditObject() const noexcept { return selectedEditObject_; }
    [[nodiscard]] HomeObjectPlacement GetHomeObjectPlacement(HomeItemKind itemKind) const noexcept;
    [[nodiscard]] HomeObjectPlacement GetHomePlacementByIndex(int placementIndex) const noexcept;
    [[nodiscard]] bool BuyHomeItem(HomeItemKind itemKind);
    void SetHomeShopTab(int tabIndex);
    [[nodiscard]] bool BuyOrEquipFloor(FloorStyleKind floorStyle);

    // EN: House Build Mode for constructing walls, windows, doors, wallpaper, and floor tiles
    // ES: Modo Construcción de Casa para agregar paredes, ventanas, puertas, papel tapiz y baldosas
    void ToggleHomeBuildMode();
    void SelectHomeBuildCategory(HomeBuildCategory buildCategory);
    void SelectHomeBuildTool(int toolIndex);
    void UpdateHomeBuildCursor(int roomOffsetX, int roomOffsetY);
    void ApplyHomeBuildAt(int roomOffsetX, int roomOffsetY);
    void ApplyHomeBuildFillAll();
    void ResetHomeConstruction();
    [[nodiscard]] bool IsHomeBuildMode() const noexcept { return isHomeBuildMode_; }
    [[nodiscard]] HomeBuildCategory GetHomeBuildCategory() const noexcept { return homeBuildCategory_; }
    [[nodiscard]] WallSegmentKind GetSelectedWallTool() const noexcept { return selectedWallTool_; }
    [[nodiscard]] WallpaperStyleKind GetSelectedWallpaper() const noexcept { return selectedWallpaper_; }
    [[nodiscard]] TileFloorKind GetSelectedTileFloor() const noexcept { return selectedTileFloor_; }
    [[nodiscard]] HomeWallEdgeTarget GetHoveredBuildEdge() const noexcept { return hoveredBuildEdge_; }
    [[nodiscard]] PointInt GetHoveredBuildTile() const noexcept { return hoveredBuildTile_; }
    [[nodiscard]] TileFloorKind GetHomeTileFloor(int tileU, int tileV) const noexcept;
    [[nodiscard]] const std::array<std::array<TileFloorKind, kHomeGridTiles>, kHomeGridTiles>&
    GetHomeTileFloorGrid() const noexcept {
        return homeTileFloors_;
    }
    [[nodiscard]] HomeWallSegment GetHomeWallU(int edgeV, int tileU) const noexcept;
    [[nodiscard]] HomeWallSegment GetHomeWallV(int edgeU, int tileV) const noexcept;

    // EN: Visual Novel Dialogue Engine controls for story interactions
    // ES: Controles del Motor de Diálogos estilo novela visual para interacciones de historia
    void StartStoryDialogue(DialogueSceneKind sceneKind);
    void AdvanceOrSkipDialogue();
    void SkipEntireDialogue();
    void SelectDialogueChoice(int choiceIndex);
    [[nodiscard]] const DialogueEngine& GetDialogueEngine() const noexcept { return dialogueEngine_; }

    // EN: PC Desktop screen and LoG corporate clock-in system before entering support desk
    // ES: Pantalla de escritorio del PC y sistema LoG antes de entrar al puesto de soporte
    void OpenPcDesktop();
    void PowerOffPcToHome();
    void RequestPowerOffPrompt();
    void ConfirmPowerOffPc();
    void CancelPowerOffPrompt();
    [[nodiscard]] bool IsPowerOffPromptOpen() const noexcept { return powerOffPromptOpen_; }
    void OpenSuperSupportFromDesktop();
    void OpenLoGFromHome();
    [[nodiscard]] bool IsClockedInToday() const noexcept { return isClockedInToday_; }
    void CloseLoGToHome();
    void SetLoGFocusedField(int fieldIndex);
    void AppendLoGCharacter(char typedChar);
    void BackspaceLoGCharacter();
    [[nodiscard]] bool SubmitLoGClockIn();
    [[nodiscard]] bool SubmitLoGLogin();
    void ShowLoGForgotPassword();
    void ToggleLoGClockPunch();
    void SetLoGDashboardTab(int tabIndex);
    [[nodiscard]] int GetLoGDashboardTab() const noexcept { return logDashboardTab_; }

    // EN: PcDesktop floating side dock apps (Calendar + Events, Notes, Calculator)
    // ES: Miniaplicaciones del dock flotante de escritorio (Calendario, Notas, Calculadora)
    void ToggleDesktopApp(DesktopAppKind appKind);
    void CloseDesktopApp();
    void NavigateCalendarMonth(int deltaMonths);
    void NavigateCalendarYear(int deltaYears);
    void SelectCalendarDay(int day);
    void AddCalendarEvent(std::string_view title);
    void DeleteCalendarEvent(std::size_t eventIndex);
    void AddDesktopNote(std::string_view noteText);
    void DeleteDesktopNote(std::size_t noteIndex);
    void PressCalculatorButton(char keyChar);
    void AppendDesktopTextChar(char typedChar);
    void BackspaceDesktopTextChar();
    void SubmitDesktopTextEntry();
    void CycleDesktopWallpaper();
    void ToggleDesktopMenuAt(PointInt clickPos);
    void CloseDesktopMenu() noexcept;
    void SetDesktopWallpaper(int wallpaperIndex);
    [[nodiscard]] int GetDesktopWallpaperIndex() const noexcept { return desktopWallpaperIndex_; }
    [[nodiscard]] bool IsDesktopMenuOpen() const noexcept { return desktopMenuOpen_; }
    [[nodiscard]] PointInt GetDesktopMenuPos() const noexcept { return desktopMenuPos_; }
    [[nodiscard]] DesktopAppKind GetOpenDesktopApp() const noexcept { return openDesktopApp_; }
    [[nodiscard]] int GetCalendarYear() const noexcept { return calYear_; }
    [[nodiscard]] int GetCalendarMonth() const noexcept { return calMonth_; }
    [[nodiscard]] int GetCalendarSelectedDay() const noexcept { return calSelectedDay_; }
    [[nodiscard]] const std::string& GetCalendarEventDraft() const noexcept { return calEventDraft_; }
    [[nodiscard]] const std::vector<DesktopCalendarEvent>& GetCalendarEvents() const noexcept { return calEvents_; }
    [[nodiscard]] const std::string& GetDesktopNoteDraft() const noexcept { return desktopNoteDraft_; }
    [[nodiscard]] const std::vector<std::string>& GetDesktopNotes() const noexcept { return desktopNotes_; }
    [[nodiscard]] const std::string& GetCalculatorDisplay() const noexcept { return calcDisplay_; }

    // EN: Z-Mail desktop email inbox controls (payments, company notices, urban news)
    // ES: Controles de la bandeja de correo Z-Mail (pagos, avisos de empresa, noticias)
    void SelectEmailByIndex(int emailIndex);
    void ClaimSelectedEmailPayment();
    void PushInboxEmail(EmailCategory category,
                        std::string senderName,
                        std::string subjectLine,
                        std::string bodyText,
                        int paymentAmount = 0);
    [[nodiscard]] const std::vector<DesktopEmailMessage>& GetInboxEmails() const noexcept { return inboxEmails_; }
    [[nodiscard]] int GetSelectedEmailIndex() const noexcept { return selectedEmailIndex_; }
    [[nodiscard]] int GetUnreadEmailCount() const noexcept;

    // EN: Zbrowser web browser site navigation
    // ES: Navegación de sitios web en el navegador Zbrowser
    void SelectBrowserSite(int siteIndex);
    [[nodiscard]] int GetSelectedBrowserSiteIndex() const noexcept { return selectedBrowserSiteIndex_; }

    // EN: Assigned Team Leader (training, weekly KPI reports, and improvement coaching)
    // ES: Team Leader asignado (entrenamiento, reportes semanales de métricas y consejos)
    void AssignTeamLeaderForVertical(ServiceVertical vertical);
    [[nodiscard]] const TeamLeaderProfile& GetAssignedTeamLeader() const noexcept;
    [[nodiscard]] std::string BuildTeamLeaderCoachingAdvice(
        const KpiMetrics& kpi, int asatPct, int resolvedCnt, int failedCnt) const;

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
    void CycleFreeGender();
    void CycleFreeBodyShape();
    void CycleFreeSkinTone();
    void CycleFreeHairStyle();
    void CycleFreeHairColor();
    void CycleFreeOutfitStyle();
    void CycleFreeOutfitColor();
    void CycleFreePantsColor();
    void ToggleFreeAddCharacterToHome();
    [[nodiscard]] bool IsCharacterInHome() const noexcept {
        return !isStoryModeActive_ && freeSettings_.addCharacterToHome;
    }
    [[nodiscard]] const CharacterAppearance& GetActiveCharacterAppearance() const noexcept {
        return freeSettings_.characterAppearance;
    }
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

    // EN: Developer cheat console (Ctrl + F2) and realmode command controls
    // ES: Consola de trucos (Ctrl + F2) y control del truco realmode
    void ToggleCheatConsole();
    void AppendCheatConsoleChar(char character);
    void BackspaceCheatConsoleChar();
    void SubmitCheatCommand();
    [[nodiscard]] bool IsCheatConsoleOpen() const noexcept { return cheatConsoleOpen_; }
    [[nodiscard]] bool IsRealModeEnabled() const noexcept { return realModeEnabled_; }
    [[nodiscard]] const std::string& GetCheatConsoleInput() const noexcept { return cheatConsoleInput_; }
    [[nodiscard]] const std::string& GetCheatConsoleStatus() const noexcept { return cheatConsoleStatus_; }
    [[nodiscard]] const std::string& GetTerminalInput() const noexcept { return terminalInput_; }
    [[nodiscard]] const std::vector<std::string>& GetTerminalHistory() const noexcept { return terminalHistory_; }

    // EN: 2D urban map engine, camera pan/zoom, palette swap, and debug grid controls
    // ES: Controles del motor de mapa urbano 2D, cámara pan/zoom, paleta y grilla debug
    void HandleMapMouseMove(PointInt canvasPos, bool isLeftButtonHeld);
    [[nodiscard]] bool HandleMapMouseClick(PointInt canvasPos);
    [[nodiscard]] bool HandleMapMouseWheel(PointInt canvasPos, int wheelDelta);
    void ZoomMapIn();
    void ZoomMapOut();
    void ToggleMapDebugOverlay();
    void CycleMapPalette();
    void CycleMapRouteMode();
    void RefreshTicketMapRoutes();
    [[nodiscard]] bool IsInspectorMapVisible() const noexcept;
    [[nodiscard]] RectInt GetInspectorMapRect() const noexcept;
    [[nodiscard]] const MapEngine& GetMapEngine() const noexcept { return mapEngine_; }
    [[nodiscard]] MapEngine& GetMapEngineMutable() noexcept { return mapEngine_; }
    [[nodiscard]] const Camera2D& GetMapCamera() const noexcept { return mapCamera_; }
    [[nodiscard]] MapPaletteKind GetActiveMapPalette() const noexcept { return activeMapPalette_; }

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
    [[nodiscard]] int GetCurrentWeekIndex() const noexcept { return currentWeekIndex_; }
    [[nodiscard]] float GetInGameMinutesOfDay() const noexcept { return inGameMinutesOfDay_; }
    [[nodiscard]] int GetInGameHour() const noexcept;
    [[nodiscard]] int GetInGameMinute() const noexcept;
    [[nodiscard]] std::string GetFormattedInGameTime() const;
    [[nodiscard]] std::string GetFormattedInGameDate() const;
    [[nodiscard]] int GetActiveWorkDays() const noexcept { return activeWorkDays_; }
    [[nodiscard]] int GetWeeklyScore() const noexcept { return weeklyScore_; }
    [[nodiscard]] DemandLevel GetCurrentDemandLevel() const noexcept { return currentDemandLevel_; }
    [[nodiscard]] const std::string& GetActiveAgentName() const noexcept { return activeAgentName_; }
    [[nodiscard]] const std::string& GetDraftChatMessage() const noexcept { return draftChatMessage_; }
    [[nodiscard]] bool IsAiThinking() const noexcept { return customerAi_.IsInferencePending(); }
    [[nodiscard]] const FreeModeSettings& GetFreeSettings() const noexcept { return freeSettings_; }
    [[nodiscard]] bool IsStoryModeActive() const noexcept { return isStoryModeActive_; }
    [[nodiscard]] bool IsEndlessMode() const noexcept { return isEndlessMode_; }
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
    [[nodiscard]] GameScreenState GetSaveReturnState() const noexcept { return saveReturnState_; }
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
    [[nodiscard]] GameLanguage GetLanguage() const noexcept { return language_; }

    // EN: Categorized options menu tabs and system setting controls
    // ES: Pestañas categorizadas del menú de opciones y controles del sistema
    void SetOptionsTab(int tabIndex) noexcept;
    void CycleSystemOption(SystemOptionKind optionKind);
    [[nodiscard]] int GetOptionsTab() const noexcept { return optionsTab_; }
    [[nodiscard]] bool IsFullscreenEnabled() const noexcept { return fullscreenEnabled_; }
    [[nodiscard]] int GetWindowScaleMultiplier() const noexcept { return windowScaleMultiplier_; }
    [[nodiscard]] int GetTargetFps() const noexcept { return targetFps_; }
    [[nodiscard]] int GetDifficultyLevel() const noexcept { return difficultyLevel_; }
    [[nodiscard]] bool IsAutoSaveEnabled() const noexcept { return autoSaveEnabled_; }
    [[nodiscard]] bool IsRequireActionToClose() const noexcept { return requireActionToClose_; }
    [[nodiscard]] bool IsReduceMotion() const noexcept { return reduceMotion_; }
    [[nodiscard]] bool IsHighContrastUi() const noexcept { return highContrastUi_; }
    [[nodiscard]] bool IsCompactHud() const noexcept { return compactHud_; }
    [[nodiscard]] bool IsShowToastAlerts() const noexcept { return showToastAlerts_; }

    [[nodiscard]] char ComputeShiftGrade() const noexcept;
    [[nodiscard]] char ComputeWeeklyGrade() const noexcept;

private:
    GameScreenState screenState_{GameScreenState::LanguageSelect};
    GameLanguage language_{GameLanguage::Spanish};
    int optionsTab_{0};
    bool fullscreenEnabled_{false};
    int windowScaleMultiplier_{2};
    int targetFps_{60};
    int difficultyLevel_{1};
    bool autoSaveEnabled_{true};
    bool requireActionToClose_{false};
    bool reduceMotion_{false};
    bool highContrastUi_{false};
    bool compactHud_{false};
    bool showToastAlerts_{true};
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
    bool isEndlessMode_{false};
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
    bool cheatConsoleOpen_{false};
    bool realModeEnabled_{false};
    std::string cheatConsoleInput_;
    std::string cheatConsoleStatus_;
    int currentDayIndex_{1};
    int currentWeekIndex_{0};
    float inGameMinutesOfDay_{kDefaultDayStartMinutes};
    int weeklyScore_{0};
    int playerMoney_{150};
    int homeShopTab_{0};
    FloorStyleKind equippedFloor_{FloorStyleKind::DefaultGray};
    std::array<bool, kHomeItemCount> ownedHomeItems_{};
    std::array<bool, kFloorStyleCount> ownedFloors_{true, false, false, false, false, false};
    std::array<HomeObjectPlacement, kHomePlacementCount> homePlacements_{GetDefaultHomePlacements()};
    bool isHomeEditMode_{false};
    bool isHomeObjectsDrawerOpen_{false};
    float homeZoomLevel_{1.0F};
    int selectedEditObject_{-1};
    int lastEditedObject_{kHomePlacementLaptop};
    bool isHomeBuildMode_{false};
    HomeBuildCategory homeBuildCategory_{HomeBuildCategory::Structure};
    WallSegmentKind selectedWallTool_{WallSegmentKind::SolidWall};
    WallpaperStyleKind selectedWallpaper_{WallpaperStyleKind::CreamPlaster};
    TileFloorKind selectedTileFloor_{TileFloorKind::OakWood};
    HomeWallEdgeTarget hoveredBuildEdge_{};
    PointInt hoveredBuildTile_{0, 0};
    std::array<std::array<TileFloorKind, kHomeGridTiles>, kHomeGridTiles> homeTileFloors_{};
    std::array<std::array<HomeWallSegment, kHomeGridTiles>, kHomeWallEdgeLines> homeWallsU_{};
    std::array<std::array<HomeWallSegment, kHomeGridTiles>, kHomeWallEdgeLines> homeWallsV_{};
    int logDashboardTab_{0};
    int desktopWallpaperIndex_{0};
    bool desktopMenuOpen_{false};
    bool powerOffPromptOpen_{false};
    PointInt desktopMenuPos_{200, 120};
    DesktopAppKind openDesktopApp_{DesktopAppKind::None};
    int calYear_{2026};
    int calMonth_{11};
    int calSelectedDay_{22};
    std::string calEventDraft_;
    std::vector<DesktopCalendarEvent> calEvents_;
    std::string desktopNoteDraft_;
    std::vector<std::string> desktopNotes_;
    std::string calcDisplay_{"0"};
    double calcStoredValue_{0.0};
    char calcPendingOp_{'\0'};
    bool calcResetOnNextDigit_{false};
    std::vector<DesktopEmailMessage> inboxEmails_;
    int selectedEmailIndex_{0};
    int nextEmailId_{1};
    int assignedTeamLeaderIndex_{0};
    int selectedBrowserSiteIndex_{0};
    bool tlDemandAlertSentToday_{false};
    bool tlPerformanceAlertSentToday_{false};
    DialogueEngine dialogueEngine_;
    GameScreenState dialogueReturnState_{GameScreenState::PlayerHome};
    DemandLevel currentDemandLevel_{DemandLevel::Low};
    KpiMetrics dailyKpi_{};
    KpiMetrics weeklyKpi_{};

    CaseGenerator caseGenerator_;
    MapEngine mapEngine_;
    Camera2D mapCamera_;
    MapPaletteKind activeMapPalette_{MapPaletteKind::DaylightUrban};
    PointInt lastMapDragPos_{0, 0};
    bool isMapDragging_{false};
    int mapDragDistance_{0};
    bool mapShowRoutes_{true};
    bool mapCompareRoutes_{true};
    CustomerAI customerAi_{"assets/ai/qwen2.5-1.5b-instruct-abliterated-q4_k_m.gguf"};
    PhoneAudio phoneAudio_{true};
    std::string draftChatMessage_;
    std::mt19937 demandRng_;
    std::vector<SupportTicket> activeTickets_;
    std::vector<SupportTicket> archivedTickets_;
    int selectedTicketIndex_{0};
    int selectedArchivedIndex_{-1};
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
    std::string terminalInput_;
    std::vector<std::string> terminalHistory_;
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
    void SendTeamLeaderOnboardingEmail();
    void SendTeamLeaderWeeklyReportEmail();
    void ResetSessionEphemeralState(bool seedInitialInbox);

    // EN: Update dynamic demand level periodically based on day and rush waves
    // ES: Actualiza dinámicamente el nivel de demanda según el día y picos horarios
    void UpdateDynamicDemand(float deltaSeconds);

    // EN: Record a toast feedback banner for the player
    // ES: Registra un aviso temporal de retroalimentación para el jugador
    void SetFeedback(std::string message, bool isPositive);

    // EN: Execute a cheat or terminal command and return output status text
    // ES: Ejecuta un comando de truco o terminal y devuelve el texto de salida
    [[nodiscard]] std::string ExecuteCheatOrTerminalCommand(std::string_view rawCommand, bool& clearOutput);
};

} // namespace PixelDesk
