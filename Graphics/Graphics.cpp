#include "Graphics.h"
#include <algorithm>
#include <dxgi1_5.h>
#include <filesystem>

static constexpr float kBenchGridObjectSize = 2.0f;
static constexpr float kBenchGridSpacing = 3.0f;
static constexpr float kBenchGridHeight = -4.0f;

static bool TearingSupported() {
    Microsoft::WRL::ComPtr<IDXGIFactory5> factory;
    BOOL allowed = FALSE;
    return SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) &&
           SUCCEEDED(factory->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowed, sizeof(allowed))) &&
           allowed;
}


bool Graphics::Initialize(HWND hwnd, int width, int height, const std::optional<BenchScene> &bench) {
    windowWidth = width;
    windowHeight = height;
    benchScene = bench;
    fpsTimer.Start();

    if (!InitializeDirectX(hwnd))
        return false;

    if (!InitializeShaders())
        return false;

    if (!InitializeScene())
        return false;

    // Setup ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(device.Get(), deviceContext.Get());
    ImGui::StyleColorsDark();

    return true;
}

void Graphics::RenderFPS() {
    static int fpsCounter = 0;
    static std::string fpsString = "FPS: 0";
    fpsCounter++;
    if (fpsTimer.GetMilisecondsElapsed() > 1000.0) {
        fpsString = "FPS: " + std::to_string(fpsCounter);
        fpsCounter = 0;
        fpsTimer.Restart();
    }
    spriteBatch->Begin();
    spriteFont->DrawString(spriteBatch.get(), StringConverter::StringToWide(fpsString).c_str(),
                           DX::XMFLOAT2(0.0f, 0.0f), DX::Colors::White, 0.0f,
                           DX::XMFLOAT2(0.0f, 0.0f), DX::XMFLOAT2(1.0f, 1.0f));
    spriteBatch->End();
}

void Graphics::RenderSkybox() {
    {
        program_sky.Bind(deviceContext.Get());
        deviceContext->OMSetDepthStencilState(depthStencilStateNoWrite.Get(), 0);
        deviceContext->RSSetState(rasterizerStateCullNone.Get());

        auto view = camera.GetViewMatrix();
        view.r[3] = DirectX::XMVectorSet(0.f, 0.f, 0.f, 1.f);
        auto proj = camera.GetProjectionMatrix();
        auto viewProj = view * proj;

        constantBuffer.data.mat = DirectX::XMMatrixTranspose(viewProj);
        constantBuffer.ApplyChanges();
        deviceContext->VSSetConstantBuffers(0, 1, constantBuffer.GetAddressOf());

        deviceContext->PSSetShaderResources(0, 1, skybox.cubeSRV.GetAddressOf());

        ID3D11SamplerState *s0 = samplerState.Get();
        deviceContext->PSSetSamplers(0, 1, &s0);

        UINT stride = sizeof(SkyVertex);
        UINT offset = 0;
        deviceContext->IASetVertexBuffers(0, 1, skybox.vb.GetAddressOf(), &stride, &offset);
        deviceContext->IASetIndexBuffer(skybox.ib.Get(), DXGI_FORMAT_R32_UINT, 0);
        deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        deviceContext->DrawIndexed(36, 0, 0);
    }
}


void Graphics::RenderMain(RenderMode mode) {
    auto &lightCB = shadowMap.LightVPCB().data.mat;

    shadowSettingsBuffer.data.lightViewProj = lightCB;
    shadowSettingsBuffer.data.shadowTexelSize = {1.0f / shadowMap.GetSize(), 1.0f / shadowMap.GetSize()};
    shadowSettingsBuffer.ApplyChanges();
    deviceContext->PSSetConstantBuffers(2, 1, shadowSettingsBuffer.GetAddressOf());

    lights.uploadAndBind(deviceContext.Get());
    auto &FrameCB = lights.GetBuffer();
    FrameCB.data.cameraPosition = camera.GetPositionFloat3();

    FrameCB.ApplyChanges();

    deviceContext->PSSetConstantBuffers(0, 1, FrameCB.GetAddressOf());

    deviceContext->RSSetState(rasterizerState.Get());

    ID3D11ShaderResourceView *srv = shadowMap.GetSRV();
    deviceContext->PSSetShaderResources(1, 1, &srv);

    ID3D11SamplerState *samplers[3] = {samplerState.Get(), shadowMap.GetShadowSampler(), shadowCmpSmp.Get()};
    deviceContext->PSSetSamplers(0, 3, samplers);

    const auto VP = camera.GetViewMatrix() * camera.GetProjectionMatrix();
    constantBuffer.data.mat = XMMatrixTranspose(VP); // remove Transpose if row_major in HLSL
    constantBuffer.ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, constantBuffer.GetAddressOf());

    // Opaque
    deviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);
    deviceContext->OMSetBlendState(nullptr, NULL, 0xFFFFFFFF);

    geometry.Render(RenderMode::NonInstanced, program_not_inst, ShadingModel::Blinn);
    geometry.Render(RenderMode::Instanced, program_inst, ShadingModel::Blinn);

    // Cut-out (glTF MASK) materials get the alpha-tested shader; double-sided ones are drawn without culling
    for (bool twoSided: {false, true}) {
        deviceContext->RSSetState(twoSided ? rasterizerStateCullNone.Get() : rasterizerState.Get());
        const MaterialPred solid = [twoSided](const Material &m) {
            return m.gltf.alphaCutoff == 0.0f && m.gltf.doubleSided == twoSided;
        };
        const MaterialPred cutOut = [twoSided](const Material &m) {
            return m.gltf.alphaCutoff > 0.0f && m.gltf.doubleSided == twoSided;
        };
        geometry.Render(RenderMode::NonInstanced, program_pbr_not_inst, ShadingModel::PBR, solid);
        geometry.Render(RenderMode::Instanced, program_pbr_inst, ShadingModel::PBR, solid);
        geometry.Render(RenderMode::NonInstanced, program_pbr_alpha_not_inst, ShadingModel::PBR, cutOut);
        geometry.Render(RenderMode::Instanced, program_pbr_alpha_inst, ShadingModel::PBR, cutOut);
    }
    deviceContext->RSSetState(rasterizerState.Get());

    // Emissive
    geometry.Render(RenderMode::NonInstanced, program_emissive, ShadingModel::EmissiveOnly);

    // Transparent
    deviceContext->OMSetDepthStencilState(depthStencilStateNoWrite.Get(), 0);
    deviceContext->OMSetBlendState(alphaBlendState.Get(), NULL, 0xFFFFFFFF);

    deviceContext->RSSetState(rasterizerStateCullNone.Get());

    geometry.RenderTransparent(camera.GetPositionFloat3(), program_not_inst);

    geometry.clearDynamic();
}


void Graphics::RenderShadow() {
    DirectionalLight &dirLight = lights.directional;
    dirLight.CalcViewProj();

    const auto LightVP = dirLight.GetViewProjectionMatrix();

    shadowMap.SetLightVP(LightVP);
    shadowMap.Begin();

    geometry.Render(RenderMode::NonInstanced, program_shadow, ShadingModel::Blinn);
    geometry.Render(RenderMode::Instanced, program_shadow_inst, ShadingModel::Blinn);

    geometry.Render(RenderMode::NonInstanced, program_shadow, ShadingModel::EmissiveOnly);

    geometry.Render(RenderMode::NonInstanced, program_shadow, ShadingModel::PBR,
                    [](const Material &m) { return m.gltf.alphaCutoff == 0.0f; });
    deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
    geometry.Render(RenderMode::NonInstanced, program_shadow_alpha, ShadingModel::PBR,
                    [](const Material &m) { return m.gltf.alphaCutoff > 0.0f; });
    geometry.Render(RenderMode::Instanced, program_shadow_inst, ShadingModel::PBR);

    shadowMap.End(hdrRTV.Get(), depthStencilView.Get(), mainViewPort);
}

void Graphics::ToneMapToTarget(ID3D11RenderTargetView *targetRTV, const D3D11_VIEWPORT &vp) {
    deviceContext->OMSetRenderTargets(1, &targetRTV, nullptr);
    deviceContext->RSSetViewports(1, &vp);

    program_tonemap.Bind(deviceContext.Get());

    deviceContext->PSSetShaderResources(0, 1, hdrSRV.GetAddressOf());

    deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());

    deviceContext->PSSetConstantBuffers(0, 1, tonemapCB.GetAddressOf());

    deviceContext->IASetInputLayout(nullptr);
    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    deviceContext->Draw(3, 0);

    ID3D11ShaderResourceView *nullSRV[1] = {nullptr};
    deviceContext->PSSetShaderResources(0, 1, nullSRV);
}


