cmake_minimum_required(VERSION 3.16)
project(RayTracer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# MSVC (Visual Studio) GCC/Clang uyarı bayraklarını tanımaz; ona kendi bayrağını ver
if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(OpenMP)

add_library(rtcore
  src/raytracer.cpp   # render çekirdeği (Fatih)
  src/image.cpp       # görüntü, PNG/CSV yazma (Kerem)
  src/sampler.cpp     # ışın bütçesi dağıtıcısı (Kerem)
  src/scene_io.cpp    # sahne dosyası okuyucu (Yunus Emre)
  src/gbuffer.cpp     # ML için ilk geçiş dosyası
)
target_include_directories(rtcore PUBLIC src third_party)
if(OpenMP_CXX_FOUND)
  # PUBLIC: render_image şablonu başlıkta olduğu için main ve testler de OpenMP ile derlenmeli
  target_link_libraries(rtcore PUBLIC OpenMP::OpenMP_CXX)
endif()

add_executable(raytracer src/main.cpp)
target_link_libraries(raytracer PRIVATE rtcore)

enable_testing()
add_executable(test_raytracer tests/test_raytracer.cpp)
target_link_libraries(test_raytracer PRIVATE rtcore)
add_test(NAME raytracer COMMAND test_raytracer)

add_executable(test_image_sampler tests/test_image_sampler.cpp)
target_link_libraries(test_image_sampler PRIVATE rtcore)
add_test(NAME image_sampler COMMAND test_image_sampler)

# Veri üretimi (Yunus Emre): sahne üreteci ve sahne başına ilk geçiş + 4/16/256 ışınlı görüntüler
add_executable(gen_scenes tools/gen_scenes.cpp)
target_link_libraries(gen_scenes PRIVATE rtcore)
add_executable(run_experiments scripts/run_experiments.cpp)
