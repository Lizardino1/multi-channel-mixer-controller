set(PROTOCOL_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../shared/controller-protocol")

idf_component_register(
    SRCS "${PROTOCOL_ROOT}/src/protocol.c"
    INCLUDE_DIRS "${PROTOCOL_ROOT}/include"
)
