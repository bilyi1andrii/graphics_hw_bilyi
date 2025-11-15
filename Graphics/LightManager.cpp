#include "LightManager.h"

HRESULT LightManager::InitializeBuffers(ID3D11Device *dev, ID3D11DeviceContext *ctx) {
    HRESULT hr = lightBuffer.Initialize(dev, ctx);
    if (FAILED(hr)) {
        return hr;
    }

    return S_OK;
}

void LightManager::uploadAndBind(ID3D11DeviceContext *ctx) {
    if (directional.enabled) {
        lightBuffer.data.dirDirection = directional.direction;
        lightBuffer.data.dirStrength = directional.strength;
        lightBuffer.data.dirColor = directional.color;
    }

    UINT pointCount = 0;
    for (auto &p: points) {
        if (!p.enabled) continue;
        if (pointCount >= MAX_POINT_LIGHTS) break;
        lightBuffer.data.pointLights[pointCount++] = p.moveToGPU();
    }
    UINT spotCount = 0;

    for (auto &s: spots) {
        if (!s.enabled) continue;
        if (spotCount >= MAX_SPOT_LIGHTS) break;
        lightBuffer.data.spotLights[spotCount++] = s.moveToGPU();
    }


    lightBuffer.data.ambientColor = ambientColor;
    lightBuffer.data.ambientStrength = ambientStrength;
    lightBuffer.data.shininess = shininess;
    lightBuffer.data.specularColor = specularColor;
    lightBuffer.data.pointLightCount = pointCount;
    lightBuffer.data.spotLightCount = spotCount;

}
