#include "CustomerAI.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <filesystem>
#include <iostream>
#include <utility>

#if defined(__has_include)
#if __has_include(<nlohmann/json.hpp>)
#include <nlohmann/json.hpp>
#define PIXEL_DESK_HAS_NLOHMANN_JSON 1
#endif
#endif

#ifdef ENABLE_LLAMA_CPP
#include "llama.h"
#endif

namespace PixelDesk {

namespace {

// EN: Normalize UTF-8 Spanish accents and ASCII uppercase to plain lowercase ASCII
// ES: Normaliza acentos UTF-8 del español y mayúsculas ASCII a minúsculas sin acento
[[nodiscard]] std::string ToLowerAscii(const std::string_view inputText) {
    std::string lowerResult;
    lowerResult.reserve(inputText.size());
    for (std::size_t charIndex = 0; charIndex < inputText.size(); ++charIndex) {
        const auto firstByte = static_cast<unsigned char>(inputText[charIndex]);
        if (firstByte == 0xC3U && (charIndex + 1) < inputText.size()) {
            const auto secondByte = static_cast<unsigned char>(inputText[charIndex + 1]);
            char mappedChar = '\0';
            switch (secondByte) {
                case 0xA1U: case 0x81U: mappedChar = 'a'; break; // á Á
                case 0xA9U: case 0x89U: mappedChar = 'e'; break; // é É
                case 0xADU: case 0x8DU: mappedChar = 'i'; break; // í Í
                case 0xB3U: case 0x93U: mappedChar = 'o'; break; // ó Ó
                case 0xBAU: case 0x9AU:
                case 0xBCU: case 0x9CU: mappedChar = 'u'; break; // ú Ú ü Ü
                case 0xB1U: case 0x91U: mappedChar = 'n'; break; // ñ Ñ
                default: break;
            }
            if (mappedChar != '\0') {
                lowerResult.push_back(mappedChar);
                ++charIndex;
                continue;
            }
        }
        if (firstByte == 0xC2U && (charIndex + 1) < inputText.size()) {
            const auto secondByte = static_cast<unsigned char>(inputText[charIndex + 1]);
            if (secondByte == 0xBFU || secondByte == 0xA1U) { // ¿ ¡
                ++charIndex;
                continue;
            }
        }
        lowerResult.push_back(static_cast<char>(std::tolower(firstByte)));
    }
    return lowerResult;
}

// EN: Strip punctuation and extra whitespace for echo comparison
// ES: Elimina puntuación y espacios extra para detectar ecos del mensaje del jugador
[[nodiscard]] std::string NormalizeForComparison(const std::string_view rawText) {
    const std::string lowered = ToLowerAscii(rawText);
    std::string cleanText;
    cleanText.reserve(lowered.size());
    for (const char character : lowered) {
        const auto unsignedChar = static_cast<unsigned char>(character);
        if (std::isalnum(unsignedChar) != 0) {
            cleanText.push_back(character);
        } else if (character == ' ' && !cleanText.empty() && cleanText.back() != ' ') {
            cleanText.push_back(' ');
        }
    }
    while (!cleanText.empty() && cleanText.back() == ' ') {
        cleanText.pop_back();
    }
    return cleanText;
}

// EN: Check whether any keyword from a span appears inside lowercase text
// ES: Verifica si alguna palabra clave de un span aparece dentro del texto en minúsculas
[[nodiscard]] bool ContainsAnyKeyword(const std::string_view lowerText,
                                      const std::span<const std::string_view> keywordList) noexcept {
    return std::ranges::any_of(keywordList, [lowerText](const std::string_view keyword) {
        return lowerText.find(keyword) != std::string_view::npos;
    });
}

// EN: Return concise guidance describing how the customer should react to the detected intent
// ES: Retorna una guía breve de cómo debe reaccionar el cliente ante la intención detectada
[[nodiscard]] std::string_view IntentGuidanceText(const PlayerMessageIntent detectedIntent) noexcept {
    switch (detectedIntent) {
        case PlayerMessageIntent::Greeting:
            return "El agente te saludo; responde el saludo y resume brevemente tu urgencia.";
        case PlayerMessageIntent::EmpathyApology:
            return "El agente mostro empatia o disculpa; agradece y pide avance concreto.";
        case PlayerMessageIntent::InfoQuestion:
            return "El agente pide datos o detalles; responde con tu orden, ubicacion o detalle exacto.";
        case PlayerMessageIntent::HoldWait:
            return "El agente pide un momento; expresa si puedes esperar segun tu enojo actual.";
        case PlayerMessageIntent::ActionConfirmation:
            return "El agente afirma que aplico o hara una solucion; valida segun ESTADO DEL SISTEMA.";
        case PlayerMessageIntent::FarewellClosing:
            return "El agente se despide o cierra; confirma si ya quedo todo bien o si falta algo.";
        case PlayerMessageIntent::RudeDismissive:
            return "El agente fue brusco o evasivo; responde molesto y exige una solucion real.";
        case PlayerMessageIntent::GeneralUpdate:
        default:
            return "Responde directamente al ultimo mensaje del agente manteniendo el hilo.";
    }
}

#ifndef PIXEL_DESK_HAS_NLOHMANN_JSON
// EN: Lightweight strict JSON field extractor when nlohmann/json header is unavailable
// ES: Extractor JSON estricto y ligero cuando nlohmann/json no está disponible
[[nodiscard]] bool ExtractJsonStringField(const std::string_view jsonText,
                                          const std::string_view fieldName,
                                          std::string& outValue) {
    const std::string quotedKey = "\"" + std::string(fieldName) + "\"";
    const std::size_t keyPosition = jsonText.find(quotedKey);
    if (keyPosition == std::string_view::npos) {
        return false;
    }

    const std::size_t colonPosition = jsonText.find(':', keyPosition + quotedKey.size());
    if (colonPosition == std::string_view::npos) {
        return false;
    }

    const std::size_t openQuote = jsonText.find('"', colonPosition + 1);
    if (openQuote == std::string_view::npos) {
        return false;
    }

    outValue.clear();
    bool escapeActive = false;
    for (std::size_t charIndex = openQuote + 1; charIndex < jsonText.size(); ++charIndex) {
        const char currentChar = jsonText[charIndex];
        if (escapeActive) {
            outValue.push_back(currentChar == 'n' ? ' ' : currentChar);
            escapeActive = false;
            continue;
        }
        if (currentChar == '\\') {
            escapeActive = true;
            continue;
        }
        if (currentChar == '"') {
            return true;
        }
        outValue.push_back(currentChar);
    }
    return false;
}

// EN: Extract an integer field from a JSON object substring
// ES: Extrae un campo entero desde una subcadena de objeto JSON
[[nodiscard]] bool ExtractJsonIntField(const std::string_view jsonText,
                                       const std::string_view fieldName,
                                       int& outInteger) {
    const std::string quotedKey = "\"" + std::string(fieldName) + "\"";
    const std::size_t keyPosition = jsonText.find(quotedKey);
    if (keyPosition == std::string_view::npos) {
        return false;
    }

    std::size_t valueStart = jsonText.find(':', keyPosition + quotedKey.size());
    if (valueStart == std::string_view::npos) {
        return false;
    }
    ++valueStart;
    while (valueStart < jsonText.size() &&
           std::isspace(static_cast<unsigned char>(jsonText[valueStart])) != 0) {
        ++valueStart;
    }

    std::size_t valueEnd = valueStart;
    if (valueEnd < jsonText.size() && jsonText[valueEnd] == '-') {
        ++valueEnd;
    }
    while (valueEnd < jsonText.size() &&
           std::isdigit(static_cast<unsigned char>(jsonText[valueEnd])) != 0) {
        ++valueEnd;
    }

    const char* beginPtr = jsonText.data() + valueStart;
    const char* endPtr = jsonText.data() + valueEnd;
    const auto parseResult = std::from_chars(beginPtr, endPtr, outInteger);
    return parseResult.ec == std::errc{};
}

// EN: Extract a boolean field from a JSON object substring
// ES: Extrae un campo booleano desde una subcadena de objeto JSON
[[nodiscard]] bool ExtractJsonBoolField(const std::string_view jsonText,
                                        const std::string_view fieldName,
                                        bool& outBoolean) {
    const std::string quotedKey = "\"" + std::string(fieldName) + "\"";
    const std::size_t keyPosition = jsonText.find(quotedKey);
    if (keyPosition == std::string_view::npos) {
        return false;
    }

    std::size_t valueStart = jsonText.find(':', keyPosition + quotedKey.size());
    if (valueStart == std::string_view::npos) {
        return false;
    }
    ++valueStart;
    while (valueStart < jsonText.size() &&
           std::isspace(static_cast<unsigned char>(jsonText[valueStart])) != 0) {
        ++valueStart;
    }

    if (jsonText.substr(valueStart, 4) == "true") {
        outBoolean = true;
        return true;
    }
    if (jsonText.substr(valueStart, 5) == "false") {
        outBoolean = false;
        return true;
    }
    return false;
}
#endif

} // namespace

CustomerAI::CustomerAI(std::string modelFilePath)
    : modelFilePath_(std::move(modelFilePath)) {
    // EN: Load GGUF model if available, then launch dedicated background worker thread
    // ES: Carga el modelo GGUF si está disponible y lanza el hilo trabajador de fondo
    InitializeModelBackend();
    workerThread_ = std::thread(&CustomerAI::WorkerLoop, this);
}

CustomerAI::~CustomerAI() {
    // EN: Signal shutdown and wake worker thread before joining and freeing llama.cpp
    // ES: Señala el cierre y despierta al hilo trabajador antes de esperar y liberar llama.cpp
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        shutdownRequested_ = true;
    }
    queueCondition_.notify_all();
    if (workerThread_.joinable()) {
        workerThread_.join();
    }
    ReleaseModelBackend();
}

