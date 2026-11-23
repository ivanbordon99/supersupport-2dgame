#include "SupportGame.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <utility>

namespace PixelDesk {

namespace {

inline constexpr float kFeedbackDurationSeconds = 3.2F;
inline constexpr float kPatienceBoostSeconds = 5.0F;
inline constexpr int kFastSlaThresholdPercent = 50;
inline constexpr int kGreetingBonusScore = 25;
inline constexpr int kCsatGain = 4;
inline constexpr int kCsatLossWrong = 12;
inline constexpr int kCsatLossTimeout = 15;

} // namespace

SupportGame::SupportGame(const std::uint32_t randomSeed)
    : caseGenerator_(randomSeed),
      demandRng_(randomSeed ^ 0x9E3779B9U) {
    RefreshSaveSlotSummaries();
}

void SupportGame::StartShift(const ServiceVertical vertical) {
    hasActiveSession_ = true;
    isClockedInToday_ = true;
    isSupportOnline_ = false;
    activeVertical_ = vertical;
    isStoryModeActive_ = false;
    activeWorkDays_ = kWorkDaysPerWeek;
    activeMaxConcurrentTickets_ = kMaxConcurrentTickets;
    activeShiftDurationSeconds_ = kShiftDurationSeconds;
    activeTicketSlaSeconds_ = kTicketSlaDurationSeconds;
    dynamicDemandEnabled_ = true;
    currentDayIndex_ = 1;
    weeklyScore_ = 0;
    weeklyKpi_ = KpiMetrics{};
    archivedTickets_.clear();
    nextTicketId_ = 1;

    AdvanceToNextDay();
    SetFeedback("Día 1/" + std::to_string(activeWorkDays_) + ": " +
                std::string(GetVerticalTitle(vertical)), true);
}

void SupportGame::AdvanceToNextDay() {
    if (screenState_ == GameScreenState::ShiftSummary && currentDayIndex_ < activeWorkDays_) {
        ++currentDayIndex_;
    }

    screenState_ = GameScreenState::PlayingShift;
    activeInspectorTab_ = InspectorTab::Ticket;
    activeNavTab_ = 1;

    activeTickets_.clear();
    selectedTicketIndex_ = 0;
    chatScrollOffset_ = 0;

    shiftRemainingSeconds_ = activeShiftDurationSeconds_;
    if (dynamicDemandEnabled_) {
        // EN: Initial demand scales gently with workday (Low/Medium early, higher later)
        // ES: La demanda inicial escala suavemente con el día laboral
        std::uniform_int_distribution<int> initDist(0, (currentDayIndex_ >= 3) ? 2 : 1);
        currentDemandLevel_ = static_cast<DemandLevel>(initDist(demandRng_));
    } else {
        currentDemandLevel_ = static_cast<DemandLevel>(std::clamp(freeSettings_.demandMode, 0, 3));
    }
    demandChangeTimerSeconds_ = kDemandChangeIntervalSeconds;
    spawnCountdownSeconds_ = GetDemandSpawnInterval(currentDemandLevel_);
    score_ = 0;
    comboCount_ = 0;
    resolvedCount_ = 0;
    failedCount_ = 0;
    csatPercent_ = 100;
    dailyKpi_ = KpiMetrics{};
    feedbackBanner_.clear();
    feedbackTimerSeconds_ = 0.0F;

    isSupportOnline_ = false;
    spawnCountdownSeconds_ = 2.0F;
    SetFeedback(std::string(PickLangText(language_, "Día ", "Day ")) +
                std::to_string(currentDayIndex_) + "/" +
                std::to_string(activeWorkDays_) +
                std::string(PickLangText(language_, " (Fuera de línea) - Ponte En línea!", " (Offline) - Go Online!")), true);
}

void SupportGame::DismissPressAnyKey() {
    if (screenState_ == GameScreenState::PressAnyKey) {
        screenState_ = GameScreenState::LanguageSelect;
    }
}

void SupportGame::SelectLanguage(const GameLanguage language) {
    // EN: Apply chosen language and advance from language screen into the main menu
    // ES: Aplica el idioma elegido y avanza desde la pantalla de idioma al menú principal
    language_ = language;
    if (screenState_ == GameScreenState::LanguageSelect) {
        screenState_ = GameScreenState::TitleScreen;
    }
}

void SupportGame::Update(const float deltaSeconds) {
    animationClockSeconds_ += deltaSeconds;

    if (feedbackTimerSeconds_ > 0.0F) {
        feedbackTimerSeconds_ = std::max(0.0F, feedbackTimerSeconds_ - deltaSeconds);
        if (feedbackTimerSeconds_ <= 0.0F) {
            feedbackBanner_.clear();
        }
    }

    if (screenState_ != GameScreenState::PlayingShift) {
        return;
    }

    if (isPhoneCallActive_) {
        const bool ticketStillActive = std::ranges::any_of(activeTickets_, [this](const SupportTicket& item) {
            return item.ticketId == phoneCallTicketId_;
        });
        if (!ticketStillActive) {
            isPhoneCallActive_ = false;
            phoneCallTicketId_ = -1;
            phoneCallSeconds_ = 0.0F;
        } else {
            phoneCallSeconds_ += deltaSeconds;
        }
    }

    // EN: Non-blocking poll for completed asynchronous CustomerAI responses
    // ES: Consulta no bloqueante por respuestas completadas de CustomerAI
    CustomerAiResponse aiResponse{};
    while (customerAi_.PollCompletedResponse(aiResponse)) {
        for (SupportTicket& ticket : activeTickets_) {
            if (ticket.ticketId != aiResponse.ticketIdentifier) {
                continue;
            }
            ticket.messages.push_back(ChatMessage{
                MessageSender::Caller,
                ticket.callerName,
                aiResponse.dialogueText,
                "Ahora"
            });
            if (isPhoneCallActive_ && phoneCallTicketId_ == ticket.ticketId) {
                phoneAudio_.SpeakCustomerLine(aiResponse.dialogueText, ticket.avatarVariant);
            } else {
                phoneAudio_.PlayBubblePop();
            }
            ticket.slaRemainingSeconds = std::clamp(
                ticket.slaRemainingSeconds + static_cast<float>(aiResponse.patienceDelta),
                1.0F, activeTicketSlaSeconds_);

            if (aiResponse.isResolved) {
                ticket.hasAppliedAction = true;
                ticket.appliedAction = ticket.requiredAction;
                ticket.status = TicketStatus::ActionApplied;
                ticket.activityLog.push_back("Cliente confirmó resolución vía chat");
                SetFeedback("Cliente satisfecho! Listo para cerrar", true);
            }
            if (GetSelectedTicket() == &ticket) {
                chatScrollOffset_ = 0;
            }
            break;
        }
    }

    // EN: Advance shift countdown and end workday (or week on Day 5) when time expires
    // ES: Avanza el reloj del día y finaliza la jornada (o semana en Día 5) al agotarse
    shiftRemainingSeconds_ = std::max(0.0F, shiftRemainingSeconds_ - deltaSeconds);
    if (shiftRemainingSeconds_ <= 0.0F) {
        dailyKpi_.asatSum += csatPercent_;
        ++dailyKpi_.asatSamples;
        weeklyKpi_.asatSum += csatPercent_;
        ++weeklyKpi_.asatSamples;
        weeklyScore_ += score_;

        screenState_ = (currentDayIndex_ >= activeWorkDays_)
            ? GameScreenState::WeeklySummary
            : GameScreenState::ShiftSummary;
        return;
    }

    // EN: Tick SLA and KPI timers on all active tickets and collect expired ones
    // ES: Actualiza los temporizadores SLA y KPI de tickets activos y detecta vencidos
    bool anyExpired = false;
    for (auto it = activeTickets_.begin(); it != activeTickets_.end();) {
        it->waitElapsedSeconds += deltaSeconds;
        it->handleElapsedSeconds += deltaSeconds;
        if (it->hasAppliedAction) {
            it->wrapUpElapsedSeconds += deltaSeconds;
        }
        const float slaDecayScale = (difficultyLevel_ == 0) ? 0.80F
                                  : ((difficultyLevel_ == 2) ? 1.25F : 1.00F);
        it->slaRemainingSeconds = std::max(0.0F, it->slaRemainingSeconds - deltaSeconds * slaDecayScale);

        if (it->slaRemainingSeconds <= 0.0F) {
            it->status = TicketStatus::Expired;
            it->activityLog.push_back("SLA vencido sin cierre");
            ++dailyKpi_.handledCount;
            ++dailyKpi_.failedCount;
            dailyKpi_.totalHandleSeconds += it->handleElapsedSeconds;
            ++weeklyKpi_.handledCount;
            ++weeklyKpi_.failedCount;
            weeklyKpi_.totalHandleSeconds += it->handleElapsedSeconds;

            archivedTickets_.push_back(*it);
            it = activeTickets_.erase(it);

            score_ = std::max(0, score_ - kSlaTimeoutPenalty);
            comboCount_ = 0;
            ++failedCount_;
            csatPercent_ = std::clamp(csatPercent_ - kCsatLossTimeout, 0, 100);
            anyExpired = true;
        } else {
            ++it;
        }
    }

    if (anyExpired) {
        if (selectedTicketIndex_ >= static_cast<int>(activeTickets_.size())) {
            selectedTicketIndex_ = std::max(0, static_cast<int>(activeTickets_.size()) - 1);
        }
        SetFeedback("SLA vencido! -" + std::to_string(kSlaTimeoutPenalty) + " pts", false);
    }

    // EN: Update dynamic demand waves and spawn new chats according to current demand
    // ES: Actualiza las olas de demanda dinámica y genera chats según el nivel actual
    UpdateDynamicDemand(deltaSeconds);

    if (isSupportOnline_) {
        spawnCountdownSeconds_ -= deltaSeconds;
        if (spawnCountdownSeconds_ <= 0.0F) {
            SpawnTicketIfRoom();
            spawnCountdownSeconds_ = GetDemandSpawnInterval(currentDemandLevel_);
        }
    }
}

void SupportGame::UpdateDynamicDemand(const float deltaSeconds) {
    if (!dynamicDemandEnabled_) {
        return;
    }
    demandChangeTimerSeconds_ -= deltaSeconds;
    if (demandChangeTimerSeconds_ > 0.0F) {
        return;
    }
    demandChangeTimerSeconds_ = kDemandChangeIntervalSeconds;

    // EN: Mid-shift rush hour increases likelihood of High or Insane demand
    // ES: La hora pico a mitad de jornada aumenta la probabilidad de demanda Alta o Demencial
    const float progress = 1.0F - (shiftRemainingSeconds_ / std::max(1.0F, activeShiftDurationSeconds_));
    const bool isRushHour = (progress >= 0.30F && progress <= 0.78F);

    std::uniform_int_distribution<int> rollDist(0, 99);
    const int roll = rollDist(demandRng_);
    DemandLevel nextLevel = DemandLevel::Low;

    if (isRushHour || currentDayIndex_ >= 4) {
        if (roll < 15) {
            nextLevel = DemandLevel::Low;
        } else if (roll < 42) {
            nextLevel = DemandLevel::Medium;
        } else if (roll < 76) {
            nextLevel = DemandLevel::High;
        } else {
            nextLevel = DemandLevel::Insane;
        }
    } else {
        if (roll < 35) {
            nextLevel = DemandLevel::Low;
        } else if (roll < 70) {
            nextLevel = DemandLevel::Medium;
        } else if (roll < 90) {
            nextLevel = DemandLevel::High;
        } else {
            nextLevel = DemandLevel::Insane;
        }
    }

    if (nextLevel != currentDemandLevel_) {
        const bool escalated = static_cast<int>(nextLevel) > static_cast<int>(currentDemandLevel_);
        currentDemandLevel_ = nextLevel;
        spawnCountdownSeconds_ = std::min(spawnCountdownSeconds_, GetDemandSpawnInterval(currentDemandLevel_));
        const std::string label(GetDemandLabel(currentDemandLevel_));
        SetFeedback(escalated ? ("Demanda subió a " + label + "!") : ("Demanda bajó a " + label),
                    !escalated);
    }
}

void SupportGame::SpawnTicketIfRoom() {
    if (static_cast<int>(activeTickets_.size()) >= activeMaxConcurrentTickets_) {
        return;
    }
    SupportTicket newTicket = caseGenerator_.CreateNextTicket(activeVertical_, nextTicketId_++, language_);
    newTicket.slaTotalSeconds = activeTicketSlaSeconds_;
    newTicket.slaRemainingSeconds = activeTicketSlaSeconds_;
    activeTickets_.push_back(std::move(newTicket));
    phoneAudio_.PlayBubblePop();
}

void SupportGame::SelectTicketByIndex(const int queueIndex) {
    if (activeTickets_.empty()) {
        selectedTicketIndex_ = 0;
        return;
    }
    selectedTicketIndex_ = std::clamp(queueIndex, 0, static_cast<int>(activeTickets_.size()) - 1);
    chatScrollOffset_ = 0;

    SupportTicket& ticket = activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)];
    ticket.unreadCount = 0;
    if (ticket.status == TicketStatus::Waiting) {
        ticket.status = TicketStatus::InProgress;
    }
}

