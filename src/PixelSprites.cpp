#include "PixelSprites.hpp"
#include "GameRendererUiHelpers.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace PixelDesk::PixelSprites {

namespace {

// EN: Generic Hi-Bit ASCII sprite plotter supporting arbitrary dimensions and color ramps
// ES: Trazador genérico de sprites Hi-Bit ASCII con dimensiones arbitrarias y rampas de color
template <std::size_t RowCount, typename PaletteLookupFn>
void DrawAsciiSprite(PixelCanvas& canvas, const int originPosX, const int originPosY,
                     const std::array<std::string_view, RowCount>& spriteRows,
                     const int pixelScale, PaletteLookupFn&& colorLookup) {
    for (std::size_t rowIndex = 0; rowIndex < RowCount; ++rowIndex) {
        const std::string_view rowPattern = spriteRows[rowIndex];
        for (std::size_t colIndex = 0; colIndex < rowPattern.size(); ++colIndex) {
            const ColorRGBA pixelColor = colorLookup(rowPattern[colIndex]);
            if (pixelColor.alpha == 0) {
                continue;
            }
            if (pixelScale <= 1) {
                canvas.PutPixel(originPosX + static_cast<int>(colIndex),
                                originPosY + static_cast<int>(rowIndex), pixelColor);
            } else {
                canvas.FillRect(RectInt{
                    originPosX + static_cast<int>(colIndex) * pixelScale,
                    originPosY + static_cast<int>(rowIndex) * pixelScale,
                    pixelScale, pixelScale}, pixelColor);
            }
        }
    }
}

} // namespace

void DrawServiceIcon32(PixelCanvas& canvas, const int originPosX, const int originPosY,
                       const ServiceVertical vertical) {
    // EN: Rich Hi-Bit palette with specular highlights, mid-tones, and hue-shifted shadows
    // ES: Rica paleta Hi-Bit con brillos especulares, tonos medios y sombras con hue-shift
    constexpr ColorRGBA kClear{0, 0, 0, 0};
    constexpr ColorRGBA kSelDark{22, 26, 44, 255};
    constexpr ColorRGBA kWhiteHi{248, 250, 252, 255};
    constexpr ColorRGBA kWhiteMid{218, 226, 238, 255};
    constexpr ColorRGBA kWhiteShad{164, 178, 198, 255};
    constexpr ColorRGBA kGlassHi{186, 230, 253, 255};
    constexpr ColorRGBA kGlassMid{56, 189, 248, 255};
    constexpr ColorRGBA kGlassDark{29, 78, 216, 255};
    constexpr ColorRGBA kTireDark{30, 36, 52, 255};
    constexpr ColorRGBA kGoldHi{254, 240, 138, 255};
    constexpr ColorRGBA kGoldMid{250, 204, 21, 255};
    constexpr ColorRGBA kGoldShad{180, 118, 16, 255};

    if (vertical == ServiceVertical::DeliveryCare) {
        // EN: 32x32 Hi-Bit FoodNow delivery scooter with thermal box, visor reflection & spoked wheels
        // ES: Moto de delivery FoodNow Hi-Bit 32x32 con caja térmica, reflejo en parabrisas y ruedas
        constexpr ColorRGBA kRedHi{253, 114, 130, 255};
        constexpr ColorRGBA kRedMid{235, 64, 88, 255};
        constexpr ColorRGBA kRedDark{165, 28, 52, 255};

        static constexpr std::array<std::string_view, 32> kFoodNowSprite = {
            "................................",
            "................................",
            "......................OOOOO.....",
            ".....................OORRRO.....",
            "....................OOGGGROO....",
            "...................OOGBWGGRRO...",
            "...................OOGGBBRRRO...",
            "....................OOOOORRRO...",
            ".....OOOOOOOOOO........OORRO....",
            "....OHHHHHHHHHHO......OOSSSO....",
            "...OHRRRRRRRRRRHO.....OSSSSO....",
            "...ORRRWWWWWRRRRO......OOOO.....",
            "...ORRWWSSSWWRRRO......ORRO.....",
            "...ORRRWWWWWRRRRO.....ORHRO.....",
            "...ORRRRRRRRRRRRO....ORHHRO.....",
            "...ODDDDDDDDDDDDO...ORRRRYOO....",
            "...ODDDDDDDDDDDDO..ORRRRRYYYO...",
            "....OOOOOOOOOOOOO..ORRRRROOO....",
            ".....OORRRRRRROO..ORRRRRO.......",
            "....OORRRRRRRRRROORRRRRRO.......",
            "...OORHHHHHRRRRRRRRRRRRRO.......",
            "..OORRRRRRRRRRRRRRRRRRRROO......",
            "..ORRDDDDDDDDDDDDDDDDDRRRO......",
            "..OORROOOOOOOORRRRRROOOOO.......",
            "...OOTTTTO...OORRRROTTTTTO......",
            "..OOTTTTTTO...OOOOOOTTTTTTO.....",
            "..OOTTWWTTO........OTTWWTTO.....",
            "..OOTTWWTTO........OTTWWTTO.....",
            "..OOTTTTTTO........OTTTTTTO.....",
            "...OOTTTTO..........OOTTTTO.....",
            "....OOOOO............OOOOO......",
            "................................"
        };

        DrawAsciiSprite(canvas, originPosX, originPosY, kFoodNowSprite, 1,
            [&](const char symbol) -> ColorRGBA {
                switch (symbol) {
                    case 'O': return kSelDark;
                    case 'H': return kRedHi;
                    case 'R': return kRedMid;
                    case 'D': return kRedDark;
                    case 'W': return kWhiteHi;
                    case 'S': return kWhiteShad;
                    case 'G': return kGlassMid;
                    case 'B': return kGlassHi;
                    case 'Y': return kGoldHi;
                    case 'T': return kTireDark;
                    default:  return kClear;
                }
            });
        return;
    }

    if (vertical == ServiceVertical::AmbulanceEms) {
        // EN: 32x32 Hi-Bit HealthHere ambulance with beveled medical cross, dual beacon & glass shine
        // ES: Ambulancia HealthHere Hi-Bit 32x32 con cruz médica biselada, sirena dual y brillo en vidrio
        constexpr ColorRGBA kRedMid{225, 45, 65, 255};
        constexpr ColorRGBA kRedDark{155, 22, 42, 255};
        constexpr ColorRGBA kTealStripe{20, 184, 166, 255};

        static constexpr std::array<std::string_view, 32> kHealthHereSprite = {
            "................................",
            "................................",
            "............OOOOOO..............",
            "...........OBBWRRRO.............",
            "..........OBBBWRRRRO............",
            ".....OOOOOOOOOOOOOOOOOO.........",
            "....OHHHHHHHHHHHHHHHHHHO........",
            "...OHWWWWWWWWWWWWWWWWWWHO.......",
            "...OWWWWWWRRWWWWWWWWWWWWWOO.....",
            "...OWWWWWRRRRWWWWWWWWWWGGGGO....",
            "...OWWWWRRRRRRWWWWWWWWGBBGGGO...",
            "...OWWWWWRRRRWWWWWWWWWGGBGGGOO..",
            "...OWWWWWWRRWWWWWWWWWWGGGGGGGO..",
            "...OWWWWWWWWWWWWWWWWWWWWWWWWWWO.",
            "...OMMMMMMMMMMMMMMMMMMMMMMMMMMO.",
            "...OTTTTTTTTTTTTTTTTTTTTTTTTTTO.",
            "...ODDDDDDDDDDDDDDDDDDDDDDDDDDO.",
            "...OMMMMMMMMMMMMMMMMMMMMMMMMMMO.",
            "...OMMMMMSSSSSSMMMMMMSSSSSSMMMO.",
            "..OOMMMMSSSSSSSSMMMMSSSSSSSSMOO.",
            "..OSSSSSSTTTTTTSSMMTTTTTTTTSSSO.",
            "...OOOOOOTTWWTTOOOOOTTWWTTOOOO..",
            "........OTTWWTTO...OTTWWTTO.....",
            "........OTTTTTTO...OTTTTTTO.....",
            ".........OOTTTTO....OOTTTTO.....",
            "..........OOOOO......OOOOO......",
            "................................",
            "................................",
            "................................",
            "................................",
            "................................",
            "................................"
        };

        DrawAsciiSprite(canvas, originPosX, originPosY + 2, kHealthHereSprite, 1,
            [&](const char symbol) -> ColorRGBA {
                switch (symbol) {
                    case 'O': return kSelDark;
                    case 'H': return kWhiteHi;
                    case 'W': return kWhiteHi;
                    case 'M': return kWhiteMid;
                    case 'S': return kWhiteShad;
                    case 'R': return kRedMid;
                    case 'D': return kRedDark;
                    case 'B': return kGlassMid;
                    case 'G': return kGlassDark;
                    case 'T': return kTealStripe;
                    default:  return kClear;
                }
            });
        return;
    }

    if (vertical == ServiceVertical::Emergency911) {
        // EN: 32x32 Hi-Bit GuardNow tactical shield badge with gold metallic bevel & star crest
        // ES: Escudo táctico GuardNow Hi-Bit 32x32 con bisel dorado metálico y estrella central
        constexpr ColorRGBA kNavyHi{79, 132, 245, 255};
        constexpr ColorRGBA kNavyMid{37, 99, 235, 255};
        constexpr ColorRGBA kNavyDark{23, 52, 138, 255};

        static constexpr std::array<std::string_view, 32> kGuardNowSprite = {
            "................................",
            "..........OOOOOOOOOOOO..........",
            ".......OOOGGGGGGGGGGGGOOO.......",
            ".....OOGGGYYYYYYYYYYYYGGGOO.....",
            "....OGGYYHHHHHHHHHHHHHHYYGGO....",
            "....OGYHHBBBBBBBBBBBBBBHHYGO....",
            "....OGYHBBBBBBBBBBBBBBBBHYGO....",
            "....OGYHBBBBBBBYYBBBBBBBHYGO....",
            "....OGYHBBBBBBYYYYBBBBBBHYGO....",
            "....OGYHBBBBYYYYYYYYBBBBHYGO....",
            "....OGYHBBBBBYYYYYYBBBBBMYGO....",
            "....OGYHBBBBYYWYYWYYBBBBMYGO....",
            "....OGYHBBBYYBBBBBBYYBBBMYGO....",
            "....OGYMBBBBBBBBBBBBBBBBMYGO....",
            ".....OGYMBBBBBBBBBBBBBBMYGO.....",
            ".....OGYMMDDDDDDDDDDDDMMYGO.....",
            "......OGYMMDDDDDDDDDDMMYGO......",
            "......OGGYMMDDDDDDDDMMYGGO......",
            ".......OGGYMMDDDDDDMMYGGO.......",
            "........OGGYMMDDDDMMYGGO........",
            ".........OGGYMMDDDMMYGO.........",
            "..........OGGYMMMMMYGO..........",
            "...........OGGYMMMYGO...........",
            "............OGGYYYGO............",
            ".............OGGYGO.............",
            "..............OGGO..............",
            "...............OO...............",
            "................................",
            "................................",
            "................................",
            "................................",
            "................................"
        };

        DrawAsciiSprite(canvas, originPosX, originPosY + 1, kGuardNowSprite, 1,
            [&](const char symbol) -> ColorRGBA {
                switch (symbol) {
                    case 'O': return kSelDark;
                    case 'G': return kGoldShad;
                    case 'Y': return kGoldMid;
                    case 'W': return kGoldHi;
                    case 'H': return kNavyHi;
                    case 'B': return kNavyMid;
                    case 'D': return kNavyDark;
                    case 'M': return kNavyDark;
                    default:  return kClear;
                }
            });
        return;
    }

    // EN: 32x32 Hi-Bit CarNow urban ride-hailing sedan with metallic emerald shading & LED beams
    // ES: Auto CarNow Hi-Bit 32x32 con sombreado esmeralda metálico, reflejos y faros LED
    constexpr ColorRGBA kGreenHi{110, 231, 183, 255};
    constexpr ColorRGBA kGreenMid{34, 197, 94, 255};
    constexpr ColorRGBA kGreenDark{21, 128, 61, 255};

    static constexpr std::array<std::string_view, 32> kCarNowSprite = {
        "................................",
        "................................",
        ".............OOOOOO.............",
        "............OGYYYYGO............",
        "...........OOOOOOOOOO...........",
        ".........OOHHHHHHHHHHOO.........",
        "........OHGGGGGGGGGGGGHO........",
        ".......OGGGBBGGGGGGGBGGGO.......",
        "......OGGBBBBGGGGGGGBBGGGO......",
        ".....OGGBBBGGGGGGGGGBBBGGGO.....",
        "....OOGGGGGGGGGGGGGGGGGGGGOO....",
        "...OHGGGGGGGGGGGGGGGGGGGGGGHO...",
        "..OGGGGGGGGGGGGGGGGGGGGGGGGGGO..",
        "..OWWGGGGGGGGGGGGGGGGGGGGGGYYO..",
        "..OWWGGGGGGGGGGGGGGGGGGGGGGYYO..",
        "..ODDDDDDDDDDDDDDDDDDDDDDDDDDO..",
        "..ODDDTTTTTTDDDDDDDDTTTTTTDDDO..",
        "...OOOTTTTTTOOOOOOOOTTTTTTOOO...",
        ".....OTTWWTTO......OTTWWTTO.....",
        ".....OTTWWTTO......OTTWWTTO.....",
        ".....OTTTTTTO......OTTTTTTO.....",
        "......OOTTTTO.......OOTTTTO.....",
        ".......OOOOO.........OOOOO......",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................"
    };

    DrawAsciiSprite(canvas, originPosX, originPosY + 4, kCarNowSprite, 1,
        [&](const char symbol) -> ColorRGBA {
            switch (symbol) {
                case 'O': return kSelDark;
                case 'H': return kGreenHi;
                case 'G': return kGreenMid;
                case 'D': return kGreenDark;
                case 'B': return kGlassHi;
                case 'Y': return kGoldHi;
                case 'W': return kWhiteHi;
                case 'T': return kTireDark;
                default:  return kClear;
            }
        });
}

void DrawCallerAvatar16(PixelCanvas& canvas, const int originPosX, const int originPosY,
                        const ServiceVertical vertical, const int variantIndex) {
    // EN: 16x16 Hi-Bit expressive portrait with skin shadow ramp, eyes, and uniform collar
    // ES: Retrato expresivo Hi-Bit 16x16 con rampa de sombra en piel, ojos y cuello de uniforme
    constexpr ColorRGBA kClear{0, 0, 0, 0};
    constexpr ColorRGBA kSelDark{24, 30, 52, 255};
    constexpr ColorRGBA kWhiteHi{248, 250, 252, 255};
    constexpr ColorRGBA kEyeDark{22, 28, 46, 255};

    const bool warmSkin = (variantIndex % 2 != 0);
    const ColorRGBA skinHi = warmSkin ? ColorRGBA{230, 178, 138, 255} : ColorRGBA{252, 218, 190, 255};
    const ColorRGBA skinMid = warmSkin ? ColorRGBA{210, 152, 112, 255} : ColorRGBA{240, 192, 158, 255};
    const ColorRGBA skinShad = warmSkin ? ColorRGBA{176, 118, 82, 255} : ColorRGBA{208, 154, 122, 255};

    ColorRGBA hatHi{253, 114, 130, 255};
    ColorRGBA hatMid{235, 64, 88, 255};
    ColorRGBA suitMid{200, 40, 66, 255};

    switch (vertical) {
        case ServiceVertical::DeliveryCare:
            hatHi = ColorRGBA{253, 114, 130, 255};
            hatMid = ColorRGBA{235, 64, 88, 255};
            suitMid = ColorRGBA{190, 38, 62, 255};
            break;
        case ServiceVertical::AmbulanceEms:
            hatHi = ColorRGBA{248, 250, 252, 255};
            hatMid = ColorRGBA{203, 213, 225, 255};
            suitMid = ColorRGBA{20, 184, 166, 255};
            break;
        case ServiceVertical::Emergency911:
            hatHi = ColorRGBA{96, 165, 250, 255};
            hatMid = ColorRGBA{37, 99, 235, 255};
            suitMid = ColorRGBA{30, 64, 175, 255};
            break;
        case ServiceVertical::RideHailingBolt:
            hatHi = ColorRGBA{110, 231, 183, 255};
            hatMid = ColorRGBA{34, 197, 94, 255};
            suitMid = ColorRGBA{51, 65, 85, 255};
            break;
    }

    static constexpr std::array<std::string_view, 16> kAvatar16Template = {
        "....OOOOOOOO....",
        "...OOHHHHHHOO...",
        "..OHHHHHHHHHHO..",
        "..OHHWWWWWMMHO..",
        "..OMMMMMMMMMMO..",
        "..OOSSSSSSSSO...",
        "..OSSHSSSSHHSO..",
        "..OSSESSSSESO...",
        "..OSSMSSSSMSO...",
        "...OSSDSSDSSO...",
        "....OOSSSSOO....",
        "...OOUUUUUUOO...",
        "..OUUUWWWWUUUO..",
        "..OUUUUUUUUUUO..",
        "...OOOOOOOOOO...",
        "................"
    };

    DrawAsciiSprite(canvas, originPosX, originPosY, kAvatar16Template, 1,
        [&](const char symbol) -> ColorRGBA {
            switch (symbol) {
                case 'O': return kSelDark;
                case 'H': return hatHi;
                case 'M': return hatMid;
                case 'W': return kWhiteHi;
                case 'S': return skinMid;
                case 'D': return skinShad;
                case 'E': return kEyeDark;
                case 'U': return suitMid;
                default:  return kClear;
            }
        });
    (void)skinHi;
}