void CustomerAI::InitializeModelBackend() {
#ifdef ENABLE_LLAMA_CPP
    if (!std::filesystem::exists(modelFilePath_)) {
        std::cerr << "[CustomerAI] Model file not found at: " << modelFilePath_
                  << " (using offline fallback).\n";
        modelLoaded_.store(false);
        return;
    }

    // EN: Suppress verbose llama.cpp tensor/graph logs in game console
    // ES: Silencia los logs detallados de tensores/grafos de llama.cpp en consola
    llama_log_set([](ggml_log_level level, const char* text, void*) {
        if (level >= GGML_LOG_LEVEL_ERROR && text != nullptr) {
            std::cerr << text;
        }
    }, nullptr);

    llama_backend_init();
    llama_model_params modelParams = llama_model_default_params();
    modelParams.n_gpu_layers = 0;

    llamaModel_ = llama_model_load_from_file(modelFilePath_.c_str(), modelParams);
    if (llamaModel_ == nullptr) {
        std::cerr << "[CustomerAI] Failed to load GGUF model: " << modelFilePath_ << "\n";
        modelLoaded_.store(false);
        return;
    }

    llama_context_params contextParams = llama_context_default_params();
    contextParams.n_ctx = kAiContextTokens;
    contextParams.n_threads = kAiWorkerThreads;
    contextParams.n_threads_batch = kAiWorkerThreads;

    llamaContext_ = llama_init_from_model(llamaModel_, contextParams);
    if (llamaContext_ == nullptr) {
        llama_model_free(llamaModel_);
        llamaModel_ = nullptr;
        modelLoaded_.store(false);
        return;
    }
    modelLoaded_.store(true);
#else
    modelLoaded_.store(false);
#endif
}

