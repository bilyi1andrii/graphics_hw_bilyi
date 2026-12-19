#include "GeometrySystem.h"


void GeometrySystem::submitGridDynamic(RenderMode path, const GameObject &go, const std::vector<BatchKey> &keys,
                                       int rows, int cols, float spacingX, float spacingZ) {
    submitGridDynamic(path, go.GetWorldMatrix(), keys, rows, cols, spacingX, spacingZ);
}

void GeometrySystem::submitGridDynamic(RenderMode path, DX::FXMMATRIX base, const std::vector<BatchKey> &keys,
                                       int rows, int cols, float spacingX, float spacingZ) {
    submitGrid(base, keys, rows, cols, spacingX, spacingZ,
               [&](const BatchKey &k, const DX::XMFLOAT4X4 &w) { AddObject(path, ObjectType::Dynamic, k, w); });
}

void GeometrySystem::submitGridStatic(RenderMode path, const GameObject &go, const std::vector<BatchKey> &keys,
                                      int rows, int cols, float spacingX, float spacingZ) {
    submitGrid(go.GetWorldMatrix(), keys, rows, cols, spacingX, spacingZ,
               [&](const BatchKey &k, const DX::XMFLOAT4X4 &w) { AddObject(path, ObjectType::Static, k, w); });
}

bool GeometrySystem::Initialize(ID3D11Device *dev, ID3D11DeviceContext *ctx) {
    device = dev;
    deviceContext = ctx;
    try {
        HRESULT hr = instanceBuffer.Initialize(device);
        COM_ERROR_IF_FAILED(hr, "Failed to initialize instance buffer.");

        hr = objectCB.Initialize(device, deviceContext);
        COM_ERROR_IF_FAILED(hr, "Failed to initialize constant buffer for object.");

        hr = materialCB.Initialize(device, deviceContext);
        COM_ERROR_IF_FAILED(hr, "Failed to initialize material CB.");

        hr = pbrMaterialCB.Initialize(device, deviceContext);
        COM_ERROR_IF_FAILED(hr, "Failed to initialize pbr material CB.");
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
        return false;
    }

    return true;
}

ID3D11ShaderResourceView *GeometrySystem::findTexture(Material &mat, aiTextureType type) {
    for (auto &t: mat.textures)
        if (t.GetType() == type)
            return t.GetTextureResourceView();
    return nullptr;
}


std::vector<BatchKey> GeometrySystem::RegisterModel(const Model &model) {
    std::vector<BatchKey> out;
    const auto &ms = model.Meshes();
    out.reserve(ms.size());

    for (const auto &m: ms) {
        auto mesh = makeMesh();
        mesh->vb = m.GetVB();
        mesh->ib = m.GetIB();
        mesh->indexCount = m.GetIndexCount();
        mesh->transformMatrix = m.GetTransformMatrix();

        auto mat = makeMat();
        mat->textures = m.GetTextures();
        mat->opacity = m.GetOpacity();
        mat->gltf = m.GetMaterial();

        out.push_back(BatchKey{mesh, mat});
    }
    return out;
}

void GeometrySystem::assignShadingModel(const std::vector<BatchKey> &keys, ShadingModel shadingModel) {
    for (auto &k: keys) {
        k.material->shadingModel = shadingModel;
    }
}


BatchBucket &GeometrySystem::getOrCreate(std::vector<BatchBucket> &list, const BatchKey &key) {
    // consecutive adds usually go to the same bucket
    if (!list.empty() && list.back().key == key) return list.back();
    for (auto &b: list) {
        if (b.key == key) return b;
    }
    std::vector<InstanceData> instances;
    if (!spareInstances.empty()) {
        instances = std::move(spareInstances.back());
        spareInstances.pop_back();
    }
    list.push_back(BatchBucket{key, std::move(instances)});
    return list.back();
}

