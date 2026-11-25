#ifndef DONATION_SET_SERIALIZER_H
#define DONATION_SET_SERIALIZER_H

#include <nlohmann/json.hpp>

#include "donation_set_save_data.h"

class DonationSetSerializer {
    static int read_integer(const nlohmann::json& value);

public:
    static nlohmann::json to_json(const DonationSetSaveData& data);

    static DonationSetSaveData from_json(const nlohmann::json& json);
};

#endif
