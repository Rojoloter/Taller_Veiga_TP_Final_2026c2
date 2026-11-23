#include "game_config.h"

#include <limits>
#include <optional>
#include <string>

#include <toml++/toml.hpp>

namespace {

// Lee las claves de server.toml y dice cuál falta o está mal.
class Reader {
    const toml::table& tabla;

    [[noreturn]] static void fail(const std::string& clave, const std::string& problema) {
        throw ConfigError("server.toml: '" + clave + "' " + problema);
    }

    const toml::node& node(const std::string& clave) const {
        const toml::node_view<const toml::node> nodo = tabla.at_path(clave);
        if (!nodo) {
            fail(clave, "no está");
        }
        return *nodo.node();
    }

public:
    explicit Reader(const toml::table& tabla): tabla(tabla) {}

    // Un entero entre minimo y maximo.
    int integer(const std::string& clave, int minimo = 0,
                int maximo = std::numeric_limits<int>::max()) const {
        const std::optional<int64_t> valor = node(clave).value_exact<int64_t>();
        if (!valor) {
            fail(clave, "tiene que ser un número entero");
        }
        if (*valor < minimo || *valor > maximo) {
            fail(clave, "tiene que estar entre " + std::to_string(minimo) + " y " +
                                std::to_string(maximo));
        }
        return static_cast<int>(*valor);
    }

    // Un número (entero o con coma) mayor a cero.
    double positive(const std::string& clave) const {
        const std::optional<double> valor = node(clave).value<double>();
        if (!valor) {
            fail(clave, "tiene que ser un número");
        }
        if (*valor <= 0) {
            fail(clave, "tiene que ser mayor a 0");
        }
        return *valor;
    }

    std::string text(const std::string& clave) const {
        const std::optional<std::string> valor = node(clave).value<std::string>();
        if (!valor) {
            fail(clave, "tiene que ser un texto entre comillas");
        }
        return *valor;
    }

    // Una tabla de precios: cada clave de `nombres` es un objeto.
    std::map<ItemType, int> prices(const std::string& seccion,
                                   const std::map<std::string, ItemType>& nombres) const {
        std::map<ItemType, int> precios;
        for (const auto& [nombre, tipo]: nombres) {
            precios[tipo] = integer(seccion + "." + nombre);
        }
        return precios;
    }

    EnemyStats enemy(const std::string& seccion) const {
        return EnemyStats{integer(seccion + ".dano"), integer(seccion + ".vida", 1),
                          positive(seccion + ".velocidad"), positive(seccion + ".alcance"),
                          integer(seccion + ".intervalo_ataque_ms", 1)};
    }


    CropRules crop(const std::string& nombre, int precio, bool vuelve_a_dar) const {
        const std::string seccion = "cultivos." + nombre;
        CropRules reglas{integer(seccion + ".dias_para_cosechar", 1),
                         integer(seccion + ".riegos_por_dia", 1), precio};
        if (vuelve_a_dar) {
            reglas.regrow_days = integer(seccion + ".dias_para_volver_a_dar", 1);
        }
        return reglas;
    }
};

// El protocolo identifica a cada jugador con un byte.
constexpr int MAX_JUGADORES_PROTOCOLO = 255;

}  // namespace

