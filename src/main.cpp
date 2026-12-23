#include "GameRenderer.hpp"
#include "PixelCanvas.hpp"
#include "RuntimeLogger.hpp"
#include "SupportGame.hpp"
#include "Types.hpp"
#include "WindowX11GL.hpp"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <thread>
#include <vector>

namespace {

using namespace PixelDesk;

// EN: Top-down hit-box dispatch with three-phase propagation and cancellation
// ES: Despacho top-down de zonas interactivas con propagación por fases y cancelación
void HandleMouseClick(SupportGame& game, const std::vector<UiHitBox>& hitBoxes,
                      UiDispatchEvent& dispatchEvent, const bool skipRoomStageTargets = false) {
    const PointInt clickPos = dispatchEvent.canvasPos;
    // EN: Iterate in reverse order so top-most overlays/modals take priority
    // ES: Itera en orden inverso para que los modales superiores tengan prioridad
    for (auto it = hitBoxes.rbegin(); it != hitBoxes.rend(); ++it) {
        if (it->targetKind == UiHitTargetKind::None ||
            !it->bounds.Contains(clickPos.posX, clickPos.posY)) {
            continue;
        }
        if (skipRoomStageTargets &&
            (it->targetKind == UiHitTargetKind::HomeInteractObject ||
             it->targetKind == UiHitTargetKind::HomeBuildApplyAt ||
             it->targetKind == UiHitTargetKind::HomeEditPlaceAt)) {
            continue;
        }
        dispatchEvent.StopPropagation();
        if (game.DispatchBuilderUiHitTarget(*it, clickPos)) {
            return;
        }
        switch (it->targetKind) {
            case UiHitTargetKind::TitleOpenFreeMode:
                game.OpenFreeModeSetup();
                return;
            case UiHitTargetKind::TitleOpenStoryMode:
                game.OpenStoryMode();
                return;
            case UiHitTargetKind::TitleStartQuickMatch:
                game.StartQuickMatch();
                return;
            case UiHitTargetKind::BackToTitle:
                game.ReturnToTitleScreen();
                return;
            case UiHitTargetKind::StorySelectCharacter:
                game.StartStoryCharacter(static_cast<StoryCharacter>(it->payloadValue));
                game.StartStoryDialogue(DialogueSceneKind::OnboardingTeamLeader);
                return;
            case UiHitTargetKind::FreeCycleName:
                game.CycleFreeName(it->payloadValue < 0 ? -1 : 1);
                return;
            case UiHitTargetKind::FreeCycleAvatar:
                game.CycleFreeAvatar();
                return;
            case UiHitTargetKind::FreeCycleGender:
                game.CycleFreeGender(it->payloadValue < 0 ? -1 : 1);
                return;
            case UiHitTargetKind::FreeCycleBodyShape:
                game.CycleFreeBodyShape(it->payloadValue < 0 ? -1 : 1);
                return;
            case UiHitTargetKind::FreeCycleSkinTone:
                game.CycleFreeSkinTone(it->payloadValue < 0 ? -1 : 1);
                return;
            case UiHitTargetKind::FreeCycleEyeColor:
                game.CycleFreeEyeColor(it->payloadValue < 0 ? -1 : 1);
                return;
            case UiHitTargetKind::FreeCycleHairStyle:
                game.CycleFreeHairStyle(it->payloadValue < 0 ? -1 : 1);
                return;
            case UiHitTargetKind::FreeCycleHairColor:
                game.CycleFreeHairColor(it->payloadValue < 0 ? -1 : 1);
                return;
            case UiHitTargetKind::FreeCycleOutfitStyle:
                game.CycleFreeOutfitStyle(it->payloadValue < 0 ? -1 : 1);
                return;
            case UiHitTargetKind::FreeCycleOutfitColor:
                game.CycleFreeOutfitColor(it->payloadValue < 0 ? -1 : 1);
                return;
            case UiHitTargetKind::FreeCyclePantsColor:
                game.CycleFreePantsColor(it->payloadValue < 0 ? -1 : 1);
                return;
            case UiHitTargetKind::FreeToggleAddToHome:
                game.ToggleFreeAddCharacterToHome();
                return;
            case UiHitTargetKind::FreeSetupNextStep:
                game.SetFreeSetupStep(1);
                return;
            case UiHitTargetKind::FreeSetupPrevStep:
                game.SetFreeSetupStep(0);
                return;
            case UiHitTargetKind::FreeSelectVertical:
                game.SetFreeVertical(static_cast<ServiceVertical>(it->payloadValue));
                return;
            case UiHitTargetKind::FreeCycleDemand:
                game.CycleFreeDemand();
                return;
            case UiHitTargetKind::FreeCycleMaxChats:
                game.CycleFreeMaxChats();
                return;
            case UiHitTargetKind::FreeCycleShiftMinutes:
                game.CycleFreeShiftMinutes();
                return;
            case UiHitTargetKind::FreeCycleSlaMinutes:
                game.CycleFreeSlaMinutes();
                return;
            case UiHitTargetKind::FreeCycleWorkDays:
                game.CycleFreeWorkDays();
                return;
            case UiHitTargetKind::FreeStartGame:
                game.StartFreeModeGame();
                game.StartStoryDialogue(DialogueSceneKind::OnboardingTeamLeader);
                return;
            case UiHitTargetKind::NavTab:
                game.SetNavTab(it->payloadValue);
                return;
            case UiHitTargetKind::QueueTicket:
                game.SelectTicketByIndex(it->payloadValue);
                return;
            case UiHitTargetKind::ArchivedTicket:
                game.SelectArchivedTicket(it->payloadValue);
                return;
            case UiHitTargetKind::QuickReply:
                game.SendQuickReply(static_cast<QuickReplyKind>(it->payloadValue));
                return;
            case UiHitTargetKind::InspectorTabBtn:
                game.SetInspectorTab(static_cast<InspectorTab>(it->payloadValue));
                return;
            case UiHitTargetKind::ActionBtn:
                game.ApplySupportAction(static_cast<SupportActionKind>(it->payloadValue));
                return;
            case UiHitTargetKind::MapFixPinBtn:
                game.ApplySupportAction(SupportActionKind::FixGpsPin);
                return;
            case UiHitTargetKind::MapToggleDebugBtn:
                game.ToggleMapDebugOverlay();
                return;
            case UiHitTargetKind::MapCyclePaletteBtn:
                game.CycleMapPalette();
                return;
            case UiHitTargetKind::MapZoomInBtn:
                game.ZoomMapIn();
                return;
            case UiHitTargetKind::MapZoomOutBtn:
                game.ZoomMapOut();
                return;
            case UiHitTargetKind::MapToggleRoutesBtn:
                game.CycleMapRouteMode();
                return;
            case UiHitTargetKind::CloseTicketBtn:
            case UiHitTargetKind::EndChatBtn:
                game.CloseSelectedTicket();
                return;
            case UiHitTargetKind::PauseToggleBtn:
                game.TogglePause();
                return;
            case UiHitTargetKind::ReturnMenuBtn:
                game.ReturnToMainMenu();
                return;
            case UiHitTargetKind::RestartShiftBtn:
                game.StartNextWorkWeek();
                return;
            case UiHitTargetKind::StartNextDayBtn:
                game.AdvanceToNextDay();
                return;
            case UiHitTargetKind::SendDraftBtn:
                game.SubmitDraftMessage();
                return;
            case UiHitTargetKind::ChatScrollUp:
                game.ScrollChat(-24);
                return;
            case UiHitTargetKind::ChatScrollDown:
                game.ScrollChat(24);
                return;
            case UiHitTargetKind::OpenPlayerHome:
                game.OpenPlayerHome();
                return;
            case UiHitTargetKind::LeaveHomeToCityMap:
                game.OpenCityMap();
                return;
            case UiHitTargetKind::BackToHomeFromCityMap:
                game.CloseCityMapToHome();
                return;
            case UiHitTargetKind::VisitCityLocation:
                game.TravelToCityLocation(static_cast<CityLocationKind>(it->payloadValue));
                return;
            case UiHitTargetKind::CityMapSelectLocation:
                game.SelectCityLocation(static_cast<CityLocationKind>(it->payloadValue));
                return;
            case UiHitTargetKind::EnterCityLocationRoom:
                game.OpenCityLocationView(game.GetCurrentCityLocation());
                return;
            case UiHitTargetKind::BuyHomeItem:
                (void)game.BuyHomeItem(static_cast<HomeItemKind>(it->payloadValue));
                return;
            case UiHitTargetKind::ShopPreviewItem:
                game.SelectShopPreviewItem(static_cast<HomeItemKind>(it->payloadValue));
                return;
            case UiHitTargetKind::ShopPreviewFloor:
                game.SelectShopPreviewFloor(static_cast<FloorStyleKind>(it->payloadValue));
                return;
            case UiHitTargetKind::BackFromHome:
                if (game.GetScreenState() == GameScreenState::HomeShop) {
                    game.CloseHomeShop();
                } else if (game.GetScreenState() == GameScreenState::SaveSlots) {
                    game.CloseSaveSlots();
                } else {
                    game.ClosePlayerHome();
                }
                return;
            case UiHitTargetKind::HomeSelectShopTab:
                game.SetHomeShopTab(it->payloadValue);
                return;
            case UiHitTargetKind::BuyOrEquipFloor:
                (void)game.BuyOrEquipFloor(static_cast<FloorStyleKind>(it->payloadValue));
                return;
            case UiHitTargetKind::OpenLoGFromHome:
                game.OpenLoGFromHome();
                return;
            case UiHitTargetKind::LoGFocusField:
                game.SetLoGFocusedField(it->payloadValue);
                return;
            case UiHitTargetKind::LoGSubmitClockIn:
                (void)game.SubmitLoGClockIn();
                return;
            case UiHitTargetKind::LoGSubmitLogin:
                (void)game.SubmitLoGLogin();
                return;
            case UiHitTargetKind::LoGForgotPassword:
                game.ShowLoGForgotPassword();
                return;
            case UiHitTargetKind::LoGTogglePunch:
                game.ToggleLoGClockPunch();
                return;
            case UiHitTargetKind::LoGDashboardTab:
                game.SetLoGDashboardTab(it->payloadValue);
                return;
            case UiHitTargetKind::LoGBackToHome:
                game.CloseLoGToHome();
                return;
            case UiHitTargetKind::OpenHomeMissionsModal:
                game.ToggleHomeHudModal(HomeHudModal::Missions);
                return;
            case UiHitTargetKind::OpenHomeCharacterModal:
                game.ToggleHomeHudModal(HomeHudModal::Character);
                return;
            case UiHitTargetKind::OpenHomeMatchModal:
                game.ToggleHomeHudModal(HomeHudModal::MatchOptions);
                return;
            case UiHitTargetKind::CloseHomeHudModal:
                game.CloseHomeHudModal();
                return;
            case UiHitTargetKind::OpenHomeShop:
                game.CloseHomeHudModal();
                game.OpenHomeShop();
                return;
            case UiHitTargetKind::OpenSaveSlots:
                game.CloseHomeHudModal();
                game.OpenSaveSlots();
                return;
            case UiHitTargetKind::SaveToSlot:
                (void)game.SaveCurrentGameToSlot(it->payloadValue);
                return;
            case UiHitTargetKind::LoadFromSlot:
                (void)game.LoadGameFromSlot(it->payloadValue);
                return;
            case UiHitTargetKind::DeleteSaveSlot:
                (void)game.DeleteSaveSlot(it->payloadValue);
                return;
            case UiHitTargetKind::QuickSaveSnapshot:
                game.CloseHomeHudModal();
                (void)game.SaveQuickSnapshot();
                return;
            case UiHitTargetKind::NewGameInSlot:
                game.StartNewGameInSlot(it->payloadValue);
                return;
            case UiHitTargetKind::TogglePhoneCallBtn:
                game.TogglePhoneCall();
                return;
            case UiHitTargetKind::ToggleMicRecordBtn:
                game.ToggleMicRecording();
                return;
            case UiHitTargetKind::OpenNewGameMenu:
                game.OpenNewGameMenu();
                return;
            case UiHitTargetKind::OpenCreationMode:
                game.OpenCreationMode();
                return;
            case UiHitTargetKind::OpenRoomBuilder:
                game.OpenRoomBuilderFromTitle();
                return;
            case UiHitTargetKind::OpenOptionsMenu:
                game.OpenOptionsMenu();
                return;
            case UiHitTargetKind::QuitGameBtn:
                game.RequestQuit();
                return;
            case UiHitTargetKind::ToggleAudioOption:
                game.ToggleAudioEnabled();
                return;
            case UiHitTargetKind::CycleCreationVertical:
                game.CycleCreationVertical();
                return;
            case UiHitTargetKind::CycleCreationScenario:
                game.CycleCreationScenario();
                return;
            case UiHitTargetKind::LaunchCreationTest:
                game.LaunchCreationScenario();
                return;
            case UiHitTargetKind::LogOutSupportBtn:
                game.LogOutSupportSession();
                return;
            case UiHitTargetKind::DesktopOpenLoG:
                game.OpenLoGFromHome();
                return;
            case UiHitTargetKind::DesktopOpenSuperSupport:
                game.OpenSuperSupportFromDesktop();
                return;
            case UiHitTargetKind::DesktopPowerOffPc:
                game.RequestPowerOffPrompt();
                return;
            case UiHitTargetKind::DesktopConfirmPowerOff:
                game.ConfirmPowerOffPc();
                return;
            case UiHitTargetKind::DesktopCancelPowerOff:
                game.CancelPowerOffPrompt();
                return;
            case UiHitTargetKind::ToggleSupportOnlineBtn:
                game.ToggleSupportOnline();
                return;
            case UiHitTargetKind::DialogueAdvanceBtn:
                game.AdvanceOrSkipDialogue();
                return;
            case UiHitTargetKind::DialogueSkipAllBtn:
                game.SkipEntireDialogue();
                return;
            case UiHitTargetKind::DialogueSelectChoice:
                game.SelectDialogueChoice(it->payloadValue);
                return;
            case UiHitTargetKind::OpenStoryDialogueBtn:
                game.StartStoryDialogue(game.GetCurrentWeekIndex() > 0
                                            ? DialogueSceneKind::WeeklyReview
                                            : DialogueSceneKind::WorkdayCheckIn);
                return;
            case UiHitTargetKind::DesktopOpenApp:
                game.ToggleDesktopApp(static_cast<DesktopAppKind>(it->payloadValue));
                return;
            case UiHitTargetKind::DesktopSelectSopVertical:
                game.SetSopSelectedVertical(it->payloadValue);
                return;
            case UiHitTargetKind::DesktopSelectSopCase:
                game.SetSopSelectedCase(it->payloadValue);
                return;
            case UiHitTargetKind::DesktopCalNavMonth:
                game.NavigateCalendarMonth(it->payloadValue);
                return;
            case UiHitTargetKind::DesktopCalNavYear:
                game.NavigateCalendarYear(it->payloadValue);
                return;
            case UiHitTargetKind::DesktopCalSelectDay:
                game.SelectCalendarDay(it->payloadValue);
                return;
            case UiHitTargetKind::DesktopCalAddEvent:
                game.AddCalendarEvent(game.GetCalendarEventDraft());
                return;
            case UiHitTargetKind::DesktopCalDeleteEvent:
                game.DeleteCalendarEvent(static_cast<std::size_t>(it->payloadValue));
                return;
            case UiHitTargetKind::DesktopNoteAdd:
                game.AddDesktopNote(game.GetDesktopNoteDraft());
                return;
            case UiHitTargetKind::DesktopNoteDelete:
                game.DeleteDesktopNote(static_cast<std::size_t>(it->payloadValue));
                return;
            case UiHitTargetKind::DesktopCalcButton:
                game.PressCalculatorButton(static_cast<char>(it->payloadValue));
                return;
            case UiHitTargetKind::EmailSelectMessage:
                game.SelectEmailByIndex(it->payloadValue);
                return;
            case UiHitTargetKind::EmailClaimPayment:
                game.ClaimSelectedEmailPayment();
                return;
            case UiHitTargetKind::BrowserSelectSite:
                game.SelectBrowserSite(it->payloadValue);
                return;
            case UiHitTargetKind::DismissPressAnyKey:
                game.DismissPressAnyKey();
                return;
            case UiHitTargetKind::SelectLanguageBtn:
                game.SelectLanguage(static_cast<GameLanguage>(it->payloadValue));
                return;
            case UiHitTargetKind::DesktopCycleWallpaper:
                game.CycleDesktopWallpaper();
                return;
            case UiHitTargetKind::DesktopWallpaperClick:
                game.CloseDesktopMenu();
                return;
            case UiHitTargetKind::DesktopSelectWallpaper:
                game.SetDesktopWallpaper(it->payloadValue);
                return;
            case UiHitTargetKind::OptionsTabBtn:
                game.SetOptionsTab(it->payloadValue);
                return;
            case UiHitTargetKind::CycleSystemOption:
                game.CycleSystemOption(static_cast<SystemOptionKind>(it->payloadValue));
                return;
            case UiHitTargetKind::None:
            default:
                break;
        }
    }
}

// EN: Handle keyboard shortcuts for rapid support desk operation
// ES: Maneja atajos de teclado para operación rápida del centro de soporte
void HandleKeyPress(SupportGame& game, const KeyCode keyCode) {
    if (keyCode == KeyCode::ToggleCheatConsole) {
        game.ToggleCheatConsole();
        return;
    }
    if (keyCode == KeyCode::ToggleObjectBoundsOverlay) {
        game.ToggleObjectBoundsOverlay();
        return;
    }
    if (keyCode == KeyCode::ToggleUiTheme) {
        game.CycleUiThemeStyle();
        return;
    }

    if (!game.IsCheatConsoleOpen() &&
        game.GetScreenState() == GameScreenState::RoomBuilder &&
        game.GetBuilderGridFocusedField() != SupportGame::BuilderGridInputField::None) {
        if (keyCode == KeyCode::Backspace) {
            game.BackspaceBuilderGridInput();
            return;
        }
        if (keyCode == KeyCode::Enter) {
            game.CommitBuilderGridInput();
            return;
        }
        if (keyCode == KeyCode::Tab) {
            const auto nextField = (game.GetBuilderGridFocusedField() == SupportGame::BuilderGridInputField::WidthX)
                ? SupportGame::BuilderGridInputField::DepthY
                : SupportGame::BuilderGridInputField::WidthX;
            game.FocusBuilderGridInput(nextField);
            return;
        }
        if (keyCode == KeyCode::Escape) {
            game.CancelBuilderGridInput();
            return;
        }
    }

    if (game.IsCheatConsoleOpen()) {
        if (keyCode == KeyCode::F3) {
        game.ToggleMapDebugOverlay();
        return;
    }
    if (keyCode == KeyCode::F4) {
        game.CycleMapPalette();
        return;
    }

    if (keyCode == KeyCode::Escape) {
            game.ToggleCheatConsole();
        } else if (keyCode == KeyCode::Backspace) {
            game.BackspaceCheatConsoleChar();
        } else if (keyCode == KeyCode::Enter) {
            game.SubmitCheatCommand();
        }
        return;
    }

    if (game.GetScreenState() == GameScreenState::PressAnyKey) {
        game.DismissPressAnyKey();
        return;
    }

    if (game.GetScreenState() == GameScreenState::TitleScreen) {
        if (game.IsTitleIntroActive()) {
            game.SkipTitleIntro();
            return;
        }
        if (game.HandleMainMenuKeyPressed(keyCode)) {
            return;
        }
    }

    if (game.GetScreenState() == GameScreenState::NewGameMenu) {
        if (game.HandleNewGameKeyPressed(keyCode)) {
            return;
        }
    }

    if (game.GetScreenState() == GameScreenState::VisualDialogue) {
        if (keyCode == KeyCode::Enter || keyCode == KeyCode::Space) {
            game.AdvanceOrSkipDialogue();
        } else if (keyCode == KeyCode::Digit1) {
            game.SelectDialogueChoice(0);
        } else if (keyCode == KeyCode::Digit2) {
            game.SelectDialogueChoice(1);
        } else if (keyCode == KeyCode::Digit3) {
            game.SelectDialogueChoice(2);
        } else if (keyCode == KeyCode::Escape) {
            game.SkipEntireDialogue();
        }
        return;
    }

    if (game.GetScreenState() == GameScreenState::PcDesktop) {
        if (keyCode == KeyCode::F3) {
        game.ToggleMapDebugOverlay();
        return;
    }
    if (keyCode == KeyCode::F4) {
        game.CycleMapPalette();
        return;
    }

    if (keyCode == KeyCode::Escape) {
            if (game.IsPowerOffPromptOpen()) {
                game.CancelPowerOffPrompt();
            } else if (game.GetOpenDesktopApp() != DesktopAppKind::None) {
                game.CloseDesktopApp();
            } else {
                game.RequestPowerOffPrompt();
            }
        } else if (keyCode == KeyCode::Backspace) {
            game.BackspaceDesktopTextChar();
        } else if (keyCode == KeyCode::Enter) {
            if (game.IsPowerOffPromptOpen()) {
                game.ConfirmPowerOffPc();
            } else {
                game.SubmitDesktopTextEntry();
            }
        }
        return;
    }

    if (game.GetScreenState() == GameScreenState::LoGClockIn) {
        if (keyCode == KeyCode::F3) {
        game.ToggleMapDebugOverlay();
        return;
    }
    if (keyCode == KeyCode::F4) {
        game.CycleMapPalette();
        return;
    }

    if (keyCode == KeyCode::Escape) {
            game.CloseLoGToHome();
        } else if (keyCode == KeyCode::Tab) {
            game.SetLoGFocusedField(game.GetLoGFocusedField() == 0 ? 1 : 0);
        } else if (keyCode == KeyCode::Backspace) {
            game.BackspaceLoGCharacter();
        } else if (keyCode == KeyCode::Enter) {
            (void)game.SubmitLoGLogin();
        }
        return;
    }

    if (game.GetScreenState() == GameScreenState::LoGDashboard) {
        if (keyCode == KeyCode::F3) {
        game.ToggleMapDebugOverlay();
        return;
    }
    if (keyCode == KeyCode::F4) {
        game.CycleMapPalette();
        return;
    }

    if (keyCode == KeyCode::Escape) {
            game.CloseLoGToHome();
        }
        return;
    }

    if (keyCode == KeyCode::F3) {
        game.ToggleMapDebugOverlay();
        return;
    }
    if (keyCode == KeyCode::F4) {
        game.CycleMapPalette();
        return;
    }

    if (IsIsoRoomScreenState(game.GetScreenState()) &&
        !(game.GetScreenState() == GameScreenState::RoomBuilder &&
          game.GetBuilderGridFocusedField() != SupportGame::BuilderGridInputField::None)) {
        const bool isAnyEditOrBuild = game.IsHomeEditMode() || game.IsHomeBuildMode();
        switch (keyCode) {
            case KeyCode::ZoomIn:  game.AdjustHomeZoom(0.25F); return;
            case KeyCode::ZoomOut: game.AdjustHomeZoom(-0.25F); return;
            case KeyCode::ToolMove:
                if (isAnyEditOrBuild) {
                    game.SelectBuilderEditTool(BuilderEditTool::Move);
                    return;
                }
                break;
            case KeyCode::ToolPan:
                if (isAnyEditOrBuild) {
                    game.SelectBuilderEditTool(BuilderEditTool::Pan);
                    return;
                }
                break;
            case KeyCode::RotateObject:
                if (isAnyEditOrBuild) {
                    if (game.GetSelectedEditObject() >= 0) {
                        game.RotateHeldHomeObject();
                    } else {
                        game.SelectBuilderEditTool(BuilderEditTool::Rotate);
                    }
                    return;
                }
                break;
            case KeyCode::Duplicate:
                if (isAnyEditOrBuild) {
                    (void)game.DuplicateSelectedObject();
                    return;
                }
                break;
            case KeyCode::Delete:
                if (isAnyEditOrBuild) {
                    if (game.GetSelectedEditObject() >= 0) {
                        (void)game.DeleteBuiltInHomeObject(game.GetSelectedEditObject());
                    } else {
                        game.SelectBuilderEditTool(BuilderEditTool::Delete);
                    }
                    return;
                }
                break;
            case KeyCode::Undo:
                if (isAnyEditOrBuild) {
                    (void)game.UndoRoomCommand();
                    return;
                }
                break;
            case KeyCode::Redo:
                if (isAnyEditOrBuild) {
                    (void)game.RedoRoomCommand();
                    return;
                }
                break;
            case KeyCode::LayerDown:
                if (game.IsHomeEditMode()) {
                    game.AdjustHeldHomeObjectLayer(-1);
                    return;
                }
                break;
            case KeyCode::LayerUp:
                if (game.IsHomeEditMode()) {
                    game.AdjustHeldHomeObjectLayer(1);
                    return;
                }
                break;
            default: break;
        }
    }

    if (keyCode == KeyCode::Escape) {
        if (IsIsoRoomScreenState(game.GetScreenState()) &&
            (game.IsHomeEditMode() || game.IsHomeBuildMode()) &&
            game.GetScreenState() == GameScreenState::PlayerHome) {
            if (game.IsHomeBuildMode()) {
                game.ToggleHomeBuildMode();
            } else {
                game.ToggleHomeEditMode();
            }
            return;
        }
        game.TogglePause();
        return;
    }
    if (game.GetScreenState() != GameScreenState::PlayingShift) {
        return;
    }

    if (keyCode == KeyCode::Backspace) {
        game.BackspaceDraftCharacter();
        return;
    }

    if (keyCode == KeyCode::Enter) {
        if (!game.GetDraftChatMessage().empty()) {
            game.SubmitDraftMessage();
        } else {
            game.CloseSelectedTicket();
        }
        return;
    }

    if (game.GetDraftChatMessage().empty()) {
        switch (keyCode) {
            case KeyCode::Digit1: game.SendQuickReply(QuickReplyKind::Greeting); return;
            case KeyCode::Digit2: game.SendQuickReply(QuickReplyKind::NeedInfo); return;
            case KeyCode::Digit3: game.SendQuickReply(QuickReplyKind::HoldOn); return;
            case KeyCode::Digit4: game.SendQuickReply(QuickReplyKind::VerifyLocation); return;
            case KeyCode::Digit5: game.SendQuickReply(QuickReplyKind::Empathy); return;
            case KeyCode::Digit6: game.SendQuickReply(QuickReplyKind::Closing); return;
            default: break;
        }
    }

    switch (keyCode) {
        case KeyCode::Up:     game.SelectTicketOffset(-1); break;
        case KeyCode::Down:   game.SelectTicketOffset(1); break;
        default: break;
    }
}

// EN: Ensure the process working directory points to the folder containing assets/images
// ES: Garantiza que el directorio de trabajo apunte a la carpeta que contiene assets/images
void EnsureAssetsWorkingDirectory(const char* executablePathArg) {
    namespace fs = std::filesystem;
    std::error_code fsError;
    if (fs::exists("assets/images", fsError)) {
        return;
    }
    if (executablePathArg == nullptr || executablePathArg[0] == '\0') {
        return;
    }
    const fs::path exeDir = fs::weakly_canonical(fs::path(executablePathArg), fsError).parent_path();
    if (fsError || exeDir.empty()) {
        return;
    }
    const fs::path candidateDirs[2] = {exeDir, exeDir.parent_path()};
    for (const fs::path& candidateDir : candidateDirs) {
        if (!candidateDir.empty() && fs::exists(candidateDir / "assets" / "images", fsError)) {
            fs::current_path(candidateDir, fsError);
            return;
        }
    }
}

} // namespace

