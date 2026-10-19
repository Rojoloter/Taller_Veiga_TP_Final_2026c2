#ifndef IO_THREAD_H
#define IO_THREAD_H

#include <functional>
#include <stdexcept>
#include <utility>

#include "byte_io.h"
#include "queue.h"
#include "thread.h"

// Comunicación asincrónica entre un hilo de recepción y otro de envío, con
// una cola intermedia.

template <typename T>
class Sender: public Thread {
public:
    using Send = std::function<void(const T&)>;

    Sender(Queue<T>& queue, Send send): queue(queue), send(std::move(send)) {}

    void run() override {
        try {
            while (should_keep_running()) {
                send(queue.pop());
            }
        } catch (const ClosedQueue&) {
            // La cola se cerró (por `stop()` o por quien la creó): fin
            // prolijo del hilo, no es un error.
        } catch (const ConnectionClosed&) {
            // El otro extremo se desconectó: fin normal, no es un error.
        } catch (...) {
            // Falla inesperada: cerramos la cola igual y dejamos que
            // Thread::main la informe.
            close_queue();
            throw;
        }
        // Salida normal: nadie más puede encolar para un destino que ya no
        // se va a leer.
        close_queue();
    }

    void stop() override {
        Thread::stop();
        close_queue();
    }

private:
    Queue<T>& queue;
    Send send;

    // La cola puede cerrarse desde stop(), desde run() o desde afuera, y
    // Queue::close() lanza si ya estaba cerrada: lo hacemos idempotente.
    void close_queue() {
        try {
            queue.close();
        } catch (const std::runtime_error&) {
            // Ya estaba cerrada.
        }
    }
};


template <typename T>
class Receiver: public Thread {
public:
    // Devuelve `false` si el otro extremo cerró la conexión de forma limpia.
    using TryReceive = std::function<bool(T&)>;

    // Se ejecuta una sola vez cuando el hilo termina, sin importar cómo
    // (cierre limpio, conexión caída, cola cerrada o excepción). No debe
    // lanzar. Sirve, por ejemplo, para avisarle al game loop que el cliente
    // se fue.
    using OnEnd = std::function<void()>;

    Receiver(Queue<T>& queue, TryReceive try_receive, OnEnd on_end = nullptr):
            queue(queue), try_receive(std::move(try_receive)), on_end(std::move(on_end)) {}

    void run() override {
        T msg{};
        try {
            while (should_keep_running() && try_receive(msg)) {
                queue.push(msg);
            }
        } catch (const ClosedQueue&) {
            // La cola de entrada se cerró (la partida está terminando).
        } catch (const ConnectionClosed&) {
            // El cliente se fue en medio de un mensaje.
        } catch (...) {
            finish();
            throw;
        }
        finish();
    }

private:
    Queue<T>& queue;
    TryReceive try_receive;
    OnEnd on_end;

    void finish() {
        if (on_end) {
            on_end();
        }
    }
};

#endif
