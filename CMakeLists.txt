cmake_minimum_required(VERSION 3.16)
project(RayTracer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

add_library(rtcore src/raytracer.cpp)
target_include_directories(rtcore PUBLIC src)

add_executable(raytracer src/main.cpp)
target_link_libraries(raytracer PRIVATE rtcore)

enable_testing()
add_executable(test_raytracer tests/test_raytracer.cpp)
target_link_libraries(test_raytracer PRIVATE rtcore)
add_test(NAME raytracer COMMAND test_raytracer)
