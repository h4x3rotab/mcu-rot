cmake_minimum_required(VERSION 3.20)

# Project configuration
project(mcu_rot VERSION 1.0.0 LANGUAGES C ASM)

# MCU Configuration (LPC55S69 as default, can override with LPC55S66/S67)
set(MCU_VARIANT "LPC55S69" CACHE STRING "MCU variant to target")
set(MCU_CORE "cm33" CACHE STRING "MCU core type")

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()

# Emulation mode for development without hardware
option(EMULATION_MODE "Build for emulation (no hardware dependencies)" ON)
option(ENABLE_TESTS "Build test suite" ON)
option(ENABLE_SECURE_BOOT "Enable secure boot features" OFF)
option(USE_RUST_CRYPTO "Use Rust crypto library for production implementations" OFF)

# SDK Path (to be configured when SDK is available)
if(NOT EMULATION_MODE)
    set(SDK_PATH "${CMAKE_CURRENT_SOURCE_DIR}/SDK_2_14_0_LPC55S69" CACHE PATH "Path to NXP MCUXpresso SDK")
endif()

# Compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Common compiler flags
set(COMMON_FLAGS 
    -Wall
    -Wextra
    -Werror
    -ffunction-sections
    -fdata-sections
    -fno-common
    -fstack-protector-strong
)

# Security hardening flags
set(SECURITY_FLAGS
    -D_FORTIFY_SOURCE=2
    -Wformat
    -Wformat-security
    -Wstack-protector
)

# MCU-specific flags (when not in emulation mode)
if(NOT EMULATION_MODE)
    set(MCU_FLAGS
        -mcpu=cortex-m33
        -mthumb
        -mfloat-abi=hard
        -mfpu=fpv5-sp-d16
        -D__USE_CMSIS
        -D${MCU_VARIANT}
    )
else()
    set(MCU_FLAGS "")
    add_definitions(-DEMULATION_MODE)
endif()

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/include/core
    ${CMAKE_CURRENT_SOURCE_DIR}/include/crypto
    ${CMAKE_CURRENT_SOURCE_DIR}/include/protocol
    ${CMAKE_CURRENT_SOURCE_DIR}/include/drivers
)

# Source files
set(CORE_SOURCES
    src/core/main.c
    src/core/system_init.c
    src/core/secure_boot.c
    src/core/memory_protection.c
)

# Conditional crypto sources based on Rust usage
if(USE_RUST_CRYPTO)
    set(CRYPTO_SOURCES
        src/crypto/ecdsa.c
        src/crypto/random.c
    )
    # Exclude quote_validator.c when using Rust crypto (functions provided by Rust)
    set(PROTOCOL_SOURCES
        src/protocol/protocol_handler.c
        src/protocol/message_parser.c
        src/protocol/session_manager.c
        src/protocol/dcap_parser.c
    )
else()
    set(CRYPTO_SOURCES
        src/crypto/kdf.c
        src/crypto/hkdf.c
        src/crypto/aes_gcm.c
        src/crypto/hmac.c
        src/crypto/ecdsa.c
        src/crypto/random.c
    )
    set(PROTOCOL_SOURCES
        src/protocol/protocol_handler.c
        src/protocol/message_parser.c
        src/protocol/session_manager.c
        src/protocol/quote_validator.c
        src/protocol/dcap_parser.c
    )
endif()

set(DRIVER_SOURCES
    src/drivers/uart_driver.c
    src/drivers/crypto_driver.c
    src/drivers/puf_driver.c
    src/drivers/trng_driver.c
)

# In emulation mode, we use the existing driver files which have
# conditional compilation for emulation vs hardware

# Rust crypto library integration
if(USE_RUST_CRYPTO)
    # Build Rust library
    set(RUST_CRYPTO_DIR ${CMAKE_CURRENT_SOURCE_DIR}/rust_crypto)
    set(RUST_CRYPTO_LIB ${RUST_CRYPTO_DIR}/target/release/libmcu_rot_crypto.a)
    
    add_custom_target(rust_crypto_build
        COMMAND cargo build --release
        WORKING_DIRECTORY ${RUST_CRYPTO_DIR}
        COMMENT "Building Rust crypto library"
    )
    
    add_custom_command(
        OUTPUT ${RUST_CRYPTO_LIB}
        COMMAND cargo build --release
        WORKING_DIRECTORY ${RUST_CRYPTO_DIR}
        COMMENT "Building Rust crypto library"
    )
    
    # Add Rust library as imported target
    add_library(rust_crypto STATIC IMPORTED)
    set_target_properties(rust_crypto PROPERTIES
        IMPORTED_LOCATION ${RUST_CRYPTO_LIB}
    )
    add_dependencies(rust_crypto rust_crypto_build)
    
    # Additional system libraries needed by Rust
    if(UNIX AND NOT APPLE)
        set(RUST_SYSTEM_LIBS dl pthread m)
    elseif(APPLE)
        set(RUST_SYSTEM_LIBS pthread m)
    endif()
    
    set(CRYPTO_LIBS rust_crypto ${RUST_SYSTEM_LIBS})
else()
    set(CRYPTO_LIBS "")
endif()

# Conditional crypto sources
if(USE_RUST_CRYPTO)
    set(CRYPTO_IMPL_SOURCES src/crypto/rust_crypto_impl.c)
else()
    set(CRYPTO_IMPL_SOURCES src/crypto/crypto_stub.c)
endif()

# Main executable
add_executable(${PROJECT_NAME}
    ${CORE_SOURCES}
    ${CRYPTO_SOURCES}
    ${CRYPTO_IMPL_SOURCES}
    ${PROTOCOL_SOURCES}
    ${DRIVER_SOURCES}
)

# Link Rust crypto library if enabled
if(USE_RUST_CRYPTO)
    target_link_libraries(${PROJECT_NAME} ${CRYPTO_LIBS})
    target_compile_definitions(${PROJECT_NAME} PRIVATE USE_RUST_CRYPTO)
endif()

# Apply compiler flags
target_compile_options(${PROJECT_NAME} PRIVATE
    ${COMMON_FLAGS}
    ${SECURITY_FLAGS}
    ${MCU_FLAGS}
)

# Linker flags
if(NOT EMULATION_MODE)
    target_link_options(${PROJECT_NAME} PRIVATE
        -Wl,--gc-sections
        -Wl,--print-memory-usage
        -specs=nano.specs
        -specs=nosys.specs
    )
endif()

# Test suite
if(ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Documentation
add_custom_target(docs
    COMMAND doxygen ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating documentation"
)

# Static analysis targets
add_custom_target(lint
    COMMAND cppcheck --enable=all --suppress=missingIncludeSystem 
            --error-exitcode=1 -I ${CMAKE_CURRENT_SOURCE_DIR}/include
            ${CMAKE_CURRENT_SOURCE_DIR}/src
    COMMENT "Running static analysis"
)

add_custom_target(format
    COMMAND clang-format -i ${CORE_SOURCES} ${CRYPTO_SOURCES} 
            ${PROTOCOL_SOURCES} ${DRIVER_SOURCES}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Formatting code"
)

# Security analysis
add_custom_target(security-check
    COMMAND python3 ${CMAKE_CURRENT_SOURCE_DIR}/tools/security_check.py
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Running security checks"
)