#ifndef CHAT_BOX_H
#define CHAT_BOX_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../../common/message.h"

// El chat de la partida: la caja donde se escribe y qué mensajes se ven.
//
// Con el chat cerrado, cada mensaje nuevo se ve un rato y después desaparece;
// con el chat abierto se ven los últimos. Los mensajes los guarda el GameState
// (llegan del server); acá solo se recuerda cuándo llegó cada uno.
//
// Es solo la lógica, sin SDL, para poder testearla. Lo dibuja ChatView.
class ChatBox {
    bool abierto = false;
    std::string texto;
    // Cuándo llegó cada mensaje (mismo orden que GameState::get_chat()).
    std::vector<uint32_t> llegadas;

public:
    // Largo máximo de un mensaje, en bytes (el server corta a este largo).
    static constexpr size_t MAX_LARGO = 200;
    static constexpr size_t MENSAJES_VISIBLES = 6;
    // Cuánto se ve un mensaje nuevo con el chat cerrado.
    static constexpr uint32_t DURACION_MENSAJE_MS = 8000;

    void open();
    // Cierra la caja y descarta lo que se estaba escribiendo.
    void close();
    bool is_open() const { return abierto; }

    // Agrega lo que se escribió (texto UTF-8), si entra en MAX_LARGO.
    void type(const std::string& caracteres);
    // Borra el último caracter (no el último byte: puede ser una ñ o un tilde).
    void erase();
    // Cierra la caja y devuelve lo escrito para mandarlo al server, o nullopt
    // si estaba vacío.
    std::optional<std::string> submit();
    const std::string& get_text() const { return texto; }

    // Registra la llegada de los mensajes nuevos: hay `cantidad` en total.
    void sync(size_t cantidad, uint32_t ahora);
    // Índices (en GameState::get_chat()) de los mensajes que se ven ahora,
    // del más viejo al más nuevo.
    std::vector<size_t> visible_messages(uint32_t ahora) const;

    // Cómo se muestra un mensaje: "nombre: texto", con "[privado]" adelante
    // si es privado, y solo el texto si es del sistema.
    static std::string format(const ChatMessageEvent& mensaje);
};

#endif
