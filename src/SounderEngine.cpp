#include "SounderEngine.hpp"

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace PixelDesk {

namespace {

inline constexpr float kTwoPi = 6.283185307F;

// EN: Helper to extract a JSON string value after a key
// ES: Auxiliar para extraer un valor string JSON después de una clave
bool ExtractJsonString(const std::string& jsonText, const std::string_view key, std::string& outVal) {
    const std::string token = "\"" + std::string(key) + "\"";
    const std::size_t pos = jsonText.find(token);
    if (pos == std::string::npos) {
        return false;
    }
    const std::size_t colon = jsonText.find(':', pos + token.size());
    if (colon == std::string::npos) {
        return false;
    }
    const std::size_t q1 = jsonText.find('"', colon + 1);
    if (q1 == std::string::npos) {
        return false;
    }
    const std::size_t q2 = jsonText.find('"', q1 + 1);
    if (q2 == std::string::npos) {
        return false;
    }
    outVal = jsonText.substr(q1 + 1, q2 - q1 - 1);
    return true;
}

bool ExtractJsonNumber(const std::string& jsonText, const std::string_view key, float& outVal) {
    const std::string token = "\"" + std::string(key) + "\"";
    const std::size_t pos = jsonText.find(token);
    if (pos == std::string::npos) {
        return false;
    }
    const std::size_t colon = jsonText.find(':', pos + token.size());
    if (colon == std::string::npos) {
        return false;
    }
    try {
        outVal = std::stof(jsonText.substr(colon + 1));
        return true;
    } catch (...) {
        return false;
    }
}

void MiniaudioDataCallback(ma_device* device, void* outputPtr, const void* /*inputPtr*/, ma_uint32 frameCount) {
    if (device == nullptr || outputPtr == nullptr || device->pUserData == nullptr) {
        return;
    }
    auto* engine = static_cast<MusicEngine*>(device->pUserData);
    engine->RenderAudioFrames(static_cast<float*>(outputPtr), static_cast<std::uint32_t>(frameCount));
}

} // namespace

SounderSongPattern CreateDefaultSounderSong() {
    SounderSongPattern song{};
    song.songTitle = "SuperSupport_Theme";
    song.tempoBpm = 118.0F;
    song.stepCount = 16;
    song.scaleKind = SounderScaleKind::Minor;
    song.sfxLayerVolume = 0.90F;

    // Channel 1 (index 0): Lead (2-voice polyphony)
    song.channels[0].layerVolume = 0.78F;
    song.channels[0].waveform = SounderWaveform::Square;
    song.channels[0].envelope = SounderAdsrEnvelope{0.008F, 0.11F, 0.48F, 0.12F};

    // Channel 2 (index 1): Chords/Pad (3-voice polyphony + warm LPF)
    song.channels[1].layerVolume = 0.62F;
    song.channels[1].waveform = SounderWaveform::Sawtooth;
    song.channels[1].envelope = SounderAdsrEnvelope{0.030F, 0.20F, 0.60F, 0.24F};
    song.channels[1].lowPassCutoffNorm = 0.24F;

    // Channel 3 (index 2): Bass (monophonic filtered)
    song.channels[2].layerVolume = 0.85F;
    song.channels[2].waveform = SounderWaveform::Triangle;
    song.channels[2].envelope = SounderAdsrEnvelope{0.005F, 0.14F, 0.55F, 0.10F};
    song.channels[2].lowPassCutoffNorm = 0.30F;

    // Channel 4 (index 3): Drums/Noise
    song.channels[3].layerVolume = 0.82F;

    // BASE Layer (shared across all pattern blocks A/B/C/D): Chords + Bass + Core Drums
    song.baseLayer[1][0].midiNotes = {57, 60, 64, -1};  // Am
    song.baseLayer[1][4].midiNotes = {53, 57, 60, -1};  // F
    song.baseLayer[1][8].midiNotes = {48, 52, 55, -1};  // C
    song.baseLayer[1][12].midiNotes = {55, 59, 62, -1}; // G

    const std::array<int, 16> bassNotesBase = {45, -1, 45, -1, 41, -1, 41, -1, 36, -1, 36, -1, 43, -1, 43, -1};
    for (std::size_t step = 0; step < 16U; ++step) {
        if (bassNotesBase[step] >= 0) {
            song.baseLayer[2][step].midiNotes[0] = static_cast<std::int8_t>(bassNotesBase[step]);
        }
        if (step % 4U == 0U) {
            song.baseLayer[3][step].drumKind = SounderDrumKind::Kick;
        } else if (step % 4U == 2U && (step == 6U || step == 14U)) {
            song.baseLayer[3][step].drumKind = SounderDrumKind::Kick;
        }
        if (step == 4U || step == 12U) {
            song.baseLayer[3][step].drumKind = SounderDrumKind::Snare;
        } else if ((step % 2U) == 1U) {
            song.baseLayer[3][step].drumKind = SounderDrumKind::HiHat;
        }
    }

    // MAIN Track (Pista Principal) per block A/B/C/D:
    // Pattern A (0): Main A minor chiptune motif
    const std::array<int, 16> leadNotesA = {69, -1, 72, -1, 76, -1, 74, 72, 71, -1, 72, -1, 69, -1, 64, -1};
    for (std::size_t step = 0; step < 16U; ++step) {
        if (leadNotesA[step] >= 0) {
            song.patternBank[0][0][step].midiNotes[0] = static_cast<std::int8_t>(leadNotesA[step]);
        }
    }

    // Pattern B (1): Chorus lift (octave higher)
    const std::array<int, 16> leadNotesB = {76, -1, 79, 81, 84, -1, 83, 81, 79, -1, 76, -1, 74, 76, 72, -1};
    for (std::size_t step = 0; step < 16U; ++step) {
        if (leadNotesB[step] >= 0) {
            song.patternBank[1][0][step].midiNotes[0] = static_cast<std::int8_t>(leadNotesB[step]);
        }
    }

    // Pattern D (3): Turnaround main lead
    song.patternBank[3][0] = song.patternBank[0][0];

    // SECONDARY Track (Pista Secundaria): Harmony intervals & drum fills
    song.secondaryBank[0][0][4].midiNotes[0] = 72;
    song.secondaryBank[1][0][4].midiNotes[0] = 76;
    song.secondaryBank[1][0][12].midiNotes[0] = 71;
    song.secondaryBank[3][3][12].drumKind = SounderDrumKind::Snare;
    song.secondaryBank[3][3][13].drumKind = SounderDrumKind::Snare;
    song.secondaryBank[3][3][14].drumKind = SounderDrumKind::Snare;
    song.secondaryBank[3][3][15].drumKind = SounderDrumKind::HiHat;

    song.songOrder = {0, 0, 1, 1, 2, 0, 1, 3};
    song.songOrderLength = 8;
    song.activeEditLayer = SounderLayerSlot::Main;
    return song;
}

SounderSongPattern CreateOmegaCityThemeSong() {
    SounderSongPattern song{};
    song.songTitle = "Omega_City";
    song.tempoBpm = 66.0F;
    song.stepCount = 32;
    song.scaleKind = SounderScaleKind::Minor;
    song.sfxLayerVolume = 0.72F;
    song.playFullSongMode = true;
    song.secondaryLayerEnabled = true;

    // EN: Channel 0 — Distant rainy-night melancholic saxophone lead (slow bloom, long tail)
    // ES: Canal 0 — Saxofón melancólico de noche lluviosa (ataque lento y cola larga)
    song.channels[0].layerVolume = 0.54F;
    song.channels[0].waveform = SounderWaveform::Saxophone;
    song.channels[0].envelope = SounderAdsrEnvelope{0.085F, 0.30F, 0.50F, 0.72F};
    song.channels[0].lowPassCutoffNorm = 0.34F;

    // EN: Channel 1 — Deep shadowy ambient electric-piano pad (3-voice minor/maj7 voicings)
    // ES: Canal 1 — Pad ambiental profundo de piano eléctrico (acordes menores/maj7)
    song.channels[1].layerVolume = 0.50F;
    song.channels[1].waveform = SounderWaveform::Sine;
    song.channels[1].envelope = SounderAdsrEnvelope{0.140F, 0.40F, 0.74F, 0.90F};
    song.channels[1].lowPassCutoffNorm = 0.21F;

    // EN: Channel 2 — Deep mournful upright/sub-tech bassline
    // ES: Canal 2 — Bajo profundo y nostálgico estilo contrabajo / sub-tech
    song.channels[2].layerVolume = 0.66F;
    song.channels[2].waveform = SounderWaveform::Triangle;
    song.channels[2].envelope = SounderAdsrEnvelope{0.025F, 0.24F, 0.58F, 0.36F};
    song.channels[2].lowPassCutoffNorm = 0.14F;

    // EN: Channel 3 — Whisper-soft nocturnal brush kit (sparse, contemplative pulse)
    // ES: Canal 3 — Batería con escobillas casi susurrante (pulso contemplativo)
    song.channels[3].layerVolume = 0.28F;
    song.channels[3].waveform = SounderWaveform::Square;
    song.channels[3].envelope = SounderAdsrEnvelope{0.006F, 0.10F, 0.26F, 0.14F};

    // EN: Shared Base Layer: sparse rainy-night brush ride & soft heartbeat kick
    // ES: Capa Base compartida: ride suave espaciado y bombo sutil como latido nocturno
    static constexpr std::array<int, 12> kRideSteps = {
        0, 4, 7, 8, 12, 16, 20, 23, 24, 28, 30, 31
    };
    for (std::size_t idx = 0U; idx < kRideSteps.size(); ++idx) {
        const int step = kRideSteps[idx];
        song.baseLayer[3][static_cast<std::size_t>(step)].drumKind = SounderDrumKind::HiHat;
        song.baseLayer[3][static_cast<std::size_t>(step)].velocity = ((idx % 3U) == 0U) ? 0.26F : 0.15F;
    }
    for (const int kickStep : {0, 14, 16}) {
        song.baseLayer[3][static_cast<std::size_t>(kickStep)].drumKind = SounderDrumKind::Kick;
        song.baseLayer[3][static_cast<std::size_t>(kickStep)].velocity = 0.38F;
    }
    for (const int snareStep : {8, 24}) {
        song.baseLayer[3][static_cast<std::size_t>(snareStep)].drumKind = SounderDrumKind::Snare;
        song.baseLayer[3][static_cast<std::size_t>(snareStep)].velocity = 0.19F;
    }

    auto setChord = [&](const std::size_t bank, const std::size_t step,
                        const std::int8_t noteA, const std::int8_t noteB,
                        const std::int8_t noteC, const std::int8_t noteD = -1,
                        const float vel = 0.64F) {
        song.patternBank[bank][1][step].midiNotes = {{noteA, noteB, noteC, noteD}};
        song.patternBank[bank][1][step].velocity = vel;
    };
    auto setBass = [&](const std::size_t bank, const std::size_t step,
                       const std::int8_t midiNote, const float vel = 0.70F) {
        song.patternBank[bank][2][step].midiNotes[0] = midiNote;
        song.patternBank[bank][2][step].velocity = vel;
    };
    auto setLead = [&](const std::size_t bank, const std::size_t step,
                       const std::int8_t midiNote, const float vel = 0.66F) {
        song.patternBank[bank][0][step].midiNotes[0] = midiNote;
        song.patternBank[bank][0][step].velocity = vel;
    };
    auto setCounter = [&](const std::size_t bank, const std::size_t step,
                          const std::int8_t midiNote, const float vel = 0.36F) {
        song.secondaryBank[bank][0][step].midiNotes[0] = midiNote;
        song.secondaryBank[bank][0][step].velocity = vel;
    };

    // EN: Pattern A (0): Am(add9) -> Fmaj9/A (4-note polyphonic jazz voicings)
    // ES: Patrón A (0): Am(add9) -> Fmaj9/A (acordes jazz polifónicos de 4 voces)
    setChord(0U, 0U,  48, 52, 59, 64, 0.64F);  // Am9: C3, E3, B3, E4
    setChord(0U, 16U, 48, 53, 57, 64, 0.62F);  // Fmaj7: C3, F3, A3, E4

    setBass(0U, 0U,  45, 0.74F);  // A2
    setBass(0U, 12U, 40, 0.50F);  // E2
    setBass(0U, 16U, 45, 0.70F);  // A2 pedal
    setBass(0U, 26U, 43, 0.48F);  // G2 passing

    setLead(0U, 2U,  64, 0.62F);  // E4
    setLead(0U, 6U,  65, 0.66F);  // F4 (aching minor-6th sigh)
    setLead(0U, 12U, 64, 0.60F);  // E4
    setLead(0U, 19U, 60, 0.64F);  // C4
    setLead(0U, 25U, 59, 0.58F);  // B3
    setCounter(0U, 14U, 76, 0.34F); // E5 distant raindrop
    setCounter(0U, 28U, 72, 0.32F); // C5 distant raindrop

    // EN: Pattern B (1): Dm9 -> Bm7b5 -> E7b9 (deep longing & descending noir sigh)
    // ES: Patrón B (1): Dm9 -> Bm7b5 -> E7b9 (anhelo profundo y descenso noir)
    setChord(1U, 0U,  50, 53, 60, 64, 0.64F);  // Dm9: D3, F3, C4, E4
    setChord(1U, 16U, 47, 53, 57, 62, 0.60F);  // Bm7b5: B2, F3, A3, D4
    setChord(1U, 24U, 52, 56, 60, 62, 0.58F);  // E7b9: E3, G#3, C4, D4

    setBass(1U, 0U,  38, 0.74F);  // D2
    setBass(1U, 10U, 45, 0.52F);  // A2
    setBass(1U, 16U, 47, 0.68F);  // B2
    setBass(1U, 24U, 40, 0.72F);  // E2

    setLead(1U, 2U,  69, 0.64F);  // A4
    setLead(1U, 8U,  65, 0.62F);  // F4
    setLead(1U, 14U, 64, 0.56F);  // E4
    setLead(1U, 18U, 62, 0.64F);  // D4
    setLead(1U, 26U, 60, 0.58F);  // C4
    setCounter(1U, 12U, 77, 0.32F); // F5
    setCounter(1U, 30U, 71, 0.30F); // B4

    // EN: Pattern C (2): Fmaj7 -> Em7 -> Dm7 (falling rain-soaked chordal descent)
    // ES: Patrón C (2): Fmaj7 -> Em7 -> Dm7 (descenso melancólico bajo la lluvia)
    setChord(2U, 0U,  53, 57, 60, 64, 0.62F);  // Fmaj7: F3, A3, C4, E4
    setChord(2U, 12U, 52, 55, 59, 62, 0.58F);  // Em7: E3, G3, B3, D4
    setChord(2U, 22U, 50, 53, 57, 60, 0.60F);  // Dm7: D3, F3, A3, C4

    setBass(2U, 0U,  41, 0.74F);  // F2
    setBass(2U, 12U, 40, 0.68F);  // E2
    setBass(2U, 22U, 38, 0.72F);  // D2

    setLead(2U, 3U,  72, 0.64F);  // C5
    setLead(2U, 9U,  71, 0.60F);  // B4
    setLead(2U, 15U, 67, 0.62F);  // G4
    setLead(2U, 24U, 65, 0.60F);  // F4
    setLead(2U, 29U, 64, 0.54F);  // E4
    setCounter(2U, 7U,  76, 0.34F); // E5
    setCounter(2U, 26U, 74, 0.30F); // D5

    // EN: Pattern D (3): Bbmaj7 -> E7b9 -> Am9 (bittersweet Phrygian-noir resolution)
    // ES: Patrón D (3): Bbmaj7 -> E7b9 -> Am9 (resolución agridulce frigia-noir)
    setChord(3U, 0U,  50, 53, 57, 65, 0.62F);  // Bbmaj7: D3, F3, A3, F4
    setChord(3U, 10U, 52, 56, 60, 62, 0.58F);  // E7b9: E3, G#3, C4, D4
    setChord(3U, 18U, 48, 52, 59, 64, 0.64F);  // Am9: C3, E3, B3, E4

    setBass(3U, 0U,  46, 0.72F);  // Bb2
    setBass(3U, 10U, 40, 0.70F);  // E2
    setBass(3U, 18U, 45, 0.76F);  // A2

    setLead(3U, 2U,  65, 0.62F);  // F4
    setLead(3U, 11U, 64, 0.60F);  // E4
    setLead(3U, 20U, 60, 0.64F);  // C4
    setLead(3U, 26U, 59, 0.56F);  // B3
    setCounter(3U, 22U, 76, 0.34F); // E5
    setCounter(3U, 30U, 72, 0.30F); // C5

    // EN: Section 4 (Outro): Fmaj7 -> E7alt -> Am9 (fading nocturnal closure)
    // ES: Sección 4 (Outro): Fmaj7 -> E7alt -> Am9 (cierre nocturno suave)
    setChord(4U, 0U,  53, 57, 60, 64, 0.58F);  // Fmaj7
    setChord(4U, 12U, 52, 56, 60, 62, 0.54F);  // E7b9
    setChord(4U, 20U, 48, 52, 59, 64, 0.60F);  // Am9

    setBass(4U, 0U,  41, 0.66F);  // F2
    setBass(4U, 12U, 40, 0.64F);  // E2
    setBass(4U, 20U, 45, 0.70F);  // A2

    setLead(4U, 2U,  64, 0.58F);  // E4
    setLead(4U, 14U, 62, 0.54F);  // D4
    setLead(4U, 22U, 60, 0.58F);  // C4
    setCounter(4U, 26U, 69, 0.34F); // A4

    song.songOrder = {0, 1, 1, 2, 2, 3, 2, 4};
    song.songOrderLength = 8;
    song.activeEditLayer = SounderLayerSlot::Main;
    return song;
}

SounderSongPattern CreateBlankSounderSong() {
    SounderSongPattern song{};
    song.songTitle = "New_Track";
    song.tempoBpm = 100.0F;
    song.stepCount = 16;
    song.scaleKind = SounderScaleKind::Minor;
    song.sfxLayerVolume = 0.85F;
    song.playFullSongMode = false;
    song.secondaryLayerEnabled = true;

    song.channels[0].layerVolume = 0.76F;
    song.channels[0].waveform = SounderWaveform::Saxophone;
    song.channels[0].envelope = SounderAdsrEnvelope{0.020F, 0.16F, 0.54F, 0.24F};

    song.channels[1].layerVolume = 0.62F;
    song.channels[1].waveform = SounderWaveform::ElectricGuitar;
    song.channels[1].envelope = SounderAdsrEnvelope{0.025F, 0.20F, 0.60F, 0.32F};
    song.channels[1].lowPassCutoffNorm = 0.32F;

    song.channels[2].layerVolume = 0.80F;
    song.channels[2].waveform = SounderWaveform::Triangle;
    song.channels[2].envelope = SounderAdsrEnvelope{0.010F, 0.16F, 0.55F, 0.18F};
    song.channels[2].lowPassCutoffNorm = 0.24F;

    song.channels[3].layerVolume = 0.70F;
    song.channels[3].waveform = SounderWaveform::Square;
    song.channels[3].envelope = SounderAdsrEnvelope{0.004F, 0.08F, 0.35F, 0.10F};

    song.songOrder = {0, 1, 2, 1, 3, 2, 4, 0};
    song.songOrderLength = 7;
    song.activeEditLayer = SounderLayerSlot::Main;
    return song;
}

SounderSongPattern CreateLofiTechTemplateSong() {
    SounderSongPattern song = CreateBlankSounderSong();
    song.songTitle = "Lofi_Tech_Template";
    song.tempoBpm = 82.0F;
    song.stepCount = 16;
    song.playFullSongMode = true;
    song.channels[0].waveform = SounderWaveform::AcousticGuitar;
    song.channels[1].waveform = SounderWaveform::Sine;
    song.channels[1].lowPassCutoffNorm = 0.24F;
    song.channels[2].waveform = SounderWaveform::Triangle;
    song.channels[3].layerVolume = 0.52F;

    // Gentle lo-fi beat in Base Layer
    for (int st = 0; st < 16; st += 2) {
        song.baseLayer[3][static_cast<std::size_t>(st)].drumKind = SounderDrumKind::HiHat;
        song.baseLayer[3][static_cast<std::size_t>(st)].velocity = ((st % 4) == 0) ? 0.36F : 0.20F;
    }
    for (const int kSt : {0, 7, 10}) {
        song.baseLayer[3][static_cast<std::size_t>(kSt)].drumKind = SounderDrumKind::Kick;
        song.baseLayer[3][static_cast<std::size_t>(kSt)].velocity = 0.62F;
    }
    for (const int sSt : {4, 12}) {
        song.baseLayer[3][static_cast<std::size_t>(sSt)].drumKind = SounderDrumKind::Snare;
        song.baseLayer[3][static_cast<std::size_t>(sSt)].velocity = 0.42F;
    }

    // Intro (0) & Verso (1) & Coro (2) & Bridge (3) & Outro (4)
    song.patternBank[0][1][0].midiNotes = {53, 57, 60, 64};  // Fmaj7
    song.patternBank[0][2][0].midiNotes[0] = 41;
    song.patternBank[1][1][0].midiNotes = {50, 53, 57, 60};  // Dm7
    song.patternBank[1][1][8].midiNotes = {55, 59, 62, 65};  // G7
    song.patternBank[1][2][0].midiNotes[0] = 38;
    song.patternBank[1][2][8].midiNotes[0] = 43;
    song.patternBank[1][0][2].midiNotes[0] = 69;
    song.patternBank[1][0][6].midiNotes[0] = 65;
    song.patternBank[1][0][10].midiNotes[0] = 64;
    song.patternBank[2][1][0].midiNotes = {48, 52, 55, 59};  // Cmaj7
    song.patternBank[2][1][8].midiNotes = {45, 48, 52, 55};  // Am7
    song.patternBank[2][2][0].midiNotes[0] = 48;
    song.patternBank[2][2][8].midiNotes[0] = 45;
    song.patternBank[2][0][0].midiNotes[0] = 72;
    song.patternBank[2][0][4].midiNotes[0] = 71;
    song.patternBank[2][0][8].midiNotes[0] = 69;
    song.patternBank[3][1][0].midiNotes = {52, 56, 59, 62};  // E7
    song.patternBank[3][2][0].midiNotes[0] = 40;
    song.patternBank[4][1][0].midiNotes = {45, 52, 55, 60};  // Am7
    song.patternBank[4][2][0].midiNotes[0] = 45;

    song.songOrder = {0, 1, 1, 2, 2, 3, 2, 4};
    song.songOrderLength = 8;
    return song;
}

SounderSongPattern CreateSynthwaveTemplateSong() {
    SounderSongPattern song = CreateBlankSounderSong();
    song.songTitle = "Synthwave_Night";
    song.tempoBpm = 108.0F;
    song.stepCount = 16;
    song.playFullSongMode = true;
    song.channels[0].waveform = SounderWaveform::ElectricGuitar;
    song.channels[1].waveform = SounderWaveform::Sawtooth;
    song.channels[1].lowPassCutoffNorm = 0.28F;
    song.channels[2].waveform = SounderWaveform::Sawtooth;
    song.channels[2].lowPassCutoffNorm = 0.22F;

    for (int st = 0; st < 16; ++st) {
        if ((st % 4) == 0) {
            song.baseLayer[3][static_cast<std::size_t>(st)].drumKind = SounderDrumKind::Kick;
            song.baseLayer[3][static_cast<std::size_t>(st)].velocity = 0.80F;
        } else if ((st % 4) == 2) {
            song.baseLayer[3][static_cast<std::size_t>(st)].drumKind = SounderDrumKind::HiHat;
            song.baseLayer[3][static_cast<std::size_t>(st)].velocity = 0.45F;
        }
        if (st == 4 || st == 12) {
            song.baseLayer[3][static_cast<std::size_t>(st)].drumKind = SounderDrumKind::Snare;
            song.baseLayer[3][static_cast<std::size_t>(st)].velocity = 0.72F;
        }
    }
    // Driving 8th bassline + retro pads across Intro..Outro
    for (int st = 0; st < 16; st += 2) {
        song.patternBank[0][2][static_cast<std::size_t>(st)].midiNotes[0] = 45;
        song.patternBank[1][2][static_cast<std::size_t>(st)].midiNotes[0] = (st < 8) ? 45 : 41;
        song.patternBank[2][2][static_cast<std::size_t>(st)].midiNotes[0] = (st < 8) ? 48 : 43;
        song.patternBank[3][2][static_cast<std::size_t>(st)].midiNotes[0] = (st < 8) ? 38 : 40;
        song.patternBank[4][2][static_cast<std::size_t>(st)].midiNotes[0] = 45;
    }
    song.patternBank[0][1][0].midiNotes = {57, 60, 64, -1};
    song.patternBank[1][1][0].midiNotes = {57, 60, 64, -1};
    song.patternBank[1][1][8].midiNotes = {53, 57, 60, -1};
    song.patternBank[2][1][0].midiNotes = {60, 64, 67, -1};
    song.patternBank[2][1][8].midiNotes = {55, 59, 62, -1};
    song.patternBank[3][1][0].midiNotes = {50, 53, 57, -1};
    song.patternBank[3][1][8].midiNotes = {52, 56, 59, -1};
    song.patternBank[4][1][0].midiNotes = {57, 60, 64, -1};
    song.patternBank[2][0][0].midiNotes[0] = 72;
    song.patternBank[2][0][4].midiNotes[0] = 76;
    song.patternBank[2][0][8].midiNotes[0] = 79;
    song.patternBank[2][0][12].midiNotes[0] = 76;

    song.songOrder = {0, 1, 1, 2, 2, 3, 2, 4};
    song.songOrderLength = 8;
    return song;
}

bool SaveSongPatternToJson(const SounderSongPattern& songPattern, const std::string_view filePath) {
    std::ofstream out(std::string(filePath), std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    out << "{\n";
    out << "  \"songTitle\": \"" << songPattern.songTitle << "\",\n";
    out << "  \"tempoBpm\": " << songPattern.tempoBpm << ",\n";
    out << "  \"stepCount\": " << songPattern.stepCount << ",\n";
    out << "  \"scaleKind\": " << static_cast<int>(songPattern.scaleKind) << ",\n";
    out << "  \"sfxLayerVolume\": " << songPattern.sfxLayerVolume << ",\n";
    out << "  \"channels\": [\n";
    for (std::size_t ch = 0; ch < 4U; ++ch) {
        const auto& cfg = songPattern.channels[ch];
        out << "    {\"vol\": " << cfg.layerVolume
            << ", \"muted\": " << (cfg.muted ? 1 : 0)
            << ", \"wave\": " << static_cast<int>(cfg.waveform)
            << ", \"lpf\": " << cfg.lowPassCutoffNorm
            << ", \"a\": " << cfg.envelope.attackSeconds
            << ", \"d\": " << cfg.envelope.decaySeconds
            << ", \"s\": " << cfg.envelope.sustainLevel
            << ", \"r\": " << cfg.envelope.releaseSeconds << "}";
        out << (ch + 1U < 4U ? ",\n" : "\n");
    }
    out << "  ],\n";
    out << "  \"secondaryLayerEnabled\": " << (songPattern.secondaryLayerEnabled ? 1 : 0) << ",\n";
    out << "  \"songOrderLength\": " << songPattern.songOrderLength << ",\n";
    out << "  \"songOrder\": [";
    for (std::size_t i = 0; i < SounderSongPattern::kMaxSongOrderLength; ++i) {
        out << static_cast<int>(songPattern.songOrder[i]);
        if (i + 1U < SounderSongPattern::kMaxSongOrderLength) {
            out << ",";
        }
    }
    out << "],\n";
    out << "  \"steps\": [\n";
    for (std::size_t pat = 0; pat < SounderSongPattern::kPatternBankCount; ++pat) {
        for (std::size_t ch = 0; ch < 4U; ++ch) {
            out << "    [";
            for (std::size_t st = 0; st < 32U; ++st) {
                const auto& cell = songPattern.patternBank[pat][ch][st];
                out << "[" << static_cast<int>(cell.midiNotes[0]) << ","
                    << static_cast<int>(cell.midiNotes[1]) << ","
                    << static_cast<int>(cell.midiNotes[2]) << ","
                    << static_cast<int>(cell.midiNotes[3]) << ","
                    << static_cast<int>(cell.drumKind) << "]";
                if (st + 1U < 32U) {
                    out << ",";
                }
            }
            const bool isLast = (pat + 1U == SounderSongPattern::kPatternBankCount) && (ch + 1U == 4U);
            out << "]" << (isLast ? "\n" : ",\n");
        }
    }
    out << "  ]\n}\n";
    return true;
}

bool LoadSongPatternFromJson(const std::string_view filePath, SounderSongPattern& outSongPattern) {
    std::ifstream in{std::string{filePath}};
    if (!in.is_open()) {
        return false;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    const std::string text = ss.str();

    SounderSongPattern parsed = CreateDefaultSounderSong();
    (void)ExtractJsonString(text, "songTitle", parsed.songTitle);
    (void)ExtractJsonNumber(text, "tempoBpm", parsed.tempoBpm);
    float fSteps = 16.0F;
    if (ExtractJsonNumber(text, "stepCount", fSteps)) {
        parsed.stepCount = (static_cast<int>(fSteps) >= 24) ? 32 : 16;
    }
    float fScale = 2.0F;
    if (ExtractJsonNumber(text, "scaleKind", fScale)) {
        parsed.scaleKind = static_cast<SounderScaleKind>(std::clamp(static_cast<int>(fScale), 0, 3));
    }
    (void)ExtractJsonNumber(text, "sfxLayerVolume", parsed.sfxLayerVolume);

    // Parse channel objects sequentially
    std::size_t chSearch = text.find("\"channels\"");
    if (chSearch != std::string::npos) {
        for (std::size_t ch = 0; ch < 4U; ++ch) {
            const std::size_t objStart = text.find('{', chSearch);
            const std::size_t objEnd = (objStart != std::string::npos) ? text.find('}', objStart) : std::string::npos;
            if (objStart == std::string::npos || objEnd == std::string::npos) {
                break;
            }
            const std::string sub = text.substr(objStart, objEnd - objStart + 1U);
            float fVal = 0.0F;
            if (ExtractJsonNumber(sub, "vol", fVal)) { parsed.channels[ch].layerVolume = std::clamp(fVal, 0.0F, 1.0F); }
            if (ExtractJsonNumber(sub, "muted", fVal)) { parsed.channels[ch].muted = (fVal >= 0.5F); }
            if (ExtractJsonNumber(sub, "wave", fVal)) { parsed.channels[ch].waveform = static_cast<SounderWaveform>(std::clamp(static_cast<int>(fVal), 0, kSounderWaveformCount - 1)); }
            if (ExtractJsonNumber(sub, "lpf", fVal)) { parsed.channels[ch].lowPassCutoffNorm = std::clamp(fVal, 0.05F, 1.0F); }
            if (ExtractJsonNumber(sub, "a", fVal)) { parsed.channels[ch].envelope.attackSeconds = std::clamp(fVal, 0.002F, 1.0F); }
            if (ExtractJsonNumber(sub, "d", fVal)) { parsed.channels[ch].envelope.decaySeconds = std::clamp(fVal, 0.01F, 1.0F); }
            if (ExtractJsonNumber(sub, "s", fVal)) { parsed.channels[ch].envelope.sustainLevel = std::clamp(fVal, 0.0F, 1.0F); }
            if (ExtractJsonNumber(sub, "r", fVal)) { parsed.channels[ch].envelope.releaseSeconds = std::clamp(fVal, 0.01F, 1.5F); }
            chSearch = objEnd + 1U;
        }
    }

    float fOrderLen = 8.0F;
    if (ExtractJsonNumber(text, "songOrderLength", fOrderLen)) {
        parsed.songOrderLength = std::clamp(static_cast<int>(fOrderLen), 1, static_cast<int>(SounderSongPattern::kMaxSongOrderLength));
    }
    const std::size_t orderPos = text.find("\"songOrder\"");
    if (orderPos != std::string::npos) {
        const std::size_t b1 = text.find('[', orderPos);
        const std::size_t b2 = (b1 != std::string::npos) ? text.find(']', b1) : std::string::npos;
        if (b1 != std::string::npos && b2 != std::string::npos) {
            std::string arrStr = text.substr(b1 + 1U, b2 - b1 - 1U);
            std::size_t cur = 0U;
            for (std::size_t i = 0; i < SounderSongPattern::kMaxSongOrderLength && cur < arrStr.size(); ++i) {
                try {
                    std::size_t idx = 0U;
                    const int v = std::stoi(arrStr.substr(cur), &idx);
                    parsed.songOrder[i] = static_cast<std::uint8_t>(std::clamp(v, 0, 3));
                    cur += idx;
                    const std::size_t comma = arrStr.find(',', cur);
                    cur = (comma == std::string::npos) ? arrStr.size() : (comma + 1U);
                } catch (...) {
                    break;
                }
            }
        }
    }

    // Parse 4x4x32 step tuples [n0,n1,n2,drum]
    std::size_t stSearch = text.find("\"steps\"");
    if (stSearch != std::string::npos) {
        for (std::size_t pat = 0; pat < SounderSongPattern::kPatternBankCount; ++pat) {
            for (std::size_t ch = 0; ch < 4U; ++ch) {
                for (std::size_t st = 0; st < 32U; ++st) {
                    const std::size_t br1 = text.find('[', stSearch);
                    if (br1 == std::string::npos) {
                        break;
                    }
                    if (br1 + 1U < text.size() && (text[br1 + 1U] == '[' || text[br1 + 1U] == '\n' || text[br1 + 1U] == ' ')) {
                        const std::size_t nextBr = text.find('[', br1 + 1U);
                        if (nextBr != std::string::npos) {
                            stSearch = nextBr;
                        }
                    }
                    const std::size_t tupleStart = text.find('[', stSearch);
                    const std::size_t tupleEnd = (tupleStart != std::string::npos) ? text.find(']', tupleStart) : std::string::npos;
                    if (tupleStart == std::string::npos || tupleEnd == std::string::npos) {
                        break;
                    }
                    int n0 = -1, n1 = -1, n2 = -1, n3 = -1, drm = 0;
                    const std::string tupleBody = text.substr(tupleStart + 1U, tupleEnd - tupleStart - 1U);
                    if (std::sscanf(tupleBody.c_str(), "%d,%d,%d,%d,%d", &n0, &n1, &n2, &n3, &drm) == 5) {
                        parsed.patternBank[pat][ch][st].midiNotes = {
                            static_cast<std::int8_t>(std::clamp(n0, -1, 108)),
                            static_cast<std::int8_t>(std::clamp(n1, -1, 108)),
                            static_cast<std::int8_t>(std::clamp(n2, -1, 108)),
                            static_cast<std::int8_t>(std::clamp(n3, -1, 108))
                        };
                        parsed.patternBank[pat][ch][st].drumKind = static_cast<SounderDrumKind>(std::clamp(drm, 0, 3));
                    } else if (std::sscanf(tupleBody.c_str(), "%d,%d,%d,%d", &n0, &n1, &n2, &drm) == 4) {
                        parsed.patternBank[pat][ch][st].midiNotes = {
                            static_cast<std::int8_t>(std::clamp(n0, -1, 108)),
                            static_cast<std::int8_t>(std::clamp(n1, -1, 108)),
                            static_cast<std::int8_t>(std::clamp(n2, -1, 108)),
                            -1
                        };
                        parsed.patternBank[pat][ch][st].drumKind = static_cast<SounderDrumKind>(std::clamp(drm, 0, 3));
                    }
                    stSearch = tupleEnd + 1U;
                }
            }
        }
    }

    outSongPattern = std::move(parsed);
    return true;
}

MusicEngine::MusicEngine() : activeSong_(CreateDefaultSounderSong()) {}

MusicEngine::~MusicEngine() {
    ShutdownAudio();
}

bool MusicEngine::InitializeAudio() {
    if (audioReady_) {
        return true;
    }
    auto* device = new ma_device{};
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_f32;
    config.playback.channels = 2;
    config.sampleRate = static_cast<ma_uint32>(kSampleRateHz);
    config.dataCallback = MiniaudioDataCallback;
    config.pUserData = this;

    if (ma_device_init(nullptr, &config, device) != MA_SUCCESS) {
        delete device;
        return false;
    }
    if (ma_device_start(device) != MA_SUCCESS) {
        ma_device_uninit(device);
        delete device;
        return false;
    }
    maDevicePtr_ = device;
    audioReady_ = true;
    return true;
}

void MusicEngine::ShutdownAudio() noexcept {
    if (maDevicePtr_ != nullptr) {
        auto* device = static_cast<ma_device*>(maDevicePtr_);
        ma_device_uninit(device);
        delete device;
        maDevicePtr_ = nullptr;
    }
    audioReady_ = false;
}

void MusicEngine::LoadSong(const SounderSongPattern& songPattern) {
    std::lock_guard<std::mutex> lock(songMutex_);
    activeSong_ = songPattern;
    activeSong_.stepCount = (activeSong_.stepCount >= 24) ? 32 : 16;
    activeSong_.tempoBpm = std::clamp(activeSong_.tempoBpm, 50.0F, 220.0F);
}

SounderSongPattern MusicEngine::CopySongSnapshot() const {
    std::lock_guard<std::mutex> lock(songMutex_);
    return activeSong_;
}

void MusicEngine::SetPlaying(const bool shouldPlay) noexcept {
    isPlaying_.store(shouldPlay, std::memory_order_relaxed);
    if (!shouldPlay) {
        internalStepCursor_ = 0;
        internalArrCursor_ = 0;
        stepSampleAccum_ = 0.0F;
        currentStepIndex_.store(0, std::memory_order_relaxed);
        currentArrSlot_.store(0, std::memory_order_relaxed);
    }
}

void MusicEngine::setLayerVolume(const int channelIndex, const float targetVolume, const float fadeSeconds) {
    if (channelIndex < 0 || channelIndex >= 4) {
        return;
    }
    std::lock_guard<std::mutex> lock(songMutex_);
    LayerFadeState& fade = layerFades_[static_cast<std::size_t>(channelIndex)];
    fade.targetGain = std::clamp(targetVolume, 0.0F, 1.0F);
    const float totalSamples = std::max(1.0F, fadeSeconds * kSampleRateHz);
    fade.stepPerSample = (fade.targetGain - fade.currentGain) / totalSamples;
}

float MusicEngine::GetChannelFadeGain(const int channelIndex) const noexcept {
    if (channelIndex < 0 || channelIndex >= 4) {
        return 1.0F;
    }
    return layerFades_[static_cast<std::size_t>(channelIndex)].currentGain;
}

void MusicEngine::triggerEventSFX(const int midiNote, const float durationSeconds, const float duckAmount) {
    std::lock_guard<std::mutex> lock(songMutex_);
    sfxVoice_.active = true;
    sfxVoice_.phase = 0.0F;
    sfxVoice_.frequencyHz = MidiToFreqHz(std::clamp(midiNote, 36, 108));
    sfxVoice_.envLevel = 1.0F;
    sfxVoice_.totalSeconds = std::clamp(durationSeconds, 0.05F, 1.2F);
    sfxVoice_.remainingSeconds = sfxVoice_.totalSeconds;
    duckTarget_ = std::clamp(1.0F - duckAmount, 0.12F, 1.0F);
}

void MusicEngine::TriggerLiveNote(const int channelIndex, const int midiNote, const float velocity) {
    std::lock_guard<std::mutex> lock(songMutex_);
    if (channelIndex == 0) {
        TriggerVoice(leadVoices_.data(), leadVoices_.size(), midiNote, velocity, 0.28F);
    } else if (channelIndex == 1) {
        TriggerVoice(padVoices_.data(), padVoices_.size(), midiNote, velocity, 0.35F);
    } else if (channelIndex == 2) {
        TriggerVoice(bassVoices_.data(), bassVoices_.size(), midiNote, velocity, 0.25F);
    }
}

void MusicEngine::TriggerLiveDrum(const SounderDrumKind drumKind, const float velocity) {
    if (drumKind == SounderDrumKind::None) {
        return;
    }
    std::lock_guard<std::mutex> lock(songMutex_);
    drumVoice_.active = true;
    drumVoice_.kind = drumKind;
    drumVoice_.envLevel = 1.0F;
    drumVoice_.pitchPhase = 0.0F;
    drumVoice_.ageSeconds = 0.0F;
    drumVoice_.velocity = std::clamp(velocity, 0.05F, 1.0F);
}

void MusicEngine::TriggerVoice(SynthVoice* voiceArray, const std::size_t maxVoices,
                               const int midiNote, const float velocity, const float holdSeconds) {
    if (midiNote < 0 || maxVoices == 0U) {
        return;
    }
    std::size_t chosen = 0U;
    bool foundFree = false;
    float lowestReleaseEnv = 99.0F;
    float lowestActiveEnv = 99.0F;
    std::size_t releaseVictim = 0U;
    bool foundReleasing = false;

    for (std::size_t idx = 0U; idx < maxVoices; ++idx) {
        if (!voiceArray[idx].active) {
            chosen = idx;
            foundFree = true;
            break;
        }
        if (voiceArray[idx].stage == VoiceStage::Release && voiceArray[idx].envLevel < lowestReleaseEnv) {
            lowestReleaseEnv = voiceArray[idx].envLevel;
            releaseVictim = idx;
            foundReleasing = true;
        }
        if (voiceArray[idx].envLevel < lowestActiveEnv) {
            lowestActiveEnv = voiceArray[idx].envLevel;
            chosen = idx;
        }
    }
    if (!foundFree && foundReleasing) {
        chosen = releaseVictim;
    }
    SynthVoice& v = voiceArray[chosen];
    v.active = true;
    v.midiNote = midiNote;
    v.frequencyHz = MidiToFreqHz(midiNote);
    v.phase = 0.0F;
    v.envLevel = 0.0F;
    v.velocity = std::clamp(velocity, 0.05F, 1.0F);
    v.holdSeconds = holdSeconds;
    v.stage = VoiceStage::Attack;
}

void MusicEngine::AdvanceVoiceAdsr(SynthVoice& voice, const SounderAdsrEnvelope& env, const float dt) {
    if (!voice.active) {
        return;
    }
    switch (voice.stage) {
        case VoiceStage::Attack:
            voice.envLevel += dt / std::max(0.002F, env.attackSeconds);
            if (voice.envLevel >= 1.0F) {
                voice.envLevel = 1.0F;
                voice.stage = VoiceStage::Decay;
            }
            break;
        case VoiceStage::Decay:
            voice.envLevel -= dt * (1.0F - env.sustainLevel) / std::max(0.01F, env.decaySeconds);
            if (voice.envLevel <= env.sustainLevel) {
                voice.envLevel = env.sustainLevel;
                voice.stage = VoiceStage::Sustain;
            }
            break;
        case VoiceStage::Sustain:
            voice.holdSeconds -= dt;
            if (voice.holdSeconds <= 0.0F) {
                voice.stage = VoiceStage::Release;
            }
            break;
        case VoiceStage::Release:
            voice.envLevel -= dt / std::max(0.01F, env.releaseSeconds);
            if (voice.envLevel <= 0.001F) {
                voice.envLevel = 0.0F;
                voice.active = false;
                voice.stage = VoiceStage::Off;
            }
            break;
        case VoiceStage::Off:
            voice.active = false;
            break;
    }
}

float MusicEngine::SampleOscillator(const SounderWaveform waveform, const float phase,
                                    const float voiceEnv) noexcept {
    const float wrapped = phase - std::floor(phase);
    const float angle = wrapped * kTwoPi;
    switch (waveform) {
        case SounderWaveform::Square:
            return (wrapped < 0.5F) ? 0.65F : -0.65F;
        case SounderWaveform::Sawtooth:
            return 2.0F * wrapped - 1.0F;
        case SounderWaveform::Sine:
            return std::sin(angle);
        case SounderWaveform::Triangle:
            return (wrapped < 0.5F) ? (4.0F * wrapped - 1.0F) : (3.0F - 4.0F * wrapped);
        case SounderWaveform::Saxophone: {
            // EN: Warm reed-bore harmonic spectrum with gentle soft-clipping expression
            // ES: Espectro armónico cálido de lengüeta de saxofón con saturación suave
            const float bright = 0.45F + 0.55F * std::clamp(voiceEnv, 0.0F, 1.0F);
            const float rawSax = std::sin(angle)
                + 0.52F * bright * std::sin(2.0F * angle)
                + 0.36F * bright * std::sin(3.0F * angle)
                + 0.16F * bright * std::sin(4.0F * angle)
                + 0.08F * bright * std::sin(5.0F * angle);
            return std::tanh(rawSax * 0.72F);
        }
        case SounderWaveform::AcousticGuitar: {
            // EN: Plucked acoustic/nylon string where upper overtones damp faster than fundamental
            // ES: Cuerda pulsada de guitarra acústica cuyos armónicos agudos decaen más rápido
            const float damp = std::clamp(voiceEnv * voiceEnv, 0.05F, 1.0F);
            const float rawAc = std::sin(angle)
                + 0.58F * std::clamp(voiceEnv, 0.15F, 1.0F) * std::sin(2.0F * angle)
                + 0.30F * damp * std::sin(3.0F * angle)
                + 0.14F * damp * std::sin(4.0F * angle)
                + 0.06F * damp * std::sin(5.0F * angle);
            return rawAc * 0.58F;
        }
        case SounderWaveform::ElectricGuitar: {
            // EN: Semi-hollow / warm tube-amp electric guitar pickup harmonics
            // ES: Guitarra eléctrica cálida con armónicos de pastilla y saturación valvular suave
            const float bite = 0.35F + 0.65F * std::clamp(voiceEnv, 0.0F, 1.0F);
            const float rawElec = std::sin(angle)
                + 0.70F * bite * std::sin(2.0F * angle)
                + 0.46F * bite * std::sin(3.0F * angle)
                + 0.26F * bite * std::sin(4.0F * angle)
                + 0.14F * bite * std::sin(5.0F * angle);
            return std::tanh(rawElec * 1.15F) * 0.85F;
        }
    }
    return 0.0F;
}

float MusicEngine::MidiToFreqHz(const int midiNote) noexcept {
    return 440.0F * std::pow(2.0F, static_cast<float>(midiNote - 69) / 12.0F);
}

void MusicEngine::RenderAudioFrames(float* outputStereo, const std::uint32_t frameCount) {
    if (outputStereo == nullptr || frameCount == 0U) {
        return;
    }
    std::lock_guard<std::mutex> lock(songMutex_);

    constexpr float dt = 1.0F / kSampleRateHz;
    const float samplesPerStep = (60.0F / std::max(40.0F, activeSong_.tempoBpm)) * 0.25F * kSampleRateHz;
    const float stepDurationSec = samplesPerStep * dt;
    const bool playing = isPlaying_.load(std::memory_order_relaxed);

    for (std::uint32_t frame = 0U; frame < frameCount; ++frame) {
        // EN: Advance step sequencer clock
        // ES: Avanza el reloj del secuenciador por pasos
        if (playing) {
            if (stepSampleAccum_ <= 0.0F) {
                const int stepCount = std::max(1, activeSong_.stepCount);
                const int stepIdx = internalStepCursor_ % stepCount;
                const int arrLen = std::clamp(activeSong_.songOrderLength, 1, static_cast<int>(SounderSongPattern::kMaxSongOrderLength));
                const int arrSlot = internalArrCursor_ % arrLen;
                constexpr int kMaxPatIdx = static_cast<int>(SounderSongPattern::kPatternBankCount) - 1;
                const int patIdx = activeSong_.playFullSongMode
                    ? std::clamp(static_cast<int>(activeSong_.songOrder[static_cast<std::size_t>(arrSlot)]), 0, kMaxPatIdx)
                    : std::clamp(activeSong_.activeEditPattern, 0, kMaxPatIdx);
                currentStepIndex_.store(stepIdx, std::memory_order_relaxed);
                currentArrSlot_.store(arrSlot, std::memory_order_relaxed);

                const auto& activePat = activeSong_.patternBank[static_cast<std::size_t>(patIdx)];
                const auto& activeSec = activeSong_.secondaryBank[static_cast<std::size_t>(patIdx)];
                const bool useSec = activeSong_.secondaryLayerEnabled;

                // Trigger Channel 1 (Lead, 8-voice polyphony): merge Base + Main + Secondary
                const std::array<const SounderStepCell*, 3> leadLayers = {
                    &activeSong_.baseLayer[0][static_cast<std::size_t>(stepIdx)],
                    &activePat[0][static_cast<std::size_t>(stepIdx)],
                    useSec ? &activeSec[0][static_cast<std::size_t>(stepIdx)] : nullptr
                };
                for (const SounderStepCell* layerPtr : leadLayers) {
                    if (layerPtr == nullptr) { continue; }
                    for (std::size_t vIdx = 0U; vIdx < SounderStepCell::kMaxStepPolyphony; ++vIdx) {
                        if (layerPtr->midiNotes[vIdx] >= 0) {
                            TriggerVoice(leadVoices_.data(), leadVoices_.size(),
                                         layerPtr->midiNotes[vIdx], layerPtr->velocity, stepDurationSec * 0.78F);
                        }
                    }
                }
                // Trigger Channel 2 (Chords/Pad, 12-voice polyphony): Base + Main + Secondary
                const std::array<const SounderStepCell*, 3> padLayers = {
                    &activeSong_.baseLayer[1][static_cast<std::size_t>(stepIdx)],
                    &activePat[1][static_cast<std::size_t>(stepIdx)],
                    useSec ? &activeSec[1][static_cast<std::size_t>(stepIdx)] : nullptr
                };
                for (const SounderStepCell* layerPtr : padLayers) {
                    if (layerPtr == nullptr) { continue; }
                    for (std::size_t vIdx = 0U; vIdx < SounderStepCell::kMaxStepPolyphony; ++vIdx) {
                        if (layerPtr->midiNotes[vIdx] >= 0) {
                            TriggerVoice(padVoices_.data(), padVoices_.size(),
                                         layerPtr->midiNotes[vIdx], layerPtr->velocity, stepDurationSec * 2.6F);
                        }
                    }
                }
                // Trigger Channel 3 (Bass, 4-voice polyphony): Secondary > Main > Base priority
                const auto& baseBass = activeSong_.baseLayer[2][static_cast<std::size_t>(stepIdx)];
                const auto& mainBass = activePat[2][static_cast<std::size_t>(stepIdx)];
                const auto& secBass = activeSec[2][static_cast<std::size_t>(stepIdx)];
                const SounderStepCell& chosenBass = (useSec && secBass.midiNotes[0] >= 0)
                    ? secBass : ((mainBass.midiNotes[0] >= 0) ? mainBass : baseBass);
                for (std::size_t vIdx = 0U; vIdx < SounderStepCell::kMaxStepPolyphony; ++vIdx) {
                    if (chosenBass.midiNotes[vIdx] >= 0) {
                        TriggerVoice(bassVoices_.data(), bassVoices_.size(),
                                     chosenBass.midiNotes[vIdx], chosenBass.velocity, stepDurationSec * 0.85F);
                    }
                }
                // Trigger Channel 4 (Drums): Secondary > Main > Base priority
                const auto& baseDrum = activeSong_.baseLayer[3][static_cast<std::size_t>(stepIdx)];
                const auto& mainDrum = activePat[3][static_cast<std::size_t>(stepIdx)];
                const auto& secDrum = activeSec[3][static_cast<std::size_t>(stepIdx)];
                const SounderStepCell& chosenDrum = (useSec && secDrum.drumKind != SounderDrumKind::None)
                    ? secDrum : ((mainDrum.drumKind != SounderDrumKind::None) ? mainDrum : baseDrum);
                if (chosenDrum.drumKind != SounderDrumKind::None) {
                    drumVoice_.active = true;
                    drumVoice_.kind = chosenDrum.drumKind;
                    drumVoice_.envLevel = 1.0F;
                    drumVoice_.pitchPhase = 0.0F;
                    drumVoice_.ageSeconds = 0.0F;
                    drumVoice_.velocity = chosenDrum.velocity;
                }

                internalStepCursor_ = (stepIdx + 1) % stepCount;
                if (internalStepCursor_ == 0 && activeSong_.playFullSongMode) {
                    internalArrCursor_ = (arrSlot + 1) % arrLen;
                }
                stepSampleAccum_ += samplesPerStep;
            }
            stepSampleAccum_ -= 1.0F;
        }

        // Smooth layer fade gains
        for (std::size_t ch = 0U; ch < 4U; ++ch) {
            LayerFadeState& fade = layerFades_[ch];
            if (std::abs(fade.targetGain - fade.currentGain) <= std::abs(fade.stepPerSample)) {
                fade.currentGain = fade.targetGain;
                fade.stepPerSample = 0.0F;
            } else {
                fade.currentGain += fade.stepPerSample;
            }
        }

        // Channel 4.5 SFX + Sidechain Ducking envelope
        float sfxSample = 0.0F;
        if (sfxVoice_.active) {
            sfxVoice_.phase += sfxVoice_.frequencyHz * dt;
            const float env = sfxVoice_.remainingSeconds / std::max(0.01F, sfxVoice_.totalSeconds);
            sfxSample = SampleOscillator(SounderWaveform::Triangle, sfxVoice_.phase) * env *
                        0.32F * activeSong_.sfxLayerVolume;
            sfxVoice_.remainingSeconds -= dt;
            if (sfxVoice_.remainingSeconds <= 0.0F) {
                sfxVoice_.active = false;
                duckTarget_ = 1.0F;
            }
        }
        const float duckRate = (duckTarget_ < duckEnvelope_) ? (dt * 28.0F) : (dt * 4.5F);
        duckEnvelope_ += (duckTarget_ - duckEnvelope_) * std::min(1.0F, duckRate);
        currentDuckGain_.store(duckEnvelope_, std::memory_order_relaxed);

        // Channel 1: Lead (2 voices, ducked by Ch 4.5)
        float leadMix = 0.0F;
        if (!activeSong_.channels[0].muted) {
            for (SynthVoice& v : leadVoices_) {
                if (!v.active) { continue; }
                v.phase += v.frequencyHz * dt;
                AdvanceVoiceAdsr(v, activeSong_.channels[0].envelope, dt);
                leadMix += SampleOscillator(activeSong_.channels[0].waveform, v.phase, v.envLevel) * v.envLevel * v.velocity;
            }
            leadMix *= 0.22F * activeSong_.channels[0].layerVolume * layerFades_[0].currentGain * duckEnvelope_;
        }

        // Channel 2: Chords/Pad (3 voices + warm LPF, ducked by Ch 4.5)
        float padMix = 0.0F;
        if (!activeSong_.channels[1].muted) {
            float rawPad = 0.0F;
            for (SynthVoice& v : padVoices_) {
                if (!v.active) { continue; }
                v.phase += v.frequencyHz * dt;
                AdvanceVoiceAdsr(v, activeSong_.channels[1].envelope, dt);
                rawPad += SampleOscillator(activeSong_.channels[1].waveform, v.phase, v.envLevel) * v.envLevel * v.velocity;
            }
            const float alpha = std::clamp(activeSong_.channels[1].lowPassCutoffNorm, 0.04F, 0.95F);
            padFilterState_ += alpha * (rawPad - padFilterState_);
            padMix = padFilterState_ * 0.16F * activeSong_.channels[1].layerVolume * layerFades_[1].currentGain * duckEnvelope_;
        }

        // Channel 3: Bass (4-voice polyphony + LPF)
        float bassMix = 0.0F;
        if (!activeSong_.channels[2].muted) {
            float rawBass = 0.0F;
            for (SynthVoice& v : bassVoices_) {
                if (!v.active) { continue; }
                v.phase += v.frequencyHz * dt;
                AdvanceVoiceAdsr(v, activeSong_.channels[2].envelope, dt);
                rawBass += SampleOscillator(activeSong_.channels[2].waveform, v.phase, v.envLevel) *
                           v.envLevel * v.velocity;
            }
            const float alpha = std::clamp(activeSong_.channels[2].lowPassCutoffNorm, 0.04F, 0.95F);
            bassFilterState_ += alpha * (rawBass - bassFilterState_);
            bassMix = bassFilterState_ * 0.25F * activeSong_.channels[2].layerVolume * layerFades_[2].currentGain;
        }

        // Channel 4: Drums (White/Pink noise + Kick pitch sweep)
        float drumMix = 0.0F;
        if (drumVoice_.active && !activeSong_.channels[3].muted) {
            noiseRngState_ ^= noiseRngState_ << 13U;
            noiseRngState_ ^= noiseRngState_ >> 17U;
            noiseRngState_ ^= noiseRngState_ << 5U;
            const float whiteNoise = (static_cast<float>(noiseRngState_ & 0xFFFFU) / 32768.0F) - 1.0F;
            pinkNoiseFilter_ = pinkNoiseFilter_ * 0.85F + whiteNoise * 0.15F;

            drumVoice_.ageSeconds += dt;
            if (drumVoice_.kind == SounderDrumKind::Kick) {
                const float freq = 46.0F + 115.0F * std::exp(-drumVoice_.ageSeconds * 28.0F);
                drumVoice_.pitchPhase += freq * dt;
                const float env = std::exp(-drumVoice_.ageSeconds * 14.0F);
                drumMix = std::sin(drumVoice_.pitchPhase * kTwoPi) * env * 0.48F;
                if (drumVoice_.ageSeconds > 0.22F) { drumVoice_.active = false; }
            } else if (drumVoice_.kind == SounderDrumKind::Snare) {
                const float env = std::exp(-drumVoice_.ageSeconds * 18.0F);
                drumVoice_.pitchPhase += 185.0F * dt;
                drumMix = (pinkNoiseFilter_ * 1.8F + std::sin(drumVoice_.pitchPhase * kTwoPi) * 0.45F) * env * 0.36F;
                if (drumVoice_.ageSeconds > 0.18F) { drumVoice_.active = false; }
            } else {
                const float env = std::exp(-drumVoice_.ageSeconds * 42.0F);
                drumMix = (whiteNoise - pinkNoiseFilter_) * env * 0.24F;
                if (drumVoice_.ageSeconds > 0.09F) { drumVoice_.active = false; }
            }
            drumMix *= drumVoice_.velocity * activeSong_.channels[3].layerVolume * layerFades_[3].currentGain;
        }

        const float masterMono = std::tanh(leadMix + padMix + bassMix + drumMix + sfxSample);
        outputStereo[frame * 2U] = masterMono;
        outputStereo[frame * 2U + 1U] = masterMono;
    }
}

} // namespace PixelDesk
