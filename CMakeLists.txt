cmake_minimum_required(VERSION 3.21)

project(svila VERSION 0.2.0 LANGUAGES NONE)

option(SVILA_QT "Build the Qt 6 style" ON)
option(SVILA_GTK "Build the GTK 3 and GTK 4 themes" OFF)
option(SVILA_EFL "Build the EFL themes" OFF)

if(NOT SVILA_QT AND NOT SVILA_GTK AND NOT SVILA_EFL)
    message(FATAL_ERROR "Nothing to build: enable SVILA_QT, SVILA_GTK or SVILA_EFL")
endif()

set(SVILA_PALETTE ${CMAKE_CURRENT_SOURCE_DIR}/palette/svila.palette)

function(svila_palette format output)
    add_custom_command(
        OUTPUT ${output}
        COMMAND ${CMAKE_COMMAND} -DFORMAT=${format} -DINPUT=${SVILA_PALETTE} -DOUTPUT=${output}
                -P ${PROJECT_SOURCE_DIR}/cmake/palette.cmake
        DEPENDS ${SVILA_PALETTE} ${PROJECT_SOURCE_DIR}/cmake/palette.cmake
        VERBATIM)
endfunction()

if(SVILA_QT)
    add_subdirectory(qt)
endif()
if(SVILA_GTK)
    add_subdirectory(gtk)
endif()
if(SVILA_EFL)
    add_subdirectory(efl)
endif()
