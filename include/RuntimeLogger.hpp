#pragma once

#include <atomic>
#include <cstdint>
#include <string_view>

namespace PixelDesk {

// EN: Severity levels for persistent runtime diagnostics and freeze/crash logging
// ES: Niveles de severidad para diagnóstico persistente y registro de bloqueos/fallos
enum class LogSeverity : std::uint8_t {
    Info = 0,
    Warning = 1,
    Error = 2,
    Freeze = 3,
    Fatal = 4
};

// EN: Thread-safe persistent logger with crash signal handlers and main-loop freeze watchdog
// ES: Registrador persistente seguro entre hilos con manejadores de crash y detector de congelamiento
class RuntimeLogger {
public:
    // EN: Open log file (logs/supersupport_runtime.log), install crash handlers, and start watchdog
    // ES: Abre el archivo de log, instala manejadores de fallos e inicia el watchdog de congelamiento
    static void Initialize(std::string_view logFilePath = "logs/supersupport_runtime.log") noexcept;

    // EN: Stop watchdog cleanly, record final shutdown reason, and flush/close log file
    // ES: Detiene el watchdog limpiamente, registra motivo de cierre y vacía/cierra el archivo
    static void Shutdown(std::string_view shutdownReason = "Normal shutdown") noexcept;

    // EN: Write a timestamped diagnostic line immediately flushed to disk
    // ES: Escribe una línea de diagnóstico con marca de tiempo y volcado inmediato a disco
    static void WriteLine(LogSeverity severity, std::string_view component, std::string_view message) noexcept;

    // EN: Update main-thread frame heartbeat and current phase/screen for freeze diagnostics
    // ES: Actualiza el latido del hilo principal y la fase/pantalla actual para diagnosticar bloqueos
    static void RecordFrameHeartbeat(std::uint8_t screenStateCode, const char* phaseLabel) noexcept;

    // EN: Report a frame-time spike if a single iteration exceeded the threshold
    // ES: Reporta un pico de latencia si un solo fotograma superó el umbral permitido
    static void ReportFrameSpikeIfSlow(float deltaSeconds, std::uint8_t screenStateCode) noexcept;

    // EN: Return the active log file path on disk
    // ES: Retorna la ruta activa del archivo de log en disco
    [[nodiscard]] static const char* GetActiveLogPath() noexcept;
};

} // namespace PixelDesk
