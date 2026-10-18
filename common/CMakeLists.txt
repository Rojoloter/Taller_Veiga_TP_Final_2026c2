target_sources(taller_common
    PRIVATE
    # .cpp files
    byte_io.cpp
    liberror.cpp
    protocol.cpp
    resolver.cpp
    resolvererror.cpp
    socket.cpp
    PUBLIC
    # .h files
    byte_io.h
    io_thread.h
    liberror.h
    message.h
    protocol.h
    queue.h
    resolver.h
    resolvererror.h
    socket.h
    thread.h
    )