#ifndef MY_ENGINE_GEOMETRYSYSTEM_H
#define MY_ENGINE_GEOMETRYSYSTEM_H

#include <d3d11.h>

#include "Texture.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "Vertex.h"
#include "Model.h"
#include "Shaders.h"

struct ProgramHandle {
    ID3D11VertexShader *vs = nullptr;
    ID3D11PixelShader *ps = nullptr;
    ID3D11InputLayout *il = nullptr;
};

struct Material {
    std::vector<Texture> textures;
};

struct MeshGpu {
    ID3D11Buffer *vb = nullptr;
    ID3D11Buffer *ib = nullptr;
    UINT indexCount = 0;
};

struct MeshCPU {
    std::vector<Vertex> vertices; // or your common vertex type
    std::vector<uint32_t> indices;
};

namespace ProceduralMesh {
    MeshCPU Plane(float sizeX, float sizeZ, float tileU, float tileV);
}


struct BatchKey {
    ProgramHandle program;
    MeshGpu *mesh;
    Material *material;

    bool operator==(const BatchKey &o) const {
        return program.vs == o.program.vs && program.ps == o.program.ps && program.il == o.program.il
               && mesh == o.mesh && material == o.material;
    }
};


struct InstanceData {
    DirectX::XMFLOAT4X4 world; // row_major in HLSL or transpose on CPU
    // optional: float4 tint;
};

struct BatchBucket {
    BatchKey key;
    std::vector<InstanceData> instances; // CPU list for this frame
};

class GeometrySystem {
public:
    bool Initialize(ID3D11Device *dev, ID3D11DeviceContext *ctx);

    std::vector<BatchKey> RegisterModel(const Model &model, ProgramHandle *prog);

    BatchKey RegisterRaw(ID3D11Buffer *vb, ID3D11Buffer *ib, UINT indexCount,
                         ID3D11ShaderResourceView *albedoSRV, ProgramHandle *prog);

    void AddInstance(const BatchKey &key, const DX::XMFLOAT4X4 &world);

    void RenderAll();

    BatchKey RegisterCPU(
        ID3D11Device *device,
        const MeshCPU &mesh,
        ID3D11ShaderResourceView *albedoSRV,
        ProgramHandle *prog);

private:
    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *context = nullptr;

    Microsoft::WRL::ComPtr<ID3D11Buffer> instanceBuffer;
    UINT instanceCapacity = 0;

    std::vector<BatchBucket> buckets;

    void EnsureInstanceBufferCapacity(UINT instanceCount);


    std::vector<std::unique_ptr<MeshGpu> > meshPool_;
    std::vector<std::unique_ptr<Material> > materialPool_;
};

#endif //MY_ENGINE_GEOMETRYSYSTEM_H
