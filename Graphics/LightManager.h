#ifndef MY_ENGINE_LIGHTMANAGER_H
#define MY_ENGINE_LIGHTMANAGER_H

#include <wrl/client.h>
#include "ConstantBuffer.h"
#include "ConstantBufferTypes.h"
#include "Light.h"

class LightManager {
public:
    DX::XMFLOAT3 ambientColor;
    float ambientStrength = 0.05f;
    DX::XMFLOAT3 specularColor;
    float shininess;

    DirectionalLight directional;
    std::vector<PointLight> points;
    std::vector<SpotLight> spots;

    HRESULT InitializeBuffers(ID3D11Device *dev, ID3D11DeviceContext *ctx);
    void uploadAndBind(ID3D11DeviceContext *ctx);
    ConstantBuffer<CB_PS_Light> & GetBuffer() { return lightBuffer; }

private:
    ConstantBuffer<CB_PS_Light> lightBuffer;
};

#endif //MY_ENGINE_LIGHTMANAGER_H
