#ifndef MY_ENGINE_SHADOWMAP_H
#define MY_ENGINE_SHADOWMAP_H

#include <d3d11.h>
#include <wrl/client.h>
#include "ConstantBuffer.h"


class ShadowMap {
public:
    bool Initialize(ID3D11Device *device, ID3D11DeviceContext *context, UINT size = 2048);

    void Resize(UINT size);

    void Begin();

    void End(ID3D11RenderTargetView *backbufferRTV,
             ID3D11DepthStencilView *defaultDSV,
             const D3D11_VIEWPORT &defaultViewport);

    void SetLightVP(const DirectX::XMMATRIX &lightVP);

    ID3D11ShaderResourceView *GetSRV() const { return shadowSRV.Get(); }
    ID3D11DepthStencilView *GetDSV() const { return shadowDSV.Get(); }

    ID3D11SamplerState *GetShadowSampler() const { return shadowSampler.Get(); }

    const D3D11_VIEWPORT &GetViewport() const { return shadowViewport; }

    // Expose the CB if you bind it directly
    ConstantBuffer<CB_VS_vertexshader> &LightVPCB() { return lightVP_CB; }

    UINT GetSize() const { return shadowSize; }

private:
    void CreateResources();

    UINT shadowSize = 2048;

    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *context = nullptr;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> shadowTex;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> shadowDSV;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shadowSRV;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> shadowDSS;


    D3D11_VIEWPORT shadowViewport{};

    ConstantBuffer<CB_VS_vertexshader> lightVP_CB;

    Microsoft::WRL::ComPtr<ID3D11RasterizerState> shadowRS;

    Microsoft::WRL::ComPtr<ID3D11SamplerState> shadowSampler;
};

#endif //MY_ENGINE_SHADOWMAP_H
