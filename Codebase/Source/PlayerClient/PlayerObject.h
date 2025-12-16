#pragma once
#include "GameObject.h"
#include "I_Player.h"
#include "I_PlayerEvents.h"
#include "PlayerStateMessages.h"

class PlayerObject : public GameObject, public I_PlayerForwarder, public I_PlayerEvents
{
private:
	virtual void _draw(const float4x4& matrix) override = 0;
	virtual void _update(float dt) override {};

	virtual void onInternalMessage(int type, DataStream& message) override {}
	virtual void onExternalMessage(int type, NetworkID networkId_sender, DataStream& message) override {}

	virtual void _onTransformChange() override {}

public:
	virtual DirectX::BoundingBox getLocalBoundingBox() const override = 0;

	virtual void onDestruction() override {}
	virtual void onInitilization() override {}

	/* I_PlayerEvents Interface */
	virtual void onHealthChanged(float previousHealth) override {};
	virtual void onBagChanged(int previousBag)  override {};
	virtual void onBankChanged(int previousBank) override {};
	virtual void onDeath() override {};
	virtual void onRespawn(float3 position) override {};
	virtual void onRegenerate(bool isStarting) override {};
	virtual void onKnockback(float3 knockback) override {};
	virtual void onPlayerStateMessage(PlayerStateMessage messageType, DataStream& message) {};
	/* -------------------------*/

	PlayerObject(ClassID classID, PhysicsType type);
};