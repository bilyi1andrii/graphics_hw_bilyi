## Author: Andrii Bilyi

**API: DirectX11** <br>
**Late days used: 0**

### Compilation
- Choose your favourite IDE (CLion preferably)
- Clone repo
```
git clone -b hw1 https://github.com/bilyi1andrii/graphics_hw_bilyi.git
```
- Set Visual Studio Toolchain
- Build using CMake (Shaders are compiled automatically)

### Inspiration
Watched a thorough tutorial about DirectX11 to setup the rendering pipeline <br>
Reference: https://www.youtube.com/watch?v=gQIG77PfLgo&list=PLcacUGyBsOIBlGyQQWzp6D1Xn6ZENx9Y2&index=1

### Features
- `RenderWindow` - initializes and manages an empty window. The size is adjusted using `AdjustWindowRect` for correct rendering. Window is resizable. Points to a different window container, that handles the message setup and redirection to custom `WindowProc`.
- `Keyboard` & `Mouse` detect corresponding events (press, release).
- `Engine` - creates window, graphic pipeline and manages incoming messages. Registers raw input device to implement camera movement
- `AdapterReader` - is used to retrieve graphical adapters, store their information to choose later the GPU with the highest amount of dedicated video memory
- `Graphics` - core place of rendering. Here are initialized the following: swapchain, device, device context, shaders, constant buffers, rasterizer, depth-stencil test, viewport, scene.
- `Models` have their dedicated class with implemented movement logic. `VertexBuffer`, `ConstantBuffer` are implemented as templates.
- `IndexBuffer` and `Shaders` are also following the OOP logic
- Depth-stencil buffer renders 3D objects properly
- Used one vertex shader (with input layout) and two pixel shaders to render a cube, where each triangle of one side get its separate shader
- Used index buffer for element enumeration
- Camera updates view matrix by setting the projection matrix, it is frame-independent (delta-time).
- Rasterizer also controls fill mode and culling
- Camera is enabled by pressing the right mouse button, you cannot look up or down steeper than 90 degrees +- some epsilon. This prevents flipping
- Use WASD to move around and Lshift, space to move along down vector, up vector respectively
- In Resources folder you can find compiled shaders.

## Additional Tasks:
- Model class can change the world matrix of an object => there is a spinning cube rotating around the orbit (changed the sequence of matrix multiplication). The frame rate is also independent 
