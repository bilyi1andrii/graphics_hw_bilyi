#include "Texture.h"
#include "ErrorLogger.h"
#include <WICTextureLoader.h>
#include <DDSTextureLoader.h>

Texture::Texture(ID3D11Device *device, const Color &color, aiTextureType type) {
    Initialize1x1ColorTexture(device, color, type);
}

Texture::Texture(ID3D11Device *device, const Color *colorData, UINT width, UINT height, aiTextureType type) {
    InitializeColorTexture(device, colorData, width, height, type);
}

Texture::Texture(ID3D11Device* device,
                 ID3D11DeviceContext* deviceContext,
                 const Color& color,
                 aiTextureType in_type)
{
    Initialize1x1ColorTexture(device, deviceContext, color, in_type);
}

Texture::Texture(ID3D11Device* device,
                 ID3D11DeviceContext* deviceContext,
                 const Color* colorData,
                 UINT width, UINT height,
                 aiTextureType in_type)
{
    InitializeColorTexture(device, deviceContext, colorData, width, height, in_type);
}

Texture::Texture(ID3D11Device *device, const std::string &filePath, aiTextureType in_type) {
    type = in_type;
    if (StringConverter::GetFileExtension(filePath) == ".dds") {
        HRESULT hr = DirectX::CreateDDSTextureFromFile(device, StringConverter::StringToWide(filePath).c_str(),
                                                       texture.GetAddressOf(), textureView.GetAddressOf());
        if (FAILED(hr)) {
            Initialize1x1ColorTexture(device, Colors::UnloadedTextureColor, type);
        }
        return;
    }
    HRESULT hr = DirectX::CreateWICTextureFromFile(device, StringConverter::StringToWide(filePath).c_str(),
                                                   texture.GetAddressOf(), textureView.GetAddressOf());
    if (FAILED(hr)) {
        Initialize1x1ColorTexture(device, Colors::UnloadedTextureColor, type);
    }
}

Texture::Texture(ID3D11Device *device, const uint8_t *pData, size_t size, aiTextureType in_type) {
    type = in_type;
    HRESULT hr = DirectX::CreateWICTextureFromMemory(device, pData, size, texture.GetAddressOf(),
                                                     textureView.GetAddressOf());
    COM_ERROR_IF_FAILED(hr, "Failed to create Texture from memory.");
}


Texture::Texture(
    ID3D11Device* device,
    ID3D11DeviceContext* deviceContext,
    const std::string& filePath,
    aiTextureType in_type)
{
    type = in_type;

    UINT loadFlags = 0;

    switch (in_type)
    {
        case aiTextureType_DIFFUSE:
        case aiTextureType_BASE_COLOR:
        case aiTextureType_EMISSIVE:
        case aiTextureType_SPECULAR:
            loadFlags |= DirectX::WIC_LOADER_FORCE_SRGB;
            break;

        case aiTextureType_NORMALS:
        case aiTextureType_HEIGHT:
        case aiTextureType_OPACITY:
        case aiTextureType_METALNESS:
        case aiTextureType_DIFFUSE_ROUGHNESS:
        case aiTextureType_AMBIENT_OCCLUSION:
            loadFlags |= DirectX::WIC_LOADER_IGNORE_SRGB;
            break;

        default:
            loadFlags |= DirectX::WIC_LOADER_FORCE_SRGB;
            break;
    }

    auto wpath = StringConverter::StringToWide(filePath);

    HRESULT hr = DirectX::CreateWICTextureFromFileEx(
        device,
        deviceContext,
        wpath.c_str(),
        0,                          // maxsize
        D3D11_USAGE_DEFAULT,
        D3D11_BIND_SHADER_RESOURCE,
        0,
        0,
        static_cast<DirectX::WIC_LOADER_FLAGS>(loadFlags),
        texture.GetAddressOf(),
        textureView.GetAddressOf());

    if (FAILED(hr))
    {
        // fallback 1x1 debug color
        Initialize1x1ColorTexture(device, Colors::UnloadedTextureColor, in_type);
    }
}


