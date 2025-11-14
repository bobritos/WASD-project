cmake_minimum_required(VERSION 3.20)
project(WASD_Project LANGUAGES C CXX)

# ----- Basics -----
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Warnings
if (MSVC)
  add_compile_options(/W4 /permissive- /MP)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ----- Dependencies from vcpkg -----
# Make sure you installed (x64): glfw3 glm assimp stb
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
# stb is header-only in vcpkg
find_package(unofficial-stb CONFIG REQUIRED)

# ----- Sources -----
set(PROJECT_SOURCES
  Main.cpp
  Camera.cpp
  Shader.cpp
  glad.c           # <- ensure this file name matches exactly
)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})

# Your own public headers live in ./include
target_include_directories(${PROJECT_NAME} PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Skinning constants (tune if needed)
target_compile_definitions(${PROJECT_NAME} PRIVATE
  MAX_BONES=100
  MAX_WEIGHTS=4
)

# ----- Link -----
if (WIN32)
  target_link_libraries(${PROJECT_NAME} PRIVATE opengl32)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
  glfw
  glm::glm
  assimp::assimp
  unofficial::stb::stb
)

# ----- Copy Assimp DLL next to the exe (dynamic vcpkg build) -----
if (WIN32)
  add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "$<TARGET_FILE:assimp::assimp>"
      "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
  )
endif()

# ----- (Optional) copy assets/shaders to the build output -----
# Uncomment and rename folders to match your repo if you have them.
# foreach(_dir assets shaders models)
#   if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_dir}")
#     add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
#       COMMAND ${CMAKE_COMMAND} -E copy_directory
#         "${CMAKE_CURRENT_SOURCE_DIR}/${_dir}"
#         "$<TARGET_FILE_DIR:${PROJECT_NAME}>/${_dir}")
#   endif()
# endforeach()

# VS solution grouping (nice to have)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${PROJECT_SOURCES})
