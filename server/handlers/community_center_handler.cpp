#include "server/handlers/community_center_handler.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "common/game/item_names.h"
#include "common/messages/mine_events.h"
#include "common/messages/player_events.h"
#include "common/messages/world_events.h"

#include "server/handlers/market.h"
#include "server/server_error.h"

namespace {

// Distancia máxima (en baldosas, también en diagonal) al edificio para usarlo:
// la misma que para hablar con un comerciante.
constexpr int ALCANCE = 1;
const char* const NOMBRE = "Centro comunitario";

TargetedEvent answer(PlayerId id, std::string texto) {
    return to_player(id, ChatMessageEvent{ChatKind::MERCHANT, NOMBRE, std::move(texto)});
}

TargetedEvent notice(PlayerId id, std::string texto) {
    return to_player(id, ChatMessageEvent{ChatKind::SYSTEM, "", std::move(texto)});
}

// El set del centro comunitario que pide ese objeto, o nullopt si ninguno.
std::optional<CommunitySetType> set_of(ItemType objeto) {
    switch (objeto) {
        case ItemType::STRAWBERRY:
        case ItemType::GREEN_ONION:
        case ItemType::POTATO:
        case ItemType::PUMPKIN:
            return CommunitySetType::CROPS;
        case ItemType::COAL:
        case ItemType::LAPIS_LAZULI:
        case ItemType::SILVER:
        case ItemType::GOLD:
            return CommunitySetType::MINERALS;
        case ItemType::MILK:
        case ItemType::EGG:
            return CommunitySetType::ANIMAL_PRODUCTS;
        default:
            return std::nullopt;
    }
}

std::string set_name(CommunitySetType set) {
    switch (set) {
        case CommunitySetType::CROPS:
            return "cultivos";
        case CommunitySetType::MINERALS:
            return "metales";
        case CommunitySetType::ANIMAL_PRODUCTS:
            return "productos animales";
        case CommunitySetType::COMBAT:
            return "pelea";
        case CommunitySetType::MONEY:
            return "dinero";
    }
    return "";
}

// Los objetos que pide cada set (los mismos que reconoce set_of).
std::vector<ItemType> items_of(CommunitySetType set) {
    switch (set) {
        case CommunitySetType::CROPS:
            return {ItemType::STRAWBERRY, ItemType::GREEN_ONION, ItemType::POTATO,
                    ItemType::PUMPKIN};
        case CommunitySetType::MINERALS:
            return {ItemType::COAL, ItemType::LAPIS_LAZULI, ItemType::SILVER, ItemType::GOLD};
        case CommunitySetType::ANIMAL_PRODUCTS:
            return {ItemType::MILK, ItemType::EGG};
        case CommunitySetType::COMBAT:
        case CommunitySetType::MONEY:
            break;
    }
    return {};
}

// "1.500": con separador de miles, como el oro del HUD.
std::string format_gold(int oro) {
    std::string digitos = std::to_string(oro);
    for (int i = static_cast<int>(digitos.size()) - 3; i > 0; i -= 3) {
        digitos.insert(static_cast<size_t>(i), ".");
    }
    return digitos;
}

// Une partes de una frase: "a, b" con `entre`.
std::string join(const std::vector<std::string>& partes, const std::string& entre) {
    std::string texto;
    for (const std::string& parte: partes) {
        texto += (texto.empty() ? "" : entre) + parte;
    }
    return texto;
}

// Lo que falta del set de pelea ("vencer 2 vampiros de la misma pareja y
// sobrevivir a una calavera sin daño"), o vacío si nada.
std::string missing_combat(const CombatStatus& pelea) {
    std::vector<std::string> vencer;
    if (!pelea.skeletons) {
        vencer.emplace_back("3 esqueletos de salas consecutivas");
    }
    if (!pelea.vampires) {
        vencer.emplace_back("2 vampiros de la misma pareja");
    }
    if (!pelea.orcs) {
        vencer.emplace_back("4 orcos del mismo grupo");
    }
    std::vector<std::string> partes;
    if (!vencer.empty()) {
        partes.push_back("vencer " + join(vencer, ", "));
    }
    if (!pelea.skull) {
        partes.emplace_back("sobrevivir a una calavera sin daño");
    }
    return join(partes, " y ");
}

// Los sets, en el orden en que se entregan los premios.
const CommunitySetType SETS[] = {CommunitySetType::CROPS, CommunitySetType::MINERALS,
                                 CommunitySetType::ANIMAL_PRODUCTS, CommunitySetType::COMBAT,
                                 CommunitySetType::MONEY};

// Qué se recibió con el premio de cada set (enunciado).
std::string reward_text(CommunitySetType set) {
    switch (set) {
        case CommunitySetType::CROPS:
            return "5 semillas de cada cultivo";
        case CommunitySetType::MINERALS:
            return "500 de oro";
        case CommunitySetType::ANIMAL_PRODUCTS:
            return "una vaca y dos gallinas para la granja (o su precio, si ya no entran)";
        case CommunitySetType::COMBAT:
            return "un 25% más de vida y energía máximas";
        case CommunitySetType::MONEY:
            return "mañana el mercado te vende a mitad de precio y te compra al doble";
    }
    return "";
}

}  // namespace

