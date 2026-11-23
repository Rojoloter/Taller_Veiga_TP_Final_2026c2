#ifndef GAME_CONFIG_H
#define GAME_CONFIG_H

#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>

#include "../../common/crop_type.h"
#include "../../common/message.h"
#include "../game_logic/enemies/enemy.h"
#include "../game_logic/farm/crop.h"
#include "../game_logic/farm/crop_quality.h"
#include "../game_logic/market/animal_shop.h"
#include "../game_logic/player_stats.h"

// Energía que gasta cada acción del jugador ([energia] de server.toml).
struct EnergyCosts {
    int till = 1;
    int water = 1;
    int plant = 1;
    int harvest = 1;
    int collect_from_animal = 1;
    int place_furniture = 1;
    int talk_to_merchant = 1;
    int attack = 1;
    int mine = 1;
};

// Los pinches del piso: un ciclo de inactivos y activos (lastiman solo activos).
struct SpikesConfig {
    int inactive_ms;
    int active_ms;
    int damage;
};

// El lanzallamas de la pared: un ciclo de inactivo y activo; activo, dispara
// llamas cada shot_interval_ms. La dirección la da su pared (no es config).
struct FlamethrowerConfig {
    int inactive_ms;
    int active_ms;
    double flame_speed;  // Baldosas por segundo.
    int damage;
    int shot_interval_ms;
};

// Los valores numéricos del juego, leídos de server.toml (ver
// config/server.toml, que explica cada uno).
//
// Los valores por defecto son los mismos que los de config/server.toml (un
// test lo verifica): sirven para los tests que arman una partida sin archivo.
struct GameConfig {
    // [partida]
    uint8_t max_players = 4;
    int max_initial_gold = 100;

    // [tiempo]: los ms de la velocidad elegida.
    int64_t ms_per_minute = 700;

    // [jugador] (y, de [energia], lo que gasta el propio jugador).
    PlayerStats player{100, 100, 4.0, 10, 2.0, 500};
    EnergyCosts energy;

    // [precios]
    std::map<ItemType, int> seed_prices = {{ItemType::STRAWBERRY_SEED, 12},
                                           {ItemType::GREEN_ONION_SEED, 6},
                                           {ItemType::POTATO_SEED, 9},
                                           {ItemType::PUMPKIN_SEED, 25}};
    std::map<ItemType, int> crop_prices = {{ItemType::STRAWBERRY, 25},
                                           {ItemType::GREEN_ONION, 12},
                                           {ItemType::POTATO, 18},
                                           {ItemType::PUMPKIN, 50}};
    std::map<ItemType, int> animal_product_prices = {{ItemType::MILK, 30}, {ItemType::EGG, 3}};
    std::map<ItemType, int> mineral_prices = {{ItemType::COAL, 10},
                                              {ItemType::LAPIS_LAZULI, 40},
                                              {ItemType::SILVER, 50},
                                              {ItemType::GOLD, 80}};
    std::map<ItemType, int> furniture_prices = {{ItemType::CHEST, 25},    {ItemType::CHAIR, 25},
                                                {ItemType::TABLE, 25},    {ItemType::LAMP, 25},
                                                {ItemType::RUG, 25},      {ItemType::PLANT, 25},
                                                {ItemType::BOOKCASE, 25}, {ItemType::PAINTING, 25}};
    AnimalPrices cow_prices{80, 80};
    AnimalPrices chicken_prices{20, 20};

    // [calidad]
    std::map<CropQuality, double> quality_multipliers = {{CropQuality::BASE, 1.0},
                                                         {CropQuality::GOOD, 1.25},
                                                         {CropQuality::EXCELLENT, 2.0},
                                                         {CropQuality::INCREDIBLE, 4.0},
                                                         {CropQuality::PERFECT, 8.0}};

    // [cultivos] (el precio base sale de [precios.cultivos]).
    std::map<CropType, CropRules> crops = {{CropType::STRAWBERRY, {4, 2, 25, 2}},
                                           {CropType::GREEN_ONION, {2, 3, 12}},
                                           {CropType::POTATO, {3, 2, 18}},
                                           {CropType::PUMPKIN, {7, 1, 50}}};

    // [animales]
    int max_cows = 5;
    int max_chickens = 10;

    // [mercado]
    int robin_products_per_day = 7;

    // [enemigos] y [trampas]: los valores de enemy_config.h, con la misma forma
    // que reciben las clases (un test verifica que coincidan). Listos para que
    // Mine los tome de acá en lugar de enemy_config.h.
    int max_gold_dropped = 8;
    EnemyStats skeleton{8, 30, 1.5, 1.0, 1200};
    int skeleton_resurrection_ms = 10000;
    EnemyStats orc{10, 40, 1.8, 1.0, 1000};
    // Uno solo para la pareja: VampirePair le aplica a cada uno su ×1.5 (el
    // vampiro pega más, la vampira corre más).
    EnemyStats vampire{12, 50, 2.0, 1.0, 900};
    // La calavera no se mueve ni se puede matar: su vida (1) y su velocidad
    // (1.0) no se configuran, solo están para que Enemy las acepte. El alcance
    // es hasta dónde dispara. Skull hace la llama verde a partir de la azul.
    EnemyStats skull{10, 1, 1.0, 6.0, 2000};
    double skull_flame_speed = 4.0;
    SpikesConfig spikes{2000, 1000, 10};
    FlamethrowerConfig flamethrower{3000, 2000, 4.0, 8, 500};
};

// Un server.toml que no se puede leer o al que le falta (o tiene mal) un valor.
// El mensaje dice cuál.
class ConfigError: public std::runtime_error {
public:
    explicit ConfigError(const std::string& mensaje): std::runtime_error(mensaje) {}
};

// Lee server.toml. Todas las claves son obligatorias: lanza ConfigError si
// falta alguna o tiene un valor inválido (por ejemplo, una vida negativa).
GameConfig load_game_config(const std::string& ruta);

#endif
