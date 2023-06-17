#include "pch.h"
#include "Transformation.h"
#include "Graphics.h"
#include "ErrorLogger.h"

Transformation::Transformation(float3 position, float3 scale, DirectX::SimpleMath::Quaternion rotation)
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

DirectX::SimpleMath::Quaternion Transformation::getRotation() const { return m_rotation; }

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
	return float4x4::CreateFromQuaternion(m_rotation);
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

void Transformation::setRotation(DirectX::SimpleMath::Quaternion rotation)
{
	m_rotation = rotation;
	m_propertiesChanged = true;
	//if (isnan(rotation.x) || isnan(rotation.y) || isnan(rotation.z) || isnan(rotation.w)) {
	//	printf("Nan rotation !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
	//}
	onTransformChange();
}

void Transformation::rescale(float scale) { setScale(getScale() * scale); }

void Transformation::rescale(float3 scale) { setScale(getScale() * scale); }

void Transformation::move(float3 movement) { setPosition(getPosition() + movement); }

void Transformation::rotateByAxis(float3 axis, float angle)
{
	if (axis.Length() == 0)
	{
		ErrorLogger::logWarning("(Transformation::rotateByAxis) Tried rotating by axis with invalid axis!");
		return;
	}
	setRotation(getRotation() * DirectX::SimpleMath::Quaternion::CreateFromAxisAngle(axis, angle));
}

void Transformation::setYawPitchRoll(float yaw, float pitch, float roll)
{
	setRotation(DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(yaw, pitch, roll));
}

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
	setRotation(DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(rotY, rotX, 0));
}

void Transformation::lookTo(float3 direction)
{
	lookAt(direction + m_position);
}

void Transformation::turnTopTo(float3 direction)
{
	// get angle
	float3 vec = getUp();
	direction.Normalize();
	float dot = Clamp<float>(direction.Dot(vec), 0.f, 1.f);
	float angle = -acosf(dot);

	if (dot > 0.9999f)	// if already right dir
		return;

	// get turn vector
	float3 turnVector = direction.Cross(vec);
	if (turnVector.LengthSquared() == 0.f)	// if opposite dir
	{
		turnVector = getForward();
		angle = (float)M_PI;
	}

	// turn
	rotateByAxis(turnVector, angle);
}

void Transformation::turnForwardTo(float3 direction)
{
	// get angle
	float3 vec = getForward();
	direction.Normalize();
	float dot = direction.Dot(vec);
	float angle = -acosf(dot);

	if (dot > 0.9999f)	// if already right dir
		return;

	// get turn vector
	float3 turnVector = direction.Cross(vec);
	if (turnVector.LengthSquared() == 0.f)	// if opposite dir
	{
		turnVector = getUp();
		angle = (float)M_PI;
	}

	// turn
	rotateByAxis(turnVector, angle);
}

void Transformation::stream_write(std::ofstream& file)
{
	fileWrite(file, m_position);
	fileWrite(file, m_rotation);
	fileWrite(file, m_scale);
}

void Transformation::stream_read(std::ifstream& file)
{
	fileRead(file, m_position);
	fileRead(file, m_rotation);
	fileRead(file, m_scale);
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
	if (!hideRotation && ImGui::InputFloat4("Rotation", (float*)&m_rotation))
	{
		m_propertiesChanged = true;
		onTransformChange();
	}
	//float3 PitchYawRoll = ToEulerAngles(m_rotation);
	//float3 PitchYawRoll_degrees = PitchYawRoll * (180.f / DirectX::XM_PI);
	//if (!hideRotation && ImGui::SliderFloat3("Euler Rotation", (float*)&PitchYawRoll_degrees, -360, 360, "%.1f"))
	//{
	//	float3 PitchYawRoll_radians = PitchYawRoll_degrees * (DirectX::XM_PI / 180.f);
	//	setRotation(ToQuaternion(PitchYawRoll_radians.y, PitchYawRoll_radians.x, PitchYawRoll_radians.z));
	//}
	float3 PitchYawRoll = VectorToEulerAngles(getForward());
	float3 PitchYawRoll_degrees = PitchYawRoll * (180.f / DirectX::XM_PI);
	if (!hideRotation && ImGui::SliderFloat3("Euler Rotation", (float*)&PitchYawRoll_degrees, -360, 360, "%.1f"))
	{
		float3 PitchYawRoll_radians = PitchYawRoll_degrees * (DirectX::XM_PI / 180.f);
		setRotation(DirectX::SimpleMath::Quaternion::CreateFromYawPitchRoll(PitchYawRoll_radians.y, PitchYawRoll_radians.x, PitchYawRoll_radians.z));
	}
	if (!hideScale && ImGui::InputFloat3("Scale", (float*)&m_scale))
	{
		m_propertiesChanged = true;
		onTransformChange();
	}
}
