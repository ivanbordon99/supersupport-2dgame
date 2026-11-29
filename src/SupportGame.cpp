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
    (void)mapEngine_.LoadFromPng("assets/images/city_map_gray.png");
    mapCamera_.ConfigureViewport(
        GetInspectorMapRect(),
        static_cast<float>(MapEngine::kMapGridWidth),
        static_cast<float>(MapEngine::kMapGridHeight));
    mapCamera_.ResetView();
    AssignTeamLeaderForVertical(activeVertical_);
    ResetHomeConstruction();
    ResetSessionEphemeralState(true);
}

void SupportGame::ResetSessionEphemeralState(const bool seedInitialInbox) {
    // EN: Wipe all transient session data (emails, notes, calendar, tickets, dialogue, UI state)
    // ES: Limpia todo estado transitorio de la sesión (correos, notas, calendario, tickets, diálogo, UI)
    inboxEmails_.clear();
    selectedEmailIndex_ = 0;
    nextEmailId_ = 1;
    calEvents_.clear();
    calEventDraft_.clear();
    desktopNotes_.clear();
    desktopNoteDraft_.clear();
    calcDisplay_ = "0";
    calcStoredValue_ = 0.0;
    calcPendingOp_ = '\0';
    calcResetOnNextDigit_ = false;
    openDesktopApp_ = DesktopAppKind::None;
    desktopMenuOpen_ = false;
    powerOffPromptOpen_ = false;
    selectedBrowserSiteIndex_ = 0;
    tlDemandAlertSentToday_ = false;
    tlPerformanceAlertSentToday_ = false;
    homeInteractionNote_.clear();
    terminalInput_.clear();
    terminalHistory_.clear();
    feedbackBanner_.clear();
    feedbackTimerSeconds_ = 0.0F;
    dialogueEngine_.SkipAll();
    isHomeEditMode_ = false;
    isHomeBuildMode_ = false;
    isHomeObjectsDrawerOpen_ = false;
    homeZoomLevel_ = 1.0F;
    selectedEditObject_ = -1;
    activeTickets_.clear();
    archivedTickets_.clear();
    selectedTicketIndex_ = 0;
    isPhoneCallActive_ = false;
    phoneCallTicketId_ = -1;
    phoneCallSeconds_ = 0.0F;
    inGameMinutesOfDay_ = kDefaultDayStartMinutes;

    if (seedInitialInbox) {
        // EN: Seed initial Z-Mail inbox with company welcome, onboarding bonus, and city news
        // ES: Inicializa la bandeja Z-Mail con bienvenida, bono inicial y noticias de la ciudad
        PushInboxEmail(
            EmailCategory::Company,
            "RRHH Z-Corp",
            std::string(PickLangText(language_, "Bienvenidos al Centro de Soporte", "Welcome to the Support Center")),
            std::string(PickLangText(language_,
                "Hola! Ya tienes acceso al sistema LoG y al mapa urbano 256x256. Revisa tus turnos y mantente atento a los correos de pago y avisos.",
                "Hi! You now have access to LoG and the 256x256 city map. Check your shifts and watch for payout emails and notices.")));
        PushInboxEmail(
            EmailCategory::Payment,
            "Pagos Z-Corp",
            std::string(PickLangText(language_, "Bono de Incorporacion ($50)", "Onboarding Bonus ($50)")),
            std::string(PickLangText(language_,
                "Por unirte al equipo de operaciones recibes un bono inicial de $50. Pulsa Cobrar para acreditarlo en tu cuenta.",
                "For joining our operations team, you receive a $50 starter bonus. Click Claim to credit it to your wallet.")),
            50);
        PushInboxEmail(
            EmailCategory::News,
            std::string(PickLangText(language_, "Noticias Ciudad", "City News")),
            std::string(PickLangText(language_, "Hora Pico en FoodNow y VehicleNow", "Rush Hour at FoodNow & VehicleNow")),
            std::string(PickLangText(language_,
                "Se reporta alta demanda en avenidas centrales y puentes del rio. Usa rutas rapidas en el mapa para guiar a los repartidores.",
                "High demand reported on central avenues and river bridges. Use fast map routes to guide couriers and drivers.")));
    }
}

void SupportGame::StartShift(const ServiceVertical vertical) {
    ResetSessionEphemeralState(true);
    hasActiveSession_ = true;
    isClockedInToday_ = true;
    isSupportOnline_ = false;
    activeVertical_ = vertical;
    isStoryModeActive_ = false;
    isEndlessMode_ = false;
    activeWorkDays_ = kWorkDaysPerWeek;
    activeMaxConcurrentTickets_ = kMaxConcurrentTickets;
    activeShiftDurationSeconds_ = kShiftDurationSeconds;
    activeTicketSlaSeconds_ = kTicketSlaDurationSeconds;
    dynamicDemandEnabled_ = true;
    currentDayIndex_ = 1;
    currentWeekIndex_ = 0;
    weeklyScore_ = 0;
    weeklyKpi_ = KpiMetrics{};
    archivedTickets_.clear();
    nextTicketId_ = 1;
    AssignTeamLeaderForVertical(activeVertical_);
    SendTeamLeaderOnboardingEmail();

    AdvanceToNextDay();
    SetFeedback("Día 1/" + std::to_string(activeWorkDays_) + ": " +
                std::string(GetVerticalTitle(vertical)), true);
}

void SupportGame::StartNextWorkWeek() {
    const int nextWeek = currentWeekIndex_ + 1;
    StartShift(activeVertical_);
    currentWeekIndex_ = nextWeek;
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
    tlDemandAlertSentToday_ = false;
    tlPerformanceAlertSentToday_ = false;
    spawnCountdownSeconds_ = 2.0F;
    SetFeedback(std::string(PickLangText(language_, "Día ", "Day ")) +
                std::to_string(currentDayIndex_) + "/" +
                std::to_string(activeWorkDays_) +
                std::string(PickLangText(language_, " (Fuera de línea) - Ponte En línea!", " (Offline) - Go Online!")), true);
}

void SupportGame::DismissPressAnyKey() {
    if (screenState_ == GameScreenState::PressAnyKey) {
        screenState_ = GameScreenState::TitleScreen;
    }
}

