#include "SkyBox.h"
#include <DirectXMath.h>
#include <WICTextureLoader.h>
#include "ErrorLogger.h"

HRESULT SkyBox::CreateCubemapFromFiles(
    const std::wstring (&files)[6],
    ID3D11ShaderResourceView **outSRV) {

    using Microsoft::WRL::ComPtr;

    ComPtr<ID3D11Resource> srcRes[6];
    ComPtr<ID3D11Texture2D> srcTex[6];

    for (int i = 0; i < 6; ++i) {
        HRESULT hr = DirectX::CreateWICTextureFromFile(
            device, deviceContext,
            files[i].c_str(),
            srcRes[i].GetAddressOf(), nullptr);
        if (FAILED(hr)) return hr;
        hr = srcRes[i].As(&srcTex[i]);
        if (FAILED(hr)) return hr;
    }

    D3D11_TEXTURE2D_DESC desc;
    srcTex[0]->GetDesc(&desc);

    D3D11_TEXTURE2D_DESC cubeDesc = desc;
    cubeDesc.ArraySize = 6;
    cubeDesc.MiscFlags |= D3D11_RESOURCE_MISC_TEXTURECUBE;
    cubeDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    ComPtr<ID3D11Texture2D> cubeTex;
    HRESULT hr = device->CreateTexture2D(&cubeDesc, nullptr, cubeTex.GetAddressOf());
    if (FAILED(hr)) return hr;

    for (int face = 0; face < 6; ++face) {
        UINT destSubresource = D3D11CalcSubresource(0, face, cubeDesc.MipLevels);
        UINT srcSubresource = 0;

        deviceContext->CopySubresourceRegion(
            cubeTex.Get(), destSubresource,
            0, 0, 0,
            srcTex[face].Get(), srcSubresource,
            nullptr);
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = cubeDesc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
    srvDesc.TextureCube.MostDetailedMip = 0;
    srvDesc.TextureCube.MipLevels = cubeDesc.MipLevels;

    hr = device->CreateShaderResourceView(cubeTex.Get(), &srvDesc, outSRV);
    return hr;
}

bool SkyBox::Initialize(ID3D11Device* dev,
                        ID3D11DeviceContext* context,
                        const std::wstring (&files)[6])
{
    device = dev;
    deviceContext = context;

    SkyVertex vertices[] = {
        // +X (right)
        { {  1.f, -1.f, -1.f } },
        { {  1.f,  1.f, -1.f } },
        { {  1.f,  1.f,  1.f } },
        { {  1.f, -1.f,  1.f } },

        // -X (left)
        { { -1.f, -1.f,  1.f } },
        { { -1.f,  1.f,  1.f } },
        { { -1.f,  1.f, -1.f } },
        { { -1.f, -1.f, -1.f } },

        // +Y (up)
        { { -1.f,  1.f, -1.f } },
        { { -1.f,  1.f,  1.f } },
        { {  1.f,  1.f,  1.f } },
        { {  1.f,  1.f, -1.f } },

        // -Y (down)
        { { -1.f, -1.f,  1.f } },
        { { -1.f, -1.f, -1.f } },
        { {  1.f, -1.f, -1.f } },
        { {  1.f, -1.f,  1.f } },

        // +Z (front)
        { { -1.f, -1.f,  1.f } },
        { {  1.f, -1.f,  1.f } },
        { {  1.f,  1.f,  1.f } },
        { { -1.f,  1.f,  1.f } },

        // -Z (back)
        { {  1.f, -1.f, -1.f } },
        { { -1.f, -1.f, -1.f } },
        { { -1.f,  1.f, -1.f } },
        { {  1.f,  1.f, -1.f } },
    };

    DWORD indices[] = {
        // +X
        0, 1, 2, 0, 2, 3,
        // -X
        4, 5, 6, 4, 6, 7,
        // +Y
        8, 9,10, 8,10,11,
        // -Y
        12,13,14, 12,14,15,
        // +Z
        16,17,18, 16,18,19,
        // -Z
        20,21,22, 20,22,23
    };

    vb.Initialize(device, vertices, sizeof(vertices));
    ib.Initialize(device, indices, sizeof(indices));

    HRESULT hr = CreateCubemapFromFiles(files, cubeSRV.GetAddressOf());
    if (FAILED(hr)) {
        ErrorLogger::Log("Failed to create skybox cubemap.");
        return false;
    }

    return true;
}