GameConfig load_game_config(const std::string& ruta) {
    toml::table tabla;
    try {
        tabla = toml::parse_file(ruta);
    } catch (const toml::parse_error& e) {
        throw ConfigError("server.toml no se pudo leer (" + ruta +
                          "): " + std::string(e.description()));
    }
    const Reader leer(tabla);
    GameConfig config;

    // [partida]
    config.max_players =
            static_cast<uint8_t>(leer.integer("partida.max_jugadores", 1, MAX_JUGADORES_PROTOCOLO));
    config.max_initial_gold = leer.integer("partida.oro_inicial_maximo");

    // [tiempo]
    const std::string velocidad = leer.text("tiempo.velocidad");
    if (velocidad != "lento" && velocidad != "medio" && velocidad != "rapido") {
        throw ConfigError("server.toml: 'tiempo.velocidad' tiene que ser \"lento\", \"medio\" o "
                          "\"rapido\"");
    }
    config.ms_per_minute = leer.integer("tiempo.ms_por_minuto." + velocidad, 1);

    // [jugador] y [energia]
    config.energy = EnergyCosts{leer.integer("energia.arar"),
                                leer.integer("energia.regar"),
                                leer.integer("energia.plantar"),
                                leer.integer("energia.cosechar"),
                                leer.integer("energia.recolectar_animal"),
                                leer.integer("energia.colocar_mueble"),
                                leer.integer("energia.hablar_comerciante"),
                                leer.integer("energia.atacar"),
                                leer.integer("energia.picar")};
    config.player = PlayerStats{leer.integer("jugador.vida", 1),
                                leer.integer("jugador.energia", 1),
                                leer.positive("jugador.velocidad"),
                                leer.integer("jugador.dano_espada"),
                                leer.positive("jugador.alcance_espada"),
                                leer.integer("jugador.intervalo_ataque_ms", 1),
                                config.energy.attack,
                                config.energy.mine,
                                config.energy.place_furniture,
                                config.energy.collect_from_animal};

    // [precios]
    config.seed_prices =
            leer.prices("precios.semillas", {{"frutilla", ItemType::STRAWBERRY_SEED},
                                             {"cebolla_de_verdeo", ItemType::GREEN_ONION_SEED},
                                             {"papa", ItemType::POTATO_SEED},
                                             {"calabaza", ItemType::PUMPKIN_SEED}});
    config.crop_prices =
            leer.prices("precios.cultivos", {{"frutilla", ItemType::STRAWBERRY},
                                             {"cebolla_de_verdeo", ItemType::GREEN_ONION},
                                             {"papa", ItemType::POTATO},
                                             {"calabaza", ItemType::PUMPKIN}});
    config.animal_product_prices = leer.prices(
            "precios.productos_animales", {{"leche", ItemType::MILK}, {"huevo", ItemType::EGG}});
    config.mineral_prices =
            leer.prices("precios.minerales", {{"carbon", ItemType::COAL},
                                              {"lapislazuli", ItemType::LAPIS_LAZULI},
                                              {"plata", ItemType::SILVER},
                                              {"oro", ItemType::GOLD}});
    config.furniture_prices = leer.prices("precios.muebles", {{"cofre", ItemType::CHEST},
                                                              {"silla", ItemType::CHAIR},
                                                              {"mesa", ItemType::TABLE},
                                                              {"lampara", ItemType::LAMP},
                                                              {"alfombra", ItemType::RUG},
                                                              {"planta", ItemType::PLANT},
                                                              {"biblioteca", ItemType::BOOKCASE},
                                                              {"cuadro", ItemType::PAINTING}});
    config.cow_prices = AnimalPrices{leer.integer("precios.animales.vaca.compra"),
                                     leer.integer("precios.animales.vaca.venta")};
    config.chicken_prices = AnimalPrices{leer.integer("precios.animales.gallina.compra"),
                                         leer.integer("precios.animales.gallina.venta")};

    // [calidad]
    config.quality_multipliers = {{CropQuality::BASE, leer.positive("calidad.base")},
                                  {CropQuality::GOOD, leer.positive("calidad.bueno")},
                                  {CropQuality::EXCELLENT, leer.positive("calidad.excelente")},
                                  {CropQuality::INCREDIBLE, leer.positive("calidad.increible")},
                                  {CropQuality::PERFECT, leer.positive("calidad.perfecta")}};

    // [cultivos]
    const auto& precio = config.crop_prices;
    config.crops = {
            {CropType::STRAWBERRY, leer.crop("frutilla", precio.at(ItemType::STRAWBERRY), true)},
            {CropType::GREEN_ONION,
             leer.crop("cebolla_de_verdeo", precio.at(ItemType::GREEN_ONION), false)},
            {CropType::POTATO, leer.crop("papa", precio.at(ItemType::POTATO), false)},
            {CropType::PUMPKIN, leer.crop("calabaza", precio.at(ItemType::PUMPKIN), false)}};

    // [animales] y [mercado]
    config.max_cows = leer.integer("animales.max_vacas");
    config.max_chickens = leer.integer("animales.max_gallinas");
    config.robin_products_per_day = leer.integer("mercado.productos_robin_por_dia", 1,
                                                 static_cast<int>(config.furniture_prices.size()));

    // [enemigos]
    config.max_gold_dropped = leer.integer("enemigos.oro_maximo_al_morir");
    config.skeleton = leer.enemy("enemigos.esqueleto");
    config.skeleton_resurrection_ms = leer.integer("enemigos.esqueleto.revive_ms", 1);
    config.orc = leer.enemy("enemigos.orco");
    config.vampire = leer.enemy("enemigos.vampiros");
    // La calavera: vida y velocidad fijas (no se puede matar ni se mueve).
    config.skull = EnemyStats{leer.integer("enemigos.calavera.dano"), 1, 1.0,
                              leer.positive("enemigos.calavera.alcance"),
                              leer.integer("enemigos.calavera.intervalo_ataque_ms", 1)};
    config.skull_flame_speed = leer.positive("enemigos.calavera.velocidad_llama");

    // [trampas]
    config.spikes = SpikesConfig{leer.integer("trampas.pinches.inactivos_ms", 1),
                                 leer.integer("trampas.pinches.activos_ms", 1),
                                 leer.integer("trampas.pinches.dano")};
    config.flamethrower =
            FlamethrowerConfig{leer.integer("trampas.lanzallamas.inactivo_ms", 1),
                               leer.integer("trampas.lanzallamas.activo_ms", 1),
                               leer.positive("trampas.lanzallamas.velocidad_llama"),
                               leer.integer("trampas.lanzallamas.dano"),
                               leer.integer("trampas.lanzallamas.intervalo_disparo_ms", 1)};
    return config;
}

CaveConfig GameConfig::cave() const {
    const auto with_gold = [this](EnemyStats stats) {
        stats.max_gold_dropped = max_gold_dropped;
        return stats;
    };
    return CaveConfig{with_gold(skeleton), skeleton_resurrection_ms, with_gold(orc),
                      with_gold(vampire),  with_gold(skull),         skull_flame_speed,
                      spikes,              flamethrower};
}
