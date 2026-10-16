#ifndef IO_THREAD_H
#define IO_THREAD_H

#include <functional>
#include <stdexcept>
#include <utility>

#include "queue.h"
#include "thread.h"

//Comunicacion asincronica entre un hilo de recepcion y otro de envio, con una cola intermedia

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
        } catch (...) {
            // Falló el envío (ej: el otro extremo se desconectó). Cerramos
            // la cola para que quien la llena se entere por ClosedQueue en
            // vez de seguir empujando a una cola que ya nadie lee.
            close_queue();
            throw;
        }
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
    using TryReceive = std::function<bool(T&)>;

    Receiver(Queue<T>& queue, TryReceive try_receive):
        queue(queue), try_receive(std::move(try_receive)) {}

    void run() override {
        T msg{};
        while (should_keep_running() && try_receive(msg)) {
            queue.push(msg);
        }
    }

private:
    Queue<T>& queue;
    TryReceive try_receive;
};

#endif
