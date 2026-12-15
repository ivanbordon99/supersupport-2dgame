#include "CustomerAI.hpp"
#include "GameRenderer.hpp"
#include "IsoSpriteBatch.hpp"
#include "PixelCanvas.hpp"
#include "SupportGame.hpp"
#include "Types.hpp"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <thread>

int main() {
    using namespace PixelDesk;

    auto ensureTicket = [](SupportGame& game) {
        if (!game.IsSupportOnline()) {
            game.ToggleSupportOnline();
        }
        for (int tries = 0; tries < 4 && game.GetActiveTickets().empty(); ++tries) {
            game.Update(5.0F);
        }
    };

    // EN: Test 1 - Shift initialization across all 4 service verticals
    // ES: Prueba 1 - Inicialización de turno en las 4 verticales de servicio
    for (const ServiceVertical vertical : {
             ServiceVertical::DeliveryCare,
             ServiceVertical::AmbulanceEms,
             ServiceVertical::Emergency911,
             ServiceVertical::RideHailingBolt}) {
        SupportGame game(99U);
        game.StartShift(vertical);
        assert(game.GetScreenState() == GameScreenState::PlayingShift);
        assert(game.GetActiveTickets().size() <= 3);
        ensureTicket(game);
        assert(game.GetSelectedTicket() != nullptr);
    }

    // EN: Test 2 - Quick replies (Greeting & NeedInfo) and correct resolution scoring
    // ES: Prueba 2 - Respuestas rápidas y puntuación por resolución correcta
    {
        SupportGame game(42U);
        game.SetAudioEnabled(false);
        game.StartShift(ServiceVertical::DeliveryCare);
        ensureTicket(game);
        const SupportTicket* initialTicket = game.GetSelectedTicket();
        assert(initialTicket != nullptr);
        const SupportActionKind expectedAction = initialTicket->requiredAction;
        const std::size_t initialMessages = initialTicket->messages.size();

        game.SendQuickReply(QuickReplyKind::Greeting);
        assert(game.GetSelectedTicket()->greetedCaller);
        assert(game.GetSelectedTicket()->messages.size() == initialMessages + 1);

        game.SendQuickReply(QuickReplyKind::NeedInfo);
        assert(game.GetSelectedTicket()->infoRevealed);
        assert(game.GetSelectedTicket()->messages.size() == initialMessages + 3);

        game.ApplySupportAction(expectedAction);
        assert(game.GetSelectedTicket()->hasAppliedAction);

        game.CloseSelectedTicket();
        assert(game.GetResolvedCount() == 1);
        assert(game.GetFailedCount() == 0);
        assert(game.GetComboCount() == 1);
        assert(game.GetScore() >= kBaseCorrectScore);
    }

    // EN: Test 3 - Closing without required action penalizes CSAT and resets combo
    // ES: Prueba 3 - Cerrar sin la acción requerida penaliza el CSAT y reinicia combo
    {
        SupportGame game(42U);
        game.StartShift(ServiceVertical::Emergency911);
        ensureTicket(game);
        game.CloseSelectedTicket();
        assert(game.GetFailedCount() == 1);
        assert(game.GetComboCount() == 0);
        assert(game.GetCsatPercent() < 100);
    }

    // EN: Test 4 - Max 3 concurrent chats, 3:00 SLA reset on reply, and SLA expiration
    // ES: Prueba 4 - Máximo 3 chats, reinicio a 3:00 al responder y vencimiento SLA
    {
        SupportGame game(42U);
        game.StartShift(ServiceVertical::AmbulanceEms);
        ensureTicket(game);
        assert(game.GetSelectedTicket()->slaRemainingSeconds == kTicketSlaDurationSeconds);

        // EN: Advance 35s so tickets drop into red alert (<= 15s) and verify max 3 cap
        // ES: Avanza 35s para entrar en alerta roja (<= 15s) y verifica tope de 3 chats
        for (int step = 0; step < 7; ++step) {
            game.Update(5.0F);
        }
        assert(game.GetActiveTickets().size() <= 3);
        assert(game.GetSelectedTicket()->slaRemainingSeconds <= kTicketRedAlertSeconds);

        // EN: Sending any reply resets that chat's SLA back to kTicketSlaDurationSeconds and records ATT
        // ES: Enviar cualquier respuesta reinicia el SLA a kTicketSlaDurationSeconds y registra ATT
        game.SendQuickReply(QuickReplyKind::HoldOn);
        assert(game.GetSelectedTicket()->slaRemainingSeconds == kTicketSlaDurationSeconds);
        assert(game.GetDailyKpi().GetAttSeconds() > 0.0F);

        // EN: Leaving a chat unanswered past SLA marks it closed-by-caller (gray/blurred) until player closes it
        // ES: Dejar un chat sin respuesta tras vencer el SLA lo marca cerrado por contacto hasta que el jugador lo cierre
        const int targetTicketId = game.GetSelectedTicket()->ticketId;
        for (int step = 0; step < 12; ++step) {
            game.Update(5.0F);
        }
        bool foundClosedByCaller = false;
        for (const SupportTicket& item : game.GetActiveTickets()) {
            if (item.ticketId == targetTicketId) {
                assert(item.isClosedByCaller);
                foundClosedByCaller = true;
            }
        }
        assert(foundClosedByCaller);
        game.CloseSelectedTicket();
        bool stillInList = false;
        for (const SupportTicket& item : game.GetActiveTickets()) {
            if (item.ticketId == targetTicketId) {
                stillInList = true;
            }
        }
        assert(!stillInList);
    }

    // EN: Test 6 - 5-day workweek transitions to WeeklySummary with AHT, ATT, WUT, ASAT
    // ES: Prueba 6 - Semana laboral de 5 días finaliza en WeeklySummary con AHT, ATT, WUT, ASAT
    {
        SupportGame game(42U);
        game.SetAudioEnabled(false);
        game.StartShift(ServiceVertical::DeliveryCare);
        for (int day = 1; day <= kWorkDaysPerWeek; ++day) {
            assert(game.GetCurrentDayIndex() == day);
            ensureTicket(game);
            game.Update(5.0F);
            game.SendQuickReply(QuickReplyKind::Greeting);
            const SupportTicket* active = game.GetSelectedTicket();
            assert(active != nullptr);
            game.ApplySupportAction(active->requiredAction);
            game.Update(3.0F);
            game.CloseSelectedTicket();

            game.Update(180.0F);
            if (day < kWorkDaysPerWeek) {
                assert(game.GetScreenState() == GameScreenState::ShiftSummary);
                game.AdvanceToNextDay();
            } else {
                assert(game.GetScreenState() == GameScreenState::WeeklySummary);
            }
        }
        const KpiMetrics& weekly = game.GetWeeklyKpi();
        assert(weekly.handledCount >= 5);
        assert(weekly.GetAhtSeconds() > 0.0F);
        assert(weekly.GetAttSeconds() > 0.0F);
        assert(weekly.GetWutSeconds() > 0.0F);
        assert(weekly.GetAsatPercent() > 0);
    }

    // EN: Test 7 - Dynamic demand levels map to decreasing spawn intervals and can start with 0 chats
    // ES: Prueba 7 - La demanda dinámica reduce intervalos y puede iniciar con 0 chats
    {
        assert(GetDemandSpawnInterval(DemandLevel::Low) > GetDemandSpawnInterval(DemandLevel::Medium));
        assert(GetDemandSpawnInterval(DemandLevel::Medium) > GetDemandSpawnInterval(DemandLevel::High));
        assert(GetDemandSpawnInterval(DemandLevel::High) > GetDemandSpawnInterval(DemandLevel::Insane));
        assert(GetDemandLabel(DemandLevel::Insane) == "DEMENCIAL");

        bool sawEmptyStart = false;
        for (std::uint32_t seed = 1U; seed <= 20U; ++seed) {
            SupportGame probe(seed);
            probe.StartShift(ServiceVertical::DeliveryCare);
            if (probe.GetActiveTickets().empty()) {
                sawEmptyStart = true;
                break;
            }
        }
        assert(sawEmptyStart);
    }

    // EN: Test 5 - Headless rendering of TitleScreen, FreeModeSetup, StoryMode (Laura/Kevin/Sergi)
    // ES: Prueba 5 - Renderizado de Pantalla Principal, Modo Libre y Modo Historia
    {
        PixelCanvas canvas(kCanvasWidth, kCanvasHeight);
        SupportGame game(42U);
        GameRenderer renderer;

        assert(game.GetScreenState() == GameScreenState::LanguageSelect);
        const auto langHits = renderer.Render(canvas, game, PointInt{260, 180});
        assert(langHits.size() == 2);
        game.SelectLanguage(GameLanguage::English);
        assert(game.GetLanguage() == GameLanguage::English);
        assert(game.GetScreenState() == GameScreenState::PressAnyKey);
        const auto splashHits = renderer.Render(canvas, game, PointInt{320, 200});
        assert(splashHits.size() == 1);
        game.DismissPressAnyKey();
        assert(game.GetScreenState() == GameScreenState::TitleScreen);
        const auto titleHits = renderer.Render(canvas, game, PointInt{220, 190});
        assert(titleHits.size() == 6);
        assert(canvas.SaveToPpm("/tmp/super_support_title.ppm"));

        game.OpenNewGameMenu();
        assert(game.GetScreenState() == GameScreenState::NewGameMenu);
        const auto newGameHits = renderer.Render(canvas, game, PointInt{150, 150});
        assert(newGameHits.size() == 4);

        game.StartQuickMatch();
        assert(game.IsEndlessMode());
        assert(game.GetScreenState() == GameScreenState::PlayingShift);
        game.Update(5.0F);
        assert(game.GetScreenState() == GameScreenState::PlayingShift);
        game.LogOutSupportSession();
        assert(!game.IsEndlessMode());
        assert(game.GetScreenState() == GameScreenState::TitleScreen);

        game.OpenCreationMode();
        assert(game.GetScreenState() == GameScreenState::CreationMode);
        game.CycleCreationVertical();
        game.CycleCreationScenario();
        const auto creationHits = renderer.Render(canvas, game, PointInt{150, 150});
        assert(creationHits.size() >= 5);

        game.OpenOptionsMenu();
        assert(game.GetScreenState() == GameScreenState::OptionsMenu);
        const auto optionsHits = renderer.Render(canvas, game, PointInt{200, 150});
        assert(optionsHits.size() >= 6);
        game.SetOptionsTab(1);
        game.CycleSystemOption(SystemOptionKind::DifficultyMode);
        assert(game.GetDifficultyLevel() == 2);
        game.SetOptionsTab(2);
        game.CycleSystemOption(SystemOptionKind::ReduceMotion);
        assert(game.IsReduceMotion());

        game.OpenFreeModeSetup();
        assert(game.GetScreenState() == GameScreenState::FreeModeSetup);
        game.CycleFreeName();
        game.CycleFreeWorkDays();
        game.SetFreeVertical(ServiceVertical::RideHailingBolt);
        const auto freeHits = renderer.Render(canvas, game, PointInt{100, 150});
        assert(freeHits.size() >= 12);

        game.StartFreeModeGame();
        assert(game.GetScreenState() == GameScreenState::PlayerHome);
        game.ClosePlayerHome();
        assert(game.GetScreenState() == GameScreenState::TitleScreen);
        game.StartFreeModeGame();
        assert(game.GetScreenState() == GameScreenState::PlayerHome);
        assert(game.GetActiveVertical() == ServiceVertical::RideHailingBolt);
        assert(game.GetActiveWorkDays() == 7);

        game.OpenStoryMode();
        assert(game.GetScreenState() == GameScreenState::StoryMode);
        const auto storyHits = renderer.Render(canvas, game, PointInt{100, 100});
        assert(storyHits.size() == 4); // Back + Laura, Kevin, Sergi

        game.StartStoryCharacter(StoryCharacter::Kevin);
        assert(game.GetPlayerMoney() == 150);
        game.StartStoryCharacter(StoryCharacter::Sergi);
        assert(game.GetPlayerMoney() == 1000);
        game.StartStoryCharacter(StoryCharacter::Laura);
        assert(game.GetPlayerMoney() == 200);
        assert(game.GetScreenState() == GameScreenState::PlayerHome);
        assert(game.GetActiveAgentName() == "Laura M.");
        assert(game.GetActiveVertical() == ServiceVertical::AmbulanceEms);

        // EN: Click PC/Laptop in home to open LoG, enter Laura's credentials, and clock in
        // ES: Clic en PC/Laptop en casa para abrir LoG, ingresar credenciales y marcar entrada
        game.OpenLoGFromHome();
        assert(game.GetScreenState() == GameScreenState::LoGClockIn);
        const auto logHits = renderer.Render(canvas, game, PointInt{200, 200});
        assert(logHits.size() >= 4);
        for (const char ch : std::string_view("laura")) {
            game.AppendLoGCharacter(ch);
        }
        game.SetLoGFocusedField(1);
        for (const char ch : std::string_view("1234")) {
            game.AppendLoGCharacter(ch);
        }
        assert(game.SubmitLoGClockIn());
        assert(game.IsClockedInToday());
        assert(game.GetScreenState() == GameScreenState::PcDesktop);
        game.OpenSuperSupportFromDesktop();
        assert(game.GetScreenState() == GameScreenState::PlayingShift);

        ensureTicket(game);
        game.SendQuickReply(QuickReplyKind::Greeting);
        const auto playHits = renderer.Render(canvas, game, PointInt{300, 200});
        assert(playHits.size() >= 15);
        assert(canvas.SaveToPpm("/tmp/pixel_support_desk_preview.ppm"));
    }

    // EN: Test 8 - CustomerAI structured JSON parsing, system prompt, and async game-loop poll
    // ES: Prueba 8 - Parseo JSON estricto de CustomerAI, system prompt y polling asíncrono
    {
        CustomerProfileContext profile{};
        profile.ticketIdentifier = 1;
        profile.customerName = "Edwin Barillas";
        profile.customerRole = "Rider";
        profile.personalityTrait = "Impaciente";
        profile.problemSummary = "Pin GPS desfasado";
        profile.expectedSolutionHint = "Corregir GPS";
        profile.angerLevel = 45;
        profile.patienceTolerance = 70;

        const std::string sysPrompt = CustomerAI::BuildSystemPrompt(
            profile, CustomerAI::AnalyzePlayerIntent("Cual es tu direccion?"));
        assert(sysPrompt.find("Impaciente") != std::string::npos);
        assert(sysPrompt.find("Pin GPS desfasado") != std::string::npos);

        assert(CustomerAI::AnalyzePlayerIntent("Hola buenas tardes") == PlayerMessageIntent::Greeting);
        assert(CustomerAI::AnalyzePlayerIntent("Cual es tu ubicacion?") == PlayerMessageIntent::InfoQuestion);
        assert(CustomerAI::AnalyzePlayerIntent("Un momento por favor") == PlayerMessageIntent::HoldWait);
        assert(CustomerAI::AnalyzePlayerIntent("Perdon por la demora") == PlayerMessageIntent::EmpathyApology);
        assert(CustomerAI::AnalyzePlayerIntent("Ya actualice tu gps") == PlayerMessageIntent::ActionConfirmation);
        assert(CustomerAI::AnalyzePlayerIntent("Es culpa tuya") == PlayerMessageIntent::RudeDismissive);

        const CustomerAiResponse greetingGuard = CustomerAI::ParseStructuredJson(
            R"({"dialogo":"Hola!","delta_paciencia":5,"resuelto":true})",
            profile, "Hola");
        assert(!greetingGuard.isResolved);

        assert(CustomerAI::IsInvalidCustomerReply("Hola, ¿en qué puedo ayudarte?", {}));
        assert(CustomerAI::IsInvalidCustomerReply("Hola! Soy el operador de soporte.", {}));
        assert(CustomerAI::IsInvalidCustomerReply("¿Dónde estás ubicado para poder ayudarte mejor?", {}));
        assert(CustomerAI::IsInvalidCustomerReply("Hola.", {}, "hola"));
        assert(CustomerAI::IsInvalidCustomerReply("¿Cómo te llamas?", {}, "como te llamas?"));
        assert(CustomerAI::IsInvalidCustomerReply(
            "Necesito ayuda",
            std::deque<ConversationTurn>{ConversationTurn{"assistant", "Necesito ayuda"}}));
        assert(!CustomerAI::IsInvalidCustomerReply("Sigo esperando la patrulla", {}));

        const CustomerAiResponse parsed = CustomerAI::ParseStructuredJson(
            R"({"dialogo":"Gracias, ya veo el pin!","delta_paciencia":12,"resuelto":true})",
            profile, "Ya corregi tu GPS");
        assert(!parsed.usedFallback);
        assert(parsed.dialogueText == "Gracias, ya veo el pin!");
        assert(parsed.patienceDelta == 12);
        assert(parsed.isResolved);

        const CustomerAiResponse fallback = CustomerAI::ParseStructuredJson(
            "MALFORMED OUTPUT", profile, "Ya corregi tu gps");
        assert(fallback.usedFallback);
        assert(fallback.isResolved);

        SupportGame game(42U);
        game.SetAudioEnabled(false);
        game.StartShift(ServiceVertical::DeliveryCare);
        ensureTicket(game);
        const std::size_t beforeMsgs = game.GetSelectedTicket()->messages.size();
        game.SendFreeTextMessage("Ya corregi el pin de tu GPS");

        for (int waitIdx = 0; waitIdx < 450; ++waitIdx) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            game.Update(0.016F);
            if (game.GetSelectedTicket()->messages.size() >= beforeMsgs + 2) {
                break;
            }
        }
        assert(game.GetSelectedTicket()->messages.size() >= beforeMsgs + 2);
        std::cout << "[AI Test Reply]: " << game.GetSelectedTicket()->messages.back().bodyText << "\n";

        // EN: Test live AI phone call initiated by the player
        // ES: Prueba llamada telefónica con IA iniciada por el jugador
        const std::size_t beforeCallMsgs = game.GetSelectedTicket()->messages.size();
        game.StartPhoneCall();
        assert(game.IsPhoneCallActive());
        assert(game.GetPhoneCallTicketId() == game.GetSelectedTicket()->ticketId);
        for (int waitIdx = 0; waitIdx < 450; ++waitIdx) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            game.Update(0.016F);
            if (game.GetSelectedTicket()->messages.size() >= beforeCallMsgs + 2) {
                break;
            }
        }
        assert(game.GetSelectedTicket()->messages.size() >= beforeCallMsgs + 2);
        std::cout << "[AI Call Pickup]: " << game.GetSelectedTicket()->messages.back().bodyText << "\n";
        game.EndPhoneCall();
        assert(!game.IsPhoneCallActive());

        assert(game.IsSupportOnline());
        game.ToggleSupportOnline();
        assert(!game.IsSupportOnline());
        game.ToggleSupportOnline();
        assert(game.IsSupportOnline());

        game.LogOutSupportSession();
        assert(game.GetScreenState() == GameScreenState::PcDesktop);
        assert(game.IsClockedInToday());
        game.OpenLoGFromHome();
        assert(game.GetScreenState() == GameScreenState::LoGClockIn);
        for (const char ch : std::string_view("alex")) {
            game.AppendLoGCharacter(ch);
        }
        game.SetLoGFocusedField(1);
        for (const char ch : std::string_view("1234")) {
            game.AppendLoGCharacter(ch);
        }
        assert(game.SubmitLoGClockIn());
        assert(!game.IsClockedInToday());
        game.PowerOffPcToHome();
        assert(game.GetScreenState() == GameScreenState::PlayerHome);
    }

    // EN: Test 9 - Player Home economy: earn money on ticket close and buy isometric furniture
    // ES: Prueba 9 - Economía de Mi Casa: ganar dinero al cerrar ticket y comprar muebles
    {
        PixelCanvas canvas(kCanvasWidth, kCanvasHeight);
        GameRenderer renderer;
        SupportGame game(42U);
        const int startMoney = game.GetPlayerMoney();
        assert(startMoney == 150);

        game.StartShift(ServiceVertical::DeliveryCare);
        ensureTicket(game);
        const SupportTicket* active = game.GetSelectedTicket();
        assert(active != nullptr);
        game.ApplySupportAction(active->requiredAction);
        game.CloseSelectedTicket();
        assert(game.GetPlayerMoney() > startMoney);

        // EN: Shop screen lets the player buy furniture and floors
        // ES: La pantalla Tienda permite comprar muebles y pisos
        game.OpenHomeShop();
        assert(game.GetScreenState() == GameScreenState::HomeShop);
        assert(game.BuyHomeItem(HomeItemKind::ProDeskPc));
        assert(game.IsHomeItemOwned(HomeItemKind::ProDeskPc));
        assert(!game.BuyHomeItem(HomeItemKind::ProDeskPc));

        game.SetHomeShopTab(1);
        assert(game.BuyOrEquipFloor(FloorStyleKind::WarmWood));
        assert(game.IsFloorOwned(FloorStyleKind::WarmWood));
        assert(game.GetEquippedFloor() == FloorStyleKind::WarmWood);

        const auto shopHits = renderer.Render(canvas, game, PointInt{400, 120});
        assert(shopHits.size() >= 5);
        game.CloseHomeShop();

        // EN: Player Home shows only the room and allows interacting with objects
        // ES: Mi Casa muestra solo la habitación y permite interactuar con los objetos
        game.OpenPlayerHome();
        assert(game.GetScreenState() == GameScreenState::PlayerHome);
        const auto homeHits = renderer.Render(canvas, game, PointInt{400, 120});
        assert(homeHits.size() >= 3);

        game.InteractWithHomeObject(static_cast<int>(HomeItemKind::WovenRug));
        assert(!game.GetHomeInteractionNote().empty());

        // EN: Home Edit Mode snaps objects strictly to the 8x8 isometric floor tiles
        // ES: Modo Edición acopla objetos estrictamente a las baldosas isométricas 8x8
        game.ToggleHomeEditMode();
        assert(game.IsHomeEditMode());
        game.InteractWithHomeObject(static_cast<int>(HomeItemKind::ProDeskPc));
        assert(game.GetSelectedEditObject() == static_cast<int>(HomeItemKind::ProDeskPc));
        game.UpdateHomeEditCursor(140, 180);
        const HomeObjectPlacement movedDesk = game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc);
        const HomeFootprint deskFoot = GetHomeObjectFootprint(
            static_cast<int>(HomeItemKind::ProDeskPc), movedDesk.rotationStep);
        assert(movedDesk.tileU >= 0 && movedDesk.tileU <= (game.GetHomeGridWidth() - deskFoot.spanU));
        assert(movedDesk.tileV >= 0 && movedDesk.tileV <= (game.GetHomeGridDepth() - deskFoot.spanV));
        assert(movedDesk.tileU != 1 || movedDesk.tileV != 1);
        game.PlaceHeldHomeObject(140, 180);
        assert(game.GetSelectedEditObject() == -1);
        const PointInt deskTileAfterMove{
            game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc).tileU,
            game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc).tileV
        };
        game.InteractWithHomeObject(kHomePlacementLaptop);
        game.UpdateHomeEditCursor(100, 160);
        game.PlaceHeldHomeObject(100, 160);
        assert(game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc).tileU == deskTileAfterMove.posX);
        assert(game.GetHomePlacementByIndex(kHomePlacementLaptop).tileU != 1 ||
               game.GetHomePlacementByIndex(kHomePlacementLaptop).tileV != 2);
        game.RotateHeldHomeObject();
        assert(game.GetHomePlacementByIndex(kHomePlacementLaptop).rotationStep == 1);
        game.ResetHomePlacements();
        assert(game.GetHomePlacementByIndex(kHomePlacementLaptop).rotationStep == 0);
        assert(game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc).tileU == 1);

        // EN: Verify Painter's Algorithm back-to-front depth sorting (depth = tileU + tileV)
        // ES: Verifica el ordenamiento de profundidad de atrás hacia adelante (depth = tileU + tileV)
        {
            GameRenderer depthRenderer;
            auto indexOfKind = [](const std::vector<int>& order, const int targetKind) -> std::size_t {
                for (std::size_t idx = 0; idx < order.size(); ++idx) {
                    if (order[idx] == targetKind) {
                        return idx;
                    }
                }
                return order.size();
            };

            // Default: Desk(1,1 depth=2), Laptop(1,1 depth=2, subLayer=3), Chair(2,2 depth=4)
            const std::vector<int> defaultOrder = depthRenderer.GetSortedVisibleHomeObjects(game);
            assert(indexOfKind(defaultOrder, static_cast<int>(HomeItemKind::ProDeskPc)) <
                   indexOfKind(defaultOrder, kHomePlacementLaptop));
            assert(indexOfKind(defaultOrder, static_cast<int>(HomeItemKind::ProDeskPc)) <
                   indexOfKind(defaultOrder, kHomePlacementChair));

            // Move Chair behind Desk (near top corner 0,0 -> depth=0 < Desk depth=2)
            game.InteractWithHomeObject(kHomePlacementChair);
            const PointInt backCorner = IsoTileToRoomCenter(
                0, 0, game.GetHomeGridWidth(), game.GetHomeGridDepth());
            game.PlaceHeldHomeObject(backCorner.posX, backCorner.posY);
            const std::vector<int> chairBehindOrder = depthRenderer.GetSortedVisibleHomeObjects(game);
            assert(indexOfKind(chairBehindOrder, kHomePlacementChair) <
                   indexOfKind(chairBehindOrder, static_cast<int>(HomeItemKind::ProDeskPc)));
            game.ResetHomePlacements();

            // Per-pixel sprite picking hits exact opaque pixels and ignores empty corner pixels
            assert(depthRenderer.PickHomeObjectAtPixel(game, 5, 5) == -1);
            const HomeObjectPlacement chairPos = game.GetHomePlacementByIndex(kHomePlacementChair);
            const PointInt chairCenter = IsoTileToRoomCenter(
                chairPos.tileU, chairPos.tileV, game.GetHomeGridWidth(), game.GetHomeGridDepth());
            assert(depthRenderer.PickHomeObjectAtPixel(game, chairCenter.posX - 6, chairCenter.posY - 11) ==
                   kHomePlacementChair);

            // Layer priority adjustment ("Adelante / Atrás") shifts multi-tile objects in draw order
            game.InteractWithHomeObject(static_cast<int>(HomeItemKind::ProDeskPc));
            game.AdjustHeldHomeObjectLayer(2);
            assert(game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc).layerOffset == 2);
            const std::vector<int> deskForwardOrder = depthRenderer.GetSortedVisibleHomeObjects(game);
            assert(indexOfKind(deskForwardOrder, kHomePlacementChair) <
                   indexOfKind(deskForwardOrder, static_cast<int>(HomeItemKind::ProDeskPc)));
            game.ResetHomePlacements();
            assert(game.GetHomeObjectPlacement(HomeItemKind::ProDeskPc).layerOffset == 0);
        }

        game.ToggleHomeEditMode();
        assert(!game.IsHomeEditMode());

        // EN: Clicking the PC during an active shift opens PcDesktop, and SuperSupport resumes the shift
        // ES: Clic en la PC durante turno activo abre PcDesktop, y SuperSupport retoma el turno
        game.InteractWithHomeObject(static_cast<int>(HomeItemKind::ProDeskPc));
        assert(game.GetScreenState() == GameScreenState::PcDesktop);
        game.OpenSuperSupportFromDesktop();
        assert(game.GetScreenState() == GameScreenState::PlayingShift);

        SupportGame logGame(43U);
        logGame.SetAudioEnabled(false);

        // EN: Test Free Mode character creator (gender, body shape, hair, outfit, add to home)
        // ES: Prueba el creador de personajes en Modo Libre y su inclusión en la casa
        logGame.OpenFreeModeSetup();
        assert(logGame.GetScreenState() == GameScreenState::FreeModeSetup);
        logGame.CycleFreeGender();
        logGame.CycleFreeBodyShape();
        logGame.CycleFreeSkinTone();
        logGame.CycleFreeHairStyle();
        logGame.CycleFreeHairColor();
        logGame.CycleFreeOutfitStyle();
        logGame.CycleFreeOutfitColor();
        logGame.CycleFreePantsColor();
        assert(logGame.GetFreeSettings().characterAppearance.gender == 1);
        assert(logGame.GetFreeSettings().characterAppearance.bodyShape == 1);
        assert(logGame.GetFreeSettings().characterAppearance.hairStyle == 1);
        logGame.ToggleFreeAddCharacterToHome();
        assert(!logGame.GetFreeSettings().addCharacterToHome);
        logGame.ToggleFreeAddCharacterToHome();
        assert(logGame.GetFreeSettings().addCharacterToHome);
        const auto freeHits = renderer.Render(canvas, logGame, PointInt{100, 100});
        assert(freeHits.size() >= 14);
        logGame.StartFreeModeGame();
        assert(logGame.IsCharacterInHome());

        logGame.OpenPlayerHome();
        assert(logGame.GetScreenState() == GameScreenState::PlayerHome);
        logGame.InteractWithHomeObject(static_cast<int>(HomeItemKind::ProDeskPc));
        assert(logGame.GetScreenState() == GameScreenState::PcDesktop);
        const auto desktopHits = renderer.Render(canvas, logGame, PointInt{60, 60});
        assert(desktopHits.size() >= 4);

        // EN: Test Desktop Side Dock mini-apps: Calendar + Events, Notes, Calculator
        // ES: Prueba las miniaplicaciones del dock lateral: Calendario + Eventos, Notas, Calculadora
        logGame.ToggleDesktopApp(DesktopAppKind::Calendar);
        assert(logGame.GetOpenDesktopApp() == DesktopAppKind::Calendar);
        logGame.NavigateCalendarYear(-2); // 2024 (leap year)
        logGame.NavigateCalendarMonth(2 - logGame.GetCalendarMonth()); // February 2024
        logGame.SelectCalendarDay(29);
        assert(logGame.GetCalendarSelectedDay() == 29);
        logGame.AddCalendarEvent("Turno Extra");
        assert(logGame.GetCalendarEvents().size() == 1);
        logGame.DeleteCalendarEvent(0);
        assert(logGame.GetCalendarEvents().empty());

        logGame.ToggleDesktopApp(DesktopAppKind::Notes);
        logGame.AddDesktopNote("Revisar SLA");
        assert(logGame.GetDesktopNotes().size() == 1);
        logGame.DeleteDesktopNote(0);
        assert(logGame.GetDesktopNotes().empty());

        logGame.ToggleDesktopApp(DesktopAppKind::Calculator);
        logGame.PressCalculatorButton('7');
        logGame.PressCalculatorButton('*');
        logGame.PressCalculatorButton('6');
        logGame.PressCalculatorButton('=');
        assert(logGame.GetCalculatorDisplay() == "42");
        logGame.PressCalculatorButton('C');
        assert(logGame.GetCalculatorDisplay() == "0");
        logGame.CloseDesktopApp();
        assert(logGame.GetOpenDesktopApp() == DesktopAppKind::None);
        assert(logGame.GetDesktopWallpaperIndex() == 0);
        logGame.CycleDesktopWallpaper();
        assert(logGame.GetDesktopWallpaperIndex() == 1);
        logGame.CycleDesktopWallpaper();
        assert(logGame.GetDesktopWallpaperIndex() == 0);
        logGame.OpenSuperSupportFromDesktop();
        assert(logGame.GetScreenState() == GameScreenState::PcDesktop);
        logGame.OpenLoGFromHome();
        assert(logGame.GetScreenState() == GameScreenState::LoGClockIn);
        for (const char ch : logGame.GetExpectedUsername()) {
            logGame.AppendLoGCharacter(ch);
        }
        logGame.SetLoGFocusedField(1);
        for (const char ch : logGame.GetExpectedPin()) {
            logGame.AppendLoGCharacter(ch);
        }
        assert(logGame.SubmitLoGLogin());
        assert(logGame.GetScreenState() == GameScreenState::LoGDashboard);
        assert(!logGame.IsClockedInToday());
        const auto dashHits = renderer.Render(canvas, logGame, PointInt{200, 120});
        assert(dashHits.size() >= 5);
        logGame.ToggleLoGClockPunch();
        assert(logGame.IsClockedInToday());
        logGame.CloseLoGToHome();
        assert(logGame.GetScreenState() == GameScreenState::PcDesktop);
    }

    // EN: Test 10 - Independent save slots and full snapshots for Story Mode and Free Mode
    // ES: Prueba 10 - Ranuras independientes y snapshots completos para Modo Historia y Modo Libre
    {
        const std::filesystem::path testSaveDir =
            std::filesystem::temp_directory_path() / "pixel_support_desk_save_test";
        std::error_code fsErr;
        std::filesystem::remove_all(testSaveDir, fsErr);

        PixelCanvas canvas(kCanvasWidth, kCanvasHeight);
        GameRenderer renderer;

        SupportGame writerGame(50U);
        writerGame.SetSaveDirectoryForTests(testSaveDir.string());

        // EN: Slot 0 stores an independent Story Mode game (Sergi)
        // ES: Ranura 0 guarda una partida independiente de Modo Historia (Sergi)
        writerGame.StartNewGameInSlot(0);
        writerGame.StartStoryCharacter(StoryCharacter::Sergi);
        assert(writerGame.GetPlayerMoney() == 1000);
        assert(writerGame.BuyHomeItem(HomeItemKind::WovenRug));
        assert(writerGame.BuyOrEquipFloor(FloorStyleKind::WarmWood));
        const int sergiMoneyAfterShop = writerGame.GetPlayerMoney();
        assert(writerGame.SaveCurrentGameToSlot(0));

        // EN: Slot 1 stores an independent Free Mode game without sharing Story Mode progress
        // ES: Ranura 1 guarda una partida independiente de Modo Libre sin compartir progreso
        writerGame.StartNewGameInSlot(1);
        writerGame.StartFreeModeGame();
        assert(writerGame.GetPlayerMoney() == 150);
        assert(!writerGame.IsHomeItemOwned(HomeItemKind::WovenRug));
        assert(!writerGame.IsFloorOwned(FloorStyleKind::WarmWood));
        assert(writerGame.SaveCurrentGameToSlot(1));

        // EN: Reload both snapshots into a fresh SupportGame instance
        // ES: Recarga ambos snapshots en una instancia nueva de SupportGame
        SupportGame readerGame(51U);
        readerGame.SetSaveDirectoryForTests(testSaveDir.string());
        assert(readerGame.LoadGameFromSlot(0));
        assert(readerGame.IsStoryModeActive());
        assert(readerGame.GetPlayerMoney() == sergiMoneyAfterShop);
        assert(readerGame.IsHomeItemOwned(HomeItemKind::WovenRug));
        assert(readerGame.GetEquippedFloor() == FloorStyleKind::WarmWood);

        assert(readerGame.LoadGameFromSlot(1));
        assert(!readerGame.IsStoryModeActive());
        assert(readerGame.GetPlayerMoney() == 150);
        assert(!readerGame.IsHomeItemOwned(HomeItemKind::WovenRug));

        readerGame.OpenSaveSlots();
        assert(readerGame.GetScreenState() == GameScreenState::SaveSlots);
        const auto saveHits = renderer.Render(canvas, readerGame, PointInt{200, 120});
        assert(saveHits.size() >= 6);

        assert(readerGame.DeleteSaveSlot(0));
        assert(!readerGame.GetSaveSlotSummaries()[0].isOccupied);
        assert(readerGame.GetSaveSlotSummaries()[1].isOccupied);

        std::filesystem::remove_all(testSaveDir, fsErr);
    }

    // EN: Verify CustomerAI English intent recognition and English fallback dialogue
    // ES: Verifica el reconocimiento de intención en inglés y respuestas fallback en inglés
    {
        assert(CustomerAI::AnalyzePlayerIntent("Hello there, good morning.") == PlayerMessageIntent::Greeting);
        assert(CustomerAI::AnalyzePlayerIntent("Sorry for the inconvenience") == PlayerMessageIntent::EmpathyApology);
        assert(CustomerAI::AnalyzePlayerIntent("Please hold on a second") == PlayerMessageIntent::HoldWait);
        assert(CustomerAI::AnalyzePlayerIntent("Where is your location?") == PlayerMessageIntent::InfoQuestion);
        assert(CustomerAI::AnalyzePlayerIntent("I fixed your GPS pin now") == PlayerMessageIntent::ActionConfirmation);
        assert(CustomerAI::AnalyzePlayerIntent("Thank you for calling, goodbye") == PlayerMessageIntent::FarewellClosing);
        assert(CustomerAI::AnalyzePlayerIntent("Shut up, not my problem") == PlayerMessageIntent::RudeDismissive);

        CustomerProfileContext enCtx{};
        enCtx.language = GameLanguage::English;
        enCtx.customerName = "Edwin";
        enCtx.orderCode = "#6217";
        enCtx.locationName = "Reforma Ave";
        enCtx.problemSummary = "GPS pin mismatch";
        enCtx.expectedSolutionHint = "Fix GPS Pin";
        const auto enReply = CustomerAI::ParseStructuredJson("", enCtx, "Hello!");
        assert(enReply.dialogueText.find("Hello") != std::string::npos);
        assert(enReply.dialogueText.find("Hola") == std::string::npos);

        assert(CustomerAI::IsInvalidCustomerReply("Where is your location now?", {}, "Where is your location?"));
        assert(CustomerAI::IsInvalidCustomerReply("How can I help you today?", {}, "Hi"));
    }

    // EN: Verify 85% serious vs 15% Spam mood distribution and Spam fallback replies
    // ES: Verifica la distribución 85% chats serios vs 15% Spam y respuestas fallback de Spam
    {
        CaseGenerator moodGen(777U);
        int seriousCount = 0;
        int spamCount = 0;
        std::array<bool, 7> seenMoods{};
        for (int idx = 1; idx <= 400; ++idx) {
            const SupportTicket ticket = moodGen.CreateNextTicket(
                ServiceVertical::DeliveryCare, idx, GameLanguage::Spanish);
            seenMoods[static_cast<std::size_t>(ticket.mood)] = true;
            if (ticket.mood == CustomerMood::Spam) {
                ++spamCount;
                assert(ticket.requiredAction == SupportActionKind::RejectOrFlag);
            } else {
                ++seriousCount;
            }
        }
        assert(seriousCount >= 312 && seriousCount <= 368);
        assert(spamCount >= 32 && spamCount <= 88);
        for (std::size_t moodIndex = 0; moodIndex < seenMoods.size(); ++moodIndex) {
            assert(seenMoods[moodIndex]);
        }

        CustomerProfileContext spamCtx{};
        spamCtx.language = GameLanguage::Spanish;
        spamCtx.mood = CustomerMood::Spam;
        spamCtx.spamSubKind = 1;
        const auto silentReply = CustomerAI::ParseStructuredJson("", spamCtx, "Hola, necesitas ayuda?");
        assert(silentReply.dialogueText == "...");
        assert(!silentReply.isResolved);

        spamCtx.spamSubKind = 3;
        const auto quitReply = CustomerAI::ParseStructuredJson("", spamCtx, "En que te ayudo?");
        assert(!quitReply.dialogueText.empty());
        assert(!quitReply.isResolved);
    }

    // EN: Verify ContactCondition generation, conditioned mood skew, and dynamic mood transitions
    // ES: Verifica generación de ContactCondition, sesgo de humor y transiciones dinámicas por interacción
    {
        CaseGenerator condGen(991U);
        std::array<bool, 10> seenConditions{};
        int violentAggressiveOrUpset = 0;
        int violentSeriousTotal = 0;
        int docileAggressiveOrUpset = 0;
        int docileSeriousTotal = 0;

        for (int idx = 1; idx <= 800; ++idx) {
            const SupportTicket ticket = condGen.CreateNextTicket(
                ServiceVertical::DeliveryCare, idx, GameLanguage::Spanish);
            seenConditions[static_cast<std::size_t>(ticket.condition)] = true;
            if (ticket.mood != CustomerMood::Spam) {
                const bool isHostileMood = (ticket.mood == CustomerMood::Aggressive ||
                                            ticket.mood == CustomerMood::Upset);
                if (ticket.condition == ContactCondition::Violent) {
                    ++violentSeriousTotal;
                    if (isHostileMood) {
                        ++violentAggressiveOrUpset;
                    }
                } else if (ticket.condition == ContactCondition::Docile) {
                    ++docileSeriousTotal;
                    if (isHostileMood) {
                        ++docileAggressiveOrUpset;
                    }
                }
            }
        }
        for (bool seen : seenConditions) {
            assert(seen);
        }
        assert(violentSeriousTotal > 20 && docileSeriousTotal > 20);
        // Violent contacts must skew heavily toward Upset/Aggressive compared to Docile
        assert(violentAggressiveOrUpset * docileSeriousTotal > docileAggressiveOrUpset * violentSeriousTotal);

        // Dynamic mood transitions during interaction
        assert(CustomerAI::ComputeNextMoodFromInteraction(
                   ContactCondition::Violent, CustomerMood::Worried,
                   PlayerMessageIntent::RudeDismissive, false, false) == CustomerMood::Aggressive);
        assert(CustomerAI::ComputeNextMoodFromInteraction(
                   ContactCondition::Docile, CustomerMood::Nervous,
                   PlayerMessageIntent::RudeDismissive, false, false) == CustomerMood::Scared);
        assert(CustomerAI::ComputeNextMoodFromInteraction(
                   ContactCondition::Polite, CustomerMood::Aggressive,
                   PlayerMessageIntent::EmpathyApology, false, false) == CustomerMood::Upset);
        assert(CustomerAI::ComputeNextMoodFromInteraction(
                   ContactCondition::Liar, CustomerMood::Worried,
                   PlayerMessageIntent::InfoQuestion, false, false) == CustomerMood::Nervous);

        CustomerProfileContext violentCtx{};
        violentCtx.language = GameLanguage::Spanish;
        violentCtx.condition = ContactCondition::Violent;
        violentCtx.mood = CustomerMood::Aggressive;
        violentCtx.orderCode = "#7001";
        violentCtx.locationName = "Centro";
        violentCtx.problemSummary = "GPS desincronizado";
        violentCtx.expectedSolutionHint = "Fijar Pin GPS";
        const auto violentReply = CustomerAI::ParseStructuredJson("", violentCtx, "Espera un momento");
        assert(violentReply.dialogueText.find("perder el tiempo") != std::string::npos);

        CustomerProfileContext gratefulCtx = violentCtx;
        gratefulCtx.condition = ContactCondition::Grateful;
        gratefulCtx.mood = CustomerMood::Worried;
        const auto gratefulReply = CustomerAI::ParseStructuredJson("", gratefulCtx, "Lamento la demora");
        assert(gratefulReply.dialogueText.find("Muchas gracias") != std::string::npos);
    }

    // EN: Verify caller self-closure reasons (impatience, dissatisfaction, accidental)
    // ES: Verifica los motivos de cierre del chat por el contactador (impaciencia, insatisfacción, sin querer)
    {
        assert(CustomerAI::EvaluateCallerChatClosure(
                   ContactCondition::Violent, CustomerMood::Aggressive,
                   -12, 0.0F, true, 0) == ChatClosureReason::None);
        assert(CustomerAI::EvaluateCallerChatClosure(
                   ContactCondition::Honest, CustomerMood::Hurried,
                   -2, 0.0F, false, 50) == ChatClosureReason::Impatience);
        assert(CustomerAI::EvaluateCallerChatClosure(
                   ContactCondition::Honest, CustomerMood::Worried,
                   2, 30.0F, false, 1) == ChatClosureReason::Accidental);
        assert(CustomerAI::EvaluateCallerChatClosure(
                   ContactCondition::Foolish, CustomerMood::Nervous,
                   2, 30.0F, false, 3) == ChatClosureReason::Accidental);
        assert(CustomerAI::EvaluateCallerChatClosure(
                   ContactCondition::Honest, CustomerMood::Worried,
                   2, 30.0F, false, 3) == ChatClosureReason::None);
        assert(CustomerAI::EvaluateCallerChatClosure(
                   ContactCondition::Violent, CustomerMood::Aggressive,
                   -12, 20.0F, false, 70) == ChatClosureReason::Dissatisfaction);
        assert(CustomerAI::EvaluateCallerChatClosure(
                   ContactCondition::Pejorative, CustomerMood::Upset,
                   -6, 10.0F, false, 60) == ChatClosureReason::Dissatisfaction);
    }

    // EN: Verify cheat console (Ctrl+F2) and realmode unfiltered AI behavior
    // ES: Verifica consola de trucos (Ctrl+F2) y comportamiento sin filtros de realmode
    {
        SupportGame cheatGame(55U);
        assert(!cheatGame.IsCheatConsoleOpen());
        assert(!cheatGame.IsRealModeEnabled());
        cheatGame.ToggleCheatConsole();
        assert(cheatGame.IsCheatConsoleOpen());
        for (const char chItem : std::string_view("realmode")) {
            cheatGame.AppendCheatConsoleChar(chItem);
        }
        cheatGame.SubmitCheatCommand();
        assert(cheatGame.IsRealModeEnabled());

        CustomerProfileContext realCtx{};
        realCtx.language = GameLanguage::Spanish;
        realCtx.customerName = "Carlos";
        realCtx.customerRole = "Repartidor";
        realCtx.realMode = true;
        const std::string realPrompt = CustomerAI::BuildSystemPrompt(realCtx);
        assert(realPrompt.find("PROHIBIDO") == std::string::npos);

        const auto rawDirect = CustomerAI::ParseStructuredJson(
            "Como puedo ayudarte? No te preocupes, ya lo vemos directo.", realCtx, "Hola");
        assert(!rawDirect.usedFallback);
        assert(rawDirect.dialogueText.find("ya lo vemos directo") != std::string::npos);

        // Also verify $$$realmode$$$ directly in the chat message box
        cheatGame.StartQuickMatch();
        ensureTicket(cheatGame);
        const std::size_t msgCountBefore = cheatGame.GetSelectedTicket()->messages.size();
        for (const char chItem : std::string_view("$$$realmode$$$")) {
            cheatGame.AppendDraftCharacter(chItem);
        }
        cheatGame.SubmitDraftMessage();
        assert(!cheatGame.IsRealModeEnabled()); // toggled back off from true -> false
        assert(cheatGame.GetSelectedTicket()->messages.size() == msgCountBefore);
    }

    // EN: Verify MapEngine PNG loading, 256x256 logical grid, CSV I/O, Camera2D zoom/pan, and palette cycling
    // ES: Verifica carga PNG de MapEngine, grilla lógica 256x256, CSV, zoom/pan de Camera2D y paletas
    {
        MapEngine mapEngine;
        assert(mapEngine.LoadFromPng("assets/images/city_map_gray.png"));
        assert(mapEngine.GetImageWidth() == 1024);
        assert(mapEngine.GetImageHeight() == 1024);
        assert(mapEngine.GetRgbaPixels().size() == 1024U * 1024U * 4U);

        // Verify river water classification on the 1024x1024 urban map
        assert(mapEngine.GetTile(205, 90).tileKind == MapTileKind::Water);
        assert(!mapEngine.IsWalkable(205, 90));
        assert(mapEngine.GetMoveCost(205, 90) == 255);

        // Mutate a tile and round-trip via CSV
        assert(mapEngine.SetTile(205, 90, MapTileData{MapTileKind::Bridge, true, 1, 210}));
        assert(mapEngine.IsWalkable(205, 90));
        assert(mapEngine.GetMoveCost(205, 90) == 1);

        const std::string csvPath = "/tmp/test_map_grid_256.csv";
        assert(mapEngine.SaveLogicalGridCsv(csvPath));
        MapEngine reloadedMap;
        assert(reloadedMap.LoadLogicalGridCsv(csvPath));
        assert(reloadedMap.GetTile(205, 90).tileKind == MapTileKind::Bridge);
        assert(reloadedMap.IsWalkable(205, 90));
        std::error_code fsErr;
        std::filesystem::remove(csvPath, fsErr);

        // Verify Camera2D ScreenToWorld, WorldToTile, and cursor-anchored zoom
        Camera2D camera;
        camera.ConfigureViewport(RectInt{424, 107, 208, 152}, 256.0F, 256.0F);
        camera.ResetView();
        const float cursorX = 528.0F;
        const float cursorY = 183.0F;
        const WorldPoint2D worldBefore = camera.ScreenToWorld(cursorX, cursorY);
        const PointInt tileBefore = camera.WorldToTile(
            worldBefore.worldPosX, worldBefore.worldPosY, 256, 256);
        camera.ZoomAtScreenPoint(2.5F, cursorX, cursorY);
        const PointInt tileAfter = camera.ScreenToTile(cursorX, cursorY, 256, 256);
        assert(std::abs(tileAfter.posX - tileBefore.posX) <= 1);
        assert(std::abs(tileAfter.posY - tileBefore.posY) <= 1);

        camera.PanByScreenDelta(20.0F, -10.0F);
        const WorldPoint2D worldAfterPan = camera.ScreenToWorld(cursorX, cursorY);
        assert(worldAfterPan.worldPosX < worldBefore.worldPosX);

        // Verify SupportGame debug overlay & palette cycling
        SupportGame mapGame(61U);
        assert(!mapGame.GetMapEngine().IsDebugOverlayEnabled());
        mapGame.ToggleMapDebugOverlay();
        assert(mapGame.GetMapEngine().IsDebugOverlayEnabled());
        assert(mapGame.GetActiveMapPalette() == MapPaletteKind::DaylightUrban);
        mapGame.CycleMapPalette();
        assert(mapGame.GetActiveMapPalette() == MapPaletteKind::NightNeon);
        mapGame.CycleMapPalette();
        assert(mapGame.GetActiveMapPalette() == MapPaletteKind::TacticalThermal);

        // Verify A* route calculation, distance, zoom in/out, and route comparison
        const MapRouteResult routeA = mapEngine.ComputeRoute(PointInt{124, 52}, PointInt{165, 216}, false);
        const MapRouteResult routeB = mapEngine.ComputeRoute(PointInt{124, 52}, PointInt{165, 216}, true);
        assert(routeA.found && routeB.found);
        assert(routeA.totalSteps > 0 && routeB.totalSteps > 0);
        assert(routeA.euclideanDistance > 10.0F);

        const float zoomBefore = mapGame.GetMapCamera().GetZoomLevel();
        mapGame.ZoomMapIn();
        assert(mapGame.GetMapCamera().GetZoomLevel() > zoomBefore);
        mapGame.ZoomMapOut();
        assert(mapGame.GetMapCamera().GetZoomLevel() < zoomBefore * 1.1F);
    }

    // EN: Verify caller-closed chats stay gray/blurred in list until player closes them
    // ES: Verifica que los chats cerrados por contacto quedan gris/borroneados hasta que el jugador los cierre
    {
        SupportGame closedUiGame(73U);
        closedUiGame.SetAudioEnabled(false);
        closedUiGame.StartQuickMatch();
        ensureTicket(closedUiGame);
        const int firstId = closedUiGame.GetSelectedTicket()->ticketId;
        for (int step = 0; step < 12; ++step) {
            closedUiGame.Update(5.0F);
        }
        assert(closedUiGame.GetSelectedTicket() != nullptr);
        assert(closedUiGame.GetSelectedTicket()->isClosedByCaller);

        PixelCanvas closedCanvas(kCanvasWidth, kCanvasHeight);
        GameRenderer closedRenderer;
        const auto hits = closedRenderer.Render(closedCanvas, closedUiGame, PointInt{10, 10});
        assert(!hits.empty());

        closedUiGame.CloseSelectedTicket();
        for (const SupportTicket& item : closedUiGame.GetActiveTickets()) {
            assert(item.ticketId != firstId);
        }
    }

    // EN: Verify Z-Mail desktop email inbox (payments, company notices, news, claim once)
    // ES: Verifica la bandeja Z-Mail (pagos, avisos de empresa, noticias y cobro único)
    {
        SupportGame mailGame(81U);
        mailGame.SetAudioEnabled(false);
        assert(mailGame.GetInboxEmails().size() >= 3);
        assert(mailGame.GetUnreadEmailCount() >= 3);

        int payEmailIdx = -1;
        for (int idx = 0; idx < static_cast<int>(mailGame.GetInboxEmails().size()); ++idx) {
            if (mailGame.GetInboxEmails()[static_cast<std::size_t>(idx)].paymentAmount > 0) {
                payEmailIdx = idx;
                break;
            }
        }
        assert(payEmailIdx >= 0);
        const int moneyBefore = mailGame.GetPlayerMoney();
        const int expectedPay = mailGame.GetInboxEmails()[static_cast<std::size_t>(payEmailIdx)].paymentAmount;
        mailGame.SelectEmailByIndex(payEmailIdx);
        assert(mailGame.GetInboxEmails()[static_cast<std::size_t>(payEmailIdx)].isRead);
        mailGame.ClaimSelectedEmailPayment();
        assert(mailGame.GetPlayerMoney() == moneyBefore + expectedPay);
        // Claiming twice does not duplicate money
        mailGame.ClaimSelectedEmailPayment();
        assert(mailGame.GetPlayerMoney() == moneyBefore + expectedPay);

        mailGame.OpenPcDesktop();
        mailGame.ToggleDesktopApp(DesktopAppKind::Email);
        assert(mailGame.GetOpenDesktopApp() == DesktopAppKind::Email);
        PixelCanvas mailCanvas(kCanvasWidth, kCanvasHeight);
        GameRenderer mailRenderer;
        const auto mailHits = mailRenderer.Render(mailCanvas, mailGame, PointInt{200, 120});
        assert(!mailHits.empty());
    }

    // EN: Verify support program always starts offline across all game modes
    // ES: Verifica que el programa de soporte siempre inicia fuera de línea en cualquier modo
    {
        SupportGame offlineCheck(99U);
        offlineCheck.SetAudioEnabled(false);
        offlineCheck.StartQuickMatch();
        assert(!offlineCheck.IsSupportOnline());
        offlineCheck.StartShift(ServiceVertical::DeliveryCare);
        assert(!offlineCheck.IsSupportOnline());
        offlineCheck.StartFreeModeGame();
        assert(!offlineCheck.IsSupportOnline());
    }

    // EN: Verify Team Leader rosters (FoodNow=4, VehicleNow=6, Healthere=4, GuardNow=4) & coaching emails
    // ES: Verifica los Team Leaders por vertical (FoodNow=4, VehicleNow=6, Healthere=4, GuardNow=4) y correos
    {
        assert(GetTeamLeadersForVertical(ServiceVertical::DeliveryCare).size() == 4);
        assert(GetTeamLeadersForVertical(ServiceVertical::RideHailingBolt).size() == 6);
        assert(GetTeamLeadersForVertical(ServiceVertical::AmbulanceEms).size() == 4);
        assert(GetTeamLeadersForVertical(ServiceVertical::Emergency911).size() == 4);

        SupportGame tlGame(101U);
        tlGame.SetAudioEnabled(false);
        tlGame.StartShift(ServiceVertical::RideHailingBolt);
        const TeamLeaderProfile& assignedTl = tlGame.GetAssignedTeamLeader();
        assert(!assignedTl.fullName.empty());

        bool foundOnboarding = false;
        for (const DesktopEmailMessage& mail : tlGame.GetInboxEmails()) {
            if (mail.senderName.find(assignedTl.fullName) != std::string::npos) {
                foundOnboarding = true;
                break;
            }
        }
        assert(foundOnboarding);

        // Coaching advice string adapts to KPIs
        KpiMetrics slowAttKpi{};
        slowAttKpi.talkResponseCount = 1;
        slowAttKpi.totalTalkResponseSeconds = 30.0F;
        const std::string attAdvice = tlGame.BuildTeamLeaderCoachingAdvice(slowAttKpi, 90, 3, 0);
        assert(attAdvice.find("ATT") != std::string::npos);

        // Verify workweek starts at Week 0 and increments on StartNextWorkWeek
        assert(tlGame.GetCurrentWeekIndex() == 0);
        tlGame.StartNextWorkWeek();
        assert(tlGame.GetCurrentWeekIndex() == 1);
    }

    // EN: Verify Zbrowser desktop web browser & city/company websites
    // ES: Verifica el navegador web Zbrowser y los sitios de ciudad y empresa
    {
        assert(GetZbrowserSites().size() >= 5);
        SupportGame webGame(105U);
        webGame.SetAudioEnabled(false);
        webGame.OpenPcDesktop();
        webGame.ToggleDesktopApp(DesktopAppKind::Browser);
        assert(webGame.GetOpenDesktopApp() == DesktopAppKind::Browser);
        webGame.SelectBrowserSite(2);
        assert(webGame.GetSelectedBrowserSiteIndex() == 2);

        PixelCanvas webCanvas(kCanvasWidth, kCanvasHeight);
        GameRenderer webRenderer;
        const auto webHits = webRenderer.Render(webCanvas, webGame, PointInt{200, 120});
        bool foundSiteHit = false;
        for (const UiHitBox& hb : webHits) {
            if (hb.targetKind == UiHitTargetKind::BrowserSelectSite) {
                foundSiteHit = true;
                break;
            }
        }
        assert(foundSiteHit);
    }

    // EN: Verify House Build Mode (walls, windows, doors, wallpaper, floor tiles, and save/load)
    // ES: Verifica el Modo Construcción de Casa (paredes, ventanas, puertas, papel tapiz, baldosas y guardado)
    {
        SupportGame buildGame(106U);
        buildGame.SetAudioEnabled(false);
        buildGame.StartShift(ServiceVertical::DeliveryCare);
        buildGame.OpenPlayerHome();
        assert(buildGame.GetHomeWallU(0, 0).kind == WallSegmentKind::SolidWall);
        assert(buildGame.GetHomeWallV(0, 0).kind == WallSegmentKind::SolidWall);
        assert(buildGame.GetHomeTileFloor(2, 2) == TileFloorKind::InheritGlobal);

        buildGame.ToggleHomeBuildMode();
        assert(buildGame.IsHomeBuildMode());

        // Place a SolidWall first, then replace it with a WindowWall on the frontmost edge
        buildGame.SelectHomeBuildCategory(HomeBuildCategory::Structure);
        const int testEdgeV = buildGame.GetHomeGridDepth();
        const PointInt edgeCenter = IsoGridEdgeToRoomOffset(
            2.5, static_cast<double>(testEdgeV), buildGame.GetHomeGridWidth(), buildGame.GetHomeGridDepth());
        buildGame.SelectHomeBuildTool(0); // SolidWall
        buildGame.ApplyHomeBuildAt(edgeCenter.posX, edgeCenter.posY);
        assert(buildGame.GetHomeWallU(testEdgeV, 2).kind == WallSegmentKind::SolidWall);
        buildGame.SelectHomeBuildTool(1); // WindowWall
        assert(buildGame.GetSelectedWallTool() == WallSegmentKind::WindowWall);
        const int moneyBeforeWall = buildGame.GetPlayerMoney();
        buildGame.ApplyHomeBuildAt(edgeCenter.posX, edgeCenter.posY - kHomeWallHeightPx / 2);
        assert(buildGame.GetHomeWallU(testEdgeV, 2).kind == WallSegmentKind::WindowWall);
        assert(buildGame.GetPlayerMoney() < moneyBeforeWall);

        // Apply Wallpaper to that wall
        buildGame.SelectHomeBuildCategory(HomeBuildCategory::Wallpaper);
        buildGame.SelectHomeBuildTool(3); // WarmBrick
        assert(buildGame.GetSelectedWallpaper() == WallpaperStyleKind::WarmBrick);
        buildGame.ApplyHomeBuildAt(edgeCenter.posX, edgeCenter.posY - kHomeWallHeightPx / 2);
        assert(buildGame.GetHomeWallU(testEdgeV, 2).wallpaper == WallpaperStyleKind::WarmBrick);

        // Place a floor tile at (2, 2)
        buildGame.SelectHomeBuildCategory(HomeBuildCategory::FloorTiles);
        buildGame.SelectHomeBuildTool(1); // MarbleTile
        const PointInt tileCenter = IsoTileToRoomCenter(
            2, 2, buildGame.GetHomeGridWidth(), buildGame.GetHomeGridDepth());
        buildGame.ApplyHomeBuildAt(tileCenter.posX, tileCenter.posY);
        assert(buildGame.GetHomeTileFloor(2, 2) == TileFloorKind::MarbleTile);

        // Save and restore snapshot
        const GameSnapshot builtSnap = buildGame.CaptureSnapshot("build_test");
        assert(SaveSystem::WriteSnapshotToSlot(0, builtSnap, "saves_test"));
        GameSnapshot loadedSnap{};
        assert(SaveSystem::ReadSnapshotFromSlot(0, loadedSnap, "saves_test"));
        SupportGame restoredBuildGame(107U);
        restoredBuildGame.SetAudioEnabled(false);
        restoredBuildGame.RestoreSnapshot(loadedSnap);
        assert(restoredBuildGame.GetHomeWallU(testEdgeV, 2).kind == WallSegmentKind::WindowWall);
        assert(restoredBuildGame.GetHomeWallU(testEdgeV, 2).wallpaper == WallpaperStyleKind::WarmBrick);
        assert(restoredBuildGame.GetHomeTileFloor(2, 2) == TileFloorKind::MarbleTile);
        (void)SaveSystem::DeleteSlotFile(0, "saves_test");

        // Render PlayerHome in Build Mode
        PixelCanvas buildCanvas(kCanvasWidth, kCanvasHeight);
        GameRenderer buildRenderer;
        const auto buildHits = buildRenderer.Render(buildCanvas, buildGame, PointInt{420, 120});
        bool foundBuildBtn = false;
        for (const UiHitBox& hb : buildHits) {
            if (hb.targetKind == UiHitTargetKind::ToggleHomeBuildBtn) {
                foundBuildBtn = true;
                break;
            }
        }
        assert(foundBuildBtn);
    }

    // EN: Verify Visual Novel Dialogue Engine (typewriter, skip, branching replies, bilingual text, and render)
    // ES: Verifica el Motor de Diálogos estilo novela visual (tipeo, salto, respuestas, bilingüe y render)
    {
        SupportGame dlgGame(108U);
        dlgGame.SetAudioEnabled(false);
        dlgGame.StartStoryCharacter(StoryCharacter::Kevin);
        const int moneyBefore = dlgGame.GetPlayerMoney();

        dlgGame.StartStoryDialogue(DialogueSceneKind::OnboardingTeamLeader);
        assert(dlgGame.GetScreenState() == GameScreenState::VisualDialogue);
        assert(dlgGame.GetDialogueEngine().IsActive());
        assert(dlgGame.GetDialogueEngine().GetCurrentNodeNumber() == 1);

        // Typewriter advance: first AdvanceOrSkip completes line 1, second advances to node 2 (with choices)
        dlgGame.Update(0.1F);
        assert(!dlgGame.GetDialogueEngine().IsCurrentLineFullyRevealed(dlgGame.GetLanguage()));
        dlgGame.AdvanceOrSkipDialogue();
        assert(dlgGame.GetDialogueEngine().IsCurrentLineFullyRevealed(dlgGame.GetLanguage()));
        dlgGame.AdvanceOrSkipDialogue();
        assert(dlgGame.GetDialogueEngine().GetCurrentNodeNumber() == 2);

        // Complete node 2 text and render VisualDialogue with choice buttons
        dlgGame.AdvanceOrSkipDialogue();
        PixelCanvas dlgCanvas(kCanvasWidth, kCanvasHeight);
        GameRenderer dlgRenderer;
        const auto dlgHits = dlgRenderer.Render(dlgCanvas, dlgGame, PointInt{320, 200});
        bool foundChoiceHit = false;
        bool foundSkipHit = false;
        for (const UiHitBox& hb : dlgHits) {
            if (hb.targetKind == UiHitTargetKind::DialogueSelectChoice) {
                foundChoiceHit = true;
            } else if (hb.targetKind == UiHitTargetKind::DialogueSkipAllBtn) {
                foundSkipHit = true;
            }
        }
        assert(foundChoiceHit && foundSkipHit);

        // Select choice 2 (+$10 coffee bonus)
        dlgGame.SelectDialogueChoice(2);
        assert(dlgGame.GetPlayerMoney() == moneyBefore + 10);

        // Skip entire dialogue returns to PlayerHome
        dlgGame.SkipEntireDialogue();
        assert(dlgGame.GetScreenState() == GameScreenState::PlayerHome);
        assert(!dlgGame.GetDialogueEngine().IsActive());
    }

    // EN: Verify strict session isolation (unsaved sessions are destroyed; no emails leak between characters)
    // ES: Verifica aislamiento estricto de partidas (sin guardar se destruyen; sin correos filtrados entre personajes)
    {
        SupportGame isoGame(109U);
        isoGame.SetAudioEnabled(false);
        isoGame.StartStoryCharacter(StoryCharacter::Sergi);
        bool hasSergiMail = false;
        for (const auto& mail : isoGame.GetInboxEmails()) {
            if (mail.bodyText.find("Sergi") != std::string::npos ||
                mail.subjectLine.find("Sergi") != std::string::npos) {
                hasSergiMail = true;
            }
        }
        assert(hasSergiMail);

        // Return to title without saving -> unsaved session is destroyed
        isoGame.ReturnToTitleScreen();
        assert(!isoGame.HasActiveSession());
        assert(isoGame.GetInboxEmails().empty());

        // Start a new game as Kevin -> zero emails for Sergi
        isoGame.StartStoryCharacter(StoryCharacter::Kevin);
        bool leakedSergiMail = false;
        bool hasKevinMail = false;
        for (const auto& mail : isoGame.GetInboxEmails()) {
            if (mail.bodyText.find("Sergi") != std::string::npos ||
                mail.subjectLine.find("Sergi") != std::string::npos) {
                leakedSergiMail = true;
            }
            if (mail.bodyText.find("Kevin") != std::string::npos ||
                mail.subjectLine.find("Kevin") != std::string::npos) {
                hasKevinMail = true;
            }
        }
        assert(!leakedSergiMail);
        assert(hasKevinMail);

        // Verify Power Off confirmation pop-up in PcDesktop
        isoGame.OpenPcDesktop();
        assert(!isoGame.IsPowerOffPromptOpen());
        isoGame.RequestPowerOffPrompt();
        assert(isoGame.IsPowerOffPromptOpen());
        PixelCanvas pwrCanvas(kCanvasWidth, kCanvasHeight);
        GameRenderer pwrRenderer;
        const auto pwrHits = pwrRenderer.Render(pwrCanvas, isoGame, PointInt{320, 180});
        bool foundConfirmPwr = false;
        bool foundCancelPwr = false;
        for (const UiHitBox& hb : pwrHits) {
            if (hb.targetKind == UiHitTargetKind::DesktopConfirmPowerOff) foundConfirmPwr = true;
            if (hb.targetKind == UiHitTargetKind::DesktopCancelPowerOff) foundCancelPwr = true;
        }
        assert(foundConfirmPwr && foundCancelPwr);
        isoGame.CancelPowerOffPrompt();
        assert(!isoGame.IsPowerOffPromptOpen());
        assert(isoGame.GetScreenState() == GameScreenState::PcDesktop);
        isoGame.RequestPowerOffPrompt();
        isoGame.ConfirmPowerOffPc();
        assert(!isoGame.IsPowerOffPromptOpen());
        assert(isoGame.GetScreenState() == GameScreenState::PlayerHome);

        // Verify 24h in-game clock = 24 real minutes (1 real sec = 1 in-game min)
        assert(isoGame.GetFormattedInGameTime() == "08:00");
        isoGame.Update(60.0F);
        assert(isoGame.GetFormattedInGameTime() == "09:00");
        assert(isoGame.GetFormattedInGameDate() == "02/03/26");
        for (int step = 0; step < 24; ++step) {
            isoGame.Update(60.0F); // 24 real minutes = 24 in-game hours
        }
        assert(isoGame.GetFormattedInGameTime() == "09:00");
        assert(isoGame.GetFormattedInGameDate() == "02/03/26");

        // Verify floating collapsible home drawers & home zoom in/out on PlayerHome
        assert(!isoGame.IsHomeObjectsDrawerOpen());
        isoGame.ToggleHomeObjectsDrawer();
        assert(isoGame.IsHomeObjectsDrawerOpen());
        assert(isoGame.GetHomeZoomLevel() == 1.0F);
        isoGame.AdjustHomeZoom(0.5F);
        assert(isoGame.GetHomeZoomLevel() == 1.5F);
        isoGame.AdjustHomeZoom(2.0F);
        assert(isoGame.GetHomeZoomLevel() == 2.0F);
        isoGame.AdjustHomeZoom(-3.0F);
        assert(isoGame.GetHomeZoomLevel() == 0.75F);
        isoGame.AdjustHomeZoom(0.25F);
        assert(isoGame.GetHomeZoomLevel() == 1.0F);

        const auto homeHits = pwrRenderer.Render(pwrCanvas, isoGame, PointInt{420, 64});
        bool foundObjectsToggle = false;
        bool foundEditToggle = false;
        bool foundBuildToggle = false;
        bool foundZoomIn = false;
        bool foundZoomOut = false;
        for (const UiHitBox& hb : homeHits) {
            if (hb.targetKind == UiHitTargetKind::ToggleHomeObjectsDrawer) foundObjectsToggle = true;
            if (hb.targetKind == UiHitTargetKind::ToggleHomeEditBtn) foundEditToggle = true;
            if (hb.targetKind == UiHitTargetKind::ToggleHomeBuildBtn) foundBuildToggle = true;
            if (hb.targetKind == UiHitTargetKind::HomeZoomInBtn) foundZoomIn = true;
            if (hb.targetKind == UiHitTargetKind::HomeZoomOutBtn) foundZoomOut = true;
        }
        assert(foundObjectsToggle && foundEditToggle && foundBuildToggle && foundZoomIn && foundZoomOut);

        // Verify PC Terminal app and AMBITION ($1000) cheat
        isoGame.OpenPcDesktop();
        assert(isoGame.GetScreenState() == GameScreenState::PcDesktop);
        const int moneyBeforeCheat = isoGame.GetPlayerMoney();
        isoGame.ToggleDesktopApp(DesktopAppKind::Terminal);
        for (const char ch : std::string_view("AMBITION")) {
            isoGame.AppendDesktopTextChar(ch);
        }
        assert(isoGame.GetTerminalInput() == "AMBITION");
        isoGame.SubmitDesktopTextEntry();
        assert(isoGame.GetPlayerMoney() == moneyBeforeCheat + 1000);
        assert(!isoGame.GetTerminalHistory().empty());

        // Verify DOD IsoSpriteBatch frustum culling and O(N) radix depth sorting
        SpriteWorldStorage batchStorage;
        batchStorage.ReserveCapacity(4);
        auto pushSprite = [&](const float posX, const float posY, const std::uint8_t layer) {
            batchStorage.worldPosX.push_back(posX);
            batchStorage.worldPosY.push_back(posY);
            batchStorage.halfExtentX.push_back(16.0F);
            batchStorage.halfExtentY.push_back(16.0F);
            batchStorage.spriteWidth.push_back(32.0F);
            batchStorage.spriteHeight.push_back(32.0F);
            batchStorage.depthBiasPx.push_back(0.0F);
            batchStorage.atlasMinTexelX.push_back(0U);
            batchStorage.atlasMinTexelY.push_back(0U);
            batchStorage.atlasMaxTexelX.push_back(32U);
            batchStorage.atlasMaxTexelY.push_back(32U);
            batchStorage.packedTintRgba.push_back(0xFFFFFFFFU);
            batchStorage.layerPriority.push_back(layer);
            batchStorage.visibilityMask.push_back(1U);
        };
        pushSprite(100.0F, 120.0F, 1U);   // Visible front
        pushSprite(100.0F, 40.0F, 1U);    // Visible back
        pushSprite(2000.0F, 2000.0F, 1U); // Culled outside frustum
        IsoCameraView2D batchCam{100.0F, 100.0F, 640.0F, 360.0F, 1.0F};
        BuildVisibleSpriteBatch(batchStorage, batchCam);
        assert(batchStorage.gpuUploadInstances.size() == 2U);
        assert(batchStorage.gpuUploadInstances[0].worldPosY == 40.0F);
        assert(batchStorage.gpuUploadInstances[1].worldPosY == 120.0F);
    }

    // EN: Verify external .room layout save & load round-trip via RoomLayoutEngine
    // ES: Verifica lectura y escritura en archivo externo .room mediante RoomLayoutEngine
    {
        RoomPlaceDefinition hospitalRoom = RoomLayoutEngine::CreatePresetRoom(CityLocationKind::Hospital);
        hospitalRoom.tileFloors[2][3] = TileFloorKind::Azulejo;
        hospitalRoom.wallsU[4][5] = HomeWallSegment{WallSegmentKind::DoorWall, WallpaperStyleKind::SkyStripes};
        hospitalRoom.placements[0].tileU = 5;
        hospitalRoom.placements[0].tileV = 6;

        const std::string testRoomPath = "/tmp/test_hospital_layout.room";
        assert(RoomLayoutEngine::SaveRoomFile(testRoomPath, hospitalRoom));

        RoomPlaceDefinition loadedRoom{};
        assert(RoomLayoutEngine::LoadRoomFile(testRoomPath, loadedRoom));
        assert(loadedRoom.roomId == "hospital");
        assert(loadedRoom.tileFloors[2][3] == TileFloorKind::Azulejo);
        assert(loadedRoom.wallsU[4][5].kind == WallSegmentKind::DoorWall);
        assert(loadedRoom.wallsU[4][5].wallpaper == WallpaperStyleKind::SkyStripes);
        assert(loadedRoom.placements[0].tileU == 5 && loadedRoom.placements[0].tileV == 6);
    }

    // EN: Verify continuous long-click drag strokes for all Place Builder add/remove tools
    // ES: Verifica trazos continuos con clic largo para todas las herramientas agregar/quitar del Constructor
    {
        SupportGame dragGame(20261213U);
        dragGame.SetAudioEnabled(false);
        dragGame.OpenRoomBuilderFromTitle(BuilderBaseKind::EmptyMap);
        assert(dragGame.IsHomeBuildMode());

        // 1. Floor tiles: fast click-and-drag from (0,2) to (4,2) interpolates all 5 tiles in 1 Undo step
        dragGame.SelectHomeBuildCategory(HomeBuildCategory::FloorTiles);
        dragGame.SelectHomeBuildTool(0); // OakWood
        const PointInt floorStart = IsoTileToRoomCenter(0, 2);
        const PointInt floorEnd = IsoTileToRoomCenter(4, 2);
        dragGame.BeginPaintStroke();
        dragGame.ContinuePaintStrokeAt(floorStart.posX, floorStart.posY);
        dragGame.ContinuePaintStrokeAt(floorEnd.posX, floorEnd.posY);
        dragGame.EndPaintStroke();
        for (int u = 0; u <= 4; ++u) {
            assert(dragGame.GetHomeTileFloor(u, 2) == TileFloorKind::OakWood);
        }
        assert(dragGame.UndoRoomCommand());
        for (int u = 0; u <= 4; ++u) {
            assert(dragGame.GetHomeTileFloor(u, 2) == TileFloorKind::InheritGlobal);
        }
        assert(dragGame.RedoRoomCommand());

        // 2. Columns: orthogonal drag places a straight row of columns in 1 Undo step
        dragGame.SelectHomeBuildCategory(HomeBuildCategory::Structure);
        const auto wallCatalog = GetWallBuildCatalog();
        int columnIdx = -1;
        int solidIdx = -1;
        for (std::size_t idx = 0; idx < wallCatalog.size(); ++idx) {
            if (wallCatalog[idx].wallKind == WallSegmentKind::ColumnWall) {
                columnIdx = static_cast<int>(idx);
            } else if (wallCatalog[idx].wallKind == WallSegmentKind::SolidWall) {
                solidIdx = static_cast<int>(idx);
            }
        }
        assert(columnIdx >= 0 && solidIdx >= 0);
        dragGame.SelectHomeBuildTool(columnIdx);
        assert(dragGame.IsOrthogonalWallDragToolActive());
        const PointInt colStart = IsoGridEdgeToRoomOffset(1.0, 2.0);
        const PointInt colEnd = IsoGridEdgeToRoomOffset(4.0, 2.0);
        dragGame.BeginPaintStroke();
        dragGame.ContinuePaintStrokeAt(colStart.posX, colStart.posY);
        dragGame.ContinuePaintStrokeAt(colEnd.posX, colEnd.posY);
        dragGame.EndPaintStroke();
        for (int spanU = 1; spanU < 4; ++spanU) {
            assert(dragGame.GetHomeWallU(2, spanU).kind == WallSegmentKind::ColumnWall);
        }

        // 3. Hammer (Delete) drag across walls demolishes all swept walls WITHOUT deleting underlying floor tiles
        dragGame.SelectBuilderEditTool(BuilderEditTool::Delete);
        assert(dragGame.IsHomeEditMode() && dragGame.IsDragCapableEditTool());
        dragGame.BeginEditToolStroke();
        for (int spanU = 1; spanU < 4; ++spanU) {
            const PointInt wallMid = IsoGridEdgeToRoomOffset(static_cast<double>(spanU) + 0.5, 2.0);
            dragGame.ContinueEditToolStrokeAt(wallMid.posX, wallMid.posY - kHomeWallHeightPx / 2, -1);
        }
        dragGame.EndEditToolStroke();
        for (int spanU = 1; spanU < 4; ++spanU) {
            assert(dragGame.GetHomeWallU(2, spanU).kind == WallSegmentKind::None);
        }
        // Floor tiles at row v=2 must remain intact after wall-delete drag
        for (int u = 0; u <= 4; ++u) {
            assert(dragGame.GetHomeTileFloor(u, 2) == TileFloorKind::OakWood);
        }
        // Single Undo restores all 3 demolished walls
        assert(dragGame.UndoRoomCommand());
        for (int spanU = 1; spanU < 4; ++spanU) {
            assert(dragGame.GetHomeWallU(2, spanU).kind == WallSegmentKind::ColumnWall);
        }

        // 4. Hammer (Delete) drag across floor tiles clears all interpolated tiles WITHOUT demolishing walls
        const PointInt floorDelStart = IsoTileToRoomCenter(0, 2);
        const PointInt floorDelEnd = IsoTileToRoomCenter(4, 2);
        dragGame.BeginEditToolStroke();
        dragGame.ContinueEditToolStrokeAt(floorDelStart.posX, floorDelStart.posY, -1);
        dragGame.ContinueEditToolStrokeAt(floorDelEnd.posX, floorDelEnd.posY, -1);
        dragGame.EndEditToolStroke();
        for (int u = 0; u <= 4; ++u) {
            assert(dragGame.GetHomeTileFloor(u, 2) == TileFloorKind::InheritGlobal);
        }
        for (int spanU = 1; spanU < 4; ++spanU) {
            assert(dragGame.GetHomeWallU(2, spanU).kind == WallSegmentKind::ColumnWall);
        }

        // 5. ColorTint drag across walls applies swatch color cleanly in Edit Mode
        dragGame.SelectBuilderEditTool(BuilderEditTool::ColorTint);
        dragGame.SelectBuilderColorSwatch(2);
        const ColorRGBA expectedTint = dragGame.GetSelectedBuilderColor();
        dragGame.BeginEditToolStroke();
        for (int spanU = 1; spanU < 4; ++spanU) {
            const PointInt wallMid = IsoGridEdgeToRoomOffset(static_cast<double>(spanU) + 0.5, 2.0);
            dragGame.ContinueEditToolStrokeAt(wallMid.posX, wallMid.posY - kHomeWallHeightPx / 2, -1);
        }
        dragGame.EndEditToolStroke();
        for (int spanU = 1; spanU < 4; ++spanU) {
            const ColorRGBA actualTint = dragGame.GetHomeWallU(2, spanU).wallTint;
            assert(actualTint.red == expectedTint.red &&
                   actualTint.green == expectedTint.green &&
                   actualTint.blue == expectedTint.blue);
        }

        // 6. Verify floor cell place/remove tools (+ CELDA / - CELDA) & sprite footprints
        assert(GetHomeObjectFootprint(static_cast<int>(HomeItemKind::ProDeskPc), 0).spanU == 1);
        assert(GetHomeObjectFootprint(static_cast<int>(HomeItemKind::ProDeskPc), 0).spanV == 3);
        assert(GetHomeObjectFootprint(static_cast<int>(HomeItemKind::Bookshelf), 0).spanU == 2);
        assert(GetHomeObjectFootprint(static_cast<int>(HomeItemKind::Bookshelf), 0).spanV == 1);

        dragGame.ToggleHomeBuildMode();
        assert(dragGame.IsHomeBuildMode());
        dragGame.SelectHomeBuildCategory(HomeBuildCategory::FloorTiles);
        dragGame.SelectHomeBuildTool(11); // EmptyVoid (- CELDA)
        assert(dragGame.GetSelectedTileFloor() == TileFloorKind::EmptyVoid);
        const PointInt voidStart = IsoTileToRoomCenter(0, 4);
        const PointInt voidEnd = IsoTileToRoomCenter(3, 4);
        dragGame.BeginPaintStroke();
        dragGame.ContinuePaintStrokeAt(voidStart.posX, voidStart.posY);
        dragGame.ContinuePaintStrokeAt(voidEnd.posX, voidEnd.posY);
        dragGame.EndPaintStroke();
        for (int u = 0; u <= 3; ++u) {
            assert(dragGame.GetHomeTileFloor(u, 4) == TileFloorKind::EmptyVoid);
        }

        // Painting a baldosa on EmptyVoid must not overwrite EmptyVoid until a floor cell is placed
        dragGame.SelectHomeBuildTool(0); // OakWood
        dragGame.BeginPaintStroke();
        dragGame.ContinuePaintStrokeAt(voidStart.posX, voidStart.posY);
        dragGame.EndPaintStroke();
        assert(dragGame.GetHomeTileFloor(0, 4) == TileFloorKind::EmptyVoid);

        // FillAll with OakWood only fills active cells and preserves EmptyVoid cutouts
        dragGame.ApplyHomeBuildFillAll();
        assert(dragGame.GetHomeTileFloor(0, 4) == TileFloorKind::EmptyVoid);
        assert(dragGame.GetHomeTileFloor(4, 4) == TileFloorKind::OakWood);

        // Place floor cells back (+ CELDA) with long-click drag, then tile them with Marble
        dragGame.SelectHomeBuildTool(10); // InheritGlobal (+ CELDA)
        dragGame.BeginPaintStroke();
        dragGame.ContinuePaintStrokeAt(voidStart.posX, voidStart.posY);
        dragGame.ContinuePaintStrokeAt(voidEnd.posX, voidEnd.posY);
        dragGame.EndPaintStroke();
        for (int u = 0; u <= 3; ++u) {
            assert(dragGame.GetHomeTileFloor(u, 4) == TileFloorKind::InheritGlobal);
        }
        dragGame.SelectHomeBuildTool(1); // MarbleTile
        dragGame.BeginPaintStroke();
        dragGame.ContinuePaintStrokeAt(voidStart.posX, voidStart.posY);
        dragGame.ContinuePaintStrokeAt(voidEnd.posX, voidEnd.posY);
        dragGame.EndPaintStroke();
        for (int u = 0; u <= 3; ++u) {
            assert(dragGame.GetHomeTileFloor(u, 4) == TileFloorKind::MarbleTile);
        }
    }

    std::cout << "All Pixel Support Desk 2D tests passed!\n";
    return 0;
}
