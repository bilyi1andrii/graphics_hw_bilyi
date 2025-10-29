#ifndef MY_ENGINE_INSTANCEBUFFER_H
#define MY_ENGINE_INSTANCEBUFFER_H
#include <wrl/client.h>
#include <d3d11.h>

template<class T>
class InstanceBuffer {
    Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
    UINT stride = sizeof(T);
    UINT capacity = 0;

public:
    InstanceBuffer() = default;
    InstanceBuffer(const InstanceBuffer &rhs) = default;
    InstanceBuffer &operator=(const InstanceBuffer &a) = default;

    ID3D11Buffer *Get() const {
        return buffer.Get();
    }

    ID3D11Buffer *const*GetAddressOf() const {
        return buffer.GetAddressOf();
    }

    UINT Stride() const {
        return stride;
    }

    const UINT *StridePtr() const {
        return &stride;
    }

    UINT Capacity() const {
        return capacity;
    }

    void Reset() {
        buffer.Reset();
        capacity = 0;
    }

    HRESULT Initialize(ID3D11Device *device, UINT initialCapacity = 256) {
        Reset();
        capacity = std::max<UINT>(1, initialCapacity);

        D3D11_BUFFER_DESC instanceBD{};
        instanceBD.Usage = D3D11_USAGE_DYNAMIC;
        instanceBD.ByteWidth = capacity * stride;
        instanceBD.BindFlags = D3D11_BIND_VERTEX_BUFFER;
        instanceBD.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        return device->CreateBuffer(&instanceBD, nullptr, buffer.GetAddressOf());
    }

    HRESULT EnsureCapacity(ID3D11Device *device, UINT N) {
        if (N <= capacity) return S_OK;
        const UINT newCapacity = std::max(N, capacity ? capacity * 2: 256);
        return Initialize(device, newCapacity);
    }

    HRESULT Update(ID3D11DeviceContext *context, const T* data, UINT count) {
        if (!buffer) return E_FAIL;
        if (count == 0) return S_OK;

        D3D11_MAPPED_SUBRESOURCE map{};
        HRESULT hr = context->Map(buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &map);
        if (FAILED(hr)) return hr;

        const size_t bytes = static_cast<size_t>(count) * stride;
        std::memcpy(map.pData, data, bytes);
        context->Unmap(buffer.Get(), 0);
        return S_OK;
    }

};

#endif //MY_ENGINE_INSTANCEBUFFER_H