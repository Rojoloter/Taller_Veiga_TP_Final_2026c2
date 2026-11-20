#ifndef MINE_ROOM_H
#define MINE_ROOM_H
#include <memory>
#include <optional>
#include <vector>
#include "../inventory/item_inventory.h"
#include "mineral_rock.h"


class MineRoom {
    int width;
    int height;
    std::vector<std::vector<std::unique_ptr<MineralRock>>> mineral_rocks;

    void check_valid_coordinates(int x, int y) const;

    //Devuelve un Item a partir de un MineralType
    Item get_mineral_item(MineralType type) const;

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

    // Deshabilita copia
    MineRoom(const MineRoom&) = delete;
    MineRoom& operator=(const MineRoom&) = delete;

    // Habilita movimiento
    MineRoom(MineRoom&&) noexcept = default;
    MineRoom& operator=(MineRoom&&) noexcept = default;
};


#endif
