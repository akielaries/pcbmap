cmake_minimum_required(VERSION 3.24)
project(pcbmap LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Eigen3 REQUIRED NO_MODULE)
find_package(nlohmann_json REQUIRED)
option(PCBMAP_APP "build the viewer (needs Qt 6); off gives the library and cli only" ON)

add_compile_options(-Wall -Wextra)

# everything that knows about boards and physics, and nothing about windows
add_library(pmcore STATIC
  src/sexpr/node.cpp
  src/sexpr/parser.cpp
  src/board/geometry.cpp
  src/board/board_reader.cpp
  src/board/read_tracks.cpp
  src/board/read_footprint.cpp
  src/board/read_pad.cpp
  src/board/read_zones.cpp
  src/board/read_edges.cpp
  src/config/config.cpp
  src/config/default_stack.cpp
  src/config/auto_config.cpp
  src/config/auto_supply.cpp
    src/config/part_inputs.cpp
    src/config/guess_inputs.cpp
  src/config/field_values.cpp
  src/config/config_json.cpp
  src/raster/grid.cpp
  src/raster/shapes.cpp
  src/raster/coverage.cpp
  src/raster/pad_shapes.cpp
  src/raster/copper_raster.cpp
  src/raster/board_fields.cpp
  src/solve/sheet_edges.cpp
  src/solve/linear_system.cpp
  src/solve/pcg.cpp
  src/solve/dc_network.cpp
  src/solve/dc_solver.cpp
  src/solve/heat_solver.cpp
  src/solve/xt_nets.cpp
  src/solve/xt_gap.cpp
  src/solve/crosstalk.cpp
  src/analysis/analysis.cpp
  src/analysis/maps.cpp
  src/analysis/report.cpp
    src/analysis/changes.cpp
)
target_include_directories(pmcore PUBLIC src)
target_link_libraries(pmcore PUBLIC Eigen3::Eigen nlohmann_json::nlohmann_json)

add_executable(pcbmap-cli src/cli/main.cpp)
target_link_libraries(pcbmap-cli PRIVATE pmcore)

if(PCBMAP_APP)
  find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGLWidgets)
  set(CMAKE_AUTOMOC ON)
  add_executable(pcbmap
    src/app/main.cpp
    src/app/main_window.cpp
    src/app/main_window_menus.cpp
    src/app/main_window_actions.cpp
    src/app/main_window_toolbar.cpp
    src/app/icons.cpp
    src/app/app_settings.cpp
    src/app/theme.cpp
    src/app/preferences_dialog.cpp
    src/app/inputs_dialog.cpp
    src/app/session.cpp
    src/app/board_watcher.cpp
    src/app/solve_worker.cpp
    src/app/camera.cpp
    src/app/color_ramps.cpp
    src/app/stack_view.cpp
    src/app/stack_view_input.cpp
    src/app/layer_textures.cpp
    src/app/label_overlay.cpp
    src/app/probe.cpp
    src/app/controls_panel.cpp
    src/app/legend_panel.cpp
  )
  target_link_libraries(pcbmap PRIVATE pmcore Qt6::Widgets Qt6::OpenGLWidgets)
endif()

enable_testing()
foreach(t sexpr shapes sheet board)
  add_executable(test_${t} tests/test_${t}.cpp)
  target_link_libraries(test_${t} PRIVATE pmcore)
  target_compile_definitions(test_${t} PRIVATE PM_TEST_DATA="${CMAKE_SOURCE_DIR}/tests/data")
  add_test(NAME ${t} COMMAND test_${t})
endforeach()

# api reference: cmake --build build --target docs, then open build/docs/html/index.html
find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
  add_custom_target(docs
    COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_SOURCE_DIR}/Doxyfile
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "building the api reference into build/docs"
    VERBATIM)
endif()
