#include "GeometrySystem.h"

bool GeometrySystem::Initialize(ID3D11Device *dev, ID3D11DeviceContext *ctx) {
    device = dev;
    context = ctx;
    instanceCapacity = 256;
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = instanceCapacity * sizeof(InstanceData);
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    HRESULT hr = device->CreateBuffer(&bd, nullptr, instanceBuffer.GetAddressOf());
    return SUCCEEDED(hr);
}

static ID3D11ShaderResourceView *FindDiffuseSRV(Material &mat) {
    for (auto &t: mat.textures) {
        if (t.GetType() == aiTextureType_DIFFUSE) {
            return t.GetTextureResourceView();
        }
    }
    return nullptr;
}

void GeometrySystem::EnsureInstanceBufferCapacity(UINT N) {
    if (N <= instanceCapacity) return;
    instanceCapacity = std::max(N, instanceCapacity * 2);
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.ByteWidth = instanceCapacity * sizeof(InstanceData);
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    instanceBuffer.Reset();
    device->CreateBuffer(&bd, nullptr, instanceBuffer.GetAddressOf());
}

std::vector<BatchKey> GeometrySystem::RegisterModel(const Model &model, ProgramHandle *prog) {
    std::vector<BatchKey> out;
    const auto &ms = model.Meshes();
    out.reserve(ms.size());

    for (const auto &m: ms) {
        // Wrap mesh GPU resources (no copy, just pointers)
        auto mg = std::make_unique<MeshGpu>();
        mg->vb = m.GetVB();
        mg->ib = m.GetIB();
        mg->indexCount = m.GetIndexCount();

        // Build material (copy textures so we have a stable owner)
        auto mat = std::make_unique<Material>();
        mat->textures = m.GetTextures(); // copies ComPtrs (cheap)

        // Keep them in pools so pointers stay valid
        MeshGpu *mgPtr = mg.get();
        Material *matPtr = mat.get();
        meshPool_.push_back(std::move(mg));
        materialPool_.push_back(std::move(mat));

        out.push_back(BatchKey{*prog, mgPtr, matPtr});
    }
    return out;
}

BatchKey GeometrySystem::RegisterCPU(
    ID3D11Device* in_device,
    const MeshCPU& mesh,
    ID3D11ShaderResourceView* albedoSRV,
    ProgramHandle* prog)
{
    auto mg = std::make_unique<MeshGpu>();

    // Build with wrappers (type-safe), then store raw buffers into MeshGpu's ComPtrs
    VertexBuffer<Vertex> tmpVB;
    tmpVB.Initialize(in_device, mesh.vertices.data(),
                     static_cast<UINT>(mesh.vertices.size()));

    IndexBuffer tmpIB;
    tmpIB.Initialize(in_device, mesh.indices.data(),
                     static_cast<UINT>(mesh.indices.size()));

    // Transfer underlying buffers (ComPtr takes its own ref)
    mg->vb = tmpVB.Get();
    mg->ib = tmpIB.Get();
    mg->indexCount = tmpIB.IndexCount();

    // Minimal material
    auto mat = std::make_unique<Material>();
    Texture t;
    t.SetFromSRV(albedoSRV);
    mat->textures.push_back(t);

    meshPool_.push_back(std::move(mg));
    materialPool_.push_back(std::move(mat));

    MeshGpu*  mgPtr  = meshPool_.back().get();
    Material* matPtr = materialPool_.back().get();


    return BatchKey{ *prog, mgPtr, matPtr };
}



void GeometrySystem::AddInstance(const BatchKey &key, const DirectX::XMFLOAT4X4 &world) {
    // find or create a bucket with same key
    for (auto &b: buckets) {
        if (b.key == key) {
            b.instances.push_back({world});
            return;
        }
    }
    BatchBucket b{};
    b.key = key;
    b.instances.push_back({world});
    buckets.push_back(std::move(b));
}


void GeometrySystem::RenderAll(RenderMode render_mode) {
    // 1) Optional: sort buckets for optimal batching (program→mesh→material)
    // 2) Bind sampler once (you already do this in Graphics)
    // 3) For each bucket:
    for (auto &b: buckets) {
        const auto instCount = static_cast<UINT>(b.instances.size());
        if (instCount == 0) continue;

        // Update per-draw constants (e.g., viewProj, maybe material factors)
        // Your existing CB_VS_vertexshader: set VP; world per-instance

        // Upload instance buffer
        EnsureInstanceBufferCapacity(instCount);
        D3D11_MAPPED_SUBRESOURCE map{};
        context->Map(instanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &map);
        memcpy(map.pData, b.instances.data(), sizeof(InstanceData) * instCount);
        context->Unmap(instanceBuffer.Get(), 0);

        UINT strides[2] = {sizeof(Vertex), sizeof(InstanceData)};
        UINT offsets[2] = {0, 0};
        ID3D11Buffer *vbs[2] = {b.key.mesh->vb.Get(), instanceBuffer.Get()};
        context->IASetVertexBuffers(0, 2, vbs, strides, offsets);
        context->IASetIndexBuffer(b.key.mesh->ib.Get(), DXGI_FORMAT_R32_UINT, 0);

        // VS/PS program
        context->VSSetShader(b.key.program.vs, nullptr, 0);
        context->IASetInputLayout(b.key.program.il);
        context->PSSetShader(b.key.program.ps, nullptr, 0);

        {
            ID3D11ShaderResourceView *srv0 = FindDiffuseSRV(*b.key.material);
            if (srv0) {
                context->PSSetShaderResources(0, 1, &srv0);
            } else {
                // Optional: unbind to avoid using a previous SRV
                ID3D11ShaderResourceView *nullSRV = nullptr;
                context->PSSetShaderResources(0, 1, &nullSRV);
            }
        }


        // Draw instanced
        context->DrawIndexedInstanced(b.key.mesh->indexCount, instCount, 0, 0, 0);
    }

    // 4) Clear instances for next frame
    for (auto &b: buckets) b.instances.clear();
}
