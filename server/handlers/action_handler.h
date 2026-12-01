#ifndef ACTION_HANDLER_H
#define ACTION_HANDLER_H

#include <optional>
#include <utility>
#include <vector>

#include "common/game/crop_type.h"
#include "common/messages/commands.h"
#include "common/messages/types.h"
#include "server/game_logic/game.h"
#include "server/handlers/market.h"
#include "server/match/targeted_event.h"

// Lo que pasó al intentar caminar: si se movió (o cambió de zona) y los eventos de la acción.
struct MoveOutcome {
    MoveResult result = MoveResult::BLOCKED;
    std::vector<TargetedEvent> events;
};

/*
 * Traduce las acciones de los jugadores (usar un objeto, interactuar...) en
 * llamadas a los sistemas del Game, y devuelve los eventos que resultan.
 *
 * Game es el estado del mundo y sus reglas; ActionHandler decide qué sistema
 * atiende cada acción, según el objeto que se usa, la zona y la baldosa.
 * */
class ActionHandler {
    Game& game;
    Market& market;

    // Pala: trata la tierra de la granja.
    std::vector<TargetedEvent> till(PlayerId id, Position target);
    // Regadera: riega el cultivo de la baldosa.
    std::vector<TargetedEvent> water(PlayerId id, Position target);
    // Semilla: planta el cultivo en tierra tratada y gasta una semilla.
    std::vector<TargetedEvent> plant(PlayerId id, uint8_t slot, CropType crop, Position target);
    // Cosecha el cultivo listo de la baldosa y lo guarda en el inventario.
    std::vector<TargetedEvent> harvest(PlayerId id, Position target);
    // Ordeña la vaca o junta los huevos de la gallina que está en la baldosa.
    // Vacío si no tiene nada para recolectar o no hay lugar en el inventario.
    std::vector<TargetedEvent> collect_from_animal(PlayerId id, Position target);
    // Resta `costo` de energía (lo que gasta la acción, de server.toml) y
    // devuelve el estado nuevo, para el jugador.
    TargetedEvent spend_action_energy(PlayerId id, int costo);
    // Coloca en la granja el mueble del slot, con su esquina superior izquierda en target
    std::vector<TargetedEvent> place_furniture(PlayerId id, uint8_t slot, ItemType type,
                                               Position target);
    // Pico: un golpe a la roca de la baldosa. Al romper, el mineral va al inventario.
    std::vector<TargetedEvent> mine_rock(PlayerId id, Position target);
    // Espada: le pega al enemigo de la baldosa (en la mina).
    std::vector<TargetedEvent> attack(PlayerId id, Position target);
    // Abre el cofre abandonado de la baldosa (en la mina): da su oro, una sola vez.
    std::vector<TargetedEvent> open_mine_chest(PlayerId id, Position target);

public:
    // Anota en el set de pelea del centro comunitario un enemigo que mató el
    // jugador, en la sala (nivel de la mina, desde 1) indicada. El aviso de que
    // se completó el set lo da CommunityCenterHandler (ver Match).
    void register_defeat(PlayerId id, int sala, const EnemyDefeat& muerto);

    explicit ActionHandler(Game& game, Market& market);

    // Usa el objeto del slot sobre la baldosa. Devuelve los eventos para los
    // jugadores; vacío si la acción no tuvo efecto
    std::vector<TargetedEvent> use_item(PlayerId id, const UseItemCommand& command);

    // Si el objeto del slot es una herramienta y el jugador puede actuar: el
    // aviso para todos de que la usó (PLAYER_ACTION), para que lo vean animado.
    // Se manda aunque la acción no tenga efecto (pegarle al aire), así se ve
    // igual en todos los clientes. nullopt si no es una herramienta.
    std::optional<TargetedEvent> tool_used(PlayerId id, const UseItemCommand& command) const;

    // El estado de todas las baldosas de la granja que no están como al
    // principio (tratadas), para un jugador que recién entra a la partida: los
    // SOIL_UPDATED solo se mandan cuando una baldosa cambia.
    std::vector<TargetedEvent> farm_soil_snapshot(PlayerId id) const;

    // Clic sobre una baldosa sin usar un objeto: hablar con un comerciante,
    // cosechar, juntar el producto de un animal o abrir un cofre de la mina.
    std::vector<TargetedEvent> interact(PlayerId id, const InteractCommand& command);

    // Un paso del jugador
    MoveOutcome move(PlayerId id, const MoveCommand& command);

    ActionHandler(const ActionHandler&) = delete;
    ActionHandler& operator=(const ActionHandler&) = delete;
};

#endif
