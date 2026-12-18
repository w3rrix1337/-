cmake_minimum_required(VERSION 3.10)
project(RustCraftR36S CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(USE_GLES2 "Build for OpenGL ES 2.0 (R36S/PortMaster)" ON)

find_package(SDL2 REQUIRED)

file(GLOB SOURCES "src/*.cpp")
add_executable(rustcraft ${SOURCES})

target_include_directories(rustcraft PRIVATE ${SDL2_INCLUDE_DIRS} src)

if(USE_GLES2)
    target_compile_definitions(rustcraft PRIVATE USE_GLES2=1)
    target_link_libraries(rustcraft PRIVATE ${SDL2_LIBRARIES} GLESv2 m pthread)
else()
    find_package(OpenGL REQUIRED)
    target_link_libraries(rustcraft PRIVATE ${SDL2_LIBRARIES} ${OPENGL_LIBRARIES} m pthread)
endif()

target_compile_options(rustcraft PRIVATE -O3 -ffast-math -Wall -Wno-unused-result)
