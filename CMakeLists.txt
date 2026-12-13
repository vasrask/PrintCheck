cmake_minimum_required(VERSION 3.13)
project(PrintCheck C)

enable_testing()

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
option(ENABLE_SANITIZERS "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(BUILD_BENCHMARKS "Build array and tree benchmark targets" OFF)

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
endif()

if(ENABLE_SANITIZERS AND NOT WIN32)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
elseif(ENABLE_SANITIZERS)
    message(WARNING "ASan/UBSan require a Linux or supported sanitizer-enabled toolchain")
endif()

set(PRINTCHECK_CORE_SOURCES
    src/vectors.c
    src/error_codes.c
    src/trees.c
    src/loadfun.c
    src/model.c
    src/points.c
    src/surfaces.c
    src/volumes.c
    src/volume_properties.c
    src/surface_properties.c
    src/materials.c
    src/arrays.c
    src/mesh.c
    src/stl_io.c
    src/obj_io.c
    src/mesh_analysis.c
    src/report.c)

add_library(printcheck_core STATIC ${PRINTCHECK_CORE_SOURCES})
target_include_directories(printcheck_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(printcheck_core PUBLIC m)

add_executable(printcheck src/main.c)
target_link_libraries(printcheck PRIVATE printcheck_core)
add_test(NAME printcheck_sample
    COMMAND printcheck --density 1240 --cost-per-kg 25
            ${CMAKE_CURRENT_SOURCE_DIR}/examples/tetrahedron.stl)
add_test(NAME printcheck_obj_sample
    COMMAND printcheck ${CMAKE_CURRENT_SOURCE_DIR}/examples/tetrahedron.obj)

add_executable(tree_tests
    tests/test_trees_main.c
    tests/test_trees.c
    src/trees.c)
target_include_directories(tree_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
add_test(NAME tree_tests COMMAND tree_tests)

add_executable(printcheck_tests tests/test_printcheck.c)
target_link_libraries(printcheck_tests PRIVATE printcheck_core)
add_test(NAME printcheck_tests COMMAND printcheck_tests)
set_tests_properties(printcheck_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

add_executable(volume_geometry_tests tests/test_volume_geometry.c)
target_link_libraries(volume_geometry_tests PRIVATE printcheck_core)
add_test(NAME volume_geometry_tests COMMAND volume_geometry_tests)

add_executable(array_tests
    tests/test_arrays_main.c
    tests/test_arrays.c
    src/arrays.c)
target_include_directories(array_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
add_test(NAME array_tests COMMAND array_tests)

if(BUILD_BENCHMARKS)
    add_executable(storage_benchmarks
        benchmarks/storage_benchmarks.c
        src/arrays.c
        src/trees.c)
    target_include_directories(storage_benchmarks PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
endif()

include(GNUInstallDirs)

install(TARGETS printcheck RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
