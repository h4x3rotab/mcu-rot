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

# SDK Path (to be configured when SDK is available)
set(SDK_PATH "${CMAKE_CURRENT_SOURCE_DIR}/SDK_2_14_0_LPC55S69" CACHE PATH "Path to NXP MCUXpresso SDK")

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

set(DRIVER_SOURCES
    src/drivers/uart_driver.c
    src/drivers/crypto_driver.c
    src/drivers/puf_driver.c
    src/drivers/trng_driver.c
)

# Emulation sources (replace hardware drivers)
if(EMULATION_MODE)
    set(EMULATION_SOURCES
        src/drivers/emulation/puf_emulation.c
        src/drivers/emulation/crypto_emulation.c
        src/drivers/emulation/trng_emulation.c
    )
    list(APPEND DRIVER_SOURCES ${EMULATION_SOURCES})
endif()

# Main executable
add_executable(${PROJECT_NAME}
    ${CORE_SOURCES}
    ${CRYPTO_SOURCES}
    ${PROTOCOL_SOURCES}
    ${DRIVER_SOURCES}
)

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