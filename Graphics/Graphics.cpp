#include "Graphics.h"

bool Graphics::Initialize(HWND hwnd, int width, int height) {
    windowWidth = width;
    windowHeight = height;

    if (!InitializeDirectX(hwnd))
        return false;

    if (!InitializeShaders())
        return false;

    if (!InitializeScene())
        return false;

    return true;
}

struct GroundCBData {
    DirectX::XMFLOAT2 uvScale;
    DirectX::XMFLOAT2 _pad;
};

void Graphics::RenderFrame(RenderMode mode) {
    lightBuffer.data.dynamicLightColor = light.lightColor;
    lightBuffer.data.dynamicLightStrength = light.lightStrength;
    lightBuffer.data.dynamicLightPosition = light.GetPositionFloat3();
    lightBuffer.data.dynamicLightAttenuation_a = light.attenuation_a;
    lightBuffer.data.dynamicLightAttenuation_b = light.attenuation_b;
    lightBuffer.data.dynamicLightAttenuation_c = light.attenuation_c;
    lightBuffer.ApplyChanges();
    deviceContext->PSSetConstantBuffers(0, 1, lightBuffer.GetAddressOf());


    float bgcolor[] = {0.0f, 0.0f, 0.0f, 1.0f};
    deviceContext->ClearRenderTargetView(renderTargetView.Get(), bgcolor);
    deviceContext->ClearDepthStencilView(depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);


    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    deviceContext->RSSetState(rasterizerState.Get());
    deviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);
    deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());

    const auto VP = camera.GetViewMatrix() * camera.GetProjectionMatrix();

    constantBuffer.data.mat = XMMatrixTranspose(VP); // remove Transpose if row_major in HLSL
    constantBuffer.ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, constantBuffer.GetAddressOf());

    geometry.submitGrid(cube, cubeKeys, bucketsInstanced, 10, 100, 2.5f, 2.6f);
    geometry.submitGrid(amogus, amogusKeys, bucketsInstanced, 20, 30, 2.5f, 2.6f);
    geometry.submitGrid(girlie, girlieKeys, buckets, 1, 1, 2.5f, 2.6f);
    geometry.submitGrid(light, lightbulbKeys, buckets, 1, 1, 2.5f, 2.6f);

    if (hasGround) {
        DirectX::XMFLOAT4X4 WT{};
        DirectX::XMStoreFloat4x4(&WT,
                                 DirectX::XMMatrixTranspose(DirectX::XMMatrixTranslation(0.0f, -0.001f, 0.0f)));
        geometry.AddInstance(groundKey, WT, buckets);
    }
    {
        geometry.RenderAll(bucketsInstanced, mode);
        geometry.RenderAll(buckets, RenderMode::NonInstanced);
    }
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
        // rasterizerDesc.FrontCounterClockwise = TRUE; counter-clockwise triangle drawing
        hr = device->CreateRasterizerState(&rasterizerDesc, rasterizerState.GetAddressOf());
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

    if (!vertexshader.Initialize(device, L"../Shaders/shader_vs.cso", layout, numElements))
        return false;

    if (!pixelshader.Initialize(device, L"../Shaders/shader_ps.cso"))
        return false;

    if (!pixelshader_nolight.Initialize(device, L"../Shaders/shader_ps_nolight.cso"))
        return false;

    program_.vs = vertexshader.GetShader();
    program_.ps = pixelshader.GetShader();
    program_.il = vertexshader.GetInputLayout();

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

    if (!vertexshader_not_inst.Initialize(device, L"../Shaders/shader_vs_not_instanced.cso", layoutNoInst,
                                          numElements)) {
        ErrorLogger::Log("Failed to initialize vertex shader.");
        return false;
    }

    programNotInstanced.vs = vertexshader_not_inst.GetShader();
    programNotInstanced.ps = pixelshader.GetShader();
    programNotInstanced.il = vertexshader_not_inst.GetInputLayout();

    return true;
}

bool Graphics::InitializeScene() {
    try {
        HRESULT hr = constantBuffer.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize constant buffer.");

        hr = lightBuffer.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize light buffer.");

        lightBuffer.data.ambientLightColor = DX::XMFLOAT3(1.0f, 1.0f, 1.0f);
        lightBuffer.data.ambientLightStrength = 0.0f;

        geometry.Initialize(device.Get(), deviceContext.Get());



        std::string filePath = "../Data/Objects/cube_mine/Grass_Block.obj";

        if (!cube.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        cube.SetPosition(0.0f, 0.0f, -10.0f);

        cube.SetScale(0.5f, 0.5f, 0.5f);


        cubeKeys = geometry.RegisterModel(cube.GetModel(), &program_);


        filePath = "../Data/Objects/among-us-astronaut-clay/amongus.obj";

        if (!amogus.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }

        amogusKeys = geometry.RegisterModel(amogus.GetModel(), &program_);

        amogus.SetPosition(0.0f, 0.0f, 40.0f);

        filePath = "../Data/Objects/girlie/final_v01.obj";
        // filePath = "../Data/Objects/miside/MitaSideGirl.fbx";

        if (!girlie.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model loading failed!");
            return false;
        }


        girlieKeys = geometry.RegisterModel(girlie.GetModel(), &programNotInstanced);

        girlie.SetPosition(0.0f, 5.0f, 50.0f);
        girlie.SetScale(0.2f, 0.2f, 0.2f);
        girlie.SetRotation(0.0f, DX::XM_PI, 0.0f);

        filePath = "../Data/Objects/lightbulb/light.fbx";

        if (!light.Initialize(device.Get(), deviceContext.Get(), constantBuffer)) {
            ErrorLogger::Log("Model Light loading failed!");
            return false;
        }

        lightbulbKeys = geometry.RegisterModel(light.GetModel(), &programNotInstanced);

        light.SetPosition(0.0f, 2.0f, 10.0f);
        light.SetScale(1.5f, 1.5f, 1.5f);


        Microsoft::WRL::ComPtr<ID3D11Resource> texRes;
        hr = DirectX::CreateWICTextureFromFile(
            device.Get(), deviceContext.Get(),
            L"../Data/Textures/close-up-marble-textured-tiles.jpg",
            texRes.GetAddressOf(), groundSRV.GetAddressOf());

        COM_ERROR_IF_FAILED(hr, "Failed to load plane texture");
        MeshCPU planeMesh = ProceduralMesh::Plane(400.0f, 400.0f,
                                                  40.0f, 40.0f);

        groundKey = geometry.RegisterCPU(device.Get(), planeMesh, groundSRV.Get(), &programNotInstanced);
        hasGround = true;

        camera.SetPosition(0.0f, 5.0f, -5.0f);
        camera.SetProjectionValues(90.0f, static_cast<float>(windowWidth) / static_cast<float>(windowHeight), 0.1f,
                                   1000.0f);

        return true;
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
        return false;
    }
}