void SupportGame::SelectTicketOffset(const int indexDelta) {
    if (activeTickets_.empty()) {
        return;
    }
    const int count = static_cast<int>(activeTickets_.size());
    const int nextIndex = (selectedTicketIndex_ + indexDelta + count) % count;
    SelectTicketByIndex(nextIndex);
}

void SupportGame::SetInspectorTab(const InspectorTab tab) {
    activeInspectorTab_ = tab;
}

void SupportGame::SetNavTab(const int navTabIndex) {
    activeNavTab_ = std::clamp(navTabIndex, 0, 2);
}

void SupportGame::SendQuickReply(const QuickReplyKind replyKind) {
    if (screenState_ != GameScreenState::PlayingShift || activeTickets_.empty()) {
        return;
    }

    SupportTicket& ticket = activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)];
    const std::string replyBody = CaseGenerator::BuildQuickReplyText(replyKind, ticket, language_);

    ticket.messages.push_back(ChatMessage{
        MessageSender::Agent,
        activeAgentName_,
        replyBody,
        "Ahora"
    });

    // EN: Sending a message resets this chat's SLA countdown and records ATT
    // ES: Enviar un mensaje reinicia el temporizador SLA y registra el ATT
    ticket.slaTotalSeconds = activeTicketSlaSeconds_;
    ticket.slaRemainingSeconds = activeTicketSlaSeconds_;
    if (!ticket.hasFirstResponse) {
        ticket.hasFirstResponse = true;
        ticket.firstResponseSeconds = ticket.waitElapsedSeconds;
        dailyKpi_.totalTalkResponseSeconds += ticket.firstResponseSeconds;
        ++dailyKpi_.talkResponseCount;
        weeklyKpi_.totalTalkResponseSeconds += ticket.firstResponseSeconds;
        ++weeklyKpi_.talkResponseCount;
    }

    // EN: Greeting or empathy marks polite protocol; asking info reveals follow-up details
    // ES: Saludar o empatizar marca protocolo cordial; pedir info revela detalles extra
    if ((replyKind == QuickReplyKind::Greeting || replyKind == QuickReplyKind::Empathy) &&
        !ticket.greetedCaller) {
        ticket.greetedCaller = true;
        ticket.activityLog.push_back("Saludo cordial (SLA reiniciado 03:00)");
    }

    if ((replyKind == QuickReplyKind::NeedInfo || replyKind == QuickReplyKind::VerifyLocation) &&
        !ticket.infoRevealed && !ticket.followUpHints.empty()) {
        ticket.infoRevealed = true;
        ticket.messages.push_back(ChatMessage{
            MessageSender::Caller,
            ticket.callerName,
            ticket.followUpHints.front(),
            "Ahora"
        });
        ticket.activityLog.push_back("Usuario aportó detalles del caso");
    }

    chatScrollOffset_ = 0;
}

void SupportGame::AppendDraftCharacter(const char typedChar) {
    if (screenState_ != GameScreenState::PlayingShift || draftChatMessage_.size() >= 110) {
        return;
    }
    draftChatMessage_.push_back(typedChar);
}

void SupportGame::BackspaceDraftCharacter() {
    if (!draftChatMessage_.empty()) {
        draftChatMessage_.pop_back();
    }
}

void SupportGame::SubmitDraftMessage() {
    if (draftChatMessage_.empty()) {
        return;
    }
    std::string outgoingText = std::move(draftChatMessage_);
    draftChatMessage_.clear();
    SendFreeTextMessage(outgoingText);
}

void SupportGame::SendFreeTextMessage(const std::string_view messageText) {
    if (screenState_ != GameScreenState::PlayingShift ||
        activeTickets_.empty() || messageText.empty()) {
        return;
    }

    SupportTicket& ticket = activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)];
    ticket.messages.push_back(ChatMessage{
        MessageSender::Agent,
        activeAgentName_,
        std::string(messageText),
        "Ahora"
    });

    // EN: Reset SLA countdown and record ATT on first response
    // ES: Reinicia el temporizador SLA y registra ATT en la primera respuesta
    ticket.slaTotalSeconds = activeTicketSlaSeconds_;
    ticket.slaRemainingSeconds = activeTicketSlaSeconds_;
    if (!ticket.hasFirstResponse) {
        ticket.hasFirstResponse = true;
        ticket.firstResponseSeconds = ticket.waitElapsedSeconds;
        dailyKpi_.totalTalkResponseSeconds += ticket.firstResponseSeconds;
        ++dailyKpi_.talkResponseCount;
        weeklyKpi_.totalTalkResponseSeconds += ticket.firstResponseSeconds;
        ++weeklyKpi_.talkResponseCount;
    }

    // EN: Build dynamic customer profile and bounded circular history for CustomerAI
    // ES: Construye el perfil dinámico del cliente e historial circular para CustomerAI
    const bool inCallOnThisTicket = isPhoneCallActive_ && (phoneCallTicketId_ == ticket.ticketId);
    CustomerProfileContext profileContext = BuildCustomerProfileContext(ticket, inCallOnThisTicket, false);

    // EN: Exclude the just-pushed player message so BuildChatMlPrompt does not duplicate it
    // ES: Excluye el mensaje recién agregado para que BuildChatMlPrompt no lo duplique
    std::vector<ConversationTurn> recentHistory;
    const std::size_t priorMessageCount = ticket.messages.empty() ? 0 : (ticket.messages.size() - 1);
    recentHistory.reserve(priorMessageCount);
    for (std::size_t msgIndex = 0; msgIndex < priorMessageCount; ++msgIndex) {
        const ChatMessage& chatItem = ticket.messages[msgIndex];
        if (chatItem.sender == MessageSender::System) {
            continue;
        }
        recentHistory.push_back(ConversationTurn{
            (chatItem.sender == MessageSender::Agent) ? "user" : "assistant",
            chatItem.bodyText
        });
    }

    customerAi_.RequestReplyAsync(
        std::move(profileContext), recentHistory, std::string(messageText));
    chatScrollOffset_ = 0;
}

CustomerProfileContext SupportGame::BuildCustomerProfileContext(
    const SupportTicket& ticket,
    const bool isPhoneCall,
    const bool isCallPickup) const {
    CustomerProfileContext profileContext{};
    profileContext.language = language_;
    profileContext.ticketIdentifier = ticket.ticketId;
    profileContext.agentName = activeAgentName_;
    profileContext.customerName = ticket.callerName;
    profileContext.customerRole = ticket.callerRole;
    profileContext.serviceCategory = ticket.verticalCategory;
    profileContext.orderCode = ticket.orderCode;
    profileContext.locationName = ticket.locationName;
    profileContext.unitIdentifier = ticket.unitIdentifier;
    profileContext.personalityTrait = (ticket.avatarVariant % 2 == 0)
        ? "Impaciente pero agradecido"
        : "Nervioso y directo";
    profileContext.problemSummary = ticket.detailSummary;
    profileContext.expectedSolutionHint = std::string(
        CaseGenerator::GetActionButtonLabel(ticket.requiredAction, activeVertical_));
    profileContext.actionAlreadyApplied = ticket.hasAppliedAction;
    profileContext.actionMatchedRequired =
        ticket.hasAppliedAction && (ticket.appliedAction == ticket.requiredAction);
    profileContext.appliedActionLabel = ticket.hasAppliedAction
        ? std::string(CaseGenerator::GetActionButtonLabel(ticket.appliedAction, activeVertical_))
        : std::string{};
    profileContext.gpsDesynced = ticket.gpsDesynced;
    profileContext.isPhoneCall = isPhoneCall;
    profileContext.isCallPickup = isCallPickup;
    const float elapsedRatio = 1.0F - (ticket.slaRemainingSeconds / std::max(1.0F, ticket.slaTotalSeconds));
    profileContext.angerLevel = std::clamp(static_cast<int>(elapsedRatio * 100.0F), 0, 100);
    profileContext.patienceTolerance = 70;
    return profileContext;
}

