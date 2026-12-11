cmake_minimum_required(VERSION 3.22)

set(BOARD "psu" CACHE STRING "Board to build")
set_property(CACHE BOARD PROPERTY STRINGS psu vacuum)

set(BOARD_DIR "${CMAKE_CURRENT_LIST_DIR}/boards/${BOARD}")

if(NOT EXISTS "${BOARD_DIR}/cmake/stm32cubemx/CMakeLists.txt")
    message(FATAL_ERROR
        "No CubeMX CMake project found for BOARD='${BOARD}' at ${BOARD_DIR}"
    )
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_PROJECT_NAME "atomathor_${BOARD}")
project(${CMAKE_PROJECT_NAME} LANGUAGES C ASM)

add_executable(${CMAKE_PROJECT_NAME})

# Add this board's CubeMX-generated target and sources.
add_subdirectory(
    "${BOARD_DIR}/cmake/stm32cubemx"
    "${CMAKE_CURRENT_BINARY_DIR}/stm32cubemx"
)

# Shared application sources. List them explicitly rather than globbing Src/.
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/Src/commonMain.c"
    "${CMAKE_CURRENT_LIST_DIR}/Src/analogFunctions.c"
    "${CMAKE_CURRENT_LIST_DIR}/Src/boardCommands.c"
    "${CMAKE_CURRENT_LIST_DIR}/Src/eeprom.c"
    "${CMAKE_CURRENT_LIST_DIR}/Src/supportingFunctions.c"
    "${CMAKE_CURRENT_LIST_DIR}/Src/ratatoskr.c"
    "${CMAKE_CURRENT_LIST_DIR}/Src/crcR.c"
    "${BOARD_DIR}/board.c"
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/Inc"
    "${BOARD_DIR}"
    "${BOARD_DIR}/Core/Inc"
)

target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx
)

#string(TIMESTAMP BUILD_DATE "%Y%m%d")
#target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE "BUILD_DATE=\"${BUILD_DATE}\"")

add_custom_target(flash
    COMMAND arm-none-eabi-objcopy -O binary   ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.elf   ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.bin
    COMMAND st-flash write ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_PROJECT_NAME}.bin 0x08000000
    DEPENDS ${CMAKE_PROJECT_NAME}
    VERBATIM
)
