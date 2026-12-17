cmake_minimum_required(VERSION 3.20)
project(DRE VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(DRE_DISPLAY "Build SDL2 software laboratory" ON)
add_library(dre_core src/core.cpp)
target_include_directories(dre_core PUBLIC include)
target_compile_options(dre_core PRIVATE -Wall -Wextra -Wpedantic)
add_executable(dre_bench src/bench.cpp)
target_link_libraries(dre_bench PRIVATE dre_core)
if(DRE_DISPLAY)
  find_package(SDL2 REQUIRED)
  add_executable(dre_lab src/lab.cpp)
  target_link_libraries(dre_lab PRIVATE dre_core SDL2::SDL2)
endif()
enable_testing()
add_subdirectory(research/dre-math)
add_library(dre_hyper src/chamber/hyper_geometry.cpp)
target_include_directories(dre_hyper PUBLIC include)
target_compile_options(dre_hyper PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
add_library(dre_hyper_chamber src/chamber/hyper_chamber.cpp src/chamber/hyper_passage.cpp)
target_link_libraries(dre_hyper_chamber PUBLIC dre_hyper dre_chamber_scene)
add_executable(dre_hyper_tests tests/hyper.cpp)
target_link_libraries(dre_hyper_tests PRIVATE dre_hyper)
add_test(NAME hypergeometry_math_and_cache COMMAND dre_hyper_tests)
add_executable(dre_hyper_passage_tests tests/hyper_passage.cpp)
target_link_libraries(dre_hyper_passage_tests PRIVATE dre_hyper_chamber dre_chamber_walking)
add_test(NAME hypergeometry_dimensional_passage COMMAND dre_hyper_passage_tests)
add_executable(dre_hyper_bench research/experiments/hyper_benchmark.cpp)
target_link_libraries(dre_hyper_bench PRIVATE dre_hyper_chamber dre_chamber_reference dre_core)
target_compile_definitions(dre_hyper_bench PRIVATE DRE_BUILD_TYPE="$<CONFIG>")

add_executable(dre_tests tests/core.cpp)
target_link_libraries(dre_tests PRIVATE dre_core)
add_test(NAME core COMMAND dre_tests)
add_test(NAME benchmark COMMAND dre_bench)
if(DRE_DISPLAY)
  add_test(NAME software_framebuffer COMMAND dre_lab --smoke)
  set_tests_properties(software_framebuffer PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
endif()

add_library(dre_backdrop_kernel STATIC research/kernels/backdrop_copy.cpp)
target_include_directories(dre_backdrop_kernel PUBLIC include)
target_compile_options(dre_backdrop_kernel PRIVATE -Wall -Wextra -Wpedantic)

add_library(dre_research STATIC
  research/experiments/microscope.cpp
  research/experiments/experiments.cpp
  research/experiments/tile_replay.cpp
  research/experiments/backdrop_copy.cpp
  research/kernels/kernels.cpp
  research/kernels/tile_replay.cpp
  research/kernels/image_damage.cpp)
target_link_libraries(dre_research PUBLIC dre_core dre_backdrop_kernel)
target_include_directories(dre_research PUBLIC research/experiments PRIVATE research/kernels)
target_compile_definitions(dre_research PRIVATE DRE_BUILD_TYPE="$<CONFIG>")
target_compile_options(dre_research PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off -fno-lto)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  set_source_files_properties(research/kernels/kernels.cpp PROPERTIES COMPILE_OPTIONS -fno-tree-vectorize)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  set_source_files_properties(research/kernels/kernels.cpp PROPERTIES COMPILE_OPTIONS "-fno-vectorize;-fno-slp-vectorize")
endif()

add_executable(dre_microscope research/experiments/main.cpp)
target_link_libraries(dre_microscope PRIVATE dre_research)
foreach(id RANGE 1 8)
  add_executable(dre_gen00${id} research/experiments/main.cpp)
  target_compile_definitions(dre_gen00${id} PRIVATE DRE_EXPERIMENT=${id})
  target_link_libraries(dre_gen00${id} PRIVATE dre_research)
endforeach()

add_executable(dre_tile_replay research/experiments/main.cpp)
target_compile_definitions(dre_tile_replay PRIVATE DRE_TILE_REPLAY=1)
target_link_libraries(dre_tile_replay PRIVATE dre_research)

add_executable(dre_tile_replay_tests tests/tile_replay.cpp)
target_include_directories(dre_tile_replay_tests PRIVATE research/kernels)
target_link_libraries(dre_tile_replay_tests PRIVATE dre_research)
add_test(NAME tile_replay_dependency_invalidation COMMAND dre_tile_replay_tests)
add_test(NAME tile_replay_benchmark COMMAND dre_tile_replay --size 16 --iterations 2 --warmup 0)

add_test(NAME microscope_state_and_simd_tail COMMAND dre_microscope --size 103 --iterations 4 --warmup 1)
add_test(NAME microscope_minimum_size COMMAND dre_microscope --size 1 --iterations 2 --warmup 0 --seed 0)
add_test(NAME microscope_rejects_zero_iterations COMMAND dre_microscope --iterations 0)
set_tests_properties(microscope_rejects_zero_iterations PROPERTIES WILL_FAIL TRUE)

add_library(dre_chamber_scene src/chamber/scene.cpp src/chamber/rooms.cpp src/chamber/worlds.cpp src/chamber/npcs.cpp src/chamber/world_lab.cpp)
target_include_directories(dre_chamber_scene PUBLIC include)
target_compile_options(dre_chamber_scene PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
add_library(dre_chamber_walking src/chamber/walking.cpp)
target_link_libraries(dre_chamber_walking PUBLIC dre_chamber_scene)
target_compile_options(dre_chamber_walking PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
find_package(Threads REQUIRED)
add_library(dre_cmr src/cmr/field.cpp src/cmr/renderer.cpp src/cmr/scenes.cpp)
target_link_libraries(dre_cmr PUBLIC dre_chamber_scene PRIVATE dre_core Threads::Threads)
target_compile_options(dre_cmr PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
add_executable(dre_cmr_tests tests/cmr.cpp)
target_link_libraries(dre_cmr_tests PRIVATE dre_cmr)
add_test(NAME cmr_field_and_renderer COMMAND dre_cmr_tests)
add_library(dre_chamber_reference src/chamber/reference.cpp src/chamber/geometry_lab.cpp src/chamber/geometry_cells.cpp)
target_link_libraries(dre_chamber_reference PUBLIC dre_chamber_scene dre_backdrop_kernel PRIVATE Threads::Threads)
target_compile_options(dre_chamber_reference PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
add_executable(dre_geometry_lab_bench research/experiments/geometry_lab.cpp)
target_include_directories(dre_geometry_lab_bench PRIVATE src/chamber)
target_link_libraries(dre_geometry_lab_bench PRIVATE dre_chamber_reference dre_core)
target_compile_options(dre_geometry_lab_bench PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
add_test(NAME alternative_geometry_diagnostics COMMAND dre_geometry_lab_bench --check)

add_executable(dre_cmr_bench research/experiments/cmr_benchmark.cpp)
target_link_libraries(dre_cmr_bench PRIVATE dre_cmr dre_chamber_reference dre_core)
target_compile_definitions(dre_cmr_bench PRIVATE DRE_BUILD_TYPE="$<CONFIG>")
target_compile_options(dre_cmr_bench PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME cmr_comparative_benchmark COMMAND dre_cmr_bench 32 18 2 1)
option(DRE_CHAMBER_RASTER_CONTROL "Use the original chamber raster kernel for comparison" OFF)
if(DRE_CHAMBER_RASTER_CONTROL)
  target_compile_definitions(dre_chamber_reference PRIVATE DRE_CHAMBER_RASTER_CONTROL)
endif()
option(DRE_CHAMBER_STONE_RAYS "Reuse camera ray terms during deferred stone resolve" OFF)
if(DRE_CHAMBER_STONE_RAYS)
  target_compile_definitions(dre_chamber_reference PRIVATE DRE_CHAMBER_STONE_RAYS)
endif()
option(DRE_CHAMBER_PACKED_DEPTH "Use SSE2 for covered-span reciprocal depth on x86-64" OFF)
if(DRE_CHAMBER_PACKED_DEPTH)
  target_compile_definitions(dre_chamber_reference PRIVATE DRE_CHAMBER_PACKED_DEPTH)
endif()
option(DRE_CHAMBER_INCREMENTAL_SPANS "Step exact covered-span bounds between rows" OFF)
set(DRE_CHAMBER_INCREMENTAL_MIN_ROWS "1" CACHE STRING "Minimum raster rows per triangle for incremental bounds")
if(DRE_CHAMBER_INCREMENTAL_SPANS)
  if(NOT DRE_CHAMBER_INCREMENTAL_MIN_ROWS MATCHES "^[1-9][0-9]?[0-9]?[0-9]?$"
      OR DRE_CHAMBER_INCREMENTAL_MIN_ROWS GREATER 4096)
    message(FATAL_ERROR "DRE_CHAMBER_INCREMENTAL_MIN_ROWS must be an integer in 1..4096")
  endif()
  target_compile_definitions(dre_chamber_reference PRIVATE DRE_CHAMBER_INCREMENTAL_SPANS
    DRE_CHAMBER_INCREMENTAL_MIN_ROWS=${DRE_CHAMBER_INCREMENTAL_MIN_ROWS})
endif()
option(DRE_CHAMBER_PROFILE_ROWS "Split raster timings at covered-span row boundaries" OFF)
if(DRE_CHAMBER_PROFILE_ROWS)
  target_compile_definitions(dre_chamber_reference PRIVATE DRE_CHAMBER_PROFILE_ROWS)
endif()
add_library(dre_chamber_driver STATIC src/chamber/driver.cpp)
target_link_libraries(dre_chamber_driver PUBLIC dre_chamber_reference)
target_compile_options(dre_chamber_driver PRIVATE -Wall -Wextra -Wpedantic)
add_library(dre_chamber_prediction src/chamber/predicted_damage.cpp)
target_include_directories(dre_chamber_prediction PUBLIC research/kernels src/chamber)
target_link_libraries(dre_chamber_prediction PUBLIC dre_chamber_scene dre_research)
target_compile_options(dre_chamber_prediction PRIVATE -Wall -Wextra -Wpedantic -ffp-contract=off)
add_executable(dre_chamber_bench src/chamber/benchmark.cpp src/chamber/damage_benchmark.cpp src/chamber/region_benchmark.cpp)
target_include_directories(dre_chamber_bench PRIVATE research/kernels)
target_link_libraries(dre_chamber_bench PRIVATE dre_chamber_driver dre_chamber_prediction)
target_compile_definitions(dre_chamber_bench PRIVATE DRE_BUILD_TYPE="$<CONFIG>")
target_compile_options(dre_chamber_bench PRIVATE -Wall -Wextra -Wpedantic)
if(DRE_DISPLAY)
  add_executable(dre_chamber src/chamber/interactive.cpp src/chamber/menu.cpp src/chamber/overlay.cpp src/chamber/cmr_lab.cpp)
  target_link_libraries(dre_chamber PRIVATE dre_chamber_driver dre_chamber_walking dre_hyper_chamber dre_cmr dre_research SDL2::SDL2 Threads::Threads)
  target_compile_options(dre_chamber PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME chamber_software_window COMMAND dre_chamber --mode TC-001 --size 320x240 --smoke)
  add_test(NAME chamber_start_menu COMMAND dre_chamber --size 320x240 --smoke)
  add_test(NAME world_labyrinth_software_window COMMAND dre_chamber --room labyrinth --mode TC-007 --size 320x240 --smoke)
  add_test(NAME cmr_software_window COMMAND dre_chamber --cmr --size 320x240 --smoke)
  set_tests_properties(cmr_software_window PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
  add_test(NAME world_lab_software_window COMMAND dre_chamber --room lab --size 320x240 --smoke)
  add_test(NAME world_throne_software_window COMMAND dre_chamber --room throne --mode TC-002 --size 320x240 --smoke)
  add_test(NAME world_lab_geometry_portal_preview COMMAND dre_chamber --portal-experiment 56 --size 320x240 --smoke)
  set_tests_properties(world_lab_geometry_portal_preview PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
  add_test(NAME world_lab_weighted_cell_portal COMMAND dre_chamber --portal-experiment 58 --size 320x240 --smoke)
  set_tests_properties(world_lab_weighted_cell_portal PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
  add_executable(dre_menu_tests tests/chamber_menu.cpp src/chamber/menu.cpp src/chamber/overlay.cpp src/chamber/cmr_lab.cpp)
  target_include_directories(dre_menu_tests PRIVATE src/chamber include)
  target_link_libraries(dre_menu_tests PRIVATE dre_research dre_cmr SDL2::SDL2)
  add_test(NAME chamber_menu_selection COMMAND dre_menu_tests)
  set_tests_properties(chamber_software_window chamber_start_menu world_labyrinth_software_window
    world_throne_software_window world_lab_software_window PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
endif()
add_executable(dre_chamber_tests tests/chamber.cpp)
target_link_libraries(dre_chamber_tests PRIVATE dre_chamber_reference)
add_test(NAME chamber_scenarios_and_projection COMMAND dre_chamber_tests)
if(NOT DRE_CHAMBER_RASTER_CONTROL)
  add_test(NAME chamber_row_occlusion COMMAND dre_chamber_tests --row-occlusion)
  add_test(NAME chamber_box_occlusion COMMAND dre_chamber_tests --box-occlusion)
endif()
add_test(NAME chamber_headless_benchmark COMMAND dre_chamber_bench --mode TC-008 --objects 32 --size 320x240 --frames 3 --warmup 1)
add_test(NAME world_throne_headless COMMAND dre_chamber_bench --room throne --mode TC-007
  --size 160x120 --frames 3 --warmup 1)
add_test(NAME world_labyrinth_headless COMMAND dre_chamber_bench --room labyrinth --maze-size 32
  --mode TC-007 --tick 120 --size 160x120 --frames 3 --warmup 1)
add_test(NAME chamber_invalid_resolution COMMAND dre_chamber_bench --size 0x240)
set_tests_properties(chamber_invalid_resolution PROPERTIES WILL_FAIL TRUE)

function(chamber_snapshot_test mode tick file)
  add_test(NAME chamber_snapshot_${mode} COMMAND ${CMAKE_COMMAND}
    -DBENCH=$<TARGET_FILE:dre_chamber_bench> -DMODE=${mode} -DTICK=${tick}
    -DIMAGE=${CMAKE_CURRENT_BINARY_DIR}/${file}
    -DBASELINE=${CMAKE_CURRENT_SOURCE_DIR}/docs/research/chamber/v1/${file}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/chamber_snapshot.cmake)
endfunction()
chamber_snapshot_test(TC-001 0 TC-001-t000.ppm)
chamber_snapshot_test(TC-007 137 TC-007-t137.ppm)

function(world_snapshot_test room mode tick file)
  add_test(NAME world_snapshot_${room} COMMAND ${CMAKE_COMMAND}
    -DBENCH=$<TARGET_FILE:dre_chamber_bench> -DROOM=${room} -DMODE=${mode} -DTICK=${tick}
    -DIMAGE=${CMAKE_CURRENT_BINARY_DIR}/${file}
    -DBASELINE=${CMAKE_CURRENT_SOURCE_DIR}/docs/research/chamber/world/${file}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/chamber_snapshot.cmake)
endfunction()
world_snapshot_test(throne TC-007 137 TC-01-v2-t137.ppm)
world_snapshot_test(labyrinth TC-001 0 TC-02-v1-t000.ppm)

add_executable(dre_damage_tests tests/image_damage.cpp)
target_include_directories(dre_damage_tests PRIVATE research/kernels)
target_link_libraries(dre_damage_tests PRIVATE dre_chamber_reference dre_chamber_prediction)
add_test(NAME chamber_damage_oracle COMMAND dre_damage_tests)
add_test(NAME chamber_damage_benchmark COMMAND dre_chamber_bench --mode TC-002 --size 127x93
  --damage 16 --frames 4 --warmup 2 --damage-trace ${CMAKE_CURRENT_BINARY_DIR}/damage-test.csv)

add_test(NAME chamber_predicted_damage_benchmark COMMAND dre_chamber_bench --mode TC-002 --size 127x93
  --damage 16 --predict-damage --frames 20 --warmup 2)

add_executable(dre_walking_tests tests/walking.cpp)
target_link_libraries(dre_walking_tests PRIVATE dre_chamber_walking)
add_test(NAME chamber_walking_collision COMMAND dre_walking_tests)

add_test(NAME chamber_regional_redraw_benchmark COMMAND dre_chamber_bench --mode TC-002 --size 127x93
  --damage 16 --raster-damage --frames 20 --warmup 2 --damage-trace ${CMAKE_CURRENT_BINARY_DIR}/regional-test.csv)

add_executable(dre_projection_cache_tests tests/projection_cache.cpp)
target_include_directories(dre_projection_cache_tests PRIVATE src/chamber)
target_link_libraries(dre_projection_cache_tests PRIVATE dre_chamber_reference)
add_test(NAME chamber_projection_cache COMMAND dre_projection_cache_tests)
add_test(NAME chamber_projection_cache_benchmark COMMAND dre_chamber_bench --mode TC-002 --size 127x93
  --damage 16 --raster-damage --cache-projection --frames 20 --warmup 2)

add_test(NAME chamber_indexed_projection_benchmark COMMAND dre_chamber_bench --mode TC-002
  --size 127x93 --damage 16 --raster-damage --index-projection --frames 20 --warmup 2)
add_test(NAME chamber_adaptive_projection_benchmark COMMAND dre_chamber_bench --mode TC-002
  --size 127x93 --damage 16 --raster-damage --adaptive-projection --cache-cycle 12 --frames 25 --warmup 2)

add_executable(dre_backdrop_copy research/experiments/main.cpp)
target_compile_definitions(dre_backdrop_copy PRIVATE DRE_BACKDROP_COPY=1)
target_link_libraries(dre_backdrop_copy PRIVATE dre_research)
add_test(NAME microscope_backdrop_copy COMMAND dre_backdrop_copy --size 17 --warmup 0 --iterations 2)
add_test(NAME chamber_static_backdrop_benchmark COMMAND dre_chamber_bench --mode TC-002
  --size 127x93 --damage 16 --raster-damage --static-backdrop --frames 25 --warmup 2)
add_test(NAME chamber_lazy_backdrop_benchmark COMMAND dre_chamber_bench --mode TC-002
  --size 127x93 --damage 16 --raster-damage --backdrop-tiles 4 --frames 25 --warmup 2)
add_test(NAME chamber_shared_backdrop_benchmark COMMAND dre_chamber_bench --mode TC-002
  --size 127x93 --damage 16 --raster-damage --backdrop-tiles 4 --backdrop-policy shared
  --frames 25 --warmup 2)
add_test(NAME chamber_backdrop_capacity_benchmark COMMAND dre_chamber_bench --mode TC-002
  --size 127x93 --damage 16 --raster-damage --backdrop-tiles 1 --backdrop-policy shared-bypass
  --frames 25 --warmup 2)
add_test(NAME chamber_backdrop_varying_footprint COMMAND dre_chamber_bench --mode TC-002
  --size 640x480 --damage 16 --raster-damage --backdrop-tiles 24 --backdrop-policy shared-bypass
  --vary-backdrop-footprint --frames 12 --warmup 4)

add_executable(dre_hd_fx research/experiments/hd_fx.cpp)
target_link_libraries(dre_hd_fx PRIVATE dre_core)
add_test(NAME microscope_hd_adaptive_shading COMMAND dre_hd_fx hd 641 513 3)
add_test(NAME microscope_fx_specular_lookup COMMAND dre_hd_fx fx 127 73 3)

add_subdirectory(astra)