void CustomerAI::ReleaseModelBackend() noexcept {
#ifdef ENABLE_LLAMA_CPP
    if (llamaContext_ != nullptr) {
        llama_free(llamaContext_);
        llamaContext_ = nullptr;
    }
    if (llamaModel_ != nullptr) {
        llama_model_free(llamaModel_);
        llamaModel_ = nullptr;
    }
    if (modelLoaded_.load()) {
        llama_backend_free();
    }
#endif
    modelLoaded_.store(false);
}

void CustomerAI::RequestReplyAsync(CustomerProfileContext profileContext,
                                   const std::span<const ConversationTurn> recentHistory,
                                   std::string playerMessage) {
    // EN: Keep only the last kAiMaxHistoryTurns in a bounded circular buffer
    // ES: Conserva solo los últimos kAiMaxHistoryTurns en un buffer circular acotado
    PendingInferenceJob nextJob{};
    nextJob.profileContext = std::move(profileContext);
    nextJob.playerMessage = std::move(playerMessage);

    const std::size_t startOffset = (recentHistory.size() > kAiMaxHistoryTurns)
        ? (recentHistory.size() - kAiMaxHistoryTurns)
        : 0;
    for (std::size_t turnIndex = startOffset; turnIndex < recentHistory.size(); ++turnIndex) {
        nextJob.circularHistory.push_back(recentHistory[turnIndex]);
    }

    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        jobQueue_.push_back(std::move(nextJob));
        pendingCount_.fetch_add(1);
    }
    queueCondition_.notify_one();
}

bool CustomerAI::PollCompletedResponse(CustomerAiResponse& outResponse) {
    std::lock_guard<std::mutex> lockGuard(resultMutex_);
    if (completedResponses_.empty()) {
        return false;
    }
    outResponse = std::move(completedResponses_.front());
    completedResponses_.pop_front();
    return true;
}

void CustomerAI::WorkerLoop() {
    while (true) {
        PendingInferenceJob currentJob{};
        {
            std::unique_lock<std::mutex> uniqueLock(queueMutex_);
            queueCondition_.wait(uniqueLock, [this]() {
                return shutdownRequested_ || !jobQueue_.empty();
            });
            if (shutdownRequested_ && jobQueue_.empty()) {
                return;
            }
            currentJob = std::move(jobQueue_.front());
            jobQueue_.pop_front();
        }

        CustomerAiResponse response = ExecuteInference(currentJob);
        {
            std::lock_guard<std::mutex> resultLock(resultMutex_);
            completedResponses_.push_back(std::move(response));
        }
        pendingCount_.fetch_sub(1);
    }
}