void DrawStoryPortrait48(PixelCanvas& canvas, const int originPosX, const int originPosY,
                         const StoryCharacter character) {
    // EN: 48x48 Hi-Bit detailed character portraits with 4-tone skin, iris, catchlights & hair
    // ES: Retratos detallados Hi-Bit 48x48 con piel en 4 tonos, iris, brillos oculares y cabello
    constexpr ColorRGBA kClear{0, 0, 0, 0};
    constexpr ColorRGBA kOutline{42, 26, 20, 255};
    constexpr ColorRGBA kEyeDark{24, 18, 22, 255};
    constexpr ColorRGBA kWhiteHi{254, 250, 242, 255};
    constexpr ColorRGBA kHeadsetHi{100, 116, 139, 255};
    constexpr ColorRGBA kHeadsetDark{51, 65, 85, 255};
    constexpr ColorRGBA kMicGlow{56, 189, 248, 255};

    if (character == StoryCharacter::Laura) {
        // EN: Laura - High curly dark bun, warm bronze skin, dark headphones & gray blazer
        // ES: Laura - Rodete alto rizado oscuro, piel bronce cálida, auriculares y blazer gris
        constexpr ColorRGBA kHairHi{88, 56, 44, 255};
        constexpr ColorRGBA kHairMid{54, 34, 28, 255};
        constexpr ColorRGBA kHairDark{32, 20, 18, 255};
        constexpr ColorRGBA kSkinHi{242, 176, 126, 255};
        constexpr ColorRGBA kSkinMid{214, 140, 88, 255};
        constexpr ColorRGBA kSkinShad{158, 90, 54, 255};
        constexpr ColorRGBA kLipWarm{182, 92, 78, 255};
        constexpr ColorRGBA kBlazerHi{148, 163, 184, 255};
        constexpr ColorRGBA kBlazerMid{108, 120, 138, 255};
        constexpr ColorRGBA kBlazerDark{64, 74, 90, 255};

        static constexpr std::array<std::string_view, 48> kLaura48 = {
            "................................................",
            ".................OOOOOOOOOOOO...................",
            "...............OOHDMDHDMDHDMDOO.................",
            "..............OHDMDHDMDHDMDHDMHO................",
            "..............OHMDHDMDHDMDHDMDMO................",
            "..............OODMDHDMDHDMDHMDOO................",
            "...............OOCCCCCCCCCCCCOO.................",
            "..............OCCHHHHHHHHHHHCCOO................",
            ".............OCCHDDDDDDDDDDDDHCCO...............",
            "............OCCHDDSSSSSSSSSSDDHCCO..............",
            "............OCHDSSSSSSSSSSSSSSDHCO..............",
            "...........OCCHDLLLLSSSSSSLLLLDHCCO.............",
            "...........OCCHDLLLLLSSSSLLLLLDHCCO.............",
            "...........OCCHSSDDDDSSSSDDDDSSHCCO.............",
            "...........OCCHSSWWWWSSSSWWWWSSHCCO.............",
            "..........OOCCHSSWEIWSSSSWIEWSSHCCOO............",
            "..........OCHCHSSWEEWSSSSWEEWSSHCHCO............",
            "..........OCCHHSSSSSSSRRRSSSSSSSHCCO............",
            "..........OCCHHSSSSSSRRRRRSSSSSSHCCO............",
            "..........OOCCHSSSSSSPPPPPPSSSSSCCOO............",
            "...........OOCHSSSSSSSPPPPSSSSSSCOO.............",
            "............OOCDDSSSSSSSSSSSSSDDOO..............",
            ".............OOCCDDDDDDDDDDDDCCOO...............",
            "...............OOOOORRRRRRROOOOO................",
            "..................OORSSSSSROO...................",
            ".................OOJJJJJJJJJOO..................",
            "................OJJLLLLLLLLLJJO.................",
            "...............OJJLMMMMMMMMMMLJJO...............",
            "..............OJJJLMMKKKKKKMMLJJJO..............",
            ".............OJJJJLMKKOOOOOKMMLJJJO.............",
            ".............OJJJJLMKOOOOOOOKMLJJJO.............",
            "............OOJJJJLMKKKKKKKKKMLJJJOO............",
            "............OJJJJJLLMMMMMMMMMLLJJJJO............",
            "............OJJJJJJJLLLLLLLLLJJJJJJO............",
            "............OKKKKKKKKKKKKKKKKKKKKKKO............",
            "............OOOOOOOOOOOOOOOOOOOOOOOO............",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................"
        };

        DrawAsciiSprite(canvas, originPosX, originPosY, kLaura48, 1,
            [&](const char symbol) -> ColorRGBA {
                switch (symbol) {
                    case 'O': return kOutline;
                    case 'H': return kHairHi;
                    case 'M': return kHairMid;
                    case 'D': return kHairDark;
                    case 'L': return kSkinHi;
                    case 'S': return kSkinMid;
                    case 'R': return kSkinShad;
                    case 'W': return kWhiteHi;
                    case 'I': return kHairMid;
                    case 'E': return kEyeDark;
                    case 'P': return kLipWarm;
                    case 'C': return kHeadsetDark;
                    case 'J': return kBlazerMid;
                    case 'K': return kBlazerDark;
                    default:  return kClear;
                }
            });
        (void)kBlazerHi;
        (void)kHeadsetHi;
        (void)kMicGlow;
        return;
    }

    if (character == StoryCharacter::Kevin) {
        // EN: Kevin - Detailed FoodNow cap, textured dark hair, amber-brown eyes & headset
        // ES: Kevin - Gorra detallada FoodNow, cabello oscuro con textura, ojos ámbar y diadema
        constexpr ColorRGBA kCapHi{253, 114, 130, 255};
        constexpr ColorRGBA kCapMid{235, 64, 88, 255};
        constexpr ColorRGBA kCapDark{168, 30, 52, 255};
        constexpr ColorRGBA kHairHi{72, 60, 74, 255};
        constexpr ColorRGBA kHairDark{40, 32, 42, 255};
        constexpr ColorRGBA kSkinHi{242, 192, 152, 255};
        constexpr ColorRGBA kSkinMid{218, 162, 122, 255};
        constexpr ColorRGBA kSkinShad{182, 122, 86, 255};
        constexpr ColorRGBA kIrisAmber{128, 76, 42, 255};
        constexpr ColorRGBA kLipWarm{182, 102, 84, 255};
        constexpr ColorRGBA kHoodieHi{96, 165, 250, 255};
        constexpr ColorRGBA kHoodieMid{44, 118, 178, 255};
        constexpr ColorRGBA kHoodieDark{28, 72, 126, 255};

        static constexpr std::array<std::string_view, 48> kKevin48 = {
            "................................................",
            "...............OOOOOOOOOOOOOOOO.................",
            ".............OORRRRRRRRRRRRRRRROO...............",
            "............ORHHHHHHHHHHHHHHHHHRRO..............",
            "...........ORRRWWWWWWWRRRRRRRRRRRRO.............",
            "..........ORRRWWWWWWWWWRRRRRRRRRRRRO............",
            "..........ORRRRRRRRRRRRRRRRRRRRRRRRROO..........",
            ".........ODDDDDDDDDDDDDDDDDDDDDDDDDDDDO.........",
            ".........OOAAAAAAAAAAAAAAAAAAAAAAAAAAOO.........",
            "..........OAAHHHHHHAAAAAAAAAAHHHHHHAAO..........",
            "..........OAASSSSSSSAAAAAAAAASSSSSSSAO..........",
            "..........OASLLLLLLSSSSSSSSSSLLLLLLSAO..........",
            "..........OASSDDDDDSSSSSSSSSSDDDDDSSAO..........",
            "..........OASSWWWWWSSSSSSSSSSWWWWWSSAO..........",
            ".........OCASSWIEWSSSSSSSSSSSSWEIWSSACO.........",
            ".........OCCASWEEWSSSSSSSSSSSSWEEWSSCCO.........",
            ".........OCCASSSSSSSSSRSSSRSSSSSSSSSCCO.........",
            ".........OCCASSSSSSSSRRRRRRSSSSSSSSSCCO.........",
            ".........OOCASSSSSSSSSPPPPPPSSSSSSSACOO.........",
            "..........OCASSSSSSSSPPPPPPPPSSSSSSACO..........",
            "..........OOCGSSSSSSSSRRRRRRSSSSSSGOO...........",
            "...........OOCGGGDDDDDDDDDDDDDDGGGOO............",
            "............OOCCCCDDDDDDDDDDDDCCCOO.............",
            "..............OOOOOORRRRRRRROOOOO...............",
            "..................OORSSSSSSROO..................",
            ".................OOBBBBBBBBBBOO.................",
            "................OBBHHHHHHHHHHBBO................",
            "...............OBBBRRRRRRRRRRBBBO...............",
            "..............OBBBRRWWWWWWWWWRRBBBO.............",
            ".............OBBBRRRRRRRRRRRRRRRBBBO............",
            ".............OBBBBBBBBBBBBBBBBBBBBBO............",
            "............OOBBBBBBBBBBBBBBBBBBBBBOO...........",
            "............OBBBBBBBBBBBBBBBBBBBBBBBBO..........",
            "............OKKKKKKKKKKKKKKKKKKKKKKKKO..........",
            "............OOOOOOOOOOOOOOOOOOOOOOOOOO..........",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................",
            "................................................"
        };

        DrawAsciiSprite(canvas, originPosX, originPosY + 2, kKevin48, 1,
            [&](const char symbol) -> ColorRGBA {
                switch (symbol) {
                    case 'O': return kOutline;
                    case 'H': return kCapHi;
                    case 'R': return kCapMid;
                    case 'D': return kCapDark;
                    case 'A': return kHairDark;
                    case 'L': return kSkinHi;
                    case 'S': return kSkinMid;
                    case 'W': return kWhiteHi;
                    case 'I': return kIrisAmber;
                    case 'E': return kEyeDark;
                    case 'P': return kLipWarm;
                    case 'C': return kHeadsetHi;
                    case 'G': return kMicGlow;
                    case 'B': return kHoodieMid;
                    case 'K': return kHoodieDark;
                    default:  return kClear;
                }
            });
        (void)kHairHi;
        (void)kSkinShad;
        (void)kHoodieHi;
        return;
    }

    // EN: Sergi - Veteran GuardNow face with silver temples, steel-blue eyes & trimmed beard
    // ES: Sergi - Rostro veterano GuardNow con sienes plateadas, ojos azul acero y barba
    constexpr ColorRGBA kHairHi{112, 104, 118, 255};
    constexpr ColorRGBA kHairMid{76, 70, 82, 255};
    constexpr ColorRGBA kHairSilver{196, 204, 218, 255};
    constexpr ColorRGBA kSkinHi{246, 206, 174, 255};
    constexpr ColorRGBA kSkinMid{224, 178, 144, 255};
    constexpr ColorRGBA kSkinShad{186, 138, 106, 255};
    constexpr ColorRGBA kIrisBlue{66, 134, 196, 255};
    constexpr ColorRGBA kJacketHi{64, 108, 210, 255};
    constexpr ColorRGBA kJacketMid{34, 68, 156, 255};
    constexpr ColorRGBA kJacketDark{22, 42, 104, 255};
    constexpr ColorRGBA kGoldBadge{250, 204, 21, 255};

    static constexpr std::array<std::string_view, 48> kSergi48 = {
        "................................................",
        "..............OOOOOOOOOOOOOOOOOO................",
        ".............OHHHHHHHHHHHHHHHHHHO...............",
        "............OGGHHHHHHMMMMMMHHHHGGO..............",
        "...........OGGHHHHHHHHHHHHHHHHHHGGO.............",
        "..........OGGHHSSSSSSSSSSSSSSSSHHGGO............",
        "..........OGGHSSSSSSSSSSSSSSSSSSHGGO............",
        "..........OGHSSSSLLLLSSSSSSLLLLSSHGO............",
        "..........OGSSSSMMMMMMSSSSMMMMMMSSGO............",
        "..........OSSSSSDDDDDDSSSSDDDDDDSSSO............",
        "..........OSSSSSWWWWWSSSSSSWWWWWSSSO............",
        ".........OCSSSSSWIEWSSSSSSSSWEIWSSSCO...........",
        ".........OCCSSSSWEEWSSSSSSSSWEEWSSCCO...........",
        ".........OCCSSSSSSSSSSRSSSRSSSSSSSCCO...........",
        ".........OCCSSSSSSSHHHHHHHHHSSSSSSCCO...........",
        ".........OOCSSSSSHHHHHHHHHHHHHSSSSCOO...........",
        "..........OCSSSHHHDDDDDDDDDDHHHSSCO.............",
        "..........OOCSHHHDDDDDDDDDDDDHHHCOO.............",
        "...........OOCGGHHHDDDDDDDDHHHGOO...............",
        "............OOCGGHHHHHHHHHHHGGGOO...............",
        ".............OOCCCGGGGGGGGGGCCOO................",
        "...............OOOOOHHHHHHOOOOO.................",
        ".................OOJJJJJJJJOO...................",
        "................OJJLLLLLLLLJJO..................",
        "...............OJJJMMMMMMMMMMJJJO...............",
        "..............OJJYYMMMMMMMMMMMMJJO..............",
        "..............OJJYYMMMMMMMMMMMMJJO..............",
        ".............OOJJMMMMMMMMMMMMMMJJOO.............",
        ".............OJJJJJJJJJJJJJJJJJJJJO.............",
        ".............OKKKKKKKKKKKKKKKKKKKKO.............",
        ".............OOOOOOOOOOOOOOOOOOOOOO.............",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................",
        "................................................"
    };

    DrawAsciiSprite(canvas, originPosX, originPosY + 3, kSergi48, 1,
        [&](const char symbol) -> ColorRGBA {
            switch (symbol) {
                case 'O': return kOutline;
                case 'H': return kHairMid;
                case 'M': return kHairHi;
                case 'G': return kHairSilver;
                case 'L': return kSkinHi;
                case 'S': return kSkinMid;
                case 'D': return kSkinShad;
                case 'W': return kWhiteHi;
                case 'I': return kIrisBlue;
                case 'E': return kEyeDark;
                case 'C': return kHeadsetHi;
                case 'J': return kJacketHi;
                case 'K': return kJacketDark;
                case 'Y': return kGoldBadge;
                default:  return kClear;
            }
        });
    (void)kJacketMid;
}

void DrawNavIcon10(PixelCanvas& canvas, const int originPosX, const int originPosY,
                   const int iconIndex, const ColorRGBA iconColor) {
    if (iconIndex == 0) {
        // EN: Dashboard gauge icon / ES: Ícono de tablero / métricas
        canvas.DrawRoundedRect(RectInt{originPosX + 1, originPosY + 2, 8, 6}, iconColor);
        canvas.DrawLine(originPosX + 5, originPosY + 6, originPosX + 7, originPosY + 3, iconColor);
        return;
    }
    if (iconIndex == 1) {
        // EN: Active chat bubble icon / ES: Ícono de burbuja de chat activo
        canvas.FillRoundedRect(RectInt{originPosX + 1, originPosY + 1, 8, 6}, iconColor);
        canvas.FillRect(RectInt{originPosX + 2, originPosY + 7, 2, 2}, iconColor);
        return;
    }
    if (iconIndex == 2) {
        // EN: Folder / case archive icon / ES: Ícono de carpeta / archivo
        canvas.FillRect(RectInt{originPosX + 1, originPosY + 2, 4, 2}, iconColor);
        canvas.DrawRoundedRect(RectInt{originPosX + 1, originPosY + 3, 8, 6}, iconColor);
        return;
    }
    // EN: Help / radio widget icon / ES: Ícono de ayuda / radio
    canvas.DrawRoundedRect(RectInt{originPosX + 2, originPosY + 1, 6, 8}, iconColor);
    canvas.PutPixel(originPosX + 5, originPosY + 7, iconColor);
    canvas.FillRect(RectInt{originPosX + 4, originPosY + 3, 2, 3}, iconColor);
}

