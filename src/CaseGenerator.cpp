#include "CaseGenerator.hpp"

#include <array>
#include <vector>

namespace PixelDesk {

namespace {

struct ScenarioTemplate {
    std::string_view callerName;
    std::string_view callerRole;
    std::string_view verticalCategory;
    std::string_view statusLabel;
    std::string_view eventLabel;
    std::string_view primaryTag;
    std::string_view secondaryTag;
    std::string_view locationName;
    std::string_view paymentOrSeverity;
    std::string_view initialMessage;
    std::string_view followUpMessage;
    std::string_view detailSummary;
    SupportActionKind requiredAction;
    bool gpsDesynced;
    float slaSeconds;
};

constexpr std::array<ScenarioTemplate, 5> kDeliveryScenarios = {{
    {
        "Edwin Barillas", "Rider", "Restaurants", "Ending - 1 order",
        "Rider cerca del usuario", "Android", "GPS",
        "San Jorge Lote 19", "GTQ 56.00 (Cash)",
        "Fijate que el pedido es para San Jorge Lote 19, me podés apoyar con mi GPS?",
        "El mapa me manda 3 cuadras atrás y el cliente espera en el portón.",
        "Desajuste de pin GPS en entrega de La Taquería #6269.",
        SupportActionKind::FixGpsPin, true, 52.0F
    },
    {
        "Luis Ledesma", "Rider", "Market", "Waiting at door",
        "Sin respuesta", "iOS", "Llamada",
        "Av. Reforma 412", "GTQ 124.50 (Card)",
        "Llegué al edificio pero el guardia no tiene el número de apartamento.",
        "Intenté tocar timbre 3 veces y no contestan.",
        "Rider retenido en garita; requiere contactar al cliente.",
        SupportActionKind::ContactCustomer, false, 48.0F
    },
    {
        "Wilme Rodas", "Rider", "Restaurants", "Incident",
        "Paquete dañado", "Android", "Reembolso",
        "Zona 10 Calle 4", "GTQ 89.00 (Card)",
        "Se rompió la bolsa del caldo en un bache, el cliente pide solución.",
        "El resto de la orden está bien pero el envase principal se derramó.",
        "Incidente de pedido dañado en tránsito; aplica ajuste/reembolso.",
        SupportActionKind::AdjustOrRefund, false, 46.0F
    },
    {
        "Carlos Méndez", "Rider", "Pharmacy", "Delayed",
        "Local cerrado", "Android", "Cancelar",
        "Farmacia Central #12", "GTQ 210.00 (Cash)",
        "Llegué al local y ya bajaron la persiana hace 10 minutos.",
        "El dueño confirma que no pueden preparar la receta hoy.",
        "Comercio cerrado; requiere rechazar/cancelar el pedido.",
        SupportActionKind::RejectOrFlag, false, 45.0F
    },
    {
        "Sofía Gómez", "Rider", "Express", "Stopped",
        "Falla mecánica", "iOS", "Reasignar",
        "Blvd. Próceres Km 5", "GTQ 72.00 (Card)",
        "Se pinchó la llanta trasera de la moto, necesito pasar el pedido a otro rider.",
        "Estoy segura en la vereda pero no puedo completar la ruta.",
        "Falla mecánica de unidad; despachar rider de respaldo.",
        SupportActionKind::DispatchBackupUnit, false, 50.0F
    }
}};

constexpr std::array<ScenarioTemplate, 5> kAmbulanceScenarios = {{
    {
        "Dra. Elena Ruiz", "Paramedic", "Trauma", "En Route - ALS 04",
        "Calle cortada", "ALS-04", "GPS",
        "Av. Colón y 9 de Julio", "Código Amarillo",
        "Corte total por obra en Av. Colón, necesitamos desvío GPS hacia Hospital Central!",
        "Tenemos paciente estable con fractura, buscamos la vía más rápida.",
        "Ambulancia ALS-04 bloqueada; recalcular ruta GPS al hospital.",
        SupportActionKind::FixGpsPin, true, 44.0F
    },
    {
        "Téc. Marcos Silva", "EMT", "Road Crash", "On Scene",
        "Múltiples heridos", "BLS-11", "Apoyo",
        "Autopista Norte Km 14", "Código Rojo",
        "Choque múltiple con 3 lesionados, requerimos segunda ambulancia ALS urgente.",
        "Uno de los ocupantes está atrapado, ya llegó bomberos.",
        "Escena multi-víctima; despachar unidad de apoyo ALS.",
        SupportActionKind::DispatchBackupUnit, false, 40.0F
    },
    {
        "Lucía Pereyra", "Caller", "Cardiac", "Triage Pending",
        "Dolor torácico", "GN-MED", "Crítico",
        "Calle Mitre 840", "Código Rojo",
        "Mi padre tiene dolor fuerte en el pecho y sudoración fría, ayúdenos!",
        "Está consciente pero respira agitado, 68 años.",
        "Posible síndrome coronario; escalar prioridad máxima.",
        SupportActionKind::EscalatePriority, false, 38.0F
    },
    {
        "Téc. Javier Paz", "EMT", "Home Care", "Arrived",
        "Acceso bloqueado", "BLS-07", "Llamada",
        "Complejo Torres Sur B", "Código Verde",
        "Estamos en el complejo pero el llamador no indicó torre ni piso.",
        "El portero no nos deja pasar sin confirmación telefónica.",
        "Unidad en puerta sin acceso; contactar al solicitante.",
        SupportActionKind::ContactCustomer, false, 48.0F
    },
    {
        "Rosa Aguilar", "Caller", "Transfer", "Cancelled",
        "Traslado propio", "TR-02", "Baja",
        "Clínica del Valle", "No Urgente",
        "Disculpen, ya conseguimos auto particular y vamos camino a guardia.",
        "Pueden liberar la ambulancia para otro paciente.",
        "Solicitante cancela traslado; cerrar/dar de baja solicitud.",
        SupportActionKind::RejectOrFlag, false, 50.0F
    }
}};

constexpr std::array<ScenarioTemplate, 5> k911Scenarios = {{
    {
        "Vecino Anónimo", "Citizen", "Burglary", "Active Alert",
        "Intruso en patio", "GN-POL", "Patrulla",
        "Pasaje Los Pinos 230", "Prioridad Alta",
        "Escucho ruidos en el patio trasero, alguien saltó la reja hace un minuto!",
        "Estoy encerrado en el dormitorio, no veo si está armado.",
        "Intrusión en curso; despachar patrulla policial inmediata.",
        SupportActionKind::DispatchBackupUnit, false, 40.0F
    },
    {
        "Oficial Torres", "Patrol", "Signal", "Lost Fix",
        "Celda rural", "P-209", "GPS",
        "Ruta 8 Paraje El Tala", "Prioridad Media",
        "Llamada cortada de auxilio en Ruta 8, necesitamos triangular el pin GPS.",
        "La antena marcó dos ubicaciones distintas en el mapa.",
        "Señal imprecisa; fijar/triangular coordenadas GPS.",
        SupportActionKind::FixGpsPin, true, 45.0F
    },
    {
        "Vig. Héctor Luna", "Security", "Fire", "Spreading",
        "Humo denso", "GN-BOM", "Crítico",
        "Parque Industrial N4", "Código Rojo",
        "Sale humo negro y chispas del depósito de solventes, riesgo de explosión!",
        "Evacuamos a 12 operarios al portón oeste.",
        "Incendio industrial con químicos; escalar prioridad a Bomberos.",
        SupportActionKind::EscalatePriority, false, 38.0F
    },
    {
        "Desconocido", "Caller", "Non-Emerg", "Suspicious",
        "Posible broma", "GN-LOG", "Descartar",
        "Cabina Plaza Centro", "Baja",
        "Jaja hola, me pasás una pizza grande de pepperoni? era apuesta perdón!",
        "No hay ninguna emergencia acá, chau.",
        "Llamada de broma; marcar/rechazar incidente y liberar línea.",
        SupportActionKind::RejectOrFlag, false, 46.0F
    },
    {
        "Marta Quiroga", "Witness", "Hit & Run", "Follow-up",
        "Datos de patente", "GN-TRA", "Llamada",
        "Av. Libertad y Salta", "Prioridad Media",
        "Vi el auto gris que chocó al ciclista, tengo la patente anotada!",
        "Necesito que me llamen para pasar la declaración.",
        "Testigo clave con patente; contactar para tomar datos.",
        SupportActionKind::ContactCustomer, false, 48.0F
    }
}};

constexpr std::array<ScenarioTemplate, 5> kRideBoltScenarios = {{
    {
        "Diego Vargas", "Driver", "Vehicle Now Go", "Pickup Wait",
        "Pin en contramano", "DRV-881", "GPS",
        "Calle Sarmiento 510", "ARS 3.200 (Card)",
        "El pasajero puso el pin en la paralela y no puedo girar en contramano.",
        "Me aparece a 200 metros pero la app no actualiza el punto.",
        "Desajuste de punto de encuentro; corregir pin GPS.",
        SupportActionKind::FixGpsPin, true, 48.0F
    },
    {
        "Andrea Castro", "Passenger", "Vehicle Now Airport", "Fare Dispute",
        "Peaje duplicado", "PAX-402", "Tarifa",
        "Autopista Ezeiza", "ARS 18.500 (Card)",
        "Me cobraron dos veces el peaje en el resumen del viaje al aeropuerto.",
        "Tengo el comprobante digital en la app.",
        "Cobro duplicado de peaje; aplicar ajuste/reembolso.",
        SupportActionKind::AdjustOrRefund, false, 50.0F
    },
    {
        "Camila Sosa", "Passenger", "Vehicle Now Night", "SOS Alert",
        "Desvío de ruta", "SOS-99", "Crítico",
        "Zona Puerto Madero", "Alerta Seguridad",
        "El conductor tomó una salida oscura que no es la ruta y no me responde!",
        "Por favor verifiquen el viaje en tiempo real.",
        "Alerta de seguridad SOS; escalar prioridad inmediatamente.",
        SupportActionKind::EscalatePriority, false, 38.0F
    },
    {
        "Lucas Benítez", "Passenger", "Vehicle Now Comfort", "Lost Item",
        "Celular olvidado", "PAX-119", "Llamada",
        "Estación Retiro", "ARS 4.800 (Cash)",
        "Me bajé hace 5 minutos y dejé mi teléfono en el asiento trasero!",
        "Estoy llamando desde el teléfono de un amigo.",
        "Objeto perdido en vehículo; contactar al conductor/usuario.",
        SupportActionKind::ContactCustomer, false, 48.0F
    },
    {
        "Mateo Ríos", "Driver", "Vehicle Now XL", "Breakdown",
        "Motor recalentado", "DRV-305", "Reasignar",
        "Av. Santa Fe 2100", "ARS 6.100 (Card)",
        "Se encendió la luz de temperatura, necesito reasignar otro auto al pasajero.",
        "Ya estacioné con balizas en la esquina.",
        "Vehículo averiado; despachar unidad de reemplazo.",
        SupportActionKind::DispatchBackupUnit, false, 50.0F
    }
}};

} // namespace

CaseGenerator::CaseGenerator(const std::uint32_t seed)
    : rng_(seed) {}

SupportTicket CaseGenerator::CreateNextTicket(const ServiceVertical vertical, const int ticketId) {
    const auto* poolPtr = &kDeliveryScenarios;
    switch (vertical) {
        case ServiceVertical::DeliveryCare:    poolPtr = &kDeliveryScenarios; break;
        case ServiceVertical::AmbulanceEms:    poolPtr = &kAmbulanceScenarios; break;
        case ServiceVertical::Emergency911:    poolPtr = &k911Scenarios; break;
        case ServiceVertical::RideHailingBolt: poolPtr = &kRideBoltScenarios; break;
    }

    std::uniform_int_distribution<std::size_t> scenarioDist(0, poolPtr->size() - 1);
    std::uniform_int_distribution<int> coordDist(15, 85);
    const ScenarioTemplate& chosen = (*poolPtr)[scenarioDist(rng_)];

    SupportTicket ticket{};
    ticket.ticketId = ticketId;
    ticket.orderCode = "#" + std::to_string(6200 + ticketId * 17);
    ticket.callerName = std::string(chosen.callerName);
    ticket.callerRole = std::string(chosen.callerRole);
    ticket.verticalCategory = std::string(chosen.verticalCategory);
    ticket.unitIdentifier = std::to_string(2150000 + ticketId * 131);
    ticket.statusLabel = std::string(chosen.statusLabel);
    ticket.eventLabel = std::string(chosen.eventLabel);
    ticket.primaryTag = std::string(chosen.primaryTag);
    ticket.secondaryTag = std::string(chosen.secondaryTag);
    ticket.locationName = std::string(chosen.locationName);
    ticket.paymentOrSeverity = std::string(chosen.paymentOrSeverity);
    ticket.detailSummary = std::string(chosen.detailSummary);
    ticket.requiredAction = chosen.requiredAction;
    ticket.gpsDesynced = chosen.gpsDesynced;
    ticket.slaTotalSeconds = kTicketSlaDurationSeconds;
    ticket.slaRemainingSeconds = kTicketSlaDurationSeconds;
    ticket.avatarVariant = ticketId;

    ticket.unitGridX = coordDist(rng_);
    ticket.unitGridY = coordDist(rng_);
    ticket.targetGridX = coordDist(rng_);
    ticket.targetGridY = coordDist(rng_);

    const int minuteMark = 10 + (ticketId % 45);
    const std::string timeStr = std::string("4:") + (minuteMark < 10 ? "0" : "") + std::to_string(minuteMark) + " PM";

    ticket.messages.push_back(ChatMessage{
        MessageSender::Caller,
        ticket.callerName,
        std::string(chosen.initialMessage),
        timeStr
    });
    ticket.followUpHints.push_back(std::string(chosen.followUpMessage));
    ticket.activityLog.push_back("Ticket creado en cola (" + ticket.verticalCategory + ")");

    return ticket;
}

std::string CaseGenerator::BuildQuickReplyText(const QuickReplyKind replyKind,
                                               const SupportTicket& ticket) {
    switch (replyKind) {
        case QuickReplyKind::Greeting:
            return "Buen día, " + ticket.callerName + ". Es un gusto atenderte, ¿en qué te apoyo?";
        case QuickReplyKind::NeedInfo:
            return "Comprendo. ¿Me confirmas un detalle adicional de tu ubicación o caso?";
        case QuickReplyKind::HoldOn:
            return "Permíteme un momento para revisar tu caso en el sistema por favor.";
        case QuickReplyKind::VerifyLocation:
            return "Estoy verificando el pin GPS en " + ticket.locationName + " ahora mismo.";
        case QuickReplyKind::Empathy:
            return "Lamento el inconveniente, ya estamos priorizando tu solicitud.";
        case QuickReplyKind::Closing:
            return "Acción aplicada. ¿Confirmas si ya quedó resuelto para cerrar el ticket?";
    }
    return "Recibido, revisando caso.";
}

std::string_view CaseGenerator::GetActionButtonLabel(const SupportActionKind actionKind,
                                                     const ServiceVertical vertical) noexcept {
    switch (actionKind) {
        case SupportActionKind::FixGpsPin:
            return (vertical == ServiceVertical::Emergency911) ? "Triangular GPS" : "Corregir GPS";
        case SupportActionKind::DispatchBackupUnit:
            switch (vertical) {
                case ServiceVertical::DeliveryCare:    return "Reasignar Rider";
                case ServiceVertical::AmbulanceEms:    return "Enviar ALS";
                case ServiceVertical::Emergency911:    return "Enviar Patrulla";
                case ServiceVertical::RideHailingBolt: return "Reasignar Auto";
            }
            break;
        case SupportActionKind::ContactCustomer:
            return (vertical == ServiceVertical::RideHailingBolt) ? "Llamar Usuario" : "Contactar";
        case SupportActionKind::EscalatePriority:
            return "Escalar Crítico";
        case SupportActionKind::AdjustOrRefund:
            return (vertical == ServiceVertical::DeliveryCare) ? "Reembolsar" : "Ajustar Tarifa";
        case SupportActionKind::RejectOrFlag:
            return (vertical == ServiceVertical::DeliveryCare) ? "Rechazar Pedido" : "Descartar/Baja";
        case SupportActionKind::CloseTicket:
            return "Cerrar Ticket";
    }
    return "Acción";
}

} // namespace PixelDesk
