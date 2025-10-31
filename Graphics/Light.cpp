#include "Light.h"


DirectionalLightGPU DirectionalLight::moveToGPU() const {
    DirectionalLightGPU g{};
    g.dir = direction;
    g.color = color;
    g.strength = strength;
    return g;
}

PointLightGPU PointLight::moveToGPU() const {
    PointLightGPU g{};
    g.position = GetPositionFloat3();
    g.color = color;
    g.strength = strength;
    g.atten = atten;
    return g;
}

SpotLightGPU SpotLight::moveToGPU() const {
    SpotLightGPU g{};
    g.position = GetPositionFloat3();
    g.direction = direction;
    g.innerCos = innerCos;
    g.outerCos = outerCos;
    g.color = color;
    g.strength = strength;
    g.atten = atten;
    return g;
}

