target_sources(taller_tests
    PRIVATE
    # .cpp files
    byte_io_test.cpp
    io_thread_test.cpp
    protocol_test.cpp
    smoke_test.cpp
    game_test.cpp
    match_test.cpp
    ../server/game.cpp
    ../server/player.cpp
    ../server/match.cpp
    PUBLIC
    # .h files
    )
    