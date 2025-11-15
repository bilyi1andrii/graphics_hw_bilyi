#include "Graphics.h"
#include <filesystem>


bool Graphics::Initialize(HWND hwnd, int width, int height) {
    windowWidth = width;
    windowHeight = height;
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


void Graphics::RenderMain(RenderMode mode) {
    cameraPositionBuffer.data.position = camera.GetPositionFloat3();
    cameraPositionBuffer.ApplyChanges();
    deviceContext->PSSetConstantBuffers(4, 1, cameraPositionBuffer.GetAddressOf());

    auto &lightCB = shadowMap.LightVPCB();
    deviceContext->PSSetConstantBuffers(6, 1, lightCB.GetAddressOf());

    shadowSettingsBuffer.data.shadowTexelSize = {1.0f / shadowMap.GetSize(), 1.0f / shadowMap.GetSize()};
    shadowSettingsBuffer.ApplyChanges();
    deviceContext->PSSetConstantBuffers(7, 1, shadowSettingsBuffer.GetAddressOf());

    lights.uploadAndBind(deviceContext.Get());

    float bgcolor[] = {0.0f, 0.0f, 0.0f, 1.0f};
    deviceContext->ClearRenderTargetView(renderTargetView.Get(), bgcolor);
    deviceContext->ClearDepthStencilView(depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    deviceContext->RSSetState(rasterizerState.Get());
    // deviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);

    ID3D11ShaderResourceView *srv = shadowMap.GetSRV();
    deviceContext->PSSetShaderResources(1, 1, &srv);

    ID3D11SamplerState *samplers[3] = {samplerState.Get(), shadowMap.GetShadowSampler(), shadowCmpSmp.Get()};
    deviceContext->PSSetSamplers(0, 3, samplers);

    const auto VP = camera.GetViewMatrix() * camera.GetProjectionMatrix();
    constantBuffer.data.mat = XMMatrixTranspose(VP); // remove Transpose if row_major in HLSL
    constantBuffer.ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, constantBuffer.GetAddressOf());

    // ----------- OPAQUE PASS (depth write ON, no blending) ------------
    deviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);
    // float blendFactor[4] = {0, 0, 0, 0};
    deviceContext->OMSetBlendState(nullptr, NULL, 0xFFFFFFFF);

    geometry.Render(RenderMode::NonInstanced, program_not_inst);
    // ----------- EMISSIVE PASS (still opaque-style for now) -----------
    geometry.Render(RenderMode::NonInstanced, program_emissive, true,
                    [](const Material &m) { return m.hasEmissive(); });

    // ----------- TRANSPARENT PASS (Painter's algorithm) ---------------
    deviceContext->OMSetDepthStencilState(depthStencilStateNoWrite.Get(), 0);
    deviceContext->OMSetBlendState(alphaBlendState.Get(), NULL, 0xFFFFFFFF);

    // deviceContext->RSSetState(rasterizerStateCullFront.Get());

    geometry.RenderTransparent(camera.GetPositionFloat3(), program_not_inst);

}


void Graphics::RenderShadow() {
    DirectionalLight &dirLight = lights.directional;
    dirLight.FitToCameraFrustrum(camera.GetViewMatrix(), camera.GetProjectionMatrix());

    const auto LightVP = dirLight.GetViewProjectionMatrix();

    shadowMap.SetLightVP(LightVP);
    shadowMap.Begin();

    geometry.Render(RenderMode::NonInstanced, program_shadow, false);

    shadowMap.End(renderTargetView.Get(), depthStencilView.Get(), mainViewPort);
}


