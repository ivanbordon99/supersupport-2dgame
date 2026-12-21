#include "PhoneAudio.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <vector>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#endif
#elif defined(__unix__)
#include <csignal>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace PixelDesk {

namespace {

inline constexpr int kSampleRateHz = 22050;
inline constexpr float kTwoPi = 6.283185307F;

// EN: Write a 16-bit mono PCM WAV file from normalized float samples (-1.0 .. 1.0)
// ES: Escribe un archivo WAV PCM mono de 16 bits desde muestras normalizadas
void WriteMonoWavFile(const std::string& outputPath, const std::vector<float>& sampleBuffer) {
    std::ofstream outFile(outputPath, std::ios::binary | std::ios::trunc);
    if (!outFile.is_open()) {
        return;
    }

    const std::uint32_t dataBytes = static_cast<std::uint32_t>(sampleBuffer.size() * sizeof(std::int16_t));
    const std::uint32_t riffChunkSize = 36U + dataBytes;
    const std::uint16_t audioFormat = 1U;
    const std::uint16_t numChannels = 1U;
    const std::uint32_t sampleRate = static_cast<std::uint32_t>(kSampleRateHz);
    const std::uint32_t byteRate = sampleRate * numChannels * 2U;
    const std::uint16_t blockAlign = numChannels * 2U;
    const std::uint16_t bitsPerSample = 16U;
    const std::uint32_t fmtChunkSize = 16U;

    outFile.write("RIFF", 4);
    outFile.write(reinterpret_cast<const char*>(&riffChunkSize), 4);
    outFile.write("WAVE", 4);
    outFile.write("fmt ", 4);
    outFile.write(reinterpret_cast<const char*>(&fmtChunkSize), 4);
    outFile.write(reinterpret_cast<const char*>(&audioFormat), 2);
    outFile.write(reinterpret_cast<const char*>(&numChannels), 2);
    outFile.write(reinterpret_cast<const char*>(&sampleRate), 4);
    outFile.write(reinterpret_cast<const char*>(&byteRate), 4);
    outFile.write(reinterpret_cast<const char*>(&blockAlign), 2);
    outFile.write(reinterpret_cast<const char*>(&bitsPerSample), 2);
    outFile.write("data", 4);
    outFile.write(reinterpret_cast<const char*>(&dataBytes), 4);

    for (const float rawSample : sampleBuffer) {
        const float clamped = std::clamp(rawSample, -1.0F, 1.0F);
        const auto pcmValue = static_cast<std::int16_t>(clamped * 28000.0F);
        outFile.write(reinterpret_cast<const char*>(&pcmValue), sizeof(pcmValue));
    }
}

void AppendDualToneSegment(std::vector<float>& buffer,
                           const float freqA,
                           const float freqB,
                           const float durationSeconds,
                           const float amplitude) {
    const int totalSamples = static_cast<int>(durationSeconds * static_cast<float>(kSampleRateHz));
    const int fadeSamples = std::min(totalSamples / 6, 300);
    for (int sampleIdx = 0; sampleIdx < totalSamples; ++sampleIdx) {
        const float timeSec = static_cast<float>(sampleIdx) / static_cast<float>(kSampleRateHz);
        float envelope = 1.0F;
        if (sampleIdx < fadeSamples) {
            envelope = static_cast<float>(sampleIdx) / static_cast<float>(fadeSamples);
        } else if (sampleIdx > totalSamples - fadeSamples) {
            envelope = static_cast<float>(totalSamples - sampleIdx) / static_cast<float>(fadeSamples);
        }
        const float wave = 0.5F * (std::sin(kTwoPi * freqA * timeSec) + std::sin(kTwoPi * freqB * timeSec));
        buffer.push_back(wave * amplitude * envelope);
    }
}

void AppendSilenceSegment(std::vector<float>& buffer, const float durationSeconds) {
    const int totalSamples = static_cast<int>(durationSeconds * static_cast<float>(kSampleRateHz));
    buffer.insert(buffer.end(), static_cast<std::size_t>(totalSamples), 0.0F);
}

} // namespace

