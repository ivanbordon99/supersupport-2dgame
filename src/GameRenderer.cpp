#include "GameRenderer.hpp"
#include "PixelSprites.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>

namespace PixelDesk {

namespace {

// EN: Warm cozy UI color palette inspired by Stardew Valley + support desk layout
// ES: Paleta de colores cálida inspirada en Stardew Valley + interfaz de soporte
constexpr ColorRGBA kNavySidebar{68, 42, 28, 255};
constexpr ColorRGBA kNavyLight{98, 62, 40, 255};
constexpr ColorRGBA kActiveBlue{44, 118, 178, 255};
constexpr ColorRGBA kActiveBlueHover{66, 146, 206, 255};
constexpr ColorRGBA kSkyBubble{204, 238, 242, 255};
constexpr ColorRGBA kSkyPillBg{248, 236, 204, 255};
constexpr ColorRGBA kSkyPillBorder{196, 144, 72, 255};
constexpr ColorRGBA kPanelWhite{252, 246, 230, 255};
constexpr ColorRGBA kChatBg{238, 224, 196, 255};
constexpr ColorRGBA kBorderGray{182, 146, 108, 255};
constexpr ColorRGBA kTextDark{62, 38, 24, 255};
constexpr ColorRGBA kTextMuted{128, 96, 68, 255};
constexpr ColorRGBA kGreenOnline{78, 164, 78, 255};
constexpr ColorRGBA kAmberWarning{234, 152, 48, 255};
constexpr ColorRGBA kRedDanger{214, 68, 62, 255};
constexpr ColorRGBA kYellowWidget{248, 196, 72, 255};
constexpr ColorRGBA kWoodHighlight{222, 182, 134, 255};
constexpr ColorRGBA kWoodShadow{108, 68, 42, 255};

// EN: Draw a Stardew-inspired wooden beveled frame around a parchment or dark card
// ES: Dibuja un marco biselado de madera inspirado en Stardew alrededor de un panel
void DrawCozyWoodFrame(PixelCanvas& canvas, const RectInt bounds, const ColorRGBA fillColor) {
    canvas.FillRoundedRect(bounds, fillColor);
    canvas.DrawRoundedRect(bounds, kWoodShadow);
    canvas.FillRect(RectInt{bounds.posX + 2, bounds.posY + 1, bounds.width - 4, 1}, kWoodHighlight);
    canvas.FillRect(RectInt{bounds.posX + 1, bounds.posY + 2, 1, bounds.height - 4}, kWoodHighlight);
    canvas.PutPixel(bounds.posX + 3, bounds.posY + 3, kYellowWidget);
    canvas.PutPixel(bounds.posX + bounds.width - 4, bounds.posY + 3, kYellowWidget);
    canvas.PutPixel(bounds.posX + 3, bounds.posY + bounds.height - 4, kYellowWidget);
    canvas.PutPixel(bounds.posX + bounds.width - 4, bounds.posY + bounds.height - 4, kYellowWidget);
}

// EN: Format remaining seconds as MM:SS
// ES: Formatea segundos restantes como MM:SS
[[nodiscard]] std::string FormatClockMmSs(const float seconds) {
    const int totalSec = std::max(0, static_cast<int>(seconds));
    const int mins = totalSec / 60;
    const int secs = totalSec % 60;
    char buf[16]{};
    std::snprintf(buf, sizeof(buf), "%02d:%02d", mins, secs);
    return std::string(buf);
}

// EN: Truncate a string to maxChars with "..." if needed
// ES: Trunca una cadena a maxChars con "..." si es necesario
[[nodiscard]] std::string TruncateLabel(const std::string_view text, const std::size_t maxChars) {
    if (text.size() <= maxChars) {
        return std::string(text);
    }
    if (maxChars <= 3) {
        return std::string(text.substr(0, maxChars));
    }
    return std::string(text.substr(0, maxChars - 2)) + "..";
}

} // namespace

GameRenderer::GameRenderer()
    : logoImage_(PixelCanvas::LoadFromPpm("assets/images/logo.ppm")),
      lauraImage_(PixelCanvas::LoadFromPpm("assets/images/laura.ppm")),
      kevinImage_(PixelCanvas::LoadFromPpm("assets/images/kevin.ppm")),
      sergiImage_(PixelCanvas::LoadFromPpm("assets/images/sergi.ppm")),
      titleBgImage_(PixelCanvas::LoadFromPpm("assets/images/title_bg.ppm")),
      roomEmptyImage_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/room_empty.ppm", ColorRGBA{255, 0, 255, 255})),
      logoFood20_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_food_20.ppm", ColorRGBA{255, 0, 255, 255})),
      logoHealth20_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_health_20.ppm", ColorRGBA{255, 0, 255, 255})),
      logoGuard20_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_guard_20.ppm", ColorRGBA{255, 0, 255, 255})),
      logoVehicle20_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_vehicle_20.ppm", ColorRGBA{255, 0, 255, 255})),
      logoFood32_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_food_32.ppm", ColorRGBA{255, 0, 255, 255})),
      logoHealth32_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_health_32.ppm", ColorRGBA{255, 0, 255, 255})),
      logoGuard32_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_guard_32.ppm", ColorRGBA{255, 0, 255, 255})),
      logoVehicle32_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/logo_vehicle_32.ppm", ColorRGBA{255, 0, 255, 255})),
      homeDeskImage_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/home_desk.ppm", ColorRGBA{255, 0, 255, 255})),
      homeLaptopImage_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/home_laptop.ppm", ColorRGBA{255, 0, 255, 255})),
      homeChairImage_(PixelCanvas::LoadFromPpmWithChromaKey(
          "assets/images/home_chair.ppm", ColorRGBA{255, 0, 255, 255})) {}

const PixelImage& GameRenderer::GetCompanyLogo20(const ServiceVertical vertical) const noexcept {
    switch (vertical) {
        case ServiceVertical::DeliveryCare:    return logoFood20_;
        case ServiceVertical::AmbulanceEms:    return logoHealth20_;
        case ServiceVertical::Emergency911:    return logoGuard20_;
        case ServiceVertical::RideHailingBolt: return logoVehicle20_;
    }
    return logoFood20_;
}

const PixelImage& GameRenderer::GetCompanyLogo32(const ServiceVertical vertical) const noexcept {
    switch (vertical) {
        case ServiceVertical::DeliveryCare:    return logoFood32_;
        case ServiceVertical::AmbulanceEms:    return logoHealth32_;
        case ServiceVertical::Emergency911:    return logoGuard32_;
        case ServiceVertical::RideHailingBolt: return logoVehicle32_;
    }
    return logoFood32_;
}

void GameRenderer::DrawRoomDeskSetup(PixelCanvas& canvas,
                                     const int roomOriginX,
                                     const int roomOriginY,
                                     const HomeObjectPlacement deskPlacement,
                                     const bool isProDeskOwned,
                                     const float animationClockSeconds) const {
    if (homeDeskImage_.IsValid() && homeLaptopImage_.IsValid() && homeChairImage_.IsValid()) {
        // EN: Blit isometric wooden desk, laptop on top, and ergonomic office chair at custom placement
        // ES: Dibuja escritorio isométrico, laptop encima y silla de oficina en su posición
        canvas.BlitImage(roomOriginX + deskPlacement.offsetX,
                         roomOriginY + deskPlacement.offsetY, homeDeskImage_);
        canvas.BlitImage(roomOriginX + deskPlacement.offsetX + 18,
                         roomOriginY + deskPlacement.offsetY - 2, homeLaptopImage_);
        canvas.BlitImage(roomOriginX + deskPlacement.offsetX + 30,
                         roomOriginY + deskPlacement.offsetY + 30, homeChairImage_);
        if (isProDeskOwned) {
            const bool screenGlow = std::fmod(animationClockSeconds, 1.4F) < 0.7F;
            canvas.DrawRoundedRect(
                RectInt{roomOriginX + deskPlacement.offsetX + 17,
                        roomOriginY + deskPlacement.offsetY - 3, 29, 30},
                screenGlow ? ColorRGBA{56, 189, 248, 160} : ColorRGBA{96, 165, 250, 120});
        }
        return;
    }

    if (isProDeskOwned) {
        PixelSprites::DrawHomeFurnitureItem(canvas, roomOriginX, roomOriginY,
                                            HomeItemKind::ProDeskPc, animationClockSeconds);
    } else {
        PixelSprites::DrawStarterLaptop(canvas, roomOriginX, roomOriginY, animationClockSeconds);
    }
}

std::vector<UiHitBox> GameRenderer::Render(PixelCanvas& canvas,
                                           const SupportGame& game,
                                           const PointInt mouseCanvasPos) const {
    std::vector<UiHitBox> hitBoxes;

    if (game.GetScreenState() == GameScreenState::TitleScreen) {
        RenderTitleScreen(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::PlayerHome) {
        RenderPlayerHome(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::HomeShop) {
        RenderHomeShop(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::SaveSlots) {
        RenderSaveSlots(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::NewGameMenu) {
        RenderNewGameMenu(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::CreationMode) {
        RenderCreationMode(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::OptionsMenu) {
        RenderOptionsMenu(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::PcDesktop) {
        RenderPcDesktop(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::LoGClockIn) {
        RenderLoGClockIn(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::FreeModeSetup) {
        RenderFreeModeSetup(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    if (game.GetScreenState() == GameScreenState::StoryMode) {
        RenderStoryMode(canvas, game, mouseCanvasPos, hitBoxes);
        return hitBoxes;
    }

    RenderShiftWorkspace(canvas, game, mouseCanvasPos, hitBoxes);

    if (game.GetActiveNavTab() == 0 || game.GetActiveNavTab() == 2) {
        RenderMetricsOverlay(canvas, game);
    }

    if (game.GetScreenState() == GameScreenState::Paused ||
        game.GetScreenState() == GameScreenState::ShiftSummary ||
        game.GetScreenState() == GameScreenState::WeeklySummary) {
        RenderModalOverlay(canvas, game, mouseCanvasPos, hitBoxes);
    }

    return hitBoxes;
}

void GameRenderer::RenderTitleScreen(PixelCanvas& canvas, const SupportGame& game,
                                     const PointInt mousePos,
                                     std::vector<UiHitBox>& hitBoxes) const {
    // EN: Draw uploaded starry night sky behind the animated pixel-art city skyline
    // ES: Dibuja el cielo nocturno estrellado detrás de la ciudad pixel art animada
    if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
        PixelSprites::DrawTitleCityForeground(canvas, game.GetAnimationClockSeconds());
    } else {
        PixelSprites::DrawTitleBackdropScene(canvas, game.GetAnimationClockSeconds());
    }

    // EN: Cozy wooden-beveled backdrop card behind logo and main menu options
    // ES: Tarjeta con marco biselado de madera detrás del logo y las opciones principales
    const RectInt heroPanel{130, 14, 380, 310};
    DrawCozyWoodFrame(canvas, heroPanel, ColorRGBA{38, 26, 22, 225});

    if (logoImage_.IsValid()) {
        const int logoBoxX = (kCanvasWidth - logoImage_.imageWidth) / 2;
        const int logoBoxY = 22;
        DrawCozyWoodFrame(canvas, RectInt{logoBoxX - 3, logoBoxY - 3,
                                          logoImage_.imageWidth + 6, logoImage_.imageHeight + 6},
                          ColorRGBA{18, 22, 46, 255});
        canvas.BlitImage(logoBoxX, logoBoxY, logoImage_);
    } else {
        PixelSprites::DrawSuperSupportLogo(canvas, kCanvasWidth / 2, 28,
                                           game.GetAnimationClockSeconds());
    }

    // EN: Primary menu buttons: Nueva partida, Cargar partida, Modo Creacion, Opciones, Salir
    // ES: Botones principales: Nueva partida, Cargar partida, Modo Creación, Opciones y Salir
    const RectInt newGameBtn{200, 150, 240, 30};
    const bool newGameHover = newGameBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(newGameBtn, newGameHover ? kActiveBlueHover : kActiveBlue);
    canvas.DrawRoundedRect(newGameBtn, ColorRGBA{147, 197, 253, 255});
    canvas.DrawText(newGameBtn.posX + 74, newGameBtn.posY + 6, "NUEVA PARTIDA",
                    ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(newGameBtn.posX + 46, newGameBtn.posY + 18,
                    "Modo Libre o Modo Historia", ColorRGBA{219, 234, 254, 255}, 1);
    hitBoxes.push_back(UiHitBox{newGameBtn, UiHitTargetKind::OpenNewGameMenu, 0});

    const RectInt loadGameBtn{200, 186, 240, 30};
    const bool loadHover = loadGameBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(loadGameBtn, loadHover ? ColorRGBA{88, 66, 148, 255} : ColorRGBA{58, 42, 108, 255});
    canvas.DrawRoundedRect(loadGameBtn, ColorRGBA{196, 181, 253, 255});
    canvas.DrawText(loadGameBtn.posX + 70, loadGameBtn.posY + 6, "CARGAR PARTIDA",
                    ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(loadGameBtn.posX + 44, loadGameBtn.posY + 18,
                    "Elige entre tus snapshots", ColorRGBA{221, 214, 254, 255}, 1);
    hitBoxes.push_back(UiHitBox{loadGameBtn, UiHitTargetKind::OpenSaveSlots, 0});

    const RectInt creationBtn{200, 222, 240, 30};
    const bool creationHover = creationBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(creationBtn, creationHover ? ColorRGBA{94, 184, 94, 255} : kGreenOnline);
    canvas.DrawRoundedRect(creationBtn, ColorRGBA{220, 252, 231, 255});
    canvas.DrawText(creationBtn.posX + 74, creationBtn.posY + 6, "MODO CREACIÓN",
                    ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(creationBtn.posX + 42, creationBtn.posY + 18,
                    "Mi Casa, Tienda y escenarios", ColorRGBA{240, 253, 244, 255}, 1);
    hitBoxes.push_back(UiHitBox{creationBtn, UiHitTargetKind::OpenCreationMode, 0});

    const RectInt optionsBtn{200, 258, 240, 28};
    const bool optionsHover = optionsBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(optionsBtn, optionsHover ? ColorRGBA{118, 76, 48, 255} : kNavyLight);
    canvas.DrawRoundedRect(optionsBtn, kYellowWidget);
    canvas.DrawText(optionsBtn.posX + 90, optionsBtn.posY + 10, "OPCIONES", kYellowWidget, 1);
    hitBoxes.push_back(UiHitBox{optionsBtn, UiHitTargetKind::OpenOptionsMenu, 0});

    const RectInt quitBtn{200, 292, 240, 28};
    const bool quitHover = quitBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(quitBtn, quitHover ? ColorRGBA{220, 38, 38, 255} : kRedDanger);
    canvas.DrawRoundedRect(quitBtn, ColorRGBA{254, 202, 202, 255});
    canvas.DrawText(quitBtn.posX + 102, quitBtn.posY + 10, "SALIR",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{quitBtn, UiHitTargetKind::QuitGameBtn, 0});
}

void GameRenderer::RenderFreeModeSetup(PixelCanvas& canvas, const SupportGame& game,
                                       const PointInt mousePos,
                                       std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 46}, kNavySidebar);
    canvas.FillRect(RectInt{0, 46, kCanvasWidth, 2}, kActiveBlue);
    canvas.DrawText(20, 10, "MODO LIBRE - CREA TU PERSONAJE Y REGLAS", ColorRGBA{248, 250, 252, 255}, 1);
    canvas.DrawText(20, 26, "Personaliza tu agente, servicio y parámetros de la partida.",
                    ColorRGBA{148, 163, 184, 255}, 1);

    const RectInt backBtn{kCanvasWidth - 84, 12, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, ColorRGBA{148, 163, 184, 255});
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7, "< Volver", ColorRGBA{248, 250, 252, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackToTitle, 0});

    const FreeModeSettings& cfg = game.GetFreeSettings();

    // EN: Left Column - Character Creator & Service Vertical Selection
    // ES: Columna Izquierda - Creador de Personaje y Selección de Servicio
    const RectInt leftCard{20, 58, 290, 246};
    canvas.FillRoundedRect(leftCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(leftCard, ColorRGBA{51, 65, 85, 255});
    canvas.DrawText(32, 68, "1. TU PERSONAJE Y SERVICIO", ColorRGBA{56, 189, 248, 255}, 1);

    canvas.FillRoundedRect(RectInt{32, 84, 48, 48}, ColorRGBA{15, 23, 42, 255});
    canvas.DrawRoundedRect(RectInt{32, 84, 48, 48}, GetVerticalAccentColor(cfg.vertical));
    const PixelImage& selectedLogo32 = GetCompanyLogo32(cfg.vertical);
    if (selectedLogo32.IsValid()) {
        canvas.BlitImage(40, 92, selectedLogo32);
    } else {
        PixelSprites::DrawServiceIcon32(canvas, 40, 92, cfg.vertical);
    }

    const RectInt nameBtn{90, 84, 206, 22};
    canvas.FillRoundedRect(nameBtn, nameBtn.Contains(mousePos.posX, mousePos.posY) ? kNavyLight : ColorRGBA{15, 23, 42, 255});
    canvas.DrawRoundedRect(nameBtn, kBorderGray);
    canvas.DrawText(nameBtn.posX + 8, nameBtn.posY + 7, "Nombre: " + cfg.agentName + "  [Cambiar]",
                    ColorRGBA{248, 250, 252, 255}, 1);
    hitBoxes.push_back(UiHitBox{nameBtn, UiHitTargetKind::FreeCycleName, 0});

    const RectInt avatarBtn{90, 110, 206, 22};
    canvas.FillRoundedRect(avatarBtn, avatarBtn.Contains(mousePos.posX, mousePos.posY) ? kNavyLight : ColorRGBA{15, 23, 42, 255});
    canvas.DrawRoundedRect(avatarBtn, kBorderGray);
    canvas.DrawText(avatarBtn.posX + 8, avatarBtn.posY + 7,
                    "Aspecto: Estilo #" + std::to_string(cfg.avatarVariant + 1) + "  [Cambiar]",
                    ColorRGBA{203, 213, 225, 255}, 1);
    hitBoxes.push_back(UiHitBox{avatarBtn, UiHitTargetKind::FreeCycleAvatar, 0});

    canvas.DrawText(32, 144, "Centro de Soporte:", ColorRGBA{148, 163, 184, 255}, 1);
    constexpr std::array<ServiceVertical, 4> kVerticals = {
        ServiceVertical::DeliveryCare, ServiceVertical::AmbulanceEms,
        ServiceVertical::Emergency911, ServiceVertical::RideHailingBolt
    };
    for (std::size_t idx = 0; idx < kVerticals.size(); ++idx) {
        const ServiceVertical vert = kVerticals[idx];
        const int col = static_cast<int>(idx % 2);
        const int row = static_cast<int>(idx / 2);
        const RectInt vBtn{32 + col * 134, 158 + row * 34, 128, 28};
        const bool selected = (cfg.vertical == vert);
        const ColorRGBA accent = GetVerticalAccentColor(vert);
        canvas.FillRoundedRect(vBtn, selected ? accent : ColorRGBA{15, 23, 42, 255});
        canvas.DrawRoundedRect(vBtn, selected ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{51, 65, 85, 255});
        const PixelImage& btnLogo20 = GetCompanyLogo20(vert);
        if (btnLogo20.IsValid()) {
            canvas.BlitImage(vBtn.posX + 5, vBtn.posY + 4, btnLogo20);
        }
        canvas.DrawText(vBtn.posX + 29, vBtn.posY + 10, GetVerticalTitle(vert),
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{vBtn, UiHitTargetKind::FreeSelectVertical, static_cast<int>(vert)});
    }

    // EN: Right Column - Modifiable Game Options
    // ES: Columna Derecha - Opciones de Juego Modificables
    const RectInt rightCard{324, 58, 296, 246};
    canvas.FillRoundedRect(rightCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(rightCard, ColorRGBA{51, 65, 85, 255});
    canvas.DrawText(336, 68, "2. OPCIONES MODIFICABLES", ColorRGBA{250, 204, 21, 255}, 1);

    auto drawOptionRow = [&](const int rowY, const std::string& label, const std::string& value,
                             const UiHitTargetKind target) {
        const RectInt rowBtn{336, rowY, 272, 28};
        const bool hovered = rowBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(rowBtn, hovered ? kNavyLight : ColorRGBA{15, 23, 42, 255});
        canvas.DrawRoundedRect(rowBtn, hovered ? kActiveBlueHover : ColorRGBA{51, 65, 85, 255});
        canvas.DrawText(rowBtn.posX + 10, rowBtn.posY + 10, label, ColorRGBA{203, 213, 225, 255}, 1);
        const int valWidth = canvas.MeasureTextWidth(value);
        canvas.DrawText(rowBtn.posX + rowBtn.width - valWidth - 10, rowBtn.posY + 10,
                        value, ColorRGBA{56, 189, 248, 255}, 1);
        hitBoxes.push_back(UiHitBox{rowBtn, target, 0});
    };

    const std::string demandVal = (cfg.demandMode == 4) ? "DINÁMICA"
        : std::string(GetDemandLabel(static_cast<DemandLevel>(cfg.demandMode)));
    drawOptionRow(88,  "Demanda:", demandVal, UiHitTargetKind::FreeCycleDemand);
    drawOptionRow(124, "Máx. Chats Simultáneos:", std::to_string(cfg.maxConcurrentChats),
                  UiHitTargetKind::FreeCycleMaxChats);
    drawOptionRow(160, "Duración por Día:", std::to_string(cfg.shiftMinutes) + " min",
                  UiHitTargetKind::FreeCycleShiftMinutes);
    drawOptionRow(196, "Temporizador SLA Chat:", std::to_string(cfg.ticketSlaMinutes) + " min",
                  UiHitTargetKind::FreeCycleSlaMinutes);
    drawOptionRow(232, "Días de Trabajo:", std::to_string(cfg.workDays) + " días",
                  UiHitTargetKind::FreeCycleWorkDays);

    // EN: Start Free Mode Game button
    // ES: Botón para iniciar la partida en Modo Libre
    const RectInt startBtn{180, 314, 280, 32};
    canvas.FillRoundedRect(startBtn, startBtn.Contains(mousePos.posX, mousePos.posY) ? kGreenOnline : kActiveBlue);
    canvas.DrawRoundedRect(startBtn, ColorRGBA{255, 255, 255, 255});
    canvas.DrawText(startBtn.posX + 68, startBtn.posY + 12, "COMENZAR PARTIDA",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{startBtn, UiHitTargetKind::FreeStartGame, 0});
}

void GameRenderer::RenderStoryMode(PixelCanvas& canvas, const SupportGame& game,
                                   const PointInt mousePos,
                                   std::vector<UiHitBox>& hitBoxes) const {
    if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
        PixelSprites::DrawTitleCityForeground(canvas, game.GetAnimationClockSeconds());
    } else {
        PixelSprites::DrawTitleBackdropScene(canvas, game.GetAnimationClockSeconds());
    }
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, ColorRGBA{10, 15, 36, 150});

    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 50}, kNavySidebar);
    canvas.FillRect(RectInt{0, 50, kCanvasWidth, 2}, kYellowWidget);
    canvas.DrawText(24, 12, "MODO HISTORIA - ELIGE TU PERSONAJE", kYellowWidget, 1);
    canvas.DrawText(24, 28, "Cada protagonista tiene su propia historia y motivación para trabajar.",
                    ColorRGBA{203, 213, 225, 255}, 1);

    const RectInt backBtn{kCanvasWidth - 88, 14, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, ColorRGBA{148, 163, 184, 255});
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7, "< Volver", ColorRGBA{248, 250, 252, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackToTitle, 0});

    struct StoryCharCard {
        StoryCharacter character;
        ServiceVertical vertical;
        std::string_view name;
        std::string_view roleTag;
        std::string_view startingMoneyLabel;
        std::string_view motivation;
    };

    constexpr std::array<StoryCharCard, 3> kCharacters = {{
        {StoryCharacter::Laura, ServiceVertical::AmbulanceEms, "LAURA", "HealthHere", "$200",
         "Ex-enfermera de guardia. Busca estabilidad sin perder su vocación por salvar vidas."},
        {StoryCharacter::Kevin, ServiceVertical::DeliveryCare, "KEVIN", "FoodNow", "$150",
         "Estudiante de sistemas. Trabaja turnos largos para pagar su carrera y ayudar en casa."},
        {StoryCharacter::Sergi, ServiceVertical::Emergency911, "SERGI", "GuardNow", "$1000",
         "Veterano de seguridad privada. Conoce cada avenida y mantiene la calma bajo presión."}
    }};

    const int cardWidth = 182;
    const int cardHeight = 276;
    const int cardGap = 18;
    const int totalWidth = cardWidth * 3 + cardGap * 2;
    const int startX = (kCanvasWidth - totalWidth) / 2;
    const int startY = 62;

    for (std::size_t idx = 0; idx < kCharacters.size(); ++idx) {
        const auto& ch = kCharacters[idx];
        const RectInt cardRect{startX + static_cast<int>(idx) * (cardWidth + cardGap),
                               startY, cardWidth, cardHeight};
        const bool isHovered = cardRect.Contains(mousePos.posX, mousePos.posY);
        const ColorRGBA accent = GetVerticalAccentColor(ch.vertical);

        canvas.FillRoundedRect(cardRect, isHovered ? ColorRGBA{26, 38, 70, 245} : ColorRGBA{16, 24, 48, 235});
        canvas.DrawRoundedRect(cardRect, isHovered ? accent : ColorRGBA{71, 85, 105, 255});
        canvas.FillRect(RectInt{cardRect.posX + 1, cardRect.posY + 1, cardRect.width - 2, 4}, accent);
        const PixelImage& cardLogo20 = GetCompanyLogo20(ch.vertical);
        if (cardLogo20.IsValid()) {
            canvas.BlitImage(cardRect.posX + cardRect.width - 28, cardRect.posY + 10, cardLogo20);
        }

        const int frameWidth = 150;
        const int frameHeight = 114;
        const int portraitBoxX = cardRect.posX + (cardWidth - frameWidth) / 2;
        const int portraitBoxY = cardRect.posY + 10;
        DrawCozyWoodFrame(canvas, RectInt{portraitBoxX, portraitBoxY, frameWidth, frameHeight},
                          ColorRGBA{32, 26, 46, 255});
        if (ch.character == StoryCharacter::Laura && lauraImage_.IsValid()) {
            canvas.BlitImage(portraitBoxX + 3, portraitBoxY + 3, lauraImage_);
        } else if (ch.character == StoryCharacter::Kevin && kevinImage_.IsValid()) {
            canvas.BlitImage(portraitBoxX + 3, portraitBoxY + 3, kevinImage_);
        } else if (ch.character == StoryCharacter::Sergi && sergiImage_.IsValid()) {
            canvas.BlitImage(portraitBoxX + 3, portraitBoxY + 3, sergiImage_);
        } else {
            PixelSprites::DrawStoryPortrait48(canvas, portraitBoxX + (frameWidth - 48) / 2,
                                              portraitBoxY + (frameHeight - 48) / 2, ch.character);
        }

        canvas.DrawText(cardRect.posX + 14, cardRect.posY + 132, ch.name, ColorRGBA{248, 250, 252, 255}, 2);
        canvas.DrawText(cardRect.posX + 14, cardRect.posY + 150, ch.roleTag, accent, 1);
        canvas.DrawText(cardRect.posX + cardWidth - 46, cardRect.posY + 150,
                        ch.startingMoneyLabel, kGreenOnline, 1);
        canvas.DrawWrappedText(cardRect.posX + 14, cardRect.posY + 164, cardWidth - 28,
                               ch.motivation, ColorRGBA{203, 213, 225, 255}, 2);

        const RectInt selectBtn{cardRect.posX + 16, cardRect.posY + cardHeight - 32, cardWidth - 32, 22};
        canvas.FillRoundedRect(selectBtn, isHovered ? accent : kActiveBlue);
        canvas.DrawText(selectBtn.posX + 46, selectBtn.posY + 7, "ELEGIR",
                        ColorRGBA{255, 255, 255, 255}, 1);

        hitBoxes.push_back(UiHitBox{cardRect, UiHitTargetKind::StorySelectCharacter,
                                    static_cast<int>(ch.character)});
    }
}

void GameRenderer::RenderPlayerHome(PixelCanvas& canvas, const SupportGame& game,
                                    const PointInt mousePos,
                                    std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(kChatBg);

    // EN: Top header bar for Mi Casa (view house & interact with objects)
    // ES: Barra superior de Mi Casa (ver habitación e interactuar con objetos)
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, kYellowWidget);
    canvas.DrawText(20, 10, "MI CASA - HABITACIÓN", kYellowWidget, 1);
    canvas.DrawText(20, 25, "Haz clic en los objetos de tu casa para interactuar.",
                    kSkyPillBg, 1);

    const RectInt savesBtn{kCanvasWidth - 288, 11, 74, 22};
    canvas.FillRoundedRect(savesBtn, savesBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{88, 66, 148, 255} : ColorRGBA{58, 42, 108, 255});
    canvas.DrawRoundedRect(savesBtn, ColorRGBA{196, 181, 253, 255});
    canvas.DrawText(savesBtn.posX + 10, savesBtn.posY + 7, "PARTIDAS", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{savesBtn, UiHitTargetKind::OpenSaveSlots, 0});

    const RectInt openShopBtn{kCanvasWidth - 206, 11, 108, 22};
    canvas.FillRoundedRect(openShopBtn, openShopBtn.Contains(mousePos.posX, mousePos.posY) ? kAmberWarning : ColorRGBA{186, 112, 34, 255});
    canvas.DrawRoundedRect(openShopBtn, kYellowWidget);
    canvas.DrawText(openShopBtn.posX + 10, openShopBtn.posY + 7,
                    "TIENDA ($" + std::to_string(game.GetPlayerMoney()) + ")",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{openShopBtn, UiHitTargetKind::OpenHomeShop, 0});

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7, "< Volver",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackFromHome, 0});

    // EN: Left panel - Isometric room with interactive object hitboxes
    // ES: Panel izquierdo - Habitación isométrica con zonas interactivas por objeto
    const RectInt roomPanel{16, 54, 304, 294};
    DrawCozyWoodFrame(canvas, roomPanel, kPanelWhite);
    const int roomOriginX = roomPanel.posX + 12;
    const int roomOriginY = roomPanel.posY + 8;
    if (roomEmptyImage_.IsValid()) {
        canvas.BlitImage(roomOriginX, roomOriginY, roomEmptyImage_);
    }
    PixelSprites::DrawRoomFloorOverlay(canvas, roomOriginX, roomOriginY, game.GetEquippedFloor());

    constexpr auto kDefaultPlacements = GetDefaultHomePlacements();
    constexpr std::array<HomeItemKind, kHomeItemCount> kRenderOrder = {
        HomeItemKind::WovenRug,
        HomeItemKind::NightWindow,
        HomeItemKind::Bookshelf,
        HomeItemKind::CozyBed,
        HomeItemKind::ProDeskPc,
        HomeItemKind::PottedPlant
    };
    for (const HomeItemKind kind : kRenderOrder) {
        if (kind == HomeItemKind::ProDeskPc) {
            continue;
        }
        if (game.IsHomeItemOwned(kind)) {
            const std::size_t itemIdx = static_cast<std::size_t>(kind);
            const HomeObjectPlacement defaultPos = kDefaultPlacements[itemIdx];
            const HomeObjectPlacement customPos = game.GetHomeObjectPlacement(kind);
            PixelSprites::DrawHomeFurnitureItem(
                canvas,
                roomOriginX + (customPos.offsetX - defaultPos.offsetX),
                roomOriginY + (customPos.offsetY - defaultPos.offsetY),
                kind, game.GetAnimationClockSeconds());
        }
    }
    DrawRoomDeskSetup(canvas, roomOriginX, roomOriginY,
                      game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc),
                      game.IsHomeItemOwned(HomeItemKind::ProDeskPc),
                      game.GetAnimationClockSeconds());

    const bool editMode = game.IsHomeEditMode();
    const int heldObject = game.GetSelectedEditObject();
    if (editMode) {
        for (int gx = roomPanel.posX + 16; gx < roomPanel.posX + roomPanel.width - 8; gx += 20) {
            canvas.FillRect(RectInt{gx, roomPanel.posY + 12, 1, roomPanel.height - 24},
                            ColorRGBA{56, 189, 248, 35});
        }
        for (int gy = roomPanel.posY + 16; gy < roomPanel.posY + roomPanel.height - 8; gy += 20) {
            canvas.FillRect(RectInt{roomPanel.posX + 12, gy, roomPanel.width - 24, 1},
                            ColorRGBA{56, 189, 248, 35});
        }
    }

    // EN: Direct spatial hitboxes for objects inside the isometric room
    // ES: Zonas clicables espaciales para cada objeto dentro de la habitación
    struct RoomObjectZone {
        int payloadKind;
        RectInt zoneRect;
    };
    const auto posRug = game.GetHomeObjectPlacement(HomeItemKind::WovenRug);
    const auto posWin = game.GetHomeObjectPlacement(HomeItemKind::NightWindow);
    const auto posBook = game.GetHomeObjectPlacement(HomeItemKind::Bookshelf);
    const auto posBed = game.GetHomeObjectPlacement(HomeItemKind::CozyBed);
    const auto posPlant = game.GetHomeObjectPlacement(HomeItemKind::PottedPlant);
    const auto posDesk = game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc);
    const std::array<RoomObjectZone, 6> kRoomZones = {{
        {static_cast<int>(HomeItemKind::NightWindow), RectInt{roomOriginX + posWin.offsetX,   roomOriginY + posWin.offsetY, 38, 42}},
        {static_cast<int>(HomeItemKind::Bookshelf),   RectInt{roomOriginX + posBook.offsetX,  roomOriginY + posBook.offsetY, 46, 54}},
        {static_cast<int>(HomeItemKind::CozyBed),     RectInt{roomOriginX + posBed.offsetX,   roomOriginY + posBed.offsetY, 66, 54}},
        {static_cast<int>(HomeItemKind::PottedPlant), RectInt{roomOriginX + posPlant.offsetX, roomOriginY + posPlant.offsetY, 36, 42}},
        {static_cast<int>(HomeItemKind::WovenRug),    RectInt{roomOriginX + posRug.offsetX,   roomOriginY + posRug.offsetY, 66, 38}},
        {game.IsHomeItemOwned(HomeItemKind::ProDeskPc) ? static_cast<int>(HomeItemKind::ProDeskPc) : -1,
         RectInt{roomOriginX + posDesk.offsetX - 2, roomOriginY + posDesk.offsetY - 4, 68, 76}}
    }};
    if (editMode && heldObject >= 0) {
        for (const auto& zone : kRoomZones) {
            const int normalized = (zone.payloadKind < 0)
                ? static_cast<int>(HomeItemKind::ProDeskPc)
                : zone.payloadKind;
            if (normalized == heldObject) {
                canvas.DrawRoundedRect(zone.zoneRect, kYellowWidget);
                break;
            }
        }
        hitBoxes.push_back(UiHitBox{roomPanel, UiHitTargetKind::HomeEditPlaceAt, 0});
    } else {
        for (const auto& zone : kRoomZones) {
            const bool isOwnedOrPc = (zone.payloadKind < 0) ||
                game.IsHomeItemOwned(static_cast<HomeItemKind>(zone.payloadKind));
            if (!isOwnedOrPc) {
                continue;
            }
            if (zone.zoneRect.Contains(mousePos.posX, mousePos.posY) || editMode) {
                canvas.DrawRoundedRect(zone.zoneRect, editMode ? ColorRGBA{56, 189, 248, 180} : kYellowWidget);
            }
            hitBoxes.push_back(UiHitBox{zone.zoneRect, UiHitTargetKind::HomeInteractObject, zone.payloadKind});
        }
    }

    // EN: Right panel - Interactive Objects in Your House & Home Edit Mode toggle
    // ES: Panel derecho - Objetos en Tu Casa y botón de Modo Edición de Casa
    const RectInt objPanel{332, 54, 292, 294};
    DrawCozyWoodFrame(canvas, objPanel, kPanelWhite);
    canvas.DrawText(objPanel.posX + 14, objPanel.posY + 12,
                    editMode ? "EDITANDO CASA" : "OBJETOS EN TU CASA",
                    editMode ? kActiveBlue : kTextDark, 1);

    const RectInt editBtn{objPanel.posX + 148, objPanel.posY + 7, 68, 18};
    canvas.FillRoundedRect(editBtn, editMode ? kGreenOnline : kActiveBlue);
    canvas.DrawText(editBtn.posX + (editMode ? 18 : 14), editBtn.posY + 5,
                    editMode ? "LISTO" : "EDITAR", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{editBtn, UiHitTargetKind::ToggleHomeEditBtn, 0});

    const RectInt resetBtn{objPanel.posX + 220, objPanel.posY + 7, 60, 18};
    canvas.FillRoundedRect(resetBtn, resetBtn.Contains(mousePos.posX, mousePos.posY) ? kAmberWarning : kChatBg);
    canvas.DrawRoundedRect(resetBtn, kBorderGray);
    canvas.DrawText(resetBtn.posX + 6, resetBtn.posY + 5, "Reset", kTextDark, 1);
    hitBoxes.push_back(UiHitBox{resetBtn, UiHitTargetKind::ResetHomeLayoutBtn, 0});

    int listY = objPanel.posY + 30;
    const RectInt laptopBtn{objPanel.posX + 12, listY, objPanel.width - 24, 32};
    const bool laptopHover = laptopBtn.Contains(mousePos.posX, mousePos.posY);
    const bool laptopSelected = (editMode && heldObject == static_cast<int>(HomeItemKind::ProDeskPc));
    canvas.FillRoundedRect(laptopBtn, laptopSelected ? kAmberWarning : (laptopHover ? kActiveBlueHover : kActiveBlue));
    canvas.DrawRoundedRect(laptopBtn, kYellowWidget);
    canvas.DrawText(laptopBtn.posX + 10, laptopBtn.posY + 6,
                    game.IsHomeItemOwned(HomeItemKind::ProDeskPc) ? "Escritorio Pro + PC" : "Laptop de Trabajo",
                    ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(laptopBtn.posX + 10, laptopBtn.posY + 18,
                    editMode ? "Clic para mover con el mouse" : "Abrir escritorio del PC",
                    ColorRGBA{219, 234, 254, 255}, 1);
    hitBoxes.push_back(UiHitBox{laptopBtn, UiHitTargetKind::HomeInteractObject, -1});
    listY += 38;

    const auto catalog = GetHomeCatalog();
    for (const HomeCatalogItem& item : catalog) {
        if (item.itemKind == HomeItemKind::ProDeskPc || !game.IsHomeItemOwned(item.itemKind)) {
            continue;
        }
        const RectInt objBtn{objPanel.posX + 12, listY, objPanel.width - 24, 28};
        const bool isHovered = objBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(objBtn, isHovered ? kSkyPillBg : kChatBg);
        canvas.DrawRoundedRect(objBtn, isHovered ? kActiveBlue : kBorderGray);
        canvas.DrawText(objBtn.posX + 10, objBtn.posY + 10, item.itemTitle, kTextDark, 1);
        canvas.DrawText(objBtn.posX + objBtn.width - 78, objBtn.posY + 10, "Interactuar", kActiveBlue, 1);
        hitBoxes.push_back(UiHitBox{objBtn, UiHitTargetKind::HomeInteractObject,
                                    static_cast<int>(item.itemKind)});
        listY += 32;
    }

    const RectInt noteBox{objPanel.posX + 12, objPanel.posY + objPanel.height - 54,
                          objPanel.width - 24, 42};
    canvas.FillRoundedRect(noteBox, kSkyPillBg);
    canvas.DrawRoundedRect(noteBox, kSkyPillBorder);
    canvas.DrawWrappedText(noteBox.posX + 8, noteBox.posY + 7, noteBox.width - 16,
                           game.GetHomeInteractionNote(), kTextDark, 2);
}

void GameRenderer::RenderHomeShop(PixelCanvas& canvas, const SupportGame& game,
                                  const PointInt mousePos,
                                  std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(kChatBg);

    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, kYellowWidget);
    canvas.DrawText(20, 10, "TIENDA DEL HOGAR", kYellowWidget, 1);
    canvas.DrawText(20, 25, "Compra muebles y pisos con el dinero ganado en soporte.",
                    kSkyPillBg, 1);

    const std::string moneyText = "SALDO: $" + std::to_string(game.GetPlayerMoney());
    canvas.FillRoundedRect(RectInt{kCanvasWidth - 196, 11, 98, 22}, kGreenOnline);
    canvas.DrawText(kCanvasWidth - 188, 18, moneyText, ColorRGBA{255, 255, 255, 255}, 1);

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7, "< Volver",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackFromHome, 0});

    // EN: Left panel - Live room preview showing purchased items & floor
    // ES: Panel izquierdo - Vista previa en vivo de la habitación
    const RectInt roomPanel{16, 54, 304, 294};
    DrawCozyWoodFrame(canvas, roomPanel, kPanelWhite);
    const int roomOriginX = roomPanel.posX + 12;
    const int roomOriginY = roomPanel.posY + 8;
    if (roomEmptyImage_.IsValid()) {
        canvas.BlitImage(roomOriginX, roomOriginY, roomEmptyImage_);
    }
    PixelSprites::DrawRoomFloorOverlay(canvas, roomOriginX, roomOriginY, game.GetEquippedFloor());

    constexpr auto kDefaultPlacements = GetDefaultHomePlacements();
    constexpr std::array<HomeItemKind, kHomeItemCount> kRenderOrder = {
        HomeItemKind::WovenRug,
        HomeItemKind::NightWindow,
        HomeItemKind::Bookshelf,
        HomeItemKind::CozyBed,
        HomeItemKind::ProDeskPc,
        HomeItemKind::PottedPlant
    };
    for (const HomeItemKind kind : kRenderOrder) {
        if (kind == HomeItemKind::ProDeskPc) {
            continue;
        }
        if (game.IsHomeItemOwned(kind)) {
            const std::size_t itemIdx = static_cast<std::size_t>(kind);
            const HomeObjectPlacement defaultPos = kDefaultPlacements[itemIdx];
            const HomeObjectPlacement customPos = game.GetHomeObjectPlacement(kind);
            PixelSprites::DrawHomeFurnitureItem(
                canvas,
                roomOriginX + (customPos.offsetX - defaultPos.offsetX),
                roomOriginY + (customPos.offsetY - defaultPos.offsetY),
                kind, game.GetAnimationClockSeconds());
        }
    }
    DrawRoomDeskSetup(canvas, roomOriginX, roomOriginY,
                      game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc),
                      game.IsHomeItemOwned(HomeItemKind::ProDeskPc),
                      game.GetAnimationClockSeconds());

