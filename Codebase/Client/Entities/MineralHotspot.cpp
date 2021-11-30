#include "pch.h"
#include "MineralHotspot.h"

MineralHotspot::MineralHotspot()
{
	Taggable::attachTag(Tag_IconDrawable);
	float health = 150.f;
	setMaxHealth(health);
	setHealth(getMaxHealth());
	setMineralShardDropCount((int)health / 10);
}

MineralHotspot::~MineralHotspot()
{
}

void MineralHotspot::setHitbox()
{
	float3 position = getPosition();
	float3 up = this->getForward(); //It should be up but is acutally forward because blender :')
	position += (up * 0.10f);

	attachSphere(float3(), DirectX::SimpleMath::Quaternion(), 0.14f*3, float3(0.5f, 0.5f, 0.5f));
	setActorPosition(position);
}

void MineralHotspot::initLight()
{
	getLight().setPosition(getPosition() + getForward() * 0.28f * 2);
	getLight().setRadius(RandomFloat(3, 5));
	float3 color = getColor();
	getLight().setDiffuseColor(color);
	getLight().setSpecularColor(color * 0.5f);
	scaleLightIntensity(3.f);
}

void MineralHotspot::_draw(const float4x4& matrix)
{
	Mineral::_draw(matrix);

	// todo:: draw icon
}

