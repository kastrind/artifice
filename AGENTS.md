# Artifice Engine — AI Agent Instructions

Artifice is a multi-threaded C++ 3D game engine and level editor using SDL2, OpenGL (GLEW), GLM, and Google Test.

## Build and Test Workflows

- **Build Main Executable**: `make all` (compiles and links `artifice`)
- **Build & Run Tests**: `make test` (compiles and executes Google Test binary `artifice_tests`)
- **Incremental Build**: `make build` (compiles object files and links executable)
- **Clean Build Artifacts**: `make clean` (removes object files and executables)

## Architecture Overview

- **Window & Context Initialization**: [Initiator.h](Initiator.h) handles SDL2 window creation, OpenGL 3.1 Core context setup, and INI configuration loading.
- **Rendering Engine**: [Engine3D.h](Engine3D.h) manages the rendering loop in a separate `std::thread`. State changes and termination rely on `std::atomic<bool>` flags and `std::mutex` locks.
- **Input & Events**: [EventController.h](EventController.h) translates SDL keyboard and mouse events into game actions and camera motion.
- **Scene & World State**: [Level.h](Level.h) manages level entities, models, light sources, camera, and collision bounds.
- **Hierarchical Models**: [CompoundModel.h](CompoundModel.h) handles composite binary model loading (`.cmdl` files) with circular dependency detection.
- **Shader Pipeline**: [ShaderProgram.h](ShaderProgram.h) and [ArtificeShaderProgram.h](ArtificeShaderProgram.h) manage GLSL shader loading, compilation, and uniform updates.
- **Configuration**: [Configuration.h](Configuration.h) defines runtime settings parsed from [configuration.ini](configuration.ini).

## Directory Structure

- `shaders/`: GLSL shader sources (`.glvs` for vertex shaders, `.glfs` for fragment shaders).
- `assets/`: Runtime resource files (`compoundModels/*.cmdl`, `textures/`, `cubemaps/`, `presets/`).
- `levels/`: Level data files (`*.lvl`).
- `tests/`: Google Test suite source files ([tests/geometry_tests.cpp](tests/geometry_tests.cpp), [tests/lighting_tests.cpp](tests/lighting_tests.cpp), [tests/test_main.cpp](tests/test_main.cpp)).
- `imgui/`: Dear ImGui GUI library sources.

## Key Conventions & Pitfalls

1. **OpenGL Context Initialization**: The OpenGL context must be initialized via `Initiator` before compiling shaders or creating OpenGL textures/buffers.
2. **Relative Resource Paths**: All resource paths (`shaders/`, `assets/`, `levels/`) are resolved relative to the executable runtime working directory.
3. **Threading & Concurrency**: The `Engine3D` rendering loop runs on a dedicated background thread. Ensure shared state access between input/main thread and render thread is synchronized via mutex or atomic variables.
4. **Circular Dependency Guards**: `CompoundModel` tracks loaded IDs during recursive model parsing to avoid infinite dependency loops.
5. **Testing**: Run `make test` after making changes to geometry algorithms or engine math to verify test suite health.
