#include "DialogueEngine.hpp"

#include <algorithm>
#include <utility>

namespace PixelDesk {

namespace {

// EN: Helper to select the localized line text for a dialogue node
// ES: Auxiliar para obtener el texto localizado de un nodo de diálogo
[[nodiscard]] const std::string& PickNodeText(const DialogueNode& node,
                                                const GameLanguage activeLanguage) noexcept {
    return (activeLanguage == GameLanguage::English) ? node.textEn : node.textEs;
}

} // namespace

void DialogueEngine::StartScene(std::vector<DialogueNode> nodes) {
    activeNodes_ = std::move(nodes);
    if (activeNodes_.empty()) {
        currentNodeIndex_ = -1;
        isActive_ = false;
        revealedCharacters_ = 0;
        typewriterTimer_ = 0.0F;
        return;
    }
    currentNodeIndex_ = 0;
    revealedCharacters_ = 0;
    typewriterTimer_ = 0.0F;
    isActive_ = true;
}

void DialogueEngine::Update(const float deltaSeconds, const GameLanguage activeLanguage) {
    const DialogueNode* node = GetCurrentNode();
    if (!isActive_ || node == nullptr) {
        return;
    }
    const std::size_t totalChars = PickNodeText(*node, activeLanguage).size();
    if (revealedCharacters_ >= totalChars) {
        return;
    }
    typewriterTimer_ += std::max(0.0F, deltaSeconds);
    const std::size_t targetChars = static_cast<std::size_t>(typewriterTimer_ * kCharactersPerSecond);
    revealedCharacters_ = std::min(totalChars, targetChars);
}

bool DialogueEngine::AdvanceOrSkipLine(const GameLanguage activeLanguage) {
    const DialogueNode* node = GetCurrentNode();
    if (!isActive_ || node == nullptr) {
        isActive_ = false;
        return false;
    }

    const std::size_t totalChars = PickNodeText(*node, activeLanguage).size();
    // EN: First click/press finishes typing the current line immediately
    // ES: El primer clic o tecla completa de inmediato el tipeo de la línea actual
    if (revealedCharacters_ < totalChars) {
        revealedCharacters_ = totalChars;
        return true;
    }

    // EN: Wait for the player to pick a reply if choices are present
    // ES: Si hay opciones de respuesta, espera a que el jugador elija una
    if (!node->choices.empty()) {
        return true;
    }

    if (node->nextNodeIndex < 0 ||
        static_cast<std::size_t>(node->nextNodeIndex) >= activeNodes_.size()) {
        SkipAll();
        return false;
    }

    currentNodeIndex_ = node->nextNodeIndex;
    revealedCharacters_ = 0;
    typewriterTimer_ = 0.0F;
    return true;
}

bool DialogueEngine::SelectChoice(const int choiceIndex,
                                  const GameLanguage activeLanguage,
                                  int& outMoneyReward) {
    outMoneyReward = 0;
    const DialogueNode* node = GetCurrentNode();
    if (!isActive_ || node == nullptr || node->choices.empty()) {
        return isActive_;
    }

    // EN: Reveal full prompt if the player clicked a choice while still typing
    // ES: Revela el texto completo si el jugador eligió una respuesta mientras se escribía
    revealedCharacters_ = PickNodeText(*node, activeLanguage).size();
    if (choiceIndex < 0 || static_cast<std::size_t>(choiceIndex) >= node->choices.size()) {
        return true;
    }

    const DialogueChoiceOption& chosen = node->choices[static_cast<std::size_t>(choiceIndex)];
    outMoneyReward = chosen.moneyReward;

    if (chosen.nextNodeIndex < 0 ||
        static_cast<std::size_t>(chosen.nextNodeIndex) >= activeNodes_.size()) {
        SkipAll();
        return false;
    }

    currentNodeIndex_ = chosen.nextNodeIndex;
    revealedCharacters_ = 0;
    typewriterTimer_ = 0.0F;
    return true;
}

void DialogueEngine::SkipAll() noexcept {
    isActive_ = false;
    currentNodeIndex_ = -1;
    revealedCharacters_ = 0;
    typewriterTimer_ = 0.0F;
}

const DialogueNode* DialogueEngine::GetCurrentNode() const noexcept {
    if (!isActive_ || currentNodeIndex_ < 0 ||
        static_cast<std::size_t>(currentNodeIndex_) >= activeNodes_.size()) {
        return nullptr;
    }
    return &activeNodes_[static_cast<std::size_t>(currentNodeIndex_)];
}

std::string DialogueEngine::GetRevealedText(const GameLanguage activeLanguage) const {
    const DialogueNode* node = GetCurrentNode();
    if (node == nullptr) {
        return {};
    }
    const std::string& fullText = PickNodeText(*node, activeLanguage);
    std::size_t count = std::min(revealedCharacters_, fullText.size());
    // EN: Advance to the end of any partial UTF-8 sequence so multibyte glyphs are never split
    // ES: Avanza al final de cualquier secuencia UTF-8 parcial para no cortar glifos multibyte
    while (count < fullText.size() &&
           (static_cast<unsigned char>(fullText[count]) & 0xC0U) == 0x80U) {
        ++count;
    }
    return fullText.substr(0, count);
}

bool DialogueEngine::IsCurrentLineFullyRevealed(const GameLanguage activeLanguage) const noexcept {
    const DialogueNode* node = GetCurrentNode();
    if (node == nullptr) {
        return true;
    }
    return revealedCharacters_ >= PickNodeText(*node, activeLanguage).size();
}

std::size_t DialogueEngine::GetCurrentNodeNumber() const noexcept {
    if (!isActive_ || currentNodeIndex_ < 0) {
        return 0;
    }
    return static_cast<std::size_t>(currentNodeIndex_ + 1);
}

std::vector<DialogueNode> DialogueEngine::BuildStoryScene(
    const DialogueSceneKind sceneKind,
    const std::string_view playerName,
    const std::string_view teamLeaderName,
    const std::string_view verticalName,
    const std::string_view leaderFocusEs,
    const std::string_view leaderFocusEn,
    const int currentDay,
    const int currentWeek,
    const int playerMoney) {
    std::vector<DialogueNode> nodes;
    const std::string playerStr(playerName);
    const std::string tlStr(teamLeaderName);
    const std::string vertStr(verticalName);

    if (sceneKind == DialogueSceneKind::OnboardingTeamLeader) {
        // Node 0: Team Leader greeting
        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Friendly, false,
            "¡Hola, " + playerStr + "! Bienvenido a " + vertStr + ". Soy " + tlStr +
                " y seré tu Team Leader durante tu entrenamiento.",
            "Hi, " + playerStr + "! Welcome to " + vertStr + ". I'm " + tlStr +
                " and I'll be your Team Leader during your onboarding.",
            1, {}
        });

