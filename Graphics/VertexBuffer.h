#ifndef D3D11_TUTORIAL_VERTEXBUFFER_H
#define D3D11_TUTORIAL_VERTEXBUFFER_H

#include <d3d11.h>
#include <memory>
#include <wrl/client.h>

template<class T>
class VertexBuffer {
    Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
    UINT stride = sizeof(T);
    UINT vertexCount = 0;

public:
    VertexBuffer() = default;

    VertexBuffer(const VertexBuffer<T> &rhs) {
        buffer = rhs.buffer;
        vertexCount = rhs.vertexCount;
        stride = rhs.stride;
    }

    VertexBuffer<T> &operator=(const VertexBuffer<T> &a) {
        buffer = a.buffer;
        vertexCount = a.vertexCount;
        stride = a.stride;
        return *this;
    }

    [[nodiscard]] ID3D11Buffer *Get() const {
        return buffer.Get();
    }

    [[nodiscard]] ID3D11Buffer *const*GetAddressOf() const {
        return buffer.GetAddressOf();
    }

    [[nodiscard]] UINT VertexCount() const {
        return vertexCount;
    }

    [[nodiscard]] UINT Stride() const {
        return stride;
    }

    [[nodiscard]] const UINT *StridePtr() const {
        return &stride;
    }

    HRESULT Initialize(ID3D11Device *device, const T *data, UINT in_vertexCount) {
        if (buffer.Get() != nullptr)
            buffer.Reset();

        vertexCount = in_vertexCount;

        D3D11_BUFFER_DESC vertexBufferDesc;
        ZeroMemory(&vertexBufferDesc, sizeof(vertexBufferDesc));

        vertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
        vertexBufferDesc.ByteWidth = stride * vertexCount;
        vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        vertexBufferDesc.CPUAccessFlags = 0;
        vertexBufferDesc.MiscFlags = 0;

        D3D11_SUBRESOURCE_DATA vertexBufferData;
        ZeroMemory(&vertexBufferData, sizeof(vertexBufferData));
        vertexBufferData.pSysMem = data;

        HRESULT hr = device->CreateBuffer(&vertexBufferDesc, &vertexBufferData, buffer.GetAddressOf());
        return hr;
    }
};


#endif //D3D11_TUTORIAL_VERTEXBUFFER_H
