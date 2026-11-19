#ifndef TEXTURE_CACHE_H
#define TEXTURE_CACHE_H

#include <map>
#include <string>

#include <SDL2pp/SDL2pp.hh>

// Texturas de los assets, cargadas la primera vez que se piden: cada archivo
// se lee del disco una sola vez, y los que nunca se usan no se cargan.
class TextureCache {
    SDL2pp::Renderer& renderer;
    std::map<std::string, SDL2pp::Texture> texturas;

public:
    explicit TextureCache(SDL2pp::Renderer& renderer);

    // La textura de `archivo` (relativo a la carpeta de assets). Lanza
    // std::runtime_error si el archivo no existe.
    SDL2pp::Texture& get(const std::string& archivo);

    TextureCache(const TextureCache&) = delete;
    TextureCache& operator=(const TextureCache&) = delete;
};

#endif
