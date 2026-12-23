#include "GameRenderer.hpp"
#include "GameRendererUiHelpers.hpp"
#include "PixelSprites.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <string>

namespace PixelDesk {

using namespace PixelDesk::RendererUi;

GameRenderer::GameRenderer()
    : logoImage_(PixelCanvas::LoadFromPng("assets/images/logo.png")),
      lauraImage_(PixelCanvas::LoadFromPng("assets/images/laura.png")),
      kevinImage_(PixelCanvas::LoadFromPng("assets/images/kevin.png")),
      sergiImage_(PixelCanvas::LoadFromPng("assets/images/sergi.png")),
      mirthaImage_(PixelCanvas::LoadFromPng("assets/images/mirtha.png")),
      titleBgImage_(PixelCanvas::LoadFromPng("assets/images/title_bg.png")),
      pressStartBgImage_(PixelCanvas::LoadFromPng("assets/images/press_start_bg.png")),
      cleanLogoImage_(PixelCanvas::LoadFromPng("assets/images/supersupport_logo_clean.png")),
      titleIconLogoImage_(PixelCanvas::LoadFromPng("assets/images/supersupport_icon_only.png")),
      titleAgentMaleImage_(PixelCanvas::LoadFromPng("assets/images/title_agent_male.png")),
      titleAgentFemaleImage_(PixelCanvas::LoadFromPng("assets/images/title_agent_female.png")),
      titleMenuIcons_{{
          PixelCanvas::LoadFromPng("assets/images/menu_icon_0.png"),
          PixelCanvas::LoadFromPng("assets/images/menu_icon_1.png"),
          PixelCanvas::LoadFromPng("assets/images/menu_icon_2.png"),
          PixelCanvas::LoadFromPng("assets/images/menu_icon_3.png"),
          PixelCanvas::LoadFromPng("assets/images/menu_icon_4.png")
      }},
      zCorpLogo24_(PixelCanvas::LoadFromPng("assets/images/z_corp_logo_24.png")),
      zCorpLogo48_(PixelCanvas::LoadFromPng("assets/images/z_corp_logo_48.png")),
      desktopWallpapers_{{
          PixelCanvas::LoadFromPng("assets/images/zita_os_wallpaper_0.png"),
          PixelCanvas::LoadFromPng("assets/images/zita_os_wallpaper_1.png")
      }},
      dockAppIcons_{{
          PixelCanvas::LoadFromPng("assets/images/dock_icon_cal.png"),
          PixelCanvas::LoadFromPng("assets/images/dock_icon_notes.png"),
          PixelCanvas::LoadFromPng("assets/images/dock_icon_calc.png"),
          PixelCanvas::LoadFromPng("assets/images/dock_icon_mail.png"),
          PixelCanvas::LoadFromPng("assets/images/dock_icon_browser.png")
      }},
      dockPowerIcon_(PixelCanvas::LoadFromPng("assets/images/dock_icon_power.png")),
      desktopFolderIcon_(PixelCanvas::LoadFromPng("assets/images/desktop_icon_folder.png")),
      desktopDiskIcon_(PixelCanvas::LoadFromPng("assets/images/desktop_icon_disk.png")),
      desktopTerminalIcon_(PixelCanvas::LoadFromPng("assets/images/desktop_icon_terminal.png")),
      logLogo36_(PixelCanvas::LoadFromPng("assets/images/log_logo_36.png")),
      logLogo22_(PixelCanvas::LoadFromPng("assets/images/log_logo_22.png")),
      roomEmptyImage_(PixelCanvas::LoadFromPng("assets/images/room_empty.png")),
      shopCartIcon_(PixelCanvas::LoadFromPng("assets/images/shop_icon_cart.png")),
      logoFood20_(PixelCanvas::LoadFromPng("assets/images/logo_food_20.png")),
      logoHealth20_(PixelCanvas::LoadFromPng("assets/images/logo_health_20.png")),
      logoGuard20_(PixelCanvas::LoadFromPng("assets/images/logo_guard_20.png")),
      logoVehicle20_(PixelCanvas::LoadFromPng("assets/images/logo_vehicle_20.png")),
      logoFood32_(PixelCanvas::LoadFromPng("assets/images/logo_food_32.png")),
      logoHealth32_(PixelCanvas::LoadFromPng("assets/images/logo_health_32.png")),
      logoGuard32_(PixelCanvas::LoadFromPng("assets/images/logo_guard_32.png")),
      logoVehicle32_(PixelCanvas::LoadFromPng("assets/images/logo_vehicle_32.png")),
      homeDeskFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_desk_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_desk_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_desk_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_desk_3.png")
      }},
      homeLaptopFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_laptop_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_laptop_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_laptop_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_laptop_3.png")
      }},
      homeChairFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_chair_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_chair_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_chair_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_chair_3.png")
      }},
      homeBedFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_bed_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bed_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bed_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bed_3.png")
      }},
      homeBookshelfFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_bookshelf_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bookshelf_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bookshelf_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_bookshelf_3.png")
      }},
      homePlantFrames_{{
          PixelCanvas::LoadFromPng("assets/images/home_plant_0.png"),
          PixelCanvas::LoadFromPng("assets/images/home_plant_1.png"),
          PixelCanvas::LoadFromPng("assets/images/home_plant_2.png"),
          PixelCanvas::LoadFromPng("assets/images/home_plant_3.png")
      }},
      homeWallPanelU_(PixelCanvas::LoadFromPng("assets/images/home_wall_u.png")),
      homeWallPanelV_(PixelCanvas::LoadFromPng("assets/images/home_wall_v.png")),
      homeWallColumnImg_(PixelCanvas::LoadFromPng("assets/images/home_column_0.png")),
      homeWallColumnBrickImg_(PixelCanvas::LoadFromPng("assets/images/home_column_brick_0.png")),
      cityCarSprites_{{
          PixelCanvas::LoadFromPng("assets/images/car_red_left.png"),
          PixelCanvas::LoadFromPng("assets/images/car_police_left.png"),
          PixelCanvas::LoadFromPng("assets/images/car_police_right.png"),
          PixelCanvas::LoadFromPng("assets/images/car_ambulance_right.png"),
          PixelCanvas::LoadFromPng("assets/images/car_taxi_right.png"),
          PixelCanvas::LoadFromPng("assets/images/car_green_right.png")
      }},
      nightCloudSprites_{{
          PixelCanvas::LoadFromPng("assets/images/sky_cloud_0.png"),
          PixelCanvas::LoadFromPng("assets/images/sky_cloud_1.png"),
          PixelCanvas::LoadFromPng("assets/images/sky_cloud_2.png")
      }},
      skyAirplaneSprite_(PixelCanvas::LoadFromPng("assets/images/sky_airplane.png")),
      skyHelicopterSprite_(PixelCanvas::LoadFromPng("assets/images/sky_helicopter.png")),
      flagEnFrames_{{
          PixelCanvas::LoadFromPng("assets/images/flag_en_0.png"),
          PixelCanvas::LoadFromPng("assets/images/flag_en_1.png"),
          PixelCanvas::LoadFromPng("assets/images/flag_en_2.png")
      }},
      flagEsFrames_{{
          PixelCanvas::LoadFromPng("assets/images/flag_es_0.png"),
          PixelCanvas::LoadFromPng("assets/images/flag_es_1.png"),
          PixelCanvas::LoadFromPng("assets/images/flag_es_2.png")
      }},
      scratchOutlineCanvas_(kHomeStageCanvasSize, kHomeStageCanvasSize),
      homeRoomCanvas_(kHomeStageCanvasSize * 2, kHomeStageCanvasSize * 2) {
    gpuAtlasQuads_.reserve(128);

    // EN: Slice 4x4 player walking sprite sheet into 16 cached frames
    // ES: Recortar la hoja de caminar 4x4 del jugador en 16 cuadros en caché
    const PixelImage walkSheet = PixelCanvas::LoadFromPng("assets/images/player_walk_sheet.png");
    if (walkSheet.IsValid() && walkSheet.imageWidth >= 4 && walkSheet.imageHeight >= 4) {
        const int cellW = walkSheet.imageWidth / 4;
        const int cellH = walkSheet.imageHeight / 4;
        for (int rowIdx = 0; rowIdx < 4; ++rowIdx) {
            for (int colIdx = 0; colIdx < 4; ++colIdx) {
                PixelImage& dstFrame = playerWalkFrames_[static_cast<std::size_t>(rowIdx * 4 + colIdx)];
                dstFrame.imageWidth = cellW;
                dstFrame.imageHeight = cellH;
                dstFrame.pixelData.resize(static_cast<std::size_t>(cellW * cellH));
                for (int py = 0; py < cellH; ++py) {
                    const int srcY = rowIdx * cellH + py;
                    for (int px = 0; px < cellW; ++px) {
                        const int srcX = colIdx * cellW + px;
                        dstFrame.pixelData[static_cast<std::size_t>(py * cellW + px)] =
                            walkSheet.pixelData[static_cast<std::size_t>(srcY * walkSheet.imageWidth + srcX)];
                    }
                }
            }
        }
    }

    // EN: Slice 4x1 player idle sprite sheet into 4 cached directional frames
    // ES: Recortar la hoja de reposo 4x1 del jugador en 4 cuadros direccionales en caché
    const PixelImage idleSheet = PixelCanvas::LoadFromPng("assets/images/player_idle_sheet.png");
    if (idleSheet.IsValid() && idleSheet.imageWidth >= 4 && idleSheet.imageHeight >= 1) {
        const int cellW = idleSheet.imageWidth / 4;
        const int cellH = idleSheet.imageHeight;
        for (int dirIdx = 0; dirIdx < 4; ++dirIdx) {
            PixelImage& dstFrame = playerIdleFrames_[static_cast<std::size_t>(dirIdx)];
            dstFrame.imageWidth = cellW;
            dstFrame.imageHeight = cellH;
            dstFrame.pixelData.resize(static_cast<std::size_t>(cellW * cellH));
            for (int py = 0; py < cellH; ++py) {
                for (int px = 0; px < cellW; ++px) {
                    const int srcX = dirIdx * cellW + px;
                    dstFrame.pixelData[static_cast<std::size_t>(py * cellW + px)] =
                        idleSheet.pixelData[static_cast<std::size_t>(py * idleSheet.imageWidth + srcX)];
                }
            }
        }
    }

    // EN: Build 64x454 seamless wallpaper, window, door, and arch textures for unified GPU wall rendering
    // ES: Construye texturas 64x454 de tapices, ventana, puerta y arco para renderizado GPU unificado
    constexpr int kWallTexW = 64;
    constexpr int kWallTexH = 454;
    auto makeBlankWallTex = [&]() -> PixelImage {
        PixelImage img;
        img.imageWidth = kWallTexW;
        img.imageHeight = kWallTexH;
        img.pixelData.assign(static_cast<std::size_t>(kWallTexW * kWallTexH), ColorRGBA{0, 0, 0, 0});
        return img;
    };
    auto copyCrownAndBaseboard = [&](PixelImage& dst) {
        if (!homeWallPanelU_.IsValid() ||
            homeWallPanelU_.imageWidth < kWallTexW || homeWallPanelU_.imageHeight < kWallTexH) {
            return;
        }
        for (int row = 0; row < 10; ++row) {
            for (int col = 0; col < kWallTexW; ++col) {
                dst.pixelData[static_cast<std::size_t>(row * kWallTexW + col)] =
                    homeWallPanelU_.pixelData[static_cast<std::size_t>(row * homeWallPanelU_.imageWidth + col)];
            }
        }
        for (int row = kWallTexH - 10; row < kWallTexH; ++row) {
            for (int col = 0; col < kWallTexW; ++col) {
                dst.pixelData[static_cast<std::size_t>(row * kWallTexW + col)] =
                    homeWallPanelU_.pixelData[static_cast<std::size_t>(row * homeWallPanelU_.imageWidth + col)];
            }
        }
    };

    static constexpr std::array<std::string_view, kWallpaperStyleCount> kWallpaperThumbPaths = {{
        "assets/images/home_wp_cream_thumb.png",
        "assets/images/home_wp_skystripes_thumb.png",
        "assets/images/home_wp_sage_thumb.png",
        "assets/images/home_wp_brick_thumb.png",
        "assets/images/home_wp_woodpanel_thumb.png",
        "assets/images/home_wp_nightfloral_thumb.png",
        "assets/images/home_wp_polka_thumb.png",
        "assets/images/home_wp_chevron_thumb.png",
        "assets/images/home_wp_terracotta_thumb.png",
        "assets/images/home_wp_emerald_thumb.png",
        "assets/images/home_wp_neoncyber_thumb.png",
        "assets/images/home_wp_sunset_thumb.png",
        "assets/images/home_wp_plaid_thumb.png",
        "assets/images/home_wp_castle_thumb.png",
        "assets/images/home_wp_lavender_thumb.png",
        "assets/images/home_wp_office_thumb.png"
    }};
    static constexpr std::array<std::string_view, kWallpaperStyleCount - 1U> kWallpaperPanelPaths = {{
        "assets/images/home_wp_skystripes.png",
        "assets/images/home_wp_sage.png",
        "assets/images/home_wp_brick.png",
        "assets/images/home_wp_woodpanel.png",
        "assets/images/home_wp_nightfloral.png",
        "assets/images/home_wp_polka.png",
        "assets/images/home_wp_chevron.png",
        "assets/images/home_wp_terracotta.png",
        "assets/images/home_wp_emerald.png",
        "assets/images/home_wp_neoncyber.png",
        "assets/images/home_wp_sunset.png",
        "assets/images/home_wp_plaid.png",
        "assets/images/home_wp_castle.png",
        "assets/images/home_wp_lavender.png",
        "assets/images/home_wp_office.png"
    }};
    for (std::size_t thumbIdx = 0U; thumbIdx < kWallpaperThumbPaths.size(); ++thumbIdx) {
        homeWallpaperThumbSprites_[thumbIdx] = PixelCanvas::LoadFromPng(kWallpaperThumbPaths[thumbIdx]);
    }
    for (std::size_t wpIdx = 0U; wpIdx < kWallpaperStyleCount - 1U; ++wpIdx) {
        PixelImage loadedWp = PixelCanvas::LoadFromPng(kWallpaperPanelPaths[wpIdx]);
        if (loadedWp.IsValid()) {
            homeWallpaperPanels_[wpIdx] = std::move(loadedWp);
            continue;
        }
        PixelImage wpImg = makeBlankWallTex();
        const WallpaperStyleKind wpKind = static_cast<WallpaperStyleKind>(wpIdx + 1U);
        for (int row = 0; row < kWallTexH; ++row) {
            const int elevZ = ((kWallTexH - 1 - row) * kHomeWallHeightPx) / kWallTexH;
            for (int col = 0; col < kWallTexW; ++col) {
                const int stepIdx = (col * 16) / kWallTexW;
                ColorRGBA texel{230, 222, 206, 255};
                if (wpKind == WallpaperStyleKind::SkyStripes) {
                    const bool isStripe = ((col / 6) & 1) == 0;
                    texel = isStripe ? ColorRGBA{176, 208, 232, 255} : ColorRGBA{222, 234, 244, 255};
                } else if (wpKind == WallpaperStyleKind::SageBotanical) {
                    const bool isLeaf = ((col / 8 + row / 24) % 3 == 0) && ((col % 8) >= 2 && (col % 8) <= 5);
                    texel = isLeaf ? ColorRGBA{148, 178, 146, 255} : ColorRGBA{196, 214, 192, 255};
                } else if (wpKind == WallpaperStyleKind::WarmBrick) {
                    const int brickRow = elevZ / 6;
                    const int brickCol = (stepIdx + ((brickRow & 1) ? 2 : 0)) / 4;
                    const bool isMortar = (elevZ % 6 == 0) || ((stepIdx + ((brickRow & 1) ? 2 : 0)) % 4 == 0);
                    if (isMortar) {
                        texel = ColorRGBA{204, 196, 184, 255};
                    } else {
                        texel = ((brickRow + brickCol) & 1) ? ColorRGBA{176, 86, 66, 255} : ColorRGBA{156, 72, 54, 255};
                    }
                } else if (wpKind == WallpaperStyleKind::WoodPanel) {
                    const bool isGroove = (col % 8 == 0);
                    texel = isGroove ? ColorRGBA{112, 72, 42, 255} : ColorRGBA{156, 104, 62, 255};
                } else if (wpKind == WallpaperStyleKind::NightFloral) {
                    const bool isBlossom = ((col / 12 + row / 30) % 2 == 0) && ((col % 12) == 6) && ((row % 30) == 15);
                    texel = isBlossom ? ColorRGBA{218, 168, 224, 255} : ColorRGBA{46, 56, 98, 255};
                }
                wpImg.pixelData[static_cast<std::size_t>(row * kWallTexW + col)] = texel;
            }
        }
        copyCrownAndBaseboard(wpImg);
        homeWallpaperPanels_[wpIdx] = std::move(wpImg);
    }

    // Window overlay (elevZ 24..50, x 8..56)
    homeWallWindowOverlay_ = makeBlankWallTex();
    for (int row = 0; row < kWallTexH; ++row) {
        const int elevZ = ((kWallTexH - 1 - row) * kHomeWallHeightPx) / kWallTexH;
        if (elevZ < 24 || elevZ > 54) {
            continue;
        }
        for (int col = 8; col <= 55; ++col) {
            const bool isOuterFrame = (col < 12 || col > 51 || elevZ <= 26 || elevZ >= 52);
            const bool isMullion = (std::abs(col - 32) <= 1 || elevZ == 39);
            ColorRGBA px{92, 168, 224, 255};
            if (isOuterFrame || isMullion) {
                px = (elevZ <= 26) ? ColorRGBA{148, 100, 62, 255} : ColorRGBA{96, 60, 36, 255};
            } else if (((col - 12) + (row / 4)) % 14 < 2) {
                px = ColorRGBA{186, 232, 252, 255};
            }
            homeWallWindowOverlay_.pixelData[static_cast<std::size_t>(row * kWallTexW + col)] = px;
        }
    }

    // Door overlay (elevZ 0..54, x 6..58)
    homeWallDoorOverlay_ = makeBlankWallTex();
    for (int row = 0; row < kWallTexH; ++row) {
        const int elevZ = ((kWallTexH - 1 - row) * kHomeWallHeightPx) / kWallTexH;
        if (elevZ > 54) {
            continue;
        }
        for (int col = 6; col <= 57; ++col) {
            const bool isOutline = (col == 6 || col == 57 || elevZ >= 53);
            const bool isFrame = (col <= 10 || col >= 53 || elevZ >= 50);
            const bool isWindow = (col >= 16 && col <= 47 && elevZ >= 34 && elevZ <= 45);
            const bool isKnob = (col >= 44 && col <= 47 && elevZ >= 22 && elevZ <= 25);
            ColorRGBA px{146, 92, 52, 255};
            if (isOutline) {
                px = ColorRGBA{44, 24, 14, 255};
            } else if (isFrame) {
                px = ColorRGBA{116, 70, 38, 255};
            } else if (isWindow) {
                const bool isWinRim = (col == 16 || col == 47 || elevZ == 34 || elevZ == 45);
                px = isWinRim ? ColorRGBA{72, 42, 24, 255} : ColorRGBA{148, 224, 182, 255};
            } else if (isKnob) {
                px = ColorRGBA{232, 176, 56, 255};
            } else if (col >= 16 && col <= 47 && elevZ >= 6 && elevZ <= 28) {
                const bool isBevel = (col == 16 || col == 47 || elevZ == 6 || elevZ == 28);
                px = isBevel ? ColorRGBA{118, 70, 38, 255} : ColorRGBA{164, 106, 62, 255};
            }
            homeWallDoorOverlay_.pixelData[static_cast<std::size_t>(row * kWallTexW + col)] = px;
        }
    }

    // EN: Load 7 Nano Banana architectural wall prop overlays (3 windows, 3 doors, fireplace) + 64x64 thumbnails
    // ES: Carga los 7 overlays arquitectónicos de Nano Banana (3 ventanas, 3 puertas, chimenea) y miniaturas 64x64
    static constexpr std::array<std::string_view, 7U> kWallPropOverlayPaths = {{
        "assets/images/home_win_classic.png",
        "assets/images/home_win_arched.png",
        "assets/images/home_win_round.png",
        "assets/images/home_door_oak.png",
        "assets/images/home_door_glass.png",
        "assets/images/home_door_arch.png",
        "assets/images/home_fireplace.png"
    }};
    static constexpr std::array<std::string_view, 7U> kWallPropThumbPaths = {{
        "assets/images/home_win_classic_thumb.png",
        "assets/images/home_win_arched_thumb.png",
        "assets/images/home_win_round_thumb.png",
        "assets/images/home_door_oak_thumb.png",
        "assets/images/home_door_glass_thumb.png",
        "assets/images/home_door_arch_thumb.png",
        "assets/images/home_fireplace_thumb.png"
    }};
    for (std::size_t propIdx = 0U; propIdx < 7U; ++propIdx) {
        homeWallPropThumbs_[propIdx] = PixelCanvas::LoadFromPng(kWallPropThumbPaths[propIdx]);
        homeWallPropOverlays_[propIdx] = PixelCanvas::LoadFromPng(kWallPropOverlayPaths[propIdx]);
        if (!homeWallPropOverlays_[propIdx].IsValid()) {
            homeWallPropOverlays_[propIdx] = (propIdx < 3U) ? homeWallWindowOverlay_ : homeWallDoorOverlay_;
        }
    }
    homeFireplaceV_ = PixelCanvas::LoadFromPng("assets/images/home_fireplace_v.png");
    if (!homeFireplaceV_.IsValid()) {
        homeFireplaceV_ = homeWallPropOverlays_[6];
    }

    // Archway variants for every wallpaper style (interior transparent opening vs exterior black opening)
    // ES: Variantes de arco para cada estilo de tapiz (interior transparente vs exterior negro)
    auto buildArchWall = [&](const PixelImage& baseWallTex, const bool isExterior) -> PixelImage {
        PixelImage arch = baseWallTex.IsValid() ? baseWallTex : makeBlankWallTex();
        for (int row = 0; row < std::min(arch.imageHeight, kWallTexH); ++row) {
            const int elevZ = ((kWallTexH - 1 - row) * kHomeWallHeightPx) / kWallTexH;
            for (int col = 10; col <= 53; ++col) {
                const int dxStep = std::abs(col - 32) / 4;
                const int archTopZ = 68 - (dxStep * dxStep) / 2;
                if (elevZ < archTopZ) {
                    const bool isTrim = (elevZ >= archTopZ - 3 || col <= 12 || col >= 51);
                    if (isTrim) {
                        arch.pixelData[static_cast<std::size_t>(row * arch.imageWidth + col)] =
                            ColorRGBA{176, 160, 138, 255};
                    } else {
                        arch.pixelData[static_cast<std::size_t>(row * arch.imageWidth + col)] =
                            isExterior ? ColorRGBA{0, 0, 0, 255} : ColorRGBA{0, 0, 0, 0};
                    }
                }
            }
        }
        return arch;
    };
    homeWallArchInterior_[0] = buildArchWall(homeWallPanelU_, false);
    homeWallArchExterior_[0] = buildArchWall(homeWallPanelU_, true);
    for (std::size_t wpIdx = 0; wpIdx < kWallpaperStyleCount - 1U; ++wpIdx) {
        homeWallArchInterior_[wpIdx + 1U] = buildArchWall(homeWallpaperPanels_[wpIdx], false);
        homeWallArchExterior_[wpIdx + 1U] = buildArchWall(homeWallpaperPanels_[wpIdx], true);
    }

    // EN: Fallback procedural column only if PNG assets are missing
    // ES: Columna procedural de respaldo solo si faltan los PNG
    if (!homeWallColumnImg_.IsValid()) {
        homeWallColumnImg_.imageWidth = 32;
        homeWallColumnImg_.imageHeight = kWallTexH;
        homeWallColumnImg_.pixelData.assign(static_cast<std::size_t>(32 * kWallTexH), ColorRGBA{218, 214, 206, 255});
    }

    // EN: Load 256x136 isometric diamond PNGs for each sprite-based floor tile kind (with procedural 64x34 fallback)
    // ES: Carga los PNG isométricos 256x136 de cada baldosa con sprite (con respaldo procedural 64x34)
    static constexpr std::array<std::string_view, kTileFloorKindCount - 1U> kFloorTilePaths = {{
        "assets/images/home_floor_wood.png",        // 1: OakWood
        "assets/images/home_floor_marble.png",      // 2: MarbleTile
        "assets/images/home_floor_terracotta.png",  // 3: Terracotta
        "assets/images/home_floor_azulejo.png",     // 4: Azulejo
        "assets/images/home_floor_stone.png",       // 5: Cobblestone
        "",                                         // 6: PlushCarpet (legacy)
        "",                                         // 7: GrassTurf (legacy)
        "",                                         // 8: StadiumTrack (legacy)
        "",                                         // 9: AsphaltRoad (legacy)
        "",                                         // 10: WaterPool (legacy)
        "",                                         // 11: EmptyVoid
        "assets/images/home_floor_parquet.png",     // 12: HerringboneParquet
        "assets/images/home_floor_brick.png",       // 13: RedBrick
        "assets/images/home_floor_slate.png",       // 14: DarkSlate
        "assets/images/home_floor_tatami.png",      // 15: TatamiMat
        "assets/images/home_floor_neongrid.png",    // 16: NeonGrid
        "assets/images/home_floor_emerald.png",     // 17: EmeraldMosaic
        "assets/images/home_floor_sandstone.png",   // 18: Sandstone
        "assets/images/home_floor_cafe.png",        // 19: CheckeredCafe
        "assets/images/home_floor_mossystone.png",  // 20: MossyStone
        "assets/images/home_floor_royalcarpet.png", // 21: RoyalCarpet
        "assets/images/home_floor_office.png"       // 22: OfficeCarpet
    }};
    static constexpr std::array<std::string_view, 16U> kFloorThumbPaths = {{
        "assets/images/home_floor_wood_thumb.png",
        "assets/images/home_floor_marble_thumb.png",
        "assets/images/home_floor_terracotta_thumb.png",
        "assets/images/home_floor_azulejo_thumb.png",
        "assets/images/home_floor_stone_thumb.png",
        "assets/images/home_floor_parquet_thumb.png",
        "assets/images/home_floor_brick_thumb.png",
        "assets/images/home_floor_slate_thumb.png",
        "assets/images/home_floor_tatami_thumb.png",
        "assets/images/home_floor_neongrid_thumb.png",
        "assets/images/home_floor_emerald_thumb.png",
        "assets/images/home_floor_sandstone_thumb.png",
        "assets/images/home_floor_cafe_thumb.png",
        "assets/images/home_floor_mossystone_thumb.png",
        "assets/images/home_floor_royalcarpet_thumb.png",
        "assets/images/home_floor_office_thumb.png"
    }};
    for (std::size_t thumbIdx = 0U; thumbIdx < kFloorThumbPaths.size(); ++thumbIdx) {
        homeFloorThumbSprites_[thumbIdx] = PixelCanvas::LoadFromPng(kFloorThumbPaths[thumbIdx]);
    }
    for (std::size_t tileIdx = 0U; tileIdx < kTileFloorKindCount - 1U; ++tileIdx) {
        const TileFloorKind kind = static_cast<TileFloorKind>(tileIdx + 1U);
        PixelImage& tileImg = homeFloorTileSprites_[tileIdx];
        if (!kFloorTilePaths[tileIdx].empty()) {
            tileImg = PixelCanvas::LoadFromPng(kFloorTilePaths[tileIdx]);
            if (tileImg.IsValid()) {
                continue;
            }
        }
        constexpr int kTileImgW = 64;
        constexpr int kTileImgH = 34;
        tileImg.imageWidth = kTileImgW;
        tileImg.imageHeight = kTileImgH;
        tileImg.pixelData.assign(static_cast<std::size_t>(kTileImgW * kTileImgH), ColorRGBA{0, 0, 0, 0});
        for (int py = 0; py < kTileImgH; ++py) {
            const float normY = (static_cast<float>(py) + 0.5F - static_cast<float>(kTileImgH) * 0.5F) /
                                (static_cast<float>(kTileImgH) * 0.5F);
            for (int px = 0; px < kTileImgW; ++px) {
                const float normX = (static_cast<float>(px) + 0.5F - static_cast<float>(kTileImgW) * 0.5F) /
                                    (static_cast<float>(kTileImgW) * 0.5F);
                if (std::abs(normX) + std::abs(normY) > 1.0F) {
                    continue;
                }
                const float uFrac = 0.5F + 0.5F * (normX + normY);
                const float vFrac = 0.5F + 0.5F * (normY - normX);
                const int localU = std::clamp(static_cast<int>(uFrac * 16.0F), 0, 15);
                const int localV = std::clamp(static_cast<int>(vFrac * 16.0F), 0, 15);
                const bool isSeam = (localU == 0 || localV == 0);
                ColorRGBA col{152, 156, 166, 255};
                switch (kind) {
                    case TileFloorKind::OakWood:
                        col = (localU == 0) ? ColorRGBA{88, 52, 30, 255}
                                            : (((localU + localV * 3) % 7 == 0) ? ColorRGBA{148, 96, 56, 255}
                                                                                : ColorRGBA{168, 114, 68, 255});
                        break;
                    case TileFloorKind::MarbleTile:
                        col = isSeam ? ColorRGBA{94, 98, 110, 255} : ColorRGBA{240, 242, 248, 255};
                        break;
                    case TileFloorKind::Terracotta:
                        col = isSeam ? ColorRGBA{108, 52, 38, 255} : ColorRGBA{188, 98, 72, 255};
                        break;
                    case TileFloorKind::Azulejo: {
                        const int distC = std::abs(localU - 7) + std::abs(localV - 7);
                        col = isSeam ? ColorRGBA{62, 76, 102, 255}
                                     : (distC <= 2 ? ColorRGBA{234, 178, 74, 255}
                                                   : ((distC == 4 || localU == 7 || localV == 7)
                                                          ? ColorRGBA{58, 108, 168, 255}
                                                          : ColorRGBA{242, 236, 220, 255}));
                        break;
                    }
                    case TileFloorKind::Cobblestone:
                        col = (isSeam || (localU == 7 && localV < 8) || (localV == 8 && localU >= 7))
                            ? ColorRGBA{64, 58, 56, 255}
                            : ColorRGBA{118, 124, 138, 255};
                        break;
                    case TileFloorKind::PlushCarpet:
                        col = isSeam ? ColorRGBA{124, 54, 68, 255} : ColorRGBA{166, 78, 96, 255};
                        break;
                    case TileFloorKind::GrassTurf:
                        col = (((localU * 5 + localV * 3) % 11) == 0)
                            ? ColorRGBA{92, 168, 72, 255}
                            : ColorRGBA{74, 146, 58, 255};
                        break;
                    case TileFloorKind::StadiumTrack:
                        col = isSeam ? ColorRGBA{236, 232, 224, 255} : ColorRGBA{196, 84, 62, 255};
                        break;
                    case TileFloorKind::AsphaltRoad:
                        col = (((localU * 7 + localV * 13) % 17) == 0)
                            ? ColorRGBA{82, 86, 98, 255}
                            : ColorRGBA{58, 62, 72, 255};
                        break;
                    case TileFloorKind::WaterPool:
                        col = isSeam ? ColorRGBA{42, 128, 186, 255}
                                     : (((localU + localV * 2) % 9 == 0)
                                            ? ColorRGBA{162, 226, 252, 255}
                                            : ColorRGBA{56, 156, 214, 255});
                        break;
                    case TileFloorKind::InheritGlobal:
                    case TileFloorKind::EmptyVoid:
                    default:
                        break;
                }
                tileImg.pixelData[static_cast<std::size_t>(py * kTileImgW + px)] = col;
            }
        }
    }

    atlasSourceSprites_.reserve(85);
    for (const PixelImage& frame : homeDeskFrames_)       { atlasSourceSprites_.push_back(&frame); }
    for (const PixelImage& frame : homeLaptopFrames_)     { atlasSourceSprites_.push_back(&frame); }
    for (const PixelImage& frame : homeChairFrames_)      { atlasSourceSprites_.push_back(&frame); }
    for (const PixelImage& frame : homeBedFrames_)        { atlasSourceSprites_.push_back(&frame); }
    for (const PixelImage& frame : homeBookshelfFrames_)  { atlasSourceSprites_.push_back(&frame); }
    for (const PixelImage& frame : homePlantFrames_)      { atlasSourceSprites_.push_back(&frame); }

    // EN: Precompute each furniture frame's exact bottom floor-contact X anchor so sprites snap cleanly to grid corners
    // ES: Precalcula el ancla X inferior exacta de cada sprite para alinear sus patas con las celdas isométricas
    auto computeBottomFootNormX = [](const PixelImage& img) -> float {
        if (!img.IsValid() || img.imageWidth <= 0 || img.imageHeight <= 0) {
            return 0.5F;
        }
        int bottomY = -1;
        for (int row = img.imageHeight - 1; row >= 0; --row) {
            const std::size_t rowOff = static_cast<std::size_t>(row) * static_cast<std::size_t>(img.imageWidth);
            for (int col = 0; col < img.imageWidth; ++col) {
                if (img.pixelData[rowOff + static_cast<std::size_t>(col)].alpha > 24U) {
                    bottomY = row;
                    break;
                }
            }
            if (bottomY >= 0) {
                break;
            }
        }
        if (bottomY < 0) {
            return 0.5F;
        }
        const int minSampleRow = std::max(0, bottomY - 2);
        double sumX = 0.0;
        int sampleCount = 0;
        for (int row = minSampleRow; row <= bottomY; ++row) {
            const std::size_t rowOff = static_cast<std::size_t>(row) * static_cast<std::size_t>(img.imageWidth);
            for (int col = 0; col < img.imageWidth; ++col) {
                if (img.pixelData[rowOff + static_cast<std::size_t>(col)].alpha > 24U) {
                    sumX += static_cast<double>(col) + 0.5;
                    ++sampleCount;
                }
            }
        }
        if (sampleCount == 0) {
            return 0.5F;
        }
        return std::clamp(static_cast<float>((sumX / static_cast<double>(sampleCount)) /
                                             static_cast<double>(img.imageWidth)),
                          0.10F, 0.90F);
    };
    for (std::size_t rotIdx = 0; rotIdx < 4U; ++rotIdx) {
        homeDeskFootNormX_[rotIdx] = computeBottomFootNormX(homeDeskFrames_[rotIdx]);
        homeLaptopFootNormX_[rotIdx] = computeBottomFootNormX(homeLaptopFrames_[rotIdx]);
        homeChairFootNormX_[rotIdx] = computeBottomFootNormX(homeChairFrames_[rotIdx]);
        homeBedFootNormX_[rotIdx] = computeBottomFootNormX(homeBedFrames_[rotIdx]);
        homeBookshelfFootNormX_[rotIdx] = computeBottomFootNormX(homeBookshelfFrames_[rotIdx]);
        homePlantFootNormX_[rotIdx] = computeBottomFootNormX(homePlantFrames_[rotIdx]);
    }
    atlasSourceSprites_.push_back(&homeWallPanelU_);
    atlasSourceSprites_.push_back(&homeWallPanelV_);
    homeWallpaperAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (const PixelImage& wp : homeWallpaperPanels_)     { atlasSourceSprites_.push_back(&wp); }
    homeWallPropAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (const PixelImage& prop : homeWallPropOverlays_)  { atlasSourceSprites_.push_back(&prop); }
    homeFireplaceVAtlasId_ = static_cast<int>(atlasSourceSprites_.size());
    atlasSourceSprites_.push_back(&homeFireplaceV_);
    homeArchInteriorAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (const PixelImage& arch : homeWallArchInterior_)  { atlasSourceSprites_.push_back(&arch); }
    homeArchExteriorAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (const PixelImage& arch : homeWallArchExterior_)  { atlasSourceSprites_.push_back(&arch); }
    atlasSourceSprites_.push_back(&homeWallColumnImg_);
    homeFloorAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (const PixelImage& floorTileImg : homeFloorTileSprites_) {
        atlasSourceSprites_.push_back(&floorTileImg);
    }
    atlasSourceSprites_.push_back(&homeWallColumnBrickImg_);
    playerWalkAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (const PixelImage& frame : playerWalkFrames_) {
        atlasSourceSprites_.push_back(&frame);
    }
    playerIdleAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (const PixelImage& frame : playerIdleFrames_) {
        atlasSourceSprites_.push_back(&frame);
    }

    // EN: Load Nano Banana 16x16 editing tool sprites and register into GPU atlas
    // ES: Carga los sprites 16x16 de herramientas de edición (Nano Banana) y los registra en el atlas GPU
    static constexpr std::array<std::string_view, 7> kEditToolPaths = {{
        "assets/images/tool_move.png",
        "assets/images/tool_pan.png",
        "assets/images/tool_rotate.png",
        "assets/images/tool_duplicate.png",
        "assets/images/tool_delete.png",
        "assets/images/tool_undo.png",
        "assets/images/tool_redo.png"
    }};
    editToolIconsAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (std::size_t toolIdx = 0U; toolIdx < kEditToolPaths.size(); ++toolIdx) {
        editToolIcons_[toolIdx] = PixelCanvas::LoadFromPng(kEditToolPaths[toolIdx]);
        atlasSourceSprites_.push_back(&editToolIcons_[toolIdx]);
    }

    // EN: Load Nano Banana 16x16 Play Mode South Dock sprites and register into GPU atlas
    // ES: Carga los sprites 16x16 del panel sur (Nano Banana) y los registra en el atlas GPU
    static constexpr std::array<std::string_view, 4> kSouthDockPaths = {{
        "assets/images/dock_missions.png",
        "assets/images/dock_character.png",
        "assets/images/dock_edit_home.png",
        "assets/images/dock_options.png"
    }};
    southDockIconsAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (std::size_t dockIdx = 0U; dockIdx < kSouthDockPaths.size(); ++dockIdx) {
        southDockIcons_[dockIdx] = PixelCanvas::LoadFromPng(kSouthDockPaths[dockIdx]);
        atlasSourceSprites_.push_back(&southDockIcons_[dockIdx]);
    }

    // EN: Load Nano Banana title screen bento card illustrations and register into GPU atlas
    // ES: Carga las ilustraciones de tarjetas del menú principal (Nano Banana) y las registra en el atlas GPU
    static constexpr std::array<std::string_view, 6> kTitleCardArtPaths = {{
        "assets/images/title_card_newgame.png",
        "assets/images/title_card_load.png",
        "assets/images/title_card_builder.png",
        "assets/images/title_card_creation.png",
        "assets/images/title_card_options.png",
        "assets/images/title_icon_exit.png"
    }};
    titleCardArtAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (std::size_t cardIdx = 0U; cardIdx < kTitleCardArtPaths.size(); ++cardIdx) {
        titleCardArt_[cardIdx] = PixelCanvas::LoadFromPng(kTitleCardArtPaths[cardIdx]);
        atlasSourceSprites_.push_back(&titleCardArt_[cardIdx]);
    }

    // EN: Load modular 4x4 grayscale custom character sheets (body, hair, outfit)
    // ES: Carga hojas modulares 4x4 en escala de grises del personaje (cuerpo, pelo, ropa)
    auto sliceSheet4x4 = [](const std::string_view assetPath, std::array<PixelImage, 16>& outFrames) {
        const PixelImage sheet = PixelCanvas::LoadFromPng(assetPath);
        if (!sheet.IsValid() || sheet.imageWidth < 4 || sheet.imageHeight < 4) {
            return;
        }
        const int cellW = sheet.imageWidth / 4;
        const int cellH = sheet.imageHeight / 4;
        for (int rowIdx = 0; rowIdx < 4; ++rowIdx) {
            for (int colIdx = 0; colIdx < 4; ++colIdx) {
                PixelImage& dstFrame = outFrames[static_cast<std::size_t>(rowIdx * 4 + colIdx)];
                dstFrame.imageWidth = cellW;
                dstFrame.imageHeight = cellH;
                dstFrame.pixelData.resize(static_cast<std::size_t>(cellW * cellH));
                for (int py = 0; py < cellH; ++py) {
                    const int srcY = rowIdx * cellH + py;
                    for (int px = 0; px < cellW; ++px) {
                        const int srcX = colIdx * cellW + px;
                        dstFrame.pixelData[static_cast<std::size_t>(py * cellW + px)] =
                            sheet.pixelData[static_cast<std::size_t>(srcY * sheet.imageWidth + srcX)];
                    }
                }
            }
        }
    };
    sliceSheet4x4("assets/images/custom_parts/body_walk.png", customBodyFrames_);
    sliceSheet4x4("assets/images/custom_parts/hair_short_walk.png", customHairFrames_[0]);
    sliceSheet4x4("assets/images/custom_parts/hair_spiky_walk.png", customHairFrames_[1]);
    sliceSheet4x4("assets/images/custom_parts/hair_curly_walk.png", customHairFrames_[2]);
    sliceSheet4x4("assets/images/custom_parts/hair_pony_walk.png", customHairFrames_[3]);
    sliceSheet4x4("assets/images/custom_parts/outfit_hoodie_walk.png", customOutfitFrames_[0]);
    sliceSheet4x4("assets/images/custom_parts/outfit_suit_walk.png", customOutfitFrames_[1]);
    sliceSheet4x4("assets/images/custom_parts/outfit_blazer_walk.png", customOutfitFrames_[2]);
    sliceSheet4x4("assets/images/custom_parts/full_hoodie_walk.png", customUnifiedOutfitFrames_[0]);
    sliceSheet4x4("assets/images/custom_parts/full_suit_walk.png", customUnifiedOutfitFrames_[1]);
    sliceSheet4x4("assets/images/custom_parts/full_blazer_walk.png", customUnifiedOutfitFrames_[2]);

    // EN: Normalize modular part sheets: mirror hoodie horizontally & align torso center to body,
    //     and remap suit alpha tags (253->254 pants, <=252->253 neutral) to match canonical layout.
    // ES: Normaliza las hojas modulares: espeja el hoodie y alinea su torso al cuerpo, y remapea
    //     las etiquetas alfa del traje (253->254 pantalón, <=252->253 neutro) al formato canónico.
    auto findTorsoCenterX = [](const PixelImage& frame) -> float {
        const int yStart = std::min(frame.imageHeight, 59);
        const int yEnd = std::min(frame.imageHeight, 100);
        int minX = frame.imageWidth;
        int maxX = -1;
        for (int py = yStart; py < yEnd; ++py) {
            const std::size_t rowOff = static_cast<std::size_t>(py) * static_cast<std::size_t>(frame.imageWidth);
            for (int px = 0; px < frame.imageWidth; ++px) {
                if (frame.pixelData[rowOff + static_cast<std::size_t>(px)].alpha >= 128U) {
                    minX = std::min(minX, px);
                    maxX = std::max(maxX, px);
                }
            }
        }
        return (maxX >= minX) ? 0.5F * static_cast<float>(minX + maxX)
                              : 0.5F * static_cast<float>(frame.imageWidth);
    };
    for (std::size_t frameIdx = 0; frameIdx < 16U; ++frameIdx) {
        PixelImage& hoodie = customOutfitFrames_[0][frameIdx];
        if (hoodie.IsValid()) {
            const int w = hoodie.imageWidth;
            const int h = hoodie.imageHeight;
            for (int py = 0; py < h; ++py) {
                const std::size_t rowOff = static_cast<std::size_t>(py) * static_cast<std::size_t>(w);
                for (int px = 0; px < w / 2; ++px) {
                    std::swap(hoodie.pixelData[rowOff + static_cast<std::size_t>(px)],
                              hoodie.pixelData[rowOff + static_cast<std::size_t>(w - 1 - px)]);
                }
            }
            const PixelImage& body = customBodyFrames_[frameIdx];
            if (body.IsValid() && body.imageWidth == w) {
                const int shiftX = std::clamp(
                    static_cast<int>(std::lround(findTorsoCenterX(body) - findTorsoCenterX(hoodie))),
                    -5, 5);
                if (shiftX != 0) {
                    std::vector<ColorRGBA> shifted(hoodie.pixelData.size(), ColorRGBA{0, 0, 0, 0});
                    for (int py = 0; py < h; ++py) {
                        const std::size_t rowOff = static_cast<std::size_t>(py) * static_cast<std::size_t>(w);
                        for (int px = 0; px < w; ++px) {
                            const int dstX = px + shiftX;
                            if (dstX >= 0 && dstX < w) {
                                shifted[rowOff + static_cast<std::size_t>(dstX)] =
                                    hoodie.pixelData[rowOff + static_cast<std::size_t>(px)];
                            }
                        }
                    }
                    hoodie.pixelData = std::move(shifted);
                }
            }
        }
    }
    customBodyAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (const PixelImage& frame : customBodyFrames_) {
        atlasSourceSprites_.push_back(&frame);
    }
    for (std::size_t hIdx = 0U; hIdx < customHairFrames_.size(); ++hIdx) {
        customHairAtlasBaseIds_[hIdx] = static_cast<int>(atlasSourceSprites_.size());
        for (const PixelImage& frame : customHairFrames_[hIdx]) {
            atlasSourceSprites_.push_back(&frame);
        }
    }
    for (std::size_t oIdx = 0U; oIdx < customOutfitFrames_.size(); ++oIdx) {
        customOutfitAtlasBaseIds_[oIdx] = static_cast<int>(atlasSourceSprites_.size());
        for (const PixelImage& frame : customOutfitFrames_[oIdx]) {
            atlasSourceSprites_.push_back(&frame);
        }
    }
    EnsureCustomCharacterFrames(CharacterAppearance{});
    customWalkAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (const PixelImage& frame : customPlayerWalkFrames_) {
        atlasSourceSprites_.push_back(&frame);
    }
    customIdleAtlasBaseId_ = static_cast<int>(atlasSourceSprites_.size());
    for (const PixelImage& frame : customPlayerIdleFrames_) {
        atlasSourceSprites_.push_back(&frame);
    }

    // EN: Precompute crisp aspect-preserving 26x26 point-sampled thumbnails trimmed to tight bounds
    // ES: Precalcula miniaturas nítidas 26x26 recortadas al contenido con muestreo puntual sin desenfoque
    auto buildCrispThumb = [](const PixelImage& srcImg) -> PixelImage {
        if (!srcImg.IsValid()) {
            return PixelImage{};
        }
        int minX = srcImg.imageWidth;
        int minY = srcImg.imageHeight;
        int maxX = -1;
        int maxY = -1;
        for (int sy = 0; sy < srcImg.imageHeight; ++sy) {
            const std::size_t rowOff = static_cast<std::size_t>(sy) * static_cast<std::size_t>(srcImg.imageWidth);
            for (int sx = 0; sx < srcImg.imageWidth; ++sx) {
                if (srcImg.pixelData[rowOff + static_cast<std::size_t>(sx)].alpha > 16U) {
                    minX = std::min(minX, sx);
                    minY = std::min(minY, sy);
                    maxX = std::max(maxX, sx);
                    maxY = std::max(maxY, sy);
                }
            }
        }
        if (maxX < minX || maxY < minY) {
            return PixelImage{};
        }
        const int trimW = maxX - minX + 1;
        const int trimH = maxY - minY + 1;
        constexpr int kThumbBox = 26;
        const float scaleFactor = std::min(
            static_cast<float>(kThumbBox) / static_cast<float>(trimW),
            static_cast<float>(kThumbBox) / static_cast<float>(trimH));
        const int fitW = std::max(1, static_cast<int>(std::lround(static_cast<float>(trimW) * scaleFactor)));
        const int fitH = std::max(1, static_cast<int>(std::lround(static_cast<float>(trimH) * scaleFactor)));
        const int padX = (kThumbBox - fitW) / 2;
        const int padY = (kThumbBox - fitH) / 2;

        PixelImage thumb;
        thumb.imageWidth = kThumbBox;
        thumb.imageHeight = kThumbBox;
        thumb.pixelData.assign(static_cast<std::size_t>(kThumbBox * kThumbBox), ColorRGBA{0, 0, 0, 0});

        for (int dy = 0; dy < fitH; ++dy) {
            const int srcY0 = minY + (dy * trimH) / fitH;
            const int srcY1 = std::min(maxY + 1, std::max(srcY0 + 1, minY + ((dy + 1) * trimH) / fitH));
            const int centerY = (srcY0 + srcY1 - 1) / 2;
            for (int dx = 0; dx < fitW; ++dx) {
                const int srcX0 = minX + (dx * trimW) / fitW;
                const int srcX1 = std::min(maxX + 1, std::max(srcX0 + 1, minX + ((dx + 1) * trimW) / fitW));
                const int centerX = (srcX0 + srcX1 - 1) / 2;

                ColorRGBA chosen = srcImg.pixelData[static_cast<std::size_t>(centerY) *
                                                    static_cast<std::size_t>(srcImg.imageWidth) +
                                                    static_cast<std::size_t>(centerX)];
                if (chosen.alpha < 96U) {
                    for (int sy = srcY0; sy < srcY1; ++sy) {
                        const std::size_t rowOff = static_cast<std::size_t>(sy) *
                                                   static_cast<std::size_t>(srcImg.imageWidth);
                        for (int sx = srcX0; sx < srcX1; ++sx) {
                            const ColorRGBA cand = srcImg.pixelData[rowOff + static_cast<std::size_t>(sx)];
                            if (cand.alpha > chosen.alpha) {
                                chosen = cand;
                            }
                        }
                    }
                }
                if (chosen.alpha < 96U) {
                    continue;
                }
                chosen.alpha = 255U;
                thumb.pixelData[static_cast<std::size_t>((padY + dy) * kThumbBox + (padX + dx))] = chosen;
            }
        }
        return thumb;
    };
    homeObjectThumbs_[0] = buildCrispThumb(homeDeskFrames_[0]);
    homeObjectThumbs_[1] = buildCrispThumb(homeLaptopFrames_[0]);
    homeObjectThumbs_[2] = buildCrispThumb(homeChairFrames_[0]);
    homeObjectThumbs_[3] = buildCrispThumb(homeBedFrames_[0]);
    homeObjectThumbs_[4] = buildCrispThumb(homeBookshelfFrames_[0]);
    homeObjectThumbs_[5] = buildCrispThumb(homePlantFrames_[0]);
}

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

std::vector<UiHitBox> GameRenderer::Render(PixelCanvas& canvas,
                                           const SupportGame& game,
                                           const PointInt mouseCanvasPos) const {
    RendererUi::gActiveUiThemeStyle = game.GetUiThemeStyle();
    std::vector<UiHitBox> hitBoxes;
    const auto& stack = game.GetWindowStack();
    if (stack.empty()) {
        return hitBoxes;
    }

    // EN: Find the bottommost opaque window in the stack so transparent modals composite over it
    // ES: Busca la ventana opaca inferior en la pila para componer modales transparentes encima
    std::size_t startLayerIdx = stack.size() - 1;
    while (startLayerIdx > 0 && stack[startLayerIdx].transparentOverlay) {
        --startLayerIdx;
    }

    auto renderLayerScreen = [&](const GameScreenState screenToRender) {
        switch (screenToRender) {
            case GameScreenState::PressAnyKey:
                RenderPressAnyKey(canvas, game, hitBoxes);
                break;
            case GameScreenState::LanguageSelect:
                RenderLanguageSelect(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::TitleScreen:
                RenderTitleScreen(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::PlayerHome:
            case GameScreenState::CityLocationView:
            case GameScreenState::RoomBuilder:
                RenderPlayerHome(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::CityMap:
                RenderCityMap(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::HomeShop:
                RenderHomeShop(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::SaveSlots:
                RenderSaveSlots(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::NewGameMenu:
                RenderNewGameMenu(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::CreationMode:
                RenderCreationMode(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::OptionsMenu:
                RenderOptionsMenu(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::PcDesktop:
                RenderPcDesktop(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::LoGClockIn:
                RenderLoGClockIn(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::LoGDashboard:
                RenderLoGDashboard(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::FreeModeSetup:
                RenderFreeModeSetup(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::StoryMode:
                RenderStoryMode(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::VisualDialogue:
                RenderVisualDialogue(canvas, game, mouseCanvasPos, hitBoxes);
                break;
            case GameScreenState::PlayingShift:
                RenderShiftWorkspace(canvas, game, mouseCanvasPos, hitBoxes);
                if (game.GetActiveNavTab() == 0 || game.GetActiveNavTab() == 2) {
                    RenderMetricsOverlay(canvas, game, mouseCanvasPos, hitBoxes);
                } else if (game.GetActiveNavTab() == 3) {
                    DrawSopFlowchartWindow(
                        canvas, game, mouseCanvasPos, hitBoxes,
                        RectInt{kNavSidebarWidth + 8, 22, 522, 286},
                        UiHitTargetKind::NavTab, 1);
                }
                break;
            case GameScreenState::Paused:
            case GameScreenState::ShiftSummary:
            case GameScreenState::WeeklySummary:
                RenderModalOverlay(canvas, game, mouseCanvasPos, hitBoxes);
                break;
        }
    };

    for (std::size_t layerIdx = startLayerIdx; layerIdx < stack.size(); ++layerIdx) {
        if (stack[layerIdx].blocksInputBelow) {
            // EN: Topmost blocking layer clears lower hitBoxes so clicks never bleed through
            // ES: La capa superior bloqueante limpia hitBoxes inferiores para evitar clics fantasmas
            hitBoxes.clear();
        }
        renderLayerScreen(stack[layerIdx].screenState);
    }

    RenderCheatConsoleOverlay(canvas, game);
    return hitBoxes;
}

void GameRenderer::RenderPressAnyKey(PixelCanvas& canvas, const SupportGame& game,
                                     std::vector<UiHitBox>& hitBoxes) const {
    // EN: Starry night gradient background matching the uploaded night sky asset
    // ES: Fondo de noche estrellada usando la imagen subida
    if (pressStartBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, pressStartBgImage_);
    } else if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
    } else {
        canvas.Clear(ColorRGBA{14, 16, 46, 255});
    }

    // EN: Centered SuperSupport pixel logo above the prompt with subtle floating animation
    // ES: Logo centrado de SuperSupport arriba del texto con flotación sutil
    const int bobOffset = (std::fmod(game.GetAnimationClockSeconds(), 1.6F) < 0.8F) ? 0 : 2;
    if (cleanLogoImage_.IsValid()) {
        const int logoX = (kCanvasWidth - cleanLogoImage_.imageWidth) / 2;
        const int logoY = 54 + bobOffset;
        canvas.BlitImage(logoX, logoY, cleanLogoImage_);
    } else {
        PixelSprites::DrawSuperSupportLogo(canvas, kCanvasWidth / 2, 72 + bobOffset,
                                           game.GetAnimationClockSeconds());
    }

    // EN: Centered blinking prompt localized to the language chosen on the first screen
    // ES: Texto centrado parpadeante en el idioma elegido en la primera pantalla
    const bool pulseBright = std::fmod(game.GetAnimationClockSeconds(), 1.2F) < 0.75F;
    const std::string_view promptText = PickLangText(
        game.GetLanguage(), "PRESIONA CUALQUIER TECLA", "PRESS ANY KEY");
    const int textWidth = canvas.MeasureTextWidth(promptText, 1);
    const int textX = (kCanvasWidth - textWidth) / 2;
    const int textY = 258;
    if (pulseBright) {
        canvas.DrawText(textX + 1, textY + 1, promptText, ColorRGBA{15, 10, 34, 220}, 1);
        canvas.DrawText(textX, textY, promptText, ColorRGBA{250, 204, 21, 255}, 1);
    } else {
        canvas.DrawText(textX + 1, textY + 1, promptText, ColorRGBA{15, 10, 34, 180}, 1);
        canvas.DrawText(textX, textY, promptText, ColorRGBA{226, 232, 240, 215}, 1);
    }

    hitBoxes.push_back(UiHitBox{RectInt{0, 0, kCanvasWidth, kCanvasHeight},
                                UiHitTargetKind::DismissPressAnyKey, 0});
}

void GameRenderer::RenderLanguageSelect(PixelCanvas& canvas, const SupportGame& game,
                                        const PointInt mousePos,
                                        std::vector<UiHitBox>& hitBoxes) const {
    // EN: Draw Omega City skyline background with moving vehicles behind language selection
    // ES: Dibuja el fondo de Omega City con vehículos en movimiento detrás del selector de idioma
    if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);
        const float clockSec = game.GetAnimationClockSeconds();
        constexpr float kLoopSpan = static_cast<float>(kCanvasWidth + 140);
        struct LaneCarSpec {
            std::size_t spriteIdx;
            bool leftToRight;
            float speedPxPerSec;
            float phaseOffset;
            int wheelBaseY;
        };
        static constexpr std::array<LaneCarSpec, 6> kTraffic = {{
            {0, false, 58.0F,   0.0F, 333},
            {1, false, 72.0F, 360.0F, 333},
            {4, true,  62.0F,  20.0F, 353},
            {3, true,  54.0F, 210.0F, 353},
            {5, true,  68.0F, 410.0F, 353},
            {2, true,  78.0F, 590.0F, 353}
        }};
        for (const LaneCarSpec& car : kTraffic) {
            const PixelImage& carImg = cityCarSprites_[car.spriteIdx];
            if (!carImg.IsValid()) {
                continue;
            }
            const float travel = std::fmod(clockSec * car.speedPxPerSec + car.phaseOffset, kLoopSpan);
            const int carX = car.leftToRight
                ? (static_cast<int>(travel) - 70)
                : (kCanvasWidth + 20 - static_cast<int>(travel));
            const int carY = car.wheelBaseY - carImg.imageHeight;
            canvas.BlitImage(carX, carY, carImg);
        }
    } else {
        PixelSprites::DrawTitleBackdropScene(canvas, game.GetAnimationClockSeconds());
    }

    // EN: Only the two flags centered in the middle of the screen (no game logo)
    // ES: Solo las dos banderas centradas en el medio de la pantalla (sin el logo del juego)
    struct LanguageOption {
        std::string_view title;
        GameLanguage language;
    };
    static constexpr std::array<LanguageOption, 2> kLangOptions = {{
        {"ENGLISH", GameLanguage::English},
        {"ESPAÑOL", GameLanguage::Spanish}
    }};

    constexpr int kBtnW = 140;
    constexpr int kBtnH = 74;
    constexpr int kBtnGap = 36;
    constexpr int kTotalW = 2 * kBtnW + kBtnGap;
    constexpr int kStartX = (kCanvasWidth - kTotalW) / 2;
    constexpr int kBtnY = (kCanvasHeight - kBtnH) / 2;

    // EN: Ping-pong 4-step sequence (0 -> 1 -> 2 -> 1) for fluid waving when hovered
    // ES: Secuencia ping-pong de 4 pasos (0 -> 1 -> 2 -> 1) para ondeo fluido al pasar el cursor
    static constexpr std::array<std::size_t, 4> kFlagWaveCycle = {0, 1, 2, 1};
    const int waveStep = static_cast<int>(game.GetAnimationClockSeconds() * 6.0F) % 4;
    const std::size_t activeWaveFrame = kFlagWaveCycle[static_cast<std::size_t>(waveStep)];

    for (std::size_t idx = 0; idx < kLangOptions.size(); ++idx) {
        const LanguageOption& opt = kLangOptions[idx];
        const RectInt btnRect{kStartX + static_cast<int>(idx) * (kBtnW + kBtnGap), kBtnY, kBtnW, kBtnH};
        const bool isHovered = btnRect.Contains(mousePos.posX, mousePos.posY);

        const auto& flagFrames = (opt.language == GameLanguage::English) ? flagEnFrames_ : flagEsFrames_;
        const PixelImage& flagImg = flagFrames[isHovered ? activeWaveFrame : 0];
        if (flagImg.IsValid()) {
            const int flagX = btnRect.posX + (btnRect.width - flagImg.imageWidth) / 2;
            const int flagY = btnRect.posY + 4;
            canvas.BlitImage(flagX, flagY, flagImg);
        }

        const int titleW = canvas.MeasureTextWidth(opt.title, 1);
        const int labelX = btnRect.posX + (btnRect.width - titleW) / 2;
        const int labelY = btnRect.posY + 58;
        canvas.DrawText(labelX + 1, labelY + 1, opt.title, ColorRGBA{15, 10, 34, 235}, 1);
        canvas.DrawText(labelX, labelY, opt.title,
                        isHovered ? kYellowWidget : ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{btnRect, UiHitTargetKind::SelectLanguageBtn,
                                    static_cast<int>(opt.language)});
    }
}

void GameRenderer::RenderAnimatedCityBackdrop(PixelCanvas& canvas, const float clockSeconds,
                                              const bool dimForSubmenu) const {
    if (titleBgImage_.IsValid()) {
        canvas.BlitImage(0, 0, titleBgImage_);

        // EN: 1) Twinkling stars in the upper night sky
        // ES: 1) Estrellas parpadeantes en la parte superior del cielo nocturno
        struct TwinkleStarSpec {
            int posX;
            int posY;
            float speed;
            float phase;
        };
        static constexpr std::array<TwinkleStarSpec, 12> kTwinkleStars = {{
            {38,  22, 2.3F, 0.4F}, {94,  48, 1.8F, 1.7F}, {148, 18, 2.9F, 2.5F},
            {210, 36, 1.6F, 0.9F}, {274, 20, 2.4F, 3.1F}, {338, 52, 2.1F, 1.2F},
            {402, 28, 2.7F, 4.0F}, {468, 16, 1.9F, 2.1F}, {524, 44, 2.5F, 0.6F},
            {584, 24, 2.2F, 3.4F}, {176, 68, 1.7F, 5.1F}, {312, 74, 2.0F, 2.8F}
        }};
        for (const TwinkleStarSpec& star : kTwinkleStars) {
            const float pulse = 0.5F + 0.5F * std::sin(clockSeconds * star.speed + star.phase);
            if (pulse > 0.35F) {
                const std::uint8_t alpha = static_cast<std::uint8_t>(90.0F + pulse * 165.0F);
                canvas.PutPixel(star.posX, star.posY, ColorRGBA{232, 244, 255, alpha});
                if (pulse > 0.82F) {
                    const std::uint8_t crossAlpha = static_cast<std::uint8_t>(alpha / 2U);
                    const ColorRGBA crossCol{165, 222, 255, crossAlpha};
                    canvas.PutPixel(star.posX - 1, star.posY, crossCol);
                    canvas.PutPixel(star.posX + 1, star.posY, crossCol);
                    canvas.PutPixel(star.posX, star.posY - 1, crossCol);
                    canvas.PutPixel(star.posX, star.posY + 1, crossCol);
                }
            }
        }

        // EN: 2) Drifting Nano Banana night cloud sprites across the starry sky
        // ES: 2) Sprites de nubes nocturnas desplazándose suavemente por el cielo estrellado
        struct CloudLayerSpec {
            std::size_t spriteIdx;
            int baseY;
            float speedPxPerSec;
            float phaseOffset;
        };
        static constexpr std::array<CloudLayerSpec, 5> kClouds = {{
            {0U, 20, 4.6F,  45.0F},
            {1U, 46, 7.0F, 260.0F},
            {2U, 32, 3.8F, 470.0F},
            {0U, 68, 6.2F, 610.0F},
            {2U, 58, 5.1F, 145.0F}
        }};
        for (const CloudLayerSpec& cloud : kClouds) {
            const PixelImage& cloudImg = nightCloudSprites_[cloud.spriteIdx];
            if (!cloudImg.IsValid()) {
                continue;
            }
            const int wrapSpan = kCanvasWidth + cloudImg.imageWidth + 60;
            const int cloudX = static_cast<int>(
                std::fmod(clockSeconds * cloud.speedPxPerSec + cloud.phaseOffset,
                          static_cast<float>(wrapSpan))) - cloudImg.imageWidth - 20;
            canvas.BlitImage(cloudX, cloud.baseY, cloudImg);
        }

        // EN: 2b) Occasional distant airplane and city patrol helicopter with blinking strobes
        // ES: 2b) Avión lejano y helicóptero urbano ocasionales con luces de navegación parpadeantes
        if (skyAirplaneSprite_.IsValid()) {
            constexpr float kPlaneLoopSpan = 1080.0F;
            const float planeTravel = std::fmod(clockSeconds * 24.0F + 180.0F, kPlaneLoopSpan);
            const int planeX = static_cast<int>(planeTravel) - skyAirplaneSprite_.imageWidth - 40;
            const int planeY = 42;
            if (planeX > -skyAirplaneSprite_.imageWidth && planeX < kCanvasWidth) {
                canvas.BlitImage(planeX, planeY, skyAirplaneSprite_);
                const bool strobeOn = std::fmod(clockSeconds, 1.1F) < 0.25F;
                if (strobeOn) {
                    canvas.PutPixel(planeX + 20, planeY + 12, ColorRGBA{255, 84, 96, 255});
                    canvas.PutPixel(planeX + 4, planeY + 1, ColorRGBA{165, 244, 255, 240});
                }
            }
        }
        if (skyHelicopterSprite_.IsValid()) {
            constexpr float kHeliLoopSpan = 960.0F;
            const float heliTravel = std::fmod(clockSeconds * 18.0F + 540.0F, kHeliLoopSpan);
            const int heliX = kCanvasWidth + 40 - static_cast<int>(heliTravel);
            const int heliBobY = static_cast<int>(std::lround(std::sin(clockSeconds * 2.4F)));
            const int heliY = 86 + heliBobY;
            if (heliX > -skyHelicopterSprite_.imageWidth && heliX < kCanvasWidth) {
                canvas.BlitImage(heliX, heliY, skyHelicopterSprite_);
                const bool tailBlink = std::fmod(clockSeconds + 0.4F, 0.9F) < 0.28F;
                if (tailBlink) {
                    canvas.PutPixel(heliX + skyHelicopterSprite_.imageWidth - 3, heliY + 4,
                                    ColorRGBA{255, 72, 88, 255});
                }
            }
        }

        // EN: 3) Pulsing skyscraper rooftop beacons and shimmering building window lights
        // ES: 3) Balizas parpadeantes en azoteas y luces de ventanas animadas en los edificios
        struct BeaconSpec {
            int posX;
            int posY;
            float freqHz;
            float phase;
            bool isCyan;
        };
        static constexpr std::array<BeaconSpec, 7> kBeacons = {{
            {91,  125, 1.5F, 0.0F, false},
            {158, 127, 1.9F, 1.3F, false},
            {247, 143, 1.6F, 2.4F, false},
            {359, 114, 1.4F, 0.7F, false},
            {416, 120, 2.1F, 1.9F, true},
            {495, 151, 1.7F, 3.1F, false},
            {566, 159, 2.0F, 0.9F, true}
        }};
        for (const BeaconSpec& beacon : kBeacons) {
            const float blink = 0.5F + 0.5F * std::sin(clockSeconds * beacon.freqHz * 3.14159F + beacon.phase);
            if (blink > 0.28F) {
                const std::uint8_t coreAlpha = static_cast<std::uint8_t>(110.0F + blink * 145.0F);
                const std::uint8_t haloAlpha = static_cast<std::uint8_t>(blink * 85.0F);
                const ColorRGBA coreCol = beacon.isCyan
                    ? ColorRGBA{130, 245, 255, coreAlpha}
                    : ColorRGBA{255, 82, 92, coreAlpha};
                const ColorRGBA haloCol = beacon.isCyan
                    ? ColorRGBA{64, 212, 255, haloAlpha}
                    : ColorRGBA{255, 48, 64, haloAlpha};
                canvas.FillCircle(beacon.posX, beacon.posY, 3, haloCol);
                canvas.PutPixel(beacon.posX, beacon.posY, coreCol);
            }
        }

        // Shimmering / blinking warm-gold & cyan apartment/office windows across skyline
        struct WindowLightSpec {
            int posX;
            int posY;
            float period;
            float phase;
            bool isCyan;
        };
        static constexpr std::array<WindowLightSpec, 14> kWindowLights = {{
            {76,  218, 3.4F, 0.2F, false}, {84,  234, 4.1F, 1.5F, true},
            {132, 206, 2.9F, 2.1F, false}, {152, 242, 3.8F, 0.8F, false},
            {194, 224, 4.5F, 3.0F, true},  {246, 212, 3.1F, 1.1F, false},
            {296, 238, 3.9F, 2.6F, false}, {322, 218, 2.7F, 0.4F, true},
            {376, 198, 4.2F, 1.9F, false}, {434, 226, 3.5F, 2.8F, true},
            {466, 208, 3.0F, 0.7F, false}, {518, 234, 4.4F, 1.4F, false},
            {552, 216, 3.3F, 2.3F, true},  {604, 230, 3.7F, 0.5F, false}
        }};
        for (const WindowLightSpec& win : kWindowLights) {
            const float wave = std::sin(clockSeconds * (6.28318F / win.period) + win.phase);
            if (wave > 0.15F) {
                const std::uint8_t winAlpha = static_cast<std::uint8_t>(95.0F + wave * 125.0F);
                const ColorRGBA winCol = win.isCyan
                    ? ColorRGBA{124, 228, 255, winAlpha}
                    : ColorRGBA{255, 216, 118, winAlpha};
                canvas.FillRect(RectInt{win.posX, win.posY, 3, 2}, winCol);
            }
        }

        // EN: 4) Animated street vehicles with headlight & taillight glows
        // ES: 4) Vehículos animados en la calle con brillos de faros y luces traseras
        constexpr float kLoopSpan = static_cast<float>(kCanvasWidth + 140);
        struct LaneCarSpec {
            std::size_t spriteIdx;
            bool leftToRight;
            float speedPxPerSec;
            float phaseOffset;
            int wheelBaseY;
        };
        static constexpr std::array<LaneCarSpec, 6> kTraffic = {{
            {0, false, 58.0F,   0.0F, 333},
            {1, false, 72.0F, 360.0F, 333},
            {4, true,  62.0F,  20.0F, 353},
            {3, true,  54.0F, 210.0F, 353},
            {5, true,  68.0F, 410.0F, 353},
            {2, true,  78.0F, 590.0F, 353}
        }};

        for (const LaneCarSpec& car : kTraffic) {
            const PixelImage& carImg = cityCarSprites_[car.spriteIdx];
            if (!carImg.IsValid()) {
                continue;
            }
            const float travel = std::fmod(clockSeconds * car.speedPxPerSec + car.phaseOffset, kLoopSpan);
            const int carX = car.leftToRight
                ? (static_cast<int>(travel) - 70)
                : (kCanvasWidth + 20 - static_cast<int>(travel));
            const int carY = car.wheelBaseY - carImg.imageHeight;
            canvas.BlitImage(carX, carY, carImg);

            // Subtle headlight beam in front of each car
            const int beamX = car.leftToRight ? (carX + carImg.imageWidth) : (carX - 10);
            const int beamY = car.wheelBaseY - 7;
            canvas.FillRect(RectInt{beamX, beamY, 10, 3}, ColorRGBA{255, 244, 176, 62});
        }
    } else {
        PixelSprites::DrawTitleBackdropScene(canvas, clockSeconds);
    }

    if (dimForSubmenu) {
        // EN: Subtle dark-navy translucent scrim so submenu cards remain crisp over the animated city
        // ES: Velo azul marino translúcido sutil para mantener legibilidad sobre la ciudad animada
        canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, ColorRGBA{6, 12, 28, 118});
    }
}

void GameRenderer::RenderTitleScreen(PixelCanvas& canvas, const SupportGame& game,
                                     const PointInt mousePos,
                                     std::vector<UiHitBox>& hitBoxes) const {
    (void)mousePos;
    const MainMenuState& menuState = game.GetMainMenuState();
    const MainMenuLayout& layout = menuState.GetLayout();
    const GameLanguage lang = game.GetLanguage();
    const float clockSec = game.GetAnimationClockSeconds();

    const bool introActive = game.IsTitleIntroActive();
    const float introT = introActive ? game.GetTitleIntroElapsedSeconds() : 10.0F;
    auto easeOutCubic = [](const float rawT) noexcept -> float {
        const float clamped = std::clamp(rawT, 0.0F, 1.0F);
        const float inv = 1.0F - clamped;
        return 1.0F - (inv * inv * inv);
    };
    auto segmentProgress = [&](const float startSec, const float durationSec) noexcept -> float {
        if (!introActive) {
            return 1.0F;
        }
        return easeOutCubic((introT - startSec) / std::max(0.01F, durationSec));
    };

    // =========================================================================
    // EN: LEFT BLOCK (61.8%) — Panoramic night city, lights, clouds, logo, busts
    // ES: BLOQUE IZQUIERDO (61.8%) — Ciudad nocturna, luces, nubes, logo y bustos
    // =========================================================================
    RenderAnimatedCityBackdrop(canvas, clockSec, false);

    // EN: Phase 1 (0.00s..0.72s): Zoom out & fade out the PressAnyKey window to reveal the city
    // ES: Fase 1 (0.00s..0.72s): Zoom out y fade out de la ventana PressAnyKey para revelar la ciudad
    if (introActive && introT < 0.72F) {
        const float zoomT = easeOutCubic(introT / 0.72F);
        const float fadeOutRemain = 1.0F - zoomT;
        const std::uint8_t fadeAlpha = static_cast<std::uint8_t>(std::lround(fadeOutRemain * 255.0F));
        if (fadeAlpha > 2U) {
            const float zoomScale = 1.0F - (0.58F * zoomT);
            const int winW = std::max(8, static_cast<int>(std::lround(static_cast<float>(kCanvasWidth) * zoomScale)));
            const int winH = std::max(6, static_cast<int>(std::lround(static_cast<float>(kCanvasHeight) * zoomScale)));
            const int winX = (kCanvasWidth - winW) / 2;
            const int winY = (kCanvasHeight - winH) / 2;

            if (pressStartBgImage_.IsValid()) {
                canvas.BlitImageScaled(winX, winY, winW, winH, pressStartBgImage_, false,
                                       ColorRGBA{255, 255, 255, fadeAlpha});
            } else {
                canvas.FillRect(RectInt{winX, winY, winW, winH}, ColorRGBA{14, 16, 46, fadeAlpha});
            }
            if (cleanLogoImage_.IsValid()) {
                const int splashLogoW = std::max(8, static_cast<int>(std::lround(static_cast<float>(cleanLogoImage_.imageWidth) * zoomScale)));
                const int splashLogoH = std::max(6, static_cast<int>(std::lround(static_cast<float>(cleanLogoImage_.imageHeight) * zoomScale)));
                const int splashLogoX = winX + (winW - splashLogoW) / 2;
                const int splashLogoY = winY + static_cast<int>(std::lround(54.0F * zoomScale));
                canvas.BlitImageScaled(splashLogoX, splashLogoY, splashLogoW, splashLogoH,
                                       cleanLogoImage_, false, ColorRGBA{255, 255, 255, fadeAlpha});
            }
            // Crisp cyan-silver border framing the zooming-out window
            canvas.DrawRect(RectInt{winX, winY, winW, winH}, ColorRGBA{112, 228, 255, fadeAlpha});
        }
    }

    // EN: Top-third centered SuperSupport logo inside left 61.8% block (glides & fades in during intro)
    // ES: Logo SuperSupport centrado en el tercio superior del bloque izquierdo (aparece suave en la intro)
    const float logoProg = segmentProgress(1.05F, 0.50F);
    if (logoProg > 0.02F) {
        const int logoSlideY = static_cast<int>(std::lround((1.0F - logoProg) * -16.0F));
        const std::uint8_t logoAlpha = static_cast<std::uint8_t>(std::lround(logoProg * 255.0F));
        if (cleanLogoImage_.IsValid()) {
            const int maxLogoH = std::min(114, layout.logoZoneRect.height);
            const int logoW = (cleanLogoImage_.imageWidth * maxLogoH) / std::max(1, cleanLogoImage_.imageHeight);
            const int logoX = layout.leftStageRect.posX + (layout.leftStageRect.width - logoW) / 2;
            const int logoY = layout.logoZoneRect.posY + logoSlideY;
            canvas.BlitImageScaled(logoX, logoY, logoW, maxLogoH, cleanLogoImage_, false,
                                   ColorRGBA{255, 255, 255, logoAlpha});
        } else {
            PixelSprites::DrawSuperSupportLogo(
                canvas, layout.leftStageRect.width / 2, layout.logoZoneRect.posY + 4 + logoSlideY, clockSec);
        }
    }

    // EN: Foreground technical support agent busts rising smoothly from bottom edge
    // ES: Bustos de agentes de soporte subiendo suavemente desde el borde inferior
    const float bustsProg = segmentProgress(1.15F, 0.55F);
    if (bustsProg > 0.02F) {
        const int bustOffsetY = static_cast<int>(std::lround((1.0F - bustsProg) * 58.0F));
        const std::uint8_t bustAlpha = static_cast<std::uint8_t>(std::lround(bustsProg * 255.0F));
        if (titleAgentMaleImage_.IsValid()) {
            const int maleX = layout.leftCharacterRect.posX +
                std::max(0, (layout.leftCharacterRect.width - titleAgentMaleImage_.imageWidth) / 2);
            const int maleY = (kCanvasHeight - titleAgentMaleImage_.imageHeight) + bustOffsetY;
            canvas.BlitImageScaled(maleX, maleY,
                                   titleAgentMaleImage_.imageWidth, titleAgentMaleImage_.imageHeight,
                                   titleAgentMaleImage_, false, ColorRGBA{255, 255, 255, bustAlpha});
        }
        if (titleAgentFemaleImage_.IsValid()) {
            const int femaleX = layout.rightCharacterRect.posX +
                std::max(0, (layout.rightCharacterRect.width - titleAgentFemaleImage_.imageWidth) / 2);
            const int femaleY = (kCanvasHeight - titleAgentFemaleImage_.imageHeight) + bustOffsetY;
            canvas.BlitImageScaled(femaleX, femaleY,
                                   titleAgentFemaleImage_.imageWidth, titleAgentFemaleImage_.imageHeight,
                                   titleAgentFemaleImage_, false, ColorRGBA{255, 255, 255, bustAlpha});
        }
    }

    // =========================================================================
    // EN: RIGHT BLOCK (38.2%) — Metallic 9-slice panel sliding in & staggered buttons
    // ES: BLOQUE DERECHO (38.2%) — Panel metálico 9-slice entrando y botones escalonados
    // =========================================================================
    const float panelProg = segmentProgress(1.35F, 0.50F);
    if (panelProg <= 0.02F) {
        return;
    }
    const int panelSlideX = static_cast<int>(std::lround((1.0F - panelProg) * 260.0F));
    const RectInt animRightPanelRect{
        layout.rightPanelRect.posX + panelSlideX, layout.rightPanelRect.posY,
        layout.rightPanelRect.width, layout.rightPanelRect.height
    };
    const RectInt animFrameRect{
        layout.menuPanelFrameRect.posX + panelSlideX, layout.menuPanelFrameRect.posY,
        layout.menuPanelFrameRect.width, layout.menuPanelFrameRect.height
    };

    canvas.FillRect(animRightPanelRect, ColorRGBA{6, 12, 28, 138});
    PixelSprites::DrawMetallicBevelPanel(
        canvas, animFrameRect, ColorRGBA{10, 20, 46, 224}, false);

    // EN: Subtle horizontal metallic divider between the 61.8% buttons zone and 38.2% description box
    // ES: Divisor metálico horizontal sutil entre la zona de botones (61.8%) y la caja de descripción (38.2%)
    const int dividerY = layout.buttonsZoneRect.posY + layout.buttonsZoneRect.height + 3;
    canvas.DrawLine(animFrameRect.posX + 8, dividerY,
                    animFrameRect.posX + animFrameRect.width - 9, dividerY,
                    ColorRGBA{84, 118, 168, 180});
    canvas.DrawLine(animFrameRect.posX + 8, dividerY + 1,
                    animFrameRect.posX + animFrameRect.width - 9, dividerY + 1,
                    ColorRGBA{24, 38, 72, 220});

    // EN: Helper to draw crisp pixel-art lateral selection arrows (▶ / ◀) without font artifacts
    // ES: Auxiliar para dibujar flechas laterales nítidas en pixel art (▶ / ◀)
    auto drawPixelTriangleArrow = [&](const int originX, const int centerY, const bool pointRight,
                                      const ColorRGBA arrowColor) {
        const int dir = pointRight ? 1 : -1;
        for (int rowOffset = -3; rowOffset <= 3; ++rowOffset) {
            const int span = 3 - std::abs(rowOffset);
            for (int step = 0; step <= span; ++step) {
                canvas.PutPixel(originX + (dir * step), centerY + rowOffset, arrowColor);
            }
        }
    };

    const auto& buttons = menuState.GetButtons();
    const bool pulseArrowBright = std::fmod(clockSec, 0.8F) < 0.45F;

    for (std::size_t buttonIndex = 0U; buttonIndex < kMainMenuButtonCount; ++buttonIndex) {
        const float btnProg = segmentProgress(1.60F + static_cast<float>(buttonIndex) * 0.08F, 0.34F);
        if (btnProg <= 0.02F) {
            continue;
        }
        const int btnSlideX = panelSlideX + static_cast<int>(std::lround((1.0F - btnProg) * 140.0F));
        const RectInt& baseBtnRect = layout.buttonRects[buttonIndex];
        const RectInt btnRect{
            baseBtnRect.posX + btnSlideX, baseBtnRect.posY,
            baseBtnRect.width, baseBtnRect.height
        };
        const MainMenuButtonVisualState visualState = menuState.GetButtonVisualState(buttonIndex);
        const bool isHoverSelected = (visualState == MainMenuButtonVisualState::HoverSelected);
        const bool isPressed = (visualState == MainMenuButtonVisualState::Pressed);

        PixelSprites::DrawMetallicBevelButton(canvas, btnRect, isHoverSelected, isPressed);

        const int pressShiftY = isPressed ? 1 : 0;
        const int contentCenterY = btnRect.posY + (btnRect.height / 2) + pressShiftY;

        // EN: Left 18x18 pixel-art icon
        // ES: Icono pixel art 18x18 a la izquierda
        const std::size_t iconIdx = buttons[buttonIndex].iconIndex;
        if (iconIdx < titleMenuIcons_.size() && titleMenuIcons_[iconIdx].IsValid()) {
            const PixelImage& iconImg = titleMenuIcons_[iconIdx];
            const int iconX = btnRect.posX + 9;
            const int iconY = contentCenterY - (iconImg.imageHeight / 2);
            canvas.BlitImage(iconX, iconY, iconImg);
        }

        // EN: Crisp white button label with hard 1px dark shadow
        // ES: Etiqueta blanca nítida del botón con sombra dura de 1px
        const std::string_view labelText = PickLangText(
            lang, buttons[buttonIndex].labelSpanish, buttons[buttonIndex].labelEnglish);
        const ColorRGBA textColor = isHoverSelected
            ? ColorRGBA{235, 252, 255, 255}
            : ColorRGBA{222, 232, 248, 255};
        const int labelX = btnRect.posX + 33;
        const int labelY = contentCenterY - 3;
        DrawSnesShadowText(canvas, labelX, labelY, labelText, textColor);

        // EN: Active/selected lateral indicators (▶ ◀) in bright cyan-yellow console style
        // ES: Indicadores laterales activos (▶ ◀) en cian/amarillo estilo consola clásica
        if (isHoverSelected && !introActive) {
            const ColorRGBA arrowColor = pulseArrowBright
                ? ColorRGBA{250, 224, 72, 255}
                : ColorRGBA{94, 238, 255, 255};
            drawPixelTriangleArrow(btnRect.posX + 4, contentCenterY, true, arrowColor);
            drawPixelTriangleArrow(btnRect.posX + btnRect.width - 5, contentCenterY, false, arrowColor);
        }

        UiHitTargetKind targetKind = UiHitTargetKind::OpenNewGameMenu;
        switch (buttons[buttonIndex].buttonId) {
            case MainMenuButtonId::NewGame:
                targetKind = UiHitTargetKind::OpenNewGameMenu;
                break;
            case MainMenuButtonId::LoadGame:
                targetKind = UiHitTargetKind::OpenSaveSlots;
                break;
            case MainMenuButtonId::CreationMode:
                targetKind = UiHitTargetKind::OpenCreationMode;
                break;
            case MainMenuButtonId::Options:
                targetKind = UiHitTargetKind::OpenOptionsMenu;
                break;
            case MainMenuButtonId::Exit:
                targetKind = UiHitTargetKind::QuitGameBtn;
                break;
        }
        hitBoxes.push_back(UiHitBox{btnRect, targetKind, static_cast<int>(buttonIndex)});
    }

    // EN: Lower 38.2% dynamic description box with thin cyan-silver border
    // ES: Caja inferior (38.2%) de descripción dinámica con borde fino cian-plateado
    const float descProg = segmentProgress(1.98F, 0.40F);
    if (descProg > 0.02F) {
        const int descSlideY = static_cast<int>(std::lround((1.0F - descProg) * 26.0F));
        const RectInt& baseDescRect = layout.descriptionBoxRect;
        const RectInt descRect{
            baseDescRect.posX + panelSlideX, baseDescRect.posY + descSlideY,
            baseDescRect.width, baseDescRect.height
        };
        canvas.FillRect(descRect, ColorRGBA{7, 14, 34, 240});
        canvas.DrawRect(descRect, ColorRGBA{92, 204, 246, 220});
        canvas.DrawLine(descRect.posX + 1, descRect.posY + 1,
                        descRect.posX + descRect.width - 2, descRect.posY + 1,
                        ColorRGBA{196, 238, 255, 160});

        const std::string_view headerLabel = PickLangText(lang, "DESCRIPCIÓN", "DESCRIPTION");
        DrawSnesShadowText(canvas, descRect.posX + 8, descRect.posY + 7,
                           headerLabel, ColorRGBA{112, 234, 255, 255});
        canvas.DrawLine(descRect.posX + 8, descRect.posY + 16,
                        descRect.posX + descRect.width - 9, descRect.posY + 16,
                        ColorRGBA{56, 128, 178, 170});

        const std::string_view activeDesc = menuState.GetActiveDescription(lang);
        canvas.DrawWrappedText(descRect.posX + 8, descRect.posY + 22,
                               std::max(60, descRect.width - 16),
                               activeDesc, ColorRGBA{234, 242, 255, 255}, 3);
    }
}

void GameRenderer::RenderFreeModeSetup(PixelCanvas& canvas, const SupportGame& game,
                                       const PointInt mousePos,
                                       std::vector<UiHitBox>& hitBoxes) const {
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    const GameLanguage lang = game.GetLanguage();
    const int setupStep = game.GetFreeSetupStep();
    const FreeModeSettings& cfg = game.GetFreeSettings();
    const CharacterAppearance& app = cfg.characterAppearance;
    EnsureCustomCharacterFrames(app);

    const std::string_view headerTitle = (setupStep == 0)
        ? PickLangText(lang, "MODO LIBRE (1/2) - CREA TU PERSONAJE", "FREE MODE (1/2) - CREATE CHARACTER")
        : PickLangText(lang, "MODO LIBRE (2/2) - OPCIONES DE PARTIDA", "FREE MODE (2/2) - MATCH OPTIONS");
    const std::string_view headerSub = (setupStep == 0)
        ? PickLangText(lang, "Personaliza cada parte de tu agente antes de configurar la partida.",
                       "Customize every part of your agent before configuring match rules.")
        : PickLangText(lang, "Elige el centro de soporte y los parámetros de tu partida.",
                       "Choose your support center and match parameters.");
    DrawSnesHeaderBar(canvas, headerTitle, headerSub, mousePos, hitBoxes, UiHitTargetKind::BackToTitle, lang);

    // EN: Keep the character creator live preview facing forward in a still idle pose (no animation)
    // ES: Mantiene la vista previa del creador mirando al frente y quieto (sin animación)
    constexpr int walkDir = 0;
    constexpr int walkCol = 1;
    const PixelImage& previewSprite = customPlayerWalkFrames_[static_cast<std::size_t>(walkDir * 4 + walkCol)];

    if (setupStep == 0) {
        // EN: Step 1 - Full-screen Character Creator with large preview and spacious < [Option] > controls
        // ES: Paso 1 - Creador de Personaje en pantalla completa con vista grande y selectores < [Opción] >
        const RectInt previewCard{20, 58, 210, 246};
        canvas.FillRoundedRect(previewCard, ColorRGBA{22, 32, 56, 255});
        canvas.DrawRoundedRect(previewCard, ColorRGBA{51, 65, 85, 255});
        canvas.DrawText(34, 68, PickLangText(lang, "VISTA PREVIA EN VIVO", "LIVE PREVIEW"),
                        ColorRGBA{56, 189, 248, 255}, 1);

        const RectInt previewBox{36, 86, 178, 176};
        canvas.FillRoundedRect(previewBox, ColorRGBA{15, 23, 42, 255});
        canvas.DrawRoundedRect(previewBox, GetVerticalAccentColor(cfg.vertical));
        if (previewSprite.IsValid()) {
            // EN: Compute union bounds of the active walk direction so the visible character is centered organically without jitter
            // ES: Calcula los límites conjuntos de la dirección activa para centrar el personaje orgánicamente sin vibración
            int minX = previewSprite.imageWidth;
            int minY = previewSprite.imageHeight;
            int maxX = -1;
            int maxY = -1;
            for (int col = 0; col < 4; ++col) {
                const PixelImage& f = customPlayerWalkFrames_[static_cast<std::size_t>(walkDir * 4 + col)];
                if (!f.IsValid()) {
                    continue;
                }
                for (int py = 0; py < f.imageHeight; ++py) {
                    const std::size_t rowOff = static_cast<std::size_t>(py) * static_cast<std::size_t>(f.imageWidth);
                    for (int px = 0; px < f.imageWidth; ++px) {
                        if (f.pixelData[rowOff + static_cast<std::size_t>(px)].alpha >= 128U) {
                            minX = std::min(minX, px);
                            minY = std::min(minY, py);
                            maxX = std::max(maxX, px);
                            maxY = std::max(maxY, py);
                        }
                    }
                }
            }
            if (maxX < minX || maxY < minY) {
                minX = 0;
                minY = 0;
                maxX = previewSprite.imageWidth - 1;
                maxY = previewSprite.imageHeight - 1;
            }
            const int visH = std::max(1, maxY - minY + 1);
            const float scale = static_cast<float>(previewBox.height - 24) / static_cast<float>(visH);
            const float shapeScaleX = (app.bodyShape == 1) ? 0.94F : ((app.bodyShape == 2) ? 1.08F : 1.00F);
            const int drawW = std::max(16, static_cast<int>(std::lround(static_cast<float>(previewSprite.imageWidth) * scale * shapeScaleX)));
            const int drawH = std::max(16, static_cast<int>(std::lround(static_cast<float>(previewSprite.imageHeight) * scale)));
            const float visCenterX = 0.5F * static_cast<float>(minX + maxX + 1) * scale * shapeScaleX;
            const float visCenterY = 0.5F * static_cast<float>(minY + maxY + 1) * scale;
            const int centerX = previewBox.posX + previewBox.width / 2;
            const int drawX = centerX - static_cast<int>(std::lround(visCenterX));
            const int drawY = (previewBox.posY + previewBox.height / 2) - static_cast<int>(std::lround(visCenterY));
            const int footY = drawY + static_cast<int>(std::lround(static_cast<float>(maxY + 1) * scale));
            canvas.FillRoundedRect(RectInt{centerX - 28, footY - 4, 56, 9}, ColorRGBA{8, 12, 24, 150});
            canvas.FillRoundedRect(RectInt{centerX - 18, footY - 3, 36, 5}, ColorRGBA{4, 8, 18, 200});
            canvas.BlitImageScaled(drawX, drawY, drawW, drawH, previewSprite);
        } else {
            PixelSprites::DrawCustomCharacter(
                canvas, previewBox.posX + previewBox.width / 2, previewBox.posY + previewBox.height - 14,
                app, 3, game.GetAnimationClockSeconds());
        }

        const RectInt addHomeBtn{36, 270, 178, 24};
        canvas.FillRoundedRect(addHomeBtn, cfg.addCharacterToHome ? kGreenOnline : ColorRGBA{51, 65, 85, 255});
        canvas.DrawRoundedRect(addHomeBtn, cfg.addCharacterToHome ? ColorRGBA{134, 239, 172, 255} : kBorderGray);
        const std::string_view homeLbl = cfg.addCharacterToHome
            ? PickLangText(lang, "Mostrar en Casa: SI", "Show in Home: ON")
            : PickLangText(lang, "Mostrar en Casa: NO", "Show in Home: OFF");
        const int homeLblW = canvas.MeasureTextWidth(homeLbl, 1);
        canvas.DrawText(addHomeBtn.posX + (addHomeBtn.width - homeLblW) / 2, addHomeBtn.posY + 8,
                        homeLbl, ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{addHomeBtn, UiHitTargetKind::FreeToggleAddToHome, 0});

        const RectInt partsCard{244, 58, 376, 246};
        canvas.FillRoundedRect(partsCard, ColorRGBA{22, 32, 56, 255});
        canvas.DrawRoundedRect(partsCard, ColorRGBA{51, 65, 85, 255});
        canvas.DrawText(258, 68, PickLangText(lang, "PERSONALIZAR PARTES", "CUSTOMIZE PARTS"),
                        ColorRGBA{250, 204, 21, 255}, 1);

        static constexpr std::array<std::string_view, 3> kGenderEs = {"Masc", "Fem", "Neut"};
        static constexpr std::array<std::string_view, 3> kGenderEn = {"Male", "Fem", "Neut"};
        static constexpr std::array<std::string_view, 3> kShapeEs = {"Normal", "Atlet", "Robust"};
        static constexpr std::array<std::string_view, 3> kShapeEn = {"Normal", "Athlet", "Sturdy"};
        static constexpr std::array<std::string_view, 5> kEyeEs = {"Cafe", "Azul", "Verde", "Miel", "Gris"};
        static constexpr std::array<std::string_view, 5> kEyeEn = {"Brown", "Blue", "Green", "Hazel", "Gray"};
        static constexpr std::array<std::string_view, 5> kHairEs = {"Corto", "Puntas", "Rulos", "Cola", "Rapado"};
        static constexpr std::array<std::string_view, 5> kHairEn = {"Short", "Spiky", "Curly", "Pony", "Bald"};
        static constexpr std::array<std::string_view, 4> kOutfitEs = {"Traje", "Hoodie", "Blazer", "Chalec"};
        static constexpr std::array<std::string_view, 4> kOutfitEn = {"Suit", "Hoodie", "Blazer", "Vest"};

        static constexpr std::array<ColorRGBA, 5> kSkinSwatch = {{
            {252, 222, 198, 255}, {242, 196, 158, 255}, {214, 156, 112, 255}, {176, 116, 76, 255}, {118, 72, 46, 255}
        }};
        static constexpr std::array<ColorRGBA, 5> kEyeSwatch = {{
            {48, 30, 20, 255}, {44, 134, 214, 255}, {46, 156, 94, 255}, {146, 102, 42, 255}, {112, 126, 144, 255}
        }};
        static constexpr std::array<ColorRGBA, 6> kHairSwatch = {{
            {28, 30, 38, 255}, {102, 58, 34, 255}, {234, 186, 76, 255}, {194, 72, 44, 255}, {44, 134, 214, 255}, {228, 232, 240, 255}
        }};
        static constexpr std::array<ColorRGBA, 6> kOutfitSwatch = {{
            {44, 118, 196, 255}, {204, 58, 66, 255}, {46, 156, 94, 255}, {128, 78, 196, 255}, {230, 126, 34, 255}, {96, 108, 124, 255}
        }};
        static constexpr std::array<ColorRGBA, 5> kPantsSwatch = {{
            {46, 78, 132, 255}, {30, 34, 42, 255}, {196, 174, 136, 255}, {32, 52, 92, 255}, {92, 98, 112, 255}
        }};

        auto drawPartRow = [&](const int colIdx, const int rowIdx, const std::string_view partTitle,
                               const std::string& valLabel, const UiHitTargetKind target,
                               const bool hasSwatch, const ColorRGBA swatchCol) {
            const int bx = 258 + colIdx * 178;
            const int by = 86 + rowIdx * 42;
            const int bw = 170;
            canvas.DrawText(bx + 2, by, partTitle, ColorRGBA{148, 163, 184, 255}, 1);

            const int ctrlY = by + 11;
            constexpr int kArrowW = 22;
            constexpr int kCtrlH = 24;
            const RectInt leftArrow{bx, ctrlY, kArrowW, kCtrlH};
            const RectInt centerBox{bx + kArrowW + 2, ctrlY, bw - kArrowW * 2 - 4, kCtrlH};
            const RectInt rightArrow{bx + bw - kArrowW, ctrlY, kArrowW, kCtrlH};

            auto drawArrowBtn = [&](const RectInt& rect, const std::string_view glyph, const int delta) {
                const bool hov = rect.Contains(mousePos.posX, mousePos.posY);
                canvas.FillRoundedRect(rect, hov ? kActiveBlue : ColorRGBA{28, 42, 72, 255});
                canvas.DrawRoundedRect(rect, hov ? ColorRGBA{125, 211, 252, 255} : ColorRGBA{71, 85, 105, 255});
                canvas.DrawText(rect.posX + 8, rect.posY + 8, glyph, ColorRGBA{248, 250, 252, 255}, 1);
                hitBoxes.push_back(UiHitBox{rect, target, delta});
            };

            drawArrowBtn(leftArrow, "<", -1);
            const bool cHov = centerBox.Contains(mousePos.posX, mousePos.posY);
            canvas.FillRoundedRect(centerBox, cHov ? kNavyLight : ColorRGBA{15, 23, 42, 255});
            canvas.DrawRoundedRect(centerBox, ColorRGBA{71, 85, 105, 255});
            if (hasSwatch) {
                const RectInt swatchRect{centerBox.posX + 8, centerBox.posY + 6, 12, 12};
                canvas.FillRect(swatchRect, swatchCol);
                canvas.DrawRect(swatchRect, ColorRGBA{226, 232, 240, 220});
                canvas.DrawText(centerBox.posX + 26, centerBox.posY + 8, valLabel, ColorRGBA{248, 250, 252, 255}, 1);
            } else {
                const int textW = canvas.MeasureTextWidth(valLabel, 1);
                const int textX = centerBox.posX + std::max(4, (centerBox.width - textW) / 2);
                canvas.DrawText(textX, centerBox.posY + 8, valLabel, ColorRGBA{248, 250, 252, 255}, 1);
            }
            hitBoxes.push_back(UiHitBox{centerBox, target, 1});
            drawArrowBtn(rightArrow, ">", 1);
        };

        const ColorRGBA noSwatch{0, 0, 0, 0};
        drawPartRow(0, 0, PickLangText(lang, "Nombre", "Name"), cfg.agentName,
                    UiHitTargetKind::FreeCycleName, false, noSwatch);
        drawPartRow(1, 0, PickLangText(lang, "Genero", "Gender"),
                    std::string((lang == GameLanguage::English ? kGenderEn : kGenderEs)[static_cast<std::size_t>(app.gender % 3)]),
                    UiHitTargetKind::FreeCycleGender, false, noSwatch);
        drawPartRow(0, 1, PickLangText(lang, "Complexion", "Body"),
                    std::string((lang == GameLanguage::English ? kShapeEn : kShapeEs)[static_cast<std::size_t>(app.bodyShape % 3)]),
                    UiHitTargetKind::FreeCycleBodyShape, false, noSwatch);
        drawPartRow(1, 1, PickLangText(lang, "Tono de Piel", "Skin Tone"),
                    "#" + std::to_string(app.skinTone + 1),
                    UiHitTargetKind::FreeCycleSkinTone, true,
                    kSkinSwatch[static_cast<std::size_t>(std::clamp(app.skinTone, 0, 4))]);
        drawPartRow(0, 2, PickLangText(lang, "Color de Ojos", "Eye Color"),
                    std::string((lang == GameLanguage::English ? kEyeEn : kEyeEs)[static_cast<std::size_t>(std::clamp(app.eyeColor, 0, 4))]),
                    UiHitTargetKind::FreeCycleEyeColor, true,
                    kEyeSwatch[static_cast<std::size_t>(std::clamp(app.eyeColor, 0, 4))]);
        drawPartRow(1, 2, PickLangText(lang, "Estilo de Pelo", "Hair Style"),
                    std::string((lang == GameLanguage::English ? kHairEn : kHairEs)[static_cast<std::size_t>(app.hairStyle % 5)]),
                    UiHitTargetKind::FreeCycleHairStyle, false, noSwatch);
        drawPartRow(0, 3, PickLangText(lang, "Color de Pelo", "Hair Color"),
                    "#" + std::to_string(app.hairColor + 1),
                    UiHitTargetKind::FreeCycleHairColor, true,
                    kHairSwatch[static_cast<std::size_t>(std::clamp(app.hairColor, 0, 5))]);
        drawPartRow(1, 3, PickLangText(lang, "Vestimenta", "Outfit"),
                    std::string((lang == GameLanguage::English ? kOutfitEn : kOutfitEs)[static_cast<std::size_t>(app.outfitStyle % 4)]),
                    UiHitTargetKind::FreeCycleOutfitStyle, false, noSwatch);
        drawPartRow(0, 4, PickLangText(lang, "Color Prenda", "Top Color"),
                    "#" + std::to_string(app.outfitColor + 1),
                    UiHitTargetKind::FreeCycleOutfitColor, true,
                    kOutfitSwatch[static_cast<std::size_t>(std::clamp(app.outfitColor, 0, 5))]);
        drawPartRow(1, 4, PickLangText(lang, "Pantalon", "Pants"),
                    "#" + std::to_string(app.pantsColor + 1),
                    UiHitTargetKind::FreeCyclePantsColor, true,
                    kPantsSwatch[static_cast<std::size_t>(std::clamp(app.pantsColor, 0, 4))]);

        const RectInt nextBtn{180, 314, 280, 32};
        canvas.FillRoundedRect(nextBtn, nextBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kActiveBlue);
        canvas.DrawRoundedRect(nextBtn, ColorRGBA{255, 255, 255, 255});
        const std::string_view nextTxt = PickLangText(lang, "SIGUIENTE: OPCIONES >", "NEXT: MATCH OPTIONS >");
        const int nextTxtW = canvas.MeasureTextWidth(nextTxt, 1);
        canvas.DrawText(nextBtn.posX + (nextBtn.width - nextTxtW) / 2, nextBtn.posY + 12,
                        nextTxt, ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{nextBtn, UiHitTargetKind::FreeSetupNextStep, 0});
        return;
    }

    // EN: Step 2 - Support Center & Modifiable Match Options
    // ES: Paso 2 - Centro de Soporte y Opciones Modificables de Partida
    const RectInt leftCard{20, 58, 290, 246};
    canvas.FillRoundedRect(leftCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(leftCard, ColorRGBA{51, 65, 85, 255});
    canvas.DrawText(32, 68, PickLangText(lang, "1. AGENTE Y CENTRO DE SOPORTE", "1. AGENT & SUPPORT CENTER"),
                    ColorRGBA{56, 189, 248, 255}, 1);

    const RectInt miniBox{32, 88, 60, 74};
    canvas.FillRoundedRect(miniBox, ColorRGBA{15, 23, 42, 255});
    canvas.DrawRoundedRect(miniBox, GetVerticalAccentColor(cfg.vertical));
    if (previewSprite.IsValid()) {
        const int drawH = miniBox.height - 8;
        const int drawW = std::max(12, (drawH * previewSprite.imageWidth) / std::max(1, previewSprite.imageHeight));
        canvas.BlitImageScaled(miniBox.posX + (miniBox.width - drawW) / 2,
                               miniBox.posY + miniBox.height - drawH - 3,
                               drawW, drawH, previewSprite);
    }
    canvas.DrawText(104, 98, std::string(PickLangText(lang, "Agente: ", "Agent: ")) + cfg.agentName,
                    ColorRGBA{248, 250, 252, 255}, 1);
    canvas.DrawText(104, 118,
                    cfg.addCharacterToHome
                        ? PickLangText(lang, "En habitacion: SI", "In room: YES")
                        : PickLangText(lang, "En habitacion: NO", "In room: NO"),
                    ColorRGBA{148, 163, 184, 255}, 1);

    canvas.DrawText(32, 178, PickLangText(lang, "Centro de Soporte:", "Support Center:"),
                    ColorRGBA{148, 163, 184, 255}, 1);
    constexpr std::array<ServiceVertical, 4> kVerticals = {
        ServiceVertical::DeliveryCare, ServiceVertical::AmbulanceEms,
        ServiceVertical::Emergency911, ServiceVertical::RideHailingBolt
    };
    for (std::size_t idx = 0; idx < kVerticals.size(); ++idx) {
        const ServiceVertical vert = kVerticals[idx];
        const int col = static_cast<int>(idx % 2);
        const int row = static_cast<int>(idx / 2);
        const RectInt vBtn{32 + col * 134, 196 + row * 38, 128, 30};
        const bool selected = (cfg.vertical == vert);
        const ColorRGBA accent = GetVerticalAccentColor(vert);
        canvas.FillRoundedRect(vBtn, selected ? accent : ColorRGBA{15, 23, 42, 255});
        canvas.DrawRoundedRect(vBtn, selected ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{51, 65, 85, 255});
        const PixelImage& btnLogo20 = GetCompanyLogo20(vert);
        if (btnLogo20.IsValid()) {
            canvas.BlitImage(vBtn.posX + 5, vBtn.posY + 5, btnLogo20);
        }
        canvas.DrawText(vBtn.posX + 29, vBtn.posY + 11, GetVerticalTitle(vert),
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{vBtn, UiHitTargetKind::FreeSelectVertical, static_cast<int>(vert)});
    }

    const RectInt rightCard{324, 58, 296, 246};
    canvas.FillRoundedRect(rightCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(rightCard, ColorRGBA{51, 65, 85, 255});
    canvas.DrawText(336, 68, PickLangText(lang, "2. OPCIONES MODIFICABLES", "2. MATCH SETTINGS"),
                    ColorRGBA{250, 204, 21, 255}, 1);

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

    const std::string demandVal = (cfg.demandMode == 4)
        ? std::string(PickLangText(lang, "DINÁMICA", "DYNAMIC"))
        : std::string(GetDemandLabel(static_cast<DemandLevel>(cfg.demandMode)));
    drawOptionRow(88, std::string(PickLangText(lang, "Demanda:", "Demand:")), demandVal,
                  UiHitTargetKind::FreeCycleDemand);
    drawOptionRow(124, std::string(PickLangText(lang, "Máx. Chats Simultáneos:", "Max Concurrent Chats:")),
                  std::to_string(cfg.maxConcurrentChats), UiHitTargetKind::FreeCycleMaxChats);
    drawOptionRow(160, std::string(PickLangText(lang, "Duración por Día:", "Shift Duration:")),
                  std::to_string(cfg.shiftMinutes) + " min", UiHitTargetKind::FreeCycleShiftMinutes);
    drawOptionRow(196, std::string(PickLangText(lang, "Temporizador SLA Chat:", "Chat SLA Timer:")),
                  std::to_string(cfg.ticketSlaMinutes) + " min", UiHitTargetKind::FreeCycleSlaMinutes);
    drawOptionRow(232, std::string(PickLangText(lang, "Días de Trabajo:", "Work Days:")),
                  std::to_string(cfg.workDays) + std::string(PickLangText(lang, " días", " days")),
                  UiHitTargetKind::FreeCycleWorkDays);

    const RectInt backBtn{90, 314, 210, 32};
    canvas.FillRoundedRect(backBtn, backBtn.Contains(mousePos.posX, mousePos.posY) ? kNavyLight : ColorRGBA{51, 65, 85, 255});
    canvas.DrawRoundedRect(backBtn, ColorRGBA{148, 163, 184, 255});
    const std::string_view backTxt = PickLangText(lang, "< VOLVER AL PERSONAJE", "< BACK TO CHARACTER");
    const int backTxtW = canvas.MeasureTextWidth(backTxt, 1);
    canvas.DrawText(backBtn.posX + (backBtn.width - backTxtW) / 2, backBtn.posY + 12,
                    backTxt, ColorRGBA{248, 250, 252, 255}, 1);
    hitBoxes.push_back(UiHitBox{backBtn, UiHitTargetKind::FreeSetupPrevStep, 0});

    const RectInt startBtn{320, 314, 230, 32};
    canvas.FillRoundedRect(startBtn, startBtn.Contains(mousePos.posX, mousePos.posY) ? kGreenOnline : kActiveBlue);
    canvas.DrawRoundedRect(startBtn, ColorRGBA{255, 255, 255, 255});
    const std::string_view startTxt = PickLangText(lang, "COMENZAR PARTIDA", "START MATCH");
    const int startTxtW = canvas.MeasureTextWidth(startTxt, 1);
    canvas.DrawText(startBtn.posX + (startBtn.width - startTxtW) / 2, startBtn.posY + 12,
                    startTxt, ColorRGBA{255, 255, 255, 255}, 1);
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

    const GameLanguage lang = game.GetLanguage();
    DrawSnesHeaderBar(
        canvas,
        PickLangText(lang, "MODO HISTORIA - ELIGE TU PERSONAJE", "STORY MODE - CHOOSE YOUR CHARACTER"),
        PickLangText(lang, "Cada protagonista tiene su propia historia y motivación para trabajar.",
                     "Each protagonist has their own backstory and motivation to work."),
        mousePos, hitBoxes, UiHitTargetKind::BackToTitle, lang);

    struct StoryCharCard {
        StoryCharacter character;
        ServiceVertical vertical;
        std::string_view name;
        std::string_view roleTag;
        std::string_view startingMoneyLabel;
        std::string_view spanishMotivation;
        std::string_view englishMotivation;
    };

    constexpr std::array<StoryCharCard, 3> kCharacters = {{
        {StoryCharacter::Laura, ServiceVertical::AmbulanceEms, "LAURA", "HealthHere", "$200",
         "Ex-enfermera de guardia. Busca estabilidad sin perder su vocación por salvar vidas.",
         "Former ER nurse. Seeks stability without losing her calling to save lives."},
        {StoryCharacter::Kevin, ServiceVertical::DeliveryCare, "KEVIN", "FoodNow", "$150",
         "Estudiante de sistemas. Trabaja turnos largos para pagar su carrera y ayudar en casa.",
         "CS student. Works long shifts to pay tuition and support his family at home."},
        {StoryCharacter::Sergi, ServiceVertical::Emergency911, "SERGI", "GuardNow", "$1000",
         "Veterano de seguridad privada. Conoce cada avenida y mantiene la calma bajo presión.",
         "Private security veteran. Knows every avenue and stays calm under pressure."}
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
                               PickLangText(lang, ch.spanishMotivation, ch.englishMotivation),
                               ColorRGBA{203, 213, 225, 255}, 2);

        const RectInt selectBtn{cardRect.posX + 16, cardRect.posY + cardHeight - 32, cardWidth - 32, 22};
        canvas.FillRoundedRect(selectBtn, isHovered ? accent : kActiveBlue);
        canvas.DrawText(selectBtn.posX + 46, selectBtn.posY + 7,
                        PickLangText(lang, "ELEGIR", "SELECT"),
                        ColorRGBA{255, 255, 255, 255}, 1);

        hitBoxes.push_back(UiHitBox{cardRect, UiHitTargetKind::StorySelectCharacter,
                                    static_cast<int>(ch.character)});
    }
}

void GameRenderer::RenderVisualDialogue(PixelCanvas& canvas, const SupportGame& game,
                                        const PointInt mousePos,
                                        std::vector<UiHitBox>& hitBoxes) const {
    const GameLanguage lang = game.GetLanguage();
    const DialogueEngine& engine = game.GetDialogueEngine();
    const DialogueNode* node = engine.GetCurrentNode();
    const float animClock = game.GetAnimationClockSeconds();

    // EN: Cyber-matrix emerald wireframe backdrop matching the scene presentation layout
    // ES: Fondo cyber-matrix verde esmeralda con retícula siguiendo el diseño de presentación
    canvas.Clear(ColorRGBA{5, 11, 7, 255});
    const int scrollShift = static_cast<int>(animClock * 22.0F);
    for (int colX = 8; colX < kCanvasWidth; colX += 18) {
        const int streakY = (colX * 37 + scrollShift * ((colX % 3) + 1)) % kCanvasHeight;
        canvas.DrawLine(colX, 0, colX, kCanvasHeight - 1, ColorRGBA{12, 42, 24, 255});
        canvas.DrawLine(colX, streakY, colX, std::min(kCanvasHeight - 1, streakY + 28),
                        ColorRGBA{44, 178, 94, 180});
        canvas.PutPixel(colX, std::min(kCanvasHeight - 1, streakY + 28), ColorRGBA{148, 250, 184, 220});
    }
    // Side tech-mesh diagonal wings
    for (int meshX = 0; meshX < 180; meshX += 16) {
        canvas.DrawLine(meshX, 160, meshX + 36, 224, ColorRGBA{22, 92, 50, 200});
        canvas.DrawLine(kCanvasWidth - 1 - meshX, 160, kCanvasWidth - 37 - meshX, 224,
                        ColorRGBA{22, 92, 50, 200});
    }
    canvas.DrawLine(0, 160, kCanvasWidth - 1, 160, ColorRGBA{38, 148, 82, 160});
    canvas.DrawLine(0, 222, kCanvasWidth - 1, 222, ColorRGBA{38, 148, 82, 160});

    // EN: Helper to draw brushed silver-metallic beveled frame (for stage window and dialogue box)
    // ES: Helper para dibujar marco metálico biselado plateado (para ventana de escena y caja de diálogo)
    auto drawMetallicBevelFrame = [&](const RectInt frameRect, const ColorRGBA innerFill) {
        canvas.FillRoundedRect(frameRect, ColorRGBA{26, 30, 34, 255});
        const RectInt rim{frameRect.posX + 1, frameRect.posY + 1, frameRect.width - 2, frameRect.height - 2};
        canvas.FillRoundedRect(rim, ColorRGBA{164, 170, 176, 255});
        canvas.DrawRoundedRect(rim, ColorRGBA{226, 232, 238, 255});
        canvas.FillRect(RectInt{rim.posX + 2, rim.posY + rim.height - 2, rim.width - 4, 2},
                        ColorRGBA{102, 108, 114, 255});
        canvas.FillRect(RectInt{rim.posX + rim.width - 2, rim.posY + 2, 2, rim.height - 4},
                        ColorRGBA{102, 108, 114, 255});
        const RectInt inner{frameRect.posX + 5, frameRect.posY + 5, frameRect.width - 10, frameRect.height - 10};
        canvas.FillRoundedRect(inner, innerFill);
        canvas.DrawRoundedRect(inner, ColorRGBA{62, 68, 74, 255});
    };

    // EN: Compact top bar with scene progress and Skip Entire Scene button
    // ES: Barra superior compacta con progreso de escena y botón Saltar
    const RectInt topBar{8, 4, kCanvasWidth - 16, 26};
    canvas.FillRoundedRect(topBar, ColorRGBA{10, 26, 16, 230});
    canvas.DrawRoundedRect(topBar, ColorRGBA{44, 152, 84, 255});
    const std::string progressText =
        std::string(PickLangText(lang, "HISTORIA  •  Escena ", "STORY  •  Scene ")) +
        std::to_string(engine.GetCurrentNodeNumber()) + "/" +
        std::to_string(engine.GetTotalNodes());
    DrawSnesShadowText(canvas, topBar.posX + 12, topBar.posY + 9, progressText, ColorRGBA{148, 250, 184, 255});

    const RectInt skipAllBtn{topBar.posX + topBar.width - 98, topBar.posY + 3, 90, 20};
    const bool skipHover = skipAllBtn.Contains(mousePos.posX, mousePos.posY);
    DrawSnesTintedPanel(canvas, skipAllBtn, skipHover ? kRedDanger : ColorRGBA{24, 92, 52, 255}, skipHover);
    const std::string_view skipAllLabel = PickLangText(lang, "SALTAR >>", "SKIP >>");
    const int skipAllW = canvas.MeasureTextWidth(skipAllLabel, 1);
    DrawSnesShadowText(canvas, skipAllBtn.posX + (skipAllBtn.width - skipAllW) / 2, skipAllBtn.posY + 6,
                       skipAllLabel, ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{skipAllBtn, UiHitTargetKind::DialogueSkipAllBtn, 0});

    if (node == nullptr) {
        return;
    }

    // EN: Centered top Picture-in-Picture scene viewport with brushed metallic frame
    // ES: Ventana central superior de escena con marco metálico plateado
    const RectInt stageFrame{180, 36, 280, 178};
    drawMetallicBevelFrame(stageFrame, ColorRGBA{222, 224, 228, 255});
    const RectInt innerStage{stageFrame.posX + 6, stageFrame.posY + 6,
                             stageFrame.width - 12, stageFrame.height - 12};
    canvas.SetClipRect(innerStage);
    for (int wallY = innerStage.posY + 28; wallY < innerStage.posY + innerStage.height; wallY += 28) {
        canvas.DrawLine(innerStage.posX, wallY, innerStage.posX + innerStage.width, wallY,
                        ColorRGBA{196, 198, 204, 255});
    }

    // EN: Resolve real character sprite for the active speaker (no procedural portrait heads)
    // ES: Resolver el sprite real del personaje que habla (sin cabezas procedurales)
    const PixelImage* speakerSprite = nullptr;
    if (node->spriteId == "player") {
        speakerSprite = &playerIdleFrames_[0];
    } else if (node->spriteId == "laura") {
        speakerSprite = &lauraImage_;
    } else if (node->spriteId == "kevin") {
        speakerSprite = &kevinImage_;
    } else if (node->spriteId == "sergi") {
        speakerSprite = &sergiImage_;
    } else if (node->spriteId == "mirtha") {
        speakerSprite = &mirthaImage_;
    } else if (node->spriteId == "zcorp") {
        speakerSprite = &zCorpLogo48_;
    } else if (node->spriteId != "none") {
        if (node->isPlayerSpeaking) {
            speakerSprite = &playerIdleFrames_[0];
        } else if (node->speakerName.find("Mirtha") != std::string::npos ||
                   node->speakerName.find("mirtha") != std::string::npos ||
                   node->speakerName.find("Romanoff") != std::string::npos) {
            speakerSprite = &mirthaImage_;
        } else if (node->speakerName.find("Laura") != std::string::npos ||
                   node->speakerName.find("laura") != std::string::npos) {
            speakerSprite = &lauraImage_;
        } else if (node->speakerName.find("Kevin") != std::string::npos ||
                   node->speakerName.find("kevin") != std::string::npos) {
            speakerSprite = &kevinImage_;
        } else if (node->speakerName.find("Sergi") != std::string::npos ||
                   node->speakerName.find("sergi") != std::string::npos) {
            speakerSprite = &sergiImage_;
        } else {
            const int leaderIdx = game.GetAssignedTeamLeader().leaderIndex;
            speakerSprite = (leaderIdx == 1) ? &kevinImage_
                          : ((leaderIdx == 2) ? &sergiImage_ : &lauraImage_);
        }
    }

    if (speakerSprite != nullptr && speakerSprite->IsValid()) {
        int animOffX = 0;
        int animOffY = 0;
        int sizeDelta = 0;
        switch (node->animKind) {
            case DialogueAnimKind::IdleBob:
                animOffY = static_cast<int>(std::round(std::sin(animClock * 3.0F) * 3.0F));
                break;
            case DialogueAnimKind::Bounce:
                animOffY = -static_cast<int>(std::round(std::abs(std::sin(animClock * 5.2F)) * 7.0F));
                break;
            case DialogueAnimKind::Shake:
                animOffX = static_cast<int>(std::round(std::sin(animClock * 30.0F) * 3.0F));
                break;
            case DialogueAnimKind::Pulse:
                sizeDelta = static_cast<int>(std::round(std::sin(animClock * 4.5F) * 3.0F));
                break;
            case DialogueAnimKind::SlideIn:
            case DialogueAnimKind::None:
            default:
                break;
        }

        // EN: Apply node entrance transition (FadeIn, Flash, SlideLeft, SlideRight, ZoomPop)
        // ES: Aplica la transición de entrada del nodo (FadeIn, Flash, SlideLeft, SlideRight, ZoomPop)
        const float nodeElapsed = engine.GetNodeElapsedSeconds();
        constexpr float kAppearDuration = 0.42F;
        const float rawT = std::clamp(nodeElapsed / kAppearDuration, 0.0F, 1.0F);
        const float smoothT = rawT * rawT * (3.0F - 2.0F * rawT);
        std::uint8_t spriteAlpha = 255U;
        std::uint8_t flashOverlayAlpha = 0U;
        float zoomScale = 1.0F;

        switch (node->appearKind) {
            case DialogueAppearKind::FadeIn:
                spriteAlpha = static_cast<std::uint8_t>(std::round(smoothT * 255.0F));
                break;
            case DialogueAppearKind::Flash: {
                const float flashT = std::clamp(nodeElapsed / 0.35F, 0.0F, 1.0F);
                flashOverlayAlpha = static_cast<std::uint8_t>(std::round((1.0F - flashT) * 215.0F));
                break;
            }
            case DialogueAppearKind::SlideLeft:
                animOffX -= static_cast<int>(std::round((1.0F - smoothT) * 80.0F));
                spriteAlpha = static_cast<std::uint8_t>(std::round(80.0F + smoothT * 175.0F));
                break;
            case DialogueAppearKind::SlideRight:
                animOffX += static_cast<int>(std::round((1.0F - smoothT) * 80.0F));
                spriteAlpha = static_cast<std::uint8_t>(std::round(80.0F + smoothT * 175.0F));
                break;
            case DialogueAppearKind::ZoomPop:
                zoomScale = 0.60F + 0.40F * smoothT;
                spriteAlpha = static_cast<std::uint8_t>(std::round(smoothT * 255.0F));
                break;
            case DialogueAppearKind::Instant:
            default:
                break;
        }

        const int maxBoxH = innerStage.height - 4;
        const float aspect = static_cast<float>(speakerSprite->imageWidth) /
                             static_cast<float>(std::max(1, speakerSprite->imageHeight));
        const int drawH = std::max(32, static_cast<int>(std::round(static_cast<float>(maxBoxH + sizeDelta * 2) * zoomScale)));
        const int drawW = std::max(32, static_cast<int>(std::round(static_cast<float>(drawH) * aspect)));
        const int drawX = innerStage.posX + (innerStage.width - drawW) / 2 + animOffX;
        const int drawY = innerStage.posY + innerStage.height - drawH + animOffY;
        canvas.BlitImageScaled(drawX, drawY, drawW, drawH, *speakerSprite, false,
                               ColorRGBA{255, 255, 255, spriteAlpha});
        if (flashOverlayAlpha > 0U) {
            canvas.FillRect(innerStage, ColorRGBA{255, 255, 255, flashOverlayAlpha});
        }
    }
    canvas.ResetClipRect();

    // EN: Wide bottom metallic-framed dialogue box matching the reference layout
    // ES: Caja inferior ancha de diálogo con marco metálico siguiendo el diseño de referencia
    const RectInt dialogBox{28, 224, kCanvasWidth - 56, 124};
    drawMetallicBevelFrame(dialogBox, ColorRGBA{186, 190, 194, 252});

    // Speaker tag at top-left of dialogue box
    const std::string speakerBanner = node->speakerName + "  •  " +
        std::string(PickLangText(lang, node->roleEs, node->roleEn));
    const int nameW = std::max(120, canvas.MeasureTextWidth(speakerBanner, 1) + 20);
    const RectInt namePlate{dialogBox.posX + 14, dialogBox.posY - 10, std::min(dialogBox.width - 28, nameW), 18};
    canvas.FillRoundedRect(namePlate, ColorRGBA{24, 34, 28, 245});
    canvas.DrawRoundedRect(namePlate, ColorRGBA{190, 196, 202, 255});
    DrawSnesShadowText(canvas, namePlate.posX + 10, namePlate.posY + 5, speakerBanner,
                       ColorRGBA{168, 250, 198, 255});

    const bool lineComplete = engine.IsCurrentLineFullyRevealed(lang);
    const bool hasChoices = !node->choices.empty();

    // Revealed typewriter text in crisp dark ink on brushed silver-gray surface
    const std::string revealedText = engine.GetRevealedText(lang);
    canvas.DrawWrappedText(dialogBox.posX + 24, dialogBox.posY + 18,
                           dialogBox.width - 48, revealedText,
                           ColorRGBA{18, 20, 24, 255}, 4);

    if (hasChoices && lineComplete) {
        const int choiceCount = static_cast<int>(node->choices.size());
        const int btnGap = 6;
        const int totalBtnW = dialogBox.width - 36;
        const int btnW = (totalBtnW - (choiceCount - 1) * btnGap) / std::max(1, choiceCount);
        const int btnY = dialogBox.posY + dialogBox.height - 32;
        for (int idx = 0; idx < choiceCount; ++idx) {
            const auto& opt = node->choices[static_cast<std::size_t>(idx)];
            const RectInt choiceRect{dialogBox.posX + 18 + idx * (btnW + btnGap), btnY, btnW, 22};
            const bool cHover = choiceRect.Contains(mousePos.posX, mousePos.posY);
            canvas.FillRoundedRect(choiceRect, cHover ? ColorRGBA{38, 138, 82, 255} : ColorRGBA{34, 42, 48, 245});
            canvas.DrawRoundedRect(choiceRect, cHover ? ColorRGBA{148, 250, 184, 255} : ColorRGBA{214, 220, 226, 255});
            std::string choiceLabel = std::to_string(idx + 1) + ". " +
                std::string(PickLangText(lang, opt.textEs, opt.textEn));
            if (opt.moneyReward > 0) {
                choiceLabel += " (+$" + std::to_string(opt.moneyReward) + ")";
            }
            const std::size_t maxChars = static_cast<std::size_t>(std::max(10, (btnW - 12) / 6));
            canvas.DrawText(choiceRect.posX + 6, choiceRect.posY + 7,
                            TruncateLabel(choiceLabel, maxChars),
                            ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{choiceRect, UiHitTargetKind::DialogueSelectChoice, idx});
        }
    } else {
        const RectInt nextBtn{dialogBox.posX + dialogBox.width - 134,
                              dialogBox.posY + dialogBox.height - 28, 118, 19};
        const bool nextHover = nextBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(nextBtn, nextHover ? ColorRGBA{38, 138, 82, 255} : ColorRGBA{34, 42, 48, 245});
        canvas.DrawRoundedRect(nextBtn, ColorRGBA{214, 220, 226, 255});
        const std::string_view nextLabel = !lineComplete
            ? PickLangText(lang, "Completar [Esp]", "Finish [Space]")
            : (node->nextNodeIndex < 0
                   ? PickLangText(lang, "Finalizar [Ent]", "Finish [Ent]")
                   : PickLangText(lang, "Siguiente >", "Next >"));
        const int nextW = canvas.MeasureTextWidth(nextLabel, 1);
        canvas.DrawText(nextBtn.posX + (nextBtn.width - nextW) / 2, nextBtn.posY + 6,
                        nextLabel, ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{dialogBox, UiHitTargetKind::DialogueAdvanceBtn, 0});
    }
}

void GameRenderer::RenderCityMap(PixelCanvas& canvas, const SupportGame& game,
                                 const PointInt mousePos,
                                 std::vector<UiHitBox>& hitBoxes) const {
    const GameLanguage lang = game.GetLanguage();
    constexpr ColorRGBA kSnesVoidBase{15, 23, 42, 255};
    canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, kSnesVoidBase);

    // EN: Top header bar with title and quick instruction
    // ES: Barra superior con título e instrucción rápida
    const RectInt headerBar{14, 8, kCanvasWidth - 28, 22};
    DrawSnesGlobePanel(canvas, headerBar, false);
    const std::string_view mapHeaderText = PickLangText(
        lang,
        "MAPA DE LA CIUDAD - HAZ CLIC EN UN EDIFICIO PARA IR",
        "CITY MAP - CLICK A HIGHLIGHTED BUILDING TO GO");
    DrawSnesShadowText(canvas, headerBar.posX + 10, headerBar.posY + 7,
                       mapHeaderText, ColorRGBA{255, 255, 255, 255});

    const std::string moneyText = "$" + std::to_string(game.GetPlayerMoney());
    const int moneyW = canvas.MeasureTextWidth(moneyText, 1);
    DrawSnesShadowText(canvas, headerBar.posX + headerBar.width - moneyW - 10, headerBar.posY + 7,
                       moneyText, kYellowWidget);

    // EN: Frame around the GPU-rendered city map viewport
    // ES: Marco alrededor del viewport del mapa renderizado en GPU
    const RectInt mapRect = game.GetCityMapRect();
    const RectInt mapFrame{mapRect.posX - 3, mapRect.posY - 3, mapRect.width + 6, mapRect.height + 6};
    DrawSnesGlobePanel(canvas, mapFrame, false);
    canvas.FillRect(mapRect, ColorRGBA{12, 18, 34, 255});

    // EN: Right-side destination inspector and quick-travel controls
    // ES: Panel derecho de información del destino y controles de viaje rápido
    const RectInt sidePanel{mapRect.posX + mapRect.width + 12, mapRect.posY - 3,
                            kCanvasWidth - (mapRect.posX + mapRect.width + 26), mapRect.height + 6};
    DrawSnesGlobePanel(canvas, sidePanel, false);

    const int sideX = sidePanel.posX + 8;
    const int sideW = sidePanel.width - 16;
    int cursorY = sidePanel.posY + 8;

    // EN: Map zoom, palette, debug, and Back Home buttons
    // ES: Botones de zoom, paleta, debug y Volver a Casa
    const RectInt zoomInBtn{sideX, cursorY, 20, 17};
    canvas.FillRoundedRect(zoomInBtn, zoomInBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(zoomInBtn, kSnesGlobeOutline);
    DrawSnesShadowText(canvas, zoomInBtn.posX + 7, zoomInBtn.posY + 5, "+", ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{zoomInBtn, UiHitTargetKind::MapZoomInBtn, 0});

    const RectInt zoomOutBtn{sideX + 23, cursorY, 20, 17};
    canvas.FillRoundedRect(zoomOutBtn, zoomOutBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(zoomOutBtn, kSnesGlobeOutline);
    DrawSnesShadowText(canvas, zoomOutBtn.posX + 7, zoomOutBtn.posY + 5, "-", ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{zoomOutBtn, UiHitTargetKind::MapZoomOutBtn, 0});

    const RectInt paletteBtn{sideX + 46, cursorY, 72, 17};
    canvas.FillRoundedRect(paletteBtn, paletteBtn.Contains(mousePos.posX, mousePos.posY) ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(paletteBtn, kSnesGlobeOutline);
    DrawSnesShadowText(canvas, paletteBtn.posX + 5, paletteBtn.posY + 5,
                       TruncateLabel(GetMapPaletteLabel(game.GetActiveMapPalette(), lang), 10),
                       ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{paletteBtn, UiHitTargetKind::MapCyclePaletteBtn, 0});

    const RectInt backHomeBtn{sideX + sideW - 104, cursorY, 104, 17};
    const bool backHovered = backHomeBtn.Contains(mousePos.posX, mousePos.posY);
    DrawSnesTintedPanel(canvas, backHomeBtn, ColorRGBA{176, 36, 36, 255}, backHovered);
    const std::string_view backLabel = PickLangText(lang, "< VOLVER CASA", "< BACK HOME");
    const int backW = canvas.MeasureTextWidth(backLabel, 1);
    DrawSnesShadowText(canvas, backHomeBtn.posX + (backHomeBtn.width - backW) / 2, backHomeBtn.posY + 5,
                       backLabel, ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{backHomeBtn, UiHitTargetKind::BackToHomeFromCityMap, 0});
    cursorY += 23;

    // EN: Active hovered or selected building card
    // ES: Tarjeta del edificio señalado o seleccionado
    const CityLocationKind focusedKind = game.HasHoveredCityLocation()
        ? game.GetHoveredCityLocation()
        : game.GetSelectedCityLocation();
    const auto& cityLocations = GetCityLocations();
    const CityLocationInfo* focusedInfo = &cityLocations[0];
    const CityLocationInfo* currentInfo = &cityLocations[0];
    for (const CityLocationInfo& locEntry : cityLocations) {
        if (locEntry.locationKind == focusedKind) {
            focusedInfo = &locEntry;
        }
        if (locEntry.locationKind == game.GetCurrentCityLocation()) {
            currentInfo = &locEntry;
        }
    }

    const RectInt focusCard{sideX, cursorY, sideW, 74};
    canvas.FillRoundedRect(focusCard, kSnesGlobeCardBg);
    canvas.DrawRoundedRect(focusCard, focusedInfo->accentColor);
    canvas.FillRect(RectInt{focusCard.posX + 4, focusCard.posY + 4, 8, 12}, focusedInfo->accentColor);
    const std::string_view focusName = (lang == GameLanguage::English) ? focusedInfo->nameEn : focusedInfo->nameEs;
    const std::string_view focusDesc = (lang == GameLanguage::English) ? focusedInfo->descEn : focusedInfo->descEs;
    const std::string_view focusEffect = (lang == GameLanguage::English) ? focusedInfo->effectEn : focusedInfo->effectEs;
    canvas.DrawText(focusCard.posX + 16, focusCard.posY + 6, TruncateLabel(focusName, 34), kSnesGlobeOutline, 1);
    canvas.DrawWrappedText(focusCard.posX + 8, focusCard.posY + 20, focusCard.width - 16,
                           focusDesc, ColorRGBA{51, 65, 85, 255}, 2);
    canvas.DrawText(focusCard.posX + 8, focusCard.posY + 44, TruncateLabel(focusEffect, 38),
                    ColorRGBA{21, 128, 61, 255}, 1);

    const RectInt goBtn{focusCard.posX + 8, focusCard.posY + 55, focusCard.width - 16, 15};
    const bool goHovered = goBtn.Contains(mousePos.posX, mousePos.posY);
    DrawSnesTintedPanel(canvas, goBtn, ColorRGBA{202, 138, 4, 255}, goHovered);
    const std::string_view goLabel = PickLangText(lang, "IR HASTA AQUI", "GO TO LOCATION");
    const int goW = canvas.MeasureTextWidth(goLabel, 1);
    DrawSnesShadowText(canvas, goBtn.posX + (goBtn.width - goW) / 2, goBtn.posY + 4,
                       goLabel, ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{goBtn, UiHitTargetKind::VisitCityLocation,
                                static_cast<int>(focusedInfo->locationKind)});
    cursorY += 80;

    // EN: Compact clickable list of all 7 city buildings
    // ES: Lista compacta clicable de los 7 edificios de la ciudad
    const std::string_view listTitle = PickLangText(lang, "LUGARES EN EL MAPA:", "PLACES ON THE MAP:");
    DrawSnesShadowText(canvas, sideX, cursorY, listTitle, kSnesGlobeSpecular);
    cursorY += 13;

    for (const CityLocationInfo& locEntry : cityLocations) {
        const RectInt rowBtn{sideX, cursorY, sideW, 18};
        const bool isRowHovered = rowBtn.Contains(mousePos.posX, mousePos.posY);
        const bool isRowSelected = (locEntry.locationKind == focusedKind);
        const bool isHere = (locEntry.locationKind == game.GetCurrentCityLocation());

        canvas.FillRoundedRect(
            rowBtn,
            isRowSelected ? kSnesGlobeSlotHover : (isRowHovered ? kSnesGlobeRoyalMid : kSnesGlobeSlotFill));
        canvas.DrawRoundedRect(rowBtn, isRowSelected ? locEntry.accentColor : kSnesGlobeOutline);
        canvas.FillRect(RectInt{rowBtn.posX + 4, rowBtn.posY + 4, 6, 10}, locEntry.accentColor);

        const std::string_view rowName = (lang == GameLanguage::English) ? locEntry.nameEn : locEntry.nameEs;
        DrawSnesShadowText(canvas, rowBtn.posX + 14, rowBtn.posY + 5,
                           TruncateLabel(rowName, 26), ColorRGBA{255, 255, 255, 255});
        if (isHere) {
            const std::string_view hereTag = PickLangText(lang, "AQUI", "HERE");
            const int hereW = canvas.MeasureTextWidth(hereTag, 1);
            DrawSnesShadowText(canvas, rowBtn.posX + rowBtn.width - hereW - 6, rowBtn.posY + 5,
                               hereTag, kYellowWidget);
        }
        hitBoxes.push_back(UiHitBox{rowBtn, UiHitTargetKind::CityMapSelectLocation,
                                    static_cast<int>(locEntry.locationKind)});
        cursorY += 20;
    }

    // EN: Contextual quick-action button when visiting city buildings
    // ES: Botón contextual rápido al visitar edificios de la ciudad
    if (game.GetCurrentCityLocation() == CityLocationKind::ZCorpTower) {
        const RectInt workBtn{sideX, cursorY + 2, sideW, 19};
        DrawSnesTintedPanel(canvas, workBtn, ColorRGBA{14, 128, 156, 255}, workBtn.Contains(mousePos.posX, mousePos.posY));
        const std::string_view workLabel = PickLangText(lang, "ENTRAR A OFICINAS LoG", "ENTER LoG OFFICES");
        const int workW = canvas.MeasureTextWidth(workLabel, 1);
        DrawSnesShadowText(canvas, workBtn.posX + (workBtn.width - workW) / 2, workBtn.posY + 6,
                           workLabel, ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{workBtn, UiHitTargetKind::OpenLoGFromHome, 0});
    } else if (game.GetCurrentCityLocation() == CityLocationKind::DowntownCafe) {
        const RectInt shopBtn{sideX, cursorY + 2, sideW, 19};
        DrawSnesTintedPanel(canvas, shopBtn, ColorRGBA{204, 82, 18, 255}, shopBtn.Contains(mousePos.posX, mousePos.posY));
        const std::string_view shopLabel = PickLangText(lang, "ABRIR TIENDA DEL HOGAR", "OPEN HOME SHOP");
        const int shopW = canvas.MeasureTextWidth(shopLabel, 1);
        DrawSnesShadowText(canvas, shopBtn.posX + (shopBtn.width - shopW) / 2, shopBtn.posY + 6,
                           shopLabel, ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{shopBtn, UiHitTargetKind::OpenHomeShop, 0});
    } else if (game.GetCurrentCityLocation() != CityLocationKind::PlayerHome) {
        const RectInt enterBtn{sideX, cursorY + 2, sideW, 19};
        DrawSnesTintedPanel(canvas, enterBtn, kGreenOnline, enterBtn.Contains(mousePos.posX, mousePos.posY));
        const std::string_view enterLabel = PickLangText(lang, "ENTRAR AL LUGAR", "ENTER PLACE");
        const int enterW = canvas.MeasureTextWidth(enterLabel, 1);
        DrawSnesShadowText(canvas, enterBtn.posX + (enterBtn.width - enterW) / 2, enterBtn.posY + 6,
                           enterLabel, ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{enterBtn, UiHitTargetKind::EnterCityLocationRoom, 0});
    } else {
        const std::string_view curName = (lang == GameLanguage::English) ? currentInfo->nameEn : currentInfo->nameEs;
        const std::string statusLine = !game.GetCityArrivalMessage().empty()
            ? game.GetCityArrivalMessage()
            : (std::string(PickLangText(lang, "Ubicacion actual: ", "Current place: ")) + std::string(curName));
        DrawSnesShadowText(canvas, sideX, cursorY + 6,
                           TruncateLabel(statusLine, 42), kSnesGlobeSpecular);
    }
}

void GameRenderer::RenderHomeShop(PixelCanvas& canvas, const SupportGame& game,
                                  const PointInt mousePos,
                                  std::vector<UiHitBox>& hitBoxes) const {
    const GameLanguage lang = game.GetLanguage();
    canvas.Clear(ColorRGBA{15, 23, 42, 255});
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
        canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
    }

    DrawSnesHeaderBar(
        canvas,
        PickLangText(lang, "TIENDA DEL HOGAR", "HOME DECOR SHOP"),
        PickLangText(lang, "Compra muebles y pisos con el dinero ganado en soporte.",
                     "Buy furniture and floors with your support earnings."),
        mousePos, hitBoxes, UiHitTargetKind::BackFromHome, lang);

    const std::string moneyText =
        std::string(PickLangText(lang, "SALDO: $", "BAL: $")) + std::to_string(game.GetPlayerMoney());
    const RectInt moneyBadge{kCanvasWidth - 196, 13, 98, 22};
    canvas.FillRoundedRect(moneyBadge, kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(moneyBadge, kSnesGlobeSpecular);
    DrawSnesShadowText(canvas, moneyBadge.posX + 8, moneyBadge.posY + 7, moneyText, kYellowWidget);

    // EN: Left panel - Live room preview showing owned items + selected shop preview
    // ES: Panel izquierdo - Vista previa en vivo con objetos propios + selección de tienda
    const RectInt roomPanel{16, 54, 304, 294};
    DrawSnesGlobePanel(canvas, roomPanel, false);
    const int roomOriginX = roomPanel.posX + 12;
    const int roomOriginY = roomPanel.posY + 8;
    if (roomEmptyImage_.IsValid()) {
        canvas.BlitImage(roomOriginX, roomOriginY, roomEmptyImage_);
    }
    const FloorStyleKind previewFloor = (game.GetShopPreviewFloorStyle() >= 0)
        ? static_cast<FloorStyleKind>(game.GetShopPreviewFloorStyle())
        : game.GetEquippedFloor();
    PixelSprites::DrawCustomTileFloorGrid(canvas, roomOriginX, roomOriginY,
                                          previewFloor, game.GetHomeTileFloorGrid());

    DrawSortedHomeObjects(canvas, roomOriginX, roomOriginY, game, -1, false, true);

    if (game.GetShopPreviewItemKind() >= 0 || game.GetShopPreviewFloorStyle() >= 0) {
        const RectInt previewBadge{roomPanel.posX + 12, roomPanel.posY + 10, 96, 17};
        DrawSnesTintedPanel(canvas, previewBadge, ColorRGBA{202, 138, 4, 255}, false);
        const std::string_view prevText = PickLangText(lang, "VISTA PREVIA", "PREVIEW");
        const int prevW = canvas.MeasureTextWidth(prevText, 1);
        DrawSnesShadowText(canvas, previewBadge.posX + (previewBadge.width - prevW) / 2, previewBadge.posY + 5,
                           prevText, ColorRGBA{255, 255, 255, 255});
    }

    // EN: Right panel - Shop Catalog with Muebles / Pisos tabs
    // ES: Panel derecho - Catálogo de Tienda con pestañas Muebles / Pisos
    const RectInt shopPanel{332, 54, 292, 294};
    DrawSnesGlobePanel(canvas, shopPanel, false);

    const RectInt mueblesTab{shopPanel.posX + 12, shopPanel.posY + 8, 130, 18};
    const RectInt pisosTab{shopPanel.posX + 150, shopPanel.posY + 8, 130, 18};
    const bool onFloorsTab = (game.GetHomeShopTab() == 1);

    canvas.FillRoundedRect(mueblesTab, !onFloorsTab ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(mueblesTab, !onFloorsTab ? kSnesGlobeSpecular : kSnesGlobeOutline);
    DrawSnesShadowText(canvas, mueblesTab.posX + 38, mueblesTab.posY + 5,
                       PickLangText(lang, "MUEBLES", "FURNITURE"),
                       !onFloorsTab ? kSnesGlobeHoverSpec : ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{mueblesTab, UiHitTargetKind::HomeSelectShopTab, 0});

    canvas.FillRoundedRect(pisosTab, onFloorsTab ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
    canvas.DrawRoundedRect(pisosTab, onFloorsTab ? kSnesGlobeSpecular : kSnesGlobeOutline);
    DrawSnesShadowText(canvas, pisosTab.posX + 46, pisosTab.posY + 5,
                       PickLangText(lang, "PISOS", "FLOORS"),
                       onFloorsTab ? kSnesGlobeHoverSpec : ColorRGBA{255, 255, 255, 255});
    hitBoxes.push_back(UiHitBox{pisosTab, UiHitTargetKind::HomeSelectShopTab, 1});

    if (!onFloorsTab) {
        const auto catalog = GetHomeCatalog();
        int cardIdx = 0;
        for (std::size_t idx = 0; idx < catalog.size(); ++idx) {
            const HomeCatalogItem& item = catalog[idx];
            if (item.itemKind == HomeItemKind::WovenRug || item.itemKind == HomeItemKind::NightWindow) {
                continue;
            }
            const int cardY = shopPanel.posY + 32 + cardIdx * 42;
            ++cardIdx;
            const RectInt itemRect{shopPanel.posX + 12, cardY, shopPanel.width - 24, 36};
            const bool isOwned = game.IsHomeItemOwned(item.itemKind);
            const bool canAfford = game.GetPlayerMoney() >= item.priceDollars;
            const bool isPreviewed = (game.GetShopPreviewItemKind() == static_cast<int>(item.itemKind));
            const bool isHovered = itemRect.Contains(mousePos.posX, mousePos.posY);

            canvas.FillRoundedRect(itemRect, isOwned
                ? ColorRGBA{220, 244, 218, 255}
                : (isPreviewed ? ColorRGBA{254, 243, 199, 255} : (isHovered ? kSkyPillBg : kChatBg)));
            canvas.DrawRoundedRect(itemRect, isPreviewed ? kYellowWidget : (isOwned ? kGreenOnline : kBorderGray));

            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 7,
                            PickLangText(lang, item.itemTitle, item.itemTitleEn), kTextDark, 1);
            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 20,
                            PickLangText(lang, item.description, item.descriptionEn), kTextMuted, 1);

            // EN: Clicking the card previews the item in the room; clicking the price button purchases it
            // ES: Clic en la tarjeta previsualiza el objeto en la casa; clic en el botón del precio lo compra
            hitBoxes.push_back(UiHitBox{itemRect, UiHitTargetKind::ShopPreviewItem,
                                        static_cast<int>(item.itemKind)});

            const RectInt buyBadge{itemRect.posX + itemRect.width - 66, itemRect.posY + 8, 58, 20};
            const bool buyHovered = buyBadge.Contains(mousePos.posX, mousePos.posY);
            if (isOwned) {
                DrawSnesTintedPanel(canvas, buyBadge, kGreenOnline, false);
                DrawSnesShadowText(canvas, buyBadge.posX + 8, buyBadge.posY + 6,
                                   PickLangText(lang, "EN CASA", "OWNED"),
                                   ColorRGBA{255, 255, 255, 255});
            } else {
                const ColorRGBA priceCol = canAfford ? ColorRGBA{202, 138, 4, 255} : ColorRGBA{100, 116, 139, 255};
                DrawSnesTintedPanel(canvas, buyBadge, priceCol, buyHovered && canAfford);
                const std::string priceText = "$" + std::to_string(item.priceDollars);
                const int priceW = canvas.MeasureTextWidth(priceText, 1);
                DrawSnesShadowText(canvas, buyBadge.posX + (buyBadge.width - priceW) / 2, buyBadge.posY + 6,
                                   priceText, ColorRGBA{255, 255, 255, 255});
                hitBoxes.push_back(UiHitBox{buyBadge, UiHitTargetKind::BuyHomeItem,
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
            const bool isPreviewed = (game.GetShopPreviewFloorStyle() == static_cast<int>(floorItem.floorStyle));
            const bool canAfford = game.GetPlayerMoney() >= floorItem.priceDollars;
            const bool isHovered = itemRect.Contains(mousePos.posX, mousePos.posY);

            canvas.FillRoundedRect(itemRect, isEquipped
                ? ColorRGBA{220, 244, 218, 255}
                : (isPreviewed ? ColorRGBA{254, 243, 199, 255} : (isHovered ? kSkyPillBg : kChatBg)));
            canvas.DrawRoundedRect(itemRect, isPreviewed ? kYellowWidget : (isEquipped ? kGreenOnline : kBorderGray));

            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 7,
                            PickLangText(lang, floorItem.floorTitle, floorItem.floorTitleEn), kTextDark, 1);
            canvas.DrawText(itemRect.posX + 8, itemRect.posY + 20,
                            PickLangText(lang, floorItem.description, floorItem.descriptionEn), kTextMuted, 1);

            // EN: Clicking the card previews the floor in the room; clicking the price/equip button buys or equips it
            // ES: Clic en la tarjeta previsualiza el piso en la casa; clic en el botón del precio compra o equipa
            hitBoxes.push_back(UiHitBox{itemRect, UiHitTargetKind::ShopPreviewFloor,
                                        static_cast<int>(floorItem.floorStyle)});

            const RectInt badge{itemRect.posX + itemRect.width - 66, itemRect.posY + 8, 58, 20};
            const bool badgeHovered = badge.Contains(mousePos.posX, mousePos.posY);
            if (isEquipped) {
                DrawSnesTintedPanel(canvas, badge, kGreenOnline, false);
                DrawSnesShadowText(canvas, badge.posX + 10, badge.posY + 6,
                                   PickLangText(lang, "EN USO", "EQUIPPED"),
                                   ColorRGBA{255, 255, 255, 255});
            } else if (isOwned) {
                DrawSnesTintedPanel(canvas, badge, kAmberWarning, badgeHovered);
                DrawSnesShadowText(canvas, badge.posX + 10, badge.posY + 6,
                                   PickLangText(lang, "EQUIPAR", "EQUIP"),
                                   ColorRGBA{255, 255, 255, 255});
                hitBoxes.push_back(UiHitBox{badge, UiHitTargetKind::BuyOrEquipFloor,
                                            static_cast<int>(floorItem.floorStyle)});
            } else {
                const ColorRGBA priceCol = canAfford ? ColorRGBA{202, 138, 4, 255} : ColorRGBA{100, 116, 139, 255};
                DrawSnesTintedPanel(canvas, badge, priceCol, badgeHovered && canAfford);
                const std::string priceText = "$" + std::to_string(floorItem.priceDollars);
                const int priceW = canvas.MeasureTextWidth(priceText, 1);
                DrawSnesShadowText(canvas, badge.posX + (badge.width - priceW) / 2, badge.posY + 6,
                                   priceText, ColorRGBA{255, 255, 255, 255});
                hitBoxes.push_back(UiHitBox{badge, UiHitTargetKind::BuyOrEquipFloor,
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
    const bool isLoadMenu = (game.GetSaveReturnState() == GameScreenState::TitleScreen);
    if (isLoadMenu) {
        RenderAnimatedCityBackdrop(canvas, game.GetAnimationClockSeconds(), true);
    } else {
        canvas.Clear(ColorRGBA{15, 23, 42, 255});
        for (int gridY = 0; gridY < kCanvasHeight; gridY += 16) {
            canvas.FillRect(RectInt{0, gridY, kCanvasWidth, 1}, ColorRGBA{22, 33, 58, 255});
        }
    }

    const GameLanguage lang = game.GetLanguage();
    const std::string saveSubtitle = isLoadMenu
        ? std::string(PickLangText(lang, "Elige una partida guardada para continuar.",
                                   "Choose a saved game to continue."))
        : (std::string(PickLangText(lang, "Ranura activa #", "Active slot #")) +
           std::to_string(game.GetActiveSaveSlot() + 1) +
           std::string(PickLangText(lang, " | Guarda tu progreso en una ranura.",
                                    " | Save your progress into a slot.")));
    DrawSnesHeaderBar(
        canvas,
        isLoadMenu ? PickLangText(lang, "CARGAR PARTIDA", "LOAD GAME")
                   : PickLangText(lang, "GUARDAR / CARGAR PARTIDA", "SAVE / LOAD GAME"),
        saveSubtitle, mousePos, hitBoxes, UiHitTargetKind::BackFromHome, lang);

    const auto& slotSummaries = game.GetSaveSlotSummaries();
    constexpr int kCardWidth = 296;
    constexpr int kCardHeight = 88;
    constexpr int kStartX = 18;
    constexpr int kStartY = 56;
    constexpr int kGapX = 12;
    constexpr int kGapY = 10;

    int renderedCardIndex = 0;
    for (int slotIndex = 0; slotIndex < kMaxSaveSlots; ++slotIndex) {
        const SaveSlotSummary& slot = slotSummaries[static_cast<std::size_t>(slotIndex)];
        if (isLoadMenu && !slot.isOccupied) {
            continue;
        }
        const int displayIndex = isLoadMenu ? renderedCardIndex++ : slotIndex;
        const int colIndex = displayIndex % 2;
        const int rowIndex = displayIndex / 2;
        const int cardX = kStartX + colIndex * (kCardWidth + kGapX);
        const int cardY = kStartY + rowIndex * (kCardHeight + kGapY);
        const RectInt cardRect{cardX, cardY, kCardWidth, kCardHeight};
        const bool isActiveSlot = (slotIndex == game.GetActiveSaveSlot());

        canvas.FillRoundedRect(cardRect, isActiveSlot ? ColorRGBA{30, 41, 72, 255} : ColorRGBA{22, 32, 56, 255});
        canvas.DrawRoundedRect(cardRect, isActiveSlot ? kYellowWidget : ColorRGBA{71, 85, 105, 255});

        const std::string slotHeader =
            std::string(PickLangText(lang, "RANURA ", "SLOT ")) + std::to_string(slotIndex + 1);
        canvas.DrawText(cardX + 10, cardY + 8, slotHeader, kYellowWidget, 1);

        if (slot.isOccupied) {
            const RectInt modeBadge{cardX + 76, cardY + 6, 72, 14};
            canvas.FillRoundedRect(modeBadge, slot.isStoryMode ? ColorRGBA{186, 112, 34, 255} : kActiveBlue);
            canvas.DrawText(modeBadge.posX + 8, modeBadge.posY + 3,
                            slot.isStoryMode ? PickLangText(lang, "HISTORIA", "STORY")
                                             : PickLangText(lang, "LIBRE", "FREE"),
                            ColorRGBA{255, 255, 255, 255}, 1);
            canvas.DrawText(cardX + 156, cardY + 8, slot.savedTimestamp, ColorRGBA{148, 163, 184, 255}, 1);

            canvas.DrawText(cardX + 10, cardY + 25, slot.saveName, ColorRGBA{248, 250, 252, 255}, 1);
            const std::string statsLine =
                std::string(PickLangText(lang, "Dia ", "Day ")) + std::to_string(slot.currentDayIndex) + "/" +
                std::to_string(slot.activeWorkDays) +
                " | $" + std::to_string(slot.playerMoney) +
                " | Res:" + std::to_string(slot.resolvedCount) +
                std::string(PickLangText(lang, " | Muebles:", " | Decor:")) +
                std::to_string(slot.ownedFurnitureCount) + "/6";
            canvas.DrawText(cardX + 10, cardY + 41, statsLine, kSkyPillBg, 1);

            const RectInt loadBtn{cardX + 10, cardY + 60, isLoadMenu ? 132 : 84, 20};
            canvas.FillRoundedRect(loadBtn, loadBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{94, 184, 94, 255} : kGreenOnline);
            canvas.DrawText(loadBtn.posX + (isLoadMenu ? 44 : 20), loadBtn.posY + 6,
                            PickLangText(lang, "CARGAR", "LOAD"), ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{loadBtn, UiHitTargetKind::LoadFromSlot, slotIndex});

            if (!isLoadMenu && game.HasActiveSession()) {
                const RectInt saveBtn{cardX + 102, cardY + 60, 92, 20};
                canvas.FillRoundedRect(saveBtn, saveBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kActiveBlue);
                canvas.DrawText(saveBtn.posX + 20, saveBtn.posY + 6,
                                PickLangText(lang, "GUARDAR", "SAVE"), ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{saveBtn, UiHitTargetKind::SaveToSlot, slotIndex});
            }

            const RectInt deleteBtn{cardX + (isLoadMenu ? 154 : 202), cardY + 60, isLoadMenu ? 132 : 84, 20};
            canvas.FillRoundedRect(deleteBtn, deleteBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{220, 60, 60, 255} : kRedDanger);
            canvas.DrawText(deleteBtn.posX + (isLoadMenu ? 44 : 18), deleteBtn.posY + 6,
                            PickLangText(lang, "BORRAR", "DELETE"), ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{deleteBtn, UiHitTargetKind::DeleteSaveSlot, slotIndex});
        } else {
            canvas.DrawText(cardX + 82, cardY + 8, PickLangText(lang, "- VACÍA -", "- EMPTY -"),
                            ColorRGBA{148, 163, 184, 255}, 1);
            canvas.DrawText(cardX + 10, cardY + 28,
                            PickLangText(lang, "Ranura disponible para guardar.", "Slot available to save."),
                            ColorRGBA{148, 163, 184, 255}, 1);

            if (game.HasActiveSession()) {
                const RectInt saveHereBtn{cardX + 10, cardY + 58, 276, 22};
                canvas.FillRoundedRect(saveHereBtn, saveHereBtn.Contains(mousePos.posX, mousePos.posY) ? ColorRGBA{94, 184, 94, 255} : kGreenOnline);
                const std::string_view saveHereLbl = PickLangText(lang, "GUARDAR PARTIDA AQUÍ", "SAVE GAME HERE");
                const int saveHereW = canvas.MeasureTextWidth(saveHereLbl, 1);
                canvas.DrawText(saveHereBtn.posX + (saveHereBtn.width - saveHereW) / 2, saveHereBtn.posY + 7,
                                saveHereLbl, ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{saveHereBtn, UiHitTargetKind::SaveToSlot, slotIndex});
            }
        }
    }

    if (isLoadMenu && renderedCardIndex == 0) {
        const RectInt emptyCard{110, 120, 420, 112};
        canvas.FillRoundedRect(emptyCard, ColorRGBA{22, 32, 56, 255});
        canvas.DrawRoundedRect(emptyCard, ColorRGBA{71, 85, 105, 255});
        const std::string_view emptyTitle = PickLangText(lang, "NO HAY PARTIDAS GUARDADAS", "NO SAVED GAMES YET");
        const std::string_view emptySub = PickLangText(lang, "Crea una nueva partida y usa GUARDAR para verla aquí.",
                                                       "Start a new game and use SAVE to see it here.");
        const int tW = canvas.MeasureTextWidth(emptyTitle, 1);
        const int sW = canvas.MeasureTextWidth(emptySub, 1);
        canvas.DrawText(emptyCard.posX + (emptyCard.width - tW) / 2, emptyCard.posY + 34,
                        emptyTitle, kYellowWidget, 1);
        canvas.DrawText(emptyCard.posX + (emptyCard.width - sW) / 2, emptyCard.posY + 58,
                        emptySub, kSkyPillBg, 1);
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
    const float clockSec = game.GetAnimationClockSeconds();
    RenderAnimatedCityBackdrop(canvas, clockSec, false);

    const GameLanguage lang = game.GetLanguage();
    const int selectedIdx = game.GetNewGameSelectedIndex();

    // EN: Rule-of-thirds layout (1/3 left city | 1/3 center translucent panel | 1/3 right city)
    // ES: Regla de tercios (1/3 ciudad izquierda | 1/3 panel central translúcido | 1/3 ciudad derecha)
    constexpr int kThirdWidth = kCanvasWidth / 3;
    const RectInt centerPanelRect{kThirdWidth, 16, kThirdWidth, kCanvasHeight - 32};
    PixelSprites::DrawMetallicBevelPanel(
        canvas, centerPanelRect, ColorRGBA{8, 16, 36, 198}, false);

    // EN: Centered title inside the center 1/3 panel
    // ES: Título centrado dentro del panel central de 1/3
    const std::string_view panelTitle = PickLangText(lang, "NUEVA PARTIDA", "NEW GAME");
    const int titleW = canvas.MeasureTextWidth(panelTitle, 1);
    DrawSnesShadowText(canvas,
                       centerPanelRect.posX + (centerPanelRect.width - titleW) / 2,
                       centerPanelRect.posY + 14,
                       panelTitle, ColorRGBA{128, 236, 255, 255});
    canvas.DrawLine(centerPanelRect.posX + 12, centerPanelRect.posY + 26,
                    centerPanelRect.posX + centerPanelRect.width - 13, centerPanelRect.posY + 26,
                    ColorRGBA{84, 128, 178, 180});

    struct ModeButtonSpec {
        std::string_view labelEs;
        std::string_view labelEn;
        std::string_view descEs;
        std::string_view descEn;
        UiHitTargetKind targetKind;
    };
    static constexpr std::array<ModeButtonSpec, 3> kModeButtons = {{
        {"HISTORIA", "STORY",
         "Elige agente y progresa día a día.",
         "Choose an agent and progress day by day.",
         UiHitTargetKind::TitleOpenStoryMode},
        {"LIBRE", "FREE",
         "Crea tu agente y ajusta las reglas.",
         "Create your agent and customize rules.",
         UiHitTargetKind::TitleOpenFreeMode},
        {"RÁPIDA", "QUICK",
         "Soporte infinito directo sin marcaje.",
         "Jump straight into endless support.",
         UiHitTargetKind::TitleStartQuickMatch}
    }};

    auto drawPixelTriangleArrow = [&](const int originX, const int centerY, const bool pointRight,
                                      const ColorRGBA arrowColor) {
        const int dir = pointRight ? 1 : -1;
        for (int rowOffset = -4; rowOffset <= 4; ++rowOffset) {
            const int span = 4 - std::abs(rowOffset);
            for (int step = 0; step <= span; ++step) {
                canvas.PutPixel(originX + (dir * step), centerY + rowOffset, arrowColor);
            }
        }
    };

    constexpr int kBtnMarginX = 16;
    constexpr int kBtnHeight = 38;
    constexpr int kBtnGap = 14;
    const int btnWidth = centerPanelRect.width - (kBtnMarginX * 2);
    const int btnStartX = centerPanelRect.posX + kBtnMarginX;
    const int btnStartY = centerPanelRect.posY + 42;
    const bool pulseArrowBright = std::fmod(clockSec, 0.8F) < 0.45F;

    for (std::size_t idx = 0U; idx < kModeButtons.size(); ++idx) {
        const RectInt btnRect{
            btnStartX,
            btnStartY + static_cast<int>(idx) * (kBtnHeight + kBtnGap),
            btnWidth,
            kBtnHeight
        };
        const bool isHoverOrSelected =
            (static_cast<int>(idx) == selectedIdx) || btnRect.Contains(mousePos.posX, mousePos.posY);

        PixelSprites::DrawMetallicBevelButton(canvas, btnRect, isHoverOrSelected, false);

        const std::string_view label = PickLangText(
            lang, kModeButtons[idx].labelEs, kModeButtons[idx].labelEn);
        const int labelW = canvas.MeasureTextWidth(label, 1);
        const ColorRGBA textColor = isHoverOrSelected
            ? ColorRGBA{240, 253, 255, 255}
            : ColorRGBA{222, 234, 248, 255};
        DrawSnesShadowText(canvas,
                           btnRect.posX + (btnRect.width - labelW) / 2,
                           btnRect.posY + (btnRect.height / 2) - 3,
                           label, textColor);

        // EN: Left and right selector arrows (▶ ◀) aligned in the outer thirds pointing at the active option
        // ES: Flechas selectoras izquierda y derecha (▶ ◀) en los tercios exteriores apuntando a la opción
        if (static_cast<int>(idx) == selectedIdx) {
            const int arrowCenterY = btnRect.posY + (btnRect.height / 2);
            const ColorRGBA arrowColor = pulseArrowBright
                ? ColorRGBA{250, 224, 72, 255}
                : ColorRGBA{94, 238, 255, 255};
            drawPixelTriangleArrow(centerPanelRect.posX - 11, arrowCenterY, true, arrowColor);
            drawPixelTriangleArrow(centerPanelRect.posX + centerPanelRect.width + 10, arrowCenterY, false, arrowColor);
        }

        hitBoxes.push_back(UiHitBox{btnRect, kModeButtons[idx].targetKind, static_cast<int>(idx)});
    }

    // EN: Dynamic description box + Back button inside the bottom of the center 1/3 panel
    // ES: Caja de descripción dinámica + botón Volver en la parte inferior del panel central
    const int safeIdx = std::clamp(selectedIdx, 0, 2);
    const RectInt descRect{centerPanelRect.posX + 12, btnStartY + 3 * (kBtnHeight + kBtnGap) + 2,
                           centerPanelRect.width - 24, 52};
    canvas.FillRect(descRect, ColorRGBA{7, 14, 34, 230});
    canvas.DrawRect(descRect, ColorRGBA{92, 204, 246, 205});
    canvas.DrawWrappedText(descRect.posX + 8, descRect.posY + 10, descRect.width - 16,
                           PickLangText(lang, kModeButtons[static_cast<std::size_t>(safeIdx)].descEs,
                                        kModeButtons[static_cast<std::size_t>(safeIdx)].descEn),
                           ColorRGBA{226, 238, 255, 255}, 3);

    const RectInt backRect{centerPanelRect.posX + 36, centerPanelRect.posY + centerPanelRect.height - 34,
                           centerPanelRect.width - 72, 24};
    const bool backHover = backRect.Contains(mousePos.posX, mousePos.posY);
    PixelSprites::DrawMetallicBevelButton(canvas, backRect, backHover, false);
    const std::string_view backLbl = PickLangText(lang, "VOLVER", "BACK");
    const int backW = canvas.MeasureTextWidth(backLbl, 1);
    DrawSnesShadowText(canvas, backRect.posX + (backRect.width - backW) / 2, backRect.posY + 8,
                       backLbl, ColorRGBA{235, 245, 255, 255});
    hitBoxes.push_back(UiHitBox{backRect, UiHitTargetKind::BackToTitle, 0});
}

void GameRenderer::RenderCreationMode(PixelCanvas& canvas, const SupportGame& game,
                                      const PointInt mousePos,
                                      std::vector<UiHitBox>& hitBoxes) const {
    RenderAnimatedCityBackdrop(canvas, game.GetAnimationClockSeconds(), true);

    const GameLanguage lang = game.GetLanguage();
    DrawSnesHeaderBar(
        canvas,
        PickLangText(lang, "MODO CREACIÓN - CASA Y ESCENARIOS", "CREATION MODE - HOME & SCENARIOS"),
        PickLangText(lang, "Decora tu habitación o diseña un caso de soporte personalizado.",
                     "Decorate your room or design a custom support case."),
        mousePos, hitBoxes, UiHitTargetKind::BackToTitle, lang);

    // EN: Left card - Home & Shop customization
    // ES: Tarjeta izquierda - Personalización de Mi Casa y Tienda
    const RectInt homeCard{24, 66, 286, 250};
    canvas.FillRoundedRect(homeCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(homeCard, kGreenOnline);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 14,
                    PickLangText(lang, "1. DISEÑAR MI CASA", "1. DESIGN MY HOME"),
                    ColorRGBA{134, 239, 172, 255}, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 34,
                    PickLangText(lang, "Explora tu habitación isométrica,", "Explore your isometric room,"), kSkyPillBg, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 48,
                    PickLangText(lang, "interactúa con tus objetos o compra", "interact with objects or buy"), kSkyPillBg, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 62,
                    PickLangText(lang, "muebles y pisos nuevos.", "new furniture and floors."), kSkyPillBg, 1);
    canvas.DrawText(homeCard.posX + 16, homeCard.posY + 90,
                    std::string(PickLangText(lang, "Saldo actual: $", "Current balance: $")) +
                        std::to_string(game.GetPlayerMoney()),
                    kYellowWidget, 1);

    const RectInt goHomeBtn{homeCard.posX + 20, homeCard.posY + 132, 246, 36};
    DrawSnesTintedPanel(canvas, goHomeBtn, kGreenOnline, goHomeBtn.Contains(mousePos.posX, mousePos.posY));
    canvas.DrawText(goHomeBtn.posX + 64, goHomeBtn.posY + 13,
                    PickLangText(lang, "ABRIR MI CASA", "OPEN MY HOME"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{goHomeBtn, UiHitTargetKind::OpenPlayerHome, 0});

    const RectInt goShopBtn{homeCard.posX + 20, homeCard.posY + 182, 246, 36};
    DrawSnesTintedPanel(canvas, goShopBtn, ColorRGBA{186, 112, 34, 255}, goShopBtn.Contains(mousePos.posX, mousePos.posY));
    canvas.DrawText(goShopBtn.posX + 66, goShopBtn.posY + 13,
                    PickLangText(lang, "ABRIR TIENDA", "OPEN SHOP"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{goShopBtn, UiHitTargetKind::OpenHomeShop, 0});

    // EN: Right card - Custom Support Scenario Builder
    // ES: Tarjeta derecha - Creador de Escenario de Soporte
    const RectInt scenarioCard{330, 66, 286, 250};
    canvas.FillRoundedRect(scenarioCard, ColorRGBA{22, 32, 56, 255});
    canvas.DrawRoundedRect(scenarioCard, kActiveBlue);
    canvas.DrawText(scenarioCard.posX + 16, scenarioCard.posY + 14,
                    PickLangText(lang, "2. CREADOR DE CASOS", "2. CASE BUILDER"),
                    ColorRGBA{96, 165, 250, 255}, 1);

    const RectInt vertBtn{scenarioCard.posX + 18, scenarioCard.posY + 46, 250, 34};
    canvas.FillRoundedRect(vertBtn, vertBtn.Contains(mousePos.posX, mousePos.posY) ? kNavyLight : ColorRGBA{30, 41, 59, 255});
    canvas.DrawRoundedRect(vertBtn, ColorRGBA{71, 85, 105, 255});
    canvas.DrawText(vertBtn.posX + 10, vertBtn.posY + 6,
                    PickLangText(lang, "Vertical (clic para cambiar):", "Vertical (click to cycle):"),
                    ColorRGBA{148, 163, 184, 255}, 1);
    canvas.DrawText(vertBtn.posX + 10, vertBtn.posY + 18, GetVerticalTitle(game.GetCreationVertical()), ColorRGBA{248, 250, 252, 255}, 1);
    const PixelImage& creationLogo20 = GetCompanyLogo20(game.GetCreationVertical());
    if (creationLogo20.IsValid()) {
        canvas.BlitImage(vertBtn.posX + vertBtn.width - 26, vertBtn.posY + 7, creationLogo20);
    }
    hitBoxes.push_back(UiHitBox{vertBtn, UiHitTargetKind::CycleCreationVertical, 0});

    static constexpr std::array<std::string_view, 4> kScenarioLabelsEs = {
        "Pin GPS desincronizado",
        "Unidad varada / respaldo",
        "Cliente pide llamada directa",
        "Cargo duplicado / reembolso"
    };
    static constexpr std::array<std::string_view, 4> kScenarioLabelsEn = {
        "Out-of-sync GPS pin",
        "Stranded unit / backup",
        "Customer asks for live call",
        "Duplicate charge / refund"
    };
    const std::string_view scenarioName =
        (lang == GameLanguage::English ? kScenarioLabelsEn : kScenarioLabelsEs)
            [static_cast<std::size_t>(std::clamp(game.GetCreationScenarioIndex(), 0, 3))];
    const RectInt scenBtn{scenarioCard.posX + 18, scenarioCard.posY + 92, 250, 34};
    canvas.FillRoundedRect(scenBtn, scenBtn.Contains(mousePos.posX, mousePos.posY) ? kNavyLight : ColorRGBA{30, 41, 59, 255});
    canvas.DrawRoundedRect(scenBtn, ColorRGBA{71, 85, 105, 255});
    canvas.DrawText(scenBtn.posX + 10, scenBtn.posY + 6,
                    PickLangText(lang, "Incidente (clic para cambiar):", "Incident (click to cycle):"),
                    ColorRGBA{148, 163, 184, 255}, 1);
    canvas.DrawText(scenBtn.posX + 10, scenBtn.posY + 18, scenarioName, kYellowWidget, 1);
    hitBoxes.push_back(UiHitBox{scenBtn, UiHitTargetKind::CycleCreationScenario, 0});

    const RectInt launchBtn{scenarioCard.posX + 18, scenarioCard.posY + 182, 250, 36};
    canvas.FillRoundedRect(launchBtn, launchBtn.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kActiveBlue);
    canvas.DrawText(launchBtn.posX + 44, launchBtn.posY + 13,
                    PickLangText(lang, "PROBAR CASO EN VIVO", "TEST LIVE CASE"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{launchBtn, UiHitTargetKind::LaunchCreationTest, 0});
}

void GameRenderer::RenderOptionsMenu(PixelCanvas& canvas, const SupportGame& game,
                                     const PointInt mousePos,
                                     std::vector<UiHitBox>& hitBoxes) const {
    RenderAnimatedCityBackdrop(canvas, game.GetAnimationClockSeconds(), true);

    const GameLanguage lang = game.GetLanguage();
    DrawSnesHeaderBar(
        canvas,
        PickLangText(lang, "OPCIONES DEL SISTEMA", "SYSTEM OPTIONS"),
        PickLangText(lang, "Pantalla, Jugabilidad, Accesibilidad e Interfaz.",
                     "Display, Gameplay, Accessibility & Interface."),
        mousePos, hitBoxes, UiHitTargetKind::BackToTitle, lang);

    // EN: 4 Categorized option tabs across the top of the settings container
    // ES: 4 pestañas de categorías de opciones arriba del contenedor de ajustes
    constexpr int kPanelX = 64;
    constexpr int kPanelW = 512;
    const int activeTab = game.GetOptionsTab();
    const std::array<std::string_view, 4> kTabTitles = {{
        PickLangText(lang, "Pantalla/Video", "Display/Video"),
        PickLangText(lang, "Jugabilidad",    "Gameplay"),
        PickLangText(lang, "Accesibilidad",  "Accessibility"),
        PickLangText(lang, "Interfaz",       "Interface")
    }};
    constexpr int kTabGap = 6;
    constexpr int kTabW = (kPanelW - 3 * kTabGap) / 4;
    for (int tabIdx = 0; tabIdx < 4; ++tabIdx) {
        const RectInt tabRect{kPanelX + tabIdx * (kTabW + kTabGap), 54, kTabW, 24};
        const bool isSelected = (activeTab == tabIdx);
        const bool isHovered = tabRect.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(tabRect, isSelected ? kSnesGlobeSlotHover
                                                   : (isHovered ? kSnesGlobeRoyalMid : kSnesGlobeSlotFill));
        canvas.DrawRoundedRect(tabRect, isSelected ? kSnesGlobeSpecular : kSnesGlobeOutline);
        const std::string_view tabLabel = kTabTitles[static_cast<std::size_t>(tabIdx)];
        const int labelW = canvas.MeasureTextWidth(tabLabel, 1);
        DrawSnesShadowText(canvas, tabRect.posX + (tabRect.width - labelW) / 2, tabRect.posY + 8,
                           tabLabel, isSelected ? kSnesGlobeHoverSpec : ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{tabRect, UiHitTargetKind::OptionsTabBtn, tabIdx});
    }

    const RectInt panelRect{kPanelX, 84, kPanelW, 248};
    DrawSnesGlobePanel(canvas, panelRect, false);

    auto drawSettingRow = [&](const int rowIndex, const std::string_view labelText,
                              const std::string& valueText, const ColorRGBA btnColor,
                              const SystemOptionKind optionKind) {
        const int rowY = panelRect.posY + 12 + rowIndex * 38;
        const RectInt rowBox{panelRect.posX + 14, rowY, panelRect.width - 28, 32};
        canvas.FillRoundedRect(rowBox, kSnesGlobeDeepShade);
        canvas.DrawRoundedRect(rowBox, kSnesGlobeOutline);
        DrawSnesShadowText(canvas, rowBox.posX + 12, rowBox.posY + 12, labelText, ColorRGBA{255, 255, 255, 255});

        const RectInt valBtn{rowBox.posX + rowBox.width - 178, rowBox.posY + 4, 168, 24};
        const bool valHover = valBtn.Contains(mousePos.posX, mousePos.posY);
        DrawSnesTintedPanel(canvas, valBtn, btnColor, valHover);
        const int valW = canvas.MeasureTextWidth(valueText, 1);
        DrawSnesShadowText(canvas, valBtn.posX + (valBtn.width - valW) / 2, valBtn.posY + 8,
                           valueText, ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(UiHitBox{valBtn, UiHitTargetKind::CycleSystemOption, static_cast<int>(optionKind)});
    };

    if (activeTab == 0) {
        // EN: Display & Video settings (Screen Mode, Window Scale, FPS, Aspect Ratio, Filter, VSync)
        // ES: Ajustes de Pantalla y Video (Modo, Escala, FPS, Relación de Aspecto, Filtro, VSync)
        const std::string fsVal = std::string(game.IsFullscreenEnabled()
            ? PickLangText(lang, "PANTALLA COMPLETA", "FULLSCREEN")
            : PickLangText(lang, "MODO VENTANA", "WINDOWED"));
        drawSettingRow(0, PickLangText(lang, "Modo de Pantalla:", "Screen Mode:"),
                       fsVal, game.IsFullscreenEnabled() ? kGreenOnline : kSnesGlobeSlotFill,
                       SystemOptionKind::FullscreenMode);

        const int scaleMult = game.GetWindowScaleMultiplier();
        const std::string scaleVal = std::to_string(scaleMult) + "x (" +
            std::to_string(kCanvasWidth * scaleMult) + "x" +
            std::to_string(kCanvasHeight * scaleMult) + ")";
        drawSettingRow(1, PickLangText(lang, "Resolución / Escala:", "Resolution / Scale:"),
                       scaleVal, kSnesGlobeSlotFill, SystemOptionKind::WindowScale);

        const std::string fpsVal = std::to_string(game.GetTargetFps()) + " FPS";
        drawSettingRow(2, PickLangText(lang, "Límite de FPS:", "FPS Limit:"),
                       fpsVal, kSnesGlobeSlotFill, SystemOptionKind::TargetFps);

        const VideoAspectMode aspect = game.GetVideoAspectMode();
        const std::string aspectVal = std::string(aspect == VideoAspectMode::Keep16x9
            ? PickLangText(lang, "Mantener 16:9", "Keep 16:9")
            : (aspect == VideoAspectMode::PixelPerfect
                ? PickLangText(lang, "Pixel Perfect 1:1", "Pixel Perfect 1:1")
                : PickLangText(lang, "Llenar Ventana", "Fill Window")));
        drawSettingRow(3, PickLangText(lang, "Relación de Aspecto:", "Aspect Ratio:"),
                       aspectVal, kSnesGlobeSlotFill, SystemOptionKind::VideoAspectMode);

        const std::string filterVal = std::string(game.IsSmoothVideoFilter()
            ? PickLangText(lang, "Suave (Bilineal)", "Smooth (Bilinear)")
            : PickLangText(lang, "Pixel-Art Nitido", "Crisp Pixel-Art"));
        drawSettingRow(4, PickLangText(lang, "Filtro de Video:", "Video Filter:"),
                       filterVal, game.IsSmoothVideoFilter() ? kAmberWarning : kSnesGlobeSlotFill,
                       SystemOptionKind::VideoFilterMode);

        const std::string vsyncVal = std::string(game.IsVsyncEnabled()
            ? PickLangText(lang, "ACTIVADO", "ENABLED")
            : PickLangText(lang, "DESACTIVADO", "DISABLED"));
        drawSettingRow(5, PickLangText(lang, "Sincronización VSync:", "VSync:"),
                       vsyncVal, game.IsVsyncEnabled() ? kGreenOnline : ColorRGBA{71, 85, 105, 255},
                       SystemOptionKind::VSyncEnabled);
    } else if (activeTab == 1) {
        // EN: Gameplay settings (Difficulty, Auto-save, Ticket closing mode)
        // ES: Ajustes de Jugabilidad (Dificultad, Auto-guardado, Cierre de tickets)
        const int diff = game.GetDifficultyLevel();
        const std::string diffVal = std::string(diff == 0
            ? PickLangText(lang, "Relajado (0.8x)", "Relaxed (0.8x)")
            : (diff == 2 ? PickLangText(lang, "Exigente (1.25x)", "Hardcore (1.25x)")
                         : PickLangText(lang, "Normal (1.0x)", "Normal (1.0x)")));
        drawSettingRow(0, PickLangText(lang, "Dificultad (SLA):", "Difficulty (SLA):"),
                       diffVal, diff == 2 ? kRedDanger : (diff == 0 ? kGreenOnline : kActiveBlue),
                       SystemOptionKind::DifficultyMode);

        drawSettingRow(1, PickLangText(lang, "Guardado Automático:", "Auto-Save:"),
                       std::string(game.IsAutoSaveEnabled()
                           ? PickLangText(lang, "ACTIVADO", "ENABLED")
                           : PickLangText(lang, "DESACTIVADO", "DISABLED")),
                       game.IsAutoSaveEnabled() ? kGreenOnline : ColorRGBA{71, 85, 105, 255},
                       SystemOptionKind::AutoSaveEnabled);

        drawSettingRow(2, PickLangText(lang, "Cierre de Tickets:", "Ticket Closing:"),
                       std::string(game.IsRequireActionToClose()
                           ? PickLangText(lang, "Requiere Acción", "Require Action")
                           : PickLangText(lang, "Directo", "Direct")),
                       game.IsRequireActionToClose() ? kAmberWarning : kActiveBlue,
                       SystemOptionKind::ConfirmTicketClose);
    } else if (activeTab == 2) {
        // EN: Accessibility settings (Language, Audio/TTS, Reduce Motion, High Contrast)
        // ES: Ajustes de Accesibilidad (Idioma, Audio/TTS, Reducir Movimiento, Alto Contraste)
        drawSettingRow(0, PickLangText(lang, "Idioma / Language:", "Language / Idioma:"),
                       (lang == GameLanguage::English) ? "ENGLISH" : "ESPAÑOL",
                       kActiveBlue, SystemOptionKind::LanguageSetting);

        const bool audioOn = game.IsAudioEnabled();
        drawSettingRow(1, PickLangText(lang, "Audio y Voz TTS:", "Audio & TTS Voice:"),
                       std::string(audioOn ? PickLangText(lang, "ACTIVADO", "ENABLED")
                                           : PickLangText(lang, "SILENCIADO", "MUTED")),
                       audioOn ? kGreenOnline : kRedDanger, SystemOptionKind::AudioTtsEnabled);

        drawSettingRow(2, PickLangText(lang, "Reducir Movimiento:", "Reduce Motion:"),
                       std::string(game.IsReduceMotion()
                           ? PickLangText(lang, "ACTIVADO", "ON")
                           : PickLangText(lang, "DESACTIVADO", "OFF")),
                       game.IsReduceMotion() ? kGreenOnline : ColorRGBA{71, 85, 105, 255},
                       SystemOptionKind::ReduceMotion);

        drawSettingRow(3, PickLangText(lang, "Alto Contraste UI:", "High Contrast UI:"),
                       std::string(game.IsHighContrastUi()
                           ? PickLangText(lang, "ACTIVADO", "ON")
                           : PickLangText(lang, "DESACTIVADO", "OFF")),
                       game.IsHighContrastUi() ? kGreenOnline : ColorRGBA{71, 85, 105, 255},
                       SystemOptionKind::HighContrastUi);
    } else {
        // EN: Interface & System settings (HUD detail, Toast alerts, AI engine, Save slots)
        // ES: Ajustes de Interfaz y Sistema (Detalle HUD, Alertas Toast, Motor IA, Ranuras)
        drawSettingRow(0, PickLangText(lang, "Detalle del HUD:", "HUD Detail:"),
                       std::string(game.IsCompactHud()
                           ? PickLangText(lang, "Compacto", "Compact")
                           : PickLangText(lang, "Detallado", "Detailed")),
                       kActiveBlue, SystemOptionKind::ShowHudKpis);

        drawSettingRow(1, PickLangText(lang, "Alertas Toast:", "Toast Alerts:"),
                       std::string(game.IsShowToastAlerts()
                           ? PickLangText(lang, "ACTIVADAS", "ON")
                           : PickLangText(lang, "SILENCIADAS", "OFF")),
                       game.IsShowToastAlerts() ? kGreenOnline : ColorRGBA{71, 85, 105, 255},
                       SystemOptionKind::ShowToastAlerts);

        const bool isGlass2 = (game.GetUiThemeStyle() == UiThemeStyle::Glassmorphism2);
        drawSettingRow(2, PickLangText(lang, "Estilo de Interfaz [F6]:", "UI Style [F6]:"),
                       std::string(isGlass2 ? "GLASS 2.0" : "SNES RETRO"),
                       isGlass2 ? kActiveBlue : ColorRGBA{71, 85, 105, 255},
                       SystemOptionKind::UiThemeStyle);

        const int aiRowY = panelRect.posY + 12 + 2 * 38;
        const RectInt aiBox{panelRect.posX + 14, aiRowY, panelRect.width - 28, 32};
        canvas.FillRoundedRect(aiBox, kSnesGlobeDeepShade);
        canvas.DrawRoundedRect(aiBox, kSnesGlobeOutline);
        DrawSnesShadowText(canvas, aiBox.posX + 12, aiBox.posY + 12,
                           PickLangText(lang, "Motor IA Local (Qwen2.5-0.5B):", "Local AI Engine (Qwen2.5-0.5B):"),
                           ColorRGBA{255, 255, 255, 255});
        DrawSnesShadowText(canvas, aiBox.posX + aiBox.width - 150, aiBox.posY + 12,
                           game.IsAiModelLoaded()
                               ? PickLangText(lang, "CARGADO (Offline)", "LOADED (Offline)")
                               : PickLangText(lang, "RESPALDO", "FALLBACK"),
                           game.IsAiModelLoaded() ? ColorRGBA{134, 239, 172, 255} : kAmberWarning);

        const RectInt slotsBtn{panelRect.posX + 16, panelRect.posY + 174, panelRect.width - 32, 36};
        canvas.FillRoundedRect(slotsBtn, slotsBtn.Contains(mousePos.posX, mousePos.posY)
            ? ColorRGBA{88, 66, 148, 255} : ColorRGBA{58, 42, 108, 255});
        canvas.DrawRoundedRect(slotsBtn, ColorRGBA{167, 139, 250, 255});
        const std::string slotsLabel = std::string(PickLangText(lang, "GESTIONAR PARTIDAS (Ranura #", "MANAGE SAVE SLOTS (Slot #")) +
                                       std::to_string(game.GetActiveSaveSlot() + 1) + ")";
        const int slotsW = canvas.MeasureTextWidth(slotsLabel, 1);
        canvas.DrawText(slotsBtn.posX + (slotsBtn.width - slotsW) / 2, slotsBtn.posY + 14,
                        slotsLabel, ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{slotsBtn, UiHitTargetKind::OpenSaveSlots, 0});
    }

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? kGreenOnline : kRedDanger;
        const RectInt toastRect{kPanelX, kCanvasHeight - 28, kPanelW, 16};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 10, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }
}

void GameRenderer::RenderPcDesktop(PixelCanvas& canvas, const SupportGame& game,
                                   const PointInt mousePos,
                                   std::vector<UiHitBox>& hitBoxes) const {
    // EN: Zita OS selectable wallpaper (0=Wave, 1=Dunes)
    // ES: Fondo de pantalla seleccionable de Zita OS (0=Ola, 1=Dunas)
    const int wpIdx = std::clamp(game.GetDesktopWallpaperIndex(), 0, 1);
    const PixelImage& activeWallpaper = desktopWallpapers_[static_cast<std::size_t>(wpIdx)];
    if (activeWallpaper.IsValid()) {
        canvas.BlitImage(0, 0, activeWallpaper);
    } else {
        for (int rowY = 0; rowY < kCanvasHeight; ++rowY) {
            const int ratio = (rowY * 100) / kCanvasHeight;
            canvas.FillRect(RectInt{0, rowY, kCanvasWidth, 1},
                            ColorRGBA{static_cast<std::uint8_t>(120 - ratio / 2),
                                      static_cast<std::uint8_t>(160 - ratio),
                                      static_cast<std::uint8_t>(240 - ratio / 3), 255});
        }
    }

    // EN: Register full-screen wallpaper click target first so icons/dock/windows take priority
    // ES: Registra primero el fondo completo para que íconos/dock/ventanas tengan prioridad
    hitBoxes.push_back(UiHitBox{RectInt{0, 0, kCanvasWidth, kCanvasHeight},
                                UiHitTargetKind::DesktopWallpaperClick, 0});

    const bool blinkColon = (static_cast<int>(game.GetAnimationClockSeconds() * 2.0F) % 2) == 0;
    const auto twoDigits = [](const int val) -> std::string {
        return (val < 10 ? "0" : "") + std::to_string(val);
    };
    const std::string liveTimeStr = twoDigits(game.GetInGameHour()) + (blinkColon ? ":" : " ") +
                                    twoDigits(game.GetInGameMinute());
    const std::string liveDateStr = "D" + std::to_string(game.GetCurrentDayIndex()) + "S" +
                                    std::to_string(game.GetCurrentWeekIndex());

    // EN: Left-side retro OS desktop shortcuts (Marcaje LoG, SuperSupport, Sistema_Zita)
    // ES: Accesos directos del escritorio izquierdo (Marcaje LoG, SuperSupport, Sistema_Zita)
    const bool clockedIn = game.IsClockedInToday();
    const RectInt logIconRect{16, 18, 76, 62};
    const bool logHover = logIconRect.Contains(mousePos.posX, mousePos.posY);
    if (logHover) {
        canvas.FillRoundedRect(logIconRect, ColorRGBA{255, 255, 255, 70});
        canvas.DrawRoundedRect(logIconRect, ColorRGBA{255, 255, 255, 180});
    }
    if (logLogo36_.IsValid()) {
        canvas.BlitImage(logIconRect.posX + (logIconRect.width - logLogo36_.imageWidth) / 2,
                         logIconRect.posY + 2, logLogo36_);
    } else {
        const RectInt logBox{logIconRect.posX + 20, logIconRect.posY + 6, 36, 30};
        canvas.FillRoundedRect(logBox, clockedIn ? kGreenOnline : ColorRGBA{108, 178, 232, 255});
        canvas.DrawRoundedRect(logBox, ColorRGBA{24, 34, 52, 255});
        canvas.FillRect(RectInt{logBox.posX + 2, logBox.posY + 2, 14, 4}, ColorRGBA{255, 255, 255, 180});
        canvas.DrawText(logBox.posX + 9, logBox.posY + 12, "LoG", ColorRGBA{255, 255, 255, 255}, 1);
    }
    canvas.DrawText(logIconRect.posX + 10, logIconRect.posY + 41, "Marcaje LoG", ColorRGBA{15, 23, 42, 220}, 1);
    canvas.DrawText(logIconRect.posX + 9, logIconRect.posY + 40, "Marcaje LoG", ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(logIconRect.posX + 12, logIconRect.posY + 51,
                    clockedIn ? "MARCADO" : "PENDIENTE",
                    clockedIn ? ColorRGBA{134, 239, 172, 255} : kYellowWidget, 1);
    hitBoxes.push_back(UiHitBox{logIconRect, UiHitTargetKind::DesktopOpenLoG, 0});

    const RectInt appIconRect{16, 100, 76, 62};
    const bool appHover = appIconRect.Contains(mousePos.posX, mousePos.posY);
    if (appHover) {
        canvas.FillRoundedRect(appIconRect, ColorRGBA{255, 255, 255, 70});
        canvas.DrawRoundedRect(appIconRect, ColorRGBA{255, 255, 255, 180});
    }
    const RectInt iconBox{appIconRect.posX + 18, appIconRect.posY + 4, 40, 34};
    canvas.FillRoundedRect(iconBox, clockedIn ? ColorRGBA{56, 189, 248, 220} : ColorRGBA{100, 116, 139, 210});
    canvas.DrawRoundedRect(iconBox, ColorRGBA{255, 255, 255, 255});
    const PixelImage& activeLogo32 = GetCompanyLogo32(game.GetActiveVertical());
    if (activeLogo32.IsValid()) {
        canvas.BlitImage(iconBox.posX + 4, iconBox.posY + 1, activeLogo32);
    } else {
        canvas.DrawText(iconBox.posX + 8, iconBox.posY + 11, "SS", ColorRGBA{255, 255, 255, 255}, 2);
    }
    canvas.DrawText(appIconRect.posX + 6, appIconRect.posY + 42, "SuperSupport", ColorRGBA{15, 23, 42, 220}, 1);
    canvas.DrawText(appIconRect.posX + 5, appIconRect.posY + 41, "SuperSupport", ColorRGBA{255, 255, 255, 255}, 1);
    canvas.DrawText(appIconRect.posX + 14, appIconRect.posY + 51,
                    clockedIn ? PickLangText(game.GetLanguage(), "[Abrir]", "[Open]")
                              : PickLangText(game.GetLanguage(), "[Marca LoG]", "[Clock LoG]"),
                    clockedIn ? kYellowWidget : ColorRGBA{226, 232, 240, 255}, 1);
    hitBoxes.push_back(UiHitBox{appIconRect, UiHitTargetKind::DesktopOpenSuperSupport, 0});

    // Sistema_Zita hard drive icon + Desktop Documents folder icon
    if (desktopDiskIcon_.IsValid()) {
        canvas.BlitImage(34, 170, desktopDiskIcon_);
    } else {
        const RectInt zitaDisk{28, 174, 34, 28};
        canvas.FillRoundedRect(zitaDisk, ColorRGBA{203, 213, 225, 245});
        canvas.DrawRoundedRect(zitaDisk, ColorRGBA{51, 65, 85, 255});
    }
    canvas.DrawText(16, 207, "Sistema_Zita", ColorRGBA{15, 23, 42, 220}, 1);
    canvas.DrawText(15, 206, "Sistema_Zita", ColorRGBA{255, 255, 255, 255}, 1);

    if (desktopFolderIcon_.IsValid() && game.GetOpenDesktopApp() == DesktopAppKind::None) {
        canvas.BlitImage(108, 22, desktopFolderIcon_);
        const std::string_view folderLabel = PickLangText(game.GetLanguage(), "Carpetas", "Folders");
        canvas.DrawText(102, 57, folderLabel, ColorRGBA{15, 23, 42, 220}, 1);
        canvas.DrawText(101, 56, folderLabel, ColorRGBA{255, 255, 255, 255}, 1);
    }

    if (game.GetOpenDesktopApp() == DesktopAppKind::None) {
        // EN: Desktop Terminal shortcut icon for entering cheat commands (e.g. AMBITION)
        // ES: Ícono de Terminal en el escritorio para ingresar trucos (ej: AMBITION)
        const RectInt termHit{100, 92, 48, 48};
        const bool termHover = termHit.Contains(mousePos.posX, mousePos.posY);
        const int termY = termHover ? 94 : 96;
        if (desktopTerminalIcon_.IsValid()) {
            canvas.BlitImage(108, termY, desktopTerminalIcon_);
        } else {
            const RectInt termBox{108, termY, 32, 26};
            canvas.FillRoundedRect(termBox, termHover ? ColorRGBA{30, 41, 59, 255} : ColorRGBA{15, 23, 42, 245});
            canvas.DrawRoundedRect(termBox, termHover ? ColorRGBA{74, 222, 128, 255} : ColorRGBA{148, 163, 184, 255});
            canvas.FillRect(RectInt{termBox.posX + 1, termBox.posY + 1, termBox.width - 2, 6}, ColorRGBA{51, 65, 85, 255});
            canvas.DrawText(termBox.posX + 5, termBox.posY + 12, ">_", ColorRGBA{74, 222, 128, 255}, 1);
        }
        canvas.DrawText(103, 127, "Terminal", ColorRGBA{15, 23, 42, 220}, 1);
        canvas.DrawText(102, 126, "Terminal", termHover ? kYellowWidget : ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{termHit, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::Terminal)});

        // EN: Desktop SOP Flowcharts manual shortcut icon
        // ES: Ícono de escritorio para el Manual de SOPs con diagramas de flujo
        const RectInt sopHit{100, 152, 48, 48};
        const bool sopHover = sopHit.Contains(mousePos.posX, mousePos.posY);
        const int sopIconY = sopHover ? 154 : 156;
        const RectInt sopBox{108, sopIconY, 32, 26};
        canvas.FillRoundedRect(sopBox, sopHover ? kSnesGlobeSlotHover : kSnesGlobeSlotFill);
        canvas.DrawRoundedRect(sopBox, sopHover ? kSnesGlobeHoverSpec : kSnesGlobeSpecular);
        canvas.FillRect(RectInt{sopBox.posX + 5, sopBox.posY + 5, 10, 6}, ColorRGBA{56, 189, 248, 255});
        canvas.DrawLine(sopBox.posX + 10, sopBox.posY + 11, sopBox.posX + 10, sopBox.posY + 15, kYellowWidget);
        canvas.FillRect(RectInt{sopBox.posX + 14, sopBox.posY + 15, 12, 6}, ColorRGBA{74, 222, 128, 255});
        canvas.DrawLine(sopBox.posX + 10, sopBox.posY + 15, sopBox.posX + 14, sopBox.posY + 17, kYellowWidget);
        canvas.DrawText(109, 187, "SOPs", ColorRGBA{15, 23, 42, 220}, 1);
        canvas.DrawText(108, 186, "SOPs", sopHover ? kYellowWidget : ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{sopHit, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::SopManual)});
    }

    if (zCorpLogo48_.IsValid() && game.GetOpenDesktopApp() == DesktopAppKind::None) {
        canvas.BlitImage(28, 236, zCorpLogo48_);
        canvas.DrawText(18, 289, "Z CORP OS", ColorRGBA{15, 23, 42, 220}, 1);
        canvas.DrawText(17, 288, "Z CORP OS", ColorRGBA{255, 255, 255, 255}, 1);
    }

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? kGreenOnline : kRedDanger;
        const RectInt toastRect{140, 10, 360, 16};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawText(toastRect.posX + 10, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }

    // EN: Frosted-glass Mac-style Bottom Floating Dock (Clock, Calendar, Notes, Calculator, Email, Zbrowser, Power)
    // ES: Dock flotante inferior estilo Mac translúcido (Reloj, Calendario, Notas, Calc, Correo, Zbrowser, Apagar)
    constexpr int kDockW = 395;
    constexpr int kDockH = 44;
    const int dockX = (kCanvasWidth - kDockW) / 2;
    const int dockY = kCanvasHeight - kDockH - 8;
    const RectInt dockRect{dockX, dockY, kDockW, kDockH};
    canvas.FillRoundedRect(RectInt{dockRect.posX + 2, dockRect.posY + 2, dockRect.width, dockRect.height},
                           ColorRGBA{15, 23, 42, 95});
    canvas.FillRoundedRect(dockRect, ColorRGBA{228, 232, 248, 215});
    canvas.DrawRoundedRect(dockRect, ColorRGBA{255, 255, 255, 240});

    // Live clock widget on the left of the bottom dock
    const RectInt dockClockBtn{dockX + 8, dockY + 5, 52, 34};
    canvas.FillRoundedRect(dockClockBtn, ColorRGBA{248, 250, 252, 235});
    canvas.DrawRoundedRect(dockClockBtn, ColorRGBA{148, 163, 184, 255});
    canvas.DrawText(dockClockBtn.posX + 11, dockClockBtn.posY + 6, liveTimeStr, ColorRGBA{15, 23, 42, 255}, 1);
    canvas.DrawText(dockClockBtn.posX + 11, dockClockBtn.posY + 19, liveDateStr, kActiveBlue, 1);
    hitBoxes.push_back(UiHitBox{dockClockBtn, UiHitTargetKind::DesktopOpenApp,
                                static_cast<int>(DesktopAppKind::Calendar)});

    const DesktopAppKind openApp = game.GetOpenDesktopApp();
    struct DockAppItem {
        DesktopAppKind kind;
        std::string_view label;
        ColorRGBA accent;
    };
    const std::array<DockAppItem, 5> kDockApps = {{
        {DesktopAppKind::Calendar,   "Cal",   ColorRGBA{56, 189, 248, 255}},
        {DesktopAppKind::Notes,      "Notas", ColorRGBA{250, 204, 21, 255}},
        {DesktopAppKind::Calculator, "Calc",  ColorRGBA{52, 211, 153, 255}},
        {DesktopAppKind::Email,      "Mail",  ColorRGBA{244, 63, 94, 255}},
        {DesktopAppKind::Browser,    "Web",   ColorRGBA{14, 165, 233, 255}}
    }};
    for (int idx = 0; idx < 5; ++idx) {
        const DockAppItem& item = kDockApps[static_cast<std::size_t>(idx)];
        const RectInt btn{dockX + 66 + idx * 52, dockY + 5, 46, 34};
        const bool isActive = (openApp == item.kind);
        const bool isHover = btn.Contains(mousePos.posX, mousePos.posY);
        if (idx < 5 && dockAppIcons_[static_cast<std::size_t>(idx)].IsValid()) {
            const PixelImage& appIcon = dockAppIcons_[static_cast<std::size_t>(idx)];
            const int iconX = btn.posX + (btn.width - appIcon.imageWidth) / 2;
            const int iconY = btn.posY + (btn.height - appIcon.imageHeight) / 2 - (isHover ? 2 : 0);
            canvas.BlitImage(iconX, iconY, appIcon);
            if (item.kind == DesktopAppKind::Email) {
                const int unread = game.GetUnreadEmailCount();
                if (unread > 0) {
                    canvas.FillCircle(iconX + appIcon.imageWidth - 2, iconY + 3, 5, ColorRGBA{220, 38, 38, 255});
                    canvas.DrawText(iconX + appIcon.imageWidth - 4, iconY, std::to_string(std::min(9, unread)),
                                    ColorRGBA{255, 255, 255, 255}, 1);
                }
            }
        } else if (item.kind == DesktopAppKind::Email) {
            // EN: Crisp hi-bit envelope icon for Z-Mail in the dock
            // ES: Ícono pixel art de sobre para Z-Mail en el dock
            const int envX = btn.posX + 11;
            const int envY = btn.posY + 7 - (isHover ? 2 : 0);
            canvas.FillRoundedRect(RectInt{envX, envY, 24, 18}, ColorRGBA{244, 63, 94, 255});
            canvas.FillRoundedRect(RectInt{envX + 2, envY + 2, 20, 14}, ColorRGBA{255, 255, 255, 255});
            canvas.DrawLine(envX + 2, envY + 3, envX + 12, envY + 10, ColorRGBA{225, 29, 72, 255});
            canvas.DrawLine(envX + 21, envY + 3, envX + 12, envY + 10, ColorRGBA{225, 29, 72, 255});
            const int unread = game.GetUnreadEmailCount();
            if (unread > 0) {
                canvas.FillCircle(envX + 22, envY + 2, 5, ColorRGBA{220, 38, 38, 255});
                canvas.DrawText(envX + 20, envY - 1, std::to_string(std::min(9, unread)),
                                ColorRGBA{255, 255, 255, 255}, 1);
            }
        } else if (item.kind == DesktopAppKind::Browser) {
            // EN: Crisp hi-bit globe icon for Zbrowser in the dock
            // ES: Ícono pixel art de globo para Zbrowser en el dock
            const int cx = btn.posX + 23;
            const int cy = btn.posY + 16 - (isHover ? 2 : 0);
            canvas.FillCircle(cx, cy, 11, ColorRGBA{14, 165, 233, 255});
            canvas.FillCircle(cx, cy, 9, ColorRGBA{56, 189, 248, 255});
            canvas.DrawLine(cx - 9, cy, cx + 9, cy, ColorRGBA{224, 242, 254, 255});
            canvas.DrawLine(cx, cy - 9, cx, cy + 9, ColorRGBA{224, 242, 254, 255});
            canvas.DrawText(cx - 3, cy - 4, "Z", ColorRGBA{15, 23, 42, 255}, 1);
        } else {
            canvas.FillRoundedRect(RectInt{btn.posX + 11, btn.posY + 5, 24, 24}, item.accent);
        }
        if (isActive) {
            canvas.FillCircle(btn.posX + btn.width / 2, btn.posY + btn.height - 1, 1, kActiveBlue);
        }
        hitBoxes.push_back(UiHitBox{btn, UiHitTargetKind::DesktopOpenApp, static_cast<int>(item.kind)});
    }

    // Vertical divider before Power Off button
    canvas.FillRect(RectInt{dockX + 328, dockY + 8, 1, kDockH - 16}, ColorRGBA{148, 163, 184, 255});

    // Power Off button on the right side of the bottom dock
    const RectInt dockPowerBtn{dockX + 335, dockY + 5, 52, 34};
    const bool dockPowerHover = dockPowerBtn.Contains(mousePos.posX, mousePos.posY);
    if (dockPowerIcon_.IsValid()) {
        if (dockPowerHover) {
            canvas.FillRoundedRect(dockPowerBtn, ColorRGBA{254, 202, 202, 120});
        }
        const int pwrX = dockPowerBtn.posX + (dockPowerBtn.width - dockPowerIcon_.imageWidth) / 2;
        const int pwrY = dockPowerBtn.posY + (dockPowerBtn.height - dockPowerIcon_.imageHeight) / 2 -
                         (dockPowerHover ? 2 : 0);
        canvas.BlitImage(pwrX, pwrY, dockPowerIcon_);
    } else {
        canvas.FillRoundedRect(dockPowerBtn, dockPowerHover ? ColorRGBA{220, 38, 38, 255} : kRedDanger);
        canvas.DrawRoundedRect(dockPowerBtn, ColorRGBA{254, 202, 202, 255});
        canvas.DrawText(dockPowerBtn.posX + 10, dockPowerBtn.posY + 13,
                        PickLangText(game.GetLanguage(), "Apagar", "Power"),
                        ColorRGBA{255, 255, 255, 255}, 1);
    }
    hitBoxes.push_back(UiHitBox{dockPowerBtn, UiHitTargetKind::DesktopPowerOffPc, 0});

    // EN: Render active floating desktop mini-application window
    // ES: Renderiza la ventana flotante de la miniaplicación activa en el escritorio
    if (openApp == DesktopAppKind::Calendar) {
        const RectInt winRect{144, 26, 422, 272};
        canvas.FillRoundedRect(winRect, ColorRGBA{248, 250, 252, 255});
        canvas.DrawRoundedRect(winRect, kActiveBlue);
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24}, kNavySidebar);
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9, "CALENDARIO Y EVENTOS",
                        ColorRGBA{255, 255, 255, 255}, 1);
        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        const int calY = game.GetCalendarYear();
        const int calM = game.GetCalendarMonth();
        const int calD = game.GetCalendarSelectedDay();
        static constexpr std::array<std::string_view, 12> kMonthNames = {
            "Ene", "Feb", "Mar", "Abr", "May", "Jun", "Jul", "Ago", "Sep", "Oct", "Nov", "Dic"
        };

        // Year & Month navigation bar
        const int navY = winRect.posY + 32;
        const RectInt prevYearBtn{winRect.posX + 10, navY, 22, 18};
        const RectInt nextYearBtn{winRect.posX + 78, navY, 22, 18};
        const RectInt prevMonthBtn{winRect.posX + 114, navY, 20, 18};
        const RectInt nextMonthBtn{winRect.posX + 178, navY, 20, 18};
        for (const auto& [btn, lbl, kind, delta] : {
                std::tuple{prevYearBtn, "<<", UiHitTargetKind::DesktopCalNavYear, -1},
                std::tuple{nextYearBtn, ">>", UiHitTargetKind::DesktopCalNavYear, 1},
                std::tuple{prevMonthBtn, "<", UiHitTargetKind::DesktopCalNavMonth, -1},
                std::tuple{nextMonthBtn, ">", UiHitTargetKind::DesktopCalNavMonth, 1}}) {
            canvas.FillRoundedRect(btn, btn.Contains(mousePos.posX, mousePos.posY) ? kSkyPillBg : kChatBg);
            canvas.DrawRoundedRect(btn, kBorderGray);
            canvas.DrawText(btn.posX + 5, btn.posY + 5, lbl, kTextDark, 1);
            hitBoxes.push_back(UiHitBox{btn, kind, delta});
        }
        canvas.DrawText(winRect.posX + 38, navY + 5, std::to_string(calY), kTextDark, 1);
        canvas.DrawText(winRect.posX + 144, navY + 5,
                        kMonthNames[static_cast<std::size_t>(std::clamp(calM, 1, 12) - 1)], kTextDark, 1);

        // 7x6 Gregorian calendar grid (Monday-first)
        static constexpr std::array<std::string_view, 7> kDayCols = {
            "Lu", "Ma", "Mi", "Ju", "Vi", "Sa", "Do"
        };
        const int gridX = winRect.posX + 10;
        const int gridY = navY + 26;
        for (int col = 0; col < 7; ++col) {
            canvas.DrawText(gridX + col * 27 + 6, gridY, kDayCols[static_cast<std::size_t>(col)], kTextMuted, 1);
        }
        auto daysInMonth = [](const int yr, const int mo) -> int {
            static constexpr std::array<int, 12> kMd = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
            if (mo == 2) {
                const bool leap = ((yr % 4 == 0) && (yr % 100 != 0)) || (yr % 400 == 0);
                return leap ? 29 : 28;
            }
            return kMd[static_cast<std::size_t>(mo - 1)];
        };
        auto mondayFirstDow = [](int yr, const int mo, const int dy) -> int {
            static constexpr std::array<int, 12> kSak = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
            if (mo < 3) {
                yr -= 1;
            }
            const int sunZero = (yr + yr / 4 - yr / 100 + yr / 400 + kSak[static_cast<std::size_t>(mo - 1)] + dy) % 7;
            return (sunZero + 6) % 7;
        };
        const int firstOffset = mondayFirstDow(calY, calM, 1);
        const int monthDays = daysInMonth(calY, calM);
        const auto& calEvents = game.GetCalendarEvents();
        const std::time_t rawCalNow = std::time(nullptr);
        std::tm localNow{};
        if (const std::tm* tmPtr = std::localtime(&rawCalNow); tmPtr != nullptr) {
            localNow = *tmPtr;
        }
        for (int dayNum = 1; dayNum <= monthDays; ++dayNum) {
            const int slot = firstOffset + (dayNum - 1);
            const int col = slot % 7;
            const int row = slot / 7;
            const RectInt dayCell{gridX + col * 27, gridY + 14 + row * 28, 25, 25};
            const bool isSelected = (dayNum == calD);
            const bool isTodayReal = (calY == (localNow.tm_year + 1900) &&
                                      calM == (localNow.tm_mon + 1) &&
                                      dayNum == localNow.tm_mday);
            bool hasEvent = false;
            for (const auto& ev : calEvents) {
                if (ev.year == calY && ev.month == calM && ev.day == dayNum) {
                    hasEvent = true;
                    break;
                }
            }
            canvas.FillRoundedRect(dayCell, isSelected ? kActiveBlue
                                                       : (isTodayReal ? ColorRGBA{220, 252, 231, 255} : ColorRGBA{255, 255, 255, 255}));
            canvas.DrawRoundedRect(dayCell, isSelected ? kYellowWidget : (hasEvent ? kGreenOnline : kBorderGray));
            canvas.DrawText(dayCell.posX + (dayNum < 10 ? 9 : 6), dayCell.posY + 7,
                            std::to_string(dayNum),
                            isSelected ? ColorRGBA{255, 255, 255, 255} : kTextDark, 1);
            if (hasEvent) {
                canvas.FillCircle(dayCell.posX + 20, dayCell.posY + 5, 2, kYellowWidget);
            }
            hitBoxes.push_back(UiHitBox{dayCell, UiHitTargetKind::DesktopCalSelectDay, dayNum});
        }

        // Right-side Events panel for selected date
        const RectInt evPanel{winRect.posX + 208, navY, 204, 224};
        canvas.FillRoundedRect(evPanel, ColorRGBA{255, 255, 255, 255});
        canvas.DrawRoundedRect(evPanel, kBorderGray);
        const std::string selDateStr = twoDigits(calD) + "/" + twoDigits(calM) + "/" + std::to_string(calY);
        canvas.DrawText(evPanel.posX + 8, evPanel.posY + 8,
                        std::string(PickLangText(game.GetLanguage(), "Eventos ", "Events ")) + selDateStr, kTextDark, 1);

        const bool blink = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F;
        const RectInt evInput{evPanel.posX + 8, evPanel.posY + 24, 152, 20};
        canvas.FillRoundedRect(evInput, kChatBg);
        canvas.DrawRoundedRect(evInput, kActiveBlue);
        const std::string evDraftDisp = game.GetCalendarEventDraft().empty()
            ? (blink ? std::string("|") : std::string(PickLangText(game.GetLanguage(), "Nuevo evento...", "New event...")))
            : (game.GetCalendarEventDraft() + (blink ? "|" : ""));
        canvas.DrawText(evInput.posX + 5, evInput.posY + 6,
                        TruncateLabel(evDraftDisp, 22),
                        game.GetCalendarEventDraft().empty() ? kTextMuted : kTextDark, 1);

        const RectInt addEvBtn{evInput.posX + evInput.width + 4, evInput.posY, 32, 20};
        canvas.FillRoundedRect(addEvBtn, kGreenOnline);
        canvas.DrawText(addEvBtn.posX + 12, addEvBtn.posY + 6, "+", ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{addEvBtn, UiHitTargetKind::DesktopCalAddEvent, 0});

        int evRowY = evPanel.posY + 52;
        for (std::size_t evIdx = 0; evIdx < calEvents.size() && evRowY + 20 <= evPanel.posY + evPanel.height - 6; ++evIdx) {
            const auto& ev = calEvents[evIdx];
            if (ev.year != calY || ev.month != calM || ev.day != calD) {
                continue;
            }
            const RectInt rowBox{evPanel.posX + 8, evRowY, evPanel.width - 16, 20};
            canvas.FillRoundedRect(rowBox, kSkyPillBg);
            canvas.DrawText(rowBox.posX + 6, rowBox.posY + 6, TruncateLabel(ev.title, 22), kTextDark, 1);
            const RectInt delBtn{rowBox.posX + rowBox.width - 18, rowBox.posY + 2, 14, 16};
            canvas.FillRoundedRect(delBtn, kRedDanger);
            canvas.DrawText(delBtn.posX + 4, delBtn.posY + 4, "x", ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{delBtn, UiHitTargetKind::DesktopCalDeleteEvent, static_cast<int>(evIdx)});
            evRowY += 24;
        }
    } else if (openApp == DesktopAppKind::Notes) {
        const RectInt winRect{166, 48, 380, 254};
        canvas.FillRoundedRect(winRect, ColorRGBA{254, 252, 232, 255});
        canvas.DrawRoundedRect(winRect, kYellowWidget);
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24}, kNavySidebar);
        const GameLanguage lang = game.GetLanguage();
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9,
                        PickLangText(lang, "NOTAS DEL ESCRITORIO", "DESKTOP NOTES"),
                        ColorRGBA{255, 255, 255, 255}, 1);
        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        const bool blink = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F;
        const RectInt noteInput{winRect.posX + 12, winRect.posY + 34, 290, 22};
        canvas.FillRoundedRect(noteInput, ColorRGBA{255, 255, 255, 255});
        canvas.DrawRoundedRect(noteInput, kActiveBlue);
        const std::string noteDisp = game.GetDesktopNoteDraft().empty()
            ? (blink ? "|" : std::string(PickLangText(lang, "Escribe una nota y presiona Enter...", "Write a note and press Enter...")))
            : (game.GetDesktopNoteDraft() + (blink ? "|" : ""));
        canvas.DrawText(noteInput.posX + 6, noteInput.posY + 7,
                        TruncateLabel(noteDisp, 42),
                        game.GetDesktopNoteDraft().empty() ? kTextMuted : kTextDark, 1);

        const RectInt addNoteBtn{noteInput.posX + noteInput.width + 6, noteInput.posY, 60, 22};
        canvas.FillRoundedRect(addNoteBtn, kGreenOnline);
        canvas.DrawText(addNoteBtn.posX + 10, addNoteBtn.posY + 7,
                        PickLangText(lang, "Guardar", "Save"), ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{addNoteBtn, UiHitTargetKind::DesktopNoteAdd, 0});

        const auto& notes = game.GetDesktopNotes();
        int noteY = winRect.posY + 66;
        for (std::size_t noteIdx = 0; noteIdx < notes.size() && noteY + 22 <= winRect.posY + winRect.height - 8; ++noteIdx) {
            const RectInt rowBox{winRect.posX + 12, noteY, winRect.width - 24, 22};
            canvas.FillRoundedRect(rowBox, ColorRGBA{255, 255, 255, 255});
            canvas.DrawRoundedRect(rowBox, ColorRGBA{226, 232, 240, 255});
            canvas.DrawText(rowBox.posX + 8, rowBox.posY + 7, TruncateLabel(notes[noteIdx], 44), kTextDark, 1);
            const RectInt delBtn{rowBox.posX + rowBox.width - 20, rowBox.posY + 3, 16, 16};
            canvas.FillRoundedRect(delBtn, kRedDanger);
            canvas.DrawText(delBtn.posX + 5, delBtn.posY + 4, "x", ColorRGBA{255, 255, 255, 255}, 1);
            hitBoxes.push_back(UiHitBox{delBtn, UiHitTargetKind::DesktopNoteDelete, static_cast<int>(noteIdx)});
            noteY += 26;
        }
    } else if (openApp == DesktopAppKind::Calculator) {
        const RectInt winRect{252, 48, 212, 256};
        canvas.FillRoundedRect(winRect, ColorRGBA{30, 41, 59, 255});
        canvas.DrawRoundedRect(winRect, ColorRGBA{52, 211, 153, 255});
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24}, ColorRGBA{15, 23, 42, 255});
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9, "CALCULADORA", ColorRGBA{255, 255, 255, 255}, 1);
        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        const RectInt lcdRect{winRect.posX + 12, winRect.posY + 32, winRect.width - 24, 34};
        canvas.FillRoundedRect(lcdRect, ColorRGBA{15, 23, 42, 255});
        canvas.DrawRoundedRect(lcdRect, ColorRGBA{71, 85, 105, 255});
        const std::string& calcText = game.GetCalculatorDisplay();
        const int textW = canvas.MeasureTextWidth(calcText, 2);
        canvas.DrawText(lcdRect.posX + lcdRect.width - textW - 8, lcdRect.posY + 10,
                        calcText, ColorRGBA{110, 231, 183, 255}, 2);

        static constexpr std::array<std::array<char, 4>, 5> kKeys = {{
            {'C', 'B', '/', '*'},
            {'7', '8', '9', '-'},
            {'4', '5', '6', '+'},
            {'1', '2', '3', '='},
            {'0', '.', '=', ' '}
        }};
        for (int row = 0; row < 5; ++row) {
            for (int col = 0; col < 4; ++col) {
                const char key = kKeys[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
                if (key == ' ' || (row == 4 && col == 2)) {
                    continue;
                }
                const int w = (row == 4 && col == 0) ? 92 : 44;
                const int x = winRect.posX + 12 + col * 48;
                const int y = winRect.posY + 74 + row * 34;
                const RectInt keyRect{x, y, w, 30};
                const bool hover = keyRect.Contains(mousePos.posX, mousePos.posY);
                const bool isOp = (key == '+' || key == '-' || key == '*' || key == '/' || key == '=');
                const ColorRGBA bg = (key == 'C' || key == 'B')
                    ? (hover ? ColorRGBA{220, 38, 38, 255} : kRedDanger)
                    : (isOp ? (hover ? kActiveBlueHover : kActiveBlue)
                            : (hover ? ColorRGBA{71, 85, 105, 255} : ColorRGBA{51, 65, 85, 255}));
                canvas.FillRoundedRect(keyRect, bg);
                canvas.DrawRoundedRect(keyRect, ColorRGBA{100, 116, 139, 255});
                const std::string lbl = (key == 'B') ? "<-" : std::string(1, key);
                canvas.DrawText(keyRect.posX + (w / 2) - 4, keyRect.posY + 11, lbl,
                                ColorRGBA{255, 255, 255, 255}, 1);
                hitBoxes.push_back(UiHitBox{keyRect, UiHitTargetKind::DesktopCalcButton, static_cast<int>(key)});
            }
        }
    } else if (openApp == DesktopAppKind::Email) {
        // EN: Z-Mail desktop inbox window (payments, company notices, urban news)
        // ES: Ventana de correo Z-Mail (pagos, avisos de empresa y noticias urbanas)
        const GameLanguage lang = game.GetLanguage();
        const RectInt winRect{112, 24, 468, 274};
        canvas.FillRoundedRect(winRect, ColorRGBA{248, 250, 252, 255});
        canvas.DrawRoundedRect(winRect, ColorRGBA{225, 29, 72, 255});
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24},
                        ColorRGBA{136, 19, 55, 255});
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9,
                        PickLangText(lang, "Z-MAIL - BANDEJA DE ENTRADA", "Z-MAIL - INBOX"),
                        ColorRGBA{255, 255, 255, 255}, 1);
        const TeamLeaderProfile& teamLeader = game.GetAssignedTeamLeader();
        canvas.DrawText(winRect.posX + 205, winRect.posY + 9,
                        std::string("TL: ") + std::string(teamLeader.fullName),
                        ColorRGBA{254, 205, 211, 255}, 1);

        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        const int listW = 182;
        canvas.FillRect(RectInt{winRect.posX + listW, winRect.posY + 25, 1, winRect.height - 26},
                        kBorderGray);

        const auto& emails = game.GetInboxEmails();
        const int maxRows = 7;
        for (int idx = 0; idx < static_cast<int>(emails.size()) && idx < maxRows; ++idx) {
            const DesktopEmailMessage& mail = emails[static_cast<std::size_t>(idx)];
            const RectInt rowRect{winRect.posX + 4, winRect.posY + 29 + idx * 34, listW - 8, 32};
            const bool isSel = (game.GetSelectedEmailIndex() == idx);
            const bool hover = rowRect.Contains(mousePos.posX, mousePos.posY);

            canvas.FillRoundedRect(rowRect,
                                   isSel ? ColorRGBA{254, 226, 226, 255}
                                         : (hover ? ColorRGBA{241, 245, 249, 255}
                                                  : ColorRGBA{255, 255, 255, 255}));
            canvas.DrawRoundedRect(rowRect, isSel ? ColorRGBA{225, 29, 72, 255} : kBorderGray);

            if (!mail.isRead) {
                canvas.FillCircle(rowRect.posX + 7, rowRect.posY + 10, 3, ColorRGBA{225, 29, 72, 255});
            }
            const ColorRGBA catColor = (mail.category == EmailCategory::Payment)
                ? kGreenOnline
                : ((mail.category == EmailCategory::News) ? kAmberWarning : kActiveBlue);
            const std::string_view catTag = (mail.category == EmailCategory::Payment)
                ? "$"
                : ((mail.category == EmailCategory::News) ? "N" : "Z");
            canvas.FillRoundedRect(RectInt{rowRect.posX + rowRect.width - 16, rowRect.posY + 4, 12, 11}, catColor);
            canvas.DrawText(rowRect.posX + rowRect.width - 13, rowRect.posY + 6, catTag,
                            ColorRGBA{255, 255, 255, 255}, 1);

            canvas.DrawText(rowRect.posX + 14, rowRect.posY + 5,
                            TruncateLabel(mail.senderName, 20), kTextDark, 1);
            canvas.DrawText(rowRect.posX + 8, rowRect.posY + 18,
                            TruncateLabel(mail.subjectLine, 24), kTextMuted, 1);
            hitBoxes.push_back(UiHitBox{rowRect, UiHitTargetKind::EmailSelectMessage, idx});
        }

        const int bodyX = winRect.posX + listW + 10;
        const int bodyW = winRect.width - listW - 18;
        if (!emails.empty()) {
            const int selIdx = std::clamp(game.GetSelectedEmailIndex(), 0, static_cast<int>(emails.size()) - 1);
            const DesktopEmailMessage& mail = emails[static_cast<std::size_t>(selIdx)];
            canvas.DrawText(bodyX, winRect.posY + 34,
                            std::string(PickLangText(lang, "De: ", "From: ")) + mail.senderName +
                                " (" + mail.dateLabel + ")",
                            kTextMuted, 1);
            canvas.DrawText(bodyX, winRect.posY + 48, TruncateLabel(mail.subjectLine, 42), kTextDark, 1);
            canvas.FillRect(RectInt{bodyX, winRect.posY + 61, bodyW, 1}, kBorderGray);
            canvas.DrawWrappedText(bodyX, winRect.posY + 70, bodyW, mail.bodyText, kTextDark, 3);

            if (mail.paymentAmount > 0) {
                const RectInt payBtn{bodyX, winRect.posY + winRect.height - 36, 156, 24};
                if (mail.paymentClaimed) {
                    canvas.FillRoundedRect(payBtn, ColorRGBA{226, 232, 240, 255});
                    canvas.DrawRoundedRect(payBtn, kBorderGray);
                    canvas.DrawText(payBtn.posX + 12, payBtn.posY + 8,
                                    std::string(PickLangText(lang, "Pago cobrado ($", "Claimed ($")) +
                                        std::to_string(mail.paymentAmount) + ")",
                                    kTextMuted, 1);
                } else {
                    const bool payHover = payBtn.Contains(mousePos.posX, mousePos.posY);
                    canvas.FillRoundedRect(payBtn, payHover ? ColorRGBA{21, 128, 61, 255} : kGreenOnline);
                    canvas.DrawText(payBtn.posX + 18, payBtn.posY + 8,
                                    std::string(PickLangText(lang, "Cobrar $", "Claim $")) +
                                        std::to_string(mail.paymentAmount),
                                    ColorRGBA{255, 255, 255, 255}, 1);
                    hitBoxes.push_back(UiHitBox{payBtn, UiHitTargetKind::EmailClaimPayment, selIdx});
                }
            }
        }
    } else if (openApp == DesktopAppKind::Browser) {
        // EN: Zbrowser web browser window for city and Z-Corp company websites
        // ES: Ventana del navegador web Zbrowser para sitios de la ciudad y la empresa
        const GameLanguage lang = game.GetLanguage();
        const RectInt winRect{96, 22, 488, 278};
        canvas.FillRoundedRect(winRect, ColorRGBA{248, 250, 252, 255});
        canvas.DrawRoundedRect(winRect, ColorRGBA{14, 165, 233, 255});
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24},
                        ColorRGBA{12, 74, 110, 255});
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9,
                        "ZBROWSER - WEB", ColorRGBA{255, 255, 255, 255}, 1);

        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        const auto sites = GetZbrowserSites();
        const int selSite = std::clamp(
            game.GetSelectedBrowserSiteIndex(), 0, static_cast<int>(sites.size()) - 1);
        const BrowserSitePage& activeSite = sites[static_cast<std::size_t>(selSite)];

        // URL Address Bar
        const RectInt urlBar{winRect.posX + 8, winRect.posY + 29, winRect.width - 16, 18};
        canvas.FillRoundedRect(urlBar, ColorRGBA{226, 232, 240, 255});
        canvas.DrawRoundedRect(urlBar, kBorderGray);
        canvas.DrawText(urlBar.posX + 8, urlBar.posY + 5,
                        std::string("https://") + std::string(activeSite.urlAddress),
                        ColorRGBA{15, 23, 42, 255}, 1);

        // Left Bookmarks Sidebar
        const int navW = 132;
        canvas.FillRect(RectInt{winRect.posX + navW, winRect.posY + 51, 1, winRect.height - 52},
                        kBorderGray);
        for (int idx = 0; idx < static_cast<int>(sites.size()); ++idx) {
            const BrowserSitePage& siteItem = sites[static_cast<std::size_t>(idx)];
            const RectInt tabRect{winRect.posX + 6, winRect.posY + 55 + idx * 32, navW - 12, 28};
            const bool isSel = (idx == selSite);
            const bool hover = tabRect.Contains(mousePos.posX, mousePos.posY);
            canvas.FillRoundedRect(tabRect,
                                   isSel ? ColorRGBA{224, 242, 254, 255}
                                         : (hover ? ColorRGBA{241, 245, 249, 255}
                                                  : ColorRGBA{255, 255, 255, 255}));
            canvas.DrawRoundedRect(tabRect, isSel ? ColorRGBA{14, 165, 233, 255} : kBorderGray);
            canvas.FillRect(RectInt{tabRect.posX + 2, tabRect.posY + 4, 3, tabRect.height - 8},
                            siteItem.isCompanySite ? kActiveBlue : kGreenOnline);
            canvas.DrawText(tabRect.posX + 9, tabRect.posY + 5,
                            PickLangText(lang, siteItem.spanishTabLabel, siteItem.englishTabLabel),
                            kTextDark, 1);
            canvas.DrawText(tabRect.posX + 9, tabRect.posY + 16,
                            siteItem.isCompanySite
                                ? PickLangText(lang, "Empresa", "Company")
                                : PickLangText(lang, "Ciudad", "City"),
                            kTextMuted, 1);
            hitBoxes.push_back(UiHitBox{tabRect, UiHitTargetKind::BrowserSelectSite, idx});
        }

        // Main Website Viewport
        const int pageX = winRect.posX + navW + 12;
        const int pageW = winRect.width - navW - 22;
        const RectInt badgeRect{pageX, winRect.posY + 55, 62, 13};
        canvas.FillRoundedRect(badgeRect, activeSite.isCompanySite ? kActiveBlue : kGreenOnline);
        canvas.DrawText(badgeRect.posX + 8, badgeRect.posY + 3,
                        activeSite.isCompanySite
                            ? PickLangText(lang, "EMPRESA", "COMPANY")
                            : PickLangText(lang, "CIUDAD", "CITY"),
                        ColorRGBA{255, 255, 255, 255}, 1);

        canvas.DrawText(pageX, winRect.posY + 75,
                        PickLangText(lang, activeSite.spanishTitle, activeSite.englishTitle),
                        ColorRGBA{15, 23, 42, 255}, 1);
        canvas.FillRect(RectInt{pageX, winRect.posY + 89, pageW, 1}, kBorderGray);
        canvas.DrawWrappedText(pageX, winRect.posY + 98, pageW,
                               PickLangText(lang, activeSite.spanishBody, activeSite.englishBody),
                               kTextDark, 3);

        if (selSite == 1) {
            const TeamLeaderProfile& activeTl = game.GetAssignedTeamLeader();
            const RectInt tlCard{pageX, winRect.posY + 188, pageW, 38};
            canvas.FillRoundedRect(tlCard, ColorRGBA{224, 242, 254, 255});
            canvas.DrawRoundedRect(tlCard, ColorRGBA{14, 165, 233, 255});
            canvas.DrawText(tlCard.posX + 8, tlCard.posY + 7,
                            std::string(PickLangText(lang, "Tu Team Leader: ", "Your Team Leader: ")) +
                                std::string(activeTl.fullName),
                            kTextDark, 1);
            canvas.DrawText(tlCard.posX + 8, tlCard.posY + 21,
                            std::string(PickLangText(lang, "Especialidad: ", "Specialty: ")) +
                                std::string(PickLangText(lang, activeTl.spanishSpecialty, activeTl.englishSpecialty)),
                            kActiveBlue, 1);
        }
    }

    // EN: Floating wallpaper context menu opened by left-clicking on the desktop background
    // ES: Menú flotante del escritorio abierto al hacer clic izquierdo sobre el fondo de pantalla
    if (game.IsDesktopMenuOpen()) {
        const GameLanguage lang = game.GetLanguage();
        constexpr int kMenuW = 192;
        constexpr int kMenuH = 104;
        const PointInt rawPos = game.GetDesktopMenuPos();
        const int menuX = std::clamp(rawPos.posX, 8, kCanvasWidth - kMenuW - 8);
        const int menuY = std::clamp(rawPos.posY, 8, kCanvasHeight - kMenuH - 58);
        const RectInt menuRect{menuX, menuY, kMenuW, kMenuH};

        canvas.FillRoundedRect(RectInt{menuRect.posX + 2, menuRect.posY + 2, menuRect.width, menuRect.height},
                               ColorRGBA{15, 23, 42, 120});
        canvas.FillRoundedRect(menuRect, ColorRGBA{248, 250, 252, 245});
        canvas.DrawRoundedRect(menuRect, ColorRGBA{148, 163, 184, 255});
        canvas.FillRect(RectInt{menuRect.posX + 1, menuRect.posY + 1, menuRect.width - 2, 18}, kNavySidebar);
        canvas.DrawText(menuRect.posX + 8, menuRect.posY + 6,
                        PickLangText(lang, "Opciones de Fondo", "Wallpaper Options"),
                        ColorRGBA{255, 255, 255, 255}, 1);

        struct DesktopMenuOption {
            std::string_view label;
            UiHitTargetKind targetKind;
            int payloadValue;
            bool isSelected;
        };
        const int currentWp = game.GetDesktopWallpaperIndex();
        const std::array<DesktopMenuOption, 4> kMenuRows = {{
            {PickLangText(lang, "Fondo 1: Ola Azul-Rosa", "Wallpaper 1: Blue-Pink"),
             UiHitTargetKind::DesktopSelectWallpaper, 0, currentWp == 0},
            {PickLangText(lang, "Fondo 2: Dunas Neon", "Wallpaper 2: Neon Dunes"),
             UiHitTargetKind::DesktopSelectWallpaper, 1, currentWp == 1},
            {PickLangText(lang, "Abrir Notas", "Open Notes"),
             UiHitTargetKind::DesktopOpenApp, static_cast<int>(DesktopAppKind::Notes), false},
            {PickLangText(lang, "Abrir Calendario", "Open Calendar"),
             UiHitTargetKind::DesktopOpenApp, static_cast<int>(DesktopAppKind::Calendar), false}
        }};

        for (int rowIdx = 0; rowIdx < 4; ++rowIdx) {
            const DesktopMenuOption& opt = kMenuRows[static_cast<std::size_t>(rowIdx)];
            const RectInt rowRect{menuRect.posX + 4, menuRect.posY + 22 + rowIdx * 20, menuRect.width - 8, 18};
            const bool hover = rowRect.Contains(mousePos.posX, mousePos.posY);
            if (hover) {
                canvas.FillRoundedRect(rowRect, kActiveBlue);
            } else if (opt.isSelected) {
                canvas.FillRoundedRect(rowRect, ColorRGBA{219, 234, 254, 255});
            }
            if (opt.isSelected) {
                canvas.FillCircle(rowRect.posX + 8, rowRect.posY + 9, 2,
                                  hover ? ColorRGBA{255, 255, 255, 255} : kActiveBlue);
            }
            canvas.DrawText(rowRect.posX + 16, rowRect.posY + 5, opt.label,
                            hover ? ColorRGBA{255, 255, 255, 255} : kTextDark, 1);
            hitBoxes.push_back(UiHitBox{rowRect, opt.targetKind, opt.payloadValue});
        }
    } else if (openApp == DesktopAppKind::Terminal) {
        const GameLanguage lang = game.GetLanguage();
        const RectInt winRect{144, 34, 422, 256};
        canvas.FillRoundedRect(RectInt{winRect.posX + 3, winRect.posY + 3, winRect.width, winRect.height},
                               ColorRGBA{15, 23, 42, 130});
        canvas.FillRoundedRect(winRect, ColorRGBA{10, 14, 24, 248});
        canvas.DrawRoundedRect(winRect, ColorRGBA{74, 222, 128, 255});
        canvas.FillRect(RectInt{winRect.posX + 1, winRect.posY + 1, winRect.width - 2, 24},
                        ColorRGBA{30, 41, 59, 255});
        canvas.DrawText(winRect.posX + 10, winRect.posY + 9, "ZitaOS TERMINAL",
                        ColorRGBA{74, 222, 128, 255}, 1);
        const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
        DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
        hitBoxes.push_back(UiHitBox{closeAppBtn, UiHitTargetKind::DesktopOpenApp,
                                    static_cast<int>(DesktopAppKind::None)});

        canvas.DrawText(winRect.posX + 12, winRect.posY + 34,
                        PickLangText(lang, "ZitaOS Shell v1.0 - Escribe un truco y presiona Enter",
                                     "ZitaOS Shell v1.0 - Type a cheat and press Enter"),
                        ColorRGBA{148, 163, 184, 255}, 1);
        canvas.DrawText(winRect.posX + 12, winRect.posY + 48,
                        PickLangText(lang, "Trucos disponibles: AMBITION (+1000$), realmode, clear",
                                     "Available cheats: AMBITION (+$1000), realmode, clear"),
                        ColorRGBA{250, 204, 21, 255}, 1);

        int lineY = winRect.posY + 70;
        const auto& history = game.GetTerminalHistory();
        const std::size_t maxVisible = 9;
        const std::size_t startIdx = (history.size() > maxVisible) ? (history.size() - maxVisible) : 0;
        for (std::size_t idx = startIdx; idx < history.size(); ++idx) {
            const std::string& entry = history[idx];
            const bool isCmd = entry.rfind("zita@pc:~$", 0) == 0;
            canvas.DrawText(winRect.posX + 12, lineY, TruncateLabel(entry, 62),
                            isCmd ? ColorRGBA{226, 232, 240, 255} : ColorRGBA{74, 222, 128, 255}, 1);
            lineY += 16;
        }

        const bool showCursor = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.55F;
        const std::string promptLine = "zita@pc:~$ " + game.GetTerminalInput() + (showCursor ? "_" : "");
        canvas.DrawText(winRect.posX + 12, winRect.posY + winRect.height - 24,
                        TruncateLabel(promptLine, 62), ColorRGBA{74, 222, 128, 255}, 1);
    } else if (openApp == DesktopAppKind::SopManual) {
        DrawSopFlowchartWindow(
            canvas, game, mousePos, hitBoxes,
            RectInt{102, 16, 522, 286},
            UiHitTargetKind::DesktopOpenApp,
            static_cast<int>(DesktopAppKind::None));
    }

    // EN: Confirmation pop-up dialog when clicking the PC Power Off button
    // ES: Ventana emergente de confirmación al presionar el botón de apagar el equipo
    if (game.IsPowerOffPromptOpen()) {
        const GameLanguage lang = game.GetLanguage();
        canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, ColorRGBA{15, 23, 42, 135});

        constexpr int kPopupW = 284;
        constexpr int kPopupH = 116;
        const RectInt popupRect{(kCanvasWidth - kPopupW) / 2, (kCanvasHeight - kPopupH) / 2 - 10,
                                kPopupW, kPopupH};
        canvas.FillRoundedRect(RectInt{popupRect.posX + 3, popupRect.posY + 3, popupRect.width, popupRect.height},
                               ColorRGBA{15, 23, 42, 140});
        canvas.FillRoundedRect(popupRect, kPanelWhite);
        canvas.DrawRoundedRect(popupRect, kNavySidebar);

        const RectInt titleBar{popupRect.posX + 1, popupRect.posY + 1, popupRect.width - 2, 22};
        canvas.FillRect(titleBar, kNavySidebar);
        canvas.DrawText(titleBar.posX + 10, titleBar.posY + 7,
                        PickLangText(lang, "APAGAR EQUIPO", "SHUT DOWN PC"),
                        ColorRGBA{255, 255, 255, 255}, 1);

        if (dockPowerIcon_.IsValid()) {
            canvas.BlitImage(popupRect.posX + 14, popupRect.posY + 34, dockPowerIcon_);
        }
        canvas.DrawWrappedText(popupRect.posX + 50, popupRect.posY + 36, popupRect.width - 62,
                               PickLangText(lang, "¿Seguro que quieres apagar el equipo?",
                                            "Are you sure you want to shut down the PC?"),
                               kTextDark, 2);

        const RectInt cancelBtn{popupRect.posX + 42, popupRect.posY + popupRect.height - 32, 92, 22};
        const bool cancelHover = cancelBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(cancelBtn, cancelHover ? kSkyPillBg : kChatBg);
        canvas.DrawRoundedRect(cancelBtn, kBorderGray);
        const std::string_view cancelLabel = PickLangText(lang, "Cancelar", "Cancel");
        const int cancelW = canvas.MeasureTextWidth(cancelLabel, 1);
        canvas.DrawText(cancelBtn.posX + (cancelBtn.width - cancelW) / 2, cancelBtn.posY + 7,
                        cancelLabel, kTextDark, 1);
        hitBoxes.push_back(UiHitBox{cancelBtn, UiHitTargetKind::DesktopCancelPowerOff, 0});

        const RectInt confirmBtn{popupRect.posX + 150, popupRect.posY + popupRect.height - 32, 92, 22};
        const bool confirmHover = confirmBtn.Contains(mousePos.posX, mousePos.posY);
        canvas.FillRoundedRect(confirmBtn, confirmHover ? ColorRGBA{220, 38, 38, 255} : kRedDanger);
        canvas.DrawRoundedRect(confirmBtn, ColorRGBA{254, 202, 202, 255});
        const std::string_view confirmLabel = PickLangText(lang, "Apagar", "Shut Down");
        const int confirmW = canvas.MeasureTextWidth(confirmLabel, 1);
        canvas.DrawText(confirmBtn.posX + (confirmBtn.width - confirmW) / 2, confirmBtn.posY + 7,
                        confirmLabel, ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{confirmBtn, UiHitTargetKind::DesktopConfirmPowerOff, 0});
    }
}

void GameRenderer::DrawSopFlowchartWindow(PixelCanvas& canvas,
                                          const SupportGame& game,
                                          const PointInt mousePos,
                                          std::vector<UiHitBox>& hitBoxes,
                                          const RectInt winRect,
                                          const UiHitTargetKind closeTarget,
                                          const int closePayload) const {
    const GameLanguage lang = game.GetLanguage();
    DrawSnesGlobePanel(canvas, winRect, false);
    DrawSnesShadowText(
        canvas, winRect.posX + 12, winRect.posY + 8,
        PickLangText(lang, "MANUAL SOPs - DIAGRAMAS DE FLUJO POR CASO", "SOP MANUAL - CASE FLOWCHARTS"),
        ColorRGBA{255, 255, 255, 255});
    const RectInt closeAppBtn{winRect.posX + winRect.width - 20, winRect.posY + 5, 14, 15};
    DrawWindowCloseButton(canvas, closeAppBtn, mousePos);
    hitBoxes.push_back(UiHitBox{closeAppBtn, closeTarget, closePayload});

        struct SopFlowEntry {
            std::string_view titleEs;
            std::string_view titleEn;
            std::string_view stepStartEs;
            std::string_view stepStartEn;
            std::string_view decisionEs;
            std::string_view decisionEn;
            std::string_view noBranchEs;
            std::string_view noBranchEn;
            std::string_view protocolEs;
            std::string_view protocolEn;
            std::string_view finalBtnEs;
            std::string_view finalBtnEn;
            ColorRGBA finalColor;
        };

        static constexpr std::array<SopFlowEntry, 10> kFoodNowSops = {{
            {"1. Cambio dir. entrega", "1. Drop-off addr change",
             "Rider reporta nueva direccion del cliente", "Rider reports new customer address",
             "Cliente confirmo en chat?", "Customer confirmed in chat?",
             "Contactar cliente antes", "Contact customer first",
             "Validar distancia y actualizar pin GPS", "Validate distance & update GPS pin",
             "ACCION: Corregir Pin GPS", "ACTION: Fix GPS Pin", ColorRGBA{56, 189, 248, 255}},
            {"2. Cambio dir. local", "2. Store addr change",
             "Local se mudo / punto retiro distinto", "Store moved / wrong pickup spot",
             "Coincide nombre del local?", "Does store name match?",
             "Rechazar si no existe", "Reject if store missing",
             "Ubicar sucursal real y ajustar pin GPS", "Locate real branch & adjust GPS pin",
             "ACCION: Corregir Pin GPS", "ACTION: Fix GPS Pin", ColorRGBA{56, 189, 248, 255}},
            {"3. No contacta usuario", "3. User unreachable",
             "Rider espera en puerta sin respuesta", "Rider waiting at gate with no answer",
             "Llamo 3+ veces al cliente?", "Called customer 3+ times?",
             "Pedir 2 llamadas mas", "Ask for 2 more calls",
             "Soporte llama y envia alerta en app", "Support places call & app alert",
             "ACCION: Contactar Cliente", "ACTION: Contact Customer", ColorRGBA{14, 165, 233, 255}},
            {"4. Error en productos", "4. Wrong items",
             "Faltan items o pedido equivocado", "Missing items or wrong combo",
             "Tiene foto o detalle claro?", "Photo or clear item detail?",
             "Pedir detalle de items", "Ask for item details",
             "Calcular diferencia y compensar saldo", "Calculate diff & issue compensation",
             "ACCION: Reembolsar", "ACTION: Refund", ColorRGBA{234, 152, 48, 255}},
            {"5. Accidente delivery", "5. Rider accident",
             "Rider sufrio choque o caida en ruta", "Rider had crash/fall on route",
             "Rider fuera de peligro?", "Is rider out of danger?",
             "Llamar emergencias 911", "Call 911 emergency",
             "Priorizar salud y liberar pedido ya", "Prioritize safety & reassign order",
             "ACCION: Reasignar Rider", "ACTION: Reassign Rider", ColorRGBA{168, 85, 247, 255}},
            {"6. Zona peligrosa", "6. Unsafe zone",
             "Calle sin luz o disturbios en destino", "Dark alley or street disturbance",
             "Riesgo fisico inmediato?", "Immediate physical risk?",
             "Acordar punto seguro", "Agree on safe handoff",
             "Proteger al rider y cerrar por seguridad", "Protect rider & cancel for safety",
             "ACCION: Rechazar Pedido", "ACTION: Reject Order", ColorRGBA{214, 68, 62, 255}},
            {"7. Local no prepara", "7. Store not preparing",
             "Comercio sin stock o tablet apagada", "Merchant out of stock / closed",
             "Local confirma que no sale?", "Store confirms no prep?",
             "Esperar 5 min max", "Wait 5 min max",
             "Registrar motivo y cancelar sin multa", "Log reason & cancel penalty-free",
             "ACCION: Rechazar Pedido", "ACTION: Reject Order", ColorRGBA{214, 68, 62, 255}},
            {"8. Robo al delivery", "8. Rider robbery",
             "Asalto y robo de mochila/pedido", "Mugging & stolen bag/order",
             "Rider ileso en zona segura?", "Rider safe in secure spot?",
             "Asistencia medica 911", "Medical/911 dispatch",
             "Levantar alerta de seguridad y cancelar", "File safety report & cancel order",
             "ACCION: Rechazar Pedido", "ACTION: Reject Order", ColorRGBA{214, 68, 62, 255}},
            {"9. Usuario rechaza", "9. User refuses order",
             "Cliente no quiere recibir ni pagar", "Customer refuses delivery/pay",
             "Pedido completo y en tiempo?", "Order complete & on time?",
             "Aplicar reembolso parcial", "Apply partial refund",
             "Registrar rechazo del cliente en puerta", "Log customer door refusal & close",
             "ACCION: Rechazar Pedido", "ACTION: Reject Order", ColorRGBA{214, 68, 62, 255}},
            {"10. Falla / Paquete danado", "10. Bike / Damage",
             "Pinchazo de moto o caldo volcado", "Flat tire or spilled order",
             "Pedido aun entregable?", "Is order still deliverable?",
             "Reasignar a otro rider", "Reassign to backup rider",
             "Si esta danado reembolsar; sino reasignar", "Refund if damaged; else reassign",
             "ACCION: Reembolsar/Reasignar", "ACTION: Refund/Reassign", ColorRGBA{78, 164, 78, 255}}
        }};

        static constexpr std::array<SopFlowEntry, 3> kHealthSops = {{
            {"1. Calle cortada / GPS", "1. Road blocked / GPS",
             "Ambulancia reporta corte vial", "Ambulance reports road closure",
             "Desvio confirmado en mapa?", "Detour confirmed on map?",
             "Consultar transito local", "Check local traffic",
             "Recalcular ruta mas rapida al hospital", "Recalculate fastest hospital route",
             "ACCION: Corregir Pin GPS", "ACTION: Fix GPS Pin", ColorRGBA{56, 189, 248, 255}},
            {"2. Multi-victima / Apoyo", "2. Multi-victim backup",
             "Escena supera capacidad ALS/BLS", "Scene exceeds unit capacity",
             "Mas de 1 paciente critico?", "More than 1 critical patient?",
             "Mantener unidad unica", "Keep single unit",
             "Despachar segunda ambulancia urgente", "Dispatch second ambulance ASAP",
             "ACCION: Enviar Apoyo", "ACTION: Dispatch Backup", ColorRGBA{168, 85, 247, 255}},
            {"3. Falsa alarma / Contacto", "3. Hoax / Contact",
             "Sin pacientes visibles al llegar", "No patient found on scene",
             "Reportante responde telefono?", "Caller answers phone?",
             "Marcar falsa alarma", "Flag false alarm",
             "Confirmar ubicacion exacta o cerrar", "Confirm exact spot or dismiss",
             "ACCION: Contactar / Baja", "ACTION: Contact / Dismiss", ColorRGBA{214, 68, 62, 255}}
        }};

        static constexpr std::array<SopFlowEntry, 3> kGuardSops = {{
            {"1. Persecucion / Apoyo", "1. Pursuit / Backup",
             "Patrulla pide refuerzos en ruta", "Patrol requests backup",
             "Sospechoso armado o multiple?", "Armed or multiple suspects?",
             "Monitoreo por radio", "Radio monitoring",
             "Despachar unidad de apoyo inmediata", "Dispatch backup patrol unit",
             "ACCION: Enviar Refuerzos", "ACTION: Dispatch Backup", ColorRGBA{168, 85, 247, 255}},
            {"2. Alerta sin contacto", "2. Silent alarm",
             "Sensor activado sin respuesta", "Alarm triggered, no answer",
             "Titular responde llamada?", "Owner answers call?",
             "Enviar patrulla preventiva", "Send preventive patrol",
             "Verificar codigo de seguridad", "Verify security passcode",
             "ACCION: Contactar Titular", "ACTION: Contact Owner", ColorRGBA{14, 165, 233, 255}},
            {"3. Ubicacion imprecisa", "3. Pin mismatch",
             "Celda telefonica fuera de rango", "Cell tower offset on map",
             "Referencia visual dada?", "Visual landmark provided?",
             "Solicitar esquina cercana", "Ask nearest intersection",
             "Fijar pin exacto para patrulla", "Lock exact patrol GPS pin",
             "ACCION: Corregir Pin GPS", "ACTION: Fix GPS Pin", ColorRGBA{56, 189, 248, 255}}
        }};

        static constexpr std::array<SopFlowEntry, 3> kVehicleSops = {{
            {"1. Punto de encuentro", "1. Pickup pin offset",
             "Pasajero no ve al conductor", "Passenger can't spot driver",
             "Hay desfase de GPS?", "Is there a GPS offset?",
             "Llamar al pasajero", "Call passenger",
             "Ajustar pin de recogida en avenida", "Adjust pickup pin on avenue",
             "ACCION: Corregir Pin GPS", "ACTION: Fix GPS Pin", ColorRGBA{56, 189, 248, 255}},
            {"2. Tarifa / Peaje extra", "2. Fare / Toll dispute",
             "Cobro mayor al estimado inicial", "Final fare higher than quote",
             "Hubo desvio justificado?", "Was detour justified?",
             "Mantener tarifa original", "Restore original fare",
             "Ajustar tarifa y notificar usuario", "Adjust fare & notify user",
             "ACCION: Ajustar Tarifa", "ACTION: Adjust Fare", ColorRGBA{234, 152, 48, 255}},
            {"3. Auto averiado", "3. Vehicle breakdown",
             "Conductor detenido con pasajero", "Driver stranded mid-trip",
             "Pasajero requiere otro auto?", "Passenger needs new ride?",
             "Cancelar sin cargo", "Cancel fee-free",
             "Reasignar vehiculo cercano gratis", "Dispatch nearest backup vehicle",
             "ACCION: Reasignar Auto", "ACTION: Dispatch Backup", ColorRGBA{168, 85, 247, 255}}
        }};

        // EN: Vertical selector tabs across top of SOP window
        // ES: Pestañas de empresa arriba de la ventana SOP
        const int selVert = std::clamp(game.GetSopSelectedVertical(), 0, 3);
        constexpr std::array<std::string_view, 4> kVertNames = {"FoodNow", "HealthHere", "GuardNow", "VehicleNow"};
        const int tabW = 120;
        for (int vIdx = 0; vIdx < 4; ++vIdx) {
            const RectInt vTab{winRect.posX + 10 + vIdx * (tabW + 7), winRect.posY + 26, tabW, 18};
            const bool isSel = (selVert == vIdx);
            const bool isHov = vTab.Contains(mousePos.posX, mousePos.posY);
            canvas.FillRoundedRect(vTab, isSel ? kSnesGlobeSlotHover : (isHov ? kSnesGlobeRoyalMid : kSnesGlobeSlotFill));
            canvas.DrawRoundedRect(vTab, isSel ? kYellowWidget : kSnesGlobeOutline);
            const int tw = canvas.MeasureTextWidth(kVertNames[static_cast<std::size_t>(vIdx)], 1);
            DrawSnesShadowText(canvas, vTab.posX + (vTab.width - tw) / 2, vTab.posY + 5,
                               kVertNames[static_cast<std::size_t>(vIdx)],
                               isSel ? kYellowWidget : ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(UiHitBox{vTab, UiHitTargetKind::DesktopSelectSopVertical, vIdx});
        }

        const SopFlowEntry* sopArray = kFoodNowSops.data();
        int sopCount = static_cast<int>(kFoodNowSops.size());
        if (selVert == 1) { sopArray = kHealthSops.data(); sopCount = static_cast<int>(kHealthSops.size()); }
        else if (selVert == 2) { sopArray = kGuardSops.data(); sopCount = static_cast<int>(kGuardSops.size()); }
        else if (selVert == 3) { sopArray = kVehicleSops.data(); sopCount = static_cast<int>(kVehicleSops.size()); }

        const int selCase = std::clamp(game.GetSopSelectedCase(), 0, sopCount - 1);

        // EN: Left column list of SOP cases
        // ES: Columna izquierda con la lista de casos SOP
        const RectInt listPanel{winRect.posX + 10, winRect.posY + 49, 174, 227};
        canvas.FillRoundedRect(listPanel, kSnesGlobeDeepShade);
        canvas.DrawRoundedRect(listPanel, kSnesGlobeOutline);
        for (int idx = 0; idx < sopCount; ++idx) {
            const SopFlowEntry& entry = sopArray[idx];
            const RectInt rowRect{listPanel.posX + 4, listPanel.posY + 4 + idx * 22, listPanel.width - 8, 20};
            const bool isSel = (idx == selCase);
            const bool isHov = rowRect.Contains(mousePos.posX, mousePos.posY);
            canvas.FillRoundedRect(rowRect, isSel ? kSnesGlobeSlotHover : (isHov ? kSnesGlobeRoyalMid : kSnesGlobeSlotFill));
            canvas.DrawRoundedRect(rowRect, isSel ? kYellowWidget : kSnesGlobeOutline);
            const std::string_view title = (lang == GameLanguage::English) ? entry.titleEn : entry.titleEs;
            DrawSnesShadowText(canvas, rowRect.posX + 5, rowRect.posY + 6,
                               TruncateLabel(title, 25),
                               isSel ? kYellowWidget : ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(UiHitBox{rowRect, UiHitTargetKind::DesktopSelectSopCase, idx});
        }

        // EN: Right column visual flowchart diagram with boxes, decision branch, arrows, and final action
        // ES: Columna derecha con diagrama de flujo visual: cajas, decisión, flechas y acción final
        const RectInt flowPanel{winRect.posX + 190, winRect.posY + 49, 322, 227};
        canvas.FillRoundedRect(flowPanel, ColorRGBA{14, 22, 44, 255});
        canvas.DrawRoundedRect(flowPanel, kSnesGlobeSpecular);

        const SopFlowEntry& activeSop = sopArray[selCase];
        const auto drawArrowDown = [&](const int arrowX, const int yStart, const int yEnd) {
            canvas.DrawLine(arrowX, yStart, arrowX, yEnd, kSnesGlobeSpecular);
            canvas.DrawLine(arrowX - 3, yEnd - 3, arrowX, yEnd, kSnesGlobeSpecular);
            canvas.DrawLine(arrowX + 3, yEnd - 3, arrowX, yEnd, kSnesGlobeSpecular);
        };

        const int centerFlowX = flowPanel.posX + 116;

        // Node 1: Trigger / Inicio
        const RectInt nodeStart{flowPanel.posX + 10, flowPanel.posY + 8, 212, 34};
        DrawSnesTintedPanel(canvas, nodeStart, kSnesGlobeRoyalMid, false);
        const std::string_view startTxt = (lang == GameLanguage::English) ? activeSop.stepStartEn : activeSop.stepStartEs;
        canvas.DrawWrappedText(nodeStart.posX + 6, nodeStart.posY + 6, nodeStart.width - 12,
                               startTxt, ColorRGBA{255, 255, 255, 255}, 2);
        drawArrowDown(centerFlowX, nodeStart.posY + nodeStart.height, nodeStart.posY + nodeStart.height + 12);

        // Node 2: Decision (amber) + Right NO branch
        const RectInt nodeDecision{flowPanel.posX + 10, nodeStart.posY + 47, 212, 34};
        DrawSnesTintedPanel(canvas, nodeDecision, ColorRGBA{186, 112, 34, 255}, false);
        const std::string_view decTxt = (lang == GameLanguage::English) ? activeSop.decisionEn : activeSop.decisionEs;
        canvas.DrawWrappedText(nodeDecision.posX + 6, nodeDecision.posY + 6, nodeDecision.width - 12,
                               decTxt, ColorRGBA{255, 255, 255, 255}, 2);

        // NO branch to the right
        const int branchY = nodeDecision.posY + 17;
        canvas.DrawLine(nodeDecision.posX + nodeDecision.width, branchY,
                        nodeDecision.posX + nodeDecision.width + 12, branchY, kRedDanger);
        DrawSnesShadowText(canvas, nodeDecision.posX + nodeDecision.width + 2, branchY - 10, "NO", kRedDanger);
        const RectInt nodeNo{nodeDecision.posX + nodeDecision.width + 13, nodeDecision.posY - 2, 80, 40};
        DrawSnesTintedPanel(canvas, nodeNo, ColorRGBA{153, 27, 27, 255}, false);
        const std::string_view noTxt = (lang == GameLanguage::English) ? activeSop.noBranchEn : activeSop.noBranchEs;
        canvas.DrawWrappedText(nodeNo.posX + 5, nodeNo.posY + 5, nodeNo.width - 10,
                               noTxt, ColorRGBA{255, 255, 255, 255}, 3);

        // YES branch downwards
        drawArrowDown(centerFlowX, nodeDecision.posY + nodeDecision.height, nodeDecision.posY + nodeDecision.height + 13);
        DrawSnesShadowText(canvas, centerFlowX + 5, nodeDecision.posY + nodeDecision.height + 2,
                           PickLangText(lang, "SI", "YES"), ColorRGBA{134, 239, 172, 255});

        // Node 3: Protocol step
        const RectInt nodeProto{flowPanel.posX + 10, nodeDecision.posY + 48, 298, 36};
        DrawSnesTintedPanel(canvas, nodeProto, kSnesGlobeSlotFill, false);
        const std::string_view protoTxt = (lang == GameLanguage::English) ? activeSop.protocolEn : activeSop.protocolEs;
        canvas.DrawWrappedText(nodeProto.posX + 8, nodeProto.posY + 7, nodeProto.width - 16,
                               protoTxt, ColorRGBA{255, 255, 255, 255}, 2);
        drawArrowDown(centerFlowX, nodeProto.posY + nodeProto.height, nodeProto.posY + nodeProto.height + 12);

        // Node 4: Final Resolution Action
        const RectInt nodeFinal{flowPanel.posX + 10, nodeProto.posY + 49, 298, 32};
        DrawSnesTintedPanel(canvas, nodeFinal, activeSop.finalColor, false);
        const std::string_view finalTxt = (lang == GameLanguage::English) ? activeSop.finalBtnEn : activeSop.finalBtnEs;
        const int finalW = canvas.MeasureTextWidth(finalTxt, 1);
        DrawSnesShadowText(canvas, nodeFinal.posX + (nodeFinal.width - finalW) / 2, nodeFinal.posY + 12,
                           finalTxt, ColorRGBA{255, 255, 255, 255});
}

void GameRenderer::RenderLoGClockIn(PixelCanvas& canvas, const SupportGame& game,
                                    const PointInt mousePos,
                                    std::vector<UiHitBox>& hitBoxes) const {
    // EN: Low-poly dark charcoal geometric background inspired by the corporate LoG portal
    // ES: Fondo geométrico low-poly carbón oscuro inspirado en el portal corporativo LoG
    canvas.Clear(ColorRGBA{46, 46, 48, 255});
    constexpr int kTriSize = 40;
    for (int rowIdx = 0; rowIdx < (kCanvasHeight / kTriSize) + 1; ++rowIdx) {
        for (int colIdx = 0; colIdx < (kCanvasWidth / kTriSize) + 1; ++colIdx) {
            const int baseX = colIdx * kTriSize;
            const int baseY = rowIdx * kTriSize;
            const std::uint8_t shadeA = static_cast<std::uint8_t>(42 + ((rowIdx * 7 + colIdx * 13) % 14));
            const std::uint8_t shadeB = static_cast<std::uint8_t>(36 + ((rowIdx * 11 + colIdx * 5) % 12));
            const std::uint8_t shadeAB = static_cast<std::uint8_t>(shadeA + 2);
            const std::uint8_t shadeBB = static_cast<std::uint8_t>(shadeB + 2);
            for (int dy = 0; dy < kTriSize; ++dy) {
                const int splitX = ((rowIdx + colIdx) % 2 == 0) ? dy : (kTriSize - dy);
                if (splitX > 0) {
                    canvas.FillRect(RectInt{baseX, baseY + dy, splitX, 1}, ColorRGBA{shadeA, shadeA, shadeAB, 255});
                }
                if (splitX < kTriSize) {
                    canvas.FillRect(RectInt{baseX + splitX, baseY + dy, kTriSize - splitX, 1},
                                    ColorRGBA{shadeB, shadeB, shadeBB, 255});
                }
            }
        }
    }

    auto drawMintHubLogo = [&](const int centerX, const int centerY, const int scale) {
        constexpr ColorRGBA kMintHub{22, 185, 141, 255};
        const int rNode = 3 * scale;
        const int topX = centerX;
        const int topY = centerY - 7 * scale;
        const int leftX = centerX - 7 * scale;
        const int leftY = centerY + 5 * scale;
        const int rightX = centerX + 7 * scale;
        const int rightY = centerY + 5 * scale;
        canvas.DrawLine(topX, topY, leftX, leftY, kMintHub);
        canvas.DrawLine(topX + 1, topY, leftX + 1, leftY, kMintHub);
        canvas.DrawLine(topX, topY, rightX, rightY, kMintHub);
        canvas.DrawLine(topX - 1, topY, rightX - 1, rightY, kMintHub);
        canvas.DrawLine(leftX, leftY, rightX, rightY, kMintHub);
        canvas.DrawLine(leftX, leftY - 1, rightX, rightY - 1, kMintHub);
        for (const PointInt node : {PointInt{topX, topY}, PointInt{leftX, leftY}, PointInt{rightX, rightY}}) {
            canvas.FillCircle(node.posX, node.posY, rNode, kMintHub);
            canvas.FillCircle(node.posX, node.posY, std::max(1, rNode - 2), ColorRGBA{255, 255, 255, 255});
        }
    };

    // EN: Top-left Z Corp software branding badge on the LoG login screen
    // ES: Insignia de software Z Corp en la esquina superior izquierda del login LoG
    if (zCorpLogo24_.IsValid()) {
        canvas.BlitImage(14, 12, zCorpLogo24_);
        canvas.DrawText(36, 20, "Z CORP", ColorRGBA{248, 113, 113, 255}, 1);
    }

    // EN: Centered crisp white login card with drop shadow
    // ES: Tarjeta blanca centrada de inicio de sesión con sombra sutil
    const RectInt loginCard{212, 56, 216, 242};
    canvas.FillRoundedRect(RectInt{loginCard.posX + 3, loginCard.posY + 4, loginCard.width, loginCard.height},
                           ColorRGBA{18, 18, 22, 160});
    canvas.FillRoundedRect(loginCard, ColorRGBA{255, 255, 255, 255});

    const RectInt loginCloseBtn{loginCard.posX + loginCard.width - 20, loginCard.posY + 6, 14, 14};
    DrawWindowCloseButton(canvas, loginCloseBtn, mousePos);
    hitBoxes.push_back(UiHitBox{loginCloseBtn, UiHitTargetKind::LoGBackToHome, 0});

    if (logLogo36_.IsValid()) {
        canvas.BlitImage(loginCard.posX + (loginCard.width - logLogo36_.imageWidth) / 2,
                         loginCard.posY + 16, logLogo36_);
    } else {
        drawMintHubLogo(loginCard.posX + loginCard.width / 2, loginCard.posY + 34, 2);
    }

    const bool cursorBlink = std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F;
    const int focused = game.GetLoGFocusedField();
    constexpr ColorRGBA kMintFocus{22, 185, 141, 255};

    const GameLanguage lang = game.GetLanguage();
    // EN: Username input field
    // ES: Campo de usuario
    const RectInt userBox{loginCard.posX + 20, loginCard.posY + 68, 176, 24};
    canvas.FillRoundedRect(userBox, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(userBox, (focused == 0) ? kMintFocus : ColorRGBA{203, 213, 225, 255});
    if (game.GetLoGUsernameInput().empty() && focused != 0) {
        canvas.DrawText(userBox.posX + 8, userBox.posY + 8,
                        PickLangText(lang, "Usuario", "Username"), kTextMuted, 1);
    } else {
        const std::string userDisplay = game.GetLoGUsernameInput() +
            ((focused == 0 && cursorBlink) ? "|" : "");
        canvas.DrawText(userBox.posX + 8, userBox.posY + 8, userDisplay, kTextDark, 1);
    }
    hitBoxes.push_back(UiHitBox{userBox, UiHitTargetKind::LoGFocusField, 0});

    // EN: Password/PIN input field
    // ES: Campo de contraseña/PIN
    const RectInt pinBox{loginCard.posX + 20, loginCard.posY + 100, 176, 24};
    canvas.FillRoundedRect(pinBox, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(pinBox, (focused == 1) ? kMintFocus : ColorRGBA{203, 213, 225, 255});
    if (game.GetLoGPinInput().empty() && focused != 1) {
        canvas.DrawText(pinBox.posX + 8, pinBox.posY + 8,
                        PickLangText(lang, "Contraseña", "Password"), kTextMuted, 1);
    } else {
        std::string maskedPin(game.GetLoGPinInput().size(), '*');
        if (focused == 1 && cursorBlink) {
            maskedPin.push_back('|');
        }
        canvas.DrawText(pinBox.posX + 8, pinBox.posY + 8, maskedPin, kTextDark, 1);
    }
    hitBoxes.push_back(UiHitBox{pinBox, UiHitTargetKind::LoGFocusField, 1});

    // EN: Forgot password link showing assigned agent credentials
    // ES: Enlace de contraseña olvidada que muestra las credenciales asignadas
    const RectInt forgotLink{loginCard.posX + 34, loginCard.posY + 132, 148, 16};
    canvas.DrawText(forgotLink.posX + 4, forgotLink.posY + 4,
                    PickLangText(lang, "¿Olvidaste tu contraseña?", "Forgot your password?"),
                    forgotLink.Contains(mousePos.posX, mousePos.posY) ? kActiveBlueHover : kActiveBlue, 1);
    hitBoxes.push_back(UiHitBox{forgotLink, UiHitTargetKind::LoGForgotPassword, 0});

    // EN: Primary full-width mint-emerald Ingresar button
    // ES: Botón principal Ingresar verde esmeralda
    const RectInt loginBtn{loginCard.posX + 20, loginCard.posY + 158, 176, 26};
    const bool loginHover = loginBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(loginBtn, loginHover ? ColorRGBA{16, 158, 118, 255} : kMintFocus);
    canvas.DrawText(loginBtn.posX + 64, loginBtn.posY + 9,
                    PickLangText(lang, "Ingresar", "Sign In"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{loginBtn, UiHitTargetKind::LoGSubmitLogin, 0});

    if (!game.GetFeedbackBanner().empty()) {
        const ColorRGBA toastBg = game.IsFeedbackPositive() ? ColorRGBA{220, 252, 231, 255} : ColorRGBA{254, 226, 226, 255};
        const ColorRGBA toastFg = game.IsFeedbackPositive() ? ColorRGBA{21, 128, 61, 255} : kRedDanger;
        const RectInt toastRect{loginCard.posX + 12, loginCard.posY + 190, 192, 20};
        canvas.FillRoundedRect(toastRect, toastBg);
        canvas.DrawWrappedText(toastRect.posX + 6, toastRect.posY + 4, toastRect.width - 12,
                               game.GetFeedbackBanner(), toastFg, 1);
    } else {
        canvas.DrawText(loginCard.posX + 24, loginCard.posY + 194,
                        "ID: " + game.GetExpectedUsername() + " | PIN: " + game.GetExpectedPin(),
                        kTextMuted, 1);
    }

    const RectInt backHomeBtn{loginCard.posX + 58, loginCard.posY + 216, 100, 18};
    canvas.FillRoundedRect(backHomeBtn,
                           backHomeBtn.Contains(mousePos.posX, mousePos.posY) ? kSkyPillBg : kChatBg);
    canvas.DrawRoundedRect(backHomeBtn, kBorderGray);
    canvas.DrawText(backHomeBtn.posX + 14, backHomeBtn.posY + 5, "< Escritorio", kTextDark, 1);
    hitBoxes.push_back(UiHitBox{backHomeBtn, UiHitTargetKind::LoGBackToHome, 0});
}

void GameRenderer::RenderLoGDashboard(PixelCanvas& canvas, const SupportGame& game,
                                      const PointInt mousePos,
                                      std::vector<UiHitBox>& hitBoxes) const {
    constexpr ColorRGBA kHubBg{238, 242, 246, 255};
    constexpr ColorRGBA kHubSidebar{18, 52, 70, 255};
    constexpr ColorRGBA kHubSidebarActive{28, 76, 98, 255};
    constexpr ColorRGBA kMintHub{22, 185, 141, 255};

    canvas.Clear(kHubBg);

    // EN: Left corporate HUB LoG navigation sidebar
    // ES: Barra lateral izquierda de navegación corporativa HUB LoG
    canvas.FillRect(RectInt{0, 0, 114, kCanvasHeight}, kHubSidebar);
    if (zCorpLogo24_.IsValid()) {
        canvas.BlitImage(12, 6, zCorpLogo24_);
    } else {
        canvas.FillCircle(20, 18, 7, kYellowWidget);
        canvas.FillCircle(20, 18, 4, kHubSidebar);
    }
    canvas.DrawText(34, 14, "Z Corp LoG", ColorRGBA{255, 255, 255, 255}, 1);
    canvas.FillRect(RectInt{10, 34, 94, 1}, ColorRGBA{36, 78, 98, 255});

    const GameLanguage lang = game.GetLanguage();
    const int activeTab = game.GetLoGDashboardTab();
    const std::array<std::string_view, 3> kTabLabels = {
        "Dashboard",
        PickLangText(lang, "Solicitudes", "Requests"),
        PickLangText(lang, "Horario", "Schedule")
    };
    for (int tabIdx = 0; tabIdx < 3; ++tabIdx) {
        const RectInt tabRect{0, 44 + tabIdx * 28, 114, 24};
        const bool isSelected = (activeTab == tabIdx);
        const bool isHover = tabRect.Contains(mousePos.posX, mousePos.posY);
        if (isSelected || isHover) {
            canvas.FillRect(tabRect, isSelected ? kHubSidebarActive : ColorRGBA{23, 64, 84, 255});
        }
        if (isSelected) {
            canvas.FillRect(RectInt{0, tabRect.posY, 3, tabRect.height}, kMintHub);
        }
        canvas.DrawText(16, tabRect.posY + 8, kTabLabels[static_cast<std::size_t>(tabIdx)],
                        isSelected ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{176, 198, 212, 255}, 1);
        hitBoxes.push_back(UiHitBox{tabRect, UiHitTargetKind::LoGDashboardTab, tabIdx});
    }

    const RectInt backDesktopBtn{10, kCanvasHeight - 30, 94, 20};
    canvas.FillRoundedRect(backDesktopBtn,
                           backDesktopBtn.Contains(mousePos.posX, mousePos.posY) ? kHubSidebarActive : ColorRGBA{12, 38, 52, 255});
    canvas.DrawRoundedRect(backDesktopBtn, ColorRGBA{64, 108, 128, 255});
    canvas.DrawText(backDesktopBtn.posX + 12, backDesktopBtn.posY + 6,
                    PickLangText(lang, "< Escritorio", "< Desktop"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{backDesktopBtn, UiHitTargetKind::LoGBackToHome, 0});

    // EN: Top white header bar with Dashboard title and active agent badge
    // ES: Barra superior blanca con título Dashboard y credencial del asesor activo
    canvas.FillRect(RectInt{114, 0, kCanvasWidth - 114, 34}, ColorRGBA{255, 255, 255, 255});
    canvas.FillRect(RectInt{114, 34, kCanvasWidth - 114, 1}, ColorRGBA{218, 224, 232, 255});
    if (logLogo22_.IsValid()) {
        canvas.BlitImage(120, 6, logLogo22_);
    } else {
        canvas.FillCircle(130, 12, 3, kMintHub);
        canvas.FillCircle(124, 21, 3, kMintHub);
        canvas.FillCircle(136, 21, 3, kMintHub);
        canvas.DrawLine(130, 12, 124, 21, kMintHub);
        canvas.DrawLine(130, 12, 136, 21, kMintHub);
        canvas.DrawLine(124, 21, 136, 21, kMintHub);
    }
    canvas.DrawText(146, 13, "Dashboard", kTextDark, 1);

    const std::string agentUpper = game.GetActiveAgentName() + " | Asesor " +
                                   std::string(GetVerticalTitle(game.GetActiveVertical()));
    const int nameW = canvas.MeasureTextWidth(agentUpper, 1);
    canvas.DrawText(kCanvasWidth - nameW - 52, 13, agentUpper, kTextMuted, 1);
    canvas.FillCircle(kCanvasWidth - 36, 17, 9, ColorRGBA{203, 213, 225, 255});
    canvas.FillCircle(kCanvasWidth - 36, 15, 3, ColorRGBA{255, 255, 255, 255});

    const RectInt dashCloseBtn{kCanvasWidth - 22, 9, 16, 16};
    DrawWindowCloseButton(canvas, dashCloseBtn, mousePos);
    hitBoxes.push_back(UiHitBox{dashCloseBtn, UiHitTargetKind::LoGBackToHome, 0});

    const bool clockedIn = game.IsClockedInToday();

    // EN: Left column card: MI HORARIO HOY & interactive Clock-In / Clock-Out timeline
    // ES: Tarjeta izquierda: MI HORARIO HOY y botones de marcaje de Ingreso / Salida
    const RectInt scheduleCard{124, 44, 198, 304};
    canvas.FillRoundedRect(scheduleCard, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(scheduleCard, ColorRGBA{222, 228, 236, 255});
    canvas.DrawText(scheduleCard.posX + 46, scheduleCard.posY + 12,
                    PickLangText(lang, "MI HORARIO HOY", "MY SCHEDULE TODAY"),
                    ColorRGBA{71, 85, 105, 255}, 1);
    canvas.DrawText(scheduleCard.posX + 40, scheduleCard.posY + 24,
                    std::string(PickLangText(lang, "DIA ", "DAY ")) +
                        std::to_string(game.GetCurrentDayIndex()) +
                        std::string(PickLangText(lang, " - TURNO ACTIVO", " - ACTIVE SHIFT")),
                    kTextMuted, 1);

    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 46,
                    PickLangText(lang, "INICIO SHIFT", "SHIFT START"), kTextMuted, 1);
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 58, "09:00 hs.", kTextDark, 1);
    canvas.DrawText(scheduleCard.posX + 114, scheduleCard.posY + 46,
                    PickLangText(lang, "FINAL SHIFT", "SHIFT END"), kTextMuted, 1);
    canvas.DrawText(scheduleCard.posX + 114, scheduleCard.posY + 58, "17:00 hs.", kTextDark, 1);

    // EN: Vertical timeline connector between Ingreso and Salida punch buttons
    // ES: Conector vertical entre los botones de marcaje de Ingreso y Salida
    canvas.DrawLine(scheduleCard.posX + 62, scheduleCard.posY + 98,
                    scheduleCard.posX + 62, scheduleCard.posY + 140,
                    ColorRGBA{203, 213, 225, 255});

    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 86, "09:00", kTextMuted, 1);
    const RectInt punchInBtn{scheduleCard.posX + 52, scheduleCard.posY + 78, 132, 24};
    const bool inHover = punchInBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(punchInBtn,
                           clockedIn ? ColorRGBA{220, 252, 231, 255}
                                     : (inHover ? ColorRGBA{16, 158, 118, 255} : kMintHub));
    canvas.DrawRoundedRect(punchInBtn, clockedIn ? kGreenOnline : kMintHub);
    canvas.DrawText(punchInBtn.posX + 12, punchInBtn.posY + 8,
                    clockedIn ? PickLangText(lang, "Ingreso: MARCADO", "Clock In: LOGGED")
                              : PickLangText(lang, "Marcar Ingreso", "Clock In"),
                    clockedIn ? ColorRGBA{21, 128, 61, 255} : ColorRGBA{255, 255, 255, 255}, 1);
    if (!clockedIn) {
        hitBoxes.push_back(UiHitBox{punchInBtn, UiHitTargetKind::LoGTogglePunch, 0});
    }

    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 130, "17:00", kTextMuted, 1);
    const RectInt punchOutBtn{scheduleCard.posX + 52, scheduleCard.posY + 122, 132, 24};
    const bool outHover = punchOutBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(punchOutBtn,
                           clockedIn ? (outHover ? ColorRGBA{220, 38, 38, 255} : kRedDanger)
                                     : ColorRGBA{241, 245, 249, 255});
    canvas.DrawRoundedRect(punchOutBtn, clockedIn ? kRedDanger : ColorRGBA{203, 213, 225, 255});
    canvas.DrawText(punchOutBtn.posX + 14, punchOutBtn.posY + 8,
                    clockedIn ? PickLangText(lang, "Marcar Salida", "Clock Out")
                              : PickLangText(lang, "Salida: Pendiente", "Clock Out: Pending"),
                    clockedIn ? ColorRGBA{255, 255, 255, 255} : kTextMuted, 1);
    if (clockedIn) {
        hitBoxes.push_back(UiHitBox{punchOutBtn, UiHitTargetKind::LoGTogglePunch, 0});
    }

    canvas.FillRect(RectInt{scheduleCard.posX + 12, scheduleCard.posY + 166, scheduleCard.width - 24, 1},
                    ColorRGBA{226, 232, 240, 255});
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 178,
                    PickLangText(lang, "Estado actual:", "Current status:"), kTextMuted, 1);
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 190,
                    clockedIn ? PickLangText(lang, "JORNADA INICIADA", "SHIFT ACTIVE")
                              : PickLangText(lang, "SIN MARCAR ENTRADA", "NOT CLOCKED IN"),
                    clockedIn ? ColorRGBA{21, 128, 61, 255} : kAmberWarning, 1);

    canvas.FillRect(RectInt{scheduleCard.posX + 12, scheduleCard.posY + 216, scheduleCard.width - 24, 1},
                    ColorRGBA{226, 232, 240, 255});
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 228,
                    std::string(PickLangText(lang, "Mañana - Día ", "Tomorrow - Day ")) +
                        std::to_string(game.GetCurrentDayIndex() + 1),
                    kTextMuted, 1);
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 242,
                    PickLangText(lang, "INICIO 13:00  FINAL 19:00", "START 13:00  END 19:00"),
                    kTextDark, 1);
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 268,
                    PickLangText(lang, "Próximo descanso:", "Next day off:"), kTextMuted, 1);
    canvas.DrawText(scheduleCard.posX + 14, scheduleCard.posY + 280,
                    PickLangText(lang, "DÍA LIBRE", "DAY OFF"), kMintHub, 1);

    // EN: Right top card: AUSENTISMO: MES AL DIA with pixel-art timeline chart
    // ES: Tarjeta superior derecha: AUSENTISMO: MES AL DIA con gráfico pixel art
    const RectInt chartCard{332, 44, 296, 174};
    canvas.FillRoundedRect(chartCard, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(chartCard, ColorRGBA{222, 228, 236, 255});
    canvas.DrawText(chartCard.posX + 82, chartCard.posY + 10, "AUSENTISMO: MES AL DIA", ColorRGBA{71, 85, 105, 255}, 1);
    canvas.DrawText(chartCard.posX + 26, chartCard.posY + 26, "Ausentismo", kMintHub, 1);
    canvas.DrawText(chartCard.posX + 26, chartCard.posY + 40, "0 %", kTextDark, 2);
    canvas.DrawText(chartCard.posX + 76, chartCard.posY + 44, "v 20 %", kMintHub, 1);
    canvas.DrawText(chartCard.posX + 22, chartCard.posY + 60, "TARGET: 20 %", kTextMuted, 1);

    // Legend pills
    canvas.FillRect(RectInt{chartCard.posX + 114, chartCard.posY + 66, 12, 6}, ColorRGBA{6, 182, 212, 255});
    canvas.DrawText(chartCard.posX + 130, chartCard.posY + 66, "Aus.Pago", kTextMuted, 1);
    canvas.FillRect(RectInt{chartCard.posX + 186, chartCard.posY + 66, 12, 6}, ColorRGBA{236, 72, 153, 255});
    canvas.DrawText(chartCard.posX + 202, chartCard.posY + 66, "No Pago", kTextMuted, 1);

    const int axisY = chartCard.posY + 122;
    const int axisLeft = chartCard.posX + 28;
    const int axisRight = chartCard.posX + chartCard.width - 18;
    canvas.DrawText(chartCard.posX + 8, chartCard.posY + 86, "1.0", kTextMuted, 1);
    canvas.DrawText(chartCard.posX + 14, axisY - 3, "0", kTextMuted, 1);
    canvas.DrawText(chartCard.posX + 4, chartCard.posY + 150, "-1.0", kTextMuted, 1);
    canvas.DrawLine(axisLeft, chartCard.posY + 88, axisLeft, chartCard.posY + 156, ColorRGBA{203, 213, 225, 255});
    canvas.DrawLine(axisLeft, axisY, axisRight, axisY, ColorRGBA{245, 158, 11, 255});
    for (int nodeX = axisLeft + 10; nodeX <= axisRight - 8; nodeX += 24) {
        canvas.FillCircle(nodeX, axisY, 3, ColorRGBA{245, 158, 11, 255});
        canvas.FillCircle(nodeX, axisY, 1, ColorRGBA{255, 255, 255, 255});
    }

    // EN: Bottom right cards: NOVEDADES and SOLICITUDES: MES AL DIA
    // ES: Tarjetas inferiores derechas: NOVEDADES y SOLICITUDES: MES AL DIA
    const RectInt newsCard{332, 228, 144, 120};
    canvas.FillRoundedRect(newsCard, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(newsCard, ColorRGBA{222, 228, 236, 255});
    canvas.DrawText(newsCard.posX + 42, newsCard.posY + 12,
                    PickLangText(lang, "NOVEDADES", "NEWS"), ColorRGBA{71, 85, 105, 255}, 1);
    canvas.DrawWrappedText(newsCard.posX + 14, newsCard.posY + 46, newsCard.width - 28,
                           clockedIn ? PickLangText(lang, "Marcaje activo. Listo para abrir SuperSupport.",
                                                    "Clock-in active. Ready to open SuperSupport.")
                                     : PickLangText(lang, "NO EXISTEN NOVEDADES", "NO NEWS AVAILABLE"),
                           clockedIn ? ColorRGBA{21, 128, 61, 255} : kTextMuted, 2);

    const RectInt reqCard{484, 228, 144, 120};
    canvas.FillRoundedRect(reqCard, ColorRGBA{255, 255, 255, 255});
    canvas.DrawRoundedRect(reqCard, ColorRGBA{222, 228, 236, 255});
    canvas.DrawText(reqCard.posX + 12, reqCard.posY + 12,
                    PickLangText(lang, "SOLICITUDES: MES", "REQUESTS: MONTH"), ColorRGBA{71, 85, 105, 255}, 1);
    canvas.DrawText(reqCard.posX + 44, reqCard.posY + 34,
                    PickLangText(lang, "LICENCIAS", "TIME OFF"), kTextDark, 1);
    canvas.DrawWrappedText(reqCard.posX + 14, reqCard.posY + 60, reqCard.width - 28,
                           PickLangText(lang, "AUN NO EXISTEN DATOS PARA ESTE PERIODO",
                                        "NO DATA FOR THIS PERIOD YET"),
                           kTextMuted, 2);

    if (!game.GetFeedbackBanner().empty()) {
        const RectInt toastRect{124, kCanvasHeight - 20, kCanvasWidth - 134, 16};
        canvas.FillRoundedRect(toastRect, game.IsFeedbackPositive() ? kMintHub : kRedDanger);
        canvas.DrawText(toastRect.posX + 8, toastRect.posY + 4,
                        game.GetFeedbackBanner(), ColorRGBA{255, 255, 255, 255}, 1);
    }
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

    // EN: Vertical navigation icons (Metrics, Active Chats, Archive, SOPs Flowcharts)
    // ES: Íconos de navegación vertical (Métricas, Chats Activos, Archivo, SOPs Diagramas)
    for (int navIdx = 0; navIdx < 4; ++navIdx) {
        const RectInt navBtn{3, 38 + navIdx * 26, 22, 22};
        const bool isActive = (game.GetActiveNavTab() == navIdx);
        const bool isHovered = navBtn.Contains(mousePos.posX, mousePos.posY);

        if (isActive) {
            canvas.FillRoundedRect(navBtn, kActiveBlue);
        } else if (isHovered) {
            canvas.FillRoundedRect(navBtn, kNavyLight);
        }

        if (navIdx < 3) {
            PixelSprites::DrawNavIcon10(
                canvas, navBtn.posX + 6, navBtn.posY + 6, navIdx,
                isActive ? ColorRGBA{255, 255, 255, 255} : ColorRGBA{148, 163, 184, 255});
        } else {
            const ColorRGBA sopStroke = isActive ? ColorRGBA{255, 255, 255, 255} : kYellowWidget;
            canvas.FillRect(RectInt{navBtn.posX + 4, navBtn.posY + 4, 7, 5}, ColorRGBA{56, 189, 248, 255});
            canvas.DrawLine(navBtn.posX + 7, navBtn.posY + 9, navBtn.posX + 7, navBtn.posY + 12, sopStroke);
            canvas.DrawLine(navBtn.posX + 7, navBtn.posY + 12, navBtn.posX + 11, navBtn.posY + 12, sopStroke);
            canvas.FillRect(RectInt{navBtn.posX + 11, navBtn.posY + 10, 7, 5}, ColorRGBA{74, 222, 128, 255});
            canvas.DrawText(navBtn.posX + 2, navBtn.posY + 15, "SOP", sopStroke, 1);
        }

        hitBoxes.push_back(UiHitBox{navBtn, UiHitTargetKind::NavTab, navIdx});
    }

    // EN: Z Corp software emblem above the bottom logout button
    // ES: Emblema del software Z Corp sobre el botón inferior de cerrar sesión
    if (zCorpLogo24_.IsValid()) {
        canvas.BlitImage(6, kCanvasHeight - 58, zCorpLogo24_);
    }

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
    canvas.DrawText(queueX + 16, 6,
                    onlineActive ? PickLangText(game.GetLanguage(), "En línea", "Online")
                                 : PickLangText(game.GetLanguage(), "Fuera línea", "Offline"),
                    onlineActive ? kTextDark : kRedDanger, 1);
    hitBoxes.push_back(UiHitBox{statusToggleBtn, UiHitTargetKind::ToggleSupportOnlineBtn, 0});

    const auto& tickets = game.GetActiveTickets();
    const int rowHeight = 48;
    for (std::size_t idx = 0; idx < tickets.size(); ++idx) {
        const SupportTicket& ticket = tickets[idx];
        const int rowY = kTopBarHeight + static_cast<int>(idx) * rowHeight;
        const RectInt rowRect{queueX, rowY, kQueuePanelWidth - 1, rowHeight};
        const bool isSelected = !game.IsViewingClosedTicket() &&
                                (static_cast<int>(idx) == game.GetSelectedTicketIndex());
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

        if (ticket.isClosedByCaller) {
            canvas.DesaturateAndBlurRect(rowRect);
            if (isSelected) {
                canvas.FillRect(RectInt{queueX, rowY, 3, rowHeight}, ColorRGBA{100, 116, 139, 255});
            }
            canvas.FillRect(RectInt{queueX, rowY + rowHeight - 1, kQueuePanelWidth - 1, 1},
                            ColorRGBA{180, 188, 198, 255});
            const RectInt closedBadge{queueX + 32, rowY + 30, 48, 11};
            canvas.FillRoundedRect(closedBadge, ColorRGBA{100, 116, 139, 255});
            canvas.DrawText(closedBadge.posX + 4, closedBadge.posY + 2,
                            PickLangText(game.GetLanguage(), "CERRADO", "CLOSED"),
                            ColorRGBA{241, 245, 249, 255}, 1);
        } else {
            const std::string slaText = FormatClockMmSs(ticket.slaRemainingSeconds);
            canvas.FillRoundedRect(RectInt{queueX + 32, rowY + 30, 36, 11}, ringColor);
            canvas.DrawText(queueX + 35, rowY + 32, slaText, ColorRGBA{255, 255, 255, 255}, 1);

            if (ticket.unreadCount > 0) {
                canvas.FillCircle(queueX + kQueuePanelWidth - 10, rowY + 35, 3, kRedDanger);
            }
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

    const GameLanguage lang = game.GetLanguage();
    const std::string weekPrefix = std::string(PickLangText(lang, "S", "W")) +
                                   std::to_string(game.GetCurrentWeekIndex()) + " ";
    const std::string hudLeft = game.IsEndlessMode()
        ? (weekPrefix + "INF $" + std::to_string(game.GetPlayerMoney()))
        : (weekPrefix + "D" + std::to_string(game.GetCurrentDayIndex()) + "/" +
           std::to_string(game.GetActiveWorkDays()) + " $" + std::to_string(game.GetPlayerMoney()));
    canvas.DrawText(chatX + 6, 6, hudLeft, kTextDark, 1);

    // EN: Dynamic demand badge centered in HUD (pulses when Insane)
    // ES: Insignia de demanda dinámica centrada en el HUD (pulsa en Demencial)
    const DemandLevel demand = game.GetCurrentDemandLevel();
    const std::string demandStr = "DEM:" + std::string(GetDemandLabel(demand));
    const int demandWidth = canvas.MeasureTextWidth(demandStr) + 8;
    const int demandX = chatX + (kChatPanelWidth - demandWidth) / 2 - 4;
    const bool insanePulse = (demand == DemandLevel::Insane) &&
                             (std::fmod(game.GetAnimationClockSeconds(), 0.6F) < 0.3F);
    const ColorRGBA demandBg = insanePulse ? ColorRGBA{185, 28, 28, 255} : GetDemandColor(demand);
    canvas.FillRoundedRect(RectInt{demandX, 3, demandWidth, 13}, demandBg);
    canvas.DrawText(demandX + 4, 6, demandStr, ColorRGBA{255, 255, 255, 255}, 1);

    const std::string hudClock = game.GetFormattedInGameTime();
    const std::string hudRight = hudClock + " " + std::to_string(game.GetCsatPercent()) + "% " +
        FormatClockMmSs(game.GetShiftRemainingSeconds());
    const int rightWidth = canvas.MeasureTextWidth(hudRight);
    canvas.DrawText(chatX + kChatPanelWidth - rightWidth - 6, 6, hudRight, kActiveBlue, 1);

    const SupportTicket* ticketPtr = game.GetDisplayedTicket();
    if (ticketPtr == nullptr) {
        if (!game.IsSupportOnline()) {
            canvas.DrawText(chatX + 26, 110,
                            PickLangText(lang, "Estado: FUERA DE LÍNEA", "Status: OFFLINE"),
                            kRedDanger, 1);
            canvas.DrawText(chatX + 26, 128,
                            PickLangText(lang, "Haz clic en 'Fuera línea' arriba a la izquierda",
                                         "Click 'Offline' at the top left"),
                            kTextDark, 1);
            canvas.DrawText(chatX + 26, 142,
                            PickLangText(lang, "para ponerte En línea y empezar a trabajar.",
                                         "to go Online and start receiving tickets."),
                            kTextMuted, 1);
        } else {
            canvas.DrawText(chatX + 40, 120,
                            PickLangText(lang, "Esperando nuevos tickets...", "Waiting for new tickets..."),
                            kTextMuted, 1);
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
            ? std::string(PickLangText(lang, "ESCUCHANDO...", "LISTENING..."))
            : (std::string(PickLangText(lang, "LLAMADA ", "CALL ")) + FormatClockMmSs(game.GetPhoneCallSeconds()));
        canvas.DrawText(callBanner.posX + 26, callBanner.posY + 6, callLabel,
                        ColorRGBA{255, 255, 255, 255}, 1);

        const RectInt micBtn{callBanner.posX + callBanner.width - 122, callBanner.posY + 2, 64, 16};
        const bool micActive = game.IsRecordingMic();
        canvas.FillRoundedRect(micBtn, micActive ? kAmberWarning : kActiveBlue);
        canvas.DrawText(micBtn.posX + (micActive ? 4 : 14), micBtn.posY + 4,
                        micActive ? PickLangText(lang, "Enviar Voz", "Send Voice")
                                  : PickLangText(lang, "Hablar", "Speak"),
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{micBtn, UiHitTargetKind::ToggleMicRecordBtn, 0});

        const RectInt hangupBtn{callBanner.posX + callBanner.width - 54, callBanner.posY + 2, 50, 16};
        canvas.FillRoundedRect(hangupBtn, hangupBtn.Contains(mousePos.posX, mousePos.posY)
            ? ColorRGBA{220, 38, 38, 255} : kRedDanger);
        canvas.DrawText(hangupBtn.posX + 7, hangupBtn.posY + 4,
                        PickLangText(lang, "Colgar", "Hang Up"),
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
        std::string_view spanishLabel;
        std::string_view englishLabel;
    };
    constexpr std::array<PillDef, 6> kPills = {{
        {QuickReplyKind::Greeting,       "1:Saludo",    "1:Greet"},
        {QuickReplyKind::NeedInfo,       "2:FaltaInfo", "2:NeedInfo"},
        {QuickReplyKind::HoldOn,         "3:Espera",    "3:HoldOn"},
        {QuickReplyKind::VerifyLocation, "4:VerGPS",    "4:ChkGPS"},
        {QuickReplyKind::Empathy,        "5:Empatía",   "5:Empathy"},
        {QuickReplyKind::Closing,        "6:Cierre",    "6:Close"}
    }};

    int pillCursorX = chatX + 6;
    int pillCursorY = quickReplyAreaY + 5;
    for (const auto& pill : kPills) {
        const std::string_view pillLabel = PickLangText(lang, pill.spanishLabel, pill.englishLabel);
        const int pillWidth = canvas.MeasureTextWidth(pillLabel) + 10;
        if (pillCursorX + pillWidth > chatX + kChatPanelWidth - 6) {
            pillCursorX = chatX + 6;
            pillCursorY += 16;
        }
        const RectInt pillRect{pillCursorX, pillCursorY, pillWidth, 13};
        const bool isHovered = pillRect.Contains(mousePos.posX, mousePos.posY);

        canvas.FillRoundedRect(pillRect, isHovered ? ColorRGBA{186, 230, 253, 255} : kSkyPillBg);
        canvas.DrawRoundedRect(pillRect, kSkyPillBorder);
        canvas.DrawText(pillRect.posX + 5, pillRect.posY + 3, pillLabel, ColorRGBA{3, 105, 161, 255}, 1);

        hitBoxes.push_back(UiHitBox{pillRect, UiHitTargetKind::QuickReply,
                                    static_cast<int>(pill.kind)});
        pillCursorX += pillWidth + 4;
    }

    // EN: AI typing indicator when CustomerAI is running inference in background
    // ES: Indicador de escritura cuando CustomerAI ejecuta inferencia en segundo plano
    if (game.IsAiThinking()) {
        canvas.DrawText(chatX + 10, quickReplyAreaY - 12,
                        PickLangText(lang, "Cliente escribiendo...", "Customer typing..."), kActiveBlue, 1);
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
                        cursorBlink ? PickLangText(lang, "Escribe respuesta...|", "Type reply...|")
                                    : PickLangText(lang, "Escribe respuesta...", "Type reply..."),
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
    canvas.DrawText(sendBtn.posX + 6, sendBtn.posY + 6,
                    PickLangText(lang, "Enviar", "Send"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{sendBtn, UiHitTargetKind::SendDraftBtn, 0});

    // EN: Bottom action bar ("Finalizar chat" & "Cerrar Ticket")
    // ES: Barra inferior ("Finalizar chat" y "Cerrar Ticket")
    const RectInt endChatBtn{chatX + 6, kCanvasHeight - 21, 86, 16};
    canvas.FillRoundedRect(endChatBtn, kPanelWhite);
    canvas.DrawRoundedRect(endChatBtn, kRedDanger);
    canvas.DrawText(endChatBtn.posX + 8, endChatBtn.posY + 5,
                    PickLangText(lang, "Finalizar", "End Chat"), kRedDanger, 1);
    hitBoxes.push_back(UiHitBox{endChatBtn, UiHitTargetKind::EndChatBtn, 0});

    const RectInt closeTicketBtn{chatX + kChatPanelWidth - 98, kCanvasHeight - 21, 92, 16};
    const bool closeHover = closeTicketBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(closeTicketBtn, closeHover ? kActiveBlueHover : kActiveBlue);
    canvas.DrawText(closeTicketBtn.posX + 8, closeTicketBtn.posY + 5,
                    PickLangText(lang, "Cerrar [Ent]", "Close [Ent]"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{closeTicketBtn, UiHitTargetKind::CloseTicketBtn, 0});

    if (game.IsViewingClosedTicket() || (ticketPtr != nullptr && ticketPtr->isClosedByCaller)) {
        canvas.DesaturateAndBlurRect(
            RectInt{chatX, kTopBarHeight, kChatPanelWidth, kCanvasHeight - kTopBarHeight - 24});
        const RectInt closedBanner{chatX + 54, kCanvasHeight - 44, kChatPanelWidth - 108, 18};
        canvas.FillRoundedRect(closedBanner, ColorRGBA{71, 85, 105, 240});
        canvas.DrawRoundedRect(closedBanner, ColorRGBA{148, 163, 184, 255});
        canvas.DrawText(closedBanner.posX + 18, closedBanner.posY + 5,
                        PickLangText(lang, "CHAT CERRADO", "CHAT CLOSED"),
                        ColorRGBA{241, 245, 249, 255}, 1);
    }
}

void GameRenderer::RenderInspectorPanel(PixelCanvas& canvas, const SupportGame& game,
                                        const PointInt mousePos,
                                        std::vector<UiHitBox>& hitBoxes) const {
    const int inspX = kNavSidebarWidth + kQueuePanelWidth + kChatPanelWidth;
    canvas.FillRect(RectInt{inspX, 0, kInspectorPanelWidth, kCanvasHeight}, kPanelWhite);
    canvas.FillRect(RectInt{inspX, 0, 1, kCanvasHeight}, kBorderGray);

    const GameLanguage lang = game.GetLanguage();
    const SupportTicket* ticketPtr = game.GetDisplayedTicket();
    if (ticketPtr == nullptr) {
        canvas.DrawText(inspX + 16, 40,
                        PickLangText(lang, "Sin ticket activo", "No active ticket"), kTextMuted, 1);
        return;
    }
    const SupportTicket& ticket = *ticketPtr;

    // EN: Inspector header card with avatar, caller name, role, Call and Close buttons
    // ES: Cabecera del inspector con avatar, nombre, rol y botones Llamar y Cerrar
    PixelSprites::DrawCallerAvatar16(canvas, inspX + 8, 6,
                                     game.GetActiveVertical(), ticket.avatarVariant);
    canvas.DrawText(inspX + 26, 7, TruncateLabel(ticket.callerName, 11), kTextDark, 1);
    canvas.DrawText(inspX + 26, 17, TruncateLabel(ticket.callerRole, 11), kTextMuted, 1);

    const bool callingThisTicket = game.IsPhoneCallActive() &&
                                   (game.GetPhoneCallTicketId() == ticket.ticketId);
    const RectInt callBtn{inspX + kInspectorPanelWidth - 126, 7, 50, 17};
    canvas.FillRoundedRect(callBtn, callingThisTicket ? kRedDanger : kGreenOnline);
    canvas.DrawText(callBtn.posX + 7, callBtn.posY + 5,
                    callingThisTicket ? PickLangText(lang, "Colgar", "HangUp")
                                      : PickLangText(lang, "Llamar", "Call"),
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{callBtn, UiHitTargetKind::TogglePhoneCallBtn, 0});

    const RectInt topCloseBtn{inspX + kInspectorPanelWidth - 72, 7, 48, 17};
    canvas.FillRoundedRect(topCloseBtn, kActiveBlue);
    canvas.DrawText(topCloseBtn.posX + 6, topCloseBtn.posY + 5,
                    PickLangText(lang, "Cerrar", "Close"), ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{topCloseBtn, UiHitTargetKind::CloseTicketBtn, 0});

    canvas.FillRect(RectInt{inspX + 1, 29, kInspectorPanelWidth - 1, 1}, kBorderGray);

    // EN: Metadata grid (Order/Case, Vertical, Event, Unit ID, Status, Tags)
    // ES: Cuadrícula de metadatos (Caso, Vertical, Evento, Unidad ID, Estado, Etiquetas)
    canvas.DrawText(inspX + 8, 35, PickLangText(lang, "Caso", "Case"), kTextMuted, 1);
    canvas.DrawText(inspX + 8, 45, ticket.orderCode, kTextDark, 1);

    canvas.DrawText(inspX + 76, 35, "Vertical", kTextMuted, 1);
    canvas.DrawText(inspX + 76, 45, TruncateLabel(ticket.verticalCategory, 11), kTextDark, 1);

    canvas.DrawText(inspX + 148, 35, PickLangText(lang, "Evento", "Event"), kTextMuted, 1);
    canvas.FillCircle(inspX + 151, 48, 2, kGreenOnline);
    canvas.DrawText(inspX + 156, 45, TruncateLabel(ticket.eventLabel, 11), kTextDark, 1);

    canvas.DrawText(inspX + 8, 59, PickLangText(lang, "Unidad ID", "Unit ID"), kTextMuted, 1);
    canvas.DrawText(inspX + 8, 69, ticket.unitIdentifier, kTextDark, 1);

    canvas.DrawText(inspX + 76, 59, PickLangText(lang, "Estado", "Status"), kTextMuted, 1);
    canvas.DrawText(inspX + 76, 69, TruncateLabel(ticket.statusLabel, 12), kTextDark, 1);

    // EN: Display contact mood pill in inspector header with semantic tint
    // ES: Mostrar píldora de humor del contacto en la cabecera del inspector con tinte semántico
    const std::string_view moodLabel = GetCustomerMoodLabel(ticket.mood, lang);
    ColorRGBA moodPillBg{241, 245, 249, 255};
    ColorRGBA moodTextCol = kTextDark;
    if (ticket.mood == CustomerMood::Spam) {
        moodPillBg = ColorRGBA{254, 243, 199, 255};
        moodTextCol = ColorRGBA{146, 64, 14, 255};
    } else if (ticket.mood == CustomerMood::Aggressive || ticket.mood == CustomerMood::Upset ||
               ticket.mood == CustomerMood::Scared) {
        moodPillBg = ColorRGBA{254, 226, 226, 255};
        moodTextCol = ColorRGBA{153, 27, 27, 255};
    }
    canvas.DrawText(inspX + 156, 59, PickLangText(lang, "Humor", "Mood"), kTextMuted, 1);
    canvas.FillRoundedRect(RectInt{inspX + 156, 67, 68, 11}, moodPillBg);
    canvas.DrawText(inspX + 160, 69, TruncateLabel(moodLabel, 10), moodTextCol, 1);

    // EN: 4 Inspector sub-tabs (Ticket, Mapa, Perfil, Actividad)
    // ES: 4 sub-pestañas del inspector (Ticket, Mapa, Perfil, Actividad)
    const int tabsY = 85;
    canvas.FillRect(RectInt{inspX + 1, tabsY + 15, kInspectorPanelWidth - 1, 1}, kBorderGray);

    struct TabDef {
        InspectorTab tab;
        std::string_view spanishLabel;
        std::string_view englishLabel;
    };
    constexpr std::array<TabDef, 4> kTabs = {{
        {InspectorTab::Ticket,      "Ticket", "Ticket"},
        {InspectorTab::MapDispatch, "Mapa",   "Map"},
        {InspectorTab::Profile,     "Perfil", "Profile"},
        {InspectorTab::Activity,    "Act.",   "Log"}
    }};

    const int tabWidth = (kInspectorPanelWidth - 8) / 4;
    for (std::size_t idx = 0; idx < kTabs.size(); ++idx) {
        const RectInt tabRect{inspX + 4 + static_cast<int>(idx) * tabWidth, tabsY, tabWidth, 15};
        const bool isActive = (game.GetActiveInspectorTab() == kTabs[idx].tab);
        canvas.DrawText(tabRect.posX + 8, tabRect.posY + 4,
                        PickLangText(lang, kTabs[idx].spanishLabel, kTabs[idx].englishLabel),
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
                CaseGenerator::GetActionButtonLabel(kind, game.GetActiveVertical(), game.GetLanguage());
            canvas.DrawText(btnRect.posX + 6, btnRect.posY + 7, label, textColor, 1);

            hitBoxes.push_back(UiHitBox{btnRect, UiHitTargetKind::ActionBtn, static_cast<int>(kind)});
        }

        if (ticket.hasAppliedAction) {
            canvas.FillRoundedRect(RectInt{inspX + 8, kCanvasHeight - 36, kInspectorPanelWidth - 16, 24},
                                   ColorRGBA{220, 252, 231, 255});
            canvas.DrawText(inspX + 14, kCanvasHeight - 28,
                            PickLangText(lang, "Acción lista! Presiona Cerrar Ticket",
                                         "Action ready! Press Close Ticket"),
                            ColorRGBA{22, 101, 52, 255}, 1);
        }
        return;
    }

    if (game.GetActiveInspectorTab() == InspectorTab::MapDispatch) {
        const RectInt mapRect{inspX + 8, bodyY, kInspectorPanelWidth - 16, 136};
        canvas.FillRect(mapRect, ColorRGBA{15, 23, 42, 255});
        canvas.DrawRoundedRect(mapRect, kBorderGray);

        // EN: Live tile telemetry under cursor or route distances
        // ES: Telemetría en vivo de la celda bajo el cursor o distancias de rutas
        const MapEngine& mapRef = game.GetMapEngine();
        const PointInt hoveredTile = mapRef.GetHoveredTile();
        std::string lineOneText;
        if (hoveredTile.posX >= 0 && hoveredTile.posY >= 0) {
            const MapTileData tileData = mapRef.GetTile(hoveredTile.posX, hoveredTile.posY);
            lineOneText = "T(" + std::to_string(hoveredTile.posX) + "," +
                          std::to_string(hoveredTile.posY) + ") " +
                          std::string(GetMapTileKindLabel(tileData.tileKind, lang)) +
                          (tileData.walkable
                              ? (" C:" + std::to_string(tileData.moveCost))
                              : " [Bloq]");
        } else {
            const int distInt = static_cast<int>(std::lround(mapRef.GetPrimaryRoute().euclideanDistance));
            const int zoomTenths = static_cast<int>(std::lround(game.GetMapCamera().GetZoomLevel() * 10.0F));
            lineOneText = "Dist:" + std::to_string(distInt) + " | Zoom:" +
                          std::to_string(zoomTenths / 10) + "." + std::to_string(zoomTenths % 10) + "x";
        }
        canvas.DrawText(inspX + 8, bodyY + 140, TruncateLabel(lineOneText, 34), kTextDark, 1);

        // EN: Zoom In (+), Zoom Out (-), Debug (F3), Palette (F4), and Routes/Compare buttons
        // ES: Botones Zoom (+), (-), Debug (F3), Paleta (F4) y Rutas/Comparar
        const RectInt zoomInBtn{inspX + 8, bodyY + 152, 20, 16};
        canvas.FillRoundedRect(zoomInBtn, ColorRGBA{30, 41, 59, 255});
        canvas.DrawText(zoomInBtn.posX + 7, zoomInBtn.posY + 4, "+", ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{zoomInBtn, UiHitTargetKind::MapZoomInBtn, 0});

        const RectInt zoomOutBtn{inspX + 30, bodyY + 152, 20, 16};
        canvas.FillRoundedRect(zoomOutBtn, ColorRGBA{30, 41, 59, 255});
        canvas.DrawText(zoomOutBtn.posX + 7, zoomOutBtn.posY + 4, "-", ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{zoomOutBtn, UiHitTargetKind::MapZoomOutBtn, 0});

        const RectInt debugBtn{inspX + 52, bodyY + 152, 48, 16};
        const bool debugOn = mapRef.IsDebugOverlayEnabled();
        canvas.FillRoundedRect(debugBtn, debugOn ? ColorRGBA{22, 163, 74, 255} : ColorRGBA{51, 65, 85, 255});
        canvas.DrawText(debugBtn.posX + 4, debugBtn.posY + 4,
                        debugOn ? "F3:ON" : "F3:OF", ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{debugBtn, UiHitTargetKind::MapToggleDebugBtn, 0});

        const RectInt paletteBtn{inspX + 102, bodyY + 152, 54, 16};
        canvas.FillRoundedRect(paletteBtn, ColorRGBA{30, 64, 175, 255});
        canvas.DrawText(paletteBtn.posX + 4, paletteBtn.posY + 4,
                        TruncateLabel(GetMapPaletteLabel(game.GetActiveMapPalette(), lang), 8),
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{paletteBtn, UiHitTargetKind::MapCyclePaletteBtn, 0});

        const RectInt routesBtn{inspX + 158, bodyY + 152, kInspectorPanelWidth - 166, 16};
        const bool routesOn = mapRef.IsRoutesVisible();
        const bool compareOn = mapRef.IsCompareRoutesEnabled();
        canvas.FillRoundedRect(routesBtn,
                               !routesOn ? ColorRGBA{71, 85, 105, 255}
                                         : (compareOn ? ColorRGBA{147, 51, 234, 255} : ColorRGBA{8, 145, 178, 255}));
        canvas.DrawText(routesBtn.posX + 4, routesBtn.posY + 4,
                        !routesOn ? "Rutas:0" : (compareOn ? "Comp:AB" : "Ruta:A"),
                        ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{routesBtn, UiHitTargetKind::MapToggleRoutesBtn, 0});

        // EN: Route comparison summary line (Primary Route A vs Alternate Route B)
        // ES: Línea comparativa de rutas (Ruta Primaria A vs Ruta Alterna B)
        const MapRouteResult& routeA = mapRef.GetPrimaryRoute();
        const MapRouteResult& routeB = mapRef.GetAlternateRoute();
        std::string routeLine;
        if (routeA.found && routeB.found) {
            routeLine = "A:" + std::to_string(routeA.totalSteps) + "c($" + std::to_string(routeA.totalMoveCost) +
                        ") B:" + std::to_string(routeB.totalSteps) + "c($" + std::to_string(routeB.totalMoveCost) + ")";
        } else if (routeA.found) {
            routeLine = "Ruta A: " + std::to_string(routeA.totalSteps) + " celdas";
        } else {
            routeLine = std::string(PickLangText(lang, "Clic en mapa: marcar Pin GPS", "Click map: mark GPS Pin"));
        }
        canvas.DrawText(inspX + 8, bodyY + 173, TruncateLabel(routeLine, 34), kTextMuted, 1);

        const RectInt fixPinBtn{inspX + 8, bodyY + 191, kInspectorPanelWidth - 16, 21};
        canvas.FillRoundedRect(fixPinBtn, kActiveBlue);
        canvas.DrawText(fixPinBtn.posX + 42, fixPinBtn.posY + 7,
                        PickLangText(lang, "Corregir Pin GPS", "Fix GPS Pin"), ColorRGBA{255, 255, 255, 255}, 1);
        hitBoxes.push_back(UiHitBox{fixPinBtn, UiHitTargetKind::MapFixPinBtn, 0});
        return;
    }

    if (game.GetActiveInspectorTab() == InspectorTab::Profile) {
        canvas.DrawText(inspX + 8, bodyY,
                        PickLangText(lang, "Perfil de Usuario / Unidad", "User / Unit Profile"), kTextDark, 1);
        canvas.DrawText(inspX + 8, bodyY + 16,
                        std::string(PickLangText(lang, "Nombre: ", "Name: ")) + ticket.callerName, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 28,
                        std::string(PickLangText(lang, "Rol: ", "Role: ")) + ticket.callerRole, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 40, "ID: " + ticket.unitIdentifier, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 52,
                        std::string(PickLangText(lang, "Detalle: ", "Detail: ")) + ticket.paymentOrSeverity, kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 64, "Tag: " + ticket.primaryTag + " / " + ticket.secondaryTag,
                        kTextMuted, 1);
        canvas.DrawText(inspX + 8, bodyY + 76,
                        std::string(PickLangText(lang, "Humor: ", "Mood: ")) +
                        std::string(GetCustomerMoodLabel(ticket.mood, lang)),
                        kTextDark, 1);
        canvas.DrawText(inspX + 8, bodyY + 88,
                        std::string(PickLangText(lang, "Condicion: ", "Condition: ")) +
                        std::string(GetContactConditionLabel(ticket.condition, lang)),
                        kTextMuted, 1);
        return;
    }

    // EN: Activity log tab
    // ES: Pestaña de registro de actividad
    canvas.DrawText(inspX + 8, bodyY,
                    PickLangText(lang, "Registro de Actividad:", "Activity Log:"), kTextDark, 1);
    int logY = bodyY + 14;
    for (const std::string& entry : ticket.activityLog) {
        logY += canvas.DrawWrappedText(inspX + 8, logY, kInspectorPanelWidth - 16,
                                       "* " + entry, kTextMuted, 2) + 4;
    }
}

void GameRenderer::RenderMetricsOverlay(PixelCanvas& canvas, const SupportGame& game,
                                        const PointInt mousePos,
                                        std::vector<UiHitBox>& hitBoxes) const {
    const RectInt panel{kNavSidebarWidth + 12, 28, 290, 210};
    canvas.FillRoundedRect(panel, kPanelWhite);
    canvas.DrawRoundedRect(panel, kActiveBlue);
    canvas.FillRect(RectInt{panel.posX + 1, panel.posY + 1, panel.width - 2, 20}, kNavySidebar);

    const GameLanguage lang = game.GetLanguage();
    const bool isArchive = (game.GetActiveNavTab() == 2);
    canvas.DrawText(panel.posX + 10, panel.posY + 7,
                    isArchive ? PickLangText(lang, "HISTORIAL DE TICKETS", "TICKET HISTORY")
                              : PickLangText(lang, "MÉTRICAS DEL TURNO", "SHIFT METRICS"),
                    ColorRGBA{255, 255, 255, 255}, 1);

    // EN: Close X button returning to the main Chat view (NavTab 1)
    // ES: Botón X de cierre que regresa a la vista principal de Chats (NavTab 1)
    const RectInt closeOverlayBtn{panel.posX + panel.width - 18, panel.posY + 3, 14, 15};
    DrawWindowCloseButton(canvas, closeOverlayBtn, mousePos);
    hitBoxes.push_back(UiHitBox{closeOverlayBtn, UiHitTargetKind::NavTab, 1});

    if (!isArchive) {
        const KpiMetrics& daily = game.GetDailyKpi();
        canvas.DrawText(panel.posX + 12, panel.posY + 30,
                        std::string(PickLangText(lang, "Día ", "Day ")) + std::to_string(game.GetCurrentDayIndex()) + "/" +
                        std::to_string(game.GetActiveWorkDays()) +
                        std::string(PickLangText(lang, " | Puntaje: ", " | Score: ")) + std::to_string(game.GetScore()),
                        kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 46,
                        std::string(PickLangText(lang, "AHT (Manejo): ", "AHT (Handle): ")) + FormatClockMmSs(daily.GetAhtSeconds()), kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 60,
                        std::string(PickLangText(lang, "ATT (Respuesta): ", "ATT (Reply): ")) + FormatClockMmSs(daily.GetAttSeconds()), kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 74,
                        std::string(PickLangText(lang, "WUT (Cierre): ", "WUT (Wrap-up): ")) + FormatClockMmSs(daily.GetWutSeconds()), kTextDark, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 88,
                        std::string(PickLangText(lang, "ASAT (Satisfacción): ", "ASAT (Satisfaction): ")) + std::to_string(game.GetCsatPercent()) + "%",
                        kGreenOnline, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 106,
                        std::string(PickLangText(lang, "Resueltos: ", "Resolved: ")) + std::to_string(game.GetResolvedCount()) +
                        std::string(PickLangText(lang, " | Fallidos: ", " | Failed: ")) + std::to_string(game.GetFailedCount()), kTextMuted, 1);
        canvas.DrawText(panel.posX + 12, panel.posY + 128,
                        PickLangText(lang, "Haz clic en el ícono de Chat para volver.", "Click the Chat icon to return."), kTextMuted, 1);
        return;
    }

    int rowY = panel.posY + 30;
    const auto& archived = game.GetArchivedTickets();
    if (archived.empty()) {
        canvas.DrawText(panel.posX + 12, rowY,
                        PickLangText(lang, "Aún no hay tickets cerrados.", "No closed tickets yet."), kTextMuted, 1);
        return;
    }
    const int maxRows = 10;
    int shown = 0;
    for (auto it = archived.rbegin(); it != archived.rend() && shown < maxRows; ++it, ++shown) {
        const bool ok = (it->status == TicketStatus::Resolved);
        canvas.DrawText(panel.posX + 12, rowY,
                        it->orderCode + " " + TruncateLabel(it->callerName, 14) +
                        std::string(ok ? " [OK]" : PickLangText(lang, " [FALLO]", " [FAIL]")),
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
    DrawSnesGlobePanel(canvas, modalRect, false);
    const RectInt modalInner{modalRect.posX + 8, modalRect.posY + 30, modalRect.width - 16, modalRect.height - 38};
    canvas.FillRoundedRect(modalInner, kSnesGlobeCardBg);
    canvas.DrawRoundedRect(modalInner, kSnesGlobeOutline);

    const GameLanguage lang = game.GetLanguage();
    const bool isDaily = (game.GetScreenState() == GameScreenState::ShiftSummary);
    const bool isWeekly = (game.GetScreenState() == GameScreenState::WeeklySummary);

    std::string headerText = std::string(PickLangText(lang, "JUEGO EN PAUSA", "GAME PAUSED"));
    if (isDaily) {
        headerText = std::string(PickLangText(lang, "RESUMEN DÍA ", "DAY SUMMARY ")) +
            std::to_string(game.GetCurrentDayIndex()) + "/" +
            std::to_string(game.GetActiveWorkDays());
    } else if (isWeekly) {
        headerText = std::string(PickLangText(lang, "MÉTRICAS DE LA SEMANA (5 DÍAS)", "WEEKLY METRICS (5 DAYS)"));
    }
    DrawSnesShadowText(canvas, modalRect.posX + 14, modalRect.posY + 10, headerText,
                       ColorRGBA{255, 255, 255, 255});

    if (isDaily || isWeekly) {
        const KpiMetrics& kpi = isWeekly ? game.GetWeeklyKpi() : game.GetDailyKpi();
        const char grade = isWeekly ? game.ComputeWeeklyGrade() : game.ComputeShiftGrade();
        const int displayScore = isWeekly ? game.GetWeeklyScore() : game.GetScore();
        const int displayAsat = isWeekly ? kpi.GetAsatPercent() : game.GetCsatPercent();

        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 38,
                        std::string(PickLangText(lang, "CALIFICACIÓN: ", "GRADE: ")) + grade, kActiveBlue, 2);
        if (isWeekly) {
            canvas.DrawText(modalRect.posX + 190, modalRect.posY + 42,
                            std::string("TL: ") + std::string(game.GetAssignedTeamLeader().fullName),
                            kTextMuted, 1);
        }
        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 64,
                        std::string(isWeekly ? PickLangText(lang, "Puntaje Semanal: ", "Weekly Score: ")
                                             : PickLangText(lang, "Puntaje del Día: ", "Daily Score: ")) +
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
                        std::string(PickLangText(lang, "Resueltos: ", "Resolved: ")) + std::to_string(kpi.resolvedCount) +
                        std::string(PickLangText(lang, " | Fallidos: ", " | Failed: ")) + std::to_string(kpi.failedCount), kTextMuted, 1);
    } else {
        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 54,
                        std::string(PickLangText(lang, "Día ", "Day ")) + std::to_string(game.GetCurrentDayIndex()) + "/" +
                        std::to_string(game.GetActiveWorkDays()) +
                        std::string(PickLangText(lang, " pausado - ", " paused - ")) +
                        std::string(GetVerticalTitle(game.GetActiveVertical())),
                        kTextDark, 1);
        canvas.DrawText(modalRect.posX + 20, modalRect.posY + 74,
                        PickLangText(lang, "Presiona Esc o el botón para continuar.",
                                     "Press Esc or the button to continue."),
                        kTextMuted, 1);
    }

    const RectInt snapBtn{modalRect.posX + 20, modalRect.posY + 148, 310, 24};
    const bool snapHover = snapBtn.Contains(mousePos.posX, mousePos.posY);
    DrawSnesTintedPanel(canvas, snapBtn, ColorRGBA{72, 54, 132, 255}, snapHover);
    canvas.DrawText(snapBtn.posX + 56, snapBtn.posY + 8,
                    std::string(PickLangText(lang, "Guardar Partida (Ranura ", "Save Game (Slot ")) +
                        std::to_string(game.GetActiveSaveSlot() + 1) + ")",
                    ColorRGBA{255, 255, 255, 255}, 1);
    hitBoxes.push_back(UiHitBox{snapBtn, UiHitTargetKind::QuickSaveSnapshot, 0});

    const RectInt primaryBtn{modalRect.posX + 20, modalRect.posY + 180, 145, 26};
    const bool primHover = primaryBtn.Contains(mousePos.posX, mousePos.posY);
    DrawSnesTintedPanel(canvas, primaryBtn, kActiveBlue, primHover);
    const std::string_view primaryLabel = isDaily ? PickLangText(lang, "Siguiente Día", "Next Day")
        : (isWeekly ? PickLangText(lang, "Nueva Semana", "New Week")
                    : PickLangText(lang, "Continuar", "Resume"));
    canvas.DrawText(primaryBtn.posX + 22, primaryBtn.posY + 9, primaryLabel,
                    ColorRGBA{255, 255, 255, 255}, 1);
    const UiHitTargetKind primaryTarget = isDaily ? UiHitTargetKind::StartNextDayBtn
        : (isWeekly ? UiHitTargetKind::RestartShiftBtn : UiHitTargetKind::PauseToggleBtn);
    hitBoxes.push_back(UiHitBox{primaryBtn, primaryTarget, 0});

    const RectInt menuBtn{modalRect.posX + 185, modalRect.posY + 180, 145, 26};
    const bool menuHover = menuBtn.Contains(mousePos.posX, mousePos.posY);
    canvas.FillRoundedRect(menuBtn, menuHover ? ColorRGBA{226, 232, 240, 255} : ColorRGBA{241, 245, 249, 255});
    canvas.DrawRoundedRect(menuBtn, kBorderGray);
    canvas.DrawText(menuBtn.posX + 22, menuBtn.posY + 9,
                    PickLangText(lang, "Elegir Servicio", "Choose Service"), kTextDark, 1);
    hitBoxes.push_back(UiHitBox{menuBtn, UiHitTargetKind::ReturnMenuBtn, 0});
}

void GameRenderer::RenderCheatConsoleOverlay(PixelCanvas& canvas, const SupportGame& game) const {
    if (game.IsRealModeEnabled() && !game.IsCheatConsoleOpen()) {
        const RectInt badge{kCanvasWidth - 68, 3, 64, 13};
        canvas.FillRoundedRect(badge, ColorRGBA{6, 78, 59, 230});
        canvas.DrawRoundedRect(badge, ColorRGBA{16, 185, 129, 255});
        canvas.DrawText(badge.posX + 6, badge.posY + 3, "REALMODE", ColorRGBA{167, 243, 208, 255}, 1);
    }

    if (!game.IsCheatConsoleOpen()) {
        return;
    }

    const RectInt consoleRect{110, 44, 420, 84};
    canvas.FillRoundedRect(consoleRect, ColorRGBA{15, 23, 42, 245});
    canvas.DrawRoundedRect(consoleRect, ColorRGBA{34, 211, 238, 255});
    canvas.FillRect(RectInt{consoleRect.posX + 1, consoleRect.posY + 1, consoleRect.width - 2, 18},
                    ColorRGBA{30, 41, 59, 255});
    canvas.DrawText(consoleRect.posX + 8, consoleRect.posY + 5,
                    "CHEAT CONSOLE [CTRL+F2]", ColorRGBA{103, 232, 249, 255}, 1);

    const ColorRGBA modeCol = game.IsRealModeEnabled()
        ? ColorRGBA{74, 222, 128, 255}
        : ColorRGBA{148, 163, 184, 255};
    canvas.DrawText(consoleRect.posX + 295, consoleRect.posY + 5,
                    game.IsRealModeEnabled() ? "[REALMODE: ON]" : "[REALMODE: OFF]", modeCol, 1);

    const RectInt inputBox{consoleRect.posX + 8, consoleRect.posY + 25, consoleRect.width - 16, 20};
    canvas.FillRoundedRect(inputBox, ColorRGBA{2, 6, 23, 255});
    canvas.DrawRoundedRect(inputBox, ColorRGBA{56, 189, 248, 255});
    const bool showCursor = (std::fmod(game.GetAnimationClockSeconds(), 1.0F) < 0.5F);
    const std::string promptLine = "> " + game.GetCheatConsoleInput() + (showCursor ? "_" : "");
    canvas.DrawText(inputBox.posX + 6, inputBox.posY + 6, promptLine,
                    ColorRGBA{248, 250, 252, 255}, 1);

    if (!game.GetCheatConsoleStatus().empty()) {
        canvas.DrawText(consoleRect.posX + 10, consoleRect.posY + 52,
                        TruncateLabel(game.GetCheatConsoleStatus(), 66),
                        ColorRGBA{167, 243, 208, 255}, 1);
    }
    canvas.DrawText(consoleRect.posX + 10, consoleRect.posY + 68,
                    "Enter: Run | Esc: Close | Cmd: realmode",
                    ColorRGBA{148, 163, 184, 255}, 1);
}

void GameRenderer::EnsureCustomCharacterFrames(const CharacterAppearance& appearance) const {
    if (hasCachedCustomAppearance_ &&
        cachedCustomAppearance_.gender == appearance.gender &&
        cachedCustomAppearance_.bodyShape == appearance.bodyShape &&
        cachedCustomAppearance_.skinTone == appearance.skinTone &&
        cachedCustomAppearance_.hairStyle == appearance.hairStyle &&
        cachedCustomAppearance_.hairColor == appearance.hairColor &&
        cachedCustomAppearance_.outfitStyle == appearance.outfitStyle &&
        cachedCustomAppearance_.outfitColor == appearance.outfitColor &&
        cachedCustomAppearance_.pantsColor == appearance.pantsColor &&
        cachedCustomAppearance_.eyeColor == appearance.eyeColor) {
        return;
    }
    cachedCustomAppearance_ = appearance;
    hasCachedCustomAppearance_ = true;

    struct RampStops {
        ColorRGBA shadow;
        ColorRGBA mid;
        ColorRGBA highlight;
    };
    static constexpr std::array<RampStops, 27> kPaperDollRamps = {{
        // 0..4: Skin tones (warm shadow -> mid -> highlight)
        {{164, 112, 92, 255}, {252, 214, 186, 255}, {255, 238, 224, 255}},
        {{148, 92, 72, 255},  {240, 188, 146, 255}, {255, 222, 192, 255}},
        {{124, 72, 48, 255},  {210, 148, 102, 255}, {238, 184, 140, 255}},
        {{98, 52, 34, 255},   {172, 110, 68, 255},  {206, 144, 102, 255}},
        {{64, 34, 22, 255},   {118, 68, 42, 255},   {152, 96, 66, 255}},
        // 5..9: Eye iris colors
        {{36, 20, 12, 255},   {72, 44, 28, 255},    {124, 82, 54, 255}},
        {{20, 68, 142, 255},  {48, 148, 240, 255},  {124, 206, 255, 255}},
        {{18, 86, 48, 255},   {48, 178, 108, 255},  {118, 230, 162, 255}},
        {{88, 56, 18, 255},   {176, 124, 46, 255},  {224, 178, 86, 255}},
        {{62, 74, 88, 255},   {132, 148, 168, 255}, {192, 206, 222, 255}},
        // 10..15: Hair colors
        {{18, 20, 26, 255},   {42, 44, 54, 255},    {82, 86, 104, 255}},
        {{58, 30, 18, 255},   {118, 68, 40, 255},   {168, 108, 68, 255}},
        {{148, 104, 28, 255}, {234, 186, 76, 255},  {255, 228, 134, 255}},
        {{114, 34, 22, 255},  {198, 72, 44, 255},   {242, 122, 82, 255}},
        {{24, 72, 142, 255},  {52, 140, 224, 255},  {118, 198, 255, 255}},
        {{138, 146, 162, 255},{224, 230, 240, 255}, {252, 254, 255, 255}},
        // 16..21: Outfit top colors
        {{24, 68, 138, 255},  {54, 134, 220, 255},  {112, 186, 255, 255}},
        {{124, 28, 36, 255},  {214, 62, 72, 255},   {250, 124, 132, 255}},
        {{22, 92, 54, 255},   {52, 174, 106, 255},  {112, 226, 158, 255}},
        {{76, 40, 136, 255},  {146, 90, 218, 255},  {196, 152, 255, 255}},
        {{138, 68, 16, 255},  {234, 134, 38, 255},  {255, 186, 96, 255}},
        {{58, 66, 80, 255},   {116, 130, 150, 255}, {176, 190, 210, 255}},
        // 22..26: Pants colors
        {{28, 48, 92, 255},   {58, 96, 162, 255},   {104, 148, 214, 255}},
        {{20, 22, 30, 255},   {42, 46, 58, 255},    {78, 84, 102, 255}},
        {{124, 104, 76, 255}, {204, 180, 140, 255}, {238, 218, 180, 255}},
        {{20, 34, 68, 255},   {42, 68, 118, 255},   {78, 112, 172, 255}},
        {{58, 64, 76, 255},   {110, 118, 134, 255}, {162, 172, 190, 255}},
    }};

    const int skinRow = std::clamp(appearance.skinTone, 0, 4);
    const int eyeRow = 5 + std::clamp(appearance.eyeColor, 0, 4);
    const int hairRow = 10 + std::clamp(appearance.hairColor, 0, 5);
    const int topRow = 16 + std::clamp(appearance.outfitColor, 0, 5);
    const int pantsRow = 22 + std::clamp(appearance.pantsColor, 0, 4);

    const int hairBankIdx = (appearance.hairStyle == 4) ? -1 : std::clamp(appearance.hairStyle, 0, 3);
    const int outfitBankIdx = (appearance.outfitStyle == 1) ? 0 : ((appearance.outfitStyle == 0) ? 1 : 2);

    auto sampleRamp = [](const int rowIdx, const float normLum) noexcept -> ColorRGBA {
        const RampStops& ramp = kPaperDollRamps[static_cast<std::size_t>(rowIdx)];
        const float clampedL = std::clamp(normLum, 0.02F, 0.98F);
        auto lerpByte = [](const std::uint8_t a, const std::uint8_t b, const float t) noexcept -> std::uint8_t {
            return static_cast<std::uint8_t>(std::clamp(static_cast<int>(
                std::lround(static_cast<float>(a) + (static_cast<float>(b) - static_cast<float>(a)) * t)), 0, 255));
        };
        if (clampedL < 0.68F) {
            const float t = clampedL / 0.68F;
            return ColorRGBA{
                lerpByte(ramp.shadow.red, ramp.mid.red, t),
                lerpByte(ramp.shadow.green, ramp.mid.green, t),
                lerpByte(ramp.shadow.blue, ramp.mid.blue, t),
                255U
            };
        }
        const float t = (clampedL - 0.68F) / 0.32F;
        return ColorRGBA{
            lerpByte(ramp.mid.red, ramp.highlight.red, t),
            lerpByte(ramp.mid.green, ramp.highlight.green, t),
            lerpByte(ramp.mid.blue, ramp.highlight.blue, t),
            255U
        };
    };
    auto pixelLumNorm = [](const ColorRGBA px) noexcept -> float {
        return (static_cast<float>(px.red) * 0.299F +
                static_cast<float>(px.green) * 0.587F +
                static_cast<float>(px.blue) * 0.114F) / 255.0F;
    };

    for (std::size_t frameIdx = 0; frameIdx < 16U; ++frameIdx) {
        const PixelImage& unifiedImg = customUnifiedOutfitFrames_[static_cast<std::size_t>(outfitBankIdx)][frameIdx];
        if (!unifiedImg.IsValid()) {
            continue;
        }
        PixelImage& outImg = customPlayerWalkFrames_[frameIdx];
        outImg.imageWidth = unifiedImg.imageWidth;
        outImg.imageHeight = unifiedImg.imageHeight;
        outImg.pixelData.resize(unifiedImg.pixelData.size());

        // EN: 1. Unified Body+Outfit sheet with 5-zone alpha encoding (255=Skin/Eye, 254=Pants, 253=Top, 252=Neutral/Shoes)
        // ES: 1. Hoja unificada Cuerpo+Ropa con 5 zonas en alfa (255=Piel/Ojos, 254=Pantalón, 253=Prenda, 252=Neutro/Zapatos)
        for (std::size_t pxIdx = 0; pxIdx < unifiedImg.pixelData.size(); ++pxIdx) {
            const ColorRGBA px = unifiedImg.pixelData[pxIdx];
            if (px.alpha < 128U) {
                outImg.pixelData[pxIdx] = ColorRGBA{0, 0, 0, 0};
                continue;
            }
            const float lum = pixelLumNorm(px);
            if (px.alpha >= 255U) {
                if (static_cast<int>(px.blue) > static_cast<int>(px.red) + 25 &&
                    static_cast<int>(px.blue) > static_cast<int>(px.green) + 15) {
                    outImg.pixelData[pxIdx] = sampleRamp(eyeRow, lum);
                } else if (px.red > 235U && px.green > 235U && px.blue > 235U) {
                    outImg.pixelData[pxIdx] = px; // White sclera
                } else {
                    outImg.pixelData[pxIdx] = sampleRamp(skinRow, lum);
                }
            } else if (px.alpha == 254U) {
                outImg.pixelData[pxIdx] = sampleRamp(pantsRow, lum + 0.16F);
            } else if (px.alpha == 253U) {
                outImg.pixelData[pxIdx] = sampleRamp(topRow, lum);
            } else {
                outImg.pixelData[pxIdx] = ColorRGBA{px.red, px.green, px.blue, 255U};
            }
        }

        // EN: 2. Hair layer tinted with selected hair color (unless bald)
        // ES: 2. Capa de pelo teñida con el color elegido (salvo rapado)
        if (hairBankIdx >= 0) {
            const PixelImage& hairImg = customHairFrames_[static_cast<std::size_t>(hairBankIdx)][frameIdx];
            if (hairImg.IsValid() && hairImg.pixelData.size() == outImg.pixelData.size()) {
                for (std::size_t pxIdx = 0; pxIdx < hairImg.pixelData.size(); ++pxIdx) {
                    const ColorRGBA px = hairImg.pixelData[pxIdx];
                    if (px.alpha < 128U) {
                        continue;
                    }
                    const float lum = pixelLumNorm(px);
                    if (lum >= 0.28F) {
                        outImg.pixelData[pxIdx] = sampleRamp(hairRow, lum);
                    } else {
                        const ColorRGBA baseDark = sampleRamp(hairRow, 0.04F);
                        outImg.pixelData[pxIdx] = ColorRGBA{
                            static_cast<std::uint8_t>((baseDark.red * 55) / 100),
                            static_cast<std::uint8_t>((baseDark.green * 55) / 100),
                            static_cast<std::uint8_t>((baseDark.blue * 55) / 100),
                            255U
                        };
                    }
                }
            }
        }
    }

    for (std::size_t dirIdx = 0; dirIdx < 4U; ++dirIdx) {
        customPlayerIdleFrames_[dirIdx] = customPlayerWalkFrames_[dirIdx * 4U + 1U];
    }
    atlasDirty_ = true;
}

} // namespace PixelDesk
