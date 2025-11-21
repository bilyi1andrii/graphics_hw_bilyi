## Author: Andrii Bilyi

**API: DirectX11** <br>
**Late days used: 3**

### Compilation
- Choose your favourite IDE (CLion preferably)
- Set Visual Studio Toolchain
- Build using CMake (Shaders are compiled automatically)

### Inspiration
Watched a tutorial to set up blending state and imgui <br>
Reference: https://www.youtube.com/watch?v=aiENt0DSg8g&list=PLcacUGyBsOIBlGyQQWzp6D1Xn6ZENx9Y2&index=38


### Fixes
- Move light types to one constant buffer.


### New Features
- Supports shadow rendering for directional light. Avoids shadow acne by introducing bias variable.
- ImGui UI lets you pick which shadow mode to use: No PCF, No Comparison sampler; PCF, No Comparison sampler; No PCF, Comparison sampler; PCF, Comparison sampler.
- ImGui also has an ability to choose different values for shadow bias, and provides ability to move some object.
- Engine has an implemented separate mesh pass for transparent meshes, which incorporates painter's algorithm.
- `ShadowMap` - this is a class that is used to create and manage resources need for the shadow pass. It initializes a viewport (for shadow map), constant buffer for light view-projection matrix, rasterizer and default non-comparison sampler to be used during opaque pass. It creates the necessary resouces such as depth-stencil view (where to write depth) and shader resource view (from where to sample depth). During the setup it sets the necessary buffer, render target, stencil, rasterizer states and finally a correct viewport. After this pass it recovers the viewport and render target for later passes.
- In `Light` class for directional lighting I added a new method that calculates the position of a sun. Essentially I take the direction vector, scale it by some factor and set it as a new position. Currently, I hardcode the values for orthographic projection, which later maybe can be fixed with a more propery approach.
- In `ConstantBufferTypes` I added a new ps buffer to pass in shadow's settings, like mode, bias, shadowTexelSize and light viewproj matrix. For blending, I pass opacity to the Material buffer.
- `GeometrySystem` now supports a transparent-only rendering. For that I created a method to separate a model into transparent and opaque set of meshes. The former set will be used by the dedicated function to render the meshes using painter's algorithm, where I sort by the world matrices.
- Now `Model` extracts not only the positions, normals and uvs, but also an opacity parameter, which is later stored in the Material struct
- Now `Graphics` class has 4 different passes: shadow, opaque, emissive and transparent. Also, the engine supports ImGui, which was defined through a tutorial.
- `ps_light` shader now calculates shadows for a directional lighting. It stores two additional samplers (Non-comparison and comparison) and shadow map texture. The calculations for shadow were the following: transform object's world coordinates into light's clipspace (normalize as well). If coordinates are outside the shadow map's frustum clip it to 1.0f (lit). Then depending on the ShadowMode variable different calculation methods will be chosen (mentioned in the task)
- `SkyBox` - autumn vibes

### Results
In the below section you can take a look at different shadow modes.
By the way, the model of a girlie has some fake shadows, so don't mind them


No PCF, No Comparison sampler:
![](Data/Img/no_no.png)

PCF, No Comparison sampler:
![](Data/Img/no_yes.png)

No PCF, Comparison sampler:
![](Data/Img/yes_no.png)

PCF, Comparison sampler:
![](Data/Img/yes_yes.png)



Blending: <br>
![](Data/Img/blend_1.png)

![](Data/Img/blend_2.png)


## Additional Tasks
- Add Skybox (new class `SkyBox`, separate render call in `Graphics`)
  ![](Data/Img/skybox.png)