Texture::Texture(
    ID3D11Device* device,
    ID3D11DeviceContext* deviceContext,
    const uint8_t* pData,
    size_t size,
    aiTextureType in_type)
{
    type = in_type;

    // Choose load flags based on texture type
    UINT loadFlags = 0;

    switch (in_type)
    {
        case aiTextureType_DIFFUSE:
        case aiTextureType_BASE_COLOR:
        case aiTextureType_EMISSIVE:
        case aiTextureType_SPECULAR:
            // This is *color* information -> sRGB
            loadFlags |= DirectX::WIC_LOADER_FORCE_SRGB;
            break;

            // Data / linear textures ======================
        case aiTextureType_NORMALS:
        case aiTextureType_HEIGHT:
        case aiTextureType_OPACITY:
        case aiTextureType_METALNESS:
        case aiTextureType_DIFFUSE_ROUGHNESS:
        case aiTextureType_AMBIENT_OCCLUSION:
            // Keep as linear, do NOT reinterpret as sRGB
            loadFlags |= DirectX::WIC_LOADER_IGNORE_SRGB;
            break;

        default:
            // Safe default: treat as sRGB if you mostly have color textures
            loadFlags |= DirectX::WIC_LOADER_FORCE_SRGB;
            break;
    }

    HRESULT hr = DirectX::CreateWICTextureFromMemoryEx(
        device,
        deviceContext,
        pData,
        size,
        0,                           // maxsize (0 = default / no limit)
        D3D11_USAGE_DEFAULT,
        D3D11_BIND_SHADER_RESOURCE,
        0,                           // CPUAccessFlags
        0,                           // MiscFlags
        static_cast<DirectX::WIC_LOADER_FLAGS>(loadFlags),                   // WIC_LOADER_*
        texture.GetAddressOf(),
        textureView.GetAddressOf());

    COM_ERROR_IF_FAILED(hr, "Failed to create Texture from memory.");
}



aiTextureType Texture::GetType() {
    return type;
}

ID3D11ShaderResourceView *Texture::GetTextureResourceView() {
    return textureView.Get();
}

ID3D11ShaderResourceView **Texture::GetTextureResourceViewAddress() {
    return textureView.GetAddressOf();
}

void Texture::Initialize1x1ColorTexture(ID3D11Device *device, const Color &colorData, aiTextureType in_type) {
    InitializeColorTexture(device, &colorData, 1, 1, in_type);
}

void Texture::InitializeColorTexture(ID3D11Device *device, const Color *colorData, UINT width, UINT height,
                                     aiTextureType in_type) {
    type = in_type;
    CD3D11_TEXTURE2D_DESC textureDesc(DXGI_FORMAT_R8G8B8A8_UNORM, width, height);
    ID3D11Texture2D *p2DTexture = nullptr;
    D3D11_SUBRESOURCE_DATA initialData{};
    initialData.pSysMem = colorData;
    initialData.SysMemPitch = width * sizeof(Color);
    HRESULT hr = device->CreateTexture2D(&textureDesc, &initialData, &p2DTexture);
    COM_ERROR_IF_FAILED(hr, "Failed to initialize texture from color data.");
    texture = p2DTexture;
    CD3D11_SHADER_RESOURCE_VIEW_DESC srvDesc(D3D11_SRV_DIMENSION_TEXTURE2D, textureDesc.Format);
    hr = device->CreateShaderResourceView(texture.Get(), &srvDesc, textureView.GetAddressOf());
    COM_ERROR_IF_FAILED(hr, "Failed to create shader resource view from texture generated from color data.");
}

void Texture::Initialize1x1ColorTexture(ID3D11Device* device,
                                        ID3D11DeviceContext* deviceContext,
                                        const Color& colorData,
                                        aiTextureType in_type)
{
    InitializeColorTexture(device, deviceContext, &colorData, 1, 1, in_type);
}


void Texture::InitializeColorTexture(ID3D11Device* device,
                                     ID3D11DeviceContext* /*deviceContext*/,
                                     const Color* colorData,
                                     UINT width, UINT height,
                                     aiTextureType in_type)
{
    type = in_type;

    // Decide whether this fallback texture should be sRGB or linear
    DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM;

    switch (in_type)
    {
        // Color / albedo-style textures -> sRGB
        case aiTextureType_DIFFUSE:
        case aiTextureType_BASE_COLOR:
        case aiTextureType_EMISSIVE:
        case aiTextureType_SPECULAR:
            format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
            break;

        // Data / linear textures -> keep UNORM
        case aiTextureType_NORMALS:
        case aiTextureType_HEIGHT:
        case aiTextureType_OPACITY:
        case aiTextureType_METALNESS:
        case aiTextureType_DIFFUSE_ROUGHNESS:
        case aiTextureType_AMBIENT_OCCLUSION:
            format = DXGI_FORMAT_R8G8B8A8_UNORM;
            break;

        default:
            // Safe default: treat as sRGB (most of your fallbacks are colors)
            format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
            break;
    }

    CD3D11_TEXTURE2D_DESC textureDesc(format, width, height);
    ID3D11Texture2D* p2DTexture = nullptr;

    D3D11_SUBRESOURCE_DATA initialData{};
    initialData.pSysMem = colorData;
    initialData.SysMemPitch = width * sizeof(Color);

    HRESULT hr = device->CreateTexture2D(&textureDesc, &initialData, &p2DTexture);
    COM_ERROR_IF_FAILED(hr, "Failed to initialize texture from color data.");

    texture = p2DTexture;

    CD3D11_SHADER_RESOURCE_VIEW_DESC srvDesc(D3D11_SRV_DIMENSION_TEXTURE2D, textureDesc.Format);
    hr = device->CreateShaderResourceView(texture.Get(), &srvDesc, textureView.GetAddressOf());
    COM_ERROR_IF_FAILED(hr, "Failed to create shader resource view from texture generated from color data.");
}