    // EN: Right panel - Shop Catalog with Muebles / Pisos tabs
    // ES: Panel derecho - Catálogo de Tienda con pestañas Muebles / Pisos
    const RectInt shopPanel{332, 54, 292, 294};
    DrawCozyWoodFrame(canvas, shopPanel, kPanelWhite);

    const RectInt mueblesTab{shopPanel.posX + 12, shopPanel.posY + 8, 130, 18};
    const RectInt pisosTab{shopPanel.posX + 150, shopPanel.posY + 8, 130, 18};
    const bool onFloorsTab = (game.GetHomeShopTab() == 1);

    canvas.FillRoundedRect(mueblesTab, !onFloorsTab ? kActiveBlue : kChatBg);
    canvas.DrawRoundedRect(mueblesTab, !onFloorsTab ? kActiveBlue : kBorderGray);
    canvas.DrawText(mueblesTab.posX + 38, mueblesTab.posY + 5, "MUEBLES",
                    !onFloorsTab ? ColorRGBA{255, 255, 255, 255} : kTextDark, 1);
    hitBoxes.push_back(UiHitBox{mueblesTab, UiHitTargetKind::HomeSelectShopTab, 0});

    canvas.FillRoundedRect(pisosTab, onFloorsTab ? kActiveBlue : kChatBg);
    canvas.DrawRoundedRect(pisosTab, onFloorsTab ? kActiveBlue : kBorderGray);
    canvas.DrawText(pisosTab.posX + 46, pisosTab.posY + 5, "PISOS",
                    onFloorsTab ? ColorRGBA{255, 255, 255, 255} : kTextDark, 1);
    hitBoxes.push_back(UiHitBox{pisosTab, UiHitTargetKind::HomeSelectShopTab, 1});

