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
  Prefer `#include "..."` for project headers, `#include <...>` for external.
- Vulkan types and calls are used directly (no abstraction layer yet). Follow
  the existing minimal style rather than introducing a renderer framework
  unless asked.
