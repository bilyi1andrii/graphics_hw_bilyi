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


// bool PointLight::Initialize(ID3D11Device * device, ID3D11DeviceContext * deviceContext, ConstantBuffer<CB_VS_vertexshader>& cbuffer)
// {
//     if (!model.Initialize("../Data/Objects/lightbulb/light.fbx", device, deviceContext, cbuffer)) {
//         ErrorLogger::Log("Failed to load light model!");
//         return false;
//     }
//
//     SetPosition(0.0f, 0.0f, 0.0f);
//     SetRotation(0.0f, 0.0f, 0.0f);
//     UpdateWorldMatrix();
//     return true;
// }