int main(int argc, char* argv[]) {
    using namespace PixelDesk;
    EnsureAssetsWorkingDirectory(argc > 0 ? argv[0] : nullptr);
    RuntimeLogger::Initialize();
    try {

        WindowX11GL window("Super Support", kWindowWidth, kWindowHeight);
        PixelCanvas canvas(kCanvasWidth, kCanvasHeight);
        SupportGame game(20261120U);
        GameRenderer renderer;
        renderer.SetGpuHomeComposite(true);
        std::vector<UiHitBox> activeHitBoxes;

        auto previousTime = std::chrono::steady_clock::now();
        bool appliedFullscreen = game.IsFullscreenEnabled();
        int appliedScale = game.GetWindowScaleMultiplier();
        GameScreenState lastLoggedScreen = game.GetScreenState();
        bool isPanningHomeStage = false;
        PointInt lastHomePanMouse{};

        while (!window.ShouldClose() && !game.IsQuitRequested()) {
            const auto frameStart = std::chrono::steady_clock::now();
            const float deltaSeconds = std::chrono::duration<float>(frameStart - previousTime).count();
            previousTime = frameStart;
            const auto screenCode = static_cast<std::uint8_t>(game.GetScreenState());
            RuntimeLogger::ReportFrameSpikeIfSlow(deltaSeconds, screenCode);
            if (game.GetScreenState() != lastLoggedScreen) {
                lastLoggedScreen = game.GetScreenState();
                RuntimeLogger::WriteLine(
                    LogSeverity::Info, "Screen",
                    "Transitioned to screen state " + std::to_string(static_cast<int>(lastLoggedScreen)));
            }

            RuntimeLogger::RecordFrameHeartbeat(screenCode, "PollEvents");
            const std::vector<InputEvent> events = window.PollEvents();
            for (const InputEvent& event : events) {
                if (event.kind == InputEvent::Kind::MouseClick) {
                    UiDispatchEvent dispatch{EventPropagationPhase::Capture, event.canvasPos, true, false, false};

                    // EN: Phase 1 (Capture): system overlay or topmost floating UI intercepts and cancels propagation
                    // ES: Fase 1 (Captura): consola del sistema o UI flotante superior intercepta y cancela propagación
                    if (game.IsCheatConsoleOpen()) {
                        dispatch.Cancel();
                    }

                    if (!dispatch.cancelled && game.GetScreenState() == GameScreenState::TitleScreen) {
                        if (game.IsTitleIntroActive()) {
                            game.SkipTitleIntro();
                        } else {
                            game.HandleMainMenuMouseDown(event.canvasPos);
                        }
                        dispatch.StopPropagation();
                    }

                    const RectInt homeRoomPanel{kHomeRoomPanelX, kHomeRoomPanelY, kHomeRoomPanelW, kHomeRoomPanelH};
                    const bool isIsoRoom = IsIsoRoomScreenState(game.GetScreenState());
                    const bool wasFileMenuOpen = game.IsBuilderFileMenuOpen();
                    if (!dispatch.cancelled && isIsoRoom) {
                        HandleMouseClick(game, activeHitBoxes, dispatch, true);
                        if (wasFileMenuOpen && !dispatch.cancelled) {
                            game.CloseBuilderFileMenu();
                            dispatch.Cancel();
                        }
                        if (!dispatch.cancelled) {
                            game.CommitBuilderGridInput();
                        }
                    }

                    // EN: Phase 2 (Target): dispatch to topmost hit window / isometric stage object
                    // ES: Fase 2 (Objetivo): despacha a la ventana superior / objeto del escenario isométrico
                    if (!dispatch.cancelled) {
                        dispatch.phase = EventPropagationPhase::Target;
                        const bool hudModalOpen = (game.GetActiveHomeHudModal() != HomeHudModal::None) ||
                                                  game.IsHomeEditLoading();
                        if (!hudModalOpen && isIsoRoom && homeRoomPanel.Contains(event.canvasPos.posX, event.canvasPos.posY)) {
                            const int roomShiftX = game.GetHomeRoomStageShiftX();
                            const int roomShiftY = game.GetHomeRoomStageShiftY();
                            const PointInt roomPt = CanvasToHomeRoomOffset(
                                event.canvasPos.posX, event.canvasPos.posY,
                                game.GetHomeZoomLevel(), roomShiftX, roomShiftY);
                            if ((game.IsHomeEditMode() || game.IsHomeBuildMode()) &&
                                game.GetBuilderEditTool() == BuilderEditTool::Pan) {
                                isPanningHomeStage = true;
                                lastHomePanMouse = event.canvasPos;
                                dispatch.StopPropagation();
                            } else if (game.IsHomeBuildMode()) {
                                game.BeginPaintStroke();
                                game.ContinuePaintStrokeAt(roomPt.posX, roomPt.posY);
                                dispatch.StopPropagation();
                            } else if (game.IsHomeEditMode() &&
                                       (game.GetScreenState() == GameScreenState::RoomBuilder ||
                                        (game.GetSelectedEditObject() < 0 &&
                                         game.GetSelectedCustomObjectIndex() < 0))) {
                                const int pickedKind = renderer.PickHomeObjectAtPixel(
                                    game, roomPt.posX, roomPt.posY);
                                if (game.IsDragCapableEditTool()) {
                                    game.BeginEditToolStroke();
                                    game.ContinueEditToolStrokeAt(roomPt.posX, roomPt.posY, pickedKind);
                                } else {
                                    game.ApplyBuilderEditToolAt(roomPt.posX, roomPt.posY, pickedKind);
                                }
                                dispatch.StopPropagation();
                            } else if (!(game.IsHomeEditMode() && game.GetSelectedEditObject() >= 0)) {
                                const int pickedKind = renderer.PickHomeObjectAtPixel(
                                    game, roomPt.posX, roomPt.posY);
                                if (pickedKind >= 0 &&
                                    pickedKind != static_cast<int>(HomeItemKind::WovenRug) &&
                                    pickedKind != kHomePlacementCharacter) {
                                    game.InteractWithHomeObject(pickedKind);
                                    dispatch.StopPropagation();
                                }
                            }
                        }
                        if (!dispatch.cancelled) {
                            HandleMouseClick(game, activeHitBoxes, dispatch, false);
                        }
                        if (!dispatch.cancelled && !hudModalOpen && game.IsCharacterInHome() &&
                            !game.IsHomeBuildMode() && !game.IsHomeEditMode()) {
                            const int roomShiftX = game.GetHomeRoomStageShiftX();
                            const int roomShiftY = game.GetHomeRoomStageShiftY();
                            const PointInt roomPt = CanvasToHomeRoomOffset(
                                event.canvasPos.posX, event.canvasPos.posY,
                                game.GetHomeZoomLevel(), roomShiftX, roomShiftY);
                            if (game.CommandCharacterMoveToRoomOffset(roomPt.posX, roomPt.posY)) {
                                dispatch.StopPropagation();
                            }
                        }
                    }

                    // EN: Phase 3 (Bubble): allow active map viewport to handle unconsumed clicks
                    // ES: Fase 3 (Burbuja): permite que el viewport del mapa maneje clics no cancelados
                    if (!dispatch.cancelled) {
                        dispatch.phase = EventPropagationPhase::Bubble;
                        if (game.HandleMapMouseClick(event.canvasPos)) {
                            dispatch.StopPropagation();
                        }
                    }
                } else if (event.kind == InputEvent::Kind::MouseRightClick) {
                    if (game.GetScreenState() == GameScreenState::PcDesktop) {
                        game.ToggleDesktopMenuAt(event.canvasPos);
                    }
                } else if (event.kind == InputEvent::Kind::MouseMoved) {
                    if (game.GetScreenState() == GameScreenState::TitleScreen) {
                        game.HandleMainMenuMouseMove(event.canvasPos);
                    } else if (game.GetScreenState() == GameScreenState::NewGameMenu) {
                        RectInt storyRect{}, freeRect{}, quickRect{};
                        for (const UiHitBox& hb : activeHitBoxes) {
                            if (hb.targetKind == UiHitTargetKind::TitleOpenStoryMode) {
                                storyRect = hb.bounds;
                            } else if (hb.targetKind == UiHitTargetKind::TitleOpenFreeMode) {
                                freeRect = hb.bounds;
                            } else if (hb.targetKind == UiHitTargetKind::TitleStartQuickMatch) {
                                quickRect = hb.bounds;
                            }
                        }
                        game.HandleNewGameMouseMove(event.canvasPos, storyRect, freeRect, quickRect);
                    }
                    game.HandleMapMouseMove(event.canvasPos, event.leftButtonDown);
                    if (event.leftButtonDown && isPanningHomeStage) {
                        game.PanHomeStage(event.canvasPos.posX - lastHomePanMouse.posX,
                                          event.canvasPos.posY - lastHomePanMouse.posY);
                        lastHomePanMouse = event.canvasPos;
                    } else if (event.leftButtonDown &&
                        IsIsoRoomScreenState(game.GetScreenState()) &&
                        (game.HasActivePaintStroke() || game.HasActiveEditToolStroke())) {
                        bool overFloatingUi = false;
                        for (auto hitIter = activeHitBoxes.rbegin(); hitIter != activeHitBoxes.rend(); ++hitIter) {
                            if (hitIter->targetKind == UiHitTargetKind::HomeInteractObject ||
                                hitIter->targetKind == UiHitTargetKind::HomeBuildApplyAt ||
                                hitIter->targetKind == UiHitTargetKind::HomeEditPlaceAt) {
                                continue;
                            }
                            if (hitIter->bounds.Contains(event.canvasPos.posX, event.canvasPos.posY)) {
                                overFloatingUi = true;
                                break;
                            }
                        }
                        if (!overFloatingUi) {
                            const int roomShiftX = game.GetHomeRoomStageShiftX();
                            const int roomShiftY = game.GetHomeRoomStageShiftY();
                            const PointInt roomPt = CanvasToHomeRoomOffset(
                                event.canvasPos.posX, event.canvasPos.posY,
                                game.GetHomeZoomLevel(), roomShiftX, roomShiftY);
                            if (game.HasActivePaintStroke() && game.IsHomeBuildMode()) {
                                game.ContinuePaintStrokeAt(roomPt.posX, roomPt.posY);
                            } else if (game.HasActiveEditToolStroke() && game.IsHomeEditMode()) {
                                const int pickedKind = (game.GetBuilderEditTool() == BuilderEditTool::ColorTint)
                                    ? renderer.PickHomeObjectAtPixel(game, roomPt.posX, roomPt.posY)
                                    : -1;
                                game.ContinueEditToolStrokeAt(roomPt.posX, roomPt.posY, pickedKind);
                            }
                        }
                    }
                } else if (event.kind == InputEvent::Kind::MouseRelease) {
                    if (game.GetScreenState() == GameScreenState::TitleScreen) {
                        (void)game.HandleMainMenuMouseUp(event.canvasPos);
                    }
                    isPanningHomeStage = false;
                    game.EndPaintStroke();
                    game.EndEditToolStroke();
                } else if (event.kind == InputEvent::Kind::MouseWheel) {
                    bool overFloatingUi = game.IsCheatConsoleOpen() || game.IsTopWindowModal();
                    if (!overFloatingUi) {
                        for (auto hitIter = activeHitBoxes.rbegin(); hitIter != activeHitBoxes.rend(); ++hitIter) {
                            if (hitIter->targetKind == UiHitTargetKind::None ||
                                hitIter->targetKind == UiHitTargetKind::HomeInteractObject ||
                                hitIter->targetKind == UiHitTargetKind::HomeBuildApplyAt ||
                                hitIter->targetKind == UiHitTargetKind::HomeEditPlaceAt) {
                                continue;
                            }
                            if (hitIter->bounds.Contains(event.canvasPos.posX, event.canvasPos.posY)) {
                                overFloatingUi = true;
                                break;
                            }
                        }
                    }
                    if (!overFloatingUi) {
                        if (IsIsoRoomScreenState(game.GetScreenState())) {
                            game.AdjustHomeZoom(event.wheelDelta > 0 ? -0.25F : 0.25F);
                        } else if (!game.HandleMapMouseWheel(event.canvasPos, event.wheelDelta)) {
                            game.ScrollChat(event.wheelDelta);
                        }
                    }
                } else if (event.kind == InputEvent::Kind::KeyPressed) {
                    HandleKeyPress(game, event.keyCode);
                } else if (event.kind == InputEvent::Kind::FileDrop) {
                    if (IsIsoRoomScreenState(game.GetScreenState())) {
                        (void)game.RegisterCustomSpriteFromPath(event.droppedFilePath);
                    }
                } else if (event.kind == InputEvent::Kind::TextInput) {
                    if (game.IsCheatConsoleOpen()) {
                        game.AppendCheatConsoleChar(event.typedChar);
                    } else if (game.GetScreenState() == GameScreenState::RoomBuilder &&
                               game.GetBuilderGridFocusedField() != SupportGame::BuilderGridInputField::None) {
                        game.AppendBuilderGridInputChar(event.typedChar);
                    } else if (game.GetScreenState() == GameScreenState::PressAnyKey) {
                        game.DismissPressAnyKey();
                    } else if (game.GetScreenState() == GameScreenState::LoGClockIn) {
                        game.AppendLoGCharacter(event.typedChar);
                    } else if (game.GetScreenState() == GameScreenState::PcDesktop) {
                        game.AppendDesktopTextChar(event.typedChar);
                    } else {
                        const bool isQuickReplyDigit = game.GetDraftChatMessage().empty() &&
                                                       event.typedChar >= '1' && event.typedChar <= '6';
                        if (!isQuickReplyDigit) {
                            game.AppendDraftCharacter(event.typedChar);
                        }
                    }
                }
            }

            RuntimeLogger::RecordFrameHeartbeat(screenCode, "GameUpdate");
            game.Update(std::min(deltaSeconds, 0.1F));
            const int roomShiftX = game.GetHomeRoomStageShiftX();
            const int roomShiftY = game.GetHomeRoomStageShiftY();
            const PointInt currentMousePos = window.GetMouseCanvasPos();
            if (IsIsoRoomScreenState(game.GetScreenState()) &&
                game.IsHomeBuildMode()) {
                const PointInt roomPt = CanvasToHomeRoomOffset(
                    currentMousePos.posX, currentMousePos.posY,
                    game.GetHomeZoomLevel(), roomShiftX, roomShiftY);
                game.UpdateHomeBuildCursor(roomPt.posX, roomPt.posY);
            } else if (IsIsoRoomScreenState(game.GetScreenState()) &&
                game.IsHomeEditMode() &&
                game.GetSelectedEditObject() >= 0) {
                const PointInt roomPt = CanvasToHomeRoomOffset(
                    currentMousePos.posX, currentMousePos.posY,
                    game.GetHomeZoomLevel(), roomShiftX, roomShiftY);
                game.UpdateHomeEditCursor(roomPt.posX, roomPt.posY);
            }
            RuntimeLogger::RecordFrameHeartbeat(screenCode, "RendererRender");
            activeHitBoxes = renderer.Render(canvas, game, currentMousePos);
            const PixelCanvas* homeHiResPtr = IsIsoRoomScreenState(game.GetScreenState())
                ? &renderer.GetHomeRoomCanvas()
                : nullptr;
            const CityMapOverlayState cityOverlay{
                game.GetScreenState() == GameScreenState::CityMap,
                game.GetSelectedCityLocation(),
                game.GetHoveredCityLocation(),
                game.HasHoveredCityLocation(),
                game.GetAnimationClockSeconds()
            };
            RuntimeLogger::RecordFrameHeartbeat(screenCode, "WindowPresent");
            const int roomClipLeftPx = (game.GetScreenState() == GameScreenState::PlayerHome &&
                                        (game.IsHomeEditMode() || game.IsHomeBuildMode()) &&
                                        !game.IsHomeEditLoading())
                ? 178
                : 0;
            window.Present(canvas, &game.GetMapEngine(), &game.GetMapCamera(),
                           game.GetActiveMapPalette(), game.IsInspectorMapVisible(),
                           homeHiResPtr, game.GetHomeZoomLevel(),
                           cityOverlay.enabled ? &cityOverlay : nullptr, roomShiftX,
                           renderer.GetGpuAtlasQuads(), renderer.GetAtlasSourceSprites(),
                           renderer.ConsumeAtlasDirtyFlag(), roomShiftY, roomClipLeftPx);

            RuntimeLogger::RecordFrameHeartbeat(screenCode, "VideoSettings");
            if (game.IsFullscreenEnabled() != appliedFullscreen) {
                appliedFullscreen = game.IsFullscreenEnabled();
                window.SetFullscreen(appliedFullscreen);
            }
            if (!appliedFullscreen && game.GetWindowScaleMultiplier() != appliedScale) {
                appliedScale = game.GetWindowScaleMultiplier();
                window.SetWindowSize(kCanvasWidth * appliedScale, kCanvasHeight * appliedScale);
            }
            window.SetVideoSettings(
                game.GetVideoAspectMode(),
                game.IsSmoothVideoFilter(),
                game.IsVsyncEnabled());

            RuntimeLogger::RecordFrameHeartbeat(screenCode, "FrameSleep");
            const auto targetDuration = std::chrono::microseconds(1000000 / std::max(30, game.GetTargetFps()));
            const auto frameElapsed = std::chrono::steady_clock::now() - frameStart;
            if (frameElapsed < targetDuration) {
                std::this_thread::sleep_for(targetDuration - frameElapsed);
            }
        }
        RuntimeLogger::Shutdown(window.ShouldClose() ? "Window closed by user (WM_DELETE / WM_CLOSE)" : "Quit requested by game");
        return 0;
    } catch (const std::exception& ex) {
        RuntimeLogger::WriteLine(LogSeverity::Fatal, "Main", ex.what());
        RuntimeLogger::Shutdown("Terminated due to std::exception");
        std::cerr << "Fatal error: " << ex.what() << "\n";
        return 1;
    } catch (...) {
        RuntimeLogger::WriteLine(LogSeverity::Fatal, "Main", "Unknown unhandled exception");
        RuntimeLogger::Shutdown("Terminated due to unknown exception");
        return 1;
    }
}