    if (!onFloorsTab) {
        const auto catalog = GetHomeCatalog();
        for (std::size_t idx = 0; idx < catalog.size(); ++idx) {
            const HomeCatalogItem& item = catalog[idx];
            const int cardY = shopPanel.posY + 32 + static_cast<int>(idx) * 42;
            const RectInt itemRect{shopPanel.posX + 12, cardY, shopPanel.width - 24, 36};
            const bool isOwned = game.IsHomeItemOwned(item.itemKind);
            const bool canAfford = game.GetPlayerMoney() >= item.priceDollars;
            const bool isHovered = itemRect.Contains(mousePos.posX, mousePos.posY);

            canvas.FillRoundedRect(itemRect, isOwned
                ? ColorRGBA{220, 244, 218, 255}
                : (isHovered ? kSkyPillBg : kChatBg));
            canvas.DrawRoundedRect(itemRect, isOwned ? kGreenOnline : kBorderGray);

            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 7, item.itemTitle, kTextDark, 1);
            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 20, item.description, kTextMuted, 1);

            const RectInt buyBadge{itemRect.posX + itemRect.width - 66, itemRect.posY + 8, 58, 20};
            if (isOwned) {
                canvas.FillRoundedRect(buyBadge, kGreenOnline);
                canvas.DrawText(buyBadge.posX + 8, buyBadge.posY + 6, "EN CASA",
                                ColorRGBA{255, 255, 255, 255}, 1);
            } else {
                canvas.FillRoundedRect(buyBadge, canAfford ? kActiveBlue : kTextMuted);
                canvas.DrawText(buyBadge.posX + 12, buyBadge.posY + 6,
                                "$" + std::to_string(item.priceDollars),
                                ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{itemRect, UiHitTargetKind::BuyHomeItem,
                                            static_cast<int>(item.itemKind)});
            }
        }
    } else {
        const auto floorCatalog = GetFloorCatalog();
        for (std::size_t idx = 0; idx < floorCatalog.size(); ++idx) {
            const FloorCatalogItem& floorItem = floorCatalog[idx];
            const int cardY = shopPanel.posY + 32 + static_cast<int>(idx) * 42;
            const RectInt itemRect{shopPanel.posX + 12, cardY, shopPanel.width - 24, 36};
            const bool isOwned = game.IsFloorOwned(floorItem.floorStyle);
            const bool isEquipped = (game.GetEquippedFloor() == floorItem.floorStyle);
            const bool canAfford = game.GetPlayerMoney() >= floorItem.priceDollars;
            const bool isHovered = itemRect.Contains(mousePos.posX, mousePos.posY);

            canvas.FillRoundedRect(itemRect, isEquipped
                ? ColorRGBA{220, 244, 218, 255}
                : (isHovered ? kSkyPillBg : kChatBg));
            canvas.DrawRoundedRect(itemRect, isEquipped ? kGreenOnline : kBorderGray);

            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 7, floorItem.floorTitle, kTextDark, 1);
            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 20, floorItem.description, kTextMuted, 1);

            const RectInt badge{itemRect.posX + itemRect.width - 66, itemRect.posY + 8, 58, 20};
            if (isEquipped) {
                canvas.FillRoundedRect(badge, kGreenOnline);
                canvas.DrawText(badge.posX + 10, badge.posY + 6, "EN USO",
                                ColorRGBA{255, 255, 255, 255}, 1);
            } else if (isOwned) {
                canvas.FillRoundedRect(badge, kAmberWarning);
                canvas.DrawText(badge.posX + 10, badge.posY + 6, "EQUIPAR",
                                ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{itemRect, UiHitTargetKind::BuyOrEquipFloor,
                                            static_cast<int>(floorItem.floorStyle)});
            } else {
                canvas.FillRoundedRect(badge, canAfford ? kActiveBlue : kTextMuted);
                canvas.DrawText(badge.posX + 12, badge.posY + 6,
                                "$" + std::to_string(floorItem.priceDollars),
                                ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{itemRect, UiHitTargetKind::BuyOrEquipFloor,
                                            static_cast<int>(floorItem.floorStyle)});
            }
        }
    }

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? kGreenOnline : kRedDanger;
        const RectInt toastRect{roomPanel.posX + 20, kCanvasHeight - 26, 264, 16};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 10, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }
}

