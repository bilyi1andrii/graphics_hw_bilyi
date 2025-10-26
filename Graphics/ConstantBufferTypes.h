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

struct CB_PS_light {
    DX::XMFLOAT3 ambientLightColor;
    float ambientLightStrength;

    DX::XMFLOAT3 dynamicLightColor;
    float dynamicLightStrength;
    DX::XMFLOAT3 dynamicLightPosition;
    float dynamicLightAttenuation_a;
    float dynamicLightAttenuation_b;
    float dynamicLightAttenuation_c;
};

#endif //D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H
