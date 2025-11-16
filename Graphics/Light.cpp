#include "Light.h"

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

const DX::XMMATRIX &DirectionalLight::GetViewMatrix() const {
    return viewMatrix;
}

const DX::XMMATRIX &DirectionalLight::GetProjectionMatrix() const {
    return projectionMatrix;
}

DX::XMMATRIX DirectionalLight::GetViewProjectionMatrix() const {
    return DX::XMMatrixMultiply(viewMatrix, projectionMatrix);
}

void DirectionalLight::CalcViewProj() {
    DX::XMVECTOR center = DX::XMVectorZero();


    DX::XMVECTOR L = DX::XMVector3Normalize(XMLoadFloat3(&direction));
    DX::XMVECTOR worldUp = DX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    // if sun points straight down 90 degrees
    if (fabsf(DX::XMVectorGetX(DX::XMVector3Dot(L, worldUp))) > 0.99f) {
        worldUp = DX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
    }

    float fallBackDist = 100.0f;
    DX::XMVECTOR lightPos = DX::XMVectorSubtract(center, DX::XMVectorScale(L, fallBackDist));
    DX::XMMATRIX lightView = DX::XMMatrixLookAtLH(lightPos, center, worldUp);



    projectionMatrix = DX::XMMatrixOrthographicLH(500, 500, 0.1f, 500.0f);


    viewMatrix = lightView;
}
