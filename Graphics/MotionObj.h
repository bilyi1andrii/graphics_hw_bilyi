#ifndef MY_ENGINE_DEFAULT_H
#define MY_ENGINE_DEFAULT_H

#include <DirectXMath.h>
namespace DX = DirectX;

inline const DX::XMVECTOR DEFAULT_FORWARD_VECTOR = DX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
inline const DX::XMVECTOR DEFAULT_UP_VECTOR = DX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
inline const DX::XMVECTOR DEFAULT_RIGHT_VECTOR = DX::XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f);


class MotionObj {
public:
    virtual ~MotionObj() = default;

    MotionObj();

    const DX::XMVECTOR &GetPositionVector() const;

    const DX::XMFLOAT3 &GetPositionFloat3() const;

    const DX::XMVECTOR &GetRotationVector() const;

    const DX::XMFLOAT3 &GetRotationFloat3() const;

    virtual void SetPosition(const DX::XMVECTOR &pos);

    virtual void SetPosition(float x, float y, float z);

    virtual void SetPosition(const DX::XMFLOAT3 &pos);

    virtual void AdjustPosition(const DX::XMVECTOR &pos);

    virtual void AdjustPosition(float x, float y, float z);

    virtual void AdjustPosition(const DX::XMFLOAT3 &pos);

    virtual void SetRotation(const DX::XMVECTOR &rot);

    virtual void SetRotation(float x, float y, float z);

    virtual void SetRotation(const DX::XMFLOAT3 &rot);

    virtual void AdjustRotation(const DX::XMVECTOR &rot);

    virtual void AdjustRotation(float x, float y, float z);

    virtual void AdjustRotation(const DX::XMFLOAT3 &rot);

    virtual void SetLookAtPos(DX::XMFLOAT3 lootAtPos);

    DX::XMVECTOR GetForwardVector(bool omitY = false) const;

    DX::XMVECTOR GetRightVector(bool omitY = false) const;

    DX::XMVECTOR GetBackwardVector(bool omitY = false) const;

    DX::XMVECTOR GetLeftVector(bool omitY = false) const;

protected:
    void UpdateDirectionVectors();

    DX::XMVECTOR posVector;
    DX::XMVECTOR rotVector;
    DX::XMFLOAT3 pos;
    DX::XMFLOAT3 rot;

    DX::XMVECTOR vec_forward;
    DX::XMVECTOR vec_right;

    DX::XMVECTOR vec_forward_noY;
    DX::XMVECTOR vec_right_noY;
};

#endif //MY_ENGINE_DEFAULT_H
