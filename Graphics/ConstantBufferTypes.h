#ifndef D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H
#define D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H

#define MAX_DIR_LIGHTS 4
#define MAX_POINT_LIGHTS 8
#define MAX_SPOT_LIGHTS 4

#include <DirectXMath.h>
namespace DX = DirectX;

struct CB_VS_vertexshader {
    DX::XMMATRIX mat;
};

struct ObjectCB {
    DX::XMFLOAT4X4 world;
};

struct CB_PS_lighting {
    DX::XMFLOAT3 ambientColor;
    float ambientStrength;
    UINT dirLightCount;
    UINT pointLightCount;
    UINT spotLightCount;
    float cbframe_pad;
};

struct DirectionalLightGPU {
    DX::XMFLOAT3 dir;
    float strength;
    DX::XMFLOAT3 color;
    float pad0;
};

struct PointLightGPU {
    DX::XMFLOAT3 position;
    float strength;
    DX::XMFLOAT3 color;
    float pad0;
    DX::XMFLOAT3 atten;
    float pad1;
};

struct SpotLightGPU {
    DX::XMFLOAT3 position;
    float strength;
    DX::XMFLOAT3 direction;
    float innerCos;
    DX::XMFLOAT3 color;
    float outerCos;
    DX::XMFLOAT3 atten;
    float pad0;
};

struct CB_PS_DirectionalLights {
    DirectionalLightGPU lights[MAX_DIR_LIGHTS];
};

struct CB_PS_PointLights {
    PointLightGPU lights[MAX_POINT_LIGHTS];
};

struct CB_PS_SpotLights {
    SpotLightGPU lights[MAX_SPOT_LIGHTS];
};


#endif //D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H
