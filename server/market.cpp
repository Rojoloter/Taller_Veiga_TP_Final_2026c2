#include "market.h"

#include <algorithm>
#include <cstdlib>
#include <optional>
#include <sstream>
#include <utility>

#include "server_error.h"

namespace {

// Distancia máxima para hablar con un comerciante.
constexpr int MAX_REACH = 1;
// Energía que gasta hablar con un comerciante (saludar o comerciar). TODO: ponerlo en el .toml
// Tope de unidades por comando, para no aceptar cantidades absurdas.
constexpr int MAX_QUANTITY = 500;

const char* const COW = "vaca";
const char* const CHICKEN = "gallina";

// Cómo se llama cada producto en los comandos.
const std::map<std::string, ItemType> PRODUCTS = {
        {"semilla_frutilla", ItemType::STRAWBERRY_SEED},
        {"semilla_cebolla", ItemType::GREEN_ONION_SEED},
        {"semilla_papa", ItemType::POTATO_SEED},
        {"semilla_calabaza", ItemType::PUMPKIN_SEED},
        {"frutilla", ItemType::STRAWBERRY},
        {"cebolla", ItemType::GREEN_ONION},
        {"papa", ItemType::POTATO},
        {"calabaza", ItemType::PUMPKIN},
        {"leche", ItemType::MILK},
        {"huevo", ItemType::EGG},
        {"orbe_carbon", ItemType::COAL},
        {"orbe_lapislazuli", ItemType::LAPIS_LAZULI},
        {"orbe_plata", ItemType::SILVER},
        {"orbe_oro", ItemType::GOLD},
        {"cofre", ItemType::CHEST},
        {"silla", ItemType::CHAIR},
        {"mesa", ItemType::TABLE},
        {"lampara", ItemType::LAMP},
        {"alfombra", ItemType::RUG},
        {"planta", ItemType::PLANT},
        {"biblioteca", ItemType::BOOKCASE},
        {"cuadro", ItemType::PAINTING},
};

// Traducciones de nombre a producto y producto a nombre
std::optional<ItemType> product_type(const std::string& name) {
    const auto it = PRODUCTS.find(name);
    if (it == PRODUCTS.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::string product_name(ItemType type) {
    for (const auto& [name, product]: PRODUCTS) {
        if (product == type) {
            return name;
        }
    }
    return "?";
}

// Los precios salen de server.toml ([precios]).
std::map<ItemType, int> pierre_sells(const GameConfig& config) { return config.seed_prices; }

std::map<ItemType, int> pierre_buys(const GameConfig& config) {
    std::map<ItemType, int> precios = config.crop_prices;
    precios.insert(config.animal_product_prices.begin(), config.animal_product_prices.end());
    return precios;
}

std::map<ItemType, int> clint_buys(const GameConfig& config) { return config.mineral_prices; }

std::map<ItemType, int> robin_sells(const GameConfig& config) { return config.furniture_prices; }

std::string merchant_name(ObjectType merchant) {
    switch (merchant) {
        case ObjectType::PIERRE:
            return "Pierre";
        case ObjectType::CLINT:
            return "Clint";
        case ObjectType::MARNIE:
            return "Marnie";
        case ObjectType::ROBIN:
            return "Robin";
        default:
            return "";
    }
}

std::vector<TargetedEvent> answer(PlayerId id, ObjectType merchant, std::string text) {
    return {to_player(
            id, ChatMessageEvent{ChatKind::MERCHANT, merchant_name(merchant), std::move(text)})};
}

std::vector<TargetedEvent> system_answer(PlayerId id, std::string text) {
    return {to_player(id, ChatMessageEvent{ChatKind::SYSTEM, "", std::move(text)})};
}

// Arma el texto del catálogo a partir de un mapa de precios
std::string price_list(const std::map<ItemType, int>& prices) {
    std::string text;
    for (const auto& [type, price]: prices) {
        if (!text.empty()) {
            text += ", ";
        }
        text += product_name(type) + " " + std::to_string(price);
    }
    return text;
}

struct Order {
    std::string product;
    int quantity;
};

std::optional<Order> parse_order(const std::string& args) {
    std::istringstream input(args);
    Order order{"", 1};
    if (!(input >> order.product)) {
        return std::nullopt;
    }
    std::string amount;
    if (input >> amount) {
        try {
            size_t used = 0;
            order.quantity = std::stoi(amount, &used);
            if (used != amount.size()) {
                return std::nullopt;
            }
        } catch (const std::exception&) {
            return std::nullopt;
        }
    }
    if (order.quantity <= 0 || order.quantity > MAX_QUANTITY) {
        return std::nullopt;
    }
    return order;
}

}  // namespace

Market::Market(Game& game):
        game(game),
        pierre(ShopCatalog(pierre_sells(game.get_config())),
               ShopCatalog(pierre_buys(game.get_config())), game.get_config().quality_multipliers),
        clint(ShopCatalog(std::map<ItemType, int>{}), ShopCatalog(clint_buys(game.get_config())),
              game.get_config().quality_multipliers),
        marnie(game.get_config().cow_prices, game.get_config().chicken_prices),
        robin(robin_sells(game.get_config()), game.get_config().robin_products_per_day) {}

bool Market::is_merchant(ObjectType type) {
    return type == ObjectType::PIERRE || type == ObjectType::CLINT || type == ObjectType::MARNIE ||
           type == ObjectType::ROBIN;
}

std::optional<ItemType> Market::product_named(const std::string& name) {
    return product_type(name);
}

std::string Market::name_of_product(ItemType type) { return product_name(type); }

bool Market::is_market_command(const std::string& command) {
    return command == "consultar_catalogo" || command == "comprar" || command == "vender";
}

int Market::current_day() const { return std::max(1, static_cast<int>(game.get_time().day)); }

bool Market::is_near(PlayerId id, ObjectType merchant) const {
    const Zone& zone = game.get_player_zone(id);
    if (zone.get_kind() != ZoneKind::TOWN) {
        return false;
    }
    const std::optional<MapObject> object = zone.find_object(merchant);
    if (!object) {
        return false;
    }
    // El comerciante ocupa varias baldosas: alcanza con estar al lado de una.
    const Position me = game.get_player_position(id);
    const ObjectSize size = object_size(merchant);
    for (int dy = 0; dy < size.height; ++dy) {
        for (int dx = 0; dx < size.width; ++dx) {
            if (std::abs(me.x - (object->x + dx)) <= MAX_REACH &&
                std::abs(me.y - (object->y + dy)) <= MAX_REACH) {
                return true;
            }
        }
    }
    return false;
}

std::vector<TargetedEvent> Market::greet(PlayerId id, ObjectType merchant) {
    if (!is_merchant(merchant) || !game.can_act(id) || !is_near(id, merchant)) {
        return {};
    }
    talking_to[id] = merchant;
    game.spend_energy(id, game.get_config().energy.talk_to_merchant);
    std::string text = "¡Hola! Soy " + merchant_name(merchant) + ".";
    switch (merchant) {
        case ObjectType::PIERRE:
        case ObjectType::MARNIE:
            text += " Comandos: /consultar_catalogo, /comprar <producto> <cantidad>, "
                    "/vender <producto> <cantidad>";
            break;
        case ObjectType::CLINT:
            text += " Te compro minerales. Comandos: /consultar_catalogo, "
                    "/vender <producto> <cantidad>";
            break;
        case ObjectType::ROBIN:
            text += " Vendo mubles y decoraciones; lo que vendo cambia cada día. Comandos: "
                    "/consultar_catalogo, /comprar <producto> <cantidad>";
            break;
        default:
            text += " Todavía estoy armando mi catálogo: ¡volvé pronto!";
            break;
    }
    std::vector<TargetedEvent> events = answer(id, merchant, text);
    events.push_back(to_player(id, game.get_status(id)));
    return events;
}

std::vector<TargetedEvent> Market::handle(PlayerId id, const std::string& command,
                                          const std::string& args) {
    const auto it = talking_to.find(id);
    if (it == talking_to.end()) {
        return system_answer(id, "Primero hablá con un comerciante: hacé clic sobre él.");
    }
    const ObjectType merchant = it->second;
    if (!is_near(id, merchant)) {
        talking_to.erase(it);
        return system_answer(id,
                             "Te alejaste de " + merchant_name(merchant) + ": volvé a hablarle.");
    }
    if (!game.can_act(id)) {
        return {};
    }
    if (command == "consultar_catalogo") {
        return catalog(id, merchant);
    }
    const std::optional<Order> order = parse_order(args);
    if (!order) {
        return answer(id, merchant,
                      "No te entendí. Probá con /" + command + " <producto> <cantidad>.");
    }
    if (command == "comprar") {
        return buy(id, merchant, order->product, order->quantity);
    }
    if (command == "vender") {
        return sell(id, merchant, order->product, order->quantity);
    }
    return {};
}

std::vector<TargetedEvent> Market::catalog(PlayerId id, ObjectType merchant) const {
    switch (merchant) {
        case ObjectType::PIERRE: {
            std::vector<TargetedEvent> events =
                    answer(id, merchant, "Vendo: " + price_list(pierre_sells(game.get_config())));
            const std::vector<TargetedEvent> buys =
                    answer(id, merchant, "Compro: " + price_list(pierre_buys(game.get_config())));
            events.insert(events.end(), buys.begin(), buys.end());
            return events;
        }
        case ObjectType::CLINT:
            return answer(id, merchant, "Compro: " + price_list(clint_buys(game.get_config())));
        case ObjectType::MARNIE:
            return answer(id, merchant,
                          std::string("Vendo: ") + COW + " " +
                                  std::to_string(marnie.get_cow_prices().buy) + ", " + CHICKEN +
                                  " " + std::to_string(marnie.get_chicken_prices().buy) +
                                  ". Compro: " + COW + " " +
                                  std::to_string(marnie.get_cow_prices().sell) + ", " + CHICKEN +
                                  " " + std::to_string(marnie.get_chicken_prices().sell));
        case ObjectType::ROBIN:
            return answer(
                    id, merchant,
                    "Hoy vendo: " +
                            price_list(robin.get_catalog_for_day(current_day()).get_products()));
        default:
            return {};
    }
}

std::vector<TargetedEvent> Market::buy(PlayerId id, ObjectType merchant, const std::string& product,
                                       int quantity) {
    if (merchant == ObjectType::MARNIE) {
        return buy_animals(id, product, quantity);
    }
    if (merchant != ObjectType::PIERRE && merchant != ObjectType::ROBIN) {
        return answer(id, merchant, "Yo no vendo nada, solo compro.");
    }
    const std::optional<ItemType> type = product_type(product);
    if (!type) {
        return answer(id, merchant, "No conozco ningún producto llamado " + product + ".");
    }
    try {
        if (merchant == ObjectType::ROBIN) {
            // El catálogo de Robin cambia cada día: la tienda se arma con el de hoy.
            const ItemShop todays_catalog(robin.get_catalog_for_day(current_day()),
                                          ShopCatalog(std::map<ItemType, int>{}));
            todays_catalog.sell_to(game.get_player(id), *type, quantity, game.has_market_bonus());
        } else {
            pierre.sell_to(game.get_player(id), *type, quantity, game.has_market_bonus());
        }
    } catch (const ProductNotOfferedError&) {
        if (merchant == ObjectType::ROBIN) {
            return answer(id, merchant, "Hoy no tengo " + product + ": volvé otro día.");
        }
        return answer(id, merchant, "No vendo " + product + ".");
    } catch (const InsufficientGoldError&) {
        return answer(id, merchant, "No te alcanza el oro para eso.");
    } catch (const std::exception&) {
        return answer(id, merchant, "No tenés lugar en el inventario.");
    }
    return transaction_done(id, merchant,
                            "¡Listo! Te vendí " + product + " x" + std::to_string(quantity) + ".");
}

std::vector<TargetedEvent> Market::sell(PlayerId id, ObjectType merchant,
                                        const std::string& product, int quantity) {
    if (merchant == ObjectType::MARNIE) {
        return sell_animals(id, product, quantity);
    }
    if (merchant == ObjectType::ROBIN) {
        return answer(id, merchant, "Yo no compro nada, solo vendo.");
    }
    const std::optional<ItemType> type = product_type(product);
    if (!type) {
        return answer(id, merchant, "No conozco ningún producto llamado " + product + ".");
    }
    const std::map<ItemType, int> prices = merchant == ObjectType::PIERRE ?
                                                   pierre_buys(game.get_config()) :
                                                   clint_buys(game.get_config());
    if (prices.count(*type) == 0) {
        return answer(id, merchant, "No compro " + product + ".");
    }
    const ItemShop& shop = merchant == ObjectType::PIERRE ? pierre : clint;
    Player& player = game.get_player(id);
    const ItemInventory& inventory = player.get_inventory();

    std::vector<int> slots;
    int available = 0;
    for (int i = 0; i < inventory.get_capacity(); ++i) {
        const std::optional<ItemStack>& stack = inventory.get_slot(i);
        if (stack && stack->item.get_type() == *type) {
            slots.push_back(i);
            available += stack->quantity;
        }
    }
    if (available < quantity) {
        return answer(id, merchant, "No tenés " + product + " x" + std::to_string(quantity) + ".");
    }
    // Primero las de menor calidad, para no perder las buenas sin querer.
    std::sort(slots.begin(), slots.end(), [&inventory](int a, int b) {
        return inventory.get_slot(a)->item.get_quality() <
               inventory.get_slot(b)->item.get_quality();
    });

    const int gold_before = player.get_gold_coins();
    int remaining = quantity;
    for (const int slot: slots) {
        if (remaining == 0) {
            break;
        }
        const int amount = std::min(remaining, inventory.get_slot(slot)->quantity);
        shop.buy_from(player, slot, amount, game.has_market_bonus());
        remaining -= amount;
    }
    const int earned = player.get_gold_coins() - gold_before;
    return transaction_done(id, merchant,
                            "¡Trato hecho! Te compré " + product + " x" + std::to_string(quantity) +
                                    " por " + std::to_string(earned) + " de oro.");
}

std::vector<TargetedEvent> Market::buy_animals(PlayerId id, const std::string& product,
                                               int quantity) {
    const bool cow = product == COW;
    if (!cow && product != CHICKEN) {
        return answer(id, ObjectType::MARNIE, "Solo vendo vacas y gallinas.");
    }
    Farm& farm = game.get_farm();
    Player& player = game.get_player(id);
    int bought = 0;
    std::string reason;
    while (bought < quantity) {
        // AnimalShop cobra aunque no haya lugar: se chequea antes.
        // TODO: pasarlo a animal shop
        if (!(cow ? farm.can_add_cow() : farm.can_add_chicken())) {
            reason = "No hay más lugar en la granja.";
            break;
        }
        try {
            if (cow) {
                marnie.sell_cow_to(player, farm, game.has_market_bonus());
            } else {
                marnie.sell_chicken_to(player, farm, game.has_market_bonus());
            }
        } catch (const InsufficientGoldError&) {
            reason = "No te alcanza el oro.";
            break;
        }
        ++bought;
    }
    if (bought == 0) {
        return answer(id, ObjectType::MARNIE, reason);
    }
    std::string text = "¡Listo! Te vendí " + product + " x" + std::to_string(bought) + ".";
    if (bought < quantity) {
        text += " " + reason;
    }
    // Aparecieron animales en la granja: los ven todos.
    std::vector<TargetedEvent> events = transaction_done(id, ObjectType::MARNIE, text);
    events.push_back(to_all(game.get_animals()));
    return events;
}

std::vector<TargetedEvent> Market::sell_animals(PlayerId id, const std::string& product,
                                                int quantity) {
    const bool cow = product == COW;
    if (!cow && product != CHICKEN) {
        return answer(id, ObjectType::MARNIE, "Solo compro vacas y gallinas.");
    }
    Farm& farm = game.get_farm();
    const int count = cow ? farm.get_cow_count() : farm.get_chicken_count();
    if (count < quantity) {
        return answer(id, ObjectType::MARNIE,
                      "En la granja no hay " + product + " x" + std::to_string(quantity) + ".");
    }
    Player& player = game.get_player(id);
    const int gold_before = player.get_gold_coins();
    for (int i = 0; i < quantity; ++i) {
        // Se lleva los últimos que llegaron.
        if (cow) {
            marnie.buy_cow_from(player, farm, farm.get_cow_count() - 1, game.has_market_bonus());
        } else {
            marnie.buy_chicken_from(player, farm, farm.get_chicken_count() - 1,
                                    game.has_market_bonus());
        }
    }
    const int earned = player.get_gold_coins() - gold_before;
    std::vector<TargetedEvent> events = transaction_done(
            id, ObjectType::MARNIE,
            "¡Trato hecho! Te compré " + product + " x" + std::to_string(quantity) + " por " +
                    std::to_string(earned) + " de oro.");
    // Se fueron animales de la granja: los ven todos.
    events.push_back(to_all(game.get_animals()));
    return events;
}

std::vector<TargetedEvent> Market::transaction_done(PlayerId id, ObjectType merchant,
                                                    const std::string& text) {
    game.spend_energy(id, game.get_config().energy.talk_to_merchant);
    std::vector<TargetedEvent> events = answer(id, merchant, text);
    events.push_back(to_player(id, InventoryUpdatedEvent{game.get_inventory(id)}));
    events.push_back(to_player(id, game.get_status(id)));
    return events;
}

void Market::remove_player(PlayerId id) { talking_to.erase(id); }
