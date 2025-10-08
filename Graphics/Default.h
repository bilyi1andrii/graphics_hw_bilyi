#ifndef MY_ENGINE_DEFAULT_H
#define MY_ENGINE_DEFAULT_H

#include <DirectXMath.h>
namespace DX = DirectX;

inline const DX::XMVECTOR DEFAULT_FORWARD_VECTOR = DX::XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
inline const DX::XMVECTOR DEFAULT_UP_VECTOR = DX::XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
// inline const DX::XMVECTOR DEFAULT_LEFT_VECTOR = DX::XMVectorSet(-1.0f, 0.0f, 0.0f, 0.0f);
inline const DX::XMVECTOR DEFAULT_RIGHT_VECTOR = DX::XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f);

#endif //MY_ENGINE_DEFAULT_H