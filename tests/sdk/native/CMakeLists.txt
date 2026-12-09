cmake_minimum_required(VERSION 3.13)
project(aui_native_form LANGUAGES C CXX)
find_package(aUILib CONFIG REQUIRED)

add_executable(form-c form.c)
target_compile_features(form-c PRIVATE c_std_11)
target_link_libraries(form-c PRIVATE aUILib::aui)

add_executable(form-cpp form.cpp)
target_compile_features(form-cpp PRIVATE cxx_std_17)
target_link_libraries(form-cpp PRIVATE aUILib::aui)