        // Node 1: TL explains role + offers player reply choices
        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Encouraging, false,
            "Mi enfoque principal es " + std::string(leaderFocusEs) +
                ". Al final de cada semana laboral revisaré tus métricas y te guiaré para mejorar.",
            "My main focus is " + std::string(leaderFocusEn) +
                ". At the end of each workweek I'll review your metrics and coach you to improve.",
            -1,
            {
                {"¡Listo! ¿Por dónde empiezo?", "Ready! Where do I start?", 2, 0},
                {"¿Qué métricas vigila Z-Corp?", "Which KPIs does Z-Corp track?", 3, 0},
                {"¡Vamos a darlo todo desde hoy!", "Let's give it our best from day one!", 4, 10}
            }
        });

        // Node 2: Answer to "Where do I start?"
        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Neutral, false,
            "Enciende tu laptop en tu habitación, marca entrada en LoG y abre SuperSupport. "
            "¡También puedes usar Zbrowser para leer el manual!",
            "Boot up your laptop in your room, clock in on LoG, and open SuperSupport. "
            "You can also open Zbrowser to read the handbook!",
            5, {}
        });

        // Node 3: Answer to "Which KPIs?"
        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Serious, false,
            "Mantén tu ATT bajo 15s, ASAT sobre 85% y AHT bajo 55s. "
            "Si ves un ticket Spam, usa Rechazar/Marcar rápido para no perder tiempo.",
            "Keep ATT under 15s, ASAT above 85%, and AHT under 55s. "
            "If you spot a Spam ticket, use Reject/Flag quickly so you don't waste time.",
            5, {}
        });

        // Node 4: Answer to enthusiastic reply (+$10 morale bonus)
        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Friendly, false,
            "¡Esa es la actitud! Te dejo un pequeño bono de $10 en tu billetera para tu primer café. "
            "¡Nos vemos en el turno!",
            "That's the spirit! I added a $10 coffee bonus to your wallet. "
            "See you on the desk!",
            5, {}
        });

        // Node 5: Player closing line
        nodes.push_back(DialogueNode{
            playerStr, "Operador", "Operator", DialogueSpeakerMood::Encouraging, true,
            "¡Entendido, " + tlStr + "! Ya entro al sistema para iniciar la Semana " +
                std::to_string(currentWeek) + ".",
            "Got it, " + tlStr + "! Logging into the system now to start Week " +
                std::to_string(currentWeek) + ".",
            -1, {}
        });
        return nodes;
    }

    if (sceneKind == DialogueSceneKind::WeeklyReview) {
        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Serious, false,
            "Hola " + playerStr + ", cerramos la Semana " + std::to_string(currentWeek) +
                ". Ya envié el reporte completo de tus KPI a tu Z-Mail.",
            "Hi " + playerStr + ", we've wrapped up Week " + std::to_string(currentWeek) +
                ". I just sent your full KPI report to your Z-Mail.",
            1, {}
        });

        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Encouraging, false,
            "Recuerda que puedes invertir tus $" + std::to_string(playerMoney) +
                " en mejorar y construir tu casa entre turnos. ¿Cómo te sentiste esta semana?",
            "Remember you can invest your $" + std::to_string(playerMoney) +
                " into upgrading and building your home between shifts. How did this week feel?",
            -1,
            {
                {"Quiero mejorar mi velocidad.", "I want to improve my speed.", 2, 0},
                {"Todo bajo control, listo para seguir.", "All under control, ready for more.", 3, 0}
            }
        });

        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Friendly, false,
            "Usa las respuestas rápidas 1-6 y el mapa 256x256 para resolver rutas en segundos. ¡Tú puedes!",
            "Use quick replies 1-6 and the 256x256 map to solve routes in seconds. You've got this!",
            -1, {}
        });

        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Friendly, false,
            "¡Excelente! Sigue así en la próxima semana laboral.",
            "Awesome! Keep up the great momentum next workweek.",
            -1, {}
        });
        return nodes;
    }

    // Default: WorkdayCheckIn
    nodes.push_back(DialogueNode{
        tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Friendly, false,
        "¿Cómo va el Día " + std::to_string(currentDay) + " de la Semana " +
            std::to_string(currentWeek) + ", " + playerStr + "? Recuerda priorizar " +
            std::string(leaderFocusEs) + ".",
        "How is Day " + std::to_string(currentDay) + " of Week " +
            std::to_string(currentWeek) + " going, " + playerStr + "? Remember to focus on " +
            std::string(leaderFocusEn) + ".",
        -1,
        {
            {"¡Voy por el 100% de ASAT!", "Aiming for 100% ASAT!", 1, 0},
            {"¿Algún consejo para hoy?", "Any tip for today?", 2, 0}
        }
    });

    nodes.push_back(DialogueNode{
        playerStr, "Operador", "Operator", DialogueSpeakerMood::Encouraging, true,
        "¡Gracias por el seguimiento, " + tlStr + "! Sigo atendiendo casos en " + vertStr + ".",
        "Thanks for checking in, " + tlStr + "! Back to handling cases at " + vertStr + ".",
        -1, {}
    });

    nodes.push_back(DialogueNode{
        tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Encouraging, false,
        "Saluda rápido al cliente al abrir el ticket para sumar puntos y mantén el mapa abierto para validar pines.",
        "Greet the customer right as you open the ticket for bonus points, and keep the map handy to verify pins.",
        -1, {}
    });

    return nodes;
}

} // namespace PixelDesk
