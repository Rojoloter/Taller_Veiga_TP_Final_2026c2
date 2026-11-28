#ifndef ANIMAL_SAVE_DATA_H
#define ANIMAL_SAVE_DATA_H

#include <cstdint>

#include "../../common/messages/types.h"

struct ChickenSaveData {
    uint16_t id;
    Position position;
    int time_since_last_production;
    int available_eggs;
};

struct CowSaveData {
    uint16_t id;
    Position position;
    int time_since_last_production;
};

#endif
