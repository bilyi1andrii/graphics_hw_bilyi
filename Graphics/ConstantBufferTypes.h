#ifndef D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H
#define D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H

#define MAX_POINT_LIGHTS 8
#define MAX_SPOT_LIGHTS 4

#include <DirectXMath.h>
namespace DX = DirectX;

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

struct CB_VS_vertexshader {
    DX::XMMATRIX mat;
};

struct ObjectCB {
    DX::XMFLOAT4X4 world;
};


struct CB_PS_Light {
    DX::XMFLOAT3 ambientColor;
    float ambientStrength;

    UINT pointLightCount;
    UINT spotLightCount;
    float shininess;
    float pad0;

    DX::XMFLOAT3 specularColor;
    float pad1;

    DX::XMFLOAT3 dirDirection;
    float dirStrength;

    DX::XMFLOAT3 dirColor;
    float pad2;

    PointLightGPU pointLights[MAX_POINT_LIGHTS];

    SpotLightGPU spotLights[MAX_SPOT_LIGHTS];


    DX::XMFLOAT3 cameraPosition;

};


struct CB_PS_Material {
    DX::XMFLOAT3 emissiveColor {0, 0, 0};
    float emissiveStrength = 0.0f;
    float opacity = 1.0f;
};

struct CB_PS_PBRMaterial {
    DX::XMFLOAT3 albedo;
    float metallic;

    DX::XMFLOAT3 emissive;
    float emissiveStrength;

    float roughness;
    float ao;
    float opacity;
    UINT packedMetallicRoughness;

    float alphaCutoff;
};


struct CB_PS_Shadow {
    UINT ShadowMode;
    float DepthBias;
    DX::XMFLOAT2 shadowTexelSize;

    DX::XMMATRIX lightViewProj;
};


struct CB_PS_TonemapData {
    UINT TonemapMode;
    float Exposure;
    float Gamma;
};

struct CB_PS_PixelArtSettings
{
    float PaletteLevels;
    float DitherStrength;
    DX::XMFLOAT2 LowResTexelSize;
    float SharpenStrength;
    DX::XMFLOAT3 BaseColor;
};

struct CB_PS_DOG {
    DirectX::XMFLOAT2 TexelSize;   // 8 bytes
    float SigmaC;                  // tensor blur sigma (for ETF) – optional
    int   KernelRadiusC;          // tensor blur radius

    float SigmaE;                  // normal-direction sigma
    float SigmaM;                  // tangent LIC sigma
    float SigmaA;                  // optional extra along-edge smoothing sigma (second LIC pass)
    float K;                       // DoG wide kernel multiplier (k)
    float Tau;                     // DoG mixing weight tau

    float Phi;                     // XDoG steepness
    float Epsilon;                 // XDoG threshold
    int   RadiusE;                 // radius for normal-direction kernel
    int   RadiusM;                 // radius for LIC kernel
};

struct DOGParamsCPU
{
    DirectX::XMFLOAT2 TexelSize;
    float             SigmaC;
    int               KernelRadiusC;

    float SigmaE;
    float SigmaM;

    float SigmaA;
    float K;
    float Tau;

    float Phi;

    float Epsilon;
    int   RadiusE;
    int   RadiusM;

    float PaletteLevels;   // NEW

    float DitherStrength;  // NEW
    // DirectX::XMFLOAT3 EdgeColor;  // NEW
    float MidTone;
    float PaperBlend;


};



#endif //D3D11_TUTORIAL_CONSTANTBUFFERTYPES_H
