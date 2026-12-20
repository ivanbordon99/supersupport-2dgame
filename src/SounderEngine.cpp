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
    song.baseLayer[1][0].midiNotes = {57, 60, 64};  // Am
    song.baseLayer[1][4].midiNotes = {53, 57, 60};  // F
    song.baseLayer[1][8].midiNotes = {48, 52, 55};  // C
    song.baseLayer[1][12].midiNotes = {55, 59, 62}; // G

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
            if (ExtractJsonNumber(sub, "wave", fVal)) { parsed.channels[ch].waveform = static_cast<SounderWaveform>(std::clamp(static_cast<int>(fVal), 0, 3)); }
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
                    int n0 = -1, n1 = -1, n2 = -1, drm = 0;
                    if (std::sscanf(text.substr(tupleStart + 1U, tupleEnd - tupleStart - 1U).c_str(),
                                    "%d,%d,%d,%d", &n0, &n1, &n2, &drm) == 4) {
                        parsed.patternBank[pat][ch][st].midiNotes = {
                            static_cast<std::int8_t>(std::clamp(n0, -1, 108)),
                            static_cast<std::int8_t>(std::clamp(n1, -1, 108)),
                            static_cast<std::int8_t>(std::clamp(n2, -1, 108))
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
    if (midiNote < 0) {
        return;
    }
    std::size_t chosen = 0U;
    float lowestEnv = 99.0F;
    for (std::size_t idx = 0U; idx < maxVoices; ++idx) {
        if (!voiceArray[idx].active) {
            chosen = idx;
            break;
        }
        if (voiceArray[idx].envLevel < lowestEnv) {
            lowestEnv = voiceArray[idx].envLevel;
            chosen = idx;
        }
    }
    SynthVoice& v = voiceArray[chosen];
    v.active = true;
    v.midiNote = midiNote;
    v.frequencyHz = MidiToFreqHz(midiNote);
    v.phase = 0.0F;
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

float MusicEngine::SampleOscillator(const SounderWaveform waveform, const float phase) noexcept {
    const float wrapped = phase - std::floor(phase);
    switch (waveform) {
        case SounderWaveform::Square:
            return (wrapped < 0.5F) ? 0.65F : -0.65F;
        case SounderWaveform::Sawtooth:
            return 2.0F * wrapped - 1.0F;
        case SounderWaveform::Sine:
            return std::sin(wrapped * kTwoPi);
        case SounderWaveform::Triangle:
            return (wrapped < 0.5F) ? (4.0F * wrapped - 1.0F) : (3.0F - 4.0F * wrapped);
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
                const int patIdx = activeSong_.playFullSongMode
                    ? std::clamp(static_cast<int>(activeSong_.songOrder[static_cast<std::size_t>(arrSlot)]), 0, 3)
                    : std::clamp(activeSong_.activeEditPattern, 0, 3);
                currentStepIndex_.store(stepIdx, std::memory_order_relaxed);
                currentArrSlot_.store(arrSlot, std::memory_order_relaxed);

                const auto& activePat = activeSong_.patternBank[static_cast<std::size_t>(patIdx)];
                const auto& activeSec = activeSong_.secondaryBank[static_cast<std::size_t>(patIdx)];
                const bool useSec = activeSong_.secondaryLayerEnabled;

                // Trigger Channel 1 (Lead, 2 voices): merge Base + Main + Secondary
                const std::array<const SounderStepCell*, 3> leadLayers = {
                    &activeSong_.baseLayer[0][static_cast<std::size_t>(stepIdx)],
                    &activePat[0][static_cast<std::size_t>(stepIdx)],
                    useSec ? &activeSec[0][static_cast<std::size_t>(stepIdx)] : nullptr
                };
                for (const SounderStepCell* layerPtr : leadLayers) {
                    if (layerPtr == nullptr) { continue; }
                    for (std::size_t vIdx = 0U; vIdx < 2U; ++vIdx) {
                        if (layerPtr->midiNotes[vIdx] >= 0) {
                            TriggerVoice(leadVoices_.data(), leadVoices_.size(),
                                         layerPtr->midiNotes[vIdx], layerPtr->velocity, stepDurationSec * 0.78F);
                        }
                    }
                }
                // Trigger Channel 2 (Chords/Pad, 3 voices): Base + Main + Secondary
                const std::array<const SounderStepCell*, 3> padLayers = {
                    &activeSong_.baseLayer[1][static_cast<std::size_t>(stepIdx)],
                    &activePat[1][static_cast<std::size_t>(stepIdx)],
                    useSec ? &activeSec[1][static_cast<std::size_t>(stepIdx)] : nullptr
                };
                for (const SounderStepCell* layerPtr : padLayers) {
                    if (layerPtr == nullptr) { continue; }
                    for (std::size_t vIdx = 0U; vIdx < 3U; ++vIdx) {
                        if (layerPtr->midiNotes[vIdx] >= 0) {
                            TriggerVoice(padVoices_.data(), padVoices_.size(),
                                         layerPtr->midiNotes[vIdx], layerPtr->velocity, stepDurationSec * 2.6F);
                        }
                    }
                }
                // Trigger Channel 3 (Bass, mono): Secondary > Main > Base priority
                const auto& baseBass = activeSong_.baseLayer[2][static_cast<std::size_t>(stepIdx)];
                const auto& mainBass = activePat[2][static_cast<std::size_t>(stepIdx)];
                const auto& secBass = activeSec[2][static_cast<std::size_t>(stepIdx)];
                const SounderStepCell& chosenBass = (useSec && secBass.midiNotes[0] >= 0)
                    ? secBass : ((mainBass.midiNotes[0] >= 0) ? mainBass : baseBass);
                if (chosenBass.midiNotes[0] >= 0) {
                    TriggerVoice(bassVoices_.data(), bassVoices_.size(),
                                 chosenBass.midiNotes[0], chosenBass.velocity, stepDurationSec * 0.85F);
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
                leadMix += SampleOscillator(activeSong_.channels[0].waveform, v.phase) * v.envLevel * v.velocity;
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
                rawPad += SampleOscillator(activeSong_.channels[1].waveform, v.phase) * v.envLevel * v.velocity;
            }
            const float alpha = std::clamp(activeSong_.channels[1].lowPassCutoffNorm, 0.04F, 0.95F);
            padFilterState_ += alpha * (rawPad - padFilterState_);
            padMix = padFilterState_ * 0.16F * activeSong_.channels[1].layerVolume * layerFades_[1].currentGain * duckEnvelope_;
        }

        // Channel 3: Bass (Mono + LPF)
        float bassMix = 0.0F;
        if (!activeSong_.channels[2].muted) {
            float rawBass = 0.0F;
            if (bassVoices_[0].active) {
                bassVoices_[0].phase += bassVoices_[0].frequencyHz * dt;
                AdvanceVoiceAdsr(bassVoices_[0], activeSong_.channels[2].envelope, dt);
                rawBass = SampleOscillator(activeSong_.channels[2].waveform, bassVoices_[0].phase) *
                          bassVoices_[0].envLevel * bassVoices_[0].velocity;
            }
            const float alpha = std::clamp(activeSong_.channels[2].lowPassCutoffNorm, 0.04F, 0.95F);
            bassFilterState_ += alpha * (rawBass - bassFilterState_);
            bassMix = bassFilterState_ * 0.28F * activeSong_.channels[2].layerVolume * layerFades_[2].currentGain;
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
