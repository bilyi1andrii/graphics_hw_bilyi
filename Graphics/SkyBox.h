#ifndef MY_ENGINE_SKYBOX_H
#define MY_ENGINE_SKYBOX_H

#include <wrl.h>
#include <d3d11.h>
#include <string>
#include "Vertex.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"

class SkyBox {
public:
    bool Initialize(ID3D11Device *device,
         ID3D11DeviceContext* context,
         const std::wstring (&files)[6]);

    HRESULT CreateCubemapFromFiles(const std::wstring (&files)[6], ID3D11ShaderResourceView** outSRV);

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> cubeSRV;
    VertexBuffer<SkyVertex> vb;
    IndexBuffer ib;

private:
    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *deviceContext = nullptr;
};


#endif //MY_ENGINE_SKYBOX_H