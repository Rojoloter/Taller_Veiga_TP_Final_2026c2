#include "../common/map/map_file.h"

#include <cstdio>
#include <stdexcept>
#include <string>

#include <gtest/gtest.h>

#include "../common/map/map.h"

namespace {

Map sample_map() {
    Map map{"Mundo",
            Zone(ZoneKind::FARM, 10, 10),
            Zone(ZoneKind::TOWN, 5, 2),
            {Zone(ZoneKind::CAVE, 3, 3), Zone(ZoneKind::CAVE, 2, 2)}};
    map.farm.set_ground(9, 9, GroundType::WATER);
    map.farm.add_object({ObjectType::CABIN, 1, 1});
    map.town.add_object({ObjectType::PIERRE, 4, 0});
    map.cave[1].add_object({ObjectType::STAIRS, 0, 0});
    return map;
}

}  // namespace

// Como Map no tiene operator==, se compara su JSON: si ida y vuelta da el mismo
// texto, no se perdió nada.
TEST(MapFileTest, JsonRoundTrip) {
    const Map original = sample_map();
    const Map loaded = json_to_map(map_to_json(original));

    EXPECT_EQ(map_to_json(loaded), map_to_json(original));
    EXPECT_EQ(loaded.farm.get_ground(9, 9), GroundType::WATER);
    EXPECT_EQ(loaded.cave.size(), 2u);
}

TEST(MapFileTest, FileRoundTrip) {
    const std::string path = "map_file_test.json";
    const Map original = sample_map();

    save_map(original, path);
    const Map loaded = load_map(path);
    std::remove(path.c_str());

    EXPECT_EQ(map_to_json(loaded), map_to_json(original));
}

TEST(MapFileTest, UnknownObjectTypeThrows) {
    std::string text = map_to_json(sample_map());
    text.replace(text.find("\"cabin\""), 7, "\"castle\"");
    EXPECT_THROW(json_to_map(text), std::invalid_argument);
}

TEST(MapFileTest, MissingFieldThrows) {
    EXPECT_THROW(json_to_map(R"({"version": 1, "name": "x"})"), std::exception);
}

TEST(MapFileTest, InvalidJsonThrows) {
    EXPECT_THROW(json_to_map("esto no es json"), std::exception);
}

TEST(MapFileTest, MissingFileThrows) {
    EXPECT_THROW(load_map("no_existe.json"), std::runtime_error);
}
