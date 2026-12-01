#include "common/network/byte_io.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "common/network/socket.h"

namespace {

// Puerto fijo para los tests de loopback. SO_REUSEADDR (ya activado en
// Socket) evita que falle si se vuelve a correr el test enseguida.
const char* kTestPort = "18099";

}  // namespace

// El Encoder arma el formato exacto del cable, sin tocar un socket.
TEST(ByteIO, EncoderBuildsTheWireFormat) {
    Encoder message;
    message.put_u8(7).put_u16(0x1234).put_i16(-2).put_string("ab");

    const std::vector<uint8_t> expected = {7,    0x12, 0x34,        // u8, u16 big-endian
                                           0xFF, 0xFE,              // i16 -2
                                           0x00, 0x02, 'a',  'b'};  // string: largo + bytes
    EXPECT_EQ(message.bytes(), expected);
}

TEST(ByteIO, RoundtripPrimitives) {
    Socket server(kTestPort);

    std::thread client_thread([]() {
        Socket client("localhost", kTestPort);
        Encoder message;
        message.put_u8(7).put_u16(1234).put_i16(-42);
        send_message(client, message);
    });

    Socket peer = server.accept();

    EXPECT_EQ(recv_u8(peer), 7);
    EXPECT_EQ(recv_u16(peer), 1234);
    EXPECT_EQ(recv_i16(peer), -42);

    client_thread.join();
}

// Strings comunes, vacíos y con caracteres de más de un byte (UTF-8) llegan
// iguales, y no se mezclan con lo que viene después.
TEST(ByteIO, RoundtripStrings) {
    Socket server(kTestPort);

    std::thread client_thread([]() {
        Socket client("localhost", kTestPort);
        Encoder message;
        message.put_string("granja-a").put_string("").put_string("Ñandú").put_u8(9);
        send_message(client, message);
    });

    Socket peer = server.accept();

    EXPECT_EQ(recv_string(peer), "granja-a");
    EXPECT_EQ(recv_string(peer), "");
    EXPECT_EQ(recv_string(peer), "Ñandú");
    EXPECT_EQ(recv_u8(peer), 9);

    client_thread.join();
}

// Un string que no entra en el largo u16 se rechaza al armar el mensaje,
// antes de mandar nada.
TEST(ByteIO, EncoderRejectsTooLongStrings) {
    Encoder message;
    EXPECT_THROW(message.put_string(std::string(70000, 'x')), std::length_error);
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

// Si la conexión se corta a mitad de un string, se informa ConnectionClosed.
TEST(ByteIO, RecvStringThrowsIfConnectionClosesMidString) {
    Socket server(kTestPort);

    std::thread client_thread([]() {
        Socket client("localhost", kTestPort);
        Encoder message;
        message.put_u16(10).put_u8('a');  // Anuncia 10 bytes pero manda uno solo.
        send_message(client, message);
    });

    Socket peer = server.accept();

    EXPECT_THROW(recv_string(peer), ConnectionClosed);

    client_thread.join();
}

TEST(ByteIo, U32IsBigEndian) {
    Encoder message;
    message.put_u32(0x01020304);
    const std::vector<uint8_t> expected{0x01, 0x02, 0x03, 0x04};
    EXPECT_EQ(message.bytes(), expected);
}
