#ifndef MARKET_H
#define MARKET_H

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "common/map/map.h"
#include "common/messages/types.h"
#include "server/game_logic/game.h"
#include "server/game_logic/market/animal_shop.h"
#include "server/game_logic/market/item_shop.h"
#include "server/game_logic/market/rotating_catalog.h"

#include "server/match/targeted_event.h"

// TODO: mover las tiendas al Game cuando tengan estado del mundo (el
// catálogo del día de Robin, guardar la partida).

/*
 * El mercado del pueblo: los comerciantes y la charla de cada jugador con
 * ellos. El jugador le hace clic a un comerciante (greet) y después le manda
 * comandos por chat: /consultar_catalogo, /comprar <producto> <cantidad> y
 * /vender <producto> <cantidad>.
 *
 * Usa las tiendas de game_logic/market: acá solo se decide con quién habla
 * cada uno, se traducen los nombres de los productos y se arman las respuestas.
 * */
class Market {
    Game& game;
    ItemShop pierre;  // vende semillas; compra cultivos y productos animales
    ItemShop clint;   // compra minerales
    AnimalShop marnie;
    RotatingCatalog robin;
    // Con qué comerciante está hablando cada jugador (el último al que le hizo clic).
    std::map<PlayerId, ObjectType> talking_to;

    int current_day() const;
    // Si el jugador está en el pueblo, al lado del comerciante.
    bool is_near(PlayerId id, ObjectType merchant) const;

    std::vector<TargetedEvent> catalog(PlayerId id, ObjectType merchant) const;
    // El jugador le compra al comerciante.
    std::vector<TargetedEvent> buy(PlayerId id, ObjectType merchant, const std::string& product,
                                   int quantity);
    // El jugador le vende al comerciante.
    std::vector<TargetedEvent> sell(PlayerId id, ObjectType merchant, const std::string& product,
                                    int quantity);
    std::vector<TargetedEvent> buy_animals(PlayerId id, const std::string& product, int quantity);
    std::vector<TargetedEvent> sell_animals(PlayerId id, const std::string& product, int quantity);

    // Actualizacion del estado del jugador despues de una transaccion.
    std::vector<TargetedEvent> transaction_done(PlayerId id, ObjectType merchant,
                                                const std::string& text);

public:
    explicit Market(Game& game);

    static bool is_merchant(ObjectType type);
    // Si el /comando es del mercado (consultar_catalogo, comprar, vender).
    static bool is_market_command(const std::string& command);

    // El producto que tiene ese nombre en los comandos ("papa", "orbe_plata"...),
    // o nullopt si no hay ninguno. Lo usa también el centro comunitario.
    static std::optional<ItemType> product_named(const std::string& name);
    // Al revés: cómo se escribe un producto en los comandos ("orbe_plata").
    static std::string name_of_product(ItemType type);

    // Clic sobre un comerciante: lo saluda y le dice los comandos. Vacío si está lejos o no puede
    // actuar.
    std::vector<TargetedEvent> greet(PlayerId id, ObjectType merchant);

    // Un /comando del mercado, con el comerciante con el que está hablando.
    std::vector<TargetedEvent> handle(PlayerId id, const std::string& command,
                                      const std::string& args);

    void remove_player(PlayerId id);

    Market(const Market&) = delete;
    Market& operator=(const Market&) = delete;
};

#endif