void SupportGame::SelectLanguage(const GameLanguage language) {
    // EN: Apply chosen language and advance from language screen into the press-any-key screen
    // ES: Aplica el idioma elegido y avanza desde la pantalla de idioma a la de presionar tecla
    language_ = language;
    if (screenState_ == GameScreenState::LanguageSelect) {
        screenState_ = GameScreenState::PressAnyKey;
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

    // EN: Advance 24-hour simulated day clock (24 real minutes = 24 in-game hours -> 1 real sec = 1 min)
    // ES: Avanza el reloj simulado de 24 horas (24 minutos reales = 24 horas en el juego -> 1s real = 1m)
    const bool isClockTickingScreen =
        (screenState_ == GameScreenState::PlayerHome ||
         screenState_ == GameScreenState::PcDesktop ||
         screenState_ == GameScreenState::LoGClockIn ||
         screenState_ == GameScreenState::LoGDashboard ||
         screenState_ == GameScreenState::HomeShop ||
         screenState_ == GameScreenState::PlayingShift ||
         screenState_ == GameScreenState::VisualDialogue);
    if (isClockTickingScreen && deltaSeconds > 0.0F) {
        inGameMinutesOfDay_ += deltaSeconds * kInGameMinutesPerRealSecond;
        while (inGameMinutesOfDay_ >= kInGameMinutesPerDay) {
            inGameMinutesOfDay_ -= kInGameMinutesPerDay;
        }
    }

    if (screenState_ == GameScreenState::VisualDialogue) {
        dialogueEngine_.Update(deltaSeconds, language_);
        return;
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
            } else {
                // EN: Check if the caller closes the chat due to impatience, dissatisfaction, or accidental tap
                // ES: Verifica si el contactador cierra el chat por impaciencia, insatisfacción o sin querer
                std::uniform_int_distribution<int> closureRollDist(0, 99);
                const ChatClosureReason closureReason = CustomerAI::EvaluateCallerChatClosure(
                    ticket.condition, ticket.mood, aiResponse.patienceDelta,
                    ticket.slaRemainingSeconds, aiResponse.isResolved, closureRollDist(demandRng_));
                if (closureReason != ChatClosureReason::None) {
                    if (isPhoneCallActive_ && phoneCallTicketId_ == ticket.ticketId) {
                        isPhoneCallActive_ = false;
                        phoneCallTicketId_ = -1;
                        phoneCallSeconds_ = 0.0F;
                    }
                    std::string closureNotice;
                    std::string activityNotice;
                    std::string feedbackNotice;
                    bool positiveFeedback = false;

                    if (closureReason == ChatClosureReason::Accidental) {
                        closureNotice = std::string(PickLangText(
                            language_,
                            "Ups, perdon! Toque mal y cerre el chat sin querer.",
                            "Oops, sorry! I tapped the wrong button and closed the chat by accident."));
                        activityNotice = std::string(PickLangText(
                            language_, "Contacto cerró el chat sin querer", "Contact closed chat by accident"));
                        feedbackNotice = std::string(PickLangText(
                            language_, "El contacto cerró el chat sin querer", "Contact closed chat by accident"));
                        positiveFeedback = true;
                        ticket.status = TicketStatus::Resolved;
                    } else if (closureReason == ChatClosureReason::Dissatisfaction) {
                        closureNotice = std::string(PickLangText(
                            language_,
                            "No me sirvio tu respuesta, cierro el chat.",
                            "Your answer didn't help at all, I'm closing the chat."));
                        activityNotice = std::string(PickLangText(
                            language_, "Contacto cerró el chat por insatisfacción", "Contact closed chat due to dissatisfaction"));
                        feedbackNotice = std::string(PickLangText(
                            language_, "Contacto cerró el chat por insatisfacción!", "Contact closed chat due to dissatisfaction!"));
                        ticket.status = TicketStatus::Expired;
                        ++dailyKpi_.handledCount;
                        ++dailyKpi_.failedCount;
                        dailyKpi_.totalHandleSeconds += ticket.handleElapsedSeconds;
                        ++weeklyKpi_.handledCount;
                        ++weeklyKpi_.failedCount;
                        weeklyKpi_.totalHandleSeconds += ticket.handleElapsedSeconds;
                        ++failedCount_;
                        comboCount_ = 0;
                        score_ = std::max(0, score_ - kSlaTimeoutPenalty / 2);
                        csatPercent_ = std::clamp(csatPercent_ - kCsatLossTimeout / 2, 0, 100);
                    } else {
                        closureNotice = std::string(PickLangText(
                            language_,
                            "Me canse de esperar, cierro el chat por impaciencia.",
                            "Tired of waiting, closing the chat due to impatience."));
                        activityNotice = std::string(PickLangText(
                            language_, "Contacto cerró el chat por impaciencia", "Contact closed chat due to impatience"));
                        feedbackNotice = std::string(PickLangText(
                            language_, "Contacto cerró el chat por impaciencia!", "Contact closed chat due to impatience!"));
                        ticket.status = TicketStatus::Expired;
                        ++dailyKpi_.handledCount;
                        ++dailyKpi_.failedCount;
                        dailyKpi_.totalHandleSeconds += ticket.handleElapsedSeconds;
                        ++weeklyKpi_.handledCount;
                        ++weeklyKpi_.failedCount;
                        weeklyKpi_.totalHandleSeconds += ticket.handleElapsedSeconds;
                        ++failedCount_;
                        comboCount_ = 0;
                        score_ = std::max(0, score_ - kSlaTimeoutPenalty);
                        csatPercent_ = std::clamp(csatPercent_ - kCsatLossTimeout, 0, 100);
                    }

                    ticket.messages.push_back(ChatMessage{
                        MessageSender::Caller,
                        ticket.callerName,
                        closureNotice,
                        "Ahora"
                    });
                    ticket.activityLog.push_back(activityNotice);
                    // EN: Keep closed chat gray/blurred in list until the player explicitly closes it
                    // ES: Mantiene el chat cerrado en gris/borroneado en la lista hasta que el jugador lo cierre
                    ticket.isClosedByCaller = true;
                    ticket.unreadCount = 0;
                    ticket.slaRemainingSeconds = 0.0F;
                    phoneAudio_.PlayTrashCloseSound();
                    SetFeedback(feedbackNotice, positiveFeedback);
                    if (GetSelectedTicket() == &ticket) {
                        chatScrollOffset_ = 0;
                    }
                    break;
                }
            }
            if (GetSelectedTicket() == &ticket) {
                chatScrollOffset_ = 0;
            }
            break;
        }
    }

    // EN: Advance shift countdown (or count up in endless Quick Match)
    // ES: Avanza el reloj del día (o cuenta hacia arriba en Partida Rápida infinita)
    if (isEndlessMode_) {
        shiftRemainingSeconds_ += deltaSeconds;
    } else {
        shiftRemainingSeconds_ = std::max(0.0F, shiftRemainingSeconds_ - deltaSeconds);
        if (shiftRemainingSeconds_ <= 0.0F) {
            dailyKpi_.asatSum += csatPercent_;
            ++dailyKpi_.asatSamples;
            weeklyKpi_.asatSum += csatPercent_;
            ++weeklyKpi_.asatSamples;
            weeklyScore_ += score_;

            const int shiftPay = 40 + dailyKpi_.resolvedCount * 15;
            PushInboxEmail(
                EmailCategory::Payment,
                "Pagos Z-Corp",
                std::string(PickLangText(language_, "Liquidacion Dia ", "Shift Payout Day ")) +
                    std::to_string(currentDayIndex_) + " ($" + std::to_string(shiftPay) + ")",
                std::string(PickLangText(
                    language_,
                    "Turno finalizado. Resolviste ",
                    "Shift completed. You resolved ")) +
                    std::to_string(dailyKpi_.resolvedCount) +
                    std::string(PickLangText(
                        language_,
                        " tickets. Cobra tu pago en este correo.",
                        " tickets. Claim your payout from this email.")),
                shiftPay);

            screenState_ = (currentDayIndex_ >= activeWorkDays_)
                ? GameScreenState::WeeklySummary
                : GameScreenState::ShiftSummary;
            if (screenState_ == GameScreenState::WeeklySummary) {
                SendTeamLeaderWeeklyReportEmail();
            }
            return;
        }
    }

    // EN: Tick SLA and KPI timers on all active tickets and collect expired ones
    // ES: Actualiza los temporizadores SLA y KPI de tickets activos y detecta vencidos
    bool anyExpired = false;
    for (auto it = activeTickets_.begin(); it != activeTickets_.end(); ++it) {
        if (it->isClosedByCaller) {
            continue;
        }
        it->waitElapsedSeconds += deltaSeconds;
        it->handleElapsedSeconds += deltaSeconds;
        if (it->hasAppliedAction) {
            it->wrapUpElapsedSeconds += deltaSeconds;
        }
        const float baseDecayScale = (difficultyLevel_ == 0) ? 0.80F
                                   : ((difficultyLevel_ == 2) ? 1.25F : 1.00F);
        float moodDecayMultiplier = 1.00F;
        if (it->mood == CustomerMood::Hurried || it->mood == CustomerMood::Aggressive ||
            it->condition == ContactCondition::Violent || it->condition == ContactCondition::Ungrateful) {
            moodDecayMultiplier = 1.20F;
        } else if (it->condition == ContactCondition::Docile || it->condition == ContactCondition::Polite ||
                   it->condition == ContactCondition::Grateful) {
            moodDecayMultiplier = 0.90F;
        }
        it->slaRemainingSeconds = std::max(0.0F, it->slaRemainingSeconds - deltaSeconds * baseDecayScale * moodDecayMultiplier);

        if (it->slaRemainingSeconds <= 0.0F) {
            if (isPhoneCallActive_ && phoneCallTicketId_ == it->ticketId) {
                isPhoneCallActive_ = false;
                phoneCallTicketId_ = -1;
                phoneCallSeconds_ = 0.0F;
            }
            it->status = TicketStatus::Expired;
            it->isClosedByCaller = true;
            it->unreadCount = 0;
            it->messages.push_back(ChatMessage{
                MessageSender::Caller,
                it->callerName,
                std::string(PickLangText(
                    language_,
                    "Me canse de esperar, cierro el chat por impaciencia.",
                    "Tired of waiting, closing the chat due to impatience.")),
                "Ahora"
            });
            it->activityLog.push_back(std::string(PickLangText(
                language_,
                "Contacto cerró el chat por impaciencia (SLA vencido)",
                "Contact closed chat due to impatience (SLA expired)")));
            ++dailyKpi_.handledCount;
            ++dailyKpi_.failedCount;
            dailyKpi_.totalHandleSeconds += it->handleElapsedSeconds;
            ++weeklyKpi_.handledCount;
            ++weeklyKpi_.failedCount;
            weeklyKpi_.totalHandleSeconds += it->handleElapsedSeconds;

            score_ = std::max(0, score_ - kSlaTimeoutPenalty);
            comboCount_ = 0;
            ++failedCount_;
            csatPercent_ = std::clamp(csatPercent_ - kCsatLossTimeout, 0, 100);
            anyExpired = true;
        }
    }

    if (anyExpired) {
        phoneAudio_.PlayTrashCloseSound();
        SetFeedback(std::string(PickLangText(
            language_,
            "Contacto cerró por impaciencia! -",
            "Contact closed due to impatience! -")) + std::to_string(kSlaTimeoutPenalty) + " pts", false);
    }

    // EN: Update dynamic demand waves and spawn new chats according to current demand
    // ES: Actualiza las olas de demanda dinámica y genera chats según el nivel actual
    UpdateDynamicDemand(deltaSeconds);

    if (!tlPerformanceAlertSentToday_ && (failedCount_ >= 3 || csatPercent_ < 75)) {
        tlPerformanceAlertSentToday_ = true;
        const TeamLeaderProfile& leader = GetAssignedTeamLeader();
        const bool useEn = (language_ == GameLanguage::English);
        const std::string advice = BuildTeamLeaderCoachingAdvice(
            dailyKpi_, csatPercent_, resolvedCount_, failedCount_);
        PushInboxEmail(
            EmailCategory::Company,
            std::string("TL ") + std::string(leader.fullName),
            useEn ? "TL Check-in: Performance Tip" : "Aviso de tu TL: Como Mejorar",
            advice);
    }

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

        if (escalated && !tlDemandAlertSentToday_ &&
            (nextLevel == DemandLevel::High || nextLevel == DemandLevel::Insane)) {
            tlDemandAlertSentToday_ = true;
            const TeamLeaderProfile& leader = GetAssignedTeamLeader();
            const bool useEn = (language_ == GameLanguage::English);
            PushInboxEmail(
                EmailCategory::Company,
                std::string("TL ") + std::string(leader.fullName),
                useEn ? ("Demand Alert: " + label) : ("Alerta de Demanda: " + label),
                useEn
                    ? "Incoming volume just spiked! Prioritize urgent tickets, use quick replies 1-6, and flag Spam quickly."
                    : "Subio fuerte el volumen de tickets! Prioriza los urgentes, usa respuestas rapidas 1-6 y marca el Spam rapido.");
        }
    }
}

void SupportGame::SpawnTicketIfRoom() {
    int openTicketCount = 0;
    for (const SupportTicket& item : activeTickets_) {
        if (!item.isClosedByCaller) {
            ++openTicketCount;
        }
    }
    if (openTicketCount >= activeMaxConcurrentTickets_ ||
        static_cast<int>(activeTickets_.size()) >= 7) {
        return;
    }
    SupportTicket newTicket = caseGenerator_.CreateNextTicket(activeVertical_, nextTicketId_++, language_);
    newTicket.slaTotalSeconds = activeTicketSlaSeconds_;
    newTicket.slaRemainingSeconds = activeTicketSlaSeconds_;
    activeTickets_.push_back(std::move(newTicket));
    phoneAudio_.PlayBubblePop();
}

void SupportGame::SelectTicketByIndex(const int queueIndex) {
    selectedArchivedIndex_ = -1;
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
    if (activeInspectorTab_ == InspectorTab::MapDispatch) {
        RefreshTicketMapRoutes();
    }
}

