#include "ShadowMap.h"

#include <stdexcept>


static void SafeReleaseRTVs(ID3D11DeviceContext *ctx) {
    // Ensure no SRV/DSV still bound if you’re about to rebind
    ID3D11ShaderResourceView *nullSRVs[8] = {};
    ctx->PSSetShaderResources(0, 8, nullSRVs);
}


bool ShadowMap::Initialize(ID3D11Device *dev, ID3D11DeviceContext *ctx, UINT size) {
    device = dev;
    context = ctx;
    shadowSize = std::max<UINT>(64, size);

    // Viewport for the shadow pass
    shadowViewport.TopLeftX = 0.0f;
    shadowViewport.TopLeftY = 0.0f;
    shadowViewport.Width = static_cast<float>(shadowSize);
    shadowViewport.Height = static_cast<float>(shadowSize);
    shadowViewport.MinDepth = 0.0f;
    shadowViewport.MaxDepth = 1.0f;

    // LightVP constant buffer
    HRESULT hr = lightVP_CB.Initialize(device, context);
    if (FAILED(hr)) return false;

    // Rasterizer (optional – sane defaults)
    D3D11_RASTERIZER_DESC rsDesc{};
    rsDesc.FillMode = D3D11_FILL_SOLID;
    rsDesc.CullMode = D3D11_CULL_BACK;
    rsDesc.DepthClipEnable = TRUE;
    if (FAILED(device->CreateRasterizerState(&rsDesc, shadowRS.GetAddressOf()))) return false;

    // Sampler for reading shadow map in main pass (no comparison yet)
    D3D11_SAMPLER_DESC sdesc{};
    sdesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sdesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sdesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sdesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sdesc.BorderColor[0] = 1.0f; // white border → outside shadow-map = lit
    sdesc.BorderColor[1] = 1.0f;
    sdesc.BorderColor[2] = 1.0f;
    sdesc.BorderColor[3] = 1.0f;
    sdesc.ComparisonFunc = D3D11_COMPARISON_NEVER; // not using comparison sampler yet
    sdesc.MinLOD = 0;
    sdesc.MaxLOD = D3D11_FLOAT32_MAX;
    if (FAILED(device->CreateSamplerState(&sdesc, shadowSampler.GetAddressOf()))) return false;

    D3D11_DEPTH_STENCIL_DESC ds{};
    ds.DepthEnable = TRUE;
    ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    ds.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
    device->CreateDepthStencilState(&ds, shadowDSS.GetAddressOf());

    CreateResources();
    return true;
}

void ShadowMap::Resize(UINT size) {
    shadowSize = std::max<UINT>(64, size);
    shadowViewport.Width = static_cast<float>(shadowSize);
    shadowViewport.Height = static_cast<float>(shadowSize);
    shadowTex.Reset();
    shadowDSV.Reset();
    shadowSRV.Reset();
    CreateResources();
}

void ShadowMap::CreateResources() {
    // --- Create typeless depth texture that can be bound as DSV + SRV
    D3D11_TEXTURE2D_DESC texDesc{};
    texDesc.Width = shadowSize;
    texDesc.Height = shadowSize;
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_R32_TYPELESS;
    texDesc.SampleDesc.Count = 1;
    texDesc.SampleDesc.Quality = 0;
    texDesc.Usage = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    texDesc.CPUAccessFlags = 0;
    texDesc.MiscFlags = 0;

    HRESULT hr = device->CreateTexture2D(&texDesc, nullptr, shadowTex.GetAddressOf());
    if (FAILED(hr)) throw std::runtime_error("ShadowMap: CreateTexture2D failed");

    // --- DSV: use 32-bit float depth
    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
    dsvDesc.Format = DXGI_FORMAT_D32_FLOAT;
    dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    dsvDesc.Flags = 0;
    dsvDesc.Texture2D.MipSlice = 0;

    hr = device->CreateDepthStencilView(shadowTex.Get(), &dsvDesc, shadowDSV.GetAddressOf());
    if (FAILED(hr)) throw std::runtime_error("ShadowMap: CreateDepthStencilView failed");

    // --- SRV: sample the depth as R32_FLOAT in main pass
    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = DXGI_FORMAT_R32_FLOAT;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MostDetailedMip = 0;
    srvDesc.Texture2D.MipLevels = 1;

    hr = device->CreateShaderResourceView(shadowTex.Get(), &srvDesc, shadowSRV.GetAddressOf());
    if (FAILED(hr)) throw std::runtime_error("ShadowMap: CreateShaderResourceView failed");
}


void ShadowMap::Begin() {
    // Unbind any SRVs that might alias the depth (safety)
    SafeReleaseRTVs(context);

    context->VSSetConstantBuffers(0, 1, lightVP_CB.GetAddressOf());

    context->OMSetDepthStencilState(shadowDSS.Get(), 0);  // <-- ensure depth test+write ON for shadow pass

    // No color target; depth-only
    context->OMSetRenderTargets(0, nullptr, shadowDSV.Get());

    // Clear depth to 1.0 (far)
    context->ClearDepthStencilView(shadowDSV.Get(), D3D11_CLEAR_DEPTH, 1.0f, 0);

    // Set viewport and a reasonable rasterizer
    context->RSSetState(shadowRS.Get());
    context->RSSetViewports(1, &shadowViewport);
}

void ShadowMap::End(ID3D11RenderTargetView *backbufferRTV,
                    ID3D11DepthStencilView *defaultDSV,
                    const D3D11_VIEWPORT &defaultViewport) {
    // Restore your main render targets & viewport
    context->OMSetRenderTargets(1, &backbufferRTV, defaultDSV);
    context->RSSetViewports(1, &defaultViewport);

    // shadowSampler.Reset();
    // D3D11_SAMPLER_DESC sdesc{};
    // sdesc.Filter   = D3D11_FILTER_MIN_MAG_MIP_POINT;
    // sdesc.AddressU = sdesc.AddressV = sdesc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER; // <-- BORDER
    // sdesc.BorderColor[0] = sdesc.BorderColor[1] = sdesc.BorderColor[2] = sdesc.BorderColor[3] = 1.0f;
    // sdesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    // device->CreateSamplerState(&sdesc, shadowSampler.GetAddressOf());

}

void ShadowMap::SetLightVP(const DX::XMMATRIX &lightVP) {
    lightVP_CB.data.mat = XMMatrixTranspose(lightVP);
    lightVP_CB.data.shadowTexelSize = { 1.0f / shadowSize, 1.0f / shadowSize };
    lightVP_CB.ApplyChanges();
}
