target_sources(taller_client
    PRIVATE
    # .cpp files
    main.cpp
    client_protocol.cpp
    client_sender.cpp
    client_receiver.cpp
    connection.cpp
    lobby.cpp
    lobby_menu.cpp
    lobby_window.cpp
    game_state.cpp
    game_view.cpp
    input_handler.cpp
    PUBLIC
    # .h files
    client_protocol.h
    client_sender.h
    client_receiver.h
    connection.h
    lobby.h
    lobby_menu.h
    lobby_window.h
    game_state.h
    game_view.h
    input_handler.h
    )
