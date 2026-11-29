#pragma once

#include "Types.hpp"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <mutex>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

// EN: Forward declarations for llama.cpp C API handles when ENABLE_LLAMA_CPP is active
// ES: Declaraciones adelantadas de manejadores de llama.cpp cuando ENABLE_LLAMA_CPP está activo
struct llama_model;
struct llama_context;

namespace PixelDesk {

// EN: Context window, circular history, and sampling constants for local LLM inference
// ES: Constantes de ventana de contexto, historial circular y muestreo para inferencia local
inline constexpr int kAiContextTokens = 1536;
inline constexpr int kAiMaxResponseTokens = 180;
inline constexpr int kAiWorkerThreads = 4;
inline constexpr std::size_t kAiMaxHistoryTurns = 8;
inline constexpr int kAiMinPatienceDelta = -25;
inline constexpr int kAiMaxPatienceDelta = 25;

// EN: Semantic intent recognized from the player's latest chat message
// ES: Intención semántica reconocida del último mensaje de chat del jugador
enum class PlayerMessageIntent {
    GeneralUpdate = 0,
    Greeting,
    EmpathyApology,
    InfoQuestion,
    HoldWait,
    ActionConfirmation,
    FarewellClosing,
    RudeDismissive
};

// EN: Dynamic customer profile and operational ticket state injected into the System Prompt
// ES: Perfil dinámico del cliente y estado operativo del ticket inyectado en el System Prompt
struct CustomerProfileContext {
    int ticketIdentifier{0};
    std::string agentName;
    std::string customerName;
    std::string customerRole;
    std::string serviceCategory;
    std::string orderCode;
    std::string locationName;
    std::string unitIdentifier;
    std::string personalityTrait;
    std::string problemSummary;
    std::string expectedSolutionHint;
    std::string appliedActionLabel;
    bool actionAlreadyApplied{false};
    bool actionMatchedRequired{false};
    bool gpsDesynced{false};
    bool isPhoneCall{false};
    bool isCallPickup{false};
    int angerLevel{0};
    int patienceTolerance{75};
    GameLanguage language{GameLanguage::Spanish};
    ServiceVertical serviceVertical{ServiceVertical::DeliveryCare};
    CustomerMood mood{CustomerMood::Worried};
    ContactCondition condition{ContactCondition::Honest};
    std::uint8_t spamSubKind{0};
    bool realMode{false};
};

// EN: Single turn inside the circular conversation history buffer
// ES: Turno individual dentro del buffer circular de historial de conversación
struct ConversationTurn {
    std::string speakerRole;
    std::string messageText;
};

// EN: Structured JSON response returned by the local AI to update game state
// ES: Respuesta JSON estructurada devuelta por la IA local para actualizar el estado del juego
struct CustomerAiResponse {
    int ticketIdentifier{0};
    std::string dialogueText;
    int patienceDelta{0};
    bool isResolved{false};
    bool usedFallback{false};
};

// EN: Asynchronous 100% offline conversational AI engine powered by llama.cpp C API
// ES: Motor de IA conversacional asíncrono 100% offline impulsado por la API C de llama.cpp
class CustomerAI {
public:
    // EN: Initialize background worker and attempt to load the local GGUF model
    // ES: Inicializa el hilo de fondo e intenta cargar el modelo GGUF local
    explicit CustomerAI(std::string modelFilePath);

    // EN: Gracefully stop background worker and release llama.cpp resources (RAII)
    // ES: Detiene ordenadamente el hilo de fondo y libera recursos de llama.cpp (RAII)
    ~CustomerAI();

    CustomerAI(const CustomerAI&) = delete;
    CustomerAI& operator=(const CustomerAI&) = delete;

    // EN: Enqueue an asynchronous inference request without blocking the render loop
    // ES: Encola una solicitud de inferencia asíncrona sin bloquear el bucle de renderizado
    void RequestReplyAsync(CustomerProfileContext profileContext,
                           std::span<const ConversationTurn> recentHistory,
                           std::string playerMessage);

    // EN: Non-blocking poll for a completed NPC response; returns true if one was popped
    // ES: Consulta no bloqueante por una respuesta lista; retorna true si se extrajo una
    [[nodiscard]] bool PollCompletedResponse(CustomerAiResponse& outResponse);

    // EN: Check whether the local GGUF model was successfully loaded into memory
    // ES: Verifica si el modelo GGUF local se cargó correctamente en memoria
    [[nodiscard]] bool IsModelLoaded() const noexcept { return modelLoaded_.load(); }

    // EN: Check whether a background inference job is currently running or queued
    // ES: Verifica si hay una inferencia en curso o encolada en segundo plano
    [[nodiscard]] bool IsInferencePending() const noexcept { return pendingCount_.load() > 0; }

    // EN: Classify the player's message intent for context-aware replies
    // ES: Clasifica la intención del mensaje del jugador para respuestas con contexto
    [[nodiscard]] static PlayerMessageIntent AnalyzePlayerIntent(std::string_view playerMessage);

