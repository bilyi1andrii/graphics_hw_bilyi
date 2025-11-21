#ifndef D3D11_TUTORIAL_VERTEX_H
#define D3D11_TUTORIAL_VERTEX_H
#include <DirectXMath.h>

namespace DX = DirectX;

struct Vertex {
    Vertex() {
    }

    Vertex(float x, float y, float z, float u, float v, float nx, float ny, float nz)
        : pos(x, y, z), texCoord(u, v), normal(nx, ny, nz) {
    }

    DX::XMFLOAT3 pos;
    DX::XMFLOAT2 texCoord;
    DX::XMFLOAT3 normal;
};

struct SkyVertex {
    DX::XMFLOAT3 pos;
};

#endif //D3D11_TUTORIAL_VERTEX_H
