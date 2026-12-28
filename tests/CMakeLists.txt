add_executable(test_version test_version.cpp)
target_link_libraries(test_version PRIVATE pge_core)
add_test(NAME version COMMAND test_version)

add_executable(test_gfx test_gfx.cpp)
target_link_libraries(test_gfx PRIVATE pge_core)
target_include_directories(test_gfx PRIVATE ${PROJECT_SOURCE_DIR}/examples/proto
  ${PROJECT_SOURCE_DIR}/platform/stm32f429i_disco)  # panel_copy.h
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_gfx PRIVATE -Wall -Wextra)
endif()
add_test(NAME gfx COMMAND test_gfx)

add_executable(test_bench test_bench.cpp)
target_link_libraries(test_bench PRIVATE pge_core pge_b1 pge_platform_host_null)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_bench PRIVATE -Wall -Wextra)
endif()
add_test(NAME bench COMMAND test_bench)

add_executable(test_core test_core.cpp)
target_link_libraries(test_core PRIVATE pge_core pge_platform_host_null)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_core PRIVATE -Wall -Wextra)
endif()
add_test(NAME core COMMAND test_core)

add_executable(test_prims test_prims.cpp)
target_link_libraries(test_prims PRIVATE pge_core)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_prims PRIVATE -Wall -Wextra)
endif()
add_test(NAME prims COMMAND test_prims)

add_executable(test_sprites test_sprites.cpp)
target_link_libraries(test_sprites PRIVATE pge_core)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_sprites PRIVATE -Wall -Wextra)
endif()
add_test(NAME sprites COMMAND test_sprites)

add_executable(test_camera test_camera.cpp)
target_link_libraries(test_camera PRIVATE pge_core)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_camera PRIVATE -Wall -Wextra)
endif()
add_test(NAME camera COMMAND test_camera)

add_executable(test_input test_input.cpp)
target_link_libraries(test_input PRIVATE pge_core)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_input PRIVATE -Wall -Wextra)
endif()
add_test(NAME input COMMAND test_input)

add_executable(test_collision test_collision.cpp)
target_link_libraries(test_collision PRIVATE pge_core)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_collision PRIVATE -Wall -Wextra)
endif()
add_test(NAME collision COMMAND test_collision)

add_executable(test_platformer test_platformer.cpp)
target_link_libraries(test_platformer PRIVATE pge_core pge_platform_host_null)
target_include_directories(test_platformer PRIVATE ${PROJECT_SOURCE_DIR}/examples/platformer)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_platformer PRIVATE -Wall -Wextra)
endif()
add_test(NAME platformer COMMAND test_platformer)

add_executable(test_world test_world.cpp)
target_link_libraries(test_world PRIVATE pge_core)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_world PRIVATE -Wall -Wextra)
endif()
add_test(NAME world COMMAND test_world)

add_executable(test_worldgen test_worldgen.cpp)
target_link_libraries(test_worldgen PRIVATE pge_core)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_worldgen PRIVATE -Wall -Wextra)
endif()
add_test(NAME worldgen COMMAND test_worldgen)

add_executable(test_entities test_entities.cpp)
target_link_libraries(test_entities PRIVATE pge_core)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_entities PRIVATE -Wall -Wextra)
endif()
add_test(NAME entities COMMAND test_entities)

add_executable(test_health test_health.cpp)
target_link_libraries(test_health PRIVATE pge_core)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_health PRIVATE -Wall -Wextra)
endif()
add_test(NAME health COMMAND test_health)

add_executable(test_particles test_particles.cpp)
target_link_libraries(test_particles PRIVATE pge_core pge_platform_host_null)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_particles PRIVATE -Wall -Wextra)
endif()
add_test(NAME particles COMMAND test_particles)

add_executable(test_settings test_settings.cpp)
target_link_libraries(test_settings PRIVATE pge_core pge_host_storage)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_settings PRIVATE -Wall -Wextra)
endif()
add_test(NAME settings COMMAND test_settings)