CommunityCenterHandler::CommunityCenterHandler(Game& game): game(game) {}

bool CommunityCenterHandler::is_near(PlayerId id) const {
    const Zone& zona = game.get_player_zone(id);
    if (zona.get_kind() != ZoneKind::TOWN) {
        return false;
    }
    const std::optional<MapObject> edificio = zona.find_object(ObjectType::COMMUNITY_CENTER);
    if (!edificio) {
        return false;
    }
    // El edificio ocupa varias baldosas: alcanza con estar al lado de una.
    const Position yo = game.get_player_position(id);
    const ObjectSize medida = object_size(ObjectType::COMMUNITY_CENTER);
    return yo.x >= edificio->x - ALCANCE && yo.x < edificio->x + medida.width + ALCANCE &&
           yo.y >= edificio->y - ALCANCE && yo.y < edificio->y + medida.height + ALCANCE;
}

std::optional<std::vector<TargetedEvent>> CommunityCenterHandler::greet(PlayerId id,
                                                                        Position baldosa) {
    const Zone& zona = game.get_player_zone(id);
    const std::optional<MapObject> objeto = zona.object_at(baldosa.x, baldosa.y);
    if (!objeto || objeto->type != ObjectType::COMMUNITY_CENTER) {
        return std::nullopt;
    }
    if (!game.can_act(id) || !is_near(id)) {
        return std::vector<TargetedEvent>{};
    }
    visitantes.insert(id);
    std::vector<TargetedEvent> eventos{
            answer(id, "¡Bienvenido al centro comunitario! Para donar: /donar <producto> "
                       "<cantidad> (cultivos increíbles o perfectos, minerales, leche y huevos), "
                       "o /donar oro <cantidad>.")};
    // Qué falta de cada set.
    const std::vector<TargetedEvent> estado = status(id);
    eventos.insert(eventos.end(), estado.begin(), estado.end());
    // Los premios que no se pudieron entregar antes (por ejemplo, inventario lleno).
    const std::vector<TargetedEvent> pendientes = grant_pending(id);
    eventos.insert(eventos.end(), pendientes.begin(), pendientes.end());
    return eventos;
}

std::vector<TargetedEvent> CommunityCenterHandler::donate(PlayerId id, const std::string& args) {
    if (visitantes.count(id) == 0) {
        return {notice(id, "Para donar, primero tocá el centro comunitario: hacé clic sobre él.")};
    }
    if (!is_near(id)) {
        visitantes.erase(id);
        return {notice(id, "Te alejaste del centro comunitario: volvé a tocarlo para donar.")};
    }
    if (!game.can_act(id)) {
        return {};
    }
    std::istringstream entrada(args);
    std::string nombre;
    int cantidad = 0;
    if (!(entrada >> nombre >> cantidad) || cantidad <= 0) {
        return {answer(id, "No te entendí. Probá con /donar <producto> <cantidad> o /donar oro "
                           "<cantidad>.")};
    }
    if (nombre == "oro") {
        return donate_gold(id, cantidad);
    }
    const std::optional<ItemType> producto = Market::product_named(nombre);
    if (!producto) {
        return {answer(id, "No conozco ningún producto llamado " + nombre + ".")};
    }
    return donate_items(id, *producto, nombre, cantidad);
}

