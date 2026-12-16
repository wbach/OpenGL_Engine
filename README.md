
# BEngine

A personal C++20 game engine project focused on real-time rendering, graphics APIs, game systems, and tooling.

<p align="center">
  <img src="Docs/Images/main-renderer.png" alt="BEngine - main renderer" width="900">
</p>

## Overview

BEngine is a custom game engine developed in C++20. It combines a real-time rendering pipeline, modular engine architecture, third-party library integrations, and supporting development tools.

The engine is primarily developed around its OpenGL renderer. DirectX 11 is available as a basic backend, Vulkan is experimental and under active development, and WebGPU is at a very early experimental stage.

This repository contains the engine, editor, tests, benchmarks, and a standalone runner executable rather than a complete game. Projects created with the editor can be loaded and run using the standalone runner without launching the editor.

Separate example game projects developed using BEngine are not included in this repository.

## Architecture

The engine is organized into decoupled CMake targets, with separate modules for core utilities, common systems, input, graphics APIs, the game engine, and networking.

These modules are used by the runtime, editor, server, test suites, and benchmarks.

### Main components

- **GameEngineLib**
  - Engine lifecycle and main loop
  - Scene graph and GameObject hierarchy
  - Component-based architecture
  - Renderer management
  - Resource management
  - Physics, navigation, and AI subsystems

- **GraphicsApiLib**
  - Abstract graphics API interfaces
  - Framebuffer and window management
  - Backend-independent rendering interfaces

- **Graphics backends**
  - OpenGL
  - DirectX 11
  - Vulkan (experimental)
  - WebGPU (early experimental stage)

- **WxEditor**
  - Scene and project editing
  - Component property inspection
  - Terrain and environment editing

- **Runtime**
  - Standalone executable for loading and running engine projects

### Architectural highlights

- **Renderer abstraction:** Graphics API interfaces separate engine and rendering code from specific graphics backends. Renderer factories allow switching between forward and deferred rendering pipelines.

- **Scene graph and component system:** Hierarchical GameObjects, transform propagation, component lifecycle management, and component dependencies.

- **Component reflection and hot-reloading:** Component metadata is used for XML scene serialization and automatic property inspection in the editor. External component libraries can be reloaded at runtime.

- **Resource management:** CPU-side resource loading and caching are separated from GPU resource creation and updates, which are scheduled for execution on the render thread.

- **Multithreading:** Rendering, scene updates, physics, and other engine operations are coordinated using dedicated threads and thread synchronization mechanisms.

- **Dependency injection and testability:** Engine subsystems depend on interfaces, allowing selected modules to be tested independently using mocks without requiring a graphics context.

## Features

### Rendering

- OpenGL renderer (primary backend)
- Deferred rendering and forward rendering paths
- Shadow mapping
- Screen-space ambient occlusion (SSAO)
- God rays / volumetric light scattering
- Fast Approximate Anti-Aliasing (FXAA)
- Water rendering with reflection and refraction
- Frustum culling of scene objects using the camera's view-projection matrix
- Instanced rendering using GPU storage buffers
- Shader-based procedural geometry generation for vegetation, including grass clusters and tree leaves
- Batched rendering of grouped scene objects to reduce draw calls
- Basic DirectX 11 backend
- Experimental Vulkan backend
- Early experimental WebGPU support

### World and environment systems

- Procedural terrain generation using noise-based heightmaps
- Loading of pre-existing heightmaps
- Mesh-to-heightmap conversion for adapting mesh-based environments to the terrain system
- Triangle-strip-based terrain rendering
- Grid-based terrain partitioning with frustum culling to skip invisible terrain sections
- Procedural tree generation
- Vegetation and instanced grass rendering
- Terrain and environment editing tools

### Animation and character systems

- Skeletal animation system using Assimp
- Multiple render components per GameObject
- Modular character rendering with interchangeable equipment and clothing

### Navigation

- A* pathfinding
- Basic entity navigation

### AI and gameplay systems

- NPC routines and behaviour (in development)
- Combat and reaction systems (in development)

### Physics and audio

- Bullet Physics integration
- Spatial audio using miniaudio

### Asset loading and serialization

- Assimp integration for 3D model importing
- Custom OBJ loader
- FreeImage integration for image and texture loading
- SDL_ttf integration for font loading and rendering
- Custom binary data loading and serialization
- XML-based scene serialization

### User interface

- GUI system
- Inventory system

### Editor and tools

- wxWidgets-based editor
- Scene and project editing
- Component property inspection
- Terrain and environment editing

### Experimental Features

- Quadtree-based terrain rendering with tessellation (work in progress, not fully validated).

### Testing and benchmarking

- Unit and integration tests
- Tests covering engine components, controllers, AI-related systems, and terrain queries
- Google Benchmark integration for performance measurements
- Benchmarks for GPU resource loading, navigation, and image processing

## Screenshots

