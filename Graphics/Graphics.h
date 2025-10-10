#ifndef D3D11_TUTORIAL_GRAPHICS_H
#define D3D11_TUTORIAL_GRAPHICS_H

#include <d3d11.h>

#include "AdapterReader.h"
#include "Shaders.h"
#include <WICTextureLoader.h>
#include "Camera.h"
#include "GameObject.h"
#include "GeometrySystem.h"

class Graphics {
public:
    bool Initialize(HWND hwnd, int width, int height);

    void RenderFrame(RenderMode mode);

    Camera camera;
    // GameObject gameObject;
    GeometrySystem geometry;
    GameObject cube;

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
    ConstantBuffer<CB_VS_vertexshader> constantBuffer;

    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState;


    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState;

    Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState;

    int windowHeight = 0;
    int windowWidth = 0;
    // std::vector<BatchKey> archetypes_{};   // keep the keys returned by RegisterModel
    ProgramHandle program_;

    std::vector<BatchKey> cubeKeys; // all meshes of penguin

    BatchKey groundKey{};
    bool hasGround = false;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> groundSRV;

    VertexShader vertexshader_not_inst;

    ProgramHandle programNotInstanced;
};


#endif //D3D11_TUTORIAL_GRAPHICS_H
