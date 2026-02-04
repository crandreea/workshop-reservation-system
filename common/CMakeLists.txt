add_library(common_protocol
    messages.cpp
)

target_include_directories(common_protocol
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)