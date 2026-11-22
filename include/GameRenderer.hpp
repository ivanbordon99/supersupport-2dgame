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

private:
    PixelImage logoImage_;
    PixelImage lauraImage_;
    PixelImage kevinImage_;
    PixelImage sergiImage_;
    PixelImage titleBgImage_;
    PixelImage roomEmptyImage_;
    PixelImage logoFood20_;
    PixelImage logoHealth20_;
    PixelImage logoGuard20_;
    PixelImage logoVehicle20_;
    PixelImage logoFood32_;
    PixelImage logoHealth32_;
    PixelImage logoGuard32_;
    PixelImage logoVehicle32_;
    PixelImage homeDeskImage_;
    PixelImage homeLaptopImage_;
    PixelImage homeChairImage_;

    void DrawRoomDeskSetup(PixelCanvas& canvas, int roomOriginX, int roomOriginY,
                           HomeObjectPlacement deskPlacement,
                           bool isProDeskOwned, float animationClockSeconds) const;

    [[nodiscard]] const PixelImage& GetCompanyLogo20(ServiceVertical vertical) const noexcept;
    [[nodiscard]] const PixelImage& GetCompanyLogo32(ServiceVertical vertical) const noexcept;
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
