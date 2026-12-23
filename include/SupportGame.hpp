#pragma once

#include "Camera2D.hpp"
#include "CaseGenerator.hpp"
#include "CustomerAI.hpp"
#include "DialogueEngine.hpp"
#include "MainMenuState.hpp"
#include "MapEngine.hpp"
#include "PaletteShader.hpp"
#include "PhoneAudio.hpp"
#include "PixelCanvas.hpp"
#include "RoomLayoutEngine.hpp"
#include "SaveSystem.hpp"
#include "SounderEngine.hpp"
#include "Types.hpp"

#include <algorithm>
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
    [[nodiscard]] const MainMenuState& GetMainMenuState() const noexcept { return mainMenuState_; }
    void HandleMainMenuMouseMove(const PointInt cursorCanvasPos) { mainMenuState_.HandleMouseMove(cursorCanvasPos); }
    void HandleMainMenuMouseDown(const PointInt cursorCanvasPos) { mainMenuState_.HandleMouseDown(cursorCanvasPos); }
    [[nodiscard]] bool HandleMainMenuMouseUp(const PointInt cursorCanvasPos) {
        return mainMenuState_.HandleMouseUp(cursorCanvasPos);
    }
    [[nodiscard]] bool HandleMainMenuKeyPressed(const KeyCode keyCode) {
        return mainMenuState_.HandleKeyPressed(keyCode);
    }
    [[nodiscard]] bool IsTitleIntroActive() const noexcept { return titleIntroActive_; }
    [[nodiscard]] float GetTitleIntroElapsedSeconds() const noexcept { return titleIntroElapsedSeconds_; }
    void SkipTitleIntro() noexcept { titleIntroActive_ = false; }
    [[nodiscard]] int GetNewGameSelectedIndex() const noexcept { return newGameSelectedIndex_; }
    void HandleNewGameMouseMove(PointInt cursorCanvasPos, RectInt storyRect, RectInt freeRect, RectInt quickRect);
    [[nodiscard]] bool HandleNewGameKeyPressed(KeyCode keyCode);
    void OpenPlayerHome();
    void OpenCityLocationView(CityLocationKind locationKind);
    void OpenRoomBuilderFromTitle(BuilderBaseKind baseKind = BuilderBaseKind::EmptyMap);
    void NewStandaloneBuilderFile();
    [[nodiscard]] GameMode GetCurrentGameMode() const noexcept { return gameMode_; }
    [[nodiscard]] const std::vector<WindowStackEntry>& GetWindowStack() const noexcept { return windowStack_; }
    [[nodiscard]] const WindowStackEntry& GetTopWindow() const noexcept { return windowStack_.back(); }
    void PushWindow(GameScreenState targetScreen);
    void PopWindow();
    void ReplaceBaseWindow(GameScreenState targetScreen);
    [[nodiscard]] bool IsTopWindowModal() const noexcept {
        return !windowStack_.empty() &&
               windowStack_.back().layerKind == WindowLayerKind::ModalOverlay &&
               windowStack_.back().blocksInputBelow;
    }
    [[nodiscard]] bool IsStandaloneBuilder() const noexcept {
        return gameMode_ == GameMode::Building && screenState_ == GameScreenState::RoomBuilder;
    }
    [[nodiscard]] bool IsBuilderLaptopChairShown() const noexcept { return builderShowLaptopChair_; }
    [[nodiscard]] bool IsBuilderFileMenuOpen() const noexcept { return builderFileMenuOpen_; }
    void ToggleBuilderFileMenu() noexcept { builderFileMenuOpen_ = !builderFileMenuOpen_; }
    void CloseBuilderFileMenu() noexcept { builderFileMenuOpen_ = false; }
    [[nodiscard]] bool IsBuilderRoomSetupOpen() const noexcept { return builderRoomSetupOpen_; }
    void ConfirmBuilderRoomSetup() noexcept { builderRoomSetupOpen_ = false; }

    enum class BuilderGridInputField : std::uint8_t { None = 0, WidthX = 1, DepthY = 2 };
    void FocusBuilderGridInput(BuilderGridInputField field);
    void CommitBuilderGridInput();
    void CancelBuilderGridInput() noexcept { builderGridFocusedField_ = BuilderGridInputField::None; builderGridInputText_.clear(); }
    void AppendBuilderGridInputChar(char digitChar);
    void BackspaceBuilderGridInput();
    [[nodiscard]] BuilderGridInputField GetBuilderGridFocusedField() const noexcept { return builderGridFocusedField_; }
    [[nodiscard]] const std::string& GetBuilderGridInputText() const noexcept { return builderGridInputText_; }

    enum class BuilderObjectCategory : std::uint8_t { All = 0, Furniture = 1, Electronics = 2, Decor = 3 };
    [[nodiscard]] BuilderObjectCategory GetBuilderObjectCategory() const noexcept { return builderObjectCategory_; }
    void SelectBuilderObjectCategory(const int categoryIndex) noexcept {
        builderObjectCategory_ = static_cast<BuilderObjectCategory>(std::clamp(categoryIndex, 0, 3));
    }
    [[nodiscard]] bool IsBuilderGridVisible() const noexcept { return builderGridVisible_; }
    void ToggleBuilderGridVisible() noexcept { builderGridVisible_ = !builderGridVisible_; }
    [[nodiscard]] bool IsObjectBoundsOverlayVisible() const noexcept { return showObjectBoundsOverlay_; }
    void ToggleObjectBoundsOverlay();
    // EN: Horizontal/vertical pixel offset of the isometric room stage depending on active panels and pan
    // ES: Desplazamiento horizontal/vertical en píxeles de la escena isométrica según paneles y paneo
    [[nodiscard]] int GetHomeRoomStageShiftX() const noexcept {
        if (screenState_ == GameScreenState::RoomBuilder) {
            return 88 + homePanOffsetX_;
        }
        if (IsIsoRoomScreenState(screenState_) &&
            (isHomeEditMode_ || isHomeBuildMode_)) {
            return 89 + homePanOffsetX_;
        }
        if (IsIsoRoomScreenState(screenState_) && isHomeObjectsDrawerOpen_) {
            return -90 + homePanOffsetX_;
        }
        if (IsIsoRoomScreenState(screenState_)) {
            return homePanOffsetX_;
        }
        return 0;
    }
    [[nodiscard]] int GetHomeRoomStageShiftY() const noexcept {
        return IsIsoRoomScreenState(screenState_) ? homePanOffsetY_ : 0;
    }
    void PanHomeStage(const int deltaX, const int deltaY) noexcept {
        homePanOffsetX_ = std::clamp(homePanOffsetX_ + deltaX, -220, 220);
        homePanOffsetY_ = std::clamp(homePanOffsetY_ + deltaY, -140, 140);
    }
    void ResetHomeStagePan() noexcept {
        homePanOffsetX_ = 0;
        homePanOffsetY_ = 0;
    }
    // EN: Shared hit-target dispatcher for Place Builder and in-game Room Builder controls
    // ES: Despachador compartido de hit-targets para el Place Builder y el constructor en juego
    bool DispatchBuilderUiHitTarget(const UiHitBox& hitBox, PointInt canvasPos);
    void ClosePlayerHome();
    void OpenCityMap();
    void CloseCityMapToHome();
    void SelectCityLocation(CityLocationKind locationKind);
    void TravelToCityLocation(CityLocationKind locationKind);
    bool LoadRoomFromLocation(CityLocationKind locationKind);
    bool SaveActiveRoomToExternalFile();
    bool ReloadActiveRoomFromExternalFile();
    void CycleActiveRoomLocation();
    [[nodiscard]] CityLocationKind GetActiveRoomLocation() const noexcept { return activeRoomLocation_; }
    [[nodiscard]] std::string GetActiveRoomTitle() const;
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
    [[nodiscard]] bool IsHomeEditLoading() const noexcept { return homeEditLoadingSeconds_ > 0.0F; }
    [[nodiscard]] float GetHomeEditLoadingProgress() const noexcept {
        constexpr float kTotal = 0.70F;
        return (homeEditLoadingSeconds_ <= 0.0F) ? 1.0F : std::clamp(1.0F - (homeEditLoadingSeconds_ / kTotal), 0.0F, 1.0F);
    }
    [[nodiscard]] HomeHudModal GetActiveHomeHudModal() const noexcept { return activeHomeHudModal_; }
    void ToggleHomeHudModal(const HomeHudModal modal) noexcept {
        activeHomeHudModal_ = (activeHomeHudModal_ == modal) ? HomeHudModal::None : modal;
    }
    void CloseHomeHudModal() noexcept { activeHomeHudModal_ = HomeHudModal::None; }
    [[nodiscard]] float GetHomeZoomLevel() const noexcept { return homeZoomLevel_; }
    [[nodiscard]] int GetSelectedEditObject() const noexcept { return selectedEditObject_; }
    [[nodiscard]] bool DoesObjectFootprintCollide(int objectKind, int tileU, int tileV, int rotationStep) const noexcept;
    [[nodiscard]] bool DoesStructureEdgeCollide(const HomeWallEdgeTarget& edgeTarget, WallSegmentKind wallKind) const noexcept;
    [[nodiscard]] bool IsStandingHomeObjectVisible(int objectKind) const noexcept;
    [[nodiscard]] HomeObjectPlacement GetHomeObjectPlacement(HomeItemKind itemKind) const noexcept;
    [[nodiscard]] HomeObjectPlacement GetHomePlacementByIndex(int placementIndex) const noexcept;
    [[nodiscard]] bool BuyHomeItem(HomeItemKind itemKind);
    void SetHomeShopTab(int tabIndex);
    void SelectShopPreviewItem(HomeItemKind itemKind) noexcept;
    void SelectShopPreviewFloor(FloorStyleKind floorStyle) noexcept;
    void ClearShopPreview() noexcept;
    [[nodiscard]] int GetShopPreviewItemKind() const noexcept { return shopPreviewItemKind_; }
    [[nodiscard]] int GetShopPreviewFloorStyle() const noexcept { return shopPreviewFloorStyle_; }
    [[nodiscard]] bool BuyOrEquipFloor(FloorStyleKind floorStyle);

    // EN: House Build Mode for constructing walls, windows, doors, wallpaper, and floor tiles
    // ES: Modo Construcción de Casa para agregar paredes, ventanas, puertas, papel tapiz y baldosas
    void ToggleHomeBuildMode();
    void ToggleCreativeBuildFree();
    [[nodiscard]] bool IsCreativeBuildFree() const noexcept { return creativeBuildFree_; }
    [[nodiscard]] bool IsFreeConstructionActive() const noexcept;
    [[nodiscard]] bool CanUseHomeItemInRoom(HomeItemKind itemKind) const noexcept;
    void SelectHomeBuildCategory(HomeBuildCategory buildCategory);
    void SelectHomeBuildTool(int toolIndex);
    void UpdateHomeBuildCursor(int roomOffsetX, int roomOffsetY);
    void ApplyHomeBuildAt(int roomOffsetX, int roomOffsetY);
    void ApplyHomeBuildFillAll();
    void ResetHomeConstruction();
    void SetRoomGridSize(int newGridWidth, int newGridDepth);
    void ToggleRoomOpenArea();
    void ApplyRoomPlaceTemplate(int templateIndex);
    [[nodiscard]] bool IsRoomOpenArea() const noexcept { return isRoomOpenArea_; }
    [[nodiscard]] int GetHomeGridWidth() const noexcept { return homeGridWidth_; }
    [[nodiscard]] int GetHomeGridDepth() const noexcept { return homeGridDepth_; }
    [[nodiscard]] bool IsHomeBuildMode() const noexcept { return isHomeBuildMode_; }
    [[nodiscard]] HomeBuildCategory GetHomeBuildCategory() const noexcept { return homeBuildCategory_; }
    [[nodiscard]] WallSegmentKind GetSelectedWallTool() const noexcept { return selectedWallTool_; }
    [[nodiscard]] WallpaperStyleKind GetSelectedWallpaper() const noexcept { return selectedWallpaper_; }
    [[nodiscard]] TileFloorKind GetSelectedTileFloor() const noexcept { return selectedTileFloor_; }
    [[nodiscard]] HomeWallEdgeTarget GetHoveredBuildEdge() const noexcept { return hoveredBuildEdge_; }
    [[nodiscard]] PointInt GetHoveredBuildTile() const noexcept { return hoveredBuildTile_; }
    [[nodiscard]] TileFloorKind GetHomeTileFloor(int tileU, int tileV) const noexcept;
    [[nodiscard]] const std::array<std::array<TileFloorKind, kMaxHomeGridTiles>, kMaxHomeGridTiles>&
    GetHomeTileFloorGrid() const noexcept {
        return homeTileFloors_;
    }
    [[nodiscard]] HomeWallSegment GetHomeWallU(int edgeV, int tileU) const noexcept;
    [[nodiscard]] HomeWallSegment GetHomeWallV(int edgeU, int tileV) const noexcept;

    // EN: Custom image sprite library & editable overrides for floors, walls, wallpaper, and objects
    // ES: Librería de sprites de imagen personalizada para suelos, paredes, tapices y objetos editables
    void RefreshCustomSprites();
    bool ImportCustomSpriteWithDialog();
    bool RegisterCustomSpriteFromPath(std::string_view sourceFilePath);
    void SelectCustomSpriteSlot(int spriteId) noexcept;
    void SelectCustomSpriteTarget(CustomSpriteApplyTarget targetKind) noexcept;
    void SelectPlacedCustomSpriteObject(int objectIndex) noexcept;
    void DeleteSelectedCustomSpriteObject();
    bool DeleteBuiltInHomeObject(int objectKind);
    [[nodiscard]] int GetCustomSpriteCount() const noexcept {
        return static_cast<int>(customSpriteNames_.size());
    }
    [[nodiscard]] std::string_view GetCustomSpriteName(int spriteId) const noexcept;
    [[nodiscard]] const PixelImage* GetCustomSpriteImage(int spriteId) const noexcept;
    [[nodiscard]] const PixelImage* GetCustomSpriteImage(int spriteId, int rotationStep,
                                                         bool& outFlipHoriz) const noexcept;
    [[nodiscard]] int GetSelectedCustomSpriteId() const noexcept { return selectedCustomSpriteId_; }
    [[nodiscard]] CustomSpriteApplyTarget GetSelectedCustomSpriteTarget() const noexcept {
        return selectedCustomSpriteTarget_;
    }
    [[nodiscard]] int GetHomeCustomTileSprite(int tileU, int tileV) const noexcept;
    [[nodiscard]] int GetHomeObjectCustomSprite(int objectKind) const noexcept;
    [[nodiscard]] const std::vector<CustomSpriteObjectPlacement>& GetCustomSpriteObjects() const noexcept {
        return customSpriteObjects_;
    }
    [[nodiscard]] int GetSelectedCustomObjectIndex() const noexcept {
        return selectedCustomObjectIndex_;
    }

    // EN: Drag-painting strokes, Undo/Redo commands, Edit Tools, Copy/Paste/Duplicate & Color Swapping
    // ES: Trazos de pintado continuo, Undo/Redo con comandos, herramientas de edición, copiar/duplicar y color swap
    void BeginPaintStroke();
    void ContinuePaintStrokeAt(int roomOffsetX, int roomOffsetY);
    void EndPaintStroke();
    [[nodiscard]] bool HasActivePaintStroke() const noexcept { return hasActivePaintStroke_; }
    void BeginEditToolStroke();
    void ContinueEditToolStrokeAt(int roomOffsetX, int roomOffsetY, int pickedBuiltInObjectKind);
    void EndEditToolStroke();
    [[nodiscard]] bool HasActiveEditToolStroke() const noexcept { return hasActiveEditToolStroke_; }
    [[nodiscard]] bool IsDragCapableEditTool() const noexcept {
        return activeEditTool_ == BuilderEditTool::Delete ||
               activeEditTool_ == BuilderEditTool::ColorTint;
    }
    [[nodiscard]] bool IsOrthogonalWallDragToolActive() const noexcept;
    [[nodiscard]] bool HasWallDragLine() const noexcept { return hasWallDragLine_; }
    [[nodiscard]] PointInt GetWallDragStartVertex() const noexcept { return wallDragStartVertex_; }
    [[nodiscard]] PointInt GetWallDragSnappedEndVertex() const noexcept;
    [[nodiscard]] std::vector<HomeWallEdgeTarget> GetWallDragPreviewEdges() const;
    bool UndoRoomCommand();
    bool RedoRoomCommand();
    [[nodiscard]] bool CanUndoRoomCommand() const noexcept { return !undoStack_.empty(); }
    [[nodiscard]] bool CanRedoRoomCommand() const noexcept { return !redoStack_.empty(); }

    void SelectBuilderEditTool(BuilderEditTool editTool) noexcept;
    [[nodiscard]] BuilderEditTool GetBuilderEditTool() const noexcept { return activeEditTool_; }
    void SelectBuilderColorSwatch(int swatchIndex) noexcept;
    [[nodiscard]] int GetSelectedBuilderColorIndex() const noexcept { return selectedColorSwatchIndex_; }
    [[nodiscard]] ColorRGBA GetSelectedBuilderColor() const noexcept {
        return kBuilderColorSwatches[static_cast<std::size_t>(selectedColorSwatchIndex_)];
    }
    void ApplyBuilderEditToolAt(int roomOffsetX, int roomOffsetY, int pickedBuiltInObjectKind);

    bool CopySelectedObject();
    bool PasteCopiedObject();
    bool DuplicateSelectedObject();
    [[nodiscard]] bool HasCopiedObject() const noexcept { return objectClipboard_.valid; }

    [[nodiscard]] ColorRGBA GetHomeTileTint(int tileU, int tileV) const noexcept;
    [[nodiscard]] ColorRGBA GetHomeObjectTint(int objectKind) const noexcept;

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
    void SetSopSelectedVertical(int verticalIndex) noexcept;
    void SetSopSelectedCase(int caseIndex) noexcept;
    [[nodiscard]] int GetSopSelectedVertical() const noexcept { return sopSelectedVertical_; }
    [[nodiscard]] int GetSopSelectedCase() const noexcept { return sopSelectedCase_; }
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
    void CycleFreeName(int delta = 1);
    void CycleFreeAvatar();
    void CycleFreeGender(int delta = 1);
    void CycleFreeBodyShape(int delta = 1);
    void CycleFreeSkinTone(int delta = 1);
    void CycleFreeEyeColor(int delta = 1);
    void CycleFreeHairStyle(int delta = 1);
    void CycleFreeHairColor(int delta = 1);
    void CycleFreeOutfitStyle(int delta = 1);
    void CycleFreeOutfitColor(int delta = 1);
    void CycleFreePantsColor(int delta = 1);
    void ToggleFreeAddCharacterToHome();
    [[nodiscard]] int GetFreeSetupStep() const noexcept { return freeSetupStep_; }
    void SetFreeSetupStep(const int stepIndex) noexcept { freeSetupStep_ = (stepIndex <= 0) ? 0 : 1; }
    [[nodiscard]] bool IsCharacterInHome() const noexcept {
        return screenState_ == GameScreenState::PlayerHome &&
               !isStoryModeActive_ && freeSettings_.addCharacterToHome;
    }
    bool CommandCharacterMoveToRoomOffset(int roomOffsetX, int roomOffsetY);
    void UpdateCharacterWalk(float deltaSeconds);
    [[nodiscard]] bool IsCharacterWalking() const noexcept { return isCharacterWalking_; }
    [[nodiscard]] float GetCharacterPosU() const noexcept { return characterPosU_; }
    [[nodiscard]] float GetCharacterPosV() const noexcept { return characterPosV_; }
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
    [[nodiscard]] RectInt GetCityMapRect() const noexcept;
    [[nodiscard]] CityLocationKind GetSelectedCityLocation() const noexcept { return selectedCityLocation_; }
    [[nodiscard]] CityLocationKind GetHoveredCityLocation() const noexcept { return hoveredCityLocation_; }
    [[nodiscard]] bool HasHoveredCityLocation() const noexcept { return hasHoveredCityLocation_; }
    [[nodiscard]] CityLocationKind GetCurrentCityLocation() const noexcept { return currentCityLocation_; }
    [[nodiscard]] const std::string& GetCityArrivalMessage() const noexcept { return cityArrivalMessage_; }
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
    void SetAudioEnabled(const bool enabled) noexcept {
        phoneAudio_.SetAudioEnabled(enabled);
        SyncMenuThemePlayback();
    }
    [[nodiscard]] GameLanguage GetLanguage() const noexcept { return language_; }

    // EN: Categorized options menu tabs and system setting controls
    // ES: Pestañas categorizadas del menú de opciones y controles del sistema
    void SetOptionsTab(int tabIndex) noexcept;
    void CycleSystemOption(SystemOptionKind optionKind);
    [[nodiscard]] int GetOptionsTab() const noexcept { return optionsTab_; }
    [[nodiscard]] bool IsFullscreenEnabled() const noexcept { return fullscreenEnabled_; }
    [[nodiscard]] int GetWindowScaleMultiplier() const noexcept { return windowScaleMultiplier_; }
    [[nodiscard]] int GetTargetFps() const noexcept { return targetFps_; }
    [[nodiscard]] VideoAspectMode GetVideoAspectMode() const noexcept { return videoAspectMode_; }
    [[nodiscard]] bool IsSmoothVideoFilter() const noexcept { return smoothVideoFilter_; }
    [[nodiscard]] bool IsVsyncEnabled() const noexcept { return vsyncEnabled_; }
    [[nodiscard]] UiThemeStyle GetUiThemeStyle() const noexcept { return uiThemeStyle_; }
    void CycleUiThemeStyle() {
        uiThemeStyle_ = (uiThemeStyle_ == UiThemeStyle::Glassmorphism2)
            ? UiThemeStyle::SnesGlobe
            : UiThemeStyle::Glassmorphism2;
        SetFeedback(std::string(uiThemeStyle_ == UiThemeStyle::Glassmorphism2
            ? PickLangText(language_, "Estilo UI: Glassmorphism 2.0 (F6)", "UI Style: Glassmorphism 2.0 (F6)")
            : PickLangText(language_, "Estilo UI: SNES Globo Retro (F6)", "UI Style: SNES Globe Retro (F6)")), true);
    }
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
    struct IsoRoomSceneData {
        CityLocationKind locationKind{CityLocationKind::PlayerHome};
        std::string titleEs{"Mi Casa"};
        std::string titleEn{"My Home"};
        int gridWidth{kHomeGridTiles};
        int gridDepth{kHomeGridTiles};
        bool isOpenArea{false};
        FloorStyleKind equippedFloor{FloorStyleKind::DefaultGray};
        std::array<bool, kHomeItemCount> ownedItems{};
        std::array<HomeObjectPlacement, kHomePlacementCount> placements{GetDefaultHomePlacements()};
        std::array<std::array<TileFloorKind, kMaxHomeGridTiles>, kMaxHomeGridTiles> tileFloors{};
        std::array<std::array<int, kMaxHomeGridTiles>, kMaxHomeGridTiles> customTileSprites{};
        std::array<std::array<ColorRGBA, kMaxHomeGridTiles>, kMaxHomeGridTiles> tileTints{};
        std::array<int, kHomePlacementCount> customObjectSprites{};
        std::array<ColorRGBA, kHomePlacementCount> objectTints{};
        std::vector<CustomSpriteObjectPlacement> customSpriteObjects{};
        std::array<std::array<HomeWallSegment, kMaxHomeGridTiles>, kHomeWallEdgeLines> wallsU{};
        std::array<std::array<HomeWallSegment, kMaxHomeGridTiles>, kHomeWallEdgeLines> wallsV{};
    };

    struct RoomEditCommand {
        IsoRoomSceneData beforeState{};
        IsoRoomSceneData afterState{};
        std::string label;
    };

    struct ObjectClipboardEntry {
        bool valid{false};
        bool isCustomSprite{false};
        int builtInKind{-1};
        CustomSpriteObjectPlacement customData{};
        ColorRGBA tintColor{255, 255, 255, 255};
    };

    void CommitImmediateRoomCommand(const IsoRoomSceneData& beforeState, std::string label);
    void ApplyColorToBuilderElementAt(int roomOffsetX, int roomOffsetY, int pickedBuiltInObjectKind);
    void SampleEyedropperAt(int roomOffsetX, int roomOffsetY, int pickedBuiltInObjectKind);
    [[nodiscard]] int FindCustomSpriteObjectAtTile(int tileU, int tileV) const noexcept;

    // EN: Centralized state-machine transition updating screenState_, gameMode_, and room scene storage
    // ES: Transición centralizada de máquina de estados que actualiza screenState_, gameMode_ y los datos de vista
    void TransitionToScreen(GameScreenState targetScreen);
    void ActivateScreenScene(GameScreenState targetScreen);
    void SyncMenuThemePlayback();
    [[nodiscard]] IsoRoomSceneData CaptureActiveRoomSceneData() const;
    void ApplyRoomSceneData(const IsoRoomSceneData& sceneData);
    void SyncActiveRoomToStorage();

    GameScreenState screenState_{GameScreenState::LanguageSelect};
    GameMode gameMode_{GameMode::MainMenu};
    std::vector<WindowStackEntry> windowStack_{MakeWindowStackEntry(GameScreenState::LanguageSelect)};
    GameLanguage language_{GameLanguage::Spanish};
    int optionsTab_{0};
    bool fullscreenEnabled_{false};
    int windowScaleMultiplier_{2};
    int targetFps_{60};
    VideoAspectMode videoAspectMode_{VideoAspectMode::FillWindow};
    bool smoothVideoFilter_{false};
    bool vsyncEnabled_{true};
    UiThemeStyle uiThemeStyle_{UiThemeStyle::Glassmorphism2};
    int difficultyLevel_{1};
    bool autoSaveEnabled_{true};
    bool requireActionToClose_{false};
    bool reduceMotion_{false};
    bool highContrastUi_{false};
    bool compactHud_{false};
    bool showToastAlerts_{true};
    MainMenuState mainMenuState_{};
    int newGameSelectedIndex_{0};
    bool titleIntroActive_{false};
    float titleIntroElapsedSeconds_{0.0F};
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
    int freeSetupStep_{0};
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
    int shopPreviewItemKind_{-1};
    int shopPreviewFloorStyle_{-1};
    FloorStyleKind equippedFloor_{FloorStyleKind::DefaultGray};
    std::array<bool, kHomeItemCount> ownedHomeItems_{};
    std::array<bool, kFloorStyleCount> ownedFloors_{true, false, false, false, false, false};
    std::array<HomeObjectPlacement, kHomePlacementCount> homePlacements_{GetDefaultHomePlacements()};
    float characterPosU_{3.0F};
    float characterPosV_{4.0F};
    bool isCharacterWalking_{false};
    std::vector<PointInt> characterWalkPath_;
    bool isHomeEditMode_{false};
    bool isHomeObjectsDrawerOpen_{false};
    float homeEditLoadingSeconds_{0.0F};
    HomeHudModal activeHomeHudModal_{HomeHudModal::None};
    float homeZoomLevel_{1.0F};
    int homePanOffsetX_{0};
    int homePanOffsetY_{0};
    int selectedEditObject_{-1};
    int lastEditedObject_{kHomePlacementLaptop};
    bool isHomeBuildMode_{false};
    bool builderShowLaptopChair_{false};
    bool builderFileMenuOpen_{false};
    bool builderRoomSetupOpen_{false};
    BuilderGridInputField builderGridFocusedField_{BuilderGridInputField::None};
    std::string builderGridInputText_;
    BuilderObjectCategory builderObjectCategory_{BuilderObjectCategory::All};
    bool builderGridVisible_{true};
    bool showObjectBoundsOverlay_{false};
    // EN: Isolated scene data containers per isometric view so visiting or building never overwrites PlayerHome
    // ES: Contenedores de datos aislados por vista isométrica para no sobrescribir la casa del jugador
    IsoRoomSceneData playerHomeSceneData_{};
    IsoRoomSceneData cityLocationSceneData_{};
    IsoRoomSceneData builderSceneData_{};
    bool creativeBuildFree_{false};
    HomeBuildCategory homeBuildCategory_{HomeBuildCategory::Structure};
    WallSegmentKind selectedWallTool_{WallSegmentKind::SolidWall};
    WallpaperStyleKind selectedWallpaper_{WallpaperStyleKind::CreamPlaster};
    TileFloorKind selectedTileFloor_{TileFloorKind::OakWood};
    HomeWallEdgeTarget hoveredBuildEdge_{};
    PointInt hoveredBuildTile_{0, 0};
    int homeGridWidth_{kHomeGridTiles};
    int homeGridDepth_{kHomeGridTiles};
    bool isRoomOpenArea_{false};
    std::array<std::array<TileFloorKind, kMaxHomeGridTiles>, kMaxHomeGridTiles> homeTileFloors_{};
    std::array<std::array<int, kMaxHomeGridTiles>, kMaxHomeGridTiles> homeCustomTileSprites_{};
    std::array<std::array<ColorRGBA, kMaxHomeGridTiles>, kMaxHomeGridTiles> homeTileTints_{};
    std::array<int, kHomePlacementCount> homeObjectCustomSprites_{};
    std::array<ColorRGBA, kHomePlacementCount> homeObjectTints_{};
    std::vector<CustomSpriteObjectPlacement> customSpriteObjects_{};
    int selectedCustomObjectIndex_{-1};
    BuilderEditTool activeEditTool_{BuilderEditTool::Move};
    int selectedColorSwatchIndex_{0};
    bool hasActivePaintStroke_{false};
    bool hasActiveEditToolStroke_{false};
    enum class EditStrokeTargetKind : std::uint8_t {
        None = 0,
        CustomSprite = 1,
        BuiltInObject = 2,
        Wall = 3,
        FloorTile = 4,
        FloorCell = 5
    };
    EditStrokeTargetKind editStrokeTarget_{EditStrokeTargetKind::None};
    int editStrokeAppliedCount_{0};
    IsoRoomSceneData paintStrokeBeforeState_{};
    PointInt lastStrokeTile_{-1, -1};
    HomeWallEdgeTarget lastStrokeEdge_{};
    bool hasWallDragLine_{false};
    PointInt wallDragStartVertex_{0, 0};
    PointInt wallDragEndVertex_{0, 0};
    HomeWallEdgeTarget wallDragInitialEdge_{};
    bool ApplyStructureToolToEdge(const HomeWallEdgeTarget& edgeTarget, bool showFeedback);
    bool ApplyHomeBuildToTile(int tileU, int tileV, bool isDragContinuation);
    bool DeleteBuilderElementAtTileOrWall(int roomOffsetX, int roomOffsetY, bool isDragContinuation);
    bool ColorBuilderElementAt(int roomOffsetX, int roomOffsetY, int pickedBuiltInObjectKind, bool isDragContinuation);
    std::vector<RoomEditCommand> undoStack_;
    std::vector<RoomEditCommand> redoStack_;
    ObjectClipboardEntry objectClipboard_{};
    std::vector<std::string> customSpriteNames_;
    std::vector<PixelImage> customSpriteImages_;
    std::vector<std::array<PixelImage, 4>> customSpriteDirectionalFrames_;
    int selectedCustomSpriteId_{0};
    CustomSpriteApplyTarget selectedCustomSpriteTarget_{CustomSpriteApplyTarget::FreeObject};
    std::array<std::array<HomeWallSegment, kMaxHomeGridTiles>, kHomeWallEdgeLines> homeWallsU_{};
    std::array<std::array<HomeWallSegment, kMaxHomeGridTiles>, kHomeWallEdgeLines> homeWallsV_{};
    int logDashboardTab_{0};
    int desktopWallpaperIndex_{0};
    bool desktopMenuOpen_{false};
    bool powerOffPromptOpen_{false};
    PointInt desktopMenuPos_{200, 120};
    DesktopAppKind openDesktopApp_{DesktopAppKind::None};
    int sopSelectedVertical_{0};
    int sopSelectedCase_{0};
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
    CityLocationKind selectedCityLocation_{CityLocationKind::Hospital};
    CityLocationKind hoveredCityLocation_{CityLocationKind::Hospital};
    bool hasHoveredCityLocation_{false};
    CityLocationKind currentCityLocation_{CityLocationKind::PlayerHome};
    CityLocationKind activeRoomLocation_{CityLocationKind::PlayerHome};
    std::string activeRoomTitleEs_{"Mi Casa"};
    std::string activeRoomTitleEn_{"My Home"};
    std::string cityArrivalMessage_;
    CustomerAI customerAi_{"assets/ai/qwen2.5-1.5b-instruct-abliterated-q4_k_m.gguf"};
    PhoneAudio phoneAudio_{true};
    MusicEngine menuMusicEngine_{};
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

    // EN: Pick the front-most wall edge or face under a room-space cursor position
    // ES: Selecciona el borde o cara de pared más frontal bajo una posición del cursor
    [[nodiscard]] HomeWallEdgeTarget FindBestWallEdgeAt(int roomOffsetX, int roomOffsetY,
                                                        bool requireExistingWall,
                                                        bool targetFloorPlaneOnly) const;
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
