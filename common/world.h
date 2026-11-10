#ifndef WORLD_H
#define WORLD_H

#include <string>
#include <vector>
#include <unordered_map> 

struct rect {
    int x;
    int y;
    int width;
    int height;
};
struct tilesetref
{
    std::string imagePath;
    int imageWidth;
    int imageHeight;
    int margin;
};
struct tilelayer{
    std::string name;
    int width;
    int height;
    std::vector<int> tiles;
};

struct mapobject{
    int id;
    std::string name;
    std::string type;
    rect bounds;
    std::unordered_map<std::string,std::string> propierties;
};
struct MapData{
    std::string name;
    int width;
    int height;
    int tileWeight;
    int tileHeight;
    std::vector <tilesetref> tilesets;
    std::vector <tilelayer> layers;
    std::vector <mapobject> objects;
};

#endif