target_sources(taller_server
    PRIVATE
    # .cpp files
    main.cpp
    game.cpp
    player.cpp
    server_protocol.cpp
    match.cpp
    game_manager.cpp
    server_receiver.cpp
    client_handler.cpp
    server_sender.cpp
    acceptor.cpp
    broadcaster.cpp
    PUBLIC
    # .h files
    game.h
    player.h
    server_protocol.h
    match.h
    game_manager.h
    server_receiver.h
    client_handler.h
    server_sender.h
    acceptor.h
    server_error.h
    broadcaster.h
    )
