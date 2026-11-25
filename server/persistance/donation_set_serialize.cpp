#include "donation_set_serialize.h"

#include "../server_error.h"

int DonationSetSerializer::read_integer(const nlohmann::json& value) {
    if (!value.is_number_integer()) {
        throw InvalidItemError();
    }
    return value.get<int>();
}

nlohmann::json DonationSetSerializer::to_json(const DonationSetSaveData& data) {
    nlohmann::json items = nlohmann::json::array();
    for (const auto& requirement : data.required_items) {
        items.push_back({
            {"type", static_cast<int>(requirement.first)},
            {"required", requirement.second},
            {"donated", data.donated_items.at(requirement.first)}
        });
    }
    nlohmann::json minimum_quality = nullptr;
    if (data.minimum_quality.has_value()) {
        minimum_quality = static_cast<int>(data.minimum_quality.value());
    }
    return {
        {"items", items},
        {"minimum_quality", minimum_quality}
    };
}

DonationSetSaveData DonationSetSerializer::from_json(const nlohmann::json& json) {
    const auto& items = json.at("items");
    if (!items.is_array()) {
        throw InvalidItemError();
    }
    DonationSetSaveData data{
        .required_items = {},
        .donated_items = {},
        .minimum_quality = std::nullopt
    };
    for (const auto& item : items) {
        const int type = read_integer(item.at("type"));
        if (type <= static_cast<int>(ItemType::NONE) || type > static_cast<int>(ItemType::PAINTING)) {
            throw InvalidItemError();
        }
        const ItemType item_type = static_cast<ItemType>(type);
        if (data.required_items.count(item_type)) {
            throw InvalidItemError();
        }
        const int required = read_integer(item.at("required"));
        const int donated = read_integer(item.at("donated"));
        data.required_items.emplace(item_type, required);
        data.donated_items.emplace(item_type, donated);
    }
    const auto& quality = json.at("minimum_quality");
    if (!quality.is_null()) {
        const int value = read_integer(quality);
        if (value < static_cast<int>(CropQuality::BASE) || value > static_cast<int>(CropQuality::PERFECT)) {
            throw InvalidCropError();
        }
        data.minimum_quality = static_cast<CropQuality>(value);
    }
    return data;
}
