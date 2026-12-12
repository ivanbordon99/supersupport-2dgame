#include "RuntimeLogger.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <execinfo.h>
#include <fcntl.h>
#include <unistd.h>
#endif

namespace PixelDesk {

namespace {

constexpr int kWatchdogPollIntervalMs = 500;
constexpr std::int64_t kFreezeThresholdMs = 2500;
constexpr std::int64_t kRepeatFreezeLogMs = 5000;
constexpr float kSlowFrameSpikeSeconds = 0.25F;
constexpr std::size_t kMaxBacktraceFrames = 32;

std::mutex gLogWriteMutex;
std::FILE* gLogFileHandle = nullptr;
std::string gActiveLogPath;
std::atomic<bool> gLoggerInitialized{false};
std::atomic<bool> gWatchdogStopRequested{false};
std::thread gWatchdogThread;

std::atomic<std::int64_t> gLastHeartbeatEpochMs{0};
std::atomic<std::uint8_t> gLastScreenCode{0};
std::atomic<const char*> gLastPhaseLabel{"Startup"};

#ifndef _WIN32
int gCrashFd = -1;
#endif

[[nodiscard]] std::int64_t CurrentSteadyMillis() noexcept {
    const auto nowPoint = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(nowPoint).count();
}

[[nodiscard]] const char* SeverityTag(const LogSeverity severity) noexcept {
    switch (severity) {
        case LogSeverity::Info:    return "INFO";
        case LogSeverity::Warning: return "WARN";
        case LogSeverity::Error:   return "ERROR";
        case LogSeverity::Freeze:  return "FREEZE";
        case LogSeverity::Fatal:   return "FATAL";
    }
    return "INFO";
}

void FormatTimestamp(char* outBuffer, const std::size_t bufferSize) noexcept {
    const auto wallNow = std::chrono::system_clock::now();
    const std::time_t nowTime = std::chrono::system_clock::to_time_t(wallNow);
    const auto millisPart = std::chrono::duration_cast<std::chrono::milliseconds>(
        wallNow.time_since_epoch()).count() % 1000;
    std::tm localTm{};
#ifdef _WIN32
    localtime_s(&localTm, &nowTime);
#else
    localtime_r(&nowTime, &localTm);
#endif
    std::snprintf(
        outBuffer, bufferSize, "%04d-%02d-%02d %02d:%02d:%02d.%03lld",
        localTm.tm_year + 1900, localTm.tm_mon + 1, localTm.tm_mday,
        localTm.tm_hour, localTm.tm_min, localTm.tm_sec,
        static_cast<long long>(millisPart < 0 ? 0 : millisPart));
}

#ifdef _WIN32
LONG WINAPI Win32UnhandledExceptionHandler(EXCEPTION_POINTERS* exceptionInfo) {
    if (gLogFileHandle != nullptr) {
        char timeBuf[64]{};
        FormatTimestamp(timeBuf, sizeof(timeBuf));
        const DWORD exCode = (exceptionInfo != nullptr && exceptionInfo->ExceptionRecord != nullptr)
            ? exceptionInfo->ExceptionRecord->ExceptionCode
            : 0UL;
        const void* exAddr = (exceptionInfo != nullptr && exceptionInfo->ExceptionRecord != nullptr)
            ? exceptionInfo->ExceptionRecord->ExceptionAddress
            : nullptr;
        std::fprintf(gLogFileHandle,
                     "[%s] [FATAL] [CrashHandler] Unhandled Win32 exception 0x%08lX at %p (screen=%u phase=%s)\n",
                     timeBuf,
                     static_cast<unsigned long>(exCode),
                     exAddr,
                     static_cast<unsigned int>(gLastScreenCode.load()),
                     gLastPhaseLabel.load());
        std::fflush(gLogFileHandle);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}
#else
void PosixCrashSignalHandler(const int signalNumber) noexcept {
    // EN: Async-signal-safe crash logging using raw write() and backtrace_symbols_fd()
    // ES: Registro seguro en señal usando write() directo y backtrace_symbols_fd()
    if (gCrashFd >= 0) {
        const char* sigName = "UNKNOWN";
        switch (signalNumber) {
            case SIGSEGV: sigName = "SIGSEGV (Segmentation fault)"; break;
            case SIGABRT: sigName = "SIGABRT (Abort)"; break;
            case SIGFPE:  sigName = "SIGFPE (Floating point exception)"; break;
            case SIGILL:  sigName = "SIGILL (Illegal instruction)"; break;
            case SIGBUS:  sigName = "SIGBUS (Bus error)"; break;
            case SIGTERM: sigName = "SIGTERM (Terminated)"; break;
            default: break;
        }
        char crashMsg[256]{};
        const int msgLen = std::snprintf(
            crashMsg, sizeof(crashMsg),
            "\n[FATAL] [SignalHandler] Caught signal %d (%s) at screen=%u phase=%s\n",
            signalNumber, sigName,
            static_cast<unsigned int>(gLastScreenCode.load()),
            gLastPhaseLabel.load());
        if (msgLen > 0) {
            (void)::write(gCrashFd, crashMsg, static_cast<std::size_t>(msgLen));
        }
        std::array<void*, kMaxBacktraceFrames> frameAddrs{};
        const int frameCount = ::backtrace(frameAddrs.data(), static_cast<int>(frameAddrs.size()));
        if (frameCount > 0) {
            ::backtrace_symbols_fd(frameAddrs.data(), frameCount, gCrashFd);
        }
    }
    std::signal(signalNumber, SIG_DFL);
    std::raise(signalNumber);
}
#endif

void TerminateExceptionHandler() noexcept {
    const std::exception_ptr activeEx = std::current_exception();
    if (activeEx) {
        try {
            std::rethrow_exception(activeEx);
        } catch (const std::exception& ex) {
            RuntimeLogger::WriteLine(LogSeverity::Fatal, "TerminateHandler", ex.what());
        } catch (...) {
            RuntimeLogger::WriteLine(LogSeverity::Fatal, "TerminateHandler", "Unknown uncaught exception");
        }
    } else {
        RuntimeLogger::WriteLine(LogSeverity::Fatal, "TerminateHandler", "std::terminate invoked without active exception");
    }
    std::abort();
}

void WatchdogLoop() noexcept {
    std::int64_t lastFreezeReportedMs = 0;
    while (!gWatchdogStopRequested.load(std::memory_order_acquire)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(kWatchdogPollIntervalMs));
        if (gWatchdogStopRequested.load(std::memory_order_acquire)) {
            break;
        }
        const std::int64_t lastBeatMs = gLastHeartbeatEpochMs.load(std::memory_order_acquire);
        if (lastBeatMs <= 0) {
            continue;
        }
        const std::int64_t nowMs = CurrentSteadyMillis();
        const std::int64_t stalledMs = nowMs - lastBeatMs;
        if (stalledMs >= kFreezeThresholdMs && (nowMs - lastFreezeReportedMs) >= kRepeatFreezeLogMs) {
            lastFreezeReportedMs = nowMs;
            char detailBuf[192]{};
            std::snprintf(detailBuf, sizeof(detailBuf),
                          "Main loop stalled for %lld ms (screen=%u, phase=%s)",
                          static_cast<long long>(stalledMs),
                          static_cast<unsigned int>(gLastScreenCode.load(std::memory_order_relaxed)),
                          gLastPhaseLabel.load(std::memory_order_relaxed));
            RuntimeLogger::WriteLine(LogSeverity::Freeze, "Watchdog", detailBuf);
        }
    }
}

} // namespace

void RuntimeLogger::Initialize(const std::string_view logFilePath) noexcept {
    if (gLoggerInitialized.exchange(true)) {
        return;
    }

    std::error_code fsErr;
    std::filesystem::path resolvedPath(logFilePath);
    if (resolvedPath.has_parent_path()) {
        std::filesystem::create_directories(resolvedPath.parent_path(), fsErr);
    }

    {
        std::lock_guard<std::mutex> lockGuard(gLogWriteMutex);
        gActiveLogPath = resolvedPath.string();
        gLogFileHandle = std::fopen(gActiveLogPath.c_str(), "a");
        if (gLogFileHandle == nullptr) {
            const std::filesystem::path fallbackPath =
                std::filesystem::temp_directory_path(fsErr) / "supersupport_runtime.log";
            gActiveLogPath = fallbackPath.string();
            gLogFileHandle = std::fopen(gActiveLogPath.c_str(), "a");
        }
#ifndef _WIN32
        if (gLogFileHandle != nullptr) {
            gCrashFd = ::fileno(gLogFileHandle);
        }
#endif
    }

    // EN: Keep the freeze watchdog disarmed until the main loop records its first frame heartbeat
    // ES: Mantener el watchdog desarmado hasta que el bucle principal registre su primer latido de fotograma
    gLastHeartbeatEpochMs.store(0, std::memory_order_release);
    gWatchdogStopRequested.store(false, std::memory_order_release);

    std::set_terminate(TerminateExceptionHandler);
#ifdef _WIN32
    SetUnhandledExceptionFilter(Win32UnhandledExceptionHandler);
#else
    struct sigaction sigActionCfg{};
    sigActionCfg.sa_handler = PosixCrashSignalHandler;
    sigemptyset(&sigActionCfg.sa_mask);
    sigActionCfg.sa_flags = SA_RESETHAND;
    sigaction(SIGSEGV, &sigActionCfg, nullptr);
    sigaction(SIGABRT, &sigActionCfg, nullptr);
    sigaction(SIGFPE, &sigActionCfg, nullptr);
    sigaction(SIGILL, &sigActionCfg, nullptr);
    sigaction(SIGBUS, &sigActionCfg, nullptr);
    sigaction(SIGTERM, &sigActionCfg, nullptr);
#endif

    WriteLine(LogSeverity::Info, "Session", "=== Super Support Runtime Log Started ===");
    gWatchdogThread = std::thread(WatchdogLoop);
}

void RuntimeLogger::Shutdown(const std::string_view shutdownReason) noexcept {
    if (!gLoggerInitialized.exchange(false)) {
        return;
    }
    gWatchdogStopRequested.store(true, std::memory_order_release);
    if (gWatchdogThread.joinable()) {
        gWatchdogThread.join();
    }
    WriteLine(LogSeverity::Info, "Session", shutdownReason);
    std::lock_guard<std::mutex> lockGuard(gLogWriteMutex);
    if (gLogFileHandle != nullptr) {
        std::fflush(gLogFileHandle);
        std::fclose(gLogFileHandle);
        gLogFileHandle = nullptr;
    }
#ifndef _WIN32
    gCrashFd = -1;
#endif
}

void RuntimeLogger::WriteLine(const LogSeverity severity,
                              const std::string_view component,
                              const std::string_view message) noexcept {
    char timeBuf[64]{};
    FormatTimestamp(timeBuf, sizeof(timeBuf));

    std::lock_guard<std::mutex> lockGuard(gLogWriteMutex);
    if (gLogFileHandle != nullptr) {
        std::fprintf(gLogFileHandle, "[%s] [%s] [%.*s] %.*s\n",
                     timeBuf,
                     SeverityTag(severity),
                     static_cast<int>(component.size()), component.data(),
                     static_cast<int>(message.size()), message.data());
        std::fflush(gLogFileHandle);
    }
    if (severity == LogSeverity::Error || severity == LogSeverity::Freeze || severity == LogSeverity::Fatal) {
        std::fprintf(stderr, "[%s] [%s] [%.*s] %.*s\n",
                     timeBuf,
                     SeverityTag(severity),
                     static_cast<int>(component.size()), component.data(),
                     static_cast<int>(message.size()), message.data());
    }
}

void RuntimeLogger::RecordFrameHeartbeat(const std::uint8_t screenStateCode,
                                         const char* phaseLabel) noexcept {
    gLastScreenCode.store(screenStateCode, std::memory_order_relaxed);
    gLastPhaseLabel.store(phaseLabel != nullptr ? phaseLabel : "Unknown", std::memory_order_relaxed);
    gLastHeartbeatEpochMs.store(CurrentSteadyMillis(), std::memory_order_release);
}

void RuntimeLogger::ReportFrameSpikeIfSlow(const float deltaSeconds,
                                           const std::uint8_t screenStateCode) noexcept {
    if (deltaSeconds >= kSlowFrameSpikeSeconds) {
        char spikeMsg[128]{};
        std::snprintf(spikeMsg, sizeof(spikeMsg),
                      "Slow frame detected: %.0f ms (screen=%u)",
                      static_cast<double>(deltaSeconds * 1000.0F),
                      static_cast<unsigned int>(screenStateCode));
        WriteLine(LogSeverity::Warning, "FrameTimer", spikeMsg);
    }
}

const char* RuntimeLogger::GetActiveLogPath() noexcept {
    return gActiveLogPath.c_str();
}

} // namespace PixelDesk
