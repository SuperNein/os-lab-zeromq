cmake_minimum_required(VERSION 3.16)
project(lab CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# default: Debug
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type: Debug | Release | RelWithDebInfo" FORCE)
endif()

add_library(compiler_warnings INTERFACE)
target_compile_options(compiler_warnings INTERFACE -Wall -Wextra -Wpedantic -Werror)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# child
add_executable(child
    src/child.cpp
    src/node.cpp
    src/channel.cpp
    src/message.cpp
)

target_include_directories(child PRIVATE include)
target_link_libraries(child PRIVATE compiler_warnings zmq)

# parent
set(PARENT_SOURCES
    src/parent.cpp
    src/process.cpp
    src/tree.cpp
    src/channel.cpp
    src/message.cpp
)

add_executable(parent ${PARENT_SOURCES})
target_include_directories(parent PRIVATE include)
target_link_libraries(parent PRIVATE compiler_warnings zmq)

target_compile_definitions(parent PRIVATE
    CHILD_PATH="$<TARGET_FILE:child>"
)
add_dependencies(parent child)
