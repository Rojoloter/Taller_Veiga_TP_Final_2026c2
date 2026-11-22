#ifndef COW_H
#define COW_H

#include <cstdint>

#include "animal.h"


class Cow: public Animal {
    static constexpr int MINUTES_PER_DAY = 1200;
    static constexpr int BASE_GOLD_PRICE = 80;

    int time_since_last_production;

public:
    // Un animal nuevo, con su id y la baldosa de la granja donde vive.
    Cow(uint16_t id, Position posicion);

    // Avisa si la vaca ya se puede ordeñar
    bool is_ready_to_milk() const;

    // Avanza el tiempo en minutos del juego para que la vaca produzca leche
    void add_time(int time);

    // Retira la leche disponible (0 o 1) y ordeña a la vaca
    int collect_milk();

    // Devuelve el precio de venta de la vaca
    static int get_sell_price();

    // Deshabilito copia
    Cow(const Cow&) = delete;
    Cow& operator=(const Cow&) = delete;

    // Habilito movimiento
    Cow(Cow&&) noexcept = default;
    Cow& operator=(Cow&&) noexcept = default;
};


#endif
