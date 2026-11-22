#include "chicken.h"

#include "../../server_error.h"

Chicken::Chicken(uint16_t id, Position posicion):
        Animal(id, posicion), time_since_last_production(0), available_eggs(0) {}

void Chicken::add_time(int time) {
    if (time < 0) {
        throw InvalidTimeError();
    }
    const int total_time = time_since_last_production + time;
    const int new_eggs = total_time / MINUTES_PER_DAY;
    available_eggs += new_eggs;
    time_since_last_production = total_time % MINUTES_PER_DAY;
}

int Chicken::get_available_eggs() const { return available_eggs; }

int Chicken::collect_eggs() {
    const int eggs = available_eggs;
    available_eggs = 0;
    return eggs;
}

int Chicken::get_sell_price() { return BASE_GOLD_PRICE; }
