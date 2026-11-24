# SculptorTools for U++

**SculptorTools** is a comprehensive 3D graphics nest for the [U++](https://www.ultimatepp.org/) framework. It provides a unified API for embedding 3D rendering pipelines into standard U++ desktop applications as well as windowless console tools.

This repository contains two distinct rendering packages that share a similar API but serve different backend requirements: a pure CPU software rasterizer (**Sculptor**) and a hardware-accelerated OpenGL component (**SculptorCtrl**).


## Sculptor (Software Rasterization)

A lightweight, **headless**, fully programmable 3D software rasterization pipeline. It renders geometry directly into standard U++ `Image` buffers entirely on the CPU, providing complete 3D capabilities without relying on external hardware graphics APIs like OpenGL or Vulkan.

-   **Multithreaded Performance:** Lock-free scanline rendering automatically scales across available CPU cores using U++'s native worker threads.
-   **Programmable C++ Pipeline:** Intercept the pipeline using C++ hooks for custom texture samplers, pixel shaders (cel-shading, rim lighting), post-processing, and non-linear NDC converters (fisheye, VR).
-   **Advanced Texturing:** Features perspective-correct mapping with optional bilinear filtering and per-pixel LOD mipmapping.
-   **Asset Management:** Includes a built-in Wavefront `.obj` ASCII parser alongside procedural shape generation.


## SculptorCtrl (Hardware Acceleration)

A hardware-accelerated 3D graphics component built natively as a U++ `Ctrl`. Powered by core-profile OpenGL, it embeds a programmable rendering pipeline into standard U++ GUI layouts and supports windowless offscreen rendering in console applications.

-   **Modern OpenGL Integration:** Utilizes Vertex Array Objects (VAOs), Vertex Buffer Objects (VBOs), and hardware-accelerated rasterization via the `ModelGL` container.
-   **Headless & Offscreen Rendering:** Renders directly into U++ `Image` buffers with configurable hardware MSAA, supersampling, transparent backgrounds, and physical DPI sizing, without requiring a realized window on Windows (WGL) or POSIX (GLX/EGL).
-   **Programmable GLSL Shaders:** Full support for custom vertex and fragment shaders, complete with dynamic uniform binding (`float`, `Point3D`, `RGBA`), optional binary shader caching, and multi-light management.
-   **Post-Processing & Screen Effects:** Built-in Framebuffer Object (FBO) support for screen-space fragment shaders, enabling retro CRT filters, barrel distortion, chromatic aberration, and bloom.
-   **Asset & Texture Management:** Automatic texture caching, GPU mipmapping, and an efficient Wavefront `.obj` compilation pipeline.


## Shared Camera & Projections

Both engines utilize a flexible matrix stack workflow and offer native support for a wide variety of camera projection matrices:
-   **Perspective**
-   **Orthographic**
-   **Frustum**
-   **True Isometric (2.5D)**


## Examples

The SculptorTools nest ships with ready-to-run interactive examples demonstrating both the software and hardware pipelines, from basic initialization to advanced shader techniques and animation.

| Example | Description |
| :--- | :--- |
| **Sculptor::Basics** | A minimal application serving as the standard template for embedding the CPU software rasterizer into U++ apps. |
| **Sculptor::Headless** | Same minimal example, utilizing software renderer for **headless** (no GUI code) rendering. |
| **Sculptor::Boing** | A simple Soft-3D implementation of the famous Amiga Boing Ball demo. |
| **Sculptor::Demo** | A software-rendered showcase featuring distinct 3D models with C++ shader effects and UI interaction. |
| **Sculptor::Game1** | A rudimentary labyrinth game, demonstrating Sculptor, animation and UI interaction. |
| **Sculptor::Game2** | A rudimentary asteroids clone, demonstrating Sculptor, animation and UI interaction. |
| **SculptorCtrl::Basics** | The foundational template for embedding the hardware-accelerated OpenGL widget and integrating GLSL shaders. |
| **SculptorCtrl::Headless** | Same minimal example, utilizing hardware renderer for **headless** (windowless) offscreen rendering. |
| **SculptorCtrl::Boing** | A simple OpenGL implementation of the famous Amiga Boing Ball demo (tutorial example code). |
| **SculptorCtrl::Demo** | An interactive OpenGL showcase featuring hardware-accelerated rendering, multiple models, and custom screen-space FBO effects. |
| **SculptorCtrl::Game1** | A rudimentary labyrinth game, demonstrating SculptorCtrl, animation and UI interaction. |
| **SculptorCtrl::Game2** | A rudimentary asteroids clone, demonstrating SculptorCtrl, animation and UI interaction. |


## Screenshots

<img width="1423" height="921" alt="Ekran Görüntüsü 2026-08-06 14-46-10" src="https://github.com/user-attachments/assets/bc02a6a6-72d7-4c7e-9f05-be9cc1437a01" />

## Videos

SculptorCtrl in action:

[SculptorCtrl demo in action](https://github.com/user-attachments/assets/4ccc44a9-2f05-4cf1-a33a-cc4ffddb00e4)