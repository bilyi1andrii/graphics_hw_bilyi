#include "Camera.h"

#include <algorithm>

Camera::Camera() {
    pos = DX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    posVector = XMLoadFloat3(&pos);
    rot = DX::XMFLOAT3(0.0f, 0.0f, 0.0f);
    rotVector = XMLoadFloat3(&rot);
    UpdateViewMatrix();
}

void Camera::SetProjectionValues(float fovDegrees, float aspectRatio, float nearZ, float farZ) {
    projectionType = ProjectionType::Perspective;
    float fovRadians = (fovDegrees / 360.0f) * DX::XM_2PI;
    projectionMatrix = DX::XMMatrixPerspectiveFovLH(fovRadians, aspectRatio, nearZ, farZ);
}

void Camera::SetOrthographic(float width, float height, float nearZ, float farZ) {
    projectionType = ProjectionType::Orthographic;

    projectionMatrix = DX::XMMatrixOrthographicLH(width, height, nearZ, farZ);
}


const DX::XMMATRIX &Camera::GetViewMatrix() const {
    return viewMatrix;
}

const DX::XMMATRIX &Camera::GetProjectionMatrix() const {
    return projectionMatrix;
}

void Camera::SetPosition(const DX::XMVECTOR &in_pos) {
    MotionObj::SetPosition(in_pos);
    UpdateViewMatrix();
}

void Camera::SetPosition(float x, float y, float z) {
    MotionObj::SetPosition(x, y, z);
    UpdateViewMatrix();
}

void Camera::SetPosition(const DX::XMFLOAT3 &in_pos) {
    MotionObj::SetPosition(in_pos);
    UpdateViewMatrix();
}

void Camera::AdjustPosition(const DX::XMVECTOR &in_pos) {
    MotionObj::AdjustPosition(in_pos);
    UpdateViewMatrix();
}

void Camera::AdjustPosition(const DX::XMFLOAT3 &in_pos) {
    MotionObj::AdjustPosition(in_pos);
    UpdateViewMatrix();
}

void Camera::AdjustPosition(float x, float y, float z) {
    MotionObj::AdjustPosition(x, y, z);
    UpdateViewMatrix();
}

void Camera::SetRotation(const DX::XMVECTOR &in_rot) {
    MotionObj::SetRotation(in_rot);
    UpdateViewMatrix();
}

void Camera::SetRotation(const DX::XMFLOAT3 &in_rot) {
    MotionObj::SetRotation(in_rot);
    UpdateViewMatrix();
}

void Camera::SetRotation(float x, float y, float z) {
    MotionObj::SetRotation(x, y, z);
    UpdateViewMatrix();
}

void Camera::AdjustRotation(const DX::XMVECTOR &in_rot) {
    MotionObj::AdjustRotation(in_rot);
    UpdateViewMatrix();
}

void Camera::AdjustRotation(const DX::XMFLOAT3 &in_rot) {
    MotionObj::AdjustRotation(in_rot);
    UpdateViewMatrix();
}

void Camera::AdjustRotation(float x, float y, float z) {
    MotionObj::AdjustRotation(x, y, z);

    constexpr float kEps = 0.001f;
    constexpr float kMaxPitch = DX::XM_PIDIV2 - kEps;

    rot.x = rot.x > kMaxPitch ? kMaxPitch : rot.x;
    rot.x = rot.x < -kMaxPitch ? -kMaxPitch : rot.x;

    rotVector = XMLoadFloat3(&rot);

    UpdateViewMatrix();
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

    UpdateDirectionVectors();
}