PlayerMessageIntent CustomerAI::AnalyzePlayerIntent(const std::string_view playerMessage) {
    const std::string lowerInput = ToLowerAscii(playerMessage);

    static constexpr std::array<std::string_view, 7> kRudeKeywords = {
        "tonto", "idiota", "culpa tuya", "no puedo", "molest", "calla", "problema tuyo"
    };
    static constexpr std::array<std::string_view, 6> kFarewellKeywords = {
        "gracias por", "adios", "hasta luego", "nos vemos", "buen provecho", "cerrar el caso"
    };
    static constexpr std::array<std::string_view, 15> kActionKeywords = {
        "gps", "pin", "ruta", "reembols", "patrulla", "ambulancia", "reasign",
        "listo", "arregl", "actualiz", "solucion", "envie", "mande", "despach", "cancel"
    };
    static constexpr std::array<std::string_view, 12> kQuestionKeywords = {
        "?", "cual", "donde", "ubicacion", "direccion", "orden", "codigo",
        "confirma", "dime", "puedes", "numero", "que paso"
    };
    static constexpr std::array<std::string_view, 7> kHoldKeywords = {
        "espera", "momento", "segundo", "revisando", "verificando", "checando", "enseguida"
    };
    static constexpr std::array<std::string_view, 7> kEmpathyKeywords = {
        "perdon", "perdón", "lamento", "disculp", "entiendo", "comprendo", "siento mucho"
    };
    static constexpr std::array<std::string_view, 6> kGreetingKeywords = {
        "hola", "buen dia", "buenos dias", "buenas", "saludos", "que tal"
    };

    if (ContainsAnyKeyword(lowerInput, kRudeKeywords)) {
        return PlayerMessageIntent::RudeDismissive;
    }
    if (ContainsAnyKeyword(lowerInput, kFarewellKeywords)) {
        return PlayerMessageIntent::FarewellClosing;
    }
    if (ContainsAnyKeyword(lowerInput, kActionKeywords)) {
        return PlayerMessageIntent::ActionConfirmation;
    }
    if (ContainsAnyKeyword(lowerInput, kQuestionKeywords)) {
        return PlayerMessageIntent::InfoQuestion;
    }
    if (ContainsAnyKeyword(lowerInput, kHoldKeywords)) {
        return PlayerMessageIntent::HoldWait;
    }
    if (ContainsAnyKeyword(lowerInput, kEmpathyKeywords)) {
        return PlayerMessageIntent::EmpathyApology;
    }
    if (ContainsAnyKeyword(lowerInput, kGreetingKeywords)) {
        return PlayerMessageIntent::Greeting;
    }
    return PlayerMessageIntent::GeneralUpdate;
}

std::string CustomerAI::BuildSystemPrompt(const CustomerProfileContext& profileContext,
                                          const PlayerMessageIntent detectedIntent) {
    std::string promptText;
    promptText.reserve(1280);
    promptText.append("ROL OBLIGATORIO: NO eres un asistente ni das soporte. Eres ");
    promptText.append(profileContext.customerName);
    promptText.append(" (");
    promptText.append(profileContext.customerRole);
    promptText.append("), la persona afectada que NECESITA AYUDA urgente. El usuario es el operador de soporte");
    if (!profileContext.agentName.empty()) {
        promptText.append(" (");
        promptText.append(profileContext.agentName);
        promptText.append(")");
    }
    promptText.append(". PROHIBIDO decir 'en que puedo ayudarte', 'como puedo ayudarte' o ofrecer ayuda. "
                      "Habla en primera persona pidiendo o respondiendo sobre tu caso. Personalidad: ");
    promptText.append(profileContext.personalityTrait);
    if (!profileContext.serviceCategory.empty()) {
        promptText.append(". Servicio: ");
        promptText.append(profileContext.serviceCategory);
    }
    if (!profileContext.orderCode.empty()) {
        promptText.append(" | Orden/Caso: ");
        promptText.append(profileContext.orderCode);
    }
    if (!profileContext.locationName.empty()) {
        promptText.append(" | Ubicacion: ");
        promptText.append(profileContext.locationName);
    }
    if (!profileContext.unitIdentifier.empty()) {
        promptText.append(" | Unidad: ");
        promptText.append(profileContext.unitIdentifier);
    }
    promptText.append(". Tu problema: ");
    promptText.append(profileContext.problemSummary);
    promptText.append(". Solucion que necesitas: ");
    promptText.append(profileContext.expectedSolutionHint);

    // EN: Ground the LLM in real game state so it never hallucinates unapplied actions
    // ES: Ancla al LLM en el estado real del juego para evitar alucinar acciones no aplicadas
    if (profileContext.actionAlreadyApplied && profileContext.actionMatchedRequired) {
        promptText.append(". ESTADO DEL SISTEMA: El operador YA aplico la solucion correcta (");
        promptText.append(profileContext.appliedActionLabel);
        promptText.append(").");
    } else if (profileContext.actionAlreadyApplied) {
        promptText.append(". ESTADO DEL SISTEMA: El operador aplico (");
        promptText.append(profileContext.appliedActionLabel);
        promptText.append("), pero tu problema aun no se resuelve.");
    } else {
        promptText.append(". ESTADO DEL SISTEMA: El operador aun no ha resuelto tu problema.");
    }

    if (profileContext.gpsDesynced) {
        promptText.append(" Tu GPS sigue desincronizado.");
    }

    if (profileContext.isPhoneCall) {
        if (profileContext.isCallPickup) {
            promptText.append(" MODO LLAMADA TELEFONICA: Acabas de contestar la llamada entrante del operador. "
                              "Contesta el telefono ('Alo?', 'Si, hola?') y explica rapido tu urgencia.");
        } else {
            promptText.append(" MODO LLAMADA TELEFONICA EN VIVO: Estas hablando por telefono con el operador. "
                              "Responde con tono hablado natural ('Si, te escucho', 'Mira...') sobre tu caso.");
        }
    }

    promptText.append(" Enojo (0-100): ");
    promptText.append(std::to_string(profileContext.angerLevel));
    promptText.append(", tolerancia: ");
    promptText.append(std::to_string(profileContext.patienceTolerance));
    promptText.append(". Guia: ");
    promptText.append(IntentGuidanceText(detectedIntent));
    promptText.append(" Responde directo al ultimo mensaje del operador en espanol (1-2 frases cortas, sin repetir) "
                      "y devuelve SOLO JSON valido: "
                      "\"dialogo\" (string), \"delta_paciencia\" (int -20..20), \"resuelto\" (bool).");
    return promptText;
}

