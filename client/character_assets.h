#ifndef CHARACTER_ASSETS_H
#define CHARACTER_ASSETS_H

#include <string>

// TALLER_ASSETS_DIR lo define el CMake (por defecto, la carpeta assets/ del repo).
#ifndef TALLER_ASSETS_DIR
#define TALLER_ASSETS_DIR "assets"
#endif

// Las tiras de sprites del personaje (Characters/Generic). Cada animación es una
// imagen con los frames en fila, todos del mismo tamaño. El cuerpo ("base") y cada
// peinado son capas separadas con el mismo layout: se dibujan una arriba de la otra.
namespace character_assets {

constexpr int FRAME_W = 96;
constexpr int FRAME_H = 64;

struct AnimationFiles {
    const char* folder;  // Carpeta dentro de Characters/Generic
    const char* suffix;  // <capa>_<suffix>.png
};

constexpr AnimationFiles IDLE{"IDLE", "idle_strip9"};
constexpr AnimationFiles RUN{"RUN", "run_strip8"};

// `layer` es "base" o el prefijo de un peinado (ver hair.h).
inline std::string strip_path(const AnimationFiles& anim, const std::string& layer) {
    return std::string(TALLER_ASSETS_DIR) + "/Characters/Generic/" + anim.folder + "/" + layer +
           "_" + anim.suffix + ".png";
}

}  // namespace character_assets

#endif
