#ifndef FARM_H
#define FARM_H
#include <cstdint>
#include <memory>
#include <optional>
#include <random>
#include <vector>

#include "../../../common/game/crop_type.h"
#include "../../../common/game/furniture_rules.h"
#include "../../../common/map/map.h"
#include "../../../common/messages/types.h"
#include "../../persistance/farm_save_data.h"
#include "../inventory/chest.h"

#include "cabin.h"
#include "chicken.h"
#include "cow.h"
#include "decoration.h"
#include "soil.h"


class Farm {
    // Topes de animales (server.toml; por defecto, los del enunciado).
    int max_cows = 5;
    int max_chickens = 10;

    int width;
    int height;
    std::vector<std::vector<Soil>> soil_blocks;
    std::vector<Chicken> chickens;
    std::vector<Cow> cows;
    // Dónde pueden ir los animales, en orden de preferencia (cada animal nuevo
    // va a la primera baldosa libre). Por defecto, toda la granja.
    std::vector<Position> pasture;
    // El id del próximo animal: nunca se reusa, aunque se vendan animales.
    uint16_t next_animal_id = 0;
    std::vector<Chest> chests;
    std::vector<Decoration> decorations;
    Cabin cabin;

    void check_available_space(const Furniture& furniture, const Zone& farm_map) const;

    void check_no_furniture(int x, int y) const;

    void check_valid_coordinates(int x, int y) const;
    // La primera baldosa del pastoreo sin tierra arada ni otro animal, o
    // nullopt si no queda ninguna.
    std::optional<Position> free_pasture_tile() const;

public:
    Farm(int width, int height, int cabin_width, int cabin_height);

    // Restaura la granja y valida sus ubicaciones contra el mapa
    Farm(const FarmSaveData& data, const Zone& farm_map);

    // Reúne el estado de la granja y sus componentes para guardarlo
    FarmSaveData get_save_data() const;

    // Trata un bloque de tierra para permitir su cultivo
    void treat_soil_block(int x, int y);

    // Planta un cultivo en un bloque de tierra determinado
    void plant_crop(int x, int y, std::unique_ptr<Crop> crop);

    // Riega el cultivo de un bloque de tierra
    void water_soil_block(int x, int y);

    // Cosecha el cultivo de un bloque de tierra
    std::optional<HarvestedCrop> harvest_soil_block(int x, int y, std::mt19937& generator);

    // Avanza el tiempo para todos los bloques de tierra y animales
    void add_time(int time);

    // Avisa si el bloque de tierra (x, y) está tratado
    bool is_soil_treated(int x, int y) const;

    // Avisa si el bloque de tierra (x, y) tiene un cultivo
    bool has_crop(int x, int y) const;

    // Avisa si el bloque de tierra (x, y) necesita agua (en caso de tener cultivo)
    bool needs_watering(int x, int y) const;

    // Avisa si el bloque de tierra (x, y) ya puede ser cosechado (en caso de tener cultivo)
    bool is_ready_to_harvest(int x, int y) const;

    // Define dónde pueden ir los animales, en orden de preferencia
    void set_pasture(std::vector<Position> baldosas);

    // Cambia cuántas vacas y gallinas puede haber como mucho.
    void set_animal_limits(int vacas, int gallinas);

    // Si hay lugar en la granja, agrega una vaca en la primera baldosa libre del
    // pastoreo. Si no hay lugar, lanza MaxAnimalsError
    void add_cow();

    // Si hay lugar en la granja, agrega una gallina en la primera baldosa libre
    // del pastoreo. Si no hay lugar, lanza MaxAnimalsError
    void add_chicken();

    // Las vacas y gallinas de la granja
    const std::vector<Cow>& get_cows() const { return cows; }
    const std::vector<Chicken>& get_chickens() const { return chickens; }

    // El índice de la vaca (o gallina) que está en esa baldosa, o nullopt si no hay
    std::optional<int> find_cow_at(Position baldosa) const;
    std::optional<int> find_chicken_at(Position baldosa) const;

    // Avisa si hay algún animal en esa baldosa
    bool has_animal_at(Position baldosa) const;

    // Devuelve la cantidad de huevos que hay disponibles de cierta gallina
    int get_available_eggs(uint8_t index) const;

    // Retira todos los huevos disponibles de la gallina indicada
    void collect_chicken_eggs(uint8_t index);

    // Avisa si cierta vaca ya se puede ordeñar
    bool is_cow_ready_to_milk(uint8_t index) const;

    // Retira la leche disponible de la vaca indicada
    void collect_cow_milk(uint8_t index);

    // Retira la vaca de un indice específico de la granja
    void remove_cow(int index);

    // Retira la gallina de un indice específico de la granja
    void remove_chicken(int index);

    // Indica si hay espacio suficiente para agregar una vaca (no llegó al máximo
    // y queda alguna baldosa libre en el pastoreo)
    bool can_add_cow() const;

    // Indica si hay espacio suficiente para agregar una gallina (no llegó al
    // máximo y queda alguna baldosa libre en el pastoreo)
    bool can_add_chicken() const;

    // Tamaño de la granja, en baldosas
    int get_width() const;
    int get_height() const;

    // Devuelve el tipo de cultivo del bloque, o nullopt si no hay ninguno
    std::optional<CropType> get_crop_type(int x, int y) const;

    // Cantidad de vacas y gallinas que hay en la granja
    int get_cow_count() const;
    int get_chicken_count() const;

    // Pone un cofre en el exterior de la granja
    void place_chest(Chest chest, const Zone& farm_map);

    // Pone una decoración en el exterior de la granja
    void place_decoration(Decoration decoration, const Zone& farm_map);

    // Devuelve un cofre del exterior de la granja para guardar o retirar objetos
    Chest& get_chest(int index);

    // Devuelve la cabaña de la granja
    Cabin& get_cabin();
    const Cabin& get_cabin() const;

    // Los muebles colocados en el exterior de la granja
    const std::vector<Chest>& get_chests() const { return chests; }
    const std::vector<Decoration>& get_decorations() const { return decorations; }
    // Si algún mueble ocupa la baldosa
    bool has_furniture_at(int x, int y) const;
    // Si un mueble que no se puede pisar ocupa la baldosa
    bool blocks_movement_at(int x, int y) const;

    // Deshabilito copia
    Farm(const Farm&) = delete;
    Farm& operator=(const Farm&) = delete;
};


#endif
