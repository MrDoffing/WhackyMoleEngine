#include "pch.h"
#include "MineralHotspot.h"

MineralHotspot::MineralHotspot()
{
	Taggable::attachTag(Tag_IconDrawable);
	setMaxHealth(120);
	setHealth(getMaxHealth());
}

MineralHotspot::~MineralHotspot()
{
}

void MineralHotspot::setHitbox()
{
	float3 position = getPosition();
	float3 up = this->getForward(); //It should be up but is acutally forward because blender :')
	position += (up * 0.10f);
	attachTriangulatedShape(float3(0.f), getRotation(), getMesh().getMesh()->getVertexPositions(), float3(0.5f, 0.5f, 0.5f), getScale());
	setActorPosition(getPosition());
	//setActorRotation(getRotation());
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

