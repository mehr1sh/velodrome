# OpenGL Hierarchical Scene Simulation

A modular 3D OpenGL simulation featuring a hierarchical car model, procedural environments, and cinematic camera systems.

![Demo](demo.gif)

## Build Instructions

```bash
rm -rf build && mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH=/usr/local
make -j$(nproc)
LD_PRELOAD=/usr/local/lib/libglfw.so ./scene_sim
```

## Controls

| Action | Key |
|---|---|
| **Accelerate** | `Up Arrow` / `F` |
| **Brake / Reverse** | `Down Arrow` / `S` |
| **Steer** | `Left / Right` |
| **Camera 1** | Sky View (Top-down) |
| **Camera 2** | Roof Cam (Interior/Exterior mix) |
| **Camera 3** | Ground View (Stationary with Yaw) |
| **Camera 4** | God's Eye (Behind Building Spotlight) |
| **Camera 5** | Helicopter Follow (Smooth) |
| **Ground Cam Yaw** | `A / D` (Mode 3 only) |
| **Toggle Night** | `N` (**Bonus**) |
| **Bullet Time** | `B` (**Bonus**) |
| **Reset Simulation** | `X` |

## Features

- **Hierarchical Modeling**: Multi-component car with independently rotating wheels and a detailed body.
- **Cinematic Camera**: Multiple view modes including smooth helicopter follow and stationary building vantage points.
- **Physics**: Predictive AABB collision system that prevents sticking and allows for realistic reversing.
- **Procedural Textures**: All materials (Asphalt, Brick, Metal, Grass) are generated in code for a zero-dependency build.

## Bonus Features

1. **Day/Night Cycle**: Toggle dynamic environment lighting with `N`. Watch the sky darken and artificial lights intensify.
2. **Speedometer HUD**: Real-time on-screen dashboard showing speed and acceleration.
3. **Bullet Time**: Cinematic slow-motion mode with screen desaturation and dynamic car orbiting.
4. **Distance Fog**: Atmospherics that adapt to the time of day, improving depth perception and visual quality.
5. **Auto-Intelligent Lighting**: Car headlights and spotlights dynamically boost their intensity during the night cycle.

## Tech Stack
- **OpenGL 3.3 Core Profile**
- **GLSL** (Custom Shaders)
- **GLFW / GLEW**
- **GLM** (Math)
- **Dear ImGui** (Overlay)