void Graphics::RenderFrame(RenderMode mode) {
    if (benchScene) {
        RenderBenchFrame(mode);
        return;
    }

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ImGui::Begin("Test");
    ImGui::Text("Simple Configurations.");

    ImGui::DragFloat3("Translation X/Y/Z", ui.translationOffset, 0.1f, -50.f, 50.f);
    ImGui::DragFloat("Spotlight Strength", &ui.lightStrength, 0.1f, 0.0f, 10.0f);

    static const char *shadowItems[] = {
        "0: No PCF, No Comparison Sampler",
        "1: Comparison Sampler",
        "2: PCF",
        "3: PCF, Comparison Sampler"
    };

    ImGui::Combo("Shadow Mode", &ui.shadowMode, shadowItems, IM_ARRAYSIZE(shadowItems));
    ImGui::DragFloat("Shadow Bias", &ui.shadowBias, 0.001f, 0.00001f, 1.0f);


    static const char *tonemapItems[] = {
        "0: No Gamma Correction",
        "1: sRGB only",
        "2: ACES fitted",
        "3: Uncharted2",
        "4: Filmic",
        "5: Reinhard",
        "6: Reinhard Luma",
        "7: RomBinDaHouse"
    };

    ImGui::Combo("Tonemap Mode", &ui.tonemapMode,
                 tonemapItems, IM_ARRAYSIZE(tonemapItems));

    ImGui::SliderFloat("Exposure (EV)", &ui.tonemapExposureEV, -10.0f, 10.0f);

    ImGui::SliderFloat("Gamma", &ui.tonemapGamma, 1.0f, 3.0f);

    static int PaletteLevels = 5;
    static float DitherStrength = 0.5f;
    static float SharpenStrength = 0.3f;
    static DX::XMFLOAT3 BaseColor = {0.0f, 0.8f, 1.0f};

    static int postFxModeUI = 0;
    const char *postFxItems[] = {
        "0: None",
        "1: Pixel Art",
        "2: XDoG"
    };
    ImGui::Combo("Post FX", &postFxModeUI, postFxItems, IM_ARRAYSIZE(postFxItems));
    postFxMode = static_cast<PostFXMode>(postFxModeUI);

    // ImGui::Checkbox("Pixel Art Mode", &enablePixelArt);
    ImGui::SeparatorText("Pixel Art Parameters");
    ImGui::SliderInt("Palette Levels", &PaletteLevels, 2, 32);
    ImGui::SliderFloat("Dither Strength", &DitherStrength, 0.0f, 1.0f);
    ImGui::SliderFloat("Sharpen Strength", &SharpenStrength, 0.0f, 1.0f);
    // ImGui::ColorEdit3("Palette Base Color", &BaseColor.x);
    static float mx = 10.0f;
    static float my = 10.0f;
    ImGui::SeparatorText("Magnify/minify when ortho");
    ImGui::DragFloat("MX", &mx, 0.01f, 1.0f, 40.0f);
    ImGui::DragFloat("MY", &my, 0.01f, 1.0f, 40.0f);

    static int scalePowUI = pixelArtScalePow;
    if (ImGui::SliderInt("Pixel Scale (2^n)", &scalePowUI, 0, 4)) {
        pixelArtScalePow = scalePowUI;
        CreatePixelArtResources();
    }
    static bool enableXDoG = false;

    // tensor blur
    static float SigmaC = 1.5f;
    static int RadiusC = 5;

    // normal DoG
    static float SigmaE = 1.0f;
    static float K = 1.6f;
    static float Tau = 10.0f;
    static int RadiusE = 4;

    // tangent LIC
    static float SigmaM = 2.0f;
    static int RadiusM = 6;

    // XDoG nonlinearity
    static float Phi = 10.0f; // steepness
    static float Epsilon = 0.6f; // threshold around 0

    static float SigmaA = 0.1f;

    static float MidTone = 0.4f;
    static float PaperBlend = 0.5f;


    // ImGui::Checkbox("XDoG Edge Stylization", &enableXDoG);

    ImGui::SeparatorText("Tensor / ETF");
    ImGui::DragFloat("SigmaC (tensor blur)", &SigmaC, 0.1f, 0.1f, 40.0f);
    ImGui::SliderInt("RadiusC", &RadiusC, 1, 15);

    ImGui::SeparatorText("Normal DoG");
    ImGui::DragFloat("SigmaE", &SigmaE, 0.1f, 0.1f, 40.0f);
    ImGui::DragFloat("k (wide sigma mul)", &K, 0.1f, 1.1f, 15.0f);
    ImGui::DragFloat("tau (DoG mix)", &Tau, 1.0f, 0.0f, 70.0f);
    ImGui::SliderInt("RadiusE", &RadiusE, 1, 30);

    ImGui::SeparatorText("Tangent LIC");
    ImGui::DragFloat("SigmaM", &SigmaM, 0.1f, 0.1f, 40.0f);
    ImGui::SliderInt("RadiusM", &RadiusM, 1, 30);

    ImGui::SeparatorText("XDoG Nonlinearity");
    ImGui::DragFloat("Phi", &Phi, 0.5f, 1.0f, 70.0f);
    ImGui::DragFloat("Epsilon", &Epsilon, 0.01f, -1.0f, 1.0f);

    // ImGui::SeparatorText("Color Blending");
    // ImGui::DragFloat("MidTone", &MidTone, 0.01f, 0.0f, 1.0f);
    // ImGui::DragFloat("PaperBlend", &PaperBlend, 0.01f, 0.0f, 1.0f);

    ImGui::End();

    girlie.SetPosition(ui.translationOffset[0], ui.translationOffset[1], ui.translationOffset[2]);
    lights.spots[spotLight].strength = ui.lightStrength;
    shadowSettingsBuffer.data.DepthBias = ui.shadowBias;
    shadowSettingsBuffer.data.ShadowMode = ui.shadowMode;


    geometry.submitGridDynamic(RenderMode::NonInstanced, girlie, girlieKeys, 1, 1, 0.0f, 0.0f);
    geometry.submitGridDynamic(RenderMode::NonInstanced, lights.spots[spotLight], spotLightKeys, 1, 1, 0.0f, 0.0f);

    pixelArtCB.data.PaletteLevels = static_cast<float>(PaletteLevels);
    pixelArtCB.data.DitherStrength = DitherStrength;
    pixelArtCB.data.SharpenStrength = SharpenStrength;
    pixelArtCB.data.BaseColor = BaseColor;
    pixelArtCB.ApplyChanges();

    dogCB.data.SigmaC = SigmaC;
    dogCB.data.KernelRadiusC = RadiusC;
    dogCB.data.SigmaE = SigmaE;
    dogCB.data.SigmaM = SigmaM;
    dogCB.data.SigmaA = SigmaA;
    dogCB.data.K = K;
    dogCB.data.Tau = Tau;
    dogCB.data.Phi = Phi;
    dogCB.data.Epsilon = Epsilon;
    dogCB.data.RadiusE = RadiusE;
    dogCB.data.RadiusM = RadiusM;
    dogCB.ApplyChanges();

    dogCBF.data.SigmaC = SigmaC;
    dogCBF.data.KernelRadiusC = RadiusC;
    dogCBF.data.SigmaE = SigmaE;
    dogCBF.data.SigmaM = SigmaM;
    dogCBF.data.SigmaA = SigmaA;
    dogCBF.data.K = K;
    dogCBF.data.Tau = Tau;
    dogCBF.data.RadiusE = RadiusE;
    dogCBF.data.RadiusM = RadiusM;
    dogCBF.data.PaletteLevels = static_cast<float>(PaletteLevels);
    dogCBF.data.DitherStrength = DitherStrength;
    // dogCBF.data.EdgeColor       = BaseColor;
    dogCBF.data.Phi = Phi;
    dogCBF.data.Epsilon = Epsilon;
    dogCBF.data.MidTone = MidTone;
    dogCBF.data.PaperBlend = PaperBlend;
    dogCBF.ApplyChanges();

    float bgcolor[] = {0.0f, 0.0f, 0.0f, 1.0f};
    deviceContext->ClearRenderTargetView(hdrRTV.Get(), bgcolor);
    deviceContext->ClearDepthStencilView(depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    deviceContext->OMSetRenderTargets(1, hdrRTV.GetAddressOf(), depthStencilView.Get());

    RenderShadow();

    RenderSkybox();
    RenderMain(mode);

    float exposureLinear = std::pow(2.0f, ui.tonemapExposureEV);

    tonemapCB.data.TonemapMode = ui.tonemapMode;
    tonemapCB.data.Exposure = exposureLinear;
    tonemapCB.data.Gamma = ui.tonemapGamma;
    tonemapCB.ApplyChanges();

    deviceContext->ClearRenderTargetView(renderTargetView.Get(), bgcolor);

    switch (postFxMode) {
        case PostFXMode::None:
            ToneMapToTarget(renderTargetView.Get(), mainViewPort);
            break;

        case PostFXMode::XDoG:
            RenderXDoGPostFX();
            break;

        case PostFXMode::PixelArt:
            // camera.SetOrthographic(mx, my * (windowHeight / (float)windowWidth), 0.1f, 1000.0f);
            // pixel art path (TonemapToTarget -> pixelArtRTV -> pixelArtSRV -> screen)
            deviceContext->ClearRenderTargetView(pixelArtRTV.Get(), bgcolor);
            ToneMapToTarget(pixelArtRTV.Get(), pixelArtViewport);
            deviceContext->ClearRenderTargetView(renderTargetView.Get(), bgcolor);
            deviceContext->OMSetRenderTargets(1, renderTargetView.GetAddressOf(), nullptr);
            deviceContext->RSSetViewports(1, &mainViewPort);

            program_pixelart.Bind(deviceContext.Get());
            deviceContext->PSSetConstantBuffers(0, 1, pixelArtCB.GetAddressOf());
            deviceContext->PSSetShaderResources(0, 1, pixelArtSRV.GetAddressOf());
            deviceContext->PSSetSamplers(0, 1, samplerPoint.GetAddressOf());
            deviceContext->IASetInputLayout(nullptr);
            deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            deviceContext->Draw(3, 0);
            {
                ID3D11ShaderResourceView *nullSRV[1] = {nullptr};
                deviceContext->PSSetShaderResources(0, 1, nullSRV);
            }
            break;
    }


    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    RenderFPS();

    swapchain->Present(0, presentFlags);
}

// The frame without the UI and the sandbox's moving objects: shadow, scene, tonemap (ACES, EV 0), present.
void Graphics::RenderBenchFrame(RenderMode mode) {
    shadowSettingsBuffer.data.DepthBias = ui.shadowBias;
    shadowSettingsBuffer.data.ShadowMode = 3; // PCF with the comparison sampler

    tonemapCB.data.TonemapMode = 2; // ACES fitted
    tonemapCB.data.Exposure = 1.0f;
    tonemapCB.data.Gamma = ui.tonemapGamma;
    tonemapCB.ApplyChanges();

    float bgcolor[] = {0.0f, 0.0f, 0.0f, 1.0f};
    deviceContext->ClearRenderTargetView(hdrRTV.Get(), bgcolor);
    deviceContext->ClearDepthStencilView(depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    deviceContext->OMSetRenderTargets(1, hdrRTV.GetAddressOf(), depthStencilView.Get());

    if (benchScene->gridCount > 0)
        geometry.submitGridDynamic(mode, DX::XMLoadFloat4x4(&benchGridBase), benchModelKeys, benchGridSide,
                                   benchGridSide, kBenchGridSpacing, kBenchGridSpacing);
    else
        RenderShadow();
    RenderMain(mode);

    deviceContext->ClearRenderTargetView(renderTargetView.Get(), bgcolor);
    ToneMapToTarget(renderTargetView.Get(), mainViewPort);

    swapchain->Present(0, presentFlags);
}


void Graphics::RenderXDoGPostFX() {
    ToneMapToTarget(xdogInputRTV.Get(), mainViewPort);

    dogCB.data.TexelSize = DirectX::XMFLOAT2(
        1.0f / static_cast<float>(windowWidth),
        1.0f / static_cast<float>(windowHeight)
    );
    dogCB.ApplyChanges();

    deviceContext->RSSetViewports(1, &mainViewPort);
    deviceContext->IASetInputLayout(nullptr);
    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    // Sobel -> tensorRTV
    {
        deviceContext->OMSetRenderTargets(1, tensorRTV.GetAddressOf(), nullptr);

        program_gradTensor.Bind(deviceContext.Get());
        deviceContext->PSSetShaderResources(0, 1, xdogInputSRV.GetAddressOf());
        deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
        deviceContext->PSSetConstantBuffers(1, 1, dogCB.GetAddressOf());

        deviceContext->Draw(3, 0);

        ID3D11ShaderResourceView *nullSRV[1] = {nullptr};
        deviceContext->PSSetShaderResources(0, 1, nullSRV);
    }

    // Blur X: tensorRTV -> pingRTV
    {
        deviceContext->OMSetRenderTargets(1, pingRTV.GetAddressOf(), nullptr);

        program_blurTensorX.Bind(deviceContext.Get());

        deviceContext->PSSetShaderResources(0, 1, tensorSRV.GetAddressOf());
        deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());

        deviceContext->PSSetConstantBuffers(1, 1, dogCB.GetAddressOf());

        deviceContext->Draw(3, 0);

        ID3D11ShaderResourceView *nullSRV[1] = {nullptr};
        deviceContext->PSSetShaderResources(0, 1, nullSRV);
    }

    // Blur Y: pingSRV -> tensorRTV
    {
        deviceContext->OMSetRenderTargets(1, tensorRTV.GetAddressOf(), nullptr);

        program_blurTensorY.Bind(deviceContext.Get());

        deviceContext->PSSetShaderResources(0, 1, pingSRV.GetAddressOf());
        deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());

        deviceContext->PSSetConstantBuffers(1, 1, dogCB.GetAddressOf());

        deviceContext->Draw(3, 0);
        ID3D11ShaderResourceView *nullSRV[1] = {nullptr};
        deviceContext->PSSetShaderResources(0, 1, nullSRV);
    }

    // ETF: tensorSRV -> etfRTV
    {
        deviceContext->OMSetRenderTargets(1, etfRTV.GetAddressOf(), nullptr);
        program_etf.Bind(deviceContext.Get());

        deviceContext->PSSetShaderResources(0, 1, tensorSRV.GetAddressOf());
        deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
        deviceContext->PSSetConstantBuffers(1, 1, dogCB.GetAddressOf());

        deviceContext->Draw(3, 0);

        ID3D11ShaderResourceView *nullSRV[1] = {nullptr};
        deviceContext->PSSetShaderResources(0, 1, nullSRV);
    }


    // Normal EDoG: xdogInput + etf -> pingRTV
    {
        deviceContext->OMSetRenderTargets(1, pingRTV.GetAddressOf(), nullptr);

        program_normalEDoG.Bind(deviceContext.Get());

        ID3D11ShaderResourceView *srvs[2] = {
            xdogInputSRV.Get(), // t0
            etfSRV.Get() // t1
        };
        deviceContext->PSSetShaderResources(0, 2, srvs);
        deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
        deviceContext->PSSetConstantBuffers(1, 1, dogCB.GetAddressOf());

        deviceContext->Draw(3, 0);

        ID3D11ShaderResourceView *nullSRVs[2] = {nullptr, nullptr};
        deviceContext->PSSetShaderResources(0, 2, nullSRVs);
    }


    {
        deviceContext->OMSetRenderTargets(1, pongRTV.GetAddressOf(), nullptr);

        program_normalEDoG.Bind(deviceContext.Get());

        ID3D11ShaderResourceView *srvs[2] = {
            xdogInputSRV.Get(), // t0
            etfSRV.Get() // t1
        };
        deviceContext->PSSetShaderResources(0, 2, srvs);

        // wider sigma / radius
        float sigmaEBase = dogCB.data.SigmaE;
        dogCB.data.SigmaE = sigmaEBase * dogCB.data.K; // k * σ_e
        // dogCB.data.RadiusE = /* radius for k*σ_e */;
        dogCB.ApplyChanges();
        deviceContext->PSSetConstantBuffers(1, 1, dogCB.GetAddressOf());

        deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
        deviceContext->Draw(3, 0);

        ID3D11ShaderResourceView *nullSRVs[2] = {nullptr, nullptr};
        deviceContext->PSSetShaderResources(0, 2, nullSRVs);
    }


    {
        deviceContext->OMSetRenderTargets(1, tensorRTV.GetAddressOf(), nullptr);

        program_extDoG_Combine.Bind(deviceContext.Get());

        ID3D11ShaderResourceView *srvs[2] = {
            pingSRV.Get(), // t0: small blur
            pongSRV.Get() // t1: large blur
        };
        deviceContext->PSSetShaderResources(0, 2, srvs);
        deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
        deviceContext->PSSetConstantBuffers(1, 1, dogCB.GetAddressOf());

        deviceContext->Draw(3, 0);

        ID3D11ShaderResourceView *nullSRVs[2] = {nullptr, nullptr};
        deviceContext->PSSetShaderResources(0, 2, nullSRVs);
    }

    // Tangent LIC: pingSRV + etf -> pongRTV
    {
        deviceContext->OMSetRenderTargets(1, pongRTV.GetAddressOf(), nullptr);

        program_tangentLIC.Bind(deviceContext.Get());

        ID3D11ShaderResourceView *srvs[2] = {
            tensorSRV.Get(), // DoG result
            etfSRV.Get() // ETF
        };
        deviceContext->PSSetShaderResources(0, 2, srvs);
        deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
        deviceContext->PSSetConstantBuffers(1, 1, dogCB.GetAddressOf());

        deviceContext->Draw(3, 0);

        ID3D11ShaderResourceView *nullSRVs[2] = {nullptr, nullptr};
        deviceContext->PSSetShaderResources(0, 2, nullSRVs);
    }

    {
        deviceContext->OMSetRenderTargets(1, pingRTV.GetAddressOf(), nullptr);

        program_tangentLIC.Bind(deviceContext.Get());

        ID3D11ShaderResourceView *srvs[2] = {
            pongSRV.Get(), // LIC #1 result
            etfSRV.Get()
        };
        deviceContext->PSSetShaderResources(0, 2, srvs);
        deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
        deviceContext->PSSetConstantBuffers(1, 1, dogCB.GetAddressOf());

        deviceContext->Draw(3, 0);

        ID3D11ShaderResourceView *nullSRVs[2] = {nullptr, nullptr};
        deviceContext->PSSetShaderResources(0, 2, nullSRVs);
    }

    // Final Result
    {
        deviceContext->OMSetRenderTargets(1, renderTargetView.GetAddressOf(), nullptr);

        program_finalXDoG.Bind(deviceContext.Get());

        ID3D11ShaderResourceView *srvs[3] = {
            xdogInputSRV.Get(), // t0 base color
            pingSRV.Get(), // t1 edge mask
            paperRSV.Get()
        };
        deviceContext->PSSetShaderResources(0, 3, srvs);
        deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
        deviceContext->PSSetConstantBuffers(1, 1, dogCBF.GetAddressOf());

        deviceContext->Draw(3, 0);

        ID3D11ShaderResourceView *nullSRVs[3] = {
            nullptr, nullptr, nullptr
        };
        deviceContext->PSSetShaderResources(0, 3, nullSRVs);
    }
}


