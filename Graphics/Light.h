#ifndef MY_ENGINE_LIGHT_H
#define MY_ENGINE_LIGHT_H

#include "GameObject.h"

enum class LightType { Directional, Point, SpotLight };

class Light : public GameObject {
public:
    bool enabled = true;
    DX::XMFLOAT3 color = {1, 1, 1};
    float strength = 1.0f;

    virtual LightType type() const = 0;
};

class DirectionalLight : public Light {
public:
    DX::XMFLOAT3 direction = {0, -1, 1};
    LightType type() const override { return LightType::Directional; }
    float lightStrength = 0.5f;

    DirectionalLightGPU moveToGPU() const;
};

class PointLight: public Light {
public:
    DX::XMFLOAT3 atten = DX::XMFLOAT3{1.0f, 0.01f, 0.001f};
    LightType type() const override { return LightType::Point; }
    PointLightGPU moveToGPU() const;
};


class SpotLight : public Light {
public:
    LightType type() const override { return LightType::SpotLight; }
    SpotLightGPU moveToGPU() const;

    DX::XMFLOAT3 direction;
    float innerCos;
    float outerCos;
    DX::XMFLOAT3 atten = DX::XMFLOAT3{1.0f, 0.01f, 0.001f};
};

#endif //MY_ENGINE_LIGHT_H
