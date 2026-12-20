#include "DialogueEngine.hpp"

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <sstream>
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
        nodeElapsedSeconds_ = 0.0F;
        return;
    }
    currentNodeIndex_ = 0;
    revealedCharacters_ = 0;
    typewriterTimer_ = 0.0F;
    nodeElapsedSeconds_ = 0.0F;
    isActive_ = true;
}

void DialogueEngine::Update(const float deltaSeconds, const GameLanguage activeLanguage) {
    const DialogueNode* node = GetCurrentNode();
    if (!isActive_ || node == nullptr) {
        return;
    }
    nodeElapsedSeconds_ += std::max(0.0F, deltaSeconds);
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
    nodeElapsedSeconds_ = 0.0F;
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
    nodeElapsedSeconds_ = 0.0F;
    return true;
}

void DialogueEngine::SkipAll() noexcept {
    isActive_ = false;
    currentNodeIndex_ = -1;
    revealedCharacters_ = 0;
    typewriterTimer_ = 0.0F;
    nodeElapsedSeconds_ = 0.0F;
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
        // EN: Node 0 - Mirtha Romanoff (Z-Corp CEO) welcomes the player before each match
        // ES: Nodo 0 - Mirtha Romanoff (CEO de Z-Corp) da la bienvenida al jugador antes de cada partida
        DialogueNode ceoWelcomeNode{
            "Mirtha Romanoff", "CEO de Z-Corp", "Z-Corp CEO", DialogueSpeakerMood::Friendly, false,
            "Bienvenido a Z-Corp, " + playerStr + ". Soy Mirtha Romanoff, CEO de la compania. "
            "Hoy te unes a " + vertStr + " bajo la guia de " + tlStr + ". Confiamos en tu criterio.",
            "Welcome to Z-Corp, " + playerStr + ". I'm Mirtha Romanoff, CEO of the company. "
            "Today you're joining " + vertStr + " under " + tlStr + "'s lead. We trust your judgment.",
            1, {}
        };
        ceoWelcomeNode.spriteId = "mirtha";
        ceoWelcomeNode.animKind = DialogueAnimKind::None;
        ceoWelcomeNode.appearKind = DialogueAppearKind::FadeIn;
        nodes.push_back(std::move(ceoWelcomeNode));

        // Node 1: Team Leader greeting
        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Friendly, false,
            "¡Hola, " + playerStr + "! Bienvenido a " + vertStr + ". Soy " + tlStr +
                " y seré tu Team Leader durante tu entrenamiento.",
            "Hi, " + playerStr + "! Welcome to " + vertStr + ". I'm " + tlStr +
                " and I'll be your Team Leader during your onboarding.",
            2, {}
        });

        // Node 2: TL explains role + offers player reply choices
        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Encouraging, false,
            "Mi enfoque principal es " + std::string(leaderFocusEs) +
                ". Al final de cada semana laboral revisaré tus métricas y te guiaré para mejorar.",
            "My main focus is " + std::string(leaderFocusEn) +
                ". At the end of each workweek I'll review your metrics and coach you to improve.",
            -1,
            {
                {"¡Listo! ¿Por dónde empiezo?", "Ready! Where do I start?", 3, 0},
                {"¿Qué métricas vigila Z-Corp?", "Which KPIs does Z-Corp track?", 4, 0},
                {"¡Vamos a darlo todo desde hoy!", "Let's give it our best from day one!", 5, 10}
            }
        });

        // Node 3: Answer to "Where do I start?"
        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Neutral, false,
            "Enciende tu laptop en tu habitación, marca entrada en LoG y abre SuperSupport. "
            "¡También puedes usar Zbrowser para leer el manual!",
            "Boot up your laptop in your room, clock in on LoG, and open SuperSupport. "
            "You can also open Zbrowser to read the handbook!",
            6, {}
        });

        // Node 4: Answer to "Which KPIs?"
        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Serious, false,
            "Mantén tu ATT bajo 15s, ASAT sobre 85% y AHT bajo 55s. "
            "Si ves un ticket Spam, usa Rechazar/Marcar rápido para no perder tiempo.",
            "Keep ATT under 15s, ASAT above 85%, and AHT under 55s. "
            "If you spot a Spam ticket, use Reject/Flag quickly so you don't waste time.",
            6, {}
        });

        // Node 5: Answer to enthusiastic reply (+$10 morale bonus)
        nodes.push_back(DialogueNode{
            tlStr, "Team Leader", "Team Leader", DialogueSpeakerMood::Friendly, false,
            "¡Esa es la actitud! Te dejo un pequeño bono de $10 en tu billetera para tu primer café. "
            "¡Nos vemos en el turno!",
            "That's the spirit! I added a $10 coffee bonus to your wallet. "
            "See you on the desk!",
            6, {}
        });

        // Node 6: Player closing line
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

