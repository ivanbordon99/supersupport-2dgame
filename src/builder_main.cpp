#include "GameRenderer.hpp"
#include "PixelCanvas.hpp"
#include "RuntimeLogger.hpp"
#include "SupportGame.hpp"
#include "Types.hpp"
#include "WindowX11GL.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <thread>
#include <vector>

namespace {

using namespace PixelDesk;

// EN: Ensure the working directory contains assets/images regardless of launch path
// ES: Garantiza que el directorio de trabajo contenga assets/images sin importar la ruta de lanzamiento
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

// EN: Top-down hit-box dispatch for standalone Room/Place Builder with propagation cancellation
// ES: Despacho top-down para el Constructor independiente con cancelación de propagación
void HandleBuilderMouseClick(SupportGame& game, const std::vector<UiHitBox>& hitBoxes,
                             UiDispatchEvent& dispatchEvent, const bool skipRoomStageTargets = false) {
    const PointInt clickPos = dispatchEvent.canvasPos;
    // EN: Iterate in reverse order so top-most floating UI controls take priority
    // ES: Itera en orden inverso para dar prioridad a los controles flotantes superiores
    for (auto hitIter = hitBoxes.rbegin(); hitIter != hitBoxes.rend(); ++hitIter) {
        if (hitIter->targetKind == UiHitTargetKind::None ||
            !hitIter->bounds.Contains(clickPos.posX, clickPos.posY)) {
            continue;
        }
        if (skipRoomStageTargets &&
            (hitIter->targetKind == UiHitTargetKind::HomeInteractObject ||
             hitIter->targetKind == UiHitTargetKind::HomeBuildApplyAt ||
             hitIter->targetKind == UiHitTargetKind::HomeEditPlaceAt)) {
            continue;
        }
        dispatchEvent.StopPropagation();
        if (hitIter->targetKind != UiHitTargetKind::FocusBuilderGridWidthX &&
            hitIter->targetKind != UiHitTargetKind::FocusBuilderGridDepthY) {
            game.CommitBuilderGridInput();
        }
        switch (hitIter->targetKind) {
            case UiHitTargetKind::FocusBuilderGridWidthX:
                game.FocusBuilderGridInput(SupportGame::BuilderGridInputField::WidthX);
                return;
            case UiHitTargetKind::FocusBuilderGridDepthY:
                game.FocusBuilderGridInput(SupportGame::BuilderGridInputField::DepthY);
                return;
            case UiHitTargetKind::SelectBuilderObjectCategory:
                game.SelectBuilderObjectCategory(hitIter->payloadValue);
                return;
            case UiHitTargetKind::ToggleBuilderGridVisible:
                game.ToggleBuilderGridVisible();
                return;
            case UiHitTargetKind::ToggleBuilderFileMenu:
                game.ToggleBuilderFileMenu();
                return;
            case UiHitTargetKind::NewBuilderFile:
                game.CloseBuilderFileMenu();
                game.NewStandaloneBuilderFile();
                return;
            case UiHitTargetKind::SaveExternalRoomFile:
                game.CloseBuilderFileMenu();
                (void)game.SaveActiveRoomToExternalFile();
                return;
            case UiHitTargetKind::ReloadExternalRoomFile:
                game.CloseBuilderFileMenu();
                (void)game.ReloadActiveRoomFromExternalFile();
                return;
            case UiHitTargetKind::CycleExternalRoomPlace:
                game.CycleActiveRoomLocation();
                return;
            case UiHitTargetKind::ToggleHomeEditBtn:
                game.ToggleHomeEditMode();
                return;
            case UiHitTargetKind::ToggleHomeObjectsDrawer:
                game.ToggleHomeObjectsDrawer();
                return;
            case UiHitTargetKind::ToggleHomeBuildBtn:
                game.ToggleHomeBuildMode();
                return;
            case UiHitTargetKind::ToggleCreativeBuildFree:
                game.ToggleCreativeBuildFree();
                return;
            case UiHitTargetKind::HomeZoomInBtn:
                game.AdjustHomeZoom(0.25F);
                return;
            case UiHitTargetKind::HomeZoomOutBtn:
                game.AdjustHomeZoom(-0.25F);
                return;
            case UiHitTargetKind::RoomSizeDecWidth:
                game.SetRoomGridSize(game.GetHomeGridWidth() - 1, game.GetHomeGridDepth());
                return;
            case UiHitTargetKind::RoomSizeIncWidth:
                game.SetRoomGridSize(game.GetHomeGridWidth() + 1, game.GetHomeGridDepth());
                return;
            case UiHitTargetKind::RoomSizeDecDepth:
                game.SetRoomGridSize(game.GetHomeGridWidth(), game.GetHomeGridDepth() - 1);
                return;
            case UiHitTargetKind::RoomSizeIncDepth:
                game.SetRoomGridSize(game.GetHomeGridWidth(), game.GetHomeGridDepth() + 1);
                return;
            case UiHitTargetKind::RoomSizeSetPreset:
                game.SetRoomGridSize(hitIter->payloadValue, hitIter->payloadValue);
                return;
            case UiHitTargetKind::ToggleRoomOpenArea:
                game.ToggleRoomOpenArea();
                return;
            case UiHitTargetKind::ApplyRoomTemplate:
                game.ApplyRoomPlaceTemplate(hitIter->payloadValue);
                return;
            case UiHitTargetKind::HomeBuildSelectCategory:
                game.SelectHomeBuildCategory(static_cast<HomeBuildCategory>(hitIter->payloadValue));
                return;
            case UiHitTargetKind::HomeBuildSelectTool:
                game.SelectHomeBuildTool(hitIter->payloadValue);
                return;
            case UiHitTargetKind::HomeBuildApplyAt: {
                constexpr int roomShiftX = 88;
                const PointInt roomPoint = CanvasToHomeRoomOffset(
                    clickPos.posX, clickPos.posY, game.GetHomeZoomLevel(), roomShiftX);
                game.BeginPaintStroke();
                game.ContinuePaintStrokeAt(roomPoint.posX, roomPoint.posY);
                return;
            }
            case UiHitTargetKind::HomeBuildFillAll:
                game.ApplyHomeBuildFillAll();
                return;
            case UiHitTargetKind::ImportCustomSpriteFile:
                (void)game.ImportCustomSpriteWithDialog();
                return;
            case UiHitTargetKind::RefreshCustomSprites:
                game.RefreshCustomSprites();
                return;
            case UiHitTargetKind::SelectCustomSpriteSlot:
                game.SelectCustomSpriteSlot(hitIter->payloadValue);
                return;
            case UiHitTargetKind::SelectCustomSpriteTarget:
                game.SelectCustomSpriteTarget(static_cast<CustomSpriteApplyTarget>(hitIter->payloadValue));
                return;
            case UiHitTargetKind::SelectPlacedCustomSpriteObject:
                game.SelectPlacedCustomSpriteObject(hitIter->payloadValue);
                return;
            case UiHitTargetKind::DeleteCustomSpriteObject:
                game.DeleteSelectedCustomSpriteObject();
                return;
            case UiHitTargetKind::BuilderUndo:
                (void)game.UndoRoomCommand();
                return;
            case UiHitTargetKind::BuilderRedo:
                (void)game.RedoRoomCommand();
                return;
            case UiHitTargetKind::BuilderSelectEditTool:
                game.SelectBuilderEditTool(static_cast<BuilderEditTool>(hitIter->payloadValue));
                return;
            case UiHitTargetKind::BuilderSelectColorSwap:
                game.SelectBuilderColorSwatch(hitIter->payloadValue);
                return;
            case UiHitTargetKind::BuilderCopyObject:
                (void)game.CopySelectedObject();
                return;
            case UiHitTargetKind::BuilderPasteObject:
                (void)game.PasteCopiedObject();
                return;
            case UiHitTargetKind::BuilderDuplicateObject:
                (void)game.DuplicateSelectedObject();
                return;
            case UiHitTargetKind::ResetHomeLayoutBtn:
                game.ResetHomePlacements();
                return;
            case UiHitTargetKind::BuilderSelectCatalogObject:
            case UiHitTargetKind::HomeInteractObject:
                game.InteractWithHomeObject(hitIter->payloadValue);
                return;
            case UiHitTargetKind::HomeEditPlaceAt: {
                constexpr int roomShiftX = 88;
                const PointInt roomPoint = CanvasToHomeRoomOffset(
                    clickPos.posX, clickPos.posY, game.GetHomeZoomLevel(), roomShiftX);
                game.PlaceHeldHomeObject(roomPoint.posX, roomPoint.posY);
                return;
            }
            case UiHitTargetKind::RotateHeldHomeObject:
                game.RotateHeldHomeObject();
                return;
            case UiHitTargetKind::BringHomeObjectForward:
                game.AdjustHeldHomeObjectLayer(1);
                return;
            case UiHitTargetKind::SendHomeObjectBackward:
                game.AdjustHeldHomeObjectLayer(-1);
                return;
            case UiHitTargetKind::BackFromHome:
            case UiHitTargetKind::QuitGameBtn:
                game.RequestQuit();
                return;
            default:
                return;
        }
    }
}

// EN: Handle keyboard shortcuts for rapid place creation and object editing
// ES: Maneja atajos de teclado para creación rápida de lugares y edición de objetos
void HandleBuilderKeyPress(SupportGame& game, const KeyCode keyCode) {
    if (game.GetBuilderGridFocusedField() != SupportGame::BuilderGridInputField::None) {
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
    if (keyCode == KeyCode::Undo) {
        (void)game.UndoRoomCommand();
        return;
    }
    if (keyCode == KeyCode::Redo) {
        (void)game.RedoRoomCommand();
        return;
    }
    if (keyCode == KeyCode::Copy) {
        (void)game.CopySelectedObject();
        return;
    }
    if (keyCode == KeyCode::Paste) {
        (void)game.PasteCopiedObject();
        return;
    }
    if (keyCode == KeyCode::Duplicate) {
        (void)game.DuplicateSelectedObject();
        return;
    }
    if (keyCode == KeyCode::Delete) {
        game.DeleteSelectedCustomSpriteObject();
        return;
    }
    if (keyCode == KeyCode::Escape) {
        if (game.IsHomeObjectsDrawerOpen()) {
            game.ToggleHomeObjectsDrawer();
        } else if (game.IsHomeEditMode()) {
            game.ToggleHomeEditMode();
        } else {
            game.RequestQuit();
        }
        return;
    }
}

} // namespace

int main(int argc, char* argv[]) {
    using namespace PixelDesk;
    EnsureAssetsWorkingDirectory(argc > 0 ? argv[0] : nullptr);
    RuntimeLogger::Initialize();
    try {
        // EN: Launch external Place Builder directly in RoomBuilder mode without any game session
        // ES: Inicia el Constructor de Lugares externo directo en RoomBuilder sin partida ni menús
        WindowX11GL window("Super Support - Place Builder", kWindowWidth, kWindowHeight);
        PixelCanvas canvas(kCanvasWidth, kCanvasHeight);
        SupportGame game(20261207U);
        game.SetAudioEnabled(false);
        game.OpenRoomBuilderFromTitle(BuilderBaseKind::EmptyMap);

        GameRenderer renderer;
        renderer.SetGpuHomeComposite(true);
        std::vector<UiHitBox> activeHitBoxes;

        auto previousTime = std::chrono::steady_clock::now();
        bool appliedFullscreen = game.IsFullscreenEnabled();
        int appliedScale = game.GetWindowScaleMultiplier();

        while (!window.ShouldClose() && !game.IsQuitRequested()) {
            const auto frameStart = std::chrono::steady_clock::now();
            const float deltaSeconds = std::chrono::duration<float>(frameStart - previousTime).count();
            previousTime = frameStart;
            RuntimeLogger::RecordFrameHeartbeat(
                static_cast<std::uint8_t>(game.GetScreenState()), "PlaceBuilderFrame");

            const std::vector<InputEvent> events = window.PollEvents();
            for (const InputEvent& event : events) {
                if (event.kind == InputEvent::Kind::MouseClick) {
                    UiDispatchEvent dispatch{EventPropagationPhase::Capture, event.canvasPos, true, false, false};

                    // EN: Phase 1 (Capture): top-down floating UI controls intercept and cancel propagation
                    // ES: Fase 1 (Captura): controles flotantes superiores interceptan y cancelan propagación
                    const bool wasFileMenuOpen = game.IsBuilderFileMenuOpen();
                    HandleBuilderMouseClick(game, activeHitBoxes, dispatch, true);
                    if (wasFileMenuOpen && !dispatch.cancelled) {
                        game.CloseBuilderFileMenu();
                        dispatch.Cancel();
                    }
                    if (!dispatch.cancelled) {
                        game.CommitBuilderGridInput();
                    }

                    // EN: Phase 2 (Target): active builder tool / edit tool / object picker on stage
                    // ES: Fase 2 (Objetivo): herramienta de construcción, edición o selección en el escenario
                    if (!dispatch.cancelled) {
                        dispatch.phase = EventPropagationPhase::Target;
                        const RectInt homeRoomPanel{0, 0, kCanvasWidth, kCanvasHeight};
                        if (homeRoomPanel.Contains(event.canvasPos.posX, event.canvasPos.posY)) {
                            constexpr int roomShiftX = 88;
                            const PointInt roomPoint = CanvasToHomeRoomOffset(
                                event.canvasPos.posX, event.canvasPos.posY, game.GetHomeZoomLevel(), roomShiftX);
                            if (game.IsHomeBuildMode()) {
                                game.BeginPaintStroke();
                                game.ContinuePaintStrokeAt(roomPoint.posX, roomPoint.posY);
                                dispatch.StopPropagation();
                            } else if (game.IsHomeEditMode()) {
                                const int pickedKind = renderer.PickHomeObjectAtPixel(
                                    game, roomPoint.posX, roomPoint.posY);
                                game.ApplyBuilderEditToolAt(roomPoint.posX, roomPoint.posY, pickedKind);
                                dispatch.StopPropagation();
                            } else {
                                const int pickedKind = renderer.PickHomeObjectAtPixel(
                                    game, roomPoint.posX, roomPoint.posY);
                                if (pickedKind >= 0) {
                                    game.InteractWithHomeObject(pickedKind);
                                    dispatch.StopPropagation();
                                }
                            }
                        }
                    }

                    // EN: Phase 3 (Bubble): fallback to remaining stage hit-boxes if not cancelled
                    // ES: Fase 3 (Burbuja): respaldo a hit-boxes restantes si no fue cancelado
                    if (!dispatch.cancelled) {
                        dispatch.phase = EventPropagationPhase::Bubble;
                        HandleBuilderMouseClick(game, activeHitBoxes, dispatch, false);
                    }
                } else if (event.kind == InputEvent::Kind::MouseMoved) {
                    if (event.leftButtonDown && game.IsHomeBuildMode()) {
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
                            constexpr int roomShiftX = 88;
                            const PointInt roomPoint = CanvasToHomeRoomOffset(
                                event.canvasPos.posX, event.canvasPos.posY, game.GetHomeZoomLevel(), roomShiftX);
                            game.ContinuePaintStrokeAt(roomPoint.posX, roomPoint.posY);
                        }
                    }
                } else if (event.kind == InputEvent::Kind::MouseRelease) {
                    game.EndPaintStroke();
                } else if (event.kind == InputEvent::Kind::MouseWheel) {
                    game.AdjustHomeZoom(event.wheelDelta > 0 ? -0.25F : 0.25F);
                } else if (event.kind == InputEvent::Kind::KeyPressed) {
                    HandleBuilderKeyPress(game, event.keyCode);
                } else if (event.kind == InputEvent::Kind::TextInput) {
                    if (game.GetBuilderGridFocusedField() != SupportGame::BuilderGridInputField::None) {
                        game.AppendBuilderGridInputChar(event.typedChar);
                    } else if (event.typedChar == '+' || event.typedChar == '=') {
                        game.AdjustHomeZoom(0.25F);
                    } else if (event.typedChar == '-') {
                        game.AdjustHomeZoom(-0.25F);
                    } else if (game.IsHomeEditMode() && (event.typedChar == 'r' || event.typedChar == 'R')) {
                        game.RotateHeldHomeObject();
                    } else if (game.IsHomeEditMode() && (event.typedChar == 'q' || event.typedChar == 'Q')) {
                        game.AdjustHeldHomeObjectLayer(-1);
                    } else if (game.IsHomeEditMode() && (event.typedChar == 'e' || event.typedChar == 'E')) {
                        game.AdjustHeldHomeObjectLayer(1);
                    }
                }
            }

            game.Update(std::min(deltaSeconds, 0.1F));
            constexpr int roomShiftX = 88;
            const PointInt currentMousePos = window.GetMouseCanvasPos();
            if (game.IsHomeBuildMode()) {
                const PointInt roomPoint = CanvasToHomeRoomOffset(
                    currentMousePos.posX, currentMousePos.posY, game.GetHomeZoomLevel(), roomShiftX);
                game.UpdateHomeBuildCursor(roomPoint.posX, roomPoint.posY);
            } else if (game.IsHomeEditMode() && game.GetSelectedEditObject() >= 0) {
                const PointInt roomPoint = CanvasToHomeRoomOffset(
                    currentMousePos.posX, currentMousePos.posY, game.GetHomeZoomLevel(), roomShiftX);
                game.UpdateHomeEditCursor(roomPoint.posX, roomPoint.posY);
            }

            activeHitBoxes = renderer.Render(canvas, game, currentMousePos);
            const PixelCanvas* homeHiResPtr = &renderer.GetHomeRoomCanvas();
            window.Present(canvas, nullptr, nullptr, game.GetActiveMapPalette(),
                           false, homeHiResPtr, game.GetHomeZoomLevel(), nullptr, roomShiftX,
                           renderer.GetGpuAtlasQuads(), renderer.GetAtlasSourceSprites());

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

            const auto targetDuration = std::chrono::microseconds(1000000 / std::max(30, game.GetTargetFps()));
            const auto frameElapsed = std::chrono::steady_clock::now() - frameStart;
            if (frameElapsed < targetDuration) {
                std::this_thread::sleep_for(targetDuration - frameElapsed);
            }
        }
        RuntimeLogger::Shutdown("Place Builder closed by user");
        return 0;
    } catch (const std::exception& ex) {
        RuntimeLogger::WriteLine(LogSeverity::Fatal, "PlaceBuilder", ex.what());
        RuntimeLogger::Shutdown("Terminated due to std::exception");
        std::cerr << "Fatal error: " << ex.what() << "\n";
        return 1;
    } catch (...) {
        RuntimeLogger::WriteLine(LogSeverity::Fatal, "PlaceBuilder", "Unknown unhandled exception");
        RuntimeLogger::Shutdown("Terminated due to unknown exception");
        return 1;
    }
}
