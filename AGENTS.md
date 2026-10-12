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

Single executable, no libraries. Everything lives under `source/`, collected
by `file(GLOB_RECURSE)` in `CMakeLists.txt` — adding a new `.h`/`.cpp` pair
under `source/` is picked up automatically on the next configure; no manual
registration. `source/` remains the include root: project includes are
folder-prefixed relative to it (`#include "Core/BMWindow.h"`,
`#include "Renderer/BMRenderer.h"`). Module map:

```
source/Game/main.cpp   int main(); constructs BMGame and runs it
source/Game/BMGame.{h,cpp} Top-level engine loop (Run) only; owns window,
                        device, and renderer by value
source/Renderer/BMRenderer.{h,cpp} All rendering logic (DrawFrame/
                        RecordCommandBuffer), per-frame-in-flight sync objects,
                        command buffers, uniform buffers and descriptor sets,
                        pipeline/swapchain creation, texture image and sampler,
                        model loading
source/Core/BMImage.{h,cpp} Static image helpers: CreateImageView/CreateImage/
                        TransitionImageLayout/CopyBufferToImage
source/Core/BMWindow.{h,cpp}    GLFW window + surface creation
source/Core/BMEngineDevice.{h,cpp} Vulkan instance/physical/logical device,
                              single graphics+present queue, command pool,
                              buffer helpers (class is BMDevice)
source/Core/BMPCH.h     Precompiled header shared by all modules
source/Renderer/BMSwapChain.{h,cpp} Swapchain and image views only (dynamic
                              rendering — no render pass, framebuffers, or
                              depth resources)
source/Renderer/BMPipeline.{h,cpp} Graphics pipeline wrapper
                              (vk::PipelineRenderingCreateInfo)
source/Renderer/BMModel.{h,cpp}  Mesh class: vertex + index buffers with
                              staging uploads
```

All types live in the global namespace (UE-style — no `BloodMoon` namespace).
Vulkan types and calls are used
directly — no abstraction layer. Follow the existing minimal style rather than
introducing a renderer framework unless asked.

## Toolchain

- C++23 (`CMAKE_CXX_STANDARD 23`, required, no extensions).
- Vulkan 1.4.357 exact — must match the installed SDK. Do not relax to a range.
- Dependencies are pulled via `FetchContent`, not system packages:
  - glfw 3.5.1
  - glm 1.0.3
- Do not add `find_package` for glfw/glm or vendor their sources manually.

## Compile flags — warnings are errors

The target compiles with `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror`.
Code that triggers a warning will not build. In particular:

- Watch `-Wconversion`: prefer explicit casts over implicit narrowing. Use the
  `{}`-initializer form for narrowing-sensitive constructions.
- Watch `-Wshadow`: do not reuse names from outer scopes.

New code must be clean under these flags before it is considered done.

## Conventions

- Headers use the Vulkan/GLFW/GLM includes already present in `source/main.cpp`
  as the reference style. `#define GLFW_INCLUDE_VULKAN` before `GLFW/glfw3.h`.
  `GLM_FORCE_RADIANS` and `GLM_FORCE_DEPTH_ZERO_TO_ONE` before GLM headers.
- Keep `source/` as the include root (`target_include_directories ... source`).
  Prefer `#include "..."` for project headers, `#include <...>` for external
  and std-lib headers.
- Header guard: `#pragma once` (every existing header).
- Include order: own header's corresponding `.h` first (in `.cpp`), then std-lib,
  then project headers, then external. Group with a blank line between groups
  where the file already does so.

### Naming

- No namespaces: all types live in the global namespace. Do not reintroduce
  `namespace BloodMoon`.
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

- Engine modules are non-copyable: delete the copy ctor and copy assignment.
  `BMDevice` also deletes move. Follow the existing pattern for new owning
  types.
- `BMGame` owns window, device, and renderer by value as direct members;
  constructor argument order in `BMGame` is significant (members initialize in
  declaration order). `BMRenderer` holds references to the device and window
  and owns its pipeline/model/swapchain via `std::unique_ptr`.
- Vulkan handles owned by a class are created in its constructor and
  destroyed in its destructor.

### Style notes

- Indentation is mixed across files (some tabs, some spaces). Match the
  file you are editing; do not reformat untouched code.
- Brace style: Allman (opening brace on its own line) in `main.cpp` and most
  modules; `BMEngineDevice` uses K&R in places. Match the surrounding file.
- Prefer `{}`-initializer construction for narrowing-sensitive and value
  initialization (`BMGame Game{}`, `VkPhysicalDevice = VK_NULL_HANDLE`).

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
