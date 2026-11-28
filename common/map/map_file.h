#ifndef MAP_FILE_H
#define MAP_FILE_H

#include <string>

#include "map.h"

// Convierte un mapa a JSON y viceversa
std::string map_to_json(const Map& map);
Map json_to_map(const std::string& text);

void save_map(const Map& map, const std::string& path);
Map load_map(const std::string& path);

#endif
