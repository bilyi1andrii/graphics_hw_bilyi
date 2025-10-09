#include "GameObject.h"

bool GameObject::Initialize(const std::string &filePath, ID3D11Device *device, ID3D11DeviceContext *deviceContext,
                       ConstantBuffer<CB_VS_vertexshader> &cb_vs_vertexshader) {
    if (!model.Initialize(filePath, device, deviceContext, cb_vs_vertexshader))
        return false;

    SetPosition(0.0f, 0.0f, 0.0f);
    SetRotation(0.0f, 0.0f, 0.0f);

    UpdateWorldMatrix();
    return true;
}

void GameObject::Draw(const DX::XMMATRIX &viewProjectionMatrix) {
    model.Draw(worldMatrix, viewProjectionMatrix);
}


void GameObject::UpdateWorldMatrix() {
    worldMatrix = DX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z) * DX::XMMatrixTranslation(
                      pos.x, pos.y, pos.z);

    DX::XMMATRIX vecRotationMatrix = DX::XMMatrixRotationRollPitchYaw(0.0f, rot.y, 0.0f);
    vec_forward = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, vecRotationMatrix);
    vec_right = XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, vecRotationMatrix);
}

void GameObject::SetPosition(const DX::XMVECTOR &in_pos) {
    MotionObj::SetPosition(in_pos);
    UpdateWorldMatrix();
}

void GameObject::SetPosition(float x, float y, float z) {
    MotionObj::SetPosition(x, y, z);
    UpdateWorldMatrix();
}

void GameObject::SetPosition(const DX::XMFLOAT3 &in_pos) {
    MotionObj::SetPosition(in_pos);
    UpdateWorldMatrix();
}

void GameObject::AdjustPosition(const DX::XMVECTOR &in_pos) {
    MotionObj::AdjustPosition(in_pos);
    UpdateWorldMatrix();
}

void GameObject::AdjustPosition(const DX::XMFLOAT3 &in_pos) {
    MotionObj::AdjustPosition(in_pos);
    UpdateWorldMatrix();
}

void GameObject::AdjustPosition(float x, float y, float z) {
    MotionObj::AdjustPosition(x, y, z);
    UpdateWorldMatrix();
}

void GameObject::SetRotation(const DX::XMVECTOR &in_rot) {
    MotionObj::SetRotation(in_rot);
    UpdateWorldMatrix();
}

void GameObject::SetRotation(const DX::XMFLOAT3 &in_rot) {
    MotionObj::SetRotation(in_rot);
    UpdateWorldMatrix();
}

void GameObject::SetRotation(float x, float y, float z) {
    MotionObj::SetRotation(x, y, z);
    UpdateWorldMatrix();
}

void GameObject::AdjustRotation(const DX::XMVECTOR &in_rot) {
    MotionObj::AdjustRotation(in_rot);
    UpdateWorldMatrix();
}

void GameObject::AdjustRotation(const DX::XMFLOAT3 &in_rot) {
    MotionObj::AdjustRotation(in_rot);
    UpdateWorldMatrix();
}

void GameObject::AdjustRotation(float x, float y, float z) {
    MotionObj::AdjustRotation(x, y, z);

    rotVector = XMLoadFloat3(&rot);
    UpdateWorldMatrix();
}