void Graphics::CreatePixelArtResources() {
    UINT scale = 1u << pixelArtScalePow;
    UINT w = std::max(1u, windowWidth / scale);
    UINT h = std::max(1u, windowHeight / scale);


    D3D11_TEXTURE2D_DESC td{};
    td.Width = w;
    td.Height = h;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.SampleDesc.Quality = 0;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    td.CPUAccessFlags = 0;
    td.MiscFlags = 0;

    Microsoft::WRL::ComPtr<ID3D11Texture2D> pixelArtTex;

    pixelArtTex.Reset();
    pixelArtRTV.Reset();
    pixelArtSRV.Reset();

    HRESULT hr = device->CreateTexture2D(&td, nullptr, pixelArtTex.GetAddressOf());
    COM_ERROR_IF_FAILED(hr, "Failed to create pixel-art texture.");

    hr = device->CreateRenderTargetView(pixelArtTex.Get(), nullptr, pixelArtRTV.GetAddressOf());
    COM_ERROR_IF_FAILED(hr, "Failed to create pixel-art RTV.");

    hr = device->CreateShaderResourceView(pixelArtTex.Get(), nullptr, pixelArtSRV.GetAddressOf());
    COM_ERROR_IF_FAILED(hr, "Failed to create pixel-art SRV.");

    // ViewPort
    pixelArtViewport.TopLeftX = 0.0f;
    pixelArtViewport.TopLeftY = 0.0f;
    pixelArtViewport.Width = static_cast<float>(w);
    pixelArtViewport.Height = static_cast<float>(h);
    pixelArtViewport.MinDepth = 0.0f;
    pixelArtViewport.MaxDepth = 1.0f;

    pixelArtCB.data.LowResTexelSize = DX::XMFLOAT2(1.0f / w, 1.0f / h);
    pixelArtCB.ApplyChanges();
}