std::string CustomerAI::BuildChatMlPrompt(const PendingInferenceJob& inferenceJob) {
    const PlayerMessageIntent detectedIntent = AnalyzePlayerIntent(inferenceJob.playerMessage);
    std::string chatPrompt;
    chatPrompt.reserve(2048);
    chatPrompt.append("<|im_start|>system\n");
    chatPrompt.append(BuildSystemPrompt(inferenceJob.profileContext, detectedIntent));
    chatPrompt.append("<|im_end|>\n");

    // EN: 1-shot example locks the 0.5B model into the caller role needing help
    // ES: Ejemplo 1-shot fija al modelo 0.5B en el rol de cliente que necesita ayuda
    chatPrompt.append("<|im_start|>user\nDime que necesitas.<|im_end|>\n");
    chatPrompt.append("<|im_start|>assistant\n"
                      "{\"dialogo\":\"Necesito que resuelvas mi problema urgente, por favor.\","
                      "\"delta_paciencia\":2,\"resuelto\":false}<|im_end|>\n");

    for (const ConversationTurn& turnItem : inferenceJob.circularHistory) {
        chatPrompt.append("<|im_start|>");
        chatPrompt.append(turnItem.speakerRole);
        chatPrompt.append("\n");
        chatPrompt.append(turnItem.messageText);
        chatPrompt.append("<|im_end|>\n");
    }

    // EN: Append latest player message only if not already the final user turn in history
    // ES: Agrega el último mensaje del jugador solo si no es ya el último turno user del historial
    const bool alreadyLastUserTurn = !inferenceJob.circularHistory.empty() &&
                                     inferenceJob.circularHistory.back().speakerRole == "user" &&
                                     inferenceJob.circularHistory.back().messageText == inferenceJob.playerMessage;
    if (!alreadyLastUserTurn) {
        chatPrompt.append("<|im_start|>user\n");
        chatPrompt.append(inferenceJob.playerMessage);
        chatPrompt.append("<|im_end|>\n");
    }
    chatPrompt.append("<|im_start|>assistant\n");
    return chatPrompt;
}

CustomerAiResponse CustomerAI::ExecuteInference(const PendingInferenceJob& inferenceJob) {
#ifdef ENABLE_LLAMA_CPP
    if (modelLoaded_.load() && llamaContext_ != nullptr && llamaModel_ != nullptr) {
        const std::string fullPrompt = BuildChatMlPrompt(inferenceJob);
        const llama_vocab* vocabPtr = llama_model_get_vocab(llamaModel_);

        // EN: Tokenize prompt into a contiguous vector sized to context budget
        // ES: Tokeniza el prompt en un vector contiguo ajustado al presupuesto de contexto
        std::vector<llama_token> promptTokens(static_cast<std::size_t>(kAiContextTokens));
        const int tokenCount = llama_tokenize(
            vocabPtr, fullPrompt.c_str(), static_cast<int>(fullPrompt.size()),
            promptTokens.data(), static_cast<int>(promptTokens.size()), true, true);

        if (tokenCount > 0 && tokenCount < kAiContextTokens - kAiMaxResponseTokens) {
            promptTokens.resize(static_cast<std::size_t>(tokenCount));
            llama_memory_clear(llama_get_memory(llamaContext_), true);

            llama_batch promptBatch = llama_batch_get_one(promptTokens.data(), tokenCount);
            if (llama_decode(llamaContext_, promptBatch) == 0) {
                llama_sampler_chain_params chainParams = llama_sampler_chain_default_params();
                llama_sampler* samplerChain = llama_sampler_chain_init(chainParams);

                // EN: Constrain generation with strict JSON GBNF grammar
                // ES: Restringe la generación con gramática GBNF JSON estricta
                const std::string_view grammarText = GetJsonGbnfGrammar();
                llama_sampler_chain_add(
                    samplerChain,
                    llama_sampler_init_grammar(vocabPtr, grammarText.data(), "root"));
                llama_sampler_chain_add(samplerChain, llama_sampler_init_top_p(0.90F, 1));
                llama_sampler_chain_add(samplerChain, llama_sampler_init_temp(0.55F));
                llama_sampler_chain_add(samplerChain, llama_sampler_init_dist(LLAMA_DEFAULT_SEED));

                std::string generatedJson;
                generatedJson.reserve(256);

                for (int stepIndex = 0; stepIndex < kAiMaxResponseTokens; ++stepIndex) {
                    const llama_token nextToken = llama_sampler_sample(samplerChain, llamaContext_, -1);
                    if (llama_vocab_is_eog(vocabPtr, nextToken)) {
                        break;
                    }

                    char pieceBuffer[128]{};
                    const int pieceBytes = llama_token_to_piece(
                        vocabPtr, nextToken, pieceBuffer, sizeof(pieceBuffer), 0, true);
                    if (pieceBytes > 0) {
                        generatedJson.append(pieceBuffer, static_cast<std::size_t>(pieceBytes));
                    }

                    llama_token singleToken = nextToken;
                    llama_batch stepBatch = llama_batch_get_one(&singleToken, 1);
                    if (llama_decode(llamaContext_, stepBatch) != 0) {
                        break;
                    }
                }

                llama_sampler_free(samplerChain);
                CustomerAiResponse parsedResponse = ParseStructuredJson(
                    generatedJson, inferenceJob.profileContext, inferenceJob.playerMessage);
                if (!parsedResponse.usedFallback &&
                    IsInvalidCustomerReply(parsedResponse.dialogueText,
                                           inferenceJob.circularHistory,
                                           inferenceJob.playerMessage)) {
                    return BuildSafeFallbackResponse(
                        inferenceJob.profileContext,
                        inferenceJob.playerMessage,
                        inferenceJob.circularHistory);
                }
                return parsedResponse;
            }
        }
    }
#endif

    // EN: Use deterministic offline contextual fallback when GGUF model is not loaded
    // ES: Usa respaldo contextual determinista offline cuando el modelo GGUF no está cargado
    return BuildSafeFallbackResponse(
        inferenceJob.profileContext, inferenceJob.playerMessage, inferenceJob.circularHistory);
}

