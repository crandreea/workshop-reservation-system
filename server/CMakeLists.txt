add_executable(workshop_server
    src/main.cpp
    src/ThreadPool.cpp
    src/ReservationManager.cpp
    src/HTTPServer.cpp
)

target_link_libraries(workshop_server
    PRIVATE
    Threads::Threads
    common_protocol
)