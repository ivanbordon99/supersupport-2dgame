#pragma once

#include "PixelCanvas.hpp"
#include "SupportGame.hpp"
#include "Types.hpp"

#include <vector>

namespace PixelDesk {

// EN: Renders the entire 2D pixel-art support desk GUI and records clickable hit-boxes
// ES: Renderiza toda la interfaz 2D pixel art de soporte y registra zonas clicables
class GameRenderer {
public:
    GameRenderer();

    // EN: Render the current game state into canvas and return interactive hit-boxes
    // ES: Renderiza el estado actual en el lienzo y retorna las zonas interactivas
    [[nodiscard]] std::vector<UiHitBox> Render(PixelCanvas& canvas,
                                               const SupportGame& game,
                                               PointInt mouseCanvasPos) const;

    // EN: Return visible home object kinds sorted back-to-front by Painter's Algorithm (depth = tileU + tileV)
    // ES: Retorna los objetos visibles ordenados de atrás hacia adelante por algoritmo del pintor
    [[nodiscard]] std::vector<int> GetSortedVisibleHomeObjects(const SupportGame& game) const;

    // EN: Pick the frontmost home object whose opaque sprite pixel covers (roomOffsetX, roomOffsetY)
    // ES: Selecciona el objeto frontal cuyo píxel opaco cubre (roomOffsetX, roomOffsetY)
    [[nodiscard]] int PickHomeObjectAtPixel(const SupportGame& game,
                                              int roomOffsetX, int roomOffsetY) const;

private:
    PixelImage logoImage_;
    PixelImage lauraImage_;
    PixelImage kevinImage_;
    PixelImage sergiImage_;
    PixelImage titleBgImage_;
    PixelImage pressStartBgImage_;
    PixelImage cleanLogoImage_;
    PixelImage zCorpLogo24_;
    PixelImage zCorpLogo48_;
    std::array<PixelImage, 2> desktopWallpapers_;
    std::array<PixelImage, 3> dockAppIcons_;
    PixelImage logLogo36_;
    PixelImage logLogo22_;
    PixelImage roomEmptyImage_;
    PixelImage logoFood20_;
    PixelImage logoHealth20_;
    PixelImage logoGuard20_;
    PixelImage logoVehicle20_;
    PixelImage logoFood32_;
    PixelImage logoHealth32_;
    PixelImage logoGuard32_;
    PixelImage logoVehicle32_;
    std::array<PixelImage, 4> homeDeskFrames_;
    std::array<PixelImage, 4> homeLaptopFrames_;
    std::array<PixelImage, 4> homeChairFrames_;
    std::array<PixelImage, 6> cityCarSprites_;
    mutable PixelCanvas scratchOutlineCanvas_;

    void DrawSingleHomeObject(PixelCanvas& canvas, int roomOriginX, int roomOriginY,
                              const SupportGame& game, int objectKind) const;

    void DrawSortedHomeObjects(PixelCanvas& canvas, int roomOriginX, int roomOriginY,
                               const SupportGame& game, int highlightedObjectKind) const;

    void DrawSelectedObjectContour(PixelCanvas& canvas, int roomOriginX, int roomOriginY,
                                   const SupportGame& game, int objectKind) const;

    [[nodiscard]] const PixelImage& GetCompanyLogo20(ServiceVertical vertical) const noexcept;
    [[nodiscard]] const PixelImage& GetCompanyLogo32(ServiceVertical vertical) const noexcept;
    void RenderPressAnyKey(PixelCanvas& canvas, const SupportGame& game,
                           std::vector<UiHitBox>& hitBoxes) const;

    void RenderLanguageSelect(PixelCanvas& canvas, const SupportGame& game,
                              PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderTitleScreen(PixelCanvas& canvas, const SupportGame& game,
                           PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderPlayerHome(PixelCanvas& canvas, const SupportGame& game,
                          PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderHomeShop(PixelCanvas& canvas, const SupportGame& game,
                        PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderSaveSlots(PixelCanvas& canvas, const SupportGame& game,
                         PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderNewGameMenu(PixelCanvas& canvas, const SupportGame& game,
                           PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderCreationMode(PixelCanvas& canvas, const SupportGame& game,
                            PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderOptionsMenu(PixelCanvas& canvas, const SupportGame& game,
                           PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderPcDesktop(PixelCanvas& canvas, const SupportGame& game,
                         PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderLoGClockIn(PixelCanvas& canvas, const SupportGame& game,
                          PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderLoGDashboard(PixelCanvas& canvas, const SupportGame& game,
                            PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderFreeModeSetup(PixelCanvas& canvas, const SupportGame& game,
                             PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderStoryMode(PixelCanvas& canvas, const SupportGame& game,
                         PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderShiftWorkspace(PixelCanvas& canvas, const SupportGame& game,
                              PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderNavSidebar(PixelCanvas& canvas, const SupportGame& game,
                          PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderChatQueue(PixelCanvas& canvas, const SupportGame& game,
                         PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderChatPanel(PixelCanvas& canvas, const SupportGame& game,
                         PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderInspectorPanel(PixelCanvas& canvas, const SupportGame& game,
                              PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderMetricsOverlay(PixelCanvas& canvas, const SupportGame& game) const;

    void RenderModalOverlay(PixelCanvas& canvas, const SupportGame& game,
                            PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;
};

} // namespace PixelDesk
