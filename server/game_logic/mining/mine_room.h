#ifndef MINE_ROOM_H
#define MINE_ROOM_H
#include <memory>
#include <optional>
#include <vector>
#include "../inventory/item_inventory.h"
#include "mineral_rock.h"
#include "mine_chest.h"
#include "../enemies/loot_drop.h"
#include <map>
#include "../enemies/orc_group.h"
#include "../enemies/vampire_pair.h"

struct RockTile {
    int x;
    int y;
    MineralType type;
};

class MineRoom {
    int width;
    int height;
    std::vector<std::vector<std::unique_ptr<MineralRock>>> mineral_rocks;
    std::vector<MineChest> chests;
    std::vector<LootDrop> loot_drops;
    std::map<int, OrcGroup> orc_groups;
    std::map<int, VampirePair> vampire_pairs;

    void check_valid_coordinates(int x, int y) const;
    void check_valid_position(WorldPosition position) const;

    //Devuelve un Item a partir de un MineralType
    static Item get_mineral_item(MineralType type);

public:
    MineRoom(int width, int height);

    // Coloca una roca con un mineral en la posición x y
    void place_mineral_rock(int x, int y, std::unique_ptr<MineralRock> rock);

    // Permite minar en una posición x y durante una duración determinada
    //(devuelve nullopt si no hay un mineral en esa posicion)
    std::optional<MiningResult> mine_rock(int x, int y, int duration, std::mt19937& generator,
        ItemInventory& destination);

    // Indica si hay un mineral en la roca de la coordenada
    bool has_mineral_rock(int x, int y) const;

    //Elimina los minerales y su progreso de minado de la sala
    void clear_mineral_rocks();

    //Coloca un cofre en una posición de la sala
    void place_chest(int x, int y, int gold_coins);

    //Devuelve un cofre de la sala por su índice
    MineChest& get_chest(int index);

    //Guarda el loot del enemigo si todavía no lo había entregado
    void drop_enemy_loot(Enemy& enemy, std::mt19937& generator);

    //Devuelve un loot de la sala por su índice
    LootDrop& get_loot_drop(int index);

    //Agrega un grupo de orcos a la sala
    void add_orc_group(OrcGroup group);

    //Agrega un par de vampiros a la sala
    void add_vampire_pair(VampirePair pair);

    //Devuelve un grupo de orcos de la sala segun su id
    OrcGroup& get_orc_group(int group_id);

    //Devuelve un par de vampiros de la sala segun su id
    VampirePair& get_vampire_pair(int pair_id);

    // Las rocas con mineral que quedan en la sala
    std::vector<RockTile> get_rocks() const;

    // Los cofres de la sala
    const std::vector<MineChest>& get_chests() const { return chests; }

    // El loot tirado en la sala (incluye el ya agarrado)
    const std::vector<LootDrop>& get_loot_drops() const { return loot_drops; }

    // Deshabilita copia
    MineRoom(const MineRoom&) = delete;
    MineRoom& operator=(const MineRoom&) = delete;

    // Habilita movimiento
    MineRoom(MineRoom&&) noexcept = default;
    MineRoom& operator=(MineRoom&&) noexcept = default;
};


#endif
