#ifndef MY_ENGINE_LIGHT_H
#define MY_ENGINE_LIGHT_H

#include "GameObject.h"


class Light : public GameObject {
public:
    bool enabled = true;
    DX::XMFLOAT3 color = {1, 1, 1};
    float strength = 1.0f;
};

class DirectionalLight : public Light {
public:
    DX::XMFLOAT3 direction = {0, -1, 1};
    float lightStrength = 0.5f;

    DX::XMFLOAT3 fitCenter{0, 0, 0};
    float fitRadius = 0.0f; // 0 = fixed box around the origin

    const DX::XMMATRIX &GetViewMatrix() const;
    const DX::XMMATRIX &GetProjectionMatrix() const;
    DX::XMMATRIX GetViewProjectionMatrix() const;

    void CalcViewProj();



private:
    DX::XMMATRIX viewMatrix;
    DX::XMMATRIX projectionMatrix;

};

class PointLight: public Light {
public:
    DX::XMFLOAT3 atten = DX::XMFLOAT3{1.0f, 0.01f, 0.001f};
    PointLightGPU moveToGPU() const;
};


class SpotLight : public Light {
public:
    SpotLightGPU moveToGPU() const;

    DX::XMFLOAT3 direction;
    float innerCos;
    float outerCos;
    DX::XMFLOAT3 atten = DX::XMFLOAT3{1.0f, 0.01f, 0.001f};
};

#endif //MY_ENGINE_LIGHT_H
