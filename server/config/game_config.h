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

// Una llama de la calavera.
struct FlameConfig {
    int damage;
    double speed;  // Baldosas por segundo.
};

// La calavera no se puede matar: solo importa cada cuánto tira y sus llamas.
struct SkullConfig {
    int attack_interval_ms;
    FlameConfig blue_flame;
    FlameConfig green_flame;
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

    // [enemigos]: listos para cuando se conecte la cueva.
    int max_gold_dropped = 8;
    EnemyStats skeleton{5, 30, 1.5, 1.0, 1000};
    EnemyStats orc{8, 50, 1.5, 1.0, 1000};
    EnemyStats female_vampire{10, 80, 3.0, 1.0, 800};
    EnemyStats male_vampire{16, 80, 2.0, 1.0, 1000};
    SkullConfig skull{1500, {6, 4.0}, {12, 2.0}};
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
