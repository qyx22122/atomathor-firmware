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

# Using the right linker script
#set(BOARD_LINKER_SCRIPT "${BOARD_DIR}/STM32G051xx_FLASH.ld")
#set(BAD_LINKER_SCRIPT "${CMAKE_SOURCE_DIR}/STM32G051xx_FLASH.ld")
#
#get_target_property(_link_options "${PROJECT_NAME}" LINK_OPTIONS)
#if(_link_options)
#    list(REMOVE_ITEM _link_options
#        "-T"
#        "${BAD_LINKER_SCRIPT}"
#        "-T${BAD_LINKER_SCRIPT}"
#    )
#    set_property(TARGET "${PROJECT_NAME}"
#        PROPERTY LINK_OPTIONS "${_link_options}")
#endif()
#
#target_link_options("${PROJECT_NAME}" PRIVATE
#    "-T${BOARD_LINKER_SCRIPT}"
#)

# Shared application sources. List them explicitly rather than globbing Src/.
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/Src/common_main.c"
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
