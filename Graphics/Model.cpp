#include "Model.h"

bool Model::Initialize(ID3D11Device *in_device, ID3D11DeviceContext *in_deviceContext,
                       ID3D11ShaderResourceView *in_texture,
                       ConstantBuffer<CB_VS_vertexshader> &in_cb_vs_vertexshader) {
    device = in_device;
    deviceContext = in_deviceContext;
    cb_vs_vertexshader = &in_cb_vs_vertexshader;
    texture = in_texture;

    try {
        Vertex v[] =
        {
            Vertex(-0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f), //Bottom Left - [0]
            Vertex(-0.5f, 0.5f, -0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f), //Top Left    - [1]
            Vertex(0.5f, 0.5f, -0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f), //Top Right   - [2]
            Vertex(0.5f, -0.5f, -0.5f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f), //Bottom Right - [3]
            Vertex(-0.5f, -0.5f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f), //Bottom Left - [0]
            Vertex(-0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f), //Top Left    - [1]
            Vertex(0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f), //Top Right   - [2]
            Vertex(0.5f, -0.5f, 0.5f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f), //Bottom Right - [3]
        };

        //Load Vertex Data
        HRESULT hr = vertexBuffer.Initialize(device, v, ARRAYSIZE(v));
        COM_ERROR_IF_FAILED(hr, "Failed to initialize vertex buffer.");

        DWORD indices[] =
        {
            0, 1, 2, //FRONT
            4, 7, 6, //BACK
            3, 2, 6, //RIGHT SIDE
            4, 5, 1, //LEFT SIDE
            1, 5, 6, //TOP
            0, 3, 7, //BOTTOM
            0, 2, 3, //FRONT
            4, 6, 5, //BACK
            3, 6, 7, //RIGHT SIDE
            4, 1, 0, //LEFT SIDE
            1, 6, 2, //TOP
            0, 7, 4, //BOTTOM

        };

        //Load Index Data
        hr = indexBuffer.Initialize(device, indices, ARRAYSIZE(indices));
        COM_ERROR_IF_FAILED(hr, "Failed to initialize index buffer.");
    } catch (COMException &exception) {
        ErrorLogger::Log(exception);
        return false;
    }
    SetPosition(0.0f, 0.0f, 0.0f);
    SetRotation(0.0f, 0.0f, 0.0f);


    UpdateWorldMatrix();
    return true;
}


void Model::Draw(const DX::XMMATRIX &viewProjectionMatrix, UINT startIndex, UINT indexCount) {
    //Update Constant buffer with WVP Matrix
    cb_vs_vertexshader->data.mat = worldMatrix * viewProjectionMatrix; //Calculate World-View-Projection Matrix
    cb_vs_vertexshader->data.mat = XMMatrixTranspose(cb_vs_vertexshader->data.mat);
    cb_vs_vertexshader->ApplyChanges();
    deviceContext->VSSetConstantBuffers(0, 1, cb_vs_vertexshader->GetAddressOf());

    deviceContext->PSSetShaderResources(0, 1, &texture);
    deviceContext->IASetIndexBuffer(indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
    UINT offset = 0;
    deviceContext->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), vertexBuffer.StridePtr(), &offset);
    deviceContext->DrawIndexed(indexCount, startIndex, 0); //Draw
}

UINT Model::GetIndexBufferSize() {
    return indexBuffer.BufferSize();
}


void Model::UpdateWorldMatrix() {
    worldMatrix = DX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z) * DX::XMMatrixTranslation(
                      pos.x, pos.y, pos.z);

    DX::XMMATRIX vecRotationMatrix = DX::XMMatrixRotationRollPitchYaw(0.0f, rot.y, 0.0f);
    vec_forward = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, vecRotationMatrix);
    vec_right = XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, vecRotationMatrix);
}

void Model::SetPosition(const DX::XMVECTOR &in_pos) {
    MotionObj::SetPosition(in_pos);
    UpdateWorldMatrix();
}

void Model::SetPosition(float x, float y, float z) {
    MotionObj::SetPosition(x, y, z);
    UpdateWorldMatrix();
}

void Model::SetPosition(const DX::XMFLOAT3 &in_pos) {
    MotionObj::SetPosition(in_pos);
    UpdateWorldMatrix();
}

void Model::AdjustPosition(const DX::XMVECTOR &in_pos) {
    MotionObj::AdjustPosition(in_pos);
    UpdateWorldMatrix();
}

void Model::AdjustPosition(const DX::XMFLOAT3 &in_pos) {
    MotionObj::AdjustPosition(in_pos);
    UpdateWorldMatrix();
}

void Model::AdjustPosition(float x, float y, float z) {
    MotionObj::AdjustPosition(x, y, z);
    UpdateWorldMatrix();
}

void Model::SetRotation(const DX::XMVECTOR &in_rot) {
    MotionObj::SetRotation(in_rot);
    UpdateWorldMatrix();
}

void Model::SetRotation(const DX::XMFLOAT3 &in_rot) {
    MotionObj::SetRotation(in_rot);
    UpdateWorldMatrix();
}

void Model::SetRotation(float x, float y, float z) {
    MotionObj::SetRotation(x, y, z);
    UpdateWorldMatrix();
}

void Model::AdjustRotation(const DX::XMVECTOR &in_rot) {
    MotionObj::AdjustRotation(in_rot);
    UpdateWorldMatrix();
}

void Model::AdjustRotation(const DX::XMFLOAT3 &in_rot) {
    MotionObj::AdjustRotation(in_rot);
    UpdateWorldMatrix();
}

void Model::AdjustRotation(float x, float y, float z) {
    MotionObj::AdjustRotation(x, y, z);

    rotVector = XMLoadFloat3(&rot);
    UpdateWorldMatrix();
}
