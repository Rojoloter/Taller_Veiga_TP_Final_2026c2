#include "texture_cache.h"

#include <tuple>
#include <utility>

#include "../../common/resources_path.h"

TextureCache::TextureCache(SDL2pp::Renderer& renderer): renderer(renderer) {}

SDL2pp::Texture& TextureCache::get(const std::string& archivo) {
    auto it = texturas.find(archivo);
    if (it == texturas.end()) {
        it = texturas.emplace(std::piecewise_construct, std::forward_as_tuple(archivo),
                              std::forward_as_tuple(renderer, resource(archivo)))
                     .first;
    }
    return it->second;
}
