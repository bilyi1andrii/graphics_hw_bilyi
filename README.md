## Author: Andrii Bilyi

**API: DirectX11** <br>
**Late days used: 4**

### Compilation
- Choose your favourite IDE (CLion preferably)
- Set Visual Studio Toolchain
- Build using CMake (Shaders are compiled automatically)

### Project Inspiration
Reference: https://www.youtube.com/@Acerola_t

### New Features
- HDR: 16_F Render Target + different tonemappings (luma, reinhard, reinhard luma, aces, uncharted, etc.) + gamma correction. Use full-screen triangle pass located inside vs_tonemap.hlsl and respective mappings inside ps_tonemap.hlsl.
- PBR: formulas and algorithm from presentation, located inside the ps_pbr.hlsl. Works along the emissive and Blinn-Phong passes. Textures are sampled inside `Model` class and set in `GeometrySystem` before rendering.
- Normal Mapping: retrieve tangent from models, build tangent space inside pixel shader (ps_pbr.hlsl, could be of course done inside the vs). 
- You can choose via imgui different filters (none by default), tonemappers and a lot of other things. Feel free to try.
- Pixel Art + Difference of Gaussians (the respective shaders)

### Results


#### Homework

No tone mapping or gamma correction: <br>
![](Data/Img/raw.png)

HDR: <br>
![](Data/Img/hdr.png)

PBR (with slight pixelization): <br>
![](Data/Img/pbr.png)

Normal Mapping: <br>
![](Data/Img/normal_map.png)


#### Project

Pixel Art: <br>
![](Data/Img/pokeball_pixel.png)

![](Data/Img/amongus_pixel.png)

![](Data/Img/pixie_stars.png)

![](Data/Img/girlie_dog.png)

Difference of Gaussians: <br>

![](Data/Img/amongus_dog.png)

![](Data/Img/trees_dog.png)

![](Data/Img/eye_dog.png)

![](Data/Img/grey_dog1.png)

![](Data/Img/grey_dog2.png)

## Additional Tasks
- Different tonemappings, which you can choose via imgui.