void SupportGame::SelectArchivedTicket(const int archivedIndex) {
    if (archivedTickets_.empty()) {
        selectedArchivedIndex_ = -1;
        return;
    }
    selectedArchivedIndex_ = std::clamp(archivedIndex, 0, static_cast<int>(archivedTickets_.size()) - 1);
    chatScrollOffset_ = 0;
}

const SupportTicket* SupportGame::GetDisplayedTicket() const noexcept {
    if (IsViewingClosedTicket()) {
        return &archivedTickets_[static_cast<std::size_t>(selectedArchivedIndex_)];
    }
    return GetSelectedTicket();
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
    if (tab == InspectorTab::MapDispatch) {
        RefreshTicketMapRoutes();
    }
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

    // EN: Intercept $$$realmode$$$ cheat command in the chat message box
    // ES: Intercepta el comando $$$realmode$$$ en la caja de mensajes del chat
    std::string normalizedChatCmd;
    normalizedChatCmd.reserve(outgoingText.size());
    for (const char chItem : outgoingText) {
        if (chItem != ' ' && chItem != '\t') {
            normalizedChatCmd.push_back(static_cast<char>(
                std::tolower(static_cast<unsigned char>(chItem))));
        }
    }
    if (normalizedChatCmd == "$$$realmode$$$") {
        realModeEnabled_ = !realModeEnabled_;
        cheatConsoleStatus_ = realModeEnabled_
            ? std::string(PickLangText(
                  language_,
                  "REALMODE ON: IA responde directo sin filtros",
                  "REALMODE ON: AI replies directly without filters"))
            : std::string(PickLangText(
                  language_,
                  "REALMODE OFF: filtros normales activos",
                  "REALMODE OFF: normal filters active"));
        SetFeedback(cheatConsoleStatus_, true);
        return;
    }

    SendFreeTextMessage(outgoingText);
}

void SupportGame::SendFreeTextMessage(const std::string_view messageText) {
    if (screenState_ != GameScreenState::PlayingShift ||
        activeTickets_.empty() || messageText.empty()) {
        return;
    }

    SupportTicket& ticket = activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)];
    if (ticket.isClosedByCaller) {
        SetFeedback(std::string(PickLangText(
            language_,
            "El contacto cerró este chat. Pulsa Cerrar para quitarlo.",
            "Contact closed this chat. Press Close to remove it.")),
            false);
        return;
    }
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

    // EN: Dynamically update contact mood from interaction intent and contact condition
    // ES: Actualiza dinámicamente el humor del contacto según la intención del mensaje y su condición
    const PlayerMessageIntent playerIntent = CustomerAI::AnalyzePlayerIntent(messageText);
    const CustomerMood previousMood = ticket.mood;
    const bool actionMatched = ticket.hasAppliedAction && (ticket.appliedAction == ticket.requiredAction);
    ticket.mood = CustomerAI::ComputeNextMoodFromInteraction(
        ticket.condition, ticket.mood, playerIntent, ticket.hasAppliedAction, actionMatched);
    if (ticket.mood != previousMood) {
        ticket.activityLog.push_back(
            std::string(PickLangText(language_, "Humor cambio a: ", "Mood shifted to: ")) +
            std::string(GetCustomerMoodLabel(ticket.mood, language_)));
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
    profileContext.serviceVertical = activeVertical_;
    profileContext.ticketIdentifier = ticket.ticketId;
    profileContext.mood = ticket.mood;
    profileContext.condition = ticket.condition;
    profileContext.spamSubKind = ticket.spamSubKind;
    profileContext.realMode = realModeEnabled_;
    profileContext.agentName = activeAgentName_;
    profileContext.customerName = ticket.callerName;
    profileContext.customerRole = ticket.callerRole;
    profileContext.serviceCategory = ticket.verticalCategory;
    profileContext.orderCode = ticket.orderCode;
    profileContext.locationName = ticket.locationName;
    profileContext.unitIdentifier = ticket.unitIdentifier;
    profileContext.personalityTrait = std::string(GetContactConditionLabel(ticket.condition, language_));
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
    inGameMinutesOfDay_ = kDefaultDayStartMinutes;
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
    SetFeedback(std::string(isSupportOnline_
        ? PickLangText(language_, "Estado: En línea (recibiendo nuevos chats)",
                       "Status: Online (receiving new chats)")
        : PickLangText(language_, "Estado: Fuera de línea (sin nuevos chats)",
                       "Status: Offline (no new chats)")), true);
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
        SetFeedback(std::string(PickLangText(language_,
            "Escuchando micrófono... presiona Enviar Voz al terminar",
            "Listening to mic... press Send Voice when done")), true);
        return;
    }

    const MicCaptureResult capture = phoneAudio_.StopMicRecording();
    if (!capture.hasSpeech) {
        SetFeedback(std::string(PickLangText(language_,
            "No se detectó voz en el micrófono.",
            "No speech detected on microphone.")), false);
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
    if (ticket.isClosedByCaller) {
        SetFeedback(std::string(PickLangText(
            language_,
            "El contacto cerró este chat. Pulsa Cerrar para quitarlo.",
            "Contact closed this chat. Press Close to remove it.")),
            false);
        return;
    }
    ticket.hasAppliedAction = true;
    ticket.appliedAction = actionKind;
    ticket.status = TicketStatus::ActionApplied;

    // EN: Update contact mood immediately based on whether the applied action matches
    // ES: Actualiza el humor del contacto de inmediato según si la acción aplicada coincide
    const CustomerMood previousMood = ticket.mood;
    ticket.mood = CustomerAI::ComputeNextMoodFromInteraction(
        ticket.condition, ticket.mood, PlayerMessageIntent::ActionConfirmation,
        true, actionKind == ticket.requiredAction);
    if (ticket.mood != previousMood) {
        ticket.activityLog.push_back(
            std::string(PickLangText(language_, "Humor cambio a: ", "Mood shifted to: ")) +
            std::string(GetCustomerMoodLabel(ticket.mood, language_)));
    }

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
    if (previewTicket.isClosedByCaller) {
        SupportTicket dismissedTicket = std::move(activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)]);
        activeTickets_.erase(activeTickets_.begin() + selectedTicketIndex_);
        archivedTickets_.push_back(std::move(dismissedTicket));
        phoneAudio_.PlayTrashCloseSound();
        if (activeTickets_.empty()) {
            selectedTicketIndex_ = 0;
        } else {
            selectedTicketIndex_ = std::clamp(selectedTicketIndex_, 0, static_cast<int>(activeTickets_.size()) - 1);
        }
        SetFeedback(std::string(PickLangText(language_, "Chat cerrado eliminado", "Closed chat removed")), true);
        return;
    }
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
    isEndlessMode_ = false;
    screenState_ = GameScreenState::FreeModeSetup;
}

void SupportGame::OpenStoryMode() {
    screenState_ = GameScreenState::StoryMode;
}

void SupportGame::ReturnToTitleScreen() {
    // EN: Destroy unsaved session state when returning to the Title Screen
    // ES: Destruye el estado de partida no guardada al volver al Menú Principal
    isStoryModeActive_ = false;
    isEndlessMode_ = false;
    hasActiveSession_ = false;
    activeSaveSlot_ = -1;
    playerMoney_ = 150;
    ownedHomeItems_.fill(false);
    ownedFloors_ = {true, false, false, false, false, false};
    equippedFloor_ = FloorStyleKind::DefaultGray;
    homePlacements_ = GetDefaultHomePlacements();
    ResetHomeConstruction();
    ResetSessionEphemeralState(false);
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
        isHomeBuildMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
        selectedEditObject_ = -1;
        if (homeReturnState_ == GameScreenState::TitleScreen) {
            ReturnToTitleScreen();
        } else {
            screenState_ = homeReturnState_;
        }
    }
}

void SupportGame::ToggleHomeEditMode() {
    isHomeEditMode_ = !isHomeEditMode_;
    if (isHomeEditMode_) {
        isHomeBuildMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
    }
    selectedEditObject_ = -1;
    SetFeedback(std::string(isHomeEditMode_
        ? PickLangText(language_,
                       "Modo Edición activo: clic en un objeto para moverlo con el mouse!",
                       "Edit Mode active: click an object to move it with the mouse!")
        : PickLangText(language_, "Diseño de habitación guardado.", "Room layout saved.")), true);
}

void SupportGame::ToggleHomeObjectsDrawer() {
    isHomeObjectsDrawerOpen_ = !isHomeObjectsDrawerOpen_;
    if (isHomeObjectsDrawerOpen_) {
        isHomeEditMode_ = false;
        isHomeBuildMode_ = false;
        selectedEditObject_ = -1;
    }
}

void SupportGame::AdjustHomeZoom(const float deltaZoom) {
    homeZoomLevel_ = std::clamp(homeZoomLevel_ + deltaZoom, 0.75F, 2.0F);
}

