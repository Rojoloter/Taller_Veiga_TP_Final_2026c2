#ifndef CHICKEN_H
#define CHICKEN_H

#include <cstdint>

#include "animal.h"


class Chicken: public Animal {
    static constexpr int MINUTES_PER_DAY = 1200;
    static constexpr int BASE_GOLD_PRICE = 20;

    int time_since_last_production;
    int available_eggs;

public:
    // Un animal nuevo, con su id y la baldosa de la granja donde vive.
    Chicken(uint16_t id, Position posicion);

    // Avanza el tiempo en minutos del juego para que se produzcan huevos automaticamente
    void add_time(int time);

    // Devuelve la cantidad de huevos disponibles
    int get_available_eggs() const;

    // Retira todos los huevos disponibles y devuelve la cantidad retirada
    int collect_eggs();

    // Devuelve el precio de venta de la gallina
    static int get_sell_price();

    // Deshabilito copia
    Chicken(const Chicken&) = delete;
    Chicken& operator=(const Chicken&) = delete;

    // Habilito movimiento
    Chicken(Chicken&&) noexcept = default;
    Chicken& operator=(Chicken&&) noexcept = default;
};


#endif