std::vector<TargetedEvent> CommunityCenterHandler::donate_gold(PlayerId id, int cantidad) {
    CommunityCenter& centro = game.get_community_center();
    const int falta = centro.get_remaining_gold();
    if (falta == 0) {
        return {answer(id, "El set de dinero ya está completo. ¡Gracias!")};
    }
    const int dona = std::min(cantidad, falta);
    try {
        centro.donate_gold_from(game.get_player(id), dona, game.get_time().day);
    } catch (const InsufficientGoldError&) {
        return {answer(id, "No tenés " + std::to_string(dona) + " de oro.")};
    }
    std::vector<TargetedEvent> eventos{to_player(id, game.get_status(id))};
    if (centro.is_set_complete(CommunitySetType::MONEY)) {
        eventos.push_back(answer(id, "¡Gracias! Con tus " + std::to_string(dona) +
                                             " de oro se completó el set de dinero."));
        const std::vector<TargetedEvent> aviso = announce_new_completions();
        eventos.insert(eventos.end(), aviso.begin(), aviso.end());
    } else {
        eventos.push_back(answer(id, "¡Gracias! Donaste " + std::to_string(dona) +
                                             " de oro. Faltan " +
                                             std::to_string(centro.get_remaining_gold()) + "."));
    }
    return eventos;
}

std::vector<TargetedEvent> CommunityCenterHandler::donate_items(PlayerId id, ItemType producto,
                                                                const std::string& nombre,
                                                                int cantidad) {
    const std::optional<CommunitySetType> set = set_of(producto);
    if (!set) {
        return {answer(id, "El centro comunitario no pide " + nombre + ".")};
    }
    CommunityCenter& centro = game.get_community_center();
    const int falta = centro.get_remaining_quantity(*set, producto);
    if (falta == 0) {
        return {answer(id,
                       "Ya no hace falta " + nombre + " para el set de " + set_name(*set) + ".")};
    }
    // Se dona de los casilleros que tengan ese producto, hasta lo que falta.
    const int objetivo = std::min(cantidad, falta);
    int donado = 0;
    bool calidad_baja = false;
    Player& jugador = game.get_player(id);
    const Inventory inventario = game.get_inventory(id);
    for (size_t slot = 0; slot < inventario.size() && donado < objetivo; ++slot) {
        if (inventario[slot].item != producto) {
            continue;
        }
        const int parte = std::min(static_cast<int>(inventario[slot].quantity), objetivo - donado);
        try {
            centro.donate_items_from(jugador, *set, static_cast<int>(slot), parte);
            donado += parte;
        } catch (const InvalidCropError&) {
            calidad_baja = true;  // Los cultivos tienen que ser increíbles o perfectos.
        }
    }
    if (donado == 0) {
        return {answer(id, calidad_baja ? "Solo sirven cultivos de calidad increíble o perfecta." :
                                          "No tenés " + nombre + " para donar.")};
    }

    std::vector<TargetedEvent> eventos{
            to_player(id, InventoryUpdatedEvent{game.get_inventory(id)})};
    const std::string donacion = describe_items(producto, donado, ItemQuality::NONE);
    if (centro.is_set_complete(*set)) {
        eventos.push_back(answer(id, "¡Gracias! Con " + donacion + " se completó el set de " +
                                             set_name(*set) + "."));
        const std::vector<TargetedEvent> aviso = announce_new_completions();
        eventos.insert(eventos.end(), aviso.begin(), aviso.end());
    } else {
        eventos.push_back(answer(
                id, "¡Gracias! Donaste " + donacion + " al set de " + set_name(*set) + ". Faltan " +
                            std::to_string(centro.get_remaining_quantity(*set, producto)) + " de " +
                            nombre + "."));
    }
    return eventos;
}

std::vector<TargetedEvent> CommunityCenterHandler::grant_pending(PlayerId id) {
    CommunityCenter& centro = game.get_community_center();
    Player& jugador = game.get_player(id);
    std::vector<TargetedEvent> eventos;
    bool cambio_la_granja = false;
    bool recibio_algo = false;
    for (const CommunitySetType set: SETS) {
        if (!centro.is_set_complete(set) || centro.was_rewarded(set, id)) {
            continue;
        }
        try {
            centro.grant_reward_to(jugador, set, game.get_farm());
        } catch (const FullInventoryError&) {
            // Queda pendiente: se reintenta al tocar el centro comunitario.
            eventos.push_back(notice(id, "Tenés el inventario lleno: hacé lugar y tocá el centro "
                                         "comunitario para recibir el premio del set de " +
                                                 set_name(set) + "."));
            continue;
        }
        recibio_algo = true;
        cambio_la_granja = cambio_la_granja || set == CommunitySetType::ANIMAL_PRODUCTS;
        eventos.push_back(
                notice(id, "Premio del set de " + set_name(set) + ": " + reward_text(set) + "."));
    }
    if (recibio_algo) {
        // Lo que puede haber cambiado: el inventario (semillas), el oro y la vida
        // y energía máximas, y los animales de la granja (los ven todos).
        eventos.push_back(to_player(id, InventoryUpdatedEvent{game.get_inventory(id)}));
        eventos.push_back(to_player(id, game.get_status(id)));
    }
    if (cambio_la_granja) {
        eventos.push_back(to_all(game.get_animals()));
    }
    return eventos;
}

