#pragma once

#include "IsoSpriteBatch.hpp"
#include "PixelCanvas.hpp"
#include "SupportGame.hpp"
#include "Types.hpp"

#include <span>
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
    [[nodiscard]] std::vector<int> GetSortedVisibleHomeObjects(
        const SupportGame& game, bool includeShopPreview = false) const;

    // EN: Pick the frontmost home object whose opaque sprite pixel covers (roomOffsetX, roomOffsetY)
    // ES: Selecciona el objeto frontal cuyo píxel opaco cubre (roomOffsetX, roomOffsetY)
    [[nodiscard]] int PickHomeObjectAtPixel(const SupportGame& game,
                                              int roomOffsetX, int roomOffsetY) const;

    // EN: Enable GPU-composited PlayerHome mode (leaves UI canvas transparent over room area)
    // ES: Activa composición GPU de PlayerHome (deja transparente el lienzo UI sobre la casa)
    void SetGpuHomeComposite(const bool enabled) noexcept { gpuHomeComposite_ = enabled; }
    [[nodiscard]] const PixelCanvas& GetHomeRoomCanvas() const noexcept { return homeRoomCanvas_; }
    [[nodiscard]] std::span<const PixelImage* const> GetAtlasSourceSprites() const noexcept {
        return atlasSourceSprites_;
    }
    [[nodiscard]] std::span<const GpuAtlasQuadCmd> GetGpuAtlasQuads() const noexcept { return gpuAtlasQuads_; }
    [[nodiscard]] bool ConsumeAtlasDirtyFlag() const noexcept {
        const bool wasDirty = atlasDirty_;
        atlasDirty_ = false;
        return wasDirty;
    }