void DrawCityMiniMap(PixelCanvas& canvas, const RectInt mapBounds,
                     const ServiceVertical vertical, const SupportTicket& ticket,
                     const float animationClockSeconds) {
    // EN: Stardew-inspired cozy Hi-Bit city map with warm roads, terracotta roofs, and lush trees
    // ES: Mapa urbano acogedor inspirado en Stardew con calles cálidas, techos terracota y árboles
    constexpr ColorRGBA kCobbleBase{224, 212, 190, 255};
    constexpr ColorRGBA kCobbleGrain{206, 192, 168, 255};
    constexpr ColorRGBA kRoofBase{196, 108, 78, 255};
    constexpr ColorRGBA kRoofHighlight{224, 138, 104, 255};
    constexpr ColorRGBA kRoofShadow{142, 72, 52, 255};
    constexpr ColorRGBA kParkGrass{148, 208, 118, 255};
    constexpr ColorRGBA kTreeCanopy{78, 154, 81, 255};
    constexpr ColorRGBA kTreeHighlight{126, 204, 98, 255};
    constexpr ColorRGBA kTreeShadow{46, 102, 54, 255};
    constexpr ColorRGBA kAvenueLane{251, 242, 220, 255};

    canvas.FillRect(mapBounds, kCobbleBase);
    canvas.SetClipRect(mapBounds);

    for (int grainY = mapBounds.posY + 2; grainY < mapBounds.posY + mapBounds.height; grainY += 4) {
        for (int grainX = mapBounds.posX + ((grainY % 8 == 0) ? 2 : 4);
             grainX < mapBounds.posX + mapBounds.width; grainX += 6) {
            canvas.PutPixel(grainX, grainY, kCobbleGrain);
        }
    }

    const int blockSize = 18;
    const int roadGap = 6;
    for (int gridPosY = mapBounds.posY + 4; gridPosY < mapBounds.posY + mapBounds.height - 4;
         gridPosY += blockSize + roadGap) {
        for (int gridPosX = mapBounds.posX + 4; gridPosX < mapBounds.posX + mapBounds.width - 4;
             gridPosX += blockSize + roadGap) {
            const bool isParkBlock = ((gridPosX + gridPosY) % 5 == 0);
            if (isParkBlock) {
                canvas.FillRoundedRect(RectInt{gridPosX, gridPosY, blockSize, blockSize}, kParkGrass);
                canvas.FillCircle(gridPosX + 6, gridPosY + 7, 4, kTreeShadow);
                canvas.FillCircle(gridPosX + 6, gridPosY + 5, 4, kTreeCanopy);
                canvas.PutPixel(gridPosX + 5, gridPosY + 3, kTreeHighlight);
                canvas.FillCircle(gridPosX + 13, gridPosY + 13, 3, kTreeShadow);
                canvas.FillCircle(gridPosX + 13, gridPosY + 12, 3, kTreeCanopy);
                canvas.PutPixel(gridPosX + 12, gridPosY + 10, kTreeHighlight);
            } else {
                canvas.FillRect(RectInt{gridPosX + 1, gridPosY + 2, blockSize, blockSize}, kRoofShadow);
                canvas.FillRoundedRect(RectInt{gridPosX, gridPosY, blockSize, blockSize}, kRoofBase);
                canvas.FillRect(RectInt{gridPosX + 1, gridPosY + 1, blockSize - 2, 2}, kRoofHighlight);
                canvas.FillRect(RectInt{gridPosX + 4, gridPosY + 6, 4, 4}, ColorRGBA{112, 54, 40, 255});
                canvas.FillRect(RectInt{gridPosX + 11, gridPosY + 9, 4, 3}, kRoofHighlight);
            }
        }
    }

    // EN: Dashed main avenues for crisp urban readability
    // ES: Avenidas principales con líneas discontinuas para lectura urbana nítida
    const int midRoadY = mapBounds.posY + mapBounds.height / 2;
    const int midRoadX = mapBounds.posX + mapBounds.width / 2;
    for (int dashX = mapBounds.posX; dashX < mapBounds.posX + mapBounds.width; dashX += 8) {
        canvas.FillRect(RectInt{dashX, midRoadY, 4, 1}, kAvenueLane);
    }
    for (int dashY = mapBounds.posY; dashY < mapBounds.posY + mapBounds.height; dashY += 8) {
        canvas.FillRect(RectInt{midRoadX, dashY, 1, 4}, kAvenueLane);
    }

    const int unitPxX = mapBounds.posX + 8 +
        (ticket.unitGridX * (mapBounds.width - 16)) / 100;
    const int unitPxY = mapBounds.posY + 8 +
        (ticket.unitGridY * (mapBounds.height - 16)) / 100;
    const int targetPxX = mapBounds.posX + 8 +
        (ticket.targetGridX * (mapBounds.width - 16)) / 100;
    const int targetPxY = mapBounds.posY + 8 +
        (ticket.targetGridY * (mapBounds.height - 16)) / 100;

    // EN: Draw GPS route line (red when desynced, green when synced)
    // ES: Dibuja la ruta GPS (roja si está desincronizada, verde si está sincronizada)
    const ColorRGBA routeColor = ticket.gpsDesynced
        ? ColorRGBA{239, 68, 68, 255}
        : ColorRGBA{22, 163, 74, 255};
    canvas.DrawLine(unitPxX, unitPxY, targetPxX, unitPxY, routeColor);
    canvas.DrawLine(targetPxX, unitPxY, targetPxX, targetPxY, routeColor);

    const bool pulseOn = std::fmod(animationClockSeconds, 0.8F) < 0.4F;
    const ColorRGBA pinColor = pulseOn ? ColorRGBA{239, 68, 68, 255} : ColorRGBA{185, 28, 28, 255};
    canvas.FillCircle(targetPxX, targetPxY - 2, 5, ColorRGBA{239, 68, 68, 90});
    canvas.FillCircle(targetPxX, targetPxY - 2, 4, pinColor);
    canvas.PutPixel(targetPxX, targetPxY + 3, ColorRGBA{30, 41, 59, 255});
    canvas.FillCircle(targetPxX, targetPxY - 2, 1, ColorRGBA{255, 255, 255, 255});

    const ColorRGBA unitColor = GetVerticalAccentColor(vertical);
    canvas.FillRoundedRect(RectInt{unitPxX - 5, unitPxY - 5, 11, 11}, ColorRGBA{15, 23, 42, 255});
    canvas.FillRoundedRect(RectInt{unitPxX - 4, unitPxY - 4, 9, 9}, unitColor);
    canvas.PutPixel(unitPxX - 2, unitPxY - 2, ColorRGBA{255, 255, 255, 255});

    canvas.ResetClipRect();
    canvas.DrawRect(mapBounds, ColorRGBA{148, 163, 184, 255});
}

void DrawTitleBackdropScene(PixelCanvas& canvas, const float animationClockSeconds) {
    // EN: Cozy twilight-to-golden-hour dithered sky inspired by Stardew Valley palettes
    // ES: Cielo crepuscular con dithering inspirado en la paleta cálida de Stardew Valley
    constexpr ColorRGBA kSkyTop{36, 42, 86, 255};
    constexpr ColorRGBA kSkyMid{72, 62, 114, 255};
    constexpr ColorRGBA kSkyLow{148, 92, 118, 255};
    constexpr ColorRGBA kSkyHorizon{232, 152, 112, 255};

    canvas.FillRect(RectInt{0, 0, kCanvasWidth, 76}, kSkyTop);
    canvas.FillRect(RectInt{0, 76, kCanvasWidth, 74}, kSkyMid);
    canvas.FillRect(RectInt{0, 150, kCanvasWidth, 70}, kSkyLow);
    canvas.FillRect(RectInt{0, 220, kCanvasWidth, 90}, kSkyHorizon);

    // EN: Checkerboard pixel dithering along sky band seams
    // ES: Dithering ajedrezado en las uniones de las bandas del cielo
    for (int posX = 0; posX < kCanvasWidth; posX += 2) {
        canvas.PutPixel(posX, 75, kSkyMid);
        canvas.PutPixel(posX + 1, 77, kSkyTop);
        canvas.PutPixel(posX, 149, kSkyLow);
        canvas.PutPixel(posX + 1, 151, kSkyMid);
        canvas.PutPixel(posX, 219, kSkyHorizon);
        canvas.PutPixel(posX + 1, 221, kSkyLow);
    }

    // EN: Soft drifting pixel-art clouds tinted with warm sunset peach
    // ES: Nubes pixel art suaves teñidas con tonos cálidos del atardecer
    const int cloudShift = static_cast<int>(std::fmod(animationClockSeconds * 8.0F, 680.0F)) - 60;
    const auto drawCloud = [&](const int baseX, const int baseY) {
        const int cloudX = (baseX + cloudShift + 700) % 700 - 60;
        canvas.FillRoundedRect(RectInt{cloudX, baseY + 4, 48, 10}, ColorRGBA{244, 198, 178, 190});
        canvas.FillRoundedRect(RectInt{cloudX + 8, baseY, 28, 10}, ColorRGBA{255, 232, 214, 210});
    };
    drawCloud(80, 36);
    drawCloud(360, 54);
    drawCloud(540, 28);

    constexpr std::array<PointInt, 18> kStars = {{
        {32, 20}, {78, 42}, {118, 18}, {165, 55}, {210, 26}, {260, 48},
        {310, 16}, {355, 38}, {410, 22}, {455, 52}, {505, 19}, {548, 44},
        {595, 28}, {622, 62}, {45, 76}, {140, 82}, {490, 74}, {575, 86}
    }};
    for (std::size_t starIndex = 0; starIndex < kStars.size(); ++starIndex) {
        const bool bright = std::fmod(
            animationClockSeconds + static_cast<float>(starIndex) * 0.37F, 1.6F) < 0.8F;
        canvas.PutPixel(kStars[starIndex].posX, kStars[starIndex].posY,
                        bright ? ColorRGBA{248, 250, 252, 255} : ColorRGBA{148, 163, 184, 255});
    }
    canvas.FillCircle(572, 46, 14, ColorRGBA{254, 240, 138, 255});
    canvas.FillCircle(578, 42, 12, kSkyTop);

    DrawTitleCityForeground(canvas, animationClockSeconds);
}

void DrawTitleCityForeground(PixelCanvas& canvas, const float animationClockSeconds) {
    // EN: Rolling hills, city skyline with lit windows, antennas, and animated 32x32 vehicles
    // ES: Colinas, edificios con ventanas iluminadas, antenas y vehículos animados de 32x32
    const int streetTopY = kCanvasHeight - 52;
    canvas.FillCircle(110, streetTopY + 10, 95, ColorRGBA{32, 54, 58, 255});
    canvas.FillCircle(340, streetTopY + 25, 120, ColorRGBA{26, 46, 52, 255});
    canvas.FillCircle(560, streetTopY + 15, 105, ColorRGBA{32, 54, 58, 255});

    struct BuildingSpec {
        int posX;
        int width;
        int height;
        bool hasAntenna;
    };
    constexpr std::array<BuildingSpec, 15> kFarBuildings = {{
        {0, 44, 110, false}, {46, 38, 145, true}, {86, 52, 95, false},
        {140, 42, 160, false}, {184, 48, 125, false}, {234, 40, 150, true},
        {276, 54, 105, false}, {332, 46, 140, false}, {380, 44, 170, true},
        {426, 50, 115, false}, {478, 42, 155, false}, {522, 48, 130, false},
        {572, 36, 145, false}, {610, 32, 105, false}, {642, 10, 90, false}
    }};

    for (const auto& building : kFarBuildings) {
        const int topPosY = streetTopY - building.height;
        canvas.FillRect(RectInt{building.posX, topPosY, building.width, building.height},
                        ColorRGBA{18, 28, 56, 255});
        canvas.FillRect(RectInt{building.posX, topPosY, building.width, 2},
                        ColorRGBA{30, 46, 86, 255});
        if (building.hasAntenna) {
            const int antennaX = building.posX + building.width / 2;
            canvas.FillRect(RectInt{antennaX, topPosY - 18, 2, 18}, ColorRGBA{51, 65, 85, 255});
            const bool beaconOn = std::fmod(animationClockSeconds, 1.0F) < 0.5F;
            canvas.FillCircle(antennaX, topPosY - 19, 2,
                              beaconOn ? ColorRGBA{239, 68, 68, 255} : ColorRGBA{127, 29, 29, 255});
        }
    }

    constexpr std::array<BuildingSpec, 12> kNearBuildings = {{
        {8, 48, 86, false}, {62, 54, 118, false}, {122, 46, 78, false},
        {174, 58, 108, false}, {240, 44, 82, false}, {292, 56, 98, false},
        {356, 48, 88, false}, {412, 54, 124, false}, {474, 46, 92, false},
        {528, 52, 112, false}, {586, 50, 84, false}, {638, 10, 70, false}
    }};

    for (std::size_t buildingIndex = 0; buildingIndex < kNearBuildings.size(); ++buildingIndex) {
        const auto& building = kNearBuildings[buildingIndex];
        const int topPosY = streetTopY - building.height;
        canvas.FillRect(RectInt{building.posX, topPosY, building.width, building.height},
                        ColorRGBA{12, 19, 40, 255});
        canvas.FillRect(RectInt{building.posX, topPosY, building.width, 2},
                        ColorRGBA{44, 62, 104, 255});
        canvas.DrawRect(RectInt{building.posX, topPosY, building.width, building.height},
                        ColorRGBA{30, 41, 72, 255});

        for (int winY = topPosY + 8; winY < streetTopY - 10; winY += 10) {
            for (int winX = building.posX + 6; winX < building.posX + building.width - 8; winX += 8) {
                const bool lit = ((winX * 3 + winY * 7 + static_cast<int>(buildingIndex)) % 5) != 0;
                if (lit) {
                    const ColorRGBA winColor = ((winX + winY) % 3 == 0)
                        ? ColorRGBA{250, 204, 21, 185}
                        : ColorRGBA{56, 189, 248, 165};
                    canvas.FillRect(RectInt{winX, winY, 4, 5}, winColor);
                    canvas.PutPixel(winX, winY, ColorRGBA{255, 255, 255, 190});
                }
            }
        }
    }

    // EN: Hi-Bit street with textured asphalt, curb bevel, and animated 32x32 vehicles
    // ES: Calle Hi-Bit con asfalto texturizado, cordón biselado y vehículos animados de 32x32
    canvas.FillRect(RectInt{0, streetTopY, kCanvasWidth, 52}, ColorRGBA{24, 30, 46, 255});
    canvas.FillRect(RectInt{0, streetTopY, kCanvasWidth, 2}, ColorRGBA{100, 116, 139, 255});
    for (int dashX = 0; dashX < kCanvasWidth; dashX += 24) {
        canvas.FillRect(RectInt{dashX, streetTopY + 25, 12, 2}, ColorRGBA{250, 204, 21, 200});
    }

    const int ambulancePosX = static_cast<int>(
        std::fmod(animationClockSeconds * 55.0F, static_cast<float>(kCanvasWidth + 64))) - 32;
    const int boltCarPosX = static_cast<int>(
        std::fmod(animationClockSeconds * 68.0F + 300.0F, static_cast<float>(kCanvasWidth + 64))) - 32;

    DrawServiceIcon32(canvas, ambulancePosX, streetTopY - 4, ServiceVertical::AmbulanceEms);
    DrawServiceIcon32(canvas, boltCarPosX, streetTopY + 20, ServiceVertical::RideHailingBolt);
}

