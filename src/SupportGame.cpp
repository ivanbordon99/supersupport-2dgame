#include "SupportGame.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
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
    RefreshCustomSprites();
    ResetHomeConstruction();
    RoomLayoutEngine::EnsureDefaultRoomFilesExist();
    (void)LoadRoomFromLocation(CityLocationKind::PlayerHome);
    playerHomeSceneData_ = CaptureActiveRoomSceneData();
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

SupportGame::IsoRoomSceneData SupportGame::CaptureActiveRoomSceneData() const {
    IsoRoomSceneData data{};
    data.locationKind = activeRoomLocation_;
    data.titleEs = activeRoomTitleEs_;
    data.titleEn = activeRoomTitleEn_;
    data.gridWidth = homeGridWidth_;
    data.gridDepth = homeGridDepth_;
    data.isOpenArea = isRoomOpenArea_;
    data.equippedFloor = equippedFloor_;
    data.ownedItems = ownedHomeItems_;
    data.placements = homePlacements_;
    data.tileFloors = homeTileFloors_;
    data.customTileSprites = homeCustomTileSprites_;
    data.tileTints = homeTileTints_;
    data.customObjectSprites = homeObjectCustomSprites_;
    data.objectTints = homeObjectTints_;
    data.customSpriteObjects = customSpriteObjects_;
    data.wallsU = homeWallsU_;
    data.wallsV = homeWallsV_;
    return data;
}

void SupportGame::ApplyRoomSceneData(const IsoRoomSceneData& sceneData) {
    activeRoomLocation_ = sceneData.locationKind;
    activeRoomTitleEs_ = sceneData.titleEs;
    activeRoomTitleEn_ = sceneData.titleEn;
    homeGridWidth_ = std::clamp(sceneData.gridWidth, kMinHomeGridTiles, kMaxHomeGridTiles);
    homeGridDepth_ = std::clamp(sceneData.gridDepth, kMinHomeGridTiles, kMaxHomeGridTiles);
    isRoomOpenArea_ = sceneData.isOpenArea;
    equippedFloor_ = sceneData.equippedFloor;
    ownedHomeItems_ = sceneData.ownedItems;
    homePlacements_ = sceneData.placements;
    homeTileFloors_ = sceneData.tileFloors;
    homeCustomTileSprites_ = sceneData.customTileSprites;
    homeTileTints_ = sceneData.tileTints;
    homeObjectCustomSprites_ = sceneData.customObjectSprites;
    homeObjectTints_ = sceneData.objectTints;
    customSpriteObjects_ = sceneData.customSpriteObjects;
    selectedCustomObjectIndex_ = -1;
    homeWallsU_ = sceneData.wallsU;
    homeWallsV_ = sceneData.wallsV;
}

void SupportGame::SyncActiveRoomToStorage() {
    if (screenState_ == GameScreenState::PlayerHome) {
        playerHomeSceneData_ = CaptureActiveRoomSceneData();
    } else if (screenState_ == GameScreenState::CityLocationView) {
        cityLocationSceneData_ = CaptureActiveRoomSceneData();
    } else if (screenState_ == GameScreenState::RoomBuilder) {
        builderSceneData_ = CaptureActiveRoomSceneData();
    }
}

void SupportGame::PushWindow(const GameScreenState targetScreen) {
    TransitionToScreen(targetScreen);
}

void SupportGame::PopWindow() {
    if (windowStack_.size() <= 1) {
        return;
    }
    const GameScreenState prevScreen = screenState_;
    SyncActiveRoomToStorage();
    windowStack_.pop_back();
    const GameScreenState nextScreen = windowStack_.back().screenState;

    if (IsIsoRoomScreenState(prevScreen) && !IsIsoRoomScreenState(nextScreen)) {
        isHomeEditMode_ = false;
        isHomeBuildMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
        selectedEditObject_ = -1;
    }
    if (nextScreen == GameScreenState::PlayerHome) {
        ApplyRoomSceneData(playerHomeSceneData_);
    } else if (nextScreen == GameScreenState::CityLocationView) {
        ApplyRoomSceneData(cityLocationSceneData_);
        isHomeEditMode_ = false;
        isHomeBuildMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
        selectedEditObject_ = -1;
    } else if (nextScreen == GameScreenState::RoomBuilder) {
        ApplyRoomSceneData(builderSceneData_);
    }
    screenState_ = nextScreen;
    gameMode_ = GetGameModeForScreen(
        nextScreen, hasActiveSession_ ? GameMode::Playing : GameMode::MainMenu);
}

void SupportGame::ReplaceBaseWindow(const GameScreenState targetScreen) {
    windowStack_.clear();
    windowStack_.push_back(MakeWindowStackEntry(targetScreen));
    SyncActiveRoomToStorage();
    if (targetScreen == GameScreenState::PlayerHome) {
        ApplyRoomSceneData(playerHomeSceneData_);
    } else if (targetScreen == GameScreenState::CityLocationView) {
        ApplyRoomSceneData(cityLocationSceneData_);
        isHomeEditMode_ = false;
        isHomeBuildMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
        selectedEditObject_ = -1;
    } else if (targetScreen == GameScreenState::RoomBuilder) {
        ApplyRoomSceneData(builderSceneData_);
    }
    screenState_ = targetScreen;
    gameMode_ = GetGameModeForScreen(
        targetScreen, hasActiveSession_ ? GameMode::Playing : GameMode::MainMenu);
}

void SupportGame::TransitionToScreen(const GameScreenState targetScreen) {
    // EN: Centralized window-stack & state-machine transition updating room storage, flags, and GameMode
    // ES: Transición centralizada de pila de ventanas y máquina de estados (almacenamiento, flags y GameMode)
    if (screenState_ == targetScreen && !windowStack_.empty() &&
        windowStack_.back().screenState == targetScreen) {
        return;
    }

    SyncActiveRoomToStorage();

    if (IsIsoRoomScreenState(screenState_) && !IsIsoRoomScreenState(targetScreen)) {
        isHomeEditMode_ = false;
        isHomeBuildMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
        selectedEditObject_ = -1;
    }

    const WindowStackEntry targetEntry = MakeWindowStackEntry(targetScreen);
    if (targetEntry.layerKind == WindowLayerKind::BaseView) {
        windowStack_.clear();
        windowStack_.push_back(targetEntry);
    } else {
        auto existingIt = std::find_if(
            windowStack_.begin(), windowStack_.end(),
            [targetScreen](const WindowStackEntry& entry) {
                return entry.screenState == targetScreen;
            });
        if (existingIt != windowStack_.end()) {
            windowStack_.erase(existingIt + 1, windowStack_.end());
        } else {
            windowStack_.push_back(targetEntry);
        }
    }

    if (targetScreen == GameScreenState::PlayerHome) {
        ApplyRoomSceneData(playerHomeSceneData_);
    } else if (targetScreen == GameScreenState::CityLocationView) {
        ApplyRoomSceneData(cityLocationSceneData_);
        isHomeEditMode_ = false;
        isHomeBuildMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
        selectedEditObject_ = -1;
    } else if (targetScreen == GameScreenState::RoomBuilder) {
        ApplyRoomSceneData(builderSceneData_);
    }

    screenState_ = targetScreen;
    gameMode_ = GetGameModeForScreen(
        targetScreen, hasActiveSession_ ? GameMode::Playing : GameMode::MainMenu);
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

    TransitionToScreen(GameScreenState::PlayingShift);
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
        TransitionToScreen(GameScreenState::TitleScreen);
    }
}

