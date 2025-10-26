#include "Light.h"

bool Light::Initialize(ID3D11Device * device, ID3D11DeviceContext * deviceContext, ConstantBuffer<CB_VS_vertexshader>& cbuffer)
{
    if (!model.Initialize("../Data/Objects/lightbulb/light.fbx", device, deviceContext, cbuffer)) {
        ErrorLogger::Log("Failed to load light model!");
        return false;
    }

    SetPosition(0.0f, 0.0f, 0.0f);
    SetRotation(0.0f, 0.0f, 0.0f);
    UpdateWorldMatrix();
    return true;
}