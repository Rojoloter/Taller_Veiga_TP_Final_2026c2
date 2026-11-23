#include "server/config/game_config.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "server/action_handler.h"
#include "server/game_logic/enemies/enemy_config.h"
#include "server/game_logic/game.h"
#include "server/market.h"
#include "tests/test_maps.h"

namespace {

const char SERVER_TOML[] = REPO_CONFIG_DIR "server.toml";

std::string read_all(const std::string& ruta) {
    std::ifstream archivo(ruta);
    std::stringstream contenido;
    contenido << archivo.rdbuf();
    return contenido.str();
}

// Un server.toml temporal: el inicial con `cambiar` reemplazado por `por`.
class ModifiedConfig {
    std::string ruta;

public:
    ModifiedConfig(const std::string& cambiar, const std::string& por):
            ruta((std::filesystem::temp_directory_path() / "taller_server_test.toml").string()) {
        std::string texto = read_all(SERVER_TOML);
        const size_t donde = texto.find(cambiar);
        EXPECT_NE(donde, std::string::npos) << cambiar;
        texto.replace(donde, cambiar.size(), por);
        std::ofstream(ruta) << texto;
    }
    ~ModifiedConfig() { std::remove(ruta.c_str()); }
    const std::string& path() const { return ruta; }
};

void expect_same_enemy(const EnemyStats& a, const EnemyStats& b) {
    EXPECT_EQ(a.damage_hp, b.damage_hp);
    EXPECT_EQ(a.total_hp, b.total_hp);
    EXPECT_DOUBLE_EQ(a.base_speed, b.base_speed);
    EXPECT_DOUBLE_EQ(a.attack_range, b.attack_range);
    EXPECT_EQ(a.attack_interval_ms, b.attack_interval_ms);
}

void expect_same_spikes(const SpikesConfig& a, const SpikesConfig& b) {
    EXPECT_EQ(a.inactive_ms, b.inactive_ms);
    EXPECT_EQ(a.active_ms, b.active_ms);
    EXPECT_EQ(a.damage, b.damage);
}

void expect_same_flamethrower(const FlamethrowerConfig& a, const FlamethrowerConfig& b) {
    EXPECT_EQ(a.inactive_ms, b.inactive_ms);
    EXPECT_EQ(a.active_ms, b.active_ms);
    EXPECT_DOUBLE_EQ(a.flame_speed, b.flame_speed);
    EXPECT_EQ(a.damage, b.damage);
    EXPECT_EQ(a.shot_interval_ms, b.shot_interval_ms);
}

// El mensaje de error de cargar `ruta`, o vacío si cargó bien.
std::string load_error(const std::string& ruta) {
    try {
        load_game_config(ruta);
    } catch (const ConfigError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

// El archivo inicial y los valores por defecto (los de los tests) son los mismos:
// si se cambia uno, hay que cambiar el otro.
TEST(GameConfigTest, InitialFileMatchesTheDefaults) {
    const GameConfig archivo = load_game_config(SERVER_TOML);
    const GameConfig defecto;

    EXPECT_EQ(archivo.max_players, defecto.max_players);
    EXPECT_EQ(archivo.max_initial_gold, defecto.max_initial_gold);
    EXPECT_EQ(archivo.ms_per_minute, defecto.ms_per_minute);

    EXPECT_EQ(archivo.player.max_health, defecto.player.max_health);
    EXPECT_EQ(archivo.player.max_energy, defecto.player.max_energy);
    EXPECT_DOUBLE_EQ(archivo.player.base_speed, defecto.player.base_speed);
    EXPECT_EQ(archivo.player.attack_damage, defecto.player.attack_damage);
    EXPECT_DOUBLE_EQ(archivo.player.attack_range, defecto.player.attack_range);
    EXPECT_EQ(archivo.player.attack_interval_ms, defecto.player.attack_interval_ms);
    EXPECT_EQ(archivo.player.furniture_energy_cost, defecto.player.furniture_energy_cost);
    EXPECT_EQ(archivo.energy.till, defecto.energy.till);
    EXPECT_EQ(archivo.energy.talk_to_merchant, defecto.energy.talk_to_merchant);

    EXPECT_EQ(archivo.seed_prices, defecto.seed_prices);
    EXPECT_EQ(archivo.crop_prices, defecto.crop_prices);
    EXPECT_EQ(archivo.animal_product_prices, defecto.animal_product_prices);
    EXPECT_EQ(archivo.mineral_prices, defecto.mineral_prices);
    EXPECT_EQ(archivo.furniture_prices, defecto.furniture_prices);
    EXPECT_EQ(archivo.cow_prices.buy, defecto.cow_prices.buy);
    EXPECT_EQ(archivo.cow_prices.sell, defecto.cow_prices.sell);
    EXPECT_EQ(archivo.chicken_prices.buy, defecto.chicken_prices.buy);
    EXPECT_EQ(archivo.chicken_prices.sell, defecto.chicken_prices.sell);
    EXPECT_EQ(archivo.quality_multipliers, defecto.quality_multipliers);

    for (const auto& [tipo, reglas]: defecto.crops) {
        const CropRules& leidas = archivo.crops.at(tipo);
        EXPECT_EQ(leidas.growth_days, reglas.growth_days);
        EXPECT_EQ(leidas.water_per_day, reglas.water_per_day);
        EXPECT_EQ(leidas.base_gold_price, reglas.base_gold_price);
        EXPECT_EQ(leidas.regrow_days, reglas.regrow_days);
    }

    EXPECT_EQ(archivo.max_cows, defecto.max_cows);
    EXPECT_EQ(archivo.max_chickens, defecto.max_chickens);
    EXPECT_EQ(archivo.robin_products_per_day, defecto.robin_products_per_day);

    EXPECT_EQ(archivo.max_gold_dropped, defecto.max_gold_dropped);
    expect_same_enemy(archivo.skeleton, defecto.skeleton);
    EXPECT_EQ(archivo.skeleton_resurrection_ms, defecto.skeleton_resurrection_ms);
    expect_same_enemy(archivo.orc, defecto.orc);
    expect_same_enemy(archivo.vampire, defecto.vampire);
    expect_same_enemy(archivo.skull, defecto.skull);
    EXPECT_DOUBLE_EQ(archivo.skull_flame_speed, defecto.skull_flame_speed);
    expect_same_spikes(archivo.spikes, defecto.spikes);
    expect_same_flamethrower(archivo.flamethrower, defecto.flamethrower);
}

// Mientras la mina use enemy_config.h, el .toml tiene que tener los mismos
// valores: si se cambia uno, este test avisa que hay que cambiar el otro.
TEST(GameConfigTest, CaveValuesMatchEnemyConfig) {
    const GameConfig config = load_game_config(SERVER_TOML);
    expect_same_enemy(config.skeleton, enemy_config::SKELETON);
    EXPECT_EQ(config.skeleton_resurrection_ms, enemy_config::SKELETON_RESURRECTION_MS);
    expect_same_enemy(config.orc, enemy_config::ORC);
    expect_same_enemy(config.vampire, enemy_config::VAMPIRE);
    expect_same_enemy(config.skull, enemy_config::SKULL);
    EXPECT_DOUBLE_EQ(config.skull_flame_speed, enemy_config::SKULL_FLAME_SPEED);
    expect_same_spikes(config.spikes,
                       SpikesConfig{enemy_config::SPIKES_INACTIVE_MS,
                                    enemy_config::SPIKES_ACTIVE_MS, enemy_config::SPIKES_DAMAGE});
    expect_same_flamethrower(config.flamethrower,
                             FlamethrowerConfig{enemy_config::FLAMETHROWER_INACTIVE_MS,
                                                enemy_config::FLAMETHROWER_ACTIVE_MS,
                                                enemy_config::FLAMETHROWER_FLAME_SPEED,
                                                enemy_config::FLAMETHROWER_DAMAGE,
                                                enemy_config::FLAMETHROWER_SHOT_INTERVAL_MS});
}

// La velocidad elige cuántos ms dura cada minuto del juego.
TEST(GameConfigTest, DaySpeedPicksItsMilliseconds) {
    const ModifiedConfig rapido("velocidad = \"medio\"", "velocidad = \"rapido\"");
    EXPECT_EQ(load_game_config(rapido.path()).ms_per_minute, 350);
}

TEST(GameConfigTest, UnknownDaySpeedIsAnError) {
    const ModifiedConfig turbo("velocidad = \"medio\"", "velocidad = \"turbo\"");
    EXPECT_NE(load_error(turbo.path()).find("tiempo.velocidad"), std::string::npos);
}

// Si falta una clave, el error dice cuál.
TEST(GameConfigTest, MissingKeySaysWhichOne) {
    const ModifiedConfig sin_vida("vida = 100\n", "");
    EXPECT_NE(load_error(sin_vida.path()).find("jugador.vida"), std::string::npos);
}

TEST(GameConfigTest, InvalidValuesAreErrors) {
    const ModifiedConfig negativa("vida = 100\n", "vida = -5\n");
    EXPECT_NE(load_error(negativa.path()).find("jugador.vida"), std::string::npos);

    const ModifiedConfig texto("max_jugadores = 4", "max_jugadores = \"cuatro\"");
    EXPECT_NE(load_error(texto.path()).find("partida.max_jugadores"), std::string::npos);
}

TEST(GameConfigTest, MissingFileIsAnError) {
    EXPECT_FALSE(load_error("/no/existe/server.toml").empty());
}

// --- La partida usa los valores de la config ---

TEST(GameConfigTest, PlayersStartWithTheConfiguredStats) {
    GameConfig config;
    config.player.max_health = 250;
    config.player.max_energy = 40;
    Game game{"test", 1, test_map(), config};
    game.add_player(1);
    EXPECT_EQ(game.get_status(1).max_health, 250);
    EXPECT_EQ(game.get_status(1).max_energy, 40);
}

TEST(GameConfigTest, ActionsSpendTheConfiguredEnergy) {
    GameConfig config;
    config.energy.till = 7;
    Game game{"test", 1, test_map(), config};
    Market market{game};
    ActionHandler acciones{game, market};
    game.add_player(1);
    const int antes = game.get_status(1).energy;
    acciones.use_item(1, {2, {SPAWN_X + 1, SPAWN_Y}});  // La pala, al lado.
    EXPECT_EQ(game.get_status(1).energy, antes - 7);
}

TEST(GameConfigTest, FarmUsesTheConfiguredAnimalLimit) {
    GameConfig config;
    config.max_cows = 1;
    Game game{"test", 1, test_map(), config};
    EXPECT_TRUE(game.get_farm().can_add_cow());
    game.get_farm().add_cow();
    EXPECT_FALSE(game.get_farm().can_add_cow());
}