void SupportGame::StartPhoneCall() {
    if (screenState_ != GameScreenState::PlayingShift || activeTickets_.empty()) {
        return;
    }
    SupportTicket& ticket = activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)];
    if (isPhoneCallActive_ && phoneCallTicketId_ == ticket.ticketId) {
        return;
    }
    if (isPhoneCallActive_) {
        EndPhoneCall();
    }

    isPhoneCallActive_ = true;
    phoneCallTicketId_ = ticket.ticketId;
    phoneCallSeconds_ = 0.0F;
    phoneAudio_.PlayDialRingTone();

    ticket.activityLog.push_back("Llamada saliente iniciada a " + ticket.callerName);
    ticket.messages.push_back(ChatMessage{
        MessageSender::System,
        "Teléfono",
        "Llamando a " + ticket.callerName + " (" + ticket.callerRole + ")...",
        "Ahora"
    });
    ticket.slaRemainingSeconds = std::min(activeTicketSlaSeconds_, ticket.slaRemainingSeconds + 10.0F);
    SetFeedback("En llamada con " + ticket.callerName, true);

    std::vector<ConversationTurn> recentHistory;
    for (const ChatMessage& chatItem : ticket.messages) {
        if (chatItem.sender == MessageSender::System) {
            continue;
        }
        recentHistory.push_back(ConversationTurn{
            (chatItem.sender == MessageSender::Agent) ? "user" : "assistant",
            chatItem.bodyText
        });
    }

    CustomerProfileContext pickupContext = BuildCustomerProfileContext(ticket, true, true);
    customerAi_.RequestReplyAsync(
        std::move(pickupContext), recentHistory, "Llamada entrante del operador de soporte");
    chatScrollOffset_ = 0;
}

void SupportGame::EndPhoneCall() {
    if (!isPhoneCallActive_) {
        return;
    }
    const int totalSeconds = static_cast<int>(phoneCallSeconds_);
    const int mins = totalSeconds / 60;
    const int secs = totalSeconds % 60;
    const std::string durationTag =
        (mins < 10 ? "0" : "") + std::to_string(mins) + ":" +
        (secs < 10 ? "0" : "") + std::to_string(secs);

    for (SupportTicket& ticket : activeTickets_) {
        if (ticket.ticketId == phoneCallTicketId_) {
            ticket.activityLog.push_back("Llamada finalizada (" + durationTag + ")");
            ticket.messages.push_back(ChatMessage{
                MessageSender::System,
                "Teléfono",
                "Llamada finalizada (" + durationTag + ")",
                "Ahora"
            });
            break;
        }
    }

    isPhoneCallActive_ = false;
    phoneCallTicketId_ = -1;
    phoneCallSeconds_ = 0.0F;
    phoneAudio_.PlayHangupTone();
    SetFeedback("Llamada finalizada (" + durationTag + ")", true);
}

void SupportGame::TogglePhoneCall() {
    if (isPhoneCallActive_) {
        const SupportTicket* selected = GetSelectedTicket();
        if (selected != nullptr && selected->ticketId == phoneCallTicketId_) {
            EndPhoneCall();
            return;
        }
    }
    StartPhoneCall();
}

void SupportGame::ToggleSupportOnline() {
    isSupportOnline_ = !isSupportOnline_;
    if (isSupportOnline_ && activeTickets_.empty()) {
        SpawnTicketIfRoom();
        if (!activeTickets_.empty()) {
            activeTickets_[0].unreadCount = 0;
            activeTickets_[0].status = TicketStatus::InProgress;
            selectedTicketIndex_ = 0;
        }
    }
    SetFeedback(isSupportOnline_
        ? "Estado: En línea (recibiendo nuevos chats)"
        : "Estado: Fuera de línea (sin nuevos chats)", true);
}

void SupportGame::ToggleMicRecording() {
    if (screenState_ != GameScreenState::PlayingShift || activeTickets_.empty()) {
        return;
    }
    if (!isPhoneCallActive_) {
        StartPhoneCall();
    }
    if (!phoneAudio_.IsRecordingMic()) {
        phoneAudio_.StartMicRecording();
        SetFeedback("Escuchando micrófono... presiona Enviar Voz al terminar", true);
        return;
    }

    const MicCaptureResult capture = phoneAudio_.StopMicRecording();
    if (!capture.hasSpeech) {
        SetFeedback("No se detectó voz en el micrófono.", false);
        return;
    }

    const int tenths = static_cast<int>(capture.durationSeconds * 10.0F);
    const std::string durText = std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + "s";
    std::string spokenPayload;
    if (!draftChatMessage_.empty()) {
        spokenPayload = std::move(draftChatMessage_);
        draftChatMessage_.clear();
    } else {
        spokenPayload = "[Voz en llamada " + durText + "] Te escucho, estoy revisando tu caso ahora mismo.";
    }
    SendFreeTextMessage(spokenPayload);
}

void SupportGame::ApplySupportAction(const SupportActionKind actionKind) {
    if (screenState_ != GameScreenState::PlayingShift || activeTickets_.empty()) {
        return;
    }

    SupportTicket& ticket = activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)];
    ticket.hasAppliedAction = true;
    ticket.appliedAction = actionKind;
    ticket.status = TicketStatus::ActionApplied;

    const std::string actionLabel(CaseGenerator::GetActionButtonLabel(actionKind, activeVertical_, language_));
    ticket.activityLog.push_back(std::string(PickLangText(language_, "Acción: ", "Action: ")) + actionLabel);
    ticket.messages.push_back(ChatMessage{
        MessageSender::System,
        std::string(PickLangText(language_, "Sistema", "System")),
        std::string(PickLangText(language_, "Operación ejecutada: ", "Action executed: ")) + actionLabel + " (" + ticket.orderCode + ")",
        std::string(PickLangText(language_, "Ahora", "Now"))
    });

    if (actionKind == SupportActionKind::FixGpsPin && ticket.gpsDesynced) {
        ticket.gpsDesynced = false;
        ticket.unitGridX = (ticket.unitGridX + ticket.targetGridX) / 2;
        ticket.unitGridY = (ticket.unitGridY + ticket.targetGridY) / 2;
        SetFeedback(std::string(PickLangText(language_, "Pin GPS sincronizado en mapa!", "GPS pin synced on map!")), true);
    } else if (actionKind == SupportActionKind::ContactCustomer) {
        StartPhoneCall();
    } else {
        SetFeedback(std::string(PickLangText(language_, "Acción aplicada: ", "Action applied: ")) + actionLabel, true);
    }
}

void SupportGame::CloseSelectedTicket() {
    if (screenState_ != GameScreenState::PlayingShift || activeTickets_.empty()) {
        return;
    }

    const SupportTicket& previewTicket = activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)];
    if (requireActionToClose_ && !previewTicket.hasAppliedAction) {
        SetFeedback(std::string(PickLangText(language_,
                                             "Aplica una acción antes de cerrar el ticket.",
                                             "Apply an action before closing the ticket.")),
                    false);
        return;
    }

    SupportTicket ticket = std::move(activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)]);
    if (isPhoneCallActive_ && phoneCallTicketId_ == ticket.ticketId) {
        isPhoneCallActive_ = false;
        phoneCallTicketId_ = -1;
        phoneCallSeconds_ = 0.0F;
    }
    activeTickets_.erase(activeTickets_.begin() + selectedTicketIndex_);
    phoneAudio_.PlayTrashCloseSound();

    const bool actionMatches = ticket.hasAppliedAction &&
                               (ticket.appliedAction == ticket.requiredAction);

    // EN: Record AHT and WUT into daily and weekly KPI accumulators
    // ES: Registra AHT y WUT en los acumuladores de KPI diarios y semanales
    ++dailyKpi_.handledCount;
    dailyKpi_.totalHandleSeconds += ticket.handleElapsedSeconds;
    ++weeklyKpi_.handledCount;
    weeklyKpi_.totalHandleSeconds += ticket.handleElapsedSeconds;
    if (ticket.hasAppliedAction) {
        dailyKpi_.totalWrapUpSeconds += ticket.wrapUpElapsedSeconds;
        ++dailyKpi_.wrapUpCount;
        weeklyKpi_.totalWrapUpSeconds += ticket.wrapUpElapsedSeconds;
        ++weeklyKpi_.wrapUpCount;
    }

    if (actionMatches) {
        ticket.status = TicketStatus::Resolved;
        ++comboCount_;
        ++resolvedCount_;
        ++dailyKpi_.resolvedCount;
        ++weeklyKpi_.resolvedCount;

        const int slaPercent = static_cast<int>(
            (ticket.slaRemainingSeconds / std::max(1.0F, ticket.slaTotalSeconds)) * 100.0F);
        int earnedPoints = kBaseCorrectScore + (comboCount_ - 1) * 35;
        if (slaPercent >= kFastSlaThresholdPercent) {
            earnedPoints += kFastSlaThresholdPercent > 0 ? kFastBonusScore : 0;
        }
        if (ticket.greetedCaller) {
            earnedPoints += kGreetingBonusScore;
        }

        const int earnedMoney = 45 + (comboCount_ - 1) * 10;
        score_ += earnedPoints;
        playerMoney_ += earnedMoney;
        csatPercent_ = std::clamp(csatPercent_ + kCsatGain, 0, 100);
        ticket.activityLog.push_back("Ticket cerrado correctamente (+" + std::to_string(earnedPoints) +
                                     " pts, +$" + std::to_string(earnedMoney) + ")");
        SetFeedback("+" + std::to_string(earnedPoints) + " pts | +$" +
                    std::to_string(earnedMoney) + " (x" + std::to_string(comboCount_) + ")", true);
    } else {
        ticket.status = TicketStatus::Expired;
        comboCount_ = 0;
        ++failedCount_;
        ++dailyKpi_.failedCount;
        ++weeklyKpi_.failedCount;
        score_ = std::max(0, score_ - kWrongActionPenalty);
        csatPercent_ = std::clamp(csatPercent_ - kCsatLossWrong, 0, 100);
        const std::string expectedLabel(
            CaseGenerator::GetActionButtonLabel(ticket.requiredAction, activeVertical_, language_));
        ticket.activityLog.push_back(std::string(PickLangText(language_, "Cierre incorrecto. Requería: ", "Wrong close. Required: ")) + expectedLabel);
        SetFeedback(std::string(PickLangText(language_, "Protocolo incorrecto! Requería: ", "Wrong protocol! Required: ")) + expectedLabel, false);
    }

    archivedTickets_.push_back(std::move(ticket));

    if (activeTickets_.empty()) {
        selectedTicketIndex_ = 0;
    } else {
        selectedTicketIndex_ = std::clamp(
            selectedTicketIndex_, 0, static_cast<int>(activeTickets_.size()) - 1);
    }
    chatScrollOffset_ = 0;
}

