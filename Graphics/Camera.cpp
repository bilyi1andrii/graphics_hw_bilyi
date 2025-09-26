#include "Camera.h"

#include <algorithm>
#include <cmath>

Camera::Camera() {
    pos = DX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    posVector = XMLoadFloat3(&pos);
    rot = DX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    rotVector = XMLoadFloat3(&rot);
    UpdateViewMatrix();
}

void Camera::SetProjectionValues(float fovDegrees, float aspectRatio, float nearZ, float farZ) {
    float fovRadians = (fovDegrees / 360.0f) * DX::XM_2PI;
    projectionMatrix = DX::XMMatrixPerspectiveFovLH(fovRadians, aspectRatio, nearZ, farZ);
}

const DX::XMMATRIX &Camera::GetViewMatrix() const {
    return viewMatrix;
}

const DX::XMMATRIX &Camera::GetProjectionMatrix() const {
    return projectionMatrix;
}

const DX::XMVECTOR &Camera::GetPositionVector() const {
    return posVector;
}

const DX::XMFLOAT3 &Camera::GetPositionFloat3() const {
    return pos;
}

const DX::XMVECTOR &Camera::GetRotationVector() const {
    return rotVector;
}

const DX::XMFLOAT3 &Camera::GetRotationFloat3() const {
    return rot;
}

void Camera::SetPosition(const DX::XMVECTOR &in_pos) {
    XMStoreFloat3(&pos, in_pos);
    posVector = in_pos;
    UpdateViewMatrix();
}

void Camera::SetPosition(float x, float y, float z) {
    pos = DX::XMFLOAT3(x, y, z);
    posVector = XMLoadFloat3(&pos);
    UpdateViewMatrix();
}

void Camera::AdjustPosition(const DX::XMVECTOR &in_pos) {
    posVector = DX::XMVectorAdd(posVector, in_pos);
    XMStoreFloat3(&pos, posVector);
    UpdateViewMatrix();
}

void Camera::AdjustPosition(const DX::XMFLOAT3 & in_pos)
{
    pos.x += in_pos.y;
    pos.y += in_pos.y;
    pos.z += in_pos.z;
    posVector = XMLoadFloat3(&pos);
    UpdateViewMatrix();
}

void Camera::AdjustPosition(float x, float y, float z) {
    pos.x += x;
    pos.y += y;
    pos.z += z;
    posVector = XMLoadFloat3(&pos);
    UpdateViewMatrix();
}

void Camera::SetRotation(const DX::XMVECTOR &in_rot) {
    rotVector = in_rot;
    XMStoreFloat3(&rot, in_rot);
    UpdateViewMatrix();
}

void Camera::SetRotation(const DX::XMFLOAT3 & in_rot)
{
    rot = in_rot;
    rotVector = XMLoadFloat3(&rot);
    UpdateViewMatrix();
}

void Camera::SetRotation(float x, float y, float z) {
    rot = DX::XMFLOAT3(x, y, z);
    rotVector = XMLoadFloat3(&rot);
    UpdateViewMatrix();
}

void Camera::AdjustRotation(const DX::XMVECTOR &in_rot) {
    rotVector = DX::XMVectorAdd(rotVector, in_rot);
    XMStoreFloat3(&rot, rotVector);
    UpdateViewMatrix();
}

void Camera::AdjustRotation(const DX::XMFLOAT3 & in_rot)
{
    rot.x += in_rot.x;
    rot.y += in_rot.y;
    rot.z += in_rot.z;
    rotVector = XMLoadFloat3(&rot);
    UpdateViewMatrix();
}

void Camera::AdjustRotation(float x, float y, float z) {
    rot.x += x;
    rot.y += y;
    rot.z += z;

    constexpr float kEps = 0.001f;
    constexpr float kMaxPitch = DX::XM_PIDIV2 - kEps;

    rot.x = rot.x > kMaxPitch ? kMaxPitch : rot.x;
    rot.x = rot.x < -kMaxPitch ? -kMaxPitch : rot.x;

    rotVector = XMLoadFloat3(&rot);
    UpdateViewMatrix();
}

void Camera::SetLookAtPos(DX::XMFLOAT3 lookAtPos) {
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

const DX::XMVECTOR &Camera::GetForwardVector() const {
    return vec_forward;
}

const DX::XMVECTOR &Camera::GetRightVector() const {
    return vec_right;
}

const DX::XMVECTOR &Camera::GetBackwardVector() const {
    return vec_backward;
}

const DX::XMVECTOR &Camera::GetLeftVector() const {
    return vec_left;
}


void Camera::UpdateViewMatrix() //Updates view matrix and also updates the movement vectors
{
    //Calculate camera rotation matrix
    DX::XMMATRIX camRotationMatrix = DX::XMMatrixRotationRollPitchYaw(rot.x, rot.y, rot.z);
    //Calculate unit vector of cam target based off camera forward value transformed by cam rotation matrix
    DX::XMVECTOR camTarget = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, camRotationMatrix);
    //Adjust cam target to be offset by the camera's current position
    camTarget = DX::XMVectorAdd(camTarget, posVector);
    //Calculate up direction based on current rotation
    DX::XMVECTOR upDir = XMVector3TransformCoord(DEFAULT_UP_VECTOR, camRotationMatrix);
    //Rebuild view matrix
    viewMatrix = DX::XMMatrixLookAtLH(posVector, camTarget, upDir);

    DX::XMMATRIX vecRotationMatrix = DirectX::XMMatrixRotationRollPitchYaw(0.0f, rot.y, 0.0f);
    vec_forward = XMVector3TransformCoord(DEFAULT_FORWARD_VECTOR, vecRotationMatrix);
    vec_backward = XMVector3TransformCoord(DEFAULT_BACKWARD_VECTOR, vecRotationMatrix);
    vec_left = XMVector3TransformCoord(DEFAULT_LEFT_VECTOR, vecRotationMatrix);
    vec_right = XMVector3TransformCoord(DEFAULT_RIGHT_VECTOR, vecRotationMatrix);
}