void GameRenderer::RenderSaveSlots(PixelCanvas& canvas, const SupportGame& game,
                                   const PointInt mousePos,
                                   std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, ColorRGBA{167, 139, 250, 255});
    canvas.DrawText(20, 10, "PARTIDAS INDEPENDIENTES Y SNAPSHOTS", ColorRGBA{221, 214, 254, 255}, 1);
    canvas.DrawText(20, 25,
                    "Ranura activa #" + std::to_string(game.GetActiveSaveSlot() + 1) +
                    " | Cada ranura guarda su propio progreso.",
                    kSkyPillBg, 1);

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7, "< Volver",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackFromHome, 0});

    const auto& slotSummaries = game.GetSaveSlotSummaries();
    constexpr int kCardWidth = 296;
    constexpr int kCardHeight = 88;
    constexpr int kStartX = 18;
    constexpr int kStartY = 56;
    constexpr int kGapX = 12;
    constexpr int kGapY = 10;

    for (int slotIndex = 0; slotIndex < kMaxSaveSlots; ++slotIndex) {
        const SaveSlotSummary& slot = slotSummaries[static_cast<std::size_t>(slotIndex)];
        const int colIndex = slotIndex % 2;
        const int rowIndex = slotIndex / 2;
        const int cardX = kStartX + colIndex * (kCardWidth + kGapX);
        const int cardY = kStartY + rowIndex * (kCardHeight + kGapY);
        const RectInt cardRect{cardX, cardY, kCardWidth, kCardHeight};
        const bool isActiveSlot = (slotIndex == game.GetActiveSaveSlot());

        canvas.FillRoundedRect(cardRect, isActiveSlot ? ColorRGBA{30, 41, 72, 255} : ColorRGBA{22, 32, 56, 255});
        canvas.DrawRoundedRect(cardRect, isActiveSlot ? kYellowWidget : ColorRGBA{71, 85, 105, 255});

        const std::string slotHeader = "RANURA " + std::to_string(slotIndex + 1);
        canvas.DrawText(cardX + 10, cardY + 8, slotHeader, kYellowWidget, 1);

        if (slot.isOccupied) {
            const RectInt modeBadge{cardX + 76, cardY + 6, 72, 14};
            canvas.FillRoundedRect(modeBadge, slot.isStoryMode ? ColorRGBA{186, 112, 34, 255} : kActiveBlue);
            canvas.DrawText(modeBadge.posX + 8, modeBadge.posY + 3,
                            slot.isStoryMode ? "HISTORIA" : "LIBRE",
                            ColorRGBA{255, 255, 255, 255}, 1);
            canvas.DrawText(cardX + 156, cardY + 8, slot.savedTimestamp, ColorRGBA{148, 163, 184, 255}, 1);

            canvas.DrawText(cardX + 10, cardY + 25, slot.saveName, ColorRGBA{248, 250, 252, 255}, 1);
            const std::string statsLine = "Dia " + std::to_string(slot.currentDayIndex) + "/" +
                                          std::to_string(slot.activeWorkDays) +
                                          " | $" + std::to_string(slot.playerMoney) +
                                          " | Res:" + std::to_string(slot.resolvedCount) +
                                          " | Muebles:" + std::to_string(slot.ownedFurnitureCount) + "/6";
            canvas.DrawText(cardX + 10, cardY + 41, statsLine, kSkyPillBg, 1);

            const RectInt loadBtn{cardX + 10, cardY + 60, 84, 20};
            canvas.FillRoundedRect(loadBtn, loadBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{94, 184, 94, 255} : kGreenOnline);
            canvas.DrawText(loadBtn.posX + 20, loadBtn.posY + 6, "CARGAR", ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{loadBtn, UiHitTargetKind::LoadFromSlot, slotIndex});

            const RectInt saveBtn{cardX + 102, cardY + 60, 92, 20};
            canvas.FillRoundedRect(saveBtn, saveBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kActiveBlue);
            canvas.DrawText(saveBtn.posX + 12, saveBtn.posY + 6, "SNAPSHOT", ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{saveBtn, UiHitTargetKind::SaveToSlot, slotIndex});

            const RectInt deleteBtn{cardX + 202, cardY + 60, 84, 20};
            canvas.FillRoundedRect(deleteBtn, deleteBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{220, 60, 60, 255} : kRedDanger);
            canvas.DrawText(deleteBtn.posX + 18, deleteBtn.posY + 6, "BORRAR", ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{deleteBtn, UiHitTargetKind::DeleteSaveSlot, slotIndex});
        } else {
            canvas.DrawText(cardX + 82, cardY + 8, "- VACÍA -", ColorRGBA{148, 163, 184, 255}, 1);
            canvas.DrawText(cardX + 10, cardY + 28, "Partida independiente disponible.", ColorRGBA{148, 163, 184, 255}, 1);

            const RectInt newGameBtn{cardX + 10, cardY + 58, 132, 22};
            canvas.FillRoundedRect(newGameBtn, newGameBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kActiveBlue);
            canvas.DrawText(newGameBtn.posX + 16, newGameBtn.posY + 7, "NUEVA PARTIDA", ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{newGameBtn, UiHitTargetKind::NewGameInSlot, slotIndex});

            const RectInt saveHereBtn{cardX + 150, cardY + 58, 136, 22};
            canvas.FillRoundedRect(saveHereBtn, saveHereBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{88, 66, 148, 255} : ColorRGBA{58, 42, 108, 255});
            canvas.DrawText(saveHereBtn.posX + 14, saveHereBtn.posY + 7, "GUARDAR AQUÍ", ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{saveHereBtn, UiHitTargetKind::SaveToSlot, slotIndex});
        }
    }

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? kGreenOnline : kRedDanger;
        const RectInt toastRect{18, kCanvasHeight - 20, kCanvasWidth - 36, 15};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 10, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }
}

void GameRenderer::RenderNewGameMenu(PixelCanvas& canvas, const SupportGame& game,
                                     const PointInt mousePos,
                                     std::vector<UiHitBox>& hitBoxes) const {
    if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
    } else {
        canvas.Clear(ColorRGBA{15, 23, 42, 255});
    }
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, kActiveBlue);
    canvas.DrawText(20, 10, "NUEVA PARTIDA - ELIGE TU MODO", ColorRGBA{248, 250, 252, 255}, 1);
    canvas.DrawText(20, 25, "Ranura activa #" + std::to_string(game.GetActiveSaveSlot() + 1) +
                    " | Selecciona Modo Libre o Modo Historia.", kSkyPillBg, 1);

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7, "< Volver", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackToTitle, 0});

    const RectInt freeCard{44, 86, 260, 184};
    const bool freeHover = freeCard.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(freeCard, freeHover ? ColorRGBA{30, 58, 138, 240} : ColorRGBA{22, 32, 56, 235});
    canvas.DrawRoundedRect(freeCard, ColorRGBA{96, 165, 250, 255});
    canvas.DrawText(freeCard.posX + 68, freeCard.posY + 26, "MODO LIBRE", ColorRGBA{255, 255, 255, 255}, 2);
    canvas.DrawText(freeCard.posX + 24, freeCard.posY + 64, "Crea tu propio agente,", kSkyPillBg, 1);
    canvas.DrawText(freeCard.posX + 24, freeCard.posY + 80, "elige servicio, demanda,", kSkyPillBg, 1);
    canvas.DrawText(freeCard.posX + 24, freeCard.posY + 96, "duración y días laborales.", kSkyPillBg, 1);
    const RectInt freeAction{freeCard.posX + 36, freeCard.posY + 132, 188, 32};
    canvas.FillRoundedRect(freeAction, freeHover ? kActiveBlueHover : kActiveBlue);
    canvas.DrawText(freeAction.posX + 38, freeAction.posY + 11, "Iniciar Modo Libre", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{freeCard, UiHitTargetKind::TitleOpenFreeMode, 0});

    const RectInt storyCard{336, 86, 260, 184};
    const bool storyHover = storyCard.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(storyCard, storyHover ? ColorRGBA{118, 76, 48, 240} : ColorRGBA{34, 28, 48, 235});
    canvas.DrawRoundedRect(storyCard, kYellowWidget);
    canvas.DrawText(storyCard.posX + 54, storyCard.posY + 26, "MODO HISTORIA", kYellowWidget, 2);
    canvas.DrawText(storyCard.posX + 24, storyCard.posY + 64, "Elige entre Laura ($200),", ColorRGBA{248, 236, 204, 255}, 1);
    canvas.DrawText(storyCard.posX + 24, storyCard.posY + 80, "Kevin ($150) o Sergi ($1000)", ColorRGBA{248, 236, 204, 255}, 1);
    canvas.DrawText(storyCard.posX + 24, storyCard.posY + 96, "y progresa día a día.", ColorRGBA{248, 236, 204, 255}, 1);
    const RectInt storyAction{storyCard.posX + 36, storyCard.posY + 132, 188, 32};
    canvas.FillRoundedRect(storyAction, storyHover ? kAmberWarning : ColorRGBA{186, 112, 34, 255});
    canvas.DrawText(storyAction.posX + 32, storyAction.posY + 11, "Iniciar Modo Historia", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{storyCard, UiHitTargetKind::TitleOpenStoryMode, 0});
}

void GameRenderer::RenderCreationMode(PixelCanvas& canvas, const SupportGame& game,
                                      const PointInt mousePos,
                                      std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, kGreenOnline);
    canvas.DrawText(20, 10, "MODO CREACIÓN - CASA Y ESCENARIOS", ColorRGBA{220, 252, 231, 255}, 1);
    canvas.DrawText(20, 25, "Decora tu habitación o diseña un caso de soporte personalizado.", kSkyPillBg, 1);

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7, "< Volver", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackToTitle, 0});

    // EN: Left card - Home & Shop customization
    // ES: Tarjeta izquierda - Personalización de Mi Casa y Tienda
    const RectInt homeCard{24, 66, 286, 250};
    canvas.FillRoundedRect(homeCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(homeCard, kGreenOnline);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 14, "1. DISEÑAR MI CASA", ColorRGBA{134, 239, 172, 255}, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 34, "Explora tu habitación isométrica,", kSkyPillBg, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 48, "interactúa con tus objetos o compra", kSkyPillBg, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 62, "muebles y pisos nuevos.", kSkyPillBg, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 90,
                    "Saldo actual: $" + std::to_string(game.GetPlayerMoney()), kYellowWidget, 1);

    const RectInt goHomeBtn{homeCard.posX + 20, homeCard.posY + 132, 246, 36};
    canvas.FillRoundedRect(goHomeBtn, goHomeBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{94, 184, 94, 255} : kGreenOnline);
    canvas.DrawText(goHomeBtn.posX + 64, goHomeBtn.posY + 13, "ABRIR MI CASA", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{goHomeBtn, UiHitTargetKind::OpenPlayerHome, 0});

    const RectInt goShopBtn{homeCard.posX + 20, homeCard.posY + 182, 246, 36};
    canvas.FillRoundedRect(goShopBtn, goShopBtn.Contains(mousePos.posX, mousePos.posY) ? kAmberWarning : ColorRGBA{186, 112, 34, 255});
    canvas.DrawText(goShopBtn.posX + 66, goShopBtn.posY + 13, "ABRIR TIENDA", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{goShopBtn, UiHitTargetKind::OpenHomeShop, 0});

    // EN: Right card - Custom Support Scenario Builder
    // ES: Tarjeta derecha - Creador de Escenario de Soporte
    const RectInt scenarioCard{330, 66, 286, 250};
    canvas.FillRoundedRect(scenarioCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(scenarioCard, kActiveBlue);
    canvas.DrawText(scenarioCard.posX + 16, scenarioCard.posY + 14, "2. CREADOR DE CASOS", ColorRGBA{96, 165, 250, 255}, 1);

    const RectInt vertBtn{scenarioCard.posX + 18, scenarioCard.posY + 46, 250, 34};
    canvas.FillRoundedRect(vertBtn, vertBtn.Contains(mousePos.posX, mousePos.posY) ? kNavyLight : ColorRGBA{30, 41, 59, 255});
    canvas.DrawRoundedRect(vertBtn, ColorRGBA{71, 85, 105, 255});
    canvas.DrawText(vertBtn.posX + 10, vertBtn.posY + 6, "Vertical (clic para cambiar):", ColorRGBA{148, 163, 184, 255}, 1);
    canvas.DrawText(vertBtn.posX + 10, vertBtn.posY + 18, GetVerticalTitle(game.GetCreationVertical()), ColorRGBA{248, 250, 252, 255}, 1);
    const PixelImage& creationLogo20 = GetCompanyLogo20(game.GetCreationVertical());
    if (creationLogo20.IsValid()) {
        canvas.BlitImage(vertBtn.posX + vertBtn.width - 26, vertBtn.posY + 7, creationLogo20);
    }
    hitBoxes.push_back(UiHitBox{vertBtn, UiHitTargetKind::CycleCreationVertical, 0});

    static constexpr std::array<std::string_view, 4> kScenarioLabels = {
        "Pin GPS desincronizado",
        "Unidad varada / respaldo",
        "Cliente pide llamada directa",
        "Cargo duplicado / reembolso"
    };
    const std::string_view scenarioName =
        kScenarioLabels[static_cast<std::size_t>(std::clamp(game.GetCreationScenarioIndex(), 0, 3))];
    const RectInt scenBtn{scenarioCard.posX + 18, scenarioCard.posY + 92, 250, 34};
    canvas.FillRoundedRect(scenBtn, scenBtn.Contains(mousePos.posX, mousePos.posY) ? kNavyLight : ColorRGBA{30, 41, 59, 255});
    canvas.DrawRoundedRect(scenBtn, ColorRGBA{71, 85, 105, 255});
    canvas.DrawText(scenBtn.posX + 10, scenBtn.posY + 6, "Incidente (clic para cambiar):", ColorRGBA{148, 163, 184, 255}, 1);
    canvas.DrawText(scenBtn.posX + 10, scenBtn.posY + 18, scenarioName, kYellowWidget, 1);
    hitBoxes.push_back(UiHitBox{scenBtn, UiHitTargetKind::CycleCreationScenario, 0});

    const RectInt launchBtn{scenarioCard.posX + 18, scenarioCard.posY + 182, 250, 36};
    canvas.FillRoundedRect(launchBtn, launchBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kActiveBlue);
    canvas.DrawText(launchBtn.posX + 44, launchBtn.posY + 13, "PROBAR CASO EN VIVO", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{launchBtn, UiHitTargetKind::LaunchCreationTest, 0});
}