void GeometrySystem::AddObject(RenderMode mode, ObjectType obj_type, const BatchKey &key,
                               const DirectX::XMFLOAT4X4 &world) {
    ShadingModel sm = key.material->shadingModel;
    auto &list = bucketsFor(mode, obj_type, sm);
    auto &bucket = getOrCreate(list, key);
    bucket.instances.push_back({world});
}

void GeometrySystem::AddDynamic(RenderMode p, const BatchKey &k, const DX::XMFLOAT4X4 &w) {
    AddObject(p, ObjectType::Dynamic, k, w);
}

void GeometrySystem::AddStatic(RenderMode p, const BatchKey &k, const DX::XMFLOAT4X4 &w) {
    AddObject(p, ObjectType::Static, k, w);
}

void GeometrySystem::clearDynamic() {
    recycleBuckets(bucketsInstancedDynamic);
    recycleBuckets(bucketsNonInstancedDynamic);
}

// Keeps the buckets' instance vectors (and their capacity) for next frame's buckets instead of freeing them.
void GeometrySystem::recycleBuckets(BucketArray &arr) {
    for (auto &list: arr) {
        for (auto bucket = list.rbegin(); bucket != list.rend(); ++bucket) {
            bucket->instances.clear();
            spareInstances.push_back(std::move(bucket->instances));
        }
        list.clear();
    }
}


void GeometrySystem::Render(RenderMode mode, Program &program, ShadingModel sm, const MaterialPred &pred) {
    ObjectType obj_types[2] = {ObjectType::Static, ObjectType::Dynamic};
    program.Bind(deviceContext);

    for (auto obj_type: obj_types) {
        auto &buckets = bucketsFor(mode, obj_type, sm);
        for (auto &bucket: buckets) {
            auto &key = bucket.key;
            if (pred && !pred(*key.material))
                continue;

            const UINT stride = sizeof(Vertex);
            const UINT offset = 0;
            ID3D11Buffer *vb = key.mesh->vb.Get();
            deviceContext->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
            deviceContext->IASetIndexBuffer(key.mesh->ib.Get(), DXGI_FORMAT_R32_UINT, 0);
            deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

            if (sm == ShadingModel::PBR) {
                auto *albedoTex = findTexture(*key.material, aiTextureType_DIFFUSE); // or BASE_COLOR
                auto *metallicTex = findTexture(*key.material, aiTextureType_METALNESS);
                auto *roughTex = findTexture(*key.material, aiTextureType_DIFFUSE_ROUGHNESS);
                auto *aoTex = findTexture(*key.material, aiTextureType_AMBIENT_OCCLUSION);
                auto *normalTex = findTexture(*key.material, aiTextureType_NORMALS);

                deviceContext->PSSetShaderResources(0, 1, &albedoTex);
                deviceContext->PSSetShaderResources(2, 1, &metallicTex);
                deviceContext->PSSetShaderResources(3, 1, &roughTex);
                deviceContext->PSSetShaderResources(4, 1, &aoTex);
                deviceContext->PSSetShaderResources(5, 1, &normalTex);

                pbrMaterialCB.data.metallic = key.material->metallicFactor;
                pbrMaterialCB.data.roughness = key.material->roughnessFactor;
                pbrMaterialCB.data.ao = key.material->aoFactor;
                pbrMaterialCB.data.packedMetallicRoughness = key.material->gltf.packedMetallicRoughness ? 1u : 0u;
                pbrMaterialCB.data.alphaCutoff = key.material->gltf.alphaCutoff;

                pbrMaterialCB.ApplyChanges();
                deviceContext->PSSetConstantBuffers(1, 1, pbrMaterialCB.GetAddressOf());
            } else if (sm == ShadingModel::Blinn) {
                ID3D11ShaderResourceView *srv0 = findTexture(*key.material, aiTextureType_DIFFUSE);
                if (srv0)
                    deviceContext->PSSetShaderResources(0, 1, &srv0);
                else {
                    ID3D11ShaderResourceView *nullSRV = nullptr;
                    deviceContext->PSSetShaderResources(0, 1, &nullSRV);
                }
            } else if (sm == ShadingModel::EmissiveOnly) {
                materialCB.data.emissiveColor = key.material->emissiveColor;
                materialCB.data.emissiveStrength = key.material->emissiveStrength;
                materialCB.ApplyChanges();
                deviceContext->PSSetConstantBuffers(1, 1, materialCB.GetAddressOf());
            }
            if (mode == RenderMode::Instanced) {
                const UINT instCount = static_cast<UINT>(bucket.instances.size());
                if (instCount == 0) continue;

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
                ID3D11Buffer *nullVB = nullptr;
                UINT zero = 0;
                deviceContext->IASetVertexBuffers(1, 1, &nullVB, &zero, &zero);

                for (const auto &inst: bucket.instances) {
                    objectCB.data.world = inst.world;
                    objectCB.ApplyChanges();
                    deviceContext->VSSetConstantBuffers(1, 1, objectCB.GetAddressOf()); // b1
                    deviceContext->DrawIndexed(key.mesh->indexCount, 0, 0);
                }
            }
        }
    }
}


