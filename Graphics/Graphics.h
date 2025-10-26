#ifndef D3D11_TUTORIAL_GRAPHICS_H
#define D3D11_TUTORIAL_GRAPHICS_H

#include <d3d11.h>

#include "AdapterReader.h"
#include "Shaders.h"
#include <WICTextureLoader.h>
#include "Camera.h"
#include "GameObject.h"
#include "GeometrySystem.h"
#include "Light.h"

class Graphics {
public:
    bool Initialize(HWND hwnd, int width, int height);

    void RenderFrame(RenderMode mode);

    Camera camera;
    GeometrySystem geometry;
    Light light;

    GameObject cube;
    GameObject amogus;
    GameObject girlie;

private:
    bool InitializeDirectX(HWND hwnd);

    bool InitializeShaders();

    bool InitializeScene();

    Microsoft::WRL::ComPtr<ID3D11Device> device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swapchain;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTargetView;

    VertexShader vertexshader;
    PixelShader pixelshader;
    PixelShader pixelshader_nolight;
    ConstantBuffer<CB_VS_vertexshader> constantBuffer;
    ConstantBuffer<CB_PS_light> lightBuffer;

    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState;


    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState;

    Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState;

    int windowHeight = 0;
    int windowWidth = 0;

    ProgramHandle program_;

    std::vector<BatchKey> cubeKeys;
    std::vector<BatchKey> amogusKeys;
    std::vector<BatchKey> girlieKeys;
    std::vector<BatchKey> lightbulbKeys;

    BatchKey groundKey{};
    bool hasGround = false;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> groundSRV;

    VertexShader vertexshader_not_inst;
    ProgramHandle programNotInstanced;

    std::vector<BatchBucket> buckets;
    std::vector<BatchBucket> bucketsInstanced;
};


#endif //D3D11_TUTORIAL_GRAPHICS_H
