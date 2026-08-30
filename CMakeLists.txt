cmake_minimum_required(VERSION 3.28)

project(Bloodmoon 
    LANGUAGES CXX 
    VERSION 0.1.0
    DESCRIPTION "Bloodmoon C++ Game Engine"
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_CONFIGURATION_TYPES Debug Release)

set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g")
set(CMAKE_CXX_FLAGS_RELEASE "-O3")


find_package(Vulkan 1.4.357 EXACT REQUIRED)

include(FetchContent)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.5.1
)
FetchContent_MakeAvailable(glfw)

FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
)
FetchContent_MakeAvailable(glm)

file(GLOB_RECURSE BLOODMOON_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/source/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp"
)

add_executable(bloodmoon ${BLOODMOON_SOURCES})

target_include_directories(bloodmoon
    PRIVATE
        source
        ${glfw_INCLUDE_DIRS}
        ${glm_SOURCE_DIR}
)

target_compile_options(bloodmoon PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
    -Werror
)

# macOS-specific: suppress unused command line argument warning
if(APPLE)
    target_compile_options(bloodmoon PRIVATE -Wno-unused-command-line-argument)
endif()

target_link_libraries(bloodmoon
    PRIVATE
        Vulkan::Vulkan
        glfw
)

# Copy shaders next to the executable so relative paths resolve at runtime
# regardless of the working directory the binary is launched from.
add_custom_command(TARGET bloodmoon POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/shaders
    $<TARGET_FILE_DIR:bloodmoon>/shaders
)
