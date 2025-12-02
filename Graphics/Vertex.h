#ifndef D3D11_TUTORIAL_VERTEX_H
#define D3D11_TUTORIAL_VERTEX_H
#include <DirectXMath.h>

namespace DX = DirectX;

struct Vertex {
    DX::XMFLOAT3 pos;
    DX::XMFLOAT2 texCoord;
    DX::XMFLOAT3 normal;
    DX::XMFLOAT3 tangent;
};

struct SkyVertex {
    DX::XMFLOAT3 pos;
};

#endif //D3D11_TUTORIAL_VERTEX_H
