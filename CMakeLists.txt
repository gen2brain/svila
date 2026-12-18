cmake_minimum_required(VERSION 3.21)

project(svila VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

include(GNUInstallDirs)

option(SVILA_BUILD_GALLERY "Build the svila-gallery preview program" OFF)
if(UNIX AND NOT APPLE)
    option(SVILA_WITH_XCB "Detect X11 compositing through xcb" ON)
else()
    set(SVILA_WITH_XCB OFF)
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)
if(SVILA_WITH_XCB)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(XCB REQUIRED IMPORTED_TARGET xcb)
endif()

set(SVILA_QT_PLUGIN_DIR "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_PLUGINS}" CACHE PATH "Qt plugin directory the style is installed into")

add_library(svila MODULE
    src/svilastyle.cpp
    src/svilastyle.h
    src/svilaplugin.cpp
)
target_link_libraries(svila PRIVATE Qt6::Widgets)
if(SVILA_WITH_XCB)
    target_link_libraries(svila PRIVATE PkgConfig::XCB)
    target_compile_definitions(svila PRIVATE SVILA_HAVE_XCB=1)
endif()
set_target_properties(svila PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/styles
)

install(TARGETS svila LIBRARY DESTINATION ${SVILA_QT_PLUGIN_DIR}/styles)

if(SVILA_BUILD_GALLERY)
    add_executable(svila-gallery gallery/main.cpp)
    target_link_libraries(svila-gallery PRIVATE Qt6::Widgets)
    install(TARGETS svila-gallery RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
