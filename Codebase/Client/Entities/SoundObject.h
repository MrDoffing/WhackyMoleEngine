#pragma once
#include "GameObject.h"
#include "Sound.h"

class SoundObject : public GameObject
{
private:
	Sound m_sound;

	bool m_isMarkedForDel = false;

private:
	void _draw(const float4x4& matrix) override;

public:
	DirectX::BoundingBox getLocalBoundingBox() const override;

	void setPosition(float3 position) override;

	void update(double dt) override;

	void initilize(std::string sound, float3 position, float soundRange = 7, float volume = 1.f);
	Sound& getSound();

	void markForDeletion() override;

	SoundObject();
};