void SupportGame::SelectLanguage(const GameLanguage language) {
    // EN: Apply chosen language and advance from language screen into the press-any-key screen
    // ES: Aplica el idioma elegido y avanza desde la pantalla de idioma a la de presionar tecla
    language_ = language;
    if (screenState_ == GameScreenState::LanguageSelect) {
        TransitionToScreen(GameScreenState::PressAnyKey);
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
         screenState_ == GameScreenState::CityLocationView ||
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

            TransitionToScreen((currentDayIndex_ >= activeWorkDays_)
                ? GameScreenState::WeeklySummary
                : GameScreenState::ShiftSummary);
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
    const int clamped = std::clamp(navTabIndex, 0, 3);
    if (clamped == 3 && activeNavTab_ == 3) {
        activeNavTab_ = 1;
        return;
    }
    if (clamped == 3) {
        sopSelectedVertical_ = static_cast<int>(activeVertical_);
    }
    activeNavTab_ = clamped;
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
    TransitionToScreen(GameScreenState::FreeModeSetup);
}

void SupportGame::OpenStoryMode() {
    TransitionToScreen(GameScreenState::StoryMode);
}

void SupportGame::ReturnToTitleScreen() {
    // EN: Destroy unsaved session state when returning to the Title Screen
    // ES: Destruye el estado de partida no guardada al volver al Menú Principal
    isStoryModeActive_ = false;
    isEndlessMode_ = false;
    builderShowLaptopChair_ = false;
    hasActiveSession_ = false;
    activeSaveSlot_ = -1;
    playerMoney_ = 150;
    ownedHomeItems_.fill(false);
    ownedFloors_ = {true, false, false, false, false, false};
    equippedFloor_ = FloorStyleKind::DefaultGray;
    homePlacements_ = GetDefaultHomePlacements();
    ResetHomeConstruction();
    playerHomeSceneData_ = CaptureActiveRoomSceneData();
    cityLocationSceneData_ = IsoRoomSceneData{};
    builderSceneData_ = IsoRoomSceneData{};
    ResetSessionEphemeralState(false);
    TransitionToScreen(GameScreenState::TitleScreen);
}

void SupportGame::OpenPlayerHome() {
    if (screenState_ != GameScreenState::PlayerHome) {
        homeReturnState_ = screenState_;
        TransitionToScreen(GameScreenState::PlayerHome);
    }
}

void SupportGame::OpenCityLocationView(const CityLocationKind locationKind) {
    // EN: Restrict city-location entry strictly to Playing mode and avoid re-entering active view
    // ES: Restringe el ingreso a lugares al modo Playing y evita reactivar la vista ya abierta
    if (gameMode_ != GameMode::Playing) {
        return;
    }
    if (locationKind == CityLocationKind::PlayerHome) {
        CloseCityMapToHome();
        return;
    }
    if (screenState_ == GameScreenState::CityLocationView && activeRoomLocation_ == locationKind) {
        return;
    }
    TransitionToScreen(GameScreenState::CityLocationView);
    (void)LoadRoomFromLocation(locationKind);
}

void SupportGame::OpenRoomBuilderFromTitle(const BuilderBaseKind baseKind) {
    homeReturnState_ = GameScreenState::TitleScreen;
    TransitionToScreen(GameScreenState::RoomBuilder);
    switch (baseKind) {
        case BuilderBaseKind::CurrentSessionHome:
            ApplyRoomSceneData(playerHomeSceneData_);
            isHomeBuildMode_ = true;
            isHomeEditMode_ = false;
            isHomeObjectsDrawerOpen_ = false;
            creativeBuildFree_ = true;
            selectedEditObject_ = -1;
            break;
        case BuilderBaseKind::EmptyMap:
        case BuilderBaseKind::Template:
            NewStandaloneBuilderFile();
            break;
    }
}

void SupportGame::NewStandaloneBuilderFile() {
    // EN: Reset the standalone Room Builder to a clean blank file independent of any saved game
    // ES: Reinicia el Constructor independiente a un archivo nuevo en blanco sin relación con partidas
    activeRoomLocation_ = CityLocationKind::PlayerHome;
    activeRoomTitleEs_ = "Nuevo Lugar";
    activeRoomTitleEn_ = "New Place";
    homeGridWidth_ = kHomeGridTiles;
    homeGridDepth_ = kHomeGridTiles;
    isRoomOpenArea_ = false;
    equippedFloor_ = FloorStyleKind::DefaultGray;
    ownedHomeItems_.fill(false);
    builderShowLaptopChair_ = false;
    homePlacements_ = GetDefaultHomePlacements();
    ResetHomeConstruction();
    undoStack_.clear();
    redoStack_.clear();
    hasActivePaintStroke_ = false;
    hasActiveEditToolStroke_ = false;
    editStrokeTarget_ = EditStrokeTargetKind::None;
    editStrokeAppliedCount_ = 0;
    builderSceneData_ = CaptureActiveRoomSceneData();
    isHomeBuildMode_ = true;
    isHomeEditMode_ = false;
    isHomeObjectsDrawerOpen_ = false;
    creativeBuildFree_ = true;
    selectedEditObject_ = -1;
    SetFeedback(std::string(PickLangText(language_,
        "Archivo nuevo en blanco: construye libremente o carga un .room!",
        "Blank new file: build freely or load a .room file!")), true);
}

void SupportGame::OpenCityMap() {
    if (gameMode_ != GameMode::Playing || screenState_ == GameScreenState::CityMap) {
        return;
    }
    hasHoveredCityLocation_ = false;
    cityArrivalMessage_.clear();
    TransitionToScreen(GameScreenState::CityMap);
    mapCamera_.ConfigureViewport(
        GetCityMapRect(),
        static_cast<float>(MapEngine::kMapGridWidth),
        static_cast<float>(MapEngine::kMapGridHeight));
    mapCamera_.ResetView();
}

void SupportGame::CloseCityMapToHome() {
    currentCityLocation_ = CityLocationKind::PlayerHome;
    hasHoveredCityLocation_ = false;
    cityArrivalMessage_.clear();
    mapCamera_.ConfigureViewport(
        GetInspectorMapRect(),
        static_cast<float>(MapEngine::kMapGridWidth),
        static_cast<float>(MapEngine::kMapGridHeight));
    mapCamera_.ResetView();
    TransitionToScreen(GameScreenState::PlayerHome);
}

void SupportGame::SelectCityLocation(const CityLocationKind locationKind) {
    selectedCityLocation_ = locationKind;
}

void SupportGame::TravelToCityLocation(const CityLocationKind locationKind) {
    // EN: Restrict city-map travel triggers strictly to Playing mode while CityMap is active
    // ES: Restringe los triggers de viaje del mapa al modo Playing mientras CityMap está activo
    if (gameMode_ != GameMode::Playing || screenState_ != GameScreenState::CityMap) {
        return;
    }
    selectedCityLocation_ = locationKind;
    const auto& cityLocations = GetCityLocations();
    const CityLocationInfo* targetInfo = nullptr;
    const CityLocationInfo* originInfo = nullptr;
    for (const CityLocationInfo& locEntry : cityLocations) {
        if (locEntry.locationKind == locationKind) {
            targetInfo = &locEntry;
        }
        if (locEntry.locationKind == currentCityLocation_) {
            originInfo = &locEntry;
        }
    }
    if (targetInfo == nullptr) {
        return;
    }

    if (locationKind == CityLocationKind::PlayerHome) {
        CloseCityMapToHome();
        SetFeedback(std::string(PickLangText(language_, "Regresaste a tu casa.", "Returned home.")), true);
        return;
    }

    // EN: Compute A* city route from current location to destination building
    // ES: Calcula la ruta A* en la ciudad desde la ubicación actual hasta el edificio destino
    const auto centerTileOf = [](const CityLocationInfo& loc) -> PointInt {
        const float centerU = loc.normMinX + loc.normWidth * 0.5F;
        const float centerV = loc.normMinY + loc.normHeight * 0.5F;
        return PointInt{
            std::clamp(static_cast<int>(centerU * static_cast<float>(MapEngine::kMapGridWidth)),
                       0, MapEngine::kMapGridWidth - 1),
            std::clamp(static_cast<int>(centerV * static_cast<float>(MapEngine::kMapGridHeight)),
                       0, MapEngine::kMapGridHeight - 1)};
    };

    const PointInt startTile = (originInfo != nullptr)
        ? centerTileOf(*originInfo)
        : centerTileOf(cityLocations[0]);
    const PointInt goalTile = centerTileOf(*targetInfo);
    const MapRouteResult primaryRoute = mapEngine_.ComputeRoute(startTile, goalTile, false);
    const MapRouteResult altRoute = mapEngine_.ComputeRoute(startTile, goalTile, true);
    mapEngine_.SetRouteDisplayState(startTile, goalTile, primaryRoute, altRoute, true, false);

    currentCityLocation_ = locationKind;
    inGameMinutesOfDay_ += 15.0F;
    if (inGameMinutesOfDay_ >= 1440.0F) {
        inGameMinutesOfDay_ -= 1440.0F;
    }

    const std::string_view locName = (language_ == GameLanguage::English) ? targetInfo->nameEn : targetInfo->nameEs;
    const std::string_view locEffect = (language_ == GameLanguage::English) ? targetInfo->effectEn : targetInfo->effectEs;
    cityArrivalMessage_ = std::string(PickLangText(language_, "Llegaste a: ", "Arrived at: ")) +
                          std::string(locName) + " (" + std::string(locEffect) + ")";
    SetFeedback(cityArrivalMessage_, true);
    phoneAudio_.PlayBubblePop();
}

bool SupportGame::LoadRoomFromLocation(const CityLocationKind locationKind) {
    const std::string roomPath = RoomLayoutEngine::BuildDefaultRoomPath(locationKind);
    RoomPlaceDefinition loadedRoom{};
    const bool loadedFromDisk = RoomLayoutEngine::LoadRoomFile(roomPath, loadedRoom);
    if (!loadedFromDisk) {
        loadedRoom = RoomLayoutEngine::CreatePresetRoom(locationKind);
        (void)RoomLayoutEngine::SaveRoomFile(roomPath, loadedRoom);
    }

    activeRoomLocation_ = locationKind;
    activeRoomTitleEs_ = loadedRoom.titleEs;
    activeRoomTitleEn_ = loadedRoom.titleEn;
    homeGridWidth_ = std::clamp(loadedRoom.gridWidth, kMinHomeGridTiles, kMaxHomeGridTiles);
    homeGridDepth_ = std::clamp(loadedRoom.gridDepth, kMinHomeGridTiles, kMaxHomeGridTiles);
    isRoomOpenArea_ = loadedRoom.isOpenArea;
    equippedFloor_ = loadedRoom.baseFloor;
    homeTileFloors_ = loadedRoom.tileFloors;
    for (auto& spriteCol : homeCustomTileSprites_) {
        spriteCol.fill(0);
    }
    for (auto& tintCol : homeTileTints_) {
        tintCol.fill(ColorRGBA{255, 255, 255, 255});
    }
    homeObjectCustomSprites_.fill(0);
    homeObjectTints_.fill(ColorRGBA{255, 255, 255, 255});
    customSpriteObjects_.clear();
    selectedCustomObjectIndex_ = -1;
    homeWallsU_ = loadedRoom.wallsU;
    homeWallsV_ = loadedRoom.wallsV;
    homePlacements_ = loadedRoom.placements;
    if (IsStandaloneBuilder() || locationKind != CityLocationKind::PlayerHome) {
        ownedHomeItems_ = loadedRoom.visibleOwnedItems;
        builderShowLaptopChair_ = true;
    }
    return loadedFromDisk;
}

bool SupportGame::SaveActiveRoomToExternalFile() {
    RoomPlaceDefinition roomDef{};
    const RoomPlaceDefinition preset = RoomLayoutEngine::CreatePresetRoom(activeRoomLocation_);
    roomDef.roomId = preset.roomId;
    roomDef.titleEs = activeRoomTitleEs_.empty() ? preset.titleEs : activeRoomTitleEs_;
    roomDef.titleEn = activeRoomTitleEn_.empty() ? preset.titleEn : activeRoomTitleEn_;
    roomDef.gridWidth = homeGridWidth_;
    roomDef.gridDepth = homeGridDepth_;
    roomDef.isOpenArea = isRoomOpenArea_;
    roomDef.baseFloor = equippedFloor_;
    roomDef.tileFloors = homeTileFloors_;
    roomDef.wallsU = homeWallsU_;
    roomDef.wallsV = homeWallsV_;
    roomDef.placements = homePlacements_;
    roomDef.visibleOwnedItems = ownedHomeItems_;

    const std::string roomPath = RoomLayoutEngine::BuildDefaultRoomPath(activeRoomLocation_);
    const bool savedOk = RoomLayoutEngine::SaveRoomFile(roomPath, roomDef);
    SetFeedback(savedOk
        ? (std::string(PickLangText(language_, "Guardado en ", "Saved to ")) + roomPath)
        : std::string(PickLangText(language_, "Error al guardar .room", "Failed to save .room")),
        savedOk);
    return savedOk;
}

bool SupportGame::ReloadActiveRoomFromExternalFile() {
    const bool reloaded = LoadRoomFromLocation(activeRoomLocation_);
    const std::string roomPath = RoomLayoutEngine::BuildDefaultRoomPath(activeRoomLocation_);
    SetFeedback(reloaded
        ? (std::string(PickLangText(language_, "Recargado ", "Reloaded ")) + roomPath)
        : std::string(PickLangText(language_, "No se pudo leer .room", "Failed to read .room")),
        reloaded);
    return reloaded;
}

void SupportGame::CycleActiveRoomLocation() {
    const int nextIndex = (static_cast<int>(activeRoomLocation_) + 1) % 7;
    const auto nextLocation = static_cast<CityLocationKind>(nextIndex);
    (void)LoadRoomFromLocation(nextLocation);
    SetFeedback(std::string(PickLangText(language_, "Lugar cargado: ", "Loaded place: ")) + GetActiveRoomTitle(), true);
}

std::string SupportGame::GetActiveRoomTitle() const {
    return (language_ == GameLanguage::English) ? activeRoomTitleEn_ : activeRoomTitleEs_;
}

void SupportGame::ClosePlayerHome() {
    isHomeEditMode_ = false;
    isHomeBuildMode_ = false;
    isHomeObjectsDrawerOpen_ = false;
    selectedEditObject_ = -1;
    if (screenState_ == GameScreenState::CityLocationView) {
        OpenCityMap();
        return;
    }
    if (screenState_ == GameScreenState::RoomBuilder) {
        ReturnToTitleScreen();
        return;
    }
    if (screenState_ == GameScreenState::PlayerHome) {
        if (homeReturnState_ == GameScreenState::TitleScreen) {
            ReturnToTitleScreen();
        } else {
            TransitionToScreen(homeReturnState_);
        }
    }
}

void SupportGame::ToggleHomeEditMode() {
    if (screenState_ == GameScreenState::CityLocationView) {
        isHomeEditMode_ = false;
        return;
    }
    isHomeEditMode_ = !isHomeEditMode_;
    if (isHomeEditMode_) {
        isHomeBuildMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
    }
    hasActivePaintStroke_ = false;
    hasWallDragLine_ = false;
    hasActiveEditToolStroke_ = false;
    editStrokeTarget_ = EditStrokeTargetKind::None;
    editStrokeAppliedCount_ = 0;
    selectedEditObject_ = -1;
    SetFeedback(std::string(isHomeEditMode_
        ? PickLangText(language_,
                       "Modo Edición activo: clic en un objeto para moverlo con el mouse!",
                       "Edit Mode active: click an object to move it with the mouse!")
        : PickLangText(language_, "Diseño de habitación guardado.", "Room layout saved.")), true);
}

void SupportGame::ToggleHomeObjectsDrawer() {
    if (screenState_ == GameScreenState::CityLocationView) {
        isHomeObjectsDrawerOpen_ = false;
        return;
    }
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
    const PointInt cursorTile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const int centeredU = cursorTile.posX - (footprint.spanU - 1) / 2;
    const int centeredV = cursorTile.posY - (footprint.spanV - 1) / 2;
    placement.tileU = std::clamp(centeredU, 0, std::max(0, homeGridWidth_ - footprint.spanU));
    placement.tileV = std::clamp(centeredV, 0, std::max(0, homeGridDepth_ - footprint.spanV));
}

void SupportGame::PlaceHeldHomeObject(const int roomOffsetX, const int roomOffsetY) {
    if (!isHomeEditMode_) {
        return;
    }
    if (selectedEditObject_ >= 0) {
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        UpdateHomeEditCursor(roomOffsetX, roomOffsetY);
        lastEditedObject_ = selectedEditObject_;
        selectedEditObject_ = -1;
        CommitImmediateRoomCommand(beforeState, "Move Object");
        SetFeedback(std::string(PickLangText(language_,
            "Objeto colocado! Presiona R para rotar o elige otro.",
            "Object placed! Press R to rotate or pick another.")), true);
        return;
    }
    if (selectedCustomObjectIndex_ >= 0 &&
        selectedCustomObjectIndex_ < static_cast<int>(customSpriteObjects_.size())) {
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        const PointInt cursorTile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
        CustomSpriteObjectPlacement& customObj =
            customSpriteObjects_[static_cast<std::size_t>(selectedCustomObjectIndex_)];
        customObj.tileU = std::clamp(cursorTile.posX, 0, homeGridWidth_ - 1);
        customObj.tileV = std::clamp(cursorTile.posY, 0, homeGridDepth_ - 1);
        CommitImmediateRoomCommand(beforeState, "Move Sprite");
        SetFeedback(std::string(PickLangText(language_, "Sprite movido!", "Sprite moved!")), true);
    }
}

void SupportGame::RotateHeldHomeObject() {
    if (!isHomeEditMode_) {
        return;
    }
    if (selectedCustomObjectIndex_ >= 0 &&
        selectedCustomObjectIndex_ < static_cast<int>(customSpriteObjects_.size())) {
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        CustomSpriteObjectPlacement& customObj =
            customSpriteObjects_[static_cast<std::size_t>(selectedCustomObjectIndex_)];
        customObj.rotationStep = (customObj.rotationStep + 1) % 4;
        CommitImmediateRoomCommand(beforeState, "Rotate Sprite");
        SetFeedback(std::string(PickLangText(language_, "Sprite rotado!", "Sprite rotated!")), true);
        return;
    }
    const int targetIdx = (selectedEditObject_ >= 0) ? selectedEditObject_ : lastEditedObject_;
    if (targetIdx < 0 || static_cast<std::size_t>(targetIdx) >= kHomePlacementCount) {
        return;
    }
    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
    HomeObjectPlacement& placement = homePlacements_[static_cast<std::size_t>(targetIdx)];
    placement.rotationStep = (placement.rotationStep + 1) % 4;
    const HomeFootprint footprint = GetHomeObjectFootprint(targetIdx, placement.rotationStep);
    placement.tileU = std::clamp(placement.tileU, 0, std::max(0, homeGridWidth_ - footprint.spanU));
    placement.tileV = std::clamp(placement.tileV, 0, std::max(0, homeGridDepth_ - footprint.spanV));
    CommitImmediateRoomCommand(beforeState, "Rotate Object");
    SetFeedback(std::string(PickLangText(language_, "Objeto rotado (", "Object rotated (")) +
                    std::to_string(placement.rotationStep * 90) + "°)!", true);
}

void SupportGame::AdjustHeldHomeObjectLayer(const int deltaLayer) {
    if (!isHomeEditMode_) {
        return;
    }
    if (selectedCustomObjectIndex_ >= 0 &&
        selectedCustomObjectIndex_ < static_cast<int>(customSpriteObjects_.size())) {
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        int& layerRef = customSpriteObjects_[static_cast<std::size_t>(selectedCustomObjectIndex_)].layerOffset;
        layerRef = std::clamp(layerRef + deltaLayer, -4, 4);
        CommitImmediateRoomCommand(beforeState, "Layer Sprite");
        SetFeedback(std::string(deltaLayer > 0
                            ? PickLangText(language_, "Capa adelante (", "Layer forward (")
                            : PickLangText(language_, "Capa atrás (", "Layer backward (")) +
                        std::to_string(layerRef) + ").", true);
        return;
    }
    const int targetIdx = (selectedEditObject_ >= 0) ? selectedEditObject_ : lastEditedObject_;
    if (targetIdx < 0 || static_cast<std::size_t>(targetIdx) >= kHomePlacementCount) {
        return;
    }
    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
    int& layerRef = homePlacements_[static_cast<std::size_t>(targetIdx)].layerOffset;
    layerRef = std::clamp(layerRef + deltaLayer, -4, 4);
    CommitImmediateRoomCommand(beforeState, "Layer Object");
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
    for (auto& spriteCol : homeCustomTileSprites_) {
        spriteCol.fill(0);
    }
    for (auto& tintCol : homeTileTints_) {
        tintCol.fill(ColorRGBA{255, 255, 255, 255});
    }
    homeObjectCustomSprites_.fill(0);
    homeObjectTints_.fill(ColorRGBA{255, 255, 255, 255});
    customSpriteObjects_.clear();
    selectedCustomObjectIndex_ = -1;
    for (auto& wallRow : homeWallsU_) {
        wallRow.fill(HomeWallSegment{WallSegmentKind::None, WallpaperStyleKind::CreamPlaster, 0, 0});
    }
    for (auto& wallRow : homeWallsV_) {
        wallRow.fill(HomeWallSegment{WallSegmentKind::None, WallpaperStyleKind::CreamPlaster, 0, 0});
    }
    if (!isRoomOpenArea_) {
        for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
            homeWallsU_[0][static_cast<std::size_t>(spanIdx)] =
                HomeWallSegment{WallSegmentKind::SolidWall, WallpaperStyleKind::CreamPlaster};
        }
        for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
            homeWallsV_[0][static_cast<std::size_t>(spanIdx)] =
                HomeWallSegment{WallSegmentKind::SolidWall, WallpaperStyleKind::CreamPlaster};
        }
    }
    hoveredBuildEdge_ = HomeWallEdgeTarget{};
    hoveredBuildTile_ = PointInt{0, 0};
}

void SupportGame::FocusBuilderGridInput(const BuilderGridInputField field) {
    if (builderGridFocusedField_ != BuilderGridInputField::None &&
        builderGridFocusedField_ != field) {
        CommitBuilderGridInput();
    }
    builderGridFocusedField_ = field;
    if (field == BuilderGridInputField::WidthX) {
        builderGridInputText_ = std::to_string(homeGridWidth_);
    } else if (field == BuilderGridInputField::DepthY) {
        builderGridInputText_ = std::to_string(homeGridDepth_);
    } else {
        builderGridInputText_.clear();
    }
}

void SupportGame::CommitBuilderGridInput() {
    if (builderGridFocusedField_ == BuilderGridInputField::None) {
        return;
    }
    const BuilderGridInputField field = builderGridFocusedField_;
    builderGridFocusedField_ = BuilderGridInputField::None;
    if (builderGridInputText_.empty()) {
        return;
    }
    int parsedValue = 0;
    for (const char digitChar : builderGridInputText_) {
        if (digitChar >= '0' && digitChar <= '9') {
            parsedValue = parsedValue * 10 + (digitChar - '0');
        }
    }
    builderGridInputText_.clear();
    if (parsedValue <= 0) {
        return;
    }
    if (field == BuilderGridInputField::WidthX) {
        SetRoomGridSize(parsedValue, homeGridDepth_);
    } else if (field == BuilderGridInputField::DepthY) {
        SetRoomGridSize(homeGridWidth_, parsedValue);
    }
}

void SupportGame::AppendBuilderGridInputChar(const char digitChar) {
    if (builderGridFocusedField_ == BuilderGridInputField::None ||
        digitChar < '0' || digitChar > '9') {
        return;
    }
    if (builderGridInputText_.size() < 2U) {
        builderGridInputText_.push_back(digitChar);
    }
}

void SupportGame::BackspaceBuilderGridInput() {
    if (builderGridFocusedField_ != BuilderGridInputField::None && !builderGridInputText_.empty()) {
        builderGridInputText_.pop_back();
    }
}

void SupportGame::SetRoomGridSize(const int newGridWidth, const int newGridDepth) {
    const int clampedW = std::clamp(newGridWidth, kMinHomeGridTiles, kMaxHomeGridTiles);
    const int clampedD = std::clamp(newGridDepth, kMinHomeGridTiles, kMaxHomeGridTiles);
    if (clampedW == homeGridWidth_ && clampedD == homeGridDepth_) {
        return;
    }
    const int oldW = homeGridWidth_;
    const int oldD = homeGridDepth_;
    homeGridWidth_ = clampedW;
    homeGridDepth_ = clampedD;

    // EN: Clear walls outside the new perimeter and extend back walls when expanding
    // ES: Limpia paredes fuera del nuevo perímetro y extiende paredes traseras al agrandar
    for (int edgeIdx = 0; edgeIdx < kHomeWallEdgeLines; ++edgeIdx) {
        for (int spanIdx = 0; spanIdx < kMaxHomeGridTiles; ++spanIdx) {
            if (edgeIdx > homeGridDepth_ || spanIdx >= homeGridWidth_) {
                homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)] =
                    HomeWallSegment{};
            }
            if (edgeIdx > homeGridWidth_ || spanIdx >= homeGridDepth_) {
                homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)] =
                    HomeWallSegment{};
            }
        }
    }
    if (!isRoomOpenArea_) {
        for (int spanIdx = oldW; spanIdx < homeGridWidth_; ++spanIdx) {
            auto& backU = homeWallsU_[0][static_cast<std::size_t>(spanIdx)];
            if (backU.kind == WallSegmentKind::None) {
                backU = HomeWallSegment{WallSegmentKind::SolidWall, selectedWallpaper_};
            }
        }
        for (int spanIdx = oldD; spanIdx < homeGridDepth_; ++spanIdx) {
            auto& backV = homeWallsV_[0][static_cast<std::size_t>(spanIdx)];
            if (backV.kind == WallSegmentKind::None) {
                backV = HomeWallSegment{WallSegmentKind::SolidWall, selectedWallpaper_};
            }
        }
    }

    // EN: Clamp all furniture placements within the new room dimensions
    // ES: Ajusta las posiciones de todos los muebles dentro de las nuevas dimensiones
    for (std::size_t objIdx = 0; objIdx < kHomePlacementCount; ++objIdx) {
        HomeObjectPlacement& placement = homePlacements_[objIdx];
        const HomeFootprint foot = GetHomeObjectFootprint(static_cast<int>(objIdx), placement.rotationStep);
        placement.tileU = std::clamp(placement.tileU, 0, std::max(0, homeGridWidth_ - foot.spanU));
        placement.tileV = std::clamp(placement.tileV, 0, std::max(0, homeGridDepth_ - foot.spanV));
    }

    hoveredBuildEdge_ = HomeWallEdgeTarget{};
    hoveredBuildTile_ = PointInt{0, 0};
    SetFeedback(std::string(PickLangText(language_, "Tamaño del lugar: ", "Room size: ")) +
                    std::to_string(homeGridWidth_) + "x" + std::to_string(homeGridDepth_),
                true);
}