void SupportGame::OpenFreeModeSetup() {
    isStoryModeActive_ = false;
    screenState_ = GameScreenState::FreeModeSetup;
}

void SupportGame::OpenStoryMode() {
    screenState_ = GameScreenState::StoryMode;
}

void SupportGame::ReturnToTitleScreen() {
    isStoryModeActive_ = false;
    screenState_ = GameScreenState::TitleScreen;
}

void SupportGame::OpenPlayerHome() {
    if (screenState_ != GameScreenState::PlayerHome) {
        homeReturnState_ = screenState_;
        screenState_ = GameScreenState::PlayerHome;
    }
}

void SupportGame::ClosePlayerHome() {
    if (screenState_ == GameScreenState::PlayerHome) {
        isHomeEditMode_ = false;
        selectedEditObject_ = -1;
        screenState_ = homeReturnState_;
    }
}

void SupportGame::ToggleHomeEditMode() {
    isHomeEditMode_ = !isHomeEditMode_;
    selectedEditObject_ = -1;
    SetFeedback(isHomeEditMode_
        ? "Modo Edición activo: clic en un objeto para moverlo con el mouse!"
        : "Diseño de habitación guardado.", true);
}

void SupportGame::ResetHomePlacements() {
    homePlacements_ = GetDefaultHomePlacements();
    selectedEditObject_ = -1;
    SetFeedback("Posiciones originales restauradas.", true);
}

void SupportGame::UpdateHomeEditCursor(const int roomOffsetX, const int roomOffsetY) {
    if (!isHomeEditMode_ || selectedEditObject_ < 0 ||
        static_cast<std::size_t>(selectedEditObject_) >= kHomePlacementCount) {
        return;
    }
    HomeObjectPlacement& placement = homePlacements_[static_cast<std::size_t>(selectedEditObject_)];
    const HomeFootprint footprint = GetHomeObjectFootprint(selectedEditObject_, placement.rotationStep);
    const PointInt cursorTile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY);
    const int centeredU = cursorTile.posX - (footprint.spanU - 1) / 2;
    const int centeredV = cursorTile.posY - (footprint.spanV - 1) / 2;
    placement.tileU = std::clamp(centeredU, 0, kHomeGridTiles - footprint.spanU);
    placement.tileV = std::clamp(centeredV, 0, kHomeGridTiles - footprint.spanV);
}

void SupportGame::PlaceHeldHomeObject(const int roomOffsetX, const int roomOffsetY) {
    if (!isHomeEditMode_ || selectedEditObject_ < 0) {
        return;
    }
    UpdateHomeEditCursor(roomOffsetX, roomOffsetY);
    lastEditedObject_ = selectedEditObject_;
    selectedEditObject_ = -1;
    SetFeedback("Objeto colocado! Presiona R para rotar o elige otro.", true);
}

void SupportGame::RotateHeldHomeObject() {
    if (!isHomeEditMode_) {
        return;
    }
    const int targetIdx = (selectedEditObject_ >= 0) ? selectedEditObject_ : lastEditedObject_;
    if (targetIdx < 0 || static_cast<std::size_t>(targetIdx) >= kHomePlacementCount) {
        return;
    }
    HomeObjectPlacement& placement = homePlacements_[static_cast<std::size_t>(targetIdx)];
    placement.rotationStep = (placement.rotationStep + 1) % 4;
    const HomeFootprint footprint = GetHomeObjectFootprint(targetIdx, placement.rotationStep);
    placement.tileU = std::clamp(placement.tileU, 0, kHomeGridTiles - footprint.spanU);
    placement.tileV = std::clamp(placement.tileV, 0, kHomeGridTiles - footprint.spanV);
    SetFeedback("Objeto rotado (" + std::to_string(placement.rotationStep * 90) + "°)!", true);
}

void SupportGame::AdjustHeldHomeObjectLayer(const int deltaLayer) {
    if (!isHomeEditMode_) {
        return;
    }
    const int targetIdx = (selectedEditObject_ >= 0) ? selectedEditObject_ : lastEditedObject_;
    if (targetIdx < 0 || static_cast<std::size_t>(targetIdx) >= kHomePlacementCount) {
        return;
    }
    int& layerRef = homePlacements_[static_cast<std::size_t>(targetIdx)].layerOffset;
    layerRef = std::clamp(layerRef + deltaLayer, -4, 4);
    SetFeedback((deltaLayer > 0 ? "Capa adelante (" : "Capa atrás (") +
                    std::to_string(layerRef) + ").",
                true);
}

HomeObjectPlacement SupportGame::GetHomePlacementByIndex(const int placementIndex) const noexcept {
    if (placementIndex < 0 || static_cast<std::size_t>(placementIndex) >= kHomePlacementCount) {
        return HomeObjectPlacement{1, 1, 0};
    }
    return homePlacements_[static_cast<std::size_t>(placementIndex)];
}

HomeObjectPlacement SupportGame::GetHomeObjectPlacement(const HomeItemKind itemKind) const noexcept {
    return GetHomePlacementByIndex(static_cast<int>(itemKind));
}

void SupportGame::OpenHomeShop() {
    if (screenState_ != GameScreenState::HomeShop) {
        shopReturnState_ = screenState_;
        screenState_ = GameScreenState::HomeShop;
    }
}

void SupportGame::CloseHomeShop() {
    if (screenState_ == GameScreenState::HomeShop) {
        screenState_ = shopReturnState_;
    }
}

void SupportGame::OpenNewGameMenu() {
    screenState_ = GameScreenState::NewGameMenu;
}

void SupportGame::OpenCreationMode() {
    screenState_ = GameScreenState::CreationMode;
}

void SupportGame::OpenOptionsMenu() {
    screenState_ = GameScreenState::OptionsMenu;
}

void SupportGame::LogOutSupportSession() {
    if (isPhoneCallActive_) {
        EndPhoneCall();
    }
    homeReturnState_ = GameScreenState::TitleScreen;
    screenState_ = GameScreenState::PcDesktop;
    SetFeedback(isClockedInToday_
        ? "Sesión cerrada. Sigues MARCADO en LoG (marca salida al terminar)."
        : "Sesión de soporte cerrada. Regresaste al escritorio del PC.", true);
}

void SupportGame::OpenPcDesktop() {
    screenState_ = GameScreenState::PcDesktop;
    feedbackBanner_.clear();
}

void SupportGame::PowerOffPcToHome() {
    if (screenState_ == GameScreenState::PcDesktop) {
        screenState_ = GameScreenState::PlayerHome;
        SetFeedback(isClockedInToday_
            ? "PC apagada (recuerda que sigues MARCADO en LoG!)."
            : "PC apagada. Volviste a tu habitación.", true);
    }
}

void SupportGame::OpenSuperSupportFromDesktop() {
    if (!isClockedInToday_) {
        SetFeedback("Primero debes marcar entrada en el programa LoG!", false);
        return;
    }
    if (pendingWorkShift_) {
        pendingWorkShift_ = false;
        AdvanceToNextDay();
    } else {
        screenState_ = GameScreenState::PlayingShift;
    }
}

void SupportGame::ToggleAudioEnabled() {
    const bool nextState = !phoneAudio_.IsAudioEnabled();
    phoneAudio_.SetAudioEnabled(nextState);
    if (!nextState) {
        phoneAudio_.StopAllAudio();
    }
    SetFeedback(std::string(nextState
        ? PickLangText(language_, "Audio y voz activados!", "Audio & voice enabled!")
        : PickLangText(language_, "Audio silenciado.", "Audio muted.")), true);
}

void SupportGame::SetOptionsTab(const int tabIndex) noexcept {
    optionsTab_ = std::clamp(tabIndex, 0, 3);
}

void SupportGame::CycleSystemOption(const SystemOptionKind optionKind) {
    // EN: Cycle or toggle the selected categorized system option and show feedback
    // ES: Alterna o rota la opción de sistema seleccionada por categoría y muestra aviso
    switch (optionKind) {
        case SystemOptionKind::FullscreenMode:
            fullscreenEnabled_ = !fullscreenEnabled_;
            SetFeedback(std::string(fullscreenEnabled_
                ? PickLangText(language_, "Pantalla completa activada", "Fullscreen enabled")
                : PickLangText(language_, "Modo ventana activado", "Windowed mode enabled")), true);
            break;
        case SystemOptionKind::WindowScale:
            windowScaleMultiplier_ = (windowScaleMultiplier_ % 3) + 1;
            SetFeedback(std::string(PickLangText(language_, "Escala de ventana: ", "Window scale: ")) +
                        std::to_string(windowScaleMultiplier_) + "x", true);
            break;
        case SystemOptionKind::TargetFps:
            if (targetFps_ == 30) {
                targetFps_ = 60;
            } else if (targetFps_ == 60) {
                targetFps_ = 120;
            } else {
                targetFps_ = 30;
            }
            SetFeedback(std::to_string(targetFps_) + " FPS", true);
            break;
        case SystemOptionKind::DifficultyMode:
            difficultyLevel_ = (difficultyLevel_ + 1) % 3;
            SetFeedback(std::string(PickLangText(language_, "Dificultad actualizada", "Difficulty updated")), true);
            break;
        case SystemOptionKind::AutoSaveEnabled:
            autoSaveEnabled_ = !autoSaveEnabled_;
            break;
        case SystemOptionKind::ConfirmTicketClose:
            requireActionToClose_ = !requireActionToClose_;
            break;
        case SystemOptionKind::LanguageSetting:
            language_ = (language_ == GameLanguage::Spanish) ? GameLanguage::English : GameLanguage::Spanish;
            break;
        case SystemOptionKind::AudioTtsEnabled:
            ToggleAudioEnabled();
            break;
        case SystemOptionKind::ReduceMotion:
            reduceMotion_ = !reduceMotion_;
            break;
        case SystemOptionKind::HighContrastUi:
            highContrastUi_ = !highContrastUi_;
            break;
        case SystemOptionKind::ShowHudKpis:
            compactHud_ = !compactHud_;
            break;
        case SystemOptionKind::ShowToastAlerts:
            showToastAlerts_ = !showToastAlerts_;
            break;
    }
}

