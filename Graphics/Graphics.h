#ifndef D3D11_TUTORIAL_GRAPHICS_H
#define D3D11_TUTORIAL_GRAPHICS_H

#include <d3d11.h>
#include <optional>
#include <string>
#include <WICTextureLoader.h>
#include <SpriteBatch.h>
#include <SpriteFont.h>

#include "AdapterReader.h"
#include "Shaders.h"
#include "Camera.h"
#include "GeometrySystem.h"
#include "LightManager.h"
#include "ShadowMap.h"
#include "Timer.h"
#include "ImGui/imgui.h"
#include "ImGui/imgui_impl_win32.h"
#include "ImGui/imgui_impl_dx11.h"
#include "SkyBox.h"

struct UiState {
    float lightStrength = 1.0f;
    float translationOffset[3] = {0.0f, 5.0f, 50.0f};
    float shadowBias = 0.001f;
    int shadowMode = 0;
    int tonemapMode = 7;
    float tonemapExposureEV = 0;
    float tonemapGamma = 2.2f;
};

// One model at a fixed camera, lit by the sun only, for benchmarks against other engines; or, with gridCount, a
// square grid of copies of the model, drawn unlit and without shadows (the DX12 bench's cube grid).
struct BenchScene {
    std::string modelPath;
    int gridCount = 0;
    bool instanced = true;
    DX::XMFLOAT3 eye{};    // model file's coordinates
    DX::XMFLOAT3 target{}; // model file's coordinates
    float fovDegrees = 45.0f; // vertical
    std::optional<DX::XMFLOAT4> sun; // direction toward sun (model file's coordinates), strength
};

enum class PostFXMode {
    None = 0,
    PixelArt,
    XDoG
    // later: others...
};

class Graphics {
public:
    bool Initialize(HWND hwnd, int width, int height, const std::optional<BenchScene> &bench = std::nullopt);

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
    GameObject argenti;
    GameObject miside;
    GameObject maomao;
    GameObject christmasSphere;
    GameObject digitalCamera;
    GameObject ground;

private:
    bool InitializeDirectX(HWND hwnd);
    bool InitializeShaders();
    bool InitializeScene();
    bool InitializeBenchScene();
    bool InitializeBenchGrid();

    void RenderBenchFrame(RenderMode mode);
    void RenderFPS();
    void RenderMain(RenderMode mode);
    void RenderShadow();
    void RenderSkybox();
    void ToneMapToTarget(ID3D11RenderTargetView *targetRTV, const D3D11_VIEWPORT &vp);

    void CreatePixelArtResources();
    void CreateDOGResources();

    void RenderXDoGPostFX();


    Microsoft::WRL::ComPtr<ID3D11Device> device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swapchain;
    UINT presentFlags = 0;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTargetView;

    VertexShader vertexshader_inst;
    VertexShader vertexshader_not_inst;
    VertexShader vs_shadow_not_inst;
    VertexShader vs_shadow_inst;
    VertexShader vs_tonemap;

    PixelShader pixelshader_light;
    PixelShader pixelshader_nolight;
    PixelShader pixelshader_emissive;
    PixelShader pixelshader_tonemap;
    PixelShader ps_pbr;
    PixelShader ps_pbr_alpha;
    PixelShader ps_shadow_alpha;
    VertexShader vs_shadow_alpha_not_inst;

    Program program_inst;
    Program program_not_inst;
    Program program_emissive;
    Program program_shadow;
    Program program_shadow_inst;
    Program program_tonemap;
    Program program_pbr_not_inst;
    Program program_pbr_inst;
    Program program_pbr_alpha_not_inst;
    Program program_pbr_alpha_inst;
    Program program_shadow_alpha;
    Program program_pixelart;
    PixelShader ps_pixelart;

    ConstantBuffer<CB_VS_vertexshader> constantBuffer;
    ConstantBuffer<CB_PS_Shadow> shadowSettingsBuffer;

    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> depthStencilView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> depthStencilBuffer;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilState;

    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depthStencilStateNoWrite;
    Microsoft::WRL::ComPtr<ID3D11BlendState> alphaBlendState;

    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerStateCullNone;

    Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerState;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> shadowCmpSmp;

    int windowHeight = 0;
    int windowWidth = 0;

    std::optional<BenchScene> benchScene;
    GameObject benchModel;
    std::vector<BatchKey> benchModelKeys;
    DX::XMFLOAT4X4 benchGridBase{};
    int benchGridSide = 0;

    std::vector<BatchKey> cubeKeys;
    std::vector<BatchKey> amogusKeys;
    std::vector<BatchKey> girlieKeys;
    std::vector<BatchKey> sphereKeysBlue;
    std::vector<BatchKey> sphereKeysRed;
    std::vector<BatchKey> sphereKeysGreen;
    std::vector<BatchKey> spotLightKeys;

    std::vector<BatchKey> argentiKeys;
    std::vector<BatchKey> misideKeys;
    std::vector<BatchKey> maomaoKeys;
    std::vector<BatchKey> christmasSphereKeys;
    std::vector<BatchKey> digitalCameraKeys;
    std::vector<BatchKey> groundKeys{};

    GameObject square_red;
    std::vector<BatchKey> square_red_key;

    GameObject square_blue;
    std::vector<BatchKey> square_blue_key;

    GameObject square_green;
    std::vector<BatchKey> square_green_key;


    // Text
    std::unique_ptr<DX::SpriteBatch> spriteBatch;
    std::unique_ptr<DX::SpriteFont> spriteFont;

    Timer fpsTimer;
    UiState ui;

    ShadowMap shadowMap;
    D3D11_VIEWPORT mainViewPort{};

    SkyBox skybox;
    VertexShader skyVS;
    PixelShader skyPS;
    Program program_sky;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> hdrSRV;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> hdrRTV;
    ConstantBuffer<CB_PS_TonemapData> tonemapCB;


    // Pixel Art
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> pixelArtRTV;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> pixelArtSRV;


    D3D11_VIEWPORT pixelArtViewport{};

    Microsoft::WRL::ComPtr<ID3D11SamplerState> samplerPoint;

    bool enablePixelArt = false;
    int pixelArtScalePow = 2;

    ConstantBuffer<CB_PS_PixelArtSettings> pixelArtCB;

    // input LDR for xdog
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> xdogInputRTV;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> xdogInputSRV;

    // structure tensor
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> tensorRTV;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> tensorSRV;

    // ETF (edge tangent flow) texture
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> etfSRV;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> etfRTV;

    // Generic ping-pong
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> pingRTV, pongRTV;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> pingSRV, pongSRV;

    ConstantBuffer<CB_PS_DOG> dogCB;

    PixelShader ps_gradTensor;
    Program program_gradTensor;

    PixelShader ps_blurTensorX;
    PixelShader ps_blurTensorY;
    Program program_blurTensorX;
    Program program_blurTensorY;

    PixelShader ps_visualizeTensor;
    Program program_visualizeTensor;

    Program program_etf;
    Program program_visualizeETF;
    PixelShader ps_visualizeETF;
    PixelShader ps_etf;

    PixelShader ps_normalEDoG;
    PixelShader ps_tangentLIC;
    Program program_normalEDoG;
    Program program_tangentLIC;

    PixelShader ps_finalXDoG;
    Program program_finalXDoG;

    Program program_extDoG_Combine;
    PixelShader ps_extDoG_Combine;

    PostFXMode postFxMode = PostFXMode::None;

    ConstantBuffer<DOGParamsCPU> dogCBF;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> paperRSV;

};


#endif //D3D11_TUTORIAL_GRAPHICS_H
