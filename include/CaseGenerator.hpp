#pragma once

#include "Types.hpp"

#include <random>
#include <string>

namespace PixelDesk {

// EN: Procedural generator for realistic support & emergency tickets per vertical
// ES: Generador procedural de tickets realistas de soporte y emergencia por vertical
class CaseGenerator {
public:
    explicit CaseGenerator(std::uint32_t seed = 42U);

    // EN: Generate a new ticket tailored to the active service vertical and language
    // ES: Genera un nuevo ticket adaptado a la vertical de servicio activa e idioma
    [[nodiscard]] SupportTicket CreateNextTicket(ServiceVertical vertical, int ticketId,
                                                 GameLanguage language = GameLanguage::Spanish);

    // EN: Return localized quick-reply message text for a given template tag
    // ES: Retorna el texto de respuesta rápida localizado para una etiqueta dada
    [[nodiscard]] static std::string BuildQuickReplyText(QuickReplyKind replyKind,
                                                           const SupportTicket& ticket,
                                                           GameLanguage language = GameLanguage::Spanish);

    // EN: Return human-readable label for a support action button
    // ES: Retorna la etiqueta legible para un botón de acción de soporte
    [[nodiscard]] static std::string_view GetActionButtonLabel(SupportActionKind actionKind,
                                                               ServiceVertical vertical,
                                                               GameLanguage language = GameLanguage::Spanish) noexcept;

private:
    std::mt19937 rng_;
};

} // namespace PixelDesk
