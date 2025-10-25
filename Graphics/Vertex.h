#ifndef D3D11_TUTORIAL_VERTEX_H
#define D3D11_TUTORIAL_VERTEX_H
#include <DirectXMath.h>

struct Vertex {
    Vertex() {
    }

    Vertex(float x, float y, float z, float u, float v, float nx, float ny, float nz)
        : pos(x, y, z), texCoord(u, v), normal(nx, ny, nz) {
    }

    DirectX::XMFLOAT3 pos;
    DirectX::XMFLOAT2 texCoord;
    DirectX::XMFLOAT3 normal;
};

#endif //D3D11_TUTORIAL_VERTEX_H
