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

struct GroundCBData { DirectX::XMFLOAT2 uvScale; DirectX::XMFLOAT2 _pad; };

void Graphics::RenderFrame() {
    float bgcolor[] = {0.0f, 0.0f, 0.0f, 1.0f};
    deviceContext->ClearRenderTargetView(renderTargetView.Get(), bgcolor);
    deviceContext->ClearDepthStencilView(depthStencilView.Get(), D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);


    deviceContext->IASetInputLayout(vertexshader.GetInputLayout());
    deviceContext->IASetPrimitiveTopology(D3D10_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    deviceContext->RSSetState(rasterizerState.Get());
    deviceContext->OMSetDepthStencilState(depthStencilState.Get(), 0);
    deviceContext->PSSetSamplers(0, 1, samplerState.GetAddressOf());
    deviceContext->VSSetShader(vertexshader.GetShader(), NULL, 0);
    deviceContext->PSSetShader(pixelshader.GetShader(), NULL, 0);

    const auto VP = camera.GetViewMatrix() * camera.GetProjectionMatrix();

    constantBuffer.data.mat = XMMatrixTranspose(VP); // remove Transpose if row_major in HLSL
    constantBuffer.ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, constantBuffer.GetAddressOf());

    auto submitGridWave = [&](const GameObject &go,
                              const std::vector<BatchKey> &keys,
                              int rows, int cols,
                              float spacingX, float spacingZ,
                              float waveAmplitude, float waveFrequency,
                              bool center = true) {
        using namespace DirectX;

        const XMMATRIX base = go.GetWorldMatrix();

        const float cx = center ? (cols - 1) * 0.5f : 0.0f;
        const float cz = center ? (rows - 1) * 0.5f : 0.0f;

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                float x = (c - cx) * spacingX;
                float z = (r - cz) * spacingZ;

                // Add wave height or other patterns
                float y = sinf((r * cols + c) * waveFrequency) * waveAmplitude;

                XMMATRIX offset = XMMatrixTranslation(x, y, z);
                XMMATRIX world = base * offset;

                XMFLOAT4X4 worldT{};
                XMStoreFloat4x4(&worldT, XMMatrixTranspose(world));
                for (const auto &k: keys)
                    geometry.AddInstance(k, worldT);
            }
        }
    };
    submitGridWave(amogus, amogusKeys, 100, 10, 2.5f, 2.6f, 0.5f, 0.4f);

    GroundCBData data{ /*uvScale*/ {0.2f, 0.2f}, {0,0} };
    D3D11_MAPPED_SUBRESOURCE map{};
    deviceContext->Map(groundCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &map);
    memcpy(map.pData, &data, sizeof(data));
    deviceContext->Unmap(groundCB.Get(), 0);

    // 2) Bind to VS slot b1 (PS doesn’t need it)
    ID3D11Buffer* vsCBs[] = { constantBuffer.Get(), groundCB.Get() }; // b0, b1
    deviceContext->VSSetConstantBuffers(0, 2, vsCBs);

    if (hasGround) {
        DirectX::XMFLOAT4X4 WT{};
        DirectX::XMStoreFloat4x4(&WT,
                                 DirectX::XMMatrixTranspose(DirectX::XMMatrixTranslation(0.0f, -1.0f, 0.0f)));
        geometry.AddInstance(groundKey, WT);
    }
    {
        // gameObject.Draw(VP);
        geometry.RenderAll();
    }
    swapchain->Present(1, NULL);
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
        viewport.Width = windowWidth;
        viewport.Height = windowHeight;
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

    if (!groundVS.Initialize(device, L"../Shaders/shader_vs_plane.cso", layout, numElements))
        return false;

    if (!groundPS.Initialize(device, L"../Shaders/shader_ps_plane.cso"))
        return false;


    return true;
}