void SupportGame::CycleCreationVertical() {
    const int nextIndex = (static_cast<int>(creationVertical_) + 1) % 4;
    creationVertical_ = static_cast<ServiceVertical>(nextIndex);
}

void SupportGame::CycleCreationScenario() {
    creationScenarioIndex_ = (creationScenarioIndex_ + 1) % 4;
}

void SupportGame::LaunchCreationScenario() {
    StartShift(creationVertical_);
    if (!activeTickets_.empty()) {
        SupportTicket& customTicket = activeTickets_.front();
        switch (creationScenarioIndex_) {
            case 0:
                customTicket.detailSummary = "Escenario creado: Pin GPS desincronizado en zona centro.";
                customTicket.requiredAction = SupportActionKind::FixGpsPin;
                customTicket.gpsDesynced = true;
                break;
            case 1:
                customTicket.detailSummary = "Escenario creado: Unidad detenida; enviar respaldo inmediato.";
                customTicket.requiredAction = SupportActionKind::DispatchBackupUnit;
                break;
            case 2:
                customTicket.detailSummary = "Escenario creado: Usuario pide llamada telefonica de soporte.";
                customTicket.requiredAction = SupportActionKind::ContactCustomer;
                break;
            default:
                customTicket.detailSummary = "Escenario creado: Cargo duplicado; aplicar reembolso/ajuste.";
                customTicket.requiredAction = SupportActionKind::AdjustOrRefund;
                break;
        }
        if (!customTicket.messages.empty()) {
            customTicket.messages.front().bodyText = customTicket.detailSummary;
        }
    }
    SetFeedback("Escenario personalizado iniciado!", true);
}

void SupportGame::InteractWithHomeObject(const int objectKind) {
    if (isHomeEditMode_) {
        const int normalizedKind = (objectKind < 0)
            ? kHomePlacementLaptop
            : objectKind;
        if (selectedEditObject_ == normalizedKind) {
            selectedEditObject_ = -1;
            SetFeedback("Objeto colocado!", true);
            return;
        }
        selectedEditObject_ = std::clamp(normalizedKind, 0, static_cast<int>(kHomePlacementCount) - 1);
        lastEditedObject_ = selectedEditObject_;
        SetFeedback("Mueve con el mouse, presiona R para rotar y clic para colocar.", true);
        return;
    }
    if (objectKind < 0 ||
        objectKind == static_cast<int>(HomeItemKind::ProDeskPc) ||
        objectKind == kHomePlacementLaptop) {
        OpenPcDesktop();
        return;
    }
    if (objectKind == kHomePlacementChair) {
        homeInteractionNote_ = "Te sientas en tu silla ergonómica de oficina.";
        SetFeedback(homeInteractionNote_, true);
        return;
    }
    if (objectKind == kHomePlacementCharacter) {
        homeInteractionNote_ = "¡Hola! Soy " + activeAgentName_ + ", listo para el turno.";
        SetFeedback(homeInteractionNote_, true);
        return;
    }
    switch (static_cast<HomeItemKind>(objectKind)) {
        case HomeItemKind::WovenRug:
            homeInteractionNote_ = "La alfombra tejida mantiene tu habitación cálida y acogedora.";
            break;
        case HomeItemKind::NightWindow:
            homeInteractionNote_ = "Miras por la ventana: las estrellas brillan sobre la ciudad.";
            break;
        case HomeItemKind::Bookshelf:
            homeInteractionNote_ = "Enciendes la lámpara y repasas el manual de soporte.";
            break;
        case HomeItemKind::CozyBed:
            homeInteractionNote_ = "Descansas un momento en tu cama. ¡Listo para el próximo turno!";
            break;
        case HomeItemKind::PottedPlant:
            homeInteractionNote_ = "Riegas tu Monstera. ¡Sus hojas verdes se ven radiantes!";
            break;
        case HomeItemKind::ProDeskPc:
            OpenPcDesktop();
            return;
    }
    SetFeedback(homeInteractionNote_, true);
}

bool SupportGame::BuyHomeItem(const HomeItemKind itemKind) {
    const std::size_t itemIndex = static_cast<std::size_t>(itemKind);
    if (itemIndex >= kHomeItemCount || ownedHomeItems_[itemIndex]) {
        return false;
    }
    const auto catalog = GetHomeCatalog();
    const HomeCatalogItem& catalogEntry = catalog[itemIndex];
    if (playerMoney_ < catalogEntry.priceDollars) {
        SetFeedback("Dinero insuficiente ($" + std::to_string(catalogEntry.priceDollars) + ")", false);
        return false;
    }
    playerMoney_ -= catalogEntry.priceDollars;
    ownedHomeItems_[itemIndex] = true;
    SetFeedback("Comprado: " + std::string(catalogEntry.itemTitle) + "!", true);
    return true;
}

bool SupportGame::IsHomeItemOwned(const HomeItemKind itemKind) const noexcept {
    const std::size_t itemIndex = static_cast<std::size_t>(itemKind);
    if (itemIndex >= kHomeItemCount) {
        return false;
    }
    return ownedHomeItems_[itemIndex];
}

void SupportGame::SetHomeShopTab(const int tabIndex) {
    homeShopTab_ = std::clamp(tabIndex, 0, 1);
}

bool SupportGame::BuyOrEquipFloor(const FloorStyleKind floorStyle) {
    const std::size_t floorIndex = static_cast<std::size_t>(floorStyle);
    if (floorIndex >= kFloorStyleCount) {
        return false;
    }
    const auto catalog = GetFloorCatalog();
    const FloorCatalogItem& entry = catalog[floorIndex];

    if (!ownedFloors_[floorIndex]) {
        if (playerMoney_ < entry.priceDollars) {
            SetFeedback("Dinero insuficiente ($" + std::to_string(entry.priceDollars) + ")", false);
            return false;
        }
        playerMoney_ -= entry.priceDollars;
        ownedFloors_[floorIndex] = true;
        equippedFloor_ = floorStyle;
        SetFeedback("Piso comprado y equipado: " + std::string(entry.floorTitle), true);
        return true;
    }

    equippedFloor_ = floorStyle;
    SetFeedback("Piso equipado: " + std::string(entry.floorTitle), true);
    return true;
}

bool SupportGame::IsFloorOwned(const FloorStyleKind floorStyle) const noexcept {
    const std::size_t floorIndex = static_cast<std::size_t>(floorStyle);
    if (floorIndex >= kFloorStyleCount) {
        return false;
    }
    return ownedFloors_[floorIndex];
}

void SupportGame::StartStoryCharacter(const StoryCharacter character) {
    activeStoryCharacter_ = character;
    ServiceVertical startingVertical = ServiceVertical::DeliveryCare;
    int startingDollars = 150;
    switch (character) {
        case StoryCharacter::Laura:
            activeAgentName_ = "Laura M.";
            expectedUsername_ = "laura";
            expectedPin_ = "1234";
            startingVertical = ServiceVertical::AmbulanceEms;
            startingDollars = 200;
            break;
        case StoryCharacter::Kevin:
            activeAgentName_ = "Kevin R.";
            expectedUsername_ = "kevin";
            expectedPin_ = "4321";
            startingVertical = ServiceVertical::DeliveryCare;
            startingDollars = 150;
            break;
        case StoryCharacter::Sergi:
            activeAgentName_ = "Sergi V.";
            expectedUsername_ = "sergi";
            expectedPin_ = "9900";
            startingVertical = ServiceVertical::Emergency911;
            startingDollars = 1000;
            break;
    }
    playerMoney_ = startingDollars;
    ownedHomeItems_.fill(false);
    ownedFloors_ = {true, false, false, false, false, false};
    equippedFloor_ = FloorStyleKind::DefaultGray;

    activeVertical_ = startingVertical;
    isStoryModeActive_ = true;
    activeWorkDays_ = kWorkDaysPerWeek;
    activeMaxConcurrentTickets_ = kMaxConcurrentTickets;
    activeShiftDurationSeconds_ = kShiftDurationSeconds;
    activeTicketSlaSeconds_ = kTicketSlaDurationSeconds;
    dynamicDemandEnabled_ = true;
    currentDayIndex_ = 1;
    weeklyScore_ = 0;
    weeklyKpi_ = KpiMetrics{};
    archivedTickets_.clear();
    nextTicketId_ = 1;
    pendingWorkShift_ = true;
    isClockedInToday_ = false;
    hasActiveSession_ = true;
    homeReturnState_ = GameScreenState::StoryMode;
    screenState_ = GameScreenState::PlayerHome;
    SetFeedback("Clic en tu PC/Laptop para marcar entrada en LoG!", true);
}

void SupportGame::CycleFreeName() {
    static constexpr std::array<std::string_view, 6> kPresetNames = {
        "Alex", "Ivan B.", "Sofía", "Mateo", "Valeria", "Niko"
    };
    std::size_t currentIdx = 0;
    for (std::size_t idx = 0; idx < kPresetNames.size(); ++idx) {
        if (freeSettings_.agentName == kPresetNames[idx]) {
            currentIdx = idx;
            break;
        }
    }
    freeSettings_.agentName = std::string(kPresetNames[(currentIdx + 1) % kPresetNames.size()]);
}

void SupportGame::CycleFreeAvatar() {
    freeSettings_.avatarVariant = (freeSettings_.avatarVariant + 1) % 6;
}

void SupportGame::CycleFreeGender() {
    freeSettings_.characterAppearance.gender = (freeSettings_.characterAppearance.gender + 1) % 3;
}