CustomerAiResponse CustomerAI::ParseStructuredJson(
    const std::string_view rawOutput,
    const CustomerProfileContext& profileContext,
    const std::string_view playerMessage) {
    // EN: Trim surrounding text outside outermost JSON braces before parsing
    // ES: Recorta texto externo fuera de las llaves JSON más externas antes de parsear
    const std::size_t openBrace = rawOutput.find('{');
    const std::size_t closeBrace = rawOutput.rfind('}');
    if (openBrace == std::string_view::npos || closeBrace == std::string_view::npos ||
        closeBrace <= openBrace) {
        return BuildSafeFallbackResponse(profileContext, playerMessage);
    }

    const std::string_view jsonSlice = rawOutput.substr(openBrace, closeBrace - openBrace + 1);
    const PlayerMessageIntent detectedIntent = AnalyzePlayerIntent(playerMessage);
    const bool allowAutoResolve = profileContext.actionMatchedRequired ||
                                  detectedIntent == PlayerMessageIntent::ActionConfirmation ||
                                  detectedIntent == PlayerMessageIntent::FarewellClosing;

#ifdef PIXEL_DESK_HAS_NLOHMANN_JSON
    const nlohmann::json parsedDoc = nlohmann::json::parse(jsonSlice, nullptr, false);
    if (!parsedDoc.is_discarded() &&
        parsedDoc.contains("dialogo") && parsedDoc["dialogo"].is_string() &&
        parsedDoc.contains("delta_paciencia") && parsedDoc["delta_paciencia"].is_number_integer() &&
        parsedDoc.contains("resuelto") && parsedDoc["resuelto"].is_boolean()) {
        CustomerAiResponse response{};
        response.ticketIdentifier = profileContext.ticketIdentifier;
        response.dialogueText = parsedDoc["dialogo"].get<std::string>();
        response.patienceDelta = std::clamp(
            parsedDoc["delta_paciencia"].get<int>(), kAiMinPatienceDelta, kAiMaxPatienceDelta);
        response.isResolved = parsedDoc["resuelto"].get<bool>() && allowAutoResolve;
        response.usedFallback = false;
        return response;
    }
#else
    std::string extractedDialogue;
    int extractedPatienceDelta = 0;
    bool extractedResolved = false;

    if (ExtractJsonStringField(jsonSlice, "dialogo", extractedDialogue) &&
        ExtractJsonIntField(jsonSlice, "delta_paciencia", extractedPatienceDelta) &&
        ExtractJsonBoolField(jsonSlice, "resuelto", extractedResolved) &&
        !extractedDialogue.empty()) {
        CustomerAiResponse response{};
        response.ticketIdentifier = profileContext.ticketIdentifier;
        response.dialogueText = std::move(extractedDialogue);
        response.patienceDelta = std::clamp(
            extractedPatienceDelta, kAiMinPatienceDelta, kAiMaxPatienceDelta);
        response.isResolved = extractedResolved && allowAutoResolve;
        response.usedFallback = false;
        return response;
    }
#endif

    return BuildSafeFallbackResponse(profileContext, playerMessage);
}