void SupportGame::ToggleRoomOpenArea() {
    isRoomOpenArea_ = !isRoomOpenArea_;
    if (isRoomOpenArea_) {
        // EN: Remove perimeter back walls so the place becomes open-air
        // ES: Quita las paredes perimetrales traseras para convertirlo en lugar abierto
        for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
            auto& wallU = homeWallsU_[0][static_cast<std::size_t>(spanIdx)];
            if (wallU.kind == WallSegmentKind::SolidWall) {
                wallU.kind = WallSegmentKind::None;
            }
        }
        for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
            auto& wallV = homeWallsV_[0][static_cast<std::size_t>(spanIdx)];
            if (wallV.kind == WallSegmentKind::SolidWall) {
                wallV.kind = WallSegmentKind::None;
            }
        }
    } else {
        for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
            auto& wallU = homeWallsU_[0][static_cast<std::size_t>(spanIdx)];
            if (wallU.kind == WallSegmentKind::None) {
                wallU = HomeWallSegment{WallSegmentKind::SolidWall, selectedWallpaper_};
            }
        }
        for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
            auto& wallV = homeWallsV_[0][static_cast<std::size_t>(spanIdx)];
            if (wallV.kind == WallSegmentKind::None) {
                wallV = HomeWallSegment{WallSegmentKind::SolidWall, selectedWallpaper_};
            }
        }
    }
    SetFeedback(std::string(isRoomOpenArea_
        ? PickLangText(language_, "Lugar Abierto activo (sin paredes cerradas).", "Open-Air Place active (no closed walls).")
        : PickLangText(language_, "Habitación Cerrada activa (con paredes traseras).", "Closed Room active (with back walls).")),
        true);
}

void SupportGame::ApplyRoomPlaceTemplate(const int templateIndex) {
    for (auto& tileCol : homeTileFloors_) {
        tileCol.fill(TileFloorKind::InheritGlobal);
    }
    for (auto& spriteCol : homeCustomTileSprites_) {
        spriteCol.fill(0);
    }
    for (auto& tintCol : homeTileTints_) {
        tintCol.fill(ColorRGBA{255, 255, 255, 255});
    }
    homeObjectCustomSprites_.fill(0);
    homeObjectTints_.fill(ColorRGBA{255, 255, 255, 255});
    customSpriteObjects_.clear();
    selectedCustomObjectIndex_ = -1;
    for (auto& wallRow : homeWallsU_) {
        wallRow.fill(HomeWallSegment{WallSegmentKind::None, WallpaperStyleKind::CreamPlaster, 0, 0});
    }
    for (auto& wallRow : homeWallsV_) {
        wallRow.fill(HomeWallSegment{WallSegmentKind::None, WallpaperStyleKind::CreamPlaster, 0, 0});
    }

    if (templateIndex == 1) {
        // EN: Open Park template (12x12 grass lawn, stone paths, central fountain, corner columns)
        // ES: Plantilla Parque Abierto (12x12 césped, senderos de piedra, fuente central, columnas)
        isRoomOpenArea_ = true;
        homeGridWidth_ = 12;
        homeGridDepth_ = 12;
        for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
            for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                const bool isCrossPath = (tileU == 5 || tileU == 6 || tileV == 5 || tileV == 6);
                const bool isFountain = (tileU >= 5 && tileU <= 6 && tileV >= 5 && tileV <= 6);
                homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] =
                    isFountain ? TileFloorKind::WaterPool
                               : (isCrossPath ? TileFloorKind::Cobblestone : TileFloorKind::GrassTurf);
            }
        }
        homeWallsU_[0][0] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        homeWallsU_[0][homeGridWidth_ - 1] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        homeWallsV_[0][homeGridDepth_ - 1] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        SetFeedback(std::string(PickLangText(language_, "Plantilla Parque Abierto (12x12) aplicada!", "Open Park (12x12) template applied!")), true);
    } else if (templateIndex == 2) {
        // EN: Open Stadium template (16x14 turf pitch + perimeter running track + floodlight columns)
        // ES: Plantilla Estadio Abierto (16x14 cancha de césped + pista perimetral + columnas)
        isRoomOpenArea_ = true;
        homeGridWidth_ = 16;
        homeGridDepth_ = 14;
        for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
            for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                const bool isTrack = (tileU <= 1 || tileU >= homeGridWidth_ - 2 ||
                                      tileV <= 1 || tileV >= homeGridDepth_ - 2);
                homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] =
                    isTrack ? TileFloorKind::StadiumTrack : TileFloorKind::GrassTurf;
            }
        }
        homeWallsU_[0][0] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        homeWallsU_[0][homeGridWidth_ - 1] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        homeWallsU_[homeGridDepth_][0] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        homeWallsU_[homeGridDepth_][homeGridWidth_ - 1] = HomeWallSegment{WallSegmentKind::ColumnWall, WallpaperStyleKind::CreamPlaster};
        SetFeedback(std::string(PickLangText(language_, "Plantilla Estadio Abierto (16x14) aplicada!", "Open Stadium (16x14) template applied!")), true);
    } else if (templateIndex == 3) {
        // EN: Open-Air Cafeteria Terrace template (10x10 terracotta/wood + low railings + archway)
        // ES: Plantilla Cafetería / Terraza Abierta (10x10 terracota/madera + barandas + arco)
        isRoomOpenArea_ = true;
        homeGridWidth_ = 10;
        homeGridDepth_ = 10;
        for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
            for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] =
                    (tileU < 3) ? TileFloorKind::OakWood : TileFloorKind::Terracotta;
            }
        }
        for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
            homeWallsU_[0][static_cast<std::size_t>(spanIdx)] =
                HomeWallSegment{(spanIdx == 4) ? WallSegmentKind::ArchWall : WallSegmentKind::HalfWall,
                                WallpaperStyleKind::WarmBrick};
        }
        for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
            homeWallsV_[0][static_cast<std::size_t>(spanIdx)] =
                HomeWallSegment{WallSegmentKind::HalfWall, WallpaperStyleKind::WarmBrick};
        }
        SetFeedback(std::string(PickLangText(language_, "Plantilla Cafetería Abierta (10x10) aplicada!", "Open Cafeteria (10x10) template applied!")), true);
    } else {
        // EN: Standard Closed Room template (9x9)
        // ES: Plantilla Habitación Cerrada estándar (9x9)
        isRoomOpenArea_ = false;
        homeGridWidth_ = kHomeGridTiles;
        homeGridDepth_ = kHomeGridTiles;
        ResetHomeConstruction();
        SetFeedback(std::string(PickLangText(language_, "Plantilla Habitación Cerrada (9x9) aplicada!", "Closed Room (9x9) template applied!")), true);
    }

    for (std::size_t objIdx = 0; objIdx < kHomePlacementCount; ++objIdx) {
        HomeObjectPlacement& placement = homePlacements_[objIdx];
        const HomeFootprint foot = GetHomeObjectFootprint(static_cast<int>(objIdx), placement.rotationStep);
        placement.tileU = std::clamp(placement.tileU, 0, std::max(0, homeGridWidth_ - foot.spanU));
        placement.tileV = std::clamp(placement.tileV, 0, std::max(0, homeGridDepth_ - foot.spanV));
    }
    hoveredBuildEdge_ = HomeWallEdgeTarget{};
    hoveredBuildTile_ = PointInt{0, 0};
}

void SupportGame::ToggleHomeBuildMode() {
    if (screenState_ == GameScreenState::CityLocationView) {
        isHomeBuildMode_ = false;
        return;
    }
    isHomeBuildMode_ = !isHomeBuildMode_;
    if (isHomeBuildMode_) {
        isHomeEditMode_ = false;
        isHomeObjectsDrawerOpen_ = false;
        selectedEditObject_ = -1;
    }
    hasActivePaintStroke_ = false;
    hasWallDragLine_ = false;
    hasActiveEditToolStroke_ = false;
    editStrokeTarget_ = EditStrokeTargetKind::None;
    editStrokeAppliedCount_ = 0;
    SetFeedback(std::string(isHomeBuildMode_
        ? PickLangText(language_,
                       "Modo Construcción activo: agrega paredes, columnas, ventanas, puertas, tapiz y baldosas!",
                       "Build Mode active: add walls, columns, windows, doors, wallpaper, and floor tiles!")
        : PickLangText(language_, "Construcción guardada.", "Construction saved.")), true);
}

void SupportGame::ToggleCreativeBuildFree() {
    creativeBuildFree_ = !creativeBuildFree_;
    SetFeedback(std::string(creativeBuildFree_
        ? PickLangText(language_,
                       "Modo Creativo activo: construcción y objetos gratis y desbloqueados!",
                       "Creative Mode active: free construction and all objects unlocked!")
        : PickLangText(language_,
                       "Modo Creativo desactivado: costos normales de tienda.",
                       "Creative Mode off: standard shop pricing.")), true);
}

bool SupportGame::IsFreeConstructionActive() const noexcept {
    // EN: Always allow free construction in Room Builder, Creation Mode, or from Title Screen editor
    // ES: Permitir construcción libre en Constructor, Modo Creación o desde el Menú Principal
    return creativeBuildFree_ ||
           screenState_ == GameScreenState::RoomBuilder ||
           homeReturnState_ == GameScreenState::CreationMode ||
           homeReturnState_ == GameScreenState::TitleScreen;
}

bool SupportGame::CanUseHomeItemInRoom(const HomeItemKind itemKind) const noexcept {
    return IsFreeConstructionActive() || IsHomeItemOwned(itemKind);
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
    } else if (homeBuildCategory_ == HomeBuildCategory::FloorTiles) {
        const auto catalog = GetTileFloorCatalog();
        if (toolIndex >= 0 && static_cast<std::size_t>(toolIndex) < catalog.size()) {
            selectedTileFloor_ = catalog[static_cast<std::size_t>(toolIndex)].tileKind;
        }
    } else {
        SelectCustomSpriteSlot(toolIndex);
    }
}

HomeWallEdgeTarget SupportGame::FindBestWallEdgeAt(const int roomOffsetX,
                                                   const int roomOffsetY,
                                                   const bool requireExistingWall,
                                                   const bool targetFloorPlaneOnly) const {
    int bestDistSq = 32 * 32;
    HomeWallEdgeTarget bestEdge{};
    double bestFaceDepth = -1.0;
    HomeWallEdgeTarget bestFaceEdge{};

    auto evaluateEdge = [&](const bool isVerticalV, const int edgeIdx, const int spanIdx,
                            const HomeWallSegment& seg) {
        if (requireExistingWall && seg.kind == WallSegmentKind::None) {
            return;
        }
        const double startU = isVerticalV ? static_cast<double>(edgeIdx) : static_cast<double>(spanIdx);
        const double startV = isVerticalV ? static_cast<double>(spanIdx) : static_cast<double>(edgeIdx);
        const double endU = isVerticalV ? static_cast<double>(edgeIdx) : static_cast<double>(spanIdx + 1);
        const double endV = isVerticalV ? static_cast<double>(spanIdx + 1) : static_cast<double>(edgeIdx);
        const double midU = 0.5 * (startU + endU);
        const double midV = 0.5 * (startV + endV);

        // EN: Hit-test the actual rendered wall parallelogram and prioritize front-most depth
        // ES: Evalúa el paralelogramo real renderizado de la pared y prioriza la de mayor profundidad frontal
        if (!targetFloorPlaneOnly && seg.kind != WallSegmentKind::None) {
            const PointInt ptA = IsoGridEdgeToRoomOffset(startU, startV, homeGridWidth_, homeGridDepth_);
            const PointInt ptB = IsoGridEdgeToRoomOffset(endU, endV, homeGridWidth_, homeGridDepth_);
            const PointInt leftPt = (ptA.posX <= ptB.posX) ? ptA : ptB;
            const PointInt rightPt = (ptA.posX <= ptB.posX) ? ptB : ptA;
            if (roomOffsetX >= leftPt.posX && roomOffsetX <= rightPt.posX) {
                const int spanX = rightPt.posX - leftPt.posX;
                const double interpT = (spanX > 0)
                    ? static_cast<double>(roomOffsetX - leftPt.posX) / static_cast<double>(spanX)
                    : 0.0;
                const double baseY = static_cast<double>(leftPt.posY) +
                                     interpT * static_cast<double>(rightPt.posY - leftPt.posY);
                const int wallHeight = (seg.kind == WallSegmentKind::HalfWall)
                    ? kHomeHalfWallHeightPx
                    : kHomeWallHeightPx;
                if (static_cast<double>(roomOffsetY) >= (baseY - static_cast<double>(wallHeight)) &&
                    static_cast<double>(roomOffsetY) <= baseY) {
                    const double faceDepth = midU + midV;
                    if (faceDepth > bestFaceDepth) {
                        bestFaceDepth = faceDepth;
                        bestFaceEdge = HomeWallEdgeTarget{isVerticalV, edgeIdx, spanIdx, true};
                    }
                }
            }
        }

        const PointInt basePt = IsoGridEdgeToRoomOffset(midU, midV, homeGridWidth_, homeGridDepth_);
        const int targetHeight = (targetFloorPlaneOnly || seg.kind == WallSegmentKind::None)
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

    for (int edgeIdx = 0; edgeIdx <= homeGridDepth_; ++edgeIdx) {
        for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
            evaluateEdge(false, edgeIdx, spanIdx,
                         homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)]);
        }
    }
    for (int edgeIdx = 0; edgeIdx <= homeGridWidth_; ++edgeIdx) {
        for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
            evaluateEdge(true, edgeIdx, spanIdx,
                         homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)]);
        }
    }
    return bestFaceEdge.isValid ? bestFaceEdge : bestEdge;
}

void SupportGame::UpdateHomeBuildCursor(const int roomOffsetX, const int roomOffsetY) {
    if (!isHomeBuildMode_) {
        return;
    }
    hoveredBuildTile_ = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);

    // EN: Find the nearest isometric wall edge; target wall mid-height only when editing existing walls
    // ES: Busca el borde más cercano; apunta a media altura solo al editar paredes existentes
    const bool requireExistingWall =
        (homeBuildCategory_ == HomeBuildCategory::Wallpaper) ||
        (homeBuildCategory_ == HomeBuildCategory::CustomSprites &&
         selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::WallpaperFace) ||
        (homeBuildCategory_ == HomeBuildCategory::Structure &&
         (selectedWallTool_ == WallSegmentKind::WindowWall ||
          selectedWallTool_ == WallSegmentKind::DoorWall ||
          selectedWallTool_ == WallSegmentKind::ArchWall));
    const bool targetFloorPlaneOnly =
        (homeBuildCategory_ == HomeBuildCategory::Structure &&
         (selectedWallTool_ == WallSegmentKind::SolidWall ||
          selectedWallTool_ == WallSegmentKind::HalfWall ||
          selectedWallTool_ == WallSegmentKind::ColumnWall));
    hoveredBuildEdge_ = FindBestWallEdgeAt(roomOffsetX, roomOffsetY, requireExistingWall, targetFloorPlaneOnly);
}

bool SupportGame::ApplyHomeBuildToTile(const int rawTileU, const int rawTileV, const bool isDragContinuation) {
    const int tileU = std::clamp(rawTileU, 0, homeGridWidth_ - 1);
    const int tileV = std::clamp(rawTileV, 0, homeGridDepth_ - 1);

    if (homeBuildCategory_ == HomeBuildCategory::CustomSprites) {
        if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FreeObject) {
            if (selectedCustomSpriteId_ <= 0) {
                if (!isDragContinuation) {
                    SetFeedback(std::string(PickLangText(language_,
                        "Primero agrega o selecciona una imagen sprite.",
                        "Add or select a sprite image first.")), false);
                }
                return false;
            }
            if (isDragContinuation && FindCustomSpriteObjectAtTile(tileU, tileV) >= 0) {
                return false;
            }
            CustomSpriteObjectPlacement placement{};
            placement.spriteId = selectedCustomSpriteId_;
            placement.tileU = tileU;
            placement.tileV = tileV;
            placement.tintColor = GetSelectedBuilderColor();
            customSpriteObjects_.push_back(placement);
            selectedCustomObjectIndex_ = static_cast<int>(customSpriteObjects_.size()) - 1;
            SetFeedback(std::string(PickLangText(language_, "Sprite de objeto colocado!", "Object sprite placed!")), true);
            return true;
        }
        if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FloorTile) {
            if (homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] ==
                TileFloorKind::EmptyVoid) {
                if (!isDragContinuation) {
                    SetFeedback(std::string(PickLangText(language_,
                        "Error: primero coloca una celda de piso aquí.",
                        "Error: place a floor cell here first.")), false);
                }
                return false;
            }
            int& customTileRef = homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
            ColorRGBA& tintRef = homeTileTints_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
            const ColorRGBA activeTint = GetSelectedBuilderColor();
            if (customTileRef == selectedCustomSpriteId_ &&
                tintRef.red == activeTint.red && tintRef.green == activeTint.green &&
                tintRef.blue == activeTint.blue && tintRef.alpha == activeTint.alpha) {
                return false;
            }
            customTileRef = selectedCustomSpriteId_;
            tintRef = activeTint;
            SetFeedback(std::string(PickLangText(language_,
                selectedCustomSpriteId_ > 0 ? "Sprite de suelo aplicado!" : "Sprite de suelo limpiado!",
                selectedCustomSpriteId_ > 0 ? "Floor sprite applied!" : "Floor sprite cleared!")), true);
            return true;
        }
        return false;
    }

    if (homeBuildCategory_ == HomeBuildCategory::FloorTiles) {
        TileFloorKind& cellRef = homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
        int& customTileRef = homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
        ColorRGBA& tintRef = homeTileTints_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
        const ColorRGBA activeTint = GetSelectedBuilderColor();

        if (selectedTileFloor_ == TileFloorKind::EmptyVoid) {
            if (cellRef == TileFloorKind::EmptyVoid && customTileRef == 0) {
                return false;
            }
            cellRef = TileFloorKind::EmptyVoid;
            customTileRef = 0;
            tintRef = ColorRGBA{255, 255, 255, 255};
            SetFeedback(std::string(PickLangText(language_, "Celda de piso quitada!", "Floor cell removed!")), true);
            return true;
        }
        if (selectedTileFloor_ == TileFloorKind::InheritGlobal) {
            if (cellRef == TileFloorKind::InheritGlobal && customTileRef == 0 &&
                tintRef.red == activeTint.red && tintRef.green == activeTint.green &&
                tintRef.blue == activeTint.blue && tintRef.alpha == activeTint.alpha) {
                return false;
            }
            cellRef = TileFloorKind::InheritGlobal;
            customTileRef = 0;
            tintRef = activeTint;
            SetFeedback(std::string(PickLangText(language_, "Celda de piso colocada!", "Floor cell placed!")), true);
            return true;
        }
        if (cellRef == TileFloorKind::EmptyVoid) {
            if (!isDragContinuation) {
                SetFeedback(std::string(PickLangText(language_,
                    "Error: primero coloca una celda de piso aquí.",
                    "Error: place a floor cell here first.")), false);
            }
            return false;
        }
        if (cellRef == selectedTileFloor_ && customTileRef == 0 &&
            tintRef.red == activeTint.red && tintRef.green == activeTint.green &&
            tintRef.blue == activeTint.blue && tintRef.alpha == activeTint.alpha) {
            return false;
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
        if (!IsFreeConstructionActive()) {
            if (playerMoney_ < tilePrice) {
                SetFeedback(std::string(PickLangText(language_, "Necesitas $", "Need $")) +
                                std::to_string(tilePrice) + " (" + std::string(tileTitle) + ").",
                            false);
                return false;
            }
            playerMoney_ -= tilePrice;
        }
        cellRef = selectedTileFloor_;
        customTileRef = 0;
        tintRef = activeTint;
        SetFeedback(std::string(tileTitle) +
                        std::string(PickLangText(language_, " colocada!", " placed!")),
                    true);
        return true;
    }
    return false;
}