void SupportGame::CycleFreeBodyShape() {
    freeSettings_.characterAppearance.bodyShape = (freeSettings_.characterAppearance.bodyShape + 1) % 3;
}

void SupportGame::CycleFreeSkinTone() {
    freeSettings_.characterAppearance.skinTone = (freeSettings_.characterAppearance.skinTone + 1) % 5;
}

void SupportGame::CycleFreeHairStyle() {
    freeSettings_.characterAppearance.hairStyle = (freeSettings_.characterAppearance.hairStyle + 1) % 5;
}

void SupportGame::CycleFreeHairColor() {
    freeSettings_.characterAppearance.hairColor = (freeSettings_.characterAppearance.hairColor + 1) % 6;
}

void SupportGame::CycleFreeOutfitStyle() {
    freeSettings_.characterAppearance.outfitStyle = (freeSettings_.characterAppearance.outfitStyle + 1) % 4;
}

void SupportGame::CycleFreeOutfitColor() {
    freeSettings_.characterAppearance.outfitColor = (freeSettings_.characterAppearance.outfitColor + 1) % 6;
}

void SupportGame::CycleFreePantsColor() {
    freeSettings_.characterAppearance.pantsColor = (freeSettings_.characterAppearance.pantsColor + 1) % 5;
}

void SupportGame::ToggleFreeAddCharacterToHome() {
    freeSettings_.addCharacterToHome = !freeSettings_.addCharacterToHome;
}

void SupportGame::SetFreeVertical(const ServiceVertical vertical) {
    freeSettings_.vertical = vertical;
}

void SupportGame::CycleFreeDemand() {
    freeSettings_.demandMode = (freeSettings_.demandMode + 1) % 5;
}

void SupportGame::CycleFreeMaxChats() {
    freeSettings_.maxConcurrentChats = (freeSettings_.maxConcurrentChats % 5) + 1;
}

void SupportGame::CycleFreeShiftMinutes() {
    static constexpr std::array<int, 4> kShiftOptions = {1, 2, 3, 5};
    for (std::size_t idx = 0; idx < kShiftOptions.size(); ++idx) {
        if (freeSettings_.shiftMinutes == kShiftOptions[idx]) {
            freeSettings_.shiftMinutes = kShiftOptions[(idx + 1) % kShiftOptions.size()];
            return;
        }
    }
    freeSettings_.shiftMinutes = 3;
}

void SupportGame::CycleFreeSlaMinutes() {
    static constexpr std::array<int, 4> kSlaOptions = {1, 2, 3, 5};
    for (std::size_t idx = 0; idx < kSlaOptions.size(); ++idx) {
        if (freeSettings_.ticketSlaMinutes == kSlaOptions[idx]) {
            freeSettings_.ticketSlaMinutes = kSlaOptions[(idx + 1) % kSlaOptions.size()];
            return;
        }
    }
    freeSettings_.ticketSlaMinutes = 3;
}

void SupportGame::CycleFreeWorkDays() {
    static constexpr std::array<int, 4> kDayOptions = {1, 3, 5, 7};
    for (std::size_t idx = 0; idx < kDayOptions.size(); ++idx) {
        if (freeSettings_.workDays == kDayOptions[idx]) {
            freeSettings_.workDays = kDayOptions[(idx + 1) % kDayOptions.size()];
            return;
        }
    }
    freeSettings_.workDays = 5;
}

