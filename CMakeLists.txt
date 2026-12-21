cmake_minimum_required(VERSION 3.16)
project(MoteurTrafic LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(ENABLE_ASAN "AddressSanitizer + UBSan (GCC/Clang)" OFF)
if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
  if(ENABLE_ASAN)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=address,undefined)
  endif()
endif()

add_library(engine
  src/SensorData.cpp src/TreeStorage.cpp src/HashStorage.cpp src/HybridStorage.cpp
  src/CountingResource.cpp src/InstrumentedStorage.cpp src/StorageFactory.cpp
  src/StorageEngine.cpp)
target_include_directories(engine PUBLIC include)

add_executable(app app/main.cpp)
add_executable(tests tests/test_main.cpp)
add_executable(benchmark bench/benchmark_main.cpp)
target_link_libraries(app PRIVATE engine)
target_link_libraries(tests PRIVATE engine)
target_link_libraries(benchmark PRIVATE engine)

enable_testing()
add_test(NAME tests COMMAND tests)
