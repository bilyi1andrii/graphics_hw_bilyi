#include "LightManager.h"

HRESULT LightManager::InitializeBuffers(ID3D11Device *dev, ID3D11DeviceContext *ctx) {
    try {
        HRESULT hr = lightBuffer.Initialize(dev, ctx);
        COM_ERROR_IF_FAILED(hr, "Failed to initialize light buffer");
        hr = directionalLightBuffer.Initialize(dev, ctx);
        COM_ERROR_IF_FAILED(hr, "Failed to initialize light buffer");
        hr = pointLightBuffer.Initialize(dev, ctx);
        COM_ERROR_IF_FAILED(hr, "Failed to initialize light buffer");
    } catch (COMException e) {
        ErrorLogger::Log(e);
        return E_FAIL;
    }
    return S_OK;
}

void LightManager::uploadAndBind(ID3D11DeviceContext *ctx) {
    UINT dirCount = 0;
    for (auto& d: directionals) {
        if (!d.enabled) continue;
        if (dirCount >= MAX_DIR_LIGHTS) break;
        directionalLightBuffer.data.lights[dirCount++] = d.moveToGPU();
    }

    UINT pointCount = 0;
    for (auto& p: points) {
        if (!p.enabled) continue;
        if (pointCount >= MAX_POINT_LIGHTS) break;
        pointLightBuffer.data.lights[pointCount++] = p.moveToGPU();
    }

    lightBuffer.data.ambientColor = ambientColor;
    lightBuffer.data.ambientStrength = ambientStrength;
    lightBuffer.data.dirLightCount = dirCount;
    lightBuffer.data.pointLightCount = pointCount;

    lightBuffer.ApplyChanges();
    directionalLightBuffer.ApplyChanges();
    pointLightBuffer.ApplyChanges();

    ID3D11Buffer* b0 = lightBuffer.Get(), *b1 = directionalLightBuffer.Get(), *b2 = pointLightBuffer.Get();
    ctx->PSSetConstantBuffers(0, 1, &b0);
    ctx->PSSetConstantBuffers(1, 1, &b1);
    ctx->PSSetConstantBuffers(2, 1, &b2);

}