void SupportGame::ResetHomePlacements() {
    homePlacements_ = GetDefaultHomePlacements();
    selectedEditObject_ = -1;
    if (isHomeBuildMode_) {
        ResetHomeConstruction();
        SetFeedback(std::string(PickLangText(language_,
            "Construcción de la casa restaurada.",
            "House construction reset to default.")), true);
    } else {
        SetFeedback(std::string(PickLangText(language_,
            "Posiciones originales restauradas.",
            "Original positions restored.")), true);
    }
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
    SetFeedback(std::string(PickLangText(language_,
        "Objeto colocado! Presiona R para rotar o elige otro.",
        "Object placed! Press R to rotate or pick another.")), true);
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
    SetFeedback(std::string(PickLangText(language_, "Objeto rotado (", "Object rotated (")) +
                    std::to_string(placement.rotationStep * 90) + "°)!", true);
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
    SetFeedback(std::string(deltaLayer > 0
                        ? PickLangText(language_, "Capa adelante (", "Layer forward (")
                        : PickLangText(language_, "Capa atrás (", "Layer backward (")) +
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

void SupportGame::ResetHomeConstruction() {
    // EN: Reset all 9x9 floor tiles to inherit the global floor and build default back walls
    // ES: Reinicia las 81 baldosas al piso global y construye las paredes traseras por defecto
    for (auto& tileCol : homeTileFloors_) {
        tileCol.fill(TileFloorKind::InheritGlobal);
    }
    for (auto& wallRow : homeWallsU_) {
        wallRow.fill(HomeWallSegment{WallSegmentKind::None, WallpaperStyleKind::CreamPlaster});
    }
    for (auto& wallRow : homeWallsV_) {
        wallRow.fill(HomeWallSegment{WallSegmentKind::None, WallpaperStyleKind::CreamPlaster});
    }
    for (int spanIdx = 0; spanIdx < kHomeGridTiles; ++spanIdx) {
        homeWallsU_[0][static_cast<std::size_t>(spanIdx)] =
            HomeWallSegment{WallSegmentKind::SolidWall, WallpaperStyleKind::CreamPlaster};
        homeWallsV_[0][static_cast<std::size_t>(spanIdx)] =
            HomeWallSegment{WallSegmentKind::SolidWall, WallpaperStyleKind::CreamPlaster};
    }
    hoveredBuildEdge_ = HomeWallEdgeTarget{};
    hoveredBuildTile_ = PointInt{0, 0};
}

void SupportGame::ToggleHomeBuildMode() {
    isHomeBuildMode_ = !isHomeBuildMode_;
    if (isHomeBuildMode_) {
        isHomeEditMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
        selectedEditObject_ = -1;
    }
    SetFeedback(std::string(isHomeBuildMode_
        ? PickLangText(language_,
                       "Modo Construcción activo: agrega paredes, ventanas, puertas, tapiz y baldosas!",
                       "Build Mode active: add walls, windows, doors, wallpaper, and floor tiles!")
        : PickLangText(language_, "Construcción guardada.", "Construction saved.")), true);
}

void SupportGame::SelectHomeBuildCategory(const HomeBuildCategory buildCategory) {
    homeBuildCategory_ = buildCategory;
}

void SupportGame::SelectHomeBuildTool(const int toolIndex) {
    if (homeBuildCategory_ == HomeBuildCategory::Structure) {
        const auto catalog = GetWallBuildCatalog();
        if (toolIndex >= 0 && static_cast<std::size_t>(toolIndex) < catalog.size()) {
            selectedWallTool_ = catalog[static_cast<std::size_t>(toolIndex)].wallKind;
        }
    } else if (homeBuildCategory_ == HomeBuildCategory::Wallpaper) {
        const auto catalog = GetWallpaperCatalog();
        if (toolIndex >= 0 && static_cast<std::size_t>(toolIndex) < catalog.size()) {
            selectedWallpaper_ = catalog[static_cast<std::size_t>(toolIndex)].wallpaperKind;
        }
    } else {
        const auto catalog = GetTileFloorCatalog();
        if (toolIndex >= 0 && static_cast<std::size_t>(toolIndex) < catalog.size()) {
            selectedTileFloor_ = catalog[static_cast<std::size_t>(toolIndex)].tileKind;
        }
    }
}

void SupportGame::UpdateHomeBuildCursor(const int roomOffsetX, const int roomOffsetY) {
    if (!isHomeBuildMode_) {
        return;
    }
    hoveredBuildTile_ = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY);

    // EN: Find the nearest isometric wall edge; if painting wallpaper, only target existing walls
    // ES: Busca el borde de pared isométrico más cercano; si pinta tapiz, solo apunta a paredes existentes
    const bool requireExistingWall = (homeBuildCategory_ == HomeBuildCategory::Wallpaper);
    int bestDistSq = 32 * 32;
    HomeWallEdgeTarget bestEdge{};

    auto evaluateEdge = [&](const bool isVerticalV, const int edgeIdx, const int spanIdx,
                            const HomeWallSegment& seg) {
        if (requireExistingWall && seg.kind == WallSegmentKind::None) {
            return;
        }
        const double midU = isVerticalV ? static_cast<double>(edgeIdx) : (static_cast<double>(spanIdx) + 0.5);
        const double midV = isVerticalV ? (static_cast<double>(spanIdx) + 0.5) : static_cast<double>(edgeIdx);
        const PointInt basePt = IsoGridEdgeToRoomOffset(midU, midV);
        const int targetHeight = (seg.kind == WallSegmentKind::None)
            ? 0
            : (seg.kind == WallSegmentKind::HalfWall ? kHomeHalfWallHeightPx / 2 : kHomeWallHeightPx / 2);
        const int deltaX = roomOffsetX - basePt.posX;
        const int deltaY = roomOffsetY - (basePt.posY - targetHeight);
        const int distSq = deltaX * deltaX + deltaY * deltaY;
        if (distSq < bestDistSq) {
            bestDistSq = distSq;
            bestEdge = HomeWallEdgeTarget{isVerticalV, edgeIdx, spanIdx, true};
        }
    };

    for (int edgeIdx = 0; edgeIdx < kHomeWallEdgeLines; ++edgeIdx) {
        for (int spanIdx = 0; spanIdx < kHomeGridTiles; ++spanIdx) {
            evaluateEdge(false, edgeIdx, spanIdx,
                         homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)]);
            evaluateEdge(true, edgeIdx, spanIdx,
                         homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)]);
        }
    }
    hoveredBuildEdge_ = bestEdge;
}

void SupportGame::ApplyHomeBuildAt(const int roomOffsetX, const int roomOffsetY) {
    if (!isHomeBuildMode_) {
        return;
    }
    UpdateHomeBuildCursor(roomOffsetX, roomOffsetY);

    if (homeBuildCategory_ == HomeBuildCategory::FloorTiles) {
        const int tileU = std::clamp(hoveredBuildTile_.posX, 0, kHomeGridTiles - 1);
        const int tileV = std::clamp(hoveredBuildTile_.posY, 0, kHomeGridTiles - 1);
        TileFloorKind& cellRef = homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
        if (cellRef == selectedTileFloor_) {
            return;
        }
        int tilePrice = 0;
        std::string_view tileTitle = "Baldosa";
        for (const auto& entry : GetTileFloorCatalog()) {
            if (entry.tileKind == selectedTileFloor_) {
                tilePrice = entry.priceDollars;
                tileTitle = PickLangText(language_, entry.titleEs, entry.titleEn);
                break;
            }
        }
        if (playerMoney_ < tilePrice) {
            SetFeedback(std::string(PickLangText(language_, "Necesitas $", "Need $")) +
                            std::to_string(tilePrice) + " (" + std::string(tileTitle) + ").",
                        false);
            return;
        }
        playerMoney_ -= tilePrice;
        cellRef = selectedTileFloor_;
        SetFeedback(std::string(tileTitle) +
                        std::string(PickLangText(language_, " colocada!", " placed!")),
                    true);
        return;
    }

    if (!hoveredBuildEdge_.isValid) {
        SetFeedback(std::string(PickLangText(language_,
                                             "Haz clic sobre un borde de cuadrícula o pared.",
                                             "Click on a grid edge or wall.")),
                    false);
        return;
    }

    auto& wallGrid = hoveredBuildEdge_.isVerticalV ? homeWallsV_ : homeWallsU_;
    HomeWallSegment& segRef = wallGrid[static_cast<std::size_t>(hoveredBuildEdge_.edgeIndex)]
                                      [static_cast<std::size_t>(hoveredBuildEdge_.spanIndex)];

    if (homeBuildCategory_ == HomeBuildCategory::Structure) {
        if (segRef.kind == selectedWallTool_) {
            return;
        }
        int buildPrice = 0;
        std::string_view buildTitle = "Pared";
        for (const auto& entry : GetWallBuildCatalog()) {
            if (entry.wallKind == selectedWallTool_) {
                buildPrice = entry.priceDollars;
                buildTitle = PickLangText(language_, entry.titleEs, entry.titleEn);
                break;
            }
        }
        if (playerMoney_ < buildPrice) {
            SetFeedback(std::string(PickLangText(language_, "Necesitas $", "Need $")) +
                            std::to_string(buildPrice) + " (" + std::string(buildTitle) + ").",
                        false);
            return;
        }
        playerMoney_ -= buildPrice;
        segRef.kind = selectedWallTool_;
        if (segRef.kind != WallSegmentKind::None) {
            segRef.wallpaper = selectedWallpaper_;
        }
        SetFeedback(std::string(buildTitle) +
                        std::string(PickLangText(language_, " aplicada!", " applied!")),
                    true);
        return;
    }

    // EN: Wallpaper application on an existing wall segment
    // ES: Aplicación de papel tapiz sobre un segmento de pared existente
    if (segRef.kind == WallSegmentKind::None) {
        SetFeedback(std::string(PickLangText(language_,
                                             "Primero construye una pared aquí.",
                                             "Build a wall here first.")),
                    false);
        return;
    }
    if (segRef.wallpaper == selectedWallpaper_) {
        return;
    }
    int paperPrice = 0;
    std::string_view paperTitle = "Tapiz";
    for (const auto& entry : GetWallpaperCatalog()) {
        if (entry.wallpaperKind == selectedWallpaper_) {
            paperPrice = entry.priceDollars;
            paperTitle = PickLangText(language_, entry.titleEs, entry.titleEn);
            break;
        }
    }
    if (playerMoney_ < paperPrice) {
        SetFeedback(std::string(PickLangText(language_, "Necesitas $", "Need $")) +
                        std::to_string(paperPrice) + " (" + std::string(paperTitle) + ").",
                    false);
        return;
    }
    playerMoney_ -= paperPrice;
    segRef.wallpaper = selectedWallpaper_;
    SetFeedback(std::string(paperTitle) +
                    std::string(PickLangText(language_, " aplicado!", " applied!")),
                true);
}

