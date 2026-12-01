#ifndef COMMUNITY_CENTER_H
#define COMMUNITY_CENTER_H

#include <map>
#include <set>

#include "../../../common/messages/types.h"
#include "../../persistance/community_center_save_data.h"
#include "../farm/farm.h"
#include "../player.h"

#include "combat_progress.h"
#include "community_set_type.h"
#include "donation_set.h"

// Qué partes del set de pelea ya se cumplieron (entre todos los jugadores).
struct CombatStatus {
    bool skeletons;
    bool vampires;
    bool orcs;
    bool skull;
};

class CommunityCenter {
    static constexpr int REQUIRED_GOLD = 10000;
    static constexpr int MINERALS_GOLD_REWARD = 500;
    static constexpr int SEEDS_REWARD_QUANTITY = 5;
    static constexpr int COMBAT_STATS_REWARD_PERCENTAGE = 25;
    static constexpr int COW_REWARD = 1;
    static constexpr int CHICKEN_REWARD = 2;

    DonationSet crops;
    DonationSet minerals;
    DonationSet animal_products;
    int donated_gold;
    std::map<PlayerId, CombatProgress> combat_progress;
    std::map<CommunitySetType, std::set<PlayerId>> rewarded_players;
    int money_completion_day = 0;

    bool is_combat_complete() const;

public:
    // Crea un nuevo community center
    CommunityCenter(const DonationSet& crops, const DonationSet& minerals,
                    const DonationSet& animal_products);

    // Restaura un community center a partir de los datos guardados
    explicit CommunityCenter(const CommunityCenterSaveData& data);

    // Permite donar objetos del inventario al set indicado
    void donate_items_from(Player& player, CommunitySetType type, int slot, int quantity);

    // Indica si el set indicado está completo
    bool is_set_complete(CommunitySetType type) const;

    // Permite donar oro del jugador indicado
    void donate_gold_from(Player& player, int amount, int current_day);

    // Registra un esqueleto derrotado en una habitación por cierto jugador
    void register_skeleton_defeat(PlayerId player_id, int room);

    // Registra un vampiro derrotado, identificado dentro de su pareja, por cierto jugador
    void register_vampire_defeat(PlayerId player_id, int pair_id, int vampire_id);

    // Registra un orco derrotado, identificado dentro de su grupo, por cierto jugador
    void register_orc_defeat(PlayerId player_id, int group_id, int orc_id);

    // Inicia el seguimiento de cierto jugador entrando a una sala de la cueva
    void enter_room(PlayerId player_id, bool has_skull);

    // Registra daño recibido de cualquier enemigo durante la visita a una sala de la cueva
    void register_enemy_damage(PlayerId player_id);

    // Finaliza la visita a una sala de la cueva
    void leave_room(PlayerId player_id, bool survived);

    // Reinicia la secuencia de esqueletos derrotados, por ejemplo al abandonar la mina, para cierto
    // jugador
    void reset_skeleton_sequence(PlayerId player_id);

    // reseta valores del set de combate al cambiar de día, conservando desafíos completados
    void reset_combat_visits();

    // Completa el set sin donar ni pelear (para los cheats). El de pelea queda a
    // nombre del jugador; el de dinero, completado en el día indicado.
    void complete_set(CommunitySetType type, PlayerId player_id, int current_day);

    // Qué partes del set de pelea ya cumplió alguno de los jugadores.
    CombatStatus get_combat_status() const;

    // Si el jugador ya recibió el premio de ese set.
    bool was_rewarded(CommunitySetType type, PlayerId player_id) const;

    // Entrega la recompensa de un set completado al jugador indicado
    void grant_reward_to(Player& player, CommunitySetType type, Farm& farm);

    // Cuántas unidades faltan de un objeto en su set (lanza InvalidItemError si
    // el set no lo pide).
    int get_remaining_quantity(CommunitySetType type, ItemType item) const;

    // Cuánto oro falta donar para el set de dinero.
    int get_remaining_gold() const;

    // Indica si se completaron los cinco sets del centro comunitario
    bool is_complete() const;

    // Indica si el beneficio compartido del mercado está vigente ese día
    bool has_market_bonus(int day) const;

    // Devuelve una copia del estado actual del community center para guardarlo
    CommunityCenterSaveData get_save_data() const;
};

#endif