void SupportGame::ApplyHomeBuildAt(const int roomOffsetX, const int roomOffsetY) {
    if (!isHomeBuildMode_) {
        return;
    }
    UpdateHomeBuildCursor(roomOffsetX, roomOffsetY);

    if (homeBuildCategory_ == HomeBuildCategory::CustomSprites) {
        if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FreeObject ||
            selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FloorTile) {
            (void)ApplyHomeBuildToTile(hoveredBuildTile_.posX, hoveredBuildTile_.posY, false);
            return;
        }
        if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::ReplaceHomeObject) {
            const int targetObj = std::clamp(
                (selectedEditObject_ >= 0) ? selectedEditObject_ : lastEditedObject_,
                0, static_cast<int>(kHomePlacementCount) - 1);
            homeObjectCustomSprites_[static_cast<std::size_t>(targetObj)] = selectedCustomSpriteId_;
            SetFeedback(std::string(PickLangText(language_,
                selectedCustomSpriteId_ > 0 ? "Sprite de objeto base reemplazado!" : "Objeto base restaurado!",
                selectedCustomSpriteId_ > 0 ? "Base object sprite replaced!" : "Base object restored!")), true);
            return;
        }
        if (!hoveredBuildEdge_.isValid) {
            SetFeedback(std::string(PickLangText(language_,
                "Haz clic sobre un borde de cuadrícula o pared.",
                "Click on a grid edge or wall.")), false);
            return;
        }
        auto& customWallGrid = hoveredBuildEdge_.isVerticalV ? homeWallsV_ : homeWallsU_;
        HomeWallSegment& customSegRef = customWallGrid[static_cast<std::size_t>(hoveredBuildEdge_.edgeIndex)]
                                                      [static_cast<std::size_t>(hoveredBuildEdge_.spanIndex)];
        if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::WallSegment) {
            if (customSegRef.kind == WallSegmentKind::None) {
                customSegRef.kind = WallSegmentKind::SolidWall;
            }
            customSegRef.customWallSpriteId = selectedCustomSpriteId_;
            customSegRef.wallTint = GetSelectedBuilderColor();
            SetFeedback(std::string(PickLangText(language_,
                selectedCustomSpriteId_ > 0 ? "Sprite de pared aplicado!" : "Sprite de pared quitado!",
                selectedCustomSpriteId_ > 0 ? "Wall sprite applied!" : "Wall sprite cleared!")), true);
            return;
        }
        // WallpaperFace
        if (customSegRef.kind == WallSegmentKind::None) {
            SetFeedback(std::string(PickLangText(language_,
                "Primero construye una pared aquí.",
                "Build a wall here first.")), false);
            return;
        }
        customSegRef.customWallpaperSpriteId = selectedCustomSpriteId_;
        customSegRef.wallpaperTint = GetSelectedBuilderColor();
        SetFeedback(std::string(PickLangText(language_,
            selectedCustomSpriteId_ > 0 ? "Sprite de tapiz aplicado!" : "Sprite de tapiz quitado!",
            selectedCustomSpriteId_ > 0 ? "Wallpaper sprite applied!" : "Wallpaper sprite cleared!")), true);
        return;
    }

    if (homeBuildCategory_ == HomeBuildCategory::FloorTiles) {
        (void)ApplyHomeBuildToTile(hoveredBuildTile_.posX, hoveredBuildTile_.posY, false);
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
        (void)ApplyStructureToolToEdge(hoveredBuildEdge_, true);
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
    if (segRef.wallpaper == selectedWallpaper_ && segRef.customWallpaperSpriteId == 0) {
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
    if (!IsFreeConstructionActive()) {
        if (playerMoney_ < paperPrice) {
            SetFeedback(std::string(PickLangText(language_, "Necesitas $", "Need $")) +
                            std::to_string(paperPrice) + " (" + std::string(paperTitle) + ").",
                        false);
            return;
        }
        playerMoney_ -= paperPrice;
    }
    segRef.wallpaper = selectedWallpaper_;
    segRef.customWallpaperSpriteId = 0;
    segRef.wallpaperTint = GetSelectedBuilderColor();
    SetFeedback(std::string(paperTitle) +
                    std::string(PickLangText(language_, " aplicado!", " applied!")),
                true);
}

void SupportGame::ApplyHomeBuildFillAll() {
    if (!isHomeBuildMode_) {
        return;
    }
    if (homeBuildCategory_ == HomeBuildCategory::CustomSprites) {
        if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FloorTile) {
            for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
                for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                    homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] =
                        selectedCustomSpriteId_;
                }
            }
            SetFeedback(std::string(PickLangText(language_,
                "Sprite aplicado a todo el suelo!", "Sprite applied to entire floor!")), true);
        } else if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::WallpaperFace) {
            for (int edgeIdx = 0; edgeIdx <= homeGridDepth_; ++edgeIdx) {
                for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
                    auto& wallU = homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                    if (wallU.kind != WallSegmentKind::None) {
                        wallU.customWallpaperSpriteId = selectedCustomSpriteId_;
                    }
                }
            }
            for (int edgeIdx = 0; edgeIdx <= homeGridWidth_; ++edgeIdx) {
                for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
                    auto& wallV = homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                    if (wallV.kind != WallSegmentKind::None) {
                        wallV.customWallpaperSpriteId = selectedCustomSpriteId_;
                    }
                }
            }
            SetFeedback(std::string(PickLangText(language_,
                "Sprite de tapiz aplicado a todas las paredes!", "Wallpaper sprite applied to all walls!")), true);
        } else if (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::WallSegment) {
            for (int edgeIdx = 0; edgeIdx <= homeGridDepth_; ++edgeIdx) {
                for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
                    auto& wallU = homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                    if (wallU.kind != WallSegmentKind::None) {
                        wallU.customWallSpriteId = selectedCustomSpriteId_;
                    }
                }
            }
            for (int edgeIdx = 0; edgeIdx <= homeGridWidth_; ++edgeIdx) {
                for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
                    auto& wallV = homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                    if (wallV.kind != WallSegmentKind::None) {
                        wallV.customWallSpriteId = selectedCustomSpriteId_;
                    }
                }
            }
            SetFeedback(std::string(PickLangText(language_,
                "Sprite de pared aplicado a todas las paredes!", "Wall sprite applied to all walls!")), true);
        }
        return;
    }
    if (homeBuildCategory_ == HomeBuildCategory::FloorTiles) {
        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
        if (selectedTileFloor_ == TileFloorKind::EmptyVoid) {
            int clearedCount = 0;
            for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
                for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                    auto& cellRef = homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
                    if (cellRef != TileFloorKind::EmptyVoid) {
                        cellRef = TileFloorKind::EmptyVoid;
                        homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] = 0;
                        homeTileTints_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] = ColorRGBA{255, 255, 255, 255};
                        ++clearedCount;
                    }
                }
            }
            if (clearedCount > 0) {
                CommitImmediateRoomCommand(beforeState, "Clear Floor Cells");
                SetFeedback(std::string(PickLangText(language_,
                    "Todas las celdas quitadas! Dibuja tus celdas de piso.",
                    "All floor cells cleared! Paint your floor cells.")), true);
            }
            return;
        }
        if (selectedTileFloor_ == TileFloorKind::InheritGlobal) {
            int voidCount = 0;
            for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
                for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                    if (homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] ==
                        TileFloorKind::EmptyVoid) {
                        ++voidCount;
                    }
                }
            }
            int changedCount = 0;
            for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
                for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                    auto& cellRef = homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
                    if (voidCount > 0) {
                        if (cellRef == TileFloorKind::EmptyVoid) {
                            cellRef = TileFloorKind::InheritGlobal;
                            ++changedCount;
                        }
                    } else if (cellRef != TileFloorKind::InheritGlobal ||
                               homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] != 0) {
                        cellRef = TileFloorKind::InheritGlobal;
                        homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] = 0;
                        ++changedCount;
                    }
                }
            }
            if (changedCount > 0) {
                CommitImmediateRoomCommand(beforeState, "Fill Floor Cells");
                SetFeedback(std::string(PickLangText(language_,
                    "Celdas de piso completadas!", "All floor cells placed!")), true);
            }
            return;
        }

        int unitPrice = 0;
        for (const auto& entry : GetTileFloorCatalog()) {
            if (entry.tileKind == selectedTileFloor_) {
                unitPrice = entry.priceDollars;
                break;
            }
        }
        int changedCount = 0;
        for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
            for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                const TileFloorKind curKind =
                    homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
                if (curKind != TileFloorKind::EmptyVoid && curKind != selectedTileFloor_) {
                    ++changedCount;
                }
            }
        }
        if (changedCount == 0) {
            return;
        }
        // EN: Bulk discount: 50% off when tiling the entire floor at once (free in Creative Mode)
        // ES: Descuento por volumen: 50% al cubrir todo el piso de una vez (gratis en Modo Creativo)
        const int totalCost = std::max(unitPrice > 0 ? 1 : 0, (changedCount * unitPrice) / 2);
        if (!IsFreeConstructionActive()) {
            if (playerMoney_ < totalCost) {
                SetFeedback(std::string(PickLangText(language_, "Necesitas $", "Need $")) +
                                std::to_string(totalCost) +
                                std::string(PickLangText(language_, " para todo el piso.", " for full floor.")),
                            false);
                return;
            }
            playerMoney_ -= totalCost;
        }
        for (int tileU = 0; tileU < homeGridWidth_; ++tileU) {
            for (int tileV = 0; tileV < homeGridDepth_; ++tileV) {
                auto& cellRef = homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
                if (cellRef != TileFloorKind::EmptyVoid) {
                    cellRef = selectedTileFloor_;
                    homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] = 0;
                }
            }
        }
        CommitImmediateRoomCommand(beforeState, "Fill Floor Tiles");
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
        for (int edgeIdx = 0; edgeIdx <= homeGridDepth_; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
                const auto& wallU = homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                if (wallU.kind != WallSegmentKind::None && wallU.wallpaper != selectedWallpaper_) {
                    ++changedCount;
                }
            }
        }
        for (int edgeIdx = 0; edgeIdx <= homeGridWidth_; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
                const auto& wallV = homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                if (wallV.kind != WallSegmentKind::None && wallV.wallpaper != selectedWallpaper_) {
                    ++changedCount;
                }
            }
        }
        if (changedCount == 0) {
            return;
        }
        const int totalCost = std::max(unitPrice > 0 ? 1 : 0, (changedCount * unitPrice) / 2);
        if (!IsFreeConstructionActive()) {
            if (playerMoney_ < totalCost) {
                SetFeedback(std::string(PickLangText(language_, "Necesitas $", "Need $")) +
                                std::to_string(totalCost) +
                                std::string(PickLangText(language_, " para empapelar todo.", " to wallpaper all.")),
                            false);
                return;
            }
            playerMoney_ -= totalCost;
        }
        for (int edgeIdx = 0; edgeIdx <= homeGridDepth_; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < homeGridWidth_; ++spanIdx) {
                auto& wallU = homeWallsU_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                if (wallU.kind != WallSegmentKind::None) {
                    wallU.wallpaper = selectedWallpaper_;
                }
            }
        }
        for (int edgeIdx = 0; edgeIdx <= homeGridWidth_; ++edgeIdx) {
            for (int spanIdx = 0; spanIdx < homeGridDepth_; ++spanIdx) {
                auto& wallV = homeWallsV_[static_cast<std::size_t>(edgeIdx)][static_cast<std::size_t>(spanIdx)];
                if (wallV.kind != WallSegmentKind::None) {
                    wallV.wallpaper = selectedWallpaper_;
                }
            }
        }
        SetFeedback(std::string(PickLangText(language_, "Papel tapiz aplicado a todas las paredes!", "Wallpaper applied to all walls!")), true);
    }
}

TileFloorKind SupportGame::GetHomeTileFloor(const int tileU, const int tileV) const noexcept {
    if (tileU < 0 || tileU >= homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
        return TileFloorKind::InheritGlobal;
    }
    return homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
}

HomeWallSegment SupportGame::GetHomeWallU(const int edgeV, const int tileU) const noexcept {
    if (edgeV < 0 || edgeV > homeGridDepth_ || tileU < 0 || tileU >= homeGridWidth_) {
        return HomeWallSegment{};
    }
    return homeWallsU_[static_cast<std::size_t>(edgeV)][static_cast<std::size_t>(tileU)];
}

HomeWallSegment SupportGame::GetHomeWallV(const int edgeU, const int tileV) const noexcept {
    if (edgeU < 0 || edgeU > homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
        return HomeWallSegment{};
    }
    return homeWallsV_[static_cast<std::size_t>(edgeU)][static_cast<std::size_t>(tileV)];
}

void SupportGame::RefreshCustomSprites() {
    namespace fs = std::filesystem;
    const fs::path customDir{"assets/sprites/custom"};
    std::error_code fsErr;
    fs::create_directories(customDir, fsErr);

    std::vector<std::string> prevNames = std::move(customSpriteNames_);
    std::string selectedName;
    if (selectedCustomSpriteId_ >= 1 &&
        static_cast<std::size_t>(selectedCustomSpriteId_) <= prevNames.size()) {
        selectedName = prevNames[static_cast<std::size_t>(selectedCustomSpriteId_ - 1)];
    }

    customSpriteNames_.clear();
    customSpriteImages_.clear();

    std::vector<fs::path> discoveredPaths;
    for (const auto& dirEntry : fs::directory_iterator(customDir, fsErr)) {
        if (!dirEntry.is_regular_file(fsErr)) {
            continue;
        }
        std::string ext = dirEntry.path().extension().string();
        for (char& ch : ext) {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        if (ext == ".png") {
            discoveredPaths.push_back(dirEntry.path());
        }
    }
    std::sort(discoveredPaths.begin(), discoveredPaths.end());

    for (const fs::path& imgPath : discoveredPaths) {
        PixelImage loaded = PixelCanvas::LoadFromImageFile(imgPath.string());
        if (loaded.IsValid()) {
            customSpriteNames_.push_back(imgPath.filename().string());
            customSpriteImages_.push_back(std::move(loaded));
        }
    }

    if (!selectedName.empty()) {
        selectedCustomSpriteId_ = 0;
        for (std::size_t idx = 0; idx < customSpriteNames_.size(); ++idx) {
            if (customSpriteNames_[idx] == selectedName) {
                selectedCustomSpriteId_ = static_cast<int>(idx) + 1;
                break;
            }
        }
    }
    if (selectedCustomSpriteId_ <= 0 && !customSpriteNames_.empty()) {
        selectedCustomSpriteId_ = 1;
    } else if (selectedCustomSpriteId_ > static_cast<int>(customSpriteNames_.size())) {
        selectedCustomSpriteId_ = customSpriteNames_.empty() ? 0 : 1;
    }
}

bool SupportGame::RegisterCustomSpriteFromPath(const std::string_view sourceFilePath) {
    namespace fs = std::filesystem;
    if (sourceFilePath.empty()) {
        return false;
    }
    const fs::path srcPath{sourceFilePath};
    std::error_code fsErr;
    if (!fs::exists(srcPath, fsErr) || !fs::is_regular_file(srcPath, fsErr)) {
        SetFeedback(std::string(PickLangText(language_,
            "Archivo de imagen no encontrado.", "Image file not found.")), false);
        return false;
    }
    PixelImage probeImage = PixelCanvas::LoadFromImageFile(srcPath.string());
    if (!probeImage.IsValid()) {
        SetFeedback(std::string(PickLangText(language_,
            "Formato inválido: usa archivos .png.", "Invalid format: use .png files.")), false);
        return false;
    }

    const fs::path customDir{"assets/sprites/custom"};
    fs::create_directories(customDir, fsErr);
    const fs::path destPath = customDir / srcPath.filename();
    if (fs::weakly_canonical(srcPath, fsErr) != fs::weakly_canonical(destPath, fsErr)) {
        fs::copy_file(srcPath, destPath, fs::copy_options::overwrite_existing, fsErr);
        if (fsErr) {
            SetFeedback(std::string(PickLangText(language_,
                "No se pudo copiar la imagen.", "Could not copy image file.")), false);
            return false;
        }
    }

    RefreshCustomSprites();
    const std::string fileName = srcPath.filename().string();
    for (std::size_t idx = 0; idx < customSpriteNames_.size(); ++idx) {
        if (customSpriteNames_[idx] == fileName) {
            selectedCustomSpriteId_ = static_cast<int>(idx) + 1;
            break;
        }
    }
    SetFeedback(std::string(PickLangText(language_, "Sprite cargado: ", "Loaded sprite: ")) + fileName, true);
    return true;
}

bool SupportGame::ImportCustomSpriteWithDialog() {
    auto runPickerCommand = [](const char* commandLine) -> std::string {
        std::string result;
        FILE* pipe = popen(commandLine, "r");
        if (pipe == nullptr) {
            return result;
        }
        std::array<char, 512> buffer{};
        while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
            result += buffer.data();
        }
        pclose(pipe);
        while (!result.empty() && (result.back() == '\n' || result.back() == '\r')) {
            result.pop_back();
        }
        return result;
    };

    std::string chosenPath = runPickerCommand(
        "zenity --file-selection --title=\"Seleccionar Sprite (.png)\" "
        "--file-filter=\"Imagenes PNG (*.png) | *.png *.PNG\" 2>/dev/null");
    if (chosenPath.empty()) {
        chosenPath = runPickerCommand(
            "kdialog --getopenfilename . \"*.png\" 2>/dev/null");
    }
    if (chosenPath.empty()) {
        return false;
    }
    return RegisterCustomSpriteFromPath(chosenPath);
}

