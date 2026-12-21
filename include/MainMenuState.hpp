#pragma once

#include "Types.hpp"
#include "WindowX11GL.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string_view>

namespace PixelDesk {

// EN: Golden Ratio constants dividing the 16:9 viewport and metallic right panel
// ES: Constantes de proporción áurea que dividen el viewport 16:9 y el panel metálico derecho
inline constexpr float kGoldenMajorRatio = 0.618F;
inline constexpr float kGoldenMinorRatio = 0.382F;
inline constexpr std::size_t kMainMenuButtonCount = 5U;

// EN: Logical identifiers for the 5 main menu actions
// ES: Identificadores lógicos para las 5 acciones del menú principal
enum class MainMenuButtonId : std::uint8_t {
    NewGame = 0,
    LoadGame,
    CreationMode,
    Options,
    Exit
};

// EN: Visual interaction states for each rectangular metallic button
// ES: Estados visuales de interacción para cada botón rectangular metálico
enum class MainMenuButtonVisualState : std::uint8_t {
    Normal = 0,
    HoverSelected,
    Pressed
};

// EN: Computed pixel-exact Golden Ratio layout rectangles for a given viewport size
// ES: Rectángulos exactos en píxeles calculados con proporción áurea según el tamaño del viewport
struct MainMenuLayout {
    RectInt leftStageRect{};
    RectInt rightPanelRect{};
    RectInt logoZoneRect{};
    RectInt leftCharacterRect{};
    RectInt rightCharacterRect{};
    RectInt menuPanelFrameRect{};
    RectInt buttonsZoneRect{};
    RectInt descriptionBoxRect{};
    std::array<RectInt, kMainMenuButtonCount> buttonRects{};
};

// EN: Metadata, localized copy, state, and action callback for a single main menu button
// ES: Metadatos, textos localizados, estado y callback de acción para un botón del menú principal
struct MainMenuButtonEntry {
    MainMenuButtonId buttonId{MainMenuButtonId::NewGame};
    std::size_t iconIndex{0U};
    std::string_view labelSpanish;
    std::string_view labelEnglish;
    std::string_view descriptionSpanish;
    std::string_view descriptionEnglish;
    std::function<void()> actionCallback;
};

// EN: Callback bundle injected into MainMenuState for actions and subtle navigation SFX
// ES: Conjunto de callbacks inyectados en MainMenuState para acciones y efectos de sonido sutiles
struct MainMenuCallbacks {
    std::function<void()> onNewGame;
    std::function<void()> onLoadGame;
    std::function<void()> onCreationMode;
    std::function<void()> onOptions;
    std::function<void()> onExit;
    std::function<void()> onNavigateSound;
    std::function<void()> onConfirmSound;
};

// EN: Asymmetric Golden Ratio (61.8% / 38.2%) main menu controller supporting mouse and keyboard/gamepad
// ES: Controlador del menú principal con proporción áurea (61.8% / 38.2%) para ratón y teclado/mando
class MainMenuState {
public:
    MainMenuState();

    // EN: Compute exact pixel coordinates and rectangles from viewport dimensions using 0.618f / 0.382f
    // ES: Calcula coordenadas y rectángulos exactos en píxeles desde el viewport usando 0.618f / 0.382f
    [[nodiscard]] static MainMenuLayout ComputeLayout(int viewportWidth, int viewportHeight) noexcept;

    // EN: Recompute cached layout when viewport size changes
    // ES: Recalcula el layout cacheado cuando cambia el tamaño del viewport
    void UpdateLayout(int viewportWidth, int viewportHeight) noexcept;

    // EN: Bind action and sound callbacks from the host game controller
    // ES: Vincula los callbacks de acción y sonido desde el controlador del juego
    void ConfigureCallbacks(MainMenuCallbacks callbacks);

    // EN: Reset hover/pressed state when returning to the main menu
    // ES: Reinicia los estados hover/pressed al volver al menú principal
    void ResetInteractionState() noexcept;

    // EN: Handle mouse cursor motion (updates hover and active selection with subtle SFX)
    // ES: Maneja el movimiento del ratón (actualiza hover y selección activa con sonido sutil)
    void HandleMouseMove(PointInt cursorCanvasPos);

    // EN: Handle primary mouse button press (activates Pressed visual state)
    // ES: Maneja la pulsación del botón izquierdo del ratón (activa el estado visual Pressed)
    void HandleMouseDown(PointInt cursorCanvasPos);

    // EN: Handle primary mouse button release (invokes button callback if released inside)
    // ES: Maneja la liberación del botón izquierdo del ratón (ejecuta el callback si se suelta dentro)
    bool HandleMouseUp(PointInt cursorCanvasPos);

    // EN: Handle keyboard/gamepad navigation (Up, Down, Enter, Escape)
    // ES: Maneja la navegación por teclado/mando (Arriba, Abajo, Enter, Esc)
    bool HandleKeyPressed(KeyCode keyCode);

    // EN: Query layout, buttons, active index, visual state, and localized dynamic description
    // ES: Consulta el layout, botones, índice activo, estado visual y descripción dinámica localizada
    [[nodiscard]] const MainMenuLayout& GetLayout() const noexcept { return menuLayout_; }
    [[nodiscard]] const std::array<MainMenuButtonEntry, kMainMenuButtonCount>& GetButtons() const noexcept {
        return menuButtons_;
    }
    [[nodiscard]] std::size_t GetSelectedIndex() const noexcept { return selectedIndex_; }
    [[nodiscard]] MainMenuButtonVisualState GetButtonVisualState(std::size_t buttonIndex) const noexcept;
    [[nodiscard]] std::string_view GetActiveDescription(GameLanguage currentLanguage) const noexcept;

private:
    // EN: Find which button index contains the given canvas point, or kMainMenuButtonCount if none
    // ES: Busca qué índice de botón contiene el punto del lienzo, o kMainMenuButtonCount si ninguno
    [[nodiscard]] std::size_t FindButtonIndexAt(PointInt cursorCanvasPos) const noexcept;

    // EN: Move selection safely and trigger navigation sound when the active index changes
    // ES: Cambia la selección de forma segura y dispara el sonido de navegación si cambia el índice
    void SetSelectedIndex(std::size_t nextIndex, bool playSound);

    // EN: Trigger the action callback and confirmation sound for a specific button index
    // ES: Dispara el callback de acción y el sonido de confirmación para un índice de botón
    void TriggerButtonAction(std::size_t buttonIndex);

    MainMenuLayout menuLayout_{};
    std::array<MainMenuButtonEntry, kMainMenuButtonCount> menuButtons_{};
    MainMenuCallbacks menuCallbacks_{};
    std::size_t selectedIndex_{0U};
    std::size_t hoveredIndex_{kMainMenuButtonCount};
    std::size_t pressedIndex_{kMainMenuButtonCount};
};

}  // namespace PixelDesk
