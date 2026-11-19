#include "chat_box.h"

#include <algorithm>

void ChatBox::open() { abierto = true; }

void ChatBox::close() {
    abierto = false;
    texto.clear();
}

void ChatBox::type(const std::string& caracteres) {
    if (texto.size() + caracteres.size() <= MAX_LARGO) {
        texto += caracteres;
    }
}

void ChatBox::erase() {
    // En UTF-8 los bytes de continuación de un caracter empiezan con 10xxxxxx.
    while (!texto.empty() && (static_cast<unsigned char>(texto.back()) & 0xC0) == 0x80) {
        texto.pop_back();
    }
    if (!texto.empty()) {
        texto.pop_back();
    }
}

std::optional<std::string> ChatBox::submit() {
    const bool vacio = texto.find_first_not_of(" \t") == std::string::npos;
    std::optional<std::string> enviado;
    if (!vacio) {
        enviado = texto;
    }
    close();
    return enviado;
}

void ChatBox::sync(size_t cantidad, uint32_t ahora) {
    if (llegadas.size() < cantidad) {
        llegadas.resize(cantidad, ahora);
    }
}

std::vector<size_t> ChatBox::visible_messages(uint32_t ahora) const {
    const size_t desde =
            llegadas.size() > MENSAJES_VISIBLES ? llegadas.size() - MENSAJES_VISIBLES : 0;
    std::vector<size_t> visibles;
    for (size_t i = desde; i < llegadas.size(); ++i) {
        if (abierto || ahora - llegadas[i] < DURACION_MENSAJE_MS) {
            visibles.push_back(i);
        }
    }
    return visibles;
}

std::string ChatBox::format(const ChatMessageEvent& mensaje) {
    switch (mensaje.kind) {
        case ChatKind::PUBLIC:
        case ChatKind::MERCHANT:
            return mensaje.from + ": " + mensaje.text;
        case ChatKind::PRIVATE:
            return "[privado] " + mensaje.from + ": " + mensaje.text;
        case ChatKind::SYSTEM:
            return mensaje.text;
    }
    return mensaje.text;
}
