#ifndef ANIMAL_PRODUCT_H
#define ANIMAL_PRODUCT_H


enum class AnimalProductType {
    MILK,
    EGG
};

struct AnimalProduct {
    AnimalProductType type;
    int quantity;

    int get_sell_price() const;
};


#endif
