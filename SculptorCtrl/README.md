# SculptorCtrl

**SculptorCtrl** is a hardware-accelerated 3D graphics component built natively as a U++ `Ctrl` for the [U++](https://www.ultimatepp.org/) framework. Powered by core-profile OpenGL, it provides a programmable 3D rendering pipeline for standard U++ window layouts as well as windowless offscreen rendering in console applications.

## Features

-   **Modern OpenGL Integration:** Powered by core-profile OpenGL, utilizing Vertex Array Objects (VAOs), Vertex Buffer Objects (VBOs), and hardware-accelerated rasterization via `ModelGL`.
-   **Offscreen & Headless Rendering:** Renders directly into U++ `Image` buffers with configurable hardware MSAA, supersampling, transparent backgrounds, and physical DPI sizing, without requiring a realized window on Windows (WGL) or POSIX (GLX/EGL).
-   **Programmable GLSL Shaders:** Full support for custom vertex and fragment shaders, complete with dynamic uniform binding (`float`, `Point3D`, `RGBA`), optional binary shader caching, and multi-light management.
-   **Post-Processing & Screen Effects:** Built-in Framebuffer Object (FBO) support for screen-space fragment shaders, enabling retro CRT filters, barrel distortion, chromatic aberration, and bloom.
-   **Flexible Projection Matrix Stack:** Native support for Perspective, Orthographic, Frustum, and true Isometric (2.5D) projection matrices.
-   **Asset & Texture Management:** Automatic texture caching, mipmapping, bilinear filtering, and a Wavefront `.obj` model compilation pipeline via `ModelGL`.

## Examples

SculptorCtrl ships with ready-to-run examples demonstrating hardware-accelerated rendering, offscreen export, and custom GLSL pipeline integration.

| Example       | Description |
| :---          | :---        |
| **Basics**    | A minimal application serving as the standard template for embedding `SculptorCtrl` into U++ apps and utilizing shaders. |
| **Headless**  | Same minimal example, utilizing the hardware renderer for **headless** (windowless) offscreen rendering. |
| **Boing**     | An OpenGL implementation of the famous Amiga Boing Ball demo (tutorial example code). |
| **Demo**      | A showcase featuring distinct 3D models with shader effects, post-processing, and UI interaction. |
| **Game1**     | A rudimentary labyrinth game demonstrating `SculptorCtrl`, animation, and UI interaction. |
| **Game2**     | A rudimentary Asteroids clone demonstrating `SculptorCtrl`, animation, and UI interaction. |

`Headless` example from the official package demonstrates a complete 3D pipeline running as a standard U++ console application, outputting directly to a PNG file:

```cpp
#include <SculptorCtrl/SculptorCtrl.h>

using namespace Upp;

CONSOLE_APP_MAIN
{
	ModelGL model;
	model.AddBox(Box3D(Point3D(-1, -1, -1), Point3D(1, 1, 1)),
				 model.AddTexture(StreamRaster::LoadFileAny(GetDataFile("Upp.png"))));

	SculptorCtrl sc;
	sc.WhenRender = [&](GLScene& gls) {
		Sizef size = gls.GetSize();
		gls.ClearBuffer(RGBAZero());
		gls.Perspective(M_PI / 3.0f, size.cx / size.cy, 0.1, 100.0);
		gls.LookAt(Point3D(0, 0, 5), Point3D(0, 0, 0), Point3D(0, 1, 0));
		gls.AddLight(Point3D(-1, -1, 1), White());
		gls.AddLight(Point3D(1, 1, 1), Blue());
		gls.Rotate(M_PI_4, M_PI_4, M_PI_4); // 45 degrees per axis
		gls.Render(model);
	};

	PNGEncoder().SaveFile(GetHomeDirFile("uppbox-snapshot-gl.png"), sc.RenderToImage(600, 600));
}
```
