#ifndef CABIN_H
#define CABIN_H

#include <map>
#include <vector>

#include "../inventory/chest.h"

#include "bed.h"
#include "decoration.h"

class Cabin {
    int width;
    int height;
    std::map<PlayerId, Bed> beds;
    std::vector<Chest> chests;
    std::vector<Decoration> decorations;

    void check_available_space(const Furniture& furniture) const;

public:
    Cabin(int width, int height);

    // Pone una cama dentro de la cabaña
    void place_bed(Bed bed);

    // Indica si la cama del jugador contiene la posición indicada
    bool player_bed_contains(PlayerId player_id, WorldPosition position) const;

    // Pone un cofre dentro de la cabaña
    void place_chest(Chest chest);

    // Devuelve un cofre por su índice para guardar o retirar objetos
    Chest& get_chest(int index);

    // Pone una decoración dentro de la cabaña
    void place_decoration(Decoration decoration);

    // Deshabilita copia
    Cabin(const Cabin&) = delete;
    Cabin& operator=(const Cabin&) = delete;

    // Permite movimiento
    Cabin(Cabin&&) noexcept = default;
    Cabin& operator=(Cabin&&) noexcept = default;
};

#endif