bool Graphics::InitializeScene() {
    try {
        HRESULT hr = constantBuffer.Initialize(device.Get(), deviceContext.Get());
        COM_ERROR_IF_FAILED(hr, "Failed to initialize constant buffer.");

        geometry.Initialize(device.Get(), deviceContext.Get());

        std::string filePath = "../Data/Objects/cube_mine/Grass_Block.obj";

        if (!amogus.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer))
            return false;

        // amogus.SetScale(2.5f, 2.5f, 2.5f);
        amogus.SetPosition(0.0f, 0.0f, -10.0f);

        program_.vs = vertexshader.GetShader();
        program_.ps = pixelshader.GetShader();
        program_.il = vertexshader.GetInputLayout();

        amogusKeys = geometry.RegisterModel(amogus.GetModel(), &program_);

        // --- Ground geometry setup ---
        struct GroundVertex {
            DirectX::XMFLOAT3 pos;
            DirectX::XMFLOAT2 uv;
        };

        const float size = 400.0f; // world size of your plane
        GroundVertex groundVerts[4] = {
            {{-size * 0.5f, 0.0f, -size * 0.5f}, {0.0f, 0.0f}},
            {{+size * 0.5f, 0.0f, -size * 0.5f}, {1.0f, 0.0f}},
            {{+size * 0.5f, 0.0f, +size * 0.5f}, {1.0f, 1.0f}},
            {{-size * 0.5f, 0.0f, +size * 0.5f}, {0.0f, 1.0f}},
        };
        uint32_t groundIdx[6] = { 0,2,1, 0,3,2 };
        groundIndexCount = 6;

        // Vertex buffer
        D3D11_BUFFER_DESC vbd = {};
        vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        vbd.ByteWidth = sizeof(groundVerts);
        vbd.Usage = D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA vinit = {groundVerts};
        device->CreateBuffer(&vbd, &vinit, groundVB.GetAddressOf());

        // Index buffer
        D3D11_BUFFER_DESC ibd = {};
        ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;
        ibd.ByteWidth = sizeof(groundIdx);
        ibd.Usage = D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA iinit = {groundIdx};
        device->CreateBuffer(&ibd, &iinit, groundIB.GetAddressOf());

        Microsoft::WRL::ComPtr<ID3D11Resource> texResource;
        hr = DirectX::CreateWICTextureFromFile(
            device.Get(),
            deviceContext.Get(),
            L"../Data/Textures/close-up-marble-textured-tiles.jpg", // your texture path
            texResource.GetAddressOf(),
            groundSRV.GetAddressOf()
        );
        if (FAILED(hr)) {
            ErrorLogger::Log("Failed to load ground texture.");
        }


        D3D11_BUFFER_DESC cbd{};
        cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        cbd.ByteWidth = sizeof(GroundCBData);
        cbd.Usage = D3D11_USAGE_DYNAMIC;
        cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        device->CreateBuffer(&cbd, nullptr, groundCB.GetAddressOf());


        groundProgram.vs = groundVS.GetShader();
        groundProgram.ps = groundPS.GetShader();
        groundProgram.il = groundVS.GetInputLayout();


        groundKey = geometry.RegisterRaw(groundVB.Get(), groundIB.Get(), groundIndexCount,
                                         groundSRV.Get(), &groundProgram);

        hasGround = true;

        // std::vector<BatchKey> archetypes = geometry.RegisterModel(gameObject.GetModel(), &program_);
        // archetypes_.insert(archetypes_.begin(), archetypes.begin(), archetypes.end());

        // if (archetypes_.empty()) {
        //     ErrorLogger::Log("No archetypes produced.");
        //     return false;
        // }

        // filePath = "../Data/Objects/Samples/orange_disktexture.fbx";

        // if (!circle.Initialize(filePath, device.Get(), deviceContext.Get(), constantBuffer))
        //     return false;

        // circle.SetScale(0.8f, 0.8f, 0.8f);
        // circle.SetPosition(0.0f, 0.0f, 10.0f);

        // circleKeys = geometry.RegisterModel(circle.GetModel(), &program_);
        // archetypes_.insert(archetypes_.begin(), archetypes.begin(), archetypes.end());


        camera.SetPosition(0.0f, 5.0f, -5.0f);
        camera.SetProjectionValues(90.0f, static_cast<float>(windowWidth) / static_cast<float>(windowHeight), 0.1f,
                                   1000.0f);

        return true;
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
        return false;
    }
}
