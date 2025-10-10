#ifndef D3D11_TUTORIAL_VERTEX_H
#define D3D11_TUTORIAL_VERTEX_H
#include <DirectXMath.h>

struct Vertex {
    Vertex() {
    }

    Vertex(float x, float y, float z, float u, float v)
        : pos(x, y, z), texCoord(u, v) {
    }

    DirectX::XMFLOAT3 pos;
    DirectX::XMFLOAT2 texCoord;
};

#endif //D3D11_TUTORIAL_VERTEX_H