namespace {

[[nodiscard]] std::string EscapeSceneText(const std::string_view text) {
    std::string out;
    out.reserve(text.size() + 8);
    for (const char ch : text) {
        if (ch == '\\') out += "\\\\";
        else if (ch == '\n') out += "\\n";
        else if (ch == '\r') continue;
        else out.push_back(ch);
    }
    return out;
}

[[nodiscard]] std::string UnescapeSceneText(const std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (std::size_t idx = 0; idx < text.size(); ++idx) {
        if (text[idx] == '\\' && idx + 1 < text.size()) {
            const char nextCh = text[idx + 1];
            if (nextCh == 'n') {
                out.push_back('\n');
                ++idx;
                continue;
            }
            if (nextCh == '\\') {
                out.push_back('\\');
                ++idx;
                continue;
            }
        }
        out.push_back(text[idx]);
    }
    return out;
}

[[nodiscard]] int ParseSceneInt(const std::string_view raw, const int fallback) noexcept {
    int parsed = fallback;
    const char* first = raw.data();
    const char* last = raw.data() + raw.size();
    const auto res = std::from_chars(first, last, parsed);
    return (res.ec == std::errc{}) ? parsed : fallback;
}

[[nodiscard]] std::string ReplaceAllTokens(std::string text,
                                           const std::string_view token,
                                           const std::string_view replacement) {
    if (replacement.empty() || token.empty()) {
        return text;
    }
    std::size_t pos = 0;
    while ((pos = text.find(token, pos)) != std::string::npos) {
        text.replace(pos, token.size(), replacement);
        pos += replacement.size();
    }
    return text;
}

} // namespace

std::string DialogueEngine::BuildDefaultScenePath(const DialogueSceneKind sceneKind) {
    switch (sceneKind) {
        case DialogueSceneKind::OnboardingTeamLeader:
            return "assets/scenes/onboarding.scene";
        case DialogueSceneKind::WeeklyReview:
            return "assets/scenes/weekly_review.scene";
        case DialogueSceneKind::WorkdayCheckIn:
        default:
            return "assets/scenes/workday_checkin.scene";
    }
}

