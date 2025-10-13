#pragma once
#include "PlayerObject.h"

class TestPlayer : public PlayerObject {
private:
	void _draw(const float4x4& matrix) override {};
	void _update(float dt) override {};

public:
	DirectX::BoundingBox getLocalBoundingBox() const override {
		return DirectX::BoundingBox();
	}


	TestPlayer() : PlayerObject(Identifier::GetClassID<TestPlayer>(), PhysicsType::Kinematic) {
		const PlayerData& data = I_Player::getPlayerData();
	}

};