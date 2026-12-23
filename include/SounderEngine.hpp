#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>

namespace PixelDesk {

// EN: Oscillator waveform and instrument timbre types supported by melodic channels
// ES: Formas de onda e instrumentos soportados por los canales melódicos
enum class SounderWaveform : std::uint8_t {
    Square = 0,
    Sawtooth = 1,
    Sine = 2,
    Triangle = 3,
    Saxophone = 4,
    AcousticGuitar = 5,
    ElectricGuitar = 6
};
inline constexpr int kSounderWaveformCount = 7;

// EN: Percussion hit types for Channel 4 (Drums/Noise)
// ES: Tipos de percusión para el Canal 4 (Batería/Ruido)
enum class SounderDrumKind : std::uint8_t {
    None = 0,
    Kick = 1,
    Snare = 2,
    HiHat = 3
};

// EN: Optional musical scale helper for step entry
// ES: Escala musical opcional para entrada de pasos
enum class SounderScaleKind : std::uint8_t {
    Chromatic = 0,
    Major = 1,
    Minor = 2,
    Pentatonic = 3
};

// EN: Basic ADSR amplitude envelope parameters in seconds / normalized level
// ES: Parámetros básicos de envolvente ADSR en segundos / nivel normalizado
struct SounderAdsrEnvelope {
    float attackSeconds{0.01F};
    float decaySeconds{0.14F};
    float sustainLevel{0.62F};
    float releaseSeconds{0.18F};
};

// EN: Single sequencer step cell (up to 4 polyphonic MIDI notes per melodic step, or 1 drum hit)
// ES: Celda de paso del secuenciador (hasta 4 notas MIDI polifónicas por paso o 1 golpe de batería)
struct SounderStepCell {
    static constexpr std::size_t kMaxStepPolyphony = 4U;
    std::array<std::int8_t, kMaxStepPolyphony> midiNotes{{-1, -1, -1, -1}};
    SounderDrumKind drumKind{SounderDrumKind::None};
    float velocity{0.85F};
};

// EN: Per-channel synthesis and mixer configuration
// ES: Configuración de síntesis y mezclador por canal
struct SounderChannelConfig {
    float layerVolume{0.85F};
    bool muted{false};
    SounderWaveform waveform{SounderWaveform::Square};
    SounderAdsrEnvelope envelope{};
    float lowPassCutoffNorm{0.35F};
};

// EN: Layer slot edited/layered per pattern block (Base = shared foundation, Main = primary, Secondary = counter/fills)
// ES: Capa editada y mezclada por bloque (Base = base compartida, Prin = pista principal, Sec = pista secundaria)
enum class SounderLayerSlot : std::uint8_t {
    Base = 0,
    Main = 1,
    Secondary = 2
};

// EN: Complete 4.5-channel song/pattern document with Base + Main/Secondary per section (Intro..Outro)
// ES: Documento completo con capa Base compartida + Pista Principal y Secundaria por sección (Intro..Outro)
struct SounderSongPattern {
    static constexpr std::size_t kPatternBankCount = 5U;
    static constexpr std::size_t kMaxSongOrderLength = 16U;

    std::string songTitle{"PixelTheme"};
    float tempoBpm{120.0F};
    int stepCount{16}; // 16 or 32
    SounderScaleKind scaleKind{SounderScaleKind::Minor};
    std::array<SounderChannelConfig, 4> channels{};
    std::array<std::array<SounderStepCell, 32>, 4> baseLayer{};
    std::array<std::array<std::array<SounderStepCell, 32>, 4>, kPatternBankCount> patternBank{};
    std::array<std::array<std::array<SounderStepCell, 32>, 4>, kPatternBankCount> secondaryBank{};
    std::array<std::uint8_t, kMaxSongOrderLength> songOrder{{0, 1, 1, 2, 2, 3, 2, 4}};
    int songOrderLength{8};
    int activeEditPattern{0};
    SounderLayerSlot activeEditLayer{SounderLayerSlot::Base};
    bool secondaryLayerEnabled{true};
    bool playFullSongMode{false};
    float sfxLayerVolume{0.90F};
};

// EN: Create a clean blank 4.5-channel song ready for composing from scratch
// ES: Crea una canción en blanco de 4.5 canales lista para componer desde cero
[[nodiscard]] SounderSongPattern CreateBlankSounderSong();

// EN: Create a default 16-step 4.5-channel chiptune starter pattern
// ES: Crea un patrón inicial de 16 pasos y 4.5 canales listo para reproducir
[[nodiscard]] SounderSongPattern CreateDefaultSounderSong();

// EN: Create the "Omega City" main theme (smooth noir-jazz & tech ambience at 66 BPM)
// ES: Crea el tema principal "Omega City" (jazz suave, ambiente nocturno y tech a 66 BPM)
[[nodiscard]] SounderSongPattern CreateOmegaCityThemeSong();

// EN: Create Lo-Fi Chill Tech and Synthwave Night templates for Sounder
// ES: Crea plantillas Lo-Fi Chill Tech y Synthwave Night para Sounder
[[nodiscard]] SounderSongPattern CreateLofiTechTemplateSong();
[[nodiscard]] SounderSongPattern CreateSynthwaveTemplateSong();

// EN: Save/load song patterns in a lightweight, human-readable JSON format
// ES: Guarda y carga canciones en un formato JSON ligero y legible
[[nodiscard]] bool SaveSongPatternToJson(const SounderSongPattern& songPattern,
                                         std::string_view filePath);
[[nodiscard]] bool LoadSongPatternFromJson(std::string_view filePath,
                                           SounderSongPattern& outSongPattern);

// EN: Real-time 4.5-channel synthesizer, step sequencer, and adaptive MusicEngine API
// ES: Sintetizador en tiempo real de 4.5 canales, secuenciador y API adaptativa MusicEngine
class MusicEngine {
public:
    MusicEngine();
    ~MusicEngine();

