#ifndef D3D11_TUTORIAL_VERTEX_H
#define D3D11_TUTORIAL_VERTEX_H
#include <DirectXMath.h>

struct Vertex
{
    Vertex() {}
    Vertex(float x, float y, float z, float r, float g, float b)
        : pos(x, y, z), color(r, g, b) {}

    DirectX::XMFLOAT3 pos;
    DirectX::XMFLOAT3 color;
};

#endif //D3D11_TUTORIAL_VERTEX_H