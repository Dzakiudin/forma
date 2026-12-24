cmake_minimum_required(VERSION 3.25)
project(Forma VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(FORMA_SANITIZER "AddressSanitizer and UBSan (needs clang on Windows)" OFF)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
if(NOT EMSCRIPTEN)   # in the browser, several Web Workers share the work
  find_package(Threads REQUIRED)
  set(THREADS Threads::Threads)
endif()

# Data is checked on every build. A single parameter without a source stops the build here.
set(GEN "${CMAKE_BINARY_DIR}/gen")
file(GLOB DATA_JSON CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/data/params/*.json" "${CMAKE_SOURCE_DIR}/data/content/*.json")
add_custom_command(OUTPUT "${GEN}/data.stamp"
  COMMAND Python3::Interpreter "${CMAKE_SOURCE_DIR}/tools/build_data.py" "${GEN}"
  COMMAND ${CMAKE_COMMAND} -E touch "${GEN}/data.stamp"
  DEPENDS ${DATA_JSON} "${CMAKE_SOURCE_DIR}/tools/build_data.py" "${CMAKE_SOURCE_DIR}/docs/research/evidence-register.json"
  BYPRODUCTS "${GEN}/forma/data_gen.hpp" VERBATIM)
add_custom_target(forma_data DEPENDS "${GEN}/data.stamp")

if(EMSCRIPTEN)
  add_link_options(-sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576)
endif()

add_library(forma_options INTERFACE)
target_compile_options(forma_options INTERFACE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -ffp-contract=off -fno-fast-math)
if(FORMA_SANITIZER)
  target_compile_options(forma_options INTERFACE -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
  target_link_options(forma_options INTERFACE -fsanitize=address,undefined)
endif()

file(GLOB CORE_SRC CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/core/src/*.cpp")
add_library(forma_core STATIC ${CORE_SRC})
add_dependencies(forma_core forma_data)
target_include_directories(forma_core PUBLIC "${CMAKE_SOURCE_DIR}/core/include" "${GEN}")
target_link_libraries(forma_core PUBLIC ${THREADS} PRIVATE forma_options)

enable_testing()
file(GLOB TEST CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/core/tests/test_*.cpp")
foreach(f ${TEST})
  get_filename_component(n ${f} NAME_WE)
  add_executable(${n} ${f})
  target_link_libraries(${n} PRIVATE forma_core forma_options)
  add_test(NAME ${n} COMMAND ${n})
endforeach()
if(NOT EMSCRIPTEN)   # checks source files, so once on Windows is enough
  add_test(NAME test_data COMMAND Python3::Interpreter -m unittest tools/test_build_data.py WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
  add_test(NAME test_code COMMAND Python3::Interpreter tools/check_code.py WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/cli/main.cpp")
  add_executable(forma_cli cli/main.cpp)
  target_link_libraries(forma_cli PRIVATE forma_core forma_options)
  # Results must match to the last bit on every compiler. Update the file only when the model really changes.
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/core/tests/hash_reference.txt")
  file(STRINGS "${CMAKE_SOURCE_DIR}/core/tests/hash_reference.txt" HASH_REFERENCE LIMIT_COUNT 1)
  add_test(NAME test_hash COMMAND forma_cli hash)
  set_tests_properties(test_hash PROPERTIES PASS_REGULAR_EXPRESSION "${HASH_REFERENCE}")
  add_test(NAME test_endurance COMMAND forma_cli endurance 500 5)
endif()

add_library(forma_bridge STATIC lab/wasm/bridge.cpp)
target_link_libraries(forma_bridge PUBLIC forma_core PRIVATE forma_options)
add_executable(test_bridge lab/tests/test_bridge.cpp)
target_link_libraries(test_bridge PRIVATE forma_bridge forma_options)
add_test(NAME test_bridge COMMAND test_bridge)
file(STRINGS "${CMAKE_SOURCE_DIR}/core/tests/hash_reference.txt" HASH_ALL)
list(GET HASH_ALL 1 HASH_LAB)
add_test(NAME test_hash_lab COMMAND test_bridge)
set_tests_properties(test_hash_lab PROPERTIES PASS_REGULAR_EXPRESSION "fingerprint ${HASH_REFERENCE} ${HASH_LAB}")
if(EMSCRIPTEN)
  add_executable(forma_lab lab/wasm/bridge.cpp)
  target_link_libraries(forma_lab PRIVATE forma_core forma_options)
  # One JavaScript file with the WASM inside, no network requests.
  target_link_options(forma_lab PRIVATE --no-entry -sMODULARIZE=1 -sEXPORT_NAME=createForma -sSINGLE_FILE=1 -sSINGLE_FILE_BINARY_ENCODE=0 -sENVIRONMENT=web,worker,node -sFILESYSTEM=0
    "-sEXPORTED_FUNCTIONS=_malloc,_free" "-sEXPORTED_RUNTIME_METHODS=HEAPF64,UTF8ToString")
endif()
