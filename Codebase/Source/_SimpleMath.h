#pragma once
#include "_DX11.h"
#include <SimpleMath.h>

using float2 = DirectX::SimpleMath::Vector2; // Rationale: Use the same name as HLSL for consistency.
using float3 = DirectX::SimpleMath::Vector3; // Rationale: -"-
using float4 = DirectX::SimpleMath::Vector4; // Rationale: -"-
using float4x4 = DirectX::SimpleMath::Matrix; // Rationale: -"-
using DirectX::SimpleMath::Quaternion; // Rationale: Rotation is commonly used and this is too long to ref.