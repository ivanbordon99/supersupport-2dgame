#include "MainMenuState.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace PixelDesk {

namespace {

inline constexpr int kDefaultViewportWidth = 640;
inline constexpr int kDefaultViewportHeight = 360;
inline constexpr int kPanelOuterMargin = 8;
inline constexpr int kPanelInnerPadding = 10;
inline constexpr int kPanelVerticalSplitGap = 8;
inline constexpr int kButtonVerticalSpacing = 6;
inline constexpr int kLogoTopAirMargin = 10;
inline constexpr int kPortraitTargetHeight = 148;
inline constexpr int kPortraitSidePadding = 14;

}  // namespace

MainMenuState::MainMenuState() {
    // EN: Initialize the 5 main menu entries with bilingual labels and dynamic descriptions
    // ES: Inicializar las 5 entradas del menú principal con etiquetas bilingües y descripciones dinámicas
    menuButtons_[0] = MainMenuButtonEntry{
        MainMenuButtonId::NewGame,
        0U,
        "NUEVA PARTIDA",
        "NEW GAME",
        "Comenzar una nueva partida de soporte técnico.",
        "Start a new technical support campaign.",
        {}
    };
    menuButtons_[1] = MainMenuButtonEntry{
        MainMenuButtonId::LoadGame,
        1U,
        "CARGAR PARTIDA",
        "LOAD GAME",
        "Continuar una partida guardada en tu escritorio.",
        "Continue a saved support shift from disk.",
        {}
    };
    menuButtons_[2] = MainMenuButtonEntry{
        MainMenuButtonId::CreationMode,
        2U,
        "MODO CREACIÓN",
        "CREATION MODE",
        "Probar escenarios, diálogos y llamadas personalizadas.",
        "Test custom scenarios, dialogues, and calls.",
        {}
    };
    menuButtons_[3] = MainMenuButtonEntry{
        MainMenuButtonId::Options,
        3U,
        "OPCIONES",
        "OPTIONS",
        "Ajustar idioma, sonido y preferencias del sistema.",
        "Configure language, audio, and system settings.",
        {}
    };
    menuButtons_[4] = MainMenuButtonEntry{
        MainMenuButtonId::Exit,
        4U,
        "SALIR",
        "EXIT",
        "Cerrar SuperSupport y volver al escritorio.",
        "Close SuperSupport and return to desktop.",
        {}
    };

    UpdateLayout(kDefaultViewportWidth, kDefaultViewportHeight);
}