    MusicEngine(const MusicEngine&) = delete;
    MusicEngine& operator=(const MusicEngine&) = delete;

    // EN: Initialize miniaudio playback device (44.1 kHz stereo float)
    // ES: Inicializa el dispositivo de salida miniaudio (44.1 kHz estéreo float)
    [[nodiscard]] bool InitializeAudio();
    void ShutdownAudio() noexcept;
    [[nodiscard]] bool IsAudioReady() const noexcept { return audioReady_; }

    // EN: Load or update the active song pattern thread-safely
    // ES: Carga o actualiza el patrón de canción activo de forma segura entre hilos
    void LoadSong(const SounderSongPattern& songPattern);
    [[nodiscard]] SounderSongPattern CopySongSnapshot() const;

    // EN: Transport controls
    // ES: Controles de reproducción
    void SetPlaying(bool shouldPlay) noexcept;
    [[nodiscard]] bool IsPlaying() const noexcept { return isPlaying_.load(std::memory_order_relaxed); }
    [[nodiscard]] int GetCurrentStepIndex() const noexcept { return currentStepIndex_.load(std::memory_order_relaxed); }
    [[nodiscard]] int GetCurrentArrangementSlot() const noexcept { return currentArrSlot_.load(std::memory_order_relaxed); }

    // EN: Adaptive game API: smoothly fade a channel's layer volume (0..3)
    // ES: API adaptativa para el juego: transición suave de volumen por capa (0..3)
    void setLayerVolume(int channelIndex, float targetVolume, float fadeSeconds);

    // EN: Channel 4.5 SFX trigger with smooth sidechain ducking on Channels 1 & 2
    // ES: Disparo de SFX en Canal 4.5 con ducking suave sobre los Canales 1 y 2
    void triggerEventSFX(int midiNote = 79, float durationSeconds = 0.24F, float duckAmount = 0.70F);

    // EN: Live audition triggers for the 2D Pixel-Art Piano Keyboard
    // ES: Disparos en vivo para el teclado musical pixel art 2D
    void TriggerLiveNote(int channelIndex, int midiNote, float velocity = 0.90F);
    void TriggerLiveDrum(SounderDrumKind drumKind, float velocity = 0.90F);

    [[nodiscard]] float GetCurrentDuckGain() const noexcept { return currentDuckGain_.load(std::memory_order_relaxed); }
    [[nodiscard]] float GetChannelFadeGain(int channelIndex) const noexcept;

    // EN: Audio callback entry point called by miniaudio
    // ES: Punto de entrada del callback de audio llamado por miniaudio
    void RenderAudioFrames(float* outputStereo, std::uint32_t frameCount);

private:
    enum class VoiceStage : std::uint8_t {
        Off = 0,
        Attack = 1,
        Decay = 2,
        Sustain = 3,
        Release = 4
    };

    struct SynthVoice {
        bool active{false};
        int midiNote{-1};
        float phase{0.0F};
        float frequencyHz{440.0F};
        float envLevel{0.0F};
        float velocity{0.85F};
        float holdSeconds{0.0F};
        VoiceStage stage{VoiceStage::Off};
    };

    struct DrumVoice {
        bool active{false};
        SounderDrumKind kind{SounderDrumKind::None};
        float envLevel{0.0F};
        float pitchPhase{0.0F};
        float ageSeconds{0.0F};
        float velocity{0.90F};
    };

    struct SfxVoice {
        bool active{false};
        float phase{0.0F};
        float frequencyHz{784.0F};
        float envLevel{0.0F};
        float remainingSeconds{0.0F};
        float totalSeconds{0.24F};
    };

    struct LayerFadeState {
        float currentGain{1.0F};
        float targetGain{1.0F};
        float stepPerSample{0.0F};
    };

    static constexpr float kSampleRateHz = 44100.0F;

    void TriggerVoice(SynthVoice* voiceArray, std::size_t maxVoices, int midiNote,
                      float velocity, float holdSeconds);
    void AdvanceVoiceAdsr(SynthVoice& voice, const SounderAdsrEnvelope& env, float dt);
    [[nodiscard]] static float SampleOscillator(SounderWaveform waveform, float phase, float voiceEnv = 1.0F) noexcept;
    [[nodiscard]] static float MidiToFreqHz(int midiNote) noexcept;

    mutable std::mutex songMutex_;
    SounderSongPattern activeSong_{};

    std::atomic<bool> isPlaying_{false};
    std::atomic<int> currentStepIndex_{0};
    std::atomic<int> currentArrSlot_{0};
    std::atomic<float> currentDuckGain_{1.0F};

    std::array<SynthVoice, 8> leadVoices_{};   // Channel 1: 8-voice polyphony
    std::array<SynthVoice, 12> padVoices_{};   // Channel 2: 12-voice polyphony
    std::array<SynthVoice, 4> bassVoices_{};   // Channel 3: 4-voice polyphony
    DrumVoice drumVoice_{};                    // Channel 4: Drums/Noise
    SfxVoice sfxVoice_{};                      // Channel 4.5: Event SFX

    float padFilterState_{0.0F};
    float bassFilterState_{0.0F};
    float duckEnvelope_{1.0F};
    float duckTarget_{1.0F};
    float stepSampleAccum_{0.0F};
    int internalStepCursor_{0};
    int internalArrCursor_{0};
    std::uint32_t noiseRngState_{0x13579BDFU};
    float pinkNoiseFilter_{0.0F};

    std::array<LayerFadeState, 4> layerFades_{};

    void* maDevicePtr_{nullptr};
    bool audioReady_{false};
};

} // namespace PixelDesk
