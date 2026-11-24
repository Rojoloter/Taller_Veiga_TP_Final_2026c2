#ifndef DONATION_SET_H
#define DONATION_SET_H

#include <map>
#include <optional>

#include "../inventory/item.h"

class DonationSet {
    std::map<ItemType, int> required_items;
    std::map<ItemType, int> donated_items;
    std::optional<CropQuality> minimum_quality;

public:
    explicit DonationSet(const std::map<ItemType, int>& required_items,
                         std::optional<CropQuality> minimum_quality = std::nullopt);

    // Registra una donación válida para este set
    void donate(const Item& item, int quantity);

    // Devuelve cuantas unidades faltan de un producto para completar el requisito
    int get_remaining_quantity(ItemType type) const;

    // Indica si se cumplieron todos los requisitos
    bool is_complete() const;

    // Da por donado todo lo que pide (para el cheat de completar sets)
    void complete();
};

#endif
