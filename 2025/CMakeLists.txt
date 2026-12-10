cmake_minimum_required(VERSION 4.5...99.0)

project(main VERSION 1.0 LANGUAGES CXX)

set(CMAKE_INTERPROCEDURAL_OPTIMIZATION False)
include(C:/msys64/home/aandr/maker/default.cmake)

set_target_properties(${TARGET} PROPERTIES WIN32_EXECUTABLE True)
target_link_libraries(${TARGET} PRIVATE stdc++exp SDL3 SDL3_ttf SDL3_image)
