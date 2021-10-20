#include "pch.h"
#include "DepositStation.h"

void DepositStation::_draw(const float4x4& matrix)
{
}

DirectX::BoundingBox DepositStation::getLocalBoundingBox() const
{
    return DirectX::BoundingBox();
}

DepositStation::DepositStation() : GameObject(Identifier::GetClassID<DepositStation>(), PhysicsType::Static)
{
}
