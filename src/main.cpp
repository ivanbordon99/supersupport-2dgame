#include "GameRenderer.hpp"
#include "PixelCanvas.hpp"
#include "SupportGame.hpp"
#include "Types.hpp"
#include "WindowX11GL.hpp"

#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

namespace {

using namespace PixelDesk;

// EN: Dispatch a mouse click against the hit-boxes generated in the last frame
// ES: Despacha un clic de ratón contra las zonas interactivas del último fotograma
void HandleMouseClick(SupportGame& game, const std::vector<UiHitBox>& hitBoxes,
                      const PointInt clickPos) {
    // EN: Iterate in reverse order so top-most overlays/modals take priority
    // ES: Itera en orden inverso para que los modales superiores tengan prioridad
    for (auto it = hitBoxes.rbegin(); it != hitBoxes.rend(); ++it) {
        if (!it->bounds.Contains(clickPos.posX, clickPos.posY)) {
            continue;
        }
        switch (it->targetKind) {
            case UiHitTargetKind::TitleOpenFreeMode:
                game.OpenFreeModeSetup();
                return;
            case UiHitTargetKind::TitleOpenStoryMode:
                game.OpenStoryMode();
                return;
            case UiHitTargetKind::BackToTitle:
                game.ReturnToTitleScreen();
                return;
            case UiHitTargetKind::StorySelectCharacter:
                game.StartStoryCharacter(static_cast<StoryCharacter>(it->payloadValue));
                return;
            case UiHitTargetKind::FreeCycleName:
                game.CycleFreeName();
                return;
            case UiHitTargetKind::FreeCycleAvatar:
                game.CycleFreeAvatar();
                return;
            case UiHitTargetKind::FreeCycleGender:
                game.CycleFreeGender();
                return;
            case UiHitTargetKind::FreeCycleBodyShape:
                game.CycleFreeBodyShape();
                return;
            case UiHitTargetKind::FreeCycleSkinTone:
                game.CycleFreeSkinTone();
                return;
            case UiHitTargetKind::FreeCycleHairStyle:
                game.CycleFreeHairStyle();
                return;
            case UiHitTargetKind::FreeCycleHairColor:
                game.CycleFreeHairColor();
                return;
            case UiHitTargetKind::FreeCycleOutfitStyle:
                game.CycleFreeOutfitStyle();
                return;
            case UiHitTargetKind::FreeCycleOutfitColor:
                game.CycleFreeOutfitColor();
                return;
            case UiHitTargetKind::FreeCyclePantsColor:
                game.CycleFreePantsColor();
                return;
            case UiHitTargetKind::FreeToggleAddToHome:
                game.ToggleFreeAddCharacterToHome();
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
                return;
            case UiHitTargetKind::NavTab:
                game.SetNavTab(it->payloadValue);
                return;
            case UiHitTargetKind::QueueTicket:
                game.SelectTicketByIndex(it->payloadValue);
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
                game.StartShift(game.GetActiveVertical());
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
            case UiHitTargetKind::BuyHomeItem:
                (void)game.BuyHomeItem(static_cast<HomeItemKind>(it->payloadValue));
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
            case UiHitTargetKind::OpenHomeShop:
                game.OpenHomeShop();
                return;
            case UiHitTargetKind::HomeInteractObject:
                game.InteractWithHomeObject(it->payloadValue);
                return;
            case UiHitTargetKind::OpenSaveSlots:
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
                game.PowerOffPcToHome();
                return;
            case UiHitTargetKind::ToggleSupportOnlineBtn:
                game.ToggleSupportOnline();
                return;
            case UiHitTargetKind::ToggleHomeEditBtn:
                game.ToggleHomeEditMode();
                return;
            case UiHitTargetKind::ResetHomeLayoutBtn:
                game.ResetHomePlacements();
                return;
            case UiHitTargetKind::HomeEditPlaceAt:
                game.PlaceHeldHomeObject(clickPos.posX - 28, clickPos.posY - 62);
                return;
            case UiHitTargetKind::RotateHeldHomeObject:
                game.RotateHeldHomeObject();
                return;
            case UiHitTargetKind::BringHomeObjectForward:
                game.AdjustHeldHomeObjectLayer(1);
                return;
            case UiHitTargetKind::SendHomeObjectBackward:
                game.AdjustHeldHomeObjectLayer(-1);
                return;
            case UiHitTargetKind::DesktopOpenApp:
                game.ToggleDesktopApp(static_cast<DesktopAppKind>(it->payloadValue));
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
                break;
        }
    }
}

// EN: Handle keyboard shortcuts for rapid support desk operation
// ES: Maneja atajos de teclado para operación rápida del centro de soporte
void HandleKeyPress(SupportGame& game, const KeyCode keyCode) {
    if (game.GetScreenState() == GameScreenState::PressAnyKey) {
        game.DismissPressAnyKey();
        return;
    }

    if (game.GetScreenState() == GameScreenState::PcDesktop) {
        if (keyCode == KeyCode::Escape) {
            if (game.GetOpenDesktopApp() != DesktopAppKind::None) {
                game.CloseDesktopApp();
            } else {
                game.PowerOffPcToHome();
            }
        } else if (keyCode == KeyCode::Backspace) {
            game.BackspaceDesktopTextChar();
        } else if (keyCode == KeyCode::Enter) {
            game.SubmitDesktopTextEntry();
        }
        return;
    }

    if (game.GetScreenState() == GameScreenState::LoGClockIn) {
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
        if (keyCode == KeyCode::Escape) {
            game.CloseLoGToHome();
        }
        return;
    }

    if (keyCode == KeyCode::Escape) {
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

} // namespace

int main() {
    try {
        using namespace PixelDesk;

        WindowX11GL window("Super Support", kWindowWidth, kWindowHeight);
        PixelCanvas canvas(kCanvasWidth, kCanvasHeight);
        SupportGame game(20261120U);
        GameRenderer renderer;
        std::vector<UiHitBox> activeHitBoxes;

        auto previousTime = std::chrono::steady_clock::now();
        bool appliedFullscreen = game.IsFullscreenEnabled();
        int appliedScale = game.GetWindowScaleMultiplier();

        while (!window.ShouldClose() && !game.IsQuitRequested()) {
            const auto frameStart = std::chrono::steady_clock::now();
            const float deltaSeconds = std::chrono::duration<float>(frameStart - previousTime).count();
            previousTime = frameStart;

            const std::vector<InputEvent> events = window.PollEvents();
            for (const InputEvent& event : events) {
                if (event.kind == InputEvent::Kind::MouseClick) {
                    const RectInt homeRoomPanel{16, 54, 304, 294};
                    if (game.GetScreenState() == GameScreenState::PlayerHome &&
                        !(game.IsHomeEditMode() && game.GetSelectedEditObject() >= 0) &&
                        homeRoomPanel.Contains(event.canvasPos.posX, event.canvasPos.posY)) {
                        const int pickedKind = renderer.PickHomeObjectAtPixel(
                            game, event.canvasPos.posX - 28, event.canvasPos.posY - 62);
                        if (pickedKind >= 0) {
                            game.InteractWithHomeObject(pickedKind);
                        }
                    } else {
                        HandleMouseClick(game, activeHitBoxes, event.canvasPos);
                    }
                } else if (event.kind == InputEvent::Kind::MouseRightClick) {
                    if (game.GetScreenState() == GameScreenState::PcDesktop) {
                        game.ToggleDesktopMenuAt(event.canvasPos);
                    }
                } else if (event.kind == InputEvent::Kind::MouseWheel) {
                    game.ScrollChat(event.wheelDelta);
                } else if (event.kind == InputEvent::Kind::KeyPressed) {
                    HandleKeyPress(game, event.keyCode);
                } else if (event.kind == InputEvent::Kind::TextInput) {
                    if (game.GetScreenState() == GameScreenState::PressAnyKey) {
                        game.DismissPressAnyKey();
                    } else if (game.GetScreenState() == GameScreenState::PlayerHome &&
                        game.IsHomeEditMode() &&
                        (event.typedChar == 'r' || event.typedChar == 'R')) {
                        game.RotateHeldHomeObject();
                    } else if (game.GetScreenState() == GameScreenState::PlayerHome &&
                               game.IsHomeEditMode() &&
                               (event.typedChar == 'q' || event.typedChar == 'Q')) {
                        game.AdjustHeldHomeObjectLayer(-1);
                    } else if (game.GetScreenState() == GameScreenState::PlayerHome &&
                               game.IsHomeEditMode() &&
                               (event.typedChar == 'e' || event.typedChar == 'E')) {
                        game.AdjustHeldHomeObjectLayer(1);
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

            game.Update(std::min(deltaSeconds, 0.1F));
            const PointInt currentMousePos = window.GetMouseCanvasPos();
            if (game.GetScreenState() == GameScreenState::PlayerHome &&
                game.IsHomeEditMode() &&
                game.GetSelectedEditObject() >= 0) {
                game.UpdateHomeEditCursor(currentMousePos.posX - 28, currentMousePos.posY - 62);
            }
            activeHitBoxes = renderer.Render(canvas, game, currentMousePos);
            window.Present(canvas);

            if (game.IsFullscreenEnabled() != appliedFullscreen) {
                appliedFullscreen = game.IsFullscreenEnabled();
                window.SetFullscreen(appliedFullscreen);
            }
            if (!appliedFullscreen && game.GetWindowScaleMultiplier() != appliedScale) {
                appliedScale = game.GetWindowScaleMultiplier();
                window.SetWindowSize(kCanvasWidth * appliedScale, kCanvasHeight * appliedScale);
            }

            const auto targetDuration = std::chrono::microseconds(1000000 / std::max(30, game.GetTargetFps()));
            const auto frameElapsed = std::chrono::steady_clock::now() - frameStart;
            if (frameElapsed < targetDuration) {
                std::this_thread::sleep_for(targetDuration - frameElapsed);
            }
        }
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << "\n";
        return 1;
    }
}