namespace {

// EN: Build a portable temporary file path for generated WAV audio assets
// ES: Construye una ruta temporal portable para los archivos WAV generados
[[nodiscard]] std::string BuildTempWavPath(const char* fileName) {
    std::error_code fsError;
    const std::filesystem::path tempDir = std::filesystem::temp_directory_path(fsError);
    if (fsError || tempDir.empty()) {
        return std::string(fileName);
    }
    return (tempDir / fileName).string();
}

} // namespace

PhoneAudio::PhoneAudio(const bool audioEnabled)
    : audioEnabled_(audioEnabled),
      ringToneWavPath_(BuildTempWavPath("supersupport_ring.wav")),
      hangupToneWavPath_(BuildTempWavPath("supersupport_hangup.wav")),
      bubbleToneWavPath_(BuildTempWavPath("supersupport_bubble.wav")),
      trashToneWavPath_(BuildTempWavPath("supersupport_trash.wav")),
      menuMoveWavPath_(BuildTempWavPath("supersupport_menu_move.wav")),
      menuConfirmWavPath_(BuildTempWavPath("supersupport_menu_confirm.wav")),
      micCaptureWavPath_(BuildTempWavPath("supersupport_mic.wav")) {
    if (audioEnabled_.load()) {
        PrepareToneWavFiles();
    }
    workerThread_ = std::thread(&PhoneAudio::WorkerLoop, this);
}

PhoneAudio::~PhoneAudio() {
    StopAllAudio();
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        shutdownRequested_ = true;
    }
    queueCondition_.notify_all();
    if (workerThread_.joinable()) {
        workerThread_.join();
    }
    // EN: Clean up temporary generated WAV assets from temp directory on shutdown
    // ES: Limpia los archivos WAV temporales generados en el directorio temporal al cerrar
    std::error_code fsError;
    const std::array<std::string, 7> tempWavPaths = {
        ringToneWavPath_,
        hangupToneWavPath_,
        bubbleToneWavPath_,
        trashToneWavPath_,
        micCaptureWavPath_,
        BuildTempWavPath("supersupport_voice_raw.wav"),
        BuildTempWavPath("supersupport_voice.wav")
    };
    for (const std::string& wavPath : tempWavPaths) {
        if (!wavPath.empty()) {
            std::filesystem::remove(std::filesystem::path(wavPath), fsError);
        }
    }
}

