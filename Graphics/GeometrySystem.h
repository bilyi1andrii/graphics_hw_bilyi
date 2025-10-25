#ifndef MY_ENGINE_GEOMETRYSYSTEM_H
#define MY_ENGINE_GEOMETRYSYSTEM_H

#include <d3d11.h>

#include "Texture.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "Vertex.h"
#include "Model.h"
#include "Shaders.h"
#include "GameObject.h"
#include "InstanceBuffer.h"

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
    DX::XMMATRIX transformMatrix = DX::XMMatrixIdentity();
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
    std::shared_ptr<MeshGpu> mesh;
    std::shared_ptr<Material> material;

    bool operator==(const BatchKey &o) const {
        return program.vs == o.program.vs && program.ps == o.program.ps && program.il == o.program.il
               && mesh.get() == o.mesh.get() && material.get() == o.material.get();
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
    void submitGrid(const GameObject &go, const std::vector<BatchKey> &keys, std::vector<BatchBucket> &buckets,
                    int rows, int cols, float spacingX,
                    float spacingZ);

    bool Initialize(ID3D11Device *dev, ID3D11DeviceContext *ctx);

    std::vector<BatchKey> RegisterModel(const Model &model, ProgramHandle *prog);

    void AddInstance(const BatchKey &key, const DX::XMFLOAT4X4 &world, std::vector<BatchBucket> &buckets);

    void RenderAll(std::vector<BatchBucket> & buckets, RenderMode mode = RenderMode::Instanced);

    ConstantBuffer<ObjectCB> objectCB;

    BatchKey RegisterCPU(
        ID3D11Device *device,
        const MeshCPU &mesh,
        ID3D11ShaderResourceView *albedoSRV,
        ProgramHandle *prog);

    // std::vector<BatchBucket>& GetBuckets();
    // std::vector<BatchBucket>& GetBucketsInstance();

private:
    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *deviceContext = nullptr;

    InstanceBuffer<InstanceData> instanceBuffer;
};

#endif //MY_ENGINE_GEOMETRYSYSTEM_H