void Graphics::CreateDOGResources() {
    D3D11_TEXTURE2D_DESC td{};
    td.Width = windowWidth;
    td.Height = windowHeight;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
    td.SampleDesc.Count = 1;
    td.SampleDesc.Quality = 0;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    td.CPUAccessFlags = 0;
    td.MiscFlags = 0;

    HRESULT hr;

    // XDoG Input (TONEMAPPED IMAGE)
    {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> xdogTex;

        xdogTex.Reset();
        xdogInputSRV.Reset();
        xdogInputRTV.Reset();

        hr = device->CreateTexture2D(&td, nullptr, xdogTex.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create XDoG input texture.");

        hr = device->CreateRenderTargetView(xdogTex.Get(), nullptr, xdogInputRTV.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create XDoG input RTV.");

        hr = device->CreateShaderResourceView(xdogTex.Get(), nullptr, xdogInputSRV.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create XDoG input SRV.");
    }


    // STRUCTURE TENSOR TEXTURE
    {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> tensorTex;

        tensorTex.Reset();
        tensorSRV.Reset();
        tensorRTV.Reset();

        hr = device->CreateTexture2D(&td, nullptr, tensorTex.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create tensor texture.");

        hr = device->CreateRenderTargetView(tensorTex.Get(), nullptr, tensorRTV.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create tensor RTV.");

        hr = device->CreateShaderResourceView(tensorTex.Get(), nullptr, tensorSRV.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create tensor SRV.");
    }

    // ELF TEXTURE
    {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> etfTex;

        etfTex.Reset();
        etfSRV.Reset();
        etfRTV.Reset();

        hr = device->CreateTexture2D(&td, nullptr, etfTex.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create ETF texture.");

        hr = device->CreateRenderTargetView(etfTex.Get(), nullptr, etfRTV.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create ETF RTV.");

        hr = device->CreateShaderResourceView(etfTex.Get(), nullptr, etfSRV.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create ETF SRV.");
    }

    // PING TEXTURE
    {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> pingTex;

        pingTex.Reset();
        pingSRV.Reset();
        pingRTV.Reset();

        hr = device->CreateTexture2D(&td, nullptr, pingTex.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create ping texture.");

        hr = device->CreateRenderTargetView(pingTex.Get(), nullptr, pingRTV.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create ping RTV.");

        hr = device->CreateShaderResourceView(pingTex.Get(), nullptr, pingSRV.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create ping SRV.");
    }


    // PONG TEXTURE
    {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> pongTex;

        pongTex.Reset();
        pongSRV.Reset();
        pongRTV.Reset();

        hr = device->CreateTexture2D(&td, nullptr, pongTex.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create pong texture.");

        hr = device->CreateRenderTargetView(pongTex.Get(), nullptr, pongRTV.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create pong RTV.");

        hr = device->CreateShaderResourceView(pongTex.Get(), nullptr, pongSRV.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create pong SRV.");
    }

    hr = dogCB.Initialize(device.Get(), deviceContext.Get());
    COM_ERROR_IF_FAILED(hr, "Failed to initialize DOG CB.");

    hr = dogCBF.Initialize(device.Get(), deviceContext.Get());
    COM_ERROR_IF_FAILED(hr, "Failed to initialize DOG FINAL CB.");

    dogCB.data.TexelSize = DX::XMFLOAT2(
        1.0f / static_cast<float>(windowWidth),
        1.0f / static_cast<float>(windowHeight)
    );
    dogCB.ApplyChanges();

    dogCBF.data.TexelSize = dogCB.data.TexelSize;
    dogCBF.ApplyChanges();

    const wchar_t *hatchPath = L"Data/Textures/cross-hatch.png";

    // If you have a device context handy:
    hr = DirectX::CreateWICTextureFromFile(
        device.Get(), // ID3D11Device*
        deviceContext.Get(), // ID3D11DeviceContext* (can be nullptr)
        hatchPath,
        nullptr, // we don't need ID3D11Resource*
        paperRSV.ReleaseAndGetAddressOf()
    );

    COM_ERROR_IF_FAILED(hr, "No paper!");
}


bool Graphics::InitializeDirectX(HWND hwnd) {
    try {
        std::vector<AdapterData> adapters = AdapterReader::GetAdapters();

        if (adapters.empty()) {
            ErrorLogger::Log("No DXGI Adapters found.");
            return false;
        }
        AdapterData adapter = adapters[0];
        for (int i = 1; i < adapters.size(); i++) {
            if (adapter.description.DedicatedVideoMemory < adapters[i].description.DedicatedVideoMemory)
                adapter = adapters[i];
        }

        DXGI_SWAP_CHAIN_DESC scd = {};

        scd.BufferDesc.Width = windowWidth;
        scd.BufferDesc.Height = windowHeight;
        scd.BufferDesc.RefreshRate.Numerator = 60;
        scd.BufferDesc.RefreshRate.Denominator = 1;
        scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        scd.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
        scd.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;

        scd.SampleDesc.Count = 1;
        scd.SampleDesc.Quality = 0;

        scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.BufferCount = 2;
        scd.OutputWindow = hwnd;
        scd.Windowed = TRUE;
        scd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        scd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        if (TearingSupported()) {
            scd.Flags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
            presentFlags = DXGI_PRESENT_ALLOW_TEARING;
        }

        HRESULT hr;
        hr = D3D11CreateDeviceAndSwapChain(adapter.pAdapter, // IDXGI Adapter
                                           D3D_DRIVER_TYPE_UNKNOWN,
                                           NULL, // For software driver type
                                           NULL, // Flags for runtime layers
                                           NULL, // Feature levels array
                                           0, // Number of feature levels in array
                                           D3D11_SDK_VERSION,
                                           &scd, // Swapchain description
                                           swapchain.GetAddressOf(), // Swapchain Address
                                           device.GetAddressOf(), // Device Address
                                           NULL, // Supported feature level
                                           deviceContext.GetAddressOf()); // Device Context Address

        COM_ERROR_IF_FAILED(hr, "Failed to create swap chain.");

        Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
        hr = swapchain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void **>(backBuffer.GetAddressOf()));
        COM_ERROR_IF_FAILED(hr, "GetBuffer Failed.");

        Microsoft::WRL::ComPtr<ID3D11Texture2D> hdrTexture;

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = windowWidth;
        desc.Height = windowHeight;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        desc.SampleDesc.Count = 1;
        desc.SampleDesc.Quality = 0;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        desc.CPUAccessFlags = 0;
        desc.MiscFlags = 0;

        device->CreateTexture2D(&desc, nullptr, &hdrTexture);

        device->CreateRenderTargetView(hdrTexture.Get(), nullptr, &hdrRTV);
        device->CreateShaderResourceView(hdrTexture.Get(), nullptr, &hdrSRV);


        hr = device->CreateRenderTargetView(backBuffer.Get(), NULL, renderTargetView.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create render target view.");

        //Describe our Depth/Stencil Buffer
        D3D11_TEXTURE2D_DESC depthStencilDesc;
        depthStencilDesc.Width = windowWidth;
        depthStencilDesc.Height = windowHeight;
        depthStencilDesc.MipLevels = 1;
        depthStencilDesc.ArraySize = 1;
        depthStencilDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
        depthStencilDesc.SampleDesc.Count = 1;
        depthStencilDesc.SampleDesc.Quality = 0;
        depthStencilDesc.Usage = D3D11_USAGE_DEFAULT;
        depthStencilDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        depthStencilDesc.CPUAccessFlags = 0;
        depthStencilDesc.MiscFlags = 0;

        hr = device->CreateTexture2D(&depthStencilDesc, NULL, depthStencilBuffer.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create depth stencil buffer.");

        hr = device->CreateDepthStencilView(depthStencilBuffer.Get(), NULL, depthStencilView.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create depth stencil view.");

        // deviceContext->OMSetRenderTargets(1, renderTargetView.GetAddressOf(), depthStencilView.Get());
        // deviceContext->OMSetRenderTargets(1, hdrRTV.GetAddressOf(), depthStencilView.Get());

        //Create depth stencil state
        D3D11_DEPTH_STENCIL_DESC depthstencildesc = {};

        depthstencildesc.DepthEnable = true;
        depthstencildesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        depthstencildesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;

        hr = device->CreateDepthStencilState(&depthstencildesc, depthStencilState.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create depth stencil state.");

        D3D11_DEPTH_STENCIL_DESC depthTransparentDesc = depthstencildesc;
        depthTransparentDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;

        hr = device->CreateDepthStencilState(&depthTransparentDesc,
                                             depthStencilStateNoWrite.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create transparent depth stencil state.");

        D3D11_BLEND_DESC bd = {};
        bd.AlphaToCoverageEnable = FALSE;
        bd.IndependentBlendEnable = FALSE;

        auto &rt0 = bd.RenderTarget[0];
        rt0.BlendEnable = TRUE;
        rt0.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

        rt0.SrcBlend = D3D11_BLEND_SRC_ALPHA;
        rt0.DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        rt0.BlendOp = D3D11_BLEND_OP_ADD;

        rt0.SrcBlendAlpha = D3D11_BLEND_ONE;
        rt0.DestBlendAlpha = D3D11_BLEND_ZERO;
        rt0.BlendOpAlpha = D3D11_BLEND_OP_ADD;

        hr = device->CreateBlendState(&bd, alphaBlendState.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create alpha blend state.");

        //Create the Viewport
        D3D11_VIEWPORT viewport = {};

        viewport.TopLeftX = 0;
        viewport.TopLeftY = 0;
        viewport.Width = static_cast<float>(windowWidth);
        viewport.Height = static_cast<float>(windowHeight);
        viewport.MinDepth = 0.0f;
        viewport.MaxDepth = 1.0f;

        //Set the Viewport
        deviceContext->RSSetViewports(1, &viewport);

        //Create Rasterizer State
        D3D11_RASTERIZER_DESC rasterizerDesc = {};;

        rasterizerDesc.FillMode = D3D11_FILL_SOLID;
        rasterizerDesc.CullMode = D3D11_CULL_BACK; // D3D11_CULL_NONE render back or front of a tri
        // rasterizerDesc.DepthClipEnable = TRUE;
        // rasterizerDesc.FrontCounterClockwise = TRUE; counter-clockwise triangle drawing
        hr = device->CreateRasterizerState(&rasterizerDesc, rasterizerState.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create rasterizer state.");

        rasterizerDesc.CullMode = D3D11_CULL_NONE;
        hr = device->CreateRasterizerState(&rasterizerDesc, rasterizerStateCullNone.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create rasterizer state.");

        //Create sampler description for sampler state
        D3D11_SAMPLER_DESC sampDesc = {};
        sampDesc.Filter = D3D11_FILTER_ANISOTROPIC;
        sampDesc.MaxAnisotropy = 16;
        sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
        sampDesc.MinLOD = 0;
        sampDesc.MaxLOD = D3D11_FLOAT32_MAX;
        hr = device->CreateSamplerState(&sampDesc, samplerState.GetAddressOf()); //Create sampler state
        COM_ERROR_IF_FAILED(hr, "Failed to create sampler state.");


        spriteBatch = std::make_unique<DX::SpriteBatch>(deviceContext.Get());
        spriteFont = std::make_unique<DX::SpriteFont>(device.Get(), L"Data/Fonts/comic_sans_ms_16.spritefont");


        // Shadow Initialization
        {
            D3D11_VIEWPORT vp{};
            UINT n = 1;
            deviceContext->RSGetViewports(&n, &vp);
            mainViewPort = vp;
        }

        if (!shadowMap.Initialize(device.Get(), deviceContext.Get(), benchScene ? 2048 : 4096)) {
            ErrorLogger::Log("Failed to initialize shadow map.");
            return false;
        }

        D3D11_SAMPLER_DESC csd = {};
        csd.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
        csd.AddressU = csd.AddressV = csd.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
        csd.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
        csd.BorderColor[0] = csd.BorderColor[1] = csd.BorderColor[2] = csd.BorderColor[3] = 1.0f;
        hr = device->CreateSamplerState(&csd, &shadowCmpSmp);
        COM_ERROR_IF_FAILED(hr, "Failed to create comparison sampler state.");


        hr = pixelArtCB.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize pixelart buffer.");

        pixelArtScalePow = 1;
        CreatePixelArtResources();

        D3D11_SAMPLER_DESC pointDesc{};
        pointDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        pointDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        pointDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        pointDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        pointDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
        pointDesc.MinLOD = 0;
        pointDesc.MaxLOD = D3D11_FLOAT32_MAX;

        hr = device->CreateSamplerState(&pointDesc, samplerPoint.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create point sampler state.");

        CreateDOGResources();


        return true;
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
        return false;
    } catch (const std::exception &exception) {
        ErrorLogger::Log(exception.what());
        return false;
    }
}

bool Graphics::InitializeShaders() {
    D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        {
            "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },


        {
            "INSTANCEWORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },

    };

    UINT numElements = ARRAYSIZE(layout);

    if (!vertexshader_inst.Initialize(device, L"shaders_bin/vs_instanced.cso", layout, numElements))
        return false;

    if (!pixelshader_light.Initialize(device, L"shaders_bin/ps_light.cso"))
        return false;

    if (!pixelshader_nolight.Initialize(device, L"shaders_bin/ps_nolight.cso"))
        return false;

    if (!pixelshader_emissive.Initialize(device, L"shaders_bin/ps_emissive.cso"))
        return false;


    program_inst.vs = vertexshader_inst.GetShader();
    program_inst.ps = pixelshader_light.GetShader();
    program_inst.il = vertexshader_inst.GetInputLayout();

    D3D11_INPUT_ELEMENT_DESC layoutNoInst[] = {
        {
            "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
    };

    numElements = ARRAYSIZE(layoutNoInst);

    if (!vertexshader_not_inst.Initialize(device, L"shaders_bin/vs_not_instanced.cso", layoutNoInst,
                                          numElements)) {
        ErrorLogger::Log("Failed to initialize vertex shader.");
        return false;
    }

    program_not_inst.vs = vertexshader_not_inst.GetShader();
    program_not_inst.ps = pixelshader_light.GetShader();
    program_not_inst.il = vertexshader_not_inst.GetInputLayout();


    program_emissive.vs = vertexshader_not_inst.GetShader();
    program_emissive.ps = pixelshader_emissive.GetShader();
    program_emissive.il = vertexshader_not_inst.GetInputLayout();

    D3D11_INPUT_ELEMENT_DESC layoutShadowNotInst[] = {
        {
            "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        }
    };

    numElements = ARRAYSIZE(layoutShadowNotInst);

    if (!vs_shadow_not_inst.Initialize(device, L"shaders_bin/vs_shadow_not_inst.cso", layoutShadowNotInst,
                                       numElements))
        return false;

    program_shadow.il = vs_shadow_not_inst.GetInputLayout();
    program_shadow.vs = vs_shadow_not_inst.GetShader();

    // Skybox
    D3D11_INPUT_ELEMENT_DESC skyLayout[] = {
        {
            "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,
            0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0
        }
    };

    numElements = ARRAYSIZE(skyLayout);

    if (!skyVS.Initialize(device, L"shaders_bin/vs_sky.cso", skyLayout, numElements))
        return false;

    if (!skyPS.Initialize(device, L"shaders_bin/ps_sky.cso"))
        return false;

    program_sky.vs = skyVS.GetShader();
    program_sky.ps = skyPS.GetShader();
    program_sky.il = skyVS.GetInputLayout();

    D3D11_INPUT_ELEMENT_DESC layoutShadowInst[] =
    {
        {
            "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
            D3D11_INPUT_PER_VERTEX_DATA, 0
        },
        {
            "INSTANCEWORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 0,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 32,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },
        {
            "INSTANCEWORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 48,
            D3D11_INPUT_PER_INSTANCE_DATA, 1
        },

    };

    numElements = ARRAYSIZE(layoutShadowInst);

    if (!vs_shadow_inst.Initialize(device, L"shaders_bin/vs_shadow_inst.cso", layoutShadowInst, numElements))
        return false;

    program_shadow_inst.vs = vs_shadow_inst.GetShader();
    program_shadow_inst.il = vs_shadow_inst.GetInputLayout();
    program_shadow_inst.ps = nullptr;

    if (!vs_tonemap.Initialize(device, L"shaders_bin/vs_tonemap.cso", nullptr, 0))
        return false;

    if (!pixelshader_tonemap.Initialize(device, L"shaders_bin/ps_tonemap.cso"))
        return false;

    program_tonemap.ps = pixelshader_tonemap.GetShader();
    program_tonemap.vs = vs_tonemap.GetShader();
    program_tonemap.il = nullptr;


    if (!ps_pbr.Initialize(device, L"shaders_bin/ps_pbr.cso"))
        return false;

    program_pbr_not_inst.vs = vertexshader_not_inst.GetShader();
    program_pbr_not_inst.il = vertexshader_not_inst.GetInputLayout();
    program_pbr_not_inst.ps = ps_pbr.GetShader();

    program_pbr_inst.vs = vertexshader_inst.GetShader();
    program_pbr_inst.il = vertexshader_inst.GetInputLayout();
    program_pbr_inst.ps = ps_pbr.GetShader();

    if (!ps_pbr_alpha.Initialize(device, L"shaders_bin/ps_pbr_alpha_test.cso"))
        return false;

    program_pbr_alpha_not_inst = program_pbr_not_inst;
    program_pbr_alpha_not_inst.ps = ps_pbr_alpha.GetShader();
    program_pbr_alpha_inst = program_pbr_inst;
    program_pbr_alpha_inst.ps = ps_pbr_alpha.GetShader();

    if (!vs_shadow_alpha_not_inst.Initialize(device, L"shaders_bin/vs_shadow_alpha_not_inst.cso", layoutNoInst,
                                             ARRAYSIZE(layoutNoInst)))
        return false;
    if (!ps_shadow_alpha.Initialize(device, L"shaders_bin/ps_shadow_alpha_test.cso"))
        return false;

    program_shadow_alpha.vs = vs_shadow_alpha_not_inst.GetShader();
    program_shadow_alpha.il = vs_shadow_alpha_not_inst.GetInputLayout();
    program_shadow_alpha.ps = ps_shadow_alpha.GetShader();

    if (!ps_pixelart.Initialize(device, L"shaders_bin/ps_pixelart.cso"))
        return false;

    program_pixelart.vs = vs_tonemap.GetShader();
    program_pixelart.il = vs_tonemap.GetInputLayout();
    program_pixelart.ps = ps_pixelart.GetShader();

    if (!ps_gradTensor.Initialize(device, L"shaders_bin/ps_dog_gradTensor.cso"))
        return false;

    program_gradTensor.vs = vs_tonemap.GetShader();
    program_gradTensor.ps = ps_gradTensor.GetShader();
    program_gradTensor.il = nullptr;

    if (!ps_blurTensorX.Initialize(device, L"shaders_bin/ps_dog_blurTensorX.cso"))
        return false;
    if (!ps_blurTensorY.Initialize(device, L"shaders_bin/ps_dog_blurTensorY.cso"))
        return false;

    program_blurTensorX.vs = vs_tonemap.GetShader();
    program_blurTensorX.ps = ps_blurTensorX.GetShader();
    program_blurTensorX.il = nullptr;

    program_blurTensorY.vs = vs_tonemap.GetShader();
    program_blurTensorY.ps = ps_blurTensorY.GetShader();
    program_blurTensorY.il = nullptr;

    if (!ps_visualizeTensor.Initialize(device, L"shaders_bin/ps_dog_visualizeTensor.cso"))
        return false;

    program_visualizeTensor.vs = vs_tonemap.GetShader();
    program_visualizeTensor.ps = ps_visualizeTensor.GetShader();
    program_visualizeTensor.il = nullptr;

    if (!ps_etf.Initialize(device, L"shaders_bin/ps_dog_etfFromTensor.cso"))
        return false;

    program_etf.vs = vs_tonemap.GetShader(); // full-screen triangle VS
    program_etf.ps = ps_etf.GetShader();
    program_etf.il = nullptr;

    if (!ps_visualizeETF.Initialize(device, L"shaders_bin/ps_dog_visualizeETF.cso"))
        return false;

    program_visualizeETF.vs = vs_tonemap.GetShader();
    program_visualizeETF.ps = ps_visualizeETF.GetShader();
    program_visualizeETF.il = nullptr;

    if (!ps_normalEDoG.Initialize(device, L"shaders_bin/ps_dog_gaussNormal.cso"))
        return false;
    if (!ps_tangentLIC.Initialize(device, L"shaders_bin/ps_dog_tangentLIC.cso"))
        return false;

    program_normalEDoG.vs = vs_tonemap.GetShader();
    program_normalEDoG.ps = ps_normalEDoG.GetShader();
    program_normalEDoG.il = nullptr;

    program_tangentLIC.vs = vs_tonemap.GetShader();
    program_tangentLIC.ps = ps_tangentLIC.GetShader();
    program_tangentLIC.il = nullptr;

    if (!ps_finalXDoG.Initialize(device, L"shaders_bin/ps_dog_finalXDoG.cso"))
        return false;

    program_finalXDoG.vs = vs_tonemap.GetShader(); // same fullscreen VS
    program_finalXDoG.ps = ps_finalXDoG.GetShader();
    program_finalXDoG.il = nullptr;


    if (!ps_extDoG_Combine.Initialize(device, L"shaders_bin/ps_dog_extDoG_Combine.cso"))
        return false;

    program_extDoG_Combine.vs = vs_tonemap.GetShader(); // same fullscreen VS
    program_extDoG_Combine.ps = ps_extDoG_Combine.GetShader();
    program_extDoG_Combine.il = nullptr;


    return true;
}

// Assimp turns the model left-handed (z negated), so the camera from the model file's coordinates is mirrored too.
bool Graphics::InitializeBenchScene() {
    if (!benchModel.Initialize(benchScene->modelPath, device.Get(), deviceContext.Get(), constantBuffer, true)) {
        ErrorLogger::Log("Bench model loading failed!");
        return false;
    }
    benchModelKeys = geometry.RegisterModel(benchModel.GetModel());
    if (benchScene->gridCount > 0)
        return InitializeBenchGrid();

    const Model &model = benchModel.GetModel();
    const DX::XMVECTOR boundsMin = DX::XMLoadFloat3(&model.boundsMin);
    const DX::XMVECTOR boundsMax = DX::XMLoadFloat3(&model.boundsMax);
    DX::XMStoreFloat3(&lights.directional.fitCenter, DX::XMVectorScale(DX::XMVectorAdd(boundsMin, boundsMax), 0.5f));
    lights.directional.fitRadius = 0.5f * DX::XMVectorGetX(DX::XMVector3Length(DX::XMVectorSubtract(boundsMax, boundsMin)));
    geometry.assignShadingModel(benchModelKeys, ShadingModel::PBR);
    geometry.submitSingle(benchModelKeys, benchModel);

    const DX::XMFLOAT3 &eye = benchScene->eye;
    const DX::XMFLOAT3 &target = benchScene->target;
    camera.SetPosition(eye.x, eye.y, -eye.z);
    camera.SetLookAtPos({target.x, target.y, -target.z});
    if (const std::optional<DX::XMFLOAT4> &sun = benchScene->sun) {
        lights.directional.direction = {-sun->x, -sun->y, sun->z};
        lights.directional.color = {1.0f, 1.0f, 1.0f};
        lights.directional.strength = sun->w;
    }
    camera.SetProjectionValues(benchScene->fovDegrees,
                               static_cast<float>(windowWidth) / static_cast<float>(windowHeight), 0.01f, 1000.0f);
    return true;
}

// The DX12 bench's cube grid (StressGrid, FitToCell, GridSide): copies of the model with its largest side scaled to
// kBenchGridObjectSize, centred kBenchGridSpacing apart at y = kBenchGridHeight, drawn unlit, seen from the first pose
// of the DX12 bench's camera path.
bool Graphics::InitializeBenchGrid() {
    const Model &model = benchModel.GetModel();
    const DX::XMFLOAT3 &lo = model.boundsMin;
    const DX::XMFLOAT3 &hi = model.boundsMax;
    const float largest = std::max({hi.x - lo.x, hi.y - lo.y, hi.z - lo.z});
    const float scale = kBenchGridObjectSize / largest;
    DX::XMStoreFloat4x4(&benchGridBase,
                        DX::XMMatrixTranslation(-(lo.x + hi.x) * 0.5f, -(lo.y + hi.y) * 0.5f, -(lo.z + hi.z) * 0.5f) *
                        DX::XMMatrixScaling(scale, scale, scale) *
                        DX::XMMatrixTranslation(0.0f, kBenchGridHeight, 0.0f));
    while (benchGridSide * benchGridSide < benchScene->gridCount)
        ++benchGridSide;

    program_inst.ps = pixelshader_nolight.GetShader();
    program_not_inst.ps = pixelshader_nolight.GetShader();

    const float extent = static_cast<float>(benchGridSide - 1) * kBenchGridSpacing + kBenchGridObjectSize;
    const float radius = 0.75f * extent + 10.0f;
    const float height = kBenchGridHeight + 0.4f * extent + 10.0f;
    camera.SetPosition(radius, height, 0.0f);
    camera.SetLookAtPos({0.0f, kBenchGridHeight, 0.0f});
    camera.SetProjectionValues(benchScene->fovDegrees,
                               static_cast<float>(windowWidth) / static_cast<float>(windowHeight), 0.1f,
                               std::max(1000.0f, 2.0f * extent + 100.0f));
    return true;
}

bool Graphics::InitializeScene() {
    try {
        HRESULT hr = constantBuffer.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize constant buffer.");

        hr = shadowSettingsBuffer.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize shadow settings buffer.");

        hr = tonemapCB.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize tonemapping buffer.");

        geometry.Initialize(device.Get(), deviceContext.Get());

        hr = lights.InitializeBuffers(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize light buffer.");

        lights.ambientColor = {1.0f, 1.0f, 1.0f};
        lights.ambientStrength = 0.16f;
        lights.shininess = 128;
        lights.specularColor = {1.0f, 1.0f, 1.0f};

        DirectionalLight d{};

        d.enabled = true;
        d.color = {1.0f, 0.97f, 0.90f};
        d.strength = 0.6f;
        d.direction = {-0.5f, -1.0f, 1.0f};

        lights.directional = d;

        if (benchScene)
            return InitializeBenchScene();

        PointLight p{};

        p.enabled = true;
        p.color = {0.0f, 0.0f, 1.0f};
        p.strength = 3.5f;
        p.atten = {1.0f, 0.045f, 0.0075f};

        std::string filePath = "Data/Objects/lightbulb/spheree.stl";
        if (!p.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }
        p.GetModelNotConst().SetSolidDiffuseColor(Color(0, 0, 255));
        p.SetPosition(-4.0f, 25.0f, 47.0f);
        p.SetScale(0.01f, 0.01f, 0.01f);


        sphereKeysBlue = geometry.RegisterModel(p.GetModel());
        for (auto &k: sphereKeysBlue) {
            k.material->emissiveColor = {0.0f, 0.0f, 1.0f};
            k.material->emissiveStrength = 3.2f;
        }

        geometry.assignShadingModel(sphereKeysBlue, ShadingModel::EmissiveOnly);

        pointLightBlue = lights.points.size();
        lights.points.emplace_back(p);


        PointLight p1{};
        p1.enabled = true;
        p1.strength = 3.5f;
        p1.atten = {1.0f, 0.045f, 0.0075f};
        p1.color = {1.0f, 0.0f, 0.0f};
        if (!p1.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }
        p1.GetModelNotConst().SetSolidDiffuseColor(Color(255, 0, 0));
        p1.SetPosition(4.0f, 25.0f, 47.0f);
        p1.SetScale(0.01f, 0.01f, 0.01f);


        sphereKeysRed = geometry.RegisterModel(p1.GetModel());

        for (auto &k: sphereKeysRed) {
            k.material->emissiveColor = {1.0f, 0.0f, 0.0f};
            k.material->emissiveStrength = 3.2f;
        }

        geometry.assignShadingModel(sphereKeysRed, ShadingModel::EmissiveOnly);

        pointLightRed = lights.points.size();
        lights.points.emplace_back(p1);


        SpotLight s{};
        s.enabled = true;
        s.color = {1.0f, 0.55f, 0.2f};
        s.strength = 1.5f;
        s.atten = {1.0f, 0.045f, 0.0075f};
        s.direction = {-0.3f, -1.0f, 1.2f};

        float innerDeg = 18.0f, outerDeg = 28.0f;
        s.innerCos = cosf(DirectX::XMConvertToRadians(innerDeg));
        s.outerCos = cosf(DirectX::XMConvertToRadians(outerDeg));
        s.innerCos = std::max(s.innerCos, s.outerCos);

        filePath = "Data/Objects/flashlight/flashlight.obj";
        if (!s.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer, true)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        s.SetScale(0.02f, 0.02f, 0.02f);
        s.SetRotation(DX::XM_PIDIV2, 0.0f, 0.0f);
        s.SetPosition(5.0f, 3.0f, 12.0f);

        spotLightKeys = geometry.RegisterModel(s.GetModel());

        geometry.assignShadingModel(spotLightKeys, ShadingModel::PBR);

        spotLight = lights.spots.size();
        lights.spots.emplace_back(std::move(s));

        SpotLight s1 = s;
        filePath = "Data/Objects/lightbulb/spheree.stl";
        if (!s1.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }
        s1.GetModelNotConst().SetSolidDiffuseColor(Color(0, 255, 0));
        s1.SetScale(0.01f, 0.01f, 0.01f);
        s1.SetPosition(-5.0f, 3.0f, 12.0f);
        s1.color = {0.0f, 1.0f, 0.0f};


        sphereKeysGreen = geometry.RegisterModel(s1.GetModel());
        spotLightGreen = lights.spots.size();
        lights.spots.emplace_back(std::move(s1));

        for (auto &k: sphereKeysGreen) {
            k.material->emissiveColor = {0.0f, 1.0f, 0.0f};
            k.material->emissiveStrength = 1.2f;
        }

        geometry.assignShadingModel(sphereKeysGreen, ShadingModel::EmissiveOnly);


        filePath = "Data/Objects/cube_mine/Grass_Block.obj";

        if (!cube.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        cube.SetPosition(0.0f, 0.0f, -10.0f);

        cube.SetScale(0.5f, 0.5f, 0.5f);


        cubeKeys = geometry.RegisterModel(cube.GetModel());

        filePath = "Data/Objects/among-us-astronaut-clay/amongus.obj";

        if (!amogus.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer, true)) {
            ErrorLogger::Log("Model of amogus loading failed!");
            return false;
        }

        amogusKeys = geometry.RegisterModel(amogus.GetModel());

        amogus.SetPosition(0.0f, 0.0f, 40.0f);

        geometry.assignShadingModel(amogusKeys, ShadingModel::PBR);

        filePath = "Data/Objects/girlie/final_v01.obj";

        if (!girlie.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }


        girlieKeys = geometry.RegisterModel(girlie.GetModel());

        girlie.SetPosition(0.0f, 5.0f, 50.0f);
        girlie.SetScale(0.2f, 0.2f, 0.2f);


        filePath = "Data/Objects/ground/ground.obj";

        if (!ground.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Failed to load ground model");
            return false;
        }
        groundKeys = geometry.RegisterModel(ground.GetModel());

        // geometry.assignShadingModel(groundKeys, ShadingModel::PBR);

        ground.SetPosition(0.0f, -0.001f, 0.0f);

        geometry.submitSingle(groundKeys, ground);

        camera.SetPosition(0.0f, 5.0f, -5.0f);
        camera.SetProjectionValues(90.0f, static_cast<float>(windowWidth) / static_cast<float>(windowHeight), 0.1f,
                                   1000.0f);

        geometry.submitGridStatic(RenderMode::Instanced, cube, cubeKeys, 10, 100, 2.5f, 2.6f);
        geometry.submitGridStatic(RenderMode::Instanced, amogus, amogusKeys, 20, 30, 2.5f, 2.6f);

        geometry.submitGridStatic(RenderMode::NonInstanced, lights.points[pointLightBlue], sphereKeysBlue, 1, 1, 0.0f,
                                  0.0f);
        geometry.submitGridStatic(RenderMode::NonInstanced, lights.points[pointLightRed], sphereKeysRed, 1, 1, 0.0f,
                                  0.0f);

        geometry.submitGridStatic(RenderMode::NonInstanced, lights.spots[spotLightGreen], sphereKeysGreen, 1, 1, 0.0f,
                                  0.0f);


        filePath = "Data/Objects/square/square.obj";

        if (!square_red.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        square_red.GetModelNotConst().SetSolidDiffuseColor(Color(255, 0, 0));

        square_red.SetPosition(0.0f, 5.0f, 7.0f);

        square_red_key = geometry.RegisterModel(square_red.GetModel());
        geometry.submitSingle(square_red_key, square_red);

        if (!square_green.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }
        square_green.GetModelNotConst().SetSolidDiffuseColor(Color(0, 255, 0));

        square_green_key = geometry.RegisterModel(square_green.GetModel());

        square_green.SetPosition(0.0f, 5.0f, 7.3f);
        geometry.submitSingle(square_green_key, square_green);

        if (!square_blue.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }
        square_blue.GetModelNotConst().SetSolidDiffuseColor(Color(0, 0, 255));

        square_blue_key = geometry.RegisterModel(square_blue.GetModel());

        square_blue.SetPosition(0.0f, 5.0f, 7.5f);
        geometry.submitSingle(square_blue_key, square_blue);


        std::wstring skyFiles[6] = {
            L"Data/skybox/autumn/px.png", // +X
            L"Data/skybox/autumn/nx.png", // -X
            L"Data/skybox/autumn/py.png", // +Y
            L"Data/skybox/autumn/ny.png", // -Y
            L"Data/skybox/autumn/pz.png", // +Z
            L"Data/skybox/autumn/nz.png" // -Z
        };

        if (!skybox.Initialize(device.Get(), deviceContext.Get(), skyFiles)) {
            ErrorLogger::Log("Failed to initialize skybox.");
            return false;
        }

        filePath = "Data/Objects/argenti/untitledV5.fbx";
        if (!argenti.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        argentiKeys = geometry.RegisterModel(argenti.GetModel());

        argenti.SetPosition(0.0f, 0.0f, 10.0f);
        argenti.SetScale(1.5f, 1.5f, 1.5f);
        geometry.submitSingle(argentiKeys, argenti);

        filePath = "Data/Objects/miside/MitaSideGirl.fbx";
        if (!miside.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        misideKeys = geometry.RegisterModel(miside.GetModel());

        miside.SetPosition(-6.0f, 0.0f, 10.0f);
        miside.SetScale(1.5f, 1.5f, 1.5f);
        geometry.submitSingle(misideKeys, miside);

        filePath = "Data/Objects/maomao/MaoMao.obj";
        if (!maomao.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        maomaoKeys = geometry.RegisterModel(maomao.GetModel());

        maomao.SetPosition(5.0f, 0.0f, 10.0f);
        maomao.SetScale(1.5f, 1.5f, 1.5f);
        geometry.submitSingle(maomaoKeys, maomao);


        filePath = "Data/Objects/pokeball/pokeball.obj";
        if (!christmasSphere.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer, true)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        christmasSphereKeys = geometry.RegisterModel(christmasSphere.GetModel());

        geometry.assignShadingModel(christmasSphereKeys, ShadingModel::PBR);

        christmasSphere.SetPosition(10.0f, 1.5f, 10.0f);
        christmasSphere.SetRotation(DX::XM_PIDIV2, 0.0f, 0.0f);
        geometry.submitSingle(christmasSphereKeys, christmasSphere);


        filePath = "Data/Objects/digital_camera/camera.obj";

        if (!digitalCamera.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer, true)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        digitalCameraKeys = geometry.RegisterModel(digitalCamera.GetModel());

        digitalCamera.SetPosition(15.0f, 0.0f, 10.0f);
        digitalCamera.SetScale(8.5f, 8.5f, 8.5f);

        geometry.assignShadingModel(digitalCameraKeys, ShadingModel::PBR);
        geometry.submitSingle(digitalCameraKeys, digitalCamera);

        // amogus.SetPosition(20.0f, 0.0f, 10.0f);
        // amogus.SetScale(2.0f, 2.0f, 2.0f);
        // geometry.submitSingle(amogusKeys, amogus);


        return true;
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
        return false;
    } catch (const std::exception &exception) {
        ErrorLogger::Log(exception.what());
        return false;
    }
}
