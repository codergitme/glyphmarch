# glyphmarch

A zero-dependency **C++20 SDF (Signed Distance Field) raymarching engine** that renders procedural 3D scenes with soft shadows, ambient occlusion, recursive Fresnel reflections, atmospheric fog, ACES filmic tone mapping, and supersampled anti-aliasing — outputting **PPM**, **24-bit TGA**, **truecolor ANSI terminal art**, or **ASCII luminance art**.

## Showcase

| `citadel` | `sculpture` | `arcade` |
| :---: | :---: | :---: |
| ![citadel](renders/citadel.png) | ![sculpture](renders/sculpture.png) | ![arcade](renders/arcade.png) |

## Features

- **Pure C++20, zero external dependencies** — builds with `g++` / `clang++` and standard threads only.
- **SDF library (`src/sdf.hpp`)**:
  - Primitives: `sphere`, `plane`, `box`, `roundBox`, `torus`, `cylinder`, `capsule`, `octahedron`, `boxFrame`.
  - CSG booleans: `opUnion`, `opSubtract`, `opIntersect`.
  - Smooth polynomial blends: `opSmoothUnion`, `opSmoothSubtract`, `opSmoothIntersect`.
  - Domain transforms: `opRepeatXZ`, `opRepeatLimitedXZ`, `opTwistY`, `opElongate`.
- **Shading & lighting (`src/renderer.cpp`)**:
  - Sphere tracing with adaptive surface epsilon.
  - Tetrahedral normal estimation (4 SDF evaluations per normal).
  - Improved Inigo Quilez soft shadows.
  - 5-tap hemisphere ambient occlusion.
  - Blinn-Phong specular, hemisphere ambient bounce, and emissive surfaces.
  - Schlick Fresnel recursive reflections.
  - Exponential atmospheric fog & procedural sky gradients (including a sliced synthwave sun).
  - ACES filmic tone mapping & sRGB gamma encoding.
- **Performance**:
  - Multi-threaded row dispatch via `std::thread` with live progress bar.
  - Configurable `N×N` supersampled anti-aliasing (`--aa 1..4`).
- **Multiple output targets (`src/output.cpp`)**:
  - Binary **PPM** (`P6`) and uncompressed **24-bit TGA**.
  - **24-bit truecolor ANSI** half-block (`▀`) terminal renderer.
  - **ASCII** luminance ramp renderer.

## Build & Test

### With Make
```bash
make all      # builds build/glyphmarch
make test     # builds and runs build/glyphmarch_tests
```

### With CMake
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Usage

```bash
# List built-in showcase scenes
./build/glyphmarch --list-scenes

# Render high-quality PPM or TGA images
./build/glyphmarch --scene citadel   --width 800 --height 450 --aa 2 -o renders/citadel.ppm
./build/glyphmarch --scene sculpture --width 800 --height 450 --aa 2 -o renders/sculpture.tga
./build/glyphmarch --scene arcade    --width 800 --height 450 --aa 2 -o renders/arcade.ppm

# Render directly inside a truecolor terminal
./build/glyphmarch --scene citadel --ansi

# Render as monochrome ASCII art
./build/glyphmarch --scene sculpture --ascii
```

### CLI Options

| Flag | Default | Description |
| --- | --- | --- |
| `--scene <name>` | `citadel` | Scene to render: `citadel`, `sculpture`, `arcade` |
| `--list-scenes` | — | Print available built-in scenes and exit |
| `--width <px>` | `640` (`100` for ANSI/ASCII) | Image width in pixels |
| `--height <px>` | `360` (`56` for ANSI/ASCII) | Image height in pixels |
| `--aa <n>` | `2` (`1` for ANSI/ASCII) | Supersampling grid `N×N` (`1..4`) |
| `--bounces <n>` | `2` | Max recursive reflection bounces (`0..5`) |
| `--steps <n>` | `128` | Max raymarching steps per ray (`>= 16`) |
| `--threads <n>` | `0` (auto) | Worker threads |
| `--output, -o <path>` | `out.ppm` | Output file path |
| `--format <fmt>` | inferred | `ppm` or `tga` |
| `--ansi` | off | Print 24-bit truecolor ANSI half-blocks to stdout |
| `--ascii` | off | Print ASCII luminance art to stdout |
| `--quiet, -q` | off | Suppress progress bar and timing summary |
| `--help, -h` | — | Show help message |

## Architecture

```
src/
├── math.hpp       # Vec2/Vec3, rotations, 2D fBM noise, ACES tone mapping, sRGB
├── sdf.hpp        # SDF primitives, CSG booleans, smooth blends, domain transforms
├── scene.hpp/.cpp # Materials, camera, lighting, sky settings, built-in scenes
├── renderer.hpp/.cpp # Multi-threaded raymarcher, shadows, AO, Fresnel reflections
├── output.hpp/.cpp   # PPM, TGA, truecolor ANSI half-block, and ASCII writers
└── main.cpp       # CLI parsing and progress reporting
tests/
└── test_sdf.cpp   # Unit tests for math, SDFs, CSG, renderer, scenes, and outputs
```

## License

MIT — see [LICENSE](LICENSE).
