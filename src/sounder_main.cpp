#include "GameRendererUiHelpers.hpp"
#include "PixelCanvas.hpp"
#include "RuntimeLogger.hpp"
#include "SounderEngine.hpp"
#include "Types.hpp"
#include "WindowX11GL.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

using namespace PixelDesk;
using namespace PixelDesk::RendererUi;

enum class SounderActionKind : std::uint8_t {
    None = 0,
    TogglePlay,
    BpmDown,
    BpmUp,
    ToggleStepCount,
    ToggleStepPage,
    TriggerSfxDuck,
    SaveJson,
    LoadJson,
    NewBlankSong,
    OpenLoadModal,
    OpenTemplatesModal,
    CloseModal,
    LoadFileEntry,
    ApplyTemplateEntry,
    SelectChannel,
    ToggleMute,
    VolumeDown,
    VolumeUp,
    CycleWaveform,
    StepCellClick,
    PianoKeyClick,
    DrumPadClick,
    SelectEditPattern,
    ToggleSongPlayMode,
    ArrSlotCycle,
    ArrAddSlot,
    ArrRemoveSlot,
    SelectEditLayer,
    ToggleSecondaryEnabled
};

enum class SounderModalKind : std::uint8_t {
    None = 0,
    LoadFile,
    Templates
};

struct SounderHitBox {
    RectInt bounds{};
    SounderActionKind action{SounderActionKind::None};
    int paramA{0};
    int paramB{0};
};

[[nodiscard]] std::string_view SectionFullName(const int sectionIdx) noexcept {
    switch (sectionIdx) {
        case 0: return "INTRO";
        case 1: return "VERSO";
        case 2: return "CORO";
        case 3: return "BRIDGE";
        case 4: return "OUTRO";
        default: return "INTRO";
    }
}

[[nodiscard]] std::string_view SectionShortCode(const int sectionIdx) noexcept {
    switch (sectionIdx) {
        case 0: return "I";
        case 1: return "V";
        case 2: return "C";
        case 3: return "B";
        case 4: return "O";
        default: return "I";
    }
}

[[nodiscard]] std::string MidiNoteName(const int midiNote) {
    if (midiNote < 0) {
        return "--";
    }
    static constexpr std::array<const char*, 12> kNames = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    const int octave = (midiNote / 12) - 1;
    return std::string(kNames[static_cast<std::size_t>(midiNote % 12)]) + std::to_string(octave);
}

[[nodiscard]] std::string_view WaveformShortLabel(const SounderWaveform wave) noexcept {
    switch (wave) {
        case SounderWaveform::Square:         return "SQ";
        case SounderWaveform::Sawtooth:       return "SAW";
        case SounderWaveform::Sine:           return "SIN";
        case SounderWaveform::Triangle:       return "TRI";
        case SounderWaveform::Saxophone:      return "SAX";
        case SounderWaveform::AcousticGuitar: return "GTR";
        case SounderWaveform::ElectricGuitar: return "ELG";
    }
    return "SQ";
}

[[nodiscard]] std::string_view DrumShortLabel(const SounderDrumKind drum) noexcept {
    switch (drum) {
        case SounderDrumKind::Kick:  return "KICK";
        case SounderDrumKind::Snare: return "SNAR";
        case SounderDrumKind::HiHat: return "HAT";
        default:                     return "--";
    }
}

[[nodiscard]] SounderStepCell& ActiveLayerCellRef(SounderSongPattern& song, const int ch, const int st) {
    if (song.activeEditLayer == SounderLayerSlot::Base) {
        return song.baseLayer[static_cast<std::size_t>(ch)][static_cast<std::size_t>(st)];
    }
    if (song.activeEditLayer == SounderLayerSlot::Secondary) {
        return song.secondaryBank[static_cast<std::size_t>(song.activeEditPattern)][static_cast<std::size_t>(ch)][static_cast<std::size_t>(st)];
    }
    return song.patternBank[static_cast<std::size_t>(song.activeEditPattern)][static_cast<std::size_t>(ch)][static_cast<std::size_t>(st)];
}

[[nodiscard]] int MapCharToMidi(const char ch) noexcept {
    // Lower octave (C3..B3) on Z..M, Upper octave (C4..B4) on Q..U
    switch (ch) {
        case 'z': case 'Z': return 48;
        case 's': case 'S': return 49;
        case 'x': case 'X': return 50;
        case 'd': case 'D': return 51;
        case 'c': case 'C': return 52;
        case 'v': case 'V': return 53;
        case 'g': case 'G': return 54;
        case 'b': case 'B': return 55;
        case 'h': case 'H': return 56;
        case 'n': case 'N': return 57;
        case 'j': case 'J': return 58;
        case 'm': case 'M': return 59;
        case 'q': case 'Q': return 60;
        case '2':           return 61;
        case 'w': case 'W': return 62;
        case '3':           return 63;
        case 'e': case 'E': return 64;
        case 'r': case 'R': return 65;
        case '5':           return 66;
        case 't': case 'T': return 67;
        case '6':           return 68;
        case 'y': case 'Y': return 69;
        case '7':           return 70;
        case 'u': case 'U': return 71;
        default:            return -1;
    }
}

} // namespace