add_executable(test_storage test_storage.cpp)
target_link_libraries(test_storage PRIVATE pge_core pge_host_storage)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_storage PRIVATE -Wall -Wextra)
endif()
add_test(NAME storage COMMAND test_storage)

# Storage/settings suites rerun on RAM-disk fakes of FatFs and LittleFS (fake_fs.cpp is compiled in, not linked from
# a library, so its static binder runs; pge_host_storage is NOT linked: it would duplicate pge_hal_storage_*).
foreach(pge_ds_t storage settings)
  foreach(pge_ds_b fatfs littlefs)
    set(pge_ds_n test_${pge_ds_t}_${pge_ds_b})
    add_executable(${pge_ds_n} ${CMAKE_CURRENT_SOURCE_DIR}/test_${pge_ds_t}.cpp
      ${CMAKE_CURRENT_SOURCE_DIR}/fakes/fake_fs.cpp
      ${PROJECT_SOURCE_DIR}/drivers/storage_${pge_ds_b}/storage_${pge_ds_b}.cpp)
    target_include_directories(${pge_ds_n} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/fakes
      ${PROJECT_SOURCE_DIR}/drivers/storage_${pge_ds_b})
    if(pge_ds_b STREQUAL fatfs)
      target_compile_definitions(${pge_ds_n} PRIVATE FAKE_BIND_FATFS)
    else()
      target_compile_definitions(${pge_ds_n} PRIVATE FAKE_BIND_LFS)
    endif()
    target_link_libraries(${pge_ds_n} PRIVATE pge_core pge_host_common)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
      target_compile_options(${pge_ds_n} PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME ${pge_ds_t}_${pge_ds_b} COMMAND ${pge_ds_n})
  endforeach()
endforeach()

# HAL storage contract test: one source, three backends (host file, FatFs fake, LittleFS fake).
add_executable(test_hal_storage_host test_hal_storage.cpp)
target_link_libraries(test_hal_storage_host PRIVATE pge_core pge_host_storage)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_hal_storage_host PRIVATE -Wall -Wextra)
endif()
add_test(NAME hal_storage_host COMMAND test_hal_storage_host)

foreach(pge_hs_b fatfs littlefs)
  set(pge_hs_n test_hal_storage_${pge_hs_b})
  add_executable(${pge_hs_n} ${CMAKE_CURRENT_SOURCE_DIR}/test_hal_storage.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/fakes/fake_fs.cpp
    ${PROJECT_SOURCE_DIR}/drivers/storage_${pge_hs_b}/storage_${pge_hs_b}.cpp)
  target_include_directories(${pge_hs_n} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/fakes
    ${PROJECT_SOURCE_DIR}/drivers/storage_${pge_hs_b})
  if(pge_hs_b STREQUAL fatfs)
    target_compile_definitions(${pge_hs_n} PRIVATE FAKE_BIND_FATFS)
  else()
    target_compile_definitions(${pge_hs_n} PRIVATE FAKE_BIND_LFS)
  endif()
  target_link_libraries(${pge_hs_n} PRIVATE pge_core pge_host_common)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${pge_hs_n} PRIVATE -Wall -Wextra)
  endif()
  add_test(NAME hal_storage_${pge_hs_b} COMMAND ${pge_hs_n})
endforeach()

add_executable(test_asset test_asset.cpp)
target_link_libraries(test_asset PRIVATE pge_core pge_platform_host_null)  # Canvas needs a display HAL
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_asset PRIVATE -Wall -Wextra)
endif()
add_test(NAME asset COMMAND test_asset)

# Cross-language check: the Python tool emits the sample blobs as headers that test_asset compares with its goldens.
find_package(Python3 COMPONENTS Interpreter QUIET)
set(pge_have_pil FALSE)
if(Python3_FOUND)
  execute_process(COMMAND ${Python3_EXECUTABLE} -c "import PIL" RESULT_VARIABLE pge_pil_rc OUTPUT_QUIET ERROR_QUIET)
  if(pge_pil_rc EQUAL 0)
    set(pge_have_pil TRUE)
  endif()