void Graphics::RenderFrame(RenderMode mode) {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ImGui::Begin("Test");
    ImGui::Text("Simple Configurations.");

    ImGui::DragFloat3("Translation X/Y/Z", ui.translationOffset, 0.1f, -50.f, 50.f);
    ImGui::DragFloat("Spotlight Strength", &ui.lightStrength, 0.1f, 0.0f, 3.0f);

    static const char *shadowItems[] = {
        "0: No PCF, No Comparison Sampler",
        "1: Comparison Sampler",
        "2: PCF",
        "3: PCF, Comparison Sampler"
    };

    ImGui::Combo("Shadow Mode", &ui.shadowMode, shadowItems, IM_ARRAYSIZE(shadowItems));
    ImGui::DragFloat("Shadow Bias", &ui.shadowBias, 0.001f, 0.00001f, 1.0f);

    ImGui::End();

    girlie.SetPosition(ui.translationOffset[0], ui.translationOffset[1], ui.translationOffset[2]);
    lights.spots[spotLight].strength = ui.lightStrength;
    shadowSettingsBuffer.data.DepthBias = ui.shadowBias;
    shadowSettingsBuffer.data.ShadowMode = ui.shadowMode;

    geometry.submitGridDynamic(RenderMode::NonInstanced, girlie, girlieKeys, 1, 1, 0.0f, 0.0f);
    geometry.submitGridDynamic(RenderMode::NonInstanced, lights.spots[spotLight], spotLightKeys, 1, 1, 0.0f, 0.0f);

    // DirectX::XMStoreFloat4x4(&squareWorld,
    //    DirectX::XMMatrixTranspose(DirectX::XMMatrixTranslation(0.0f, 0.5f, 1.1f)));
    //
    // geometry.AddTransparent(square_green_key, squareWorld);
    //
    // DirectX::XMStoreFloat4x4(&squareWorld,
    //    DirectX::XMMatrixTranspose(DirectX::XMMatrixTranslation(0.0f, 0.5f, 1.2f)));

    // geometry.AddTransparent(square_blue_key, squareWorld);


    RenderShadow();
    RenderMain(mode);

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    RenderFPS();

    swapchain->Present(0, NULL);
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
        scd.BufferCount = 1;
        scd.OutputWindow = hwnd;
        scd.Windowed = TRUE;
        scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
        scd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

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

        deviceContext->OMSetRenderTargets(1, renderTargetView.GetAddressOf(), depthStencilView.Get());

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
        hr = device->CreateRasterizerState(&rasterizerDesc, rasterizerStateCullFront.GetAddressOf());
        COM_ERROR_IF_FAILED(hr, "Failed to create rasterizer state.");

        //Create sampler description for sampler state
        D3D11_SAMPLER_DESC sampDesc = {};
        sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
        sampDesc.MinLOD = 0;
        sampDesc.MaxLOD = D3D11_FLOAT32_MAX;
        hr = device->CreateSamplerState(&sampDesc, samplerState.GetAddressOf()); //Create sampler state
        COM_ERROR_IF_FAILED(hr, "Failed to create sampler state.");


        spriteBatch = std::make_unique<DX::SpriteBatch>(deviceContext.Get());
        spriteFont = std::make_unique<DX::SpriteFont>(device.Get(), L"../Data/Fonts/comic_sans_ms_16.spritefont");


        // Shadow Initialization
        {
            D3D11_VIEWPORT vp{};
            UINT n = 1;
            deviceContext->RSGetViewports(&n, &vp);
            mainViewPort = vp;
        }

        if (!shadowMap.Initialize(device.Get(), deviceContext.Get(), 4096)) {
            ErrorLogger::Log("Failed to initialize shadow map.");
            return false;
        }

        D3D11_SAMPLER_DESC csd = {};
        csd.Filter = D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT; // or *_POINT for crisper results
        csd.AddressU = csd.AddressV = csd.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
        csd.ComparisonFunc = D3D11_COMPARISON_LESS_EQUAL;
        csd.BorderColor[0] = csd.BorderColor[1] = csd.BorderColor[2] = csd.BorderColor[3] = 1.0f;
        hr = device->CreateSamplerState(&csd, &shadowCmpSmp);
        COM_ERROR_IF_FAILED(hr, "Failed to create comparison sampler state.");


        return true;
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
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

    if (!vertexshader_inst.Initialize(device, L"../shaders_bin/vs_instanced.cso", layout, numElements))
        return false;

    if (!pixelshader_light.Initialize(device, L"../shaders_bin/ps_light.cso"))
        return false;

    if (!pixelshader_nolight.Initialize(device, L"../shaders_bin/ps_nolight.cso"))
        return false;

    if (!pixelshader_emissive.Initialize(device, L"../shaders_bin/ps_emissive.cso"))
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
    };

    numElements = ARRAYSIZE(layoutNoInst);

    if (!vertexshader_not_inst.Initialize(device, L"../shaders_bin/vs_not_instanced.cso", layoutNoInst,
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

    if (!vs_shadow_not_inst.Initialize(device, L"../shaders_bin/vs_shadow_not_inst.cso", layoutShadowNotInst,
                                       numElements))
        return false;

    program_shadow.il = vs_shadow_not_inst.GetInputLayout();
    program_shadow.vs = vs_shadow_not_inst.GetShader();


    return true;
}

bool Graphics::InitializeScene() {
    try {
        HRESULT hr = constantBuffer.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize constant buffer.");

        hr = cameraPositionBuffer.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize camera position buffer.");

        hr = shadowSettingsBuffer.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize shadow settings buffer.");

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
        d.strength = 0.3f;
        d.direction = {0.5f, -1.0f, 1.0f};

        lights.directional = d;

        PointLight p{};

        p.enabled = true;
        p.color = {0.0f, 0.0f, 1.0f};
        p.strength = 1.2f;
        p.atten = {1.0f, 0.045f, 0.0075f};

        std::string filePath = "../Data/Objects/lightbulb/spheree.stl";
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
            k.material->emissiveStrength = 1.2f;
        }

        pointLightBlue = lights.points.size();
        lights.points.emplace_back(p);


        PointLight p1{};
        p1.enabled = true;
        p1.strength = 1.2f;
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
            k.material->emissiveStrength = 1.2f;
        }

        pointLightRed = lights.points.size();
        lights.points.emplace_back(p1);


        SpotLight s{};
        s.enabled = true;
        s.color = {1.0f, 0.95f, 0.8f};
        s.strength = 1.5f;
        s.atten = {1.0f, 0.045f, 0.0075f};
        s.direction = {-0.3f, -1.0f, 1.2f};

        float innerDeg = 18.0f, outerDeg = 28.0f;
        s.innerCos = cosf(DirectX::XMConvertToRadians(innerDeg));
        s.outerCos = cosf(DirectX::XMConvertToRadians(outerDeg));
        s.innerCos = std::max(s.innerCos, s.outerCos);

        filePath = "../Data/Objects/lightbulb/textures/flashlight.fbx";
        if (!s.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        s.SetScale(0.02f, 0.02f, 0.02f);
        s.SetRotation(DX::XM_PIDIV2, 0.0f, 0.0f);
        s.SetPosition(5.0f, 3.0f, 12.0f);

        spotLightKeys = geometry.RegisterModel(s.GetModel());

        spotLight = lights.spots.size();
        lights.spots.emplace_back(std::move(s));

        SpotLight s1 = s;
        filePath = "../Data/Objects/lightbulb/spheree.stl";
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


        filePath = "../Data/Objects/cube_mine/Grass_Block.obj";

        if (!cube.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        cube.SetPosition(0.0f, 0.0f, -10.0f);

        cube.SetScale(0.5f, 0.5f, 0.5f);


        cubeKeys = geometry.RegisterModel(cube.GetModel());

        filePath = "../Data/Objects/among-us-astronaut-clay/amongus.obj";

        if (!amogus.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        amogusKeys = geometry.RegisterModel(amogus.GetModel());

        amogus.SetPosition(0.0f, 0.0f, 40.0f);

        filePath = "../Data/Objects/girlie/final_v01.obj";
        // filePath = "../Data/Objects/miside/MitaSideGirl.fbx";

        if (!girlie.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }


        girlieKeys = geometry.RegisterModel(girlie.GetModel());

        girlie.SetPosition(0.0f, 5.0f, 50.0f);
        girlie.SetScale(0.2f, 0.2f, 0.2f);


        Microsoft::WRL::ComPtr<ID3D11Resource> texRes;
        hr = DirectX::CreateWICTextureFromFile(
            device.Get(), deviceContext.Get(),
            L"../Data/Textures/close-up-marble-textured-tiles.jpg",
            texRes.GetAddressOf(), groundSRV.GetAddressOf());

        COM_ERROR_IF_FAILED(hr, "Failed to load plane texture");
        MeshCPU planeMesh = ProceduralMesh::Plane(400.0f, 400.0f,
                                                  40.0f, 40.0f);

        groundKey = geometry.RegisterCPU(device.Get(), planeMesh, groundSRV.Get());

        camera.SetPosition(0.0f, 5.0f, -5.0f);
        camera.SetProjectionValues(90.0f, static_cast<float>(windowWidth) / static_cast<float>(windowHeight), 0.1f,
                                   1000.0f);

        geometry.submitGridStatic(RenderMode::NonInstanced, cube, cubeKeys, 10, 100, 2.5f, 2.6f);
        geometry.submitGridStatic(RenderMode::NonInstanced, amogus, amogusKeys, 20, 30, 2.5f, 2.6f);

        geometry.submitGridStatic(RenderMode::NonInstanced, lights.points[pointLightBlue], sphereKeysBlue, 1, 1, 0.0f,
                                  0.0f);
        geometry.submitGridStatic(RenderMode::NonInstanced, lights.points[pointLightRed], sphereKeysRed, 1, 1, 0.0f,
                                  0.0f);

        geometry.submitGridStatic(RenderMode::NonInstanced, lights.spots[spotLightGreen], sphereKeysGreen, 1, 1, 0.0f,
                                  0.0f);

        DirectX::XMFLOAT4X4 WT{};
        DirectX::XMStoreFloat4x4(&WT,
                                 DirectX::XMMatrixTranspose(DirectX::XMMatrixTranslation(0.0f, -0.001f, 0.0f)));
        geometry.AddStatic(RenderMode::NonInstanced, groundKey, WT);


        filePath = "../Data/Objects/square/Grass_Block.obj";
        // Data/Objects/christmas/Christmas_Ball_Sketchfab.fbx

        if (!square_red.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        square_red.GetModelNotConst().SetSolidDiffuseColor(Color(150, 15, 100));

        square_red.SetPosition(0.0f, 5.0f, 7.0f);

        square_red_key = geometry.RegisterModel(square_red.GetModel());

        filePath = "../Data/Objects/christmas/source/Christmas_Ball_Sketchfab.fbx";

        if (!square_green.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        // square_green.GetModelNotConst().SetSolidDiffuseColor(Color(100, 190, 20));

        // square_green.SetPosition(0.0f, 5.0f, 10.0f);

        square_green_key = geometry.RegisterModel(square_green.GetModel());
        //
        //
        // if (!square_blue.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
        //     ErrorLogger::Log("Model loading failed!");
        //     return false;
        // }
        //
        // square_blue.GetModelNotConst().SetSolidDiffuseColor(Color(0, 0, 255));
        //
        // square_blue_key = geometry.RegisterModel(square_blue.GetModel())[0];

        DirectX::XMFLOAT4X4 squareWorld{};
        DirectX::XMStoreFloat4x4(&squareWorld,
        DirectX::XMMatrixTranspose(DirectX::XMMatrixTranslation(0.0f, 5.5f, 1.0f)));

        for (auto &k : square_red_key) {
            if (k.material->opacity < 1.0f)
                geometry.AddTransparent(k, squareWorld);
            else
                geometry.AddStatic(RenderMode::NonInstanced, k, squareWorld);
        }

        // DirectX::XMStoreFloat4x4(&squareWorld,
        // DirectX::XMMatrixTranspose(DirectX::XMMatrixTranslation(0.0f, 5.5f, 10.0f)));
        //
        // for (auto &k : square_green_key) {
        //     if (k.material->opacity < 1.0f)
        //         geometry.AddTransparent(k, squareWorld);
        //     else
        //         geometry.AddStatic(RenderMode::NonInstanced, k, squareWorld);
        // }
        square_green.SetPosition(0.0f, 5.0f, 7.0f);
        square_green.SetScale(0.3f, 0.3f, 0.3f);
        geometry.submitGridStatic(RenderMode::NonInstanced, square_green, square_green_key, 1, 1, 0.0f,
                                  0.0f);


        return true;
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
        return false;
    }
}
