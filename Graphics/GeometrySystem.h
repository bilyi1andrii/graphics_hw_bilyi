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
    Microsoft::WRL::ComPtr<ID3D11Buffer> vb;
    Microsoft::WRL::ComPtr<ID3D11Buffer> ib;
    UINT indexCount = 0;
};

struct MeshCPU {
    std::vector<Vertex> vertices;
    std::vector<DWORD> indices;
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
    DirectX::XMFLOAT4X4 world;
};

struct BatchBucket {
    BatchKey key;
    std::vector<InstanceData> instances;
};

enum class RenderMode { Instanced, NonInstanced };

class GeometrySystem {
public:
    void SetNonInstancedProgram(const ProgramHandle &p) {
        nonInstancedProgram_ = p;
        hasNonInstancedProgram_ = true;
    }

    bool Initialize(ID3D11Device *dev, ID3D11DeviceContext *ctx);

    std::vector<BatchKey> RegisterModel(const Model &model, ProgramHandle *prog);

    void AddInstance(const BatchKey &key, const DX::XMFLOAT4X4 &world);

    void RenderAll(RenderMode mode = RenderMode::Instanced);

    Microsoft::WRL::ComPtr<ID3D11Buffer> objectCB;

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

    ProgramHandle nonInstancedProgram_{};
    bool hasNonInstancedProgram_ = false;
};

#endif //MY_ENGINE_GEOMETRYSYSTEM_H
