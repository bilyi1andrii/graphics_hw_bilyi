#ifndef MY_ENGINE_LIGHT_H
#define MY_ENGINE_LIGHT_H


#include "GameObject.h"

class Light : public GameObject {
public:
    bool Initialize(ID3D11Device *device, ID3D11DeviceContext *deviceContext,
                    ConstantBuffer<CB_VS_vertexshader> &cbuffer);

    DirectX::XMFLOAT3 lightColor = DirectX::XMFLOAT3(1.0f, 1.0f, 1.0f);
    float lightStrength = 1.0f;
    float attenuation_a = 1.0f;
    float attenuation_b = 0.01f;
    float attenuation_c = 0.001f;
};
#endif //MY_ENGINE_LIGHT_H