bool DialogueEngine::SaveSceneFile(const std::string_view filePath,
                                   const std::vector<DialogueNode>& nodes) {
    if (filePath.empty()) {
        return false;
    }
    std::error_code fsError;
    const std::filesystem::path targetPath(filePath);
    if (targetPath.has_parent_path()) {
        std::filesystem::create_directories(targetPath.parent_path(), fsError);
    }
    const std::filesystem::path tempPath(targetPath.string() + ".tmp");
    const std::filesystem::path backupPath(targetPath.string() + ".bak");

    std::ofstream outStream(tempPath, std::ios::trunc);
    if (!outStream.is_open()) {
        return false;
    }

    outStream << "# SuperSupport Story Scene v1\n";
    outStream << "NODE_COUNT=" << nodes.size() << "\n";
    for (std::size_t nodeIdx = 0; nodeIdx < nodes.size(); ++nodeIdx) {
        const DialogueNode& node = nodes[nodeIdx];
        const std::string prefix = "NODE_" + std::to_string(nodeIdx) + "_";
        outStream << prefix << "SPEAKER=" << EscapeSceneText(node.speakerName) << "\n";
        outStream << prefix << "ROLE_ES=" << EscapeSceneText(node.roleEs) << "\n";
        outStream << prefix << "ROLE_EN=" << EscapeSceneText(node.roleEn) << "\n";
        outStream << prefix << "MOOD=" << static_cast<int>(node.speakerMood) << "\n";
        outStream << prefix << "PLAYER=" << (node.isPlayerSpeaking ? 1 : 0) << "\n";
        outStream << prefix << "TEXT_ES=" << EscapeSceneText(node.textEs) << "\n";
        outStream << prefix << "TEXT_EN=" << EscapeSceneText(node.textEn) << "\n";
        outStream << prefix << "NEXT=" << node.nextNodeIndex << "\n";
        outStream << prefix << "SPRITE=" << EscapeSceneText(node.spriteId) << "\n";
        outStream << prefix << "ANIM=" << static_cast<int>(node.animKind) << "\n";
        outStream << prefix << "APPEAR=" << static_cast<int>(node.appearKind) << "\n";
        outStream << prefix << "CHOICES=" << node.choices.size() << "\n";
        for (std::size_t cIdx = 0; cIdx < node.choices.size(); ++cIdx) {
            const DialogueChoiceOption& opt = node.choices[cIdx];
            const std::string cPrefix = prefix + "C" + std::to_string(cIdx) + "_";
            outStream << cPrefix << "ES=" << EscapeSceneText(opt.textEs) << "\n";
            outStream << cPrefix << "EN=" << EscapeSceneText(opt.textEn) << "\n";
            outStream << cPrefix << "NEXT=" << opt.nextNodeIndex << "\n";
            outStream << cPrefix << "REWARD=" << opt.moneyReward << "\n";
        }
    }

    outStream.flush();
    const bool writeOk = outStream.good();
    outStream.close();
    if (!writeOk) {
        std::filesystem::remove(tempPath, fsError);
        return false;
    }
    if (std::filesystem::exists(targetPath, fsError)) {
        std::filesystem::rename(targetPath, backupPath, fsError);
    }
    std::filesystem::rename(tempPath, targetPath, fsError);
    return !fsError;
}

