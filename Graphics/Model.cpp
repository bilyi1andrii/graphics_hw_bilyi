#include "Model.h"

bool Model::Initialize(ID3D11Device *in_device, ID3D11DeviceContext *in_deviceContext,
                       ConstantBuffer<CB_VS_vertexshader> &in_cb_vs_vertexshader) {
    device = in_device;
    deviceContext = in_deviceContext;
    cb_vs_vertexshader = &in_cb_vs_vertexshader;

    try {
        Vertex v[] =
        {
            Vertex(-0.5f, -0.5f, -0.5f, 0.0f, 1.0f, 0.0f), //Bottom Left - [0]
            Vertex(-0.5f, 0.5f, -0.5f, 1.0f, 0.0f, 0.0f), //Top Left    - [1]
            Vertex(0.5f, 0.5f, -0.5f, 0.0f, 0.0f, 1.0f), //Top Right   - [2]
            Vertex(0.5f, -0.5f, -0.5f, 1.0f, 1.0f, 0.0f), //Bottom Right - [3]
            Vertex(-0.5f, -0.5f, 0.5f, 0.0f, 1.0f, 0.0f), //Bottom Left - [0]
            Vertex(-0.5f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f), //Top Left    - [1]
            Vertex(0.5f, 0.5f, 0.5f, 0.0f, 0.0f, 1.0f), //Top Right   - [2]
            Vertex(0.5f, -0.5f, 0.5f, 1.0f, 1.0f, 0.0f), //Bottom Right - [3]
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

    deviceContext->IASetIndexBuffer(indexBuffer.Get(), DXGI_FORMAT::DXGI_FORMAT_R32_UINT, 0);
    UINT offset = 0;
    deviceContext->IASetVertexBuffers(0, 1, vertexBuffer.GetAddressOf(), vertexBuffer.StridePtr(), &offset);
    deviceContext->DrawIndexed(indexCount, startIndex, 0); //Draw
}

UINT Model::GetIndexBufferSize() {
    return indexBuffer.BufferSize();

}


void Model::UpdateWorldMatrix(bool is_orbit) {

    if (is_orbit) {
        worldMatrix = DX::XMMatrixTranslation(pos.x, pos.y, pos.z) * DX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z);
    } else {
        worldMatrix = DX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z) * DX::XMMatrixTranslation(pos.x, pos.y, pos.z);
    }

    DX::XMMATRIX vecRotationMatrix = DX::XMMatrixRotationRollPitchYaw(0.0f, rot.y, 0.0f);
    vec_forward = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, vecRotationMatrix);
    vec_backward = XMVector3TransformCoord(DEFAULT_BACKWARD_VECTOR, vecRotationMatrix);
    vec_left = XMVector3TransformCoord(DEFAULT_LEFT_VECTOR, vecRotationMatrix);
    vec_right = XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, vecRotationMatrix);
}

const DX::XMVECTOR &Model::GetPositionVector() const {
    return posVector;
}

const DX::XMFLOAT3 &Model::GetPositionFloat3() const {
    return pos;
}

const DX::XMVECTOR &Model::GetRotationVector() const {
    return rotVector;
}

const DX::XMFLOAT3 &Model::GetRotationFloat3() const {
    return rot;
}

void Model::SetPosition(const DX::XMVECTOR &in_pos) {
    XMStoreFloat3(&pos, in_pos);
    posVector = in_pos;
    UpdateWorldMatrix();
}

void Model::SetPosition(float x, float y, float z) {
    pos = DX::XMFLOAT3(x, y, z);
    posVector = XMLoadFloat3(&pos);
    UpdateWorldMatrix();
}

void Model::SetPosition(const DX::XMFLOAT3 &in_rot) {
    pos = in_rot;
    posVector = XMLoadFloat3(&pos);
    UpdateWorldMatrix();
}

void Model::AdjustPosition(const DX::XMVECTOR &in_pos) {
    posVector = DX::XMVectorAdd(posVector, in_pos);
    XMStoreFloat3(&pos, posVector);
    UpdateWorldMatrix();
}

void Model::AdjustPosition(const DX::XMFLOAT3 &in_pos) {
    pos.x += in_pos.y;
    pos.y += in_pos.y;
    pos.z += in_pos.z;
    posVector = XMLoadFloat3(&pos);
    UpdateWorldMatrix();
}

void Model::AdjustPosition(float x, float y, float z) {
    pos.x += x;
    pos.y += y;
    pos.z += z;
    posVector = XMLoadFloat3(&pos);
    UpdateWorldMatrix();
}

void Model::SetRotation(const DX::XMVECTOR &in_rot) {
    rotVector = in_rot;
    XMStoreFloat3(&rot, in_rot);
    UpdateWorldMatrix();
}

void Model::SetRotation(const DX::XMFLOAT3 &in_rot) {
    rot = in_rot;
    rotVector = XMLoadFloat3(&rot);
    UpdateWorldMatrix();
}

void Model::SetRotation(float x, float y, float z) {
    rot = DX::XMFLOAT3(x, y, z);
    rotVector = XMLoadFloat3(&rot);
    UpdateWorldMatrix();
}

void Model::AdjustRotation(const DX::XMVECTOR &in_rot) {
    rotVector = DX::XMVectorAdd(rotVector, in_rot);
    XMStoreFloat3(&rot, rotVector);
    UpdateWorldMatrix();
}

void Model::AdjustRotation(const DX::XMFLOAT3 &in_rot) {
    rot.x += in_rot.x;
    rot.y += in_rot.y;
    rot.z += in_rot.z;
    rotVector = XMLoadFloat3(&rot);
    UpdateWorldMatrix();
}

void Model::AdjustRotation(float x, float y, float z, bool is_orbit) {
    rot.x += x;
    rot.y += y;
    rot.z += z;

    rotVector = XMLoadFloat3(&rot);
    UpdateWorldMatrix(is_orbit);
}

void Model::SetLookAtPos(DX::XMFLOAT3 lookAtPos) {
    //Verify that look at pos is not the same as cam pos. They cannot be the same as that wouldn't make sense and would result in undefined behavior.
    if (lookAtPos.x == pos.x && lookAtPos.y == pos.y && lookAtPos.z == pos.z)
        return;

    lookAtPos.x = pos.x - lookAtPos.x;
    lookAtPos.y = pos.y - lookAtPos.y;
    lookAtPos.z = pos.z - lookAtPos.z;

    float pitch = 0.0f;
    if (lookAtPos.y != 0.0f) {
        const float distance = sqrt(lookAtPos.x * lookAtPos.x + lookAtPos.z * lookAtPos.z);
        pitch = atan(lookAtPos.y / distance);
    }

    float yaw = 0.0f;
    if (lookAtPos.x != 0.0f) {
        yaw = atan(lookAtPos.x / lookAtPos.z);
    }
    if (lookAtPos.z > 0)
        yaw += DX::XM_PI;

    SetRotation(pitch, yaw, 0.0f);
}

const DX::XMVECTOR &Model::GetForwardVector() const {
    return vec_forward;
}

const DX::XMVECTOR &Model::GetRightVector() const {
    return vec_right;
}

const DX::XMVECTOR &Model::GetBackwardVector() const {
    return vec_backward;
}

const DX::XMVECTOR &Model::GetLeftVector() const {
    return vec_left;
}
