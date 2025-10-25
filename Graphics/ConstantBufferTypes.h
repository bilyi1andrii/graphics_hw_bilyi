#ifndef D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H
#define D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H

#include <DirectXMath.h>
namespace DX = DirectX;

struct CB_VS_vertexshader {
    DX::XMMATRIX mat;
};

struct ObjectCB {
    DX::XMFLOAT4X4 world;
};

#endif //D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H