void SupportGame::StartFreeModeGame() {
    activeVertical_ = freeSettings_.vertical;
    activeAgentName_ = freeSettings_.agentName;
    expectedUsername_.clear();
    for (const char ch : freeSettings_.agentName) {
        if (ch == ' ') {
            break;
        }
        expectedUsername_.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    if (expectedUsername_.empty()) {
        expectedUsername_ = "agente";
    }
    expectedPin_ = "0000";

    playerMoney_ = 150;
    ownedHomeItems_.fill(false);
    ownedFloors_ = {true, false, false, false, false, false};
    equippedFloor_ = FloorStyleKind::DefaultGray;

    isStoryModeActive_ = false;
    activeWorkDays_ = freeSettings_.workDays;
    activeMaxConcurrentTickets_ = freeSettings_.maxConcurrentChats;
    activeShiftDurationSeconds_ = static_cast<float>(freeSettings_.shiftMinutes) * 60.0F;
    activeTicketSlaSeconds_ = static_cast<float>(freeSettings_.ticketSlaMinutes) * 60.0F;
    dynamicDemandEnabled_ = (freeSettings_.demandMode == 4);
    currentDayIndex_ = 1;
    weeklyScore_ = 0;
    weeklyKpi_ = KpiMetrics{};
    archivedTickets_.clear();
    nextTicketId_ = 1;
    pendingWorkShift_ = true;
    isClockedInToday_ = false;
    hasActiveSession_ = true;
    homeReturnState_ = GameScreenState::FreeModeSetup;
    screenState_ = GameScreenState::PlayerHome;
    SetFeedback("Clic en tu PC/Laptop para marcar entrada en LoG!", true);
}

void SupportGame::OpenLoGFromHome() {
    if (screenState_ != GameScreenState::PlayerHome &&
        screenState_ != GameScreenState::PcDesktop) {
        return;
    }
    logUsernameInput_.clear();
    logPinInput_.clear();
    logFocusedField_ = 0;
    screenState_ = GameScreenState::LoGClockIn;
    feedbackBanner_.clear();
}

void SupportGame::CloseLoGToHome() {
    if (screenState_ == GameScreenState::LoGClockIn ||
        screenState_ == GameScreenState::LoGDashboard) {
        screenState_ = GameScreenState::PcDesktop;
    }
}

void SupportGame::SetLoGFocusedField(const int fieldIndex) {
    logFocusedField_ = std::clamp(fieldIndex, 0, 1);
}

void SupportGame::AppendLoGCharacter(const char typedChar) {
    if (screenState_ != GameScreenState::LoGClockIn) {
        return;
    }
    if (logFocusedField_ == 0) {
        if (logUsernameInput_.size() < 20) {
            logUsernameInput_.push_back(typedChar);
        }
    } else {
        if (logPinInput_.size() < 8 && std::isdigit(static_cast<unsigned char>(typedChar)) != 0) {
            logPinInput_.push_back(typedChar);
        }
    }
}

void SupportGame::BackspaceLoGCharacter() {
    if (screenState_ != GameScreenState::LoGClockIn) {
        return;
    }
    if (logFocusedField_ == 0) {
        if (!logUsernameInput_.empty()) {
            logUsernameInput_.pop_back();
        }
    } else {
        if (!logPinInput_.empty()) {
            logPinInput_.pop_back();
        }
    }
}

bool SupportGame::SubmitLoGClockIn() {
    if (screenState_ != GameScreenState::LoGClockIn) {
        return false;
    }
    std::string lowerEntered;
    lowerEntered.reserve(logUsernameInput_.size());
    for (const char ch : logUsernameInput_) {
        lowerEntered.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }

    if (lowerEntered == expectedUsername_ && logPinInput_ == expectedPin_) {
        isClockedInToday_ = !isClockedInToday_;
        screenState_ = GameScreenState::PcDesktop;
        SetFeedback(isClockedInToday_
            ? "LoG: Entrada marcada! Ya puedes abrir SuperSupport."
            : "LoG: Salida marcada! Turno cerrado correctamente.", true);
        return true;
    }

    SetFeedback("Usuario o PIN incorrecto!", false);
    return false;
}

bool SupportGame::SubmitLoGLogin() {
    if (screenState_ != GameScreenState::LoGClockIn) {
        return false;
    }
    std::string lowerEntered;
    lowerEntered.reserve(logUsernameInput_.size());
    for (const char ch : logUsernameInput_) {
        lowerEntered.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }

    if (lowerEntered == expectedUsername_ && logPinInput_ == expectedPin_) {
        logDashboardTab_ = 0;
        screenState_ = GameScreenState::LoGDashboard;
        SetFeedback("Bienvenido al Dashboard LoG, " + activeAgentName_ + ".", true);
        return true;
    }

    SetFeedback("Usuario o contraseña incorrectos.", false);
    return false;
}

void SupportGame::ShowLoGForgotPassword() {
    SetFeedback("Credenciales: Usuario \"" + expectedUsername_ + "\" | PIN \"" + expectedPin_ + "\"", true);
}

void SupportGame::ToggleLoGClockPunch() {
    if (screenState_ != GameScreenState::LoGDashboard) {
        return;
    }
    isClockedInToday_ = !isClockedInToday_;
    SetFeedback(isClockedInToday_
        ? "Marcaje de Ingreso registrado! Ya puedes abrir SuperSupport."
        : "Marcaje de Salida registrado! Turno cerrado correctamente.", true);
}

void SupportGame::SetLoGDashboardTab(const int tabIndex) {
    logDashboardTab_ = std::clamp(tabIndex, 0, 2);
}

namespace {

[[nodiscard]] int DaysInCalendarMonth(const int year, const int month) noexcept {
    static constexpr std::array<int, 12> kMonthDays = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    const int idx = std::clamp(month, 1, 12) - 1;
    if (idx == 1) {
        const bool isLeap = ((year % 4 == 0) && (year % 100 != 0)) || (year % 400 == 0);
        return isLeap ? 29 : 28;
    }
    return kMonthDays[static_cast<std::size_t>(idx)];
}

[[nodiscard]] std::string FormatCalculatorNumber(const double value) {
    if (!std::isfinite(value)) {
        return "Error";
    }
    char buffer[32]{};
    std::snprintf(buffer, sizeof(buffer), "%.8g", value);
    return std::string(buffer);
}

} // namespace

void SupportGame::ToggleDesktopApp(const DesktopAppKind appKind) {
    desktopMenuOpen_ = false;
    openDesktopApp_ = (openDesktopApp_ == appKind) ? DesktopAppKind::None : appKind;
}

void SupportGame::CycleDesktopWallpaper() {
    SetDesktopWallpaper((desktopWallpaperIndex_ + 1) % 2);
}

void SupportGame::ToggleDesktopMenuAt(const PointInt clickPos) {
    desktopMenuPos_ = clickPos;
    desktopMenuOpen_ = !desktopMenuOpen_;
}

void SupportGame::CloseDesktopMenu() noexcept {
    desktopMenuOpen_ = false;
}

void SupportGame::SetDesktopWallpaper(const int wallpaperIndex) {
    desktopWallpaperIndex_ = std::clamp(wallpaperIndex, 0, 1);
    desktopMenuOpen_ = false;
    SetFeedback(std::string(desktopWallpaperIndex_ == 0
        ? PickLangText(language_, "Fondo: Ola Azul-Rosa", "Wallpaper: Blue-Pink Wave")
        : PickLangText(language_, "Fondo: Dunas Neon", "Wallpaper: Neon Dunes")), true);
}

void SupportGame::CloseDesktopApp() {
    openDesktopApp_ = DesktopAppKind::None;
}

void SupportGame::NavigateCalendarMonth(const int deltaMonths) {
    int totalMonths = calYear_ * 12 + (calMonth_ - 1) + deltaMonths;
    totalMonths = std::clamp(totalMonths, 1970 * 12, 2100 * 12 + 11);
    calYear_ = totalMonths / 12;
    calMonth_ = (totalMonths % 12) + 1;
    calSelectedDay_ = std::clamp(calSelectedDay_, 1, DaysInCalendarMonth(calYear_, calMonth_));
}

void SupportGame::NavigateCalendarYear(const int deltaYears) {
    calYear_ = std::clamp(calYear_ + deltaYears, 1970, 2100);
    calSelectedDay_ = std::clamp(calSelectedDay_, 1, DaysInCalendarMonth(calYear_, calMonth_));
}

void SupportGame::SelectCalendarDay(const int day) {
    calSelectedDay_ = std::clamp(day, 1, DaysInCalendarMonth(calYear_, calMonth_));
}

void SupportGame::AddCalendarEvent(const std::string_view title) {
    if (title.empty()) {
        return;
    }
    calEvents_.push_back(DesktopCalendarEvent{
        calYear_, calMonth_, calSelectedDay_, std::string(title)
    });
    calEventDraft_.clear();
}

void SupportGame::DeleteCalendarEvent(const std::size_t eventIndex) {
    if (eventIndex < calEvents_.size()) {
        calEvents_.erase(calEvents_.begin() + static_cast<std::ptrdiff_t>(eventIndex));
    }
}

void SupportGame::AddDesktopNote(const std::string_view noteText) {
    if (noteText.empty()) {
        return;
    }
    desktopNotes_.push_back(std::string(noteText));
    desktopNoteDraft_.clear();
}

void SupportGame::DeleteDesktopNote(const std::size_t noteIndex) {
    if (noteIndex < desktopNotes_.size()) {
        desktopNotes_.erase(desktopNotes_.begin() + static_cast<std::ptrdiff_t>(noteIndex));
    }
}

void SupportGame::PressCalculatorButton(const char keyChar) {
    if (keyChar == 'C') {
        calcDisplay_ = "0";
        calcStoredValue_ = 0.0;
        calcPendingOp_ = '\0';
        calcResetOnNextDigit_ = false;
        return;
    }
    if (keyChar == 'B') {
        if (calcResetOnNextDigit_ || calcDisplay_ == "Error") {
            calcDisplay_ = "0";
            calcResetOnNextDigit_ = false;
            return;
        }
        if (calcDisplay_.size() > 1) {
            calcDisplay_.pop_back();
        } else {
            calcDisplay_ = "0";
        }
        return;
    }
    if (keyChar >= '0' && keyChar <= '9') {
        if (calcResetOnNextDigit_ || calcDisplay_ == "0" || calcDisplay_ == "Error") {
            calcDisplay_ = std::string(1, keyChar);
            calcResetOnNextDigit_ = false;
        } else if (calcDisplay_.size() < 14) {
            calcDisplay_.push_back(keyChar);
        }
        return;
    }
    if (keyChar == '.') {
        if (calcResetOnNextDigit_ || calcDisplay_ == "Error") {
            calcDisplay_ = "0.";
            calcResetOnNextDigit_ = false;
        } else if (calcDisplay_.find('.') == std::string::npos && calcDisplay_.size() < 14) {
            calcDisplay_.push_back('.');
        }
        return;
    }

    const double currentValue = (calcDisplay_ == "Error") ? 0.0 : std::atof(calcDisplay_.c_str());
    auto applyOp = [](const double lhs, const double rhs, const char opChar, bool& divZero) -> double {
        divZero = false;
        switch (opChar) {
            case '+': return lhs + rhs;
            case '-': return lhs - rhs;
            case '*': return lhs * rhs;
            case '/':
                if (std::abs(rhs) < 1e-12) {
                    divZero = true;
                    return 0.0;
                }
                return lhs / rhs;
            default:
                return rhs;
        }
    };

    if (keyChar == '+' || keyChar == '-' || keyChar == '*' || keyChar == '/') {
        if (calcPendingOp_ != '\0' && !calcResetOnNextDigit_) {
            bool divZero = false;
            const double resultVal = applyOp(calcStoredValue_, currentValue, calcPendingOp_, divZero);
            calcStoredValue_ = resultVal;
            calcDisplay_ = divZero ? "Error" : FormatCalculatorNumber(resultVal);
        } else {
            calcStoredValue_ = currentValue;
        }
        calcPendingOp_ = keyChar;
        calcResetOnNextDigit_ = true;
        return;
    }

    if (keyChar == '=' && calcPendingOp_ != '\0') {
        bool divZero = false;
        const double resultVal = applyOp(calcStoredValue_, currentValue, calcPendingOp_, divZero);
        calcDisplay_ = divZero ? "Error" : FormatCalculatorNumber(resultVal);
        calcStoredValue_ = resultVal;
        calcPendingOp_ = '\0';
        calcResetOnNextDigit_ = true;
    }
}

void SupportGame::AppendDesktopTextChar(const char typedChar) {
    if (screenState_ != GameScreenState::PcDesktop) {
        return;
    }
    if (openDesktopApp_ == DesktopAppKind::Calendar) {
        if (calEventDraft_.size() < 28) {
            calEventDraft_.push_back(typedChar);
        }
    } else if (openDesktopApp_ == DesktopAppKind::Notes) {
        if (desktopNoteDraft_.size() < 34) {
            desktopNoteDraft_.push_back(typedChar);
        }
    } else if (openDesktopApp_ == DesktopAppKind::Calculator) {
        if ((typedChar >= '0' && typedChar <= '9') ||
            typedChar == '.' || typedChar == '+' || typedChar == '-' ||
            typedChar == '*' || typedChar == '/' || typedChar == '=') {
            PressCalculatorButton(typedChar);
        } else if (typedChar == 'c' || typedChar == 'C') {
            PressCalculatorButton('C');
        }
    }
}

void SupportGame::BackspaceDesktopTextChar() {
    if (screenState_ != GameScreenState::PcDesktop) {
        return;
    }
    if (openDesktopApp_ == DesktopAppKind::Calendar && !calEventDraft_.empty()) {
        calEventDraft_.pop_back();
    } else if (openDesktopApp_ == DesktopAppKind::Notes && !desktopNoteDraft_.empty()) {
        desktopNoteDraft_.pop_back();
    } else if (openDesktopApp_ == DesktopAppKind::Calculator) {
        PressCalculatorButton('B');
    }
}

void SupportGame::SubmitDesktopTextEntry() {
    if (screenState_ != GameScreenState::PcDesktop) {
        return;
    }
    if (openDesktopApp_ == DesktopAppKind::Calendar) {
        AddCalendarEvent(calEventDraft_);
    } else if (openDesktopApp_ == DesktopAppKind::Notes) {
        AddDesktopNote(desktopNoteDraft_);
    } else if (openDesktopApp_ == DesktopAppKind::Calculator) {
        PressCalculatorButton('=');
    }
}

void SupportGame::TogglePause() {
    if (screenState_ == GameScreenState::PlayingShift) {
        screenState_ = GameScreenState::Paused;
    } else if (screenState_ == GameScreenState::Paused) {
        screenState_ = GameScreenState::PlayingShift;
    }
}

void SupportGame::ReturnToMainMenu() {
    screenState_ = isStoryModeActive_
        ? GameScreenState::StoryMode
        : GameScreenState::FreeModeSetup;
}

void SupportGame::ScrollChat(const int scrollDeltaPixels) {
    // EN: chatScrollOffset_ measures pixels above the bottom (0 = latest messages)
    // ES: chatScrollOffset_ mide píxeles sobre el final (0 = mensajes más recientes)
    chatScrollOffset_ = std::clamp(chatScrollOffset_ - scrollDeltaPixels, 0, 4096);
}

const SupportTicket* SupportGame::GetSelectedTicket() const noexcept {
    if (activeTickets_.empty() ||
        selectedTicketIndex_ < 0 ||
        selectedTicketIndex_ >= static_cast<int>(activeTickets_.size())) {
        return nullptr;
    }
    return &activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)];
}

char SupportGame::ComputeShiftGrade() const noexcept {
    if (resolvedCount_ == 0 && failedCount_ == 0) {
        return 'C';
    }
    if (csatPercent_ >= 92 && score_ >= 1200) {
        return 'S';
    }
    if (csatPercent_ >= 80 && score_ >= 750) {
        return 'A';
    }
    if (csatPercent_ >= 65 && score_ >= 400) {
        return 'B';
    }
    if (csatPercent_ >= 45) {
        return 'C';
    }
    return 'F';
}

char SupportGame::ComputeWeeklyGrade() const noexcept {
    const int weeklyAsat = weeklyKpi_.GetAsatPercent();
    if (weeklyKpi_.resolvedCount == 0 && weeklyKpi_.failedCount == 0) {
        return 'C';
    }
    if (weeklyAsat >= 92 && weeklyScore_ >= 4500) {
        return 'S';
    }
    if (weeklyAsat >= 80 && weeklyScore_ >= 2800) {
        return 'A';
    }
    if (weeklyAsat >= 65 && weeklyScore_ >= 1500) {
        return 'B';
    }
    if (weeklyAsat >= 45) {
        return 'C';
    }
    return 'F';
}

void SupportGame::OpenSaveSlots() {
    RefreshSaveSlotSummaries();
    if (screenState_ != GameScreenState::SaveSlots) {
        saveReturnState_ = screenState_;
        screenState_ = GameScreenState::SaveSlots;
    }
}

void SupportGame::CloseSaveSlots() {
    if (screenState_ == GameScreenState::SaveSlots) {
        screenState_ = saveReturnState_;
    }
}