void SupportGame::SelectCustomSpriteSlot(const int spriteId) noexcept {
    if (spriteId <= 0) {
        selectedCustomSpriteId_ = 0;
        return;
    }
    if (spriteId <= static_cast<int>(customSpriteNames_.size())) {
        selectedCustomSpriteId_ = spriteId;
    }
}

void SupportGame::SelectCustomSpriteTarget(const CustomSpriteApplyTarget targetKind) noexcept {
    selectedCustomSpriteTarget_ = targetKind;
}

void SupportGame::SelectPlacedCustomSpriteObject(const int objectIndex) noexcept {
    if (objectIndex >= 0 && objectIndex < static_cast<int>(customSpriteObjects_.size())) {
        selectedCustomObjectIndex_ = objectIndex;
    } else {
        selectedCustomObjectIndex_ = -1;
    }
}

void SupportGame::DeleteSelectedCustomSpriteObject() {
    if (selectedCustomObjectIndex_ < 0 ||
        selectedCustomObjectIndex_ >= static_cast<int>(customSpriteObjects_.size())) {
        return;
    }
    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
    customSpriteObjects_.erase(customSpriteObjects_.begin() + selectedCustomObjectIndex_);
    selectedCustomObjectIndex_ = -1;
    CommitImmediateRoomCommand(beforeState, "Delete Sprite");
    SetFeedback(std::string(PickLangText(language_, "Sprite de objeto eliminado.", "Sprite object deleted.")), true);
}

std::string_view SupportGame::GetCustomSpriteName(const int spriteId) const noexcept {
    if (spriteId >= 1 && static_cast<std::size_t>(spriteId) <= customSpriteNames_.size()) {
        return customSpriteNames_[static_cast<std::size_t>(spriteId - 1)];
    }
    return {};
}

const PixelImage* SupportGame::GetCustomSpriteImage(const int spriteId) const noexcept {
    if (spriteId >= 1 && static_cast<std::size_t>(spriteId) <= customSpriteImages_.size()) {
        return &customSpriteImages_[static_cast<std::size_t>(spriteId - 1)];
    }
    return nullptr;
}

int SupportGame::GetHomeCustomTileSprite(const int tileU, const int tileV) const noexcept {
    if (tileU < 0 || tileU >= homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
        return 0;
    }
    return homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
}

int SupportGame::GetHomeObjectCustomSprite(const int objectKind) const noexcept {
    if (objectKind < 0 || static_cast<std::size_t>(objectKind) >= kHomePlacementCount) {
        return 0;
    }
    return homeObjectCustomSprites_[static_cast<std::size_t>(objectKind)];
}

ColorRGBA SupportGame::GetHomeTileTint(const int tileU, const int tileV) const noexcept {
    if (tileU < 0 || tileU >= homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
        return ColorRGBA{255, 255, 255, 255};
    }
    return homeTileTints_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
}

ColorRGBA SupportGame::GetHomeObjectTint(const int objectKind) const noexcept {
    if (objectKind < 0 || static_cast<std::size_t>(objectKind) >= kHomePlacementCount) {
        return ColorRGBA{255, 255, 255, 255};
    }
    return homeObjectTints_[static_cast<std::size_t>(objectKind)];
}

void SupportGame::CommitImmediateRoomCommand(const IsoRoomSceneData& beforeState, std::string label) {
    constexpr std::size_t kMaxUndoDepth = 64;
    RoomEditCommand cmd{};
    cmd.beforeState = beforeState;
    cmd.afterState = CaptureActiveRoomSceneData();
    cmd.label = std::move(label);
    undoStack_.push_back(std::move(cmd));
    if (undoStack_.size() > kMaxUndoDepth) {
        undoStack_.erase(undoStack_.begin());
    }
    redoStack_.clear();
}

bool SupportGame::IsOrthogonalWallDragToolActive() const noexcept {
    // EN: Orthogonal point-A-to-point-B row dragging applies to full walls, half walls, columns, and wall removal
    // ES: El arrastre ortogonal de punto A a punto B aplica a paredes completas, medias paredes, columnas y quitar pared
    return isHomeBuildMode_ &&
           homeBuildCategory_ == HomeBuildCategory::Structure &&
           (selectedWallTool_ == WallSegmentKind::SolidWall ||
            selectedWallTool_ == WallSegmentKind::HalfWall ||
            selectedWallTool_ == WallSegmentKind::ColumnWall ||
            selectedWallTool_ == WallSegmentKind::None);
}

PointInt SupportGame::GetWallDragSnappedEndVertex() const noexcept {
    if (!hasWallDragLine_) {
        return wallDragStartVertex_;
    }
    const int deltaU = wallDragEndVertex_.posX - wallDragStartVertex_.posX;
    const int deltaV = wallDragEndVertex_.posY - wallDragStartVertex_.posY;
    if (std::abs(deltaU) >= std::abs(deltaV)) {
        return PointInt{wallDragEndVertex_.posX, wallDragStartVertex_.posY};
    }
    return PointInt{wallDragStartVertex_.posX, wallDragEndVertex_.posY};
}

std::vector<HomeWallEdgeTarget> SupportGame::GetWallDragPreviewEdges() const {
    std::vector<HomeWallEdgeTarget> previewEdges;
    if (!hasWallDragLine_) {
        return previewEdges;
    }
    const int deltaU = wallDragEndVertex_.posX - wallDragStartVertex_.posX;
    const int deltaV = wallDragEndVertex_.posY - wallDragStartVertex_.posY;
    if (deltaU == 0 && deltaV == 0) {
        if (wallDragInitialEdge_.isValid) {
            previewEdges.push_back(wallDragInitialEdge_);
        }
        return previewEdges;
    }
    // EN: Lock the wall row to the dominant orthogonal axis (U or V) from start vertex to end vertex
    // ES: Bloquea la hilera de pared al eje ortogonal dominante (U o V) desde el vértice inicial al final
    if (std::abs(deltaU) >= std::abs(deltaV)) {
        const int fixedEdgeV = std::clamp(wallDragStartVertex_.posY, 0, homeGridDepth_);
        const int minSpanU = std::clamp(std::min(wallDragStartVertex_.posX, wallDragEndVertex_.posX),
                                        0, homeGridWidth_);
        const int maxSpanU = std::clamp(std::max(wallDragStartVertex_.posX, wallDragEndVertex_.posX),
                                        0, homeGridWidth_);
        previewEdges.reserve(static_cast<std::size_t>(maxSpanU - minSpanU));
        for (int spanIdx = minSpanU; spanIdx < maxSpanU; ++spanIdx) {
            previewEdges.push_back(HomeWallEdgeTarget{false, fixedEdgeV, spanIdx, true});
        }
        return previewEdges;
    }
    const int fixedEdgeU = std::clamp(wallDragStartVertex_.posX, 0, homeGridWidth_);
    const int minSpanV = std::clamp(std::min(wallDragStartVertex_.posY, wallDragEndVertex_.posY),
                                    0, homeGridDepth_);
    const int maxSpanV = std::clamp(std::max(wallDragStartVertex_.posY, wallDragEndVertex_.posY),
                                    0, homeGridDepth_);
    previewEdges.reserve(static_cast<std::size_t>(maxSpanV - minSpanV));
    for (int spanIdx = minSpanV; spanIdx < maxSpanV; ++spanIdx) {
        previewEdges.push_back(HomeWallEdgeTarget{true, fixedEdgeU, spanIdx, true});
    }
    return previewEdges;
}

