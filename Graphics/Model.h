#ifndef D3D11_TUTORIAL_MODEL_H
#define D3D11_TUTORIAL_MODEL_H

#include "Mesh.h"
namespace DX = DirectX;

class Model {
public:
    bool Initialize(const std::string &filePath, ID3D11Device *device, ID3D11DeviceContext *deviceContext,
                    ConstantBuffer<CB_VS_vertexshader> &cb_vs_vertexshader, bool usePBRTextures);


    void Draw(const DX::XMMATRIX &worldMatrix, const DX::XMMATRIX &viewProjectionMatrix);

    const std::vector<Mesh> &Meshes() const;

    void SetSolidDiffuseColor(const Color& c);

    bool usePBR = false;

private:
    std::vector<Mesh> meshes;

    bool LoadModel(const std::string &filePath);

    void ProcessNode(aiNode *node, const aiScene *scene, const DX::XMMATRIX & parentTransformMatrix);

    Mesh ProcessMesh(aiMesh *mesh, const aiScene *scene, const DX::XMMATRIX &transformMatrix);

    static TextureStorageType DetermineTextureStorageType(const aiScene *pScene, aiMaterial *pMat, unsigned int index,
                                                          aiTextureType textureType);

    std::vector<Texture> LoadMaterialTextures(aiMaterial *pMaterial, aiTextureType textureType, const aiScene *pScene);

    static int GetTextureIndex(aiString *pStr);


    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *deviceContext = nullptr;
    ConstantBuffer<CB_VS_vertexshader> *cb_vs_vertexshader = nullptr;
    std::string directory;
};

#endif //D3D11_TUTORIAL_MODEL_H
