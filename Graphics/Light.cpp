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

void DirectionalLight::FitToCameraFrustrum(const DX::XMMATRIX &camView, const DX::XMMATRIX &camProjection) {
    using namespace DirectX;
    XMMATRIX camVP = XMMatrixMultiply(camView, camProjection);
    XMMATRIX invCamVP = XMMatrixInverse(nullptr, camVP);

    static const XMVECTOR cornersNDC[8] = {
        XMVectorSet(-1, -1, 0, 1), XMVectorSet(+1, -1, 0, 1),
        XMVectorSet(-1, +1, 0, 1), XMVectorSet(+1, +1, 0, 1),
        XMVectorSet(-1, -1, 1, 1), XMVectorSet(+1, -1, 1, 1),
        XMVectorSet(-1, +1, 1, 1), XMVectorSet(+1, +1, 1, 1),
    };

    XMVECTOR cornersWS[8];
    XMVECTOR center = XMVectorZero();

    // for (int i = 0; i < 8; i++) {
    //     XMVECTOR p = XMVector4Transform(cornersNDC[i], invCamVP);
    //     p = XMVectorScale(p, 1.0f / XMVectorGetW(p));
    //     cornersWS[i] = p;
    //     center = XMVectorAdd(center, p);
    // }
    //
    // center = XMVectorScale(center, 1.0f / 8.0f);


    XMVECTOR L = XMVector3Normalize(XMLoadFloat3(&direction));
    XMVECTOR worldUp = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
    if (fabsf(XMVectorGetX(XMVector3Dot(L, worldUp))) > 0.99f) {
        worldUp = XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
    }

    float fallBackDist = 100.0f;
    XMVECTOR lightPos = XMVectorSubtract(center, XMVectorScale(L, fallBackDist));
    XMMATRIX lightView = XMMatrixLookAtLH(lightPos, center, worldUp);

    XMVECTOR minLS = XMVectorSet(+FLT_MAX, +FLT_MAX, +FLT_MAX, 0);
    XMVECTOR maxLS = XMVectorSet(-FLT_MAX, -FLT_MAX, -FLT_MAX, 0);
    for (int i = 0; i < 8; ++i) {
        XMVECTOR pLS = XMVector3TransformCoord(cornersWS[i], lightView);
        minLS = XMVectorMin(minLS, pLS);
        maxLS = XMVectorMax(maxLS, pLS);
    }

    float left = XMVectorGetX(minLS);
    float right = XMVectorGetX(maxLS);
    float bottom = XMVectorGetY(minLS);
    float top = XMVectorGetY(maxLS);
    float nearZ = XMVectorGetZ(minLS);
    float farZ = XMVectorGetZ(maxLS);

    projectionMatrix = XMMatrixOrthographicOffCenterLH(-100, +100, -100, +100, 0.1f, 500.0f);

    // projectionMatrix = XMMatrixOrthographicOffCenterLH(left, right, bottom, top, nearZ, farZ);

    viewMatrix = lightView;
}
