#ifndef D3D11_TUTORIAL_GRAPHICS_H
#define D3D11_TUTORIAL_GRAPHICS_H

#include <d3d11.h>

#include "AdapterReader.h"
#include "Shaders.h"
#include <WICTextureLoader.h>
#include "Camera.h"
#include "GeometrySystem.h"
#include "LightManager.h"

class Graphics {
public:
    bool Initialize(HWND hwnd, int width, int height);

    void RenderFrame(RenderMode mode);

    Camera camera;
    GeometrySystem geometry;

    LightManager lights;
    size_t pointLightRed;
    size_t pointLightBlue;
    size_t spotLight;
    size_t spotLightGreen;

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

    VertexShader vertexshader_inst;
    VertexShader vertexshader_not_inst;

    PixelShader pixelshader_light;
    PixelShader pixelshader_nolight;
    PixelShader pixelshader_emissive;

    ProgramHandle program_inst;
    ProgramHandle program_not_inst;
    ProgramHandle program_emissive;

    ConstantBuffer<CB_VS_vertexshader> constantBuffer;
    ConstantBuffer<CB_PS_CameraPosition> cameraPositionBuffer;

    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState;


    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState;

    int windowHeight = 0;
    int windowWidth = 0;

    std::vector<BatchKey> cubeKeys;
    std::vector<BatchKey> amogusKeys;
    std::vector<BatchKey> girlieKeys;
    std::vector<BatchKey> sphereKeysBlue;
    std::vector<BatchKey> sphereKeysRed;
    std::vector<BatchKey> sphereKeysGreen;
    std::vector<BatchKey> spotLightKeys;

    BatchKey groundKey{};
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> groundSRV;


};


#endif //D3D11_TUTORIAL_GRAPHICS_H