bool DialogueEngine::LoadSceneFile(const std::string_view filePath,
                                   std::vector<DialogueNode>& outNodes,
                                   const std::string_view playerName,
                                   const std::string_view teamLeaderName,
                                   const std::string_view verticalName,
                                   const int currentDay,
                                   const int currentWeek,
                                   const int playerMoney) {
    if (filePath.empty()) {
        return false;
    }
    const std::filesystem::path primaryPath(filePath);
    const std::filesystem::path backupPath(primaryPath.string() + ".bak");

    for (const std::filesystem::path& candidatePath : {primaryPath, backupPath}) {
        std::ifstream inStream(candidatePath);
        if (!inStream.is_open()) {
            continue;
        }
        std::vector<DialogueNode> parsedNodes;
        std::string rawLine;
        bool hasNodeCount = false;

        while (std::getline(inStream, rawLine)) {
            if (!rawLine.empty() && rawLine.back() == '\r') {
                rawLine.pop_back();
            }
            if (rawLine.empty() || rawLine.front() == '#') {
                continue;
            }
            const std::size_t eqPos = rawLine.find('=');
            if (eqPos == std::string::npos) {
                continue;
            }
            const std::string_view key(rawLine.data(), eqPos);
            const std::string_view val(rawLine.data() + eqPos + 1, rawLine.size() - eqPos - 1);

            if (key == "NODE_COUNT") {
                const int cnt = std::clamp(ParseSceneInt(val, 0), 0, 128);
                parsedNodes.resize(static_cast<std::size_t>(cnt));
                hasNodeCount = true;
                continue;
            }
            if (!key.starts_with("NODE_")) {
                continue;
            }
            const std::string_view afterNode = key.substr(5);
            const std::size_t sepPos = afterNode.find('_');
            if (sepPos == std::string_view::npos) {
                continue;
            }
            const int nodeIdx = ParseSceneInt(afterNode.substr(0, sepPos), -1);
            if (nodeIdx < 0 || static_cast<std::size_t>(nodeIdx) >= parsedNodes.size()) {
                continue;
            }
            DialogueNode& node = parsedNodes[static_cast<std::size_t>(nodeIdx)];
            const std::string_view prop = afterNode.substr(sepPos + 1);
            if (prop == "SPEAKER") node.speakerName = UnescapeSceneText(val);
            else if (prop == "ROLE_ES") node.roleEs = UnescapeSceneText(val);
            else if (prop == "ROLE_EN") node.roleEn = UnescapeSceneText(val);
            else if (prop == "MOOD") node.speakerMood = static_cast<DialogueSpeakerMood>(std::clamp(ParseSceneInt(val, 0), 0, 3));
            else if (prop == "PLAYER") node.isPlayerSpeaking = (ParseSceneInt(val, 0) != 0);
            else if (prop == "TEXT_ES") node.textEs = UnescapeSceneText(val);
            else if (prop == "TEXT_EN") node.textEn = UnescapeSceneText(val);
            else if (prop == "NEXT") node.nextNodeIndex = ParseSceneInt(val, -1);
            else if (prop == "SPRITE") node.spriteId = UnescapeSceneText(val);
            else if (prop == "ANIM") node.animKind = static_cast<DialogueAnimKind>(std::clamp(ParseSceneInt(val, 0), 0, 5));
            else if (prop == "APPEAR") node.appearKind = static_cast<DialogueAppearKind>(std::clamp(ParseSceneInt(val, 0), 0, 5));
            else if (prop == "CHOICES") {
                const int choiceCount = std::clamp(ParseSceneInt(val, 0), 0, 6);
                node.choices.resize(static_cast<std::size_t>(choiceCount));
            } else if (prop.starts_with("C")) {
                const std::size_t cSep = prop.find('_');
                if (cSep == std::string_view::npos) continue;
                const int cIdx = ParseSceneInt(prop.substr(1, cSep - 1), -1);
                if (cIdx < 0 || static_cast<std::size_t>(cIdx) >= node.choices.size()) continue;
                DialogueChoiceOption& opt = node.choices[static_cast<std::size_t>(cIdx)];
                const std::string_view cProp = prop.substr(cSep + 1);
                if (cProp == "ES") opt.textEs = UnescapeSceneText(val);
                else if (cProp == "EN") opt.textEn = UnescapeSceneText(val);
                else if (cProp == "NEXT") opt.nextNodeIndex = ParseSceneInt(val, -1);
                else if (cProp == "REWARD") opt.moneyReward = ParseSceneInt(val, 0);
            }
        }

        if (!hasNodeCount || parsedNodes.empty()) {
            continue;
        }
        const std::string dayStr = std::to_string(currentDay);
        const std::string weekStr = std::to_string(currentWeek);
        const std::string moneyStr = std::to_string(playerMoney);
        auto substitute = [&](std::string& text) {
            text = ReplaceAllTokens(std::move(text), "{player}", playerName);
            text = ReplaceAllTokens(std::move(text), "{tl}", teamLeaderName);
            text = ReplaceAllTokens(std::move(text), "{vertical}", verticalName);
            text = ReplaceAllTokens(std::move(text), "{day}", dayStr);
            text = ReplaceAllTokens(std::move(text), "{week}", weekStr);
            text = ReplaceAllTokens(std::move(text), "{money}", moneyStr);
        };
        for (DialogueNode& node : parsedNodes) {
            substitute(node.speakerName);
            substitute(node.textEs);
            substitute(node.textEn);
            for (DialogueChoiceOption& opt : node.choices) {
                substitute(opt.textEs);
                substitute(opt.textEn);
            }
        }
        outNodes = std::move(parsedNodes);
        return true;
    }
    return false;
}

} // namespace PixelDesk