bool CustomerAI::IsInvalidCustomerReply(const std::string_view replyText,
                                        const std::deque<ConversationTurn>& recentHistory,
                                        const std::string_view playerMessage) {
    if (replyText.size() < 10) {
        return true;
    }

    const std::string lowerReply = ToLowerAscii(replyText);
    const std::string cleanReply = NormalizeForComparison(replyText);

    // EN: Reject replies that simply echo what the player just wrote (e.g. "¿Cómo te llamas?")
    // ES: Rechaza respuestas que simplemente repiten lo que escribió el jugador
    if (!playerMessage.empty()) {
        const std::string cleanPlayer = NormalizeForComparison(playerMessage);
        if (!cleanPlayer.empty() && cleanReply == cleanPlayer) {
            return true;
        }
    }

    // EN: Reject replies where the 0.5B LLM flips into a helpful support assistant or claims to be the operator
    // ES: Rechaza respuestas donde el LLM 0.5B cambia al rol de asistente o dice ser el operador
    static constexpr std::array<std::string_view, 22> kAssistantLeakPhrases = {
        "en que puedo", "como puedo ayudar", "en que te puedo ayudar",
        "para poder ayudarte", "para ayudarte", "puedo ayudarte",
        "quiero ayudarte", "en que te ayudo", "como te ayudo",
        "puedo asistirte", "estoy aqui para ayudar", "necesitas ayuda",
        "soy un asistente", "soy una ia", "con mucho gusto te ayudo",
        "dime en que", "soy el operador", "operador de soporte",
        "soy agente", "soy el agente", "soy soporte", "soy de soporte"
    };
    if (ContainsAnyKeyword(lowerReply, kAssistantLeakPhrases)) {
        return true;
    }

    // EN: Reject verbatim repetition of any recent assistant reply in the conversation
    // ES: Rechaza repetición exacta de cualquier respuesta reciente del cliente
    for (const ConversationTurn& turnItem : recentHistory) {
        if (turnItem.speakerRole == "assistant" &&
            NormalizeForComparison(turnItem.messageText) == cleanReply) {
            return true;
        }
    }
    return false;
}