void DrawSuperSupportLogo(PixelCanvas& canvas, const int centerPosX, const int topPosY,
                          const float animationClockSeconds) {
    // EN: Hi-Bit 48x42 SuperSupport emblem (metallic headset + glossy dithered chat bubble)
    // ES: Emblema Hi-Bit 48x42 de SuperSupport (diadema metálica + burbuja de chat brillante)
    constexpr ColorRGBA kClear{0, 0, 0, 0};
    constexpr ColorRGBA kOutline{12, 16, 28, 255};
    constexpr ColorRGBA kMetalHi{148, 163, 184, 255};
    constexpr ColorRGBA kMetalMid{82, 96, 114, 255};
    constexpr ColorRGBA kMetalDark{44, 54, 70, 255};
    constexpr ColorRGBA kBubbleHi{125, 211, 252, 255};
    constexpr ColorRGBA kBubbleMid{56, 189, 248, 255};
    constexpr ColorRGBA kBubbleDark{24, 112, 186, 255};
    constexpr ColorRGBA kBubbleDeep{18, 78, 142, 255};
    constexpr ColorRGBA kWhiteHi{254, 252, 248, 255};
    constexpr ColorRGBA kGoldGlow{250, 204, 21, 255};
    constexpr ColorRGBA kGoldBright{254, 240, 138, 255};
    constexpr ColorRGBA kNavyText{15, 23, 46, 255};

    static constexpr std::array<std::string_view, 42> kSuperSupportEmblem = {
        "................OOOOOOOOOOOOOOOO................",
        ".............OOOMMMMMMMMMMMMMMMMOOO.............",
        "...........OOMMHHHHHHHHHHHHHHHHHHMMOO...........",
        ".........OOMMHHDDDDDDDDDDDDDDDDDDHHMMOO.........",
        "........OMMHDDOOOOOOOOOOOOOOOOOOOODDHMMO........",
        ".......OMMHDO.....OOOOOOOOOOOO.....ODHMMO.......",
        "......OMMHO....OOOBBBBBBBBBBBBOO....OHMMO.......",
        ".....OMMHO...OOBBBBBBBBBBBBBBBBBBOO..OHMMO......",
        "....OMMDO...OBBBBBBBBBBBBBWWBBBBBBBO..ODMMO.....",
        "....OMDO...OBBBBBBBBBBBBBWWWWWWBBBBBO..ODMO.....",
        "...OMMDO..OBBBBBBBBBBBBBBBWWWWBBBBBBBO..ODMO....",
        "...OMDO..OBBBBBBBBBBBBBBBBBBBBBBBBBBBBO..OMO....",
        "..OOMDO..OBBBBBBBBBBBBBBBBBBBBBBBBBBBBO..OMOO...",
        "..OMMDO.OBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBO.ODMO...",
        "..OMDO..OBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBO..OMO...",
        "..OMDO..OBBBWWBBBBBBBWWWBBBBBBBWWBBBBBBO..OMO...",
        "..OMDO..OBBWWWWBBBBBWWWWWBBBBBWWWWBBBBBO..OMO...",
        "..OMDO..OBBWWWWBBBBBWWWWWBBBBBWWWWBBBBBO..OMO...",
        ".OOMDO..OBBBWWBBBBBBBWWWBBBBBBBWWBBBBBBO..OMOO..",
        ".OMHHDO.OBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBO.OHHMO..",
        ".OMMMDO.OBCBBCBBCBBCBBCBBCBBCBBCBBCBBCBO.OMMMO..",
        ".OMMMDO.OCBBCBBCBBCBBCBBCBBCBBCBBCBBCBCO.OMMMO..",
        ".OMMMDO.OBCBBCBBCBBCBBCBBCBBCBBCBBCBBCBO.OMMMO..",
        ".OMMMDO..OCBBCBBCBBCBBCBBCBBCBBCBBCBBCO..OMMMO..",
        ".OMMMDO..OCCCCCBCBCBCBCBCBCBCBCBCCBCCCO..OMMMO..",
        ".OMDDDO...OCCCCCCCCCCCCCCCCCCCCCCCCCCO...ODMMO..",
        ".OODDDO...OOCCCCCCCCCCCCCCCCCCCCCCCCOO..OODDDO..",
        "..OOOOO....OOCCCCCCCCCCCCCCCCCCCCCCOO...OMMOO...",
        "............OOCCCCCCCCCCCCCCCCCCCCOO...OMDO.....",
        ".............OOCCCCCCCCCCCCCCCCCCOO...OMDO......",
        "..............OOOOOOCCCCCCCCCCOOOO...OMDO.......",
        "...................OOCCCCCCCOO.....OOMDO........",
        "....................OOCCCCCOO....OOMMDO.........",
        ".....................OOCCCOO...OOMMMDO..........",
        "......................OOCOO..OOMMMDOO...........",
        ".......................OOO.OOMMMDOO.............",
        "..........................OMMMDOO...............",
        ".......................OOOMMMDO.................",
        "......................OHHHHHDO..................",
        "......................ODDDDDO...................",
        ".......................OOOOO....................",
        "................................................"
    };

    const int emblemWidth = 48;
    const int emblemX = centerPosX - emblemWidth / 2;
    DrawAsciiSprite(canvas, emblemX, topPosY, kSuperSupportEmblem, 1,
        [&](const char symbol) -> ColorRGBA {
            switch (symbol) {
                case 'O': return kOutline;
                case 'H': return kMetalHi;
                case 'M': return kMetalMid;
                case 'D': return kMetalDark;
                case 'B': return kBubbleMid;
                case 'C': return kBubbleDark;
                case 'W': return kWhiteHi;
                default:  return kClear;
            }
        });
    // EN: Subtle specular rim on the top-left edge of the chat bubble
    // ES: Brillo especular sutil en el borde superior izquierdo de la burbuja
    canvas.PutPixel(emblemX + 15, topPosY + 8, kBubbleHi);
    canvas.PutPixel(emblemX + 14, topPosY + 9, kBubbleHi);
    canvas.PutPixel(emblemX + 24, topPosY + 33, kBubbleDeep);

    // EN: Bold "SuperSupport" title with golden-yellow pixel glow outline and sparkles
    // ES: Título "SuperSupport" con contorno brillante dorado y destellos pixel art
    const int titleScale = 3;
    const std::string_view titleText = "SuperSupport";
    const int titleWidth = canvas.MeasureTextWidth(titleText, titleScale);
    const int titleX = centerPosX - titleWidth / 2;
    const int titleY = topPosY + 46;

    for (int offsetY = -2; offsetY <= 2; ++offsetY) {
        for (int offsetX = -2; offsetX <= 2; ++offsetX) {
            if (offsetX == 0 && offsetY == 0) {
                continue;
            }
            const bool isOuterGlow = (std::abs(offsetX) == 2 || std::abs(offsetY) == 2);
            canvas.DrawText(titleX + offsetX, titleY + offsetY, titleText,
                            isOuterGlow ? ColorRGBA{250, 204, 21, 140} : kGoldGlow, titleScale);
        }
    }
    canvas.DrawText(titleX, titleY, titleText, kNavyText, titleScale);

    // EN: Animated golden pixel sparkles around the logo
    // ES: Destellos dorados animados alrededor del logotipo
    const bool twinkle = std::fmod(animationClockSeconds, 1.0F) < 0.5F;
    const ColorRGBA sparkColor = twinkle ? kGoldBright : kGoldGlow;
    canvas.PutPixel(titleX - 10, titleY + 4, sparkColor);
    canvas.PutPixel(titleX - 11, titleY + 5, sparkColor);
    canvas.PutPixel(titleX - 9, titleY + 5, sparkColor);
    canvas.PutPixel(titleX - 10, titleY + 6, sparkColor);
    canvas.PutPixel(titleX + titleWidth + 8, titleY + 12, sparkColor);
    canvas.PutPixel(titleX + titleWidth + 14, titleY + 4, kGoldGlow);

    const std::string_view subText = "CENTRO DE MANDO Y SOPORTE 2D";
    const int subWidth = canvas.MeasureTextWidth(subText, 1);
    canvas.DrawText(centerPosX - subWidth / 2, titleY + 28, subText,
                    ColorRGBA{248, 236, 204, 255}, 1);
}

void DrawHomeFurnitureItem(PixelCanvas& canvas, const int roomOriginX, const int roomOriginY,
                           const HomeItemKind itemKind, const float animationClockSeconds) {
    // EN: Isometric 2:1 projection helpers anchored to the 280x280 room floor corner (140, 114)
    // ES: Auxiliares isométricos 2:1 anclados a la esquina del suelo de la habitación (140, 114)
    const int floorCornerX = roomOriginX + 140;
    const int floorCornerY = roomOriginY + 114;

    auto projectIso = [&](const int gridU, const int gridV, const int elevZ) -> PointInt {
        return PointInt{
            floorCornerX + (gridU - gridV),
            floorCornerY + (gridU + gridV) / 2 - elevZ
        };
    };

    auto drawIsoTopDiamond = [&](const int startU, const int startV, const int spanU,
                                 const int spanV, const int elevZ, const ColorRGBA fillColor) {
        for (int stepV = 0; stepV < spanV; ++stepV) {
            for (int stepU = 0; stepU < spanU; ++stepU) {
                const PointInt pt = projectIso(startU + stepU, startV + stepV, elevZ);
                canvas.PutPixel(pt.posX, pt.posY, fillColor);
                canvas.PutPixel(pt.posX + 1, pt.posY, fillColor);
            }
        }
    };

    auto drawIsoBox = [&](const int startU, const int startV, const int spanU,
                          const int spanV, const int heightZ,
                          const ColorRGBA topColor, const ColorRGBA leftColor,
                          const ColorRGBA rightColor) {
        for (int elev = 0; elev < heightZ; ++elev) {
            for (int stepU = 0; stepU < spanU; ++stepU) {
                const PointInt leftFace = projectIso(startU + stepU, startV + spanV, elev);
                canvas.PutPixel(leftFace.posX, leftFace.posY, leftColor);
            }
            for (int stepV = 0; stepV < spanV; ++stepV) {
                const PointInt rightFace = projectIso(startU + spanU, startV + stepV, elev);
                canvas.PutPixel(rightFace.posX, rightFace.posY, rightColor);
            }
        }
        drawIsoTopDiamond(startU, startV, spanU, spanV, heightZ, topColor);
    };

    switch (itemKind) {
        case HomeItemKind::WovenRug: {
            // EN: Cozy woven terracotta & cream rug centered on the isometric floor
            // ES: Alfombra tejida terracota y crema centrada en el suelo isométrico
            drawIsoTopDiamond(36, 36, 52, 44, 0, ColorRGBA{186, 82, 68, 255});
            drawIsoTopDiamond(42, 42, 40, 32, 0, ColorRGBA{242, 212, 162, 255});
            drawIsoTopDiamond(48, 48, 28, 20, 0, ColorRGBA{148, 62, 54, 255});
            break;
        }
        case HomeItemKind::NightWindow: {
            // EN: Starry isometric window mounted on the left wall
            // ES: Ventana nocturna isométrica montada en la pared izquierda
            for (int elev = 34; elev <= 74; ++elev) {
                for (int stepV = 28; stepV <= 66; ++stepV) {
                    const PointInt pt = projectIso(0, stepV, elev);
                    const bool isFrame = (elev <= 37 || elev >= 71 || stepV <= 31 || stepV >= 63 ||
                                          elev == 54 || stepV == 47);
                    const ColorRGBA col = isFrame
                        ? ColorRGBA{92, 58, 38, 255}
                        : ColorRGBA{26, 36, 78, 255};
                    canvas.PutPixel(pt.posX, pt.posY, col);
                }
            }
            const PointInt star1 = projectIso(0, 38, 63);
            const PointInt star2 = projectIso(0, 56, 45);
            canvas.PutPixel(star1.posX, star1.posY, ColorRGBA{250, 204, 21, 255});
            canvas.PutPixel(star2.posX, star2.posY, ColorRGBA{248, 250, 252, 255});
            break;
        }
        case HomeItemKind::Bookshelf: {
            // EN: Isometric wooden bookshelf on the right wall with colorful books & warm lamp
            // ES: Estantería isométrica de madera en la pared derecha con libros y lámpara
            drawIsoBox(54, 4, 34, 14, 42,
                       ColorRGBA{148, 96, 58, 255},
                       ColorRGBA{112, 70, 42, 255},
                       ColorRGBA{82, 50, 30, 255});
            drawIsoBox(58, 6, 8, 10, 12,
                       ColorRGBA{235, 64, 88, 255},
                       ColorRGBA{185, 42, 62, 255},
                       ColorRGBA{135, 28, 44, 255});
            drawIsoBox(68, 6, 8, 10, 10,
                       ColorRGBA{56, 189, 248, 255},
                       ColorRGBA{37, 99, 235, 255},
                       ColorRGBA{28, 64, 175, 255});
            const PointInt lampPos = projectIso(78, 10, 46);
            canvas.FillCircle(lampPos.posX, lampPos.posY, 4, ColorRGBA{254, 240, 138, 255});
            break;
        }
        case HomeItemKind::CozyBed: {
            // EN: Isometric wooden bed against the left wall with warm quilt & pillows
            // ES: Cama isométrica de madera contra la pared izquierda con colcha y almohadas
            drawIsoBox(6, 68, 34, 44, 12,
                       ColorRGBA{226, 112, 88, 255},
                       ColorRGBA{142, 92, 56, 255},
                       ColorRGBA{102, 64, 38, 255});
            drawIsoBox(8, 98, 28, 12, 16,
                       ColorRGBA{252, 246, 232, 255},
                       ColorRGBA{218, 208, 192, 255},
                       ColorRGBA{186, 174, 158, 255});
            break;
        }
        case HomeItemKind::ProDeskPc: {
            // EN: Isometric support desk with glowing dual monitors and ergonomic chair
            // ES: Escritorio de soporte isométrico con doble monitor brillante y silla
            drawIsoBox(10, 12, 36, 18, 16,
                       ColorRGBA{168, 114, 72, 255},
                       ColorRGBA{124, 80, 48, 255},
                       ColorRGBA{92, 58, 34, 255});
            const bool screenGlow = std::fmod(animationClockSeconds, 1.4F) < 0.7F;
            const ColorRGBA monitorScreen = screenGlow
                ? ColorRGBA{56, 189, 248, 255}
                : ColorRGBA{96, 165, 250, 255};
            drawIsoBox(16, 14, 14, 4, 28,
                       ColorRGBA{51, 65, 85, 255},
                       monitorScreen,
                       ColorRGBA{30, 41, 59, 255});
            drawIsoBox(22, 32, 12, 12, 10,
                       ColorRGBA{44, 118, 178, 255},
                       ColorRGBA{30, 64, 175, 255},
                       ColorRGBA{22, 42, 104, 255});
            break;
        }
        case HomeItemKind::PottedPlant: {
            // EN: Terracotta pot with lush emerald Monstera leaves in the front-right corner
            // ES: Maceta terracota con hojas verdes de Monstera en la esquina derecha
            drawIsoBox(92, 26, 12, 12, 10,
                       ColorRGBA{186, 98, 62, 255},
                       ColorRGBA{152, 74, 46, 255},
                       ColorRGBA{118, 54, 34, 255});
            const PointInt plantCenter = projectIso(98, 32, 16);
            canvas.FillCircle(plantCenter.posX - 4, plantCenter.posY, 5, ColorRGBA{46, 124, 58, 255});
            canvas.FillCircle(plantCenter.posX + 4, plantCenter.posY - 1, 5, ColorRGBA{78, 164, 78, 255});
            canvas.FillCircle(plantCenter.posX, plantCenter.posY - 5, 5, ColorRGBA{126, 204, 98, 255});
            break;
        }
    }
}

void DrawRoomFloorOverlay(PixelCanvas& canvas, const int roomOriginX, const int roomOriginY,
                          const FloorStyleKind floorStyle) {
    if (floorStyle == FloorStyleKind::DefaultGray) {
        return;
    }

    // EN: Cover the 9x9 isometric floor diamond matching room_empty.ppm (246x143)
    // ES: Cubre el rombo isométrico 9x9 del suelo coincidiendo con room_empty.ppm
    constexpr int kTileSize = 16;
    constexpr int kFloorSpan = kHomeGridTiles * kTileSize; // 144

    for (int gridV = 2; gridV < kFloorSpan - 1; ++gridV) {
        for (int gridU = 2; gridU < kFloorSpan - 1; ++gridU) {
            const int tileU = gridU / kTileSize;
            const int tileV = gridV / kTileSize;
            const int localU = gridU % kTileSize;
            const int localV = gridV % kTileSize;
            const bool isSeam = (localU == 0 || localV == 0);

            ColorRGBA tileColor{140, 140, 140, 255};
            switch (floorStyle) {
                case FloorStyleKind::WarmWood: {
                    const bool plankSeam = (localU == 0) || ((localV == 0) && ((tileU % 2) == 0));
                    const bool grain = ((gridU + gridV * 3) % 7 == 0);
                    if (plankSeam) {
                        tileColor = ColorRGBA{88, 52, 30, 255};
                    } else if ((tileU % 2) == 0) {
                        tileColor = grain ? ColorRGBA{148, 96, 56, 255} : ColorRGBA{168, 114, 68, 255};
                    } else {
                        tileColor = grain ? ColorRGBA{132, 82, 46, 255} : ColorRGBA{154, 102, 58, 255};
                    }
                    break;
                }
                case FloorStyleKind::CheckeredMarble: {
                    const bool isLight = ((tileU + tileV) % 2 == 0);
                    if (isSeam) {
                        tileColor = ColorRGBA{94, 98, 110, 255};
                    } else if (isLight) {
                        tileColor = ((localU + localV) % 9 == 0)
                            ? ColorRGBA{226, 228, 236, 255}
                            : ColorRGBA{244, 244, 248, 255};
                    } else {
                        tileColor = ((localU + localV) % 9 == 0)
                            ? ColorRGBA{64, 68, 82, 255}
                            : ColorRGBA{46, 50, 62, 255};
                    }
                    break;
                }
                case FloorStyleKind::Terracotta: {
                    if (isSeam) {
                        tileColor = ColorRGBA{108, 52, 38, 255};
                    } else if (localU == 1 || localV == 1) {
                        tileColor = ColorRGBA{214, 128, 96, 255};
                    } else {
                        tileColor = ((tileU + tileV) % 2 == 0)
                            ? ColorRGBA{188, 98, 72, 255}
                            : ColorRGBA{176, 88, 64, 255};
                    }
                    break;
                }
                case FloorStyleKind::OrnateAzulejo: {
                    const int distCenter = std::abs(localU - 7) + std::abs(localV - 7);
                    if (isSeam) {
                        tileColor = ColorRGBA{62, 76, 102, 255};
                    } else if (distCenter <= 2) {
                        tileColor = ColorRGBA{234, 178, 74, 255};
                    } else if (distCenter == 4 || localU == 7 || localV == 7) {
                        tileColor = ColorRGBA{58, 108, 168, 255};
                    } else {
                        tileColor = ColorRGBA{242, 236, 220, 255};
                    }
                    break;
                }
                case FloorStyleKind::Cobblestone: {
                    const bool mortar = isSeam || (localU == 7 && localV < 8) || (localV == 8 && localU >= 7);
                    if (mortar) {
                        tileColor = ColorRGBA{64, 58, 56, 255};
                    } else if (localU == 1 || localV == 1) {
                        tileColor = ColorRGBA{148, 154, 166, 255};
                    } else {
                        tileColor = (((gridU * 5 + gridV * 3) % 11) == 0)
                            ? ColorRGBA{98, 104, 118, 255}
                            : ColorRGBA{118, 124, 138, 255};
                    }
                    break;
                }
                case FloorStyleKind::DefaultGray:
                    break;
            }

            const PointInt floorPt = IsoGridEdgeToRoomOffset(
                static_cast<double>(gridU) / static_cast<double>(kTileSize),
                static_cast<double>(gridV) / static_cast<double>(kTileSize));
            const int pxX = roomOriginX + floorPt.posX;
            const int pxY = roomOriginY + floorPt.posY;
            canvas.PutPixel(pxX, pxY, tileColor);
            canvas.PutPixel(pxX + 1, pxY, tileColor);
        }
    }
}

