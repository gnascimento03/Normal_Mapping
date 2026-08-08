# Computer Graphics Final Project — Normal Mapping

Santa Catarina State University (UDESC) — CCT
Course: Computer Graphics — Prof. André Tavares da Silva

## Description

This project implements the **Normal Mapping** algorithm in C using modern OpenGL
(core profile 3.3). The scene is a **closed room** (floor, ceiling, and 4 walls)
fully covered with brick texture + normal map, decorated with **crates** (cubes)
scattered around the environment and lit by **3 colored point lights**
(red, green, and blue) orbiting the room. Lighting uses the **Blinn-Phong**
model (ambient + diffuse + specular per light, with distance attenuation).

The **screen is split in half**: the **LEFT** side renders the entire scene
**WITH** normal mapping and the **RIGHT** side renders exactly the same scene,
from the same camera, at the same instant, **WITHOUT** normal mapping —
allowing a real-time, side-by-side visual comparison of the algorithm's effect.

Main course concepts demonstrated:
- Programmable pipeline (vertex and fragment shaders in GLSL);
- Geometric transformations (model, view, projection) implemented manually
  in `src/mymath.h` (no dependency on GLM, since the project is written in plain C);
- Free-fly camera controlled via mouse and keyboard, restricted to the
  interior of the room;
- Blinn-Phong lighting with multiple colored point lights and attenuation;
- Per-vertex **TBN** (Tangent, Bitangent, Normal) basis computation on the
  CPU, used in the fragment shader to transform the map's normal back to
  world space;
- Reuse of a single quad geometry to build the room's 6 walls via
  different model matrices (translation + rotation + scale);
- Texture repetition (tiling) via UV multiplied in the vertex shader,
  parameterized per wall;
- Texture loading (diffuse and normal maps) via `stb_image.h`;
- **Simultaneous split-screen comparison** between the scene with and
  without normal mapping, rendering twice per frame with `glViewport`.

## Folder structure

```
normal_mapping_project/
├── CMakeLists.txt
├── README.md
├── src/
│   ├── main.c        -> main program
│   ├── shader.h       -> utility to compile/link GLSL shaders
│   └── mymath.h       -> vec3/mat4 (replaces GLM in C)
├── shaders/
│   ├── normal_mapping.vs / .fs   -> shaders for the object with normal map
│   └── light.vs / .fs            -> shaders for the cube representing the light
├── textures/
│   ├── brickwall.jpg          -> diffuse map (color texture)
│   └── brickwall_normal.jpg   -> normal map
└── external/
    ├── stb_image.h    -> (included) image loading
    └── glad/          -> (you need to generate it, see below)
```

## Dependencies

- **GLFW3** — window creation, OpenGL context, and input.
- **GLAD** — OpenGL function loader (needs to be generated for your
  platform, depending on the chosen OpenGL version/loader).
- **stb_image.h** — already included in `external/`.

### 1. Install GLFW

**Linux (Ubuntu/Debian):**
```bash
sudo apt-get update
sudo apt-get install libglfw3-dev libgl1-mesa-dev cmake build-essential
```

**Windows:** use [vcpkg](https://github.com/microsoft/vcpkg) (`vcpkg install glfw3`)
or download the precompiled binaries at https://www.glfw.org/download.html.

**macOS:**
```bash
brew install glfw cmake
```

### 2. Generate GLAD

Go to **https://glad.dav1d.de/** and configure:
- Language: **C/C++**
- Specification: **OpenGL**
- API gl: **Version 3.3**
- Profile: **Core**
- Check "Generate a loader"

Click **GENERATE** and download the `.zip`. Extract its contents so that you get:
```
external/glad/include/glad/glad.h
external/glad/include/KHR/khrplatform.h
external/glad/src/glad.c
```

### 3. Build with CMake

```bash
mkdir build && cd build
cmake ..
cmake --build . -j
```

The `normal_mapping` executable (or `normal_mapping.exe` on Windows) will be
generated inside `build/`, along with the `shaders/` and `textures/` folders
automatically copied by CMake.

### 4. Run

```bash
cd build
./normal_mapping
```

> **Important:** always run the binary from the `build/` folder (or wherever
> the `shaders/` and `textures/` folders sit alongside the executable), since
> shader/texture paths in the code are relative.

## Controls

| Key / Action           | Effect                                              |
|-------------------------|-----------------------------------------------------|
| `W A S D`                | Move the camera around the room (forward/back/left/right) |
| Mouse                    | Look around (free-look)                              |
| Mouse scroll             | Zoom (adjusts the FOV)                               |
| `SPACE`                  | Toggle automatic animation of the 3 lights           |
| `ESC`                    | Close the application                                |

> The with/without normal mapping comparison is always visible
> simultaneously: left side of the screen = WITH, right side = WITHOUT. No
> key press is needed to switch — both states are rendered at the same
> time, side by side, with the same camera.

## How Normal Mapping works (technical summary)

1. **Tangents and bitangents**: for each triangle of the plane, we compute
   the tangent (T) and bitangent (B) vectors, which together with the normal
   (N) form a local orthonormal basis on the surface (TBN matrix) — see
   `build_plane()` in `main.c`.
2. **Vertex shader**: the TBN matrix is used to transform the light,
   camera, and fragment positions from world space to **tangent space**.
3. **Fragment shader**: the normal used for lighting is no longer the
   surface's fixed normal, but instead read from the `normalMap` (RGB
   texture), remapped from `[0,1]` to `[-1,1]`. This allows simulating
   indentations and bumps (like the mortar joints between bricks) without
   increasing the amount of geometry.
4. **Blinn-Phong**: with the normal "perturbed" by the normal map, we apply
   the ambient + diffuse (Lambert) + specular (Blinn-Phong) lighting model
   as usual, but now sensitive to the surface's small details.

## Sample texture credits

The `brickwall.jpg` and `brickwall_normal.jpg` textures are the classic
sample textures from the LearnOpenGL Normal Mapping tutorial (Joey de
Vries), widely used for educational purposes. They can be replaced with
any other diffuse + normal map textures (for example, generated on sites
like https://cpetry.github.io/NormalMap-Online/).

## Task list per group member

See the `LISTA_DE_TAREFAS.md` file (template to be filled in as required by
the assignment, with start/end date and time for each task).
