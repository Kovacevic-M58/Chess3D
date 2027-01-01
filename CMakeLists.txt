# Za macOS/Linux. Na Windows-u otvoriti Chess3D.sln u Visual Studio.
# macOS: brew install glfw glew glm cmake
#        cmake -S . -B build && cmake --build build && cd build && ./Chess3D
cmake_minimum_required(VERSION 3.16)
project(Chess3D CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm REQUIRED)

add_executable(Chess3D
    Main.cpp ChessLogic.cpp Game.cpp Scene.cpp Shapes.cpp Util.cpp)

target_link_libraries(Chess3D PRIVATE OpenGL::GL glfw GLEW::GLEW glm::glm)

if(APPLE)
    target_compile_definitions(Chess3D PRIVATE GL_SILENCE_DEPRECATION)
endif()

# Program cita sejdere i res/ relativnim putanjama, pa ih kopiramo pored izvrsnog fajla.
# Zaseban cilj (ALL), da se kopiraju i kad se promeni samo sejder ili tekstura.
add_custom_target(Chess3DResources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/phong.vert ${CMAKE_SOURCE_DIR}/phong.frag
        ${CMAKE_SOURCE_DIR}/overlay.vert ${CMAKE_SOURCE_DIR}/overlay.frag ${CMAKE_BINARY_DIR}
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/res ${CMAKE_BINARY_DIR}/res)