void SupportGame::ApplyHomeBuildFillAll() {
    if (!isHomeBuildMode_) {
        return;
    }
    if (homeBuildCategory_ == HomeBuildCategory::FloorTiles) {
        int unitPrice = 0;
        for (const auto& entry : GetTileFloorCatalog()) {
            if (entry.tileKind == selectedTileFloor_) {
                unitPrice = entry.priceDollars;
                break;
            }
        }
        int changedCount = 0;
        for (int tileU = 0; tileU < kHomeGridTiles; ++tileU) {
            for (int tileV = 0; tileV < kHomeGridTiles; ++tileV) {
                if (homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] != selectedTileFloor_) {
                    ++changedCount;
                }
            }
        }
        if (changedCount == 0) {
            return;
        }
        // EN: Bulk discount: 50% off when tiling the entire floor at once
        // ES: Descuento por volumen: 50% al cubrir todo el piso de una vez
        const int totalCost = std::max(unitPrice > 0 ? 1 : 0, (changedCount * unitPrice) / 2);
        if (playerMoney_ < totalCost) {
            SetFeedback(std::string(PickLangText(language_, "Necesitas $", "Need $")) +
                            std::to_string(totalCost) +
                            std::string(PickLangText(language_, " para todo el piso.", " for full floor.")),
                        false);
            return;
        }
        playerMoney_ -= totalCost;
        for (auto& tileCol : homeTileFloors_) {
            tileCol.fill(selectedTileFloor_);
        }
        SetFeedback(std::string(PickLangText(language_, "Piso completo renovado!", "Full floor tiled!")), true);
        return;
    }

    if (homeBuildCategory_ == HomeBuildCategory::Wallpaper) {
        int unitPrice = 0;
        for (const auto& entry : GetWallpaperCatalog()) {
            if (entry.wallpaperKind == selectedWallpaper_) {
                unitPrice = entry.priceDollars;
                break;
            }
        }
        int changedCount = 0;
        for (int edgeIdx = 0; edgeIdx < kHomeWallEdgeLines; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < kHomeGridTiles; ++spanIdx) {
                const auto& wallU = homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                const auto& wallV = homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                if (wallU.kind != WallSegmentKind::None && wallU.wallpaper != selectedWallpaper_) {
                    ++changedCount;
                }
                if (wallV.kind != WallSegmentKind::None && wallV.wallpaper != selectedWallpaper_) {
                    ++changedCount;
                }
            }
        }
        if (changedCount == 0) {
            return;
        }
        const int totalCost = std::max(unitPrice > 0 ? 1 : 0, (changedCount * unitPrice) / 2);
        if (playerMoney_ < totalCost) {
            SetFeedback(std::string(PickLangText(language_, "Necesitas $", "Need $")) +
                            std::to_string(totalCost) +
                            std::string(PickLangText(language_, " para empapelar todo.", " to wallpaper all.")),
                        false);
            return;
        }
        playerMoney_ -= totalCost;
        for (int edgeIdx = 0; edgeIdx < kHomeWallEdgeLines; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < kHomeGridTiles; ++spanIdx) {
                auto& wallU = homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                auto& wallV = homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                if (wallU.kind != WallSegmentKind::None) {
                    wallU.wallpaper = selectedWallpaper_;
                }
                if (wallV.kind != WallSegmentKind::None) {
                    wallV.wallpaper = selectedWallpaper_;
                }
            }
        }
        SetFeedback(std::string(PickLangText(language_, "Papel tapiz aplicado a todas las paredes!", "Wallpaper applied to all walls!")), true);
    }
}

TileFloorKind SupportGame::GetHomeTileFloor(const int tileU, const int tileV) const noexcept {
    if (tileU < 0 || tileU >= kHomeGridTiles || tileV < 0 || tileV >= kHomeGridTiles) {
        return TileFloorKind::InheritGlobal;
    }
    return homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
}

HomeWallSegment SupportGame::GetHomeWallU(const int edgeV, const int tileU) const noexcept {
    if (edgeV < 0 || edgeV >= kHomeWallEdgeLines || tileU < 0 || tileU >= kHomeGridTiles) {
        return HomeWallSegment{};
    }
    return homeWallsU_[static_cast<std::size_t>(edgeV)][static_cast<std::size_t>(tileU)];
}

HomeWallSegment SupportGame::GetHomeWallV(const int edgeU, const int tileV) const noexcept {
    if (edgeU < 0 || edgeU >= kHomeWallEdgeLines || tileV < 0 || tileV >= kHomeGridTiles) {
        return HomeWallSegment{};
    }
    return homeWallsV_[static_cast<std::size_t>(edgeU)][static_cast<std::size_t>(tileV)];
}

void SupportGame::StartStoryDialogue(const DialogueSceneKind sceneKind) {
    const TeamLeaderProfile& tlProfile = GetAssignedTeamLeader();
    const std::string_view verticalName = GetVerticalTitle(activeVertical_);
    std::vector<DialogueNode> nodes = DialogueEngine::BuildStoryScene(
        sceneKind,
        activeAgentName_,
        tlProfile.fullName,
        verticalName,
        tlProfile.spanishSpecialty,
        tlProfile.englishSpecialty,
        currentDayIndex_,
        currentWeekIndex_,
        playerMoney_);
    if (nodes.empty()) {
        return;
    }
    if (screenState_ != GameScreenState::VisualDialogue) {
        dialogueReturnState_ = screenState_;
    }
    dialogueEngine_.StartScene(std::move(nodes));
    screenState_ = GameScreenState::VisualDialogue;
}

void SupportGame::AdvanceOrSkipDialogue() {
    if (screenState_ != GameScreenState::VisualDialogue) {
        return;
    }
    if (!dialogueEngine_.AdvanceOrSkipLine(language_)) {
        screenState_ = dialogueReturnState_;
    }
}

void SupportGame::SkipEntireDialogue() {
    if (screenState_ != GameScreenState::VisualDialogue) {
        return;
    }
    dialogueEngine_.SkipAll();
    screenState_ = dialogueReturnState_;
}

