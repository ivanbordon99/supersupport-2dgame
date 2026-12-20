#include "DialogueEngine.hpp"
#include "GameRendererUiHelpers.hpp"
#include "PixelCanvas.hpp"
#include "RuntimeLogger.hpp"
#include "Types.hpp"
#include "WindowX11GL.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <vector>

namespace {

using namespace PixelDesk;
using namespace PixelDesk::RendererUi;

// EN: Editable field identifiers for the Story Scene Editor inspector
// ES: Identificadores de campos editables para el inspector del Editor de Escenas
enum class StoryFieldKind : std::uint8_t {
    None = 0,
    SpeakerName,
    RoleEs,
    RoleEn,
    TextEs,
    TextEn,
    Choice0Es,
    Choice0En,
    Choice1Es,
    Choice1En,
    Choice2Es,
    Choice2En
};

enum class EditorViewMode : std::uint8_t {
    Edit = 0,
    Slides = 1,
    Workflow = 2
};

enum class StoryActionKind : std::uint8_t {
    None = 0,
    SelectScenePreset,
    SetViewMode,
    ToggleLanguage,
    LoadScene,
    SaveScene,
    TogglePreview,
    SelectNode,
    ScrollNodesUp,
    ScrollNodesDown,
    PrevSlide,
    NextSlide,
    WorkflowScrollLeft,
    WorkflowScrollRight,
    AddNode,
    DuplicateNode,
    DeleteNode,
    CycleMood,
    CycleSprite,
    CycleAnim,
    CycleAppear,
    TogglePlayerSpeaking,
    DecNextNode,
    IncNextNode,
    AddChoice,
    RemoveChoice,
    FocusField,
    DecChoiceNext,
    IncChoiceNext,
    DecChoiceReward,
    IncChoiceReward,
    ResetWorkflowLayout,
    StartWorkflowLink,
    ResizeWorkflowNode,
    PanWorkflowCanvas,
    WorkflowZoomOut,
    WorkflowZoomIn,
    PreviewAdvance,
    PreviewChoice,
    PreviewRestart,
    PreviewClose
};

struct StoryUiHit {
    RectInt bounds{};
    StoryActionKind actionKind{StoryActionKind::None};
    int paramIndex{0};
    StoryFieldKind fieldKind{StoryFieldKind::None};
};

struct StoryEditorState {
    GameLanguage activeLang{GameLanguage::Spanish};
    DialogueSceneKind activeSceneKind{DialogueSceneKind::OnboardingTeamLeader};
    EditorViewMode viewMode{EditorViewMode::Slides};
    std::vector<DialogueNode> sceneNodes;
    std::vector<PointInt> workflowNodePositions;
    std::vector<PointInt> workflowNodeSizes;
    int selectedNodeIndex{0};
    int nodeScrollOffset{0};
    int workflowScrollX{-100};
    int workflowScrollY{-32};
    float workflowZoom{0.7F};
    bool isPanningWorkflow{false};
    PointInt panStartMouse{};
    PointInt panStartScroll{};
    int draggingNodeIndex{-1};
    PointInt dragStartMouse{};
    PointInt dragNodeOffset{};
    bool dragDidMove{false};
    int resizingNodeIndex{-1};
    int resizeEdgeMask{0};
    PointInt resizeStartMouse{};
    PointInt resizeStartSize{};
    PointInt resizeStartPos{};
    int linkingSourceNode{-1};
    int linkingChoiceIndex{-1};
    StoryFieldKind focusedField{StoryFieldKind::None};
    bool isPreviewActive{false};
    DialogueEngine previewEngine;
    int previewRewardTotal{0};
    int lastPreviewNodeNum{-1};
    float animTimerSeconds{0.0F};
    std::unordered_map<std::string, PixelImage> spriteBank;
    std::string statusBannerEs{"Editor de Escenas listo."};
    std::string statusBannerEn{"Story Scene Editor ready."};
    float statusTimerSeconds{3.0F};
};

struct SpritePresetInfo {
    std::string_view id;
    std::string_view labelEs;
    std::string_view labelEn;
    std::string_view assetPath;
};

constexpr std::array<SpritePresetInfo, 11> kSpritePresets = {{
    {"auto",   "Auto",      "Auto",      ""},
    {"player", "Jugador",   "Player",    "assets/images/player.png"},
    {"mirtha", "Mirtha",    "Mirtha",    "assets/images/mirtha.png"},
    {"laura",  "Laura",     "Laura",     "assets/images/laura.png"},
    {"kevin",  "Kevin",     "Kevin",     "assets/images/kevin.png"},
    {"sergi",  "Sergi",     "Sergi",     "assets/images/sergi.png"},
    {"zcorp",  "Logo Z",    "Z Logo",    "assets/images/z_corp_logo_48.png"},
    {"laptop", "Laptop",    "Laptop",    "assets/images/home_laptop.png"},
    {"plant",  "Planta",    "Plant",     "assets/images/home_plant_1.png"},
    {"desk",   "Escrit.",   "Desk",      "assets/images/home_desk.png"},
    {"none",   "Ninguno",   "None",      ""}
}};

// EN: Preload all available scene sprites from assets/images
// ES: Precarga todos los sprites de escena disponibles desde assets/images
void LoadStorySpriteBank(StoryEditorState& editorState) {
    for (const SpritePresetInfo& preset : kSpritePresets) {
        if (!preset.assetPath.empty()) {
            PixelImage loaded = PixelCanvas::LoadFromPng(preset.assetPath);
            if (loaded.IsValid()) {
                editorState.spriteBank.emplace(std::string(preset.id), std::move(loaded));
            }
        }
    }
}

std::string CycleNextSpriteId(const std::string_view currentId) {
    for (std::size_t idx = 0; idx < kSpritePresets.size(); ++idx) {
        if (kSpritePresets[idx].id == currentId) {
            return std::string(kSpritePresets[(idx + 1U) % kSpritePresets.size()].id);
        }
    }
    return "laura";
}

std::string_view GetSpriteLabel(const std::string_view spriteId, const GameLanguage lang) {
    for (const SpritePresetInfo& preset : kSpritePresets) {
        if (preset.id == spriteId) {
            return PickLangText(lang, preset.labelEs, preset.labelEn);
        }
    }
    return spriteId;
}

std::string_view GetAnimLabel(const DialogueAnimKind animKind, const GameLanguage lang) {
    switch (animKind) {
        case DialogueAnimKind::None:    return PickLangText(lang, "Estatica", "Static");
        case DialogueAnimKind::IdleBob: return PickLangText(lang, "Flotar",   "Idle Bob");
        case DialogueAnimKind::Bounce:  return PickLangText(lang, "Rebote",   "Bounce");
        case DialogueAnimKind::Shake:   return PickLangText(lang, "Temblor",  "Shake");
        case DialogueAnimKind::SlideIn: return PickLangText(lang, "Entrada",  "Slide In");
        case DialogueAnimKind::Pulse:   return PickLangText(lang, "Pulso",    "Pulse");
        default:                        return "Idle Bob";
    }
}

std::string_view GetAppearLabel(const DialogueAppearKind appearKind, const GameLanguage lang) {
    switch (appearKind) {
        case DialogueAppearKind::Instant:    return PickLangText(lang, "Directo",   "Instant");
        case DialogueAppearKind::FadeIn:     return PickLangText(lang, "Fade In",   "Fade In");
        case DialogueAppearKind::Flash:      return PickLangText(lang, "Flash",     "Flash");
        case DialogueAppearKind::SlideLeft:  return PickLangText(lang, "Desl. Izq", "Slide L");
        case DialogueAppearKind::SlideRight: return PickLangText(lang, "Desl. Der", "Slide R");
        case DialogueAppearKind::ZoomPop:    return PickLangText(lang, "Zoom Pop",  "Zoom Pop");
        default:                             return "Instant";
    }
}

// EN: Resolve the effective sprite ID for a node (handles "auto" speaker matching)
// ES: Resuelve el ID de sprite efectivo de un nodo (incluyendo coincidencia "auto")
std::string_view ResolveEffectiveSpriteId(const DialogueNode& node) {
    if (!node.spriteId.empty() && node.spriteId != "auto") {
        return node.spriteId;
    }
    if (node.speakerName.find("Mirtha") != std::string::npos ||
        node.speakerName.find("mirtha") != std::string::npos ||
        node.speakerName.find("Romanoff") != std::string::npos) {
        return "mirtha";
    }
    if (node.speakerName.find("Laura") != std::string::npos ||
        node.speakerName.find("laura") != std::string::npos) {
        return "laura";
    }
    if (node.speakerName.find("Kevin") != std::string::npos ||
        node.speakerName.find("kevin") != std::string::npos) {
        return "kevin";
    }
    if (node.speakerName.find("Sergi") != std::string::npos ||
        node.speakerName.find("sergi") != std::string::npos) {
        return "sergi";
    }
    return node.isPlayerSpeaking ? "player" : "laura";
}

// EN: Draw a node's sprite with its configured real-time animation inside a target frame
// ES: Dibuja el sprite de un nodo con su animación en tiempo real dentro de un marco destino
void DrawAnimatedNodeSprite(PixelCanvas& canvas,
                            const StoryEditorState& editorState,
                            const DialogueNode& node,
                            const RectInt frameRect,
                            const bool slideFromRight,
                            const ColorRGBA moodCol) {
    const float elapsedSec = editorState.animTimerSeconds;
    int offsetX = 0;
    int offsetY = 0;
    int sizeDelta = 0;

    switch (node.animKind) {
        case DialogueAnimKind::IdleBob:
            offsetY = static_cast<int>(std::round(std::sin(elapsedSec * 3.0F) * 2.5F));
            break;
        case DialogueAnimKind::Bounce:
            offsetY = -static_cast<int>(std::round(std::abs(std::sin(elapsedSec * 5.2F)) * 6.0F));
            break;
        case DialogueAnimKind::Shake:
            offsetX = static_cast<int>(std::round(std::sin(elapsedSec * 30.0F) * 2.5F));
            break;
        case DialogueAnimKind::SlideIn: {
            const float progress = std::clamp(elapsedSec / 0.40F, 0.0F, 1.0F);
            const float inv = 1.0F - progress;
            const int travel = static_cast<int>(std::round(inv * inv * 24.0F));
            offsetX = slideFromRight ? travel : -travel;
            break;
        }
        case DialogueAnimKind::Pulse:
            sizeDelta = static_cast<int>(std::round(std::sin(elapsedSec * 4.5F) * 2.5F));
            break;
        case DialogueAnimKind::None:
        default:
            break;
    }

    // EN: Apply entrance transition effect (FadeIn, Flash, SlideLeft, SlideRight, ZoomPop)
    // ES: Aplica el efecto de transición de entrada (FadeIn, Flash, SlideLeft, SlideRight, ZoomPop)
    const float appearRawT = std::clamp(elapsedSec / 0.42F, 0.0F, 1.0F);
    const float appearSmoothT = appearRawT * appearRawT * (3.0F - 2.0F * appearRawT);
    std::uint8_t spriteAlpha = 255U;
    std::uint8_t flashAlpha = 0U;
    float zoomScale = 1.0F;
    switch (node.appearKind) {
        case DialogueAppearKind::FadeIn:
            spriteAlpha = static_cast<std::uint8_t>(std::round(appearSmoothT * 255.0F));
            break;
        case DialogueAppearKind::Flash: {
            const float flashT = std::clamp(elapsedSec / 0.35F, 0.0F, 1.0F);
            flashAlpha = static_cast<std::uint8_t>(std::round((1.0F - flashT) * 210.0F));
            break;
        }
        case DialogueAppearKind::SlideLeft:
            offsetX -= static_cast<int>(std::round((1.0F - appearSmoothT) * 24.0F));
            spriteAlpha = static_cast<std::uint8_t>(std::round(80.0F + appearSmoothT * 175.0F));
            break;
        case DialogueAppearKind::SlideRight:
            offsetX += static_cast<int>(std::round((1.0F - appearSmoothT) * 24.0F));
            spriteAlpha = static_cast<std::uint8_t>(std::round(80.0F + appearSmoothT * 175.0F));
            break;
        case DialogueAppearKind::ZoomPop:
            zoomScale = 0.60F + 0.40F * appearSmoothT;
            spriteAlpha = static_cast<std::uint8_t>(std::round(appearSmoothT * 255.0F));
            break;
        case DialogueAppearKind::Instant:
        default:
            break;
    }

    const std::string_view effectiveId = ResolveEffectiveSpriteId(node);
    const auto spriteIt = editorState.spriteBank.find(std::string(effectiveId));
    if (effectiveId != "none" && spriteIt != editorState.spriteBank.end() && spriteIt->second.IsValid()) {
        const int drawW = std::max(8, static_cast<int>(std::round(static_cast<float>((frameRect.width - 8) + sizeDelta * 2) * zoomScale)));
        const int drawH = std::max(8, static_cast<int>(std::round(static_cast<float>((frameRect.height - 8) + sizeDelta * 2) * zoomScale)));
        const int drawX = frameRect.posX + (frameRect.width - drawW) / 2 + offsetX;
        const int drawY = frameRect.posY + (frameRect.height - drawH) / 2 + offsetY;
        canvas.BlitImageScaled(drawX, drawY, drawW, drawH, spriteIt->second, false,
                               ColorRGBA{255, 255, 255, spriteAlpha});
        if (flashAlpha > 0U) {
            canvas.FillRect(frameRect, ColorRGBA{255, 255, 255, flashAlpha});
        }
    } else if (effectiveId != "none") {
        // EN: Fallback geometric character silhouette when no PNG is selected
        // ES: Silueta geométrica de respaldo cuando no hay PNG asignado
        const int centerX = frameRect.posX + frameRect.width / 2 + offsetX;
        const int topY = frameRect.posY + 8 + offsetY;
        canvas.FillRoundedRect(RectInt{centerX - 10, topY, 20, 18}, moodCol);
        canvas.FillRoundedRect(RectInt{centerX - 15, topY + 21, 30, 18},
                               node.isPlayerSpeaking ? kActiveBlue : kNavyLight);
        canvas.FillRoundedRect(RectInt{centerX - 6, topY + 6, 4, 4}, ColorRGBA{14, 24, 48, 255});
        canvas.FillRoundedRect(RectInt{centerX + 2, topY + 6, 4, 4}, ColorRGBA{14, 24, 48, 255});
    }
}

void EnsureAssetsWorkingDirectory(const char* executablePathArg) {
    namespace fs = std::filesystem;
    std::error_code fsError;
    if (fs::exists("assets/images", fsError)) {
        return;
    }
    if (executablePathArg == nullptr || executablePathArg[0] == '\0') {
        return;
    }
    const fs::path exeDir = fs::weakly_canonical(fs::path(executablePathArg), fsError).parent_path();
    if (fsError || exeDir.empty()) {
        return;
    }
    const fs::path candidateDirs[2] = {exeDir, exeDir.parent_path()};
    for (const fs::path& candidateDir : candidateDirs) {
        if (!candidateDir.empty() && fs::exists(candidateDir / "assets" / "images", fsError)) {
            fs::current_path(candidateDir, fsError);
            return;
        }
    }
}

[[nodiscard]] std::string_view GetMoodLabel(const DialogueSpeakerMood moodKind,
                                            const GameLanguage lang) noexcept {
    switch (moodKind) {
        case DialogueSpeakerMood::Friendly:    return PickLangText(lang, "Amigable", "Friendly");
        case DialogueSpeakerMood::Serious:     return PickLangText(lang, "Serio", "Serious");
        case DialogueSpeakerMood::Encouraging: return PickLangText(lang, "Motivador", "Encouraging");
        case DialogueSpeakerMood::Neutral:
        default:                               return PickLangText(lang, "Neutral", "Neutral");
    }
}

[[nodiscard]] ColorRGBA GetMoodAccentColor(const DialogueSpeakerMood moodKind) noexcept {
    switch (moodKind) {
        case DialogueSpeakerMood::Friendly:    return kGreenOnline;
        case DialogueSpeakerMood::Serious:     return kRedDanger;
        case DialogueSpeakerMood::Encouraging: return kAmberWarning;
        case DialogueSpeakerMood::Neutral:
        default:                               return kActiveBlue;
    }
}

[[nodiscard]] std::string* ResolveFieldString(StoryEditorState& editorState,
                                              const StoryFieldKind fieldKind) noexcept {
    if (editorState.selectedNodeIndex < 0 ||
        static_cast<std::size_t>(editorState.selectedNodeIndex) >= editorState.sceneNodes.size()) {
        return nullptr;
    }
    DialogueNode& node = editorState.sceneNodes[static_cast<std::size_t>(editorState.selectedNodeIndex)];
    switch (fieldKind) {
        case StoryFieldKind::SpeakerName: return &node.speakerName;
        case StoryFieldKind::RoleEs:      return &node.roleEs;
        case StoryFieldKind::RoleEn:      return &node.roleEn;
        case StoryFieldKind::TextEs:      return &node.textEs;
        case StoryFieldKind::TextEn:      return &node.textEn;
        case StoryFieldKind::Choice0Es:   return node.choices.size() > 0U ? &node.choices[0].textEs : nullptr;
        case StoryFieldKind::Choice0En:   return node.choices.size() > 0U ? &node.choices[0].textEn : nullptr;
        case StoryFieldKind::Choice1Es:   return node.choices.size() > 1U ? &node.choices[1].textEs : nullptr;
        case StoryFieldKind::Choice1En:   return node.choices.size() > 1U ? &node.choices[1].textEn : nullptr;
        case StoryFieldKind::Choice2Es:   return node.choices.size() > 2U ? &node.choices[2].textEs : nullptr;
        case StoryFieldKind::Choice2En:   return node.choices.size() > 2U ? &node.choices[2].textEn : nullptr;
        default:                          return nullptr;
    }
}

// EN: Compute clean BFS column/row positions for all workflow nodes
// ES: Calcula posiciones BFS limpias por columna/fila para todos los nodos del workflow
void ResetWorkflowLayout(StoryEditorState& editorState) {
    const int totalNodes = static_cast<int>(editorState.sceneNodes.size());
    editorState.workflowNodePositions.clear();
    if (totalNodes == 0) {
        return;
    }

    std::vector<int> nodeDepth(static_cast<std::size_t>(totalNodes), -1);
    std::vector<int> bfsQueue;
    nodeDepth[0] = 0;
    bfsQueue.push_back(0);
    std::size_t queueHead = 0;
    while (queueHead < bfsQueue.size()) {
        const int curIdx = bfsQueue[queueHead++];
        const DialogueNode& curNode = editorState.sceneNodes[static_cast<std::size_t>(curIdx)];
        auto enqueueTarget = [&](const int targetIdx) {
            if (targetIdx >= 0 && targetIdx < totalNodes &&
                nodeDepth[static_cast<std::size_t>(targetIdx)] < 0) {
                nodeDepth[static_cast<std::size_t>(targetIdx)] = nodeDepth[static_cast<std::size_t>(curIdx)] + 1;
                bfsQueue.push_back(targetIdx);
            }
        };
        if (curNode.choices.empty()) {
            enqueueTarget(curNode.nextNodeIndex);
        } else {
            for (const DialogueChoiceOption& choice : curNode.choices) {
                enqueueTarget(choice.nextNodeIndex);
            }
        }
    }

    int maxDepth = 0;
    for (const int depthVal : nodeDepth) {
        maxDepth = std::max(maxDepth, depthVal);
    }
    for (int nodeIdx = 0; nodeIdx < totalNodes; ++nodeIdx) {
        if (nodeDepth[static_cast<std::size_t>(nodeIdx)] < 0) {
            nodeDepth[static_cast<std::size_t>(nodeIdx)] = ++maxDepth;
        }
    }

    constexpr int kColSpacing = 142;
    constexpr int kRowSpacing = 66;
    std::vector<int> colRowCount(static_cast<std::size_t>(maxDepth + 1), 0);
    editorState.workflowNodePositions.resize(static_cast<std::size_t>(totalNodes));
    editorState.workflowNodeSizes.assign(static_cast<std::size_t>(totalNodes), PointInt{110, 52});
    for (int nodeIdx = 0; nodeIdx < totalNodes; ++nodeIdx) {
        const int depthVal = nodeDepth[static_cast<std::size_t>(nodeIdx)];
        const int rowVal = colRowCount[static_cast<std::size_t>(depthVal)]++;
        editorState.workflowNodePositions[static_cast<std::size_t>(nodeIdx)] = PointInt{
            depthVal * kColSpacing,
            (rowVal % 4) * kRowSpacing + (rowVal / 4) * 14
        };
    }
}

void EnsureWorkflowLayout(StoryEditorState& editorState) {
    if (editorState.workflowNodePositions.size() != editorState.sceneNodes.size()) {
        if (editorState.workflowNodePositions.empty()) {
            ResetWorkflowLayout(editorState);
        } else {
            const std::size_t oldSize = editorState.workflowNodePositions.size();
            editorState.workflowNodePositions.resize(editorState.sceneNodes.size());
            for (std::size_t idx = oldSize; idx < editorState.sceneNodes.size(); ++idx) {
                editorState.workflowNodePositions[idx] = PointInt{
                    static_cast<int>(idx % 4U) * 142,
                    static_cast<int>(idx / 4U) * 66
                };
            }
        }
    }
    if (editorState.workflowNodeSizes.size() != editorState.sceneNodes.size()) {
        editorState.workflowNodeSizes.resize(editorState.sceneNodes.size(), PointInt{110, 52});
    }
}

void ApplyWorkflowZoom(StoryEditorState& editorState,
                       const float zoomMultiplier,
                       const PointInt anchorCanvasPos) {
    constexpr int kOriginX = 20;
    constexpr int kOriginY = 68;
    const float oldZoom = std::max(0.2F, editorState.workflowZoom);
    const float newZoom = std::clamp(oldZoom * zoomMultiplier, 0.4F, 2.5F);
    if (std::abs(newZoom - oldZoom) < 0.001F) {
        return;
    }
    const float worldX = static_cast<float>(anchorCanvasPos.posX - kOriginX + editorState.workflowScrollX) / oldZoom;
    const float worldY = static_cast<float>(anchorCanvasPos.posY - kOriginY + editorState.workflowScrollY) / oldZoom;
    editorState.workflowZoom = newZoom;
    editorState.workflowScrollX = static_cast<int>(std::round(worldX * newZoom)) - (anchorCanvasPos.posX - kOriginX);
    editorState.workflowScrollY = static_cast<int>(std::round(worldY * newZoom)) - (anchorCanvasPos.posY - kOriginY);
}

void LoadPresetOrFileScene(StoryEditorState& editorState, const bool preferFile) {
    const std::string targetPath = DialogueEngine::BuildDefaultScenePath(editorState.activeSceneKind);
    std::vector<DialogueNode> loadedNodes;
    if (preferFile && DialogueEngine::LoadSceneFile(targetPath, loadedNodes)) {
        editorState.sceneNodes = std::move(loadedNodes);
        editorState.statusBannerEs = "Escena cargada: " + targetPath;
        editorState.statusBannerEn = "Scene loaded: " + targetPath;
    } else {
        editorState.sceneNodes = DialogueEngine::BuildStoryScene(
            editorState.activeSceneKind, "{player}", "{tl}", "{vertical}",
            "eficiencia y calidad", "efficiency and quality", 1, 1, 150);
        editorState.statusBannerEs = preferFile ? "Preset cargado (sin archivo previo)." : "Preset base cargado.";
        editorState.statusBannerEn = preferFile ? "Preset loaded (no saved file)." : "Base preset loaded.";
    }
    editorState.selectedNodeIndex = editorState.sceneNodes.empty() ? -1 : 0;
    editorState.focusedField = StoryFieldKind::None;
    editorState.draggingNodeIndex = -1;
    editorState.linkingSourceNode = -1;
    editorState.linkingChoiceIndex = -1;
    ResetWorkflowLayout(editorState);
    editorState.statusTimerSeconds = 3.0F;
}

void DrawWrappedSnippet(PixelCanvas& canvas, const int posX, const int posY, const int maxWidth,
                        const std::string_view text, const ColorRGBA textColor, const int maxLines) {
    const int charsPerLine = std::max(8, maxWidth / 6);
    int lineIdx = 0;
    std::size_t cursor = 0;
    while (cursor < text.size() && lineIdx < maxLines) {
        std::size_t takeCount = std::min<std::size_t>(static_cast<std::size_t>(charsPerLine), text.size() - cursor);
        while (cursor + takeCount < text.size() &&
               (static_cast<unsigned char>(text[cursor + takeCount]) & 0xC0U) == 0x80U) {
            ++takeCount;
        }
        canvas.DrawText(posX, posY + lineIdx * 11, text.substr(cursor, takeCount), textColor, 1);
        cursor += takeCount;
        ++lineIdx;
    }
}

// EN: Draw a vector connector with orthogonal routing, arrowhead, and optional badge
// ES: Dibuja un conector vectorial con ruta ortogonal, punta de flecha y etiqueta opcional
void DrawVectorConnector(PixelCanvas& canvas,
                         const int startPosX,
                         const int startPosY,
                         const int endPosX,
                         const int endPosY,
                         const ColorRGBA lineColor,
                         const std::string_view badgeText) {
    // EN: Route forward connections through a midpoint; route backward loops below
    // ES: Enrutar conexiones hacia adelante por punto medio; bucles hacia atrás por debajo
    if (endPosX > startPosX + 12) {
        const int midPosX = (startPosX + endPosX) / 2;
        canvas.DrawLine(startPosX, startPosY, midPosX, startPosY, lineColor);
        canvas.DrawLine(midPosX, startPosY, midPosX, endPosY, lineColor);
        canvas.DrawLine(midPosX, endPosY, endPosX, endPosY, lineColor);
    } else {
        const int loopOffsetY = (startPosY <= endPosY) ? 26 : -26;
        const int detourPosY = std::clamp(std::max(startPosY, endPosY) + loopOffsetY, 78, kCanvasHeight - 36);
        canvas.DrawLine(startPosX, startPosY, startPosX + 10, startPosY, lineColor);
        canvas.DrawLine(startPosX + 10, startPosY, startPosX + 10, detourPosY, lineColor);
        canvas.DrawLine(startPosX + 10, detourPosY, endPosX - 10, detourPosY, lineColor);
        canvas.DrawLine(endPosX - 10, detourPosY, endPosX - 10, endPosY, lineColor);
        canvas.DrawLine(endPosX - 10, endPosY, endPosX, endPosY, lineColor);
    }

    // EN: Draw origin port circle and directional arrowhead at target port
    // ES: Dibujar círculo en el puerto origen y flecha direccional en el puerto destino
    canvas.FillCircle(startPosX, startPosY, 2, lineColor);
    canvas.DrawLine(endPosX, endPosY, endPosX - 5, endPosY - 4, lineColor);
    canvas.DrawLine(endPosX, endPosY, endPosX - 5, endPosY + 4, lineColor);

    if (!badgeText.empty()) {
        const RectInt badgeRect{startPosX + 4, startPosY - 7, 18, 12};
        canvas.FillRoundedRect(badgeRect, ColorRGBA{255, 255, 255, 245});
        canvas.DrawRoundedRect(badgeRect, lineColor);
        canvas.DrawText(badgeRect.posX + 4, badgeRect.posY + 2, badgeText, lineColor, 1);
    }
}

// EN: Exact Place Builder (Sims-inspired) frosted translucent palette with emerald-green accents
// ES: Paleta translúcida esmerilada exacta del Place Builder (estilo Los Sims) con acentos verde esmeralda
constexpr ColorRGBA kBuilderBackdrop{212, 224, 238, 255};
constexpr ColorRGBA kBuilderGridLine{198, 212, 228, 255};
constexpr ColorRGBA kBuilderPanelBg{244, 248, 253, 238};
constexpr ColorRGBA kBuilderPanelBorder{168, 188, 212, 255};
constexpr ColorRGBA kBuilderPanelInner{228, 237, 247, 255};
constexpr ColorRGBA kBuilderCardBg{255, 255, 255, 255};
constexpr ColorRGBA kBuilderCardHover{219, 236, 254, 255};
constexpr ColorRGBA kBuilderGreen{38, 176, 108, 255};
constexpr ColorRGBA kBuilderGreenHover{52, 205, 130, 255};
constexpr ColorRGBA kBuilderGreenBorder{24, 128, 76, 255};
constexpr ColorRGBA kBuilderGreenLight{214, 247, 228, 255};
constexpr ColorRGBA kBuilderTextDark{34, 48, 68, 255};
constexpr ColorRGBA kBuilderTextMuted{92, 112, 138, 255};

void DrawBuilderFrostedPanel(PixelCanvas& canvas, const RectInt& rect) {
    canvas.FillRoundedRect(RectInt{rect.posX + 1, rect.posY + 2, rect.width, rect.height},
                           ColorRGBA{10, 18, 32, 42});
    canvas.FillRoundedRect(rect, kBuilderPanelBg);
    canvas.DrawRoundedRect(rect, kBuilderPanelBorder);
    canvas.FillRect(RectInt{rect.posX + 2, rect.posY + 1, rect.width - 4, 1},
                    ColorRGBA{255, 255, 255, 210});
}

// EN: Place Builder style button (white/sky card, mint-green active, or solid emerald accent)
// ES: Botón estilo Place Builder (tarjeta blanca/celeste, verde menta activo o acento esmeralda)
void DrawPlaceBuilderDockBtn(PixelCanvas& canvas,
                             const RectInt btnRect,
                             const std::string_view label,
                             const PointInt mousePos,
                             const bool isActive,
                             std::vector<StoryUiHit>& uiHits,
                             const StoryActionKind actionKind,
                             const int paramVal = 0,
                             const bool greenAccent = false) {
    const bool hovered = btnRect.Contains(mousePos.posX, mousePos.posY);
    const ColorRGBA fillColor = greenAccent
        ? (hovered ? kBuilderGreenHover : kBuilderGreen)
        : (isActive ? kBuilderGreenLight : (hovered ? kBuilderCardHover : kBuilderCardBg));
    const ColorRGBA borderColor = greenAccent
        ? kBuilderGreenBorder
        : (isActive ? kBuilderGreen : kBuilderPanelBorder);
    const ColorRGBA inkColor = greenAccent ? ColorRGBA{255, 255, 255, 255} : kBuilderTextDark;
    canvas.FillRoundedRect(btnRect, fillColor);
    canvas.DrawRoundedRect(btnRect, borderColor);
    const int textW = canvas.MeasureTextWidth(label, 1);
    canvas.DrawText(btnRect.posX + (btnRect.width - textW) / 2,
                    btnRect.posY + (btnRect.height - 7) / 2,
                    label, inkColor, 1);
    uiHits.push_back(StoryUiHit{btnRect, actionKind, paramVal, StoryFieldKind::None});
}

// EN: Render main wireframe scene preview panel (Top Visual Stage + Bottom Dialogue Box)
// ES: Renderiza el panel principal de vista previa de escena del wireframe (Escenario arriba + Diálogo abajo)
void RenderSlidesView(PixelCanvas& canvas,
                      StoryEditorState& editorState,
                      const PointInt mousePos,
                      std::vector<StoryUiHit>& uiHits) {
    const GameLanguage lang = editorState.activeLang;
    const int totalNodes = static_cast<int>(editorState.sceneNodes.size());
    constexpr int kWorkX = 128;
    constexpr int kWorkY = 32;
    constexpr int kWorkW = kCanvasWidth - 136;
    constexpr int kWorkH = 296;
    const RectInt mainPreviewPanel{kWorkX, kWorkY, kWorkW, kWorkH};
    DrawBuilderFrostedPanel(canvas, mainPreviewPanel);

    if (totalNodes == 0) {
        canvas.DrawText(kWorkX + 110, kWorkY + 138,
                        PickLangText(lang, "Escena vacia. Usa +Add en Escenas.", "Empty scene. Use +Add in Scenes."),
                        kBuilderTextMuted, 1);
        return;
    }

    editorState.selectedNodeIndex = std::clamp(editorState.selectedNodeIndex, 0, totalNodes - 1);
    const DialogueNode* activeNodePtr = editorState.isPreviewActive
        ? editorState.previewEngine.GetCurrentNode()
        : &editorState.sceneNodes[static_cast<std::size_t>(editorState.selectedNodeIndex)];

    if (activeNodePtr == nullptr) {
        // EN: Preview finished screen inside the main preview panel
        // ES: Pantalla de escena finalizada dentro del panel principal de vista previa
        canvas.DrawText(kWorkX + 185, kWorkY + 110,
                        PickLangText(lang, "Escena finalizada.", "Scene finished."),
                        kBuilderTextDark, 1);
        canvas.DrawText(kWorkX + 170, kWorkY + 132,
                        std::string(PickLangText(lang, "Recompensa total: $", "Total reward: $")) +
                            std::to_string(editorState.previewRewardTotal),
                        kBuilderGreenBorder, 1);
        DrawPlaceBuilderDockBtn(canvas, RectInt{kWorkX + 116, kWorkY + 168, 128, 26},
                                PickLangText(lang, "Reiniciar", "Restart"),
                                mousePos, false, uiHits, StoryActionKind::PreviewRestart);
        DrawPlaceBuilderDockBtn(canvas, RectInt{kWorkX + 258, kWorkY + 168, 128, 26},
                                PickLangText(lang, "Detener", "Stop"),
                                mousePos, true, uiHits, StoryActionKind::PreviewClose, 0, true);
        return;
    }

    const DialogueNode& activeSlide = *activeNodePtr;
    const ColorRGBA moodColor = GetMoodAccentColor(activeSlide.speakerMood);
    const int displayNum = editorState.isPreviewActive
        ? static_cast<int>(editorState.previewEngine.GetCurrentNodeNumber()) + 1
        : (editorState.selectedNodeIndex + 1);

    // EN: Top Visual Stage inside the preview frame
    // ES: Escenario visual superior dentro del marco de vista previa
    const RectInt stageBox{kWorkX + 8, kWorkY + 8, kWorkW - 16, 174};
    canvas.FillRoundedRect(stageBox, kBuilderPanelInner);
    canvas.DrawRoundedRect(stageBox, kBuilderPanelBorder);
    canvas.FillRect(RectInt{stageBox.posX + 2, stageBox.posY + 2, stageBox.width - 4, 3}, moodColor);

    const std::string headerText = std::string(PickLangText(lang, "Vista previa escena  #", "Scene Preview  #")) +
                                   std::to_string(displayNum) + " / " + std::to_string(totalNodes);
    canvas.DrawText(stageBox.posX + 8, stageBox.posY + 10, headerText, kBuilderTextDark, 1);

    if (editorState.isPreviewActive) {
        canvas.DrawText(stageBox.posX + 240, stageBox.posY + 10,
                        "$" + std::to_string(editorState.previewRewardTotal), kBuilderGreenBorder, 1);
        DrawPlaceBuilderDockBtn(canvas, RectInt{stageBox.posX + stageBox.width - 148, stageBox.posY + 6, 68, 19},
                                PickLangText(lang, "Reiniciar", "Restart"),
                                mousePos, false, uiHits, StoryActionKind::PreviewRestart);
        DrawPlaceBuilderDockBtn(canvas, RectInt{stageBox.posX + stageBox.width - 74, stageBox.posY + 6, 68, 19},
                                PickLangText(lang, "Detener", "Stop"),
                                mousePos, true, uiHits, StoryActionKind::PreviewClose, 0, true);
    } else {
        DrawPlaceBuilderDockBtn(canvas, RectInt{stageBox.posX + stageBox.width - 154, stageBox.posY + 6, 74, 19},
                                PickLangText(lang, "Editar", "Edit"),
                                mousePos, false, uiHits, StoryActionKind::SetViewMode,
                                static_cast<int>(EditorViewMode::Edit));
        DrawPlaceBuilderDockBtn(canvas, RectInt{stageBox.posX + stageBox.width - 74, stageBox.posY + 6, 68, 19},
                                PickLangText(lang, "Probar", "Play"),
                                mousePos, false, uiHits, StoryActionKind::TogglePreview, 0, true);
    }

    // EN: Character sprite stage + speaker badge + animation info
    // ES: Escenario del sprite del personaje + placa de hablante + animación
    const int spriteFrameX = activeSlide.isPlayerSpeaking
        ? (stageBox.posX + stageBox.width - 104)
        : (stageBox.posX + 18);
    const RectInt spriteFrame{spriteFrameX, stageBox.posY + 42, 86, 86};
    canvas.FillRoundedRect(spriteFrame, kBuilderCardBg);
    canvas.DrawRoundedRect(spriteFrame, moodColor);
    DrawAnimatedNodeSprite(canvas, editorState, activeSlide, spriteFrame, activeSlide.isPlayerSpeaking, moodColor);

    const int infoX = activeSlide.isPlayerSpeaking ? (stageBox.posX + 20) : (stageBox.posX + 118);
    const RectInt speakerPill{infoX, stageBox.posY + 48, 220, 22};
    DrawSnesTintedPanel(canvas, speakerPill, moodColor, false);
    DrawSnesShadowText(canvas, speakerPill.posX + 10, speakerPill.posY + 7,
                       activeSlide.speakerName.empty() ? "?" : activeSlide.speakerName,
                       ColorRGBA{255, 255, 255, 255});
    canvas.DrawText(infoX + 2, stageBox.posY + 78,
                    std::string(PickLangText(lang, activeSlide.roleEs, activeSlide.roleEn)) +
                        "  [" + std::string(GetMoodLabel(activeSlide.speakerMood, lang)) + "]",
                    kBuilderTextDark, 1);
    canvas.DrawText(infoX + 2, stageBox.posY + 96,
                    "Sprite: " + std::string(GetSpriteLabel(activeSlide.spriteId, lang)) +
                        "  |  Anim: " + std::string(GetAnimLabel(activeSlide.animKind, lang)),
                    kBuilderTextMuted, 1);

    // EN: Horizontal divider & bottom dialogue box matching the wireframe layout
    // ES: Divisor horizontal y caja de diálogo inferior siguiendo el wireframe
    const RectInt dialogBox{kWorkX + 8, kWorkY + 190, kWorkW - 16, 98};
    DrawHadesDialogueBox(canvas, dialogBox,
                         activeSlide.speakerName.empty() ? "?" : activeSlide.speakerName,
                         PickLangText(lang, activeSlide.roleEs, activeSlide.roleEn),
                         activeSlide.choices.empty());
    const std::string& displayText = editorState.isPreviewActive
        ? editorState.previewEngine.GetRevealedText(lang)
        : ((lang == GameLanguage::English) ? activeSlide.textEn : activeSlide.textEs);
    DrawWrappedSnippet(canvas, dialogBox.posX + 18, dialogBox.posY + 14,
                       dialogBox.width - 42, displayText, ColorRGBA{26, 24, 28, 255}, 4);
    if (editorState.isPreviewActive) {
        uiHits.push_back(StoryUiHit{dialogBox, StoryActionKind::PreviewAdvance, 0, StoryFieldKind::None});
    }

    // EN: Bottom row inside dialogue box: choices or Continue / Next link
    // ES: Fila inferior dentro de la caja de diálogo: opciones o Continuar / Siguiente
    if (activeSlide.choices.empty()) {
        if (editorState.isPreviewActive) {
            DrawPlaceBuilderDockBtn(canvas, RectInt{dialogBox.posX + dialogBox.width - 134, dialogBox.posY + 72, 124, 22},
                                    PickLangText(lang, "Continuar >", "Continue >"),
                                    mousePos, true, uiHits, StoryActionKind::PreviewAdvance, 0, true);
        } else {
            const std::string nextLabel = activeSlide.nextNodeIndex >= 0
                ? (std::string(PickLangText(lang, "Siguiente -> Escena #", "Next -> Scene #")) +
                   std::to_string(activeSlide.nextNodeIndex))
                : std::string(PickLangText(lang, "Fin de escena (END)", "End of scene (END)"));
            canvas.DrawText(dialogBox.posX + 10, dialogBox.posY + 78, nextLabel,
                            activeSlide.nextNodeIndex >= 0 ? kBuilderGreenBorder : kRedDanger, 1);
            if (activeSlide.nextNodeIndex >= 0 && activeSlide.nextNodeIndex < totalNodes) {
                DrawPlaceBuilderDockBtn(canvas, RectInt{dialogBox.posX + dialogBox.width - 114, dialogBox.posY + 72, 104, 22},
                                        PickLangText(lang, "Ir a Escena >", "Go Scene >"),
                                        mousePos, false, uiHits, StoryActionKind::SelectNode, activeSlide.nextNodeIndex);
            }
        }
    } else {
        int chipX = dialogBox.posX + 8;
        for (int cIdx = 0; cIdx < static_cast<int>(activeSlide.choices.size()) && cIdx < 3; ++cIdx) {
            const DialogueChoiceOption& opt = activeSlide.choices[static_cast<std::size_t>(cIdx)];
            const RectInt chipRect{chipX, dialogBox.posY + 66, 154, 28};
            const std::string chipLabel = std::to_string(cIdx + 1) + ". " +
                TruncateLabel(PickLangText(lang, opt.textEs, opt.textEn), 18);
            if (editorState.isPreviewActive) {
                DrawPlaceBuilderDockBtn(canvas, chipRect, chipLabel, mousePos, false, uiHits,
                                        StoryActionKind::PreviewChoice, cIdx);
            } else if (opt.nextNodeIndex >= 0 && opt.nextNodeIndex < totalNodes) {
                DrawPlaceBuilderDockBtn(canvas, chipRect, chipLabel + " ->#" + std::to_string(opt.nextNodeIndex),
                                        mousePos, false, uiHits, StoryActionKind::SelectNode, opt.nextNodeIndex);
            } else {
                DrawPlaceBuilderDockBtn(canvas, chipRect, chipLabel, mousePos, false, uiHits,
                                        StoryActionKind::None, 0);
            }
            chipX += 158;
        }
    }
}

// EN: Scanline-fill and stroke a 4-point convex flowchart polygon (Diamond / Parallelogram)
// ES: Rellena por líneas horizontales y traza el borde de un polígono convexo de diagrama de flujo
void FillAndStrokeConvexQuad(PixelCanvas& canvas,
                             const PointInt p0,
                             const PointInt p1,
                             const PointInt p2,
                             const PointInt p3,
                             const ColorRGBA fillCol,
                             const ColorRGBA borderCol) {
    const std::array<PointInt, 4> pts = {{p0, p1, p2, p3}};
    int minY = pts[0].posY;
    int maxY = pts[0].posY;
    for (const PointInt pt : pts) {
        minY = std::min(minY, pt.posY);
        maxY = std::max(maxY, pt.posY);
    }
    for (int scanY = minY; scanY <= maxY; ++scanY) {
        int leftX = 100000;
        int rightX = -100000;
        for (std::size_t edgeIdx = 0; edgeIdx < 4U; ++edgeIdx) {
            const PointInt aPt = pts[edgeIdx];
            const PointInt bPt = pts[(edgeIdx + 1U) % 4U];
            if ((aPt.posY <= scanY && bPt.posY > scanY) ||
                (bPt.posY <= scanY && aPt.posY > scanY)) {
                const float t = static_cast<float>(scanY - aPt.posY) / static_cast<float>(bPt.posY - aPt.posY);
                const int hitX = aPt.posX + static_cast<int>(std::round(t * static_cast<float>(bPt.posX - aPt.posX)));
                leftX = std::min(leftX, hitX);
                rightX = std::max(rightX, hitX);
            }
        }
        if (leftX <= rightX) {
            canvas.FillRect(RectInt{leftX, scanY, rightX - leftX + 1, 1}, fillCol);
        }
    }
    for (std::size_t edgeIdx = 0; edgeIdx < 4U; ++edgeIdx) {
        const PointInt aPt = pts[edgeIdx];
        const PointInt bPt = pts[(edgeIdx + 1U) % 4U];
        canvas.DrawLine(aPt.posX, aPt.posY, bPt.posX, bPt.posY, borderCol);
    }
}

// EN: Standard flowchart symbols: Terminator (Oval), Process (Rect), Decision (Diamond), I/O (Parallelogram)
// ES: Símbolos estándar de diagrama de flujo: Terminal (Óvalo), Proceso (Rect.), Decisión (Rombo), E/S (Paralelogramo)
void DrawFlowchartTerminator(PixelCanvas& canvas,
                             const RectInt bounds,
                             const ColorRGBA fillCol,
                             const ColorRGBA borderCol) {
    const int radius = std::max(4, bounds.height / 2);
    const int centerY = bounds.posY + radius;
    const int leftCapX = bounds.posX + radius;
    const int rightCapX = bounds.posX + bounds.width - radius;
    canvas.FillCircle(leftCapX, centerY, radius, borderCol);
    canvas.FillCircle(rightCapX, centerY, radius, borderCol);
    canvas.FillRect(RectInt{leftCapX, bounds.posY, std::max(1, rightCapX - leftCapX), bounds.height + 1}, borderCol);
    const int innerR = std::max(2, radius - 1);
    canvas.FillCircle(leftCapX, centerY, innerR, fillCol);
    canvas.FillCircle(rightCapX, centerY, innerR, fillCol);
    canvas.FillRect(RectInt{leftCapX, bounds.posY + 1, std::max(1, rightCapX - leftCapX), std::max(1, bounds.height - 1)}, fillCol);
}

void DrawFlowchartDiamond(PixelCanvas& canvas,
                          const RectInt bounds,
                          const ColorRGBA fillCol,
                          const ColorRGBA borderCol) {
    const int midX = bounds.posX + bounds.width / 2;
    const int midY = bounds.posY + bounds.height / 2;
    FillAndStrokeConvexQuad(canvas,
                            PointInt{midX, bounds.posY},
                            PointInt{bounds.posX + bounds.width, midY},
                            PointInt{midX, bounds.posY + bounds.height},
                            PointInt{bounds.posX, midY},
                            fillCol, borderCol);
}

void DrawFlowchartParallelogram(PixelCanvas& canvas,
                                const RectInt bounds,
                                const ColorRGBA fillCol,
                                const ColorRGBA borderCol,
                                const int skew) {
    FillAndStrokeConvexQuad(canvas,
                            PointInt{bounds.posX + skew, bounds.posY},
                            PointInt{bounds.posX + bounds.width, bounds.posY},
                            PointInt{bounds.posX + bounds.width - skew, bounds.posY + bounds.height},
                            PointInt{bounds.posX, bounds.posY + bounds.height},
                            fillCol, borderCol);
}

void DrawFlowchartProcess(PixelCanvas& canvas,
                          const RectInt bounds,
                          const ColorRGBA fillCol,
                          const ColorRGBA borderCol) {
    canvas.FillRect(bounds, fillCol);
    canvas.DrawRect(bounds, borderCol);
}

// EN: Render node-graph workflow with flowchart symbols and interactive vector connectors
// ES: Renderiza el grafo de flujo con símbolos de diagrama de flujo y conectores vectoriales interactivos
void RenderWorkflowView(PixelCanvas& canvas,
                        StoryEditorState& editorState,
                        const PointInt mousePos,
                        std::vector<StoryUiHit>& uiHits) {
    const GameLanguage lang = editorState.activeLang;
    const int totalNodes = static_cast<int>(editorState.sceneNodes.size());
    constexpr int kWorkX = 8;
    constexpr int kWorkW = kCanvasWidth - 16;
    const RectInt graphPanel{kWorkX, 32, kWorkW, 296};
    DrawBuilderFrostedPanel(canvas, graphPanel);

    // EN: Top legend, zoom (- / 1.0x / +), scroll, auto-layout, and add-node toolbar
    // ES: Leyenda superior, zoom (- / 1.0x / +), desplazamiento, auto-ordenar y añadir nodo
    canvas.DrawText(kWorkX + 8, 40,
                    PickLangText(lang, "Mover=Arras. | Enlazar=Pto | Fondo=Paneo",
                                 "Move=Drag | Link=Port | Bg=Pan"),
                    kBuilderTextMuted, 1);

    DrawPlaceBuilderDockBtn(canvas, RectInt{kWorkX + 302, 36, 18, 20}, "-",
                            mousePos, false, uiHits, StoryActionKind::WorkflowZoomOut);
    const int zoomPct = static_cast<int>(editorState.workflowZoom * 100.0F + 0.5F);
    const std::string zoomStr = std::to_string(zoomPct / 100) + "." +
                                std::to_string((zoomPct / 10) % 10) + "x";
    const RectInt zoomPill{kWorkX + 322, 36, 34, 20};
    canvas.FillRoundedRect(zoomPill, kBuilderPanelInner);
    canvas.DrawRoundedRect(zoomPill, kBuilderPanelBorder);
    canvas.DrawText(zoomPill.posX + 5, zoomPill.posY + 6, zoomStr, kBuilderTextDark, 1);
    DrawPlaceBuilderDockBtn(canvas, RectInt{kWorkX + 358, 36, 18, 20}, "+",
                            mousePos, false, uiHits, StoryActionKind::WorkflowZoomIn);

    DrawPlaceBuilderDockBtn(canvas, RectInt{kWorkX + 382, 36, 42, 20}, "Auto",
                            mousePos, false, uiHits, StoryActionKind::ResetWorkflowLayout);
    DrawPlaceBuilderDockBtn(canvas, RectInt{kWorkX + 428, 36, 32, 20}, "<<",
                            mousePos, false, uiHits, StoryActionKind::WorkflowScrollLeft);
    DrawPlaceBuilderDockBtn(canvas, RectInt{kWorkX + 464, 36, 32, 20}, ">>",
                            mousePos, false, uiHits, StoryActionKind::WorkflowScrollRight);
    DrawPlaceBuilderDockBtn(canvas, RectInt{kWorkX + 500, 36, 52, 20}, "+Add",
                            mousePos, false, uiHits, StoryActionKind::AddNode, 0, true);
    DrawPlaceBuilderDockBtn(canvas, RectInt{kWorkX + 556, 36, 60, 20}, PickLangText(lang, "Editar", "Edit"),
                            mousePos, false, uiHits, StoryActionKind::SetViewMode,
                            static_cast<int>(EditorViewMode::Edit));

    // EN: Matte black workflow viewport with navy blue grid lines scaled by zoom
    // ES: Área del workflow en negro mate con rejilla color azul marino escalada por el zoom
    const RectInt canvasArea{kWorkX + 4, 60, kWorkW - 8, 264};
    constexpr ColorRGBA kMatteBlackBg{14, 15, 18, 255};
    constexpr ColorRGBA kNavyGridLine{22, 44, 92, 255};
    canvas.FillRoundedRect(canvasArea, kMatteBlackBg);
    const float zoom = editorState.workflowZoom;
    const int gridStep = std::max(12, static_cast<int>(std::round(24.0F * zoom)));
    const int gridOffsetX = ((editorState.workflowScrollX % gridStep) + gridStep) % gridStep;
    const int gridOffsetY = ((editorState.workflowScrollY % gridStep) + gridStep) % gridStep;
    for (int gx = canvasArea.posX + (gridStep - gridOffsetX) % gridStep;
         gx < canvasArea.posX + canvasArea.width;
         gx += gridStep) {
        canvas.DrawLine(gx, canvasArea.posY + 1, gx, canvasArea.posY + canvasArea.height - 2, kNavyGridLine);
    }
    for (int gy = canvasArea.posY + (gridStep - gridOffsetY) % gridStep;
         gy < canvasArea.posY + canvasArea.height;
         gy += gridStep) {
        canvas.DrawLine(canvasArea.posX + 1, gy, canvasArea.posX + canvasArea.width - 2, gy, kNavyGridLine);
    }
    canvas.DrawRoundedRect(canvasArea, kBuilderPanelBorder);
    uiHits.push_back(StoryUiHit{canvasArea, StoryActionKind::PanWorkflowCanvas, 0, StoryFieldKind::None});

    if (totalNodes == 0) {
        return;
    }

    EnsureWorkflowLayout(editorState);

    int maxPosX = 0;
    for (int nodeIdx = 0; nodeIdx < totalNodes; ++nodeIdx) {
        const PointInt& nodePos = editorState.workflowNodePositions[static_cast<std::size_t>(nodeIdx)];
        const PointInt& nodeSize = editorState.workflowNodeSizes[static_cast<std::size_t>(nodeIdx)];
        maxPosX = std::max(maxPosX, static_cast<int>(std::round(static_cast<float>(nodePos.posX + nodeSize.posX) * zoom)));
    }
    const int maxScrollX = std::max(800, maxPosX);
    editorState.workflowScrollX = std::clamp(editorState.workflowScrollX, -800, maxScrollX);
    editorState.workflowScrollY = std::clamp(editorState.workflowScrollY, -600, 1200);

    std::vector<RectInt> cardRects(static_cast<std::size_t>(totalNodes));
    for (int nodeIdx = 0; nodeIdx < totalNodes; ++nodeIdx) {
        const PointInt& nodePos = editorState.workflowNodePositions[static_cast<std::size_t>(nodeIdx)];
        const PointInt& nodeSize = editorState.workflowNodeSizes[static_cast<std::size_t>(nodeIdx)];
        const int nodeW = std::max(44, static_cast<int>(std::round(static_cast<float>(nodeSize.posX) * zoom)));
        const int nodeH = std::max(26, static_cast<int>(std::round(static_cast<float>(nodeSize.posY) * zoom)));
        cardRects[static_cast<std::size_t>(nodeIdx)] = RectInt{
            kWorkX + 12 + static_cast<int>(std::round(static_cast<float>(nodePos.posX) * zoom)) - editorState.workflowScrollX,
            68 + static_cast<int>(std::round(static_cast<float>(nodePos.posY) * zoom)) - editorState.workflowScrollY,
            nodeW,
            nodeH
        };
    }

    // EN: Scissor-clip all flowchart shapes and connectors cleanly to the matte-black viewport
    // ES: Recortar con precisión todos los símbolos y conectores al área negro mate del workflow
    const RectInt clipArea{canvasArea.posX + 1, canvasArea.posY + 1, canvasArea.width - 2, canvasArea.height - 2};
    canvas.SetClipRect(clipArea);

    // EN: First pass: draw all vector connectors behind node cards
    // ES: Primera pasada: dibujar todos los conectores vectoriales detrás de las tarjetas
    constexpr std::array<ColorRGBA, 3> kChoiceColors = {{
        ColorRGBA{248, 166, 48, 255},
        ColorRGBA{56, 212, 128, 255},
        ColorRGBA{176, 112, 248, 255}
    }};
    const ColorRGBA kLinearColor{72, 168, 255, 255};
    const int endStubLen = std::max(10, static_cast<int>(std::round(16.0F * zoom)));
    const int endPillW = std::max(24, static_cast<int>(std::round(28.0F * zoom)));
    const int endPillH = std::max(12, static_cast<int>(std::round(13.0F * zoom)));

    for (int nodeIdx = 0; nodeIdx < totalNodes; ++nodeIdx) {
        const DialogueNode& node = editorState.sceneNodes[static_cast<std::size_t>(nodeIdx)];
        const RectInt& srcRect = cardRects[static_cast<std::size_t>(nodeIdx)];
        const int srcPortX = srcRect.posX + srcRect.width;

        if (node.choices.empty()) {
            const int srcPortY = srcRect.posY + srcRect.height / 2;
            if (node.nextNodeIndex >= 0 && node.nextNodeIndex < totalNodes) {
                const RectInt& dstRect = cardRects[static_cast<std::size_t>(node.nextNodeIndex)];
                DrawVectorConnector(canvas, srcPortX, srcPortY,
                                    dstRect.posX, dstRect.posY + dstRect.height / 2,
                                    kLinearColor, "");
            } else {
                const int endStubX = srcPortX + endStubLen;
                canvas.DrawLine(srcPortX, srcPortY, endStubX, srcPortY, kRedDanger);
                const RectInt endPill{endStubX, srcPortY - endPillH / 2, endPillW, endPillH};
                DrawFlowchartTerminator(canvas, endPill, ColorRGBA{255, 232, 232, 255}, kRedDanger);
                canvas.DrawText(endPill.posX + (endPillW - 18) / 2, endPill.posY + (endPillH - 7) / 2,
                                "END", kRedDanger, 1);
            }
        } else {
            const int choiceCount = static_cast<int>(node.choices.size());
            const int srcStepY = std::max(8, srcRect.height / 4);
            for (int choiceIdx = 0; choiceIdx < choiceCount && choiceIdx < 3; ++choiceIdx) {
                const DialogueChoiceOption& choice = node.choices[static_cast<std::size_t>(choiceIdx)];
                const ColorRGBA branchCol = kChoiceColors[static_cast<std::size_t>(choiceIdx)];
                const int portOffsetY = srcStepY + choiceIdx * srcStepY;
                const int srcPortY = srcRect.posY + portOffsetY;
                const std::string badge = std::to_string(choiceIdx + 1);
                if (choice.nextNodeIndex >= 0 && choice.nextNodeIndex < totalNodes) {
                    const RectInt& dstRect = cardRects[static_cast<std::size_t>(choice.nextNodeIndex)];
                    const int dstStepY = std::max(8, dstRect.height / 4);
                    DrawVectorConnector(canvas, srcPortX, srcPortY,
                                        dstRect.posX, dstRect.posY + dstStepY + (choiceIdx % 2) * dstStepY,
                                        branchCol, badge);
                } else {
                    const int endStubX = srcPortX + endStubLen;
                    canvas.DrawLine(srcPortX, srcPortY, endStubX, srcPortY, kRedDanger);
                    const RectInt endPill{endStubX, srcPortY - endPillH / 2, endPillW, endPillH};
                    DrawFlowchartTerminator(canvas, endPill, ColorRGBA{255, 232, 232, 255}, kRedDanger);
                    canvas.DrawText(endPill.posX + (endPillW - 18) / 2, endPill.posY + (endPillH - 7) / 2,
                                    "END", kRedDanger, 1);
                }
            }
        }
    }

    // EN: Second pass: draw flowchart symbol nodes over connectors (pixel-clipped to graph viewport)
    // ES: Segunda pasada: dibujar símbolos de diagrama de flujo sobre conectores (recorte por píxel)
    for (int nodeIdx = 0; nodeIdx < totalNodes; ++nodeIdx) {
        const RectInt& cardRect = cardRects[static_cast<std::size_t>(nodeIdx)];
        if (cardRect.posX + cardRect.width < clipArea.posX ||
            cardRect.posX > clipArea.posX + clipArea.width ||
            cardRect.posY + cardRect.height < clipArea.posY ||
            cardRect.posY > clipArea.posY + clipArea.height) {
            continue;
        }
        const DialogueNode& node = editorState.sceneNodes[static_cast<std::size_t>(nodeIdx)];
        const bool isSelected = (nodeIdx == editorState.selectedNodeIndex);
        const bool isHovered = clipArea.Contains(mousePos.posX, mousePos.posY) &&
                               cardRect.Contains(mousePos.posX, mousePos.posY);
        const ColorRGBA fillCol = isSelected ? kBuilderGreenLight : (isHovered ? kBuilderCardHover : kBuilderCardBg);
        const ColorRGBA borderCol = isSelected ? kBuilderGreen : GetMoodAccentColor(node.speakerMood);

        const bool isDecision = !node.choices.empty();
        const bool isStartTerminal = (nodeIdx == 0 && !isDecision);
        const bool isPlayerIO = (node.isPlayerSpeaking && !isDecision && !isStartTerminal);
        const int paraSkew = std::max(3, cardRect.height / 5);

        if (isDecision) {
            DrawFlowchartDiamond(canvas, cardRect, fillCol, borderCol);
        } else if (isStartTerminal) {
            DrawFlowchartTerminator(canvas, cardRect, fillCol, borderCol);
        } else if (isPlayerIO) {
            DrawFlowchartParallelogram(canvas, cardRect, fillCol, borderCol, paraSkew);
        } else {
            DrawFlowchartProcess(canvas, cardRect, fillCol, borderCol);
        }

        const int textPadX = isDecision ? std::max(10, cardRect.width / 5)
                                        : (isStartTerminal ? std::max(10, cardRect.height / 3)
                                                           : (isPlayerIO ? (paraSkew + 4) : 6));
        const int availTextW = std::max(24, cardRect.width - textPadX * (isDecision ? 2 : 1) - 6);
        const std::size_t maxNameChars = static_cast<std::size_t>(std::max(3, (availTextW - 18) / 6));
        const std::size_t maxLineChars = static_cast<std::size_t>(std::max(4, availTextW / 6));
        canvas.DrawText(cardRect.posX + textPadX, cardRect.posY + std::max(5, cardRect.height / 6),
                        "#" + std::to_string(nodeIdx) + " " +
                        TruncateLabel(node.speakerName.empty() ? "?" : node.speakerName, maxNameChars),
                        kBuilderTextDark, 1);
        if (cardRect.height >= 42) {
            const std::string& cardText = (lang == GameLanguage::English) ? node.textEn : node.textEs;
            canvas.DrawText(cardRect.posX + textPadX, cardRect.posY + cardRect.height / 2 - 4,
                            TruncateLabel(cardText, maxLineChars),
                            kBuilderTextMuted, 1);
        }
        const std::string cardFooter = isDecision
            ? (std::to_string(node.choices.size()) + " opt")
            : (isStartTerminal ? std::string(PickLangText(lang, "INICIO", "START"))
                               : (node.nextNodeIndex >= 0 ? ("->" + std::to_string(node.nextNodeIndex)) : "END"));
        canvas.DrawText(cardRect.posX + textPadX, cardRect.posY + cardRect.height - 13, cardFooter,
                        isDecision ? kBuilderGreenBorder : kLinearColor, 1);
        uiHits.push_back(StoryUiHit{cardRect, StoryActionKind::SelectNode, nodeIdx, StoryFieldKind::None});

        // EN: Edge and corner resize handles (right=1, bottom=2, corner=3, left=4)
        // ES: Asas de redimensionado en bordes y esquina (derecha=1, abajo=2, esquina=3, izquierda=4)
        const RectInt rightEdgeHit{cardRect.posX + cardRect.width - 4, cardRect.posY + 4, 8, std::max(6, cardRect.height - 10)};
        const RectInt bottomEdgeHit{cardRect.posX + 6, cardRect.posY + cardRect.height - 4, std::max(6, cardRect.width - 12), 8};
        const RectInt cornerHit{cardRect.posX + cardRect.width - 6, cardRect.posY + cardRect.height - 6, 10, 10};
        const RectInt leftEdgeHit{cardRect.posX - 4, cardRect.posY + 4, 8, std::max(6, cardRect.height - 10)};

        uiHits.push_back(StoryUiHit{rightEdgeHit, StoryActionKind::ResizeWorkflowNode, (nodeIdx << 3) | 1, StoryFieldKind::None});
        uiHits.push_back(StoryUiHit{bottomEdgeHit, StoryActionKind::ResizeWorkflowNode, (nodeIdx << 3) | 2, StoryFieldKind::None});
        uiHits.push_back(StoryUiHit{leftEdgeHit, StoryActionKind::ResizeWorkflowNode, (nodeIdx << 3) | 4, StoryFieldKind::None});
        uiHits.push_back(StoryUiHit{cornerHit, StoryActionKind::ResizeWorkflowNode, (nodeIdx << 3) | 3, StoryFieldKind::None});

        if (isSelected || cornerHit.Contains(mousePos.posX, mousePos.posY) ||
            rightEdgeHit.Contains(mousePos.posX, mousePos.posY) ||
            bottomEdgeHit.Contains(mousePos.posX, mousePos.posY) ||
            leftEdgeHit.Contains(mousePos.posX, mousePos.posY)) {
            canvas.FillRect(RectInt{cardRect.posX + cardRect.width - 4, cardRect.posY + cardRect.height - 4, 4, 4}, kBuilderGreen);
        }

        // EN: Interactive output port handles on the right edge of each card for link rewiring
        // ES: Puertos de salida interactivos en el borde derecho de cada tarjeta para re-enlazar
        const int portX = cardRect.posX + cardRect.width;
        const int nodeStepY = std::max(8, cardRect.height / 4);
        if (node.choices.empty()) {
            const int portY = cardRect.posY + cardRect.height / 2;
            const RectInt portHit{portX - 6, portY - 6, 12, 12};
            const bool portHovered = portHit.Contains(mousePos.posX, mousePos.posY);
            canvas.FillCircle(portX, portY, portHovered ? 5 : 4, kLinearColor);
            canvas.FillCircle(portX, portY, 2, kBuilderCardBg);
            uiHits.push_back(StoryUiHit{portHit, StoryActionKind::StartWorkflowLink, (nodeIdx << 4), StoryFieldKind::None});
        } else {
            const int choiceCount = static_cast<int>(node.choices.size());
            for (int choiceIdx = 0; choiceIdx < choiceCount && choiceIdx < 3; ++choiceIdx) {
                const int portY = cardRect.posY + nodeStepY + choiceIdx * nodeStepY;
                const RectInt portHit{portX - 6, portY - 6, 12, 12};
                const bool portHovered = portHit.Contains(mousePos.posX, mousePos.posY);
                const ColorRGBA portCol = kChoiceColors[static_cast<std::size_t>(choiceIdx)];
                canvas.FillCircle(portX, portY, portHovered ? 5 : 4, portCol);
                canvas.FillCircle(portX, portY, 2, kBuilderCardBg);
                uiHits.push_back(StoryUiHit{portHit, StoryActionKind::StartWorkflowLink,
                                            (nodeIdx << 4) | (choiceIdx + 1), StoryFieldKind::None});
            }
        }
    }

    // EN: Live rubber-band vector connector while dragging a link from an output port
    // ES: Conector vectorial en vivo mientras se arrastra un enlace desde un puerto de salida
    if (editorState.linkingSourceNode >= 0 &&
        editorState.linkingSourceNode < totalNodes) {
        const RectInt& srcCard = cardRects[static_cast<std::size_t>(editorState.linkingSourceNode)];
        const int srcX = srcCard.posX + srcCard.width;
        const int srcStepY = std::max(8, srcCard.height / 4);
        const int srcY = (editorState.linkingChoiceIndex >= 0)
            ? (srcCard.posY + srcStepY + editorState.linkingChoiceIndex * srcStepY)
            : (srcCard.posY + srcCard.height / 2);
        const ColorRGBA activeLinkCol = (editorState.linkingChoiceIndex >= 0 && editorState.linkingChoiceIndex < 3)
            ? kChoiceColors[static_cast<std::size_t>(editorState.linkingChoiceIndex)]
            : kLinearColor;
        DrawVectorConnector(canvas, srcX, srcY, mousePos.posX, mousePos.posY, activeLinkCol, "");
    }
    canvas.ResetClipRect();
}

std::vector<StoryUiHit> RenderStoryEditor(PixelCanvas& canvas,
                                          StoryEditorState& editorState,
                                          const PointInt mousePos) {
    std::vector<StoryUiHit> uiHits;
    const GameLanguage lang = editorState.activeLang;
    canvas.Clear(kBuilderBackdrop);
    for (int gridX = 0; gridX < kCanvasWidth; gridX += 24) {
        canvas.DrawLine(gridX, 0, gridX, kCanvasHeight - 1, kBuilderGridLine);
    }
    for (int gridY = 0; gridY < kCanvasHeight; gridY += 24) {
        canvas.DrawLine(0, gridY, kCanvasWidth - 1, gridY, kBuilderGridLine);
    }

    auto drawActionBtn = [&](const RectInt rect, const std::string_view labelText,
                             const ColorRGBA baseCol, const StoryActionKind actionKind,
                             const int paramIdx = 0) {
        const bool isHovered = rect.Contains(mousePos.posX, mousePos.posY);
        DrawSnesTintedPanel(canvas, rect, baseCol, isHovered);
        const int textW = canvas.MeasureTextWidth(labelText, 1);
        DrawSnesShadowText(canvas, rect.posX + (rect.width - textW) / 2,
                           rect.posY + (rect.height - 8) / 2,
                           labelText, ColorRGBA{255, 255, 255, 255});
        uiHits.push_back(StoryUiHit{rect, actionKind, paramIdx, StoryFieldKind::None});
    };

    // EN: Top "Opciones" menu bar matching the wireframe layout
    // ES: Barra superior de "Opciones" siguiendo el wireframe
    const RectInt topOptionsBar{8, 6, kCanvasWidth - 16, 22};
    DrawBuilderFrostedPanel(canvas, topOptionsBar);

    struct ModeTab {
        EditorViewMode mode;
        std::string_view labelEs;
        std::string_view labelEn;
        int width;
    };
    constexpr std::array<ModeTab, 3> kModeTabs = {{
        {EditorViewMode::Slides,   "Vista",  "View", 50},
        {EditorViewMode::Edit,     "Editar", "Edit", 50},
        {EditorViewMode::Workflow, "Flujo",  "Flow", 46}
    }};
    int optX = 12;
    for (const ModeTab& modeTab : kModeTabs) {
        const bool isActive = (editorState.viewMode == modeTab.mode);
        DrawPlaceBuilderDockBtn(canvas, RectInt{optX, 8, modeTab.width, 18},
                                PickLangText(lang, modeTab.labelEs, modeTab.labelEn),
                                mousePos, isActive, uiHits, StoryActionKind::SetViewMode,
                                static_cast<int>(modeTab.mode));
        optX += modeTab.width + 4;
    }

    canvas.FillRect(RectInt{optX + 2, 9, 1, 16}, kBuilderPanelBorder);
    optX += 8;

    struct PresetTab {
        DialogueSceneKind kind;
        std::string_view labelEs;
        std::string_view labelEn;
        int width;
    };
    constexpr std::array<PresetTab, 3> kPresetTabs = {{
        {DialogueSceneKind::OnboardingTeamLeader, "Inicio", "Intro", 44},
        {DialogueSceneKind::WorkdayCheckIn,       "Dia",    "Day",   36},
        {DialogueSceneKind::WeeklyReview,         "Semana", "Week",  50}
    }};
    for (int tabIdx = 0; tabIdx < static_cast<int>(kPresetTabs.size()); ++tabIdx) {
        const auto& preset = kPresetTabs[static_cast<std::size_t>(tabIdx)];
        const bool isActive = (editorState.activeSceneKind == preset.kind);
        DrawPlaceBuilderDockBtn(canvas, RectInt{optX, 8, preset.width, 18},
                                PickLangText(lang, preset.labelEs, preset.labelEn),
                                mousePos, isActive, uiHits, StoryActionKind::SelectScenePreset, tabIdx);
        optX += preset.width + 4;
    }

    DrawPlaceBuilderDockBtn(canvas, RectInt{472, 8, 28, 18},
                            lang == GameLanguage::Spanish ? "ES" : "EN",
                            mousePos, false, uiHits, StoryActionKind::ToggleLanguage);
    DrawPlaceBuilderDockBtn(canvas, RectInt{504, 8, 56, 18},
                            PickLangText(lang, "Cargar", "Load"),
                            mousePos, false, uiHits, StoryActionKind::LoadScene);
    DrawPlaceBuilderDockBtn(canvas, RectInt{564, 8, 64, 18},
                            PickLangText(lang, "Guardar", "Save"),
                            mousePos, false, uiHits, StoryActionKind::SaveScene, 0, true);

    if (editorState.viewMode == EditorViewMode::Workflow && !editorState.isPreviewActive) {
        RenderWorkflowView(canvas, editorState, mousePos, uiHits);
    } else {
        // EN: Left "Escenas" vertical card sidebar matching the wireframe (3 stacked cards + scroll)
        // ES: Columna izquierda "Escenas" del wireframe (3 tarjetas apiladas + desplazamiento)
        const RectInt scenesPanel{8, 32, 114, 296};
        DrawBuilderFrostedPanel(canvas, scenesPanel);
        canvas.DrawText(14, 38,
                        std::string(PickLangText(lang, "Escenas", "Scenes")) +
                            " (" + std::to_string(editorState.sceneNodes.size()) + ")",
                        kBuilderTextDark, 1);

        const int totalNodes = static_cast<int>(editorState.sceneNodes.size());
        constexpr int kMaxVisibleCards = 3;
        const int maxScroll = std::max(0, totalNodes - kMaxVisibleCards);
        editorState.nodeScrollOffset = std::clamp(editorState.nodeScrollOffset, 0, maxScroll);
        if (totalNodes > kMaxVisibleCards) {
            DrawPlaceBuilderDockBtn(canvas, RectInt{82, 35, 16, 14}, "^", mousePos, false,
                                    uiHits, StoryActionKind::ScrollNodesUp);
            DrawPlaceBuilderDockBtn(canvas, RectInt{100, 35, 16, 14}, "v", mousePos, false,
                                    uiHits, StoryActionKind::ScrollNodesDown);
        }

        DrawPlaceBuilderDockBtn(canvas, RectInt{14, 52, 32, 18}, "+Add", mousePos, false,
                                uiHits, StoryActionKind::AddNode, 0, true);
        DrawPlaceBuilderDockBtn(canvas, RectInt{50, 52, 32, 18}, "Dup", mousePos, false,
                                uiHits, StoryActionKind::DuplicateNode);
        drawActionBtn(RectInt{86, 52, 30, 18}, "Del", kRedDanger, StoryActionKind::DeleteNode);

        const int endNodeIdx = std::min(totalNodes, editorState.nodeScrollOffset + kMaxVisibleCards);
        for (int nodeIdx = editorState.nodeScrollOffset; nodeIdx < endNodeIdx; ++nodeIdx) {
            const int cardSlot = nodeIdx - editorState.nodeScrollOffset;
            const DialogueNode& node = editorState.sceneNodes[static_cast<std::size_t>(nodeIdx)];
            const RectInt cardRect{14, 76 + cardSlot * 80, 102, 74};
            const bool isSelected = (nodeIdx == editorState.selectedNodeIndex);
            const bool isHovered = cardRect.Contains(mousePos.posX, mousePos.posY);
            canvas.FillRoundedRect(cardRect, isSelected ? kBuilderGreenLight : (isHovered ? kBuilderCardHover : kBuilderCardBg));
            canvas.DrawRoundedRect(cardRect, isSelected ? kBuilderGreen : kBuilderPanelBorder);
            canvas.FillRect(RectInt{cardRect.posX + 3, cardRect.posY + 3, cardRect.width - 6, 3},
                            GetMoodAccentColor(node.speakerMood));
            canvas.DrawText(cardRect.posX + 5, cardRect.posY + 10,
                            "#" + std::to_string(nodeIdx) + " " +
                            TruncateLabel(node.speakerName.empty() ? "?" : node.speakerName, 9),
                            kBuilderTextDark, 1);
            const std::string& snippet = (lang == GameLanguage::English) ? node.textEn : node.textEs;
            DrawWrappedSnippet(canvas, cardRect.posX + 5, cardRect.posY + 24,
                               cardRect.width - 10, snippet, kBuilderTextMuted, 2);
            const std::string cardBadge = node.choices.empty()
                ? (node.nextNodeIndex >= 0 ? ("-> #" + std::to_string(node.nextNodeIndex)) : "-> END")
                : ("[" + std::to_string(node.choices.size()) + " opt]");
            canvas.DrawText(cardRect.posX + 5, cardRect.posY + 58, cardBadge,
                            node.choices.empty() ? kBuilderGreenBorder : kAmberWarning, 1);
            uiHits.push_back(StoryUiHit{cardRect, StoryActionKind::SelectNode, nodeIdx, StoryFieldKind::None});
        }

        if (editorState.viewMode == EditorViewMode::Slides || editorState.isPreviewActive) {
            RenderSlidesView(canvas, editorState, mousePos, uiHits);
        } else {
            // EN: Right panel: Full Inspector for the selected scene node
            // ES: Panel derecho: Inspector completo del nodo de escena seleccionado
            const RectInt rightPanel{128, 32, 504, 296};
            DrawBuilderFrostedPanel(canvas, rightPanel);

            if (editorState.selectedNodeIndex >= 0 &&
                static_cast<std::size_t>(editorState.selectedNodeIndex) < editorState.sceneNodes.size()) {
                const DialogueNode& node = editorState.sceneNodes[static_cast<std::size_t>(editorState.selectedNodeIndex)];

                auto drawInputBox = [&](const RectInt boxRect, const std::string_view labelText,
                                        const std::string_view valueText, const StoryFieldKind fieldKind,
                                        const bool multiline = false) {
                    canvas.DrawText(boxRect.posX, boxRect.posY - 10, labelText, kBuilderTextMuted, 1);
                    const bool isFocused = (editorState.focusedField == fieldKind);
                    const bool isHovered = boxRect.Contains(mousePos.posX, mousePos.posY);
                    canvas.FillRoundedRect(boxRect, isFocused ? kBuilderGreenLight
                                                            : (isHovered ? kBuilderCardHover : kBuilderCardBg));
                    canvas.DrawRoundedRect(boxRect, isFocused ? kBuilderGreen : kBuilderPanelBorder);
                    if (multiline) {
                        DrawWrappedSnippet(canvas, boxRect.posX + 6, boxRect.posY + 5,
                                           boxRect.width - 12, valueText, kBuilderTextDark, 2);
                    } else {
                        canvas.DrawText(boxRect.posX + 6, boxRect.posY + 5,
                                        TruncateLabel(valueText, static_cast<std::size_t>(std::max(6, (boxRect.width - 12) / 6))),
                                        kBuilderTextDark, 1);
                    }
                    uiHits.push_back(StoryUiHit{boxRect, StoryActionKind::FocusField, 0, fieldKind});
                };

                drawInputBox(RectInt{138, 48, 152, 19}, PickLangText(lang, "Hablante", "Speaker"),
                             node.speakerName, StoryFieldKind::SpeakerName);
                drawInputBox(RectInt{298, 48, 158, 19}, PickLangText(lang, "Rol ES", "Role ES"),
                             node.roleEs, StoryFieldKind::RoleEs);
                drawInputBox(RectInt{464, 48, 158, 19}, PickLangText(lang, "Rol EN", "Role EN"),
                             node.roleEn, StoryFieldKind::RoleEn);

                drawActionBtn(RectInt{138, 74, 118, 21},
                              GetMoodLabel(node.speakerMood, lang),
                              GetMoodAccentColor(node.speakerMood), StoryActionKind::CycleMood);
                DrawPlaceBuilderDockBtn(canvas, RectInt{262, 74, 126, 21},
                                        node.isPlayerSpeaking ? PickLangText(lang, "Jugador: SI", "Player: YES")
                                                              : PickLangText(lang, "Jugador: NO", "Player: NO"),
                                        mousePos, node.isPlayerSpeaking, uiHits, StoryActionKind::TogglePlayerSpeaking);

                const std::string nextLabel = std::string(PickLangText(lang, "Siguiente: ", "Next: ")) +
                    (node.nextNodeIndex >= 0 ? std::to_string(node.nextNodeIndex) : std::string("END"));
                canvas.DrawText(400, 81, nextLabel, kBuilderTextDark, 1);
                DrawPlaceBuilderDockBtn(canvas, RectInt{546, 74, 34, 21}, "-", mousePos, false,
                                        uiHits, StoryActionKind::DecNextNode);
                DrawPlaceBuilderDockBtn(canvas, RectInt{584, 74, 38, 21}, "+", mousePos, false,
                                        uiHits, StoryActionKind::IncNextNode);

                // EN: Sprite, animation & entrance selectors + live mini animated preview
                // ES: Selectores de sprite, animación y aparición + miniatura animada en vivo
                const std::string spriteBtnLabel = "Sprite: " + std::string(GetSpriteLabel(node.spriteId, lang));
                const std::string animBtnLabel = "Anim: " + std::string(GetAnimLabel(node.animKind, lang));
                const std::string appearBtnLabel = std::string(PickLangText(lang, "Aparece: ", "Appear: ")) +
                    std::string(GetAppearLabel(node.appearKind, lang));
                DrawPlaceBuilderDockBtn(canvas, RectInt{138, 100, 146, 21}, spriteBtnLabel,
                                        mousePos, false, uiHits, StoryActionKind::CycleSprite);
                DrawPlaceBuilderDockBtn(canvas, RectInt{288, 100, 142, 21}, animBtnLabel,
                                        mousePos, false, uiHits, StoryActionKind::CycleAnim);
                DrawPlaceBuilderDockBtn(canvas, RectInt{434, 100, 144, 21}, appearBtnLabel,
                                        mousePos, false, uiHits, StoryActionKind::CycleAppear);
                const RectInt miniPreviewRect{584, 98, 38, 25};
                canvas.FillRoundedRect(miniPreviewRect, kBuilderPanelInner);
                canvas.DrawRoundedRect(miniPreviewRect, kBuilderPanelBorder);
                DrawAnimatedNodeSprite(canvas, editorState, node, miniPreviewRect, node.isPlayerSpeaking,
                                       GetMoodAccentColor(node.speakerMood));

                drawInputBox(RectInt{138, 134, 484, 30}, PickLangText(lang, "Texto ES", "Text ES"),
                             node.textEs, StoryFieldKind::TextEs, true);
                drawInputBox(RectInt{138, 176, 484, 30}, PickLangText(lang, "Texto EN", "Text EN"),
                             node.textEn, StoryFieldKind::TextEn, true);

                // Choices section
                canvas.DrawText(138, 214,
                                PickLangText(lang, "Opciones (ramas)", "Choices (branches)"),
                                kBuilderTextDark, 1);
                DrawPlaceBuilderDockBtn(canvas, RectInt{442, 210, 88, 19},
                                        PickLangText(lang, "+ Opcion", "+ Choice"),
                                        mousePos, false, uiHits, StoryActionKind::AddChoice, 0, true);
                drawActionBtn(RectInt{534, 210, 88, 19},
                              PickLangText(lang, "- Opcion", "- Choice"),
                              kRedDanger, StoryActionKind::RemoveChoice);

                for (int cIdx = 0; cIdx < static_cast<int>(node.choices.size()) && cIdx < 3; ++cIdx) {
                    const DialogueChoiceOption& opt = node.choices[static_cast<std::size_t>(cIdx)];
                    const int rowY = 232 + cIdx * 30;
                    const StoryFieldKind esField = (cIdx == 0) ? StoryFieldKind::Choice0Es
                        : (cIdx == 1 ? StoryFieldKind::Choice1Es : StoryFieldKind::Choice2Es);
                    const StoryFieldKind enField = (cIdx == 0) ? StoryFieldKind::Choice0En
                        : (cIdx == 1 ? StoryFieldKind::Choice1En : StoryFieldKind::Choice2En);
                    drawInputBox(RectInt{138, rowY + 8, 174, 18}, "ES", opt.textEs, esField);
                    drawInputBox(RectInt{318, rowY + 8, 174, 18}, "EN", opt.textEn, enField);

                    DrawPlaceBuilderDockBtn(canvas, RectInt{498, rowY + 7, 18, 19}, "-", mousePos, false,
                                            uiHits, StoryActionKind::DecChoiceNext, cIdx);
                    canvas.DrawText(518, rowY + 13,
                                    opt.nextNodeIndex >= 0 ? ("#" + std::to_string(opt.nextNodeIndex)) : "E",
                                    kBuilderTextDark, 1);
                    DrawPlaceBuilderDockBtn(canvas, RectInt{538, rowY + 7, 18, 19}, "+", mousePos, false,
                                            uiHits, StoryActionKind::IncChoiceNext, cIdx);

                    drawActionBtn(RectInt{562, rowY + 7, 16, 19}, "-", kAmberWarning, StoryActionKind::DecChoiceReward, cIdx);
                    canvas.DrawText(580, rowY + 13, "$" + std::to_string(opt.moneyReward), kBuilderGreenBorder, 1);
                    drawActionBtn(RectInt{606, rowY + 7, 16, 19}, "+", kAmberWarning, StoryActionKind::IncChoiceReward, cIdx);
                }
            }
        }
    }

    // EN: Bottom status bar styled with Place Builder frosted panel
    // ES: Barra de estado inferior con panel esmerilado del Place Builder
    const RectInt statusBar{8, kCanvasHeight - 26, kCanvasWidth - 16, 20};
    DrawBuilderFrostedPanel(canvas, statusBar);
    const std::string_view statusText = (lang == GameLanguage::English)
        ? editorState.statusBannerEn
        : editorState.statusBannerEs;
    canvas.DrawText(16, statusBar.posY + 6, statusText, kBuilderTextDark, 1);

    return uiHits;
}

void HandleStoryUiClick(StoryEditorState& editorState,
                        const std::vector<StoryUiHit>& uiHits,
                        const PointInt clickPos) {
    for (auto it = uiHits.rbegin(); it != uiHits.rend(); ++it) {
        if (!it->bounds.Contains(clickPos.posX, clickPos.posY)) {
            continue;
        }
        DialogueNode* selNode = (editorState.selectedNodeIndex >= 0 &&
                                 static_cast<std::size_t>(editorState.selectedNodeIndex) < editorState.sceneNodes.size())
            ? &editorState.sceneNodes[static_cast<std::size_t>(editorState.selectedNodeIndex)]
            : nullptr;

        switch (it->actionKind) {
            case StoryActionKind::SelectScenePreset: {
                constexpr std::array<DialogueSceneKind, 3> kKinds = {
                    DialogueSceneKind::OnboardingTeamLeader,
                    DialogueSceneKind::WorkdayCheckIn,
                    DialogueSceneKind::WeeklyReview
                };
                if (it->paramIndex >= 0 && it->paramIndex < 3) {
                    editorState.activeSceneKind = kKinds[static_cast<std::size_t>(it->paramIndex)];
                    LoadPresetOrFileScene(editorState, true);
                }
                return;
            }
            case StoryActionKind::ToggleLanguage:
                editorState.activeLang = (editorState.activeLang == GameLanguage::Spanish)
                    ? GameLanguage::English : GameLanguage::Spanish;
                return;
            case StoryActionKind::LoadScene:
                LoadPresetOrFileScene(editorState, true);
                return;
            case StoryActionKind::SaveScene: {
                const std::string savePath = DialogueEngine::BuildDefaultScenePath(editorState.activeSceneKind);
                if (DialogueEngine::SaveSceneFile(savePath, editorState.sceneNodes)) {
                    editorState.statusBannerEs = "Guardado en " + savePath;
                    editorState.statusBannerEn = "Saved to " + savePath;
                } else {
                    editorState.statusBannerEs = "Error al guardar escena.";
                    editorState.statusBannerEn = "Error saving scene.";
                }
                editorState.statusTimerSeconds = 3.5F;
                return;
            }
            case StoryActionKind::SetViewMode:
                editorState.isPreviewActive = false;
                editorState.viewMode = static_cast<EditorViewMode>(it->paramIndex);
                editorState.focusedField = StoryFieldKind::None;
                return;
            case StoryActionKind::TogglePreview:
                editorState.isPreviewActive = !editorState.isPreviewActive;
                if (editorState.isPreviewActive) {
                    editorState.previewRewardTotal = 0;
                    editorState.previewEngine.StartScene(editorState.sceneNodes);
                }
                return;
            case StoryActionKind::SelectNode:
                editorState.selectedNodeIndex = it->paramIndex;
                editorState.focusedField = StoryFieldKind::None;
                if (editorState.viewMode == EditorViewMode::Workflow && !editorState.isPreviewActive) {
                    editorState.draggingNodeIndex = it->paramIndex;
                    editorState.dragStartMouse = clickPos;
                    editorState.dragNodeOffset = PointInt{
                        clickPos.posX - it->bounds.posX,
                        clickPos.posY - it->bounds.posY
                    };
                    editorState.dragDidMove = false;
                }
                return;
            case StoryActionKind::ResetWorkflowLayout:
                ResetWorkflowLayout(editorState);
                editorState.workflowZoom = 0.7F;
                editorState.workflowScrollX = -100;
                editorState.workflowScrollY = -32;
                editorState.statusBannerEs = "Grafo reordenado automaticamente.";
                editorState.statusBannerEn = "Workflow layout reset.";
                return;
            case StoryActionKind::PanWorkflowCanvas:
                editorState.isPanningWorkflow = true;
                editorState.panStartMouse = clickPos;
                editorState.panStartScroll = PointInt{editorState.workflowScrollX, editorState.workflowScrollY};
                editorState.focusedField = StoryFieldKind::None;
                return;
            case StoryActionKind::WorkflowZoomOut:
                ApplyWorkflowZoom(editorState, 1.0F / 1.12F, PointInt{kCanvasWidth / 2, 192});
                return;
            case StoryActionKind::WorkflowZoomIn:
                ApplyWorkflowZoom(editorState, 1.12F, PointInt{kCanvasWidth / 2, 192});
                return;
            case StoryActionKind::StartWorkflowLink:
                editorState.linkingSourceNode = (it->paramIndex >> 4);
                editorState.linkingChoiceIndex = (it->paramIndex & 0xF) - 1;
                editorState.selectedNodeIndex = editorState.linkingSourceNode;
                editorState.focusedField = StoryFieldKind::None;
                return;
            case StoryActionKind::ResizeWorkflowNode: {
                const int nodeIdx = (it->paramIndex >> 3);
                const int edgeMask = (it->paramIndex & 0x7);
                if (nodeIdx >= 0 &&
                    static_cast<std::size_t>(nodeIdx) < editorState.workflowNodeSizes.size() &&
                    static_cast<std::size_t>(nodeIdx) < editorState.workflowNodePositions.size()) {
                    editorState.selectedNodeIndex = nodeIdx;
                    editorState.resizingNodeIndex = nodeIdx;
                    editorState.resizeEdgeMask = edgeMask;
                    editorState.resizeStartMouse = clickPos;
                    editorState.resizeStartSize = editorState.workflowNodeSizes[static_cast<std::size_t>(nodeIdx)];
                    editorState.resizeStartPos = editorState.workflowNodePositions[static_cast<std::size_t>(nodeIdx)];
                    editorState.focusedField = StoryFieldKind::None;
                }
                return;
            }
            case StoryActionKind::ScrollNodesUp:
                editorState.nodeScrollOffset = std::max(0, editorState.nodeScrollOffset - 1);
                return;
            case StoryActionKind::ScrollNodesDown:
                if (editorState.sceneNodes.size() > 3U) {
                    editorState.nodeScrollOffset = std::min(
                        static_cast<int>(editorState.sceneNodes.size()) - 3,
                        editorState.nodeScrollOffset + 1);
                }
                return;
            case StoryActionKind::PrevSlide:
                if (!editorState.sceneNodes.empty()) {
                    editorState.selectedNodeIndex = std::max(0, editorState.selectedNodeIndex - 1);
                }
                return;
            case StoryActionKind::NextSlide:
                if (!editorState.sceneNodes.empty()) {
                    editorState.selectedNodeIndex = std::min(
                        static_cast<int>(editorState.sceneNodes.size()) - 1,
                        editorState.selectedNodeIndex + 1);
                }
                return;
            case StoryActionKind::WorkflowScrollLeft:
                editorState.workflowScrollX = std::max(0, editorState.workflowScrollX - 152);
                return;
            case StoryActionKind::WorkflowScrollRight:
                editorState.workflowScrollX += 152;
                return;
            case StoryActionKind::AddNode: {
                EnsureWorkflowLayout(editorState);
                PointInt newPos{0, 0};
                if (editorState.selectedNodeIndex >= 0 &&
                    static_cast<std::size_t>(editorState.selectedNodeIndex) < editorState.workflowNodePositions.size()) {
                    const PointInt& basePos = editorState.workflowNodePositions[static_cast<std::size_t>(editorState.selectedNodeIndex)];
                    newPos = PointInt{basePos.posX + 142, std::min(212, basePos.posY + 24)};
                }
                editorState.sceneNodes.push_back(DialogueNode{
                    "Team Leader", "Team Leader", "Team Leader",
                    DialogueSpeakerMood::Neutral, false,
                    "Nuevo texto en español.", "New text in English.", -1, {}
                });
                editorState.workflowNodePositions.push_back(newPos);
                editorState.workflowNodeSizes.push_back(PointInt{110, 52});
                editorState.selectedNodeIndex = static_cast<int>(editorState.sceneNodes.size()) - 1;
                return;
            }
            case StoryActionKind::DuplicateNode:
                if (selNode != nullptr) {
                    EnsureWorkflowLayout(editorState);
                    const PointInt basePos = editorState.workflowNodePositions[static_cast<std::size_t>(editorState.selectedNodeIndex)];
                    const PointInt baseSize = editorState.workflowNodeSizes[static_cast<std::size_t>(editorState.selectedNodeIndex)];
                    DialogueNode copyNode = *selNode;
                    editorState.sceneNodes.push_back(std::move(copyNode));
                    editorState.workflowNodePositions.push_back(PointInt{basePos.posX + 24, std::min(212, basePos.posY + 62)});
                    editorState.workflowNodeSizes.push_back(baseSize);
                    editorState.selectedNodeIndex = static_cast<int>(editorState.sceneNodes.size()) - 1;
                }
                return;
            case StoryActionKind::DeleteNode:
                if (selNode != nullptr && editorState.sceneNodes.size() > 1U) {
                    const int removedIdx = editorState.selectedNodeIndex;
                    editorState.sceneNodes.erase(editorState.sceneNodes.begin() + removedIdx);
                    if (static_cast<std::size_t>(removedIdx) < editorState.workflowNodePositions.size()) {
                        editorState.workflowNodePositions.erase(editorState.workflowNodePositions.begin() + removedIdx);
                    }
                    if (static_cast<std::size_t>(removedIdx) < editorState.workflowNodeSizes.size()) {
                        editorState.workflowNodeSizes.erase(editorState.workflowNodeSizes.begin() + removedIdx);
                    }
                    // EN: Remap all node links across the scene after deletion
                    // ES: Reasignar todos los enlaces de la escena tras eliminar un nodo
                    auto remapTarget = [&](int& targetIdx) {
                        if (targetIdx == removedIdx) {
                            targetIdx = -1;
                        } else if (targetIdx > removedIdx) {
                            --targetIdx;
                        }
                    };
                    for (DialogueNode& itemNode : editorState.sceneNodes) {
                        remapTarget(itemNode.nextNodeIndex);
                        for (DialogueChoiceOption& opt : itemNode.choices) {
                            remapTarget(opt.nextNodeIndex);
                        }
                    }
                    editorState.selectedNodeIndex = std::clamp(
                        removedIdx, 0, static_cast<int>(editorState.sceneNodes.size()) - 1);
                    editorState.focusedField = StoryFieldKind::None;
                }
                return;
            case StoryActionKind::CycleMood:
                if (selNode != nullptr) {
                    const int nextMood = (static_cast<int>(selNode->speakerMood) + 1) % 4;
                    selNode->speakerMood = static_cast<DialogueSpeakerMood>(nextMood);
                }
                return;
            case StoryActionKind::CycleSprite:
                if (selNode != nullptr) {
                    selNode->spriteId = CycleNextSpriteId(selNode->spriteId);
                    editorState.animTimerSeconds = 0.0F;
                }
                return;
            case StoryActionKind::CycleAnim:
                if (selNode != nullptr) {
                    const int nextAnim = (static_cast<int>(selNode->animKind) + 1) % 6;
                    selNode->animKind = static_cast<DialogueAnimKind>(nextAnim);
                    editorState.animTimerSeconds = 0.0F;
                }
                return;
            case StoryActionKind::CycleAppear:
                if (selNode != nullptr) {
                    const int nextAppear = (static_cast<int>(selNode->appearKind) + 1) % 6;
                    selNode->appearKind = static_cast<DialogueAppearKind>(nextAppear);
                    editorState.animTimerSeconds = 0.0F;
                }
                return;
            case StoryActionKind::TogglePlayerSpeaking:
                if (selNode != nullptr) {
                    selNode->isPlayerSpeaking = !selNode->isPlayerSpeaking;
                }
                return;
            case StoryActionKind::DecNextNode:
                if (selNode != nullptr) {
                    selNode->nextNodeIndex = std::max(-1, selNode->nextNodeIndex - 1);
                }
                return;
            case StoryActionKind::IncNextNode:
                if (selNode != nullptr) {
                    const int maxIdx = static_cast<int>(editorState.sceneNodes.size()) - 1;
                    selNode->nextNodeIndex = std::min(maxIdx, selNode->nextNodeIndex + 1);
                }
                return;
            case StoryActionKind::AddChoice:
                if (selNode != nullptr && selNode->choices.size() < 3U) {
                    selNode->choices.push_back(DialogueChoiceOption{"Opcion", "Choice", -1, 0});
                }
                return;
            case StoryActionKind::RemoveChoice:
                if (selNode != nullptr && !selNode->choices.empty()) {
                    selNode->choices.pop_back();
                }
                return;
            case StoryActionKind::FocusField:
                editorState.focusedField = it->fieldKind;
                return;
            case StoryActionKind::DecChoiceNext:
                if (selNode != nullptr && it->paramIndex >= 0 &&
                    static_cast<std::size_t>(it->paramIndex) < selNode->choices.size()) {
                    int& nextRef = selNode->choices[static_cast<std::size_t>(it->paramIndex)].nextNodeIndex;
                    nextRef = std::max(-1, nextRef - 1);
                }
                return;
            case StoryActionKind::IncChoiceNext:
                if (selNode != nullptr && it->paramIndex >= 0 &&
                    static_cast<std::size_t>(it->paramIndex) < selNode->choices.size()) {
                    int& nextRef = selNode->choices[static_cast<std::size_t>(it->paramIndex)].nextNodeIndex;
                    nextRef = std::min(static_cast<int>(editorState.sceneNodes.size()) - 1, nextRef + 1);
                }
                return;
            case StoryActionKind::DecChoiceReward:
                if (selNode != nullptr && it->paramIndex >= 0 &&
                    static_cast<std::size_t>(it->paramIndex) < selNode->choices.size()) {
                    int& rewRef = selNode->choices[static_cast<std::size_t>(it->paramIndex)].moneyReward;
                    rewRef = std::max(0, rewRef - 5);
                }
                return;
            case StoryActionKind::IncChoiceReward:
                if (selNode != nullptr && it->paramIndex >= 0 &&
                    static_cast<std::size_t>(it->paramIndex) < selNode->choices.size()) {
                    selNode->choices[static_cast<std::size_t>(it->paramIndex)].moneyReward += 5;
                }
                return;
            case StoryActionKind::PreviewAdvance:
                (void)editorState.previewEngine.AdvanceOrSkipLine(editorState.activeLang);
                return;
            case StoryActionKind::PreviewChoice: {
                int reward = 0;
                (void)editorState.previewEngine.SelectChoice(it->paramIndex, editorState.activeLang, reward);
                editorState.previewRewardTotal += reward;
                return;
            }
            case StoryActionKind::PreviewRestart:
                editorState.previewRewardTotal = 0;
                editorState.previewEngine.StartScene(editorState.sceneNodes);
                return;
            case StoryActionKind::PreviewClose:
                editorState.isPreviewActive = false;
                return;
            default:
                return;
        }
    }
    editorState.focusedField = StoryFieldKind::None;
}

} // namespace