endif()
if(pge_have_pil)
  add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/gen/sample_sprites.h ${CMAKE_CURRENT_BINARY_DIR}/gen/sample_tilemap.h
    ${CMAKE_CURRENT_BINARY_DIR}/gen/sample_font.h ${CMAKE_CURRENT_BINARY_DIR}/gen/sample_strings.h
    COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/pge_assets.py selftest --emit-dir ${CMAKE_CURRENT_BINARY_DIR}/gen
    DEPENDS ${PROJECT_SOURCE_DIR}/tools/pge_assets.py)
  # The sandbox text table is regenerated from its CSV into the build dir; sandbox_text_gen compares it with the
  # checked-in header, so game_text.h can never drift from game_text.csv.
  add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/gen/game_text.h
    COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/pge_assets.py strings
      ${PROJECT_SOURCE_DIR}/examples/sandbox/game_text.csv
      --out-c ${CMAKE_CURRENT_BINARY_DIR}/gen/game_text.h --name kGameText --prefix TXT_
    DEPENDS ${PROJECT_SOURCE_DIR}/tools/pge_assets.py ${PROJECT_SOURCE_DIR}/examples/sandbox/game_text.csv)
  add_custom_target(pge_asset_gen ALL DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/gen/sample_sprites.h
    ${CMAKE_CURRENT_BINARY_DIR}/gen/sample_tilemap.h ${CMAKE_CURRENT_BINARY_DIR}/gen/sample_font.h
    ${CMAKE_CURRENT_BINARY_DIR}/gen/sample_strings.h ${CMAKE_CURRENT_BINARY_DIR}/gen/game_text.h)
  add_dependencies(test_asset pge_asset_gen)
  target_include_directories(test_asset PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/gen)
  target_compile_definitions(test_asset PRIVATE PGE_HAVE_GEN)
  add_test(NAME tools_assets COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/pge_assets.py selftest)
  add_test(NAME tools_memreport COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/memreport.py --selftest)
  add_test(NAME sandbox_text_gen COMMAND ${CMAKE_COMMAND} -E compare_files --ignore-eol
    ${CMAKE_CURRENT_BINARY_DIR}/gen/game_text.h ${PROJECT_SOURCE_DIR}/examples/sandbox/game_text.h)
else()
  message(STATUS "Python3 with Pillow not found: asset tool tests and the cross-language check are skipped")
endif()

add_executable(test_audio test_audio.cpp)
target_link_libraries(test_audio PRIVATE pge_core pge_platform_host_null)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_audio PRIVATE -Wall -Wextra)
endif()
add_test(NAME audio COMMAND test_audio)

add_executable(test_ui test_ui.cpp)
target_link_libraries(test_ui PRIVATE pge_core)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_ui PRIVATE -Wall -Wextra)
endif()
add_test(NAME ui COMMAND test_ui)

add_executable(test_sandbox test_sandbox.cpp)
target_link_libraries(test_sandbox PRIVATE pge_core pge_platform_host_null)
target_include_directories(test_sandbox PRIVATE ${PROJECT_SOURCE_DIR}/examples/sandbox)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_sandbox PRIVATE -Wall -Wextra)
endif()
add_test(NAME sandbox COMMAND test_sandbox)

add_executable(test_planet test_planet.cpp)
target_link_libraries(test_planet PRIVATE pge_core pge_platform_host_null)
target_include_directories(test_planet PRIVATE ${PROJECT_SOURCE_DIR}/examples/planet)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_planet PRIVATE -Wall -Wextra)
endif()
add_test(NAME planet COMMAND test_planet)

# The sandbox example may include only public pge/<name>.h headers (S6.1 done-criterion).
add_test(NAME sandbox_includes COMMAND ${CMAKE_COMMAND} -DPGE_ROOT=${PROJECT_SOURCE_DIR}
  -P ${PROJECT_SOURCE_DIR}/examples/sandbox/check_includes.cmake)
