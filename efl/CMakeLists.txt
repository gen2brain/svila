find_program(EDJE_CC edje_cc REQUIRED)

set(SVILA_EFL_THEME_DIR "share/elementary/themes" CACHE STRING "Elementary theme directory, relative to the install prefix or absolute")

file(GLOB_RECURSE SVILA_EFL_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.edc)
file(GLOB SVILA_EFL_IMAGES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/img/*.png)

svila_palette(edc ${CMAKE_CURRENT_BINARY_DIR}/colorclasses.edc)
file(RELATIVE_PATH SVILA_EFL_MAIN ${CMAKE_CURRENT_BINARY_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/src/svila.edc)
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/main.edc
    CONTENT "#include \"colorclasses.edc\"\n#include \"${SVILA_EFL_MAIN}\"\n")

set(SVILA_EFL_THEMES)
foreach(variant svila svila-dark)
    set(defines)
    if(variant STREQUAL "svila-dark")
        set(defines -DSVILA_DARK)
    endif()
    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${variant}.edj
        COMMAND ${EDJE_CC} ${defines}
                -id ${CMAKE_CURRENT_SOURCE_DIR}/img
                ${CMAKE_CURRENT_BINARY_DIR}/main.edc
                ${CMAKE_CURRENT_BINARY_DIR}/${variant}.edj
        DEPENDS ${SVILA_EFL_SOURCES} ${SVILA_EFL_IMAGES} ${CMAKE_CURRENT_BINARY_DIR}/colorclasses.edc ${CMAKE_CURRENT_BINARY_DIR}/main.edc
        VERBATIM)
    list(APPEND SVILA_EFL_THEMES ${CMAKE_CURRENT_BINARY_DIR}/${variant}.edj)
endforeach()

add_custom_target(efl-themes ALL DEPENDS ${SVILA_EFL_THEMES})

install(FILES ${SVILA_EFL_THEMES} DESTINATION ${SVILA_EFL_THEME_DIR})
