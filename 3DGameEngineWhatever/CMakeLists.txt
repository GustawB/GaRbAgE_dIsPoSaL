cmake_minimum_required(VERSION 3.28.3)
project(RayCaster)

# Set the output directory for built objects.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

find_package(SDL3 REQUIRED CONFIG REQUIRED COMPONENTS SDL3-shared)

# Create your game executable target
add_executable(main WIN32 main.c)

# Create the PlayerMovement static library
add_library(PlayerMovement STATIC PlayerMovement.c)
target_link_libraries(PlayerMovement PRIVATE m)

# Set include directories
target_include_directories(PlayerMovement PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(main PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Link the SDL3 library
target_link_libraries(main PRIVATE SDL3::SDL3 m PlayerMovement)
