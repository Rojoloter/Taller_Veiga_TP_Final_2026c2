target_sources(taller_common
    PRIVATE
    # .cpp files
    byte_io.cpp
    liberror.cpp
    protocol.cpp
    resolver.cpp
    resolvererror.cpp
    socket.cpp
    map.cpp
    map_file.cpp
    resources_path.cpp
    PUBLIC
    # .h files
    byte_io.h
    liberror.h
    message.h
    protocol.h
    queue.h
    resolver.h
    resolvererror.h
    socket.h
    thread.h
    map.h
    map_file.h
    resources_path.h
    )