void GameRenderer::RenderOptionsMenu(PixelCanvas& canvas, const SupportGame& game,
                                     const PointInt mousePos,
                                     std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 44}, kNavySidebar);
    canvas.FillRect(RectInt{0, 44, kCanvasWidth, 2}, kYellowWidget);
    canvas.DrawText(20, 10, "OPCIONES DEL SISTEMA", kYellowWidget, 1);
    canvas.DrawText(20, 25, "Configura sonido, voz TTS y ranura de guardado.", kSkyPillBg, 1);

    const RectInt backBtn{kCanvasWidth - 88, 11, 68, 22};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kNavyLight);
    canvas.DrawRoundedRect(backBtn, kWoodHighlight);
    canvas.DrawText(backBtn.posX + 12, backBtn.posY + 7, "< Volver", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::BackToTitle, 0});

    const RectInt panelRect{110, 74, 420, 230};
    canvas.FillRoundedRect(panelRect, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(panelRect, ColorRGBA{71, 85, 105, 255});

    canvas.DrawText(panelRect.posX + 20, panelRect.posY + 24, "Audio, Timbres, Burbujas y Voz TTS:", ColorRGBA{248, 250, 252, 255}, 1);
    const RectInt audioBtn{panelRect.posX + 260, panelRect.posY + 16, 136, 26};
    const bool audioOn = game.IsAudioEnabled();
    canvas.FillRoundedRect(audioBtn, audioOn ? kGreenOnline : kRedDanger);
    canvas.DrawText(audioBtn.posX + 28, audioBtn.posY + 8, audioOn ? "ACTIVADO" : "SILENCIADO",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{audioBtn, UiHitTargetKind::ToggleAudioOption, 0});

    canvas.DrawText(panelRect.posX + 20, panelRect.posY + 78, "Motor IA Local (Qwen2.5-0.5B):", ColorRGBA{248, 250, 252, 255}, 1);
    canvas.DrawText(panelRect.posX + 260, panelRect.posY + 78,
                    game.IsAiModelLoaded() ? "CARGADO (Offline)" : "RESPALDO",
                    game.IsAiModelLoaded() ? ColorRGBA{134, 239, 172, 255} : kAmberWarning, 1);

    canvas.DrawText(panelRect.posX + 20, panelRect.posY + 128,
                    "Ranura de Guardado Activa: #" + std::to_string(game.GetActiveSaveSlot() + 1),
                    ColorRGBA{248, 250, 252, 255}, 1);
    const RectInt slotsBtn{panelRect.posX + 20, panelRect.posY + 160, 376, 32};
    canvas.FillRoundedRect(slotsBtn, slotsBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{88, 66, 148, 255} : ColorRGBA{58, 42, 108, 255});
    canvas.DrawText(slotsBtn.posX + 106, slotsBtn.posY + 11, "GESTIONAR PARTIDAS", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{slotsBtn, UiHitTargetKind::OpenSaveSlots, 0});

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? kGreenOnline : kRedDanger;
        const RectInt toastRect{110, kCanvasHeight - 28, 420, 16};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 10, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }
}

void GameRenderer::RenderPcDesktop(PixelCanvas& canvas, const SupportGame& game,
                                   const PointInt mousePos,
                                   std::vector<UiHitBox>& hitBoxes) const {
    // EN: Pixel-art desktop wallpaper with subtle horizon gradient and geometric mountain/grid motif
    // ES: Fondo de pantalla pixel art del escritorio con degradado y motivo geométrico
    for (int rowY = 0; rowY < kCanvasHeight - 30; ++rowY) {
        const int ratio = (rowY * 100) / (kCanvasHeight - 30);
        const auto redCh = static_cast<std::uint8_t>(18 + (ratio * 24) / 100);
        const auto greenCh = static_cast<std::uint8_t>(38 + (ratio * 58) / 100);
        const auto blueCh = static_cast<std::uint8_t>(78 + (ratio * 64) / 100);
        canvas.FillRect(RectInt{0, rowY, kCanvasWidth, 1}, ColorRGBA{redCh, greenCh, blueCh, 255});
    }
    for (int gridX = 0; gridX < kCanvasWidth; gridX += 32) {
        canvas.FillRect(RectInt{gridX, 0, 1, kCanvasHeight - 30}, ColorRGBA{255, 255, 255, 18});
    }
    for (int gridY = 0; gridY < kCanvasHeight - 30; gridY += 32) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{255, 255, 255, 18});
    }

    // EN: Cozy desktop wallpaper sun & distant skyline silhouette
    // ES: Sol pixel art y silueta urbana en el fondo de pantalla
    canvas.FillRoundedRect(RectInt{470, 54, 48, 48}, ColorRGBA{251, 191, 36, 170});
    canvas.FillRect(RectInt{0, kCanvasHeight - 78, 640, 48}, ColorRGBA{15, 23, 42, 130});
    canvas.FillRect(RectInt{380, kCanvasHeight - 112, 46, 82}, ColorRGBA{15, 23, 42, 170});
    canvas.FillRect(RectInt{434, kCanvasHeight - 134, 58, 104}, ColorRGBA{15, 23, 42, 185});
    canvas.FillRect(RectInt{500, kCanvasHeight - 96, 44, 66}, ColorRGBA{15, 23, 42, 170});
    canvas.FillRect(RectInt{552, kCanvasHeight - 122, 62, 92}, ColorRGBA{15, 23, 42, 180});

    // EN: Top-right OS user badge
    // ES: Insignia superior derecha del usuario del sistema
    const std::string userBadge = "Usuario: " + game.GetActiveAgentName();
    const int badgeW = canvas.MeasureTextWidth(userBadge) + 18;
    canvas.FillRoundedRect(RectInt{kCanvasWidth - badgeW - 14, 12, badgeW, 20}, ColorRGBA{15, 23, 42, 190});
    canvas.DrawRoundedRect(RectInt{kCanvasWidth - badgeW - 14, 12, badgeW, 20}, ColorRGBA{96, 165, 250, 255});
    canvas.DrawText(kCanvasWidth - badgeW - 5, 18, userBadge, ColorRGBA{224, 242, 254, 255}, 1);

    // EN: Desktop shortcut 1 - LoG corporate clock-in application
    // ES: Acceso directo 1 - Programa independiente de marcaje LoG
    const bool clockedIn = game.IsClockedInToday();
    const RectInt logIconRect{34, 34, 96, 84};
    const bool logHover = logIconRect.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(logIconRect, logHover ? ColorRGBA{59, 130, 246, 175} : ColorRGBA{15, 23, 42, 145});
    canvas.DrawRoundedRect(logIconRect, clockedIn ? kGreenOnline : kAmberWarning);

    const RectInt logBox{logIconRect.posX + 26, logIconRect.posY + 10, 44, 40};
    canvas.FillRoundedRect(logBox, clockedIn ? kGreenOnline : ColorRGBA{186, 112, 34, 255});
    canvas.DrawRoundedRect(logBox, ColorRGBA{255, 255, 255, 255});
    canvas.DrawText(logBox.posX + 6, logBox.posY + 14, "LoG", ColorRGBA{255, 255, 255, 255}, 2);
    canvas.DrawText(logIconRect.posX + 16, logIconRect.posY + 57, "Marcaje LoG",
                    ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(logIconRect.posX + 18, logIconRect.posY + 69,
                    clockedIn ? "MARCADO" : "PENDIENTE",
                    clockedIn ? ColorRGBA{134, 239, 172, 255} : kYellowWidget, 1);
    hitBoxes.push_back(UiHitBox{logIconRect, UiHitTargetKind::DesktopOpenLoG, 0});

    // EN: Desktop shortcut 2 - SuperSupport application (requires LoG clock-in first)
    // ES: Acceso directo 2 - Programa SuperSupport (requiere haber marcado en LoG)
    const RectInt appIconRect{34, 132, 96, 84};
    const bool appHover = appIconRect.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(appIconRect, appHover ? ColorRGBA{59, 130, 246, 175} : ColorRGBA{15, 23, 42, 145});
    canvas.DrawRoundedRect(appIconRect, clockedIn ? kYellowWidget : ColorRGBA{100, 116, 139, 180});

    const RectInt iconBox{appIconRect.posX + 26, appIconRect.posY + 10, 44, 40};
    canvas.FillRoundedRect(iconBox, clockedIn ? kActiveBlue : ColorRGBA{51, 65, 85, 255});
    canvas.DrawRoundedRect(iconBox, ColorRGBA{255, 255, 255, 255});
    const PixelImage& activeLogo32 = GetCompanyLogo32(game.GetActiveVertical());
    if (activeLogo32.IsValid()) {
        canvas.BlitImage(iconBox.posX + 6, iconBox.posY + 4, activeLogo32);
    } else {
        canvas.DrawText(iconBox.posX + 10, iconBox.posY + 13, "SS", ColorRGBA{255, 255, 255, 255}, 2);
    }
    canvas.DrawText(appIconRect.posX + 12, appIconRect.posY + 57, "SuperSupport",
                    ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(appIconRect.posX + 18, appIconRect.posY + 69,
                    clockedIn ? "[Abrir]" : "[Marca LoG]",
                    clockedIn ? kYellowWidget : ColorRGBA{148, 163, 184, 255}, 1);
    hitBoxes.push_back(UiHitBox{appIconRect, UiHitTargetKind::DesktopOpenSuperSupport, 0});

    // EN: Desktop Clock & Weekly Work/Rest Calendar widget
    // ES: Widget de Reloj y Calendario de días laborales y libres en el escritorio
    const RectInt clockCard{316, 40, 304, 224};
    canvas.FillRoundedRect(clockCard, ColorRGBA{15, 23, 42, 220});
    canvas.DrawRoundedRect(clockCard, ColorRGBA{96, 165, 250, 255});

    const float shiftDur = std::max(1.0F, game.GetActiveShiftDurationSeconds());
    const float elapsedRatio = clockedIn
        ? std::clamp(1.0F - (game.GetShiftRemainingSeconds() / shiftDur), 0.0F, 1.0F)
        : 0.0F;
    const int totalMinutes = 8 * 60 + static_cast<int>(elapsedRatio * 8.0F * 60.0F);
    const int clockHour = totalMinutes / 60;
    const int clockMin = totalMinutes % 60;
    const std::string clockStr =
        (clockHour < 10 ? "0" : "") + std::to_string(clockHour) + ":" +
        (clockMin < 10 ? "0" : "") + std::to_string(clockMin);

    canvas.DrawText(clockCard.posX + 14, clockCard.posY + 12, "RELOJ Y CALENDARIO", kYellowWidget, 1);
    canvas.DrawText(clockCard.posX + 14, clockCard.posY + 30, clockStr + " HRS",
                    ColorRGBA{248, 250, 252, 255}, 2);
    canvas.DrawText(clockCard.posX + 150, clockCard.posY + 34,
                    "Turno: " + FormatClockMmSs(game.GetShiftRemainingSeconds()),
                    kSkyPillBg, 1);
    canvas.DrawText(clockCard.posX + 14, clockCard.posY + 56,
                    "Jornada: 08:00 - 16:00  |  Laborales: " +
                    std::to_string(game.GetActiveWorkDays()) + "d",
                    ColorRGBA{148, 163, 184, 255}, 1);

    canvas.FillRect(RectInt{clockCard.posX + 12, clockCard.posY + 74, clockCard.width - 24, 1},
                    ColorRGBA{51, 65, 85, 255});
    canvas.DrawText(clockCard.posX + 14, clockCard.posY + 84,
                    "Calendario Semanal (Trabajo vs Libre):",
                    ColorRGBA{203, 213, 225, 255}, 1);

    static constexpr std::array<std::string_view, 7> kWeekDays = {
        "Lun", "Mar", "Mie", "Jue", "Vie", "Sab", "Dom"
    };
    const int workDays = game.GetActiveWorkDays();
    const int todayIndex = game.GetCurrentDayIndex();
    for (int dayIdx = 0; dayIdx < 7; ++dayIdx) {
        const int colIdx = dayIdx % 4;
        const int rowIdx = dayIdx / 4;
        const int cellX = clockCard.posX + 14 + colIdx * 70;
        const int cellY = clockCard.posY + 104 + rowIdx * 54;
        const RectInt dayCell{cellX, cellY, 64, 46};

        const int oneBasedDay = dayIdx + 1;
        const bool isFreeDay = oneBasedDay > workDays;
        const bool isToday = (oneBasedDay == todayIndex);
        const bool isDone = (!isFreeDay && oneBasedDay < todayIndex);

        ColorRGBA cellBg{30, 41, 59, 255};
        ColorRGBA cellBorder{71, 85, 105, 255};
        std::string_view statusTag = "TRAB";
        ColorRGBA tagColor{148, 163, 184, 255};

        if (isFreeDay) {
            cellBg = ColorRGBA{19, 78, 74, 255};
            cellBorder = ColorRGBA{45, 212, 191, 255};
            statusTag = "LIBRE";
            tagColor = ColorRGBA{153, 246, 228, 255};
        } else if (isToday) {
            cellBg = ColorRGBA{58, 42, 108, 255};
            cellBorder = kYellowWidget;
            statusTag = "HOY";
            tagColor = kYellowWidget;
        } else if (isDone) {
            cellBg = ColorRGBA{20, 83, 45, 255};
            cellBorder = kGreenOnline;
            statusTag = "LISTO";
            tagColor = ColorRGBA{134, 239, 172, 255};
        }

        canvas.FillRoundedRect(dayCell, cellBg);
        canvas.DrawRoundedRect(dayCell, cellBorder);
        canvas.DrawText(dayCell.posX + 8, dayCell.posY + 7, kWeekDays[static_cast<std::size_t>(dayIdx)],
                        ColorRGBA{248, 250, 252, 255}, 1);
        canvas.DrawText(dayCell.posX + 8, dayCell.posY + 26, statusTag, tagColor, 1);
    }

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? kGreenOnline : kRedDanger;
        const RectInt toastRect{150, kCanvasHeight - 54, 340, 16};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 10, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }

    // EN: Bottom OS taskbar with Power Off PC button and system status
    // ES: Barra de tareas inferior con el botón Apagar PC y estado del sistema
    const int taskbarY = kCanvasHeight - 30;
    canvas.FillRect(RectInt{0, taskbarY, kCanvasWidth, 30}, ColorRGBA{15, 23, 42, 245});
    canvas.FillRect(RectInt{0, taskbarY, kCanvasWidth, 2}, ColorRGBA{56, 189, 248, 255});

    const RectInt powerBtn{10, taskbarY + 5, 96, 20};
    const bool powerHover = powerBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(powerBtn, powerHover ? ColorRGBA{220, 38, 38, 255} : kRedDanger);
    canvas.DrawRoundedRect(powerBtn, ColorRGBA{254, 202, 202, 255});
    canvas.DrawText(powerBtn.posX + 14, powerBtn.posY + 6, "Apagar PC",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{powerBtn, UiHitTargetKind::DesktopPowerOffPc, 0});

    canvas.DrawText(120, taskbarY + 11,
                    "Haz clic en SuperSupport para iniciar sesión en LoG.",
                    ColorRGBA{148, 163, 184, 255}, 1);
    canvas.DrawText(kCanvasWidth - 88, taskbarY + 11,
                    "Día " + std::to_string(game.GetCurrentDayIndex()) + "/" +
                    std::to_string(game.GetActiveWorkDays()),
                    kYellowWidget, 1);
}

