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


    D3D11_BUFFER_DESC cbd{};
    cbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbd.ByteWidth = sizeof(DirectX::XMFLOAT4X4);
    cbd.Usage = D3D11_USAGE_DYNAMIC;
    cbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    device->CreateBuffer(&cbd, nullptr, objectCB.GetAddressOf());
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
        auto mg = std::make_unique<MeshGpu>();
        mg->vb = m.GetVB();
        mg->ib = m.GetIB();
        mg->indexCount = m.GetIndexCount();

        auto mat = std::make_unique<Material>();
        mat->textures = m.GetTextures();

        MeshGpu *mgPtr = mg.get();
        Material *matPtr = mat.get();
        meshPool_.push_back(std::move(mg));
        materialPool_.push_back(std::move(mat));

        out.push_back(BatchKey{*prog, mgPtr, matPtr});
    }
    return out;
}

BatchKey GeometrySystem::RegisterCPU(
    ID3D11Device *in_device,
    const MeshCPU &mesh,
    ID3D11ShaderResourceView *albedoSRV,
    ProgramHandle *prog) {
    auto mg = std::make_unique<MeshGpu>();

    VertexBuffer<Vertex> tmpVB;
    tmpVB.Initialize(in_device, mesh.vertices.data(),
                     static_cast<UINT>(mesh.vertices.size()));

    IndexBuffer tmpIB;
    tmpIB.Initialize(in_device, mesh.indices.data(),
                     static_cast<UINT>(mesh.indices.size()));

    mg->vb = tmpVB.Get();
    mg->ib = tmpIB.Get();
    mg->indexCount = tmpIB.IndexCount();

    auto mat = std::make_unique<Material>();
    Texture t;
    t.SetFromSRV(albedoSRV);
    mat->textures.push_back(t);

    meshPool_.push_back(std::move(mg));
    materialPool_.push_back(std::move(mat));

    MeshGpu *mgPtr = meshPool_.back().get();
    Material *matPtr = materialPool_.back().get();


    return BatchKey{*prog, mgPtr, matPtr};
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


void GeometrySystem::RenderAll(RenderMode mode) {
    for (auto &bucket: buckets) {
        auto &key = bucket.key;

        const ProgramHandle &prog = (mode == RenderMode::Instanced)
                                        ? bucket.key.program // instanced path uses the per-bucket program
                                        : nonInstancedProgram_; // non-instanced path uses the injected program

        context->IASetInputLayout(prog.il);
        context->VSSetShader(prog.vs, nullptr, 0);
        context->PSSetShader(bucket.key.program.ps, nullptr, 0);

        const UINT stride = sizeof(Vertex);
        const UINT offset = 0;
        ID3D11Buffer *vb = key.mesh->vb.Get();
        context->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
        context->IASetIndexBuffer(key.mesh->ib.Get(), DXGI_FORMAT_R32_UINT, 0);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        ID3D11ShaderResourceView *srv0 = FindDiffuseSRV(*bucket.key.material);
        if (srv0) {
            context->PSSetShaderResources(0, 1, &srv0);
        } else {
            ID3D11ShaderResourceView *nullSRV = nullptr;
            context->PSSetShaderResources(0, 1, &nullSRV);
        }

        if (mode == RenderMode::Instanced) {
            EnsureInstanceBufferCapacity((UINT) bucket.instances.size());
            D3D11_MAPPED_SUBRESOURCE map{};
            context->Map(instanceBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &map);
            memcpy(map.pData, bucket.instances.data(),
                   bucket.instances.size() * sizeof(InstanceData));
            context->Unmap(instanceBuffer.Get(), 0);

            UINT instStride = sizeof(InstanceData);
            UINT instOffset = 0;
            ID3D11Buffer *instVB = instanceBuffer.Get();
            context->IASetVertexBuffers(1, 1, &instVB, &instStride, &instOffset);

            context->DrawIndexedInstanced(
                key.mesh->indexCount,
                (UINT) bucket.instances.size(),
                0, 0, 0);
        } else {
            ID3D11Buffer *nullVB = nullptr;
            UINT zero = 0;
            context->IASetVertexBuffers(1, 1, &nullVB, &zero, &zero);
            // Non-instanced: per-instance draw with ObjectCB (b1)
            for (const auto &inst: bucket.instances) {
                D3D11_MAPPED_SUBRESOURCE map{};
                context->Map(objectCB.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &map);
                memcpy(map.pData, &inst.world, sizeof(inst.world));
                context->Unmap(objectCB.Get(), 0);

                ID3D11Buffer *cbs[] = {objectCB.Get()};
                context->VSSetConstantBuffers(1, 1, cbs); // b1

                context->DrawIndexed(key.mesh->indexCount, 0, 0);
            }
        }
    }

    for (auto &b: buckets) b.instances.clear();
}
