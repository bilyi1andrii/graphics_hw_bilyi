#include "GeometrySystem.h"

void GeometrySystem::submitGrid(const GameObject &go, const std::vector<BatchKey> &keys,
                                std::vector<BatchBucket> &buckets, int rows, int cols,
                                float spacingX, float spacingZ) {
    const DX::XMMATRIX base = go.GetWorldMatrix();

    const float cx = (static_cast<float>(cols) - 1) * 0.5f;
    const float cz = (static_cast<float>(rows) - 1) * 0.5f;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            float x = (static_cast<float>(c) - cx) * spacingX;
            float z = (static_cast<float>(r) - cz) * spacingZ;

            DX::XMMATRIX offset = DX::XMMatrixTranslation(x, 0.0f, z);
            DX::XMMATRIX world = base * offset;

            DX::XMFLOAT4X4 worldT{};
            for (const auto &k: keys) {
                XMStoreFloat4x4(&worldT, XMMatrixTranspose(k.mesh->transformMatrix * world));
                AddInstance(k, worldT, buckets);
            }
        }
    }
}

bool GeometrySystem::Initialize(ID3D11Device *dev, ID3D11DeviceContext *ctx) {
    device = dev;
    deviceContext = ctx;
    try {
        HRESULT hr = instanceBuffer.Initialize(device);
        COM_ERROR_IF_FAILED(hr, "Failed to initialize instance buffer.");

        hr = objectCB.Initialize(device, deviceContext);
        COM_ERROR_IF_FAILED(hr, "Failed to initialize constant buffer for object.");
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
        return false;
    }

    return true;
}

static ID3D11ShaderResourceView *FindDiffuseSRV(Material &mat) {
    for (auto &t: mat.textures) {
        if (t.GetType() == aiTextureType_DIFFUSE) {
            return t.GetTextureResourceView();
        }
    }
    return nullptr;
}

std::vector<BatchKey> GeometrySystem::RegisterModel(const Model &model, ProgramHandle *prog) {
    std::vector<BatchKey> out;
    const auto &ms = model.Meshes();
    out.reserve(ms.size());

    for (const auto &m: ms) {
        auto mesh = std::make_shared<MeshGpu>();
        mesh->vb = m.GetVB();
        mesh->ib = m.GetIB();
        mesh->indexCount = m.GetIndexCount();
        mesh->transformMatrix = m.GetTransformMatrix();

        auto mat = std::make_shared<Material>();
        mat->textures = m.GetTextures();

        out.push_back(BatchKey{*prog, mesh, mat});
    }
    return out;
}

BatchKey GeometrySystem::RegisterCPU(
    ID3D11Device *in_device,
    const MeshCPU &meshCPU,
    ID3D11ShaderResourceView *albedoSRV,
    ProgramHandle *prog) {
    auto mesh = std::make_shared<MeshGpu>();
    VertexBuffer<Vertex> tmpVB;
    tmpVB.Initialize(in_device, meshCPU.vertices.data(), (UINT) meshCPU.vertices.size());
    IndexBuffer tmpIB;
    tmpIB.Initialize(in_device, meshCPU.indices.data(), (UINT) meshCPU.indices.size());

    mesh->vb = tmpVB.Get();
    mesh->ib = tmpIB.Get();
    mesh->indexCount = tmpIB.IndexCount();

    auto mat = std::make_shared<Material>();
    Texture t;
    t.SetFromSRV(albedoSRV);
    mat->textures.push_back(t);

    return BatchKey{*prog, mesh, mat};
}


void GeometrySystem::AddInstance(const BatchKey &key, const DirectX::XMFLOAT4X4 &world,
                                 std::vector<BatchBucket> &buckets) {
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


void GeometrySystem::RenderAll(std::vector<BatchBucket> &buckets, RenderMode mode) {
    ProgramHandle prog = buckets[0].key.program;
    deviceContext->IASetInputLayout(prog.il);
    deviceContext->VSSetShader(prog.vs, nullptr, 0);
    deviceContext->PSSetShader(prog.ps, nullptr, 0);
    for (auto &bucket: buckets) {
        auto &key = bucket.key;

        const UINT stride = sizeof(Vertex);
        const UINT offset = 0;
        ID3D11Buffer *vb = key.mesh->vb.Get();
        deviceContext->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
        deviceContext->IASetIndexBuffer(key.mesh->ib.Get(), DXGI_FORMAT_R32_UINT, 0);

        ID3D11ShaderResourceView *srv0 = FindDiffuseSRV(*bucket.key.material);
        if (srv0)
            deviceContext->PSSetShaderResources(0, 1, &srv0);

        if (mode == RenderMode::Instanced) {
            const UINT instCount = static_cast<UINT>(bucket.instances.size());
            instanceBuffer.EnsureCapacity(device, instCount);
            instanceBuffer.Update(deviceContext, bucket.instances.data(), instCount);
            UINT instOffset = 0;
            deviceContext->IASetVertexBuffers(1, 1, instanceBuffer.GetAddressOf(), instanceBuffer.StridePtr(),
                                              &instOffset);

            deviceContext->DrawIndexedInstanced(
                key.mesh->indexCount,
                instCount,
                0, 0, 0);
        } else {
            for (const auto &inst: bucket.instances) {
                objectCB.data.world = inst.world;
                objectCB.ApplyChanges();
                deviceContext->VSSetConstantBuffers(1, 1, objectCB.GetAddressOf()); // b1

                deviceContext->DrawIndexed(key.mesh->indexCount, 0, 0);
            }
        }
    }

    for (auto &b: buckets) b.instances.clear();
}