    // EN: Compute dynamic mood transition from contact condition and player interaction
    // ES: Calcula la transición dinámica de humor según la condición del contacto y la interacción
    [[nodiscard]] static CustomerMood ComputeNextMoodFromInteraction(
        ContactCondition condition,
        CustomerMood currentMood,
        PlayerMessageIntent playerIntent,
        bool actionAlreadyApplied,
        bool actionMatchedRequired) noexcept;

    // EN: Evaluate whether a contact closes the chat (impatience, dissatisfaction, or accidental tap)
    // ES: Evalúa si el contactador cierra el chat (impaciencia, insatisfacción o cierre sin querer)
    [[nodiscard]] static ChatClosureReason EvaluateCallerChatClosure(
        ContactCondition condition,
        CustomerMood mood,
        int patienceDelta,
        float remainingSlaSeconds,
        bool isResolved,
        int randomRollPercent) noexcept;

    // EN: Build the ChatML system prompt injecting profile, ticket state, and message intent
    // ES: Construye el prompt de sistema ChatML inyectando perfil, estado e intención
    [[nodiscard]] static std::string BuildSystemPrompt(
        const CustomerProfileContext& profileContext,
        PlayerMessageIntent detectedIntent = PlayerMessageIntent::GeneralUpdate);

    // EN: Parse strict JSON output ("dialogo", "delta_paciencia", "resuelto") with safe fallback
    // ES: Parsea salida JSON estricta ("dialogo", "delta_paciencia", "resuelto") con respaldo seguro
    [[nodiscard]] static CustomerAiResponse ParseStructuredJson(
        std::string_view rawOutput,
        const CustomerProfileContext& profileContext,
        std::string_view playerMessage);

    // EN: Check whether generated text breaks caller role, echoes the player, or repeats
    // ES: Verifica si el texto generado rompe el rol, repite al jugador o repite respuestas
    [[nodiscard]] static bool IsInvalidCustomerReply(
        std::string_view replyText,
        const std::deque<ConversationTurn>& recentHistory,
        std::string_view playerMessage = {});

    // EN: Return the GBNF grammar enforcing strict JSON output for llama.cpp sampling
    // ES: Retorna la gramática GBNF que fuerza salida JSON estricta en el muestreo
    [[nodiscard]] static constexpr std::string_view GetJsonGbnfGrammar() noexcept {
        return R"(
root   ::= "{" ws "\"dialogo\":" ws string "," ws "\"delta_paciencia\":" ws integer "," ws "\"resuelto\":" ws boolean ws "}"
ws     ::= [ \t\n]*
string ::= "\"" ( [^"\\] | "\\" ["\\/bfnrt] )* "\""
integer ::= "-"? [0-9]+
boolean ::= "true" | "false"
)";
    }

private:
    struct PendingInferenceJob {
        CustomerProfileContext profileContext;
        std::deque<ConversationTurn> circularHistory;
        std::string playerMessage;
    };

    std::string modelFilePath_;
    llama_model* llamaModel_{nullptr};
    llama_context* llamaContext_{nullptr};
    std::atomic<bool> modelLoaded_{false};
    std::atomic<int> pendingCount_{0};
    bool shutdownRequested_{false};

    std::mutex queueMutex_;
    std::condition_variable queueCondition_;
    std::deque<PendingInferenceJob> jobQueue_;

    std::mutex resultMutex_;
    std::deque<CustomerAiResponse> completedResponses_;

    std::thread workerThread_;

    // EN: Background thread loop processing queued inference jobs sequentially
    // ES: Bucle del hilo de fondo procesando trabajos de inferencia en secuencia
    void WorkerLoop();

    // EN: Load GGUF model via llama.cpp C API when ENABLE_LLAMA_CPP is compiled in
    // ES: Carga el modelo GGUF mediante la API C de llama.cpp cuando ENABLE_LLAMA_CPP está activo
    void InitializeModelBackend();
    void ReleaseModelBackend() noexcept;

    // EN: Execute synchronous inference for a single job on the worker thread
    // ES: Ejecuta la inferencia síncrona de un trabajo dentro del hilo trabajador
    [[nodiscard]] CustomerAiResponse ExecuteInference(const PendingInferenceJob& inferenceJob);

    // EN: Format full ChatML prompt with circular history trimmed to context budget
    // ES: Formatea el prompt ChatML completo con historial circular acotado al contexto
    [[nodiscard]] static std::string BuildChatMlPrompt(const PendingInferenceJob& inferenceJob);

    // EN: Deterministic offline fallback response when model is absent, leaks role, or repeats
    // ES: Respuesta de respaldo determinista si falta el modelo, rompe rol o repite
    [[nodiscard]] static CustomerAiResponse BuildSafeFallbackResponse(
        const CustomerProfileContext& profileContext,
        std::string_view playerMessage,
        const std::deque<ConversationTurn>& recentHistory = {});
};

} // namespace PixelDesk