void DrawCustomTileFloorGrid(
    PixelCanvas& canvas, const int roomOriginX, const int roomOriginY,
    const FloorStyleKind globalFloor,
    const std::array<std::array<TileFloorKind, kMaxHomeGridTiles>, kMaxHomeGridTiles>& tileFloors,
    const int gridTilesU, const int gridTilesV, const bool drawBaseSlab,
    const int resolutionScale) {
    // EN: Map global FloorStyleKind fallback to TileFloorKind for uncustomized cells
    // ES: Convierte el piso global en TileFloorKind para celdas sin baldosa personalizada
    auto mapGlobalFloor = [](const FloorStyleKind style) -> TileFloorKind {
        switch (style) {
            case FloorStyleKind::WarmWood:        return TileFloorKind::OakWood;
            case FloorStyleKind::CheckeredMarble: return TileFloorKind::MarbleTile;
            case FloorStyleKind::Terracotta:      return TileFloorKind::Terracotta;
            case FloorStyleKind::OrnateAzulejo:   return TileFloorKind::Azulejo;
            case FloorStyleKind::Cobblestone:     return TileFloorKind::Cobblestone;
            case FloorStyleKind::DefaultGray:     return TileFloorKind::InheritGlobal;
        }
        return TileFloorKind::InheritGlobal;
    };

    const int safeScale = std::max(1, resolutionScale);
    const int kTileSubdivs = 16 * safeScale;
    const int clampedU = std::clamp(gridTilesU, kMinHomeGridTiles, kMaxHomeGridTiles);
    const int clampedV = std::clamp(gridTilesV, kMinHomeGridTiles, kMaxHomeGridTiles);
    const int spanU = clampedU * kTileSubdivs;
    const int spanV = clampedV * kTileSubdivs;
    const int startGridU = drawBaseSlab ? 0 : (2 * safeScale);
    const int startGridV = drawBaseSlab ? 0 : (2 * safeScale);
    const int endGridU = drawBaseSlab ? spanU : (spanU - 1);
    const int endGridV = drawBaseSlab ? spanV : (spanV - 1);
    const TileFloorKind fallbackKind = mapGlobalFloor(globalFloor);
    const double stepX = (kHomeFloorHalfSpanX / static_cast<double>(kHomeGridTiles)) * static_cast<double>(safeScale);
    const double stepY = (kHomeFloorHalfSpanY / static_cast<double>(kHomeGridTiles)) * static_cast<double>(safeScale);
    const double originCenterX = static_cast<double>(roomOriginX) +
                                 static_cast<double>(kHomeFloorCornerX * safeScale);
    const double originCenterY = static_cast<double>(roomOriginY) +
                                 (static_cast<double>(kHomeFloorCornerY) + kHomeFloorHalfSpanY) *
                                     static_cast<double>(safeScale);

    for (int gridV = startGridV; gridV < endGridV; ++gridV) {
        for (int gridU = startGridU; gridU < endGridU; ++gridU) {
            const int tileU = gridU / kTileSubdivs;
            const int tileV = gridV / kTileSubdivs;
            TileFloorKind activeKind =
                tileFloors[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
            if (activeKind == TileFloorKind::EmptyVoid) {
                continue;
            }
            if (activeKind == TileFloorKind::InheritGlobal) {
                activeKind = fallbackKind;
            }
            if (activeKind == TileFloorKind::InheritGlobal && !drawBaseSlab) {
                continue;
            }

            const int subU = gridU % kTileSubdivs;
            const int subV = gridV % kTileSubdivs;
            const bool hasNeighborPrevU = (tileU > 0) &&
                (tileFloors[static_cast<std::size_t>(tileU - 1)][static_cast<std::size_t>(tileV)] != TileFloorKind::EmptyVoid);
            const bool hasNeighborPrevV = (tileV > 0) &&
                (tileFloors[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV - 1)] != TileFloorKind::EmptyVoid);
            const bool hasNeighborNextU = (tileU + 1 < clampedU) &&
                (tileFloors[static_cast<std::size_t>(tileU + 1)][static_cast<std::size_t>(tileV)] != TileFloorKind::EmptyVoid);
            const bool hasNeighborNextV = (tileV + 1 < clampedV) &&
                (tileFloors[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV + 1)] != TileFloorKind::EmptyVoid);
            const bool isExposedOuterEdge =
                (subU == 0 && !hasNeighborPrevU) ||
                (subV == 0 && !hasNeighborPrevV) ||
                (subU == kTileSubdivs - 1 && !hasNeighborNextU) ||
                (subV == kTileSubdivs - 1 && !hasNeighborNextV);
            const int localU = subU / safeScale;
            const int localV = subV / safeScale;
            const bool isSeam = (subU == 0 || subV == 0);
            ColorRGBA tileColor{140, 140, 140, 255};

            switch (activeKind) {
                case TileFloorKind::OakWood: {
                    const bool plankSeam = (subU == 0) || ((subV == 0) && ((tileU % 2) == 0));
                    const bool grain = (((gridU / safeScale) + (gridV / safeScale) * 3) % 7 == 0);
                    if (plankSeam) {
                        tileColor = ColorRGBA{88, 52, 30, 255};
                    } else if ((tileU % 2) == 0) {
                        tileColor = grain ? ColorRGBA{148, 96, 56, 255} : ColorRGBA{168, 114, 68, 255};
                    } else {
                        tileColor = grain ? ColorRGBA{132, 82, 46, 255} : ColorRGBA{154, 102, 58, 255};
                    }
                    break;
                }
                case TileFloorKind::MarbleTile: {
                    const bool isLight = ((tileU + tileV) % 2 == 0);
                    if (isSeam) {
                        tileColor = ColorRGBA{94, 98, 110, 255};
                    } else if (isLight) {
                        tileColor = ((localU + localV) % 9 == 0)
                            ? ColorRGBA{226, 228, 236, 255}
                            : ColorRGBA{244, 244, 248, 255};
                    } else {
                        tileColor = ((localU + localV) % 9 == 0)
                            ? ColorRGBA{64, 68, 82, 255}
                            : ColorRGBA{46, 50, 62, 255};
                    }
                    break;
                }
                case TileFloorKind::Terracotta: {
                    if (isSeam) {
                        tileColor = ColorRGBA{108, 52, 38, 255};
                    } else if (localU == 1 || localV == 1) {
                        tileColor = ColorRGBA{214, 128, 96, 255};
                    } else {
                        tileColor = ((tileU + tileV) % 2 == 0)
                            ? ColorRGBA{188, 98, 72, 255}
                            : ColorRGBA{176, 88, 64, 255};
                    }
                    break;
                }
                case TileFloorKind::Azulejo: {
                    const int distCenter = std::abs(localU - 7) + std::abs(localV - 7);
                    if (isSeam) {
                        tileColor = ColorRGBA{62, 76, 102, 255};
                    } else if (distCenter <= 2) {
                        tileColor = ColorRGBA{234, 178, 74, 255};
                    } else if (distCenter == 4 || localU == 7 || localV == 7) {
                        tileColor = ColorRGBA{58, 108, 168, 255};
                    } else {
                        tileColor = ColorRGBA{242, 236, 220, 255};
                    }
                    break;
                }
                case TileFloorKind::Cobblestone: {
                    const bool mortar = isSeam || (localU == 7 && localV < 8) || (localV == 8 && localU >= 7);
                    if (mortar) {
                        tileColor = ColorRGBA{64, 58, 56, 255};
                    } else if (localU == 1 || localV == 1) {
                        tileColor = ColorRGBA{148, 154, 166, 255};
                    } else {
                        tileColor = (((gridU * 5 + gridV * 3) % 11) == 0)
                            ? ColorRGBA{98, 104, 118, 255}
                            : ColorRGBA{118, 124, 138, 255};
                    }
                    break;
                }
                case TileFloorKind::PlushCarpet: {
                    const bool borderTrim = (localU == 0 || localV == 0);
                    const bool weaveDot = (((gridU + gridV) % 4) == 0);
                    if (borderTrim) {
                        tileColor = ColorRGBA{124, 54, 68, 255};
                    } else {
                        tileColor = weaveDot
                            ? ColorRGBA{176, 86, 104, 255}
                            : ColorRGBA{158, 72, 90, 255};
                    }
                    break;
                }
                case TileFloorKind::GrassTurf: {
                    const bool stripeEven = ((tileU + tileV) & 1) == 0;
                    const bool bladeDot = ((gridU * 5 + gridV * 3) % 11 == 0);
                    if (bladeDot) {
                        tileColor = stripeEven ? ColorRGBA{92, 168, 72, 255} : ColorRGBA{78, 152, 62, 255};
                    } else {
                        tileColor = stripeEven ? ColorRGBA{74, 146, 58, 255} : ColorRGBA{64, 132, 50, 255};
                    }
                    break;
                }
                case TileFloorKind::StadiumTrack: {
                    const bool laneLine = (localU == 0 || localV == 0) && ((tileU % 2 == 0) || (tileV % 2 == 0));
                    if (laneLine) {
                        tileColor = ColorRGBA{236, 232, 224, 255};
                    } else {
                        tileColor = (((gridU + gridV) % 7) == 0)
                            ? ColorRGBA{182, 74, 54, 255}
                            : ColorRGBA{196, 84, 62, 255};
                    }
                    break;
                }
                case TileFloorKind::AsphaltRoad: {
                    const bool speckle = ((gridU * 7 + gridV * 13) % 17 == 0);
                    if (isSeam && ((localU + localV) % 4 == 0)) {
                        tileColor = ColorRGBA{68, 72, 82, 255};
                    } else {
                        tileColor = speckle ? ColorRGBA{82, 86, 98, 255} : ColorRGBA{58, 62, 72, 255};
                    }
                    break;
                }
                case TileFloorKind::WaterPool: {
                    const bool ripple = ((localU + localV * 2) % 9 == 0) && ((gridU % 3) != 0);
                    if (isSeam) {
                        tileColor = ColorRGBA{42, 128, 186, 255};
                    } else if (ripple) {
                        tileColor = ColorRGBA{162, 226, 252, 255};
                    } else {
                        tileColor = ColorRGBA{56, 156, 214, 255};
                    }
                    break;
                }
                case TileFloorKind::InheritGlobal: {
                    if (isExposedOuterEdge) {
                        tileColor = ColorRGBA{58, 62, 74, 255};
                    } else if (isSeam) {
                        tileColor = ColorRGBA{128, 132, 142, 255};
                    } else {
                        tileColor = (((tileU + tileV) & 1) == 0)
                            ? ColorRGBA{152, 156, 166, 255}
                            : ColorRGBA{144, 148, 158, 255};
                    }
                    break;
                }
                case TileFloorKind::EmptyVoid:
                default:
                    break;
            }

            const double centeredU = static_cast<double>(gridU) / static_cast<double>(kTileSubdivs) -
                                     static_cast<double>(clampedU) * 0.5;
            const double centeredV = static_cast<double>(gridV) / static_cast<double>(kTileSubdivs) -
                                     static_cast<double>(clampedV) * 0.5;
            const int pxX = static_cast<int>(std::lround(originCenterX + (centeredU - centeredV) * stepX));
            const int pxY = static_cast<int>(std::lround(originCenterY + (centeredU + centeredV) * stepY));
            canvas.PutPixel(pxX, pxY, tileColor);
            canvas.PutPixel(pxX + 1, pxY, tileColor);
            const bool isExposedFrontU = (subU == kTileSubdivs - 1 && !hasNeighborNextU);
            const bool isExposedFrontV = (subV == kTileSubdivs - 1 && !hasNeighborNextV);
            if (drawBaseSlab && (isExposedFrontU || isExposedFrontV)) {
                // EN: Draw isometric slab thickness along every exposed front edge (including custom cell shapes)
                // ES: Dibuja el grosor de losa en cada borde frontal expuesto (incluyendo formas personalizadas)
                const int slabThicknessPx = 4 * safeScale;
                const ColorRGBA slabCol = isExposedFrontU
                    ? ColorRGBA{78, 82, 96, 255}
                    : ColorRGBA{94, 98, 114, 255};
                for (int slabZ = 1; slabZ <= slabThicknessPx; ++slabZ) {
                    const ColorRGBA drawCol = (slabZ == slabThicknessPx)
                        ? ColorRGBA{46, 50, 60, 255}
                        : slabCol;
                    canvas.PutPixel(pxX, pxY + slabZ, drawCol);
                    canvas.PutPixel(pxX + 1, pxY + slabZ, drawCol);
                }
            }
        }
    }
}

