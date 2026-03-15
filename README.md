# Ray Tracer — CPU & GPU Implementations

A from-scratch ray tracer built in two flavors: an offline **C++ CPU renderer** (Part 1) and a real-time **WebGL2 GPU renderer** (Part 2). Both implement the Phong reflection model with support for shadows, mirror reflections, and glass-like refraction.

<p align="center">
  <img src="images/scene_basic.png" width="240" alt="Basic scene" />
  <img src="images/scene_reflection.png" width="240" alt="Reflection" />
  <img src="images/scene_transparency.png" width="240" alt="Transparency" />
</p>

---

## Table of Contents

- [Features](#features)
- [Part 1 — C++ CPU Raytracer](#part-1--c-cpu-raytracer)
  - [Scene Definition](#scene-definition)
  - [Screen and Camera](#screen-and-camera)
  - [Geometric Primitives](#geometric-primitives)
  - [Light Sources](#light-sources)
  - [Materials and the Phong Model](#materials-and-the-phong-model)
  - [Hard Shadows](#hard-shadows)
  - [Reflection](#reflection)
  - [Transparency (Spheres Only)](#transparency-spheres-only)
  - [Input Format Reference](#input-format-reference)
- [Part 2 — WebGL Real-Time Raytracer](#part-2--webgl-real-time-raytracer)
- [Build and Run](#build-and-run)
- [Sample Output](#sample-output)
- [Project Structure](#project-structure)

---

## Features

- **Phong illumination** — ambient, diffuse, and specular shading
- **Hard shadows** — shadow rays with correct light-distance handling
- **Mirror reflection** — recursive ray tracing up to 5 bounces
- **Glass refraction** — Snell's law with configurable index of refraction (spheres)
- **Geometric primitives** — spheres and infinite planes (with checkerboard pattern)
- **Multiple light types** — directional lights and spotlights
- **Scene file parser** — text-based scene description format
- **800 x 800 PNG output** via stb_image_write
- **Real-time WebGL2 version** — interactive first-person camera, animated scene, GPU-based ray tracing in a fragment shader

---

## Part 1 — C++ CPU Raytracer

### Scene Definition

Scenes are described in plain-text files stored in `Part1/src/res/scenes/`. Each line starts with a single character that identifies the parameter type, followed by numeric values. The parser reads the file top-to-bottom; colors and intensities are applied to the first object or light that has not yet received them.

Example scene file (`scene1.txt`):

```
e 0.0 0.0 4.0 4.0
u 0.0 1.0 0.0 2.0
f 0.0 0.0 -1.0 2.0
a 0.1 0.2 0.3 1.0
o 0.0 -0.5 -1.0 -3.5
o -0.7 -0.7 -2.0 0.5
o 0.6 -0.5 -1.0 0.5
c 0.0 1.0 1.0 10.0
c 1.0 0.0 0.0 10.0
c 0.6 0.0 0.8 10.0
d 0.5 0.0 -1.0 1.0
d 0.0 0.5 -1.0 0.0
p 2.0 1.0 3.0 0.6
i 0.2 0.5 0.7 1.0
i 0.7 0.5 0.0 1.0
```

This defines an eye at `(0, 0, 4)`, a plane (4th value &le; 0), two spheres (4th value &gt; 0), one spotlight, and one directional light.

---

### Screen and Camera

The camera is defined by three vectors and two scalar parameters:

| Parameter | Description |
|-----------|-------------|
| **Eye** (`e`) | Camera position in world space |
| **Forward** (`f`) | View direction (normalized internally) |
| **Up** (`u`) | Up direction (normalized internally) |
| **Screen distance** | 4th value on the `e` line — distance from the eye to the virtual screen plane |
| **Screen height** | 4th value on the `u` line — height of the virtual screen in world units |

The **right** vector is computed as `normalize(forward x up)`, and the screen width is derived from the aspect ratio:

```
screenWidth = screenHeight * (imageWidth / imageHeight)
```

For each pixel `(i, j)`, a primary ray is constructed by:

1. Computing the screen center: `screenCenter = eye + forward * screenDist`
2. Mapping the pixel to normalized coordinates: `u = (i + 0.5) / W - 0.5`, `v = 0.5 - (j + 0.5) / H`
3. Finding the point on the screen plane: `P = screenCenter + right * (u * screenWidth) + up * (v * screenHeight)`
4. Setting the ray direction: `dir = normalize(P - eye)`

---

### Geometric Primitives

Objects are created with lines `o` (normal), `r` (reflective), or `t` (transparent), followed by four values `x y z w`:

#### Sphere (`w > 0`)

- **Center**: `(x, y, z)`
- **Radius**: `w`
- **Intersection**: standard ray-sphere quadratic formula
- **Normal**: `normalize(hitPoint - center)`

#### Plane (`w <= 0`)

- **Normal**: `(x, y, z)` (normalized)
- **Offset**: `w` (the plane satisfies `normal . point + d = 0`)
- **Intersection**: `t = -(normal . rayOrigin + d) / (normal . rayDir)`
- **Checkerboard pattern**: planes display a two-tone checkerboard based on hit-point coordinates, with a scale of 0.5 world units. Dark tiles use 50% of the base color.

---

### Light Sources

Three types of light are supported:

#### Ambient

Defined by the `a` line. Provides a uniform base illumination to all objects regardless of geometry. It is a global RGB color, not a light object.

#### Directional Light

Created when `d x y z 0.0` is parsed (4th value = 0). Represents a light infinitely far away — all shadow rays point in the same direction. Light direction toward the surface is the negated direction vector.

#### Spotlight

Created when `d x y z 1.0` is parsed (4th value &ne; 0). Requires an additional `p` line to set its **position** and **cutoff angle** (stored as cos&theta;). The spotlight illuminates a point only if:

```
cos(angle between -L and spotlight direction) >= cutoff
```

All non-ambient lights receive an RGB **intensity** via the `i` line, applied to the first light that does not yet have one.

---

### Materials and the Phong Model

Each object has one of three material types and a color defined by the `c` line (`r g b shininess`).

The lighting for a normal (opaque) object at hit point **P** follows the Phong reflection model:

```
I = Ka * Ia  +  SUM over lights [ Kd * (N . L) * Il  +  Ks * (V . R)^n * Il ]
```

Where:

| Symbol | Meaning | Value |
|--------|---------|-------|
| **Ka** | Ambient reflectance | Same as object color (Kd = Ka) |
| **Ia** | Ambient light color | From the `a` line |
| **Kd** | Diffuse reflectance | Object color (with checkerboard for planes) |
| **N** | Surface normal | Unit normal at hit point |
| **L** | Light direction | Unit vector toward the light source |
| **Il** | Light intensity | RGB from the `i` line |
| **Ks** | Specular reflectance | Fixed at `(0.7, 0.7, 0.7)` |
| **V** | View direction | `normalize(eye - P)` |
| **R** | Reflection of L | `reflect(-L, N)` |
| **n** | Shininess exponent | 4th value on the `c` line |

The diffuse term is clamped: `max(N . L, 0)`. The specular term uses `max(V . R, 0)` raised to the power `n`.

---

### Hard Shadows

Before adding diffuse and specular contributions from a light, a **shadow ray** is cast from the hit point toward the light source:

```
shadowRay = Ray(hitPoint + L * 0.01, L)
```

The small offset (`0.01`) prevents self-intersection (shadow acne). For each object in the scene, if an intersection is found at a distance less than the distance to the light, the point is considered **in shadow** for that light and the diffuse + specular terms are skipped.

- **Directional lights**: distance to light = infinity (any hit means shadow)
- **Spotlights**: distance to light = `length(lightPosition - hitPoint)`

---

### Reflection

Objects defined with `r` (reflective material) act as perfect mirrors:

1. Compute the reflected direction: `R = reflect(V, N)` where `V` is the incoming ray direction
2. Spawn a new ray: `Ray(hitPoint + R * 0.001, R)`
3. Recursively trace the reflected ray (up to **5 bounces**)
4. Return only the reflected color — no local Phong shading is applied

---

### Transparency (Spheres Only)

Objects defined with `t` (transparent material) simulate glass-like refraction using **Snell's law**:

| Medium | Index of Refraction (IOR) |
|--------|--------------------------|
| Air | n1 = 1.0 |
| Glass | n2 = 1.5 |

The refraction process for a transparent sphere:

1. **Entry refraction** (air &rarr; glass): compute the refracted direction using `eta = n1 / n2`
2. **Internal traversal**: cast a ray inside the sphere to find the exit point
3. **Exit refraction** (glass &rarr; air): refract again at the exit point using `eta = n2 / n1`, with the surface normal inverted to point inward
4. **Trace the exit ray** recursively into the scene
5. **Specular highlight**: a Phong specular term is added on the outer surface
6. **Total internal reflection**: if refraction produces a zero vector, the ray is reflected instead

Transparent objects skip ambient and diffuse shading entirely — the final color is the refracted scene color plus the specular highlight.

---

### Input Format Reference

Complete reference for the scene file format:

| Line | Parameters | Description |
|------|-----------|-------------|
| `e` | `x y z [screenDist]` | Eye (camera) position. Optional 4th value sets the screen distance (default 10). |
| `u` | `x y z [screenHeight]` | Up vector. Optional 4th value sets the screen height (default 10). |
| `f` | `x y z` | Forward (view) direction. |
| `a` | `r g b` | Ambient light color. |
| `d` | `x y z w` | Light source. `w = 0` &rarr; directional, `w != 0` &rarr; spotlight. Direction is `(x, y, z)`. |
| `p` | `x y z angle` | Spotlight position and cutoff angle (cos&theta;). Applied to the first spotlight without a position. |
| `i` | `r g b` | Light intensity. Applied to the first non-ambient light without intensity. |
| `o` | `x y z w` | Normal (opaque) object. `w > 0` &rarr; sphere with radius `w`, `w <= 0` &rarr; plane with offset `w`. |
| `r` | `x y z w` | Reflective object. Same geometry rules as `o`. |
| `t` | `x y z w` | Transparent object. Same geometry rules as `o`. Refraction only supported on spheres. |
| `c` | `r g b n` | Object color and shininess. Applied to the first object without color. |

---

## Part 2 — WebGL Real-Time Raytracer

An interactive, GPU-accelerated ray tracer that runs entirely in the browser.

**Tech stack**: WebGL2, GLSL ES 3.00, gl-matrix, vanilla JavaScript

**Features**:
- Ray tracing performed in a fragment shader on the GPU
- First-person camera with WASD movement and mouse look (pointer lock)
- Animated spheres and rotating lights
- Support for diffuse, reflective, and refractive materials
- Hard shadows and up to 5 reflection/refraction bounces
- Checkerboard ground plane
- Real-time FPS counter

This implementation demonstrates the same ray tracing concepts as Part 1 but runs in real time on the GPU, showcasing the performance difference between CPU and GPU ray tracing.

---

## Build and Run

### Part 1 — C++ Raytracer

**Prerequisites**: C++17 compiler (`g++`, `clang++`, or MSVC), `make`

```bash
cd Part1
make
```

Run the executable **from the `Part1` directory** (scene paths are relative):

```bash
# Windows
.\bin\main.exe

# Linux / macOS
./bin/main
```

The program renders all scene files and outputs `out1.png` through `out9.png` in the current directory.

### Part 2 — WebGL Raytracer

**Prerequisites**: a modern browser with WebGL2 support

```bash
cd Part2/WebGL-Raytracer-main
```

Open `index.html` in a browser (use a local HTTP server for best results):

```bash
# Using Python
python -m http.server 8000

# Then open http://localhost:8000 in your browser
```

Click the canvas to lock the pointer, then use **WASD** to move and the **mouse** to look around.

---

## Sample Output

| Basic Scene | Multiple Spotlights | Reflection | Transparency |
|:-----------:|:-------------------:|:----------:|:------------:|
| ![Basic](images/scene_basic.png) | ![Lights](images/scene_multiple_lights.png) | ![Reflection](images/scene_reflection.png) | ![Transparency](images/scene_transparency.png) |

All images rendered at 800 x 800 resolution.

---

## Project Structure

```
BasicOpenGL-main/
├── Part1/                          # C++ CPU Raytracer
│   ├── Makefile                    # Cross-platform build system
│   ├── src/
│   │   ├── main.cpp                # Entry point, ray tracing loop, Phong shading
│   │   ├── Object.h / .cpp         # Base class for geometric primitives
│   │   ├── Sphere.h / .cpp         # Sphere intersection and normal
│   │   ├── Plane.h / .cpp          # Plane intersection, checkerboard pattern
│   │   ├── Ray.h / .cpp            # Ray class (origin + direction)
│   │   ├── Intersection.h / .cpp   # Intersection record (point + object)
│   │   ├── Light.h                 # Base light class
│   │   ├── DirectionalLight.h/.cpp # Directional light
│   │   ├── SpotLight.h / .cpp      # Spotlight with position and cutoff
│   │   ├── Ambient.h / .cpp        # Ambient light
│   │   ├── stb_image_write.cpp     # PNG writing (stb single-header lib)
│   │   └── res/scenes/             # Scene definition files
│   └── include/
│       ├── glm/                    # GLM math library (header-only)
│       └── stb/                    # stb_image_write header
│
├── Part2/                          # WebGL GPU Raytracer
│   └── WebGL-Raytracer-main/
│       ├── index.html              # Entry point
│       ├── main.js                 # WebGL setup, render loop, input handling
│       ├── camera.js               # First-person camera controller
│       ├── sphere.js               # Sphere class
│       ├── plane.js                # Plane class
│       ├── light.js                # Light class
│       └── shaders/
│           ├── quad.vert           # Fullscreen quad vertex shader
│           └── raytracer.frag      # Ray tracing fragment shader
│
├── images/                         # Sample rendered output
└── README.md
```
