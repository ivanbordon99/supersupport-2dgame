#pragma once

#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>

namespace PixelDesk {

// EN: Result of a microphone voice capture on the active phone call
// ES: Resultado de una captura de micrófono durante la llamada telefónica activa
struct MicCaptureResult {
    bool hasSpeech{false};
    float durationSeconds{0.0F};
    float rmsLevel{0.0F};
};

// EN: Asynchronous Linux audio & Spanish TTS synthesizer for simulated phone calls
// ES: Sintetizador asíncrono de audio y voz TTS en español para llamadas simuladas
class PhoneAudio {
public:
    explicit PhoneAudio(bool audioEnabled = true);
    ~PhoneAudio();

    PhoneAudio(const PhoneAudio&) = delete;
    PhoneAudio& operator=(const PhoneAudio&) = delete;

    // EN: Play classic dual-tone outgoing ring before the customer answers
    // ES: Reproduce el tono clásico de llamada saliente antes de que contesten
    void PlayDialRingTone();

    // EN: Play hangup busy tone and stop any active customer speech immediately
    // ES: Reproduce el tono de colgado y detiene cualquier voz activa al instante
    void PlayHangupTone();

    // EN: Play a soft bubble-pop chime when a new chat or message arrives
    // ES: Reproduce un sonido suave tipo burbuja cuando llega un chat o mensaje nuevo
    void PlayBubblePop();

    // EN: Play a paper-crumple & bin-drop sound when closing/archiving a chat
    // ES: Reproduce un sonido de papel y basurero al cerrar/archivar un chat
    void PlayTrashCloseSound();

    // EN: Play a subtle retro console cursor tick when navigating menu items
    // ES: Reproduce un sutil clic de consola retro al navegar opciones del menú
    void PlayMenuMoveTone();

    // EN: Play a crisp retro console chime when confirming a menu selection
    // ES: Reproduce un tono nítido de consola retro al confirmar una opción del menú
    void PlayMenuConfirmTone();

    // EN: Speak a Spanish customer line via espeak-ng with pitch variation per caller
    // ES: Pronuncia una línea del cliente en español con espeak-ng variando el tono
    void SpeakCustomerLine(std::string spokenText, int voiceVariant);

    // EN: Cancel queued audio and terminate any running audio child process
    // ES: Cancela el audio encolado y detiene cualquier proceso de audio activo
    void StopAllAudio();

    // EN: Start/stop microphone capture via parecord for player voice input
    // ES: Inicia/detiene captura de micrófono con parecord para voz del jugador
    void StartMicRecording();
    [[nodiscard]] MicCaptureResult StopMicRecording();
    [[nodiscard]] bool IsRecordingMic() const noexcept { return isRecordingMic_.load(); }

    void SetAudioEnabled(const bool enabled) noexcept { audioEnabled_.store(enabled); }
    [[nodiscard]] bool IsAudioEnabled() const noexcept { return audioEnabled_.load(); }

private:
    enum class AudioCommandKind {
        DialRing = 0,
        HangupBeep,
        BubblePop,
        TrashClose,
        MenuMove,
        MenuConfirm,
        SpeakVoice
    };

    struct AudioCommand {
        AudioCommandKind commandKind{AudioCommandKind::DialRing};
        std::string spokenText;
        int voiceVariant{0};
    };

    std::atomic<bool> audioEnabled_{true};
    std::atomic<int> activeChildPid_{-1};
    std::atomic<int> micChildPid_{-1};
    std::atomic<bool> isRecordingMic_{false};
    bool shutdownRequested_{false};

    std::mutex queueMutex_;
    std::condition_variable queueCondition_;
    std::deque<AudioCommand> commandQueue_;
    std::thread workerThread_;

    std::string ringToneWavPath_;
    std::string hangupToneWavPath_;
    std::string bubbleToneWavPath_;
    std::string trashToneWavPath_;
    std::string menuMoveWavPath_;
    std::string menuConfirmWavPath_;
    std::string micCaptureWavPath_;

    void WorkerLoop();
    void PrepareToneWavFiles();
    void RunChildProcessAndWait(const char* binaryName, char* const argvList[]);
};

} // namespace PixelDesk
