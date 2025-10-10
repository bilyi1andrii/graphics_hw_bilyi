## Author: Andrii Bilyi

**API: DirectX11** <br>
**Late days used: 0**

### Compilation
- Choose your favourite IDE (CLion preferably)
- Clone repo
```
git clone -b hw2 https://github.com/bilyi1andrii/graphics_hw_bilyi.git
```
- Set Visual Studio Toolchain
- Build using CMake (Shaders are compiled automatically)

### Inspiration
Watched a tutorial to setup assimp loader <br>
Reference: https://www.youtube.com/watch?v=gQIG77PfLgo&list=PLcacUGyBsOIBlGyQQWzp6D1Xn6ZENx9Y2&index=1


### Fixes
- Removed redundant left, backward vectors, instead now is used -right and -front.
- Logic of moving Camera and Model is stored in MotionObj.
- Moved model to GameObject

### New Features
- Loading an arbitrary model using Assimp. Different file storage types are supported: Disk, EmbeddedIndexCompressed, EmbeddedCompressed.
- `Model` class now serves as a collection of `Mesh` instances. It loads the model using assimp importer, process each child node and mesh and stores the result in mesh/vertices(indices) vectors. It also loads textures and stores them as a `Texture` object. If not texture was found, colors the model with either grey or red (uncaught case)
- `Texture` is just a wrapper to create a GPU texture either from a file on disk, embedded memory or a solid color.
- `Color` is a helper to create images that the `Texture` class transforms into DXGI_FORMAT_R8G8B8A8_UNORM;
- `GameObject` is responsible for transformations of a 3d scene object;
- `GeometrySystem` is a workaround to achieve instance rendering while utilizing optimal batching. Here I created a hierarchy of structs: `BatchBucket` -> `BatchKey` -> `MeshCPU/MeshGPU` -> `ProgramHandle` & `Material` -> `Texture`; Here meshes store the D3D buffers, where CPU is just a workaround to merge plane creation with this system. `BatchKey` - an identifier of a renderable model, with that a bucket can store models based on the key, and only world matrices are being changed. The system is designed to add different model `RegisterModel`, this provides keys, and then using `AddInstance` we separate meshes by a bucket. At the end of the pipeline `RenderAll` iterates through each bucket, binds shaders, vertex buffers, etc, and depending on mode either upload all instance transforms to instance buffer or iterates through instances.
- In `Graphics` I added different GameObjects that can be easily instanced, depending on the rendermode there are two input layouts (one with and without world matrix). It uses the above `GeometrySystem` to do one render for all models, there is also an option to set the grid of instances (count, spacing, etc.). They are also movable and can be accessed from `Engine` class.
- Huge plane is generated using wrapping (tiling effect). The creation is defined in `ProceduralMesh` and later drawn in a single call.
- Objects and Textures are stored in Data folder.
- There is a new library in external folder `Assimp`
- The performance tests were done using std::chrono library, results were saved into .csv files and later plotted. vsync was turned off during tests
- You can switch **between instanced and not instanced** using keyword `I`;
- Sampler is trillinear for all color textures.
### Results
The performance check was done without large 3d model using minecraft cubes (they have appropriate texture) and are relatively simple, which makes them the best for this task.


![Result 1](Data/Img/frame_time_lines_1k.jpg)
![Result 2](Data/Img/frame_time_bar_1k.jpg)

Here I tried plotting the time taken to render a frame. Either looking at first or second plot does not make much of a difference, instancing does not provide high speed boost on low number of instances.


![Result 3](Data/Img/frame_time_lines_10k.jpg)
![Result 4](Data/Img/frame_time_bar_10k.jpg)

But if we just put 1 more zero near a thousand we get a noticeable contrast. This is due to a fewer number of draw calls (instancing just does one and that's it). The non-instanced version should bind shaders, vertexbuffers, etc. on each iteration, in this situation this will be 10k times. This is a big no no, so if you need to draw multiple exact objects - use instancing. 



Also, here are some photos, I made during this lab:
**Amogus Army:**
![amogus_army.png](Data/Img/amogus_army.png)

**Francua**
![francua.png](Data/Img/francua.png)

**Some random girlie**
![girlie.png](Data/Img/girlie.png)

**Family reunion**
![final.png](Data/Img/final.png)



## Additional Tasks:
- Implemented a Geometry System using BatchBuckets and BatchKeys. Implementation is located in GeometrySystem.cpp.