CustomerAiResponse CustomerAI::BuildSafeFallbackResponse(
    const CustomerProfileContext& profileContext,
    const std::string_view playerMessage,
    const std::deque<ConversationTurn>& recentHistory) {
    const PlayerMessageIntent detectedIntent = AnalyzePlayerIntent(playerMessage);
    const std::string lowerInput = ToLowerAscii(playerMessage);
    const std::string orderTag = profileContext.orderCode.empty()
        ? "mi caso"
        : ("el caso " + profileContext.orderCode);
    const std::string locationTag = profileContext.locationName.empty()
        ? "mi ubicacion"
        : profileContext.locationName;

    int assistantTurns = 0;
    for (const ConversationTurn& turnItem : recentHistory) {
        if (turnItem.speakerRole == "assistant") {
            ++assistantTurns;
        }
    }
    const bool alternateVariant = (assistantTurns % 2) == 1;

    CustomerAiResponse response{};
    response.ticketIdentifier = profileContext.ticketIdentifier;
    response.usedFallback = true;

    // EN: Natural spoken phone pickup line when the player dials the caller
    // ES: Respuesta hablada natural al contestar la llamada telefónica del jugador
    if (profileContext.isPhoneCall && profileContext.isCallPickup) {
        response.dialogueText = "Alo? Si, hablo de " + orderTag + "! Que bueno que me llaman, sigo en " +
                                locationTag + " con este problema: " + profileContext.problemSummary;
        response.patienceDelta = 6;
        response.isResolved = false;
        return response;
    }

    // EN: Topic-specific recognition so replies react directly to what the player wrote
    // ES: Reconocimiento por tema para responder directo a lo que escribió el jugador
    static constexpr std::array<std::string_view, 6> kIdentityKeywords = {
        "como te llamas", "tu nombre", "quien eres", "cual es tu nombre", "quien habla", "eres tu"
    };
    static constexpr std::array<std::string_view, 6> kCasualKeywords = {
        "comer", "hambre", "almuerzo", "cena", "como estas", "todo bien"
    };
    static constexpr std::array<std::string_view, 4> kCountKeywords = {
        "cuantos", "cuántos", "cuantas", "cuántas"
    };
    static constexpr std::array<std::string_view, 6> kVehicleKeywords = {
        "auto", "carro", "coche", "moto", "vehiculo", "vehículo"
    };
    static constexpr std::array<std::string_view, 5> kAckKeywords = {
        "ok", "vale", "voy", "entendido", "claro"
    };

    if (detectedIntent == PlayerMessageIntent::RudeDismissive) {
        response.dialogueText = alternateVariant
            ? ("Por favor no me ignores, necesito ayuda real con " + orderTag + " en " + locationTag + "!")
            : ("Oye, necesito una solucion real para " + orderTag + ", no excusas. Por favor revisalo ya.");
        response.patienceDelta = -12;
        response.isResolved = false;
        return response;
    }

    if (detectedIntent == PlayerMessageIntent::ActionConfirmation) {
        if (profileContext.actionAlreadyApplied && !profileContext.actionMatchedRequired) {
            response.dialogueText = "Veo que aplicaste " + profileContext.appliedActionLabel +
                                    ", pero el problema sigue en " + locationTag +
                                    ". Necesito: " + profileContext.expectedSolutionHint + ".";
            response.patienceDelta = -2;
            response.isResolved = false;
            return response;
        }
        response.dialogueText = "Perfecto! Ya veo la actualizacion en " + orderTag +
                                ". Muchas gracias" +
                                (profileContext.agentName.empty() ? "!" : (", " + profileContext.agentName + "!"));
        response.patienceDelta = 15;
        response.isResolved = true;
        return response;
    }

    if (ContainsAnyKeyword(lowerInput, kIdentityKeywords)) {
        response.dialogueText = "Soy " + profileContext.customerName + " (" +
                                profileContext.customerRole + "), estoy con " + orderTag +
                                (profileContext.locationName.empty() ? "" : (" en " + locationTag)) +
                                ". Por favor ayudame!";
        response.patienceDelta = 3;
        response.isResolved = false;
        return response;
    }

    if (ContainsAnyKeyword(lowerInput, kCasualKeywords)) {
        response.dialogueText = "Ahora mismo no puedo pensar en eso, estoy con " + orderTag +
                                " en " + locationTag + ". Puedes ayudarme con " +
                                profileContext.expectedSolutionHint + "?";
        response.patienceDelta = -1;
        response.isResolved = false;
        return response;
    }

    if (ContainsAnyKeyword(lowerInput, kCountKeywords)) {
        if (profileContext.serviceCategory == "Burglary" ||
            profileContext.serviceCategory == "Medical" ||
            profileContext.serviceCategory == "Traffic") {
            response.dialogueText = "Por ahora solo veo a una persona cerca de " + locationTag +
                                    ", pero estoy nervioso. Puedes enviar ayuda ya?";
        } else {
            response.dialogueText = "Es un solo pedido (" + orderTag + ") para " + locationTag +
                                    ", pero sigue con el problema: " + profileContext.problemSummary;
        }
        response.patienceDelta = 3;
        response.isResolved = false;
        return response;
    }

    if (ContainsAnyKeyword(lowerInput, kVehicleKeywords)) {
        if (profileContext.serviceCategory == "Burglary" ||
            profileContext.serviceCategory == "Medical" ||
            profileContext.serviceCategory == "Traffic") {
            response.dialogueText = "No necesito un auto cualquiera, necesito que despaches una unidad oficial a " +
                                    locationTag + " para " + orderTag + "!";
        } else {
            response.dialogueText = "El vehiculo asignado a " + orderTag +
                                    (profileContext.unitIdentifier.empty() ? "" : (" (" + profileContext.unitIdentifier + ")")) +
                                    " sigue sin avanzar hacia " + locationTag + ".";
        }
        response.patienceDelta = 2;
        response.isResolved = false;
        return response;
    }

    if (detectedIntent == PlayerMessageIntent::InfoQuestion) {
        response.dialogueText = alternateVariant
            ? ("Te confirmo los datos de " + orderTag + ": estoy en " + locationTag +
               " y necesito " + profileContext.expectedSolutionHint + ".")
            : ("Es " + orderTag + " en " + locationTag +
               (profileContext.unitIdentifier.empty() ? "" : (" (unidad " + profileContext.unitIdentifier + ")")) +
               ". El detalle es: " + profileContext.problemSummary);
        response.patienceDelta = 4;
        response.isResolved = false;
        return response;
    }

    if (detectedIntent == PlayerMessageIntent::HoldWait) {
        response.dialogueText = (profileContext.angerLevel >= 60)
            ? "Esta bien, pero llevo rato esperando en " + locationTag + ". Apurate por favor."
            : "Claro, aqui espero atento mientras revisas " + orderTag + ".";
        response.patienceDelta = (profileContext.angerLevel >= 60) ? -4 : 3;
        response.isResolved = false;
        return response;
    }

    if (detectedIntent == PlayerMessageIntent::EmpathyApology) {
        response.dialogueText = "Gracias por entender! Por favor ayudame con " + orderTag +
                                " en " + locationTag + ".";
        response.patienceDelta = 8;
        response.isResolved = false;
        return response;
    }

    if (detectedIntent == PlayerMessageIntent::Greeting) {
        response.dialogueText = "Hola" +
                                (profileContext.agentName.empty() ? "" : (" " + profileContext.agentName)) +
                                "! Necesito tu ayuda urgente con " + orderTag + ": " + profileContext.problemSummary;
        response.patienceDelta = 6;
        response.isResolved = false;
        return response;
    }

    if (detectedIntent == PlayerMessageIntent::FarewellClosing) {
        if (profileContext.actionAlreadyApplied && profileContext.actionMatchedRequired) {
            response.dialogueText = "Todo quedo excelente! Gracias por tu ayuda, hasta luego.";
            response.patienceDelta = 10;
            response.isResolved = true;
        } else {
            response.dialogueText = "Espera, antes de cerrar todavia necesito que resuelvas " + orderTag +
                                    ": " + profileContext.problemSummary;
            response.patienceDelta = -3;
            response.isResolved = false;
        }
        return response;
    }

    if (profileContext.actionAlreadyApplied && profileContext.actionMatchedRequired) {
        response.dialogueText = "Si, ya quedo resuelto " + orderTag + ". Gracias!";
        response.patienceDelta = 12;
        response.isResolved = true;
        return response;
    }

    if (ContainsAnyKeyword(lowerInput, kAckKeywords)) {
        response.dialogueText = "Gracias! Avisame por favor cuando hayas ejecutado la solucion para " +
                                orderTag + " en " + locationTag + ".";
        response.patienceDelta = 4;
        response.isResolved = false;
        return response;
    }

    response.dialogueText = alternateVariant
        ? ("Sigo aqui en " + locationTag + " esperando ayuda con " + orderTag +
           ". Puedes aplicar " + profileContext.expectedSolutionHint + "?")
        : ("Por favor ayudame con " + orderTag + " en " + locationTag +
           ": " + profileContext.problemSummary);
    response.patienceDelta = 2;
    response.isResolved = false;
    return response;
}

} // namespace PixelDesk
