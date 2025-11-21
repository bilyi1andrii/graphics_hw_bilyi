## Author: Andrii Bilyi

**API: DirectX11** <br>
**Late days used: 0**

### Compilation
- Choose your favourite IDE (CLion preferably)
- Set Visual Studio Toolchain
- Build using CMake (Shaders are compiled automatically)

### Inspiration
Watched a tutorial to add light structs and also point light <br>
Reference: https://www.youtube.com/watch?v=gQIG77PfLgo&list=PLcacUGyBsOIBlGyQQWzp6D1Xn6ZENx9Y2&index=1


### Fixes
- Removed smart pointer usage
- Separate draw calls into instanced, non-instanced, static and dynamic (4 combinations) in geometry system
- Consistent naming

### New Features
- Engine supports three types of light: **Directional**, **Point**, **Spot**. Project incorporates blinn-phong lighting system for all types of light. Engine also supports basic color emission, which is run separately for point- and spotlight emitters.
- There three pixelshaders: emission, light and nolight. Two of them were used for this task, the nolight one is just the version without light implementation.
- Lights support color.
- **You can move the spotlight by pressing and holding a keyboard `C`**; Spotlight supports smoothing on edges.
- Point- and spotlights are visualized using spheres of different color. The directional light points to the +z-axis and -y-axis (45 degrees) from above.
- `Light` - added a general Light class, which defines attributes like color and strength for other types of light. There are three variants: `DirectionalLight`, `PointLight`, `Spotlight`. Each of them has their unique properties: position, direction, attenuation, etc. These classes are used to initialize the parameters of light and later transfer that data to a GPU struct.
- `LightManager` - was created to literally manage the lights: filling up constant buffers and binding them. This class also supports multiple point- and spotlights.
- `ConstantBufferTypes` - a header file for GPU structs and constant buffers. Currently, there are two buffers for vertex shader and 5 for pixel shader (general Light, 3 light types, camera position, emission factors). They mimic the interfaces defined in shaders. All of them are aligned to 16B.
- `Graphics` - Lights are created inside `InitializeScene`. For now, I create a local variable, set its parameters and put into the `lights` variable, which is my `LightManager`. I store an id to that light for later model rendering (except directional). At the start of each render time I call `uploadAndBind` method. I also store the camera position into a constant buffer to use in ps.
- `ps_emissive` - a pixel shader, that I use for light emitters, so that they don't look dull and give impression of slight bloom.
- `ps_nolight` - a pixel shader, that runs a basic version of the program without any light implementations.
- `ps_light` - the main pixel shader of the homework, encapsulates how each light is calculated, accumulated and combined into the final color. To achieve my goal, I created a general constant buffer CB_Frame, it contains info about ambient, specular lights and also the number of point- and spotlights. The next constant buffer is dedicated to Directional Lights, which has a unique direction it points to, color and intensity, it does not have a position and lives "at infinity". The next two constant buffers are used to store structs of previously mentioned types. For simplicity, I define the max number of such lights using macros: `MAX_POINT_LIGHTS`, `MAX_SPOT_LIGHTS`. They both have a position and also some attenuation, but spotlight has a direction and the viewing range (innerCos, outerCos). The last CB is used to store Camera Position for the blinn-phong ls. The main flow is as follows: calculate each type of light per-pixel defined in world-coordinates, then accumulate them and multiply by the sample color. The easiest of all was to find directional light, because we simply need to find dot product of pixel's normal and light's origin. Then, (it applies for other types too) to incorporate blinn-phong ls we need to find half vector and then the specular part (because this ls combines ambient, diffuse and specular). Here VD, is view direction, it is the direction vector of camera to the current pixel. This light does not need attenuation as it is literally the sun. For the Point light its pretty similar story, but now it depends on its position in the world space, so first we need to find a vector to light and then use it to compare with pixel's normal. The more they point to the same direction, the closer the dot product gets to 1. As this type of light has a position, it would be more realistic to fade the light source with increasing distance. For that a quadratic relation is pretty good as it lets us change light's emit power in quadratic factor using some arbitrary coefficients A, B and C. Specular is calculated pretty similarly as in directional. The spotlight has an additiona theta value, which is a cone factor, it tells us whether the pixel is looking into the direction of a light or not. I also define the radius of a spotlight with a smoothing edge using the formula mentioned in a presentation.
### Results
In the below section you can take a look at different models and how they interact with light.


Blue Lagoon:
![](Data/Img/some_blue.png)

Bipolar Tokyo
![](Data/Img/red-blue.png)

Flashlight in case of electricity outage:
![](Data/Img/flash-light.png)

Am I on TV?:
![](Data/Img/blinn-phong.png)

