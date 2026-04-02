# 3D Snake Game

A fully functional 3D Snake game written in C++ using OpenGL, GLUT, and GLM.

## Features

- **True 3D gameplay**: Move the snake in all three dimensions (X, Y, Z axes)
- **3D grid board**: Navigate through a 20x20x20 cube grid
- **Interactive camera**: Rotate and zoom to view the game from any angle
- **Score tracking**: Earn points by collecting food cubes
- **Collision detection**: Avoid walls and self-collision
- **Pause/Resume**: Control the game pace

## Controls

### Movement
- **Arrow Keys** or **WASD**: Move in X/Y plane (up/down/left/right)
- **Q/E** or **Page Up/Page Down**: Move in Z axis (forward/backward)

### Game Controls
- **Space** or **P**: Pause/Resume game
- **R**: Restart game
- **ESC**: Exit game

### Camera Controls
- **Mouse Drag**: Rotate camera around the board
- **Mouse Wheel**: Zoom in/out

## Requirements

- C++ compiler (g++)
- OpenGL libraries
- GLUT (FreeGLUT)
- GLEW
- GLM (OpenGL Mathematics)

### Installing Dependencies (Debian/Ubuntu)

```bash
sudo apt-get install libgl1-mesa-dev libglu1-mesa-dev freeglut3-dev libglew-dev libglm-dev
```

## Compilation

```bash
g++ -o snake3d snake3d.cpp -lGL -lGLU -lglut -lGLEW -lm
```

## Running

```bash
./snake3d
```

## Gameplay

1. The snake starts in the center of the 3D grid
2. Collect red food cubes to grow longer and increase your score
3. Each food cube adds 10 points
4. Avoid hitting:
   - The walls of the grid
   - Your own snake body
5. Use the mouse to rotate the camera and get a better view of the 3D space
6. The game ends when you collide with a wall or yourself

## Technical Details

- **Rendering**: Uses modern OpenGL with shaders (GLSL 3.30)
- **Geometry**: Cubes are rendered using VAO/VBO with indexed drawing
- **Math**: GLM library for matrix transformations and vector operations
- **Game Loop**: Timer-based updates at 150ms intervals
- **Board Size**: 20x20x20 grid units

## File Structure

- `snake3d.cpp` - Main source code containing all game logic and rendering

## License

This is an open-source educational project. Feel free to modify and distribute.