bool SupportGame::ApplyStructureToolToEdge(const HomeWallEdgeTarget& edgeTarget, const bool showFeedback) {
    if (!edgeTarget.isValid) {
        return false;
    }
    const int maxEdgeIndex = edgeTarget.isVerticalV ? homeGridWidth_ : homeGridDepth_;
    const int maxSpanIndex = edgeTarget.isVerticalV ? homeGridDepth_ : homeGridWidth_;
    if (edgeTarget.edgeIndex < 0 || edgeTarget.edgeIndex > maxEdgeIndex ||
        edgeTarget.spanIndex < 0 || edgeTarget.spanIndex >= maxSpanIndex) {
        return false;
    }
    auto& wallGrid = edgeTarget.isVerticalV ? homeWallsV_ : homeWallsU_;
    HomeWallSegment& segRef = wallGrid[static_cast<std::size_t>(edgeTarget.edgeIndex)]
                                      [static_cast<std::size_t>(edgeTarget.spanIndex)];
    const bool requiresExistingWall = (selectedWallTool_ == WallSegmentKind::WindowWall ||
                                       selectedWallTool_ == WallSegmentKind::DoorWall ||
                                       selectedWallTool_ == WallSegmentKind::ArchWall);
    if (requiresExistingWall &&
        segRef.kind != WallSegmentKind::SolidWall &&
        segRef.kind != WallSegmentKind::WindowWall &&
        segRef.kind != WallSegmentKind::DoorWall &&
        segRef.kind != WallSegmentKind::ArchWall) {
        if (showFeedback) {
            SetFeedback(std::string(PickLangText(
                language_,
                "Error: requiere una pared construida primero.",
                "Error: requires an existing wall first.")), false);
        }
        return false;
    }
    if (segRef.kind == selectedWallTool_) {
        return false;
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
    if (!IsFreeConstructionActive()) {
        if (playerMoney_ < buildPrice) {
            SetFeedback(std::string(PickLangText(language_, "Necesitas $", "Need $")) +
                            std::to_string(buildPrice) + " (" + std::string(buildTitle) + ").",
                        false);
            return false;
        }
        playerMoney_ -= buildPrice;
    }
    segRef.kind = selectedWallTool_;
    segRef.customWallSpriteId = 0;
    segRef.wallTint = GetSelectedBuilderColor();
    if (segRef.kind != WallSegmentKind::None) {
        // EN: Preserve existing wallpaper when inserting a window, door, or arch into an existing wall
        // ES: Conserva el papel tapiz existente al insertar ventana, puerta o arco en una pared ya construida
        if (!requiresExistingWall) {
            segRef.wallpaper = selectedWallpaper_;
            segRef.wallpaperTint = GetSelectedBuilderColor();
        }
    } else {
        segRef.customWallpaperSpriteId = 0;
        segRef.wallpaperTint = ColorRGBA{255, 255, 255, 255};
    }
    if (showFeedback) {
        SetFeedback(std::string(buildTitle) +
                        std::string(PickLangText(language_, " aplicada!", " applied!")),
                    true);
    }
    return true;
}

void SupportGame::BeginPaintStroke() {
    if (!isHomeBuildMode_) {
        return;
    }
    hasActivePaintStroke_ = true;
    paintStrokeBeforeState_ = CaptureActiveRoomSceneData();
    lastStrokeTile_ = PointInt{-1, -1};
    lastStrokeEdge_ = HomeWallEdgeTarget{};
    hasWallDragLine_ = false;
    wallDragInitialEdge_ = HomeWallEdgeTarget{};
}

namespace {

// EN: Integer Bresenham line traversal across isometric grid tiles for gap-free drag strokes
// ES: Recorrido entero de línea Bresenham sobre celdas isométricas para trazos continuos sin huecos
template <typename VisitFn>
void ForEachGridTileOnLine(const PointInt fromTile, const PointInt toTile, VisitFn&& visit) {
    int x0 = fromTile.posX;
    int y0 = fromTile.posY;
    const int x1 = toTile.posX;
    const int y1 = toTile.posY;
    const int dx = std::abs(x1 - x0);
    const int sx = (x0 < x1) ? 1 : -1;
    const int dy = -std::abs(y1 - y0);
    const int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    while (true) {
        visit(x0, y0);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

} // namespace

void SupportGame::ContinuePaintStrokeAt(const int roomOffsetX, const int roomOffsetY) {
    if (!hasActivePaintStroke_ || !isHomeBuildMode_) {
        return;
    }
    UpdateHomeBuildCursor(roomOffsetX, roomOffsetY);
    if (IsOrthogonalWallDragToolActive()) {
        const PointInt cursorVertex = RoomOffsetToIsoVertex(
            roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
        if (!hasWallDragLine_) {
            hasWallDragLine_ = true;
            wallDragStartVertex_ = cursorVertex;
            wallDragEndVertex_ = cursorVertex;
            wallDragInitialEdge_ = hoveredBuildEdge_;
        } else {
            wallDragEndVertex_ = cursorVertex;
        }
        return;
    }
    const bool isTileTarget =
        (homeBuildCategory_ == HomeBuildCategory::FloorTiles) ||
        (homeBuildCategory_ == HomeBuildCategory::CustomSprites &&
         (selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FreeObject ||
          selectedCustomSpriteTarget_ == CustomSpriteApplyTarget::FloorTile));
    if (isTileTarget) {
        const PointInt targetTile{
            std::clamp(hoveredBuildTile_.posX, 0, homeGridWidth_ - 1),
            std::clamp(hoveredBuildTile_.posY, 0, homeGridDepth_ - 1)};
        if (lastStrokeTile_.posX < 0) {
            lastStrokeTile_ = targetTile;
            (void)ApplyHomeBuildToTile(targetTile.posX, targetTile.posY, false);
            return;
        }
        if (targetTile.posX == lastStrokeTile_.posX &&
            targetTile.posY == lastStrokeTile_.posY) {
            return;
        }
        const PointInt previousTile = lastStrokeTile_;
        lastStrokeTile_ = targetTile;
        ForEachGridTileOnLine(previousTile, targetTile, [&](const int tileU, const int tileV) {
            if (tileU == previousTile.posX && tileV == previousTile.posY) {
                return;
            }
            (void)ApplyHomeBuildToTile(tileU, tileV, true);
        });
        return;
    }
    if (!hoveredBuildEdge_.isValid) {
        return;
    }
    if (lastStrokeEdge_.isValid &&
        hoveredBuildEdge_.isVerticalV == lastStrokeEdge_.isVerticalV &&
        hoveredBuildEdge_.edgeIndex == lastStrokeEdge_.edgeIndex &&
        hoveredBuildEdge_.spanIndex == lastStrokeEdge_.spanIndex) {
        return;
    }
    lastStrokeEdge_ = hoveredBuildEdge_;
    ApplyHomeBuildAt(roomOffsetX, roomOffsetY);
}

void SupportGame::EndPaintStroke() {
    if (!hasActivePaintStroke_) {
        return;
    }
    if (hasWallDragLine_) {
        const std::vector<HomeWallEdgeTarget> dragEdges = GetWallDragPreviewEdges();
        hasWallDragLine_ = false;
        int appliedCount = 0;
        for (const HomeWallEdgeTarget& edgeTarget : dragEdges) {
            if (ApplyStructureToolToEdge(edgeTarget, dragEdges.size() == 1)) {
                ++appliedCount;
            }
        }
        if (appliedCount > 1) {
            SetFeedback(std::string(PickLangText(language_,
                "Hilera recta aplicada (",
                "Straight wall row applied (")) + std::to_string(appliedCount) + ").", true);
        }
    }
    hasActivePaintStroke_ = false;
    CommitImmediateRoomCommand(paintStrokeBeforeState_, "Paint Stroke");
}

void SupportGame::BeginEditToolStroke() {
    if (!isHomeEditMode_ || !IsDragCapableEditTool()) {
        return;
    }
    hasActiveEditToolStroke_ = true;
    editStrokeTarget_ = EditStrokeTargetKind::None;
    editStrokeAppliedCount_ = 0;
    paintStrokeBeforeState_ = CaptureActiveRoomSceneData();
    lastStrokeTile_ = PointInt{-1, -1};
    lastStrokeEdge_ = HomeWallEdgeTarget{};
}

bool SupportGame::DeleteBuilderElementAtTileOrWall(const int roomOffsetX,
                                                   const int roomOffsetY,
                                                   const bool isDragContinuation) {
    const PointInt tile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const PointInt clampedTile{
        std::clamp(tile.posX, 0, homeGridWidth_ - 1),
        std::clamp(tile.posY, 0, homeGridDepth_ - 1)};

    auto deleteCustomSpriteAtTile = [&](const int tileU, const int tileV) -> bool {
        bool removedAny = false;
        int customIdx = FindCustomSpriteObjectAtTile(tileU, tileV);
        while (customIdx >= 0) {
            customSpriteObjects_.erase(customSpriteObjects_.begin() + customIdx);
            if (selectedCustomObjectIndex_ == customIdx) {
                selectedCustomObjectIndex_ = -1;
            } else if (selectedCustomObjectIndex_ > customIdx) {
                --selectedCustomObjectIndex_;
            }
            ++editStrokeAppliedCount_;
            removedAny = true;
            if (!isDragContinuation) {
                break;
            }
            customIdx = FindCustomSpriteObjectAtTile(tileU, tileV);
        }
        return removedAny;
    };

    auto deleteWallAtCursor = [&]() -> bool {
        const HomeWallEdgeTarget targetWall = FindBestWallEdgeAt(roomOffsetX, roomOffsetY, true, false);
        if (!targetWall.isValid || targetWall.edgeIndex < 0 || targetWall.spanIndex < 0) {
            return false;
        }
        auto& wallGrid = targetWall.isVerticalV ? homeWallsV_ : homeWallsU_;
        const auto edgeIdx = static_cast<std::size_t>(targetWall.edgeIndex);
        const auto spanIdx = static_cast<std::size_t>(targetWall.spanIndex);
        if (edgeIdx >= wallGrid.size() || spanIdx >= wallGrid[edgeIdx].size()) {
            return false;
        }
        HomeWallSegment& segRef = wallGrid[edgeIdx][spanIdx];
        if (segRef.kind == WallSegmentKind::None) {
            return false;
        }
        segRef = HomeWallSegment{};
        lastStrokeEdge_ = targetWall;
        ++editStrokeAppliedCount_;
        return true;
    };

    auto clearFloorTileAt = [&](const int tileU, const int tileV) -> bool {
        if (tileU < 0 || tileU >= homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
            return false;
        }
        const auto u = static_cast<std::size_t>(tileU);
        const auto v = static_cast<std::size_t>(tileV);
        if (homeTileFloors_[u][v] == TileFloorKind::EmptyVoid ||
            (homeTileFloors_[u][v] == TileFloorKind::InheritGlobal &&
             homeCustomTileSprites_[u][v] == 0)) {
            return false;
        }
        homeTileFloors_[u][v] = TileFloorKind::InheritGlobal;
        homeCustomTileSprites_[u][v] = 0;
        homeTileTints_[u][v] = ColorRGBA{255, 255, 255, 255};
        ++editStrokeAppliedCount_;
        return true;
    };

    auto removeFloorCellAt = [&](const int tileU, const int tileV) -> bool {
        if (tileU < 0 || tileU >= homeGridWidth_ || tileV < 0 || tileV >= homeGridDepth_) {
            return false;
        }
        const auto u = static_cast<std::size_t>(tileU);
        const auto v = static_cast<std::size_t>(tileV);
        if (homeTileFloors_[u][v] == TileFloorKind::EmptyVoid) {
            return false;
        }
        homeTileFloors_[u][v] = TileFloorKind::EmptyVoid;
        homeCustomTileSprites_[u][v] = 0;
        homeTileTints_[u][v] = ColorRGBA{255, 255, 255, 255};
        ++editStrokeAppliedCount_;
        return true;
    };

    if (editStrokeTarget_ == EditStrokeTargetKind::None) {
        if (deleteCustomSpriteAtTile(tile.posX, tile.posY)) {
            editStrokeTarget_ = EditStrokeTargetKind::CustomSprite;
            lastStrokeTile_ = clampedTile;
            SetFeedback(std::string(PickLangText(language_, "Sprite eliminado.", "Sprite deleted.")), true);
            return true;
        }
        if (deleteWallAtCursor()) {
            editStrokeTarget_ = EditStrokeTargetKind::Wall;
            SetFeedback(std::string(PickLangText(language_, "Pared demolida.", "Wall demolished.")), true);
            return true;
        }
        if (clearFloorTileAt(tile.posX, tile.posY)) {
            editStrokeTarget_ = EditStrokeTargetKind::FloorTile;
            lastStrokeTile_ = clampedTile;
            SetFeedback(std::string(PickLangText(language_, "Baldosa eliminada.", "Floor tile cleared.")), true);
            return true;
        }
        if (removeFloorCellAt(tile.posX, tile.posY)) {
            editStrokeTarget_ = EditStrokeTargetKind::FloorCell;
            lastStrokeTile_ = clampedTile;
            SetFeedback(std::string(PickLangText(language_, "Celda de piso quitada.", "Floor cell removed.")), true);
            return true;
        }
        return false;
    }

    if (editStrokeTarget_ == EditStrokeTargetKind::Wall) {
        if (deleteWallAtCursor()) {
            SetFeedback(std::string(PickLangText(language_, "Pared demolida.", "Wall demolished.")), true);
            return true;
        }
        return false;
    }

    if (editStrokeTarget_ == EditStrokeTargetKind::CustomSprite) {
        const PointInt prevTile = (lastStrokeTile_.posX >= 0) ? lastStrokeTile_ : clampedTile;
        lastStrokeTile_ = clampedTile;
        bool changed = false;
        ForEachGridTileOnLine(prevTile, clampedTile, [&](const int tileU, const int tileV) {
            if (deleteCustomSpriteAtTile(tileU, tileV)) {
                changed = true;
            }
        });
        if (changed) {
            SetFeedback(std::string(PickLangText(language_, "Sprite eliminado.", "Sprite deleted.")), true);
        }
        return changed;
    }

    if (editStrokeTarget_ == EditStrokeTargetKind::FloorTile) {
        const PointInt prevTile = (lastStrokeTile_.posX >= 0) ? lastStrokeTile_ : clampedTile;
        lastStrokeTile_ = clampedTile;
        bool changed = false;
        ForEachGridTileOnLine(prevTile, clampedTile, [&](const int tileU, const int tileV) {
            if (clearFloorTileAt(tileU, tileV)) {
                changed = true;
            }
        });
        if (changed) {
            SetFeedback(std::string(PickLangText(language_, "Baldosa eliminada.", "Floor tile cleared.")), true);
        }
        return changed;
    }

    if (editStrokeTarget_ == EditStrokeTargetKind::FloorCell) {
        const PointInt prevTile = (lastStrokeTile_.posX >= 0) ? lastStrokeTile_ : clampedTile;
        lastStrokeTile_ = clampedTile;
        bool changed = false;
        ForEachGridTileOnLine(prevTile, clampedTile, [&](const int tileU, const int tileV) {
            if (removeFloorCellAt(tileU, tileV)) {
                changed = true;
            }
        });
        if (changed) {
            SetFeedback(std::string(PickLangText(language_, "Celda de piso quitada.", "Floor cell removed.")), true);
        }
        return changed;
    }

    return false;
}

bool SupportGame::ColorBuilderElementAt(const int roomOffsetX,
                                        const int roomOffsetY,
                                        const int pickedBuiltInObjectKind,
                                        const bool isDragContinuation) {
    const ColorRGBA activeTint = GetSelectedBuilderColor();
    const PointInt tile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const PointInt clampedTile{
        std::clamp(tile.posX, 0, homeGridWidth_ - 1),
        std::clamp(tile.posY, 0, homeGridDepth_ - 1)};

    auto colorsEqual = [](const ColorRGBA lhs, const ColorRGBA rhs) noexcept {
        return lhs.red == rhs.red && lhs.green == rhs.green &&
               lhs.blue == rhs.blue && lhs.alpha == rhs.alpha;
    };

    auto tintCustomSpriteAtTile = [&](const int tileU, const int tileV) -> bool {
        const int customIdx = FindCustomSpriteObjectAtTile(tileU, tileV);
        if (customIdx < 0) {
            return false;
        }
        auto& spriteRef = customSpriteObjects_[static_cast<std::size_t>(customIdx)];
        if (colorsEqual(spriteRef.tintColor, activeTint)) {
            return false;
        }
        spriteRef.tintColor = activeTint;
        selectedCustomObjectIndex_ = customIdx;
        ++editStrokeAppliedCount_;
        return true;
    };

    auto tintBuiltInObject = [&]() -> bool {
        if (pickedBuiltInObjectKind < 0 ||
            static_cast<std::size_t>(pickedBuiltInObjectKind) >= kHomePlacementCount) {
            return false;
        }
        ColorRGBA& tintRef = homeObjectTints_[static_cast<std::size_t>(pickedBuiltInObjectKind)];
        if (colorsEqual(tintRef, activeTint)) {
            return false;
        }
        tintRef = activeTint;
        lastEditedObject_ = pickedBuiltInObjectKind;
        ++editStrokeAppliedCount_;
        return true;
    };

    auto tintWallAtCursor = [&]() -> bool {
        const HomeWallEdgeTarget targetWall = FindBestWallEdgeAt(roomOffsetX, roomOffsetY, true, false);
        if (!targetWall.isValid || targetWall.edgeIndex < 0 || targetWall.spanIndex < 0) {
            return false;
        }
        auto& wallGrid = targetWall.isVerticalV ? homeWallsV_ : homeWallsU_;
        const auto edgeIdx = static_cast<std::size_t>(targetWall.edgeIndex);
        const auto spanIdx = static_cast<std::size_t>(targetWall.spanIndex);
        if (edgeIdx >= wallGrid.size() || spanIdx >= wallGrid[edgeIdx].size()) {
            return false;
        }
        HomeWallSegment& segRef = wallGrid[edgeIdx][spanIdx];
        if (segRef.kind == WallSegmentKind::None) {
            return false;
        }
        if (colorsEqual(segRef.wallTint, activeTint) && colorsEqual(segRef.wallpaperTint, activeTint)) {
            return false;
        }
        segRef.wallTint = activeTint;
        segRef.wallpaperTint = activeTint;
        lastStrokeEdge_ = targetWall;
        ++editStrokeAppliedCount_;
        return true;
    };

    auto tintFloorTileAt = [&](const int tileU, const int tileV) -> bool {
        const auto u = static_cast<std::size_t>(std::clamp(tileU, 0, homeGridWidth_ - 1));
        const auto v = static_cast<std::size_t>(std::clamp(tileV, 0, homeGridDepth_ - 1));
        if (colorsEqual(homeTileTints_[u][v], activeTint)) {
            return false;
        }
        homeTileTints_[u][v] = activeTint;
        ++editStrokeAppliedCount_;
        return true;
    };

    if (editStrokeTarget_ == EditStrokeTargetKind::None) {
        if (FindCustomSpriteObjectAtTile(tile.posX, tile.posY) >= 0) {
            editStrokeTarget_ = EditStrokeTargetKind::CustomSprite;
            lastStrokeTile_ = clampedTile;
            if (tintCustomSpriteAtTile(tile.posX, tile.posY)) {
                SetFeedback(std::string(PickLangText(language_, "Color aplicado al sprite!", "Color applied to sprite!")), true);
                return true;
            }
            return false;
        }
        if (pickedBuiltInObjectKind >= 0 &&
            static_cast<std::size_t>(pickedBuiltInObjectKind) < kHomePlacementCount) {
            editStrokeTarget_ = EditStrokeTargetKind::BuiltInObject;
            if (tintBuiltInObject()) {
                SetFeedback(std::string(PickLangText(language_, "Color aplicado al objeto!", "Color applied to object!")), true);
                return true;
            }
            return false;
        }
        const HomeWallEdgeTarget hitWall = FindBestWallEdgeAt(roomOffsetX, roomOffsetY, true, false);
        if (hitWall.isValid) {
            editStrokeTarget_ = EditStrokeTargetKind::Wall;
            if (tintWallAtCursor()) {
                SetFeedback(std::string(PickLangText(language_, "Color aplicado a la pared!", "Color applied to wall!")), true);
                return true;
            }
            return false;
        }
        editStrokeTarget_ = EditStrokeTargetKind::FloorTile;
        lastStrokeTile_ = clampedTile;
        if (tintFloorTileAt(clampedTile.posX, clampedTile.posY)) {
            SetFeedback(std::string(PickLangText(language_, "Color aplicado al suelo!", "Color applied to floor!")), true);
            return true;
        }
        return false;
    }

    (void)isDragContinuation;
    if (editStrokeTarget_ == EditStrokeTargetKind::Wall) {
        if (tintWallAtCursor()) {
            SetFeedback(std::string(PickLangText(language_, "Color aplicado a la pared!", "Color applied to wall!")), true);
            return true;
        }
        return false;
    }
    if (editStrokeTarget_ == EditStrokeTargetKind::BuiltInObject) {
        if (tintBuiltInObject()) {
            SetFeedback(std::string(PickLangText(language_, "Color aplicado al objeto!", "Color applied to object!")), true);
            return true;
        }
        return false;
    }
    if (editStrokeTarget_ == EditStrokeTargetKind::CustomSprite) {
        const PointInt prevTile = (lastStrokeTile_.posX >= 0) ? lastStrokeTile_ : clampedTile;
        lastStrokeTile_ = clampedTile;
        bool changed = false;
        ForEachGridTileOnLine(prevTile, clampedTile, [&](const int tileU, const int tileV) {
            if (tintCustomSpriteAtTile(tileU, tileV)) {
                changed = true;
            }
        });
        if (changed) {
            SetFeedback(std::string(PickLangText(language_, "Color aplicado al sprite!", "Color applied to sprite!")), true);
        }
        return changed;
    }
    if (editStrokeTarget_ == EditStrokeTargetKind::FloorTile) {
        const PointInt prevTile = (lastStrokeTile_.posX >= 0) ? lastStrokeTile_ : clampedTile;
        lastStrokeTile_ = clampedTile;
        bool changed = false;
        ForEachGridTileOnLine(prevTile, clampedTile, [&](const int tileU, const int tileV) {
            if (tintFloorTileAt(tileU, tileV)) {
                changed = true;
            }
        });
        if (changed) {
            SetFeedback(std::string(PickLangText(language_, "Color aplicado al suelo!", "Color applied to floor!")), true);
        }
        return changed;
    }
    return false;
}

void SupportGame::ContinueEditToolStrokeAt(const int roomOffsetX,
                                           const int roomOffsetY,
                                           const int pickedBuiltInObjectKind) {
    if (!hasActiveEditToolStroke_ || !isHomeEditMode_) {
        return;
    }
    const bool isDragContinuation = (editStrokeTarget_ != EditStrokeTargetKind::None);
    if (activeEditTool_ == BuilderEditTool::Delete) {
        (void)DeleteBuilderElementAtTileOrWall(roomOffsetX, roomOffsetY, isDragContinuation);
    } else if (activeEditTool_ == BuilderEditTool::ColorTint) {
        (void)ColorBuilderElementAt(roomOffsetX, roomOffsetY, pickedBuiltInObjectKind, isDragContinuation);
    }
}

void SupportGame::EndEditToolStroke() {
    if (!hasActiveEditToolStroke_) {
        return;
    }
    const int appliedCount = editStrokeAppliedCount_;
    const EditStrokeTargetKind targetKind = editStrokeTarget_;
    hasActiveEditToolStroke_ = false;
    editStrokeTarget_ = EditStrokeTargetKind::None;
    editStrokeAppliedCount_ = 0;

    if (appliedCount > 0) {
        if (activeEditTool_ == BuilderEditTool::Delete) {
            CommitImmediateRoomCommand(paintStrokeBeforeState_, "Delete Stroke");
            if (appliedCount > 1) {
                if (targetKind == EditStrokeTargetKind::Wall) {
                    SetFeedback(std::to_string(appliedCount) +
                                    std::string(PickLangText(language_, " paredes demolidas.", " walls demolished.")),
                                true);
                } else if (targetKind == EditStrokeTargetKind::FloorTile) {
                    SetFeedback(std::to_string(appliedCount) +
                                    std::string(PickLangText(language_, " baldosas eliminadas.", " floor tiles cleared.")),
                                true);
                } else if (targetKind == EditStrokeTargetKind::FloorCell) {
                    SetFeedback(std::to_string(appliedCount) +
                                    std::string(PickLangText(language_, " celdas quitadas.", " floor cells removed.")),
                                true);
                } else if (targetKind == EditStrokeTargetKind::CustomSprite) {
                    SetFeedback(std::to_string(appliedCount) +
                                    std::string(PickLangText(language_, " sprites eliminados.", " sprites deleted.")),
                                true);
                }
            }
        } else if (activeEditTool_ == BuilderEditTool::ColorTint) {
            CommitImmediateRoomCommand(paintStrokeBeforeState_, "Color Stroke");
            if (appliedCount > 1) {
                SetFeedback(std::string(PickLangText(language_, "Color aplicado (", "Color applied (")) +
                                std::to_string(appliedCount) + ").",
                            true);
            }
        }
    }
}

bool SupportGame::UndoRoomCommand() {
    if (undoStack_.empty()) {
        SetFeedback(std::string(PickLangText(language_, "Nada que deshacer.", "Nothing to undo.")), false);
        return false;
    }
    RoomEditCommand cmd = std::move(undoStack_.back());
    undoStack_.pop_back();
    ApplyRoomSceneData(cmd.beforeState);
    redoStack_.push_back(std::move(cmd));
    SetFeedback(std::string(PickLangText(language_, "Deshacer aplicado.", "Undo applied.")), true);
    return true;
}

bool SupportGame::RedoRoomCommand() {
    if (redoStack_.empty()) {
        SetFeedback(std::string(PickLangText(language_, "Nada que rehacer.", "Nothing to redo.")), false);
        return false;
    }
    RoomEditCommand cmd = std::move(redoStack_.back());
    redoStack_.pop_back();
    ApplyRoomSceneData(cmd.afterState);
    undoStack_.push_back(std::move(cmd));
    SetFeedback(std::string(PickLangText(language_, "Rehacer aplicado.", "Redo applied.")), true);
    return true;
}

void SupportGame::SelectBuilderEditTool(const BuilderEditTool editTool) noexcept {
    activeEditTool_ = editTool;
    if (screenState_ == GameScreenState::RoomBuilder) {
        isHomeEditMode_ = true;
        isHomeBuildMode_ = false;
        selectedEditObject_ = -1;
        hasWallDragLine_ = false;
        hasActivePaintStroke_ = false;
        hasActiveEditToolStroke_ = false;
        editStrokeTarget_ = EditStrokeTargetKind::None;
        editStrokeAppliedCount_ = 0;
    }
}

void SupportGame::SelectBuilderColorSwatch(const int swatchIndex) noexcept {
    selectedColorSwatchIndex_ = std::clamp(
        swatchIndex, 0, static_cast<int>(kBuilderColorSwatches.size()) - 1);
}

int SupportGame::FindCustomSpriteObjectAtTile(const int tileU, const int tileV) const noexcept {
    for (int idx = static_cast<int>(customSpriteObjects_.size()) - 1; idx >= 0; --idx) {
        const CustomSpriteObjectPlacement& entry = customSpriteObjects_[static_cast<std::size_t>(idx)];
        if (entry.tileU == tileU && entry.tileV == tileV) {
            return idx;
        }
    }
    return -1;
}

void SupportGame::SampleEyedropperAt(const int roomOffsetX, const int roomOffsetY,
                                     const int pickedBuiltInObjectKind) {
    const PointInt tile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const int customIdx = FindCustomSpriteObjectAtTile(tile.posX, tile.posY);
    auto matchSwatchIndex = [&](const ColorRGBA targetColor) {
        selectedColorSwatchIndex_ = 0;
        for (std::size_t idx = 0; idx < kBuilderColorSwatches.size(); ++idx) {
            const ColorRGBA sw = kBuilderColorSwatches[idx];
            if (sw.red == targetColor.red && sw.green == targetColor.green &&
                sw.blue == targetColor.blue && sw.alpha == targetColor.alpha) {
                selectedColorSwatchIndex_ = static_cast<int>(idx);
                break;
            }
        }
    };

    if (customIdx >= 0) {
        const CustomSpriteObjectPlacement& obj = customSpriteObjects_[static_cast<std::size_t>(customIdx)];
        selectedCustomObjectIndex_ = customIdx;
        selectedCustomSpriteId_ = obj.spriteId;
        selectedCustomSpriteTarget_ = CustomSpriteApplyTarget::FreeObject;
        homeBuildCategory_ = HomeBuildCategory::CustomSprites;
        matchSwatchIndex(obj.tintColor);
        SetFeedback(std::string(PickLangText(language_, "Gotero: Sprite de objeto copiado!", "Eyedropper: Sprite object sampled!")), true);
        return;
    }

    if (pickedBuiltInObjectKind >= 0 && static_cast<std::size_t>(pickedBuiltInObjectKind) < kHomePlacementCount) {
        lastEditedObject_ = pickedBuiltInObjectKind;
        matchSwatchIndex(homeObjectTints_[static_cast<std::size_t>(pickedBuiltInObjectKind)]);
        const int objSprite = homeObjectCustomSprites_[static_cast<std::size_t>(pickedBuiltInObjectKind)];
        if (objSprite > 0) {
            selectedCustomSpriteId_ = objSprite;
            selectedCustomSpriteTarget_ = CustomSpriteApplyTarget::ReplaceHomeObject;
            homeBuildCategory_ = HomeBuildCategory::CustomSprites;
        }
        SetFeedback(std::string(PickLangText(language_, "Gotero: Color/sprite de objeto copiado!", "Eyedropper: Object color/sprite sampled!")), true);
        return;
    }

    // Check floor tile sprite/material + tint
    const int tileU = std::clamp(tile.posX, 0, homeGridWidth_ - 1);
    const int tileV = std::clamp(tile.posY, 0, homeGridDepth_ - 1);
    matchSwatchIndex(homeTileTints_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)]);
    const int tileSprite = homeCustomTileSprites_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
    if (tileSprite > 0) {
        selectedCustomSpriteId_ = tileSprite;
        selectedCustomSpriteTarget_ = CustomSpriteApplyTarget::FloorTile;
        homeBuildCategory_ = HomeBuildCategory::CustomSprites;
    } else {
        selectedTileFloor_ = homeTileFloors_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)];
        homeBuildCategory_ = HomeBuildCategory::FloorTiles;
    }
    SetFeedback(std::string(PickLangText(language_, "Gotero: Baldosa y color copiados!", "Eyedropper: Tile & color sampled!")), true);
}

