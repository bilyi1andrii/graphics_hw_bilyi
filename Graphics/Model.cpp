#include "Model.h"
#include <assimp/GltfMaterial.h>
#include <filesystem>

struct PbrRule {
    aiTextureType type;
    std::string suffix;
};

bool HasTextureOfType(const std::vector<Texture> &textures, aiTextureType type) {
    for (const auto &t: textures)
        if (t.GetType() == type)
            return true;
    return false;
}

void EnsurePbrDefaultMaps(std::vector<Texture> &textures, ID3D11Device *device) {
    if (!HasTextureOfType(textures, aiTextureType_METALNESS)) {
        textures.emplace_back(
            device,
            Color(0, 0, 0),
            aiTextureType_METALNESS
        );
    }

    if (!HasTextureOfType(textures, aiTextureType_DIFFUSE_ROUGHNESS)) {
        textures.emplace_back(
            device,
            Color(128, 128, 128),
            aiTextureType_DIFFUSE_ROUGHNESS
        );
    }

    if (!HasTextureOfType(textures, aiTextureType_AMBIENT_OCCLUSION)) {
        textures.emplace_back(
            device,
            Color(255, 255, 255),
            aiTextureType_AMBIENT_OCCLUSION
        );
    }

    if (!HasTextureOfType(textures, aiTextureType_NORMALS)) {
        textures.emplace_back(
            device,
            Color(128, 128, 255),
            aiTextureType_NORMALS
        );
    }
}


void AttachPbrTexturesForMaterialByName(
    aiMaterial *material,
    const std::string &baseDir,
    const std::function<Texture(const std::string &, aiTextureType)> &load,
    std::vector<Texture> &outTextures
) {
    aiString matName;
    if (material->Get(AI_MATKEY_NAME, matName) != AI_SUCCESS)
        return;

    std::string prefix = matName.C_Str();

    static const char *kExts[] = {".png", ".jpg", ".jpeg"};

    static const std::vector<PbrRule> kPbrRules = {
        {aiTextureType_METALNESS, "_m"},
        {aiTextureType_DIFFUSE_ROUGHNESS, "_r"},
        {aiTextureType_AMBIENT_OCCLUSION, "_ao"},
        {aiTextureType_NORMALS, "_n"},
        {aiTextureType_EMISSIVE, "_e"},
        {aiTextureType_HEIGHT, "_h"},
        {aiTextureType_OPACITY, "_d"},
    };

    auto tryAdd = [&](aiTextureType type, const std::string &suffix) {
        if (HasTextureOfType(outTextures, type))
            return;
        for (auto ext: kExts) {
            std::string filename = prefix + suffix + ext;
            std::filesystem::path full = baseDir;
            full /= filename;

            if (std::filesystem::exists(full)) {
                outTextures.push_back(load(full.string(), type));
                return;
            }
        }
    };

    for (const auto &[type, sfx]: kPbrRules) {
        tryAdd(type, sfx);
    }
}


bool Model::Initialize(const std::string &filePath, ID3D11Device *in_device, ID3D11DeviceContext *in_deviceContext,
                       ConstantBuffer<CB_VS_vertexshader> &in_cb_vs_vertexshader, bool usePBRTextures) {
    device = in_device;
    deviceContext = in_deviceContext;
    cb_vs_vertexshader = &in_cb_vs_vertexshader;
    usePBR = usePBRTextures;

    try {
        if (!LoadModel(filePath)) {
            ErrorLogger::Log("Could not load a model");
            return false;
        }
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
        return false;
    }

    return true;
}


void Model::Draw(const DX::XMMATRIX &worldMatrix, const DX::XMMATRIX &viewProjectionMatrix) {
    //Update Constant buffer with WVP Matrix
    cb_vs_vertexshader->data.mat = worldMatrix * viewProjectionMatrix;
    //Calculate World-View-Projection Matrix
    cb_vs_vertexshader->data.mat = XMMatrixTranspose(cb_vs_vertexshader->data.mat);
    cb_vs_vertexshader->ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, cb_vs_vertexshader->GetAddressOf());

    for (auto &mesh: meshes) {
        mesh.Draw();
    }
}

const std::vector<Mesh> &Model::Meshes() const { return meshes; }

void Model::SetSolidDiffuseColor(const Color &c) {
    for (auto &m: meshes) {
        m.SetSingleDiffuseTexture(Texture(device, c, aiTextureType_DIFFUSE));
    }
}


bool Model::LoadModel(const std::string &filePath) {
    Assimp::Importer importer;
    directory = StringConverter::GetDirectoryFromPath(filePath);

    const aiScene *pScene = importer.ReadFile(filePath,
                                              aiProcess_Triangulate | // store in triagles if it is not
                                              aiProcess_ConvertToLeftHanded | // left-handed coordinate system
                                              aiProcess_CalcTangentSpace);

    if (pScene == nullptr)
        return false;

    ProcessNode(pScene->mRootNode, pScene, DX::XMMatrixIdentity());

    return true;
}