void PhoneAudio::PrepareToneWavFiles() {
    std::vector<float> ringSamples;
    ringSamples.reserve(static_cast<std::size_t>(kSampleRateHz * 2));
    AppendDualToneSegment(ringSamples, 425.0F, 450.0F, 0.32F, 0.35F);
    AppendSilenceSegment(ringSamples, 0.16F);
    AppendDualToneSegment(ringSamples, 425.0F, 450.0F, 0.32F, 0.35F);
    WriteMonoWavFile(ringToneWavPath_, ringSamples);

    std::vector<float> hangupSamples;
    hangupSamples.reserve(static_cast<std::size_t>(kSampleRateHz));
    AppendDualToneSegment(hangupSamples, 480.0F, 620.0F, 0.16F, 0.30F);
    AppendSilenceSegment(hangupSamples, 0.10F);
    AppendDualToneSegment(hangupSamples, 480.0F, 620.0F, 0.16F, 0.30F);
    WriteMonoWavFile(hangupToneWavPath_, hangupSamples);

    // EN: Synthesize a soft upward-sweeping water-bubble pop for new incoming chats
    // ES: Sintetiza un sonido suave tipo burbuja ascendente para nuevos chats entrantes
    std::vector<float> bubbleSamples;
    const int popSamples = static_cast<int>(0.085F * static_cast<float>(kSampleRateHz));
    bubbleSamples.reserve(static_cast<std::size_t>(popSamples));
    float phaseAcc = 0.0F;
    for (int sampleIdx = 0; sampleIdx < popSamples; ++sampleIdx) {
        const float progress = static_cast<float>(sampleIdx) / static_cast<float>(popSamples);
        const float instantFreq = 420.0F + 680.0F * (progress * progress);
        phaseAcc += kTwoPi * instantFreq / static_cast<float>(kSampleRateHz);
        const float attack = std::min(1.0F, static_cast<float>(sampleIdx) / 140.0F);
        const float decay = std::exp(-progress * 4.2F);
        bubbleSamples.push_back(std::sin(phaseAcc) * 0.42F * attack * decay);
    }
    WriteMonoWavFile(bubbleToneWavPath_, bubbleSamples);

    // EN: Synthesize a paper-crumple + trash-bin drop sound for closing chats
    // ES: Sintetiza sonido de papel arrugado y caída en basurero al cerrar chats
    std::vector<float> trashSamples;
    const int crumpleSamples = static_cast<int>(0.11F * static_cast<float>(kSampleRateHz));
    const int thudSamples = static_cast<int>(0.095F * static_cast<float>(kSampleRateHz));
    trashSamples.reserve(static_cast<std::size_t>(crumpleSamples + thudSamples));
    std::uint32_t noiseState = 0x51A7B3D9U;
    float prevNoise = 0.0F;
    for (int sampleIdx = 0; sampleIdx < crumpleSamples; ++sampleIdx) {
        noiseState = noiseState * 1664525U + 1013904223U;
        const float whiteVal = (static_cast<float>((noiseState >> 16) & 0xFFFFU) / 32768.0F) - 1.0F;
        // EN: High-pass + crackle bursts simulate crisp paper crumpling
        // ES: Pasa-altos y ráfagas simulan el crujido de papel arrugado
        const float crispVal = (whiteVal - prevNoise) * 0.5F;
        prevNoise = whiteVal;
        const float progress = static_cast<float>(sampleIdx) / static_cast<float>(crumpleSamples);
        const float crackleEnv = std::pow(std::abs(std::sin(progress * 26.0F)), 1.6F) * (1.0F - 0.35F * progress);
        trashSamples.push_back(crispVal * 0.55F * crackleEnv);
    }
    float thudPhase = 0.0F;
    for (int sampleIdx = 0; sampleIdx < thudSamples; ++sampleIdx) {
        const float progress = static_cast<float>(sampleIdx) / static_cast<float>(thudSamples);
        const float thudFreq = 220.0F - 135.0F * progress;
        thudPhase += kTwoPi * thudFreq / static_cast<float>(kSampleRateHz);
        const float thudEnv = std::exp(-progress * 5.2F);
        trashSamples.push_back(std::sin(thudPhase) * 0.45F * thudEnv);
    }
    WriteMonoWavFile(trashToneWavPath_, trashSamples);

    // EN: Synthesize subtle retro console cursor-move tick (36ms, crisp soft triangle-sine blip)
    // ES: Sintetiza un sutil clic retro de cursor al mover selección en el menú (36ms)
    std::vector<float> moveSamples;
    const int moveCount = static_cast<int>(0.036F * static_cast<float>(kSampleRateHz));
    moveSamples.reserve(static_cast<std::size_t>(moveCount));
    float movePhase = 0.0F;
    for (int sampleIdx = 0; sampleIdx < moveCount; ++sampleIdx) {
        const float progress = static_cast<float>(sampleIdx) / static_cast<float>(moveCount);
        const float freq = 760.0F + 210.0F * progress;
        movePhase += kTwoPi * freq / static_cast<float>(kSampleRateHz);
        const float env = std::min(1.0F, static_cast<float>(sampleIdx) / 60.0F) * std::exp(-progress * 5.2F);
        moveSamples.push_back(std::sin(movePhase) * 0.22F * env);
    }
    WriteMonoWavFile(menuMoveWavPath_, moveSamples);

    // EN: Synthesize crisp two-note console confirmation chime (96ms)
    // ES: Sintetiza un tono doble nítido de confirmación estilo consola retro (96ms)
    std::vector<float> confirmSamples;
    const int confirmCount = static_cast<int>(0.096F * static_cast<float>(kSampleRateHz));
    confirmSamples.reserve(static_cast<std::size_t>(confirmCount));
    float confirmPhase = 0.0F;
    for (int sampleIdx = 0; sampleIdx < confirmCount; ++sampleIdx) {
        const float progress = static_cast<float>(sampleIdx) / static_cast<float>(confirmCount);
        const float freq = (progress < 0.42F) ? 660.0F : 990.0F;
        confirmPhase += kTwoPi * freq / static_cast<float>(kSampleRateHz);
        const float env = std::min(1.0F, static_cast<float>(sampleIdx) / 70.0F) * std::exp(-progress * 3.8F);
        confirmSamples.push_back(std::sin(confirmPhase) * 0.28F * env);
    }
    WriteMonoWavFile(menuConfirmWavPath_, confirmSamples);
}