void SupportGame::ApplyColorToBuilderElementAt(const int roomOffsetX, const int roomOffsetY,
                                               const int pickedBuiltInObjectKind) {
    const ColorRGBA activeTint = GetSelectedBuilderColor();
    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
    const PointInt tile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const int customIdx = FindCustomSpriteObjectAtTile(tile.posX, tile.posY);

    if (customIdx >= 0) {
        customSpriteObjects_[static_cast<std::size_t>(customIdx)].tintColor = activeTint;
        selectedCustomObjectIndex_ = customIdx;
        CommitImmediateRoomCommand(beforeState, "Color Sprite");
        SetFeedback(std::string(PickLangText(language_, "Color aplicado al sprite!", "Color applied to sprite!")), true);
        return;
    }
    if (pickedBuiltInObjectKind >= 0 && static_cast<std::size_t>(pickedBuiltInObjectKind) < kHomePlacementCount) {
        homeObjectTints_[static_cast<std::size_t>(pickedBuiltInObjectKind)] = activeTint;
        lastEditedObject_ = pickedBuiltInObjectKind;
        CommitImmediateRoomCommand(beforeState, "Color Object");
        SetFeedback(std::string(PickLangText(language_, "Color aplicado al objeto!", "Color applied to object!")), true);
        return;
    }

    // Check nearest existing wall edge within 24px before falling back to floor tile
    const HomeWallEdgeTarget targetWall = FindBestWallEdgeAt(roomOffsetX, roomOffsetY, true, false);
    if (targetWall.isValid) {
        auto& wallGrid = targetWall.isVerticalV ? homeWallsV_ : homeWallsU_;
        HomeWallSegment& segRef = wallGrid[static_cast<std::size_t>(targetWall.edgeIndex)]
                                          [static_cast<std::size_t>(targetWall.spanIndex)];
        if (segRef.kind != WallSegmentKind::None) {
            segRef.wallTint = activeTint;
            segRef.wallpaperTint = activeTint;
            CommitImmediateRoomCommand(beforeState, "Color Wall");
            SetFeedback(std::string(PickLangText(language_, "Color aplicado a la pared!", "Color applied to wall!")), true);
            return;
        }
    }

    const int tileU = std::clamp(tile.posX, 0, homeGridWidth_ - 1);
    const int tileV = std::clamp(tile.posY, 0, homeGridDepth_ - 1);
    homeTileTints_[static_cast<std::size_t>(tileU)][static_cast<std::size_t>(tileV)] = activeTint;
    CommitImmediateRoomCommand(beforeState, "Color Tile");
    SetFeedback(std::string(PickLangText(language_, "Color aplicado al suelo!", "Color applied to floor!")), true);
}

