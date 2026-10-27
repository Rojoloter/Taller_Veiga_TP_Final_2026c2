target_sources(taller_client
    PRIVATE
    # .cpp files
    main.cpp
    client_protocol.cpp
    conexion.cpp
    lobby.cpp
    client_sender.cpp
    client_receiver.cpp
    imagen.cpp
    parser.cpp
    partida.cpp
    ventana_lobby.cpp
    menu_lobby.cpp
    PUBLIC
    # .h files
    client_protocol.h
    conexion.h
    lobby.h
    client_sender.h
    client_receiver.h
    imagen.h
    parser.h
    partida.h
    ventana_lobby.h
    menu_lobby.h
    )
    