private:
    void EnsureCustomCharacterFrames(const CharacterAppearance& appearance) const;

    PixelImage logoImage_;
    PixelImage lauraImage_;
    PixelImage kevinImage_;
    PixelImage sergiImage_;
    PixelImage mirthaImage_;
    std::array<PixelImage, 16> playerWalkFrames_;
    int homeWallpaperAtlasBaseId_{26};
    int homeWallPropAtlasBaseId_{40};
    int homeFireplaceVAtlasId_{47};
    int homeArchInteriorAtlasBaseId_{48};
    int homeArchExteriorAtlasBaseId_{63};
    int homeFloorAtlasBaseId_{46};
    int playerWalkAtlasBaseId_{-1};
    std::array<PixelImage, 4> playerIdleFrames_;
    int playerIdleAtlasBaseId_{-1};
    std::array<PixelImage, 16> customBodyFrames_;
    int customBodyAtlasBaseId_{-1};
    std::array<std::array<PixelImage, 16>, 4> customHairFrames_;
    std::array<int, 4> customHairAtlasBaseIds_{{-1, -1, -1, -1}};
    std::array<std::array<PixelImage, 16>, 3> customOutfitFrames_;
    std::array<int, 3> customOutfitAtlasBaseIds_{{-1, -1, -1}};
    std::array<std::array<PixelImage, 16>, 3> customUnifiedOutfitFrames_;
    mutable std::array<PixelImage, 16> customPlayerWalkFrames_;
    int customWalkAtlasBaseId_{-1};
    mutable std::array<PixelImage, 4> customPlayerIdleFrames_;
    int customIdleAtlasBaseId_{-1};
    mutable CharacterAppearance cachedCustomAppearance_{};
    mutable bool hasCachedCustomAppearance_{false};
    mutable bool atlasDirty_{false};
    PixelImage titleBgImage_;
    PixelImage pressStartBgImage_;
    PixelImage cleanLogoImage_;
    PixelImage titleIconLogoImage_;
    PixelImage titleAgentMaleImage_;
    PixelImage titleAgentFemaleImage_;
    std::array<PixelImage, 5> titleMenuIcons_;
    PixelImage zCorpLogo24_;
    PixelImage zCorpLogo48_;
    std::array<PixelImage, 2> desktopWallpapers_;
    std::array<PixelImage, 5> dockAppIcons_;
    PixelImage dockPowerIcon_;
    PixelImage desktopFolderIcon_;
    PixelImage desktopDiskIcon_;
    PixelImage desktopTerminalIcon_;
    PixelImage logLogo36_;
    PixelImage logLogo22_;
    PixelImage roomEmptyImage_;
    PixelImage shopCartIcon_;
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
    std::array<PixelImage, 4> homeBedFrames_;
    std::array<PixelImage, 4> homeBookshelfFrames_;
    std::array<PixelImage, 4> homePlantFrames_;
    std::array<float, 4> homeDeskFootNormX_{0.5F, 0.5F, 0.5F, 0.5F};
    std::array<float, 4> homeLaptopFootNormX_{0.5F, 0.5F, 0.5F, 0.5F};
    std::array<float, 4> homeChairFootNormX_{0.5F, 0.5F, 0.5F, 0.5F};
    std::array<float, 4> homeBedFootNormX_{0.5F, 0.5F, 0.5F, 0.5F};
    std::array<float, 4> homeBookshelfFootNormX_{0.5F, 0.5F, 0.5F, 0.5F};
    std::array<float, 4> homePlantFootNormX_{0.5F, 0.5F, 0.5F, 0.5F};
    PixelImage homeWallPanelU_;
    PixelImage homeWallPanelV_;
    std::array<PixelImage, kWallpaperStyleCount - 1U> homeWallpaperPanels_;
    std::array<PixelImage, kWallpaperStyleCount> homeWallpaperThumbSprites_;
    PixelImage homeWallWindowOverlay_;
    PixelImage homeWallDoorOverlay_;
    std::array<PixelImage, 7U> homeWallPropOverlays_;
    std::array<PixelImage, 7U> homeWallPropThumbs_;
    PixelImage homeFireplaceV_;
    std::array<PixelImage, kWallpaperStyleCount> homeWallArchInterior_;
    std::array<PixelImage, kWallpaperStyleCount> homeWallArchExterior_;
    PixelImage homeWallColumnImg_;
    PixelImage homeWallColumnBrickImg_;
    std::array<PixelImage, kTileFloorKindCount - 1U> homeFloorTileSprites_;
    std::array<PixelImage, 16U> homeFloorThumbSprites_;
    std::array<PixelImage, 6> homeObjectThumbs_;
    std::array<PixelImage, 7> editToolIcons_;
    int editToolIconsAtlasBaseId_{-1};
    std::array<PixelImage, 4> southDockIcons_;
    int southDockIconsAtlasBaseId_{-1};
    std::array<PixelImage, 6> titleCardArt_;
    int titleCardArtAtlasBaseId_{-1};
    std::array<PixelImage, 6> cityCarSprites_;
    std::array<PixelImage, 3> nightCloudSprites_;
    PixelImage skyAirplaneSprite_;
    PixelImage skyHelicopterSprite_;
    std::array<PixelImage, 3> flagEnFrames_;
    std::array<PixelImage, 3> flagEsFrames_;
    mutable PixelCanvas scratchOutlineCanvas_;
    mutable PixelCanvas homeRoomCanvas_;
    mutable std::vector<GpuAtlasQuadCmd> gpuAtlasQuads_;
    mutable std::vector<int> topoInDegreeScratch_;
    mutable std::vector<std::uint8_t> topoEmittedScratch_;
    mutable std::vector<std::uint8_t> topoBehindMatrixScratch_;
    std::vector<const PixelImage*> atlasSourceSprites_;
    bool gpuHomeComposite_{false};

    void DrawSingleHomeObject(PixelCanvas& canvas, int roomOriginX, int roomOriginY,
                              const SupportGame& game, int objectKind,
                              bool useHiRes = false,
                              bool includeShopPreview = false,
                              float overrideNdcZ = -2.0F) const;

    void DrawSortedHomeObjects(PixelCanvas& canvas, int roomOriginX, int roomOriginY,
                               const SupportGame& game, int highlightedObjectKind,
                               bool useHiRes = false,
                               bool includeShopPreview = false) const;

    void DrawSelectedObjectContour(PixelCanvas& canvas, int roomOriginX, int roomOriginY,
                                   const SupportGame& game, int objectKind,
                                   bool useHiRes = false) const;

    [[nodiscard]] const PixelImage& GetCompanyLogo20(ServiceVertical vertical) const noexcept;
    [[nodiscard]] const PixelImage& GetCompanyLogo32(ServiceVertical vertical) const noexcept;
    void RenderPressAnyKey(PixelCanvas& canvas, const SupportGame& game,
                           std::vector<UiHitBox>& hitBoxes) const;

    void RenderLanguageSelect(PixelCanvas& canvas, const SupportGame& game,
                              PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderAnimatedCityBackdrop(PixelCanvas& canvas, float clockSeconds,
                                    bool dimForSubmenu) const;

    void RenderTitleScreen(PixelCanvas& canvas, const SupportGame& game,
                           PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderPlayerHome(PixelCanvas& canvas, const SupportGame& game,
                          PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;
    void RenderSimsBuilderHud(PixelCanvas& canvas, const SupportGame& game,
                              PointInt mousePos, std::vector<UiHitBox>& hitBoxes,
                              int gridW, int gridD, float homeZoom, int heldObject) const;
    void RenderCityMap(PixelCanvas& canvas, const SupportGame& game,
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
    void DrawSopFlowchartWindow(PixelCanvas& canvas, const SupportGame& game,
                                PointInt mousePos, std::vector<UiHitBox>& hitBoxes,
                                RectInt winRect, UiHitTargetKind closeTarget,
                                int closePayload) const;

    void RenderLoGClockIn(PixelCanvas& canvas, const SupportGame& game,
                          PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderLoGDashboard(PixelCanvas& canvas, const SupportGame& game,
                            PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderFreeModeSetup(PixelCanvas& canvas, const SupportGame& game,
                             PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderStoryMode(PixelCanvas& canvas, const SupportGame& game,
                         PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;

    void RenderVisualDialogue(PixelCanvas& canvas, const SupportGame& game,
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

    void RenderMetricsOverlay(PixelCanvas& canvas, const SupportGame& game,
                              PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;
    void RenderCheatConsoleOverlay(PixelCanvas& canvas, const SupportGame& game) const;

    void RenderModalOverlay(PixelCanvas& canvas, const SupportGame& game,
                            PointInt mousePos, std::vector<UiHitBox>& hitBoxes) const;
};

} // namespace PixelDesk