bool SupportGame::DispatchBuilderUiHitTarget(const UiHitBox& hitBox, const PointInt canvasPos) {
    // EN: Centralize all room/place builder hit-target actions to eliminate duplication between entrypoints
    // ES: Centraliza las acciones de hit-target del constructor para evitar duplicación entre ejecutables
    switch (hitBox.targetKind) {
        case UiHitTargetKind::FocusBuilderGridWidthX:
            FocusBuilderGridInput(BuilderGridInputField::WidthX);
            return true;
        case UiHitTargetKind::FocusBuilderGridDepthY:
            FocusBuilderGridInput(BuilderGridInputField::DepthY);
            return true;
        case UiHitTargetKind::SelectBuilderObjectCategory:
            SelectBuilderObjectCategory(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::ToggleBuilderGridVisible:
            ToggleBuilderGridVisible();
            return true;
        case UiHitTargetKind::ToggleBuilderFileMenu:
            ToggleBuilderFileMenu();
            return true;
        case UiHitTargetKind::NewBuilderFile:
            CloseBuilderFileMenu();
            NewStandaloneBuilderFile();
            return true;
        case UiHitTargetKind::SaveExternalRoomFile:
            CloseBuilderFileMenu();
            (void)SaveActiveRoomToExternalFile();
            return true;
        case UiHitTargetKind::ReloadExternalRoomFile:
            CloseBuilderFileMenu();
            (void)ReloadActiveRoomFromExternalFile();
            return true;
        case UiHitTargetKind::CycleExternalRoomPlace:
            CycleActiveRoomLocation();
            return true;
        case UiHitTargetKind::ToggleHomeEditBtn:
            ToggleHomeEditMode();
            return true;
        case UiHitTargetKind::ToggleHomeObjectsDrawer:
            ToggleHomeObjectsDrawer();
            return true;
        case UiHitTargetKind::ToggleHomeBuildBtn:
            ToggleHomeBuildMode();
            return true;
        case UiHitTargetKind::ToggleCreativeBuildFree:
            ToggleCreativeBuildFree();
            return true;
        case UiHitTargetKind::HomeZoomInBtn:
            AdjustHomeZoom(0.25F);
            return true;
        case UiHitTargetKind::HomeZoomOutBtn:
            AdjustHomeZoom(-0.25F);
            return true;
        case UiHitTargetKind::RoomSizeDecWidth:
            SetRoomGridSize(homeGridWidth_ - 1, homeGridDepth_);
            return true;
        case UiHitTargetKind::RoomSizeIncWidth:
            SetRoomGridSize(homeGridWidth_ + 1, homeGridDepth_);
            return true;
        case UiHitTargetKind::RoomSizeDecDepth:
            SetRoomGridSize(homeGridWidth_, homeGridDepth_ - 1);
            return true;
        case UiHitTargetKind::RoomSizeIncDepth:
            SetRoomGridSize(homeGridWidth_, homeGridDepth_ + 1);
            return true;
        case UiHitTargetKind::RoomSizeSetPreset:
            SetRoomGridSize(hitBox.payloadValue, hitBox.payloadValue);
            return true;
        case UiHitTargetKind::ToggleRoomOpenArea:
            ToggleRoomOpenArea();
            return true;
        case UiHitTargetKind::ApplyRoomTemplate:
            ApplyRoomPlaceTemplate(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::HomeBuildSelectCategory:
            SelectHomeBuildCategory(static_cast<HomeBuildCategory>(hitBox.payloadValue));
            return true;
        case UiHitTargetKind::HomeBuildSelectTool:
            SelectHomeBuildTool(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::HomeBuildApplyAt: {
            const PointInt roomPoint = CanvasToHomeRoomOffset(
                canvasPos.posX, canvasPos.posY, homeZoomLevel_, GetHomeRoomStageShiftX());
            BeginPaintStroke();
            ContinuePaintStrokeAt(roomPoint.posX, roomPoint.posY);
            return true;
        }
        case UiHitTargetKind::HomeBuildFillAll:
            ApplyHomeBuildFillAll();
            return true;
        case UiHitTargetKind::ImportCustomSpriteFile:
            (void)ImportCustomSpriteWithDialog();
            return true;
        case UiHitTargetKind::RefreshCustomSprites:
            RefreshCustomSprites();
            return true;
        case UiHitTargetKind::SelectCustomSpriteSlot:
            SelectCustomSpriteSlot(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::SelectCustomSpriteTarget:
            SelectCustomSpriteTarget(static_cast<CustomSpriteApplyTarget>(hitBox.payloadValue));
            return true;
        case UiHitTargetKind::SelectPlacedCustomSpriteObject:
            SelectPlacedCustomSpriteObject(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::DeleteCustomSpriteObject:
            DeleteSelectedCustomSpriteObject();
            return true;
        case UiHitTargetKind::BuilderUndo:
            (void)UndoRoomCommand();
            return true;
        case UiHitTargetKind::BuilderRedo:
            (void)RedoRoomCommand();
            return true;
        case UiHitTargetKind::BuilderSelectEditTool:
            SelectBuilderEditTool(static_cast<BuilderEditTool>(hitBox.payloadValue));
            return true;
        case UiHitTargetKind::BuilderSelectColorSwap:
            SelectBuilderColorSwatch(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::BuilderCopyObject:
            (void)CopySelectedObject();
            return true;
        case UiHitTargetKind::BuilderPasteObject:
            (void)PasteCopiedObject();
            return true;
        case UiHitTargetKind::BuilderDuplicateObject:
            (void)DuplicateSelectedObject();
            return true;
        case UiHitTargetKind::ResetHomeLayoutBtn:
            ResetHomePlacements();
            return true;
        case UiHitTargetKind::BuilderSelectCatalogObject:
        case UiHitTargetKind::HomeInteractObject:
            InteractWithHomeObject(hitBox.payloadValue);
            return true;
        case UiHitTargetKind::HomeEditPlaceAt: {
            const PointInt roomPoint = CanvasToHomeRoomOffset(
                canvasPos.posX, canvasPos.posY, homeZoomLevel_, GetHomeRoomStageShiftX());
            PlaceHeldHomeObject(roomPoint.posX, roomPoint.posY);
            return true;
        }
        case UiHitTargetKind::RotateHeldHomeObject:
            RotateHeldHomeObject();
            return true;
        case UiHitTargetKind::BringHomeObjectForward:
            AdjustHeldHomeObjectLayer(1);
            return true;
        case UiHitTargetKind::SendHomeObjectBackward:
            AdjustHeldHomeObjectLayer(-1);
            return true;
        default:
            return false;
    }
}

void SupportGame::ApplyBuilderEditToolAt(const int roomOffsetX, const int roomOffsetY,
                                         const int pickedBuiltInObjectKind) {
    const PointInt tile = RoomOffsetToIsoTile(roomOffsetX, roomOffsetY, homeGridWidth_, homeGridDepth_);
    const int customIdx = FindCustomSpriteObjectAtTile(tile.posX, tile.posY);

    switch (activeEditTool_) {
        case BuilderEditTool::Eyedropper:
            SampleEyedropperAt(roomOffsetX, roomOffsetY, pickedBuiltInObjectKind);
            return;
        case BuilderEditTool::ColorTint:
            ApplyColorToBuilderElementAt(roomOffsetX, roomOffsetY, pickedBuiltInObjectKind);
            return;
        case BuilderEditTool::Rotate:
            if (customIdx >= 0) {
                selectedCustomObjectIndex_ = customIdx;
                selectedEditObject_ = -1;
                RotateHeldHomeObject();
            } else if (pickedBuiltInObjectKind >= 0) {
                selectedEditObject_ = pickedBuiltInObjectKind;
                selectedCustomObjectIndex_ = -1;
                RotateHeldHomeObject();
                selectedEditObject_ = -1;
            }
            return;
        case BuilderEditTool::Delete: {
            if (customIdx >= 0) {
                selectedCustomObjectIndex_ = customIdx;
                DeleteSelectedCustomSpriteObject();
                return;
            }
            const HomeWallEdgeTarget targetWall = FindBestWallEdgeAt(roomOffsetX, roomOffsetY, true, false);
            if (targetWall.isValid && targetWall.edgeIndex >= 0 && targetWall.spanIndex >= 0) {
                auto& wallGrid = targetWall.isVerticalV ? homeWallsV_ : homeWallsU_;
                const auto edgeIdx = static_cast<std::size_t>(targetWall.edgeIndex);
                const auto spanIdx = static_cast<std::size_t>(targetWall.spanIndex);
                if (edgeIdx < wallGrid.size() && spanIdx < wallGrid[edgeIdx].size()) {
                    HomeWallSegment& segRef = wallGrid[edgeIdx][spanIdx];
                    if (segRef.kind != WallSegmentKind::None) {
                        const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
                        segRef = HomeWallSegment{};
                        CommitImmediateRoomCommand(beforeState, "Delete Wall");
                        SetFeedback(std::string(PickLangText(language_, "Pared demolida.", "Wall demolished.")), true);
                        return;
                    }
                }
            }
            if (tile.posX >= 0 && tile.posX < homeGridWidth_ &&
                tile.posY >= 0 && tile.posY < homeGridDepth_) {
                const auto tileU = static_cast<std::size_t>(tile.posX);
                const auto tileV = static_cast<std::size_t>(tile.posY);
                if (homeTileFloors_[tileU][tileV] != TileFloorKind::InheritGlobal ||
                    homeCustomTileSprites_[tileU][tileV] != 0) {
                    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
                    homeTileFloors_[tileU][tileV] = TileFloorKind::InheritGlobal;
                    homeCustomTileSprites_[tileU][tileV] = 0;
                    CommitImmediateRoomCommand(beforeState, "Clear Floor Tile");
                    SetFeedback(std::string(PickLangText(language_, "Baldosa eliminada.", "Floor tile cleared.")), true);
                }
            }
            return;
        }
        case BuilderEditTool::Move:
            if (selectedEditObject_ >= 0 || selectedCustomObjectIndex_ >= 0) {
                PlaceHeldHomeObject(roomOffsetX, roomOffsetY);
                selectedCustomObjectIndex_ = -1;
            } else if (customIdx >= 0) {
                selectedCustomObjectIndex_ = customIdx;
                SetFeedback(std::string(PickLangText(language_,
                    "Sprite seleccionado: haz clic en otra celda para moverlo.",
                    "Sprite selected: click another tile to move it.")), true);
            } else if (pickedBuiltInObjectKind >= 0) {
                InteractWithHomeObject(pickedBuiltInObjectKind);
            }
            return;
    }
}

bool SupportGame::CopySelectedObject() {
    if (selectedCustomObjectIndex_ >= 0 &&
        selectedCustomObjectIndex_ < static_cast<int>(customSpriteObjects_.size())) {
        objectClipboard_ = ObjectClipboardEntry{};
        objectClipboard_.valid = true;
        objectClipboard_.isCustomSprite = true;
        objectClipboard_.customData = customSpriteObjects_[static_cast<std::size_t>(selectedCustomObjectIndex_)];
        SetFeedback(std::string(PickLangText(language_, "Sprite copiado al portapapeles!", "Sprite copied to clipboard!")), true);
        return true;
    }
    const int targetIdx = (selectedEditObject_ >= 0) ? selectedEditObject_ : lastEditedObject_;
    if (targetIdx >= 0 && static_cast<std::size_t>(targetIdx) < kHomePlacementCount) {
        const int customSprite = homeObjectCustomSprites_[static_cast<std::size_t>(targetIdx)];
        if (customSprite > 0) {
            objectClipboard_ = ObjectClipboardEntry{};
            objectClipboard_.valid = true;
            objectClipboard_.isCustomSprite = true;
            objectClipboard_.customData.spriteId = customSprite;
            objectClipboard_.customData.tileU = homePlacements_[static_cast<std::size_t>(targetIdx)].tileU;
            objectClipboard_.customData.tileV = homePlacements_[static_cast<std::size_t>(targetIdx)].tileV;
            objectClipboard_.customData.rotationStep = homePlacements_[static_cast<std::size_t>(targetIdx)].rotationStep;
            objectClipboard_.customData.tintColor = homeObjectTints_[static_cast<std::size_t>(targetIdx)];
            SetFeedback(std::string(PickLangText(language_, "Objeto copiado!", "Object copied!")), true);
            return true;
        }
    }
    SetFeedback(std::string(PickLangText(language_,
        "Selecciona un sprite u objeto para copiar.",
        "Select a sprite or object to copy.")), false);
    return false;
}

bool SupportGame::PasteCopiedObject() {
    if (!objectClipboard_.valid || !objectClipboard_.isCustomSprite) {
        SetFeedback(std::string(PickLangText(language_, "Portapapeles vacío.", "Clipboard empty.")), false);
        return false;
    }
    const IsoRoomSceneData beforeState = CaptureActiveRoomSceneData();
    CustomSpriteObjectPlacement pasted = objectClipboard_.customData;
    pasted.tileU = std::clamp(pasted.tileU + 1, 0, homeGridWidth_ - 1);
    pasted.tileV = std::clamp(pasted.tileV, 0, homeGridDepth_ - 1);
    customSpriteObjects_.push_back(pasted);
    selectedCustomObjectIndex_ = static_cast<int>(customSpriteObjects_.size()) - 1;
    CommitImmediateRoomCommand(beforeState, "Paste Object");
    SetFeedback(std::string(PickLangText(language_, "Objeto pegado!", "Object pasted!")), true);
    return true;
}

bool SupportGame::DuplicateSelectedObject() {
    if (!CopySelectedObject()) {
        return false;
    }
    return PasteCopiedObject();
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
    TransitionToScreen(GameScreenState::VisualDialogue);
}

void SupportGame::AdvanceOrSkipDialogue() {
    if (screenState_ != GameScreenState::VisualDialogue) {
        return;
    }
    if (!dialogueEngine_.AdvanceOrSkipLine(language_)) {
        PopWindow();
    }
}

void SupportGame::SkipEntireDialogue() {
    if (screenState_ != GameScreenState::VisualDialogue) {
        return;
    }
    dialogueEngine_.SkipAll();
    PopWindow();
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
        PopWindow();
    }
}

void SupportGame::OpenHomeShop() {
    if (screenState_ != GameScreenState::HomeShop) {
        shopReturnState_ = screenState_;
        ClearShopPreview();
        PushWindow(GameScreenState::HomeShop);
    }
}

void SupportGame::CloseHomeShop() {
    if (screenState_ == GameScreenState::HomeShop) {
        ClearShopPreview();
        PopWindow();
    }
}

void SupportGame::OpenNewGameMenu() {
    TransitionToScreen(GameScreenState::NewGameMenu);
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
    TransitionToScreen(GameScreenState::PlayingShift);
    SetFeedback(std::string(PickLangText(language_, "Partida Rápida (Modo Infinito) - Fuera de línea",
                                         "Quick Match (Endless Mode) - Offline")), true);
}

void SupportGame::OpenCreationMode() {
    TransitionToScreen(GameScreenState::CreationMode);
}

void SupportGame::OpenOptionsMenu() {
    TransitionToScreen(GameScreenState::OptionsMenu);
}

void SupportGame::LogOutSupportSession() {
    if (isPhoneCallActive_) {
        EndPhoneCall();
    }
    if (isEndlessMode_) {
        isEndlessMode_ = false;
        isSupportOnline_ = false;
        TransitionToScreen(GameScreenState::TitleScreen);
        feedbackBanner_.clear();
        return;
    }
    isSupportOnline_ = false;
    homeReturnState_ = GameScreenState::TitleScreen;
    TransitionToScreen(GameScreenState::PcDesktop);
    SetFeedback(std::string(isClockedInToday_
        ? PickLangText(language_, "Sesión cerrada. Sigues MARCADO en LoG (marca salida al terminar).",
                       "Session closed. You are still CLOCKED IN on LoG.")
        : PickLangText(language_, "Sesión de soporte cerrada. Regresaste al escritorio del PC.",
                       "Support session closed. Returned to PC Desktop.")), true);
}

void SupportGame::OpenPcDesktop() {
    TransitionToScreen(GameScreenState::PcDesktop);
    powerOffPromptOpen_ = false;
    feedbackBanner_.clear();
}

void SupportGame::PowerOffPcToHome() {
    powerOffPromptOpen_ = false;
    if (screenState_ == GameScreenState::PcDesktop) {
        TransitionToScreen(GameScreenState::PlayerHome);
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
        TransitionToScreen(GameScreenState::PlayingShift);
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
            } else if (targetFps_ == 120) {
                targetFps_ = 144;
            } else {
                targetFps_ = 30;
            }
            SetFeedback(std::to_string(targetFps_) + " FPS", true);
            break;
        case SystemOptionKind::VideoAspectMode:
            if (videoAspectMode_ == VideoAspectMode::FillWindow) {
                videoAspectMode_ = VideoAspectMode::Keep16x9;
                SetFeedback(std::string(PickLangText(language_, "Aspecto: Mantener 16:9", "Aspect: Keep 16:9")), true);
            } else if (videoAspectMode_ == VideoAspectMode::Keep16x9) {
                videoAspectMode_ = VideoAspectMode::PixelPerfect;
                SetFeedback(std::string(PickLangText(language_, "Aspecto: Pixel Perfect 1:1", "Aspect: Pixel Perfect 1:1")), true);
            } else {
                videoAspectMode_ = VideoAspectMode::FillWindow;
                SetFeedback(std::string(PickLangText(language_, "Aspecto: Llenar Ventana", "Aspect: Fill Window")), true);
            }
            break;
        case SystemOptionKind::VideoFilterMode:
            smoothVideoFilter_ = !smoothVideoFilter_;
            SetFeedback(std::string(smoothVideoFilter_
                ? PickLangText(language_, "Filtro de video: Suave (Bilineal)", "Video filter: Smooth (Bilinear)")
                : PickLangText(language_, "Filtro de video: Pixel-Art Nitido", "Video filter: Crisp Pixel-Art")), true);
            break;
        case SystemOptionKind::VSyncEnabled:
            vsyncEnabled_ = !vsyncEnabled_;
            SetFeedback(std::string(vsyncEnabled_
                ? PickLangText(language_, "VSync activado", "VSync enabled")
                : PickLangText(language_, "VSync desactivado", "VSync disabled")), true);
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
        if (IsStandaloneBuilder()) {
            if (normalizedKind >= 0 && normalizedKind < static_cast<int>(kHomeItemCount)) {
                ownedHomeItems_[static_cast<std::size_t>(normalizedKind)] = true;
            } else if (normalizedKind == kHomePlacementLaptop || normalizedKind == kHomePlacementChair) {
                builderShowLaptopChair_ = true;
            }
        }
        if (selectedEditObject_ == normalizedKind) {
            selectedEditObject_ = -1;
            SetFeedback("Objeto colocado!", true);
            return;
        }
        selectedEditObject_ = std::clamp(normalizedKind, 0, static_cast<int>(kHomePlacementCount) - 1);
        lastEditedObject_ = selectedEditObject_;
        activeEditTool_ = BuilderEditTool::Move;
        SetFeedback(std::string(PickLangText(language_,
            "Mueve con el mouse, presiona R para rotar y clic para colocar.",
            "Move with mouse, press R to rotate and click to place.")), true);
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
    shopPreviewItemKind_ = -1;
    SetFeedback(std::string(PickLangText(language_, "Comprado: ", "Purchased: ")) +
                    std::string(PickLangText(language_, catalogEntry.itemTitle, catalogEntry.itemTitleEn)) + "!",
                true);
    return true;
}

void SupportGame::SelectShopPreviewItem(const HomeItemKind itemKind) noexcept {
    shopPreviewItemKind_ = static_cast<int>(itemKind);
    shopPreviewFloorStyle_ = -1;
}

void SupportGame::SelectShopPreviewFloor(const FloorStyleKind floorStyle) noexcept {
    shopPreviewFloorStyle_ = static_cast<int>(floorStyle);
    shopPreviewItemKind_ = -1;
}

void SupportGame::ClearShopPreview() noexcept {
    shopPreviewItemKind_ = -1;
    shopPreviewFloorStyle_ = -1;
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
    ClearShopPreview();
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
    playerHomeSceneData_ = CaptureActiveRoomSceneData();
    TransitionToScreen(GameScreenState::PlayerHome);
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
    playerHomeSceneData_ = CaptureActiveRoomSceneData();
    TransitionToScreen(GameScreenState::PlayerHome);
    SetFeedback(std::string(PickLangText(language_, "Clic en tu PC/Laptop para marcar entrada en LoG!",
                                         "Click your PC/Laptop to clock in on LoG!")), true);
}

void SupportGame::OpenLoGFromHome() {
    if (screenState_ != GameScreenState::PlayerHome &&
        screenState_ != GameScreenState::PcDesktop &&
        screenState_ != GameScreenState::CityMap) {
        return;
    }
    mapCamera_.ConfigureViewport(
        GetInspectorMapRect(),
        static_cast<float>(MapEngine::kMapGridWidth),
        static_cast<float>(MapEngine::kMapGridHeight));
    mapCamera_.ResetView();
    logUsernameInput_.clear();
    logPinInput_.clear();
    logFocusedField_ = 0;
    TransitionToScreen(GameScreenState::LoGClockIn);
    feedbackBanner_.clear();
}

void SupportGame::CloseLoGToHome() {
    if (screenState_ == GameScreenState::LoGClockIn ||
        screenState_ == GameScreenState::LoGDashboard) {
        TransitionToScreen(GameScreenState::PcDesktop);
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
        TransitionToScreen(GameScreenState::PcDesktop);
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
        TransitionToScreen(GameScreenState::LoGDashboard);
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

void SupportGame::SetSopSelectedVertical(const int verticalIndex) noexcept {
    sopSelectedVertical_ = std::clamp(verticalIndex, 0, 3);
    sopSelectedCase_ = 0;
}

void SupportGame::SetSopSelectedCase(const int caseIndex) noexcept {
    sopSelectedCase_ = std::max(0, caseIndex);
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
        TransitionToScreen(GameScreenState::Paused);
    } else if (screenState_ == GameScreenState::Paused) {
        TransitionToScreen(GameScreenState::PlayingShift);
    }
}

void SupportGame::ReturnToMainMenu() {
    TransitionToScreen(isStoryModeActive_
        ? GameScreenState::StoryMode
        : GameScreenState::FreeModeSetup);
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
        PushWindow(GameScreenState::SaveSlots);
    }
}

void SupportGame::CloseSaveSlots() {
    if (screenState_ == GameScreenState::SaveSlots) {
        PopWindow();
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
        targetScreen == GameScreenState::StoryMode ||
        targetScreen == GameScreenState::RoomBuilder) {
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
    const IsoRoomSceneData homeData = (screenState_ == GameScreenState::PlayerHome)
        ? CaptureActiveRoomSceneData()
        : playerHomeSceneData_;
    snapshot.equippedFloor = homeData.equippedFloor;
    snapshot.ownedHomeItems = homeData.ownedItems;
    snapshot.ownedFloors = ownedFloors_;
    snapshot.homePlacements = homeData.placements;
    snapshot.homeGridWidth = homeData.gridWidth;
    snapshot.homeGridDepth = homeData.gridDepth;
    snapshot.homeIsOpenArea = homeData.isOpenArea;
    snapshot.homeTileFloors = homeData.tileFloors;
    snapshot.homeWallsU = homeData.wallsU;
    snapshot.homeWallsV = homeData.wallsV;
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
    homeGridWidth_ = std::clamp(snapshot.homeGridWidth, kMinHomeGridTiles, kMaxHomeGridTiles);
    homeGridDepth_ = std::clamp(snapshot.homeGridDepth, kMinHomeGridTiles, kMaxHomeGridTiles);
    isRoomOpenArea_ = snapshot.homeIsOpenArea;
    if (snapshot.hasCustomConstruction) {
        homeTileFloors_ = snapshot.homeTileFloors;
        homeWallsU_ = snapshot.homeWallsU;
        homeWallsV_ = snapshot.homeWallsV;
    } else {
        ResetHomeConstruction();
    }
    activeRoomLocation_ = CityLocationKind::PlayerHome;
    activeRoomTitleEs_ = "Mi Casa";
    activeRoomTitleEn_ = "My Home";
    playerHomeSceneData_ = CaptureActiveRoomSceneData();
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
    // EN: Never allow loading a save slot to drop into RoomBuilder or CityLocationView as a side effect
    // ES: Nunca permitir que cargar una partida entre a RoomBuilder o CityLocationView por efecto colateral
    GameScreenState safeResumeScreen = snapshot.resumeScreenState;
    if (safeResumeScreen == GameScreenState::RoomBuilder ||
        safeResumeScreen == GameScreenState::CityLocationView ||
        safeResumeScreen == GameScreenState::CityMap ||
        safeResumeScreen == GameScreenState::SaveSlots) {
        safeResumeScreen = GameScreenState::PlayerHome;
    }
    TransitionToScreen(safeResumeScreen);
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
    TransitionToScreen(GameScreenState::TitleScreen);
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

RectInt SupportGame::GetCityMapRect() const noexcept {
    // EN: Large square map viewport on the left side of the CityMap screen
    // ES: Viewport cuadrado amplio a la izquierda de la pantalla CityMap
    return RectInt{18, 36, 304, 304};
}

bool SupportGame::IsInspectorMapVisible() const noexcept {
    if (gameMode_ != GameMode::Playing) {
        return false;
    }
    return (screenState_ == GameScreenState::CityMap) ||
           (screenState_ == GameScreenState::PlayingShift &&
            activeInspectorTab_ == InspectorTab::MapDispatch &&
            !activeTickets_.empty());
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

        if (screenState_ == GameScreenState::CityMap) {
            const WorldPoint2D worldPos = mapCamera_.ScreenToWorld(posX, posY);
            const float normX = worldPos.worldPosX / static_cast<float>(MapEngine::kMapGridWidth);
            const float normY = worldPos.worldPosY / static_cast<float>(MapEngine::kMapGridHeight);
            constexpr float kHitPadding = 0.008F;
            hasHoveredCityLocation_ = false;
            for (const CityLocationInfo& locInfo : GetCityLocations()) {
                if (normX >= (locInfo.normMinX - kHitPadding) &&
                    normX <= (locInfo.normMinX + locInfo.normWidth + kHitPadding) &&
                    normY >= (locInfo.normMinY - kHitPadding) &&
                    normY <= (locInfo.normMinY + locInfo.normHeight + kHitPadding)) {
                    hoveredCityLocation_ = locInfo.locationKind;
                    hasHoveredCityLocation_ = true;
                    break;
                }
            }
        } else {
            hasHoveredCityLocation_ = false;
        }
    } else {
        mapEngine_.SetHoveredTile(PointInt{-1, -1});
        hasHoveredCityLocation_ = false;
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

    if (screenState_ == GameScreenState::CityMap) {
        const WorldPoint2D worldPos = mapCamera_.ScreenToWorld(posX, posY);
        const float normX = worldPos.worldPosX / static_cast<float>(MapEngine::kMapGridWidth);
        const float normY = worldPos.worldPosY / static_cast<float>(MapEngine::kMapGridHeight);
        constexpr float kHitPadding = 0.008F;
        for (const CityLocationInfo& locInfo : GetCityLocations()) {
            if (normX >= (locInfo.normMinX - kHitPadding) &&
                normX <= (locInfo.normMinX + locInfo.normWidth + kHitPadding) &&
                normY >= (locInfo.normMinY - kHitPadding) &&
                normY <= (locInfo.normMinY + locInfo.normHeight + kHitPadding)) {
                TravelToCityLocation(locInfo.locationKind);
                return true;
            }
        }
        return true;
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
