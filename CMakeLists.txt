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

FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 2c980bb59875b0d32144a71867fbdebb2f77cd20
)
FetchContent_MakeAvailable(stb)

# Dear ImGui has no CMake support of its own: build the core sources plus the
# GLFW and Vulkan backends into a static library. Warnings are suppressed for
# this third-party code only; the bloodmoon target keeps its strict flags.
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.92.9b
)
FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
)
target_include_directories(imgui SYSTEM PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui PUBLIC glfw Vulkan::Vulkan)
target_compile_options(imgui PRIVATE -w)

file(GLOB_RECURSE BLOODMOON_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/source/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp"
)

add_executable(bloodmoon ${BLOODMOON_SOURCES})

target_include_directories(bloodmoon
    PRIVATE
        source
)

target_include_directories(bloodmoon SYSTEM PRIVATE
        ${glfw_INCLUDE_DIRS}
        ${glm_SOURCE_DIR}
        ${stb_SOURCE_DIR}
)

target_compile_options(bloodmoon PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
    -Werror
)

target_compile_definitions(bloodmoon PRIVATE VULKAN_HPP_NO_STRUCT_CONSTRUCTORS)

target_precompile_headers(bloodmoon PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/source/Core/BMPCH.h"
)

# macOS-specific: suppress unused command line argument warning
if(APPLE)
    target_compile_options(bloodmoon PRIVATE -Wno-unused-command-line-argument)
endif()

target_link_libraries(bloodmoon
    PRIVATE
        Vulkan::Vulkan
        glfw
        imgui
)

# --- Shader compilation -------------------------------------------------------
# Locate a SPIR-V compiler, preferring glslc (shaderc) and falling back to
# glslangValidator. Hard-fail at configure time if neither is available.
find_program(GLSL_COMPILER
    NAMES glslc glslangValidator
    REQUIRED
)

# glslc produces Vulkan SPIR-V by default; glslangValidator needs -V to target it.
if(GLSL_COMPILER MATCHES "glslangValidator")
    set(GLSL_COMPILE_FLAGS -V)
else()
    set(GLSL_COMPILE_FLAGS)
endif()

# Glob all shader sources so new stages are picked up on reconfigure.
file(GLOB SHADER_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.vert"
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.frag"
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.comp"
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.geom"
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.tesc"
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.tese"
)

# One custom command per shader, emitting <source>.spv next to the source.
# .spv files are gitignored, so this writes into the source tree without churn.
set(SHADER_OUTPUTS "")
foreach(SHADER_SOURCE ${SHADER_SOURCES})
    set(SHADER_OUTPUT "${SHADER_SOURCE}.spv")
    get_filename_component(SHADER_NAME "${SHADER_SOURCE}" NAME)
    add_custom_command(
        OUTPUT "${SHADER_OUTPUT}"
        COMMAND "${GLSL_COMPILER}" ${GLSL_COMPILE_FLAGS} -o "${SHADER_OUTPUT}" "${SHADER_SOURCE}"
        DEPENDS "${SHADER_SOURCE}"
        COMMENT "Compiling SPIR-V: ${SHADER_NAME}"
        VERBATIM
    )
    list(APPEND SHADER_OUTPUTS "${SHADER_OUTPUT}")
endforeach()

# Aggregate target for shader-only rebuilds: cmake --build ... --target BloodmoonShaders
add_custom_target(BloodmoonShaders ALL
    DEPENDS ${SHADER_OUTPUTS}
)

# Compile shaders before linking bloodmoon.
add_dependencies(bloodmoon BloodmoonShaders)

# Copy shaders next to the executable so relative paths resolve at runtime
# regardless of the working directory the binary is launched from.
# A POST_BUILD command only fires when bloodmoon relinks, so a shader-only
# edit would leave the build-dir copy stale. Use a custom target instead:
# custom targets have no output stamp and re-run every build, guaranteeing
# the copy always reflects the freshly compiled .spv files.
add_custom_target(CopyShaders ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/shaders
        $<TARGET_FILE_DIR:bloodmoon>/shaders
    DEPENDS ${SHADER_OUTPUTS}
    COMMENT "Copying shaders next to executable"
    VERBATIM
)
add_dependencies(CopyShaders BloodmoonShaders)
add_dependencies(bloodmoon CopyShaders)

# Copy textures next to the executable, mirroring CopyShaders, so the runtime
# relative path "textures/Statue.jpg" resolves regardless of the working
# directory the binary is launched from.
add_custom_target(CopyTextures ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/textures
        $<TARGET_FILE_DIR:bloodmoon>/textures
    COMMENT "Copying textures next to executable"
    VERBATIM
)
add_dependencies(bloodmoon CopyTextures)