int main() {
    PixelDesk::RuntimeLogger::Initialize("assets/logs/sounder.log");

    MusicEngine musicEngine;
    const bool audioOk = musicEngine.InitializeAudio();
    SounderSongPattern song = CreateOmegaCityThemeSong();
    (void)LoadSongPatternFromJson("assets/audio/omega_city.json", song);
    musicEngine.LoadSong(song);

    WindowX11GL window("Sounder - 4.5-Channel Pixel Tracker", kCanvasWidth * 2, kCanvasHeight * 2);
    if (window.ShouldClose()) {
        return 1;
    }

    PixelCanvas canvas(kCanvasWidth, kCanvasHeight);
    std::vector<SounderHitBox> hitBoxes;
    hitBoxes.reserve(128);

    int activeChannel = 0;
    int selectedMidiNote = 69; // A4
    SounderDrumKind selectedDrum = SounderDrumKind::Kick;
    int stepPage = 0; // 0 = steps 0..15, 1 = steps 16..31
    int lastPressedMidi = -1;
    float keyFlashSeconds = 0.0F;
    std::string statusMessage = audioOk
        ? "Audio miniaudio listo (44.1kHz). Usa clic o teclado Z-M / Q-U."
        : "Aviso: dispositivo de audio no disponible.";
    std::string jsonPath = "assets/audio/omega_city.json";
    SounderModalKind activeModal = SounderModalKind::None;
    std::vector<std::string> availableAudioFiles;

    auto refreshAudioFilesList = [&]() {
        availableAudioFiles.clear();
        std::error_code fsErr;
        std::filesystem::create_directories("assets/audio", fsErr);
        for (const auto& entry : std::filesystem::directory_iterator("assets/audio", fsErr)) {
            if (entry.is_regular_file() && entry.path().extension() == ".json") {
                availableAudioFiles.push_back(entry.path().string());
            }
        }
        std::sort(availableAudioFiles.begin(), availableAudioFiles.end());
    };

    PointInt mousePos{0, 0};
    auto prevTime = std::chrono::steady_clock::now();

    while (!window.ShouldClose()) {
        const auto now = std::chrono::steady_clock::now();
        const float dt = std::min(0.05F, std::chrono::duration<float>(now - prevTime).count());
        prevTime = now;
        if (keyFlashSeconds > 0.0F) {
            keyFlashSeconds = std::max(0.0F, keyFlashSeconds - dt);
            if (keyFlashSeconds <= 0.0F) {
                lastPressedMidi = -1;
            }
        }

        const std::vector<InputEvent> events = window.PollEvents();
        for (const InputEvent& ev : events) {
            if (ev.kind == InputEvent::Kind::MouseMoved) {
                mousePos = ev.canvasPos;
            } else if (ev.kind == InputEvent::Kind::KeyPressed) {
                if (ev.keyCode == KeyCode::Space) {
                    musicEngine.SetPlaying(!musicEngine.IsPlaying());
                }
            } else if (ev.kind == InputEvent::Kind::TextInput) {
                const int midi = MapCharToMidi(ev.typedChar);
                if (midi >= 0) {
                    selectedMidiNote = midi;
                    lastPressedMidi = midi;
                    keyFlashSeconds = 0.18F;
                    const int playCh = (activeChannel == 3) ? 0 : activeChannel;
                    musicEngine.TriggerLiveNote(playCh, midi, 0.90F);
                }
            } else if (ev.kind == InputEvent::Kind::MouseRightClick) {
                for (const SounderHitBox& hb : hitBoxes) {
                    if (hb.action == SounderActionKind::StepCellClick &&
                        hb.bounds.Contains(ev.canvasPos.posX, ev.canvasPos.posY)) {
                        const int ch = hb.paramA;
                        const int st = hb.paramB;
                        ActiveLayerCellRef(song, ch, st) = SounderStepCell{};
                        musicEngine.LoadSong(song);
                        break;
                    }
                }
            } else if (ev.kind == InputEvent::Kind::MouseClick) {
                for (auto it = hitBoxes.rbegin(); it != hitBoxes.rend(); ++it) {
                    if (!it->bounds.Contains(ev.canvasPos.posX, ev.canvasPos.posY)) {
                        continue;
                    }
                    switch (it->action) {
                        case SounderActionKind::TogglePlay:
                            musicEngine.SetPlaying(!musicEngine.IsPlaying());
                            break;
                        case SounderActionKind::BpmDown:
                            song.tempoBpm = std::max(60.0F, song.tempoBpm - 5.0F);
                            musicEngine.LoadSong(song);
                            break;
                        case SounderActionKind::BpmUp:
                            song.tempoBpm = std::min(200.0F, song.tempoBpm + 5.0F);
                            musicEngine.LoadSong(song);
                            break;
                        case SounderActionKind::ToggleStepCount:
                            song.stepCount = (song.stepCount == 16) ? 32 : 16;
                            if (song.stepCount == 16) {
                                stepPage = 0;
                            }
                            musicEngine.LoadSong(song);
                            break;
                        case SounderActionKind::ToggleStepPage:
                            if (song.stepCount == 32) {
                                stepPage = 1 - stepPage;
                            }
                            break;
                        case SounderActionKind::TriggerSfxDuck:
                            musicEngine.triggerEventSFX(81, 0.28F, 0.75F);
                            statusMessage = "Canal 4.5 SFX disparado (Ducking en Canales 1 y 2)";
                            break;
                        case SounderActionKind::SaveJson:
                            std::filesystem::create_directories("assets/audio");
                            if (SaveSongPatternToJson(song, jsonPath)) {
                                statusMessage = "Guardado: " + jsonPath;
                            }
                            break;
                        case SounderActionKind::LoadJson:
                            if (LoadSongPatternFromJson(jsonPath, song)) {
                                musicEngine.LoadSong(song);
                                statusMessage = "Cargado: " + jsonPath;
                            } else {
                                statusMessage = "No existe " + jsonPath;
                            }
                            break;
                        case SounderActionKind::NewBlankSong:
                            musicEngine.SetPlaying(false);
                            song = CreateBlankSounderSong();
                            stepPage = 0;
                            jsonPath = "assets/audio/new_track.json";
                            musicEngine.LoadSong(song);
                            statusMessage = "Nuevo proyecto en blanco (" + jsonPath + ")";
                            break;
                        case SounderActionKind::OpenLoadModal:
                            refreshAudioFilesList();
                            activeModal = (activeModal == SounderModalKind::LoadFile)
                                ? SounderModalKind::None : SounderModalKind::LoadFile;
                            break;
                        case SounderActionKind::OpenTemplatesModal:
                            activeModal = (activeModal == SounderModalKind::Templates)
                                ? SounderModalKind::None : SounderModalKind::Templates;
                            break;
                        case SounderActionKind::CloseModal:
                            activeModal = SounderModalKind::None;
                            break;
                        case SounderActionKind::LoadFileEntry: {
                            const int fileIdx = it->paramA;
                            if (fileIdx >= 0 && static_cast<std::size_t>(fileIdx) < availableAudioFiles.size()) {
                                const std::string& chosenPath = availableAudioFiles[static_cast<std::size_t>(fileIdx)];
                                if (LoadSongPatternFromJson(chosenPath, song)) {
                                    jsonPath = chosenPath;
                                    stepPage = 0;
                                    musicEngine.LoadSong(song);
                                    statusMessage = "Cargado: " + chosenPath;
                                } else {
                                    statusMessage = "Error al cargar: " + chosenPath;
                                }
                            }
                            activeModal = SounderModalKind::None;
                            break;
                        }
                        case SounderActionKind::ApplyTemplateEntry: {
                            const int tplIdx = it->paramA;
                            if (tplIdx == 0) {
                                song = CreateOmegaCityThemeSong();
                                jsonPath = "assets/audio/omega_city.json";
                                statusMessage = "Template: Omega City (Noir Jazz)";
                            } else if (tplIdx == 1) {
                                song = CreateDefaultSounderSong();
                                jsonPath = "assets/audio/chiptune_retro.json";
                                statusMessage = "Template: Chiptune Retro (8-Bit)";
                            } else if (tplIdx == 2) {
                                song = CreateLofiTechTemplateSong();
                                jsonPath = "assets/audio/lofi_tech.json";
                                statusMessage = "Template: Lo-Fi Chill Tech";
                            } else {
                                song = CreateSynthwaveTemplateSong();
                                jsonPath = "assets/audio/synthwave_night.json";
                                statusMessage = "Template: Synthwave Night";
                            }
                            stepPage = 0;
                            musicEngine.LoadSong(song);
                            activeModal = SounderModalKind::None;
                            break;
                        }
                        case SounderActionKind::SelectChannel:
                            activeChannel = std::clamp(it->paramA, 0, 3);
                            break;
                        case SounderActionKind::ToggleMute: {
                            auto& cfg = song.channels[static_cast<std::size_t>(it->paramA)];
                            cfg.muted = !cfg.muted;
                            musicEngine.LoadSong(song);
                            break;
                        }
                        case SounderActionKind::VolumeDown: {
                            auto& cfg = song.channels[static_cast<std::size_t>(it->paramA)];
                            cfg.layerVolume = std::max(0.0F, cfg.layerVolume - 0.1F);
                            musicEngine.LoadSong(song);
                            break;
                        }
                        case SounderActionKind::VolumeUp: {
                            auto& cfg = song.channels[static_cast<std::size_t>(it->paramA)];
                            cfg.layerVolume = std::min(1.0F, cfg.layerVolume + 0.1F);
                            musicEngine.LoadSong(song);
                            break;
                        }
                        case SounderActionKind::CycleWaveform: {
                            auto& cfg = song.channels[static_cast<std::size_t>(it->paramA)];
                            cfg.waveform = static_cast<SounderWaveform>((static_cast<int>(cfg.waveform) + 1) % kSounderWaveformCount);
                            musicEngine.LoadSong(song);
                            break;
                        }
                        case SounderActionKind::StepCellClick: {
                            const int ch = it->paramA;
                            const int st = it->paramB;
                            activeChannel = ch;
                            auto& cell = ActiveLayerCellRef(song, ch, st);
                            if (ch == 3) {
                                cell.drumKind = (cell.drumKind == selectedDrum) ? SounderDrumKind::None : selectedDrum;
                                if (cell.drumKind != SounderDrumKind::None) {
                                    musicEngine.TriggerLiveDrum(cell.drumKind, 0.90F);
                                }
                            } else if (ch == 1) {
                                // Chords/Pad: toggle 4-note minor-7th chord on click
                                if (cell.midiNotes[0] == selectedMidiNote) {
                                    cell.midiNotes = {-1, -1, -1, -1};
                                } else {
                                    cell.midiNotes = {
                                        static_cast<std::int8_t>(selectedMidiNote),
                                        static_cast<std::int8_t>(selectedMidiNote + 3),
                                        static_cast<std::int8_t>(selectedMidiNote + 7),
                                        static_cast<std::int8_t>(selectedMidiNote + 10)
                                    };
                                    for (const std::int8_t chordNote : cell.midiNotes) {
                                        musicEngine.TriggerLiveNote(1, chordNote, 0.72F);
                                    }
                                }
                            } else {
                                // Lead / Bass: toggle selected note into up to 4 polyphonic slots
                                std::size_t foundSlot = SounderStepCell::kMaxStepPolyphony;
                                std::size_t emptySlot = SounderStepCell::kMaxStepPolyphony;
                                for (std::size_t vIdx = 0U; vIdx < SounderStepCell::kMaxStepPolyphony; ++vIdx) {
                                    if (cell.midiNotes[vIdx] == selectedMidiNote) {
                                        foundSlot = vIdx;
                                        break;
                                    }
                                    if (cell.midiNotes[vIdx] < 0 && emptySlot == SounderStepCell::kMaxStepPolyphony) {
                                        emptySlot = vIdx;
                                    }
                                }
                                if (foundSlot < SounderStepCell::kMaxStepPolyphony) {
                                    cell.midiNotes[foundSlot] = -1;
                                    for (std::size_t shiftIdx = foundSlot; shiftIdx + 1U < SounderStepCell::kMaxStepPolyphony; ++shiftIdx) {
                                        cell.midiNotes[shiftIdx] = cell.midiNotes[shiftIdx + 1U];
                                    }
                                    cell.midiNotes[SounderStepCell::kMaxStepPolyphony - 1U] = -1;
                                } else if (emptySlot < SounderStepCell::kMaxStepPolyphony) {
                                    cell.midiNotes[emptySlot] = static_cast<std::int8_t>(selectedMidiNote);
                                    musicEngine.TriggerLiveNote(ch, selectedMidiNote, 0.90F);
                                } else {
                                    cell.midiNotes = {static_cast<std::int8_t>(selectedMidiNote), -1, -1, -1};
                                    musicEngine.TriggerLiveNote(ch, selectedMidiNote, 0.90F);
                                }
                            }
                            musicEngine.LoadSong(song);
                            break;
                        }
                        case SounderActionKind::PianoKeyClick: {
                            selectedMidiNote = it->paramA;
                            lastPressedMidi = selectedMidiNote;
                            keyFlashSeconds = 0.18F;
                            const int playCh = (activeChannel == 3) ? 0 : activeChannel;
                            musicEngine.TriggerLiveNote(playCh, selectedMidiNote, 0.92F);
                            break;
                        }
                        case SounderActionKind::DrumPadClick: {
                            selectedDrum = static_cast<SounderDrumKind>(it->paramA);
                            activeChannel = 3;
                            musicEngine.TriggerLiveDrum(selectedDrum, 0.95F);
                            break;
                        }
                        case SounderActionKind::SelectEditPattern: {
                            song.activeEditPattern = std::clamp(it->paramA, 0, 4);
                            musicEngine.LoadSong(song);
                            statusMessage = std::string("Editando seccion: ") +
                                            std::string(SectionFullName(song.activeEditPattern));
                            break;
                        }
                        case SounderActionKind::ToggleSongPlayMode: {
                            song.playFullSongMode = !song.playFullSongMode;
                            musicEngine.LoadSong(song);
                            statusMessage = song.playFullSongMode
                                ? "Modo: Reproducir Cancion Completa"
                                : "Modo: Bucle de Seccion Actual";
                            break;
                        }
                        case SounderActionKind::ArrSlotCycle: {
                            const int slotIdx = it->paramA;
                            if (slotIdx >= 0 && slotIdx < song.songOrderLength) {
                                std::uint8_t& val = song.songOrder[static_cast<std::size_t>(slotIdx)];
                                val = static_cast<std::uint8_t>((val + 1U) % 5U);
                                musicEngine.LoadSong(song);
                            }
                            break;
                        }
                        case SounderActionKind::ArrAddSlot: {
                            if (song.songOrderLength < static_cast<int>(SounderSongPattern::kMaxSongOrderLength)) {
                                song.songOrder[static_cast<std::size_t>(song.songOrderLength)] =
                                    static_cast<std::uint8_t>(song.activeEditPattern);
                                ++song.songOrderLength;
                                musicEngine.LoadSong(song);
                            }
                            break;
                        }
                        case SounderActionKind::ArrRemoveSlot: {
                            if (song.songOrderLength > 1) {
                                --song.songOrderLength;
                                musicEngine.LoadSong(song);
                            }
                            break;
                        }
                        case SounderActionKind::SelectEditLayer: {
                            song.activeEditLayer = static_cast<SounderLayerSlot>(std::clamp(it->paramA, 0, 2));
                            musicEngine.LoadSong(song);
                            statusMessage = (song.activeEditLayer == SounderLayerSlot::Base)
                                ? "Capa BASE (compartida en todos los bucles)"
                                : ((song.activeEditLayer == SounderLayerSlot::Main)
                                    ? "Capa PRINCIPAL (por bloque A-D)"
                                    : "Capa SECUNDARIA (arreglos/rellenos por bloque)");
                            break;
                        }
                        case SounderActionKind::ToggleSecondaryEnabled: {
                            song.secondaryLayerEnabled = !song.secondaryLayerEnabled;
                            musicEngine.LoadSong(song);
                            statusMessage = song.secondaryLayerEnabled
                                ? "Pista Secundaria ACTIVADA"
                                : "Pista Secundaria SILENCIADA";
                            break;
                        }
                        case SounderActionKind::None:
                            break;
                    }
                    break;
                }
            }
        }

        // --- Render 2D Pixel-Art Sounder Studio ---
        hitBoxes.clear();
        canvas.Clear(ColorRGBA{14, 20, 40, 255});
        for (int gy = 0; gy < kCanvasHeight; gy += 16) {
            canvas.FillRect(RectInt{0, gy, kCanvasWidth, 1}, ColorRGBA{20, 30, 56, 255});
        }

        // 1. Top Transport & File/Template Bar
        const RectInt topBar{8, 4, kCanvasWidth - 16, 28};
        DrawSnesGlobePanel(canvas, topBar, false);
        DrawSnesShadowText(canvas, 14, 14, "SOUNDER", kSnesGlobeSpecular);

        auto drawTopBtn = [&](const int bx, const int bw, const std::string_view lbl,
                              const SounderActionKind act, const bool active, const ColorRGBA accent) {
            const RectInt r{bx, 8, bw, 20};
            const bool hov = r.Contains(mousePos.posX, mousePos.posY);
            if (active) {
                DrawSnesTintedPanel(canvas, r, accent, hov);
            } else {
                DrawSnesGlobePanel(canvas, r, hov);
            }
            const int tw = canvas.MeasureTextWidth(lbl, 1);
            DrawSnesShadowText(canvas, r.posX + (r.width - tw) / 2, r.posY + 6, lbl, ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(SounderHitBox{r, act, 0, 0});
        };

        const bool playing = musicEngine.IsPlaying();
        drawTopBtn(70, 44, playing ? "STOP" : "PLAY", SounderActionKind::TogglePlay, playing, ColorRGBA{34, 139, 86, 255});
        drawTopBtn(118, 16, "-", SounderActionKind::BpmDown, false, kSnesGlobeSlotFill);
        const std::string bpmText = std::to_string(static_cast<int>(song.tempoBpm));
        DrawSnesShadowText(canvas, 138, 14, bpmText, ColorRGBA{255, 255, 255, 255});
        drawTopBtn(162, 16, "+", SounderActionKind::BpmUp, false, kSnesGlobeSlotFill);

        drawTopBtn(182, 46, song.stepCount == 32 ? "32 ST" : "16 ST", SounderActionKind::ToggleStepCount,
                   song.stepCount == 32, ColorRGBA{56, 116, 200, 255});
        if (song.stepCount == 32) {
            drawTopBtn(230, 36, stepPage == 0 ? "PG 1" : "PG 2", SounderActionKind::ToggleStepPage,
                       stepPage == 1, ColorRGBA{128, 78, 196, 255});
        }

        // Channel 4.5 SFX + Ducking Meter
        drawTopBtn(270, 38, "SFX", SounderActionKind::TriggerSfxDuck,
                   musicEngine.GetCurrentDuckGain() < 0.96F, ColorRGBA{202, 138, 4, 255});
        const RectInt duckBar{311, 12, 26, 12};
        canvas.FillRoundedRect(duckBar, kSnesGlobeDeepShade);
        canvas.DrawRoundedRect(duckBar, kSnesGlobeOutline);
        const int duckFillW = std::max(2, static_cast<int>(22.0F * musicEngine.GetCurrentDuckGain()));
        canvas.FillRect(RectInt{duckBar.posX + 2, duckBar.posY + 2, duckFillW, 8}, ColorRGBA{56, 189, 248, 255});

        // File & Templates controls: NEW, SAVE, LOAD, TEMPLATES
        drawTopBtn(344, 48, "NUEVO", SounderActionKind::NewBlankSong, false, kSnesGlobeSlotFill);
        drawTopBtn(396, 62, "GUARDAR", SounderActionKind::SaveJson, false, kSnesGlobeSlotFill);
        drawTopBtn(462, 58, "CARGAR", SounderActionKind::OpenLoadModal,
                   activeModal == SounderModalKind::LoadFile, ColorRGBA{56, 116, 200, 255});
        drawTopBtn(524, 98, "TEMPLATES", SounderActionKind::OpenTemplatesModal,
                   activeModal == SounderModalKind::Templates, ColorRGBA{128, 78, 196, 255});

        // 1.5 Song Structure Bar (5 Panels: INTRO, VERSO, CORO, BRIDGE, OUTRO + Arrangement)
        const RectInt songBar{8, 35, kCanvasWidth - 16, 28};
        DrawSnesGlobePanel(canvas, songBar, false);
        static constexpr std::array<ColorRGBA, 5> kPatColors = {{
            {56, 189, 248, 255},  // INTRO
            {168, 85, 247, 255},  // VERSO
            {34, 197, 94, 255},   // CORO
            {249, 115, 22, 255},  // BRIDGE
            {244, 63, 94, 255}    // OUTRO
        }};
        static constexpr std::array<int, 5> kSecWidths = {40, 42, 36, 46, 40};
        int secX = 14;
        for (int pIdx = 0; pIdx < 5; ++pIdx) {
            const int sw = kSecWidths[static_cast<std::size_t>(pIdx)];
            const RectInt pBtn{secX, 40, sw, 18};
            const bool isSelP = (song.activeEditPattern == pIdx);
            if (isSelP) {
                DrawSnesTintedPanel(canvas, pBtn, kPatColors[static_cast<std::size_t>(pIdx)],
                                    pBtn.Contains(mousePos.posX, mousePos.posY));
            } else {
                DrawSnesGlobePanel(canvas, pBtn, pBtn.Contains(mousePos.posX, mousePos.posY));
            }
            const std::string_view pLbl = SectionFullName(pIdx);
            const int pLblW = canvas.MeasureTextWidth(pLbl, 1);
            DrawSnesShadowText(canvas, pBtn.posX + (pBtn.width - pLblW) / 2, pBtn.posY + 5,
                               pLbl, ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(SounderHitBox{pBtn, SounderActionKind::SelectEditPattern, pIdx, 0});
            secX += sw + 3;
        }

        const RectInt modeBtn{232, 40, 56, 18};
        const bool isSongMode = song.playFullSongMode;
        DrawSnesTintedPanel(canvas, modeBtn,
                            isSongMode ? ColorRGBA{34, 139, 86, 255} : ColorRGBA{51, 65, 85, 255},
                            modeBtn.Contains(mousePos.posX, mousePos.posY));
        const std::string_view modeLbl = isSongMode ? "SONG" : "LOOP";
        const int modeW = canvas.MeasureTextWidth(modeLbl, 1);
        DrawSnesShadowText(canvas, modeBtn.posX + (modeBtn.width - modeW) / 2, modeBtn.posY + 5,
                           modeLbl, ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(SounderHitBox{modeBtn, SounderActionKind::ToggleSongPlayMode, 0, 0});

        const int activeArrSlot = musicEngine.GetCurrentArrangementSlot();
        constexpr int kVisibleArrSlots = 14;
        for (int sIdx = 0; sIdx < kVisibleArrSlots; ++sIdx) {
            const RectInt sRect{294 + sIdx * 20, 40, 18, 18};
            if (sIdx < song.songOrderLength) {
                const int pVal = std::clamp(static_cast<int>(song.songOrder[static_cast<std::size_t>(sIdx)]), 0, 4);
                const bool isArrPlaying = playing && isSongMode && (activeArrSlot == sIdx);
                const ColorRGBA baseP = kPatColors[static_cast<std::size_t>(pVal)];
                canvas.FillRoundedRect(sRect, ColorRGBA{
                    static_cast<std::uint8_t>(baseP.red / 2),
                    static_cast<std::uint8_t>(baseP.green / 2),
                    static_cast<std::uint8_t>(baseP.blue / 2),
                    255
                });
                canvas.DrawRoundedRect(sRect, isArrPlaying ? ColorRGBA{250, 204, 21, 255} : baseP);
                const std::string_view sLbl = SectionShortCode(pVal);
                DrawSnesShadowText(canvas, sRect.posX + 6, sRect.posY + 5, sLbl, ColorRGBA{255, 255, 255, 255});
                hitBoxes.push_back(SounderHitBox{sRect, SounderActionKind::ArrSlotCycle, sIdx, 0});
            } else {
                canvas.FillRoundedRect(sRect, ColorRGBA{16, 22, 42, 255});
                canvas.DrawRoundedRect(sRect, ColorRGBA{42, 52, 78, 255});
            }
        }
        const RectInt remSlotBtn{584, 40, 18, 18};
        DrawSnesGlobePanel(canvas, remSlotBtn, remSlotBtn.Contains(mousePos.posX, mousePos.posY));
        DrawSnesShadowText(canvas, remSlotBtn.posX + 6, remSlotBtn.posY + 5, "-", ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(SounderHitBox{remSlotBtn, SounderActionKind::ArrRemoveSlot, 0, 0});

        const RectInt addSlotBtn{606, 40, 18, 18};
        DrawSnesGlobePanel(canvas, addSlotBtn, addSlotBtn.Contains(mousePos.posX, mousePos.posY));
        DrawSnesShadowText(canvas, addSlotBtn.posX + 6, addSlotBtn.posY + 5, "+", ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(SounderHitBox{addSlotBtn, SounderActionKind::ArrAddSlot, 0, 0});

        // 2. 4-Channel Mixer + 16-Step Matrix
        const RectInt matrixPanel{8, 66, kCanvasWidth - 16, 162};
        DrawSnesGlobePanel(canvas, matrixPanel, false);

        static constexpr std::array<const char*, 4> kChLabels = {
            "1:LEAD", "2:PAD", "3:BASS", "4:DRUM"
        };
        static constexpr std::array<ColorRGBA, 4> kChColors = {{
            {56, 189, 248, 255},
            {168, 85, 247, 255},
            {34, 197, 94, 255},
            {249, 115, 22, 255}
        }};

        const int currentPlayStep = musicEngine.GetCurrentStepIndex();
        const int stepOffset = stepPage * 16;

        for (int ch = 0; ch < 4; ++ch) {
            const int rowY = 72 + ch * 38;
            const auto& chCfg = song.channels[static_cast<std::size_t>(ch)];
            const bool isSelCh = (activeChannel == ch);

            // Channel Header Box
            const RectInt chBox{14, rowY, 128, 34};
            DrawSnesGlobePanel(canvas, chBox, isSelCh);
            DrawSnesShadowText(canvas, chBox.posX + 6, chBox.posY + 5, kChLabels[static_cast<std::size_t>(ch)],
                               kChColors[static_cast<std::size_t>(ch)]);
            hitBoxes.push_back(SounderHitBox{RectInt{chBox.posX, chBox.posY, 64, 18}, SounderActionKind::SelectChannel, ch, 0});

            // Mute + Wave + Vol
            const RectInt muteBtn{chBox.posX + 68, chBox.posY + 3, 24, 14};
            canvas.FillRoundedRect(muteBtn, chCfg.muted ? ColorRGBA{220, 38, 38, 255} : ColorRGBA{34, 139, 86, 255});
            canvas.DrawRoundedRect(muteBtn, kSnesGlobeOutline);
            DrawSnesShadowText(canvas, muteBtn.posX + 5, muteBtn.posY + 3, chCfg.muted ? "M" : "ON", ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(SounderHitBox{muteBtn, SounderActionKind::ToggleMute, ch, 0});

            if (ch < 3) {
                const RectInt waveBtn{chBox.posX + 95, chBox.posY + 3, 28, 14};
                canvas.FillRoundedRect(waveBtn, kSnesGlobeSlotFill);
                canvas.DrawRoundedRect(waveBtn, kSnesGlobeOutline);
                const std::string_view wLbl = WaveformShortLabel(chCfg.waveform);
                DrawSnesShadowText(canvas, waveBtn.posX + 4, waveBtn.posY + 3, wLbl, kSnesGlobeSpecular);
                hitBoxes.push_back(SounderHitBox{waveBtn, SounderActionKind::CycleWaveform, ch, 0});
            }

            const RectInt vDown{chBox.posX + 6, chBox.posY + 20, 16, 13};
            canvas.FillRoundedRect(vDown, kSnesGlobeSlotFill);
            canvas.DrawRoundedRect(vDown, kSnesGlobeOutline);
            DrawSnesShadowText(canvas, vDown.posX + 5, vDown.posY + 2, "-", ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(SounderHitBox{vDown, SounderActionKind::VolumeDown, ch, 0});

            const std::string volStr = std::to_string(static_cast<int>(chCfg.layerVolume * 100.0F + 0.5F)) + "%";
            DrawSnesShadowText(canvas, chBox.posX + 28, chBox.posY + 22, volStr, ColorRGBA{226, 232, 240, 255});

            const RectInt vUp{chBox.posX + 60, chBox.posY + 20, 16, 13};
            canvas.FillRoundedRect(vUp, kSnesGlobeSlotFill);
            canvas.DrawRoundedRect(vUp, kSnesGlobeOutline);
            DrawSnesShadowText(canvas, vUp.posX + 5, vUp.posY + 2, "+", ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(SounderHitBox{vUp, SounderActionKind::VolumeUp, ch, 0});

            // 16 visible step cells
            for (int col = 0; col < 16; ++col) {
                const int st = stepOffset + col;
                const RectInt cellRect{148 + col * 30, rowY, 28, 34};
                const auto& cell = ActiveLayerCellRef(song, ch, st);
                const auto& baseRef = song.baseLayer[static_cast<std::size_t>(ch)][static_cast<std::size_t>(st)];
                const bool hasData = (ch == 3) ? (cell.drumKind != SounderDrumKind::None) : (cell.midiNotes[0] >= 0);
                const bool hasBaseGhost = (song.activeEditLayer != SounderLayerSlot::Base) && !hasData &&
                                          ((ch == 3) ? (baseRef.drumKind != SounderDrumKind::None) : (baseRef.midiNotes[0] >= 0));
                const bool isPlayhead = playing && (currentPlayStep == st);

                ColorRGBA bg = ((col / 4) % 2 == 0) ? ColorRGBA{22, 32, 58, 255} : ColorRGBA{28, 40, 72, 255};
                if (hasData) {
                    bg = ColorRGBA{
                        static_cast<std::uint8_t>(kChColors[static_cast<std::size_t>(ch)].red / 2),
                        static_cast<std::uint8_t>(kChColors[static_cast<std::size_t>(ch)].green / 2),
                        static_cast<std::uint8_t>(kChColors[static_cast<std::size_t>(ch)].blue / 2),
                        255
                    };
                } else if (hasBaseGhost) {
                    bg = ColorRGBA{26, 46, 54, 255};
                }
                canvas.FillRoundedRect(cellRect, bg);
                canvas.DrawRoundedRect(cellRect, isPlayhead ? ColorRGBA{250, 204, 21, 255}
                                                            : (hasData ? kChColors[static_cast<std::size_t>(ch)]
                                                                       : (hasBaseGhost ? ColorRGBA{52, 110, 118, 255} : kSnesGlobeOutline)));

                const auto& displayCell = hasBaseGhost ? baseRef : cell;
                const std::string cellTxt = (ch == 3)
                    ? std::string(DrumShortLabel(displayCell.drumKind))
                    : MidiNoteName(displayCell.midiNotes[0]);
                DrawSnesShadowText(canvas, cellRect.posX + 3, cellRect.posY + 14, cellTxt,
                                   hasData ? ColorRGBA{255, 255, 255, 255}
                                           : (hasBaseGhost ? ColorRGBA{94, 164, 174, 255} : ColorRGBA{100, 116, 139, 255}));
                if (ch != 3) {
                    int voiceCount = 0;
                    for (const std::int8_t noteVal : displayCell.midiNotes) {
                        if (noteVal >= 0) {
                            ++voiceCount;
                        }
                    }
                    if (voiceCount > 1) {
                        DrawSnesShadowText(canvas, cellRect.posX + 3, cellRect.posY + 24,
                                           std::to_string(voiceCount) + "V",
                                           hasData ? ColorRGBA{250, 204, 21, 255} : ColorRGBA{94, 164, 174, 255});
                    }
                }
                hitBoxes.push_back(SounderHitBox{cellRect, SounderActionKind::StepCellClick, ch, st});
            }
        }

        // 3. 2-Octave Playable Pixel-Art Piano Keyboard (C3..B4) + Layer Switcher + Drum Pads
        const RectInt keysPanel{8, 230, kCanvasWidth - 16, 106};
        DrawSnesGlobePanel(canvas, keysPanel, false);
        DrawSnesShadowText(canvas, 18, 238,
                           "TECLADO (Z-M/Q-U) | NOTA: " + MidiNoteName(selectedMidiNote),
                           kSnesGlobeSpecular);

        // Layer Switcher: BASE | PRIN | SEC + [SEC ON/OFF]
        DrawSnesShadowText(canvas, 272, 238, "CAPA:", kSnesGlobeSpecular);
        static constexpr std::array<std::pair<const char*, ColorRGBA>, 3> kLayerBtns = {{
            {"BASE", ColorRGBA{20, 148, 136, 255}},
            {"PRIN", ColorRGBA{56, 116, 200, 255}},
            {"SEC",  ColorRGBA{128, 78, 196, 255}}
        }};
        for (int lIdx = 0; lIdx < 3; ++lIdx) {
            const RectInt lRect{310 + lIdx * 48, 234, 44, 15};
            const bool isActiveL = (static_cast<int>(song.activeEditLayer) == lIdx);
            DrawSnesTintedPanel(canvas, lRect,
                                isActiveL ? kLayerBtns[static_cast<std::size_t>(lIdx)].second : ColorRGBA{42, 52, 78, 255},
                                lRect.Contains(mousePos.posX, mousePos.posY));
            const int lw = canvas.MeasureTextWidth(kLayerBtns[static_cast<std::size_t>(lIdx)].first, 1);
            DrawSnesShadowText(canvas, lRect.posX + (lRect.width - lw) / 2, lRect.posY + 4,
                               kLayerBtns[static_cast<std::size_t>(lIdx)].first, ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(SounderHitBox{lRect, SounderActionKind::SelectEditLayer, lIdx, 0});
        }
        const RectInt secToggleRect{462, 234, 66, 15};
        DrawSnesTintedPanel(canvas, secToggleRect,
                            song.secondaryLayerEnabled ? ColorRGBA{34, 139, 86, 255} : ColorRGBA{127, 29, 29, 255},
                            secToggleRect.Contains(mousePos.posX, mousePos.posY));
        const std::string_view secLbl = song.secondaryLayerEnabled ? "SEC: ON" : "SEC: OFF";
        const int secW = canvas.MeasureTextWidth(secLbl, 1);
        DrawSnesShadowText(canvas, secToggleRect.posX + (secToggleRect.width - secW) / 2, secToggleRect.posY + 4,
                           secLbl, ColorRGBA{255, 255, 255, 255});
        hitBoxes.push_back(SounderHitBox{secToggleRect, SounderActionKind::ToggleSecondaryEnabled, 0, 0});

        // 14 White keys (C3..B4)
        static constexpr std::array<int, 14> kWhiteMidis = {
            48, 50, 52, 53, 55, 57, 59, 60, 62, 64, 65, 67, 69, 71
        };
        constexpr int kKeyStartX = 18;
        constexpr int kKeyY = 252;
        constexpr int kWhiteW = 32;
        constexpr int kWhiteH = 76;

        for (std::size_t wIdx = 0; wIdx < kWhiteMidis.size(); ++wIdx) {
            const int midi = kWhiteMidis[wIdx];
            const RectInt wRect{kKeyStartX + static_cast<int>(wIdx) * (kWhiteW + 2), kKeyY, kWhiteW, kWhiteH};
            const bool isActive = (selectedMidiNote == midi);
            const bool isFlashing = (lastPressedMidi == midi);
            const ColorRGBA wCol = isFlashing
                ? ColorRGBA{134, 239, 172, 255}
                : (isActive ? ColorRGBA{186, 230, 253, 255} : ColorRGBA{241, 245, 249, 255});
            canvas.FillRoundedRect(wRect, wCol);
            canvas.DrawRoundedRect(wRect, ColorRGBA{15, 23, 42, 255});
            const std::string kLbl = MidiNoteName(midi);
            canvas.DrawText(wRect.posX + 8, wRect.posY + kWhiteH - 14, kLbl, ColorRGBA{30, 41, 59, 255}, 1);
            hitBoxes.push_back(SounderHitBox{wRect, SounderActionKind::PianoKeyClick, midi, 0});
        }

        // 10 Black keys (C#3..A#4) drawn on top
        struct BlackKeySpec { int whiteLeftIdx; int midi; };
        static constexpr std::array<BlackKeySpec, 10> kBlackKeys = {{
            {0, 49}, {1, 51}, {3, 54}, {4, 56}, {5, 58},
            {7, 61}, {8, 63}, {10, 66}, {11, 68}, {12, 70}
        }};
        for (const auto& bk : kBlackKeys) {
            const int bx = kKeyStartX + bk.whiteLeftIdx * (kWhiteW + 2) + 22;
            const RectInt bRect{bx, kKeyY, 20, 46};
            const bool isActive = (selectedMidiNote == bk.midi);
            const bool isFlashing = (lastPressedMidi == bk.midi);
            const ColorRGBA bCol = isFlashing
                ? ColorRGBA{56, 189, 248, 255}
                : (isActive ? ColorRGBA{51, 65, 85, 255} : ColorRGBA{15, 23, 42, 255});
            canvas.FillRoundedRect(bRect, bCol);
            canvas.DrawRoundedRect(bRect, ColorRGBA{148, 163, 184, 255});
            hitBoxes.push_back(SounderHitBox{bRect, SounderActionKind::PianoKeyClick, bk.midi, 0});
        }

        // 3 Drum Pads on the right side of the keyboard panel
        static constexpr std::array<std::pair<SounderDrumKind, const char*>, 3> kDrumPads = {{
            {SounderDrumKind::Kick,  "KICK"},
            {SounderDrumKind::Snare, "SNARE"},
            {SounderDrumKind::HiHat, "HI-HAT"}
        }};
        for (std::size_t dIdx = 0; dIdx < kDrumPads.size(); ++dIdx) {
            const RectInt dRect{508, 252 + static_cast<int>(dIdx) * 26, 114, 22};
            const bool isSel = (selectedDrum == kDrumPads[dIdx].first);
            DrawSnesTintedPanel(canvas, dRect, isSel ? ColorRGBA{202, 138, 4, 255} : ColorRGBA{51, 65, 85, 255},
                                dRect.Contains(mousePos.posX, mousePos.posY));
            const int tw = canvas.MeasureTextWidth(kDrumPads[dIdx].second, 1);
            DrawSnesShadowText(canvas, dRect.posX + (dRect.width - tw) / 2, dRect.posY + 7,
                               kDrumPads[dIdx].second, ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(SounderHitBox{dRect, SounderActionKind::DrumPadClick,
                                             static_cast<int>(kDrumPads[dIdx].first), 0});
        }

        // Status bar at bottom
        DrawSnesShadowText(canvas, 14, kCanvasHeight - 16, statusMessage, ColorRGBA{148, 163, 184, 255});

        // 4. Optional File Loader / Templates Modal Overlay
        if (activeModal != SounderModalKind::None) {
            hitBoxes.clear();
            canvas.FillRect(RectInt{0, 0, kCanvasWidth, kCanvasHeight}, ColorRGBA{6, 10, 24, 175});
            const RectInt modalRect{130, 56, 380, 248};
            DrawSnesGlobePanel(canvas, modalRect, false);

            const std::string_view modalTitle = (activeModal == SounderModalKind::LoadFile)
                ? "CARGAR ARCHIVO (.JSON)"
                : "TEMPLATES DE CANCION";
            DrawSnesShadowText(canvas, modalRect.posX + 14, modalRect.posY + 12,
                               modalTitle, kSnesGlobeSpecular);

            const RectInt closeBtn{modalRect.posX + modalRect.width - 66, modalRect.posY + 8, 56, 18};
            DrawSnesTintedPanel(canvas, closeBtn, ColorRGBA{185, 56, 68, 255},
                                closeBtn.Contains(mousePos.posX, mousePos.posY));
            DrawSnesShadowText(canvas, closeBtn.posX + 10, closeBtn.posY + 5, "CERRAR", ColorRGBA{255, 255, 255, 255});
            hitBoxes.push_back(SounderHitBox{closeBtn, SounderActionKind::CloseModal, 0, 0});

            if (activeModal == SounderModalKind::LoadFile) {
                if (availableAudioFiles.empty()) {
                    DrawSnesShadowText(canvas, modalRect.posX + 20, modalRect.posY + 54,
                                       "No hay archivos .json en assets/audio/",
                                       ColorRGBA{203, 213, 225, 255});
                } else {
                    const std::size_t maxRows = std::min<std::size_t>(availableAudioFiles.size(), 7U);
                    for (std::size_t fIdx = 0U; fIdx < maxRows; ++fIdx) {
                        const RectInt rowBtn{modalRect.posX + 14, modalRect.posY + 38 + static_cast<int>(fIdx) * 28,
                                             modalRect.width - 28, 24};
                        DrawSnesGlobePanel(canvas, rowBtn, rowBtn.Contains(mousePos.posX, mousePos.posY));
                        DrawSnesShadowText(canvas, rowBtn.posX + 10, rowBtn.posY + 8,
                                           availableAudioFiles[fIdx], ColorRGBA{255, 255, 255, 255});
                        hitBoxes.push_back(SounderHitBox{rowBtn, SounderActionKind::LoadFileEntry,
                                                         static_cast<int>(fIdx), 0});
                    }
                }
            } else {
                static constexpr std::array<std::pair<const char*, const char*>, 4> kTemplates = {{
                    {"OMEGA CITY (NOIR JAZZ)", "66 BPM | Saxofon + Pad + Bajo + Escobillas"},
                    {"CHIPTUNE RETRO (8-BIT)", "118 BPM | Square + Sawtooth + Triangle"},
                    {"LO-FI CHILL TECH", "82 BPM | Guitarra Acustica + Sine Pad"},
                    {"SYNTHWAVE NIGHT", "108 BPM | Guitarra Electrica + Saw Bass"}
                }};
                for (std::size_t tIdx = 0U; tIdx < kTemplates.size(); ++tIdx) {
                    const RectInt rowBtn{modalRect.posX + 14, modalRect.posY + 38 + static_cast<int>(tIdx) * 48,
                                         modalRect.width - 28, 42};
                    DrawSnesGlobePanel(canvas, rowBtn, rowBtn.Contains(mousePos.posX, mousePos.posY));
                    DrawSnesShadowText(canvas, rowBtn.posX + 12, rowBtn.posY + 8,
                                       kTemplates[tIdx].first, ColorRGBA{250, 204, 21, 255});
                    DrawSnesShadowText(canvas, rowBtn.posX + 12, rowBtn.posY + 23,
                                       kTemplates[tIdx].second, ColorRGBA{203, 213, 225, 255});
                    hitBoxes.push_back(SounderHitBox{rowBtn, SounderActionKind::ApplyTemplateEntry,
                                                     static_cast<int>(tIdx), 0});
                }
            }
        }

        window.Present(canvas);
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }

    musicEngine.ShutdownAudio();
    return 0;
}