std::vector<TargetedEvent> CommunityCenterHandler::grant_to_everyone() {
    std::vector<TargetedEvent> eventos;
    for (const auto& [jugador, posicion]: game.get_players_positions()) {
        const std::vector<TargetedEvent> premios = grant_pending(jugador);
        eventos.insert(eventos.end(), premios.begin(), premios.end());
    }
    return eventos;
}

std::string CommunityCenterHandler::missing_items(CommunitySetType set) const {
    const CommunityCenter& centro = game.get_community_center();
    std::vector<std::string> faltan;
    for (const ItemType objeto: items_of(set)) {
        const int falta = centro.get_remaining_quantity(set, objeto);
        if (falta > 0) {
            faltan.push_back(Market::name_of_product(objeto) + " x" + std::to_string(falta));
        }
    }
    return join(faltan, ", ");
}

std::vector<TargetedEvent> CommunityCenterHandler::status(PlayerId id) const {
    const CommunityCenter& centro = game.get_community_center();
    std::vector<TargetedEvent> eventos;
    for (const CommunitySetType set: SETS) {
        std::string titulo = set_name(set);
        titulo[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(titulo[0])));
        if (set == CommunitySetType::CROPS) {
            titulo += " (increíbles o perfectos)";
        }
        std::string falta;
        if (!centro.is_set_complete(set)) {
            if (set == CommunitySetType::COMBAT) {
                falta = "falta " + missing_combat(centro.get_combat_status());
            } else if (set == CommunitySetType::MONEY) {
                falta = "faltan " + format_gold(centro.get_remaining_gold()) + " de oro";
            } else {
                falta = "falta " + missing_items(set);
            }
        }
        eventos.push_back(answer(id, titulo + ": " + (falta.empty() ? "completo." : falta + ".")));
    }
    return eventos;
}

std::vector<TargetedEvent> CommunityCenterHandler::announce_new_completions() {
    const CommunityCenter& centro = game.get_community_center();
    std::vector<TargetedEvent> eventos;
    for (const CommunitySetType set: SETS) {
        if (centro.is_set_complete(set) && anunciados.insert(set).second) {
            eventos.push_back(to_all(ChatMessageEvent{
                    ChatKind::SYSTEM, "",
                    "¡Se completó el set de " + set_name(set) + " del centro comunitario!"}));
        }
    }
    if (!eventos.empty()) {
        const std::vector<TargetedEvent> premios = grant_to_everyone();
        eventos.insert(eventos.end(), premios.begin(), premios.end());
    }
    // Los cinco sets: se terminó el juego (una sola vez). La partida sigue.
    if (centro.is_complete() && !fin_anunciado) {
        fin_anunciado = true;
        eventos.push_back(to_all(ChatMessageEvent{ChatKind::SYSTEM, "",
                                                  "¡Completaron el centro comunitario! Terminaron "
                                                  "el juego, y pueden seguir jugando."}));
        eventos.push_back(to_all(GameCompletedEvent{}));
    }
    return eventos;
}

std::vector<TargetedEvent> CommunityCenterHandler::on_zone_changed(PlayerId id, ZoneId antes,
                                                                   ZoneId ahora) {
    CommunityCenter& centro = game.get_community_center();
    if (antes.kind == ZoneKind::CAVE) {
        // Se fue de una sala: si tenía calavera y no le pegaron, cumplió esa parte.
        // Desmayado no se puede mover, así que si salió caminando, sobrevivió.
        centro.leave_room(id, !game.get_player(id).is_unconscious());
    }
    if (ahora.kind == ZoneKind::CAVE) {
        // Los golpes que reciba en la sala los anota Game::tick_mine
        // (register_enemy_damage): con uno solo, la calavera ya no cuenta.
        centro.enter_room(id, room_has_skull(ahora));
    } else if (antes.kind == ZoneKind::CAVE) {
        // Salió de la mina: los esqueletos tienen que ser de salas consecutivas.
        centro.reset_skeleton_sequence(id);
    }
    return announce_new_completions();
}

bool CommunityCenterHandler::room_has_skull(ZoneId nivel) const {
    const EnemiesEvent enemigos = game.get_enemies(nivel);
    return std::any_of(enemigos.enemies.begin(), enemigos.enemies.end(),
                       [](const EnemyInfo& enemigo) { return enemigo.type == EnemyType::SKULL; });
}
