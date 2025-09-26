#ifndef D3D11_TUTORIAL_CAMERA_H
#define D3D11_TUTORIAL_CAMERA_H

#include <DirectXMath.h>
namespace DX = DirectX;

class Camera {
public:
    Camera();

    void SetProjectionValues(float fovDegrees, float aspectRatio, float nearZ, float farZ);

    const DX::XMMATRIX &GetViewMatrix() const;

    const DX::XMMATRIX &GetProjectionMatrix() const;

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

    void AdjustRotation(float x, float y, float z);

    void AdjustRotation(const DX::XMFLOAT3 &rot);

    void SetLookAtPos(DX::XMFLOAT3 lootAtPos);

    const DX::XMVECTOR &GetForwardVector() const;

    const DX::XMVECTOR &GetRightVector() const;

    const DX::XMVECTOR &GetBackwardVector() const;

    const DX::XMVECTOR &GetLeftVector() const;

private:
    void UpdateViewMatrix();

    DX::XMVECTOR posVector;
    DX::XMVECTOR rotVector;
    DX::XMFLOAT3 pos;
    DX::XMFLOAT3 rot;
    DX::XMMATRIX viewMatrix;
    DX::XMMATRIX projectionMatrix;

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


#endif //D3D11_TUTORIAL_CAMERA_H
