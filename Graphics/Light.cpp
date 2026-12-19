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
    if (fitRadius > 0.0f) {
        // Sphere around the scene's box, so the view keeps its size whatever the light's direction
        const DX::XMVECTOR center = DX::XMLoadFloat3(&fitCenter);
        const DX::XMVECTOR dir = DX::XMVector3Normalize(XMLoadFloat3(&direction));
        const DX::XMVECTOR up = fabsf(DX::XMVectorGetY(dir)) > 0.99f ? DX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f)
                                                                      : DX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
        const DX::XMVECTOR eye = DX::XMVectorSubtract(center, DX::XMVectorScale(dir, fitRadius));
        viewMatrix = DX::XMMatrixLookToLH(eye, dir, up);
        projectionMatrix = DX::XMMatrixOrthographicLH(2.0f * fitRadius, 2.0f * fitRadius, 0.0f, 2.0f * fitRadius);
        return;
    }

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



    projectionMatrix = DX::XMMatrixOrthographicLH(200, 200, 0.1f, 500.0f);


    viewMatrix = lightView;
}
