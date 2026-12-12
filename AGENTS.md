# AGENTS.md

## Project Context
- **Language and Standard:** C++20.
- **IDE and Build System:** Visual Studio 2022 (MSVC `.sln` solution, targeting Windows / Vulkan).
- **Objective:** Dog Engine is a graphics and game engine (built as a dynamic library) used by demo and game projects such as `HelloTriangle`.

## Directory Structure
- `vs_2022/` — Visual Studio 2022 solution (`DogEngineVulkan.sln`) and project files (**DO NOT edit without permission**). .
- `DogEngine/` — Core engine dynamic library project.
  - `DogEngine/include/` — Public engine headers (`.h` / `.hpp`), including `DogEnginePCH.h`.
  - `DogEngine/src/` — Engine source files (`.cpp`) and internal headers.
  - `DogEngine/resources/` — Engine assets (shaders, textures, icons, etc.).
  - `DogEngine/build/` — Build outputs and generated artifacts (**DO NOT edit or commit**).
  - `DogEngine/vs_2022/` - Visual Studio project files for the engine (**DO NOT edit or commit**). 
- `Apps/` — Demo and game client projects (e.g., `HelloTriangle/`).
  - `Apps/HelloTriangle/include/` — Demo headers.
  - `Apps/HelloTriangle/src/` — Demo source files (`.cpp`).
  - `Apps/HelloTriangle/resources/` — Demo-specific shaders, textures, or assets.
  - `Apps/HelloTriangle/build/` — Demo build outputs (**DO NOT edit or commit**).
  - `Apps/HelloTriangle/vs_2022/` — Visual Studio project files for the Hello Triangle Application (**DO NOT edit or commit**).
- `Externals/` — Third-party dependencies (**DO NOT modify manually**).

## Design and Memory Management Guidelines (C++)
- Write simple, direct, and efficient C++ code with minimal abstractions.
- Strictly apply **RAII** to all resources (memory, files, handles, buffers, Vulkan objects/contexts).
- Make ownership explicit: use `std::unique_ptr` or `std::shared_ptr` only when dynamic or shared ownership is justified. Prefer value types, references, or non-owning views (`std::span`, `std::string_view`, non-owning pointers/references) when ownership is not transferred.
- Avoid unnecessary heap allocations and heavy work in hot loops or frame/render paths.
- Respect struct alignment, padding, and memory layout when interfacing with native APIs, GPU buffers, or serialization.
- Keep declarations in headers and definitions in `.cpp` files (except templates, `inline` functions, or small helpers with clear justification).
- The precompiled header `DogEngine/include/DogEnginePCH.h` must be declared in the cpp files.
- Prefer plain `typedef`s defined in `DogEngine/include/DogEnginePCH.h` for engine scalar/common types when applicable.
- Do not use `auto` for ordinary local variables; write explicit types.
- You can use `auto` only in `for` loops statement.
- Avoid lambdas and complex templates unless strictly necessary and approved.
- Do not introduce new external dependencies without prior approval.
- Review changes for performance and memory overhead before finishing a task.
- Write comments in functions with Doxygen style using @brief, @param, @return, etc.
- The comments must write in English.
- Check for memory leaks and dangling pointers.

## Build and Test Commands
Run from the repository root (adjust paths if running inside `vs_2022/`):
- **Development Build:** `msbuild vs_2022/DogEngineVulkan.sln /p:Configuration=Development /p:Platform=x64`
- **Release Build:** `msbuild vs_2022/DogEngineVulkan.sln /p:Configuration=Release /p:Platform=x64`
- **Runtime check:** Run the built `HelloTriangle` executable to verify startup, rendering, and clean shutdown when graphics/runtime changes are made.

## Agent Scope and Constraints
- Keep changes tightly scoped to the requested task; do not refactor unrelated files without asking first.
- Never modify files under `Externals/` or any `build/` directory, and do not change global system settings without approval.
- Before considering a task complete, build the solution and check for new compiler errors or warnings.