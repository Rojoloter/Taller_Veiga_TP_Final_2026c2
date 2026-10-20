#ifndef PARSER_H
#define PARSER_H
 
#include <SDL2/SDL.h>
 
#include <optional>
 
#include "../common/message.h"
 

class Parser {
public:
   
    std::optional<ClientMessage> traducir(const SDL_Event& event) const;
 
    bool es_salida(const SDL_Event& event) const;
};
 
#endif