void GameRenderer::RenderLoGClockIn(PixelCanvas& canvas, const SupportGame& game,
                                    const PointInt mousePos,
                                    std::vector<UiHitBox>& hitBoxes) const {
    if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
    } else {
        canvas.Clear(ColorRGBA{18, 24, 48, 255});
    }
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, ColorRGBA{15, 23, 42, 160});

    // EN: LoG Corporate Clock-In Portal card
    // ES: Tarjeta del portal corporativo de marcaje LoG
    const RectInt logCard{150, 44, 340, 266};
    DrawCozyWoodFrame(canvas, logCard, kPanelWhite);
    canvas.FillRect(RectInt{logCard.posX + 2, logCard.posY + 2, logCard.width - 4, 34},
                    kNavySidebar);

    const bool clockingOut = game.IsClockedInToday();
    canvas.FillRoundedRect(RectInt{logCard.posX + 14, logCard.posY + 8, 34, 22}, kYellowWidget);
    canvas.DrawText(logCard.posX + 20, logCard.posY + 15, "LoG", kNavySidebar, 1);
    canvas.DrawText(logCard.posX + 58, logCard.posY + 11,
                    clockingOut ? "MARCAJE DE SALIDA (ACTIVO)" : "MARCAJE DE ENTRADA",
                    ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(logCard.posX + 58, logCard.posY + 23,
                    std::string(GetVerticalTitle(game.GetActiveVertical())) + " - " +
                    game.GetActiveAgentName(), kSkyBubble, 1);

    // EN: Reminder of assigned username & PIN so the player can always clock in
    // ES: Recordatorio de usuario y PIN asignados para poder marcar siempre
    const RectInt hintBox{logCard.posX + 20, logCard.posY + 46, 300, 22};
    canvas.FillRoundedRect(hintBox, kSkyPillBg);
    canvas.DrawRoundedRect(hintBox, kSkyPillBorder);
    canvas.DrawText(hintBox.posX + 10, hintBox.posY + 7,
                    "Credenciales: Usuario \"" + game.GetExpectedUsername() +
                    "\" | PIN \"" + game.GetExpectedPin() + "\"",
                    kTextDark, 1);

    const bool cursorBlink = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F;
    const int focused = game.GetLoGFocusedField();

    // EN: Username input field
    // ES: Campo de entrada de Usuario
    canvas.DrawText(logCard.posX + 20, logCard.posY + 80, "Usuario:", kTextDark, 1);
    const RectInt userBox{logCard.posX + 20, logCard.posY + 92, 300, 24};
    canvas.FillRoundedRect(userBox, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(userBox, (focused == 0) ? kActiveBlue : kBorderGray);
    const std::string userDisplay = game.GetLoGUsernameInput() +
        ((focused == 0 && cursorBlink) ? "|" : "");
    canvas.DrawText(userBox.posX + 8, userBox.posY + 8, userDisplay, kTextDark, 1);
    hitBoxes.push_back(UiHitBox{userBox, UiHitTargetKind::LoGFocusField, 0});

    // EN: PIN input field (masked with '*')
    // ES: Campo de entrada de PIN (enmascarado con '*')
    canvas.DrawText(logCard.posX + 20, logCard.posY + 128, "PIN:", kTextDark, 1);
    const RectInt pinBox{logCard.posX + 20, logCard.posY + 140, 300, 24};
    canvas.FillRoundedRect(pinBox, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(pinBox, (focused == 1) ? kActiveBlue : kBorderGray);
    std::string maskedPin(game.GetLoGPinInput().size(), '*');
    if (focused == 1 && cursorBlink) {
        maskedPin.push_back('|');
    }
    canvas.DrawText(pinBox.posX + 8, pinBox.posY + 8, maskedPin, kTextDark, 1);
    hitBoxes.push_back(UiHitBox{pinBox, UiHitTargetKind::LoGFocusField, 1});

    canvas.DrawText(logCard.posX + 20, logCard.posY + 174,
                    "Tip: Usa Tab para cambiar campo y Enter para marcar.",
                    kTextMuted, 1);

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? kGreenOnline : kRedDanger;
        const RectInt toastRect{logCard.posX + 20, logCard.posY + 190, 300, 16};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 8, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }

    const RectInt clockInBtn{logCard.posX + 20, logCard.posY + 220, 174, 28};
    const bool btnHover = clockInBtn.Contains(mousePos.posX, mousePos.posY);
    const ColorRGBA btnColor = clockingOut
        ? (btnHover ? ColorRGBA{220, 38, 38, 255} : kRedDanger)
        : (btnHover ? ColorRGBA{94, 184, 94, 255} : kGreenOnline);
    canvas.FillRoundedRect(clockInBtn, btnColor);
    canvas.DrawRoundedRect(clockInBtn, ColorRGBA{255, 255, 255, 255});
    canvas.DrawText(clockInBtn.posX + 34, clockInBtn.posY + 10,
                    clockingOut ? "MARCAR SALIDA" : "MARCAR ENTRADA",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{clockInBtn, UiHitTargetKind::LoGSubmitClockIn, 0});

    const RectInt backHomeBtn{logCard.posX + 206, logCard.posY + 220, 114, 28};
    canvas.FillRoundedRect(backHomeBtn,
                           backHomeBtn.Contains(mousePos.posX, mousePos.posY) ? kSkyPillBg : kChatBg);
    canvas.DrawRoundedRect(backHomeBtn, kBorderGray);
    canvas.DrawText(backHomeBtn.posX + 14, backHomeBtn.posY + 10,
                    "< Escritorio", kTextDark, 1);
    hitBoxes.push_back(UiHitBox{backHomeBtn, UiHitTargetKind::LoGBackToHome, 0});
}

void GameRenderer::RenderShiftWorkspace(PixelCanvas& canvas, const SupportGame& game,
                                          const PointInt mousePos,
                                          std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(kChatBg);

    RenderNavSidebar(canvas, game, mousePos, hitBoxes);
    RenderChatQueue(canvas, game, mousePos, hitBoxes);
    RenderChatPanel(canvas, game, mousePos, hitBoxes);
    RenderInspectorPanel(canvas, game, mousePos, hitBoxes);
}

void GameRenderer::RenderNavSidebar(PixelCanvas& canvas, const SupportGame& game,
                                    const PointInt mousePos,
                                    std::vector<UiHitBox>& hitBoxes) const {
    canvas.FillRect(RectInt{0, 0, kNavSidebarWidth, kCanvasHeight}, kNavySidebar);

    // EN: Top brand badge showing the active company's 20x20 pixel logo
    // ES: Insignia superior mostrando el logo pixel art 20x20 de la empresa activa
    const ColorRGBA accent = GetVerticalAccentColor(game.GetActiveVertical());
    const PixelImage& navLogo20 = GetCompanyLogo20(game.GetActiveVertical());
    if (navLogo20.IsValid()) {
        canvas.BlitImage(4, 6, navLogo20);
    } else {
        canvas.FillRoundedRect(RectInt{4, 6, 20, 16}, accent);
        canvas.DrawText(8, 10, "SS", ColorRGBA{255, 255, 255, 255}, 1);
    }

    // EN: Vertical navigation icons (Metrics, Active Chats, Archive)
    // ES: Íconos de navegación vertical (Métricas, Chats Activos, Archivo)
    for (int navIdx = 0; navIdx < 3; ++navIdx) {
        const RectInt navBtn{3, 38 + navIdx * 26, 22, 22};
        const bool isActive = (game.GetActiveNavTab() == navIdx);
        const bool isHovered = navBtn.Contains(mousePos.posX, mousePos.posY);

        if (isActive) {
            canvas.FillRoundedRect(navBtn, kActiveBlue);
        } else if (isHovered) {
            canvas.FillRoundedRect(navBtn, kNavyLight);
        }

        PixelSprites::DrawNavIcon10(
            canvas, navBtn.posX + 6, navBtn.posY + 6, navIdx,
            isActive ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{148, 163, 184, 255});

        hitBoxes.push_back(UiHitBox{navBtn, UiHitTargetKind::NavTab, navIdx});
    }

    // EN: House / Shop button in left sidebar
    // ES: Botón de Mi Casa / Tienda en la barra lateral izquierda
    const RectInt homeSideBtn{3, 38 + 3 * 26, 22, 22};
    canvas.FillRoundedRect(homeSideBtn,
                           homeSideBtn.Contains(mousePos.posX, mousePos.posY) ? kGreenOnline : kNavyLight);
    canvas.DrawText(homeSideBtn.posX + 8, homeSideBtn.posY + 7, "$", kYellowWidget, 1);
    hitBoxes.push_back(UiHitBox{homeSideBtn, UiHitTargetKind::OpenPlayerHome, 0});

    // EN: Bottom yellow logout button to close the support session and return to Mi Casa
    // ES: Botón amarillo inferior para cerrar sesión del programa de soporte y volver a Mi Casa
    const RectInt logoutBtn{3, kCanvasHeight - 28, 22, 22};
    const bool logoutHover = logoutBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(logoutBtn, logoutHover ? kAmberWarning : kYellowWidget);
    PixelSprites::DrawNavIcon10(canvas, logoutBtn.posX + 6, logoutBtn.posY + 6, 3, kNavySidebar);
    hitBoxes.push_back(UiHitBox{logoutBtn, UiHitTargetKind::LogOutSupportBtn, 0});
}

void GameRenderer::RenderChatQueue(PixelCanvas& canvas, const SupportGame& game,
                                   const PointInt mousePos,
                                   std::vector<UiHitBox>& hitBoxes) const {
    const int queueX = kNavSidebarWidth;
    canvas.FillRect(RectInt{queueX, 0, kQueuePanelWidth, kCanvasHeight}, kPanelWhite);
    canvas.FillRect(RectInt{queueX + kQueuePanelWidth - 1, 0, 1, kCanvasHeight}, kBorderGray);

    // EN: Clickable Online / Offline status toggle header
    // ES: Encabezado clicable para alternar En línea / Fuera de línea
    canvas.FillRect(RectInt{queueX, 0, kQueuePanelWidth - 1, kTopBarHeight}, kPanelWhite);
    canvas.FillRect(RectInt{queueX, kTopBarHeight - 1, kQueuePanelWidth - 1, 1}, kBorderGray);
    const RectInt statusToggleBtn{queueX + 2, 2, kQueuePanelWidth - 5, kTopBarHeight - 4};
    const bool onlineActive = game.IsSupportOnline();
    if (statusToggleBtn.Contains(mousePos.posX, mousePos.posY)) {
        canvas.FillRoundedRect(statusToggleBtn, kSkyPillBg);
    }
    canvas.FillCircle(queueX + 9, 10, 3, onlineActive ? kGreenOnline : kRedDanger);
    canvas.DrawText(queueX + 16, 6, onlineActive ? "En línea" : "Fuera línea",
                    onlineActive ? kTextDark : kRedDanger, 1);
    hitBoxes.push_back(UiHitBox{statusToggleBtn, UiHitTargetKind::ToggleSupportOnlineBtn, 0});

    const auto& tickets = game.GetActiveTickets();
    const int rowHeight = 48;
    for (std::size_t idx = 0; idx < tickets.size(); ++idx) {
        const SupportTicket& ticket = tickets[idx];
        const int rowY = kTopBarHeight + static_cast<int>(idx) * rowHeight;
        const RectInt rowRect{queueX, rowY, kQueuePanelWidth - 1, rowHeight};
        const bool isSelected = (static_cast<int>(idx) == game.GetSelectedTicketIndex());
        const bool isHovered = rowRect.Contains(mousePos.posX, mousePos.posY);

        if (isSelected) {
            canvas.FillRect(rowRect, ColorRGBA{239, 246, 255, 255});
            canvas.FillRect(RectInt{queueX, rowY, 3, rowHeight}, kActiveBlue);
        } else if (isHovered) {
            canvas.FillRect(rowRect, ColorRGBA{248, 250, 252, 255});
        }
        canvas.FillRect(RectInt{queueX, rowY + rowHeight - 1, kQueuePanelWidth - 1, 1},
                        ColorRGBA{226, 232, 240, 255});

        // EN: Circular SLA timer ring + 12x12 pixel-art avatar; turns red at <= 01:01 (61s)
        // ES: Anillo circular SLA + avatar 12x12; fondo rojo cuando quedan <= 01:01 (61s)
        const bool isRedAlert = (ticket.slaRemainingSeconds <= kTicketRedAlertSeconds);
        const float slaRatio = ticket.slaRemainingSeconds / std::max(1.0F, ticket.slaTotalSeconds);
        const ColorRGBA ringColor = isRedAlert ? kRedDanger
            : ((slaRatio > 0.55F) ? kGreenOnline : kAmberWarning);

        const int avatarCenterX = queueX + 18;
        const int avatarCenterY = rowY + 22;
        if (isRedAlert) {
            canvas.FillCircle(avatarCenterX, avatarCenterY, 11, kRedDanger);
        }
        canvas.DrawProgressRing(avatarCenterX, avatarCenterY, 11, slaRatio,
                                ringColor, ColorRGBA{226, 232, 240, 255});
        PixelSprites::DrawCallerAvatar16(canvas, avatarCenterX - 8, avatarCenterY - 8,
                                         game.GetActiveVertical(), ticket.avatarVariant);

        // EN: Caller name, role, and SLA countdown formatted as MM:SS
        // ES: Nombre del usuario, rol y cuenta regresiva SLA en formato MM:SS
        const std::string shortName = TruncateLabel(ticket.callerName, 11);
        canvas.DrawText(queueX + 32, rowY + 8, shortName, kTextDark, 1);
        canvas.DrawText(queueX + 32, rowY + 19, TruncateLabel(ticket.callerRole, 11), kTextMuted, 1);

        const std::string slaText = FormatClockMmSs(ticket.slaRemainingSeconds);
        canvas.FillRoundedRect(RectInt{queueX + 32, rowY + 30, 36, 11}, ringColor);
        canvas.DrawText(queueX + 35, rowY + 32, slaText, ColorRGBA{255, 255, 255, 255}, 1);

        if (ticket.unreadCount > 0) {
            canvas.FillCircle(queueX + kQueuePanelWidth - 10, rowY + 35, 3, kRedDanger);
        }

        hitBoxes.push_back(UiHitBox{rowRect, UiHitTargetKind::QueueTicket, static_cast<int>(idx)});
    }
}

void GameRenderer::RenderChatPanel(PixelCanvas& canvas, const SupportGame& game,
                                   const PointInt mousePos,
                                   std::vector<UiHitBox>& hitBoxes) const {
    const int chatX = kNavSidebarWidth + kQueuePanelWidth;

    // EN: Top HUD bar with vertical name, score, combo, CSAT, and shift clock
    // ES: Barra superior HUD con vertical, puntaje, combo, CSAT y reloj del turno
    canvas.FillRect(RectInt{chatX, 0, kChatPanelWidth, kTopBarHeight}, kPanelWhite);
    canvas.FillRect(RectInt{chatX, kTopBarHeight - 1, kChatPanelWidth, 1}, kBorderGray);

    const std::string hudLeft = "D" + std::to_string(game.GetCurrentDayIndex()) + "/" +
        std::to_string(game.GetActiveWorkDays()) + " $" + std::to_string(game.GetPlayerMoney());
    canvas.DrawText(chatX + 6, 6, hudLeft, kTextDark, 1);

    // EN: Dynamic demand badge centered in HUD (pulses when Insane)
    // ES: Insignia de demanda dinámica centrada en el HUD (pulsa en Demencial)
    const DemandLevel demand = game.GetCurrentDemandLevel();
    const std::string demandStr = "DEM:" + std::string(GetDemandLabel(demand));
    const int demandWidth = canvas.MeasureTextWidth(demandStr) + 8;
    const int demandX = chatX + (kChatPanelWidth - demandWidth) / 2 - 8;
    const bool insanePulse = (demand == DemandLevel::Insane) &&
                             (std::fmod(game.GetAnimationClockSeconds(), 0.6F) < 0.3F);
    const ColorRGBA demandBg = insanePulse ? ColorRGBA{185, 28, 28, 255} : GetDemandColor(demand);
    canvas.FillRoundedRect(RectInt{demandX, 3, demandWidth, 13}, demandBg);
    canvas.DrawText(demandX + 4, 6, demandStr, ColorRGBA{255, 255, 255, 255}, 1);

    const std::string hudRight = "ASAT:" + std::to_string(game.GetCsatPercent()) + "% " +
        FormatClockMmSs(game.GetShiftRemainingSeconds());
    const int rightWidth = canvas.MeasureTextWidth(hudRight);
    canvas.DrawText(chatX + kChatPanelWidth - rightWidth - 6, 6, hudRight, kActiveBlue, 1);

    const SupportTicket* ticketPtr = game.GetSelectedTicket();
    if (ticketPtr == nullptr) {
        if (!game.IsSupportOnline()) {
            canvas.DrawText(chatX + 26, 110, "Estado: FUERA DE LÍNEA", kRedDanger, 1);
            canvas.DrawText(chatX + 26, 128, "Haz clic en 'Fuera línea' arriba a la izquierda", kTextDark, 1);
            canvas.DrawText(chatX + 26, 142, "para ponerte En línea y empezar a trabajar.", kTextMuted, 1);
        } else {
            canvas.DrawText(chatX + 40, 120, "Esperando nuevos tickets...", kTextMuted, 1);
        }
        return;
    }

    // EN: Live AI phone call bar when the player is calling the active customer
    // ES: Barra de llamada telefónica en vivo con IA cuando el jugador llama al cliente
    const bool inLiveCall = game.IsPhoneCallActive() &&
                            (game.GetPhoneCallTicketId() == ticketPtr->ticketId);
    if (inLiveCall) {
        const RectInt callBanner{chatX + 4, kTopBarHeight + 2, kChatPanelWidth - 8, 20};
        canvas.FillRoundedRect(callBanner, ColorRGBA{21, 128, 61, 255});
        canvas.DrawRoundedRect(callBanner, ColorRGBA{134, 239, 172, 255});

        // EN: Animated 4-bar pixel audio waveform indicator
        // ES: Indicador animado de onda de audio pixel art de 4 barras
        const float wavePhase = game.GetAnimationClockSeconds() * 8.0F;
        for (int barIdx = 0; barIdx < 4; ++barIdx) {
            const int barHeight = 4 + static_cast<int>(
                (std::sin(wavePhase + static_cast<float>(barIdx) * 1.4F) * 0.5F + 0.5F) * 8.0F);
            canvas.FillRect(
                RectInt{callBanner.posX + 7 + barIdx * 4, callBanner.posY + 15 - barHeight, 2, barHeight},
                ColorRGBA{187, 247, 208, 255});
        }

        const std::string callLabel = game.IsRecordingMic()
            ? "ESCUCHANDO..."
            : ("LLAMADA " + FormatClockMmSs(game.GetPhoneCallSeconds()));
        canvas.DrawText(callBanner.posX + 26, callBanner.posY + 6, callLabel,
                        ColorRGBA{255, 255, 255, 255}, 1);

        const RectInt micBtn{callBanner.posX + callBanner.width - 122, callBanner.posY + 2, 64, 16};
        const bool micActive = game.IsRecordingMic();
        canvas.FillRoundedRect(micBtn, micActive ? kAmberWarning : kActiveBlue);
        canvas.DrawText(micBtn.posX + (micActive ? 4 : 14), micBtn.posY + 4,
                        micActive ? "Enviar Voz" : "Hablar",
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{micBtn, UiHitTargetKind::ToggleMicRecordBtn, 0});

        const RectInt hangupBtn{callBanner.posX + callBanner.width - 54, callBanner.posY + 2, 50, 16};
        canvas.FillRoundedRect(hangupBtn, hangupBtn.Contains(mousePos.posX, mousePos.posY)
            ? ColorRGBA{220, 38, 38, 255} : kRedDanger);
        canvas.DrawText(hangupBtn.posX + 7, hangupBtn.posY + 4, "Colgar",
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{hangupBtn, UiHitTargetKind::TogglePhoneCallBtn, 0});
    }

    // EN: Scrollable chat message area with auto-bottom anchor and pixel-art scrollbar
    // ES: Área desplazable de chat con anclaje inferior automático y barra de scroll
    const int messagesTopY = kTopBarHeight + (inLiveCall ? 25 : 4);
    const int quickReplyAreaY = kCanvasHeight - 84;
    const RectInt chatViewport{chatX + 4, messagesTopY, kChatPanelWidth - 16,
                               quickReplyAreaY - messagesTopY - 4};
    const int maxBubbleTextWidth = kChatPanelWidth - 62;

    int totalContentHeight = 8;
    for (const ChatMessage& msg : ticketPtr->messages) {
        if (msg.sender == MessageSender::System) {
            totalContentHeight += 22;
        } else {
            const int textHeight = canvas.MeasureWrappedHeight(maxBubbleTextWidth, msg.bodyText, 2);
            totalContentHeight += (textHeight + 14) + 13;
        }
    }

    const int maxScrollOffset = std::max(0, totalContentHeight - chatViewport.height);
    const int distanceFromBottom = std::clamp(game.GetChatScrollOffset(), 0, maxScrollOffset);
    int cursorY = messagesTopY + 4 - (maxScrollOffset - distanceFromBottom);

    canvas.SetClipRect(chatViewport);
    for (const ChatMessage& msg : ticketPtr->messages) {
        const int textHeight = canvas.MeasureWrappedHeight(maxBubbleTextWidth, msg.bodyText, 2);
        const int bubbleWidth = std::min(maxBubbleTextWidth + 12,
                                         std::max(84, canvas.MeasureTextWidth(msg.bodyText) + 14));
        const int bubbleHeight = textHeight + 14;

        if (msg.sender == MessageSender::System) {
            const int pillWidth = std::min(kChatPanelWidth - 24,
                                           canvas.MeasureTextWidth(msg.bodyText) + 14);
            const RectInt sysRect{chatX + (kChatPanelWidth - 8 - pillWidth) / 2, cursorY, pillWidth, 16};
            canvas.FillRoundedRect(sysRect, ColorRGBA{220, 252, 231, 255});
            canvas.DrawRoundedRect(sysRect, ColorRGBA{74, 222, 128, 255});
            canvas.DrawText(sysRect.posX + 7, sysRect.posY + 5, msg.bodyText, ColorRGBA{22, 101, 52, 255}, 1);
            cursorY += 22;
            continue;
        }

        const bool isAgent = (msg.sender == MessageSender::Agent);
        const int bubbleX = isAgent ? (chatX + kChatPanelWidth - bubbleWidth - 18) : (chatX + 8);
        const RectInt bubbleRect{bubbleX, cursorY, bubbleWidth, bubbleHeight};

        canvas.FillRoundedRect(bubbleRect, isAgent ? kSkyBubble : kPanelWhite);
        canvas.DrawRoundedRect(bubbleRect, isAgent ? ColorRGBA{125, 211, 252, 255} : kBorderGray);
        canvas.DrawWrappedText(bubbleX + 6, cursorY + 5, maxBubbleTextWidth, msg.bodyText, kTextDark, 2);

        const std::string metaLine = msg.senderName + " * " + msg.timestampText;
        canvas.DrawText(bubbleX + 2, cursorY + bubbleHeight + 2, metaLine, kTextMuted, 1);
        cursorY += bubbleHeight + 13;
    }

    canvas.ResetClipRect();

    // EN: Draw vertical pixel-art scrollbar with clickable Up/Down arrows
    // ES: Dibuja barra de scroll vertical pixel art con botones Arriba/Abajo clicables
    const int scrollBarX = chatX + kChatPanelWidth - 10;
    const RectInt scrollUpBtn{scrollBarX, messagesTopY, 8, 10};
    const RectInt scrollDownBtn{scrollBarX, quickReplyAreaY - 14, 8, 10};
    const int trackTopY = scrollUpBtn.posY + scrollUpBtn.height + 2;
    const int trackHeight = std::max(12, scrollDownBtn.posY - 2 - trackTopY);
    const RectInt trackRect{scrollBarX + 1, trackTopY, 6, trackHeight};

    canvas.FillRect(trackRect, ColorRGBA{226, 232, 240, 255});
    canvas.FillRoundedRect(scrollUpBtn, scrollUpBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlue : kBorderGray);
    canvas.FillRoundedRect(scrollDownBtn, scrollDownBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlue : kBorderGray);
    canvas.DrawText(scrollUpBtn.posX + 2, scrollUpBtn.posY + 2, "^", kTextDark, 1);
    canvas.DrawText(scrollDownBtn.posX + 2, scrollDownBtn.posY + 1, "v", kTextDark, 1);

    if (maxScrollOffset > 0) {
        const int thumbHeight = std::max(14, (trackHeight * chatViewport.height) / std::max(1, totalContentHeight));
        const int movableSpan = std::max(0, trackHeight - thumbHeight);
        const int fromTop = maxScrollOffset - distanceFromBottom;
        const int thumbY = trackTopY + (fromTop * movableSpan) / maxScrollOffset;
        canvas.FillRoundedRect(RectInt{scrollBarX + 1, thumbY, 6, thumbHeight}, kActiveBlue);
    } else {
        canvas.FillRoundedRect(RectInt{scrollBarX + 1, trackTopY, 6, trackHeight}, ColorRGBA{148, 163, 184, 255});
    }

    hitBoxes.push_back(UiHitBox{scrollUpBtn, UiHitTargetKind::ChatScrollUp, 0});
    hitBoxes.push_back(UiHitBox{scrollDownBtn, UiHitTargetKind::ChatScrollDown, 0});

    // EN: Feedback toast banner if active
    // ES: Aviso temporal de retroalimentación si está activo
    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive()
            ? ColorRGBA{22, 163, 74, 255} : ColorRGBA{220, 38, 38, 255};
        const RectInt toastRect{chatX + 12, kTopBarHeight + 4, kChatPanelWidth - 24, 15};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 8, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }

    // EN: Quick-reply macro tag pills matching the reference UI
    // ES: Etiquetas macro de respuesta rápida basadas en la UI de referencia
    canvas.FillRect(RectInt{chatX, quickReplyAreaY, kChatPanelWidth, kCanvasHeight - quickReplyAreaY},
                    kPanelWhite);
    canvas.FillRect(RectInt{chatX, quickReplyAreaY, kChatPanelWidth, 1}, kBorderGray);

    struct PillDef {
        QuickReplyKind kind;
        std::string_view label;
    };
    constexpr std::array<PillDef, 6> kPills = {{
        {QuickReplyKind::Greeting,       "1:Saludo"},
        {QuickReplyKind::NeedInfo,       "2:FaltaInfo"},
        {QuickReplyKind::HoldOn,         "3:Espera"},
        {QuickReplyKind::VerifyLocation, "4:VerGPS"},
        {QuickReplyKind::Empathy,        "5:Empatía"},
        {QuickReplyKind::Closing,        "6:Cierre"}
    }};

    int pillCursorX = chatX + 6;
    int pillCursorY = quickReplyAreaY + 5;
    for (const auto& pill : kPills) {
        const int pillWidth = canvas.MeasureTextWidth(pill.label) + 10;
        if (pillCursorX + pillWidth > chatX + kChatPanelWidth - 6) {
            pillCursorX = chatX + 6;
            pillCursorY += 16;
        }
        const RectInt pillRect{pillCursorX, pillCursorY, pillWidth, 13};
        const bool isHovered = pillRect.Contains(mousePos.posX, mousePos.posY);

        canvas.FillRoundedRect(pillRect, isHovered ? ColorRGBA{186, 230, 253, 255} : kSkyPillBg);
        canvas.DrawRoundedRect(pillRect, kSkyPillBorder);
        canvas.DrawText(pillRect.posX + 5, pillRect.posY + 3, pill.label, ColorRGBA{3, 105, 161, 255}, 1);

        hitBoxes.push_back(UiHitBox{pillRect, UiHitTargetKind::QuickReply,
                                    static_cast<int>(pill.kind)});
        pillCursorX += pillWidth + 4;
    }

    // EN: AI typing indicator when CustomerAI is running inference in background
    // ES: Indicador de escritura cuando CustomerAI ejecuta inferencia en segundo plano
    if (game.IsAiThinking()) {
        canvas.DrawText(chatX + 10, quickReplyAreaY - 12,
                        "Cliente escribiendo...", kActiveBlue, 1);
    }

    // EN: Free-text chat input box and Send button
    // ES: Caja de texto libre para el chat y botón Enviar
    const int inputBoxY = kCanvasHeight - 44;
    const RectInt inputRect{chatX + 6, inputBoxY, kChatPanelWidth - 64, 18};
    canvas.FillRoundedRect(inputRect, ColorRGBA{248, 250, 252, 255});
    canvas.DrawRoundedRect(inputRect, kActiveBlue);

    const std::string& draftText = game.GetDraftChatMessage();
    const bool cursorBlink = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F;
    if (draftText.empty()) {
        canvas.DrawText(inputRect.posX + 5, inputRect.posY + 6,
                        cursorBlink ? "Escribe respuesta...|" : "Escribe respuesta...",
                        kTextMuted, 1);
    } else {
        const std::string visibleText = (draftText.size() > 32)
            ? draftText.substr(draftText.size() - 32)
            : draftText;
        canvas.DrawText(inputRect.posX + 5, inputRect.posY + 6,
                        cursorBlink ? (visibleText + "|") : visibleText,
                        kTextDark, 1);
    }

    const RectInt sendBtn{chatX + kChatPanelWidth - 54, inputBoxY, 48, 18};
    const bool sendHover = sendBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(sendBtn, sendHover ? kActiveBlueHover : kActiveBlue);
    canvas.DrawText(sendBtn.posX + 6, sendBtn.posY + 6, "Enviar",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{sendBtn, UiHitTargetKind::SendDraftBtn, 0});

    // EN: Bottom action bar ("Finalizar chat" & "Cerrar Ticket")
    // ES: Barra inferior ("Finalizar chat" y "Cerrar Ticket")
    const RectInt endChatBtn{chatX + 6, kCanvasHeight - 21, 86, 16};
    canvas.FillRoundedRect(endChatBtn, kPanelWhite);
    canvas.DrawRoundedRect(endChatBtn, kRedDanger);
    canvas.DrawText(endChatBtn.posX + 8, endChatBtn.posY + 5, "Finalizar", kRedDanger, 1);
    hitBoxes.push_back(UiHitBox{endChatBtn, UiHitTargetKind::EndChatBtn, 0});

    const RectInt closeTicketBtn{chatX + kChatPanelWidth - 98, kCanvasHeight - 21, 92, 16};
    const bool closeHover = closeTicketBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(closeTicketBtn, closeHover ? kActiveBlueHover : kActiveBlue);
    canvas.DrawText(closeTicketBtn.posX + 8, closeTicketBtn.posY + 5,
                    "Cerrar [Ent]", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{closeTicketBtn, UiHitTargetKind::CloseTicketBtn, 0});
}