### Editor and game systems

<p align="center">
  <img src="Docs/Images/editor.png" alt="BEngine editor" width="850">
</p>

<p align="center">
  <img src="Docs/Images/inventory_stats.png" alt="Inventory interface" width="850">
</p>

### Example game project

The following screenshots and gameplay footage come from a separate RPG project developed using BEngine. This project is not included in this repository.

<p align="center">
  <img src="Docs/Images/dialog.png" alt="RPG dialogue system" width="850">
</p>

<p align="center">
  <img src="Docs/Images/pause.png" alt="RPG pause menu" width="850">
</p>

<p align="center">
  <img src="Docs/Images/withSword.png" alt="RPG character equipped with a sword" width="850">
</p>

<p align="center">
  <img src="Docs/Images/demo.gif" alt="RPG gameplay footage" width="850">
</p>

## Dependencies

The project uses several third-party libraries, including:

- Assimp
- Bullet Physics
- FreeImage
- GLEW
- GLM
- Google Benchmark
- magic_enum
- miniaudio
- RapidJSON
- RapidXML
- SDL2
- SDL_ttf
- wxWidgets

Required dependency sources, CMake/build files, and Windows binaries and DLLs are packaged separately in the `Tools.zip` archive.

To download and prepare them, run the helper script from `ProjectUtils`:

```bash
cd ProjectUtils
python3 ./getDataAndTools.py Tools.zip
```

The download source must be accessible for this step to complete.

Game-specific assets and project data are managed separately by individual projects.

## Building

The project uses **CMake** and requires a **C++20-compatible compiler**.

### CMake options

The following options control which project components are built:

| Option | Default | Description |
|---|---:|---|
| `BUILD_ALL` | `OFF` | Enables the main project components |
| `BUILD_UTILS` | `OFF` | Build engine utilities |
| `BUILD_UTILS_NETWORK` | `OFF` | Build network utilities |
| `BUILD_UTILS_NETWORK_TESTS` | `OFF` | Build network utility tests |
| `BUILD_COMMON` | `OFF` | Build common components |
| `BUILD_GAME_ENGINE` | `ON` | Build the game engine |
| `BUILD_TESTS` | `OFF` | Build engine tests |
| `BUILD_BENCHMARK` | `OFF` | Build Google Benchmark targets |
| `BUILD_GAME` | `ON` | Build the standalone runner executable |
| `BUILD_RPG_GAME_SERVER` | `OFF` | Build the RPG game server |
| `BUILD_WX_EDITOR` | `OFF` | Build the wxWidgets editor |
| `BUILD_WEB_GPU_GAME` | `OFF` | Build the experimental WebGPU configuration |

Some options automatically enable their required components. For example, enabling `BUILD_GAME`, `BUILD_TESTS`, or `BUILD_WX_EDITOR` also enables several engine dependencies.

`BUILD_ALL` enables the main project components, but does not enable every optional configuration, such as benchmarks or the WebGPU build.

### Linux

The project can be configured using CMake with Ninja.

Example — configure and build the runner and tests:

```bash
cmake -S Solutions/CMake -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DBUILD_GAME=ON \
    -DBUILD_TESTS=ON

cmake --build build -j"$(nproc)"
```

When running OpenGL applications with Mesa, the following environment variables may be useful if an OpenGL version override is required:

```bash
MESA_GLSL_VERSION_OVERRIDE=450 \
MESA_GL_VERSION_OVERRIDE=4.5 \
./TestGlGame
```

### Windows

The project can be configured and built using **CMake** with LLVM/Clang.

Alternatively, Visual Studio project and solution files can be generated using the helper script:

```bash
./ProjectUtils/prepareAllProjects.sh
```

Run the script from a compatible shell environment, such as Git Bash. Generated Visual Studio projects can then be opened and built using Visual Studio.

For a direct CMake build, select the desired generator and compiler:

```bash
cmake -S Solutions/CMake -B build
cmake --build build --config Release
```

The exact generator and compiler configuration depend on the installed toolchain.

## Notes

- The OpenGL backend is the primary and most developed rendering backend.
- The DirectX 11 backend currently has more limited functionality than the OpenGL renderer.
- The Vulkan backend is experimental and still under development.
- WebGPU support is at a very early experimental stage.
- AI and gameplay systems are still being developed.
- The RPG project shown in the screenshots is separate and is not included in this repository.
- Build configurations and optional components may vary depending on the platform and installed toolchain.

## Additional build configurations

### Linux — Ninja with distcc

An alternative configuration used for development with `distcc`:

```bash
cmake -G Ninja ../Solutions/CMake \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DBUILD_GAME=ON \
    -DBUILD_WX_EDITOR=ON \
    -DBUILD_TESTS=ON \
    -DCMAKE_C_COMPILER_LAUNCHER="distcc" \
    -DCMAKE_CXX_COMPILER_LAUNCHER="distcc"
```
