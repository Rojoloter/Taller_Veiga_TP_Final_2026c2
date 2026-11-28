#ifndef CABIN_H
#define CABIN_H

#include <map>
#include <vector>

#include "../../../common/map/map.h"
#include "../../../common/messages/types.h"
#include "../../persistance/cabin_save_data.h"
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

    // Restaura la cabaña y sus muebles desde el estado guardado
    explicit Cabin(const CabinSaveData& data);

    CabinSaveData get_save_data() const;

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

    // Los muebles colocados dentro de la cabaña
    const std::map<PlayerId, Bed>& get_beds() const { return beds; }
    const std::vector<Chest>& get_chests() const { return chests; }
    const std::vector<Decoration>& get_decorations() const { return decorations; }

    // Si un mueble que no se puede pisar ocupa la baldosa
    bool blocks_movement_at(int x, int y) const;

    // Deshabilita copia
    Cabin(const Cabin&) = delete;
    Cabin& operator=(const Cabin&) = delete;

    // Permite movimiento
    Cabin(Cabin&&) noexcept = default;
    Cabin& operator=(Cabin&&) noexcept = default;
};

#endif
