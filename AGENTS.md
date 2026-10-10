# Bloodmoon

Bloodmoon is a C++23 Vulkan game engine. Target platform is macOS.

## Build

CMake project. Build out-of-source into the existing build directories; do not
build in-tree.

```sh
cmake -S . -B cmake-build-debug   -DCMAKE_BUILD_TYPE=Debug
cmake -S . -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-debug
```

`cmake-build-debug/` and `cmake-build-release/` are gitignored — safe to delete
and regenerate. `source/` is the source root; `source/main.cpp` is the entry
point that produces the `bloodmoon` executable.

## Architecture

Single executable (plus the third-party `imgui` static library built by the
same CMake project). Everything lives under `source/`, collected
by `file(GLOB_RECURSE)` in `CMakeLists.txt` — adding a new `.h`/`.cpp` pair
under `source/` is picked up automatically on the next configure; no manual
registration. Module map:

```
source/main.cpp        int main(); constructs BloodMoon::BMGame and runs it
source/BMPCH.h         Precompiled header: std-lib includes, GLFW, vulkan_raii.hpp,
                        and GLM with the project-wide defines. Every header
                        includes BMPCH.h instead of individual includes
source/BMGame.{h,cpp}  Top-level engine loop (Run) only; owns window, device,
                        and renderer by value
source/BMRenderer.{h,cpp} All rendering logic (DrawFrame/RecordCommandBuffer),
                        per-frame-in-flight sync objects, command buffers,
                        uniform buffers and descriptor sets, pipeline/swapchain
                        creation, texture image and sampler, depth image and
                        format selection, model loading
source/BMImage.{h,cpp} Static image helpers: CreateImageView/CreateImage/
                        TransitionImageLayout/CopyBufferToImage
source/BMWindow.{h,cpp}        GLFW window + surface creation
source/BMEngineDevice.{h,cpp} Vulkan instance/physical/logical device, single
                              graphics+present queue, command pool, buffer
                              helpers (class is BMDevice)
source/BMSwapChain.{h,cpp}    Swapchain and image views only (dynamic rendering
                              — no render pass, framebuffers, or depth
                              resources; depth is owned by BMRenderer)
source/BMPipeline.{h,cpp}     Graphics pipeline wrapper: PipelineConfigInfo
                              struct + DefaultPipelineConfigInfo, built around
                              vk::PipelineRenderingCreateInfo
source/BMEditor.{h,cpp}       ImGui layer: context, GLFW/Vulkan backends,
                              per-frame UI build (BuildFrame) and per-image
                              recording (Render takes the image view + extent)
source/BMModel.{h,cpp}        Mesh class: vertex (position/colour/texcoord) +
                              index buffers with staging uploads
```

All types live in the `namespace BloodMoon`. Vulkan is used directly through
the vulkan-hpp C++ bindings — handles are `vk::raii::*` wrappers
(`vk::raii::Buffer`, `vk::raii::DeviceMemory`, `vk::raii::ImageView`, ...),
not raw `Vk*` handles, so ownership is RAII and no manual `destroy` calls or
custom destructors are needed. The build defines
`VULKAN_HPP_NO_STRUCT_CONSTRUCTORS`, and `BMPCH.h` defines
`VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS` (out-of-date on
acquire/present is a return value, not a throw). Follow the existing minimal
style rather than introducing a renderer framework unless asked.

## Toolchain

- C++23 (`CMAKE_CXX_STANDARD 23`, required, no extensions).
- `source/BMPCH.h` is the target's precompiled header
  (`target_precompile_headers`); shared std-lib/Vulkan/GLFW/GLM includes belong
  there, not repeated in every file.
- Vulkan 1.4.357 exact — must match the installed SDK. Do not relax to a range.
- Dependencies are pulled via `FetchContent`, not system packages:
  - glfw 3.5.1
  - glm 1.0.3
  - stb (pinned commit `2c980bb`, used for `stb_image.h` texture loading)
  - imgui v1.92.9b — built into a static `imgui` library from the core sources
    plus the GLFW and Vulkan backends, with warnings suppressed (`-w`) for that
    third-party target only
- Do not add `find_package` for glfw/glm/stb/imgui or vendor their sources
  manually.

## Compile flags — warnings are errors

The target compiles with `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror`.
Code that triggers a warning will not build. In particular:

- Watch `-Wconversion`: prefer explicit casts over implicit narrowing. Use the
  `{}`-initializer form for narrowing-sensitive constructions.
- Watch `-Wshadow`: do not reuse names from outer scopes.