void GameRenderer::RenderInspectorPanel(PixelCanvas& canvas, const SupportGame& game,
                                        const PointInt mousePos,
                                        std::vector<UiHitBox>& hitBoxes) const {
    const int inspX = kNavSidebarWidth + kQueuePanelWidth + kChatPanelWidth;
    canvas.FillRect(RectInt{inspX, 0, kInspectorPanelWidth, kCanvasHeight}, kPanelWhite);
    canvas.FillRect(RectInt{inspX, 0, 1, kCanvasHeight}, kBorderGray);

    const SupportTicket* ticketPtr = game.GetSelectedTicket();
    if (ticketPtr == nullptr) {
        canvas.DrawText(inspX + 16, 40, "Sin ticket activo", kTextMuted, 1);
        return;
    }
    const SupportTicket& ticket = *ticketPtr;

    // EN: Inspector header card with avatar, caller name, role, Call and Close buttons
    // ES: Cabecera del inspector con avatar, nombre, rol y botones Llamar y Cerrar
    PixelSprites::DrawCallerAvatar16(canvas, inspX + 8, 6,
                                     game.GetActiveVertical(), ticket.avatarVariant);
    canvas.DrawText(inspX + 26, 7, TruncateLabel(ticket.callerName, 13), kTextDark, 1);
    canvas.DrawText(inspX + 26, 17, TruncateLabel(ticket.callerRole, 13), kTextMuted, 1);

    const bool callingThisTicket = game.IsPhoneCallActive() &&
                                   (game.GetPhoneCallTicketId() == ticket.ticketId);
    const RectInt callBtn{inspX + kInspectorPanelWidth - 114, 7, 52, 17};
    canvas.FillRoundedRect(callBtn, callingThisTicket ? kRedDanger : kGreenOnline);
    canvas.DrawText(callBtn.posX + 8, callBtn.posY + 5,
                    callingThisTicket ? "Colgar" : "Llamar",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{callBtn, UiHitTargetKind::TogglePhoneCallBtn, 0});

    const RectInt topCloseBtn{inspX + kInspectorPanelWidth - 58, 7, 50, 17};
    canvas.FillRoundedRect(topCloseBtn, kActiveBlue);
    canvas.DrawText(topCloseBtn.posX + 7, topCloseBtn.posY + 5,
                    "Cerrar", ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{topCloseBtn, UiHitTargetKind::CloseTicketBtn, 0});

    canvas.FillRect(RectInt{inspX + 1, 29, kInspectorPanelWidth - 1, 1}, kBorderGray);

    // EN: Metadata grid (Order/Case, Vertical, Event, Unit ID, Status, Tags)
    // ES: Cuadrícula de metadatos (Caso, Vertical, Evento, Unidad ID, Estado, Etiquetas)
    canvas.DrawText(inspX + 8, 35, "Caso", kTextMuted, 1);
    canvas.DrawText(inspX + 8, 45, ticket.orderCode, kTextDark, 1);

    canvas.DrawText(inspX + 76, 35, "Vertical", kTextMuted, 1);
    canvas.DrawText(inspX + 76, 45, TruncateLabel(ticket.verticalCategory, 11), kTextDark, 1);

    canvas.DrawText(inspX + 148, 35, "Evento", kTextMuted, 1);
    canvas.FillCircle(inspX + 151, 48, 2, kGreenOnline);
    canvas.DrawText(inspX + 156, 45, TruncateLabel(ticket.eventLabel, 11), kTextDark, 1);

    canvas.DrawText(inspX + 8, 59, "Unidad ID", kTextMuted, 1);
    canvas.DrawText(inspX + 8, 69, ticket.unitIdentifier, kTextDark, 1);

    canvas.DrawText(inspX + 76, 59, "Estado", kTextMuted, 1);
    canvas.DrawText(inspX + 76, 69, TruncateLabel(ticket.statusLabel, 12), kTextDark, 1);

    canvas.DrawText(inspX + 156, 59, "Tags", kTextMuted, 1);
    canvas.FillRoundedRect(RectInt{inspX + 156, 67, 56, 11}, ColorRGBA{241, 245, 249, 255});
    canvas.DrawText(inspX + 160, 69, TruncateLabel(ticket.primaryTag, 8), kTextDark, 1);

    // EN: 4 Inspector sub-tabs (Ticket, Mapa, Perfil, Actividad)
    // ES: 4 sub-pestañas del inspector (Ticket, Mapa, Perfil, Actividad)
    const int tabsY = 85;
    canvas.FillRect(RectInt{inspX + 1, tabsY + 15, kInspectorPanelWidth - 1, 1}, kBorderGray);

    struct TabDef {
        InspectorTab tab;
        std::string_view label;
    };
    constexpr std::array<TabDef, 4> kTabs = {{
        {InspectorTab::Ticket,      "Ticket"},
        {InspectorTab::MapDispatch, "Mapa"},
        {InspectorTab::Profile,     "Perfil"},
        {InspectorTab::Activity,    "Act."}
    }};

    const int tabWidth = (kInspectorPanelWidth - 8) / 4;
    for (std::size_t idx = 0; idx < kTabs.size(); ++idx) {
        const RectInt tabRect{inspX + 4 + static_cast<int>(idx) * tabWidth, tabsY, tabWidth, 15};
        const bool isActive = (game.GetActiveInspectorTab() == kTabs[idx].tab);
        canvas.DrawText(tabRect.posX + 8, tabRect.posY + 4, kTabs[idx].label,
                        isActive ? kActiveBlue : kTextMuted, 1);
        if (isActive) {
            canvas.FillRect(RectInt{tabRect.posX + 2, tabsY + 14, tabWidth - 4, 2}, kActiveBlue);
        }
        hitBoxes.push_back(UiHitBox{tabRect, UiHitTargetKind::InspectorTabBtn,
                                    static_cast<int>(kTabs[idx].tab)});
    }

    const int bodyY = tabsY + 22;

    if (game.GetActiveInspectorTab() == InspectorTab::Ticket) {
        canvas.DrawText(inspX + 8, bodyY, ticket.orderCode + " - " + ticket.locationName, kTextDark, 1);
        canvas.DrawText(inspX + 8, bodyY + 11, ticket.paymentOrSeverity, kTextMuted, 1);
        canvas.DrawWrappedText(inspX + 8, bodyY + 25, kInspectorPanelWidth - 16,
                               ticket.detailSummary, kTextDark, 2);

        // EN: Operational action buttons grid (2 columns x 3 rows)
        // ES: Cuadrícula de botones de acción operativa (2 columnas x 3 filas)
        constexpr std::array<SupportActionKind, 6> kActions = {
            SupportActionKind::FixGpsPin,
            SupportActionKind::DispatchBackupUnit,
            SupportActionKind::ContactCustomer,
            SupportActionKind::EscalatePriority,
            SupportActionKind::AdjustOrRefund,
            SupportActionKind::RejectOrFlag
        };

        const int btnWidth = 102;
        const int btnHeight = 22;
        const int actionsStartY = bodyY + 72;

        for (std::size_t idx = 0; idx < kActions.size(); ++idx) {
            const int col = static_cast<int>(idx % 2);
            const int row = static_cast<int>(idx / 2);
            const RectInt btnRect{
                inspX + 8 + col * (btnWidth + 6),
                actionsStartY + row * (btnHeight + 6),
                btnWidth, btnHeight
            };

            const SupportActionKind kind = kActions[idx];
            const bool isApplied = ticket.hasAppliedAction && (ticket.appliedAction == kind);
            const bool isHovered = btnRect.Contains(mousePos.posX, mousePos.posY);

            ColorRGBA bgColor = ColorRGBA{241, 245, 249, 255};
            ColorRGBA borderColor = kBorderGray;
            ColorRGBA textColor = kTextDark;

            if (kind == SupportActionKind::RejectOrFlag) {
                bgColor = isApplied ? kRedDanger : ColorRGBA{254, 226, 226, 255};
                borderColor = kRedDanger;
                textColor = isApplied ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{185, 28, 28, 255};
            } else if (isApplied) {
                bgColor = kGreenOnline;
                borderColor = ColorRGBA{21, 128, 61, 255};
                textColor = ColorRGBA{255, 255, 255, 255};
            } else if (isHovered) {
                bgColor = kSkyPillBg;
                borderColor = kActiveBlue;
            }

            canvas.FillRoundedRect(btnRect, bgColor);
            canvas.DrawRoundedRect(btnRect, borderColor);
            const std::string_view label =
                CaseGenerator::GetActionButtonLabel(kind, game.GetActiveVertical());
            canvas.DrawText(btnRect.posX + 6, btnRect.posY + 7, label, textColor, 1);

            hitBoxes.push_back(UiHitBox{btnRect, UiHitTargetKind::ActionBtn, static_cast<int>(kind)});
        }

        if (ticket.hasAppliedAction) {
            canvas.FillRoundedRect(RectInt{inspX + 8, kCanvasHeight - 36, kInspectorPanelWidth - 16, 24},
                                   ColorRGBA{220, 252, 231, 255});
            canvas.DrawText(inspX + 14, kCanvasHeight - 28,
                            "Acción lista! Presiona Cerrar Ticket",
                            ColorRGBA{22, 101, 52, 255}, 1);
        }
        return;
    }

    if (game.GetActiveInspectorTab() == InspectorTab::MapDispatch) {
        const RectInt mapRect{inspX + 8, bodyY, kInspectorPanelWidth - 16, 152};
        PixelSprites::DrawCityMiniMap(canvas, mapRect, game.GetActiveVertical(),
                                      ticket, game.GetAnimationClockSeconds());

        const std::string gpsState = ticket.gpsDesynced
            ? "GPS: DESINCRONIZADO (Corregir Pin)"
            : "GPS: SINCRONIZADO EN RUTA";
        canvas.DrawText(inspX + 8, bodyY + 160, gpsState,
                        ticket.gpsDesynced ? kRedDanger : kGreenOnline, 1);
        canvas.DrawText(inspX + 8, bodyY + 172, "Destino: " + ticket.locationName, kTextDark, 1);

        const RectInt fixPinBtn{inspX + 8, bodyY + 190, kInspectorPanelWidth - 16, 22};
        canvas.FillRoundedRect(fixPinBtn, kActiveBlue);
        canvas.DrawText(fixPinBtn.posX + 42, fixPinBtn.posY + 7,
                        "Corregir Pin GPS", ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{fixPinBtn, UiHitTargetKind::MapFixPinBtn, 0});
        return;
    }

    if (game.GetActiveInspectorTab() == InspectorTab::Profile) {
        canvas.DrawText(inspX + 8, bodyY, "Perfil de Usuario / Unidad", kTextDark, 1);
        canvas.DrawText(inspX + 8, bodyY + 16, "Nombre: " + ticket.callerName, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 28, "Rol: " + ticket.callerRole, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 40, "ID: " + ticket.unitIdentifier, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 52, "Detalle: " + ticket.paymentOrSeverity, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 64, "Tag: " + ticket.primaryTag + " / " + ticket.secondaryTag,
                        kTextMuted, 1);
        return;
    }

    // EN: Activity log tab
    // ES: Pestaña de registro de actividad
    canvas.DrawText(inspX + 8, bodyY, "Registro de Actividad:", kTextDark, 1);
    int logY = bodyY + 14;
    for (const std::string& entry : ticket.activityLog) {
        logY += canvas.DrawWrappedText(inspX + 8, logY, kInspectorPanelWidth - 16,
                                       "* " + entry, kTextMuted, 2) + 4;
    }
}