int main(int argc, char* argv[]) {
    using namespace PixelDesk;
    EnsureAssetsWorkingDirectory(argc > 0 ? argv[0] : nullptr);
    RuntimeLogger::Initialize();

    try {
        WindowX11GL window("Super Support - Story Scene Editor", kWindowWidth, kWindowHeight);
        PixelCanvas canvas(kCanvasWidth, kCanvasHeight);

        StoryEditorState editorState{};
        LoadStorySpriteBank(editorState);
        LoadPresetOrFileScene(editorState, true);

        std::vector<StoryUiHit> activeHits;
        auto previousTime = std::chrono::steady_clock::now();
        bool quitRequested = false;

        while (!window.ShouldClose() && !quitRequested) {
            const auto frameStart = std::chrono::steady_clock::now();
            const float deltaSeconds = std::min(
                0.1F, std::chrono::duration<float>(frameStart - previousTime).count());
            previousTime = frameStart;

            editorState.animTimerSeconds += deltaSeconds;
            if (editorState.isPreviewActive) {
                editorState.previewEngine.Update(deltaSeconds, editorState.activeLang);
                const int curPreviewNode = static_cast<int>(editorState.previewEngine.GetCurrentNodeNumber());
                if (curPreviewNode != editorState.lastPreviewNodeNum) {
                    editorState.lastPreviewNodeNum = curPreviewNode;
                    editorState.animTimerSeconds = 0.0F;
                }
            } else {
                editorState.lastPreviewNodeNum = -1;
            }

            for (const InputEvent& event : window.PollEvents()) {
                if (event.kind == InputEvent::Kind::MouseClick) {
                    HandleStoryUiClick(editorState, activeHits, event.canvasPos);
                } else if (event.kind == InputEvent::Kind::MouseWheel) {
                    if (editorState.viewMode == EditorViewMode::Workflow && !editorState.isPreviewActive) {
                        const float factor = (event.wheelDelta > 0) ? 1.12F : (1.0F / 1.12F);
                        ApplyWorkflowZoom(editorState, factor, window.GetMouseCanvasPos());
                    }
                } else if (event.kind == InputEvent::Kind::MouseMoved) {
                    if (editorState.viewMode == EditorViewMode::Workflow &&
                        !editorState.isPreviewActive &&
                        event.leftButtonDown) {
                        const float invZoom = 1.0F / std::max(0.2F, editorState.workflowZoom);
                        if (editorState.resizingNodeIndex >= 0 &&
                            static_cast<std::size_t>(editorState.resizingNodeIndex) < editorState.workflowNodeSizes.size() &&
                            static_cast<std::size_t>(editorState.resizingNodeIndex) < editorState.workflowNodePositions.size()) {
                            const int deltaWorldX = static_cast<int>(std::round(
                                static_cast<float>(event.canvasPos.posX - editorState.resizeStartMouse.posX) * invZoom));
                            const int deltaWorldY = static_cast<int>(std::round(
                                static_cast<float>(event.canvasPos.posY - editorState.resizeStartMouse.posY) * invZoom));
                            PointInt newSize = editorState.resizeStartSize;
                            PointInt newPos = editorState.resizeStartPos;
                            if ((editorState.resizeEdgeMask & 1) != 0) {
                                newSize.posX = std::clamp(editorState.resizeStartSize.posX + deltaWorldX, 68, 280);
                            }
                            if ((editorState.resizeEdgeMask & 2) != 0) {
                                newSize.posY = std::clamp(editorState.resizeStartSize.posY + deltaWorldY, 36, 150);
                            }
                            if ((editorState.resizeEdgeMask & 4) != 0) {
                                newSize.posX = std::clamp(editorState.resizeStartSize.posX - deltaWorldX, 68, 280);
                                newPos.posX = editorState.resizeStartPos.posX + (editorState.resizeStartSize.posX - newSize.posX);
                            }
                            editorState.workflowNodeSizes[static_cast<std::size_t>(editorState.resizingNodeIndex)] = newSize;
                            editorState.workflowNodePositions[static_cast<std::size_t>(editorState.resizingNodeIndex)] = newPos;
                        } else if (editorState.draggingNodeIndex >= 0 &&
                            static_cast<std::size_t>(editorState.draggingNodeIndex) < editorState.workflowNodePositions.size()) {
                            const int localX = std::max(
                                -80, static_cast<int>(std::round(static_cast<float>(
                                         event.canvasPos.posX - editorState.dragNodeOffset.posX - 20 + editorState.workflowScrollX) * invZoom)));
                            const int localY = std::clamp(
                                static_cast<int>(std::round(static_cast<float>(
                                    event.canvasPos.posY - editorState.dragNodeOffset.posY - 68 + editorState.workflowScrollY) * invZoom)),
                                -60, 520);
                            editorState.workflowNodePositions[static_cast<std::size_t>(editorState.draggingNodeIndex)] =
                                PointInt{localX, localY};
                            if (std::abs(event.canvasPos.posX - editorState.dragStartMouse.posX) > 3 ||
                                std::abs(event.canvasPos.posY - editorState.dragStartMouse.posY) > 3) {
                                editorState.dragDidMove = true;
                            }
                        } else if (editorState.isPanningWorkflow) {
                            const int deltaX = event.canvasPos.posX - editorState.panStartMouse.posX;
                            const int deltaY = event.canvasPos.posY - editorState.panStartMouse.posY;
                            editorState.workflowScrollX = editorState.panStartScroll.posX - deltaX;
                            editorState.workflowScrollY = editorState.panStartScroll.posY - deltaY;
                        }
                    }
                } else if (event.kind == InputEvent::Kind::MouseRelease) {
                    editorState.isPanningWorkflow = false;
                    editorState.resizingNodeIndex = -1;
                    editorState.resizeEdgeMask = 0;
                    if (editorState.linkingSourceNode >= 0 &&
                        static_cast<std::size_t>(editorState.linkingSourceNode) < editorState.sceneNodes.size()) {
                        int targetNodeIdx = -1;
                        for (auto hitIt = activeHits.rbegin(); hitIt != activeHits.rend(); ++hitIt) {
                            if (hitIt->actionKind == StoryActionKind::SelectNode &&
                                hitIt->bounds.Contains(event.canvasPos.posX, event.canvasPos.posY)) {
                                targetNodeIdx = hitIt->paramIndex;
                                break;
                            }
                        }
                        DialogueNode& srcNode = editorState.sceneNodes[static_cast<std::size_t>(editorState.linkingSourceNode)];
                        if (editorState.linkingChoiceIndex >= 0 &&
                            static_cast<std::size_t>(editorState.linkingChoiceIndex) < srcNode.choices.size()) {
                            srcNode.choices[static_cast<std::size_t>(editorState.linkingChoiceIndex)].nextNodeIndex = targetNodeIdx;
                        } else {
                            srcNode.nextNodeIndex = targetNodeIdx;
                        }
                        const std::string targetStrEs = (targetNodeIdx >= 0) ? ("#" + std::to_string(targetNodeIdx)) : "FIN";
                        const std::string targetStrEn = (targetNodeIdx >= 0) ? ("#" + std::to_string(targetNodeIdx)) : "END";
                        editorState.statusBannerEs = "Enlace #" + std::to_string(editorState.linkingSourceNode) + " -> " + targetStrEs;
                        editorState.statusBannerEn = "Link #" + std::to_string(editorState.linkingSourceNode) + " -> " + targetStrEn;
                    }
                    editorState.linkingSourceNode = -1;
                    editorState.linkingChoiceIndex = -1;
                    editorState.draggingNodeIndex = -1;
                    editorState.dragDidMove = false;
                } else if (event.kind == InputEvent::Kind::MouseRightClick) {
                    if (editorState.viewMode == EditorViewMode::Workflow && !editorState.isPreviewActive) {
                        for (auto hitIt = activeHits.rbegin(); hitIt != activeHits.rend(); ++hitIt) {
                            if (hitIt->actionKind == StoryActionKind::StartWorkflowLink &&
                                hitIt->bounds.Contains(event.canvasPos.posX, event.canvasPos.posY)) {
                                const int srcIdx = (hitIt->paramIndex >> 4);
                                const int chIdx = (hitIt->paramIndex & 0xF) - 1;
                                if (srcIdx >= 0 && static_cast<std::size_t>(srcIdx) < editorState.sceneNodes.size()) {
                                    DialogueNode& srcNode = editorState.sceneNodes[static_cast<std::size_t>(srcIdx)];
                                    if (chIdx >= 0 && static_cast<std::size_t>(chIdx) < srcNode.choices.size()) {
                                        srcNode.choices[static_cast<std::size_t>(chIdx)].nextNodeIndex = -1;
                                    } else {
                                        srcNode.nextNodeIndex = -1;
                                    }
                                    editorState.statusBannerEs = "Enlace #" + std::to_string(srcIdx) + " -> FIN";
                                    editorState.statusBannerEn = "Link #" + std::to_string(srcIdx) + " -> END";
                                }
                                break;
                            }
                        }
                    }
                } else if (event.kind == InputEvent::Kind::KeyPressed) {
                    if (editorState.isPreviewActive) {
                        if (event.keyCode == KeyCode::Escape) {
                            editorState.isPreviewActive = false;
                        } else if (event.keyCode == KeyCode::Enter || event.keyCode == KeyCode::Space) {
                            (void)editorState.previewEngine.AdvanceOrSkipLine(editorState.activeLang);
                        } else if (event.keyCode == KeyCode::Digit1) {
                            int reward = 0;
                            if (editorState.previewEngine.SelectChoice(0, editorState.activeLang, reward)) {
                                editorState.previewRewardTotal += reward;
                            }
                        } else if (event.keyCode == KeyCode::Digit2) {
                            int reward = 0;
                            if (editorState.previewEngine.SelectChoice(1, editorState.activeLang, reward)) {
                                editorState.previewRewardTotal += reward;
                            }
                        } else if (event.keyCode == KeyCode::Digit3) {
                            int reward = 0;
                            if (editorState.previewEngine.SelectChoice(2, editorState.activeLang, reward)) {
                                editorState.previewRewardTotal += reward;
                            }
                        }
                    } else if (editorState.focusedField != StoryFieldKind::None) {
                        if (event.keyCode == KeyCode::Escape || event.keyCode == KeyCode::Enter) {
                            editorState.focusedField = StoryFieldKind::None;
                        } else if (event.keyCode == KeyCode::Backspace) {
                            if (std::string* targetStr = ResolveFieldString(editorState, editorState.focusedField)) {
                                while (!targetStr->empty() &&
                                       (static_cast<unsigned char>(targetStr->back()) & 0xC0U) == 0x80U) {
                                    targetStr->pop_back();
                                }
                                if (!targetStr->empty()) {
                                    targetStr->pop_back();
                                }
                            }
                        }
                    } else if (event.keyCode == KeyCode::Up) {
                        if (editorState.viewMode == EditorViewMode::Slides && !editorState.sceneNodes.empty()) {
                            editorState.selectedNodeIndex = std::max(0, editorState.selectedNodeIndex - 1);
                        } else if (editorState.viewMode == EditorViewMode::Workflow) {
                            editorState.workflowScrollX = std::max(0, editorState.workflowScrollX - 152);
                        } else {
                            editorState.nodeScrollOffset = std::max(0, editorState.nodeScrollOffset - 1);
                        }
                    } else if (event.keyCode == KeyCode::Down) {
                        if (editorState.viewMode == EditorViewMode::Slides && !editorState.sceneNodes.empty()) {
                            editorState.selectedNodeIndex = std::min(
                                static_cast<int>(editorState.sceneNodes.size()) - 1,
                                editorState.selectedNodeIndex + 1);
                        } else if (editorState.viewMode == EditorViewMode::Workflow) {
                            editorState.workflowScrollX += 152;
                        } else if (editorState.sceneNodes.size() > 3U) {
                            editorState.nodeScrollOffset = std::min(
                                static_cast<int>(editorState.sceneNodes.size()) - 3,
                                editorState.nodeScrollOffset + 1);
                        }
                    } else if (event.keyCode == KeyCode::Escape) {
                        quitRequested = true;
                    }
                } else if (event.kind == InputEvent::Kind::TextInput &&
                           !editorState.isPreviewActive &&
                           editorState.focusedField != StoryFieldKind::None) {
                    if (std::string* targetStr = ResolveFieldString(editorState, editorState.focusedField)) {
                        if (event.typedChar >= 32 && targetStr->size() < 240U) {
                            targetStr->push_back(event.typedChar);
                        }
                    }
                }
            }

            const PointInt mousePos = window.GetMouseCanvasPos();
            activeHits = RenderStoryEditor(canvas, editorState, mousePos);
            window.Present(canvas, nullptr, nullptr, MapPaletteKind::DaylightUrban, false, nullptr, 1.0F);

            const auto targetDuration = std::chrono::microseconds(1000000 / 60);
            const auto frameElapsed = std::chrono::steady_clock::now() - frameStart;
            if (frameElapsed < targetDuration) {
                std::this_thread::sleep_for(targetDuration - frameElapsed);
            }
        }
        RuntimeLogger::Shutdown("Story Editor closed by user");
        return 0;
    } catch (const std::exception& ex) {
        RuntimeLogger::WriteLine(LogSeverity::Fatal, "StoryEditor", ex.what());
        return 1;
    }
}
