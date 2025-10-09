#ifndef D3D11_TUTORIAL_MODEL_H
#define D3D11_TUTORIAL_MODEL_H

#include "Vertex.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "ConstantBuffer.h"
#include "Default.h"

class Model: public MotionObj {
public:
    bool Initialize(ID3D11Device *device, ID3D11DeviceContext *deviceContext,
                    ID3D11ShaderResourceView *texture,
                    ConstantBuffer<CB_VS_vertexshader> &cb_vs_vertexshader);

    void Draw(const DX::XMMATRIX &viewProjectionMatrix, UINT startIndex, UINT indexCount);

    UINT GetIndexBufferSize();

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

private:
    void UpdateWorldMatrix();


    ID3D11Device *device = nullptr;
    ID3D11DeviceContext *deviceContext = nullptr;
    ConstantBuffer<CB_VS_vertexshader> *cb_vs_vertexshader = nullptr;
    ID3D11ShaderResourceView *texture = nullptr;

    VertexBuffer<Vertex> vertexBuffer;
    IndexBuffer indexBuffer;

    DX::XMMATRIX worldMatrix = DX::XMMatrixIdentity();

};

#endif //D3D11_TUTORIAL_MODEL_H
