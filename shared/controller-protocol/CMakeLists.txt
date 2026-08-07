cmake_minimum_required(VERSION 3.22)
project(mixer_controller_protocol C)

add_library(mixer_protocol STATIC
    src/protocol.c
)

target_include_directories(mixer_protocol PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(mixer_protocol PUBLIC c_std_11)

if(PROJECT_IS_TOP_LEVEL)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(mixer_protocol PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()

    enable_testing()
    add_executable(mixer_protocol_tests tests/test_protocol.c)
    target_link_libraries(mixer_protocol_tests PRIVATE mixer_protocol)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(mixer_protocol_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME mixer_protocol_tests COMMAND mixer_protocol_tests)
endif()