void DrawIsoWallSegment(PixelCanvas& canvas, const int roomOriginX, const int roomOriginY,
                        const bool isVerticalV, const int edgeIndex, const int spanIndex,
                        const HomeWallSegment& segment, const bool isHoveredPreview,
                        const int gridTilesU, const int gridTilesV) {
    if (segment.kind == WallSegmentKind::None) {
        return;
    }

    // EN: Determine wall height and lighting side (left-facing V-walls are slightly cooler/shaded)
    // ES: Determina altura de pared y lado de luz (las paredes en V son ligeramente más sombreadas)
    const int wallHeight = (segment.kind == WallSegmentKind::HalfWall)
        ? kHomeHalfWallHeightPx
        : kHomeWallHeightPx;
    const int shadeShift = isVerticalV ? -14 : 0;

    auto shiftTone = [&](const int redVal, const int greenVal, const int blueVal) -> ColorRGBA {
        const int rOut = std::clamp(redVal + shadeShift + (isHoveredPreview ? 22 : 0), 0, 255);
        const int gOut = std::clamp(greenVal + shadeShift + (isHoveredPreview ? 22 : 0), 0, 255);
        const int bOut = std::clamp(blueVal + shadeShift + (isHoveredPreview ? 32 : 0), 0, 255);
        return ColorRGBA{static_cast<std::uint8_t>(rOut),
                         static_cast<std::uint8_t>(gOut),
                         static_cast<std::uint8_t>(bOut),
                         255};
    };

    auto sampleWallpaper = [&](const int alongStep, const int elevZ) -> ColorRGBA {
        // EN: Wooden baseboard along bottom 4px of wall
        // ES: Zócalo de madera en los 4 píxeles inferiores de la pared
        if (elevZ <= 3) {
            return (elevZ == 3) ? shiftTone(146, 98, 62) : shiftTone(108, 68, 42);
        }
        if (elevZ == 4) {
            return shiftTone(82, 52, 32);
        }

        switch (segment.wallpaper) {
            case WallpaperStyleKind::CreamPlaster: {
                const bool subtleShade = (elevZ > wallHeight - 6);
                return subtleShade ? shiftTone(218, 208, 190) : shiftTone(236, 228, 212);
            }
            case WallpaperStyleKind::SkyStripes: {
                const bool isStripe = ((alongStep / 2) % 2 == 0);
                return isStripe ? shiftTone(174, 212, 238) : shiftTone(226, 240, 250);
            }
            case WallpaperStyleKind::SageBotanical: {
                const bool leafDot = ((alongStep % 4 == 1) && (elevZ % 6 == 2)) ||
                                     ((alongStep % 4 == 3) && (elevZ % 6 == 5));
                return leafDot ? shiftTone(116, 162, 124) : shiftTone(168, 202, 168);
            }
            case WallpaperStyleKind::WarmBrick: {
                const int rowIdx = elevZ / 5;
                const int brickOffset = (rowIdx % 2 == 0) ? 0 : 2;
                const bool isMortar = (elevZ % 5 == 0) || (((alongStep + brickOffset) % 5) == 0);
                if (isMortar) {
                    return shiftTone(194, 182, 168);
                }
                return ((rowIdx + alongStep) % 3 == 0)
                    ? shiftTone(176, 86, 66)
                    : shiftTone(158, 74, 56);
            }
            case WallpaperStyleKind::WoodPanel: {
                const bool panelGroove = (alongStep % 4 == 0) || (elevZ == 26);
                if (panelGroove) {
                    return shiftTone(96, 58, 34);
                }
                return (alongStep % 4 == 1) ? shiftTone(164, 110, 68) : shiftTone(142, 92, 54);
            }
            case WallpaperStyleKind::NightFloral: {
                const bool starFlower = ((alongStep % 5 == 2) && (elevZ % 7 == 3));
                if (starFlower) {
                    return shiftTone(232, 198, 112);
                }
                return ((elevZ % 4 == 0) && (alongStep % 2 == 0))
                    ? shiftTone(52, 62, 108)
                    : shiftTone(40, 48, 88);
            }
            default:
                break;
        }
        return shiftTone(230, 222, 206);
    };

    constexpr int kSubSteps = 16;
    for (int stepIdx = 0; stepIdx <= kSubSteps; ++stepIdx) {
        const double frac = static_cast<double>(stepIdx) / static_cast<double>(kSubSteps);
        const double gridU = isVerticalV ? static_cast<double>(edgeIndex)
                                         : (static_cast<double>(spanIndex) + frac);
        const double gridV = isVerticalV ? (static_cast<double>(spanIndex) + frac)
                                         : static_cast<double>(edgeIndex);
        const PointInt basePt = IsoGridEdgeToRoomOffset(gridU, gridV, gridTilesU, gridTilesV);
        const int pxX = roomOriginX + basePt.posX;

        // EN: Match unified kHomeWallHeightPx across all perimeter and interior walls
        // ES: Iguala kHomeWallHeightPx en todas las paredes perimetrales e interiores
        const int localWallHeight = wallHeight;

        for (int elevZ = 0; elevZ <= localWallHeight; ++elevZ) {
            const int pxY = roomOriginY + basePt.posY - elevZ;

            // EN: Structural column: cylindrical shaft with pedestal and capital
            // ES: Columna estructural: fuste cilíndrico con pedestal y capitel
            if (segment.kind == WallSegmentKind::ColumnWall) {
                const bool isPedestal = (elevZ <= 6);
                const bool isCapital = (elevZ >= localWallHeight - 6);
                const int colMinStep = (isPedestal || isCapital) ? 4 : 5;
                const int colMaxStep = (isPedestal || isCapital) ? 12 : 11;
                if (stepIdx < colMinStep || stepIdx > colMaxStep) {
                    continue;
                }
                const bool isEdgeOutline = (stepIdx == colMinStep || stepIdx == colMaxStep ||
                                            elevZ == 0 || elevZ == 6 ||
                                            elevZ == localWallHeight - 6 || elevZ == localWallHeight);
                ColorRGBA colShade = shiftTone(218, 214, 206);
                if (isEdgeOutline) {
                    colShade = shiftTone(98, 94, 88);
                } else if (stepIdx == colMinStep + 1) {
                    colShade = shiftTone(244, 240, 232);
                } else if (stepIdx >= colMaxStep - 1) {
                    colShade = shiftTone(164, 158, 148);
                } else if (!isPedestal && !isCapital && (stepIdx % 2 == 0)) {
                    // EN: Subtle vertical fluting on column shaft
                    // ES: Acanalado vertical sutil en el fuste de la columna
                    colShade = shiftTone(196, 192, 184);
                }
                canvas.PutPixel(pxX, pxY, colShade);
                canvas.PutPixel(pxX + 1, pxY, colShade);
                continue;
            }

            // EN: Top cap rail / wall crown (for back walls, keep room_empty.ppm's dark top border intact)
            // ES: Remate superior / moldura (en paredes traseras respeta el borde oscuro de room_empty.ppm)
            if (elevZ >= localWallHeight - 2 && (edgeIndex > 0 || segment.kind == WallSegmentKind::HalfWall)) {
                const ColorRGBA capCol = (segment.kind == WallSegmentKind::HalfWall)
                    ? shiftTone(138, 88, 52)
                    : shiftTone(212, 206, 196);
                canvas.PutPixel(pxX, pxY, capCol);
                canvas.PutPixel(pxX + 1, pxY, capCol);
                continue;
            }

            // EN: Cutout and frame logic for Window, Door, and Archway
            // ES: Recorte y marco para Ventana, Puerta y Arco
            if (segment.kind == WallSegmentKind::WindowWall &&
                stepIdx >= 2 && stepIdx <= 14 && elevZ >= 24 && elevZ <= 50) {
                const bool isOuterFrame = (stepIdx == 2 || stepIdx == 14 || elevZ == 24 || elevZ == 50);
                const bool isInnerMullion = (stepIdx == 8 || elevZ == 37);
                if (isOuterFrame || isInnerMullion) {
                    const ColorRGBA frameCol = (elevZ == 24)
                        ? shiftTone(148, 100, 62)
                        : shiftTone(96, 60, 36);
                    canvas.PutPixel(pxX, pxY, frameCol);
                    canvas.PutPixel(pxX + 1, pxY, frameCol);
                } else {
                    const bool isHighlight = (stepIdx - 3 == (49 - elevZ) / 3) ||
                                             (stepIdx - 4 == (49 - elevZ) / 3);
                    const ColorRGBA glassCol = isHighlight
                        ? ColorRGBA{186, 232, 252, 255}
                        : ColorRGBA{92, 168, 224, 255};
                    canvas.PutPixel(pxX, pxY, glassCol);
                    canvas.PutPixel(pxX + 1, pxY, glassCol);
                }
                continue;
            }

            if (segment.kind == WallSegmentKind::DoorWall &&
                stepIdx >= 1 && stepIdx <= 15 && elevZ <= 46) {
                const bool isOutline = (stepIdx == 1 || stepIdx == 15 || elevZ == 46);
                const bool isFrame = (stepIdx == 2 || stepIdx == 14 || elevZ >= 44);
                const bool isWindowArea = (stepIdx >= 4 && stepIdx <= 12 && elevZ >= 29 && elevZ <= 40);
                const bool isWindowFrame = isWindowArea &&
                    (stepIdx == 4 || stepIdx == 12 || elevZ == 29 || elevZ == 40);
                const bool isKnob = (stepIdx >= 11 && stepIdx <= 12 && elevZ >= 19 && elevZ <= 21);

                if (isOutline) {
                    const ColorRGBA outCol = shiftTone(44, 24, 14);
                    canvas.PutPixel(pxX, pxY, outCol);
                    canvas.PutPixel(pxX + 1, pxY, outCol);
                } else if (isFrame) {
                    const ColorRGBA frameCol = shiftTone(116, 70, 38);
                    canvas.PutPixel(pxX, pxY, frameCol);
                    canvas.PutPixel(pxX + 1, pxY, frameCol);
                } else if (isWindowFrame) {
                    const ColorRGBA winTrimCol = shiftTone(72, 42, 24);
                    canvas.PutPixel(pxX, pxY, winTrimCol);
                    canvas.PutPixel(pxX + 1, pxY, winTrimCol);
                } else if (isWindowArea) {
                    const bool isGlassGlint = ((stepIdx - 5) == (39 - elevZ) / 2) ||
                                              ((stepIdx - 6) == (39 - elevZ) / 2);
                    const ColorRGBA glassCol = isGlassGlint
                        ? shiftTone(182, 246, 206)
                        : shiftTone(116, 212, 156);
                    canvas.PutPixel(pxX, pxY, glassCol);
                    canvas.PutPixel(pxX + 1, pxY, glassCol);
                } else if (isKnob) {
                    const bool isKnobHighlight = (stepIdx == 11 && elevZ >= 20);
                    const ColorRGBA knobCol = isKnobHighlight
                        ? ColorRGBA{255, 240, 150, 255}
                        : ColorRGBA{232, 176, 56, 255};
                    canvas.PutPixel(pxX, pxY, knobCol);
                    canvas.PutPixel(pxX + 1, pxY, knobCol);
                } else {
                    const bool isLowerPanel = (stepIdx >= 4 && stepIdx <= 12 && elevZ >= 4 && elevZ <= 24);
                    const bool isLowerBevel = isLowerPanel &&
                        (stepIdx == 4 || stepIdx == 12 || elevZ == 4 || elevZ == 21);
                    const ColorRGBA doorCol = isLowerBevel
                        ? shiftTone(118, 70, 38)
                        : (isLowerPanel ? shiftTone(164, 106, 62) : shiftTone(146, 92, 52));
                    canvas.PutPixel(pxX, pxY, doorCol);
                    canvas.PutPixel(pxX + 1, pxY, doorCol);
                }
                continue;
            }

            if (segment.kind == WallSegmentKind::ArchWall && stepIdx >= 3 && stepIdx <= 13) {
                const int archDist = std::abs(stepIdx - 8);
                const int archTopZ = 68 - (archDist * archDist) / 2;
                if (elevZ < archTopZ) {
                    if (elevZ >= archTopZ - 2 || stepIdx == 3 || stepIdx == 13) {
                        const ColorRGBA archTrim = shiftTone(188, 174, 152);
                        canvas.PutPixel(pxX, pxY, archTrim);
                        canvas.PutPixel(pxX + 1, pxY, archTrim);
                    } else {
                        // EN: Exterior perimeter archways render a black void in the opening; interior archways stay transparent
                        // ES: Los arcos en paredes exteriores muestran negro en el medio; los arcos interiores quedan transparentes
                        const bool isExteriorWall = isVerticalV
                            ? (edgeIndex == 0 || edgeIndex == gridTilesU)
                            : (edgeIndex == 0 || edgeIndex == gridTilesV);
                        if (isExteriorWall) {
                            constexpr ColorRGBA kExteriorArchBlack{0, 0, 0, 255};
                            canvas.PutPixel(pxX, pxY, kExteriorArchBlack);
                            canvas.PutPixel(pxX + 1, pxY, kExteriorArchBlack);
                        }
                    }
                    continue;
                }
            }

            const ColorRGBA wallCol = sampleWallpaper(stepIdx, elevZ);
            canvas.PutPixel(pxX, pxY, wallCol);
            canvas.PutPixel(pxX + 1, pxY, wallCol);
        }
    }
}

void DrawStarterLaptop(PixelCanvas& canvas, const int roomOriginX, const int roomOriginY,
                       const float animationClockSeconds) {
    // EN: Small isometric wooden crate-desk with a glowing starter laptop at (16, 14)
    // ES: Pequeña mesa isométrica de madera con laptop inicial brillante en (16, 14)
    const int floorCornerX = roomOriginX + 140;
    const int floorCornerY = roomOriginY + 114;

    auto projectIso = [&](const int gridU, const int gridV, const int elevZ) -> PointInt {
        return PointInt{
            floorCornerX + (gridU - gridV),
            floorCornerY + (gridU + gridV) / 2 - elevZ
        };
    };

    auto drawIsoBox = [&](const int startU, const int startV, const int spanU,
                          const int spanV, const int heightZ,
                          const ColorRGBA topColor, const ColorRGBA leftColor,
                          const ColorRGBA rightColor) {
        for (int elev = 0; elev < heightZ; ++elev) {
            for (int stepU = 0; stepU < spanU; ++stepU) {
                const PointInt leftFace = projectIso(startU + stepU, startV + spanV, elev);
                canvas.PutPixel(leftFace.posX, leftFace.posY, leftColor);
            }
            for (int stepV = 0; stepV < spanV; ++stepV) {
                const PointInt rightFace = projectIso(startU + spanU, startV + stepV, elev);
                canvas.PutPixel(rightFace.posX, rightFace.posY, rightColor);
            }
        }
        for (int stepV = 0; stepV < spanV; ++stepV) {
            for (int stepU = 0; stepU < spanU; ++stepU) {
                const PointInt pt = projectIso(startU + stepU, startV + stepV, heightZ);
                canvas.PutPixel(pt.posX, pt.posY, topColor);
                canvas.PutPixel(pt.posX + 1, pt.posY, topColor);
            }
        }
    };

    // EN: Small wooden table base
    // ES: Base de mesita de madera
    drawIsoBox(14, 14, 24, 14, 12,
               ColorRGBA{168, 118, 76, 255},
               ColorRGBA{128, 86, 54, 255},
               ColorRGBA{96, 64, 40, 255});

    // EN: Laptop base + glowing screen
    // ES: Base de laptop + pantalla brillante
    drawIsoBox(18, 18, 14, 8, 14,
               ColorRGBA{148, 163, 184, 255},
               ColorRGBA{100, 116, 139, 255},
               ColorRGBA{71, 85, 105, 255});

    const bool glowOn = std::fmod(animationClockSeconds, 1.2F) < 0.6F;
    const ColorRGBA screenColor = glowOn
        ? ColorRGBA{56, 189, 248, 255}
        : ColorRGBA{96, 165, 250, 255};
    drawIsoBox(18, 17, 14, 2, 24,
               ColorRGBA{71, 85, 105, 255},
               screenColor,
               ColorRGBA{30, 41, 59, 255});
}

