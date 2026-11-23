#include "PixelSprites.hpp"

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
    const ColorRGBA eyeColor{22, 26, 38, 255};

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

    // Legs & shoes (grounded at localY = 0)
    rect(-legOffset - 2, -8, 3, 7, pantsBase);
    rect(legOffset - 1, -8, 3, 7, pantsBase);
    rect(-legOffset - 2, -2, 3, 2, shoeColor);
    rect(legOffset - 1, -2, 3, 2, shoeColor);

    // Torso & outfit style (0=Camisa, 1=Hoodie, 2=Blazer, 3=Chaleco)
    const int torsoTopY = -17 + bobOffset;
    rect(-torsoHalfW, torsoTopY, torsoHalfW * 2, 9, outfitBase);
    rect(-torsoHalfW, torsoTopY + 7, torsoHalfW * 2, 2, outfitShade);
    if (gender == 1) {
        // Tapered waist detail for feminine silhouette
        plot(-torsoHalfW, torsoTopY + 4, ColorRGBA{0, 0, 0, 0});
        rect(-torsoHalfW + 1, torsoTopY + 8, (torsoHalfW - 1) * 2, 1, outfitShade);
    }
    if (appearance.outfitStyle == 0) {
        rect(-1, torsoTopY, 2, 2, ColorRGBA{248, 250, 252, 255}); // Shirt collar
    } else if (appearance.outfitStyle == 1) {
        rect(-torsoHalfW + 1, torsoTopY - 1, (torsoHalfW - 1) * 2, 2, outfitShade); // Hood rim
        rect(-2, torsoTopY + 5, 4, 3, outfitShade); // Hoodie pocket
    } else if (appearance.outfitStyle == 2) {
        rect(-1, torsoTopY, 2, 8, ColorRGBA{241, 245, 249, 255}); // Blazer inner shirt
        rect(-torsoHalfW, torsoTopY + 1, 2, 7, outfitShade); // Lapels
        rect(torsoHalfW - 2, torsoTopY + 1, 2, 7, outfitShade);
    } else {
        rect(-torsoHalfW, torsoTopY, 1, 8, skinBase); // Sleeveless vest arms
        rect(torsoHalfW - 1, torsoTopY, 1, 8, skinBase);
    }

    // Arms & hands
    if (appearance.outfitStyle != 3) {
        rect(-torsoHalfW - 2, torsoTopY + 1, 2, 6, outfitShade);
        rect(torsoHalfW, torsoTopY + 1, 2, 6, outfitShade);
    }
    rect(-torsoHalfW - 2, torsoTopY + 7, 2, 2, skinBase);
    rect(torsoHalfW, torsoTopY + 7, 2, 2, skinBase);

    // Head & face
    const int headTopY = -26 + bobOffset;
    rect(-4, headTopY + 1, 8, 8, skinBase);
    rect(-3, headTopY + 8, 6, 1, skinShade);
    plot(-2, headTopY + 5, eyeColor);
    plot(1, headTopY + 5, eyeColor);
    if (gender == 1) {
        plot(-3, headTopY + 6, ColorRGBA{244, 114, 140, 255}); // Subtle blush
        plot(2, headTopY + 6, ColorRGBA{244, 114, 140, 255});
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
}

} // namespace PixelDesk::PixelSprites
