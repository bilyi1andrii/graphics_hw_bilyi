#ifndef MY_ENGINE_GAMEOBJECT_H
#define MY_ENGINE_GAMEOBJECT_H

#include "Model.h"
#include "MotionObj.h"

class GameObject : public MotionObj {
public:
    bool Initialize(const std::string &filePath, ID3D11Device *device, ID3D11DeviceContext *deviceContext,
                    ConstantBuffer<CB_VS_vertexshader> &cb_vs_vertexshader, bool usePBRTextures = false);


    // void Draw(const DX::XMMATRIX &viewProjectionMatrix, UINT startIndex, UINT indexCount);

    void Draw(const DX::XMMATRIX &viewProjectionMatrix);

    // UINT GetIndexBufferSize();

    void SetPosition(const DX::XMVECTOR &pos) override;

    void SetPosition(float x, float y, float z) override;

    void SetPosition(const DX::XMFLOAT3 &pos) override;

    void AdjustPosition(const DX::XMVECTOR &pos) override;

    void AdjustPosition(float x, float y, float z) override;

    void AdjustPosition(const DX::XMFLOAT3 &pos) override;

    void SetRotation(const DX::XMVECTOR &rot) override;

    void SetRotation(float x, float y, float z) override;

    void SetRotation(const DX::XMFLOAT3 &rot) override;

    void AdjustRotation(const DX::XMVECTOR &rot) override;

    void AdjustRotation(float x, float y, float z) override;

    void AdjustRotation(const DX::XMFLOAT3 &rot) override;

    const Model &GetModel() const { return model; }

    Model &GetModelNotConst() { return model; }

    void SetScale(float x, float y, float z);

    void SetScale(const DirectX::XMFLOAT3 &in_scale);

    void AdjustScale(float x, float y, float z);

    DX::XMMATRIX GetWorldMatrix() const;

protected:
    Model model;

    void UpdateWorldMatrix();


    DX::XMMATRIX worldMatrix = DX::XMMatrixIdentity();

    DirectX::XMFLOAT3 scale = {1.0f, 1.0f, 1.0f};
};


#endif //MY_ENGINE_GAMEOBJECT_H
