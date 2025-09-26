#ifndef D3D11_TUTORIAL_MODEL_H
#define D3D11_TUTORIAL_MODEL_H

#include "Vertex.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "ConstantBuffer.h"

namespace DX = DirectX;

class Model {
public:
    bool Initialize(ID3D11Device *device, ID3D11DeviceContext *deviceContext,
                    ConstantBuffer<CB_VS_vertexshader> &cb_vs_vertexshader);

    void Draw(const DX::XMMATRIX &viewProjectionMatrix, UINT startIndex, UINT indexCount);

    UINT GetIndexBufferSize();

    // void DrawSubset(UINT startIndex, UINT indexCount, const DirectX::XMMATRIX &viewProj);

    const DX::XMVECTOR &GetPositionVector() const;

    const DX::XMFLOAT3 &GetPositionFloat3() const;

    const DX::XMVECTOR &GetRotationVector() const;

    const DX::XMFLOAT3 &GetRotationFloat3() const;

    void SetPosition(const DX::XMVECTOR &pos);

    void SetPosition(float x, float y, float z);

    void SetPosition(const DX::XMFLOAT3 &pos);

    void AdjustPosition(const DX::XMVECTOR &pos);

    void AdjustPosition(float x, float y, float z);

    void AdjustPosition(const DX::XMFLOAT3 &pos);

    void SetRotation(const DX::XMVECTOR &rot);

    void SetRotation(float x, float y, float z);

    void SetRotation(const DX::XMFLOAT3 &rot);

    void AdjustRotation(const DX::XMVECTOR &rot);

    void AdjustRotation(float x, float y, float z, bool is_orbit = false);

    void AdjustRotation(const DX::XMFLOAT3 &rot);

    void SetLookAtPos(DX::XMFLOAT3 lootAtPos);

    const DX::XMVECTOR &GetForwardVector() const;

    const DX::XMVECTOR &GetRightVector() const;

    const DX::XMVECTOR &GetBackwardVector() const;

    const DX::XMVECTOR &GetLeftVector() const;

private:
    void UpdateWorldMatrix(bool is_orbit = false);


    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *deviceContext = nullptr;
    ConstantBuffer<CB_VS_vertexshader> *cb_vs_vertexshader = nullptr;

    VertexBuffer<Vertex> vertexBuffer;
    IndexBuffer indexBuffer;

    DX::XMMATRIX worldMatrix = DX::XMMatrixIdentity();

    DX::XMVECTOR posVector;
    DX::XMVECTOR rotVector;
    DX::XMFLOAT3 pos;
    DX::XMFLOAT3 rot;

    const DX::XMVECTOR DEFAULT_FORWARD_VECTOR = DX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
    const DX::XMVECTOR DEFAULT_UP_VECTOR = DX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
    const DX::XMVECTOR DEFAULT_BACKWARD_VECTOR = DX::XMVectorSet(0.0f, 0.0f, -1.0f, 0.0f);
    const DX::XMVECTOR DEFAULT_LEFT_VECTOR = DX::XMVectorSet(-1.0f, 0.0f, 0.0f, 0.0f);
    const DX::XMVECTOR DEFAULT_RIGHT_VECTOR = DX::XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f);

    DX::XMVECTOR vec_forward;
    DX::XMVECTOR vec_left;
    DX::XMVECTOR vec_right;
    DX::XMVECTOR vec_backward;
};

#endif //D3D11_TUTORIAL_MODEL_H