void PhoneAudio::PlayDialRingTone() {
    if (!audioEnabled_.load()) {
        return;
    }
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        commandQueue_.push_back(AudioCommand{AudioCommandKind::DialRing, {}, 0});
    }
    queueCondition_.notify_one();
}

void PhoneAudio::PlayHangupTone() {
    if (!audioEnabled_.load()) {
        return;
    }
    StopAllAudio();
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        commandQueue_.push_back(AudioCommand{AudioCommandKind::HangupBeep, {}, 0});
    }
    queueCondition_.notify_one();
}

void PhoneAudio::PlayBubblePop() {
    if (!audioEnabled_.load()) {
        return;
    }
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        commandQueue_.push_back(AudioCommand{AudioCommandKind::BubblePop, {}, 0});
    }
    queueCondition_.notify_one();
}

void PhoneAudio::PlayTrashCloseSound() {
    if (!audioEnabled_.load()) {
        return;
    }
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        commandQueue_.push_back(AudioCommand{AudioCommandKind::TrashClose, {}, 0});
    }
    queueCondition_.notify_one();
}

void PhoneAudio::PlayMenuMoveTone() {
    if (!audioEnabled_.load()) {
        return;
    }
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        commandQueue_.push_back(AudioCommand{AudioCommandKind::MenuMove, {}, 0});
    }
    queueCondition_.notify_one();
}

void PhoneAudio::PlayMenuConfirmTone() {
    if (!audioEnabled_.load()) {
        return;
    }
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        commandQueue_.push_back(AudioCommand{AudioCommandKind::MenuConfirm, {}, 0});
    }
    queueCondition_.notify_one();
}

void PhoneAudio::SpeakCustomerLine(std::string spokenText, const int voiceVariant) {
    if (!audioEnabled_.load() || spokenText.empty()) {
        return;
    }
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        commandQueue_.push_back(AudioCommand{
            AudioCommandKind::SpeakVoice, std::move(spokenText), voiceVariant
        });
    }
    queueCondition_.notify_one();
}

void PhoneAudio::StopAllAudio() {
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        commandQueue_.clear();
    }
#if defined(_WIN32)
    PlaySoundA(nullptr, nullptr, 0);
#elif defined(__unix__)
    const int childPid = activeChildPid_.load();
    if (childPid > 0) {
        ::kill(static_cast<pid_t>(childPid), SIGTERM);
    }
    const int micPid = micChildPid_.load();
    if (micPid > 0) {
        ::kill(static_cast<pid_t>(micPid), SIGTERM);
        int waitStatus = 0;
        ::waitpid(static_cast<pid_t>(micPid), &waitStatus, 0);
        micChildPid_.store(-1);
        isRecordingMic_.store(false);
    }
#endif
}

void PhoneAudio::StartMicRecording() {
    if (!audioEnabled_.load() || isRecordingMic_.load()) {
        return;
    }
#if defined(__unix__)
    const pid_t childPid = ::fork();
    if (childPid == 0) {
        char binArg[] = "parecord";
        char rateArg[] = "--rate=16000";
        char chanArg[] = "--channels=1";
        char fmtArg[] = "--format=s16le";
        char fileFmtArg[] = "--file-format=wav";
        char* argvList[] = {
            binArg, rateArg, chanArg, fmtArg, fileFmtArg, micCaptureWavPath_.data(), nullptr
        };
        ::execvp("parecord", argvList);
        ::_exit(127);
    }
    if (childPid > 0) {
        micChildPid_.store(static_cast<int>(childPid));
        isRecordingMic_.store(true);
    }
#endif
}