void SupportGame::SelectDialogueChoice(const int choiceIndex) {
    if (screenState_ != GameScreenState::VisualDialogue) {
        return;
    }
    int moneyBonus = 0;
    const bool stillActive = dialogueEngine_.SelectChoice(choiceIndex, language_, moneyBonus);
    if (moneyBonus > 0) {
        playerMoney_ += moneyBonus;
        SetFeedback("+$" + std::to_string(moneyBonus) + "!", true);
    }
    if (!stillActive) {
        screenState_ = dialogueReturnState_;
    }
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

void SupportGame::StartQuickMatch() {
    // EN: Enter the support desk directly in endless mode, skipping character & LoG clock-in
    // ES: Entra directo al programa de soporte en modo infinito, omitiendo personaje y marcaje LoG
    ResetSessionEphemeralState(true);
    activeSaveSlot_ = -1;
    isEndlessMode_ = true;
    isStoryModeActive_ = false;
    activeVertical_ = ServiceVertical::DeliveryCare;
    activeAgentName_ = std::string(PickLangText(language_, "Agente", "Agent"));
    activeMaxConcurrentTickets_ = 6;
    activeTicketSlaSeconds_ = kTicketSlaDurationSeconds;
    dynamicDemandEnabled_ = true;
    currentDayIndex_ = 1;
    currentWeekIndex_ = 0;
    activeWorkDays_ = 99;
    weeklyScore_ = 0;
    weeklyKpi_ = KpiMetrics{};
    archivedTickets_.clear();
    nextTicketId_ = 1;
    pendingWorkShift_ = false;
    isClockedInToday_ = true;
    hasActiveSession_ = false;
    AssignTeamLeaderForVertical(activeVertical_);
    SendTeamLeaderOnboardingEmail();
    AdvanceToNextDay();
    shiftRemainingSeconds_ = 0.0F;
    isSupportOnline_ = false;
    spawnCountdownSeconds_ = 0.8F;
    screenState_ = GameScreenState::PlayingShift;
    SetFeedback(std::string(PickLangText(language_, "Partida Rápida (Modo Infinito) - Fuera de línea",
                                         "Quick Match (Endless Mode) - Offline")), true);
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
    if (isEndlessMode_) {
        isEndlessMode_ = false;
        isSupportOnline_ = false;
        screenState_ = GameScreenState::TitleScreen;
        feedbackBanner_.clear();
        return;
    }
    isSupportOnline_ = false;
    homeReturnState_ = GameScreenState::TitleScreen;
    screenState_ = GameScreenState::PcDesktop;
    SetFeedback(std::string(isClockedInToday_
        ? PickLangText(language_, "Sesión cerrada. Sigues MARCADO en LoG (marca salida al terminar).",
                       "Session closed. You are still CLOCKED IN on LoG.")
        : PickLangText(language_, "Sesión de soporte cerrada. Regresaste al escritorio del PC.",
                       "Support session closed. Returned to PC Desktop.")), true);
}

void SupportGame::OpenPcDesktop() {
    screenState_ = GameScreenState::PcDesktop;
    powerOffPromptOpen_ = false;
    feedbackBanner_.clear();
}

void SupportGame::PowerOffPcToHome() {
    powerOffPromptOpen_ = false;
    if (screenState_ == GameScreenState::PcDesktop) {
        screenState_ = GameScreenState::PlayerHome;
        SetFeedback(std::string(isClockedInToday_
            ? PickLangText(language_, "PC apagada (recuerda que sigues MARCADO en LoG!).",
                           "PC powered off (remember you are still CLOCKED IN on LoG!).")
            : PickLangText(language_, "PC apagada. Volviste a tu habitación.",
                           "PC powered off. Returned to your room.")), true);
    }
}

void SupportGame::RequestPowerOffPrompt() {
    if (screenState_ == GameScreenState::PcDesktop) {
        desktopMenuOpen_ = false;
        powerOffPromptOpen_ = true;
    }
}

void SupportGame::ConfirmPowerOffPc() {
    powerOffPromptOpen_ = false;
    PowerOffPcToHome();
}

void SupportGame::CancelPowerOffPrompt() {
    powerOffPromptOpen_ = false;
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
        isSupportOnline_ = false;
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
        homeInteractionNote_ = std::string(PickLangText(language_,
            "Te sientas en tu silla ergonómica de oficina.",
            "You sit in your ergonomic office chair."));
        SetFeedback(homeInteractionNote_, true);
        return;
    }
    if (objectKind == kHomePlacementCharacter) {
        homeInteractionNote_ = std::string(PickLangText(language_, "¡Hola! Soy ", "Hi! I'm ")) +
                               activeAgentName_ +
                               std::string(PickLangText(language_, ", listo para el turno.", ", ready for the shift."));
        SetFeedback(homeInteractionNote_, true);
        return;
    }
    switch (static_cast<HomeItemKind>(objectKind)) {
        case HomeItemKind::WovenRug:
            homeInteractionNote_ = std::string(PickLangText(language_,
                "La alfombra tejida mantiene tu habitación cálida y acogedora.",
                "The woven rug keeps your room warm and cozy."));
            break;
        case HomeItemKind::NightWindow:
            homeInteractionNote_ = std::string(PickLangText(language_,
                "Miras por la ventana: las estrellas brillan sobre la ciudad.",
                "You look out the window: stars shine over the city."));
            break;
        case HomeItemKind::Bookshelf:
            homeInteractionNote_ = std::string(PickLangText(language_,
                "Enciendes la lámpara y repasas el manual de soporte.",
                "You switch on the lamp and review the support handbook."));
            break;
        case HomeItemKind::CozyBed:
            homeInteractionNote_ = std::string(PickLangText(language_,
                "Descansas un momento en tu cama. ¡Listo para el próximo turno!",
                "You rest a bit on your bed. Ready for the next shift!"));
            break;
        case HomeItemKind::PottedPlant:
            homeInteractionNote_ = std::string(PickLangText(language_,
                "Riegas tu Monstera. ¡Sus hojas verdes se ven radiantes!",
                "You water your Monstera. Its green leaves look vibrant!"));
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
        SetFeedback(std::string(PickLangText(language_, "Dinero insuficiente ($", "Insufficient funds ($")) +
                        std::to_string(catalogEntry.priceDollars) + ")", false);
        return false;
    }
    playerMoney_ -= catalogEntry.priceDollars;
    ownedHomeItems_[itemIndex] = true;
    SetFeedback(std::string(PickLangText(language_, "Comprado: ", "Purchased: ")) +
                    std::string(PickLangText(language_, catalogEntry.itemTitle, catalogEntry.itemTitleEn)) + "!",
                true);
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
            SetFeedback(std::string(PickLangText(language_, "Dinero insuficiente ($", "Insufficient funds ($")) +
                            std::to_string(entry.priceDollars) + ")", false);
            return false;
        }
        playerMoney_ -= entry.priceDollars;
        ownedFloors_[floorIndex] = true;
        equippedFloor_ = floorStyle;
        SetFeedback(std::string(PickLangText(language_, "Piso comprado y equipado: ", "Floor bought and equipped: ")) +
                        std::string(PickLangText(language_, entry.floorTitle, entry.floorTitleEn)),
                    true);
        return true;
    }

    equippedFloor_ = floorStyle;
    SetFeedback(std::string(PickLangText(language_, "Piso equipado: ", "Floor equipped: ")) +
                    std::string(PickLangText(language_, entry.floorTitle, entry.floorTitleEn)),
                true);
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
    ResetSessionEphemeralState(true);
    activeSaveSlot_ = -1;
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
    ResetHomeConstruction();

    activeVertical_ = startingVertical;
    isStoryModeActive_ = true;
    activeWorkDays_ = kWorkDaysPerWeek;
    activeMaxConcurrentTickets_ = kMaxConcurrentTickets;
    activeShiftDurationSeconds_ = kShiftDurationSeconds;
    activeTicketSlaSeconds_ = kTicketSlaDurationSeconds;
    dynamicDemandEnabled_ = true;
    currentDayIndex_ = 1;
    currentWeekIndex_ = 0;
    weeklyScore_ = 0;
    weeklyKpi_ = KpiMetrics{};
    archivedTickets_.clear();
    nextTicketId_ = 1;
    pendingWorkShift_ = true;
    isClockedInToday_ = false;
    hasActiveSession_ = true;
    AssignTeamLeaderForVertical(activeVertical_);
    SendTeamLeaderOnboardingEmail();
    homeReturnState_ = GameScreenState::TitleScreen;
    screenState_ = GameScreenState::PlayerHome;
    SetFeedback(std::string(PickLangText(language_, "Clic en tu PC/Laptop para marcar entrada en LoG!",
                                         "Click your PC/Laptop to clock in on LoG!")), true);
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
    ResetSessionEphemeralState(true);
    activeSaveSlot_ = -1;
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
    ResetHomeConstruction();

    isStoryModeActive_ = false;
    isEndlessMode_ = false;
    activeWorkDays_ = freeSettings_.workDays;
    activeMaxConcurrentTickets_ = freeSettings_.maxConcurrentChats;
    activeShiftDurationSeconds_ = static_cast<float>(freeSettings_.shiftMinutes) * 60.0F;
    activeTicketSlaSeconds_ = static_cast<float>(freeSettings_.ticketSlaMinutes) * 60.0F;
    dynamicDemandEnabled_ = (freeSettings_.demandMode == 4);
    currentDayIndex_ = 1;
    currentWeekIndex_ = 0;
    weeklyScore_ = 0;
    weeklyKpi_ = KpiMetrics{};
    archivedTickets_.clear();
    nextTicketId_ = 1;
    pendingWorkShift_ = true;
    isClockedInToday_ = false;
    hasActiveSession_ = true;
    AssignTeamLeaderForVertical(activeVertical_);
    SendTeamLeaderOnboardingEmail();
    homeReturnState_ = GameScreenState::TitleScreen;
    screenState_ = GameScreenState::PlayerHome;
    SetFeedback(std::string(PickLangText(language_, "Clic en tu PC/Laptop para marcar entrada en LoG!",
                                         "Click your PC/Laptop to clock in on LoG!")), true);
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
    } else if (openDesktopApp_ == DesktopAppKind::Terminal) {
        if (typedChar >= 32 && typedChar <= 126 && terminalInput_.size() < 40) {
            terminalInput_.push_back(typedChar);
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
    } else if (openDesktopApp_ == DesktopAppKind::Terminal && !terminalInput_.empty()) {
        terminalInput_.pop_back();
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
    } else if (openDesktopApp_ == DesktopAppKind::Terminal) {
        const std::string rawEntry = terminalInput_;
        terminalInput_.clear();
        bool clearOutput = false;
        const std::string outputLine = ExecuteCheatOrTerminalCommand(rawEntry, clearOutput);
        if (clearOutput) {
            terminalHistory_.clear();
        } else {
            if (!rawEntry.empty()) {
                terminalHistory_.push_back("zita@pc:~$ " + rawEntry);
            }
            if (!outputLine.empty()) {
                terminalHistory_.push_back(outputLine);
            }
            while (terminalHistory_.size() > 10) {
                terminalHistory_.erase(terminalHistory_.begin());
            }
        }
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
    snapshot.currentWeekIndex = currentWeekIndex_;
    snapshot.inGameMinutesOfDay = inGameMinutesOfDay_;
    snapshot.weeklyScore = weeklyScore_;
    snapshot.playerMoney = playerMoney_;
    snapshot.equippedFloor = equippedFloor_;
    snapshot.ownedHomeItems = ownedHomeItems_;
    snapshot.ownedFloors = ownedFloors_;
    snapshot.homePlacements = homePlacements_;
    snapshot.homeTileFloors = homeTileFloors_;
    snapshot.homeWallsU = homeWallsU_;
    snapshot.homeWallsV = homeWallsV_;
    snapshot.hasCustomConstruction = true;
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
    ResetSessionEphemeralState(true);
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
    currentWeekIndex_ = std::max(0, snapshot.currentWeekIndex);
    inGameMinutesOfDay_ = std::clamp(snapshot.inGameMinutesOfDay, 0.0F, kInGameMinutesPerDay - 0.01F);
    weeklyScore_ = snapshot.weeklyScore;
    playerMoney_ = snapshot.playerMoney;
    equippedFloor_ = snapshot.equippedFloor;
    ownedHomeItems_ = snapshot.ownedHomeItems;
    ownedFloors_ = snapshot.ownedFloors;
    ownedFloors_[0] = true;
    homePlacements_ = snapshot.homePlacements;
    if (snapshot.hasCustomConstruction) {
        homeTileFloors_ = snapshot.homeTileFloors;
        homeWallsU_ = snapshot.homeWallsU;
        homeWallsV_ = snapshot.homeWallsV;
    } else {
        ResetHomeConstruction();
    }
    isHomeEditMode_ = false;
    isHomeBuildMode_ = false;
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
    homeReturnState_ = GameScreenState::TitleScreen;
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
    ResetHomeConstruction();
    ResetSessionEphemeralState(true);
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

void SupportGame::ToggleCheatConsole() {
    cheatConsoleOpen_ = !cheatConsoleOpen_;
    if (cheatConsoleOpen_ && cheatConsoleStatus_.empty()) {
        cheatConsoleStatus_ = std::string(PickLangText(
            language_,
            "Comandos: AMBITION, realmode, clear",
            "Commands: AMBITION, realmode, clear"));
    }
}

void SupportGame::AppendCheatConsoleChar(const char character) {
    if (!cheatConsoleOpen_ || character < 32 || character > 126 || cheatConsoleInput_.size() >= 48) {
        return;
    }
    cheatConsoleInput_.push_back(character);
}

void SupportGame::BackspaceCheatConsoleChar() {
    if (cheatConsoleOpen_ && !cheatConsoleInput_.empty()) {
        cheatConsoleInput_.pop_back();
    }
}

std::string SupportGame::ExecuteCheatOrTerminalCommand(const std::string_view rawCommand, bool& clearOutput) {
    clearOutput = false;
    std::string normalizedCmd;
    normalizedCmd.reserve(rawCommand.size());
    for (const char chItem : rawCommand) {
        if (chItem != ' ' && chItem != '\t') {
            normalizedCmd.push_back(static_cast<char>(
                std::tolower(static_cast<unsigned char>(chItem))));
        }
    }
    if (normalizedCmd.empty()) {
        return {};
    }
    if (normalizedCmd == "ambition") {
        // EN: Grant $1000 wallet cheat bonus
        // ES: Otorga $1000 a la billetera mediante el truco AMBITION
        playerMoney_ += 1000;
        const std::string bonusMsg = std::string(PickLangText(
            language_,
            "Truco AMBITION: +$1000 en tu billetera!",
            "Cheat AMBITION: +$1000 added to wallet!"));
        SetFeedback(bonusMsg, true);
        return bonusMsg;
    }
    if (normalizedCmd == "realmode") {
        realModeEnabled_ = !realModeEnabled_;
        const std::string modeMsg = realModeEnabled_
            ? std::string(PickLangText(
                  language_,
                  "REALMODE ON: IA responde directo sin filtros",
                  "REALMODE ON: AI replies directly without filters"))
            : std::string(PickLangText(
                  language_,
                  "REALMODE OFF: filtros normales activos",
                  "REALMODE OFF: normal filters active"));
        SetFeedback(modeMsg, true);
        return modeMsg;
    }
    if (normalizedCmd == "help") {
        return std::string(PickLangText(
            language_,
            "Trucos: AMBITION (+$1000), realmode, clear",
            "Cheats: AMBITION (+$1000), realmode, clear"));
    }
    if (normalizedCmd == "clear") {
        clearOutput = true;
        return {};
    }
    return std::string(PickLangText(
        language_,
        "Comando desconocido: ",
        "Unknown command: ")) + normalizedCmd;
}

void SupportGame::SubmitCheatCommand() {
    if (!cheatConsoleOpen_) {
        return;
    }
    const std::string rawCmd = cheatConsoleInput_;
    cheatConsoleInput_.clear();
    bool clearOutput = false;
    const std::string outputText = ExecuteCheatOrTerminalCommand(rawCmd, clearOutput);
    if (clearOutput) {
        cheatConsoleStatus_.clear();
    } else if (!outputText.empty()) {
        cheatConsoleStatus_ = outputText;
    }
}

RectInt SupportGame::GetInspectorMapRect() const noexcept {
    // EN: Matches InspectorTab::MapDispatch viewport in GameRenderer.cpp (inspX = 416, bodyY = 107)
    // ES: Coincide con el viewport de InspectorTab::MapDispatch en GameRenderer.cpp
    constexpr int kInspectorX = kCanvasWidth - kInspectorPanelWidth;
    constexpr int kMapBodyY = 107;
    return RectInt{kInspectorX + 8, kMapBodyY, kInspectorPanelWidth - 16, 136};
}

bool SupportGame::IsInspectorMapVisible() const noexcept {
    return screenState_ == GameScreenState::PlayingShift &&
           activeInspectorTab_ == InspectorTab::MapDispatch &&
           !activeTickets_.empty();
}

void SupportGame::HandleMapMouseMove(const PointInt canvasPos, const bool isLeftButtonHeld) {
    if (!IsInspectorMapVisible()) {
        isMapDragging_ = false;
        mapDragDistance_ = 0;
        mapEngine_.SetHoveredTile(PointInt{-1, -1});
        return;
    }

    const float posX = static_cast<float>(canvasPos.posX);
    const float posY = static_cast<float>(canvasPos.posY);
    if (isLeftButtonHeld && mapCamera_.IsScreenPointInside(posX, posY)) {
        if (isMapDragging_) {
            const int dx = canvasPos.posX - lastMapDragPos_.posX;
            const int dy = canvasPos.posY - lastMapDragPos_.posY;
            mapDragDistance_ += std::abs(dx) + std::abs(dy);
            mapCamera_.PanByScreenDelta(static_cast<float>(dx), static_cast<float>(dy));
        } else {
            mapDragDistance_ = 0;
        }
        isMapDragging_ = true;
        lastMapDragPos_ = canvasPos;
    } else {
        isMapDragging_ = false;
        mapDragDistance_ = 0;
    }

    if (mapCamera_.IsScreenPointInside(posX, posY)) {
        const PointInt tilePos = mapCamera_.ScreenToTile(
            posX, posY, MapEngine::kMapGridWidth, MapEngine::kMapGridHeight);
        mapEngine_.SetHoveredTile(tilePos);
    } else {
        mapEngine_.SetHoveredTile(PointInt{-1, -1});
    }
}

bool SupportGame::HandleMapMouseClick(const PointInt canvasPos) {
    if (!IsInspectorMapVisible() || mapDragDistance_ > 4) {
        return false;
    }
    const float posX = static_cast<float>(canvasPos.posX);
    const float posY = static_cast<float>(canvasPos.posY);
    if (!mapCamera_.IsScreenPointInside(posX, posY)) {
        return false;
    }
    const PointInt clickedTile = mapCamera_.ScreenToTile(
        posX, posY, MapEngine::kMapGridWidth, MapEngine::kMapGridHeight);
    if (clickedTile.posX < 0 || clickedTile.posY < 0) {
        return false;
    }

    SupportTicket& ticket = activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)];
    ticket.targetGridX = std::clamp((clickedTile.posX * 100) / MapEngine::kMapGridWidth, 0, 99);
    ticket.targetGridY = std::clamp((clickedTile.posY * 100) / MapEngine::kMapGridHeight, 0, 99);
    const PointInt unitTile{
        std::clamp((ticket.unitGridX * MapEngine::kMapGridWidth) / 100, 0, MapEngine::kMapGridWidth - 1),
        std::clamp((ticket.unitGridY * MapEngine::kMapGridHeight) / 100, 0, MapEngine::kMapGridHeight - 1)};
    const MapRouteResult primaryRoute = mapEngine_.ComputeRoute(unitTile, clickedTile, false);
    const MapRouteResult altRoute = mapEngine_.ComputeRoute(unitTile, clickedTile, true);
    mapEngine_.SetRouteDisplayState(
        unitTile, clickedTile, primaryRoute, altRoute, mapShowRoutes_, mapCompareRoutes_);

    SetFeedback(std::string(PickLangText(language_, "Pin GPS marcado en (", "GPS pin marked at (")) +
                std::to_string(clickedTile.posX) + "," + std::to_string(clickedTile.posY) + ")",
                true);
    return true;
}