void GameRenderer::RenderMetricsOverlay(PixelCanvas& canvas, const SupportGame& game) const {
    const RectInt panel{kNavSidebarWidth + 12, 28, 290, 210};
    canvas.FillRoundedRect(panel, kPanelWhite);
    canvas.DrawRoundedRect(panel, kActiveBlue);
    canvas.FillRect(RectInt{panel.posX + 1, panel.posY + 1, panel.width - 2, 20}, kNavySidebar);

    const bool isArchive = (game.GetActiveNavTab() == 2);
    canvas.DrawText(panel.posX + 10, panel.posY + 7,
                    isArchive ? "HISTORIAL DE TICKETS" : "MÉTRICAS DEL TURNO",
                    ColorRGBA{255, 255, 255, 255}, 1);

    if (!isArchive) {
        const KpiMetrics& daily = game.GetDailyKpi();
        canvas.DrawText(panel.posX + 12, panel.posY + 30,
                        "Día " + std::to_string(game.GetCurrentDayIndex()) + "/" +
                        std::to_string(game.GetActiveWorkDays()) + " | Puntaje: " + std::to_string(game.GetScore()),
                        kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 46,
                        "AHT (Manejo): " + FormatClockMmSs(daily.GetAhtSeconds()), kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 60,
                        "ATT (Respuesta): " + FormatClockMmSs(daily.GetAttSeconds()), kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 74,
                        "WUT (Cierre): " + FormatClockMmSs(daily.GetWutSeconds()), kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 88,
                        "ASAT (Satisfacción): " + std::to_string(game.GetCsatPercent()) + "%",
                        kGreenOnline, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 106,
                        "Resueltos: " + std::to_string(game.GetResolvedCount()) +
                        " | Fallidos: " + std::to_string(game.GetFailedCount()), kTextMuted, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 128,
                        "Haz clic en el ícono de Chat para volver.", kTextMuted, 1);
        return;
    }

    int rowY = panel.posY + 30;
    const auto& archived = game.GetArchivedTickets();
    if (archived.empty()) {
        canvas.DrawText(panel.posX + 12, rowY, "Aún no hay tickets cerrados.", kTextMuted, 1);
        return;
    }
    const int maxRows = 10;
    int shown = 0;
    for (auto it = archived.rbegin(); it != archived.rend() && shown < maxRows; ++it, ++shown) {
        const bool ok = (it->status == TicketStatus::Resolved);
        canvas.DrawText(panel.posX + 12, rowY,
                        it->orderCode + " " + TruncateLabel(it->callerName, 14) +
                        (ok ? " [OK]" : " [FALLO]"),
                        ok ? kGreenOnline : kRedDanger, 1);
        rowY += 15;
    }
}

void GameRenderer::RenderModalOverlay(PixelCanvas& canvas, const SupportGame& game,
                                      const PointInt mousePos,
                                      std::vector<UiHitBox>& hitBoxes) const {
    // EN: Dim background with translucent dark overlay
    // ES: Oscurece el fondo con una capa oscura translúcida
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, ColorRGBA{15, 23, 42, 180});

    const RectInt modalRect{144, 62, 352, 224};
    DrawCozyWoodFrame(canvas, modalRect, kPanelWhite);
    canvas.FillRect(RectInt{modalRect.posX + 2, modalRect.posY + 2, modalRect.width - 4, 26},
                    kNavySidebar);

    const bool isDaily = (game.GetScreenState() == GameScreenState::ShiftSummary);
    const bool isWeekly = (game.GetScreenState() == GameScreenState::WeeklySummary);

    std::string headerText = "JUEGO EN PAUSA";
    if (isDaily) {
        headerText = "RESUMEN DÍA " + std::to_string(game.GetCurrentDayIndex()) + "/" +
            std::to_string(game.GetActiveWorkDays());
    } else if (isWeekly) {
        headerText = "MÉTRICAS DE LA SEMANA (5 DÍAS)";
    }
    canvas.DrawText(modalRect.posX + 14, modalRect.posY + 10, headerText,
                    ColorRGBA{255, 255, 255, 255}, 1);

    if (isDaily || isWeekly) {
        const KpiMetrics& kpi = isWeekly ? game.GetWeeklyKpi() : game.GetDailyKpi();
        const char grade = isWeekly ? game.ComputeWeeklyGrade() : game.ComputeShiftGrade();
        const int displayScore = isWeekly ? game.GetWeeklyScore() : game.GetScore();
        const int displayAsat = isWeekly ? kpi.GetAsatPercent() : game.GetCsatPercent();

        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 38,
                        std::string("CALIFICACIÓN: ") + grade, kActiveBlue, 2);
        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 64,
                        (isWeekly ? "Puntaje Semanal: " : "Puntaje del Día: ") +
                        std::to_string(displayScore), kTextDark, 1);

        // EN: Display the 4 core KPIs (AHT, ATT, WUT, ASAT)
        // ES: Muestra los 4 KPIs principales (AHT, ATT, WUT, ASAT)
        canvas.FillRoundedRect(RectInt{modalRect.posX + 18, modalRect.posY + 80, 316, 62},
                               ColorRGBA{241, 245, 249, 255});
        canvas.DrawRoundedRect(RectInt{modalRect.posX + 18, modalRect.posY + 80, 316, 62}, kBorderGray);

        canvas.DrawText(modalRect.posX + 28, modalRect.posY + 88,
                        "AHT: " + FormatClockMmSs(kpi.GetAhtSeconds()), kTextDark, 1);
        canvas.DrawText(modalRect.posX + 184, modalRect.posY + 88,
                        "ATT: " + FormatClockMmSs(kpi.GetAttSeconds()), kTextDark, 1);
        canvas.DrawText(modalRect.posX + 28, modalRect.posY + 106,
                        "WUT: " + FormatClockMmSs(kpi.GetWutSeconds()), kTextDark, 1);
        canvas.DrawText(modalRect.posX + 184, modalRect.posY + 106,
                        "ASAT: " + std::to_string(displayAsat) + "%", kGreenOnline, 1);
        canvas.DrawText(modalRect.posX + 28, modalRect.posY + 124,
                        "Resueltos: " + std::to_string(kpi.resolvedCount) +
                        " | Fallidos: " + std::to_string(kpi.failedCount), kTextMuted, 1);
    } else {
        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 54,
                        "Día " + std::to_string(game.GetCurrentDayIndex()) + "/" +
                        std::to_string(game.GetActiveWorkDays()) + " pausado - " +
                        std::string(GetVerticalTitle(game.GetActiveVertical())),
                        kTextDark, 1);
        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 74,
                        "Presiona Esc o el botón para continuar.", kTextMuted, 1);
    }

    const RectInt snapBtn{modalRect.posX + 20, modalRect.posY + 148, 310, 24};
    const bool snapHover = snapBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(snapBtn, snapHover ? ColorRGBA{88, 66, 148, 255} : ColorRGBA{58, 42, 108, 255});
    canvas.DrawRoundedRect(snapBtn, ColorRGBA{196, 181, 253, 255});
    canvas.DrawText(snapBtn.posX + 56, snapBtn.posY + 8,
                    "Guardar Snapshot (Ranura " + std::to_string(game.GetActiveSaveSlot() + 1) + ")",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{snapBtn, UiHitTargetKind::QuickSaveSnapshot, 0});

    const RectInt primaryBtn{modalRect.posX + 20, modalRect.posY + 180, 145, 26};
    const bool primHover = primaryBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(primaryBtn, primHover ? kActiveBlueHover : kActiveBlue);
    const std::string_view primaryLabel = isDaily ? "Siguiente Día"
        : (isWeekly ? "Nueva Semana" : "Continuar");
    canvas.DrawText(primaryBtn.posX + 22, primaryBtn.posY + 9, primaryLabel,
                    ColorRGBA{255, 255, 255, 255}, 1);
    const UiHitTargetKind primaryTarget = isDaily ? UiHitTargetKind::StartNextDayBtn
        : (isWeekly ? UiHitTargetKind::RestartShiftBtn : UiHitTargetKind::PauseToggleBtn);
    hitBoxes.push_back(UiHitBox{primaryBtn, primaryTarget, 0});

    const RectInt menuBtn{modalRect.posX + 185, modalRect.posY + 180, 145, 26};
    const bool menuHover = menuBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(menuBtn, menuHover ? ColorRGBA{226, 232, 240, 255} : ColorRGBA{241, 245, 249, 255});
    canvas.DrawRoundedRect(menuBtn, kBorderGray);
    canvas.DrawText(menuBtn.posX + 22, menuBtn.posY + 9, "Elegir Servicio", kTextDark, 1);
    hitBoxes.push_back(UiHitBox{menuBtn, UiHitTargetKind::ReturnMenuBtn, 0});
}

} // namespace PixelDesk
