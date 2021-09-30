#include "pch.h"
#include "Transformation.h"
#include "Graphics.h"
#include "ErrorLogger.h"

Transformation::Transformation(float3 position, float3 scale, float3 rotation) 
{
	m_position = position;
	m_scale = scale;
	m_rotation = rotation;
}

Transformation::~Transformation() {}

void Transformation::onTransformChange()
{
}

void Transformation::updateMatrix() 
{
	m_propertiesChanged = false;
	// update matrix
	m_worldMatrix = getScalingMatrix() * getRotationMatrix() * getTranslateMatrix();
}

float3 Transformation::getPosition() const { return m_position; }

float3 Transformation::getScale() const { return m_scale; }

float3 Transformation::getRotation() const { return m_rotation; }

float4x4 Transformation::getMatrix() 
{
	if (m_propertiesChanged)
		updateMatrix();
	return m_worldMatrix;
}

float4x4 Transformation::getTranslateMatrix() const 
{
	return float4x4::CreateTranslation(m_position);
}

float4x4 Transformation::getScalingMatrix() const { return float4x4::CreateScale(m_scale); }

float4x4 Transformation::getRotationMatrix() const 
{
	return float4x4::CreateRotationZ(m_rotation.z) * float4x4::CreateRotationX(m_rotation.x) *
		   float4x4::CreateRotationY(m_rotation.y);
	;
}

float3 Transformation::getForward() const
{
	float4x4 rotMat = getRotationMatrix();
	return float3::Transform(float3(0, 0, 1), rotMat);
}

float3 Transformation::getUp() const
{
	float4x4 rotMat = getRotationMatrix();
	return float3::Transform(float3(0, 1, 0), rotMat);
}

float3 Transformation::getRight() const
{
	float4x4 rotMat = getRotationMatrix();
	return float3::Transform(float3(1, 0, 0), rotMat);
}

void Transformation::setPosition(float3 position)
{
	m_position = position;
	m_propertiesChanged = true;
	onTransformChange();
}

void Transformation::setScale(float3 scale) 
{
	m_scale = scale;
	m_propertiesChanged = true;
	onTransformChange();
}

void Transformation::setScale(float scale) { setScale(float3(1.) * scale); }

void Transformation::setRotation(float3 rotation) 
{
	m_rotation = rotation;
	m_propertiesChanged = true;
	onTransformChange();
}

void Transformation::rescale(float scale) { setScale(getScale() * scale); }

void Transformation::rescale(float3 scale) { setScale(getScale() * scale); }

void Transformation::move(float3 movement) { setPosition(getPosition() + movement); }

void Transformation::rotate(float3 rotation) { setRotation(getRotation() + rotation); }

void Transformation::rotateX(float value) { setRotation(getRotation() + float3(value, 0, 0)); }

void Transformation::rotateY(float value) { setRotation(getRotation() + float3(0, value, 0)); }

void Transformation::rotateZ(float value) { setRotation(getRotation() + float3(0, 0, value)); }

void Transformation::lookAt(float3 target) 
{
	float3 dir = target - m_position;
	dir.Normalize();

	float2 mapY(dir.z, dir.x);
	float2 mapX(float2(dir.x, dir.z).Length(), dir.y);
	mapY.Normalize();
	mapX.Normalize();
	float rotY = (mapY.y >= 0) ? (acos(mapY.x)) : (-acos(mapY.x));
	float rotX = -((mapX.y >= 0) ? (acos(mapX.x)) : (-acos(mapX.x)));
	setRotation(float3(rotX, rotY, 0));
}

void Transformation::lookTo(float3 direction) 
{ 
	lookAt(direction + m_position); 
}

void Transformation::stream_write(std::ofstream& file) 
{
	file.write((char*)&m_position, sizeof(float3));
	file.write((char*)&m_rotation, sizeof(float3));
	file.write((char*)&m_scale, sizeof(float3));
}

void Transformation::stream_read(std::ifstream& file) 
{
	file.read((char*)&m_position, sizeof(float3));
	file.read((char*)&m_rotation, sizeof(float3));
	file.read((char*)&m_scale, sizeof(float3));
	m_propertiesChanged = true;
	onTransformChange();
}

void Transformation::imgui_properties(bool hidePosition, bool hideRotation, bool hideScale) 
{
	if (!hidePosition && ImGui::InputFloat3("Position", (float*)&m_position)) 
	{
		m_propertiesChanged = true;
		onTransformChange();
	}
	float3 rotationDegrees = m_rotation * (180.f / DirectX::XM_PI);
	if (!hideRotation && ImGui::InputFloat3("Rotation", (float*)&rotationDegrees)) 
	{
		m_propertiesChanged = true;
		m_rotation = rotationDegrees * (DirectX::XM_PI / 180.f);
		onTransformChange();
	}
	if (!hideScale && ImGui::InputFloat3("Scale", (float*)&m_scale)) 
	{
		m_propertiesChanged = true;
		onTransformChange();
	}
}
