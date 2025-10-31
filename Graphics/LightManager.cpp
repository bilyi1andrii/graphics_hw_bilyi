#include "LightManager.h"

HRESULT LightManager::InitializeBuffers(ID3D11Device *dev, ID3D11DeviceContext *ctx) {
    HRESULT hr = lightBuffer.Initialize(dev, ctx);
    if (FAILED(hr)) {
        return hr;
    }

    hr = directionalLightBuffer.Initialize(dev, ctx);
    if (FAILED(hr)) {
        return hr;
    }

    hr = pointLightBuffer.Initialize(dev, ctx);
    if (FAILED(hr)) {
        return hr;
    }

    hr = spotLightBuffer.Initialize(dev, ctx);
    if (FAILED(hr)) {
        return hr;
    }
    return S_OK;
}

void LightManager::uploadAndBind(ID3D11DeviceContext *ctx) {
    UINT dirCount = 0;
    for (auto &d: directionals) {
        if (!d.enabled) continue;
        if (dirCount >= MAX_DIR_LIGHTS) break;
        directionalLightBuffer.data.lights[dirCount++] = d.moveToGPU();
    }

    UINT pointCount = 0;
    for (auto &p: points) {
        if (!p.enabled) continue;
        if (pointCount >= MAX_POINT_LIGHTS) break;
        pointLightBuffer.data.lights[pointCount++] = p.moveToGPU();
    }
    UINT spotCount = 0;

    for (auto &s: spots) {
        if (!s.enabled) continue;
        if (spotCount >= MAX_SPOT_LIGHTS) break;
        spotLightBuffer.data.lights[spotCount++] = s.moveToGPU();
    }


    lightBuffer.data.ambientColor = ambientColor;
    lightBuffer.data.ambientStrength = ambientStrength;
    lightBuffer.data.dirLightCount = dirCount;
    lightBuffer.data.pointLightCount = pointCount;
    lightBuffer.data.spotLightCount = spotCount;

    lightBuffer.ApplyChanges();
    directionalLightBuffer.ApplyChanges();
    pointLightBuffer.ApplyChanges();
    spotLightBuffer.ApplyChanges();

    ID3D11Buffer *b0 = lightBuffer.Get(), *b1 = directionalLightBuffer.Get(), *b2 = pointLightBuffer.Get(), *b3 = spotLightBuffer.Get();
    ctx->PSSetConstantBuffers(0, 1, &b0);
    ctx->PSSetConstantBuffers(1, 1, &b1);
    ctx->PSSetConstantBuffers(2, 1, &b2);
    ctx->PSSetConstantBuffers(3, 1, &b3);
}
