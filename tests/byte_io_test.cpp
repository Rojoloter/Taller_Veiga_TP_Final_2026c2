#include "common/byte_io.h"

#include <thread>

#include <gtest/gtest.h>

#include "common/socket.h"

namespace {

// Puerto fijo para los tests de loopback. SO_REUSEADDR (ya activado en
// Socket) evita que falle si se vuelve a correr el test enseguida.
const char* kTestPort = "18099";

}  // namespace

TEST(ByteIO, RoundtripPrimitives) {
    Socket server(kTestPort);

    std::thread client_thread([]() {
        Socket client("localhost", kTestPort);
        send_u8(client, 7);
        send_u16(client, 1234);
        send_i16(client, -42);
    });

    Socket peer = server.accept();

    EXPECT_EQ(recv_u8(peer), 7);
    EXPECT_EQ(recv_u16(peer), 1234);
    EXPECT_EQ(recv_i16(peer), -42);

    client_thread.join();
}

TEST(ByteIO, TryRecvU8ReturnsFalseOnCleanClose) {
    Socket server(kTestPort);

    std::thread client_thread([]() {
        Socket client("localhost", kTestPort);
        // No manda nada: solo se conecta y se desconecta.
    });

    Socket peer = server.accept();

    uint8_t value = 0;
    EXPECT_FALSE(try_recv_u8(peer, value));

    client_thread.join();
}
