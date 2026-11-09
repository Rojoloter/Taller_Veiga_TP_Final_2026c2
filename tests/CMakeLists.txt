target_sources(taller_tests
    PRIVATE
    # .cpp files
    byte_io_test.cpp
    client_protocol_test.cpp
    lobby_test.cpp
    comm_threads_test.cpp
    protocol_test.cpp
    smoke_test.cpp
    camera_test.cpp
    game_test.cpp
    match_test.cpp
    server_lobby_test.cpp
    map_test.cpp
    map_file_test.cpp
    ../server/game_logic/game.cpp
    ../server/game_logic/player.cpp
    ../server/game_logic/farm.cpp
    ../server/game_logic/soil.cpp
    ../server/game_logic/crop.cpp
    ../server/game_logic/cow.cpp
    ../server/game_logic/chicken.cpp
    ../server/match.cpp
    ../server/broadcaster.cpp
    ../server/server_protocol.cpp
    ../server/server_sender.cpp
    ../client/client_protocol.cpp
    ../client/client_sender.cpp
    ../client/character.cpp
    ../client/client_receiver.cpp
    ../client/lobby.cpp
    ../client/camera.cpp
    ../common/map.cpp
    PUBLIC
    # .h files
    )
    