void Model::ProcessNode(aiNode *node, const aiScene *scene, const DX::XMMATRIX &parentTransformMatrix) {
    DX::XMMATRIX nodeTransformMatrix = DX::XMMatrixTranspose(DX::XMMATRIX(&node->mTransformation.a1)) *
                                       parentTransformMatrix;

    for (UINT i = 0; i < node->mNumMeshes; i++) {
        aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
        meshes.emplace_back(ProcessMesh(mesh, scene, nodeTransformMatrix));
    }

    for (UINT i = 0; i < node->mNumChildren; i++) {
        ProcessNode(node->mChildren[i], scene, nodeTransformMatrix);
    }
}

Mesh Model::ProcessMesh(aiMesh *mesh, const aiScene *scene, const DX::XMMATRIX &transformMatrix) {
    std::vector<Vertex> vertices;
    std::vector<DWORD> indices;

    for (UINT i = 0; i < mesh->mNumVertices; i++) {
        Vertex vertex;

        vertex.pos.x = mesh->mVertices[i].x;
        vertex.pos.y = mesh->mVertices[i].y;
        vertex.pos.z = mesh->mVertices[i].z;

        vertex.normal.x = mesh->mNormals[i].x;
        vertex.normal.y = mesh->mNormals[i].y;
        vertex.normal.z = mesh->mNormals[i].z;

        if (mesh->mTextureCoords[0]) {
            vertex.texCoord.x = mesh->mTextureCoords[0][i].x;
            vertex.texCoord.y = mesh->mTextureCoords[0][i].y;
        }

        if (mesh->HasTangentsAndBitangents()) {
            vertex.tangent.x = mesh->mTangents[i].x;
            vertex.tangent.y = mesh->mTangents[i].y;
            vertex.tangent.z = mesh->mTangents[i].z;
        } else {
            vertex.tangent = {1.0f, 0.0f, 0.0f};
        }

        DX::XMVECTOR worldPos = DX::XMVector3TransformCoord(DX::XMLoadFloat3(&vertex.pos), transformMatrix);
        DX::XMStoreFloat3(&boundsMin, DX::XMVectorMin(DX::XMLoadFloat3(&boundsMin), worldPos));
        DX::XMStoreFloat3(&boundsMax, DX::XMVectorMax(DX::XMLoadFloat3(&boundsMax), worldPos));

        vertices.emplace_back(vertex);
    }

    for (UINT i = 0; i < mesh->mNumFaces; i++) {
        aiFace face = mesh->mFaces[i];
        for (UINT j = 0; j < face.mNumIndices; j++)
            indices.emplace_back(face.mIndices[j]);
    }

    std::vector<Texture> textures;
    aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];

    std::vector<Texture> diffuseTextures = LoadMaterialTextures(material, aiTextureType_DIFFUSE, scene);
    textures.insert(textures.end(), diffuseTextures.begin(), diffuseTextures.end());

    MeshMaterial meshMaterial;
    if (usePBR) {
        LoadGltfMaps(material, scene, textures, meshMaterial);

        AttachPbrTexturesForMaterialByName(
            material,
            directory,
            [this](const std::string &path, aiTextureType type) { return LoadTextureFile(path, type); },
            textures
        );

        EnsurePbrDefaultMaps(textures, device);
    }

    float opacity = 1.0f;
    material->Get(AI_MATKEY_OPACITY, opacity);

    Mesh out{device, deviceContext, vertices, indices, textures, transformMatrix, opacity};
    out.SetMaterial(meshMaterial);
    return out;
}

// glTF materials: alpha mode, double-sided, normal map and the packed metallic-roughness map (Assimp keeps it as
// an unknown texture), bound to both the metallic and the roughness slot.
void Model::LoadGltfMaps(aiMaterial *material, const aiScene *scene, std::vector<Texture> &textures,
                         MeshMaterial &meshMaterial) {
    aiString alphaMode;
    if (material->Get(AI_MATKEY_GLTF_ALPHAMODE, alphaMode) != AI_SUCCESS)
        return;

    if (std::string(alphaMode.C_Str()) == "MASK") {
        meshMaterial.alphaCutoff = 0.5f;
        material->Get(AI_MATKEY_GLTF_ALPHACUTOFF, meshMaterial.alphaCutoff);
    }
    int twoSided = 0;
    if (material->Get(AI_MATKEY_TWOSIDED, twoSided) == AI_SUCCESS)
        meshMaterial.doubleSided = twoSided != 0;

    if (material->GetTextureCount(aiTextureType_NORMALS) > 0) {
        std::vector<Texture> normal = LoadMaterialTextures(material, aiTextureType_NORMALS, scene);
        textures.insert(textures.end(), normal.begin(), normal.end());
    }
    if (material->GetTextureCount(aiTextureType_UNKNOWN) > 0) {
        Texture metallic = LoadMaterialTextures(material, aiTextureType_UNKNOWN, scene, aiTextureType_METALNESS).front();
        Texture roughness;
        roughness.SetFromSRV(metallic.GetTextureResourceView(), aiTextureType_DIFFUSE_ROUGHNESS);
        textures.push_back(metallic);
        textures.push_back(roughness);
        meshMaterial.packedMetallicRoughness = true;
    }
}

