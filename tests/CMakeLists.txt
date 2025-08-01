cmake_minimum_required(VERSION 3.20)

# Test framework
enable_testing()

# Conditional crypto sources for tests (same logic as main CMakeLists.txt)
if(USE_RUST_CRYPTO)
    set(TEST_CRYPTO_SOURCES
        ${CMAKE_SOURCE_DIR}/src/crypto/rust_crypto_impl.c
        ${CMAKE_SOURCE_DIR}/src/crypto/random.c
    )
    set(TEST_PROTOCOL_SOURCES
        ${CMAKE_SOURCE_DIR}/src/protocol/protocol_handler.c
        ${CMAKE_SOURCE_DIR}/src/protocol/message_parser.c
        ${CMAKE_SOURCE_DIR}/src/protocol/session_manager.c
    )
    set(TEST_CRYPTO_LIBS ${CRYPTO_LIBS})
    set(TEST_CRYPTO_DEFINITIONS EMULATION_MODE USE_RUST_CRYPTO)
else()
    set(TEST_CRYPTO_SOURCES
        ${CMAKE_SOURCE_DIR}/src/crypto/crypto_stub.c
        ${CMAKE_SOURCE_DIR}/src/crypto/random.c
    )
    set(TEST_PROTOCOL_SOURCES
        ${CMAKE_SOURCE_DIR}/src/protocol/protocol_handler.c
        ${CMAKE_SOURCE_DIR}/src/protocol/message_parser.c
        ${CMAKE_SOURCE_DIR}/src/protocol/session_manager.c
    )
    set(TEST_CRYPTO_LIBS "")
    set(TEST_CRYPTO_DEFINITIONS EMULATION_MODE)
endif()

# Test executable for protocol tests
add_executable(test_protocol
    unit/test_protocol.c
    ${TEST_PROTOCOL_SOURCES}
    ${TEST_CRYPTO_SOURCES}
)

target_include_directories(test_protocol PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/core
    ${CMAKE_SOURCE_DIR}/include/crypto
    ${CMAKE_SOURCE_DIR}/include/protocol
)

target_compile_definitions(test_protocol PRIVATE ${TEST_CRYPTO_DEFINITIONS})

# Link Rust crypto library if enabled
if(USE_RUST_CRYPTO)
    target_link_libraries(test_protocol ${TEST_CRYPTO_LIBS})
    add_dependencies(test_protocol rust_crypto_build)
endif()

add_test(NAME protocol_basic COMMAND test_protocol)

# Test executable for crypto tests
add_executable(test_crypto
    unit/test_crypto.c
    ${TEST_CRYPTO_SOURCES}
)

target_include_directories(test_crypto PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/include/core
    ${CMAKE_SOURCE_DIR}/include/crypto
)

target_compile_definitions(test_crypto PRIVATE ${TEST_CRYPTO_DEFINITIONS})

# Link Rust crypto library if enabled
if(USE_RUST_CRYPTO)
    target_link_libraries(test_crypto ${TEST_CRYPTO_LIBS})
    add_dependencies(test_crypto rust_crypto_build)
endif()

add_test(NAME crypto_basic COMMAND test_crypto)