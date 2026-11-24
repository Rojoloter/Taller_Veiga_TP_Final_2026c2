#ifndef GAME_STATE_H
#define GAME_STATE_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "../../common/map.h"
#include "../../common/message.h"
#include "../character/character.h"
// Baldosas de la granja que el server informó (arada, con cultivo...), por (x, y).
using SoilTiles = std::map<std::pair<int16_t, int16_t>, SoilUpdatedEvent>;

// Lo que el cliente sabe de la partida, armado solo con los eventos del server.

// TODO: cambiar a ingles
class GameState {
    PlayerId mi_id_;
    std::map<PlayerId, Position> jugadores;
    // En qué zona está cada jugador (la posición solo vale dentro de su zona).
    std::map<PlayerId, ZoneId> zonas_jugadores;
    std::map<PlayerId, Hairstyle> peinados;
    // Los jugadores desmayados (el server avisa cuando cambia; el resto, despiertos).
    std::map<PlayerId, PlayerCondition> condiciones;
    // Baldosas de cultivo de la granja que cambiaron (arada, plantada...)
    SoilTiles soil_tiles;
    // Zona del mapa donde está el jugador.
    Zone zona;
    // La granja y el pueblo enteros, para el mapa general.
    std::optional<WorldMapEvent> mapa_general;
    // Los animales de la granja (el server manda la lista entera cuando cambia).
    std::vector<AnimalInfo> animales;
    // Muebles de la granja
    std::vector<FurnitureInfo> muebles;
    // Las rocas con mineral de cada nivel de la mina que vi (el server manda
    // la lista entera del nivel al entrar y cuando se rompe una).
    std::map<uint8_t, std::vector<RockInfo>> rocas;
    // Los enemigos de cada nivel de la mina que vi (la lista entera del nivel).
    std::map<uint8_t, std::vector<EnemyInfo>> enemigos;
    // Dónde hay botín tirado en cada nivel de la mina (lo que sueltan los
    // enemigos al morir; se junta pisándolo).
    std::map<uint8_t, std::vector<Position>> botines;
    // Las llamas de cada nivel de la mina que vi (la calavera y el lanzallamas).
    std::map<uint8_t, std::vector<FlameInfo>> llamas;
    // Los cofres abandonados de cada nivel de la mina que vi (abiertos o no).
    std::map<uint8_t, std::vector<MineChestInfo>> cofres_mina;
    // Las manchas de sangre de cada nivel de la mina que vi (hasta que se secan).
    std::map<uint8_t, std::vector<Position>> sangre;
    uint16_t dia_ = 1;
    uint16_t minuto_del_dia_ = 0;
    Inventory inventario_{};
    size_t slot_seleccionado_ = 0;
    bool esperando_ok_ = false;
    // Por qué terminó el día (vale mientras esperando_ok_).
    DayEndReason motivo_fin_dia_ = DayEndReason::CLOCK;
    // Si yo ya di el Ok (los demás pueden no haberlo dado todavía).
    bool ok_confirmado_ = false;
    // Mensajes del chat, del más viejo al más nuevo.
    std::vector<ChatMessageEvent> chat;

    PlayerStatusEvent estado_jugador{};
    // Se completaron los cinco sets y todavía no cerré el cartel de felicitación.
    bool felicitacion_pendiente = false;
    // El contenido del cofre que tengo abierto, si tengo uno.
    std::optional<ChestContents> cofre_abierto;
    // El regalo que otro jugador me ofrece y todavía no respondí.
    std::optional<GiftOfferedEvent> regalo_pendiente;

    void apply(const PlayerJoinedEvent& e);
    void apply(const PlayerMovedEvent& e);
    void apply(const PlayerLeftEvent& e);
    void apply(const TimeUpdatedEvent& e);
    void apply(const InventoryUpdatedEvent& e);
    void apply(const DayEndedEvent& e);
    void apply(const NewDayEvent& e);
    void apply(const ZoneEvent& e);
    void apply(const WorldMapEvent& e);
    void apply(const AnimalsEvent& e);
    void apply(const FurnitureEvent& e);
    void apply(const SoilUpdatedEvent& e);
    void apply(const ChatMessageEvent& e);
    void apply(const PlayerStatusEvent& e);
    void apply(const PlayerConditionEvent& e);
    void apply(const GiftOfferedEvent& e);
    void apply(const GiftClosedEvent& e);
    // Las acciones de los jugadores solo se animan (GameLoop): no cambian el estado.
    void apply(const PlayerActionEvent&) {}
    // TODO: guardar y dibujar las rocas del nivel donde estoy.
    void apply(const RocksEvent& e);
    // TODO (cliente): guardar y dibujar los enemigos del nivel donde estoy.
    void apply(const EnemiesEvent& e);
    void apply(const ChestContentsEvent& e);
    void apply(const ChestClosedEvent& e);
    // TODO (cliente): guardar y dibujar el loot del nivel donde estoy.
    void apply(const LootEvent& e);
    void apply(const FlamesEvent& e);
    void apply(const GameCompletedEvent& e);
    void apply(const MineChestsEvent& e);
    void apply(const BloodEvent& e);

public:
    // `mi_id` es el id que asignó el server en el lobby (JoinedEvent).
    explicit GameState(PlayerId mi_id);

