#include "CaseGenerator.hpp"

#include <array>
#include <span>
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

constexpr std::array<ScenarioTemplate, 14> kDeliveryScenarios = {{
    {
        "Edwin Barillas", "Rider", "Restaurants", "Ending - 1 order",
        "Rider cerca del usuario", "Android", "GPS",
        "San Jorge Lote 19", "GTQ 56.00 (Cash)",
        "Que onda! Fijate que el pedido es para San Jorge Lote 19, pero el mapa de la app me tira re lejos.",
        "Me manda como 3 cuadras para atras y el cliente ya esta esperando en el porton.",
        "Desajuste de pin GPS en entrega de La Taquería #6269.",
        SupportActionKind::FixGpsPin, true, 52.0F
    },
    {
        "Luis Ledesma", "Rider", "Market", "Waiting at door",
        "Sin respuesta", "iOS", "Llamada",
        "Av. Reforma 412", "GTQ 124.50 (Card)",
        "Hola, ya llegue al edificio pero el guardia no me deja pasar porque en la app no sale el depto.",
        "Toque el timbre 3 veces y el cliente no atiende.",
        "Rider retenido en garita; requiere contactar al cliente.",
        SupportActionKind::ContactCustomer, false, 48.0F
    },
    {
        "Wilme Rodas", "Rider", "Restaurants", "Incident",
        "Paquete dañado", "Android", "Reembolso",
        "Zona 10 Calle 4", "GTQ 89.00 (Card)",
        "Uy, agarre un pozo feo y se abrio la bolsa del caldo! El cliente esta re enojado y pide que le devuelvan.",
        "Lo demas de la comida esta bien, pero el caldo se volco todo.",
        "Incidente de pedido dañado en tránsito; aplica ajuste/reembolso.",
        SupportActionKind::AdjustOrRefund, false, 46.0F
    },
    {
        "Carlos Méndez", "Rider", "Pharmacy", "Delayed",
        "Local cerrado", "Android", "Cancelar",
        "Farmacia Central #12", "GTQ 210.00 (Cash)",
        "Llegue a la farmacia recien y ya bajaron la persiana hace como 10 minutos.",
        "Me dijo el de adentro que hoy ya no preparan nada.",
        "Comercio cerrado; requiere rechazar/cancelar el pedido.",
        SupportActionKind::RejectOrFlag, false, 45.0F
    },
    {
        "Sofía Gómez", "Rider", "Express", "Stopped",
        "Falla mecánica", "iOS", "Reasignar",
        "Blvd. Próceres Km 5", "GTQ 72.00 (Card)",
        "Se me pincho la rueda de atras de la moto! No puedo seguir, pasale el pedido a otro repartidor porfa.",
        "Estoy bien aca en la vereda pero la moto no camina.",
        "Falla mecánica de unidad; despachar rider de respaldo.",
        SupportActionKind::DispatchBackupUnit, false, 50.0F
    },
    {
        "Mateo Quiroga", "Rider", "Restaurants", "En Route",
        "Cambio dirección entrega", "Android", "GPS",
        "Calle Las Flores 845", "GTQ 95.00 (Card)",
        "Hola! El cliente me escribio recien que se equivoco de direccion y ahora esta en Calle Las Flores 845.",
        "Necesito que actualicen el punto de entrega para poder llevarle el pedido.",
        "Cambio de dirección de entrega solicitado; actualizar pin GPS.",
        SupportActionKind::FixGpsPin, true, 50.0F
    },
    {
        "Brenda Castillo", "Rider", "Market", "Pickup",
        "Cambio dirección local", "iOS", "GPS",
        "Galería Norte Local 4", "GTQ 140.00 (Card)",
        "Buenas! Vine al local en Av. Italia 320 pero se mudaron a la sucursal de Galeria Norte.",
        "Me pueden corregir el punto de retiro en el mapa asi no me marca desvio?",
        "Cambio de dirección del local/punto de retiro; corregir pin GPS.",
        SupportActionKind::FixGpsPin, true, 52.0F
    },
    {
        "Diego Morales", "Rider", "Restaurants", "Waiting at door",
        "Usuario no responde", "Android", "Llamada",
        "Residencial Los Pinos #22", "GTQ 68.00 (Cash)",
        "Estoy afuera de la casa hace 8 minutos, llame 4 veces y el usuario no contesta.",
        "La puerta esta cerrada y no hay nadie en recepcion, intentan contactarlo ustedes?",
        "No se puede contactar al usuario en entrega; realizar llamada de soporte.",
        SupportActionKind::ContactCustomer, false, 48.0F
    },
    {
        "Valeria Paredes", "Rider", "Restaurants", "Incident",
        "Productos incorrectos", "iOS", "Reembolso",
        "Av. Central 910", "GTQ 165.00 (Card)",
        "El cliente abrio la bolsa adelante mio y el local mando dos combos chicos en vez del familiar!",
        "Esta muy molesto y pide que le ajusten o reembolsen la diferencia.",
        "Error en productos entregados por el comercio; aplicar ajuste o reembolso.",
        SupportActionKind::AdjustOrRefund, false, 46.0F
    },
    {
        "Luciano Vega", "Rider", "Express", "Stopped",
        "Accidente delivery", "Android", "Reasignar",
        "Av. Colón y Sarmiento", "GTQ 110.00 (Card)",
        "Tuve un accidente recien en Av. Colon! Me choco un auto al doblar, por suerte solo raspones.",
        "La moto quedo tirada y el pedido no puede esperar, reasignenlo a otro repartidor urgente.",
        "Accidente del delivery en tránsito; reasignar pedido a unidad de respaldo.",
        SupportActionKind::DispatchBackupUnit, false, 42.0F
    },
    {
        "Camila Navarro", "Rider", "Restaurants", "Alert",
        "Zona peligrosa", "iOS", "Seguridad",
        "Pasaje Sur Sector 4", "GTQ 84.00 (Cash)",
        "Estoy entrando al pasaje del fondo y no hay luz, hay disturbios en la cuadra y es peligroso.",
        "Por seguridad no puedo avanzar hasta esa puerta, necesito cancelar o marcar la zona.",
        "Zona de entrega peligrosa reportada por el rider; cancelar por seguridad.",
        SupportActionKind::RejectOrFlag, false, 44.0F
    },
    {
        "Tomás Herrera", "Rider", "Restaurants", "Delayed",
        "Local no prepara", "Android", "Cancelar",
        "Burger Town Centro", "GTQ 132.00 (Card)",
        "Llevo 25 minutos esperando y el local me dice que no tiene stock y no va a preparar el pedido.",
        "Tampoco quieren cancelarlo desde su tablet, denle de baja porfa.",
        "Local no prepara el pedido por falta de stock; rechazar/cancelar orden.",
        SupportActionKind::RejectOrFlag, false, 45.0F
    },
    {
        "Nicolás Ibáñez", "Rider", "Express", "Emergency",
        "Robo al delivery", "Android", "Seguridad",
        "Semáforo Av. Sur Km 3", "GTQ 190.00 (Card)",
        "Me acaban de robar la mochila con el pedido y el celular de repuesto en el semaforo de Av. Sur!",
        "Estoy bien fisicamente pero se llevaron toda la comida, necesito reportar el robo y cancelar.",
        "Robo al delivery en ruta; reportar incidente y cancelar/marcar orden.",
        SupportActionKind::RejectOrFlag, false, 40.0F
    },
    {
        "Florencia Díaz", "Rider", "Market", "At Door",
        "Cliente rechaza pedido", "iOS", "Cancelar",
        "Torre Mirador Piso 6", "GTQ 98.00 (Cash)",
        "Llegue con el pedido completo y el usuario dijo que ya compro por otro lado y no lo quiere recibir.",
        "Me devolvio la bolsa en la puerta y no quiere pagar, que hago con la orden?",
        "Usuario no quiere recibir el pedido; rechazar/cancelar entrega.",
        SupportActionKind::RejectOrFlag, false, 46.0F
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

constexpr std::array<ScenarioTemplate, 14> kDeliveryScenariosEn = {{
    {
        "Edwin Barillas", "Rider", "Restaurants", "Ending - 1 order",
        "Rider near customer", "Android", "GPS",
        "San Jorge Lot 19", "USD 12.00 (Cash)",
        "Hey! The order is for San Jorge Lot 19, but the map on the app is sending me way off.",
        "It puts the pin 3 blocks back while the customer is waiting at the gate.",
        "GPS pin mismatch on La Taqueria #6269 delivery.",
        SupportActionKind::FixGpsPin, true, 52.0F
    },
    {
        "Luis Ledesma", "Rider", "Market", "Waiting at door",
        "No answer", "iOS", "Call",
        "Reforma Ave 412", "USD 24.50 (Card)",
        "Hi, I'm at the building gate but the guard won't let me up without the apt number.",
        "I rang the bell 3 times and the customer isn't picking up.",
        "Rider held at gate; requires contacting the customer.",
        SupportActionKind::ContactCustomer, false, 48.0F
    },
    {
        "Wilme Rodas", "Rider", "Restaurants", "Incident",
        "Damaged package", "Android", "Refund",
        "Zone 10 Street 4", "USD 18.00 (Card)",
        "Man, I hit a big pothole and the soup bag ripped open! The customer wants their money back.",
        "The rest of the food is okay but the soup spilled everywhere.",
        "Damaged order in transit; apply adjustment/refund.",
        SupportActionKind::AdjustOrRefund, false, 46.0F
    },
    {
        "Carlos Mendez", "Rider", "Pharmacy", "Delayed",
        "Store closed", "Android", "Cancel",
        "Central Pharmacy #12", "USD 42.00 (Cash)",
        "Just got to the pharmacy and they already pulled the shutters down 10 mins ago.",
        "The guy inside told me they can't fill any orders today.",
        "Merchant closed; requires rejecting/cancelling the order.",
        SupportActionKind::RejectOrFlag, false, 45.0F
    },
    {
        "Sofia Gomez", "Rider", "Express", "Stopped",
        "Mechanical issue", "iOS", "Reassign",
        "Proceres Blvd Km 5", "USD 14.00 (Card)",
        "My bike's back tire just went flat! Can you pass this order to another rider please?",
        "I'm safe on the sidewalk but the bike won't move.",
        "Unit mechanical failure; dispatch backup rider.",
        SupportActionKind::DispatchBackupUnit, false, 50.0F
    },
    {
        "Mateo Quiroga", "Rider", "Restaurants", "En Route",
        "Delivery address change", "Android", "GPS",
        "845 Las Flores St", "USD 19.00 (Card)",
        "Hi! The customer just messaged that they put the wrong address and are now at 845 Las Flores St.",
        "I need the drop-off pin updated so I can deliver the order.",
        "Delivery address change requested by customer; update GPS pin.",
        SupportActionKind::FixGpsPin, true, 50.0F
    },
    {
        "Brenda Castillo", "Rider", "Market", "Pickup",
        "Pickup address change", "iOS", "GPS",
        "Galeria Norte Suite 4", "USD 28.00 (Card)",
        "Hey! I went to the pickup spot at 320 Italia Ave but the store moved to Galeria Norte branch.",
        "Can you update the pickup pin on the map so it doesn't flag a detour?",
        "Merchant/pickup address changed; update pickup GPS pin.",
        SupportActionKind::FixGpsPin, true, 52.0F
    },
    {
        "Diego Morales", "Rider", "Restaurants", "Waiting at door",
        "User unreachable", "Android", "Call",
        "Los Pinos Res. #22", "USD 14.00 (Cash)",
        "I've been outside the house for 8 minutes, called 4 times and the user isn't answering.",
        "The gate is locked and nobody is at reception, can you try reaching them?",
        "Unable to contact customer at drop-off; place support call.",
        SupportActionKind::ContactCustomer, false, 48.0F
    },
    {
        "Valeria Paredes", "Rider", "Restaurants", "Incident",
        "Wrong items delivered", "iOS", "Refund",
        "910 Central Ave", "USD 33.00 (Card)",
        "The customer opened the bag in front of me and the store packed two small combos instead of the family meal!",
        "They're upset and asking for an adjustment or refund for the difference.",
        "Wrong items packed/delivered by merchant; apply adjustment or refund.",
        SupportActionKind::AdjustOrRefund, false, 46.0F
    },
    {
        "Luciano Vega", "Rider", "Express", "Stopped",
        "Rider accident", "Android", "Reassign",
        "Colon Ave & Sarmiento", "USD 22.00 (Card)",
        "I just had an accident at Colon Ave! A car clipped me turning, luckily just scrapes.",
        "My bike is down and the order can't wait, please reassign it to another rider.",
        "Delivery rider accident in transit; dispatch backup unit.",
        SupportActionKind::DispatchBackupUnit, false, 42.0F
    },
    {
        "Camila Navarro", "Rider", "Restaurants", "Alert",
        "Unsafe delivery zone", "iOS", "Safety",
        "South Alley Sector 4", "USD 17.00 (Cash)",
        "I'm approaching the back alley and there are no streetlights, there's a disturbance on the block.",
        "For my safety I can't go up to that door, I need to cancel or flag this zone.",
        "Dangerous delivery zone reported by rider; cancel for safety.",
        SupportActionKind::RejectOrFlag, false, 44.0F
    },
    {
        "Tomas Herrera", "Rider", "Restaurants", "Delayed",
        "Store not preparing", "Android", "Cancel",
        "Burger Town Downtown", "USD 26.50 (Card)",
        "I've been waiting 25 minutes at Burger Town and they just told me they ran out of stock and won't make it.",
        "They refuse to cancel from their tablet, please cancel the order.",
        "Store is not preparing the order due to missing stock; reject/cancel.",
        SupportActionKind::RejectOrFlag, false, 45.0F
    },
    {
        "Nicolas Ibanez", "Rider", "Express", "Emergency",
        "Rider robbery", "Android", "Safety",
        "South Ave Light Km 3", "USD 38.00 (Card)",
        "I just got robbed of my delivery bag and spare phone at the South Ave traffic light!",
        "I'm physically okay but they took all the food, I need to report the theft and cancel.",
        "Robbery against delivery rider; log safety incident and cancel order.",
        SupportActionKind::RejectOrFlag, false, 40.0F
    },
    {
        "Florencia Diaz", "Rider", "Market", "At Door",
        "User refuses order", "iOS", "Cancel",
        "Mirador Tower Floor 6", "USD 19.50 (Cash)",
        "I arrived with the full order and the user came out saying they already ordered elsewhere and refuse it.",
        "They handed the bag back at the door and won't pay, what should I do with the order?",
        "Customer refuses to receive the order; reject/cancel delivery.",
        SupportActionKind::RejectOrFlag, false, 46.0F
    }
}};

constexpr std::array<ScenarioTemplate, 5> kAmbulanceScenariosEn = {{
    {
        "Dr. Elena Ruiz", "Paramedic", "Trauma", "En Route - ALS 04",
        "Road blocked", "ALS-04", "GPS",
        "Colon Ave & 9 de Julio", "Code Yellow",
        "Full road closure on Colon Ave, we need a GPS detour toward Central Hospital!",
        "We have a stable patient with a fracture, looking for the fastest route.",
        "Ambulance ALS-04 blocked; recalculate GPS route to hospital.",
        SupportActionKind::FixGpsPin, true, 44.0F
    },
    {
        "Tech. Marcos Silva", "EMT", "Road Crash", "On Scene",
        "Multiple injured", "BLS-11", "Backup",
        "North Highway Km 14", "Code Red",
        "Multi-car crash with 3 injured, we need a second ALS ambulance urgently.",
        "One occupant is trapped, fire dept has arrived.",
        "Multi-casualty scene; dispatch ALS backup unit.",
        SupportActionKind::DispatchBackupUnit, false, 40.0F
    },
    {
        "Lucia Pereyra", "Caller", "Cardiac", "Triage Pending",
        "Chest pain", "GN-MED", "Critical",
        "Mitre St 840", "Code Red",
        "My father has severe chest pain and cold sweats, please help us!",
        "He is conscious but breathing heavily, 68 years old.",
        "Possible coronary syndrome; escalate to top priority.",
        SupportActionKind::EscalatePriority, false, 38.0F
    },
    {
        "Tech. Javier Paz", "EMT", "Home Care", "Arrived",
        "Access blocked", "BLS-07", "Call",
        "South Towers B", "Code Green",
        "We are at the complex but the caller didn't list tower or floor.",
        "Security won't let us in without phone confirmation.",
        "Unit at gate without access; contact caller.",
        SupportActionKind::ContactCustomer, false, 48.0F
    },
    {
        "Rosa Aguilar", "Caller", "Transfer", "Cancelled",
        "Own transport", "TR-02", "Cancel",
        "Valle Clinic", "Non-Urgent",
        "Sorry, we got a private car and are already heading to the ER.",
        "You can release the ambulance for another patient.",
        "Caller cancels transfer; close/cancel request.",
        SupportActionKind::RejectOrFlag, false, 50.0F
    }
}};

constexpr std::array<ScenarioTemplate, 5> k911ScenariosEn = {{
    {
        "Anonymous Neighbor", "Citizen", "Burglary", "Active Alert",
        "Intruder in yard", "GN-POL", "Patrol",
        "Los Pinos Ln 230", "High Priority",
        "I hear noises in the backyard, someone jumped the fence a minute ago!",
        "I'm locked in the bedroom, can't see if they are armed.",
        "Active intrusion; dispatch immediate police patrol.",
        SupportActionKind::DispatchBackupUnit, false, 40.0F
    },
    {
        "Officer Torres", "Patrol", "Signal", "Lost Fix",
        "Rural cell", "P-209", "GPS",
        "Route 8 El Tala", "Med Priority",
        "Dropped distress call on Route 8, we need to triangulate the GPS pin.",
        "The tower marked two different locations on the map.",
        "Imprecise signal; fix/triangulate GPS coordinates.",
        SupportActionKind::FixGpsPin, true, 45.0F
    },
    {
        "Sec. Hector Luna", "Security", "Fire", "Spreading",
        "Dense smoke", "GN-BOM", "Critical",
        "Industrial Park N4", "Code Red",
        "Black smoke and sparks coming from the solvent warehouse, explosion risk!",
        "We evacuated 12 workers to the west gate.",
        "Industrial chemical fire; escalate priority to Fire Dept.",
        SupportActionKind::EscalatePriority, false, 38.0F
    },
    {
        "Unknown", "Caller", "Non-Emerg", "Suspicious",
        "Possible prank", "GN-LOG", "Dismiss",
        "Downtown Payphone", "Low",
        "Haha hey, can I get a large pepperoni pizza? It was a dare sorry!",
        "There is no emergency here, bye.",
        "Prank call; flag/dismiss incident and free the line.",
        SupportActionKind::RejectOrFlag, false, 46.0F
    },
    {
        "Marta Quiroga", "Witness", "Hit & Run", "Follow-up",
        "Plate number", "GN-TRA", "Call",
        "Libertad Ave & Salta", "Med Priority",
        "I saw the gray car that hit the cyclist, I wrote down the license plate!",
        "Please call me to take my witness statement.",
        "Key witness with plate info; contact for statement.",
        SupportActionKind::ContactCustomer, false, 48.0F
    }
}};

constexpr std::array<ScenarioTemplate, 5> kRideBoltScenariosEn = {{
    {
        "Diego Vargas", "Driver", "Vehicle Now Go", "Pickup Wait",
        "Pin on one-way", "DRV-881", "GPS",
        "Sarmiento St 510", "USD 6.50 (Card)",
        "The passenger dropped the pin on the parallel street and I can't turn against traffic.",
        "It shows 200m away but the app won't update the pickup point.",
        "Pickup point mismatch; fix GPS pin.",
        SupportActionKind::FixGpsPin, true, 48.0F
    },
    {
        "Andrea Castro", "Passenger", "Vehicle Now Airport", "Fare Dispute",
        "Duplicate toll", "PAX-402", "Fare",
        "Airport Highway", "USD 28.00 (Card)",
        "I was charged twice for the toll on my airport trip receipt.",
        "I have the digital receipt in the app.",
        "Duplicate toll charge; apply adjustment/refund.",
        SupportActionKind::AdjustOrRefund, false, 50.0F
    },
    {
        "Camila Sosa", "Passenger", "Vehicle Now Night", "SOS Alert",
        "Route deviation", "SOS-99", "Critical",
        "Puerto Madero Zone", "Safety Alert",
        "The driver took a dark exit off the route and isn't answering me!",
        "Please verify the trip in real time.",
        "SOS safety alert; escalate priority immediately.",
        SupportActionKind::EscalatePriority, false, 38.0F
    },
    {
        "Lucas Benitez", "Passenger", "Vehicle Now Comfort", "Lost Item",
        "Left phone", "PAX-119", "Call",
        "Retiro Station", "USD 8.40 (Cash)",
        "I got out 5 minutes ago and left my phone on the back seat!",
        "I'm calling from a friend's phone.",
        "Lost item in vehicle; contact driver/passenger.",
        SupportActionKind::ContactCustomer, false, 48.0F
    },
    {
        "Mateo Rios", "Driver", "Vehicle Now XL", "Breakdown",
        "Overheated engine", "DRV-305", "Reassign",
        "Santa Fe Ave 2100", "USD 11.20 (Card)",
        "The temperature warning light came on, I need to reassign another car to the rider.",
        "I'm parked safely on the corner with hazard lights.",
        "Vehicle breakdown; dispatch replacement unit.",
        SupportActionKind::DispatchBackupUnit, false, 50.0F
    }
}};

} // namespace

CaseGenerator::CaseGenerator(const std::uint32_t seed)
    : rng_(seed) {}

SupportTicket CaseGenerator::CreateNextTicket(const ServiceVertical vertical, const int ticketId,
                                          const GameLanguage language) {
    const bool useEnglish = (language == GameLanguage::English);
    std::span<const ScenarioTemplate> scenarioPool = useEnglish
        ? std::span<const ScenarioTemplate>(kDeliveryScenariosEn)
        : std::span<const ScenarioTemplate>(kDeliveryScenarios);
    switch (vertical) {
        case ServiceVertical::DeliveryCare:
            scenarioPool = useEnglish
                ? std::span<const ScenarioTemplate>(kDeliveryScenariosEn)
                : std::span<const ScenarioTemplate>(kDeliveryScenarios);
            break;
        case ServiceVertical::AmbulanceEms:
            scenarioPool = useEnglish
                ? std::span<const ScenarioTemplate>(kAmbulanceScenariosEn)
                : std::span<const ScenarioTemplate>(kAmbulanceScenarios);
            break;
        case ServiceVertical::Emergency911:
            scenarioPool = useEnglish
                ? std::span<const ScenarioTemplate>(k911ScenariosEn)
                : std::span<const ScenarioTemplate>(k911Scenarios);
            break;
        case ServiceVertical::RideHailingBolt:
            scenarioPool = useEnglish
                ? std::span<const ScenarioTemplate>(kRideBoltScenariosEn)
                : std::span<const ScenarioTemplate>(kRideBoltScenarios);
            break;
    }

    std::uniform_int_distribution<std::size_t> scenarioDist(0, scenarioPool.size() - 1);
    std::uniform_int_distribution<int> coordDist(15, 85);
    std::uniform_int_distribution<int> conditionDist(0, 9);
    std::uniform_int_distribution<int> moodRollDist(0, 99);
    std::uniform_int_distribution<int> seriousWeightDist(0, 99);
    std::uniform_int_distribution<int> spamKindDist(0, 3);
    const ScenarioTemplate& chosen = scenarioPool[scenarioDist(rng_)];

    SupportTicket ticket{};
    ticket.ticketId = ticketId;
    ticket.condition = static_cast<ContactCondition>(conditionDist(rng_));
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

    std::string initialMessage = std::string(chosen.initialMessage);
    std::string followUpMessage = std::string(chosen.followUpMessage);

    // EN: Roll 85% serious mood (weighted by ContactCondition) vs 15% spam/non-serious contact
    // ES: Sortear 85% de chats serios (ponderados por ContactCondition) contra 15% de contactos spam
    const int moodRoll = moodRollDist(rng_);
    if (moodRoll < 85) {
        static constexpr std::array<CustomerMood, 6> kSeriousMoods = {
            CustomerMood::Worried,
            CustomerMood::Hurried,
            CustomerMood::Nervous,
            CustomerMood::Upset,
            CustomerMood::Scared,
            CustomerMood::Aggressive
        };
        // EN: Per-condition probability weights (sum = 100) over {Worried, Hurried, Nervous, Upset, Scared, Aggressive}
        // ES: Pesos de probabilidad por condición (suma = 100) sobre {Preocupado, Apurado, Nervioso, Alterado, Asustado, Agresivo}
        static constexpr std::array<std::array<int, 6>, 10> kConditionMoodWeights = {{
            {30, 15, 25,  5, 23,  2}, // Docile
            { 5, 10,  5, 30,  5, 45}, // Violent
            {35, 25, 10, 15, 10,  5}, // Intelligent
            {20, 20, 30, 15, 10,  5}, // Foolish
            {40, 20, 20,  5, 13,  2}, // Grateful
            {10, 15, 10, 35,  5, 25}, // Ungrateful
            {15, 25, 30, 15, 10,  5}, // Liar
            {35, 20, 15, 10, 15,  5}, // Honest
            { 5, 15,  5, 35,  5, 35}, // Pejorative
            {40, 25, 20,  5,  8,  2}  // Polite
        }};
        const auto& moodWeights = kConditionMoodWeights[static_cast<std::size_t>(ticket.condition)];
        const int weightedRoll = seriousWeightDist(rng_);
        int cumulativeWeight = 0;
        CustomerMood selectedMood = CustomerMood::Worried;
        for (std::size_t moodIdx = 0; moodIdx < kSeriousMoods.size(); ++moodIdx) {
            cumulativeWeight += moodWeights[moodIdx];
            if (weightedRoll < cumulativeWeight) {
                selectedMood = kSeriousMoods[moodIdx];
                break;
            }
        }
        ticket.mood = selectedMood;
        ticket.spamSubKind = 0;
    } else {
        ticket.mood = CustomerMood::Spam;
        ticket.spamSubKind = static_cast<std::uint8_t>(spamKindDist(rng_));
        ticket.requiredAction = SupportActionKind::RejectOrFlag;
        ticket.gpsDesynced = false;
        ticket.primaryTag = "SPAM";
        ticket.secondaryTag = useEnglish ? "NOISE" : "RUIDO";
        ticket.statusLabel = useEnglish ? "UNVERIFIED" : "SIN CASO";
        ticket.eventLabel = useEnglish ? "SPAM / NOISE" : "SPAM / RUIDO";

        switch (ticket.spamSubKind) {
            case 0:
                initialMessage = useEnglish
                    ? "Hey does anyone know if it's raining downtown today? haha"
                    : "Oigan alguien sabe si hoy llueve por el centro? jaja";
                followUpMessage = useEnglish
                    ? "Anyway, just saw a huge dog outside lol."
                    : "En fin, acabo de ver un perro gigante afuera jaja.";
                ticket.detailSummary = useEnglish
                    ? "Off-topic random chat without an active incident."
                    : "Comentario random fuera de tema sin incidente activo.";
                break;
            case 1:
                initialMessage = "...";
                followUpMessage = "...";
                ticket.detailSummary = useEnglish
                    ? "Contact opened ticket and gives no answer."
                    : "El contacto abrio el ticket pero no responde nada.";
                break;
            case 2:
                initialMessage = useEnglish
                    ? "Thank you so much for everything, great service!"
                    : "Muchas gracias por todo, excelente servicio!";
                followUpMessage = useEnglish
                    ? "Nothing else, just wanted to say thanks!"
                    : "Nada mas, solo queria agradecer sin mas!";
                ticket.detailSummary = useEnglish
                    ? "Contact only sends thanks with no request."
                    : "El contacto solo agradece sin ninguna solicitud.";
                break;
            default:
                initialMessage = useEnglish
                    ? "You know what? I don't need help anymore, forget it."
                    : "Sabes que? Ya no necesito ayuda, olvidenlo.";
                followUpMessage = useEnglish
                    ? "Don't bother, I'm leaving the chat."
                    : "Ya no se molesten, ya me voy.";
                ticket.detailSummary = useEnglish
                    ? "Contact states they no longer want support."
                    : "El contacto dice que ya no quiere ayuda.";
                break;
        }
    }

    ticket.messages.push_back(ChatMessage{
        MessageSender::Caller,
        ticket.callerName,
        initialMessage,
        timeStr
    });
    ticket.followUpHints.push_back(followUpMessage);
    ticket.activityLog.push_back(
        std::string(PickLangText(language, "Ticket creado en cola (", "Ticket created in queue (")) +
        ticket.verticalCategory + ")");

    return ticket;
}

std::string CaseGenerator::BuildQuickReplyText(const QuickReplyKind replyKind,
                                               const SupportTicket& ticket,
                                               const GameLanguage language) {
    if (language == GameLanguage::English) {
        switch (replyKind) {
            case QuickReplyKind::Greeting:
                return "Hello " + ticket.callerName + ". Happy to help you today, what do you need?";
            case QuickReplyKind::NeedInfo:
                return "Understood. Could you confirm one more detail about your location or case?";
            case QuickReplyKind::HoldOn:
                return "Please give me a moment to review your case in the system.";
            case QuickReplyKind::VerifyLocation:
                return "I am checking the GPS pin at " + ticket.locationName + " right now.";
            case QuickReplyKind::Empathy:
                return "Sorry for the inconvenience, we are prioritizing your request now.";
            case QuickReplyKind::Closing:
                return "Action applied. Can you confirm if everything is resolved to close the ticket?";
        }
        return "Received, reviewing case.";
    }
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
                                                     const ServiceVertical vertical,
                                                     const GameLanguage language) noexcept {
    if (language == GameLanguage::English) {
        switch (actionKind) {
            case SupportActionKind::FixGpsPin:
                return (vertical == ServiceVertical::Emergency911) ? "Triangulate GPS" : "Fix GPS Pin";
            case SupportActionKind::DispatchBackupUnit:
                switch (vertical) {
                    case ServiceVertical::DeliveryCare:    return "Reassign Rider";
                    case ServiceVertical::AmbulanceEms:    return "Dispatch ALS";
                    case ServiceVertical::Emergency911:    return "Send Patrol";
                    case ServiceVertical::RideHailingBolt: return "Reassign Car";
                }
                break;
            case SupportActionKind::ContactCustomer:
                return (vertical == ServiceVertical::RideHailingBolt) ? "Call User" : "Contact";
            case SupportActionKind::EscalatePriority:
                return "Escalate Crit";
            case SupportActionKind::AdjustOrRefund:
                return (vertical == ServiceVertical::DeliveryCare) ? "Refund" : "Adjust Fare";
            case SupportActionKind::RejectOrFlag:
                return (vertical == ServiceVertical::DeliveryCare) ? "Reject Order" : "Dismiss/Flag";
            case SupportActionKind::CloseTicket:
                return "Close Ticket";
        }
        return "Action";
    }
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
