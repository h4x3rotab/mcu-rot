cmake_minimum_required(VERSION 3.20)

# Test framework
enable_testing()

# Test executable for protocol tests
add_executable(test_protocol
    unit/test_protocol.c
    ${CMAKE_SOURCE_DIR}/src/protocol/protocol_handler.c
    ${CMAKE_SOURCE_DIR}/src/protocol/message_parser.c
    ${CMAKE_SOURCE_DIR}/src/protocol/session_manager.c
    ${CMAKE_SOURCE_DIR}/src/crypto/crypto_stub.c
    ${CMAKE_SOURCE_DIR}/src/crypto/random.c
)

target_include_directories(test_protocol PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/core
    ${CMAKE_SOURCE_DIR}/include/crypto
    ${CMAKE_SOURCE_DIR}/include/protocol
)

target_compile_definitions(test_protocol PRIVATE EMULATION_MODE)

add_test(NAME protocol_basic COMMAND test_protocol)

# Test executable for crypto tests
add_executable(test_crypto
    unit/test_crypto.c
    ${CMAKE_SOURCE_DIR}/src/crypto/crypto_stub.c
    ${CMAKE_SOURCE_DIR}/src/crypto/random.c
)

target_include_directories(test_crypto PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/core
    ${CMAKE_SOURCE_DIR}/include/crypto
)

target_compile_definitions(test_crypto PRIVATE EMULATION_MODE)

add_test(NAME crypto_basic COMMAND test_crypto)