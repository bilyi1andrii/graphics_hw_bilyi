#ifndef D3D11_TUTORIAL_MODEL_H
#define D3D11_TUTORIAL_MODEL_H

#include "Mesh.h"
#include <cfloat>
#include <functional>
#include <unordered_map>
namespace DX = DirectX;

class Model {
public:
    bool Initialize(const std::string &filePath, ID3D11Device *device, ID3D11DeviceContext *deviceContext,
                    ConstantBuffer<CB_VS_vertexshader> &cb_vs_vertexshader, bool usePBRTextures);


    void Draw(const DX::XMMATRIX &worldMatrix, const DX::XMMATRIX &viewProjectionMatrix);

    const std::vector<Mesh> &Meshes() const;

    void SetSolidDiffuseColor(const Color& c);

    bool usePBR = false;

    DX::XMFLOAT3 boundsMin{FLT_MAX, FLT_MAX, FLT_MAX};
    DX::XMFLOAT3 boundsMax{-FLT_MAX, -FLT_MAX, -FLT_MAX};

private:
    std::vector<Mesh> meshes;

    bool LoadModel(const std::string &filePath);

    void ProcessNode(aiNode *node, const aiScene *scene, const DX::XMMATRIX & parentTransformMatrix);

    Mesh ProcessMesh(aiMesh *mesh, const aiScene *scene, const DX::XMMATRIX &transformMatrix);

    static TextureStorageType DetermineTextureStorageType(const aiScene *pScene, aiMaterial *pMat, unsigned int index,
                                                          aiTextureType textureType);

    std::vector<Texture> LoadMaterialTextures(aiMaterial *pMaterial, aiTextureType textureType, const aiScene *pScene,
                                              aiTextureType storeAs = aiTextureType_NONE);

    Texture LoadTextureFile(const std::string &filePath, aiTextureType type);

    void LoadGltfMaps(aiMaterial *material, const aiScene *scene, std::vector<Texture> &textures,
                      MeshMaterial &meshMaterial);

    static int GetTextureIndex(aiString *pStr);


    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *deviceContext = nullptr;
    ConstantBuffer<CB_VS_vertexshader> *cb_vs_vertexshader = nullptr;
    std::string directory;
    std::unordered_map<std::string, Texture> textureCache;
};

#endif //D3D11_TUTORIAL_MODEL_H