void DrawCustomCharacter(PixelCanvas& canvas, const int footCenterX, const int footCenterY,
                         const CharacterAppearance& appearance, const int scale,
                         const float animationClockSeconds) {
    const int safeScale = std::max(1, scale);
    const int bobOffset = (std::fmod(animationClockSeconds, 1.2F) < 0.6F) ? 0 : 1;

    // EN: Color ramps for skin, hair, outfit, and pants
    // ES: Rampas de color para piel, pelo, ropa y pantalón
    static constexpr std::array<ColorRGBA, 5> kSkinPalette = {{
        ColorRGBA{252, 222, 198, 255}, ColorRGBA{242, 196, 158, 255},
        ColorRGBA{214, 156, 112, 255}, ColorRGBA{176, 116, 76, 255},
        ColorRGBA{118, 72, 46, 255}
    }};
    static constexpr std::array<ColorRGBA, 6> kHairPalette = {{
        ColorRGBA{28, 30, 38, 255},    ColorRGBA{102, 58, 34, 255},
        ColorRGBA{234, 186, 76, 255},  ColorRGBA{194, 72, 44, 255},
        ColorRGBA{44, 134, 214, 255},  ColorRGBA{228, 232, 240, 255}
    }};
    static constexpr std::array<ColorRGBA, 6> kOutfitPalette = {{
        ColorRGBA{44, 118, 196, 255},  ColorRGBA{204, 58, 66, 255},
        ColorRGBA{46, 156, 94, 255},   ColorRGBA{128, 78, 196, 255},
        ColorRGBA{230, 126, 34, 255},  ColorRGBA{96, 108, 124, 255}
    }};
    static constexpr std::array<ColorRGBA, 5> kPantsPalette = {{
        ColorRGBA{46, 78, 132, 255},   ColorRGBA{30, 34, 42, 255},
        ColorRGBA{196, 174, 136, 255}, ColorRGBA{32, 52, 92, 255},
        ColorRGBA{92, 98, 112, 255}
    }};
    static constexpr std::array<ColorRGBA, 5> kEyePalette = {{
        ColorRGBA{48, 30, 20, 255},    ColorRGBA{44, 134, 214, 255},
        ColorRGBA{46, 156, 94, 255},   ColorRGBA{146, 102, 42, 255},
        ColorRGBA{112, 126, 144, 255}
    }};

    const ColorRGBA skinBase = kSkinPalette[static_cast<std::size_t>(std::clamp(appearance.skinTone, 0, 4))];
    const ColorRGBA skinShade{
        static_cast<std::uint8_t>(skinBase.red * 4 / 5),
        static_cast<std::uint8_t>(skinBase.green * 4 / 5),
        static_cast<std::uint8_t>(skinBase.blue * 4 / 5), 255
    };
    const ColorRGBA hairBase = kHairPalette[static_cast<std::size_t>(std::clamp(appearance.hairColor, 0, 5))];
    const ColorRGBA hairHi{
        static_cast<std::uint8_t>(std::min(255, static_cast<int>(hairBase.red) + 28)),
        static_cast<std::uint8_t>(std::min(255, static_cast<int>(hairBase.green) + 28)),
        static_cast<std::uint8_t>(std::min(255, static_cast<int>(hairBase.blue) + 28)), 255
    };
    const ColorRGBA outfitBase = kOutfitPalette[static_cast<std::size_t>(std::clamp(appearance.outfitColor, 0, 5))];
    const ColorRGBA outfitShade{
        static_cast<std::uint8_t>(outfitBase.red * 3 / 4),
        static_cast<std::uint8_t>(outfitBase.green * 3 / 4),
        static_cast<std::uint8_t>(outfitBase.blue * 3 / 4), 255
    };
    const ColorRGBA pantsBase = kPantsPalette[static_cast<std::size_t>(std::clamp(appearance.pantsColor, 0, 4))];
    const ColorRGBA shoeColor{28, 30, 36, 255};
    const ColorRGBA eyeColor = kEyePalette[static_cast<std::size_t>(std::clamp(appearance.eyeColor, 0, 4))];

    auto plot = [&](const int localX, const int localY, const ColorRGBA col) {
        canvas.FillRect(RectInt{
            footCenterX + localX * safeScale,
            footCenterY + localY * safeScale,
            safeScale, safeScale
        }, col);
    };
    auto rect = [&](const int localX, const int localY, const int w, const int h, const ColorRGBA col) {
        canvas.FillRect(RectInt{
            footCenterX + localX * safeScale,
            footCenterY + localY * safeScale,
            w * safeScale, h * safeScale
        }, col);
    };

    // Soft ground shadow
    rect(-6, -1, 12, 2, ColorRGBA{15, 23, 42, 95});

    // Body width & shoulder silhouette by bodyShape and gender
    const int shape = std::clamp(appearance.bodyShape, 0, 2);
    const int gender = std::clamp(appearance.gender, 0, 2);
    const int torsoHalfW = (shape == 2) ? 6 : ((shape == 1 && gender == 0) ? 5 : 4);
    const int legOffset = (shape == 2) ? 3 : 2;

    // Legs & shoes (grounded at localY = 0; 12px tall = 0.55m at 22px/m)
    rect(-legOffset - 2, -12, 3, 10, pantsBase);
    rect(legOffset - 1, -12, 3, 10, pantsBase);
    rect(-legOffset - 2, -3, 3, 3, shoeColor);
    rect(legOffset - 1, -3, 3, 3, shoeColor);

    // Torso & outfit style (13px tall = 0.59m; 0=Camisa, 1=Hoodie, 2=Blazer, 3=Chaleco)
    const int torsoTopY = -25 + bobOffset;
    rect(-torsoHalfW, torsoTopY, torsoHalfW * 2, 13, outfitBase);
    rect(-torsoHalfW, torsoTopY + 10, torsoHalfW * 2, 3, outfitShade);
    if (gender == 1) {
        // Tapered waist detail for feminine silhouette
        plot(-torsoHalfW, torsoTopY + 6, ColorRGBA{0, 0, 0, 0});
        rect(-torsoHalfW + 1, torsoTopY + 11, (torsoHalfW - 1) * 2, 2, outfitShade);
    }
    if (appearance.outfitStyle == 0) {
        rect(-1, torsoTopY, 2, 3, ColorRGBA{248, 250, 252, 255}); // Shirt collar
    } else if (appearance.outfitStyle == 1) {
        rect(-torsoHalfW + 1, torsoTopY - 1, (torsoHalfW - 1) * 2, 2, outfitShade); // Hood rim
        rect(-2, torsoTopY + 7, 4, 4, outfitShade); // Hoodie pocket
    } else if (appearance.outfitStyle == 2) {
        rect(-1, torsoTopY, 2, 11, ColorRGBA{241, 245, 249, 255}); // Blazer inner shirt
        rect(-torsoHalfW, torsoTopY + 1, 2, 10, outfitShade); // Lapels
        rect(torsoHalfW - 2, torsoTopY + 1, 2, 10, outfitShade);
    } else {
        rect(-torsoHalfW, torsoTopY, 1, 11, skinBase); // Sleeveless vest arms
        rect(torsoHalfW - 1, torsoTopY, 1, 11, skinBase);
    }

    // Arms & hands
    if (appearance.outfitStyle != 3) {
        rect(-torsoHalfW - 2, torsoTopY + 1, 2, 9, outfitShade);
        rect(torsoHalfW, torsoTopY + 1, 2, 9, outfitShade);
    }
    rect(-torsoHalfW - 2, torsoTopY + 10, 2, 3, skinBase);
    rect(torsoHalfW, torsoTopY + 10, 2, 3, skinBase);

    // Head & face (total height ~37px = 1.68m at 22px/m)
    const int headTopY = -36 + bobOffset;
    rect(-4, headTopY + 1, 8, 10, skinBase);
    rect(-3, headTopY + 10, 6, 1, skinShade);
    plot(-2, headTopY + 6, eyeColor);
    plot(1, headTopY + 6, eyeColor);
    if (gender == 1) {
        plot(-3, headTopY + 7, ColorRGBA{244, 114, 140, 255}); // Subtle blush
        plot(2, headTopY + 7, ColorRGBA{244, 114, 140, 255});
    }

    // Hairstyles: 0=Corto, 1=Largo, 2=Rulos, 3=Cola, 4=Rapado
    const int hair = std::clamp(appearance.hairStyle, 0, 4);
    if (hair == 0) {
        rect(-4, headTopY, 8, 3, hairBase);
        rect(-5, headTopY + 1, 1, 4, hairBase);
        rect(4, headTopY + 1, 1, 4, hairBase);
        rect(-3, headTopY, 5, 1, hairHi);
    } else if (hair == 1) {
        rect(-5, headTopY, 10, 3, hairBase);
        rect(-5, headTopY + 2, 2, 9, hairBase);
        rect(3, headTopY + 2, 2, 9, hairBase);
        rect(-3, headTopY, 6, 1, hairHi);
    } else if (hair == 2) {
        rect(-5, headTopY - 1, 10, 4, hairBase);
        rect(-6, headTopY + 1, 2, 5, hairBase);
        rect(4, headTopY + 1, 2, 5, hairBase);
        plot(-2, headTopY - 1, hairHi);
        plot(2, headTopY, hairHi);
    } else if (hair == 3) {
        rect(-4, headTopY, 8, 3, hairBase);
        rect(-2, headTopY - 3, 4, 3, hairBase);
        rect(-1, headTopY - 3, 2, 1, hairHi);
    } else {
        rect(-4, headTopY + 1, 8, 1, hairBase); // Buzzed
    }

    if (safeScale >= 2) {
        // EN: Hi-Bit 1px sub-pixel shading, eye glints, belt, shoe soles, and crisp outline
        // ES: Detalles Hi-Bit de 1px: brillos en ojos, cinturón, suelas y contorno nítido
        const int uPx = safeScale / 2;
        auto hiRect = [&](const int localX, const int localY, const int w, const int h, const ColorRGBA col) {
            canvas.FillRect(RectInt{
                footCenterX + localX * uPx,
                footCenterY + localY * uPx,
                w * uPx, h * uPx
            }, col);
        };
        const ColorRGBA outlineCol{22, 24, 38, 220};
        const ColorRGBA beltCol{46, 32, 24, 255};
        const ColorRGBA buckleCol{226, 184, 72, 255};
        const ColorRGBA soleCol{68, 74, 90, 255};
        const ColorRGBA eyeGlint{255, 255, 255, 225};

        // Belt & buckle
        hiRect(-torsoHalfW * 2, torsoTopY * 2 + 23, torsoHalfW * 4, 2, beltCol);
        hiRect(-2, torsoTopY * 2 + 23, 4, 2, buckleCol);
        // Shoe soles
        hiRect((-legOffset - 2) * 2, -2, 6, 2, soleCol);
        hiRect((legOffset - 1) * 2, -2, 6, 2, soleCol);
        // Subtle nose & eye glints
        hiRect(-4, (headTopY + 6) * 2, 1, 1, eyeGlint);
        hiRect(2, (headTopY + 6) * 2, 1, 1, eyeGlint);
        hiRect(-1, (headTopY + 7) * 2 + 1, 2, 1, skinShade);
        // Crisp outer rim lines around torso & head
        hiRect(-torsoHalfW * 2 - 1, torsoTopY * 2 + 2, 1, 22, outlineCol);
        hiRect(torsoHalfW * 2, torsoTopY * 2 + 2, 1, 22, outlineCol);
        hiRect(-8, (headTopY + 1) * 2, 16, 1, outlineCol);
        hiRect(-9, (headTopY + 2) * 2, 1, 16, outlineCol);
        hiRect(8, (headTopY + 2) * 2, 1, 16, outlineCol);
    }
}

void DrawDialoguePortrait(PixelCanvas& canvas, const int centerX, const int bottomY,
                          const bool isPlayer, const CharacterAppearance& playerAppearance,
                          const int teamLeaderIndex, const DialogueSpeakerMood mood,
                          const bool isSpeaking, const float animationClockSeconds) {
    // EN: Hi-Bit Visual Novel bust portrait (4px pixel unit) with blinking, mouth motion, and mood
    // ES: Retrato busto Hi-Bit para novela visual (unidad de 4px) con parpadeo, boca animada y ánimo
    constexpr int kPx = 4;
    const int bobPx = isSpeaking ? static_cast<int>(std::sin(animationClockSeconds * 5.0F) * 1.5F) : 0;
    const int baseY = bottomY + bobPx;

    auto tone = [&](const ColorRGBA col) -> ColorRGBA {
        if (isSpeaking) {
            return col;
        }
        return ColorRGBA{
            static_cast<std::uint8_t>((col.red * 65) / 100),
            static_cast<std::uint8_t>((col.green * 65) / 100),
            static_cast<std::uint8_t>((col.blue * 65) / 100),
            col.alpha
        };
    };

    auto plot = [&](const int gridX, const int gridY, const ColorRGBA col) {
        canvas.FillRect(RectInt{centerX + gridX * kPx, baseY + gridY * kPx, kPx, kPx}, tone(col));
    };
    auto rect = [&](const int gridX, const int gridY, const int gridW, const int gridH, const ColorRGBA col) {
        canvas.FillRect(RectInt{centerX + gridX * kPx, baseY + gridY * kPx, gridW * kPx, gridH * kPx}, tone(col));
    };

    // EN: Select skin, hair, and outfit palette based on player appearance or Team Leader index
    // ES: Selecciona paleta de piel, cabello y atuendo según apariencia del jugador o índice del TL
    ColorRGBA skinBase{244, 200, 168, 255};
    ColorRGBA skinShade{214, 162, 128, 255};
    ColorRGBA hairBase{72, 46, 30, 255};
    ColorRGBA hairHi{104, 70, 48, 255};
    ColorRGBA jacketBase{37, 99, 235, 255};
    ColorRGBA jacketShade{28, 68, 172, 255};
    int hairStyle = 0;

    if (isPlayer) {
        static constexpr std::array<ColorRGBA, 5> kSkins = {{
            {252, 218, 192, 255}, {242, 194, 158, 255}, {214, 162, 122, 255},
            {168, 114, 78, 255},  {112, 72, 48, 255}
        }};
        static constexpr std::array<ColorRGBA, 6> kHairs = {{
            {32, 30, 36, 255}, {88, 52, 32, 255}, {214, 174, 88, 255},
            {176, 68, 42, 255}, {218, 224, 234, 255}, {56, 132, 214, 255}
        }};
        static constexpr std::array<ColorRGBA, 6> kOutfits = {{
            {37, 99, 235, 255}, {220, 56, 72, 255}, {34, 168, 88, 255},
            {132, 72, 214, 255}, {46, 54, 68, 255}, {234, 148, 42, 255}
        }};
        skinBase = kSkins[static_cast<std::size_t>(std::clamp(playerAppearance.skinTone, 0, 4))];
        skinShade = ColorRGBA{
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(skinBase.red) - 30)),
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(skinBase.green) - 32)),
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(skinBase.blue) - 32)),
            255};
        hairBase = kHairs[static_cast<std::size_t>(std::clamp(playerAppearance.hairColor, 0, 5))];
        hairHi = ColorRGBA{
            static_cast<std::uint8_t>(std::min(255, static_cast<int>(hairBase.red) + 28)),
            static_cast<std::uint8_t>(std::min(255, static_cast<int>(hairBase.green) + 28)),
            static_cast<std::uint8_t>(std::min(255, static_cast<int>(hairBase.blue) + 28)),
            255};
        jacketBase = kOutfits[static_cast<std::size_t>(std::clamp(playerAppearance.outfitColor, 0, 5))];
        jacketShade = ColorRGBA{
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(jacketBase.red) - 36)),
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(jacketBase.green) - 36)),
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(jacketBase.blue) - 36)),
            255};
        hairStyle = std::clamp(playerAppearance.hairStyle, 0, 4);
    } else {
        static constexpr std::array<ColorRGBA, 4> kTlJackets = {{
            {44, 62, 108, 255}, {122, 46, 66, 255}, {36, 98, 88, 255}, {84, 58, 128, 255}
        }};
        static constexpr std::array<ColorRGBA, 4> kTlHairs = {{
            {46, 32, 26, 255}, {148, 88, 46, 255}, {28, 32, 46, 255}, {182, 186, 198, 255}
        }};
        const std::size_t tlIdx = static_cast<std::size_t>(std::abs(teamLeaderIndex)) % 4;
        jacketBase = kTlJackets[tlIdx];
        jacketShade = ColorRGBA{
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(jacketBase.red) - 24)),
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(jacketBase.green) - 24)),
            static_cast<std::uint8_t>(std::max(0, static_cast<int>(jacketBase.blue) - 24)),
            255};
        hairBase = kTlHairs[tlIdx];
        hairHi = ColorRGBA{
            static_cast<std::uint8_t>(std::min(255, static_cast<int>(hairBase.red) + 28)),
            static_cast<std::uint8_t>(std::min(255, static_cast<int>(hairBase.green) + 28)),
            static_cast<std::uint8_t>(std::min(255, static_cast<int>(hairBase.blue) + 28)),
            255};
        hairStyle = (tlIdx % 2 == 0) ? 1 : 0;
    }

    // Shoulders & torso (y: -9 .. 0)
    rect(-8, -9, 16, 9, jacketBase);
    rect(-8, -9, 2, 9, jacketShade);
    rect(6, -9, 2, 9, jacketShade);
    rect(-2, -9, 4, 6, ColorRGBA{244, 246, 250, 255});
    rect(-1, -7, 2, 6, ColorRGBA{245, 158, 11, 255});
    rect(3, -6, 3, 4, ColorRGBA{250, 204, 21, 255});
    rect(3, -5, 3, 1, ColorRGBA{30, 41, 59, 255});

    // Neck & Head (y: -21 .. -9)
    rect(-2, -11, 4, 2, skinShade);
    rect(-5, -20, 10, 9, skinBase);
    rect(-5, -13, 10, 2, skinShade);
    rect(-6, -17, 1, 3, skinShade);
    rect(5, -17, 1, 3, skinShade);

    // Eyes with natural blink every ~4s
    const bool blinkNow = (std::fmod(animationClockSeconds, 4.1F) > 3.95F);
    const ColorRGBA eyeCol{24, 30, 44, 255};
    if (blinkNow) {
        rect(-3, -16, 2, 1, eyeCol);
        rect(1, -16, 2, 1, eyeCol);
    } else {
        rect(-3, -17, 2, 2, ColorRGBA{255, 255, 255, 255});
        rect(1, -17, 2, 2, ColorRGBA{255, 255, 255, 255});
        plot(-2, -16, eyeCol);
        plot(2, -16, eyeCol);
    }

    // Eyebrows based on mood
    const int browOffsetY = (mood == DialogueSpeakerMood::Serious || mood == DialogueSpeakerMood::Urgent) ? 0 : -1;
    rect(-3, -18 + browOffsetY, 2, 1, hairBase);
    rect(1, -18 + browOffsetY, 2, 1, hairBase);

    // Mouth animation when speaking
    const bool mouthOpen = isSpeaking && (static_cast<int>(animationClockSeconds * 9.0F) % 2 == 0);
    if (mouthOpen) {
        rect(-1, -13, 2, 1, ColorRGBA{148, 56, 64, 255});
    } else if (mood == DialogueSpeakerMood::Friendly || mood == DialogueSpeakerMood::Encouraging) {
        plot(-1, -13, ColorRGBA{168, 86, 78, 255});
        plot(0, -13, ColorRGBA{168, 86, 78, 255});
        plot(1, -13, ColorRGBA{168, 86, 78, 255});
    } else {
        rect(-1, -13, 2, 1, ColorRGBA{156, 92, 82, 255});
    }

    // Hair silhouette
    if (hairStyle == 1) {
        rect(-6, -22, 12, 3, hairBase);
        rect(-6, -20, 2, 10, hairBase);
        rect(4, -20, 2, 10, hairBase);
        rect(-4, -22, 7, 1, hairHi);
    } else {
        rect(-5, -22, 10, 3, hairBase);
        rect(-6, -20, 1, 4, hairBase);
        rect(5, -20, 1, 4, hairBase);
        rect(-3, -22, 6, 1, hairHi);
    }

    // Team Leader headset mic
    if (!isPlayer) {
        rect(5, -18, 1, 4, ColorRGBA{30, 41, 59, 255});
        rect(2, -14, 3, 1, ColorRGBA{56, 189, 248, 255});
    }
}