static float distSq(const DX::XMFLOAT3 &a, const DX::XMFLOAT3 &b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}


void GeometrySystem::AddTransparent(const BatchKey &key,
                                    const DX::XMFLOAT4X4 &world) {
    TransparentItem t{};
    t.key = key;
    t.instance.world = world;
    transparentNonInstanced.push_back(t);
}

void GeometrySystem::submitSingle(const std::vector<BatchKey> &keys, const GameObject &go) {
    DX::XMFLOAT4X4 worldT{};

    for (auto &k: keys) {
        DX::XMMATRIX world = k.mesh->transformMatrix * go.GetWorldMatrix();

        XMStoreFloat4x4(&worldT, DX::XMMatrixTranspose(world));

        if (k.material->opacity < 1.0f)
            AddTransparent(k, worldT);
        else
            AddStatic(RenderMode::NonInstanced, k, worldT);
    }
}

void GeometrySystem::RenderTransparent(const DX::XMFLOAT3 &cameraPos, Program &program) {
    if (transparentNonInstanced.empty())
        return;

    std::sort(transparentNonInstanced.begin(), transparentNonInstanced.end(),
              [&](const TransparentItem &a, const TransparentItem &b) {
                  DX::XMFLOAT4X4 worldA = a.instance.world;
                  DX::XMFLOAT3 translationA(worldA._14, worldA._24, worldA._34);
                  DX::XMFLOAT4X4 worldB = b.instance.world;
                  DX::XMFLOAT3 translationB(worldB._14, worldB._24, worldB._34);
                  return distSq(translationA, cameraPos) > distSq(translationB, cameraPos);
              });

    program.Bind(deviceContext);

    for (auto &t: transparentNonInstanced) {
        auto &key = t.key;

        const UINT stride = sizeof(Vertex);
        const UINT offset = 0;
        ID3D11Buffer *vb = key.mesh->vb.Get();
        deviceContext->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
        deviceContext->IASetIndexBuffer(key.mesh->ib.Get(), DXGI_FORMAT_R32_UINT, 0);
        deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        auto *srv0 = findTexture(*key.material, aiTextureType_DIFFUSE);
        if (srv0)
            deviceContext->PSSetShaderResources(0, 1, &srv0);
        else {
            ID3D11ShaderResourceView *nullSRV = nullptr;
            deviceContext->PSSetShaderResources(0, 1, &nullSRV);
        }

        objectCB.data.world = t.instance.world;
        objectCB.ApplyChanges();
        deviceContext->VSSetConstantBuffers(1, 1, objectCB.GetAddressOf());


        materialCB.data.opacity = key.material->opacity;
        materialCB.ApplyChanges();
        deviceContext->PSSetConstantBuffers(1, 1, materialCB.GetAddressOf());

        deviceContext->DrawIndexed(key.mesh->indexCount, 0, 0);
    }
}
