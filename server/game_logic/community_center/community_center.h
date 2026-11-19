#ifndef COMMUNITY_CENTER_H
#define COMMUNITY_CENTER_H

#include "donation_set.h"
#include "../player.h"
#include <map>
#include "combat_progress.h"
#include <set>
#include "../farm/farm.h"

enum class CommunitySetType {
    CROPS,
    MINERALS,
    ANIMAL_PRODUCTS,
    COMBAT,
    MONEY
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

    bool is_combat_complete() const;

public:
    CommunityCenter(const DonationSet& crops, const DonationSet& minerals, const DonationSet& animal_products);

    //Permite donar objetos del inventario al set indicado
    void donate_items_from(Player& player, CommunitySetType type, int slot, int quantity);

    //Indica si el set indicado está completo
    bool is_set_complete(CommunitySetType type) const;

    //Permite donar oro del jugador indicado
    void donate_gold_from(Player& player, int amount);

    //Registra un esqueleto derrotado en una habitación por cierto jugador
    void register_skeleton_defeat(PlayerId player_id, int room);

    //Registra un vampiro derrotado, identificado dentro de su pareja, por cierto jugador
    void register_vampire_defeat(PlayerId player_id, int pair_id, int vampire_id);

    //Registra un orco derrotado, identificado dentro de su grupo, por cierto jugador
    void register_orc_defeat(PlayerId player_id, int group_id, int orc_id);

    //Registra haber sobrevivido a una sala con calavera sin recibir daño, para cierto jugador
    void register_skull_survival(PlayerId player_id);

    //Reinicia la secuencia de esqueletos derrotados, por ejemplo al abandonar la mina, para cierto jugador
    void reset_skeleton_sequence(PlayerId player_id);

    //Entrega la recompensa de un set completado al jugador indicado
    void grant_reward_to(Player& player, CommunitySetType type, Farm& farm, int current_day);

    //Indica si se completaron los cinco sets del centro comunitario
    bool is_complete() const;
};

#endif