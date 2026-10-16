#ifndef IO_THREAD_H
#define IO_THREAD_H

#include <functional>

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
        }
    }

    void stop() override {
        Thread::stop();
        queue.close();
    }

private:
    Queue<T>& queue;
    Send send;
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
