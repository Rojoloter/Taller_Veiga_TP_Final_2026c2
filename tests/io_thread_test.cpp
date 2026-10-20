#include "common/io_thread.h"

#include <gtest/gtest.h>
#include <sys/socket.h>

#include "common/byte_io.h"
#include "common/io_thread.h"
#include "common/message.h"
#include "common/protocol.h"
#include "common/socket.h"

namespace {

const char* kTestPort = "18097";

}  // namespace

// Reproduce en miniatura el pipeline del diagrama: algo (acá, el test)
// empuja un MoveCommand a una cola "de salida"; un Sender lo saca de ahí
// y lo manda por un socket real; del otro lado, un Receiver lo levanta
// del socket y lo empuja a una cola "de entrada"; algo (acá, el test de
// nuevo) lo saca de esa cola. Así es como van a viajar los mensajes
// entre el ui loop del cliente y el game loop del servidor: ninguno de
// los dos bloquea esperando al socket directamente.
TEST(IoThread, MoveCommandTravelsFromQueueToQueueOverARealSocket) {
    // El handshake se hace sincrónico, sin hilos: como `listener` ya
    // está en listen(), `connect()` se encola en el kernel y vuelve al
    // toque aunque todavía no hayamos llamado a `accept()`.
    Socket listener(kTestPort);
    Socket client_sock("localhost", kTestPort);
    Socket server_sock = listener.accept();

    // Lado "cliente": una cola de salida + un Sender que la vacía hacia
    // `client_sock`, usando los helpers de byte_io.h como haría
    // ClientProtocol::send_move en la implementación real.
    Queue<MoveCommand> outgoing(10);
    Sender<MoveCommand> sender(outgoing, [&client_sock](const MoveCommand& cmd) {
        send_u8(client_sock, static_cast<uint8_t>(Operation::MOVE));
        send_u8(client_sock, static_cast<uint8_t>(cmd.dir));
    });

    // Lado "servidor": un Receiver que lee de `server_sock` y empuja a
    // una cola de entrada, como haría ServerProtocol::try_receive_command.
    Queue<MoveCommand> incoming(10);
    Receiver<MoveCommand> receiver(incoming, [&server_sock](MoveCommand& cmd) {
        uint8_t op = 0;
        if (!try_recv_u8(server_sock, op)) {
            return false;
        }
        cmd.dir = static_cast<Direction>(recv_u8(server_sock));
        return true;
    });

    sender.start();
    receiver.start();

    outgoing.push(MoveCommand{Direction::RIGHT});
    const MoveCommand received = incoming.pop();
    EXPECT_EQ(received.dir, Direction::RIGHT);

    // Frenamos el Sender: stop() cierra `outgoing`, lo que despierta su
    // pop() bloqueado (ClosedQueue) y el hilo termina solo.
    sender.stop();
    sender.join();

    // Frenamos el Receiver: no conoce el socket, así que somos nosotros
    // (dueños de la conexión) quienes la cerramos para desbloquear su
    // recv() pendiente.
    receiver.stop();
    client_sock.shutdown(SHUT_RDWR);
    client_sock.close();
    receiver.join();
}