MainMenuLayout MainMenuState::ComputeLayout(const int viewportWidth, const int viewportHeight) noexcept {
    MainMenuLayout computedLayout{};
    const int safeWidth = std::max(320, viewportWidth);
    const int safeHeight = std::max(180, viewportHeight);

    // EN: Divide viewport horizontally using the Golden Ratio (61.8% stage / 38.2% menu panel)
    // ES: Dividir el viewport horizontalmente con proporción áurea (61.8% escenario / 38.2% panel)
    const int leftBlockWidth = static_cast<int>(std::lround(static_cast<float>(safeWidth) * kGoldenMajorRatio));
    const int rightBlockWidth = safeWidth - leftBlockWidth;

    computedLayout.leftStageRect = RectInt{0, 0, leftBlockWidth, safeHeight};
    computedLayout.rightPanelRect = RectInt{leftBlockWidth, 0, rightBlockWidth, safeHeight};

    // EN: Left block: top-third starry sky logo zone with clean top air margin
    // ES: Bloque izquierdo: zona superior del cielo estrellado para el logo con margen limpio arriba
    const int logoZoneHeight = safeHeight / 3;
    computedLayout.logoZoneRect = RectInt{
        12,
        kLogoTopAirMargin,
        std::max(120, leftBlockWidth - 24),
        std::max(80, logoZoneHeight - kLogoTopAirMargin)
    };

    // EN: Left block foreground: two support agent busts anchored at bottom with clean separation below logo
    // ES: Primer plano izquierdo: dos bustos de soporte abajo con separación vertical limpia bajo el logo
    const int bustBottomY = safeHeight;
    const int bustTopY = std::max(computedLayout.logoZoneRect.posY + computedLayout.logoZoneRect.height + 24,
                                  bustBottomY - kPortraitTargetHeight);
    const int bustMaxHalfWidth = (leftBlockWidth - (kPortraitSidePadding * 3)) / 2;
    computedLayout.leftCharacterRect = RectInt{
        kPortraitSidePadding,
        bustTopY,
        bustMaxHalfWidth,
        bustBottomY - bustTopY
    };
    computedLayout.rightCharacterRect = RectInt{
        leftBlockWidth - kPortraitSidePadding - bustMaxHalfWidth,
        bustTopY,
        bustMaxHalfWidth,
        bustBottomY - bustTopY
    };

    // EN: Right block: outer silver beveled frame subdivided vertically by Golden Ratio (61.8% / 38.2%)
    // ES: Bloque derecho: marco metálico plateado subdividido verticalmente por proporción áurea (61.8% / 38.2%)
    computedLayout.menuPanelFrameRect = RectInt{
        leftBlockWidth + kPanelOuterMargin,
        kPanelOuterMargin,
        std::max(140, rightBlockWidth - (kPanelOuterMargin * 2)),
        std::max(140, safeHeight - (kPanelOuterMargin * 2))
    };

    const int innerLeft = computedLayout.menuPanelFrameRect.posX + kPanelInnerPadding;
    const int innerTop = computedLayout.menuPanelFrameRect.posY + kPanelInnerPadding;
    const int innerWidth = std::max(100, computedLayout.menuPanelFrameRect.width - (kPanelInnerPadding * 2));
    const int innerHeight = std::max(100, computedLayout.menuPanelFrameRect.height - (kPanelInnerPadding * 2));

    const int usableVerticalHeight = innerHeight - kPanelVerticalSplitGap;
    const int upperButtonsHeight = static_cast<int>(std::lround(static_cast<float>(usableVerticalHeight) * kGoldenMajorRatio));
    const int lowerDescriptionHeight = std::max(44, usableVerticalHeight - upperButtonsHeight);

    computedLayout.buttonsZoneRect = RectInt{
        innerLeft,
        innerTop,
        innerWidth,
        upperButtonsHeight
    };
    computedLayout.descriptionBoxRect = RectInt{
        innerLeft,
        innerTop + upperButtonsHeight + kPanelVerticalSplitGap,
        innerWidth,
        lowerDescriptionHeight
    };

    // EN: Stack 5 rectangular metallic buttons evenly inside the upper 61.8% zone
    // ES: Apilar uniformemente los 5 botones rectangulares metálicos dentro de la zona superior del 61.8%
    const int totalSpacing = kButtonVerticalSpacing * static_cast<int>(kMainMenuButtonCount - 1U);
    const int buttonHeight = std::max(24, (upperButtonsHeight - totalSpacing) / static_cast<int>(kMainMenuButtonCount));
    const int usedStackHeight = (buttonHeight * static_cast<int>(kMainMenuButtonCount)) + totalSpacing;
    const int stackStartY = innerTop + std::max(0, (upperButtonsHeight - usedStackHeight) / 2);

    for (std::size_t buttonIndex = 0U; buttonIndex < kMainMenuButtonCount; ++buttonIndex) {
        const int buttonPosY = stackStartY + (static_cast<int>(buttonIndex) * (buttonHeight + kButtonVerticalSpacing));
        computedLayout.buttonRects[buttonIndex] = RectInt{
            innerLeft,
            buttonPosY,
            innerWidth,
            buttonHeight
        };
    }

    return computedLayout;
}

void MainMenuState::UpdateLayout(const int viewportWidth, const int viewportHeight) noexcept {
    menuLayout_ = ComputeLayout(viewportWidth, viewportHeight);
}

void MainMenuState::ConfigureCallbacks(MainMenuCallbacks callbacks) {
    menuCallbacks_ = std::move(callbacks);
    menuButtons_[0].actionCallback = menuCallbacks_.onNewGame;
    menuButtons_[1].actionCallback = menuCallbacks_.onLoadGame;
    menuButtons_[2].actionCallback = menuCallbacks_.onCreationMode;
    menuButtons_[3].actionCallback = menuCallbacks_.onOptions;
    menuButtons_[4].actionCallback = menuCallbacks_.onExit;
}

void MainMenuState::ResetInteractionState() noexcept {
    hoveredIndex_ = kMainMenuButtonCount;
    pressedIndex_ = kMainMenuButtonCount;
}

std::size_t MainMenuState::FindButtonIndexAt(const PointInt cursorCanvasPos) const noexcept {
    for (std::size_t buttonIndex = 0U; buttonIndex < kMainMenuButtonCount; ++buttonIndex) {
        if (menuLayout_.buttonRects[buttonIndex].Contains(cursorCanvasPos.posX, cursorCanvasPos.posY)) {
            return buttonIndex;
        }
    }
    return kMainMenuButtonCount;
}

