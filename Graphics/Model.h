#ifndef D3D11_TUTORIAL_MODEL_H
#define D3D11_TUTORIAL_MODEL_H

#include "Vertex.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "ConstantBuffer.h"
#include "Default.h"

class Model {
public:
    bool Initialize(ID3D11Device *device, ID3D11DeviceContext *deviceContext,
                    ConstantBuffer<CB_VS_vertexshader> &cb_vs_vertexshader);

    void Draw(const DX::XMMATRIX &viewProjectionMatrix, UINT startIndex, UINT indexCount);

    UINT GetIndexBufferSize();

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

    DX::XMVECTOR GetForwardVector() const;

    DX::XMVECTOR GetRightVector() const;

    DX::XMVECTOR GetBackwardVector() const;

    DX::XMVECTOR GetLeftVector() const;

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


    DX::XMVECTOR vec_forward;
    DX::XMVECTOR vec_right;
};

#endif //D3D11_TUTORIAL_MODEL_H
