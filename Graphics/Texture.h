#ifndef MY_ENGINE_TEXTURE_H
#define MY_ENGINE_TEXTURE_H

#include <d3d11.h>
#include <wrl/client.h>
#include "Color.h"
#include <assimp/material.h>

enum class TextureStorageType {
    Invalid,
    None,
    EmbeddedIndexCompressed,
    EmbeddedIndexNonCompressed,
    EmbeddedCompressed,
    EmbeddedNonCompressed,
    Disk
};

class Texture {
public:
    Texture() = default;

    Texture(ID3D11Device *device, const Color &color, aiTextureType type);

    Texture(ID3D11Device *device, const Color *colorData, UINT width, UINT height, aiTextureType type);

    Texture(ID3D11Device *device, const std::string &filePath, aiTextureType type);

    Texture(ID3D11Device * device, const uint8_t* pData, size_t size, aiTextureType type);
    //Generate texture of specific color data
    aiTextureType GetType();

    void SetFromSRV(ID3D11ShaderResourceView* srv, aiTextureType in_type = aiTextureType_DIFFUSE) {
        type = in_type;
        textureView = srv; // ComPtr operator= does AddRef() under the hood
    }

    ID3D11ShaderResourceView *GetTextureResourceView();

    ID3D11ShaderResourceView **GetTextureResourceViewAddress();

private:
    void Initialize1x1ColorTexture(ID3D11Device *device, const Color &colorData, aiTextureType type);

    void InitializeColorTexture(ID3D11Device *device, const Color *colorData, UINT width, UINT height,
                                aiTextureType type);

    Microsoft::WRL::ComPtr<ID3D11Resource> texture = nullptr;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> textureView = nullptr;
    aiTextureType type = aiTextureType_UNKNOWN;
};


#endif //MY_ENGINE_TEXTURE_H