MicCaptureResult PhoneAudio::StopMicRecording() {
    MicCaptureResult result{};
    if (!isRecordingMic_.load()) {
        return result;
    }
#if defined(__unix__)
    const int micPid = micChildPid_.load();
    if (micPid > 0) {
        ::kill(static_cast<pid_t>(micPid), SIGINT);
        int waitStatus = 0;
        ::waitpid(static_cast<pid_t>(micPid), &waitStatus, 0);
        micChildPid_.store(-1);
    }
    isRecordingMic_.store(false);

    std::ifstream wavFile(micCaptureWavPath_, std::ios::binary);
    if (!wavFile.is_open()) {
        return result;
    }
    wavFile.seekg(0, std::ios::end);
    const std::streamoff fileBytes = wavFile.tellg();
    constexpr std::streamoff kWavHeaderBytes = 44;
    if (fileBytes <= kWavHeaderBytes) {
        return result;
    }
    wavFile.seekg(kWavHeaderBytes, std::ios::beg);
    const std::size_t sampleCount = static_cast<std::size_t>(fileBytes - kWavHeaderBytes) / sizeof(std::int16_t);
    if (sampleCount == 0) {
        return result;
    }

    std::vector<std::int16_t> pcmSamples(sampleCount);
    wavFile.read(reinterpret_cast<char*>(pcmSamples.data()),
                 static_cast<std::streamsize>(sampleCount * sizeof(std::int16_t)));

    double sumSquares = 0.0;
    for (const std::int16_t sampleVal : pcmSamples) {
        const double normalized = static_cast<double>(sampleVal) / 32768.0;
        sumSquares += normalized * normalized;
    }
    result.durationSeconds = static_cast<float>(sampleCount) / 16000.0F;
    result.rmsLevel = static_cast<float>(std::sqrt(sumSquares / static_cast<double>(sampleCount)));
    result.hasSpeech = (result.durationSeconds >= 0.25F) && (result.rmsLevel >= 0.002F);
#endif
    return result;
}

void PhoneAudio::RunChildProcessAndWait(const char* binaryName, char* const argvList[]) {
#if defined(__unix__)
    if (!audioEnabled_.load()) {
        return;
    }
    const pid_t childPid = ::fork();
    if (childPid == 0) {
        const int nullFd = ::open("/dev/null", O_WRONLY);
        if (nullFd >= 0) {
            ::dup2(nullFd, STDOUT_FILENO);
            ::dup2(nullFd, STDERR_FILENO);
            ::close(nullFd);
        }
        ::execvp(binaryName, argvList);
        ::_exit(127);
    }
    if (childPid > 0) {
        activeChildPid_.store(static_cast<int>(childPid));
        int waitStatus = 0;
        ::waitpid(childPid, &waitStatus, 0);
        activeChildPid_.store(-1);
    }
#else
    (void)binaryName;
    (void)argvList;
#endif
}

