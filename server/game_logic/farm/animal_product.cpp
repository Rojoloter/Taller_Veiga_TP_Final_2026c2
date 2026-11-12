#include "animal_product.h"

#include "../../server_error.h"

static constexpr int EGG_SELL_PRICE = 3;
static constexpr int MILK_SELL_PRICE = 30;

int AnimalProduct::get_sell_price() const {
    switch (type) {
        case AnimalProductType::MILK:
            return quantity * MILK_SELL_PRICE;
        case AnimalProductType::EGG:
            return quantity * EGG_SELL_PRICE;
        default:
            throw InvalidAnimalProductError();
    }
}
