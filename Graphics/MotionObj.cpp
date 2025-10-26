#include "MotionObj.h"

#include <cmath>

MotionObj::MotionObj()
    : posVector(DX::XMVectorZero())
      , rotVector(DX::XMVectorZero())
      , pos{0.f, 0.f, 0.f}
      , rot{0.f, 0.f, 0.f}
      , vec_forward(DX::XMVectorSet(0.f, 0.f, 1.f, 0.f)) // +Z forward (LH)
      , vec_right(DX::XMVectorSet(1.f, 0.f, 0.f, 0.f)) // +X right
{
}

void MotionObj::UpdateDirectionVectors() {
    DX::XMMATRIX vecRotationMatrix = DX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, 0.0f);
    vec_forward = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, vecRotationMatrix);
    vec_right = XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, vecRotationMatrix);

    DX::XMMATRIX vecRotationMatrixNoY = DX::XMMatrixRotationRollPitchYaw(0.0f, rot.y, 0.0f);
    vec_forward_noY = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, vecRotationMatrixNoY);
    vec_right_noY = XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, vecRotationMatrixNoY);
}


const DX::XMVECTOR &MotionObj::GetPositionVector() const {
    return posVector;
}

const DX::XMFLOAT3 &MotionObj::GetPositionFloat3() const {
    return pos;
}

const DX::XMVECTOR &MotionObj::GetRotationVector() const {
    return rotVector;
}

const DX::XMFLOAT3 &MotionObj::GetRotationFloat3() const {
    return rot;
}

void MotionObj::SetPosition(const DX::XMVECTOR &in_pos) {
    XMStoreFloat3(&pos, in_pos);
    posVector = in_pos;
}

void MotionObj::SetPosition(const DX::XMFLOAT3 &in_pos) {
    pos = in_pos;
    posVector = XMLoadFloat3(&in_pos);
}

void MotionObj::SetPosition(float x, float y, float z) {
    pos = DX::XMFLOAT3(x, y, z);
    posVector = XMLoadFloat3(&pos);
}

void MotionObj::AdjustPosition(const DX::XMVECTOR &in_pos) {
    posVector = DX::XMVectorAdd(posVector, in_pos);
    XMStoreFloat3(&pos, posVector);
}

void MotionObj::AdjustPosition(const DX::XMFLOAT3 &in_pos) {
    pos.x += in_pos.x;
    pos.y += in_pos.y;
    pos.z += in_pos.z;
    posVector = XMLoadFloat3(&pos);
}

void MotionObj::AdjustPosition(float x, float y, float z) {
    pos.x += x;
    pos.y += y;
    pos.z += z;
    posVector = XMLoadFloat3(&pos);
}

void MotionObj::SetRotation(const DX::XMVECTOR &in_rot) {
    rotVector = in_rot;
    XMStoreFloat3(&rot, in_rot);
}

void MotionObj::SetRotation(const DX::XMFLOAT3 &in_rot) {
    rot = in_rot;
    rotVector = XMLoadFloat3(&rot);
}

void MotionObj::SetRotation(float x, float y, float z) {
    rot = DX::XMFLOAT3(x, y, z);
    rotVector = XMLoadFloat3(&rot);
}

void MotionObj::AdjustRotation(const DX::XMVECTOR &in_rot) {
    rotVector = DX::XMVectorAdd(rotVector, in_rot);
    XMStoreFloat3(&rot, rotVector);
}

void MotionObj::AdjustRotation(const DX::XMFLOAT3 &in_rot) {
    rot.x += in_rot.x;
    rot.y += in_rot.y;
    rot.z += in_rot.z;
    rotVector = XMLoadFloat3(&rot);
}

void MotionObj::AdjustRotation(float x, float y, float z) {
    rot.x += x;
    rot.y += y;
    rot.z += z;
}

void MotionObj::SetLookAtPos(DX::XMFLOAT3 lookAtPos) {
    //Verify that look at pos is not the same as cam pos. They cannot be the same as that wouldn't make sense and would result in undefined behavior.
    if (lookAtPos.x == pos.x && lookAtPos.y == pos.y && lookAtPos.z == pos.z)
        return;

    lookAtPos.x = pos.x - lookAtPos.x;
    lookAtPos.y = pos.y - lookAtPos.y;
    lookAtPos.z = pos.z - lookAtPos.z;

    float pitch = 0.0f;
    if (lookAtPos.y != 0.0f) {
        const float distance = std::sqrt(lookAtPos.x * lookAtPos.x + lookAtPos.z * lookAtPos.z);
        pitch = std::atan(lookAtPos.y / distance);
    }

    float yaw = 0.0f;
    if (lookAtPos.x != 0.0f) {
        yaw = std::atan(lookAtPos.x / lookAtPos.z);
    }
    if (lookAtPos.z > 0)
        yaw += DX::XM_PI;

    SetRotation(pitch, yaw, 0.0f);
}

DX::XMVECTOR MotionObj::GetForwardVector(bool omitY) const {
    return omitY ? vec_forward_noY : vec_forward;
}

DX::XMVECTOR MotionObj::GetRightVector(bool omitY) const {
    return omitY ? vec_right_noY : vec_right;
}

DX::XMVECTOR MotionObj::GetBackwardVector(bool omitY) const {
    return omitY ? DX::XMVectorNegate(vec_forward_noY) : DX::XMVectorNegate(vec_forward);
}

DX::XMVECTOR MotionObj::GetLeftVector(bool omitY) const {
    return omitY ? DX::XMVectorNegate(vec_right_noY) : DX::XMVectorNegate(vec_right);
}