void SupportGame::RefreshSaveSlotSummaries() {
    saveSlotSummaries_ = SaveSystem::ListAllSlots(saveDirectory_);
}

void SupportGame::SetSaveDirectoryForTests(std::string saveDirectory) {
    saveDirectory_ = std::move(saveDirectory);
    RefreshSaveSlotSummaries();
}

GameSnapshot SupportGame::CaptureSnapshot(const std::string_view customSaveName) const {
    GameSnapshot snapshot{};
    snapshot.snapshotVersion = kSnapshotFormatVersion;
    snapshot.savedTimestamp = SaveSystem::FormatCurrentTimestamp();

    if (!customSaveName.empty()) {
        snapshot.saveName = std::string(customSaveName);
    } else {
        const std::string modeTag = isStoryModeActive_ ? "Historia" : "Libre";
        snapshot.saveName = activeAgentName_ + " (" + modeTag + " - Dia " +
                            std::to_string(currentDayIndex_) + ")";
    }

    GameScreenState targetScreen = screenState_;
    if (targetScreen == GameScreenState::SaveSlots) {
        targetScreen = saveReturnState_;
    }
    if (targetScreen == GameScreenState::Paused) {
        targetScreen = GameScreenState::PlayingShift;
    }
    if (targetScreen == GameScreenState::TitleScreen ||
        targetScreen == GameScreenState::FreeModeSetup ||
        targetScreen == GameScreenState::StoryMode) {
        targetScreen = GameScreenState::PlayerHome;
    }
    snapshot.resumeScreenState = targetScreen;

    snapshot.activeVertical = activeVertical_;
    snapshot.activeInspectorTab = activeInspectorTab_;
    snapshot.isStoryModeActive = isStoryModeActive_;
    snapshot.activeStoryCharacter = activeStoryCharacter_;
    snapshot.freeSettings = freeSettings_;
    snapshot.activeAgentName = activeAgentName_;
    snapshot.expectedUsername = expectedUsername_;
    snapshot.expectedPin = expectedPin_;
    snapshot.pendingWorkShift = pendingWorkShift_;
    snapshot.isClockedInToday = isClockedInToday_;
    snapshot.activeWorkDays = activeWorkDays_;
    snapshot.activeMaxConcurrentTickets = activeMaxConcurrentTickets_;
    snapshot.activeShiftDurationSeconds = activeShiftDurationSeconds_;
    snapshot.activeTicketSlaSeconds = activeTicketSlaSeconds_;
    snapshot.dynamicDemandEnabled = dynamicDemandEnabled_;
    snapshot.currentDayIndex = currentDayIndex_;
    snapshot.weeklyScore = weeklyScore_;
    snapshot.playerMoney = playerMoney_;
    snapshot.equippedFloor = equippedFloor_;
    snapshot.ownedHomeItems = ownedHomeItems_;
    snapshot.ownedFloors = ownedFloors_;
    snapshot.homePlacements = homePlacements_;
    snapshot.currentDemandLevel = currentDemandLevel_;
    snapshot.dailyKpi = dailyKpi_;
    snapshot.weeklyKpi = weeklyKpi_;
    snapshot.activeTickets = activeTickets_;
    snapshot.archivedTickets = archivedTickets_;
    snapshot.selectedTicketIndex = selectedTicketIndex_;
    snapshot.nextTicketId = nextTicketId_;
    snapshot.shiftRemainingSeconds = shiftRemainingSeconds_;
    snapshot.spawnCountdownSeconds = spawnCountdownSeconds_;
    snapshot.demandChangeTimerSeconds = demandChangeTimerSeconds_;
    snapshot.score = score_;
    snapshot.comboCount = comboCount_;
    snapshot.resolvedCount = resolvedCount_;
    snapshot.failedCount = failedCount_;
    snapshot.csatPercent = csatPercent_;
    return snapshot;
}

void SupportGame::RestoreSnapshot(const GameSnapshot& snapshot) {
    activeVertical_ = snapshot.activeVertical;
    activeInspectorTab_ = snapshot.activeInspectorTab;
    isStoryModeActive_ = snapshot.isStoryModeActive;
    activeStoryCharacter_ = snapshot.activeStoryCharacter;
    freeSettings_ = snapshot.freeSettings;
    activeAgentName_ = snapshot.activeAgentName;
    expectedUsername_ = snapshot.expectedUsername;
    expectedPin_ = snapshot.expectedPin;
    pendingWorkShift_ = snapshot.pendingWorkShift;
    isClockedInToday_ = snapshot.isClockedInToday;
    activeWorkDays_ = std::max(1, snapshot.activeWorkDays);
    activeMaxConcurrentTickets_ = std::max(1, snapshot.activeMaxConcurrentTickets);
    activeShiftDurationSeconds_ = std::max(10.0F, snapshot.activeShiftDurationSeconds);
    activeTicketSlaSeconds_ = std::max(10.0F, snapshot.activeTicketSlaSeconds);
    dynamicDemandEnabled_ = snapshot.dynamicDemandEnabled;
    currentDayIndex_ = std::clamp(snapshot.currentDayIndex, 1, activeWorkDays_);
    weeklyScore_ = snapshot.weeklyScore;
    playerMoney_ = snapshot.playerMoney;
    equippedFloor_ = snapshot.equippedFloor;
    ownedHomeItems_ = snapshot.ownedHomeItems;
    ownedFloors_ = snapshot.ownedFloors;
    ownedFloors_[0] = true;
    homePlacements_ = snapshot.homePlacements;
    isHomeEditMode_ = false;
    selectedEditObject_ = -1;
    currentDemandLevel_ = snapshot.currentDemandLevel;
    dailyKpi_ = snapshot.dailyKpi;
    weeklyKpi_ = snapshot.weeklyKpi;
    activeTickets_ = snapshot.activeTickets;
    archivedTickets_ = snapshot.archivedTickets;
    selectedTicketIndex_ = activeTickets_.empty()
        ? 0
        : std::clamp(snapshot.selectedTicketIndex, 0, static_cast<int>(activeTickets_.size()) - 1);
    nextTicketId_ = std::max(1, snapshot.nextTicketId);
    shiftRemainingSeconds_ = std::max(0.0F, snapshot.shiftRemainingSeconds);
    spawnCountdownSeconds_ = std::max(0.0F, snapshot.spawnCountdownSeconds);
    demandChangeTimerSeconds_ = std::max(0.0F, snapshot.demandChangeTimerSeconds);
    score_ = snapshot.score;
    comboCount_ = snapshot.comboCount;
    resolvedCount_ = snapshot.resolvedCount;
    failedCount_ = snapshot.failedCount;
    csatPercent_ = std::clamp(snapshot.csatPercent, 0, 100);
    draftChatMessage_.clear();
    chatScrollOffset_ = 0;
    hasActiveSession_ = true;
    homeReturnState_ = isStoryModeActive_ ? GameScreenState::StoryMode : GameScreenState::FreeModeSetup;
    shopReturnState_ = GameScreenState::PlayerHome;
    screenState_ = snapshot.resumeScreenState;
}

bool SupportGame::SaveCurrentGameToSlot(const int slotIndex, const std::string_view customSaveName) {
    if (slotIndex < 0 || slotIndex >= kMaxSaveSlots) {
        return false;
    }
    const GameSnapshot snapshot = CaptureSnapshot(customSaveName);
    if (!SaveSystem::WriteSnapshotToSlot(slotIndex, snapshot, saveDirectory_)) {
        SetFeedback(std::string(PickLangText(language_, "Error al guardar partida!", "Error saving game!")), false);
        return false;
    }
    activeSaveSlot_ = slotIndex;
    hasActiveSession_ = true;
    RefreshSaveSlotSummaries();
    SetFeedback(std::string(PickLangText(language_, "Partida guardada en Ranura ", "Game saved to Slot ")) +
                std::to_string(slotIndex + 1) + "!", true);
    return true;
}

bool SupportGame::LoadGameFromSlot(const int slotIndex) {
    GameSnapshot loadedSnapshot{};
    if (!SaveSystem::ReadSnapshotFromSlot(slotIndex, loadedSnapshot, saveDirectory_)) {
        SetFeedback(std::string(PickLangText(language_, "Ranura vacía o archivo inválido", "Empty slot or invalid file")), false);
        return false;
    }
    activeSaveSlot_ = slotIndex;
    RestoreSnapshot(loadedSnapshot);
    RefreshSaveSlotSummaries();
    SetFeedback(std::string(PickLangText(language_, "Partida cargada (Ranura ", "Game loaded (Slot ")) +
                std::to_string(slotIndex + 1) + ")!", true);
    return true;
}

bool SupportGame::DeleteSaveSlot(const int slotIndex) {
    if (!SaveSystem::DeleteSlotFile(slotIndex, saveDirectory_)) {
        return false;
    }
    RefreshSaveSlotSummaries();
    SetFeedback(std::string(PickLangText(language_, "Ranura ", "Slot ")) +
                std::to_string(slotIndex + 1) +
                std::string(PickLangText(language_, " eliminada.", " deleted.")), true);
    return true;
}

void SupportGame::StartNewGameInSlot(const int slotIndex) {
    activeSaveSlot_ = std::clamp(slotIndex, 0, kMaxSaveSlots - 1);
    hasActiveSession_ = false;
    playerMoney_ = 150;
    ownedHomeItems_.fill(false);
    ownedFloors_ = {true, false, false, false, false, false};
    equippedFloor_ = FloorStyleKind::DefaultGray;
    activeTickets_.clear();
    archivedTickets_.clear();
    score_ = 0;
    weeklyScore_ = 0;
    resolvedCount_ = 0;
    failedCount_ = 0;
    comboCount_ = 0;
    csatPercent_ = 100;
    currentDayIndex_ = 1;
    screenState_ = GameScreenState::TitleScreen;
    SetFeedback("Ranura " + std::to_string(activeSaveSlot_ + 1) + " lista: elige Historia o Libre!", true);
}

bool SupportGame::SaveQuickSnapshot() {
    return SaveCurrentGameToSlot(activeSaveSlot_);
}

void SupportGame::SetFeedback(std::string message, const bool isPositive) {
    if (!showToastAlerts_ && isPositive) {
        return;
    }
    feedbackBanner_ = std::move(message);
    feedbackPositive_ = isPositive;
    feedbackTimerSeconds_ = kFeedbackDurationSeconds;
}

} // namespace PixelDesk