bool SupportGame::HandleMapMouseWheel(const PointInt canvasPos, const int wheelDelta) {
    if (!IsInspectorMapVisible()) {
        return false;
    }
    const float posX = static_cast<float>(canvasPos.posX);
    const float posY = static_cast<float>(canvasPos.posY);
    if (!mapCamera_.IsScreenPointInside(posX, posY)) {
        return false;
    }
    const float zoomFactor = (wheelDelta < 0) ? 1.25F : 0.80F;
    mapCamera_.ZoomAtScreenPoint(zoomFactor, posX, posY);
    mapEngine_.SetHoveredTile(mapCamera_.ScreenToTile(
        posX, posY, MapEngine::kMapGridWidth, MapEngine::kMapGridHeight));
    return true;
}

void SupportGame::ZoomMapIn() {
    const RectInt vp = mapCamera_.GetViewportRect();
    mapCamera_.ZoomAtScreenPoint(
        1.35F,
        static_cast<float>(vp.posX) + static_cast<float>(vp.width) * 0.5F,
        static_cast<float>(vp.posY) + static_cast<float>(vp.height) * 0.5F);
}

void SupportGame::ZoomMapOut() {
    const RectInt vp = mapCamera_.GetViewportRect();
    mapCamera_.ZoomAtScreenPoint(
        0.74F,
        static_cast<float>(vp.posX) + static_cast<float>(vp.width) * 0.5F,
        static_cast<float>(vp.posY) + static_cast<float>(vp.height) * 0.5F);
}

void SupportGame::ToggleMapDebugOverlay() {
    mapEngine_.ToggleDebugOverlay();
    SetFeedback(std::string(PickLangText(
        language_,
        mapEngine_.IsDebugOverlayEnabled() ? "Mapa Debug 256x256: ON" : "Mapa Debug 256x256: OFF",
        mapEngine_.IsDebugOverlayEnabled() ? "Map Debug 256x256: ON" : "Map Debug 256x256: OFF")),
        true);
}

void SupportGame::CycleMapPalette() {
    const int nextIndex = (static_cast<int>(activeMapPalette_) + 1) % 3;
    activeMapPalette_ = static_cast<MapPaletteKind>(nextIndex);
    SetFeedback(std::string(PickLangText(language_, "Paleta Mapa: ", "Map Palette: ")) +
                std::string(GetMapPaletteLabel(activeMapPalette_, language_)),
                true);
}

void SupportGame::CycleMapRouteMode() {
    if (!mapShowRoutes_) {
        mapShowRoutes_ = true;
        mapCompareRoutes_ = false;
    } else if (!mapCompareRoutes_) {
        mapCompareRoutes_ = true;
    } else {
        mapShowRoutes_ = false;
        mapCompareRoutes_ = false;
    }
    RefreshTicketMapRoutes();
    const std::string_view label = !mapShowRoutes_
        ? PickLangText(language_, "Rutas: Ocultas", "Routes: Hidden")
        : (mapCompareRoutes_
            ? PickLangText(language_, "Rutas: Comparar A vs B", "Routes: Compare A vs B")
            : PickLangText(language_, "Rutas: Ruta A", "Routes: Route A"));
    SetFeedback(std::string(label), true);
}

void SupportGame::RefreshTicketMapRoutes() {
    if (activeTickets_.empty()) {
        return;
    }
    const SupportTicket& ticket = activeTickets_[static_cast<std::size_t>(selectedTicketIndex_)];
    const PointInt unitTile{
        std::clamp((ticket.unitGridX * MapEngine::kMapGridWidth) / 100, 0, MapEngine::kMapGridWidth - 1),
        std::clamp((ticket.unitGridY * MapEngine::kMapGridHeight) / 100, 0, MapEngine::kMapGridHeight - 1)};
    const PointInt targetTile{
        std::clamp((ticket.targetGridX * MapEngine::kMapGridWidth) / 100, 0, MapEngine::kMapGridWidth - 1),
        std::clamp((ticket.targetGridY * MapEngine::kMapGridHeight) / 100, 0, MapEngine::kMapGridHeight - 1)};
    const MapRouteResult primaryRoute = mapEngine_.ComputeRoute(unitTile, targetTile, false);
    const MapRouteResult altRoute = mapEngine_.ComputeRoute(unitTile, targetTile, true);
    mapEngine_.SetRouteDisplayState(
        unitTile, targetTile, primaryRoute, altRoute, mapShowRoutes_, mapCompareRoutes_);
}

