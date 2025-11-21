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

    Texture(ID3D11Device *device, const uint8_t *pData, size_t size, aiTextureType type);


    Texture(ID3D11Device* device,
                 ID3D11DeviceContext* deviceContext,
                 const Color& color,
                 aiTextureType in_type);

    Texture(ID3D11Device* device,
                 ID3D11DeviceContext* deviceContext,
                 const Color* colorData,
                 UINT width, UINT height,
                 aiTextureType in_type);

    Texture(ID3D11Device *device, ID3D11DeviceContext *deviceContext, const std::string &filePath, aiTextureType in_type);

    Texture(ID3D11Device *device, ID3D11DeviceContext *deviceContext, const uint8_t *pData, size_t size, aiTextureType type);

    aiTextureType GetType();

    void SetFromSRV(ID3D11ShaderResourceView *srv, aiTextureType in_type = aiTextureType_DIFFUSE) {
        type = in_type;
        textureView = srv;
    }

    ID3D11ShaderResourceView *GetTextureResourceView();

    ID3D11ShaderResourceView **GetTextureResourceViewAddress();

private:
    void Initialize1x1ColorTexture(ID3D11Device *device, const Color &colorData, aiTextureType type);

    void InitializeColorTexture(ID3D11Device *device, const Color *colorData, UINT width, UINT height,
                                aiTextureType type);

    void Initialize1x1ColorTexture(ID3D11Device* device,
                                        ID3D11DeviceContext* deviceContext,
                                        const Color& colorData,
                                        aiTextureType in_type);

    void InitializeColorTexture(ID3D11Device* device,
                                     ID3D11DeviceContext* /*deviceContext*/,
                                     const Color* colorData,
                                     UINT width, UINT height,
                                     aiTextureType in_type);

    Microsoft::WRL::ComPtr<ID3D11Resource> texture = nullptr;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> textureView = nullptr;
    aiTextureType type = aiTextureType_UNKNOWN;
};


#endif //MY_ENGINE_TEXTURE_H
