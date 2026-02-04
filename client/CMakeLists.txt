add_executable(workshop_client
    client.cpp
)

target_link_libraries(workshop_client
    PRIVATE
    Threads::Threads
    common_protocol
)