void DrawBuilderIcon12(PixelCanvas& canvas, const int originPosX, const int originPosY,
                       const BuilderToolbarIconKind iconKind, const ColorRGBA inkColor,
                       const bool drawHalo) {
    // EN: 12x12 pixel-art icon bitmaps ('#' = ink, 'A'/'B'/'C' = accent tones, '.' = transparent)
    // ES: Mapas de bits pixel-art 12x12 ('#' = tinta, 'A'/'B'/'C' = acentos, '.' = transparente)
    using IconBitmap12 = std::array<const char*, 12>;
    static constexpr std::array<IconBitmap12, 18> kIconBitmaps = {{
        // 0: MoveArrows (4-way directional arrows)
        {{
            ".....##.....",
            "....####....",
            "...#.##.#...",
            ".....##.....",
            ".#...##...#.",
            "############",
            "############",
            ".#...##...#.",
            ".....##.....",
            "...#.##.#...",
            "....####....",
            ".....##....."
        }},
        // 1: Eyedropper (diagonal pipette with droplet)
        {{
            "........###.",
            ".......#####",
            "......######",
            ".....######.",
            "....###.##..",
            "...###......",
            "..###.......",
            ".###........",
            ".##.........",
            "#...........",
            ".A..........",
            "............"
        }},
        // 2: RotateArrow (circular clockwise arrow)
        {{
            "....#####...",
            "..##....##..",
            ".#.......#..",
            "#........###",
            "#.......####",
            "#.........#.",
            "#...........",
            "#........#..",
            ".#.......#..",
            "..##....##..",
            "....#####...",
            "............"
        }},
        // 3: HammerDelete (Sims-style sledgehammer)
        {{
            "......###...",
            ".....#####..",
            "....#######.",
            "....######..",
            ".....####...",
            "....B.##....",
            "...BB.......",
            "..BB........",
            ".BB.........",
            "BB..........",
            "............",
            "............"
        }},
        // 4: ColorPalette (painter palette with pigment dots)
        {{
            "...######...",
            ".##......##.",
            "#..AA..BB..#",
            "#..AA..BB..#",
            "#..........#",
            "#..CC...###.",
            "#..CC..#...#",
            "#.......###.",
            ".##......##.",
            "...######...",
            "............",
            "............"
        }},
        // 5: UndoArrow (curved left arrow)
        {{
            "....#.......",
            "...##.......",
            "..######....",
            ".########...",
            "..##....##..",
            "...#.....##.",
            "..........#.",
            "..........#.",
            ".........##.",
            "......####..",
            "............",
            "............"
        }},
        // 6: RedoArrow (curved right arrow)
        {{
            ".......#....",
            ".......##...",
            "....######..",
            "...########.",
            "..##....##..",
            ".##.....#...",
            ".#..........",
            ".#..........",
            ".##.........",
            "..####......",
            "............",
            "............"
        }},
        // 7: CopySheets (two overlapping sheets)
        {{
            "######......",
            "#....#......",
            "#..######...",
            "#..#....#...",
            "#..#.##.#...",
            "####....#...",
            "...#.##.#...",
            "...#....#...",
            "...######...",
            "............",
            "............",
            "............"
        }},
        // 8: PasteBoard (clipboard with sheet)
        {{
            "...####.....",
            ".########...",
            ".#......#...",
            ".#.####.#...",
            ".#......#...",
            ".#.####.#...",
            ".#......#...",
            ".#.####.#...",
            ".#......#...",
            ".########...",
            "............",
            "............"
        }},
        // 9: DuplicatePlus (overlapping tiles + plus)
        {{
            "######......",
            "#....#......",
            "#..######...",
            "#..#..#.#...",
            "####.###....",
            "...#..#.#...",
            "...#....#...",
            "...######...",
            "............",
            "............",
            "............",
            "............"
        }},
        // 10: SaveDisk (classic 3.5" floppy disk)
        {{
            ".#########..",
            ".#..####.##.",
            ".#..####..#.",
            ".#..####..#.",
            ".#........#.",
            ".#.######.#.",
            ".#.#AAAA#.#.",
            ".#.#AAAA#.#.",
            ".#.######.#.",
            ".##########.",
            "............",
            "............"
        }},
        // 11: LoadFolder (open folder with up arrow)
        {{
            ".....##.....",
            "....####....",
            ".....##.....",
            ".####.......",
            "##########..",
            "#........#..",
            "#..####..#..",
            "#........#..",
            "#........#..",
            "##########..",
            "............",
            "............"
        }},
        // 12: SwitchPlace (left-right swap arrows)
        {{
            ".......#....",
            "......##....",
            "..#########.",
            "......##....",
            ".......#....",
            "....#.......",
            "...##.......",
            ".#########..",
            "...##.......",
            "....#.......",
            "............",
            "............"
        }},
        // 13: ResetCycle (circular reset arrow)
        {{
            "....#####...",
            "..##....##..",
            ".#........#.",
            "#.........#.",
            "#....###..#.",
            "#.....##.##.",
            ".#.....###..",
            "..##........",
            "....#####...",
            "............",
            "............",
            "............"
        }},
        // 14: CloseCross (crisp pixel X)
        {{
            ".#........#.",
            ".##......##.",
            "..##....##..",
            "...##..##...",
            "....####....",
            "....####....",
            "...##..##...",
            "..##....##..",
            ".##......##.",
            ".#........#.",
            "............",
            "............"
        }},
        // 15: BuildWall (brick wall trowel)
        {{
            "............",
            ".##########.",
            ".#..#..#..#.",
            ".##########.",
            ".##..#..#.#.",
            ".##########.",
            ".#..#..#..#.",
            ".##########.",
            "............",
            "............",
            "............",
            "............"
        }},
        // 16: PaintBrush (diagonal paint brush with color tip)
        {{
            "........###.",
            ".......####.",
            "......####..",
            ".....####...",
            "....#B#.....",
            "...#B#......",
            "..BBB.......",
            ".AAA........",
            "AAA.........",
            "AA..........",
            "............",
            "............"
        }},
        // 17: PanHand (open hand for dragging/panning view)
        {{
            "....##.##...",
            "..#.##.##.#.",
            "..#.##.##.#.",
            "..#.##.##.#.",
            "..#########.",
            "###.#######.",
            "###.#######.",
            ".##########.",
            "..########..",
            "...######...",
            "...######...",
            "............"
        }}
    }};

    const std::size_t iconIdx = static_cast<std::size_t>(iconKind);
    if (iconIdx >= kIconBitmaps.size()) {
        return;
    }

    constexpr ColorRGBA kAccentCyan{56, 189, 248, 255};
    constexpr ColorRGBA kAccentCoral{239, 68, 68, 255};
    constexpr ColorRGBA kAccentWood{168, 110, 64, 255};
    constexpr ColorRGBA kAccentGold{234, 179, 8, 255};

    const IconBitmap12& rows = kIconBitmaps[iconIdx];
    if (drawHalo) {
        constexpr ColorRGBA kHaloColor{255, 255, 255, 240};
        for (int rowY = 0; rowY < 12; ++rowY) {
            const char* rowChars = rows[static_cast<std::size_t>(rowY)];
            for (int colX = 0; colX < 12; ++colX) {
                if (rowChars[colX] == '.') {
                    continue;
                }
                for (int offY = -1; offY <= 1; ++offY) {
                    for (int offX = -1; offX <= 1; ++offX) {
                        if (offX != 0 || offY != 0) {
                            canvas.PutPixel(originPosX + colX + offX, originPosY + rowY + offY, kHaloColor);
                        }
                    }
                }
            }
        }
    }
    for (int rowY = 0; rowY < 12; ++rowY) {
        const char* rowChars = rows[static_cast<std::size_t>(rowY)];
        for (int colX = 0; colX < 12; ++colX) {
            const char glyph = rowChars[colX];
            if (glyph == '.') {
                continue;
            }
            ColorRGBA pixelColor = inkColor;
            if (glyph == 'A') {
                pixelColor = kAccentCyan;
            } else if (glyph == 'B') {
                pixelColor = (iconKind == BuilderToolbarIconKind::HammerDelete) ? kAccentWood : kAccentCoral;
            } else if (glyph == 'C') {
                pixelColor = kAccentGold;
            }
            canvas.PutPixel(originPosX + colX, originPosY + rowY, pixelColor);
        }
    }
}

void DrawMetallicBevelPanel(PixelCanvas& canvas, const RectInt panelRect,
                            const ColorRGBA interiorFill, const bool highlightCyanEdge) {
    if (panelRect.width < 8 || panelRect.height < 8) {
        return;
    }

    const int leftX = panelRect.posX;
    const int topY = panelRect.posY;
    const int rightX = panelRect.posX + panelRect.width - 1;
    const int bottomY = panelRect.posY + panelRect.height - 1;

    // EN: Fill translucent dark-navy interior inside the 3px 9-slice metallic frame
    // ES: Rellenar el interior azul marino translúcido dentro del marco metálico 9-slice de 3px
    canvas.FillRect(RectInt{leftX + 3, topY + 3, panelRect.width - 6, panelRect.height - 6}, interiorFill);

    constexpr ColorRGBA kOuterSteelInk{16, 24, 42, 255};
    const ColorRGBA topLeftHighlight = highlightCyanEdge
        ? ColorRGBA{142, 244, 255, 255}
        : ColorRGBA{214, 228, 248, 255};
    const ColorRGBA topLeftMid = highlightCyanEdge
        ? ColorRGBA{72, 212, 245, 255}
        : ColorRGBA{152, 174, 206, 255};
    const ColorRGBA bottomRightMid = highlightCyanEdge
        ? ColorRGBA{38, 134, 176, 255}
        : ColorRGBA{74, 94, 128, 255};
    const ColorRGBA bottomRightDeep = ColorRGBA{34, 46, 72, 255};
    const ColorRGBA innerGroove = highlightCyanEdge
        ? ColorRGBA{56, 216, 255, 210}
        : ColorRGBA{38, 54, 84, 235};

    // EN: 9-slice horizontal and vertical straight edges (corners kept fixed 3x3)
    // ES: Bordes rectos 9-slice horizontales y verticales (esquinas fijas de 3x3)
    canvas.DrawLine(leftX + 2, topY, rightX - 2, topY, kOuterSteelInk);
    canvas.DrawLine(leftX + 2, bottomY, rightX - 2, bottomY, kOuterSteelInk);
    canvas.DrawLine(leftX, topY + 2, leftX, bottomY - 2, kOuterSteelInk);
    canvas.DrawLine(rightX, topY + 2, rightX, bottomY - 2, kOuterSteelInk);

    canvas.DrawLine(leftX + 2, topY + 1, rightX - 2, topY + 1, topLeftHighlight);
    canvas.DrawLine(leftX + 1, topY + 2, leftX + 1, bottomY - 2, topLeftHighlight);
    canvas.DrawLine(leftX + 2, bottomY - 1, rightX - 2, bottomY - 1, bottomRightDeep);
    canvas.DrawLine(rightX - 1, topY + 2, rightX - 1, bottomY - 2, bottomRightDeep);

    canvas.DrawLine(leftX + 2, topY + 2, rightX - 3, topY + 2, topLeftMid);
    canvas.DrawLine(leftX + 2, topY + 2, leftX + 2, bottomY - 3, topLeftMid);
    canvas.DrawLine(leftX + 3, bottomY - 2, rightX - 2, bottomY - 2, bottomRightMid);
    canvas.DrawLine(rightX - 2, topY + 3, rightX - 2, bottomY - 2, bottomRightMid);

    canvas.DrawRect(RectInt{leftX + 3, topY + 3, panelRect.width - 6, panelRect.height - 6}, innerGroove);

    // EN: Fixed 3x3 pixel-art chamfered metallic corner rivets (never stretched)
    // ES: Esquinas biseladas fijas de 3x3 píxeles con remaches metálicos (sin deformación)
    canvas.PutPixel(leftX + 1, topY + 1, kOuterSteelInk);
    canvas.PutPixel(rightX - 1, topY + 1, kOuterSteelInk);
    canvas.PutPixel(leftX + 1, bottomY - 1, kOuterSteelInk);
    canvas.PutPixel(rightX - 1, bottomY - 1, kOuterSteelInk);

    canvas.PutPixel(leftX + 2, topY + 2, topLeftHighlight);
    canvas.PutPixel(rightX - 2, topY + 2, topLeftMid);
    canvas.PutPixel(leftX + 2, bottomY - 2, bottomRightMid);
    canvas.PutPixel(rightX - 2, bottomY - 2, bottomRightDeep);
}

void DrawMetallicBevelButton(PixelCanvas& canvas, const RectInt buttonRect,
                             const bool isHoverSelected, const bool isPressed) {
    if (buttonRect.width < 10 || buttonRect.height < 10) {
        return;
    }

    // EN: Subtle outer cyan-silver glow halo when button is hovered or keyboard-selected
    // ES: Halo sutil exterior cian-plateado cuando el botón está seleccionado o con hover
    if (isHoverSelected && !isPressed) {
        const RectInt glowRect{buttonRect.posX - 1, buttonRect.posY - 1,
                               buttonRect.width + 2, buttonRect.height + 2};
        canvas.DrawRect(glowRect, ColorRGBA{84, 232, 255, 185});
    }

    // EN: Draw 9-slice metallic silver bevel frame with transparent interior, then fill SNES blue glass
    // ES: Dibujar marco metálico plateado 9-slice y rellenar con azul SNES textura glass translúcida
    DrawMetallicBevelPanel(canvas, buttonRect, ColorRGBA{0, 0, 0, 0}, isHoverSelected);

    const int innerLeft = buttonRect.posX + 3;
    const int innerTop = buttonRect.posY + 3;
    const int innerRight = buttonRect.posX + buttonRect.width - 3;
    const int innerBottom = buttonRect.posY + buttonRect.height - 3;
    const int innerH = std::max(1, innerBottom - innerTop);
    const std::uint8_t glassAlpha = isPressed
        ? static_cast<std::uint8_t>(224)
        : (isHoverSelected ? static_cast<std::uint8_t>(208) : static_cast<std::uint8_t>(174));

    for (int posY = innerTop; posY < innerBottom; ++posY) {
        for (int posX = innerLeft; posX < innerRight; ++posX) {
            ColorRGBA glassTex = RendererUi::SampleSnesGlobePixel(
                posX, posY, innerLeft, innerTop, innerH, isHoverSelected && !isPressed);
            if (isPressed) {
                glassTex = RendererUi::AdjustSnesTone(glassTex, -0.18F);
            }
            glassTex.alpha = glassAlpha;
            canvas.PutPixel(posX, posY, glassTex);
        }
    }

    // EN: Crisp refractive glass specular highlight along the inner top/left edge
    // ES: Brillo especular refractario del cristal en el borde interior superior/izquierdo
    const std::uint8_t specAlpha = isPressed
        ? static_cast<std::uint8_t>(70)
        : (isHoverSelected ? static_cast<std::uint8_t>(185) : static_cast<std::uint8_t>(130));
    canvas.DrawLine(innerLeft, innerTop, innerRight - 1, innerTop, ColorRGBA{232, 248, 255, specAlpha});
    canvas.DrawLine(innerLeft, innerTop, innerLeft, innerBottom - 1, ColorRGBA{214, 242, 255, specAlpha});

    if (isPressed) {
        // EN: Invert top/left bevel highlight to dark steel when pressed down
        // ES: Invertir el brillo superior/izquierdo a acero oscuro cuando está presionado
        canvas.DrawLine(buttonRect.posX + 2, buttonRect.posY + 1,
                        buttonRect.posX + buttonRect.width - 3, buttonRect.posY + 1,
                        ColorRGBA{42, 58, 88, 255});
        canvas.DrawLine(buttonRect.posX + 1, buttonRect.posY + 2,
                        buttonRect.posX + 1, buttonRect.posY + buttonRect.height - 3,
                        ColorRGBA{42, 58, 88, 255});
    }
}

} // namespace PixelDesk::PixelSprites
