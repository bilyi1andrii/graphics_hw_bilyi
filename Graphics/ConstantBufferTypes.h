#ifndef D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H
#define D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H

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

struct CB_PS_CameraPosition {
    DX::XMFLOAT3 position;
    float pad0;
};

struct CB_PS_lighting {
    DX::XMFLOAT3 ambientColor;
    float ambientStrength;
    UINT pointLightCount;
    UINT spotLightCount;
    float shininess;
    float pad0;
    DX::XMFLOAT3 specularColor;
    float pad1;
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

struct CB_PS_DirectionalLight {
    DX::XMFLOAT3 dirDirection;
    float dirStrength;
    DX::XMFLOAT3 dirColor;
    float pad0;
};

struct CB_PS_PointLights {
    PointLightGPU lights[MAX_POINT_LIGHTS];
};

struct CB_PS_SpotLights {
    SpotLightGPU lights[MAX_SPOT_LIGHTS];
};

struct CB_PS_Material {
    DX::XMFLOAT3 emissiveColor {0, 0, 0};
    float emissiveStrength = 0.0f;
};

struct CB_PS_ShadowSettings {
    UINT ShadowMode;
    float DepthBias;
    float SlopeBiasFactor;
    float pad7;
};

struct CB_PS_LightVP {
    DX::XMMATRIX mat;
    DX::XMFLOAT2 shadowTexelSize;
    DX::XMFLOAT2 pad;
};


#endif //D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H
