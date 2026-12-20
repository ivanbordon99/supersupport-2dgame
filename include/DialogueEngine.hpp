#pragma once

#include "Types.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace PixelDesk {

// EN: Interactive reply choice offered to the player inside a dialogue node
// ES: Opción de respuesta interactiva ofrecida al jugador dentro de un nodo de diálogo
struct DialogueChoiceOption {
    std::string textEs;
    std::string textEn;
    int nextNodeIndex{-1};
    int moneyReward{0};
};

// EN: Single Visual Novel dialogue beat with speaker, mood, bilingual text, and optional choices
// ES: Paso individual de diálogo estilo novela visual con hablante, ánimo, texto bilingüe y opciones
enum class DialogueAnimKind : std::uint8_t {
    None = 0,
    IdleBob = 1,
    Bounce = 2,
    Shake = 3,
    SlideIn = 4,
    Pulse = 5
};

// EN: Entrance transition effect for how the character sprite appears on screen
// ES: Efecto de transición de entrada para cómo aparece el sprite del personaje en pantalla
enum class DialogueAppearKind : std::uint8_t {
    Instant = 0,
    FadeIn = 1,
    Flash = 2,
    SlideLeft = 3,
    SlideRight = 4,
    ZoomPop = 5
};

struct DialogueNode {
    std::string speakerName;
    std::string roleEs;
    std::string roleEn;
    DialogueSpeakerMood speakerMood{DialogueSpeakerMood::Neutral};
    bool isPlayerSpeaking{false};
    std::string textEs;
    std::string textEn;
    int nextNodeIndex{-1};
    std::vector<DialogueChoiceOption> choices;
    std::string spriteId{"auto"};
    DialogueAnimKind animKind{DialogueAnimKind::None};
    DialogueAppearKind appearKind{DialogueAppearKind::Instant};
};

// EN: Visual Novel Dialogue Engine managing typewriter reveal, skipping, and branching replies
// ES: Motor de Diálogos estilo novela visual que gestiona tipeo progresivo, salto y respuestas ramificadas
class DialogueEngine {
public:
    void StartScene(std::vector<DialogueNode> nodes);
    void Update(float deltaSeconds, GameLanguage activeLanguage);

    // EN: Complete current line if still typing, or advance to the next node; returns false when ended
    // ES: Completa la línea actual si sigue escribiendo, o avanza al siguiente nodo; retorna false al terminar
    [[nodiscard]] bool AdvanceOrSkipLine(GameLanguage activeLanguage);

    // EN: Pick a player reply option; returns false if the dialogue ended
    // ES: Elige una opción de respuesta del jugador; retorna false si el diálogo terminó
    [[nodiscard]] bool SelectChoice(int choiceIndex, GameLanguage activeLanguage, int& outMoneyReward);

    // EN: Immediately close the entire dialogue sequence
    // ES: Cierra de inmediato toda la secuencia de diálogo
    void SkipAll() noexcept;

    [[nodiscard]] bool IsActive() const noexcept { return isActive_; }
    [[nodiscard]] const DialogueNode* GetCurrentNode() const noexcept;
    [[nodiscard]] std::string GetRevealedText(GameLanguage activeLanguage) const;
    [[nodiscard]] bool IsCurrentLineFullyRevealed(GameLanguage activeLanguage) const noexcept;
    [[nodiscard]] std::size_t GetCurrentNodeNumber() const noexcept;
    [[nodiscard]] std::size_t GetTotalNodes() const noexcept { return activeNodes_.size(); }
    [[nodiscard]] float GetNodeElapsedSeconds() const noexcept { return nodeElapsedSeconds_; }

    // EN: Build rich branching story scenes featuring the player and their assigned Team Leader
    // ES: Construye escenas narrativas ramificadas entre el jugador y su Team Leader asignado
    [[nodiscard]] static std::vector<DialogueNode> BuildStoryScene(
        DialogueSceneKind sceneKind,
        std::string_view playerName,
        std::string_view teamLeaderName,
        std::string_view verticalName,
        std::string_view leaderFocusEs,
        std::string_view leaderFocusEn,
        int currentDay,
        int currentWeek,
        int playerMoney);

    // EN: Atomic .scene file persistence and loading for Story Mode scenes
    // ES: Persistencia atómica y carga de archivos .scene para escenas del Modo Historia
    [[nodiscard]] static std::string BuildDefaultScenePath(DialogueSceneKind sceneKind);
    [[nodiscard]] static bool SaveSceneFile(std::string_view filePath,
                                            const std::vector<DialogueNode>& nodes);
    [[nodiscard]] static bool LoadSceneFile(std::string_view filePath,
                                            std::vector<DialogueNode>& outNodes,
                                            std::string_view playerName = "",
                                            std::string_view teamLeaderName = "",
                                            std::string_view verticalName = "",
                                            int currentDay = 1,
                                            int currentWeek = 1,
                                            int playerMoney = 150);

private:
    static constexpr float kCharactersPerSecond = 48.0F;

    std::vector<DialogueNode> activeNodes_;
    int currentNodeIndex_{-1};
    float typewriterTimer_{0.0F};
    float nodeElapsedSeconds_{0.0F};
    std::size_t revealedCharacters_{0};
    bool isActive_{false};
};

} // namespace PixelDesk
