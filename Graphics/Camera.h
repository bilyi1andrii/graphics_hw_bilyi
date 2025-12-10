#ifndef D3D11_TUTORIAL_CAMERA_H
#define D3D11_TUTORIAL_CAMERA_H

#include "MotionObj.h"

enum class ProjectionType {
    Perspective,
    Orthographic
};

class Camera : public MotionObj {
public:
    Camera();

    void SetProjectionValues(float fovDegrees, float aspectRatio, float nearZ, float farZ);
    void SetOrthographic(float width, float height, float nearZ, float farZ);

    ProjectionType GetProjectionType() const { return projectionType; }
    const DX::XMMATRIX &GetViewMatrix() const;
    const DX::XMMATRIX &GetProjectionMatrix() const;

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
    void UpdateViewMatrix();

    DX::XMMATRIX viewMatrix;
    DX::XMMATRIX projectionMatrix;
    ProjectionType projectionType = ProjectionType::Perspective;
};


#endif //D3D11_TUTORIAL_CAMERA_H
