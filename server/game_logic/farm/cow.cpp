#include "cow.h"

#include "../../server_error.h"

Cow::Cow(uint16_t id, Position posicion): Animal(id, posicion), time_since_last_production(0) {}

Cow::Cow(const CowSaveData& data):
        Animal(data.id, data.position),
        time_since_last_production(data.time_since_last_production) {
    if (time_since_last_production < 0 || time_since_last_production > MINUTES_PER_DAY * 2) {
        throw InvalidTimeError();
    }
}

bool Cow::is_ready_to_milk() const { return time_since_last_production >= MINUTES_PER_DAY * 2; }

void Cow::add_time(int time) {
    if (time < 0) {
        throw InvalidTimeError();
    }
    if (time_since_last_production + time > MINUTES_PER_DAY * 2) {
        time_since_last_production = MINUTES_PER_DAY * 2;
    } else {
        time_since_last_production += time;
    }
}

int Cow::collect_milk() {
    if (is_ready_to_milk()) {
        time_since_last_production = 0;
        return 1;
    }
    return 0;
}

int Cow::get_sell_price() { return BASE_GOLD_PRICE; }

CowSaveData Cow::get_save_data() const {
    return CowSaveData{.id = get_id(),
                       .position = get_position(),
                       .time_since_last_production = time_since_last_production};
}
