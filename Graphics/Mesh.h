#ifndef MY_ENGINE_MESH_H
#define MY_ENGINE_MESH_H

#include "Vertex.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "ConstantBuffer.h"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include "Texture.h"


struct MeshMaterial {
    float alphaCutoff = 0.0f; // 0 = opaque
    bool doubleSided = false;
    bool packedMetallicRoughness = false; // metallic in blue, roughness in green
};

class Mesh {
public:
    Mesh(ID3D11Device *device, ID3D11DeviceContext *deviceContext, std::vector<Vertex> &vertices,
         std::vector<DWORD> &indices, std::vector<Texture> &textures, const DX::XMMATRIX &matrixTransform, float op);

    Mesh(const Mesh &mesh);

    void Draw();
    const DX::XMMATRIX & GetTransformMatrix() const;

    ID3D11Buffer *GetVB() const { return vertexbuffer.Get(); }
    ID3D11Buffer *GetIB() const { return indexbuffer.Get(); }
    UINT GetIndexCount() const { return indexbuffer.IndexCount(); }
    const std::vector<Texture> &GetTextures() const { return textures; }
    const float GetOpacity() const { return opacity; }
    const MeshMaterial &GetMaterial() const { return material; }
    void SetMaterial(const MeshMaterial &in_material) { material = in_material; }

    void SetSingleDiffuseTexture(const Texture& texture);

private:
    VertexBuffer<Vertex> vertexbuffer;
    IndexBuffer indexbuffer;
    ID3D11DeviceContext *deviceContext;
    std::vector<Texture> textures;
    DX::XMMATRIX transformMatrix;
    float opacity;
    MeshMaterial material;
};


#endif //MY_ENGINE_MESH_H
