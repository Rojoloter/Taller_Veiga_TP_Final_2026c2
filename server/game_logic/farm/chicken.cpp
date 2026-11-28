#include "chicken.h"

#include "../../server_error.h"

Chicken::Chicken(const uint16_t id, const Position position):
        Animal(id, position), time_since_last_production(0), available_eggs(0) {}

Chicken::Chicken(const ChickenSaveData& data):
        Animal(data.id, data.position),
        time_since_last_production(data.time_since_last_production),
        available_eggs(data.available_eggs) {
    if (time_since_last_production < 0 || time_since_last_production >= MINUTES_PER_DAY) {
        throw InvalidTimeError();
    }
    if (available_eggs < 0) {
        throw InvalidQuantityError();
    }
}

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

ChickenSaveData Chicken::get_save_data() const {
    return ChickenSaveData{.id = get_id(),
                           .position = get_position(),
                           .time_since_last_production = time_since_last_production,
                           .available_eggs = available_eggs};
}
