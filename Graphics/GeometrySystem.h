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


struct Program {
    ID3D11VertexShader *vs = nullptr;
    ID3D11PixelShader *ps = nullptr;
    ID3D11InputLayout *il = nullptr;
    // ID3D11RasterizerState *rs = nullptr;
    // ID3D11DepthStencilState *dss = nullptr;
    // ID3D11BlendState *bs = nullptr;
    // D3D11_PRIMITIVE_TOPOLOGY topo = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

    void Bind(ID3D11DeviceContext *ctx, UINT stencilRef = 0) const {
        ctx->IASetInputLayout(il);
        // ctx->IASetPrimitiveTopology(topo);
        ctx->VSSetShader(vs, nullptr, 0);
        ctx->PSSetShader(ps, nullptr, 0);
        // ctx->RSSetState(rs);
        // ctx->OMSetDepthStencilState(dss, stencilRef);
        // float blendFactor[4] = {0, 0, 0, 0};
        // ctx->OMSetBlendState(bs, blendFactor, 0xFFFFFFFF);
    }
};

enum class ShadingModel : uint32_t {
    Blinn = 0,
    PBR = 1,
    Emissive = 2
};


struct Material {
    std::vector<Texture> textures;
    DX::XMFLOAT3 emissiveColor = {0, 0, 0};
    float emissiveStrength = 0.0f;
    float opacity = 1.0f;

    float metallicFactor = 0.0f; // 0 = dielectric, 1 = metal
    float roughnessFactor = 0.5f;
    float aoFactor = 1.0f;

    // ShadingModel shadingModel = ShadingModel::Blinn;

    bool hasEmissive() const { return emissiveStrength > 0.0f; }

    const Texture* findTexture(aiTextureType type) const {
        for (auto& t : textures)
            if (t.GetType() == type)
                return &t;
        return nullptr;
    }
};

using MaterialPred = std::function<bool(const Material &)>;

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
    // ProgramHandle program;
    MeshGpu *mesh = nullptr;
    Material *material = nullptr;

    bool operator==(const BatchKey &o) const {
        // program.vs == o.program.vs && program.ps == o.program.ps && program.il == o.program.il
        return mesh == o.mesh && material == o.material;
    }
};


struct InstanceData {
    DirectX::XMFLOAT4X4 world;
};

struct TransparentItem {
    BatchKey key;
    InstanceData instance{};
};

struct BatchBucket {
    BatchKey key;
    std::vector<InstanceData> instances;
};

enum class RenderMode { Instanced, NonInstanced };

enum class ObjectType { Static, Dynamic };

class GeometrySystem {
public:
    GeometrySystem() = default;
    ~GeometrySystem() { destroyAll(); }
    GeometrySystem(const GeometrySystem &) = delete;
    GeometrySystem &operator=(const GeometrySystem &) = delete;

    void submitGridDynamic(RenderMode mode, const GameObject &go, const std::vector<BatchKey> &keys,
                           int rows, int cols, float spacingX,
                           float spacingZ);
    void submitGridStatic(RenderMode mode, const GameObject &go, const std::vector<BatchKey> &keys,
                          int rows, int cols, float spacingX,
                          float spacingZ);

    bool Initialize(ID3D11Device *dev, ID3D11DeviceContext *ctx);

    std::vector<BatchKey> RegisterModel(const Model &model);

    void AddDynamic(RenderMode mode, const BatchKey &key, const DX::XMFLOAT4X4 &world);
    void AddStatic(RenderMode mode, const BatchKey &key, const DX::XMFLOAT4X4 &world);

    void Render(RenderMode mode, Program &program, bool clearBuckets = true, MaterialPred pred = nullptr);

    void AddTransparent(const BatchKey &key,
                        const DirectX::XMFLOAT4X4 &world);

    void submitSingle(const std::vector<BatchKey> &keys, const GameObject &go);

    void RenderTransparent(const DirectX::XMFLOAT3 &cameraPos, Program &program);

    BatchKey RegisterCPU(ID3D11Device *in_device,
                         const MeshCPU &meshCPU,
                         ID3D11ShaderResourceView *albedoSRV);

    ConstantBuffer<ObjectCB> objectCB;
    ConstantBuffer<CB_PS_Material> materialCB;
    ConstantBuffer<CB_PS_PBRMaterial> pbrMaterialCB;

private:
    MeshGpu *makeMesh() {
        meshPool.push_back(new MeshGpu());
        return meshPool.back();
    }

    Material *makeMat() {
        materialPool.push_back(new Material());
        return materialPool.back();
    }

    void destroyAll() {
        bucketsInstancedDynamic.clear();
        bucketsInstancedStatic.clear();
        bucketsNonInstancedDynamic.clear();
        bucketsNonInstancedStatic.clear();

        for (auto *p: meshPool) delete p;
        for (auto *p: materialPool) delete p;
        meshPool.clear();
        materialPool.clear();
    }

    std::vector<BatchBucket> &bucketsFor(RenderMode mode, ObjectType obj_type) {
        if (obj_type == ObjectType::Static)
            return (mode == RenderMode::Instanced) ? bucketsInstancedStatic : bucketsNonInstancedStatic;
        return (mode == RenderMode::Instanced) ? bucketsInstancedDynamic : bucketsNonInstancedDynamic;
    }

    BatchBucket &getOrCreate(std::vector<BatchBucket> &list, const BatchKey &key);

    void AddObject(RenderMode mode, ObjectType obj_type, const BatchKey &key, const DX::XMFLOAT4X4 &world);


    template<class AddFunc>
    static void submitGrid(const GameObject &go, const std::vector<BatchKey> &keys, int rows, int cols,
                           float spacingX, float spacingZ, AddFunc &&add_func) {
        const DX::XMMATRIX base = go.GetWorldMatrix();
        const float cx = (static_cast<float>(cols) - 1) * 0.5f;
        const float cz = (static_cast<float>(rows) - 1) * 0.5f;

        DX::XMFLOAT4X4 worldT{};
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                float x = (static_cast<float>(c) - cx) * spacingX;
                float z = (static_cast<float>(r) - cz) * spacingZ;

                DX::XMMATRIX offset = DX::XMMatrixTranslation(x, 0.0f, z);
                DX::XMMATRIX world = base * offset;

                for (const auto &k: keys) {
                    DX::XMMATRIX final = k.mesh->transformMatrix * world;
                    XMStoreFloat4x4(&worldT, XMMatrixTranspose(final));
                    add_func(k, worldT);
                }
            }
        }
    }

    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *deviceContext = nullptr;

    InstanceBuffer<InstanceData> instanceBuffer;

    std::vector<BatchBucket> bucketsInstancedDynamic;
    std::vector<BatchBucket> bucketsNonInstancedDynamic;
    std::vector<BatchBucket> bucketsInstancedStatic;
    std::vector<BatchBucket> bucketsNonInstancedStatic;

    std::vector<TransparentItem> transparentNonInstanced;

    std::vector<MeshGpu *> meshPool;
    std::vector<Material *> materialPool;
};

#endif //MY_ENGINE_GEOMETRYSYSTEM_H
