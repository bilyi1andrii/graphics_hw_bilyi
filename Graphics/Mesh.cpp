#include "Mesh.h"


Mesh::Mesh(ID3D11Device *device, ID3D11DeviceContext *in_deviceContext, std::vector<Vertex> &vertices,
           std::vector<DWORD> &indices, std::vector<Texture> &in_textures) {
    deviceContext = in_deviceContext;
    textures = in_textures;

    HRESULT hr = vertexbuffer.Initialize(device, vertices.data(), vertices.size());
    COM_ERROR_IF_FAILED(hr, "Failed to initialize vertex buffer for mesh.");

    hr = indexbuffer.Initialize(device, indices.data(), indices.size());
    COM_ERROR_IF_FAILED(hr, "Failed to initialize index buffer for mesh.");
}

Mesh::Mesh(const Mesh &mesh) {
    deviceContext = mesh.deviceContext;
    indexbuffer = mesh.indexbuffer;
    vertexbuffer = mesh.vertexbuffer;
    textures = mesh.textures;
}

void Mesh::Draw() {
    UINT offset = 0;

    for (int i = 0; i < textures.size(); i++) {
        if (textures[i].GetType() == aiTextureType::aiTextureType_DIFFUSE) {
            deviceContext->PSSetShaderResources(0, 1, textures[i].GetTextureResourceViewAddress());
            break;
        }
    }

    deviceContext->IASetVertexBuffers(0, 1, vertexbuffer.GetAddressOf(), vertexbuffer.StridePtr(),
                                            &offset);
    deviceContext->IASetIndexBuffer(indexbuffer.Get(), DXGI_FORMAT::DXGI_FORMAT_R32_UINT, 0);
    deviceContext->DrawIndexed(indexbuffer.IndexCount(), 0, 0);
}