New code must be clean under these flags before it is considered done.

## Conventions

- Shared includes live in `source/BMPCH.h`: std-lib headers, then
  `#define GLFW_INCLUDE_VULKAN` before `GLFW/glfw3.h`, then
  `vulkan/vulkan_raii.hpp`, then `GLM_FORCE_RADIANS`,
  `GLM_FORCE_DEPTH_ZERO_TO_ONE`, and `GLM_FORCE_DEFAULT_ALIGNED_GENTYPES`
  before the GLM headers. Headers include `BMPCH.h` first rather than
  repeating these defines or includes.
- Keep `source/` as the include root (`target_include_directories ... source`).
  Prefer `#include "..."` for project headers, `#include <...>` for external
  and std-lib headers.
- Header guard: `#pragma once` (every existing header).
- Include order: own header's corresponding `.h` first (in `.cpp`), then std-lib,
  then project headers, then external. Group with a blank line between groups
  where the file already does so.

### Naming

- Namespace: `BloodMoon` (PascalCase), one per file.
- Classes: `BM` prefix + PascalCase noun — `BMGame`, `BMWindow`, `BMDevice`,
  `BMSwapChain`, `BMPipeline`. New engine types should follow the `BM` prefix.
  Note: `BMEngineDevice.{h,cpp}` defines class `BMDevice` (file name and class
  name differ) — match the existing class name when editing, do not rename
  unless asked.
- Structs: PascalCase, no prefix (`SwapChainSupportDetails`,
  `QueueFamilyIndices`).
- Methods: PascalCase (`Run`, `CreatePipeline`, `DrawFrame`, `GetExtent`).
- Members: PascalCase. Private Vulkan handles use a trailing underscore when a
  name would collide with an accessor (`Device_`, `Surface_`, `GraphicsQueue_`,
  `PresentQueue_`); otherwise no suffix (`Instance`, `CommandPool`). Match the
  surrounding file's choice.
- Constants: `static constexpr` in PascalCase (`WIDTH`, `HEIGHT`).

### Ownership & non-copyability

- Engine modules are non-copyable and non-movable: delete the copy and move
  ctors and assignment operators. Follow the existing pattern for new owning
  types.
- `BMGame` owns window, device, and renderer by value as direct members;
  constructor argument order in `BMGame` is significant (members initialize in
  declaration order). `BMRenderer` holds references to the device and window
  and owns its pipeline/model/swapchain/editor via `std::unique_ptr`.
- Vulkan handles are `vk::raii::*` members initialized to `nullptr` and
  assigned in a constructor `Create*` method; the RAII wrapper destroys them
  automatically, so destructors are `= default`. Do not write manual
  destroy calls.

### Style notes

- Indentation is mixed across files (some tabs, some spaces). Match the
  file you are editing; do not reformat untouched code.
- Brace style: Allman (opening brace on its own line) in `main.cpp` and most
  modules; `BMEngineDevice` uses K&R in places. Match the surrounding file.
- Prefer `{}`-initializer construction for narrowing-sensitive and value
  initialization (`BloodMoon::BMGame Game{}`,
  `vk::raii::Buffer VertexBuffer = nullptr`).

## Shaders

`shaders/` holds GLSL source files (`.vert`, `.frag`, `.comp`, `.geom`,
`.tesc`, `.tese`). CMake compiles them to SPIR-V automatically:

- `find_program(GLSL_COMPILER)` locates `glslc` (shaderc) or `glslangValidator`
  at configure time; the build hard-fails if neither is found.
- One custom command per shader source emits `<source>.spv` next to the source.
  `.spv` files are gitignored.
- The `BloodmoonShaders` custom target aggregates all shader outputs; the
  `CopyShaders` custom target copies the `shaders/` directory next to the
  executable so runtime relative paths resolve regardless of launch working
  directory. Both targets are dependencies of `bloodmoon`.
- New shader sources are picked up automatically on reconfigure via `file(GLOB
  CONFIGURE_DEPENDS)`.

Do not add a new shader-build mechanism; the existing CMake targets handle
compilation and copying.

## Textures

`textures/` holds image assets (`Statue.jpg` currently). The `CopyTextures`
custom target copies the directory next to the executable so runtime relative
paths resolve regardless of launch working directory; it is a dependency of
`bloodmoon`. Load them with `stb_image.h` (`stbi_load`) via relative paths
like `"textures/Statue.jpg"`; free pixel data with `stbi_image_free`. New
textures are picked up on any rebuild (the copy target has no output stamp).
