set(SVILA_GTK_THEME_DIR "share/themes" CACHE STRING "GTK theme directory, relative to the install prefix or absolute")

find_program(SASS NAMES sassc sass REQUIRED)
get_filename_component(SASS_NAME "${SASS}" NAME)
if(SASS_NAME STREQUAL "sassc")
    set(SASS_FLAGS -M -t expanded -I ${CMAKE_CURRENT_BINARY_DIR})
else()
    set(SASS_FLAGS --no-source-map --style=expanded --load-path=${CMAKE_CURRENT_BINARY_DIR})
endif()

svila_palette(scss ${CMAKE_CURRENT_BINARY_DIR}/_palette.scss)

file(GLOB_RECURSE SVILA_GTK_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.scss)

set(THEMES_DIR ${CMAKE_CURRENT_BINARY_DIR}/share/themes)
set(OUTPUTS)

function(svila_css theme gtkdir input output)
    set(out ${THEMES_DIR}/${theme}/${gtkdir}/${output})
    add_custom_command(
        OUTPUT ${out}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${THEMES_DIR}/${theme}/${gtkdir}
        COMMAND ${SASS} ${SASS_FLAGS} ${CMAKE_CURRENT_SOURCE_DIR}/src/${input} ${out}
        DEPENDS ${SVILA_GTK_SOURCES} ${CMAKE_CURRENT_BINARY_DIR}/_palette.scss
        VERBATIM)
    set(OUTPUTS ${OUTPUTS} ${out} PARENT_SCOPE)
endfunction()

foreach(pair "gtk3;gtk-3.0" "gtk4;gtk-4.0")
    list(GET pair 0 src)
    list(GET pair 1 gtkdir)
    svila_css(svila ${gtkdir} ${src}/gtk.scss gtk.css)
    svila_css(svila ${gtkdir} ${src}/gtk-dark.scss gtk-dark.css)
    svila_css(svila-dark ${gtkdir} ${src}/gtk-dark.scss gtk.css)
endforeach()

foreach(theme svila svila-dark)
    file(WRITE ${THEMES_DIR}/${theme}/index.theme
        "[Desktop Entry]\nType=X-GNOME-Metatheme\nName=${theme}\nEncoding=UTF-8\n\n[X-GNOME-Metatheme]\nGtkTheme=${theme}\n")
endforeach()

file(GLOB SVILA_GTK_ASSETS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/assets/*.svg)
foreach(theme svila svila-dark)
    foreach(gtkdir gtk-3.0 gtk-4.0)
        file(MAKE_DIRECTORY ${THEMES_DIR}/${theme}/${gtkdir}/assets)
        foreach(asset ${SVILA_GTK_ASSETS})
            get_filename_component(name ${asset} NAME)
            set(out ${THEMES_DIR}/${theme}/${gtkdir}/assets/${name})
            add_custom_command(OUTPUT ${out} COMMAND ${CMAKE_COMMAND} -E copy ${asset} ${out} DEPENDS ${asset} VERBATIM)
            list(APPEND OUTPUTS ${out})
        endforeach()
    endforeach()
endforeach()

add_custom_target(gtk-themes ALL DEPENDS ${OUTPUTS})

install(DIRECTORY ${THEMES_DIR}/ DESTINATION ${SVILA_GTK_THEME_DIR})