Texture Model::LoadTextureFile(const std::string &filePath, aiTextureType type) {
    auto [it, inserted] = textureCache.try_emplace(filePath + '|' + std::to_string(type));
    if (inserted)
        it->second = Texture(device, deviceContext, filePath, type);
    return it->second;
}


TextureStorageType Model::DetermineTextureStorageType(const aiScene *pScene, aiMaterial *pMat, unsigned int index,
                                                      aiTextureType in_textureType) {
    if (pMat->GetTextureCount(in_textureType) == 0)
        return TextureStorageType::None;

    aiString path;
    pMat->GetTexture(in_textureType, index, &path);
    std::string texturePath = path.C_Str();
    //Check if texture is an embedded indexed texture by seeing if the file path is an index #
    if (texturePath[0] == '*') {
        if (pScene->mTextures[0]->mHeight == 0) {
            return TextureStorageType::EmbeddedIndexCompressed;
        }
        assert("SUPPORT DOES NOT EXIST YET FOR INDEXED NON COMPRESSED TEXTURES!" && 0);
        return TextureStorageType::EmbeddedIndexNonCompressed;
    }
    //Check if texture is an embedded texture but not indexed (path will be the texture's name instead of #)
    if (auto pTex = pScene->GetEmbeddedTexture(texturePath.c_str())) {
        if (pTex->mHeight == 0) {
            return TextureStorageType::EmbeddedCompressed;
        }
        assert("SUPPORT DOES NOT EXIST YET FOR EMBEDDED NON COMPRESSED TEXTURES!" && 0);
        return TextureStorageType::EmbeddedNonCompressed;
    }
    //Lastly check if texture is a filepath by checking for period before extension name
    if (texturePath.find('.') != std::string::npos) {
        return TextureStorageType::Disk;
    }

    return TextureStorageType::None; // No texture exists
}

std::vector<Texture> Model::LoadMaterialTextures(aiMaterial *pMaterial, aiTextureType in_textureType,
                                                 const aiScene *pScene, aiTextureType storeAs) {
    const aiTextureType type = storeAs == aiTextureType_NONE ? in_textureType : storeAs;
    std::vector<Texture> materialTextures;
    TextureStorageType storetype = TextureStorageType::Invalid;
    unsigned int textureCount = pMaterial->GetTextureCount(in_textureType);

    if (textureCount == 0) //If there are no textures
    {
        storetype = TextureStorageType::None;
        aiColor3D aiColor(0.0f, 0.0f, 0.0f);
        switch (in_textureType) {
            case aiTextureType_DIFFUSE: {
                pMaterial->Get(AI_MATKEY_COLOR_DIFFUSE, aiColor);
                if (aiColor.IsBlack()) //If color = black, just use grey
                {
                    materialTextures.emplace_back(device, Colors::UnloadedTextureColor, in_textureType);
                    return materialTextures;
                }
                materialTextures.emplace_back(device,
                                              Color(aiColor.r * 255, aiColor.g * 255, aiColor.b * 255),
                                              in_textureType);
                return materialTextures;
            }

            default: ;
        }
    } else {
        for (UINT i = 0; i < textureCount; i++) {
            aiString path;
            pMaterial->GetTexture(in_textureType, i, &path);
            storetype = DetermineTextureStorageType(pScene, pMaterial, i, in_textureType);
            switch (storetype) {
                case TextureStorageType::EmbeddedIndexCompressed: {
                    int index = GetTextureIndex(&path);
                    Texture embeddedIndexedTexture(
                        device, deviceContext,
                        reinterpret_cast<uint8_t *>(pScene->mTextures[index]->pcData),
                        pScene->mTextures[index]->mWidth,
                        type
                    );
                    materialTextures.push_back(embeddedIndexedTexture);
                    break;
                }
                case TextureStorageType::EmbeddedCompressed: {
                    const aiTexture *pTexture = pScene->GetEmbeddedTexture(path.C_Str());
                    Texture embeddedTexture(
                        device, deviceContext,
                        reinterpret_cast<uint8_t *>(pTexture->pcData),
                        pTexture->mWidth,
                        type
                    );
                    materialTextures.push_back(embeddedTexture);
                    break;
                }
                case TextureStorageType::Disk: {
                    std::string filename = directory + '/' + path.C_Str();
                    materialTextures.push_back(LoadTextureFile(filename, type));
                    break;
                }
                default: ;
            }
        }
    }
    if (materialTextures.empty()) {
        materialTextures.emplace_back(
            device,
            Colors::UnhandledTextureColor,
            type
        );
    }
    return materialTextures;
}

int Model::GetTextureIndex(aiString *pStr) {
    assert(pStr->length >= 2);
    return std::atoi(&pStr->C_Str()[1]);
}