    void update(const ServerMessage& msg);

    const std::map<PlayerId, Position>& get_players() const { return jugadores; }
    PlayerId get_my_id() const { return mi_id_; }
    // True si el jugador está en la misma zona que yo (los demás no se dibujan:
    // su posición es de otra zona). Mientras no sé dónde estoy, da false.
    bool is_in_my_zone(PlayerId id) const;
    // La zona donde estoy, o nullopt si todavía no llegó mi posición.
    std::optional<ZoneId> get_my_zone() const;
    // La zona donde está un jugador, o nullopt si no lo conozco.
    std::optional<ZoneId> get_player_zone(PlayerId id) const;
    // La granja y el pueblo enteros (para el mapa general), o nullopt si
    // todavía no llegaron.
    const std::optional<WorldMapEvent>& get_world_map() const { return mapa_general; }
    // Los animales de la granja (vacía hasta que el server los manda).
    const std::vector<AnimalInfo>& get_animals() const { return animales; }
    const std::vector<FurnitureInfo>& get_furniture() const { return muebles; }
    // Las rocas de la zona donde estoy (vacío fuera de la mina).
    std::vector<RockInfo> get_rocks_here() const;
    // Los enemigos de la zona donde estoy (vacío fuera de la mina).
    std::vector<EnemyInfo> get_enemies_here() const;
    // El botín tirado en la zona donde estoy (vacío fuera de la mina).
    std::vector<Position> get_loot_here() const;
    // Las llamas de la zona donde estoy (vacío fuera de la mina).
    std::vector<FlameInfo> get_flames_here() const;
    // Los cofres abandonados de la zona donde estoy (vacío fuera de la mina).
    std::vector<MineChestInfo> get_mine_chests_here() const;
    // Las manchas de sangre de la zona donde estoy (vacío fuera de la mina).
    std::vector<Position> get_blood_here() const;
    Hairstyle get_hairstyle(PlayerId id) const;
    const Zone& get_zone() const { return zona; }
    uint16_t get_day() const { return dia_; }
    uint16_t get_minute_of_day() const { return minuto_del_dia_; }
    const Inventory& get_inventory() const { return inventario_; }
    size_t get_selected_slot() const { return slot_seleccionado_; }
    // Elige el slot del inventario (se ignora si no existe).
    void select_slot(size_t slot);
    // True si terminó el día y el server espera mi confirmación.
    bool is_waiting_ok() const { return esperando_ok_; }
    DayEndReason get_day_end_reason() const { return motivo_fin_dia_; }
    bool has_confirmed_ok() const { return ok_confirmado_; }
    // Registra que di el Ok al fin del día. Devuelve true si hay que avisarle
    // al server: solo la primera vez, y solo si el día terminó.
    bool confirm_ok();
    const SoilTiles& get_soil() const { return soil_tiles; }
    const std::vector<ChatMessageEvent>& get_chat() const { return chat; }
    // Vida y energía de mi jugador.
    const PlayerStatusEvent& get_status() const { return estado_jugador; }
    // True si ese jugador está desmayado (lo avisa el server con
    // PLAYER_CONDITION). Uno que no conozco, despierto.
    bool is_unconscious(PlayerId id) const;
    // Cómo está ese jugador (PLAYER_CONDITION): agotado camina más lento. Uno que
    // no conozco, despierto.
    PlayerCondition get_condition(PlayerId id) const;
    // True si mi jugador está desmayado: hasta el día siguiente no se puede mover.
    bool am_i_unconscious() const { return is_unconscious(mi_id_); }
    // Si hay que mostrar el cartel de que se terminó el juego (se completaron los
    // cinco sets del centro comunitario).
    bool is_game_completed_shown() const { return felicitacion_pendiente; }
    // Cerré el cartel: la partida sigue.
    void dismiss_game_completed() { felicitacion_pendiente = false; }

    // El contenido del cofre que tengo abierto, o nullopt si no tengo ninguno.
    const std::optional<ChestContents>& get_open_chest() const { return cofre_abierto; }
    // Cerré el cofre (el server no avisa: el cliente lo cierra solo).
    void close_chest() { cofre_abierto.reset(); }

    // El regalo que me ofrecen y todavía no respondí, si hay uno.
    const std::optional<GiftOfferedEvent>& get_gift_offer() const { return regalo_pendiente; }
    // Respondí el regalo (lo acepté o lo rechacé): se cierra el cartel.
    void answer_gift() { regalo_pendiente.reset(); }
    // Otro jugador parado en esa baldosa de mi zona (para regalarle), si hay.
    std::optional<PlayerId> other_player_at(Position baldosa) const;

    // Si hay que animar la acción de otro jugador: está en mi zona y no soy yo
    // (la mía ya se animó al hacer click).
    bool should_animate(const PlayerActionEvent& accion) const {
        return accion.id != mi_id_ && is_in_my_zone(accion.id);
    }
};

#endif