void PhoneAudio::WorkerLoop() {
    while (true) {
        AudioCommand currentCommand{};
        {
            std::unique_lock<std::mutex> uniqueLock(queueMutex_);
            queueCondition_.wait(uniqueLock, [this]() {
                return shutdownRequested_ || !commandQueue_.empty();
            });
            if (shutdownRequested_ && commandQueue_.empty()) {
                return;
            }
            currentCommand = std::move(commandQueue_.front());
            commandQueue_.pop_front();
        }

        if (!audioEnabled_.load()) {
            continue;
        }

        if (currentCommand.commandKind == AudioCommandKind::DialRing) {
#if defined(_WIN32)
            PlaySoundA(ringToneWavPath_.c_str(), nullptr, SND_FILENAME | SND_SYNC | SND_NODEFAULT);
#else
            char binArg[] = "paplay";
            char* argvList[] = {binArg, ringToneWavPath_.data(), nullptr};
            RunChildProcessAndWait("paplay", argvList);
#endif
        } else if (currentCommand.commandKind == AudioCommandKind::HangupBeep) {
#if defined(_WIN32)
            PlaySoundA(hangupToneWavPath_.c_str(), nullptr, SND_FILENAME | SND_SYNC | SND_NODEFAULT);
#else
            char binArg[] = "paplay";
            char* argvList[] = {binArg, hangupToneWavPath_.data(), nullptr};
            RunChildProcessAndWait("paplay", argvList);
#endif
        } else if (currentCommand.commandKind == AudioCommandKind::BubblePop) {
#if defined(_WIN32)
            PlaySoundA(bubbleToneWavPath_.c_str(), nullptr, SND_FILENAME | SND_SYNC | SND_NODEFAULT);
#else
            char binArg[] = "paplay";
            char* argvList[] = {binArg, bubbleToneWavPath_.data(), nullptr};
            RunChildProcessAndWait("paplay", argvList);
#endif
        } else if (currentCommand.commandKind == AudioCommandKind::TrashClose) {
#if defined(_WIN32)
            PlaySoundA(trashToneWavPath_.c_str(), nullptr, SND_FILENAME | SND_SYNC | SND_NODEFAULT);
#else
            char binArg[] = "paplay";
            char* argvList[] = {binArg, trashToneWavPath_.data(), nullptr};
            RunChildProcessAndWait("paplay", argvList);
#endif
        } else if (currentCommand.commandKind == AudioCommandKind::MenuMove) {
#if defined(_WIN32)
            PlaySoundA(menuMoveWavPath_.c_str(), nullptr, SND_FILENAME | SND_SYNC | SND_NODEFAULT);
#else
            char binArg[] = "paplay";
            char* argvList[] = {binArg, menuMoveWavPath_.data(), nullptr};
            RunChildProcessAndWait("paplay", argvList);
#endif
        } else if (currentCommand.commandKind == AudioCommandKind::MenuConfirm) {
#if defined(_WIN32)
            PlaySoundA(menuConfirmWavPath_.c_str(), nullptr, SND_FILENAME | SND_SYNC | SND_NODEFAULT);
#else
            char binArg[] = "paplay";
            char* argvList[] = {binArg, menuConfirmWavPath_.data(), nullptr};
            RunChildProcessAndWait("paplay", argvList);
#endif
        } else if (currentCommand.commandKind == AudioCommandKind::SpeakVoice) {
#if defined(__unix__)
            // EN: Synthesize smoother Spanish voice (+f3/+m3/+klatt3) and apply warm phone EQ via sox
            // ES: Sintetiza voz en español más suave y aplica filtro cálido de teléfono con sox
            static constexpr std::array<const char*, 4> kVoiceVariants = {
                "es-419+m3", "es-419+f3", "es-419+klatt3", "es-419+f4"
            };
            const int variantIdx = std::abs(currentCommand.voiceVariant) % 4;
            const int pitchValue = 42 + (variantIdx * 7);
            std::string voiceStr = kVoiceVariants[static_cast<std::size_t>(variantIdx)];
            std::string pitchStr = std::to_string(pitchValue);
            std::string rawWavPath = BuildTempWavPath("supersupport_voice_raw.wav");
            std::string warmWavPath = BuildTempWavPath("supersupport_voice.wav");

            char espeakBin[] = "espeak-ng";
            char voiceFlag[] = "-v";
            char speedFlag[] = "-s";
            char speedVal[] = "148";
            char gapFlag[] = "-g";
            char gapVal[] = "3";
            char pitchFlag[] = "-p";
            char writeFlag[] = "-w";
            char* espeakArgs[] = {
                espeakBin, voiceFlag, voiceStr.data(), speedFlag, speedVal,
                gapFlag, gapVal, pitchFlag, pitchStr.data(),
                writeFlag, rawWavPath.data(), currentCommand.spokenText.data(), nullptr
            };
            RunChildProcessAndWait("espeak-ng", espeakArgs);

            char soxBin[] = "sox";
            char hpCmd[] = "highpass";
            char hpFreq[] = "260";
            char lpCmd[] = "lowpass";
            char lpFreq[] = "3300";
            char revCmd[] = "reverb";
            char revAmt[] = "8";
            char revHf[] = "30";
            char revRoom[] = "25";
            char normCmd[] = "norm";
            char normLvl[] = "-2";
            char* soxArgs[] = {
                soxBin, rawWavPath.data(), warmWavPath.data(),
                hpCmd, hpFreq, lpCmd, lpFreq,
                revCmd, revAmt, revHf, revRoom,
                normCmd, normLvl, nullptr
            };
            RunChildProcessAndWait("sox", soxArgs);

            char paplayBin[] = "paplay";
            char* playArgs[] = {paplayBin, warmWavPath.data(), nullptr};
            RunChildProcessAndWait("paplay", playArgs);
#endif
        }
    }
}

} // namespace PixelDesk