void MainMenuState::SetSelectedIndex(const std::size_t nextIndex, const bool playSound) {
    if (nextIndex >= kMainMenuButtonCount || nextIndex == selectedIndex_) {
        return;
    }
    selectedIndex_ = nextIndex;
    if (playSound && menuCallbacks_.onNavigateSound) {
        menuCallbacks_.onNavigateSound();
    }
}

void MainMenuState::TriggerButtonAction(const std::size_t buttonIndex) {
    if (buttonIndex >= kMainMenuButtonCount) {
        return;
    }
    selectedIndex_ = buttonIndex;
    if (menuCallbacks_.onConfirmSound) {
        menuCallbacks_.onConfirmSound();
    }
    if (menuButtons_[buttonIndex].actionCallback) {
        menuButtons_[buttonIndex].actionCallback();
    }
}

void MainMenuState::HandleMouseMove(const PointInt cursorCanvasPos) {
    const std::size_t hitIndex = FindButtonIndexAt(cursorCanvasPos);
    hoveredIndex_ = hitIndex;
    if (hitIndex < kMainMenuButtonCount) {
        SetSelectedIndex(hitIndex, true);
    }
}

void MainMenuState::HandleMouseDown(const PointInt cursorCanvasPos) {
    const std::size_t hitIndex = FindButtonIndexAt(cursorCanvasPos);
    pressedIndex_ = hitIndex;
    if (hitIndex < kMainMenuButtonCount) {
        SetSelectedIndex(hitIndex, true);
    }
}

bool MainMenuState::HandleMouseUp(const PointInt cursorCanvasPos) {
    const std::size_t hitIndex = FindButtonIndexAt(cursorCanvasPos);
    const std::size_t previouslyPressed = pressedIndex_;
    pressedIndex_ = kMainMenuButtonCount;

    if (hitIndex < kMainMenuButtonCount && hitIndex == previouslyPressed) {
        TriggerButtonAction(hitIndex);
        return true;
    }
    return false;
}

bool MainMenuState::HandleKeyPressed(const KeyCode keyCode) {
    if (keyCode == KeyCode::Up) {
        const std::size_t nextIndex = (selectedIndex_ == 0U)
            ? (kMainMenuButtonCount - 1U)
            : (selectedIndex_ - 1U);
        SetSelectedIndex(nextIndex, true);
        return true;
    }
    if (keyCode == KeyCode::Down) {
        const std::size_t nextIndex = (selectedIndex_ + 1U) % kMainMenuButtonCount;
        SetSelectedIndex(nextIndex, true);
        return true;
    }
    if (keyCode == KeyCode::Enter) {
        TriggerButtonAction(selectedIndex_);
        return true;
    }
    if (keyCode == KeyCode::Escape) {
        // EN: Jump to Exit option first, or confirm Exit if already focused on Exit
        // ES: Saltar primero a la opción Salir, o confirmar Salir si ya está seleccionada
        constexpr std::size_t kExitButtonIndex = 4U;
        if (selectedIndex_ != kExitButtonIndex) {
            SetSelectedIndex(kExitButtonIndex, true);
        } else {
            TriggerButtonAction(kExitButtonIndex);
        }
        return true;
    }
    return false;
}

MainMenuButtonVisualState MainMenuState::GetButtonVisualState(const std::size_t buttonIndex) const noexcept {
    if (buttonIndex >= kMainMenuButtonCount) {
        return MainMenuButtonVisualState::Normal;
    }
    if (pressedIndex_ == buttonIndex) {
        return MainMenuButtonVisualState::Pressed;
    }
    if (selectedIndex_ == buttonIndex || hoveredIndex_ == buttonIndex) {
        return MainMenuButtonVisualState::HoverSelected;
    }
    return MainMenuButtonVisualState::Normal;
}

std::string_view MainMenuState::GetActiveDescription(const GameLanguage currentLanguage) const noexcept {
    const std::size_t activeIndex = (hoveredIndex_ < kMainMenuButtonCount) ? hoveredIndex_ : selectedIndex_;
    const MainMenuButtonEntry& entry = menuButtons_[activeIndex];
    return PickLangText(currentLanguage, entry.descriptionSpanish, entry.descriptionEnglish);
}

}  // namespace PixelDesk
