#include "CustomerAI.hpp"
#include "GameRenderer.hpp"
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

        // EN: Advance 120s so tickets drop to 60s (red alert <= 01:01) and verify max 3 cap
        // ES: Avanza 120s para bajar a 60s (alerta roja <= 01:01) y verifica tope de 3 chats
        for (int step = 0; step < 12; ++step) {
            game.Update(10.0F);
        }
        assert(game.GetActiveTickets().size() <= 3);
        assert(game.GetSelectedTicket()->slaRemainingSeconds <= kTicketRedAlertSeconds);

        // EN: Sending any reply resets that chat's SLA back to 3:00 (180s) and records ATT
        // ES: Enviar cualquier respuesta reinicia el SLA a 3:00 (180s) y registra ATT
        game.SendQuickReply(QuickReplyKind::HoldOn);
        assert(game.GetSelectedTicket()->slaRemainingSeconds == kTicketSlaDurationSeconds);
        assert(game.GetDailyKpi().GetAttSeconds() > 0.0F);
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

        assert(game.GetScreenState() == GameScreenState::PressAnyKey);
        const auto splashHits = renderer.Render(canvas, game, PointInt{320, 200});
        assert(splashHits.size() == 1);
        game.DismissPressAnyKey();
        assert(game.GetScreenState() == GameScreenState::LanguageSelect);
        const auto langHits = renderer.Render(canvas, game, PointInt{260, 220});
        assert(langHits.size() == 2);
        game.SelectLanguage(GameLanguage::English);
        assert(game.GetLanguage() == GameLanguage::English);
        assert(game.GetScreenState() == GameScreenState::TitleScreen);
        const auto titleHits = renderer.Render(canvas, game, PointInt{220, 190});
        assert(titleHits.size() == 5);
        assert(canvas.SaveToPpm("/tmp/super_support_title.ppm"));

        game.OpenNewGameMenu();
        assert(game.GetScreenState() == GameScreenState::NewGameMenu);
        const auto newGameHits = renderer.Render(canvas, game, PointInt{150, 150});
        assert(newGameHits.size() == 3);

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

        for (int waitIdx = 0; waitIdx < 150; ++waitIdx) {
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
        for (int waitIdx = 0; waitIdx < 150; ++waitIdx) {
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
        assert(movedDesk.tileU >= 0 && movedDesk.tileU <= (kHomeGridTiles - deskFoot.spanU));
        assert(movedDesk.tileV >= 0 && movedDesk.tileV <= (kHomeGridTiles - deskFoot.spanV));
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
            const PointInt backCorner = IsoTileToRoomCenter(0, 0);
            game.PlaceHeldHomeObject(backCorner.posX, backCorner.posY);
            const std::vector<int> chairBehindOrder = depthRenderer.GetSortedVisibleHomeObjects(game);
            assert(indexOfKind(chairBehindOrder, kHomePlacementChair) <
                   indexOfKind(chairBehindOrder, static_cast<int>(HomeItemKind::ProDeskPc)));
            game.ResetHomePlacements();

            // Per-pixel sprite picking hits exact opaque pixels and ignores empty corner pixels
            assert(depthRenderer.PickHomeObjectAtPixel(game, 5, 5) == -1);
            const HomeObjectPlacement chairPos = game.GetHomePlacementByIndex(kHomePlacementChair);
            const PointInt chairCenter = IsoTileToRoomCenter(chairPos.tileU, chairPos.tileV);
            assert(depthRenderer.PickHomeObjectAtPixel(game, chairCenter.posX, chairCenter.posY - 14) ==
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
        assert(CustomerAI::AnalyzePlayerIntent("Hello, happy to help you today.") == PlayerMessageIntent::Greeting);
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
    }

    std::cout << "All Pixel Support Desk 2D tests passed!\n";
    return 0;
}
