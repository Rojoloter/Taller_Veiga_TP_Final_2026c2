#include "crop_factory.h"

#include "green_onion.h"
#include "potato.h"
#include "pumpkin.h"
#include "strawberry.h"

std::unique_ptr<Crop> make_crop(CropType type) {
    switch (type) {
        case CropType::STRAWBERRY:
            return std::make_unique<Strawberry>();
        case CropType::GREEN_ONION:
            return std::make_unique<GreenOnion>();
        case CropType::POTATO:
            return std::make_unique<Potato>();
        case CropType::PUMPKIN:
            return std::make_unique<Pumpkin>();
    }
    return nullptr;
}