void SupportGame::PushInboxEmail(const EmailCategory category,
                                 std::string senderName,
                                 std::string subjectLine,
                                 std::string bodyText,
                                 const int paymentAmount) {
    DesktopEmailMessage newEmail{};
    newEmail.emailId = nextEmailId_++;
    newEmail.category = category;
    newEmail.senderName = std::move(senderName);
    newEmail.subjectLine = std::move(subjectLine);
    newEmail.bodyText = std::move(bodyText);
    newEmail.dateLabel = "D" + std::to_string(currentDayIndex_);
    newEmail.paymentAmount = paymentAmount;
    newEmail.isRead = false;
    newEmail.paymentClaimed = false;
    inboxEmails_.insert(inboxEmails_.begin(), std::move(newEmail));
    selectedEmailIndex_ = 0;
}

void SupportGame::SelectEmailByIndex(const int emailIndex) {
    if (inboxEmails_.empty()) {
        selectedEmailIndex_ = 0;
        return;
    }
    selectedEmailIndex_ = std::clamp(emailIndex, 0, static_cast<int>(inboxEmails_.size()) - 1);
    inboxEmails_[static_cast<std::size_t>(selectedEmailIndex_)].isRead = true;
}

void SupportGame::ClaimSelectedEmailPayment() {
    if (inboxEmails_.empty()) {
        return;
    }
    DesktopEmailMessage& email = inboxEmails_[static_cast<std::size_t>(selectedEmailIndex_)];
    email.isRead = true;
    if (email.paymentAmount <= 0 || email.paymentClaimed) {
        return;
    }
    playerMoney_ += email.paymentAmount;
    email.paymentClaimed = true;
    phoneAudio_.PlayBubblePop();
    SetFeedback("+$" + std::to_string(email.paymentAmount) +
                std::string(PickLangText(language_, " cobrados por correo!", " claimed via email!")),
                true);
}

int SupportGame::GetUnreadEmailCount() const noexcept {
    int unreadCount = 0;
    for (const DesktopEmailMessage& email : inboxEmails_) {
        if (!email.isRead) {
            ++unreadCount;
        }
    }
    return unreadCount;
}

void SupportGame::AssignTeamLeaderForVertical(const ServiceVertical vertical) {
    const auto roster = GetTeamLeadersForVertical(vertical);
    if (roster.empty()) {
        assignedTeamLeaderIndex_ = 0;
        return;
    }
    std::uniform_int_distribution<int> leaderDist(0, static_cast<int>(roster.size()) - 1);
    assignedTeamLeaderIndex_ = leaderDist(demandRng_);
}

const TeamLeaderProfile& SupportGame::GetAssignedTeamLeader() const noexcept {
    const auto roster = GetTeamLeadersForVertical(activeVertical_);
    const std::size_t safeIdx = static_cast<std::size_t>(
        std::clamp(assignedTeamLeaderIndex_, 0, static_cast<int>(roster.size()) - 1));
    return roster[safeIdx];
}

std::string SupportGame::BuildTeamLeaderCoachingAdvice(
    const KpiMetrics& kpi,
    const int asatPct,
    const int resolvedCnt,
    const int failedCnt) const {
    const bool useEn = (language_ == GameLanguage::English);
    if (failedCnt > 0 && failedCnt >= resolvedCnt) {
        return useEn
            ? "Watch the contact's mood and flag Spam (15%) instead of applying wrong actions."
            : "Cuida el humor del contacto y marca el Spam (15%) en vez de aplicar acciones erroneas.";
    }
    if (asatPct < 80) {
        return useEn
            ? "ASAT is low: greet callers, use Empathy (5), and check their Condition in Profile."
            : "Tu ASAT esta bajo: saluda, usa Empatia (5) y revisa la Condicion en Perfil.";
    }
    if (kpi.GetAttSeconds() > 18.0F) {
        return useEn
            ? "ATT is high: answer quickly with keys 1-6 before impatience drains the SLA."
            : "Tu ATT es alto: responde rapido con teclas 1-6 antes de que baje su paciencia.";
    }
    if (kpi.GetAhtSeconds() > 55.0F) {
        return useEn
            ? "AHT is slow: use the Map routes and apply the right Inspector action sooner."
            : "Tu AHT esta lento: usa las rutas del Mapa y aplica la accion correcta antes.";
    }
    return useEn
        ? "Great weekly pace! Keep greeting callers and verifying GPS pins to stay at Grade A."
        : "Excelente ritmo semanal! Sigue saludando y verificando pines GPS para mantener Nota A.";
}

void SupportGame::SendTeamLeaderOnboardingEmail() {
    const TeamLeaderProfile& leader = GetAssignedTeamLeader();
    const bool useEn = (language_ == GameLanguage::English);
    const std::string tlSender = std::string("TL ") + std::string(leader.fullName);
    const std::string specialty = std::string(useEn ? leader.englishSpecialty : leader.spanishSpecialty);

    PushInboxEmail(
        EmailCategory::Company,
        tlSender,
        useEn
            ? ("Training & Welcome - " + std::string(GetVerticalTitle(activeVertical_)))
            : ("Entrenamiento Inicial - " + std::string(GetVerticalTitle(activeVertical_))),
        useEn
            ? ("Hi " + activeAgentName_ + "! I'm " + std::string(leader.fullName) +
               ", your Team Leader (focus: " + specialty + "). "
               "Remember: start Online when ready, greet callers, inspect their Condition/Mood, "
               "flag Spam, and check your weekly KPI reports here in Z-Mail!")
            : ("Hola " + activeAgentName_ + "! Soy " + std::string(leader.fullName) +
               ", tu Team Leader (enfoque: " + specialty + "). "
               "Recuerda: ponte En linea cuando estes listo, saluda, revisa Condicion y Humor en Perfil, "
               "marca el Spam y revisa tus reportes semanales aqui en Z-Mail!"));
}

void SupportGame::SendTeamLeaderWeeklyReportEmail() {
    const TeamLeaderProfile& leader = GetAssignedTeamLeader();
    const bool useEn = (language_ == GameLanguage::English);
    const std::string tlSender = std::string("TL ") + std::string(leader.fullName);
    const int weeklyAsat = weeklyKpi_.GetAsatPercent();
    const char weeklyGrade = ComputeWeeklyGrade();
    const std::string advice = BuildTeamLeaderCoachingAdvice(
        weeklyKpi_, weeklyAsat, weeklyKpi_.resolvedCount, weeklyKpi_.failedCount);

    auto formatSeconds = [](const float totalSec) -> std::string {
        const int clamped = std::max(0, static_cast<int>(totalSec));
        const int mins = clamped / 60;
        const int secs = clamped % 60;
        return std::to_string(mins) + ":" + (secs < 10 ? "0" : "") + std::to_string(secs);
    };

    PushInboxEmail(
        EmailCategory::Company,
        tlSender,
        useEn
            ? ("Weekly KPI Report (Grade " + std::string(1, weeklyGrade) + ")")
            : ("Reporte Semanal de Metricas (Nota " + std::string(1, weeklyGrade) + ")"),
        (useEn ? "Weekly Summary: " : "Resumen Semanal: ") +
        std::string("AHT ") + formatSeconds(weeklyKpi_.GetAhtSeconds()) +
        " | ATT " + formatSeconds(weeklyKpi_.GetAttSeconds()) +
        " | WUT " + formatSeconds(weeklyKpi_.GetWutSeconds()) +
        " | ASAT " + std::to_string(weeklyAsat) + "% | " +
        (useEn ? "Resolved: " : "Resueltos: ") + std::to_string(weeklyKpi_.resolvedCount) +
        (useEn ? " Failed: " : " Fallidos: ") + std::to_string(weeklyKpi_.failedCount) +
        ". " + (useEn ? "How to improve: " : "Como mejorar: ") + advice);
}

void SupportGame::SelectBrowserSite(const int siteIndex) {
    const auto sites = GetZbrowserSites();
    if (sites.empty()) {
        selectedBrowserSiteIndex_ = 0;
        return;
    }
    selectedBrowserSiteIndex_ = std::clamp(siteIndex, 0, static_cast<int>(sites.size()) - 1);
}

int SupportGame::GetInGameHour() const noexcept {
    const int totalMinutes = std::clamp(static_cast<int>(inGameMinutesOfDay_), 0, 1439);
    return totalMinutes / 60;
}

int SupportGame::GetInGameMinute() const noexcept {
    const int totalMinutes = std::clamp(static_cast<int>(inGameMinutesOfDay_), 0, 1439);
    return totalMinutes % 60;
}

std::string SupportGame::GetFormattedInGameTime() const {
    const int hourVal = GetInGameHour();
    const int minuteVal = GetInGameMinute();
    auto twoDigits = [](const int val) -> std::string {
        return (val < 10 ? "0" : "") + std::to_string(val);
    };
    return twoDigits(hourVal) + ":" + twoDigits(minuteVal);
}

std::string SupportGame::GetFormattedInGameDate() const {
    // EN: Advance calendar date from Monday 02/03/2026 based on current week and day
    // ES: Avanza la fecha del calendario desde el lunes 02/03/2026 según semana y día actual
    constexpr int kStartDay = 2;
    constexpr int kStartMonth = 3;
    constexpr int kStartYear = 2026;
    const int elapsedDays = std::max(0, (currentWeekIndex_ - 1) * 7 + (currentDayIndex_ - 1));

    int dayVal = kStartDay + elapsedDays;
    int monthVal = kStartMonth;
    int yearVal = kStartYear;
    const std::array<int, 12> kMonthDays = {{31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}};

    while (true) {
        const bool isLeapYear = ((yearVal % 4 == 0 && yearVal % 100 != 0) || (yearVal % 400 == 0));
        int daysInMonth = kMonthDays[static_cast<std::size_t>(monthVal - 1)];
        if (monthVal == 2 && isLeapYear) {
            daysInMonth = 29;
        }
        if (dayVal <= daysInMonth) {
            break;
        }
        dayVal -= daysInMonth;
        ++monthVal;
        if (monthVal > 12) {
            monthVal = 1;
            ++yearVal;
        }
    }

    auto twoDigits = [](const int val) -> std::string {
        return (val < 10 ? "0" : "") + std::to_string(val);
    };
    return twoDigits(dayVal) + "/" + twoDigits(monthVal) + "/" + twoDigits(yearVal % 100);
}

} // namespace PixelDesk
